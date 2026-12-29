#include "Network/NbmLiveCq.hpp"

#include <QElapsedTimer>
#include <QStandardPaths>

#include "Decoder/decodedtext.h"
#include "Network/DecodedTime.hpp"
#include "Radio.hpp"
#include "validators/LiveCQCallsign.hpp"

namespace
{
  QString const kEndpoint {QStringLiteral ("https://livecq.n6nu.org/api/livecq_update")};

  // orologio che non salta quando il PC corregge l'ora
  qint64 nowMs ()
  {
    static QElapsedTimer const t {[] {QElapsedTimer e; e.start (); return e;} ()};
    return t.elapsed ();
  }

  // il segno «flags» del sito: '0' + posizione nel QSO (1-6, come Tx1-Tx6), piu' 16 per il 73 e 32 per l'RR73
  int sequenceFlags (bool directed, QString const& exchange, bool grid)
  {
    if (!directed) return 6;
    if (exchange == QLatin1String {"RR73"}) return 4 + 32;
    if (exchange == QLatin1String {"RRR"}) return 4;
    if (exchange == QLatin1String {"73"}) return 5 + 16;
    if (exchange.startsWith (QLatin1String {"R-"}) || exchange.startsWith (QLatin1String {"R+"})) return 3;
    if (exchange.startsWith ('-') || exchange.startsWith ('+')) return 2;
    return grid ? 1 : 0;
  }
}

namespace nbm
{
  namespace livecq
  {
    bool modeWanted (QString const& mode, quint64 dialHz)
    {
      return mode == QLatin1String {"Q65"} || (mode == QLatin1String {"JT65"} && dialHz >= 50000000u);
    }

    QUrlQuery spot (DecodedText const& line, Reception const& rx, QDateTime const& nowUtc)
    {
      if (!modeWanted (rx.mode, rx.dialHz) || !rx.dialHz || line.isLowConfidence () || line.isTX ()) return {};
      auto const myCall = rx.myCall.trimmed ().toUpper ();
      auto const myGrid = rx.myGrid.trimmed ().toUpper ();
      if (myCall.size () < 3 || myGrid.size () < 4) return {};

      auto const fields = parseDecodedMessage (line.message ());
      auto const call = fields.sender.toUpper ();
      if (!LiveCQ::isValidCallsign (call) || Radio::base_callsign (call) == Radio::base_callsign (myCall)) return {};
      auto const to = fields.destination.section (' ', 0, 0).toUpper ();
      bool const general = fields.cq || to == QLatin1String {"QRZ"};
      if (!general && !LiveCQ::isValidCallsign (to)) return {};

      auto const utc = DecodedTime::spotTime (line.string ().section (' ', 0, 0), nowUtc, rx.trPeriod);
      if (!utc.isValid ()) return {};

      auto const letter = QChar ('A' + rx.submode);
      QUrlQuery q;
      q.addQueryItem ("skedfreq", QString::number (rx.dialHz / 1.e6, 'f', 3));
      q.addQueryItem ("rxfreq", QString::number (line.frequencyOffset ()));
      q.addQueryItem ("rpol", "--");
      q.addQueryItem ("dt", QString::number (line.dt (), 'f', 2));
      q.addQueryItem ("dB", QString::number (line.snr ()));
      q.addQueryItem ("msgtype", !general ? QStringLiteral ("DIR") : fields.cq ? QStringLiteral ("CQ") : QStringLiteral ("QRZ"));
      if (!general) q.addQueryItem ("tocall", to);
      q.addQueryItem ("callsign", call);
      q.addQueryItem ("grid", fields.grid.isEmpty () ? QStringLiteral ("--") : fields.grid.toUpper ());
      q.addQueryItem ("mode", rx.mode == QLatin1String {"Q65"} ? QStringLiteral ("Q65-%1%2").arg (qRound (rx.trPeriod)).arg (letter)
                                                             : QStringLiteral ("JT65%1").arg (letter));
      q.addQueryItem ("utcdatetime", utc.toString ("yyyy-MM-ddTHH:mm:ss") + 'Z');
      q.addQueryItem ("spotter", myCall);
      q.addQueryItem ("spottergrid", myGrid);
      q.addQueryItem ("band", QString::number (rx.dialHz / 1000000));
      q.addQueryItem ("txpol", "--");
      q.addQueryItem ("flags", QString {QChar ('0' + sequenceFlags (!general, fields.exchange.toUpper (), !fields.grid.isEmpty ()))});
      q.addQueryItem ("apptype", "NBMODES");
      return q;
    }

