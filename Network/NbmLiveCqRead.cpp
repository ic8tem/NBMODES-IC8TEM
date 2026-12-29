#include "Network/NbmLiveCqRead.hpp"

#include <algorithm>
#include <cmath>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrlQuery>

#include "validators/LiveCQCallsign.hpp"

namespace
{
  QString const kReports {QStringLiteral ("https://livecq.n6nu.org/api/spots")};

  // testo del sito: solo se ha la forma attesa, altrimenti vuoto
  QString checked (QJsonValue const& v, QRegularExpression const& shape)
  {
    auto const s = v.toString ().trimmed ();
    return s.size () <= 20 && shape.match (s).hasMatch () ? s : QString {};
  }

  // isValidCallsign lascia passare «<» e «>» (i nominativi dei messaggi): qui il testo viene da fuori, solo lettere, cifre e «/»
  QString callsign (QJsonValue const& v)
  {
    static QRegularExpression const shape {QStringLiteral ("\\A[A-Za-z0-9/]{3,11}\\z")};
    auto const s = checked (v, shape).toUpper ();
    return LiveCQ::isValidCallsign (s) ? s : QString {};
  }

  bool number (QJsonValue const& v, double lo, double hi, double& out)
  {
    if (!v.isDouble ()) return false;
    out = v.toDouble ();
    return std::isfinite (out) && out >= lo && out <= hi;
  }
}

namespace nbm
{
  namespace livecq
  {
    int siteBand (quint64 dialHz)
    {
      struct Band {int id; int lo; int hi;};   // MHz interi, compresi: le bande della pagina «status» del sito
      static Band constexpr bands[] {{1, 1, 1}, {3, 3, 3}, {5, 5, 5}, {7, 7, 7}, {10, 10, 10}, {14, 14, 14}, {18, 18, 18},
        {21, 21, 21}, {24, 24, 24}, {28, 28, 29}, {50, 50, 54}, {70, 70, 71}, {144, 144, 147}, {222, 219, 224}, {432, 420, 449},
        {902, 902, 927}, {1296, 1240, 1299}, {2304, 2300, 2449}, {3400, 3300, 3499}, {5760, 5650, 5924}, {10368, 10000, 10499},
        {24048, 24000, 24249}, {47088, 47000, 47199}, {76000, 75500, 80999}};
      auto const mhz = dialHz / 1000000u;
      for (auto const& b : bands)
        if (mhz >= quint64 (b.lo) && mhz <= quint64 (b.hi)) return b.id;
      return 0;
    }

    QUrl reportsUrl (int band, int minutes, int rows)
    {
      QUrl url {kReports};
      QUrlQuery q;
      q.addQueryItem ("limit", QString::number (rows));
      q.addQueryItem ("offset", "0");
      q.addQueryItem ("minutes", QString::number (minutes));
      q.addQueryItem ("lists", "0");               // senza gli elenchi di stazioni: risposta piu' piccola
      q.addQueryItem ("band", QString::number (band));
      url.setQuery (q);
      return url;
    }

    QVector<Report> parse (QByteArray const& body, QDateTime const& nowUtc, int maxRows, bool * ok)
    {
      static QRegularExpression const gridShape {QStringLiteral ("\\A[A-R]{2}[0-9]{2}([A-X]{2}([0-9]{2})?)?\\z"),
                                                 QRegularExpression::CaseInsensitiveOption};
      static QRegularExpression const modeShape {QStringLiteral ("\\A[A-Z0-9][A-Z0-9-]{1,11}\\z")};
      static QRegularExpression const appShape {QStringLiteral ("\\A[A-Za-z0-9][A-Za-z0-9 ._+-]{0,15}\\z")};
      QVector<Report> out;
      auto const spots = QJsonDocument::fromJson (body).object ().value ("spots");
      if (ok) *ok = spots.isArray ();
      for (auto const& v : spots.toArray ())
        {
          if (out.size () >= maxRows) break;
          auto const o = v.toObject ();
          if (o.value ("disk").toBool ()) continue;   // registrazioni: non e' attivita' di adesso
          Report r;
          r.utc = QDateTime::fromString (o.value ("utc").toString ().left (30), Qt::ISODateWithMs).toUTC ();
          if (!r.utc.isValid () || r.utc > nowUtc.addSecs (600) || r.utc < nowUtc.addDays (-1)) continue;
          r.call = callsign (o.value ("callsign"));
          r.spotter = callsign (o.value ("spotter"));
          if (r.call.isEmpty () || r.spotter.isEmpty ()) continue;
          auto const type = o.value ("msgtype").toString ();
          if (type == QLatin1String {"DIR"})
            {
              r.to = callsign (o.value ("tocall"));
              if (r.to.isEmpty ()) continue;
            }
          else if (type == QLatin1String {"QRZ"}) r.qrz = true;
          else if (type != QLatin1String {"CQ"}) continue;
          double mhz = 0., dB = 0.;
          if (!number (o.value ("skedfreq"), 1., 300000., mhz) || !number (o.value ("dB"), -99., 99., dB)
              || !number (o.value ("dt"), -99., 99., r.dt)) continue;
          r.dialHz = quint64 (std::llround (mhz * 1000.)) * 1000u;   // il sito tiene i kHz
          r.dB = qRound (dB);
          r.mode = checked (o.value ("mode"), modeShape);
          if (r.mode.isEmpty ()) continue;
          r.grid = checked (o.value ("grid"), gridShape).toUpper ();
          r.spotterGrid = checked (o.value ("spottergrid"), gridShape).toUpper ();
          r.app = checked (o.value ("apptype"), appShape);
          out.append (r);
        }
      std::stable_sort (out.begin (), out.end (), [] (Report const& a, Report const& b) {return a.utc > b.utc;});
      return out;
    }

