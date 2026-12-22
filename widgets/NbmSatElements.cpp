// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmSatElements.hpp"

#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include "Logger.hpp"
#include "NbmClockFix.hpp"
#include "NbmSatDoppler.hpp"

namespace
{
  struct Site {char const * name; char const * url;};
  // indirizzi verificati il 22/12/2026. CelesTrak: solo RS-44, 170 byte. AMSAT: l'elenco dei satelliti radioamatoriali, 13 kB
  Site const sites[] = {
    {"CelesTrak", "https://celestrak.org/NORAD/elements/gp.php?CATNR=44909&FORMAT=TLE"},
    {"AMSAT", "https://orbdata.amsat.org/gpdata/AMSAT-GeneralPerturbations.tle"},
  };
  constexpr int kSites = int (sizeof sites / sizeof *sites);
  constexpr qint64 kMaxBytes = 1024 * 1024;
  constexpr qint64 kByHandMs = 2 * 3600 * 1000;   // CelesTrak li rifa' ogni 2 ore: prima arriverebbero gli stessi

  QString const kTle {"NBM/Rs44/Tle"};
  QString const kSource {"NBM/Rs44/TleSource"};
  QString const kAsked {"NBM/Rs44/TleAskedMs"};
  QString const kOffline {"NBM/Rs44/TleOfflineMs"};
}

namespace nbm
{
  SatElements::SatElements (QSettings * settings, QNetworkAccessManager * net, QObject * parent)
    : QObject {parent}
    , settings_ {settings}
    , net_ {net}
  {
    QString why;
    auto const saved = settings_->value (kTle).toString ();
    if (!saved.isEmpty () && !sat::parseTle (saved, kRs44, &tle_, &why))
      LOG_WARN ("RS-44: dati orbitali salvati non validi: " << why.toStdString ());
    source_ = settings_->value (kSource).toString ();
  }

  qint64 SatElements::askedMs () const
  {
    return settings_->value (kAsked, 0).toLongLong ();
  }

  bool SatElements::mayAsk (qint64 nowMs) const
  {
    return !busy_ && qAbs (nowMs - askedMs ()) >= kByHandMs;
  }

  void SatElements::want (qint64 nowMs, bool byHand)
  {
    if (busy_) return;
    bool const due = byHand ? mayAsk (nowMs)
      : satdop::fetchDue (nowMs, askedMs (), settings_->value (kOffline, 0).toLongLong ());
    if (!due) return;
    busy_ = true;
    answered_ = false;
    error_.clear ();
    if (QStandardPaths::isTestModeEnabled ())   // prove: mai in rete, solo il file dato
      {
        QFile f {qEnvironmentVariable ("NBM_TEST_RS44_TLE")};
        bool const ok = f.open (QIODevice::ReadOnly);
        auto const body = ok ? f.read (kMaxBytes) : QByteArray {};
        QTimer::singleShot (0, this, [this, ok, body] {
            answer (ok ? 0 : kSites - 1, ok ? 200 : 0, QStringLiteral ("prova, niente rete"), body);
          });
        return;
      }
    ask (0);
  }

  void SatElements::ask (int site)
  {
    if (!net_) {answer (kSites - 1, 0, QStringLiteral ("niente rete"), {}); return;}
    QNetworkRequest req {QUrl {QString::fromLatin1 (sites[site].url)}};
    req.setRawHeader ("User-Agent", "NBMODES");   // niente nominativo ne' locatore
    req.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setTransferTimeout (20000);
    LOG_INFO ("RS-44: chiedo i dati orbitali a " << sites[site].name);
    auto * reply = net_->get (req);
    connect (reply, &QNetworkReply::finished, this, [this, reply, site] {
        reply->deleteLater ();
        answer (site, reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt (), reply->errorString (),
                reply->read (kMaxBytes));
      });
  }

  void SatElements::answer (int site, int http, QString const& netError, QByteArray const& body)
  {
    if (http) answered_ = true;
    QString why = http ? QStringLiteral ("HTTP %1").arg (http) : netError;
    if (http == 200 && take (QString::fromUtf8 (body), QString::fromLatin1 (sites[site].name), true, &why))
      {
        finish (nbm::clockfix::nowMs (), {});
        return;
      }
    LOG_WARN ("RS-44: niente dati orbitali da " << sites[site].name << ": " << why.toStdString ());
    if (site + 1 < kSites) {ask (site + 1); return;}
    finish (answered_ ? nbm::clockfix::nowMs () : 0, why);
  }

  // answeredMs = 0: nessun sito raggiunto, si riprova fra 10 minuti invece che domani
  void SatElements::finish (qint64 answeredMs, QString const& error)
  {
    if (answeredMs) settings_->setValue (kAsked, answeredMs);
    settings_->setValue (kOffline, answeredMs ? 0 : nbm::clockfix::nowMs ());
    error_ = error;
    busy_ = false;
    Q_EMIT changed ();
  }

  // newerOnly: dalla rete non si torna mai a dati piu' vecchi di quelli che ci sono gia'
  bool SatElements::take (QString const& text, QString const& source, bool newerOnly, QString * why)
  {
    sat::Tle fresh;
    if (!sat::parseTle (text, kRs44, &fresh, why)) return false;
    if (newerOnly && valid () && fresh.epochMs <= tle_.epochMs)
      {
        LOG_INFO ("RS-44: " << source.toStdString () << " non ha dati piu' recenti di quelli salvati");
        return true;
      }
    tle_ = fresh;
    source_ = source;
    settings_->setValue (kTle, QStringLiteral ("%1\n%2\n%3\n").arg (tle_.name, tle_.line1, tle_.line2));
    settings_->setValue (kSource, source_);
    LOG_INFO ("RS-44: dati orbitali " << (source_.isEmpty () ? std::string {"incollati a mano"} : "da " + source_.toStdString ())
              << ", epoca " << QDateTime::fromMSecsSinceEpoch (tle_.epochMs, Qt::UTC).toString (Qt::ISODate).toStdString ());
    return true;
  }

  bool SatElements::paste (QString const& text, QString * why)
  {
    if (!take (text, {}, false, why)) return false;
    error_.clear ();
    Q_EMIT changed ();
    return true;
  }
}
