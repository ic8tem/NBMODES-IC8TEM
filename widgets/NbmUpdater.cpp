// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmUpdater.hpp"
#include "NbmKeychain.hpp"
#include "NbmVersionCompare.hpp"
#include "Logger.hpp"
#include "nbm_variant.h"   // voce 29: NBM_SVILUPPO

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#ifdef Q_OS_WIN
#include <windows.h>
#include <tlhelp32.h>
#endif

namespace
{
  char const * const kRepoApi = "https://api.github.com/repos/ic8tem/NBMODES-IC8TEM/releases?per_page=30";
  char const * const kKeyService = "NBMODES-IC8TEM/GitHub";
  char const * const kKeyAccount = "aggiornamenti";
  QByteArray const kMagic {"NBMPKG1\n"};
  int const kCheckEveryMs = 30 * 60 * 1000;        // controllo normale
  int const kRetryAfterErrorMs = 60 * 60 * 1000;   // dopo un errore di rete (V2)
  // testi tradotti nello stesso contesto della finestra principale (wsjtx_it.ts)
  // IC8TEM-Claude (4/12, L2a): niente piu' funzione T(): lupdate non vedeva i testi passati a T() e
  // non li metteva negli altri .ts; ora ogni chiamata e' QCoreApplication::translate ("MainWindow", ...)
}

namespace nbm
{
  Updater::Updater (QSettings * settings, QString const& currentVersion, QObject * parent)
    : QObject {parent}
    , settings_ {settings}
    , current_ {currentVersion}
    , net_ {new QNetworkAccessManager {this}}
    , timer_ {new QTimer {this}}
  {
    timer_->setInterval (kCheckEveryMs);
    connect (timer_, &QTimer::timeout, this, [this] {checkNow (false);});
    status_ = QCoreApplication::translate ("MainWindow", "Not checked yet");
  }

  bool Updater::enabled () const {return settings_->value ("NBM/Update/Enabled", true).toBool ();}
  void Updater::setEnabled (bool on) {settings_->setValue ("NBM/Update/Enabled", on); Q_EMIT stateChanged ();}
  QString Updater::channel () const
  {
#ifdef NBM_SVILUPPO
    return QStringLiteral ("sviluppo");   // voce 29: la build di sviluppo resta sul suo canale
#endif
    return settings_->value ("NBM/Update/Channel", "collaudo").toString ();
  }
  void Updater::setChannel (QString const& c)
  {
#ifdef NBM_SVILUPPO
    Q_UNUSED (c);   // il canale della build di sviluppo non si cambia (e non tocca quello salvato)
#else
    settings_->setValue ("NBM/Update/Channel", c);
#endif
    Q_EMIT stateChanged ();
  }

  QString Updater::token () const
  {
    if (!keychain::available ()) return {};
    return keychain::load (kKeyService, kKeyAccount);
  }

  bool Updater::setToken (QString const& t)
  {
    if (t.trimmed ().isEmpty ()) return keychain::remove (kKeyService, kKeyAccount);
    return keychain::store (kKeyService, kKeyAccount, t.trimmed ());
  }

  // IC8TEM-Claude (6/12, V2): il confronto sta in NbmVersionCompare.hpp (stesso codice, provato da solo)
  QString Updater::suffixOf (QString const& v) {return version::suffixOf (v);}

  int Updater::compareVersions (QString const& a, QString const& b) {return version::compare (a, b);}

  void Updater::setStatus (QString const& s)
  {
    status_ = s;
    Q_EMIT stateChanged ();
  }

  QString Updater::stagingRoot () const
  {
    return QDir {QDir::tempPath ()}.filePath ("NBMODES-IC8TEM-update");
  }

  void Updater::start ()
  {
#ifndef Q_OS_WIN
    setStatus (QCoreApplication::translate ("MainWindow", "Automatic updates are only available on Windows"));
    return;
#endif
    QTimer::singleShot (90 * 1000, this, [this] {checkNow (false);});
    timer_->start ();
  }

