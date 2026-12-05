// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmPskValidate.hpp"

#include <QDateTime>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QXmlStreamReader>

#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "NbmPskHeard.hpp"

namespace
{
  constexpr qint64 CACHE_MS = 30 * 60 * 1000;   // non ri-valida lo stesso call entro 30 minuti
  constexpr qint64 THROTTLE_MIN = 10 * 60 * 1000;
  constexpr qint64 THROTTLE_MAX = 40 * 60 * 1000;

  // conta i receptionReport: se qualcuno ha ricevuto quel mittente negli ultimi minuti,
  // la nostra decodifica debole/tardiva e' confermata reale
  int countReports (QByteArray const& xml)
  {
    int n = 0;
    QXmlStreamReader r {xml};
    while (!r.atEnd ())
      if (r.readNext () == QXmlStreamReader::StartElement
          && r.name () == QLatin1String ("receptionReport"))
        ++n;
    return n;
  }
}

namespace nbm
{
  QSet<QString>& pskValidated ()
  {
    static QSet<QString> ok;
    return ok;
  }

  PskValidate::PskValidate (QNetworkAccessManager * nam, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
    , timer_ {new QTimer {this}}
  {
    timer_->setSingleShot (true);
    connect (timer_, &QTimer::timeout, this, &PskValidate::pump);
  }

  void PskValidate::setEnabled (bool on)
  {
    if (on == enabled_) return;
    enabled_ = on;
    if (!on)
      {
        timer_->stop ();
        queue_.clear ();
        pending_.clear ();
        pskValidated ().clear ();
      }
  }

  void PskValidate::request (QString const& call)
  {
    if (!enabled_ || !nam_) return;
    auto const c = call.trimmed ().toUpper ();
    if (c.isEmpty () || pending_.contains (c)) return;
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    auto const it = cacheAt_.constFind (c);
    if (it != cacheAt_.constEnd () && now - it.value () < CACHE_MS) return;  // gia' validato di recente
    queue_.prepend (c);                 // il piu' recente per primo (piu' utile da confermare subito)
    pending_.insert (c);
    pump ();
  }

  void PskValidate::pump ()
  {
    if (busy_ || !enabled_ || queue_.isEmpty ()) return;
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    if (lastFetch_)
      {
        auto const elapsed = now - lastFetch_;
        if (elapsed < throttleMs_)
          {
            if (!timer_->isActive ()) timer_->start (int (throttleMs_ - elapsed));
            return;
          }
      }
    // IC8TEM-Claude (5/12, filtro a priori, revisione): limite comune a tutte le richieste PSKReporter del programma
    qint64 at = 0;
    if (!pskMayRequest (now, kPskMinGapMs, &at))
      {
        if (!timer_->isActive ()) timer_->start (int (qMin (at - now + 1000, qint64 (40 * 60 * 1000))));
        return;
      }
    query (queue_.takeFirst ());
  }

  void PskValidate::query (QString const& call)
  {
    QUrl url {"https://retrieve.pskreporter.info/query"};
    QUrlQuery q;
    q.addQueryItem ("senderCallsign", call);
    q.addQueryItem ("flowStartSeconds", "-900");   // ultimi 15 minuti
    q.addQueryItem ("rronly", "1");
    q.addQueryItem ("noactive", "1");
    q.addQueryItem ("appcontact", "ic8tem@gmail.com");
    url.setQuery (q);
    QNetworkRequest req {url};
    req.setHeader (QNetworkRequest::UserAgentHeader, "NBMODES-IC8TEM");
    busy_ = true;
    lastFetch_ = QDateTime::currentMSecsSinceEpoch ();
    pskNoteRequest (lastFetch_);   // IC8TEM-Claude (5/12, filtro a priori): limite condiviso
    auto * reply = nam_->get (req);
    connect (reply, &QNetworkReply::finished, this, [this, reply, call] {
      busy_ = false;
      reply->deleteLater ();
      pending_.remove (call);
      if (reply->error () != QNetworkReply::NoError)
        {
          LOG_WARN (QString {"PSK #9 (%1): %2"}.arg (call, reply->errorString ()));
          if (reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt () == 429)
            {
              pskNoteRateLimited (QDateTime::currentMSecsSinceEpoch ());   // IC8TEM-Claude (5/12, revisione)
              throttleMs_ = qMin (throttleMs_ * 2, THROTTLE_MAX);
              LOG_INFO ("PSK #9: troppe richieste, prossima fra " << throttleMs_ / 60000 << " minuti");
              // rimetti il call in coda: verra' ritentato quando il throttle si libera
              if (!pending_.contains (call)) {queue_.prepend (call); pending_.insert (call);}
            }
          pump ();
          return;
        }
      throttleMs_ = THROTTLE_MIN;
      pskNoteAnswerOk ();
      auto const n = countReports (reply->readAll ());
      bool const active = n > 0;
      cacheAt_[call] = QDateTime::currentMSecsSinceEpoch ();
      if (active) pskValidated ().insert (call);
      LOG_INFO (QString {"PSK #9: %1 %2 (%3 report negli ultimi 15 min)"}
                .arg (call, active ? "confermato attivo" : "nessuna conferma").arg (n));
      Q_EMIT validated (call, active);
      pump ();                          // passa al prossimo in coda
    });
  }
}
