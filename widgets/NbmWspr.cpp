// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmWspr.hpp"

#include <QFile>
#include <QRegularExpression>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QTextStream>
#include <QUrl>
#include <QUrlQuery>

#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  WsprMemory::WsprMemory (QString const& path)
    : path_ {path}
  {
    if (path_.isEmpty ()) return;
    QFile f {path_};
    if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return;
    QTextStream in {&f};
    // righe: G <banda> <quadrato> | E <banda> <entita'> | R <banda> <km>
    while (!in.atEnd ())
      {
        auto const line = in.readLine ();
        auto const kind = line.section (' ', 0, 0);
        auto const band = line.section (' ', 1, 1);
        auto const value = line.section (' ', 2);
        if (band.isEmpty () || value.isEmpty ()) continue;
        if (kind == "G") grids_[band].insert (value);
        else if (kind == "E") entities_[band].insert (value);
        else if (kind == "R") record_[band] = value.toInt ();
      }
  }

  WsprClass WsprMemory::classify (QString const& rawBand, QString const& call, QString const& rawGrid,
                                  QString const& entity, int km)
  {
    auto const band = rawBand.toUpper ();
    auto const grid = rawGrid.left (4).toUpper ();
    auto result = WsprClass::Normal;
    bool const firstThisSession = !session_[band].contains (call);
    session_[band].insert (call);
    if (!entity.isEmpty () && !entities_[band].contains (entity))
      {
        entities_[band].insert (entity);
        dirty_ = true;
        result = WsprClass::NewDxcc;
      }
    if (grid.size () == 4 && !grids_[band].contains (grid))
      {
        grids_[band].insert (grid);
        dirty_ = true;
        if (result == WsprClass::Normal) result = WsprClass::NewGrid;
      }
    if (km > record_.value (band, 0))
      {
        bool const hadRecord = record_.contains (band);
        record_[band] = km;
        dirty_ = true;
        if (result == WsprClass::Normal && hadRecord) result = WsprClass::Record;
      }
    if (result == WsprClass::Normal && !firstThisSession) result = WsprClass::Heard;
    return result;
  }

  void WsprMemory::save () const
  {
    if (path_.isEmpty () || !dirty_) return;
    QSaveFile f {path_};
    if (!f.open (QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out {&f};
    for (auto it = grids_.cbegin (); it != grids_.cend (); ++it)
      for (auto const& g : it.value ()) out << "G " << it.key () << ' ' << g << '\n';
    for (auto it = entities_.cbegin (); it != entities_.cend (); ++it)
      for (auto const& e : it.value ()) out << "E " << it.key () << ' ' << e << '\n';
    for (auto it = record_.cbegin (); it != record_.cend (); ++it)
      out << "R " << it.key () << ' ' << it.value () << '\n';
    out.flush ();
    f.commit ();
  }

  int WsprMemory::seed (QString const& allWspr, std::function<QString (double)> const& bandOf,
                        std::function<QString (QString const&)> const& entityOf)
  {
    QFile f {allWspr};
    if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return 0;
    qint64 const keep = 20 * 1024 * 1024;
    if (f.size () > keep) {f.seek (f.size () - keep); f.readLine ();}
    static QRegularExpression const gridRe {"^[A-R]{2}[0-9]{2}([A-X]{2})?$"};
    QHash<QString, QString> entityCache;
    int n = 0;
    while (!f.atEnd ())
      {
        auto const t = QString::fromLatin1 (f.readLine ()).split (' ', Qt::SkipEmptyParts);
        // yymmdd hhmm snr dt freq call grid dBm ...
        if (t.size () < 8) continue;
        bool ok = false;
        double const mhz = t[4].toDouble (&ok);
        if (!ok) continue;
        auto const band = bandOf (mhz).toUpper ();
        if (band.isEmpty ()) continue;
        auto call = t[5];
        call.remove ('<').remove ('>');
        auto const grid = t[6].toUpper ();
        if (gridRe.match (grid).hasMatch ()) grids_[band].insert (grid.left (4));
        if (!entityCache.contains (call)) entityCache.insert (call, entityOf (call));
        auto const e = entityCache.value (call);
        if (!e.isEmpty ()) entities_[band].insert (e);
        ++n;
      }
    dirty_ = true;
    save ();
    return n;
  }

  QList<WsprReport> parseWsprLive (QByteArray const& tsv)
  {
    QList<WsprReport> out;
    for (auto const& raw : tsv.split ('\n'))
      {
        auto const cols = QString::fromUtf8 (raw).split ('\t');
        if (cols.size () < 7) continue;
        WsprReport r;
        r.time = QDateTime::fromString (cols[0], "yyyy-MM-dd HH:mm:ss");
        r.time.setTimeSpec (Qt::UTC);
        r.receiver = cols[1].trimmed ().toUpper ();
        r.grid = cols[2].trimmed ().toUpper ();
        r.snr = cols[3].toInt ();
        r.km = cols[4].toInt ();
        r.az = cols[5].toInt ();
        r.drift = cols[6].toInt ();
        if (r.time.isValid () && !r.receiver.isEmpty ()) out << r;
      }
    return out;
  }

  WsprHeard::WsprHeard (QNetworkAccessManager * nam, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
  {
  }

  void WsprHeard::fetch (QString const& myCall)
  {
    auto const call = myCall.trimmed ().toUpper ();
    if (busy_ || !nam_ || call.isEmpty ()) return;
    static QRegularExpression const ok {"^[A-Z0-9/]+$"};
    if (!ok.match (call).hasMatch ()) return;
    QUrl url {"https://db1.wspr.live/"};
    QUrlQuery q;
    q.addQueryItem ("query", QString {
        "SELECT time, rx_sign, rx_loc, snr, distance, azimuth, drift FROM wspr.rx "
        "WHERE tx_sign = '%1' AND time > now() - INTERVAL 2 HOUR "
        "ORDER BY time DESC, distance DESC LIMIT 60 FORMAT TabSeparated"}.arg (call));
    url.setQuery (q);
    QNetworkRequest req {url};
    req.setHeader (QNetworkRequest::UserAgentHeader, "NBMODES-IC8TEM");
    busy_ = true;
    auto * reply = nam_->get (req);
    connect (reply, &QNetworkReply::finished, this, [this, reply] {
        busy_ = false;
        reply->deleteLater ();
        if (reply->error () != QNetworkReply::NoError)
          {
            LOG_WARN ("WSPRnet (chi mi ha ricevuto): " << reply->errorString ());
            return;
          }
        reports_ = parseWsprLive (reply->readAll ());
        LOG_INFO ("WSPRnet: " << reports_.size () << " ricezioni dei miei segnali nelle ultime 2 ore");
        Q_EMIT updated ();
      });
  }
}