  void Updater::checkNow (bool manual)
  {
    // IC8TEM-Claude (9/12, voce 29 provata): solo con --test-mode, NBM_UPDATE_RELEASES_FILE indica un file JSON
    // come la risposta di GitHub (/releases): niente rete, niente scaricamento, si mostra solo la scelta
    auto const fakeList = qEnvironmentVariable ("NBM_UPDATE_RELEASES_FILE");
    if (QStandardPaths::isTestModeEnabled () && !fakeList.isEmpty ())
      {
        if (busy_) return;
        QFile f {fakeList};
        if (!f.open (QIODevice::ReadOnly))
          {
            setStatus (QCoreApplication::translate ("MainWindow", "Test: release list %1 not readable").arg (QDir::toNativeSeparators (fakeList)));
            return;
          }
        busy_ = true;
        manual_ = manual;
        LOG_INFO ("AGGIORNAMENTO (prova): elenco delle release da " << QDir::toNativeSeparators (fakeList).toStdString ());
        onReleaseList (f.readAll (), true);
        return;
      }
#ifndef Q_OS_WIN
    Q_UNUSED (manual);
    return;
#else
    if (busy_ || (!manual && !enabled ())) return;
    if (ready () && !manual) return;   // gia' pronto: si aspetta il momento giusto per riavviare
    busy_ = true;
    manual_ = manual;
    setStatus (QCoreApplication::translate ("MainWindow", "Checking GitHub…"));
    QNetworkRequest rq {QUrl {kRepoApi}};
    rq.setRawHeader ("Accept", "application/vnd.github+json");
    rq.setRawHeader ("User-Agent", QString {"NBMODES-IC8TEM/%1"}.arg (current_).toUtf8 ());
    auto const tok = token ();
    if (!tok.isEmpty ()) rq.setRawHeader ("Authorization", "Bearer " + tok.toUtf8 ());
    auto * reply = net_->get (rq);
    connect (reply, &QNetworkReply::finished, this, [this, reply] {onReleases (reply);});
#endif
  }

  void Updater::onReleases (QNetworkReply * reply)
  {
    reply->deleteLater ();
    int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
    if (reply->error () != QNetworkReply::NoError)
      {
        busy_ = false;
        // IC8TEM-Claude (6/12, V2 in REQUISITI: «se GitHub non risponde tace e riprova dopo un'ora»):
        // nessun popup (solo la riga di stato e il registro); il prossimo tentativo automatico fra 60 minuti
        // invece di 30, poi si torna a 30 alla prima risposta buona
        if (timer_->isActive ()) timer_->start (kRetryAfterErrorMs);   // solo se il controllo automatico e' acceso
        LOG_WARN ("AGGIORNAMENTO: GitHub non risponde (" << http << ", " << reply->errorString ().toStdString () << ")");
        setStatus (http == 401 ? QCoreApplication::translate ("MainWindow", "The GitHub token is not valid or has expired")
                               : QCoreApplication::translate ("MainWindow", "GitHub not reachable: %1").arg (reply->errorString ()));
        return;
      }
    if (timer_->isActive () && timer_->interval () != kCheckEveryMs) timer_->start (kCheckEveryMs);
    onReleaseList (reply->readAll (), false);
  }

  void Updater::onReleaseList (QByteArray const& json, bool fake)
  {
    QString const chan = channel ();
    bool const collaudo = chan != "stabile";   // collaudo e sviluppo vedono anche le bozze (serve il token)
    bool const haveToken = !token ().isEmpty ();
    auto const failed = settings_->value ("NBM/Update/Failed").toStringList ();
    // voce 29: canale (stabile / collaudo / sviluppo), suffisso e ordine in version::pickRelease (provata da sola)
    // voce 454 (16/12): solo il pacchetto della stessa architettura (un 32 bit non prende piu' il .nbmpkg a 64 bit)
    auto const pick = version::pickRelease (json, chan, current_, version::buildArch (), failed);
    QString const bestVersion = pick.version, bestUrl = pick.url, bestDigest = pick.digest;
    int const drafts = pick.drafts;
    if (bestVersion.isEmpty ())
      {
        busy_ = false;
        LOG_INFO ("AGGIORNAMENTO: nessuna versione piu' recente di " << current_.toStdString () << " (canale "
                  << channel ().toStdString () << ", pacchetto windows-" << version::buildArch ().toStdString ()
                  << (haveToken ? ", con token" : ", senza token") << ", bozze viste " << drafts << ")");
        setStatus (collaudo && !haveToken ? QCoreApplication::translate ("MainWindow", "Up to date among public versions; test versions need the GitHub token")
                                          : QCoreApplication::translate ("MainWindow", "Up to date (%1), checked at %2").arg (current_, QDateTime::currentDateTime ().toString ("HH:mm")));
        return;
      }
    if (bestVersion == stagedVersion_)
      {
        busy_ = false;
        setStatus (QCoreApplication::translate ("MainWindow", "Version %1 ready: NBMODES restarts by itself when you are not transmitting").arg (bestVersion));
        return;
      }
    if (fake)
      {
        busy_ = false;
        LOG_INFO ("AGGIORNAMENTO (prova): sarebbe scaricata la " << bestVersion.toStdString () << " (canale " << chan.toStdString () << ")");
        setStatus (QCoreApplication::translate ("MainWindow", "Test: version %1 would be downloaded (channel %2)").arg (bestVersion, chan));
        return;
      }
    LOG_INFO ("AGGIORNAMENTO: trovata la " << bestVersion.toStdString () << ", la scarico");
    setStatus (QCoreApplication::translate ("MainWindow", "Downloading %1…").arg (bestVersion));
    download (bestUrl, bestVersion, bestDigest);
  }

