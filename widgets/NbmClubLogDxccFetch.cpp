// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 34 seguito): vedi NbmClubLogDxccFetch.hpp
#include "widgets/NbmClubLogDxccFetch.hpp"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QSettings>
#include <QTimer>
#include <QUrl>

#include "Logger.hpp"
#include "widgets/NbmRedact.hpp"

#include "moc_NbmClubLogDxccFetch.cpp"

namespace nbm
{
  ClubLogDxccFetch::ClubLogDxccFetch (QNetworkAccessManager * nam, QString const& cacheFile, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
    , cacheFile_ {cacheFile}
    , timer_ {new QTimer {this}}
  {
    timer_->setSingleShot (true);
    connect (timer_, &QTimer::timeout, this, [this] {start (false);});
  }

  void ClubLogDxccFetch::log (QString const& line) const
  {
    auto const clean = redactSecrets (line, secrets_);
    if (log_) log_ (clean);
    else LOG_INFO (clean.toStdString ());
  }

  QString ClubLogDxccFetch::fingerprint (Credentials const& c, QString const& call) const
  {
    // impronta a senso unico, troncata: serve solo a dire «sono le stesse credenziali di prima»
    return QString::fromLatin1 (QCryptographicHash::hash ((c.email + '|' + c.password + '|' + c.apiKey + '|' + c.token
                                                           + '|' + call).toUtf8 (), QCryptographicHash::Sha256)
                                .toHex ().left (16));
  }

  void ClubLogDxccFetch::loadState ()
  {
    if (!store_) return;
    stopFp_ = store_->value ("NBM/ClubLogDxcc/StopFp").toString ();
    sched_.notBeforeMs = qMax (sched_.notBeforeMs, store_->value ("NBM/ClubLogDxcc/NotBefore", 0).toLongLong ());
    sched_.failures = qMax (sched_.failures, store_->value ("NBM/ClubLogDxcc/Failures", 0).toInt ());
    sched_.lastAttemptMs = qMax (sched_.lastAttemptMs, store_->value ("NBM/ClubLogDxcc/LastAttempt", 0).toLongLong ());
    if (!stopFp_.isEmpty ())
      {
        auto const c = creds_ ? creds_ () : Credentials {};
        sched_.stopped = fingerprint (c, call_ ? call_ ().trimmed ().toUpper () : QString {}) == stopFp_;
        if (!sched_.stopped) stopFp_.clear ();   // credenziali cambiate da allora
      }
  }

  void ClubLogDxccFetch::saveState ()
  {
    if (!store_) return;
    auto put = [this] (char const * key, QVariant const& v, bool keep) {
        if (keep) store_->setValue (key, v);
        else store_->remove (key);
      };
    put ("NBM/ClubLogDxcc/StopFp", stopFp_, sched_.stopped && !stopFp_.isEmpty ());
    put ("NBM/ClubLogDxcc/NotBefore", sched_.notBeforeMs, sched_.notBeforeMs > 0);
    put ("NBM/ClubLogDxcc/Failures", sched_.failures, sched_.failures > 0);
    // IC8TEM-Claude (11/12, seconda revisione): anche l'ultima richiesta partita, se no un riavvio con la cache non
    // salvata (o chiuso a richiesta in viaggio) ne rifaceva una subito, sotto i 30 minuti
    put ("NBM/ClubLogDxcc/LastAttempt", sched_.lastAttemptMs, sched_.lastAttemptMs > 0);
  }

  void ClubLogDxccFetch::callMaybeChanged ()
  {
    if (!on_ || busy_) return;
    QString const call = call_ ? call_ ().trimmed ().toUpper () : QString {};
    if (call == loadedCall_) return;
    log (QStringLiteral ("CLUB LOG DXCC: nominativo cambiato, tabella ricaricata"));
    // IC8TEM-Claude (11/12, seconda revisione): si tiene l'ultima richiesta partita: cambiare nominativo (anche
    // avanti e indietro) non fa partire richieste sotto i 30 minuti
    auto const last = sched_.lastAttemptMs;
    sched_ = clublog::Schedule {};
    sched_.lastAttemptMs = last;
    startupPending_ = true;
    loadCache ();
    loadState ();
    clublog::clampToNow (sched_, QDateTime::currentMSecsSinceEpoch ());
    arm ();
  }

  void ClubLogDxccFetch::setEnabled (bool on)
  {
    if (on == on_) return;
    on_ = on;
    if (!on)
      {
        timer_->stop ();
        clublog::current ().clear ();   // spento: gli avvisi tornano al solo log locale
        return;
      }
    startupPending_ = true;
    loadCache ();
    loadState ();
    clublog::clampToNow (sched_, QDateTime::currentMSecsSinceEpoch ());
    arm ();
  }

  void ClubLogDxccFetch::loadCache ()
  {
    QString const call = call_ ? call_ ().trimmed ().toUpper () : QString {};
    loadedCall_ = call;
    QFile f {cacheFile_};
    clublog::Chart chart;
    if (!call.isEmpty () && f.open (QIODevice::ReadOnly) && clublog::deserialize (f.read (1 << 20), call, chart))
      {
        clublog::current () = chart;
        sched_.lastSuccessMs = chart.fetchedMs;
        sched_.lastAttemptMs = qMax (sched_.lastAttemptMs, chart.fetchedMs);
        log (QStringLiteral ("CLUB LOG DXCC: cache del %1 UTC, %2 entita' lavorate, %3 confermate")
             .arg (QDateTime::fromMSecsSinceEpoch (chart.fetchedMs, Qt::UTC).toString ("yyyy-MM-dd HH:mm"))
             .arg (chart.workedCount ()).arg (chart.confirmedCount ()));
      }
    else clublog::current ().clear ();
  }

  bool ClubLogDxccFetch::saveCache (clublog::Chart const& chart)
  {
    QSaveFile f {cacheFile_};
    if (!f.open (QIODevice::WriteOnly)) return false;
    f.write (clublog::serialize (chart));
    return f.commit ();
  }

  void ClubLogDxccFetch::arm ()
  {
    if (!on_) return;
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    clublog::clampToNow (sched_, now);
    auto wait = clublog::waitBeforeFetch (sched_, now, startupPending_);
    if (wait < 0) {timer_->stop (); return;}
    if (startupPending_) wait = qMax<qint64> (wait, startupDelayMs_);
    timer_->start (int (qBound<qint64> (0, wait, 24LL * 3600 * 1000)));
  }

  void ClubLogDxccFetch::credentialsChanged ()
  {
    // IC8TEM-Claude (revisione): il fermo si toglie solo se le credenziali sono davvero diverse da quelle rifiutate
    auto const c = creds_ ? creds_ () : Credentials {};
    if (sched_.stopped && !stopFp_.isEmpty ()
        && fingerprint (c, call_ ? call_ ().trimmed ().toUpper () : QString {}) == stopFp_) return;
    sched_.stopped = false;
    sched_.notBeforeMs = 0;
    sched_.failures = 0;
    stopFp_.clear ();
    saveState ();
    lastError_.clear ();
    if (on_) arm ();
  }

  bool ClubLogDxccFetch::fetchNow ()
  {
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    if (busy_) return false;
    clublog::clampToNow (sched_, now);
    if (!clublog::manualAllowed (sched_, now))
      {
        lastError_ = sched_.stopped ? tr ("credentials refused by Club Log: check them")
                                    : tr ("wait a few minutes before downloading again");
        return false;
      }
    start (true);
    return busy_;
  }

  void ClubLogDxccFetch::start (bool manual)
  {
    if (busy_ || (!on_ && !manual)) return;
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    // il timer puo' scattare in anticipo (PC in sospensione, orologio cambiato): si ricontrolla
    if (!manual && clublog::waitBeforeFetch (sched_, now, startupPending_) != 0) {arm (); return;}
    QString const call = call_ ? call_ ().trimmed ().toUpper () : QString {};
    auto const c = creds_ ? creds_ () : Credentials {};
    if (base_.trimmed ().isEmpty ())
      {
        // --test-mode senza server finto: nessuna richiesta
        if (lastError_.isEmpty ()) log (QStringLiteral ("CLUB LOG DXCC: nessun server (modo di prova), non scaricato"));
        lastError_ = tr ("no server in test mode");
        startupPending_ = false;
        sched_.lastAttemptMs = now;
        arm ();
        return;
      }
    if (call.isEmpty () || !c.complete ())
      {
        auto const why = call.isEmpty () ? tr ("my call is not set") : tr ("Club Log credentials missing");
        // una riga sola nel registro, non una ogni 30 minuti
        if (why != lastError_) log (QStringLiteral ("CLUB LOG DXCC: non scaricato (%1)").arg (call.isEmpty () ? "nominativo mancante" : "credenziali mancanti"));
        lastError_ = why;
        startupPending_ = false;
        sched_.lastAttemptMs = now;   // nessuna richiesta, ma niente giri a vuoto: si riprova fra 30 minuti
        arm ();
        return;
      }
    secrets_ = QStringList {c.email, c.password, c.apiKey, c.token};
    auto b = base_.trimmed ();
    while (b.endsWith ('/')) b.chop (1);
    QNetworkRequest req;
    if (!c.token.isEmpty ())
      {
        req.setUrl (QUrl {b + QStringLiteral ("/api/v1/logs/") + QString::fromLatin1 (QUrl::toPercentEncoding (call))
                          + QStringLiteral ("/dxcc-matrix?date=0&mode=0")});
        req.setRawHeader ("Authorization", "Bearer " + c.token.toUtf8 ());
      }
    else
      req.setUrl (QUrl::fromEncoded (b.toUtf8 () + "/json_dxccchart.php?"
                                     + formEncode ({{"call", call}, {"api", c.apiKey}, {"email", c.email},
                                                    {"password", c.password}, {"mode", "0"}})));
    // Club Log chiede un User-Agent che finisce con il nominativo fra parentesi
    auto const version = QCoreApplication::applicationVersion ();
    req.setRawHeader ("User-Agent", QStringLiteral ("NBMODES-IC8TEM/%1 (%2)")
                      .arg (version.isEmpty () ? QStringLiteral ("1") : version, call).toUtf8 ());
    req.setTransferTimeout (60000);
    busy_ = true;
    startupPending_ = false;
    sched_.lastAttemptMs = now;
    saveState ();
    log (QStringLiteral ("CLUB LOG DXCC: richiesta dello stato DXCC di %1 (%2)")
         .arg (call, c.token.isEmpty () ? QStringLiteral ("json_dxccchart") : QStringLiteral ("API v1")));
    auto * reply = nam_->get (req);
    auto const fp = fingerprint (c, call);
    connect (reply, &QNetworkReply::finished, this, [this, reply, call, fp] {
        reply->deleteLater ();
        busy_ = false;
        auto const now = QDateTime::currentMSecsSinceEpoch ();
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        bool const netErr = reply->error () != QNetworkReply::NoError && http == 0;
        auto const body = reply->read (4 << 20);   // la tabella vera e' di poche decine di KB
        qint64 retryAfter = reply->rawHeader ("Retry-After").trimmed ().toLongLong ();
        clublog::Chart chart;
        chart.call = call;
        chart.fetchedMs = now;
        QString perr;
        bool ok = !netErr && http == 200 && clublog::parse (body, chart, &perr);
        if (ok)
          {
            clublog::applyReply (sched_, 200, false, now);
            stopFp_.clear ();
            saveState ();
            if (on_ && call == (call_ ? call_ ().trimmed ().toUpper () : QString {}))
              {
                clublog::current () = chart;
                loadedCall_ = call;
              }
            bool const saved = saveCache (chart);
            lastError_.clear ();
            log (QStringLiteral ("CLUB LOG DXCC: ok (HTTP 200), %1 entita' lavorate, %2 confermate%3")
                 .arg (chart.workedCount ()).arg (chart.confirmedCount ())
                 .arg (saved ? QString {} : QStringLiteral (", cache NON salvata")));
          }
        else
          {
            auto const outcome = (http == 200)
              ? clublog::applyReply (sched_, 500, false, now)        // 200 ma risposta non riconosciuta: si riprova
              : clublog::applyReply (sched_, http, netErr, now, retryAfter);
            if (outcome == clublog::Outcome::Stop) stopFp_ = fp;
            saveState ();
            if (netErr) lastError_ = tr ("network error %1").arg (int (reply->error ()));
            else if (http == 200) lastError_ = tr ("reply not understood (%1)").arg (perr);
            else if (outcome == clublog::Outcome::Stop) lastError_ = tr ("refused by Club Log (HTTP %1): check the credentials").arg (http);
            else lastError_ = tr ("HTTP %1").arg (http);
            // prima si tolgono i segreti, poi si taglia (un segreto a cavallo del taglio uscirebbe a meta')
            auto const snippet = redactSecrets (QString::fromUtf8 (body.left (64 * 1024)), secrets_).simplified ().left (160);
            log (QStringLiteral ("CLUB LOG DXCC: non riuscito (HTTP %1%2) %3 %4")
                 .arg (http).arg (netErr ? QStringLiteral (", errore di rete %1").arg (int (reply->error ())) : QString {})
                 .arg (outcome == clublog::Outcome::Stop ? QStringLiteral ("[fermo fino a nuove credenziali]")
                                                         : QStringLiteral ("[nuovo tentativo fra almeno 30 minuti]"))
                 .arg (snippet));
          }
        Q_EMIT updated (ok, ok ? QString {} : lastError_);
        arm ();
      });
  }

  QString ClubLogDxccFetch::statusText () const
  {
    auto const& chart = clublog::current ();
    QString s;
    if (busy_) s = tr ("Downloading…");
    else if (chart.fetchedMs > 0)
      s = tr ("Last download: %1 UTC — %2 DXCC worked, %3 confirmed")
        .arg (QDateTime::fromMSecsSinceEpoch (chart.fetchedMs, Qt::UTC).toString ("yyyy-MM-dd HH:mm"))
        .arg (chart.workedCount ()).arg (chart.confirmedCount ());
    else s = tr ("Never downloaded");
    if (!lastError_.isEmpty ()) s += '\n' + tr ("Last attempt: %1").arg (lastError_);
    return s;
  }
}
