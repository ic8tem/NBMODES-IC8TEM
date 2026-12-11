// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 154): spot POTA nella finestra del cluster (vedi NbmPota.hpp)
#include "NbmPota.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTimer>
#include <QUrl>
#include <QWidget>

#include "Logger.hpp"

namespace
{
  qint64 lastFetchMs = 0;   // fra una finestra e l'altra: riaprendola subito non si rilegge

  QString text (QJsonObject const& o, char const * key)
  {
    auto const v = o.value (QLatin1String {key});
    if (v.isString ()) return v.toString ().simplified ();
    if (v.isDouble ()) return QString::number (v.toDouble (), 'f', -1);
    return {};
  }
}

namespace nbm
{
  namespace pota
  {
    QList<Spot> parse (QByteArray const& json, QString * error)
    {
      QList<Spot> out;
      QJsonParseError pe;
      auto const doc = QJsonDocument::fromJson (json, &pe);
      if (pe.error != QJsonParseError::NoError || !doc.isArray ())
        {
          if (error) *error = pe.error != QJsonParseError::NoError ? pe.errorString () : QStringLiteral ("not a list");
          return out;
        }
      if (error) error->clear ();
      for (auto const& value : doc.array ())
        {
          if (!value.isObject ()) continue;
          auto const o = value.toObject ();
          if (!o.value (QStringLiteral ("invalid")).isNull () && !o.value (QStringLiteral ("invalid")).isUndefined ()
              && o.value (QStringLiteral ("invalid")).toVariant ().toBool ())
            continue;   // spot segnato come sbagliato
          auto const expire = o.value (QStringLiteral ("expire"));
          if (expire.isDouble () && expire.toDouble () <= 0) continue;
          Spot s;
          s.spot.dx = text (o, "activator").toUpper ();
          s.spot.kHz = text (o, "frequency").toDouble ();
          auto time = QDateTime::fromString (text (o, "spotTime"), Qt::ISODateWithMs);
          if (!time.isValid ()) time = QDateTime::fromString (text (o, "spotTime"), Qt::ISODate);
          if (time.timeSpec () == Qt::LocalTime) time.setTimeSpec (Qt::UTC);   // POTA scrive l'ora UTC senza «Z»
          s.spot.utc = time.toUTC ();
          // l'attivatore finisce nel Nominativo DX con un clic: solo lettere, cifre e «/»
          static QRegularExpression const callRe {QStringLiteral ("^[A-Z0-9/]{3,15}$")};
          if (!callRe.match (s.spot.dx).hasMatch () || s.spot.kHz <= 0 || s.spot.kHz > 1.0e7 || !s.spot.utc.isValid ()) continue;
          s.spot.grid = text (o, "grid6");
          if (s.spot.grid.size () != 6) s.spot.grid = text (o, "grid4");
          static QRegularExpression const gridRe {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$"), QRegularExpression::CaseInsensitiveOption};
          if (!gridRe.match (s.spot.grid).hasMatch ()) s.spot.grid.clear ();
          s.spot.grid = s.spot.grid.left (4).toUpper () + s.spot.grid.mid (4).toLower ();
          s.spot.spotter = text (o, "spotter").toUpper ().left (20);
          s.reference = text (o, "reference").left (20);
          s.park = text (o, "name");
          if (s.park.isEmpty ()) s.park = text (o, "parkName");
          s.location = text (o, "locationDesc").left (40);
          s.mode = text (o, "mode").toUpper ().left (12);
          // commento della tabella: «US-2351 SSB Sandhills State Park (US-KS) · qrt»
          QString c = s.reference;
          if (!s.mode.isEmpty ()) c += QLatin1Char {' '} + s.mode;
          if (!s.park.isEmpty ()) c += QLatin1Char {' '} + s.park.left (60);
          if (!s.location.isEmpty ()) c += QStringLiteral (" (") + s.location + QLatin1Char {')'};
          auto const comments = text (o, "comments");
          if (!comments.isEmpty ()) c += QStringLiteral (" · ") + comments.left (60);
          s.spot.comment = c.trimmed ();
          out.append (s);
          if (out.size () >= 300) break;   // oggi sono 50-200
        }
      return out;
    }

    QString modeKey (QString const& potaMode)
    {
      auto const m = potaMode.toUpper ();
      if (m == QLatin1String {"FT8"} || m == QLatin1String {"FT4"}) return QStringLiteral ("FT8");
      if (m == QLatin1String {"MSK144"} || m == QLatin1String {"Q65"}) return m;
      return QStringLiteral ("CW/SSB");   // SSB, CW, FM, AM, DATA, RTTY e vuoto, come gli spot del cluster senza modo
    }

    bool isHf (QString const& band)
    {
      for (auto const b : {"160m", "80m", "60m", "40m", "30m", "20m", "17m", "15m", "12m", "10m"})
        if (band == QLatin1String {b}) return true;
      return false;
    }
  }