  void Updater::download (QString const& url, QString const& version, QString const& digest, int hops)
  {
    QUrl const u {url};
    QNetworkRequest rq {u};
    rq.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    rq.setRawHeader ("User-Agent", QString {"NBMODES-IC8TEM/%1"}.arg (current_).toUtf8 ());
    if (u.host () == "api.github.com")
      {
        rq.setRawHeader ("Accept", "application/octet-stream");
        auto const tok = token ();
        if (!tok.isEmpty ()) rq.setRawHeader ("Authorization", "Bearer " + tok.toUtf8 ());   // mai verso altri server
      }
    auto * reply = net_->get (rq);
    connect (reply, &QNetworkReply::finished, this, [this, reply, version, digest, hops] {
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        if (http >= 300 && http < 400 && hops < 5)
          {
            auto const next = reply->url ().resolved (QUrl {QString::fromUtf8 (reply->rawHeader ("Location"))});
            reply->deleteLater ();
            download (next.toString (), version, digest, hops + 1);
            return;
          }
        onPackage (reply, version, digest);
      });
  }

  void Updater::onPackage (QNetworkReply * reply, QString const& version, QString const& digest)
  {
    reply->deleteLater ();
    busy_ = false;
    if (reply->error () != QNetworkReply::NoError)
      {
        LOG_WARN ("AGGIORNAMENTO: scaricamento della " << version.toStdString () << " non riuscito: " << reply->errorString ().toStdString ());
        setStatus (QCoreApplication::translate ("MainWindow", "Download of %1 failed: %2").arg (version, reply->errorString ()));
        return;
      }
    auto const data = reply->readAll ();
    auto const sha = QCryptographicHash::hash (data, QCryptographicHash::Sha256).toHex ();
    if (!digest.startsWith ("sha256:") || digest.mid (7).toLatin1 () != sha)
      {
        LOG_WARN ("AGGIORNAMENTO: SHA-256 della " << version.toStdString () << " non corrisponde (GitHub "
                  << digest.toStdString () << ", scaricato " << sha.toStdString () << "): scartato");
        setStatus (QCoreApplication::translate ("MainWindow", "Package %1 discarded: checksum does not match").arg (version));
        return;
      }
    QString const dir = QDir {stagingRoot ()}.filePath (version);
    QDir {dir}.removeRecursively ();
    QString error;
    if (!unpack (data, dir, &error))
      {
        LOG_WARN ("AGGIORNAMENTO: pacchetto " << version.toStdString () << " non valido: " << error.toStdString ());
        setStatus (QCoreApplication::translate ("MainWindow", "Package %1 not valid: %2").arg (version, error));
        QDir {dir}.removeRecursively ();
        return;
      }
    stagedVersion_ = version;
    stagedDir_ = dir;
    LOG_INFO ("AGGIORNAMENTO: " << version.toStdString () << " pronta (" << data.size () / 1024 << " kB, SHA-256 verificato) in "
              << QDir::toNativeSeparators (dir).toStdString ());
    setStatus (QCoreApplication::translate ("MainWindow", "Version %1 ready: NBMODES restarts by itself when you are not transmitting").arg (version));
    Q_EMIT updateReady (version);
  }

