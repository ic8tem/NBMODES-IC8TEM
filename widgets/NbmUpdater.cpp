// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmUpdater.hpp"
#include "NbmKeychain.hpp"
#include "NbmVersionCompare.hpp"
#include "Logger.hpp"
#include "nbm_variant.h"   // voce 29: NBM_SVILUPPO

#include <QApplication>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDataStream>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent>

#include <exception>

#ifdef Q_OS_WIN
#include <windows.h>
#include <tlhelp32.h>
#endif

extern qint32 g_iptt;   // widgets/mainwindow.cpp: PTT acceso (voce 454: la domanda non si fa durante la TX)

namespace
{
  char const * const kRepoApi = "https://api.github.com/repos/ic8tem/NBMODES-IC8TEM/releases?per_page=30";
  // voce 454: solo per cancellare il token salvato dalle versioni fino alla 1.10.0
  char const * const kKeyService = "NBMODES-IC8TEM/GitHub";
  char const * const kKeyAccount = "aggiornamenti";
  QByteArray const kMagic {"NBMPKG1\n"};
  // IC8TEM-Claude (16/12, voce 454, IC8TEM: «Strada A», «controllo all'avvio e ogni 24 ore con ETag»): prima ogni
  // 30 minuti per ogni istanza; l'API senza autenticazione concede 60 richieste all'ora per indirizzo IP, condivise
  // da tutti i PC dietro lo stesso IP (radio club, rete mobile).
  int const kCheckEveryMs = 24 * 60 * 60 * 1000;
  int const kRetryAfterErrorMs = 60 * 60 * 1000;   // dopo un errore di rete (V2)
  int const kTransferTimeoutMs = 60 * 1000;        // voce 454: senza dati per 60 s la richiesta si chiude
  // voce 454: oltre, non e' un pacchetto (i veri pesano 40-100 MB); a 32 bit il pacchetto sta tutto in memoria
  qint64 const kMaxPackageBytes = 200LL * 1024 * 1024;
  int const kAskEveryMs = 10 * 1000;
  // testi tradotti nello stesso contesto della finestra principale (wsjtx_it.ts)
  // IC8TEM-Claude (4/12, L2a): niente piu' funzione T(): lupdate non vedeva i testi passati a T() e
  // non li metteva negli altri .ts; ora ogni chiamata e' QCoreApplication::translate ("MainWindow", ...)

  struct Staged
  {
    bool shaOk {false};
    bool ok {false};
    QString error;
    QByteArray sha;
  };

  // voce 454 (verifica avversaria: SHA-256, decompressione e scrittura di ~100 MB bloccavano la finestra, anche in
  // TX): gira in un thread a parte, solo su copie dei dati
  // fromCache: il pacchetto si legge qui da pkgPath (copia salvata), non nel thread della finestra
  Staged verifyAndUnpackImpl (QByteArray data, QString const& digest, QString const& pkgPath, QString const& dir,
                              bool fromCache)
  {
    Staged r;
    if (fromCache)
      {
        QFile f {pkgPath};
        if (f.open (QIODevice::ReadOnly) && f.size () <= kMaxPackageBytes) data = f.readAll ();
      }
    r.sha = QCryptographicHash::hash (data, QCryptographicHash::Sha256).toHex ();
    r.shaOk = nbm::version::digestMatches (digest, r.sha);
    if (!r.shaOk) return r;
    if (!fromCache)
      {
        // copia del pacchetto verificato: se l'operatore dice «Piu' tardi», al prossimo avvio non si riscarica
        QSaveFile f {pkgPath};
        if (f.open (QIODevice::WriteOnly) && f.write (data) == data.size ()) f.commit ();
        else f.cancelWriting ();
      }
    QDir {dir}.removeRecursively ();
    r.ok = nbm::Updater::unpack (data, dir, &r.error);
    if (!r.ok) QDir {dir}.removeRecursively ();
    return r;
  }

  // voce 454 (revisione avversaria): memoria esaurita su un PC a 32 bit = pacchetto scartato, non programma chiuso
  Staged verifyAndUnpack (QByteArray const& data, QString const& digest, QString const& pkgPath, QString const& dir,
                          bool fromCache)
  {
    try
      {
        return verifyAndUnpackImpl (data, digest, pkgPath, dir, fromCache);
      }
    catch (std::exception const& e)
      {
        Staged r;
        r.shaOk = true;   // non e' un problema di impronta: si scarta come pacchetto non valido
        r.error = QString::fromLocal8Bit (e.what ());
        QDir {dir}.removeRecursively ();
        return r;
      }
  }
}