    Reader::Reader (QByteArray const& userAgent, Get get, std::function<quint64 ()> dialHz, std::function<bool ()> busy,
                    Limits const& limits, QObject * parent)
      : QObject {parent}
      , userAgent_ {userAgent}
      , get_ {get}
      , dialHz_ {dialHz}
      , busy_ {busy}
      , limits_ (limits)
    {
      clock_.start ();
      tick_.setInterval (limits_.tickMs);
      timeout_.setSingleShot (true);
      connect (&tick_, &QTimer::timeout, this, &Reader::tick);
      connect (&timeout_, &QTimer::timeout, this, [this] {fail (QStringLiteral ("nessuna risposta"));});
    }

    Reader::~Reader ()
    {
      drop ();
    }

    int Reader::msToNext () const
    {
      return int (qMax<qint64> (0, nextMs_ - clock_.elapsed ()));
    }

    void Reader::setActive (bool on)
    {
      if (on == tick_.isActive ()) return;
      if (on)
        {
          tick_.start ();
          setState (failures_ ? State::Failing : State::Waiting);
          tick ();
          return;
        }
      tick_.stop ();
      drop ();
      setState (State::Off);
    }

    void Reader::setState (State s)
    {
      state_ = s;
      Q_EMIT stateChanged ();
    }

    // la richiesta in corso si lascia perdere, senza avvisi
    void Reader::drop ()
    {
      timeout_.stop ();
      if (!reply_) return;
      auto * const r = reply_.data ();
      reply_ = nullptr;
      disconnect (r, nullptr, this, nullptr);
      r->abort ();
      r->deleteLater ();
    }

    void Reader::tick ()
    {
      auto const band = siteBand (dialHz_ ());
      if (band != band_)
        {
          band_ = band;
          drop ();
          Q_EMIT reports ({});
          setState (!band ? State::NoBand : failures_ ? State::Failing : State::Waiting);
        }
      if (!band_ || reply_ || clock_.elapsed () < nextMs_ || busy_ () || QStandardPaths::isTestModeEnabled ()) return;
      ask ();
    }

    void Reader::ask ()
    {
      nextMs_ = clock_.elapsed () + limits_.everyMs + QRandomGenerator::global ()->bounded (limits_.spreadMs + 1);
      QNetworkRequest request {reportsUrl (band_, limits_.minutes, limits_.rows)};
      request.setHeader (QNetworkRequest::UserAgentHeader, userAgent_);
      request.setRawHeader ("Accept", "application/json");
      request.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);   // mai verso altri siti
      reply_ = get_ (request);
      if (!reply_) return;
      timeout_.start (limits_.timeoutMs);
      connect (reply_.data (), &QNetworkReply::finished, this, &Reader::finish);
      connect (reply_.data (), &QNetworkReply::downloadProgress, this, [this] (qint64 got, qint64) {
          if (got > limits_.maxBytes) fail (QStringLiteral ("risposta troppo grande"));
        });
    }

    void Reader::finish ()
    {
      if (!reply_) return;
      auto const http = reply_->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
      if (reply_->error () != QNetworkReply::NoError || http != 200)
        return fail (http ? QStringLiteral ("HTTP %1").arg (http) : reply_->errorString ());
      auto const body = reply_->read (limits_.maxBytes + 1);
      if (body.size () > limits_.maxBytes) return fail (QStringLiteral ("risposta troppo grande"));
      bool ok = false;
      auto const rows = parse (body, QDateTime::currentDateTimeUtc (), limits_.rows, &ok);
      if (!ok) return fail (QStringLiteral ("risposta non riconosciuta"));
      drop ();
      bool const wasFailing = failures_;
      failures_ = 0;
      Q_EMIT reports (rows);
      setState (State::Ok);
      if (wasFailing) Q_EMIT recovered ();
    }

    void Reader::fail (QString const& reason)
    {
      drop ();
      bool const first = !failures_++;
      nextMs_ = clock_.elapsed () + qMin<qint64> (limits_.retryMaxMs, qint64 (limits_.everyMs) << qMin (failures_, 10));
      setState (State::Failing);
      if (first) Q_EMIT failed (reason);
    }
  }
}