  bool Updater::unpack (QByteArray const& package, QString const& dir, QString * error)
  {
    // formato: "NBMPKG1\n", poi per ogni file: uint32 lunghezza del percorso, percorso UTF-8,
    // uint32 lunghezza dei dati, dati nel formato di qCompress; un percorso lungo 0 chiude.
    if (!package.startsWith (kMagic)) {*error = QCoreApplication::translate ("MainWindow", "header"); return false;}
    QDataStream in {package};
    in.setByteOrder (QDataStream::BigEndian);
    in.skipRawData (kMagic.size ());
    QDir root {dir};
    if (!root.mkpath (".")) {*error = QCoreApplication::translate ("MainWindow", "folder %1").arg (dir); return false;}
    int files = 0;
    for (;;)
      {
        quint32 pathLen = 0, dataLen = 0;
        in >> pathLen;
        if (in.status () != QDataStream::Ok) {*error = QCoreApplication::translate ("MainWindow", "truncated package"); return false;}
        if (!pathLen) break;
        if (pathLen > 4096) {*error = QCoreApplication::translate ("MainWindow", "path too long"); return false;}
        QByteArray path (int (pathLen), '\0');
        if (in.readRawData (path.data (), path.size ()) != path.size ()) {*error = QCoreApplication::translate ("MainWindow", "truncated package"); return false;}
        in >> dataLen;
        QByteArray comp (int (dataLen), '\0');
        if (in.status () != QDataStream::Ok || in.readRawData (comp.data (), comp.size ()) != comp.size ())
          {*error = QCoreApplication::translate ("MainWindow", "truncated package"); return false;}
        auto const rel = QDir::cleanPath (QString::fromUtf8 (path));
        if (rel.startsWith ("..") || rel.contains ("/../") || QDir::isAbsolutePath (rel) || rel.contains (':'))
          {*error = QCoreApplication::translate ("MainWindow", "path not allowed: %1").arg (rel); return false;}
        auto const target = root.filePath (rel);
        QDir {}.mkpath (QFileInfo {target}.absolutePath ());
        QFile f {target};
        auto const raw = qUncompress (comp);
        if (raw.isNull () && dataLen > 4) {*error = QCoreApplication::translate ("MainWindow", "invalid data in %1").arg (rel); return false;}
        if (!f.open (QIODevice::WriteOnly) || f.write (raw) != raw.size ()) {*error = QCoreApplication::translate ("MainWindow", "cannot write %1").arg (rel); return false;}
        ++files;
      }
    if (!files) {*error = QCoreApplication::translate ("MainWindow", "empty package"); return false;}
    if (!QFileInfo::exists (root.filePath ("bin/nbmodes.exe"))) {*error = QCoreApplication::translate ("MainWindow", "bin/nbmodes.exe missing"); return false;}
    return true;
  }

  bool Updater::installDirWritable (QString * dirOut)
  {
    QDir bin {QCoreApplication::applicationDirPath ()};
    QDir inst = bin;
    if (bin.dirName ().compare ("bin", Qt::CaseInsensitive) == 0) inst.cdUp ();
    if (dirOut) *dirOut = inst.absolutePath ();
    QFile probe {bin.filePath (".nbm-update-probe")};
    bool const ok = probe.open (QIODevice::WriteOnly) && probe.write ("x") == 1;
    probe.close ();
    probe.remove ();
    return ok;
  }

  int Updater::runningInstances ()
  {
#ifdef Q_OS_WIN
    int n = 0;
    HANDLE snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 1;
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof pe;
    if (Process32FirstW (snap, &pe))
      do
        if (QString::fromWCharArray (pe.szExeFile).compare ("nbmodes.exe", Qt::CaseInsensitive) == 0) ++n;
      while (Process32NextW (snap, &pe));
    CloseHandle (snap);
    return n;
#else
    return 1;
#endif
  }

