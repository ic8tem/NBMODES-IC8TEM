// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmPskHeard.hpp"
#include "NbmLocatorVote.hpp"
#include "nbm_heard_list.hpp"

#include <QDateTime>
#include <QHash>

#include <QDateTime>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QXmlStreamReader>

#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  QHash<QString, qint64>& pskHeardLive ()
  {
    static QHash<QString, qint64> live;
    return live;
  }

  void pskHeardAddLive (QString const& call, qint64 nowMs)
  {
    if (call.isEmpty ()) return;
    pskHeardLive ().insert (call, nowMs);
    pskHeardMe ().insert (call);
  }

  QSet<QString>& pskHeardMe ()
  {
    static QSet<QString> heard;
    return heard;
  }

  char& decodeSourceMark ()
  {
    static char mark = 0;   // 0 = nessuna, 'W' = WSJT-X, 'M' = MSHV (doppia passata MSK144)
    return mark;
  }

  QString& decodePingMark ()
  {
    static QString mark;   // IC8TEM-Claude (11/12, voce 178)
    return mark;
  }

  // IC8TEM-Claude (5/12, filtro a priori): limite condiviso fra le richieste PSKReporter
  namespace {qint64 lastPskRequestMs = 0; qint64 pskBackoffUntil = 0; qint64 pskBackoffStep = 0;}
  qint64 pskLastRequestMs () {return lastPskRequestMs;}
  void pskNoteRequest (qint64 nowMs) {lastPskRequestMs = nowMs;}
  qint64 pskBackoffUntilMs () {return pskBackoffUntil;}

  bool pskMayRequest (qint64 nowMs, qint64 gapMs, qint64 * retryAtMs)
  {
    qint64 at = 0;
    if (lastPskRequestMs) at = lastPskRequestMs + gapMs;
    at = qMax (at, pskBackoffUntil);
    if (retryAtMs) *retryAtMs = at;
    return nowMs >= at;
  }

  void pskNoteRateLimited (qint64 nowMs)
  {
    pskBackoffStep = qBound (qint64 (5 * 60 * 1000), pskBackoffStep * 2, qint64 (40 * 60 * 1000));
    pskBackoffUntil = nowMs + pskBackoffStep;
    LOG_INFO ("PSKReporter: troppe richieste, tutte le funzioni PSKReporter aspettano " << pskBackoffStep / 60000 << " minuti");
  }

  void pskNoteAnswerOk ()
  {
    pskBackoffStep = 0;
  }

  QSet<QString> parsePskReceivers (QByteArray const& xml)
  {
    QSet<QString> out;
    QXmlStreamReader r {xml};
    while (!r.atEnd ())
      {
        if (r.readNext () == QXmlStreamReader::StartElement && r.name () == QLatin1String ("receptionReport"))
          {
            auto const call = r.attributes ().value ("receiverCallsign").toString ().trimmed ().toUpper ();
            if (!call.isEmpty ()) out.insert (call);
            // IC8TEM-Claude (8/12, Attivita' del mercoledi'): il locatore dichiarato dal ricevitore, terza fonte del confronto
            auto const loc = r.attributes ().value ("receiverLocator").toString ();
            if (!call.isEmpty () && !loc.isEmpty ()) locatorVote ().note (LocatorVote::Psk, call, loc);
          }
      }
    return out;
  }

  PskHeard::PskHeard (QNetworkAccessManager * nam, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
    , timer_ {new QTimer {this}}
    , retry_ {new QTimer {this}}
  {
    timer_->setInterval (10 * 60 * 1000);   // (30/11) ogni 5 min PSKReporter rispondeva «Too Many Requests»
    connect (timer_, &QTimer::timeout, this, &PskHeard::fetch);
    retry_->setSingleShot (true);
    connect (retry_, &QTimer::timeout, this, &PskHeard::fetch);
  }

  void PskHeard::setMyCall (QString const& call)
  {
    auto const c = call.trimmed ().toUpper ();
    if (c == call_) return;
    call_ = c;
    pskHeardMe ().clear ();
    heard::storeReset (c);   // IC8TEM-Claude (18/12, voce 503): le ricezioni dell'altro nominativo non valgono piu'
  }

  void PskHeard::setEnabled (bool on)
  {
    if (on == timer_->isActive ()) return;
    if (on)
      {
        timer_->start ();
        QTimer::singleShot (20 * 1000, this, &PskHeard::fetch);
      }
    else
      {
        timer_->stop ();
        retry_->stop ();
        pskHeardMe ().clear ();
        Q_EMIT updated (0);
      }
  }

  void PskHeard::fetch ()
  {
    if (busy_ || call_.isEmpty () || !nam_ || !timer_->isActive ()) return;
    // IC8TEM-Claude (18/12, voce 503): niente richieste di rete nelle prove (--test-mode), come la G7; i dati finti
    // per le foto li mette NBM_HEARD_DEMO (mainwindow_nbmheard.cpp)
    if (QStandardPaths::isTestModeEnabled ()) return;
    // IC8TEM-Claude (5/12, filtro a priori, revisione): mai a ridosso di un'altra richiesta PSKReporter del programma
    {
      qint64 const now = QDateTime::currentMSecsSinceEpoch ();
      qint64 at = 0;
      if (!pskMayRequest (now, kPskMinGapMs, &at))
        {
          retry_->start (int (qMin (at - now + 1000, qint64 (40 * 60 * 1000))));
          return;
        }
    }
    QUrl url {"https://retrieve.pskreporter.info/query"};
    QUrlQuery q;
    q.addQueryItem ("senderCallsign", call_);
    q.addQueryItem ("flowStartSeconds", "-1800");
    q.addQueryItem ("rronly", "1");
    q.addQueryItem ("noactive", "1");
    q.addQueryItem ("appcontact", "ic8tem@gmail.com");
    url.setQuery (q);
    QNetworkRequest req {url};
    pskNoteRequest (QDateTime::currentMSecsSinceEpoch ());   // IC8TEM-Claude (5/12, filtro a priori)
    req.setHeader (QNetworkRequest::UserAgentHeader, "NBMODES-IC8TEM");
    busy_ = true;
    auto * reply = nam_->get (req);
    connect (reply, &QNetworkReply::finished, this, [this, reply, asked = call_] {
      busy_ = false;
      reply->deleteLater ();
      if (reply->error () != QNetworkReply::NoError)
        {
          LOG_WARN (QString {"PSKReporter (chi mi riceve): %1"}.arg (reply->errorString ()));
          // troppe richieste (anche da altri programmi sullo stesso collegamento): si rallenta fino a 40 minuti
          if (reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt () == 429)
            {
              pskNoteRateLimited (QDateTime::currentMSecsSinceEpoch ());   // IC8TEM-Claude (5/12, revisione)
              timer_->setInterval (qMin (timer_->interval () * 2, 40 * 60 * 1000));
              LOG_INFO ("PSKReporter: prossima richiesta fra " << timer_->interval () / 60000 << " minuti");
            }
          return;
        }
      timer_->setInterval (10 * 60 * 1000);
      pskNoteAnswerOk ();
      auto const xml = reply->readAll ();
      auto const heard = parsePskReceivers (xml);
      // IC8TEM-Claude (18/12, voce 503, IU1DOF): la stessa risposta, con SNR, locatore e ora, per l'elenco «Chi mi riceve»
      // della vista compatta e della sua finestra (nessuna richiesta in piu')
      heard::storeSet (heard::parse (xml), QDateTime::currentSecsSinceEpoch (), asked);
      pskHeardMe () = heard;
      // IC8TEM-Claude (8/12): restano quelli visti dal cluster DM4X negli ultimi 30 minuti
      {
        qint64 const now = QDateTime::currentMSecsSinceEpoch ();
        for (auto it = pskHeardLive ().begin (); it != pskHeardLive ().end (); )
          if (now - it.value () > 30 * 60 * 1000) it = pskHeardLive ().erase (it);
          else {pskHeardMe ().insert (it.key ()); ++it;}
      }
      LOG_INFO (QString {"PSKReporter: %1 stazioni mi hanno ricevuto negli ultimi 30 minuti"}.arg (heard.size ()));
      Q_EMIT updated (heard.size ());
    });
  }
}