namespace nbm
{
  Updater::Updater (QSettings * settings, QString const& currentVersion, QObject * parent)
    : QObject {parent}
    , settings_ {settings}
    , current_ {currentVersion}
    , net_ {new QNetworkAccessManager {this}}
    , timer_ {new QTimer {this}}
    , askTimer_ {new QTimer {this}}
  {
    timer_->setInterval (kCheckEveryMs);
    connect (timer_, &QTimer::timeout, this, [this] {checkNow (false);});
    askTimer_->setInterval (kAskEveryMs);
    connect (askTimer_, &QTimer::timeout, this, [this] {maybeAsk ();});
    status_ = QCoreApplication::translate ("MainWindow", "Not checked yet");
  }

  bool Updater::enabled () const {return settings_->value ("NBM/Update/Enabled", true).toBool ();}
  void Updater::setEnabled (bool on) {settings_->setValue ("NBM/Update/Enabled", on); Q_EMIT stateChanged ();}

  // IC8TEM-Claude (16/12, voce 454, IC8TEM: «canale solo stabile»): il canale salvato non conta piu'
  QString Updater::channel () const
  {
#ifdef NBM_SVILUPPO
    return version::effectiveChannel (true);   // voce 29: la build di sviluppo resta sul suo canale
#else
    return version::effectiveChannel (false);
#endif
  }

  void Updater::setChannel (QString const& c)
  {
    Q_UNUSED (c);   // voce 454: canale fisso; la chiave salvata resta com'e' ma non si legge piu'
    Q_EMIT stateChanged ();
  }

  // IC8TEM-Claude (16/12, voce 454, IC8TEM: «iz7auh mi ha mostrato finestra di token: serve?» — NO): il token serviva
  // solo per vedere le bozze di collaudo, che non ci sono piu' (13/12). Chiedeva il permesso di scrittura sul
  // repository e stava nel portachiavi, leggibile da ogni programma dello stesso utente: un malware avrebbe potuto
  // pubblicare una release falsa. Un token scaduto, poi, faceva fallire anche il controllo delle release pubbliche.
  QString Updater::token () const {return {};}

  bool Updater::setToken (QString const& t)
  {
    if (!t.trimmed ().isEmpty ())
      LOG_INFO ("AGGIORNAMENTO: token GitHub scritto nella finestra e non salvato (voce 454: non serve piu')");
    forgetLegacyToken ();
    return true;
  }