  bool Updater::applyAndRestart (QStringList const& arguments)
  {
#ifndef Q_OS_WIN
    Q_UNUSED (arguments);
    return false;
#else
    if (!ready ()) return false;
    QString inst;
    if (!installDirWritable (&inst))
      {
        LOG_WARN ("AGGIORNAMENTO: la cartella " << QDir::toNativeSeparators (inst).toStdString ()
                  << " non e' scrivibile senza amministratore: serve una volta l'installatore della rc4r o successiva");
        setStatus (QCoreApplication::translate ("MainWindow", "The folder %1 is not writable: install once by hand a version from rc4r on, then updates are silent")
                   .arg (QDir::toNativeSeparators (inst)));
        return false;
      }
    if (runningInstances () > 1)
      {
        setStatus (QCoreApplication::translate ("MainWindow", "Version %1 ready: waiting until the other NBMODES windows are closed").arg (stagedVersion_));
        return false;
      }
    auto const pid = QString::number (QCoreApplication::applicationPid ());
    auto const nat = [] (QString const& p) {return QDir::toNativeSeparators (p);};
    QString args;
    for (auto const& a : arguments) args += " \"" + QString {a}.remove ('"') + "\"";
    QString const log = nat (QDir {stagingRoot ()}.filePath ("apply.log"));
    QString script;
    script += "@echo off\r\n";
    script += "set n=0\r\n";
    script += QString {"echo %date% %time% NBMODES %1 -> %2: attendo la chiusura (PID %3)> \"%4\"\r\n"}
                .arg (current_, stagedVersion_, pid, log);
    script += ":wait\r\n";
    script += QString {"tasklist /FI \"PID eq %1\" 2>nul | find \" %1 \" >nul\r\n"}.arg (pid);
    script += "if errorlevel 1 goto copy\r\n";
    script += "set /a n+=1\r\n";
    script += "if %n% GEQ 120 goto copy\r\n";
    script += "ping -n 2 127.0.0.1 >nul\r\n";
    script += "goto wait\r\n";
    script += ":copy\r\n";
    script += "ping -n 3 127.0.0.1 >nul\r\n";
    script += QString {"robocopy \"%1\" \"%2\" /E /R:15 /W:1 /NP /NJH /NJS >> \"%3\"\r\n"}.arg (nat (stagedDir_), nat (inst), log);
    script += QString {"echo robocopy %errorlevel%>> \"%1\"\r\n"}.arg (log);
    script += QString {"start \"\" \"%1\"%2\r\n"}.arg (nat (QDir {inst}.filePath ("bin/nbmodes.exe")), args);
    QString const path = QDir {stagingRoot ()}.filePath ("apply.cmd");
    QSaveFile f {path};
    if (!f.open (QIODevice::WriteOnly) || f.write (script.toLocal8Bit ()) < 0 || !f.commit ())
      {
        setStatus (QCoreApplication::translate ("MainWindow", "Cannot write the update script"));
        return false;
      }
    QProcess p;
    p.setProgram ("cmd.exe");
    p.setArguments ({"/c", nat (path)});
    p.setCreateProcessArgumentsModifier ([] (QProcess::CreateProcessArguments * a) {a->flags |= CREATE_NO_WINDOW;});
    if (!p.startDetached ())
      {
        setStatus (QCoreApplication::translate ("MainWindow", "Cannot start the update script"));
        return false;
      }
    settings_->setValue ("NBM/Update/Pending", stagedVersion_);
    settings_->setValue ("NBM/Update/PendingFrom", current_);
    settings_->setValue ("NBM/Update/PendingTries", settings_->value ("NBM/Update/PendingTries", 0).toInt () + 1);
    settings_->sync ();
    LOG_INFO ("AGGIORNAMENTO: riavvio per passare dalla " << current_.toStdString () << " alla " << stagedVersion_.toStdString ()
              << " (cartella " << nat (inst).toStdString () << ", argomenti" << args.toStdString () << ")");
    return true;
#endif
  }

  void Updater::reportPreviousUpdate ()
  {
    auto const pending = settings_->value ("NBM/Update/Pending").toString ();
    if (pending.isEmpty ()) return;
    auto const from = settings_->value ("NBM/Update/PendingFrom").toString ();
    QFile logFile {QDir {stagingRoot ()}.filePath ("apply.log")};
    QString applyLog;
    if (logFile.open (QIODevice::ReadOnly)) applyLog = QString::fromLocal8Bit (logFile.readAll ()).simplified ().right (600);
    if (compareVersions (current_, pending) >= 0)
      {
        LOG_INFO ("AGGIORNAMENTO riuscito: dalla " << from.toStdString () << " alla " << current_.toStdString ()
                  << " · " << applyLog.toStdString ());
        setStatus (QCoreApplication::translate ("MainWindow", "Updated from %1 to %2").arg (from, current_));
        settings_->remove ("NBM/Update/Pending");
        settings_->remove ("NBM/Update/PendingFrom");
        settings_->remove ("NBM/Update/PendingTries");
        QDir {stagingRoot ()}.removeRecursively ();
        return;
      }
    int const tries = settings_->value ("NBM/Update/PendingTries", 0).toInt ();
    LOG_WARN ("AGGIORNAMENTO non riuscito verso la " << pending.toStdString () << " (tentativo " << tries << "): "
              << applyLog.toStdString ());
    if (tries >= 2)
      {
        auto failed = settings_->value ("NBM/Update/Failed").toStringList ();
        if (!failed.contains (pending)) failed << pending;
        settings_->setValue ("NBM/Update/Failed", failed);
        settings_->remove ("NBM/Update/Pending");
        settings_->remove ("NBM/Update/PendingTries");
        setStatus (QCoreApplication::translate ("MainWindow", "Update to %1 failed twice: it will not be retried (see the verbose log)").arg (pending));
      }
    else
      {
        setStatus (QCoreApplication::translate ("MainWindow", "Update to %1 did not complete: retrying").arg (pending));
      }
  }
}