  PotaFeed::PotaFeed (QObject * parent)
    : QObject {parent}
    , timer_ {new QTimer {this}}
  {
    timer_->setInterval (pota::kIntervalS * 1000);
    connect (timer_, &QTimer::timeout, this, &PotaFeed::fetch);
  }

  // la lettura in corso si stacca prima che i figli (timer, rete) vengano distrutti: la risposta non deve piu' arrivare
  PotaFeed::~PotaFeed ()
  {
    if (reply_)
      {
        disconnect (reply_, nullptr, this, nullptr);
        reply_->abort ();
      }
  }

  bool PotaFeed::isActive () const {return timer_->isActive ();}

  void PotaFeed::setActive (bool on)
  {
    if (on == timer_->isActive ()) return;
    if (!on)
      {
        timer_->stop ();
        if (reply_) reply_->abort ();
        lastFetchMs = 0;   // riaccendendo POTA (gli spot sono stati tolti dalla tabella) si rilegge subito
        LOG_INFO ("POTA: lettura degli spot ferma");
        return;
      }
    timer_->start ();
    LOG_INFO ("POTA: lettura degli spot ogni " << pota::kIntervalS << " s");
    // subito, se l'ultima lettura e' di piu' di un minuto fa; altrimenti al prossimo giro (la tabella ha gia' gli ultimi)
    if (QDateTime::currentMSecsSinceEpoch () - lastFetchMs >= 60000) QTimer::singleShot (0, this, &PotaFeed::fetch);
  }

  void PotaFeed::fetch ()
  {
    if (reply_) return;   // la lettura precedente non e' ancora finita
    // finestra ridotta a icona o nascosta: niente rete a vuoto, si rilegge al giro dopo che torna visibile
    if (auto const* w = qobject_cast<QWidget const*> (parent ()))
      if (!w->isVisible () || w->isMinimized ()) return;
    lastFetchMs = QDateTime::currentMSecsSinceEpoch ();
    if (!demoFile_.isEmpty ())
      {
        QFile f {demoFile_};
        QString error;
        auto const list = f.open (QIODevice::ReadOnly) ? pota::parse (f.read (pota::kMaxBytes), &error) : QList<pota::Spot> {};
        LOG_INFO ("POTA (prova senza rete): " << list.size () << " spot da " << demoFile_.toStdString ());
        Q_EMIT spots (list);
        return;
      }
    if (!nam_) nam_ = new QNetworkAccessManager {this};   // al primo uso: niente rete se POTA resta spento
    QNetworkRequest req {QUrl {QString::fromLatin1 (pota::kUrl)}};
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    req.setRawHeader ("Accept", "application/json");
    req.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setTransferTimeout (20000);
    reply_ = nam_->get (req);
    connect (reply_, &QNetworkReply::downloadProgress, this, [this] (qint64 received, qint64) {
        if (received > pota::kMaxBytes && reply_) reply_->abort ();
      });
    connect (reply_, &QNetworkReply::finished, this, [this, reply = reply_.data ()] {
        reply->deleteLater ();
        reply_.clear ();
        if (!timer_->isActive ()) return;   // finestra chiusa o POTA spento nel frattempo
        if (reply->error () != QNetworkReply::NoError)
          {
            LOG_INFO ("POTA: lettura non riuscita: " << reply->errorString ().toStdString ());
            Q_EMIT problem (reply->errorString ());
            return;
          }
        QString error;
        auto const list = pota::parse (reply->read (pota::kMaxBytes), &error);
        if (!error.isEmpty ())
          {
            LOG_INFO ("POTA: risposta non leggibile: " << error.toStdString ());
            Q_EMIT problem (tr ("unreadable answer"));
            return;
          }
        LOG_DEBUG ("POTA: " << list.size () << " spot");
        Q_EMIT healthy ();
        Q_EMIT spots (list);
      });
  }
}
