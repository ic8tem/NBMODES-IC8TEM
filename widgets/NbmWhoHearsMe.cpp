// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmWhoHearsMe.hpp"
#include <QHash>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSet>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QXmlStreamReader>
#include <algorithm>
#include <cmath>
#include "Logger.hpp"
#include "widgets/NbmPskHeard.hpp"
#include "widgets/nbm_heard_list.hpp"
#include "moc_NbmWhoHearsMe.cpp"

namespace nbm
{
  WhoHearsMe::WhoHearsMe (QNetworkAccessManager * nam, QObject * parent) : QObject {parent}, nam_ {nam} {}

  QVector<WhoHearsMe::Report> WhoHearsMe::parse (QByteArray const& xml)
  {
    QVector<Report> out;
    QXmlStreamReader r {xml};
    while (!r.atEnd ())
      {
        if (r.readNext () != QXmlStreamReader::StartElement || r.name () != QLatin1String ("receptionReport")) continue;
        auto const a = r.attributes ();
        Report x;
        x.rxCall = a.value ("receiverCallsign").toString ().toUpper ();
        x.rxGrid = a.value ("receiverLocator").toString ().left (6).toUpper ();
        x.mode = a.value ("mode").toString ();
        x.snr = a.value ("sNR").toInt ();
        x.freq = a.value ("frequency").toLongLong ();
        x.t = a.value ("flowStartSeconds").toLongLong ();
        if (!x.rxCall.isEmpty ()) out.append (x);
      }
    return out;
  }

  void WhoHearsMe::fetch (QString const& myCall)
  {
    auto const now = QDateTime::currentDateTimeUtc ();
    if (myCall.isEmpty () || (asked_.isValid () && asked_.secsTo (now) < 300)) return;
    if (QStandardPaths::isTestModeEnabled ()) return;   // IC8TEM-Claude (18/12, voce 503): niente rete nelle prove
    // IC8TEM-Claude (5/12, filtro a priori, revisione): limite comune a tutte le richieste PSKReporter del programma
    // (prima «Chi mi sente» non lo segnava ne' lo guardava): se e' troppo presto si riprova appena si puo'
    {
      qint64 const nowMs = QDateTime::currentMSecsSinceEpoch ();
      qint64 at = 0;
      if (!pskMayRequest (nowMs, kPskMinGapMs, &at))
        {
          retryCall_ = myCall;
          if (!retryArmed_)
            {
              retryArmed_ = true;
              QTimer::singleShot (int (qMin (at - nowMs + 1000, qint64 (40 * 60 * 1000))), this, [this] {
                  retryArmed_ = false;
                  fetch (retryCall_);
                });
            }
          return;
        }
      pskNoteRequest (nowMs);
    }
    asked_ = now;
    QUrl url {"https://retrieve.pskreporter.info/query"};
    QUrlQuery q;
    q.addQueryItem ("senderCallsign", myCall.toUpper ());
    q.addQueryItem ("flowStartSeconds", "-1800");
    q.addQueryItem ("rronly", "1");
    q.addQueryItem ("appcontact", "NBMODES-IC8TEM");
    url.setQuery (q);
    QNetworkRequest req {url};
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    auto * reply = nam_->get (req);
    connect (reply, &QNetworkReply::finished, this, [this, reply, asked = myCall.toUpper ()] {
        reply->deleteLater ();
        if (reply->error () != QNetworkReply::NoError)
          {
            LOG_INFO ("CHI MI SENTE: PSK Reporter non risponde: " << reply->errorString ().toStdString ());
            if (reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt () == 429)
              pskNoteRateLimited (QDateTime::currentMSecsSinceEpoch ());   // IC8TEM-Claude (5/12, revisione)
            return;
          }
        pskNoteAnswerOk ();
        auto const xml = reply->readAll ();
        reports_ = parse (xml);
        heard::storeSet (heard::parse (xml), QDateTime::currentSecsSinceEpoch (), asked);   // IC8TEM-Claude (18/12, voce 503)
        for (auto& x : reports_) if (bandOf) x.band = bandOf (x.freq);
        updated_ = QDateTime::currentDateTimeUtc ();
        LOG_INFO ("CHI MI SENTE: " << reports_.size () << " rapporti dell'ultima mezz'ora da PSK Reporter");
        Q_EMIT changed ();
      });
  }

  QStringList WhoHearsMe::bands () const
  {
    QStringList b;
    for (auto const& x : reports_) if (!x.band.isEmpty () && !b.contains (x.band)) b << x.band;
    return b;
  }

  QVector<WhoHearsMe::Row> WhoHearsMe::rows (QString const& band) const
  {
    struct Acc {QSet<QString> calls; int maxKm {0}; double snr {0}; int n {0}; double sx {0}, sy {0};};
    QHash<QString, Acc> by;
    for (auto const& x : reports_)
      {
        if (!band.isEmpty () && x.band != band) continue;
        auto const country = countryOf ? countryOf (x.rxCall) : QString {};
        auto& a = by[country.isEmpty () ? QStringLiteral ("?") : country];
        a.calls.insert (x.rxCall);
        a.snr += x.snr; ++a.n;
        int km = 0, az = 0;
        if (distance && distance (x.rxGrid, &km, &az))
          {
            a.maxKm = std::max (a.maxKm, km);
            a.sx += std::cos (az * M_PI / 180); a.sy += std::sin (az * M_PI / 180);
          }
      }
    QVector<Row> out;
    for (auto it = by.cbegin (); it != by.cend (); ++it)
      {
        Row r;
        r.country = it.key ();
        r.stations = it->calls.size ();
        r.maxKm = it->maxKm;
        r.snrMean = it->n ? it->snr / it->n : 0;
        r.az = (int (std::lround (std::atan2 (it->sy, it->sx) * 180 / M_PI)) + 360) % 360;
        out.append (r);
      }
    std::sort (out.begin (), out.end (), [] (Row const& a, Row const& b) {return a.stations > b.stations;});
    return out;
  }
}