  void Updater::forgetLegacyToken ()
  {
#ifdef Q_OS_WIN
    if (!keychain::available () || keychain::load (kKeyService, kKeyAccount).isEmpty ()) return;
    bool const ok = keychain::remove (kKeyService, kKeyAccount);
    LOG_INFO ("AGGIORNAMENTO: token GitHub " << (ok ? "tolto dal portachiavi" : "NON tolto dal portachiavi (errore)")
              << " (voce 454: non serve piu', si leggono solo le release pubbliche; va revocato anche su github.com)");
#endif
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

  QString Updater::packagePath (QString const& version) const
  {
    return QDir {stagingRoot ()}.filePath (version::safeName (version) + version::packageSuffix ());
  }

  void Updater::start ()
  {
    forgetLegacyToken ();   // voce 454: al primo avvio della versione nuova, con una riga nel registro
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
    if (!stagedVersion_.isEmpty ())
      {
        // gia' pronta: si aspetta la conferma o il momento giusto; «Controlla ora» rifa' la domanda dopo un rifiuto
        if (manual && refused_ && !confirmed_)
          {
            refused_ = false;
            askTimer_->start ();   // revisione avversaria: la finestra di «Controlla ora» e' modale, si chiede dopo
            maybeAsk ();
          }
        return;
      }
    busy_ = true;
    manual_ = manual;
    setStatus (QCoreApplication::translate ("MainWindow", "Checking GitHub…"));
    QNetworkRequest rq {QUrl {kRepoApi}};
    rq.setRawHeader ("Accept", "application/vnd.github+json");
    rq.setRawHeader ("User-Agent", QString {"NBMODES-IC8TEM/%1"}.arg (current_).toUtf8 ());
    rq.setTransferTimeout (kTransferTimeoutMs);
    // voce 454: niente Authorization; con l'ETag dell'ultimo elenco GitHub risponde 304 se non e' cambiato
    if (!etag_.isEmpty () && !lastList_.isEmpty ()) rq.setRawHeader ("If-None-Match", etag_);
    auto * reply = net_->get (rq);
    connect (reply, &QNetworkReply::finished, this, [this, reply] {onReleases (reply);});
#endif
  }

  void Updater::onReleases (QNetworkReply * reply)
  {
    reply->deleteLater ();
    int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
    if (http == 304 && !lastList_.isEmpty ())
      {
        if (timer_->isActive () && timer_->interval () != kCheckEveryMs) timer_->start (kCheckEveryMs);
        LOG_INFO ("AGGIORNAMENTO: elenco delle release invariato (304)");
        onReleaseList (lastList_, false);
        return;
      }
    if (reply->error () != QNetworkReply::NoError)
      {
        busy_ = false;
        // IC8TEM-Claude (6/12, V2 in REQUISITI: «se GitHub non risponde tace e riprova dopo un'ora»):
        // nessun popup (solo la riga di stato e il registro); il prossimo tentativo automatico fra 60 minuti,
        // poi si torna al controllo normale alla prima risposta buona
        if (timer_->isActive ()) timer_->start (kRetryAfterErrorMs);   // solo se il controllo automatico e' acceso
        LOG_WARN ("AGGIORNAMENTO: GitHub non risponde (" << http << ", " << reply->errorString ().toStdString () << ")");
        setStatus (QCoreApplication::translate ("MainWindow", "GitHub not reachable: %1").arg (reply->errorString ()));
        return;
      }
    if (timer_->isActive () && timer_->interval () != kCheckEveryMs) timer_->start (kCheckEveryMs);
    lastList_ = reply->readAll ();
    etag_ = reply->rawHeader ("ETag");
    onReleaseList (lastList_, false);
  }

  void Updater::onReleaseList (QByteArray const& json, bool fake)
  {
    QString const chan = channel ();
    // voce 454: anche i pacchetti scartati in questa sessione (SHA-256 sbagliato, pacchetto rovinato) non si riprovano
    auto const failed = settings_->value ("NBM/Update/Failed").toStringList () + rejected_;
    // voce 29: canale (stabile / sviluppo), suffisso e ordine in version::pickRelease (provata da sola);
    // voce 454 (16/12): solo il pacchetto .nbmpkg2 della stessa architettura
    auto const pick = version::pickRelease (json, chan, current_, version::buildArch (), failed);
    QString const bestVersion = pick.version, bestUrl = pick.url, bestDigest = pick.digest;
    if (!bestVersion.isEmpty () && !fake
        && settings_->value ("NBM/Update/Rejected").toStringList ().contains (version::rejectedKey (bestVersion, bestDigest)))
      {
        busy_ = false;
        LOG_INFO ("AGGIORNAMENTO: la " << bestVersion.toStdString () << " era gia' stata scartata con lo stesso digest: non la riscarico");
        setStatus (QCoreApplication::translate ("MainWindow", "Package %1 discarded: checksum does not match").arg (bestVersion));
        return;
      }
    if (bestVersion.isEmpty ())
      {
        busy_ = false;
        LOG_INFO ("AGGIORNAMENTO: nessuna versione piu' recente di " << current_.toStdString () << " (canale "
                  << chan.toStdString () << ", pacchetto windows-" << version::buildArch ().toStdString () << ")");
        setStatus (QCoreApplication::translate ("MainWindow", "Up to date (%1), checked at %2").arg (current_, QDateTime::currentDateTime ().toString ("HH:mm")));
        return;
      }
    if (bestVersion == stagedVersion_)
      {
        busy_ = false;
        return;
      }
    if (fake)
      {
        busy_ = false;
        LOG_INFO ("AGGIORNAMENTO (prova): sarebbe scaricata la " << bestVersion.toStdString () << " (canale " << chan.toStdString () << ")");
        setStatus (QCoreApplication::translate ("MainWindow", "Test: version %1 would be downloaded (channel %2)").arg (bestVersion, chan));
        return;
      }
    // voce 454: pacchetto gia' scaricato in una sessione precedente (l'operatore aveva detto «Piu' tardi»):
    // si riverifica lo SHA-256 e non si riscarica
    QFileInfo const cached {packagePath (bestVersion)};
    if (cached.exists () && cached.size () > 0 && cached.size () <= kMaxPackageBytes)
      {
        LOG_INFO ("AGGIORNAMENTO: trovata la " << bestVersion.toStdString () << ", gia' scaricata: la riverifico");
        setStatus (QCoreApplication::translate ("MainWindow", "Checking %1…").arg (bestVersion));
        verifyAndStage (QByteArray {}, bestVersion, bestUrl, bestDigest, true);   // letto nel thread a parte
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
    rq.setTransferTimeout (kTransferTimeoutMs);
    if (u.host () == "api.github.com") rq.setRawHeader ("Accept", "application/octet-stream");
    auto * reply = net_->get (rq);
    // voce 454: una risposta enorme non e' un pacchetto e su un PC a 32 bit esaurirebbe la memoria
    connect (reply, &QNetworkReply::downloadProgress, this, [reply] (qint64 received, qint64) {
        if (received > kMaxPackageBytes) reply->abort ();
      });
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
    if (reply->error () != QNetworkReply::NoError)
      {
        busy_ = false;
        LOG_WARN ("AGGIORNAMENTO: scaricamento della " << version.toStdString () << " non riuscito: " << reply->errorString ().toStdString ());
        setStatus (QCoreApplication::translate ("MainWindow", "Download of %1 failed: %2").arg (version, reply->errorString ()));
        return;
      }
    verifyAndStage (reply->readAll (), version, QString {}, digest, false);
  }

  void Updater::verifyAndStage (QByteArray const& data, QString const& version, QString const& url, QString const& digest, bool fromCache)
  {
    busy_ = true;
    // revisione avversaria: una cartella per istanza (due NBMODES aperti si cancellavano a vicenda i file pronti)
    QString const dir = QDir {stagingRoot ()}.filePath (version::safeName (version) + '-' + QString::number (QCoreApplication::applicationPid ()));
    QString const pkg = packagePath (version);
    QDir {}.mkpath (stagingRoot ());
    auto * watcher = new QFutureWatcher<Staged> {this};
    connect (watcher, &QFutureWatcher<Staged>::finished, this, [this, watcher, version, url, digest, dir, pkg, fromCache, size = data.size ()] {
        watcher->deleteLater ();
        auto const r = watcher->result ();
        if (!r.shaOk)
          {
            LOG_WARN ("AGGIORNAMENTO: SHA-256 della " << version.toStdString () << (fromCache ? " (copia gia' scaricata)" : "")
                      << " non corrisponde (GitHub " << digest.toStdString () << ", file " << r.sha.toStdString () << ")");
            QFile::remove (pkg);
            if (fromCache)
              {
                // la copia salvata e' rovinata o vecchia: si riscarica una volta
                setStatus (QCoreApplication::translate ("MainWindow", "Downloading %1…").arg (version));
                download (url, version, digest);
                return;
              }
            reject (version, digest, QCoreApplication::translate ("MainWindow", "Package %1 discarded: checksum does not match").arg (version));
            return;
          }
        if (!r.ok)
          {
            QFile::remove (pkg);
            reject (version, digest, QCoreApplication::translate ("MainWindow", "Package %1 not valid: %2").arg (version, r.error));
            return;
          }
        busy_ = false;
        stagedVersion_ = version;
        stagedDir_ = dir;
        confirmed_ = false;
        refused_ = false;
        LOG_INFO ("AGGIORNAMENTO: " << version.toStdString () << " pronta (" << size / 1024 << " kB, SHA-256 verificato) in "
                  << QDir::toNativeSeparators (dir).toStdString () << ": aspetto la conferma dell'operatore");
        if (enabled ())
          setStatus (QCoreApplication::translate ("MainWindow", "Version %1 downloaded and verified: waiting for your OK").arg (version));
        else   // revisione avversaria: «Controlla ora» con gli aggiornamenti spenti; dopo il si' non installerebbe mai
          setStatus (QCoreApplication::translate ("MainWindow", "Version %1 downloaded and verified: turn on automatic updates to install it").arg (version));
        Q_EMIT updateReady (version);
        askTimer_->start ();
        maybeAsk ();
      });
    watcher->setFuture (QtConcurrent::run ([data, digest, pkg, dir, fromCache] {
        return verifyAndUnpack (data, digest, pkg, dir, fromCache);
      }));
  }

  void Updater::reject (QString const& version, QString const& digest, QString const& why)
  {
    busy_ = false;
    if (!rejected_.contains (version)) rejected_ << version;
    auto keys = settings_->value ("NBM/Update/Rejected").toStringList ();
    auto const key = version::rejectedKey (version, digest);
    if (!keys.contains (key)) keys << key;
    while (keys.size () > 10) keys.removeFirst ();
    settings_->setValue ("NBM/Update/Rejected", keys);
    LOG_WARN ("AGGIORNAMENTO: " << version.toStdString () << " scartata (non si riscarica finche' la release non cambia file): " << why.toStdString ());
    setStatus (why);
  }

  // IC8TEM-Claude (16/12, voce 454, IC8TEM: «Con conferma», «Scarica e verifica da solo. Poi chiede all'operatore
  // "Installo ora?", mai durante la TX. Se rifiuta, lo richiede al prossimo avvio»): finestra non modale, che non
  // prende la tastiera e senza pulsante predefinito (V2: Invio non installa). Il si' non installa subito: la finestra
  // principale aspetta come prima la stazione ferma (niente TX, Abilita TX e Accorda spenti) per 2 minuti.
  void Updater::maybeAsk ()
  {
    version::AskState s;
    s.staged = !stagedVersion_.isEmpty ();
    s.confirmed = confirmed_;
    s.refused = refused_;
    s.transmitting = g_iptt != 0;
    s.modalOpen = QApplication::activeModalWidget () != nullptr;
    s.askOpen = !askBox_.isNull ();
    s.updatesOn = enabled ();
    if (!s.staged || s.confirmed || s.refused) askTimer_->stop ();
    if (!version::shouldAsk (s)) return;

    auto * dlg = new QDialog {qobject_cast<QWidget *> (parent ())};
    dlg->setAttribute (Qt::WA_DeleteOnClose);
    dlg->setAttribute (Qt::WA_ShowWithoutActivating);
    dlg->setWindowTitle (QCoreApplication::translate ("MainWindow", "NBMODES update"));
    auto * l = new QVBoxLayout {dlg};
    auto * text = new QLabel {QCoreApplication::translate ("MainWindow",
        "NBMODES %1 is downloaded and verified (SHA-256).\n\n"
        "Install now? NBMODES restarts with the same radio as soon as you are not transmitting "
        "and Enable Tx is off for 2 minutes.\n\n"
        "Later: you will be asked again at the next start.").arg (stagedVersion_), dlg};
    text->setWordWrap (true);
    l->addWidget (text);
    auto * row = new QHBoxLayout;
    auto * install = new QPushButton {QCoreApplication::translate ("MainWindow", "Install now"), dlg};
    auto * later = new QPushButton {QCoreApplication::translate ("MainWindow", "Later"), dlg};
    for (auto * b : {install, later}) {b->setAutoDefault (false); b->setDefault (false);}
    row->addStretch ();
    row->addWidget (install);
    row->addWidget (later);
    l->addLayout (row);
    connect (install, &QPushButton::clicked, dlg, &QDialog::accept);
    connect (later, &QPushButton::clicked, dlg, &QDialog::reject);
    QString const v = stagedVersion_;
    connect (dlg, &QDialog::accepted, this, [this, v] {
        if (v != stagedVersion_) return;
        confirmed_ = true;
        askTimer_->stop ();
        LOG_INFO ("AGGIORNAMENTO: l'operatore conferma l'installazione della " << v.toStdString ());
        setStatus (QCoreApplication::translate ("MainWindow", "Version %1 ready: NBMODES restarts by itself when you are not transmitting").arg (v));
      });
    connect (dlg, &QDialog::rejected, this, [this, v] {
        if (v != stagedVersion_ || confirmed_) return;
        refused_ = true;
        askTimer_->stop ();
        LOG_INFO ("AGGIORNAMENTO: l'operatore rimanda la " << v.toStdString () << " (si richiede al prossimo avvio)");
        setStatus (QCoreApplication::translate ("MainWindow", "Version %1 ready: you will be asked again at the next start").arg (v));
      });
    // accept () e reject () chiudono la finestra, che si cancella da sola (WA_DeleteOnClose)
    askBox_ = dlg;
    dlg->setMinimumWidth (420);
    dlg->show ();
    LOG_INFO ("AGGIORNAMENTO: chiesto all'operatore se installare la " << v.toStdString ());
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
        // voce 454: lunghezza oltre la fine del pacchetto = pacchetto rovinato (prima si allocava comunque)
        if (in.status () != QDataStream::Ok || qint64 (dataLen) > package.size ())
          {*error = QCoreApplication::translate ("MainWindow", "truncated package"); return false;}
        QByteArray comp (int (dataLen), '\0');
        if (in.readRawData (comp.data (), comp.size ()) != comp.size ())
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
    // IC8TEM-Claude (16/12, voce 454, revisione avversaria): percorsi, versioni e argomenti non stanno piu' scritti nello
    // script ma in variabili d'ambiente. Lo script era scritto nella codifica ANSI e cmd lo legge in OEM: un percorso
    // con accenti (utente «Nicolò») diventava sbagliato; un «%» negli argomenti si espandeva. Il contenuto di una
    // variabile non si espande una seconda volta, e lo script resta tutto ASCII.
    QString args;
    for (auto const& a : arguments) args += ' ' + version::quoteArg (a);
    QString const log = nat (QDir {stagingRoot ()}.filePath ("apply.log"));
    auto env = QProcessEnvironment::systemEnvironment ();
    env.insert ("NBM_UPD_FROM", version::safeName (current_));
    env.insert ("NBM_UPD_TO", version::safeName (stagedVersion_));
    env.insert ("NBM_UPD_LOG", log);
    env.insert ("NBM_UPD_SRC", nat (stagedDir_));
    env.insert ("NBM_UPD_DST", nat (inst));
    env.insert ("NBM_UPD_EXE", nat (QDir {inst}.filePath ("bin/nbmodes.exe")));
    env.insert ("NBM_UPD_ARGS", args);
    QString script;
    script += "@echo off\r\n";
    script += "set S=%SystemRoot%\\System32\r\n";
    script += "set n=0\r\n";
    script += QString {"echo %date% %time% NBMODES %NBM_UPD_FROM% verso %NBM_UPD_TO%: attendo la chiusura (PID %1)> \"%NBM_UPD_LOG%\"\r\n"}.arg (pid);
    script += ":wait\r\n";
    script += QString {"\"%S%\\tasklist.exe\" /FI \"PID eq %1\" 2>nul | \"%S%\\find.exe\" \" %1 \" >nul\r\n"}.arg (pid);
    script += "if errorlevel 1 goto copy\r\n";
    script += "set /a n+=1\r\n";
    script += "if %n% GEQ 120 goto copy\r\n";
    script += "\"%S%\\ping.exe\" -n 2 127.0.0.1 >nul\r\n";
    script += "goto wait\r\n";
    script += ":copy\r\n";
    script += "\"%S%\\ping.exe\" -n 3 127.0.0.1 >nul\r\n";
    script += "\"%S%\\robocopy.exe\" \"%NBM_UPD_SRC%\" \"%NBM_UPD_DST%\" /E /XJ /R:15 /W:1 /NP /NJH /NJS >> \"%NBM_UPD_LOG%\"\r\n";
    script += "echo robocopy %errorlevel%>> \"%NBM_UPD_LOG%\"\r\n";
    script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
    QString const path = QDir {stagingRoot ()}.filePath ("apply.cmd");
    QSaveFile f {path};
    if (!f.open (QIODevice::WriteOnly) || f.write (script.toLatin1 ()) < 0 || !f.commit ())
      {
        setStatus (QCoreApplication::translate ("MainWindow", "Cannot write the update script"));
        return false;
      }
    QProcess p;
    p.setProgram (QDir {qEnvironmentVariable ("SystemRoot", "C:\\Windows")}.filePath ("System32/cmd.exe"));
    p.setWorkingDirectory (stagingRoot ());
    p.setArguments ({"/c", nat (path)});
    p.setProcessEnvironment (env);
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