    Sender::Sender (QByteArray const& userAgent, std::function<bool ()> busy, QObject * parent)
      : Sender {userAgent, busy, nullptr, Limits {}, parent}
    {
    }

    Sender::Sender (QByteArray const& userAgent, std::function<bool ()> busy, LiveCQUpload::Transport * transport,
                    Limits const& limits, QObject * parent)
      : QObject {parent}
      , userAgent_ {userAgent}
      , busy_ {busy}
      , transport_ {transport}
      , limits_ (limits)
    {
      next_.setSingleShot (true);
      timeout_.setSingleShot (true);
      connect (&next_, &QTimer::timeout, this, &Sender::pump);
      connect (&timeout_, &QTimer::timeout, this, [this] {
          upload_->abortOutstandingRequests ();   // non avvisa: l'errore lo diamo qui
          error (QStringLiteral ("nessuna risposta"));
        });
    }

    bool Sender::add (QUrlQuery const& query, double trPeriod)
    {
      if (query.isEmpty () || QStandardPaths::isTestModeEnabled ()) return false;
      // una volta per stazione e per periodo, come gli altri programmi; la fine del QSO (RRR, RR73, 73) conta a parte
      auto const flags = query.queryItemValue ("flags").at (0).unicode () - '0';
      auto key = query.queryItemValue ("callsign");
      if ((flags & 15) == 4 || (flags & 16)) key += QLatin1String {" 73"};
      auto const utc = QDateTime::fromString (query.queryItemValue ("utcdatetime"), Qt::ISODate);
      auto const period = utc.toSecsSinceEpoch () / qMax (1, qRound (trPeriod));
      if (sentPeriod_.value (key, -1) == period) return false;
      if (sentPeriod_.size () >= 500) sentPeriod_.clear ();
      sentPeriod_.insert (key, period);

      while (queue_.size () >= limits_.queue) queue_.removeAt (inFlight_ && queue_.size () > 1 ? 1 : 0);
      queue_.enqueue (Item {query, nowMs (), 0});
      if (!inFlight_ && !next_.isActive ()) wait (0);
      return true;
    }

    void Sender::clear ()
    {
      next_.stop ();
      timeout_.stop ();
      if (upload_) upload_->abortOutstandingRequests ();
      queue_.clear ();
      sentPeriod_.clear ();
      inFlight_ = false;
      failures_ = 0;
      retryAtMs_ = 0;
    }

    void Sender::wait (qint64 ms)
    {
      next_.start (int (qMax<qint64> (0, ms)));
    }

    void Sender::pump ()
    {
      if (inFlight_) return;
      auto const now = nowMs ();
      while (!queue_.isEmpty () && now - queue_.head ().addedMs > limits_.maxAgeMs) queue_.dequeue ();
      if (queue_.isEmpty ()) return;
      if (now < retryAtMs_) return wait (retryAtMs_ - now);
      if (busy_ && busy_ ()) return wait (limits_.busyPollMs);
      if (!upload_)
        {
          upload_ = transport_ ? new LiveCQUpload {transport_, false, this} : new LiveCQUpload {this};
          upload_->setUserAgent (userAgent_);
          upload_->setEndpoint (QUrl {kEndpoint});
          connect (upload_, &LiveCQUpload::spotPosted, this, &Sender::done);
          connect (upload_, &LiveCQUpload::errorOccurred, this, &Sender::error);
        }
      inFlight_ = true;
      ++queue_.head ().attempts;
      timeout_.start (limits_.timeoutMs);
      upload_->postSpot (queue_.head ().query);
    }

    void Sender::done ()
    {
      timeout_.stop ();
      inFlight_ = false;
      queue_.dequeue ();
      bool const wasFailing = failures_;
      failures_ = 0;
      retryAtMs_ = 0;
      if (!queue_.isEmpty ()) wait (0);
      if (wasFailing) Q_EMIT recovered ();
    }

    void Sender::error (QString const& reason)
    {
      timeout_.stop ();
      inFlight_ = false;
      if (queue_.head ().attempts >= limits_.attempts) queue_.dequeue ();
      auto const delay = qMin<qint64> (limits_.retryMaxMs, qint64 (limits_.retryFirstMs) << qMin (failures_, 10));
      retryAtMs_ = nowMs () + delay;
      if (!queue_.isEmpty ()) wait (delay);
      if (!failures_++) Q_EMIT failed (reason, queue_.size ());
    }
  }
}
