// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmPskHeard.hpp"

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

namespace nbm
{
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

  // IC8TEM-Claude (5/12, filtro a priori): limite condiviso fra le richieste PSKReporter
  namespace {qint64 lastPskRequestMs = 0;}
  qint64 pskLastRequestMs () {return lastPskRequestMs;}
  void pskNoteRequest (qint64 nowMs) {lastPskRequestMs = nowMs;}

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
          }
      }
    return out;
  }

  PskHeard::PskHeard (QNetworkAccessManager * nam, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
    , timer_ {new QTimer {this}}
  {
    timer_->setInterval (10 * 60 * 1000);   // (30/11) ogni 5 min PSKReporter rispondeva «Too Many Requests»
    connect (timer_, &QTimer::timeout, this, &PskHeard::fetch);
  }

  void PskHeard::setMyCall (QString const& call)
  {
    auto const c = call.trimmed ().toUpper ();
    if (c == call_) return;
    call_ = c;
    pskHeardMe ().clear ();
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
        pskHeardMe ().clear ();
        Q_EMIT updated (0);
      }
  }

  void PskHeard::fetch ()
  {
    if (busy_ || call_.isEmpty () || !nam_) return;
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
    connect (reply, &QNetworkReply::finished, this, [this, reply] {
      busy_ = false;
      reply->deleteLater ();
      if (reply->error () != QNetworkReply::NoError)
        {
          LOG_WARN (QString {"PSKReporter (chi mi riceve): %1"}.arg (reply->errorString ()));
          // troppe richieste (anche da altri programmi sullo stesso collegamento): si rallenta fino a 40 minuti
          if (reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt () == 429)
            {
              timer_->setInterval (qMin (timer_->interval () * 2, 40 * 60 * 1000));
              LOG_INFO ("PSKReporter: prossima richiesta fra " << timer_->interval () / 60000 << " minuti");
            }
          return;
        }
      timer_->setInterval (10 * 60 * 1000);
      auto const heard = parsePskReceivers (reply->readAll ());
      pskHeardMe () = heard;
      LOG_INFO (QString {"PSKReporter: %1 stazioni mi hanno ricevuto negli ultimi 30 minuti"}.arg (heard.size ()));
      Q_EMIT updated (heard.size ());
    });
  }
}
