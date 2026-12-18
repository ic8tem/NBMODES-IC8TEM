// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmUpdater.hpp"
#include "NbmKeychain.hpp"
#include "NbmVersionCompare.hpp"
#include "NbmTestNoNet.hpp"   // voce 492: niente download in prova
#include "Logger.hpp"
#include "nbm_variant.h"   // voce 29: NBM_SVILUPPO

#include <QApplication>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDataStream>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHostAddress>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLockFile>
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
#include <QStorageInfo>
#include <QThreadPool>
#include <QThread>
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
  // IC8TEM-Claude (17/12, voce 454 seguito, IC8TEM: «All'avvio, max 1 al giorno»): niente piu' controllo ogni 24 ore
  // col programma acceso; all'avvio solo se l'ultimo controllo riuscito ha piu' di 20 ore (version::startupCheckDue)
  int const kStartupCheckDelayMs = 90 * 1000;
  char const * const kLastCheckKey = "NBM/Update/LastCheckUtc";
  int const kGoodStartMs = 60 * 1000;   // voce 454: dopo 60 s con la finestra aperta l'avvio e' riuscito
  int const kRetryAfterErrorMs = 60 * 60 * 1000;   // dopo un errore di rete (V2)
  int const kTransferTimeoutMs = 60 * 1000;        // voce 454: senza dati per 60 s la richiesta si chiude
  // voce 454: oltre, non e' un pacchetto (i veri pesano 40-100 MB)
  qint64 const kMaxPackageBytes = 200LL * 1024 * 1024;
  int const kAskEveryMs = 10 * 1000;
  // IC8TEM-Claude (17/12, voce 454 seguito, verifica 451 punto 5: «Scrivi su file a pezzi, calcola lo SHA-256 in
  // streaming e metti in pausa il download durante la TX»): Qt tiene al massimo 512 kB non letti; durante la TX non si
  // legge, il buffer si riempie e la rete si ferma da sola (TCP); ogni secondo si controlla se la TX e' finita.
  qint64 const kReadBufferBytes = 512 * 1024;
  qint64 const kChunkBytes = 256 * 1024;
  int const kPumpMs = 1000;
  // testi tradotti nello stesso contesto della finestra principale (wsjtx_it.ts)
  // IC8TEM-Claude (4/12, L2a): niente piu' funzione T(): lupdate non vedeva i testi passati a T() e
  // non li metteva negli altri .ts; ora ogni chiamata e' QCoreApplication::translate ("MainWindow", ...)

  struct Staged
  {
    bool shaOk {false};
    bool ok {false};
    bool ioError {false};    // disco o memoria: non si ricorda fra un avvio e l'altro (verifica 451 punto 14)
    QString error;
    QByteArray sha;
    qint64 bytes {0};
  };

  // IC8TEM-Claude (17/12, voce 454 seguito, revisione avversaria): QDir::removeRecursively di Qt 5.15 entra nelle
  // giunzioni NTFS (isSymLink e' falso per loro) e cancellerebbe la cartella a cui puntano; con NBMODES avviato come
  // amministratore una giunzione messa in %TEMP% da un altro programma bastava a cancellare file di sistema.
  // Qui collegamenti e giunzioni si tolgono come voce, senza entrarci. false: qualcosa non si e' potuto togliere.
  bool removeTree (QString const& path)
  {
    QFileInfo const top {path};
    if (!top.exists () && !top.isSymLink ()) return true;
    if (top.isSymLink () || top.isJunction ()) return QDir {}.rmdir (path) || QFile::remove (path);
    if (!top.isDir ()) return QFile::remove (path);
    bool ok = true;
    for (auto const& fi : QDir {path}.entryInfoList (QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
      ok = removeTree (fi.absoluteFilePath ()) && ok;
    return QDir {}.rmdir (path) && ok;
  }

  // file e byte nella cartella scompattata (poche centinaia di file: qualche millisecondo, nessuna lettura)
  void countFiles (QString const& dir, qint64 * files, qint64 * bytes)
  {
    *files = 0;
    *bytes = 0;
    QDirIterator it {dir, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories};
    while (it.hasNext ())
      {
        it.next ();
        ++*files;
        *bytes += it.fileInfo ().size ();
      }
  }

  // IC8TEM-Claude (17/12, voce 454 seguito, copia di riserva): spazio che serve sul disco dell'installazione. La copia
  // di riserva tiene i file che si sostituiscono (dimensione vecchia); robocopy scrive sopra, quindi serve in piu' solo
  // la crescita (file nuovi o piu' grandi); 64 MB di margine per Windows e per il registro.
  qint64 spaceNeeded (QString const& staged, QString const& inst, qint64 * backup = nullptr)
  {
    qint64 keep = 0, grow = 0;
    QDir const src {staged}, dst {inst};
    QDirIterator it {staged, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories};
    while (it.hasNext ())
      {
        it.next ();
        QFileInfo const old {dst.filePath (src.relativeFilePath (it.filePath ()))};
        qint64 const was = old.isFile () ? old.size () : 0;
        keep += was;
        grow += qMax<qint64> (0, it.fileInfo ().size () - was);
      }
    if (backup) *backup = keep;
    return keep + grow + 64 * 1024 * 1024;
  }

  // lo script che aspetta la chiusura, fa la copia di riserva, copia la nuova versione e riavvia. Percorsi e argomenti
  // stanno nelle variabili d'ambiente NBM_UPD_* (vedi applyAndRestart). Una funzione a parte per provarlo da solo.
  QString applyScript (QString const& pid)
  {
    QString script;
    script += "@echo off\r\n";
    script += "set S=%SystemRoot%\\System32\r\n";
    script += "set n=0\r\n";
    script += QString {"echo %date% %time% NBMODES %NBM_UPD_FROM% verso %NBM_UPD_TO%: attendo la chiusura (PID %1)> \"%NBM_UPD_LOG%\"\r\n"}.arg (pid);
    script += ":wait\r\n";
    script += QString {"\"%S%\\tasklist.exe\" /FI \"PID eq %1\" 2>nul | \"%S%\\find.exe\" \" %1 \" >nul\r\n"}.arg (pid);
    script += "if errorlevel 1 goto copy\r\n";
    script += "set /a n+=1\r\n";
    // IC8TEM-Claude (17/12, voce 454 seguito, verifica 451 R5-8): prima, dopo 120 giri (2-4 minuti) si copiava anche col
    // processo vecchio ancora vivo (chiusura bloccata da CAT o Hamlib): robocopy saltava exe e DLL bloccati e sostituiva
    // il resto (installazione mista), poi partiva una seconda istanza sulla stessa radio. Ora si rinuncia: niente copia,
    // niente avvio, una riga nel registro; al prossimo avvio NBMODES lo dice e riprova (al massimo due volte).
    script += "if %n% GEQ 120 goto giveup\r\n";
    script += "\"%S%\\ping.exe\" -n 2 127.0.0.1 >nul\r\n";
    script += "goto wait\r\n";
    script += ":copy\r\n";
    script += "\"%S%\\ping.exe\" -n 3 127.0.0.1 >nul\r\n";
    // IC8TEM-Claude (17/12, voce 454 seguito, sessione generale): copia di riserva dei soli file che si sostituiscono in
    // <installazione>\.nbm-old. Primo robocopy: l'albero della nuova versione con file vuoti (/CREATE); secondo: da
    // installazione a riserva solo i file che ci sono gia' (/XL salta quelli che la riserva non ha). Se la copia vera
    // si ferma a meta' (antivirus, disco) si rimettono i vecchi (/MIN:1 salta i segnaposto vuoti dei file nuovi).
    // Senza /IS i file rimasti uguali (quelli che la copia non e' riuscita a scrivere, magari ancora bloccati) si saltano.
    script += "if exist \"%NBM_UPD_BAK%.ok\" del /f /q \"%NBM_UPD_BAK%.ok\"\r\n";
    script += "if exist \"%NBM_UPD_BAK%\" rmdir /s /q \"%NBM_UPD_BAK%\"\r\n";
    script += "\"%S%\\robocopy.exe\" \"%NBM_UPD_SRC%\" \"%NBM_UPD_BAK%\" /E /CREATE /XJ /R:2 /W:1 /NP /NJH /NJS /NFL /NDL >> \"%NBM_UPD_LOG%\"\r\n";
    script += "if errorlevel 8 goto nobackup\r\n";
    script += "\"%S%\\robocopy.exe\" \"%NBM_UPD_DST%\" \"%NBM_UPD_BAK%\" /E /XL /IS /IT /XJ /XD \"%NBM_UPD_BAK%\" /R:15 /W:1 /NP /NJH /NJS /NFL /NDL >> \"%NBM_UPD_LOG%\"\r\n";
    script += "if errorlevel 8 goto nobackup\r\n";
    script += "echo %date% %time% copia di riserva fatta>> \"%NBM_UPD_LOG%\"\r\n";
    script += "\"%S%\\robocopy.exe\" \"%NBM_UPD_SRC%\" \"%NBM_UPD_DST%\" /E /XJ /R:15 /W:1 /NP /NJH /NJS >> \"%NBM_UPD_LOG%\"\r\n";
    script += "set rc=%errorlevel%\r\n";
    // redirezione in testa: con «echo robocopy 1>> file» cmd prende «1>>» per un handle e il numero si perde
    script += ">> \"%NBM_UPD_LOG%\" echo robocopy %rc%\r\n";
    script += "if %rc% GEQ 8 goto restore\r\n";
    // IC8TEM-Claude (17/12, voce 454, IC8TEM: la copia di riserva si tiene «Fino al primo avvio riuscito»): qui non si
    // cancella piu'; il segno <installazione>\.nbm-old.ok (fuori dalla riserva, cosi' la riserva contiene solo i file
    // vecchi) dice a NBMODES che la copia e' finita bene e che, se la versione nuova parte bene, la riserva si puo'
    // togliere (Updater::dropBackupIfStartedWell). Se l'avvio fallisce, resta.
    // via i segnaposto vuoti dei file nuovi (/CREATE): nella riserva restano solo i file della versione di prima, e chi
    // torna indietro a mano puo' ricopiarla tutta sopra l'installazione senza mettere file vuoti al posto dei nuovi
    script += "for /r \"%NBM_UPD_BAK%\" %%f in (*) do if %%~zf==0 del /f /q \"%%f\" >nul 2>&1\r\n";
    script += "> \"%NBM_UPD_BAK%.ok\" echo %NBM_UPD_FROM% %NBM_UPD_TO%\r\n";
    script += "echo %date% %time% copia riuscita: la copia di riserva resta fino al primo avvio riuscito>> \"%NBM_UPD_LOG%\"\r\n";
    script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
    script += "goto :eof\r\n";
    script += ":restore\r\n";
    script += "\"%S%\\robocopy.exe\" \"%NBM_UPD_BAK%\" \"%NBM_UPD_DST%\" /E /MIN:1 /XJ /R:15 /W:1 /NP /NJH /NJS /NFL /NDL >> \"%NBM_UPD_LOG%\"\r\n";
    script += "if errorlevel 8 goto restorefailed\r\n";
    script += "echo %date% %time% copia non riuscita: rimessa la versione di prima dalla copia di riserva>> \"%NBM_UPD_LOG%\"\r\n";
    script += "rmdir /s /q \"%NBM_UPD_BAK%\"\r\n";
    script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
    script += "goto :eof\r\n";
    script += ":restorefailed\r\n";
    script += "echo %date% %time% copia non riuscita e versione di prima NON rimessa del tutto: i file vecchi restano in \"%NBM_UPD_BAK%\">> \"%NBM_UPD_LOG%\"\r\n";
    script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
    script += "goto :eof\r\n";
    script += ":nobackup\r\n";
    script += "echo %date% %time% copia di riserva non riuscita: aggiornamento non fatto, niente copiato>> \"%NBM_UPD_LOG%\"\r\n";
    script += "if exist \"%NBM_UPD_BAK%\" rmdir /s /q \"%NBM_UPD_BAK%\"\r\n";
    script += "start \"\" \"%NBM_UPD_EXE%\"%NBM_UPD_ARGS%\r\n";
    script += "goto :eof\r\n";
    script += ":giveup\r\n";
    script += QString {"echo %date% %time% NBMODES (PID %1) ancora aperto dopo 4 minuti: aggiornamento non fatto, niente copiato>> \"%NBM_UPD_LOG%\"\r\n"}.arg (pid);
    return script;
  }

  // IC8TEM-Claude (17/12, voce 454 seguito, revisione avversaria): un thread solo, a priorita' minima, tutto per
  // l'aggiornatore (come voce 174, NbmAircraftAsync). Nel pool globale di Qt, su un PC a 2 core, la verifica in pausa
  // per la TX teneva uno dei due posti per minuti, e la decodifica veloce e i WAV aspettavano.
  QThreadPool * workerPool ()
  {
    static QThreadPool p;
    static bool const once = [] {
        p.setMaxThreadCount (1);
        p.setExpiryTimeout (10000);
        return true;
      } ();
    (void) once;
    return &p;
  }

  // voce 454 (verifica avversaria): SHA-256 e decompressione girano in un thread a parte.
  // Voce 454 seguito (verifica 451 punti 1 e 5): il pacchetto si legge a pezzi dal file (prima tutto in memoria,
  // fino a 200 MB, con il rischio di chiudere il programma a 32 bit); durante la TX il lavoro si ferma; alla fine si
  // scrive il segno <versione>.ready e il pacchetto si cancella: resta una sola copia, quella scompattata.
  // keepGoing aspetta finche' dura la TX e dice false all'uscita del programma; canceled lo dice senza aspettare.
  Staged verifyAndUnpackImpl (QString const& digest, QString const& pkgPath, QString const& dir, QString const& readyPath,
                              std::function<bool ()> const& keepGoing, std::function<bool ()> const& canceled)
  {
    Staged r;
    auto const readErr = [&r, &pkgPath] {
        r.shaOk = r.ioError = true;
        r.error = QCoreApplication::translate ("MainWindow", "cannot read %1").arg (QDir::toNativeSeparators (pkgPath));
        return r;
      };
    QFile f {pkgPath};
    if (!f.open (QIODevice::ReadOnly)) return readErr ();
    if (f.size () <= 0 || f.size () > kMaxPackageBytes) return r;   // non e' un pacchetto: come uno SHA sbagliato
    QCryptographicHash h {QCryptographicHash::Sha256};
    while (!f.atEnd ())
      {
        if (!keepGoing ()) return r;   // uscita: il risultato non si guarda
        auto const block = f.read (kChunkBytes);
        if (block.isEmpty ()) return readErr ();
        h.addData (block);
      }
    r.sha = h.result ().toHex ();
    r.shaOk = nbm::version::digestMatches (digest, r.sha);
    if (!r.shaOk) return r;
    if (!removeTree (readyPath) || !removeTree (dir))
      {
        r.ioError = true;
        r.error = QCoreApplication::translate ("MainWindow", "cannot write %1").arg (QDir::toNativeSeparators (dir));
        return r;
      }
    if (!f.seek (0)) return readErr ();
    r.ok = nbm::Updater::unpack (f, dir, &r.error, &r.ioError, keepGoing);
    f.close ();
    if (!r.ok)
      {
        if (!canceled ()) removeTree (dir);   // all'uscita no: la chiusura non aspetta, ci pensa la pulizia dopo
        return r;
      }
    qint64 files = 0;
    countFiles (dir, &files, &r.bytes);
    QSaveFile mark {readyPath};
    auto const text = nbm::version::readyMarker (digest, files, r.bytes);
    if (!mark.open (QIODevice::WriteOnly) || mark.write (text) != text.size () || !mark.commit ())
      {
        r.ok = false;
        r.ioError = true;
        r.error = QCoreApplication::translate ("MainWindow", "cannot write %1").arg (QDir::toNativeSeparators (readyPath));
        removeTree (dir);
        return r;
      }
    QFile::remove (pkgPath);   // una sola copia: i file scompattati e il segno bastano
    return r;
  }

  // voce 454 (revisione avversaria): memoria esaurita = errore passeggero, non programma chiuso
  Staged verifyAndUnpack (QString const& digest, QString const& pkgPath, QString const& dir, QString const& readyPath,
                          std::function<bool ()> const& keepGoing, std::function<bool ()> const& canceled)
  {
    QThread::currentThread ()->setPriority (QThread::LowestPriority);
    try
      {
        return verifyAndUnpackImpl (digest, pkgPath, dir, readyPath, keepGoing, canceled);
      }
    catch (std::exception const& e)
      {
        Staged r;
        r.shaOk = r.ioError = true;
        r.error = QString::fromLocal8Bit (e.what ());
        QFile::remove (readyPath);
        if (!canceled ()) removeTree (dir);
        return r;
      }
  }
}

namespace nbm
{
  // voce 454 seguito: scaricamento in corso, scritto a pezzi su file
  struct Updater::Download
  {
    QPointer<QNetworkReply> reply;
    QFile file;
    QString version;
    QString url;
    QString digest;
    QString failWhy;        // errore deciso da noi (troppo grande, disco, nessun dato): poi abort ()
    QElapsedTimer idle;     // tempo senza dati, fuori dalla TX
    qint64 written {0};     // byte nel file .part (compresi quelli di prima, se si riprende)
    qint64 base {0};        // byte gia' nel .part all'inizio: si chiedono solo quelli dopo (Range)
    qint64 size {0};        // dimensione secondo GitHub (0 = non nota)
    int hops {0};
    bool started {false};   // risposta 2xx gia' controllata (206/200, tipo)
    bool resumed {false};   // ripreso da un .part: con uno SHA sbagliato si riscarica da zero, non si scarta
    bool keepPart {false};  // errore passeggero: il .part resta per riprendere
  };

  Updater::Updater (QSettings * settings, QString const& currentVersion, QObject * parent)
    : QObject {parent}
    , settings_ {settings}
    , current_ {currentVersion}
    , net_ {new QNetworkAccessManager {this}}
    , timer_ {new QTimer {this}}
    , askTimer_ {new QTimer {this}}
    , pumpTimer_ {new QTimer {this}}
  {
    timer_->setSingleShot (true);
    timer_->setInterval (kRetryAfterErrorMs);
    connect (timer_, &QTimer::timeout, this, [this] {autoCheck (true);});
    askTimer_->setInterval (kAskEveryMs);
    connect (askTimer_, &QTimer::timeout, this, [this] {maybeAsk ();});
    pumpTimer_->setInterval (kPumpMs);
    connect (pumpTimer_, &QTimer::timeout, this, [this] {pump ();});
    status_ = QCoreApplication::translate ("MainWindow", "Not checked yet");
  }

  // voce 454 seguito: all'uscita il thread di verifica si ferma subito (anche se era in pausa per la TX), cosi'
  // la chiusura di NBMODES non aspetta la scompattazione
  Updater::~Updater ()
  {
    cancel_->store (true);
    pause_->store (false);
    if (dl_ && dl_->reply)
      {
        dl_->reply->disconnect (this);
        dl_->reply->abort ();
      }
    if (dl_) dl_->file.close ();   // il .part resta: al prossimo avvio si riprende da li' (Range)
  }

  bool Updater::enabled () const {return settings_->value ("NBM/Update/Enabled", true).toBool ();}
  void Updater::setEnabled (bool on)
  {
    settings_->setValue ("NBM/Update/Enabled", on);
    if (on && !stagedVersion_.isEmpty () && !confirmed_ && !refused_) askTimer_->start ();   // verifica 451 R5-16
    Q_EMIT stateChanged ();
  }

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

  // voce 454 seguito (verifica 451 punto 1): una cartella sola per versione (prima una per PID, mai cancellata)
  QString Updater::stagingDir (QString const& version) const
  {
    return QDir {stagingRoot ()}.filePath (version::safeName (version));
  }

  QString Updater::readyPath (QString const& version) const
  {
    return QDir {stagingRoot ()}.filePath (version::safeName (version) + ".ready");
  }

  // voce 454 seguito: con due NBMODES aperti, solo uno scarica, scompatta e pulisce; l'altro usa la cartella pronta.
  // Il lucchetto di un processo che non c'e' piu' si riprende da solo (QLockFile guarda il PID); niente scadenza a
  // tempo, perche' una scompattazione in pausa per la TX puo' durare minuti.
  bool Updater::acquireLock ()
  {
    if (lock_) return true;
    // seconda revisione avversaria: se la cartella stessa e' una giunzione o un collegamento (messi da un altro
    // programma), pulizia e scompattazione lavorerebbero dove punta; si toglie il collegamento e si rifa' la cartella
    QFileInfo const root {stagingRoot ()};
    if (root.isSymLink () || root.isJunction ())
      {
        bool const ok = QDir {}.rmdir (stagingRoot ()) || QFile::remove (stagingRoot ());
        LOG_WARN ("AGGIORNAMENTO: " << QDir::toNativeSeparators (stagingRoot ()).toStdString ()
                  << " era un collegamento " << (ok ? "(tolto)" : "(NON tolto: niente aggiornamento)"));
        if (!ok) return false;
      }
    QDir {}.mkpath (stagingRoot ());
    std::unique_ptr<QLockFile> l {new QLockFile {QDir {stagingRoot ()}.filePath (version::stagingLockName ())}};
    l->setStaleLockTime (0);
    if (!l->tryLock (0)) return false;
    lock_ = std::move (l);
    return true;
  }

  // voce 454 seguito (verifica 451 punto 1): via tutto quello che non serve alla versione scelta (keepVersion vuoto:
  // nessuna). Si chiama solo col lucchetto in mano.
  void Updater::cleanStaging (QString const& keepVersion)
  {
    QDir const root {stagingRoot ()};
    if (!root.exists ()) return;
    QString const keep = keepVersion.isEmpty () ? QString {} : version::safeName (keepVersion);
    QStringList failed;   // versioni il cui aggiornamento e' fallito due volte: non si ripropongono, non si tengono
    for (auto const& f : settings_->value ("NBM/Update/Failed").toStringList ()) failed << version::safeName (f);
    int removed = 0;
    for (auto const& fi : root.entryInfoList (QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
      {
        if (version::keepInStaging (fi.fileName (), keep, current_)
            && !(keep.isEmpty () && failed.contains (version::stagingVersionOf (fi.fileName ()))))
          continue;
        if (removeTree (fi.absoluteFilePath ())) ++removed;
      }
    if (removed)
      LOG_INFO ("AGGIORNAMENTO: cancellati " << removed << " elementi vecchi da " << QDir::toNativeSeparators (root.path ()).toStdString ());
  }

  void Updater::start ()
  {
    forgetLegacyToken ();   // voce 454: al primo avvio della versione nuova, con una riga nel registro
#ifndef Q_OS_WIN
    setStatus (QCoreApplication::translate ("MainWindow", "Automatic updates are only available on Windows"));
    return;
#endif
    started_ = true;
    QTimer::singleShot (kStartupCheckDelayMs, this, [this] {autoCheck (false);});
    QTimer::singleShot (kGoodStartMs, this, [this] {dropBackupIfStartedWell ();});
  }

  // IC8TEM-Claude (17/12, voce 454 seguito, IC8TEM: «All'avvio, max 1 al giorno»): il controllo all'avvio si salta se
  // l'ultimo riuscito ha meno di 20 ore (margine sul giorno); la ripresa dopo un errore (V2: «tace e riprova dopo un'ora») non guarda la
  // data, si ferma al primo controllo riuscito. Mai durante la TX: si riprova 30 s dopo. Il controllo a mano dal menu
  // (checkNow (true)) non passa di qui e si fa sempre
  void Updater::autoCheck (bool retry)
  {
    // revisione: gia' in corso (un «Controlla ora» nei primi 90 s), versione gia' pronta o aggiornamenti spenti:
    // niente da fare, e la riga di stato non si tocca
    if (busy_ || !stagedVersion_.isEmpty () || !enabled ()) return;
    if (g_iptt != 0)
      {
        QTimer::singleShot (30 * 1000, this, [this, retry] {autoCheck (retry);});
        return;
      }
    if (!retry)
      {
        auto const last = version::lastCheckFromText (settings_->value (kLastCheckKey).toString ());
        if (!version::startupCheckDue (last, QDateTime::currentDateTimeUtc ()))
          {
            LOG_INFO ("AGGIORNAMENTO: ultimo controllo riuscito " << version::lastCheckText (last).toStdString ()
                      << ", meno di 20 ore fa: niente controllo all'avvio (voce 454, al massimo uno al giorno)");
            setStatus (QCoreApplication::translate ("MainWindow", "Up to date (%1), checked at %2")
                       .arg (current_, last.toLocalTime ().toString ("dd/MM HH:mm")));
            return;
          }
      }
    checkNow (false);
  }

  // controllo riuscito = elenco delle release letto e niente da preparare o da chiedere (aggiornato, o versione gia'
  // scartata). Con una versione nuova trovata la data non si scrive: al prossimo avvio si controlla di nuovo, cosi'
  // uno scaricamento interrotto riprende e una domanda rifiutata si rifa' («lo richiede al prossimo avvio»)
  void Updater::noteCheckOk ()
  {
    timer_->stop ();
    settings_->setValue (kLastCheckKey, version::lastCheckText (QDateTime::currentDateTimeUtc ()));
  }

  void Updater::retryLater ()
  {
    if (started_) timer_->start ();
  }

  // IC8TEM-Claude (17/12, voce 454, IC8TEM: copia di riserva «Fino al primo avvio riuscito»): avvio riuscito = finestra
  // principale aperta e nessuna finestra modale (gli errori di avvio, per esempio jt9 che non parte, sono finestre
  // modali sopra la principale) in due controlli di fila a 60 s l'uno dall'altro (revisione avversaria: il primo
  // controllo arriva 60 s dopo la costruzione, sui PC vecchi la finestra puo' essere aperta da un attimo). Un avvio che
  // si chiude o si blocca prima non arriva qui. Si cancella solo una riserva col segno .nbm-old.ok (copia finita bene);
  // senza segno i file vecchi possono servire e si lasciano. Prima si rinomina (un colpo solo: o c'e' la riserva intera
  // o non c'e'), poi si cancella nel thread dell'aggiornatore, anche i resti di un giro rimasto a meta'. removeTree non
  // entra nei collegamenti; un .nbm-old che e' un collegamento non si tocca.
  void Updater::dropBackupIfStartedWell (int triesLeft, QString const& installDir)
  {
    QDir bin {QCoreApplication::applicationDirPath ()};
    QDir inst = bin;
    if (bin.dirName ().compare ("bin", Qt::CaseInsensitive) == 0) inst.cdUp ();
    if (!installDir.isEmpty ()) inst.setPath (installDir);
    QString const bak = inst.filePath (".nbm-old"), mark = inst.filePath (".nbm-old.ok");
    QFileInfo const bakInfo {bak};
    bool const hasBak = bakInfo.isDir () && !bakInfo.isSymLink () && !bakInfo.isJunction ();
    auto const filters = QDir::Dirs | QDir::Files | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot;
    bool const leftovers = !inst.entryList ({".nbm-old.cancella-*"}, filters).isEmpty ();
    if (!hasBak && QFileInfo::exists (mark)) QFile::remove (mark);   // segno rimasto solo
    bool drop = false;
    if (hasBak && !QFileInfo::exists (mark))
      LOG_WARN ("AGGIORNAMENTO: la copia di riserva " << QDir::toNativeSeparators (bak).toStdString ()
                << " resta: l'ultimo aggiornamento non e' finito bene e i file della versione di prima sono li'");
    else if (hasBak)
      {
        bool shown = false;
        for (auto * w : QApplication::topLevelWidgets ())
          if (w->inherits ("QMainWindow") && w->isVisible ()) {shown = true; break;}
        bool const good = shown && !QApplication::activeModalWidget ();
        if (good && goodStartSeen_) drop = true;
        else
          {
            goodStartSeen_ = good;
            if (triesLeft > 0)
              QTimer::singleShot (kGoodStartMs, this, [this, triesLeft, installDir] {dropBackupIfStartedWell (triesLeft - 1, installDir);});
            return;
          }
      }
    if (drop)
      {
        QString const dropping = inst.filePath (QStringLiteral (".nbm-old.cancella-%1").arg (QCoreApplication::applicationPid ()));
        if (!QDir {}.rename (bak, dropping))
          {
            LOG_WARN ("AGGIORNAMENTO: avvio riuscito, ma la copia di riserva " << QDir::toNativeSeparators (bak).toStdString ()
                      << " non si puo' togliere ora (permessi o file in uso): si riprova al prossimo avvio");
            return;
          }
        QFile::remove (mark);
        LOG_INFO ("AGGIORNAMENTO: avvio riuscito, si cancella la copia di riserva della versione di prima");
      }
    else if (!leftovers) return;
    QString const root = inst.absolutePath ();
    auto * watcher = new QFutureWatcher<bool> {this};
    connect (watcher, &QFutureWatcher<bool>::finished, this, [watcher, root] {
        if (watcher->result ())
          LOG_INFO ("AGGIORNAMENTO: copia di riserva cancellata da " << QDir::toNativeSeparators (root).toStdString ());
        else
          LOG_WARN ("AGGIORNAMENTO: copia di riserva cancellata solo in parte in " << QDir::toNativeSeparators (root).toStdString ()
                    << ": si riprova al prossimo avvio");
        watcher->deleteLater ();
      });
    watcher->setFuture (QtConcurrent::run (workerPool (), [root, filters] {
        bool ok = true;
        QDir const r {root};
        for (auto const& n : r.entryList ({".nbm-old.cancella-*"}, filters))
          ok = removeTree (r.filePath (n)) && ok;
        return ok;
      }));
  }

  void Updater::checkNow (bool manual)
  {
    // IC8TEM-Claude (9/12, voce 29 provata): solo con --test-mode, NBM_UPDATE_RELEASES_FILE indica un file JSON
    // come la risposta di GitHub (/releases): niente rete, niente scaricamento, si mostra solo la scelta
    auto const fakeList = qEnvironmentVariable ("NBM_UPDATE_RELEASES_FILE");
    auto const net = testnet::programUpdate (QStandardPaths::isTestModeEnabled (), !fakeList.isEmpty ());
    // IC8TEM-Claude (18/12, voce 492 secondo punto, IC8TEM: «Sì, niente download in prova»): in --test-mode niente rete
    if (net == testnet::Net::Blocked)
      {
        LOG_INFO ("AGGIORNAMENTO: --test-mode, nessun controllo su GitHub e nessuno scaricamento (prove senza internet)");
        return;
      }
    if (net == testnet::Net::FakeList)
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
        retryLater ();   // solo se il controllo automatico e' partito (start)
        LOG_WARN ("AGGIORNAMENTO: GitHub non risponde (" << http << ", " << reply->errorString ().toStdString () << ")");
        setStatus (QCoreApplication::translate ("MainWindow", "GitHub not reachable: %1").arg (reply->errorString ()));
        return;
      }
    auto const body = reply->readAll ();
    // voce 454 seguito (revisione): una risposta che non e' l'elenco delle release (pagina di accesso di un Wi-Fi,
    // corpo troncato) e' un errore, non un controllo riuscito che fermerebbe i controlli per un giorno
    if (!QJsonDocument::fromJson (body).isArray ())
      {
        busy_ = false;
        retryLater ();
        LOG_WARN ("AGGIORNAMENTO: la risposta di GitHub non e' l'elenco delle release (" << http << ", " << body.size () << " byte)");
        setStatus (QCoreApplication::translate ("MainWindow", "GitHub not reachable: %1").arg (QStringLiteral ("HTTP %1").arg (http)));
        return;
      }
    lastList_ = body;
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
    wantSize_ = pick.size;
    bool const rejectedBefore = !bestVersion.isEmpty () && !fake
        && settings_->value ("NBM/Update/Rejected").toStringList ().contains (version::rejectedKey (bestVersion, bestDigest));
    if (!fake && (bestVersion.isEmpty () || rejectedBefore) && stagedVersion_.isEmpty () && acquireLock ())
      {
        cleanStaging ({});   // voce 454 seguito: niente da preparare, niente da tenere in %TEMP%
        lock_.reset ();
      }
    if (rejectedBefore)
      {
        busy_ = false;
        LOG_INFO ("AGGIORNAMENTO: la " << bestVersion.toStdString () << " era gia' stata scartata con lo stesso digest: non la riscarico");
        noteCheckOk ();   // voce 454 seguito
        setStatus (QCoreApplication::translate ("MainWindow", "Package %1 discarded: checksum does not match").arg (bestVersion));
        return;
      }
    if (bestVersion.isEmpty ())
      {
        busy_ = false;
        LOG_INFO ("AGGIORNAMENTO: nessuna versione piu' recente di " << current_.toStdString () << " (canale "
                  << chan.toStdString () << ", pacchetto windows-" << version::buildArch ().toStdString () << ")");
        if (!fake) noteCheckOk ();   // voce 454 seguito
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
    // voce 454 seguito (revisione): c'e' una versione nuova da preparare o da chiedere: si toglie la data dell'ultimo
    // controllo riuscito, cosi' al prossimo avvio si controlla di nuovo anche se e' passato meno di un giorno (lo
    // scaricamento interrotto riprende, la domanda rifiutata si rifa'), anche dopo un «Controlla ora»
    settings_->remove (kLastCheckKey);
    // IC8TEM-Claude (17/12, voce 454 seguito, verifica 451 punto 1): prima si tolgono le cartelle e i pacchetti
    // vecchi, poi, se la versione e' gia' scompattata e il segno torna, e' pronta subito: niente lettura, niente
    // SHA-256, niente scompattazione a ogni avvio
    bool const locked = acquireLock ();
    if (locked) cleanStaging (bestVersion);
    if (stageIfReady (bestVersion, bestDigest)) return;
    if (!locked)
      {
        busy_ = false;
        retryLater ();
        LOG_INFO ("AGGIORNAMENTO: un'altra finestra di NBMODES sta preparando la " << bestVersion.toStdString () << ": riprovo fra un'ora");
        setStatus (QCoreApplication::translate ("MainWindow", "Another NBMODES window is preparing version %1").arg (bestVersion));
        return;
      }
    // pacchetto gia' scaricato e verificato ma non ancora scompattato (NBMODES chiuso a meta'): si riverifica
    QFileInfo const cached {packagePath (bestVersion)};
    if (cached.exists () && cached.size () > 0 && cached.size () <= kMaxPackageBytes)
      {
        LOG_INFO ("AGGIORNAMENTO: trovata la " << bestVersion.toStdString () << ", gia' scaricata: la riverifico");
        setStatus (QCoreApplication::translate ("MainWindow", "Checking %1…").arg (bestVersion));
        verifyAndStage (bestVersion, bestUrl, bestDigest, true);
        return;
      }
    LOG_INFO ("AGGIORNAMENTO: trovata la " << bestVersion.toStdString () << ", la scarico");
    setStatus (QCoreApplication::translate ("MainWindow", "Downloading %1…").arg (bestVersion));
    download (bestUrl, bestVersion, bestDigest);
  }

  // IC8TEM-Claude (17/12, voce 454 seguito, verifica 451 punto 5): il pacchetto va su <versione>.nbmpkg2.part a pezzi
  // man mano che arriva (prima restava tutto in memoria e poi si copiava in un blocco solo: fino a 400 MB a 32 bit).
  // Durante la TX non si legge: Qt tiene al massimo 512 kB e poi la rete si ferma; pump () riprende a TX finita.
  void Updater::download (QString const& url, QString const& version, QString const& digest, int hops)
  {
    if (!dl_)
      {
        dl_.reset (new Download);
        dl_->version = version;
        dl_->url = url;
        dl_->digest = digest;
        dl_->size = wantSize_;
        dl_->file.setFileName (packagePath (version) + ".part");
        if (!dl_->file.open (QIODevice::ReadWrite))
          {
            downloadFailed (QCoreApplication::translate ("MainWindow", "cannot write %1").arg (QDir::toNativeSeparators (dl_->file.fileName ())));
            return;
          }
        // revisione avversaria: un .part lasciato da uno scaricamento interrotto (rete, TX lunga con la connessione
        // chiusa dal server, NBMODES chiuso) si riprende da dove era arrivato; lo SHA-256 finale resta la garanzia
        qint64 have = dl_->file.size ();
        if (have <= 0 || have > kMaxPackageBytes || (dl_->size > 0 && have >= dl_->size))
          {
            dl_->file.resize (0);
            have = 0;
          }
        dl_->base = have;
        if (have) LOG_INFO ("AGGIORNAMENTO: riprendo lo scaricamento della " << version.toStdString () << " da " << have / 1024 << " kB");
      }
    dl_->file.seek (dl_->base);
    dl_->written = dl_->base;
    dl_->started = false;
    dl_->hops = hops;
    QUrl const u {url};
    // revisione avversaria: solo https (http solo verso questo PC, per la prova); niente file:, data: e simili
    if (u.scheme () != "https" && !(u.scheme () == "http" && QHostAddress {u.host ()}.isLoopback ()))
      {
        downloadFailed (QCoreApplication::translate ("MainWindow", "address not allowed"), dl_->written > 0);   // .part non toccato
        return;
      }
    QNetworkRequest rq {u};
    rq.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    rq.setRawHeader ("User-Agent", QString {"NBMODES-IC8TEM/%1"}.arg (current_).toUtf8 ());
    // niente setTransferTimeout: scatterebbe durante la pausa per la TX; il controllo dei 60 s senza dati e' in pump ()
    if (u.host () == "api.github.com") rq.setRawHeader ("Accept", "application/octet-stream");
    if (dl_->base > 0) rq.setRawHeader ("Range", "bytes=" + QByteArray::number (dl_->base) + '-');
    auto * reply = net_->get (rq);
    reply->setReadBufferSize (kReadBufferBytes);
    dl_->reply = reply;
    dl_->idle.start ();
    connect (reply, &QNetworkReply::readyRead, this, [this] {onDownloadData ();});
    connect (reply, &QNetworkReply::finished, this, [this, reply] {onDownloadFinished (reply);});
    pumpTimer_->start ();
  }

  // prima di scrivere il corpo di una risposta 2xx: tipo, dimensione, ripresa accettata o no. Vuoto = va bene.
  QString Updater::beginBody ()
  {
    if (dl_->started) return {};
    auto * reply = dl_->reply.data ();
    int const status = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
    // seconda revisione avversaria: qualsiasi altra risposta (403, 503, pagina d'errore) non tocca il .part
    if (status != 200 && status != 206)
      {
        dl_->keepPart = dl_->written > 0;
        return QCoreApplication::translate ("MainWindow", "incomplete download");
      }
    dl_->started = true;
    // revisione avversaria: un filtro web che risponde 200 con una sua pagina non e' un digest sbagliato
    if (reply->header (QNetworkRequest::ContentTypeHeader).toString ().startsWith ("text/", Qt::CaseInsensitive))
      {
        dl_->keepPart = dl_->written > 0;   // il .part non e' stato toccato
        return QCoreApplication::translate ("MainWindow", "a web page arrived instead of the package");
      }
    bool lenOk = false;
    qint64 const len = reply->header (QNetworkRequest::ContentLengthHeader).toLongLong (&lenOk);
    if (dl_->base > 0 && status == 206)
      {
        auto const range = reply->rawHeader ("Content-Range");   // "bytes 1234-5678/9999"
        // terza revisione: qui il .part si cancella apposta (keepPart resta falso): un server che risponde sempre con un
        // altro intervallo farebbe riprovare all'infinito la stessa ripresa; da zero invece si guarisce
        if (!range.startsWith ("bytes " + QByteArray::number (dl_->base) + '-'))
          return QCoreApplication::translate ("MainWindow", "incomplete download");
        dl_->resumed = true;
      }
    else if (dl_->base > 0)
      {
        // il server ha ignorato Range (200): si riparte da zero
        if (!dl_->file.resize (0) || !dl_->file.seek (0))
          return QCoreApplication::translate ("MainWindow", "cannot write %1").arg (QDir::toNativeSeparators (dl_->file.fileName ()));
        dl_->base = dl_->written = 0;
      }
    if (lenOk && dl_->base + len > kMaxPackageBytes)
      return QCoreApplication::translate ("MainWindow", "file too large");
    if (dl_->size > 0 && lenOk && dl_->base + len != dl_->size)
      return QCoreApplication::translate ("MainWindow", "size different from GitHub");
    return {};
  }

  void Updater::onDownloadData ()
  {
    if (!dl_ || !dl_->reply || !dl_->failWhy.isEmpty ()) return;
    auto * reply = dl_->reply.data ();
    // seconda revisione avversaria: pump () passa di qui ogni secondo anche prima delle intestazioni; senza codice
    // HTTP non si decide niente (prima si prendeva per un 200 e si azzerava il .part da riprendere)
    auto const code = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute);
    if (!code.isValid ()) return;
    int const http = code.toInt ();
    if (http != 200 && http != 206)
      {
        // corpo di un reindirizzamento o di una pagina d'errore (403, 503...): non va nel file e non si interrompe,
        // la risposta si chiude da sola e onDownloadFinished decide (prova del 17/12: abort () su una 503 faceva
        // registrare a Qt l'errore due volte)
        reply->readAll ();
        return;
      }
    if (g_iptt != 0) return;   // TX: si legge dopo
    QString why = beginBody ();
    while (why.isEmpty () && reply->bytesAvailable () > 0)
      {
        auto const block = reply->read (kChunkBytes);
        if (dl_->written + block.size () > kMaxPackageBytes || (dl_->size > 0 && dl_->written + block.size () > dl_->size))
          why = QCoreApplication::translate ("MainWindow", "file too large");
        else if (dl_->file.write (block) != block.size ())
          why = QCoreApplication::translate ("MainWindow", "cannot write %1").arg (QDir::toNativeSeparators (dl_->file.fileName ()));
        else
          {
            dl_->written += block.size ();
            dl_->idle.restart ();
          }
      }
    if (!why.isEmpty ())
      {
        dl_->failWhy = why;
        // prova del 17/12: abort () chiamato da qui (dentro readyRead, o mentre Qt sta gia' chiudendo una risposta
        // 503) fa emettere a Qt l'errore due volte ("Internal problem") e poi std::bad_alloc: si interrompe al giro
        // dopo del ciclo degli eventi, e solo se la risposta e' ancora aperta e senza errore (una 503 si chiude da sola;
        // abort () fra il suo errore e finished rifarebbe l'errore). Se arriva prima finished, onDownloadFinished legge
        // failWhy e cancella la risposta: col contesto reply, il giro dopo non parte piu'.
        QTimer::singleShot (0, reply, [reply] {
            if (reply->isRunning () && reply->error () == QNetworkReply::NoError) reply->abort ();
          });
      }
  }

  void Updater::onDownloadFinished (QNetworkReply * reply)
  {
    reply->deleteLater ();
    if (!dl_ || dl_->reply != reply) return;
    if (!dl_->failWhy.isEmpty ()) {downloadFailed (dl_->failWhy, dl_->keepPart); return;}
    int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
    if (http >= 300 && http < 400)
      {
        if (dl_->hops >= 5)
          {
            downloadFailed (QCoreApplication::translate ("MainWindow", "too many redirects"), dl_->written > 0);
            return;
          }
        auto const next = reply->url ().resolved (QUrl {QString::fromUtf8 (reply->rawHeader ("Location"))});
        download (next.toString (), dl_->version, dl_->digest, dl_->hops + 1);
        return;
      }
    if (reply->error () != QNetworkReply::NoError)
      {
        // rete caduta o connessione chiusa (anche durante una pausa lunga per la TX): si riprende dal .part
        downloadFailed (reply->errorString (), dl_->written > 0);   // quello che c'e' sul disco e' buono
        return;
      }
    // l'ultimo pezzo (al massimo 512 kB) si scrive anche durante la TX; la verifica poi si mette in pausa da sola
    dl_->failWhy = beginBody ();
    while (dl_->failWhy.isEmpty () && reply->bytesAvailable () > 0)
      {
        auto const block = reply->read (kChunkBytes);
        if (dl_->written + block.size () > kMaxPackageBytes || (dl_->size > 0 && dl_->written + block.size () > dl_->size))
          dl_->failWhy = QCoreApplication::translate ("MainWindow", "file too large");
        else if (dl_->file.write (block) != block.size ())
          dl_->failWhy = QCoreApplication::translate ("MainWindow", "cannot write %1").arg (QDir::toNativeSeparators (dl_->file.fileName ()));
        else
          dl_->written += block.size ();
      }
    bool lenOk = false;
    qint64 const len = reply->header (QNetworkRequest::ContentLengthHeader).toLongLong (&lenOk);
    if (dl_->failWhy.isEmpty () && ((lenOk && len != dl_->written - dl_->base) || dl_->written == 0
                                    || (dl_->size > 0 && dl_->written != dl_->size)))
      {
        dl_->failWhy = QCoreApplication::translate ("MainWindow", "incomplete download");
        dl_->keepPart = dl_->size <= 0 || dl_->written < dl_->size;
      }
    if (dl_->failWhy.isEmpty () && !dl_->file.flush ())
      dl_->failWhy = QCoreApplication::translate ("MainWindow", "cannot write %1").arg (QDir::toNativeSeparators (dl_->file.fileName ()));
    if (!dl_->failWhy.isEmpty ()) {downloadFailed (dl_->failWhy, dl_->keepPart); return;}
    dl_->file.close ();
    QString const part = dl_->file.fileName (), pkg = packagePath (dl_->version);
    QFile::remove (pkg);
    if (!QFile::rename (part, pkg))
      {
        downloadFailed (QCoreApplication::translate ("MainWindow", "cannot write %1").arg (QDir::toNativeSeparators (pkg)));
        return;
      }
    QString const version = dl_->version, url = dl_->url, digest = dl_->digest;
    qint64 const kb = dl_->written / 1024;
    bool const resumed = dl_->resumed;
    dl_.reset ();
    LOG_INFO ("AGGIORNAMENTO: " << version.toStdString () << " scaricata (" << kb << " kB" << (resumed ? ", ripresa" : "") << "), la verifico");
    setStatus (QCoreApplication::translate ("MainWindow", "Checking %1…").arg (version));
    // ripreso: uno SHA sbagliato puo' venire da una release ricaricata a meta' scaricamento, si rifa' da zero una volta
    verifyAndStage (version, url, digest, resumed);
  }

  // voce 454 seguito: un errore di rete o di disco non scarta la release (si riprova fra un'ora o al prossimo avvio)
  void Updater::downloadFailed (QString const& why, bool keepPart)
  {
    QString const version = dl_ ? dl_->version : QString {};
    if (dl_)
      {
        if (dl_->reply) dl_->reply->disconnect (this);
        if (keepPart) dl_->file.close (); else dl_->file.remove ();
        dl_.reset ();
      }
    busy_ = false;
    lock_.reset ();
    retryLater ();
    LOG_WARN ("AGGIORNAMENTO: scaricamento della " << version.toStdString () << " non riuscito: " << why.toStdString ()
              << (keepPart ? " (la parte scaricata resta, si riprende da li')" : ""));
    setStatus (QCoreApplication::translate ("MainWindow", "Download of %1 failed: %2").arg (version, why));
  }

  // ogni secondo durante scaricamento e verifica: pausa durante la TX, ripresa dopo, 60 s senza dati = errore
  void Updater::pump ()
  {
    bool const tx = g_iptt != 0;
    pause_->store (tx);
    if (dl_ && dl_->reply && dl_->failWhy.isEmpty ())
      {
        if (tx)
          dl_->idle.restart ();   // la pausa per la TX non conta come rete ferma
        else
          {
            onDownloadData ();
            if (dl_ && dl_->reply && dl_->failWhy.isEmpty () && dl_->idle.elapsed () > kTransferTimeoutMs)
              {
                dl_->failWhy = QCoreApplication::translate ("MainWindow", "no data for 60 s");
                dl_->keepPart = dl_->written > 0;
                // terza revisione: come in onDownloadData, niente abort () se Qt ha gia' registrato un errore (finished e'
                // gia' in coda e legge failWhy). Regola fissa: dopo abort () non si tocca dl_ (finished arriva dentro abort
                // e downloadFailed lo azzera).
                auto * r = dl_->reply.data ();
                if (r->isRunning () && r->error () == QNetworkReply::NoError) r->abort ();
              }
          }
      }
    if (!dl_ && !working_) pumpTimer_->stop ();
  }

  // versione gia' scompattata agli avvii prima, con il segno che torna: pronta senza altro lavoro
  bool Updater::stageIfReady (QString const& version, QString const& digest)
  {
    QFile mark {readyPath (version)};
    if (!mark.open (QIODevice::ReadOnly)) return false;
    auto const text = mark.read (512);
    mark.close ();
    QString const dir = stagingDir (version);
    qint64 files = 0, bytes = 0;
    if (QFileInfo::exists (QDir {dir}.filePath ("bin/nbmodes.exe"))) countFiles (dir, &files, &bytes);
    if (!version::readyMatches (text, digest, files, bytes))
      {
        // segno vecchio (release ricaricata) o cartella toccata: si rifa' da capo, solo col lucchetto in mano
        if (lock_)
          {
            mark.remove ();
            removeTree (dir);
          }
        return false;
      }
    LOG_INFO ("AGGIORNAMENTO: la " << version.toStdString () << " e' gia' pronta in " << QDir::toNativeSeparators (dir).toStdString ()
              << " (" << files << " file): niente da riscaricare ne' da riscompattare");
    stage (version, digest, bytes);
    return true;
  }

  void Updater::stage (QString const& version, QString const& digest, qint64 bytes)
  {
    busy_ = false;
    settings_->remove ("NBM/Update/IoFailKey");
    settings_->remove ("NBM/Update/IoFailCount");
    stagedVersion_ = version;
    stagedDir_ = stagingDir (version);
    stagedDigest_ = digest;
    confirmed_ = false;
    refused_ = false;
    LOG_INFO ("AGGIORNAMENTO: " << version.toStdString () << " pronta (" << bytes / 1024 << " kB scompattati, SHA-256 verificato) in "
              << QDir::toNativeSeparators (stagedDir_).toStdString () << ": aspetto la conferma dell'operatore");
    if (enabled ())
      setStatus (QCoreApplication::translate ("MainWindow", "Version %1 downloaded and verified: waiting for your OK").arg (version));
    else   // revisione avversaria: «Controlla ora» con gli aggiornamenti spenti; dopo il si' non installerebbe mai
      setStatus (QCoreApplication::translate ("MainWindow", "Version %1 downloaded and verified: turn on automatic updates to install it").arg (version));
    Q_EMIT updateReady (version);
    askTimer_->start ();
    maybeAsk ();
  }

  void Updater::verifyAndStage (QString const& version, QString const& url, QString const& digest, bool fromCache)
  {
    busy_ = true;
    working_ = true;
    pumpTimer_->start ();
    pause_->store (g_iptt != 0);
    QString const dir = stagingDir (version), pkg = packagePath (version), ready = readyPath (version);
    auto * watcher = new QFutureWatcher<Staged> {this};
    connect (watcher, &QFutureWatcher<Staged>::finished, this, [this, watcher, version, url, digest, pkg, fromCache] {
        watcher->deleteLater ();
        working_ = false;
        if (cancel_->load ()) return;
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
            reject (version, digest, QCoreApplication::translate ("MainWindow", "Package %1 discarded: checksum does not match").arg (version), true);
            return;
          }
        if (!r.ok)
          {
            // voce 454 seguito (verifica 451 punto 14): disco pieno, file bloccato o memoria esaurita non scartano la
            // release per sempre; un pacchetto con lo SHA giusto ma rovinato dentro si', e non si tiene
            // seconda revisione avversaria: un pacchetto rovinato preso per memoria mancante si riproverebbe per sempre
            // (SHA-256 e scompattazione ogni ora sui PC vecchi): dopo 3 errori di fila sullo stesso file si scarta
            int fails = 0;
            if (r.ioError)
              {
                auto const key = version::rejectedKey (version, digest);
                fails = settings_->value ("NBM/Update/IoFailKey").toString () == key
                          ? settings_->value ("NBM/Update/IoFailCount", 0).toInt () + 1 : 1;
                settings_->setValue ("NBM/Update/IoFailKey", key);
                settings_->setValue ("NBM/Update/IoFailCount", fails);
              }
            if (r.ioError && fails < 3)
              reject (version, digest, QCoreApplication::translate ("MainWindow", "Version %1 not prepared: %2 (retrying later)").arg (version, r.error), false);
            else
              {
                QFile::remove (pkg);
                reject (version, digest, QCoreApplication::translate ("MainWindow", "Package %1 not valid: %2").arg (version, r.error), true);
              }
            return;
          }
        stage (version, digest, r.bytes);
      });
    auto const pause = pause_, cancel = cancel_;
    std::function<bool ()> const keepGoing = [pause, cancel] {
        while (pause->load () && !cancel->load ()) QThread::msleep (200);
        return !cancel->load ();
      };
    std::function<bool ()> const canceled = [cancel] {return cancel->load ();};
    watcher->setFuture (QtConcurrent::run (workerPool (), [digest, pkg, dir, ready, keepGoing, canceled] {
        return verifyAndUnpack (digest, pkg, dir, ready, keepGoing, canceled);
      }));
  }

  void Updater::reject (QString const& version, QString const& digest, QString const& why, bool persist)
  {
    busy_ = false;
    lock_.reset ();
    if (persist)
      {
        if (!rejected_.contains (version)) rejected_ << version;
        auto keys = settings_->value ("NBM/Update/Rejected").toStringList ();
        auto const key = version::rejectedKey (version, digest);
        if (!keys.contains (key)) keys << key;
        while (keys.size () > 10) keys.removeFirst ();
        settings_->setValue ("NBM/Update/Rejected", keys);
        LOG_WARN ("AGGIORNAMENTO: " << version.toStdString () << " scartata (non si riscarica finche' la release non cambia file): " << why.toStdString ());
      }
    else
      {
        // revisione avversaria: un errore passeggero non fa scegliere una versione piu' vecchia ne' cancellare il
        // pacchetto tenuto; si riprova la stessa fra un'ora (il pacchetto verificato resta, niente riscaricamento)
        retryLater ();
        LOG_WARN ("AGGIORNAMENTO: " << version.toStdString () << " non preparata (si riprova fra un'ora): " << why.toStdString ());
      }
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
    // verifica 451 R5-16: fermo anche con gli aggiornamenti spenti; setEnabled (true) lo riaccende
    if (!s.staged || s.confirmed || s.refused || !s.updatesOn) askTimer_->stop ();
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

  bool Updater::unpack (QIODevice & package, QString const& dir, QString * error, bool * ioError,
                        std::function<bool ()> const& keepGoing)
  {
    // formato: "NBMPKG1\n", poi per ogni file: uint32 lunghezza del percorso, percorso UTF-8,
    // uint32 lunghezza dei dati, dati nel formato di qCompress; un percorso lungo 0 chiude.
    // Voce 454 seguito (verifica 451 punto 5): si legge un file alla volta (in memoria solo quello compresso e quello
    // scompattato), mai il pacchetto intero.
    bool dummy = false;
    bool & io = ioError ? *ioError : dummy;
    io = false;
    if (package.read (kMagic.size ()) != kMagic) {*error = QCoreApplication::translate ("MainWindow", "header"); return false;}
    QDataStream in {&package};
    in.setByteOrder (QDataStream::BigEndian);
    QDir root {dir};
    if (!root.mkpath (".")) {io = true; *error = QCoreApplication::translate ("MainWindow", "folder %1").arg (dir); return false;}
    int files = 0;
    for (;;)
      {
        if (keepGoing && !keepGoing ()) {io = true; *error = QCoreApplication::translate ("MainWindow", "interrupted"); return false;}
        quint32 pathLen = 0, dataLen = 0;
        in >> pathLen;
        if (in.status () != QDataStream::Ok) {*error = QCoreApplication::translate ("MainWindow", "truncated package"); return false;}
        if (!pathLen) break;
        if (pathLen > 4096) {*error = QCoreApplication::translate ("MainWindow", "path too long"); return false;}
        QByteArray path (int (pathLen), '\0');
        if (in.readRawData (path.data (), path.size ()) != path.size ()) {*error = QCoreApplication::translate ("MainWindow", "truncated package"); return false;}
        in >> dataLen;
        // lunghezza oltre la fine del pacchetto = pacchetto rovinato (prima si allocava comunque)
        if (in.status () != QDataStream::Ok || qint64 (dataLen) > package.size () - package.pos ())
          {*error = QCoreApplication::translate ("MainWindow", "truncated package"); return false;}
        QByteArray comp (int (dataLen), '\0');
        if (in.readRawData (comp.data (), comp.size ()) != comp.size ())
          {*error = QCoreApplication::translate ("MainWindow", "truncated package"); return false;}
        auto const rel = QDir::cleanPath (QString::fromUtf8 (path));
        if (rel.startsWith ("..") || rel.contains ("/../") || QDir::isAbsolutePath (rel) || rel.contains (':'))
          {*error = QCoreApplication::translate ("MainWindow", "path not allowed: %1").arg (rel); return false;}
        auto const target = root.filePath (rel);
        QDir {}.mkpath (QFileInfo {target}.absolutePath ());
        // i primi 4 byte di qCompress: lunghezza del file scompattato
        quint32 const declared = comp.size () >= 4 ? (quint32 (uchar (comp[0])) << 24 | quint32 (uchar (comp[1])) << 16
                                                     | quint32 (uchar (comp[2])) << 8 | quint32 (uchar (comp[3]))) : 0;
        auto const raw = qUncompress (comp);
        comp.clear ();
        if (raw.isNull () && dataLen > 4)
          {
            // revisione avversaria: qUncompress non lancia bad_alloc, restituisce vuoto; con una lunghezza plausibile e'
            // memoria che manca (PC a 32 bit acceso da ore), non un pacchetto rovinato: si riprova, non si scarta
            if (declared > 0 && declared < 512u * 1024 * 1024)
              {
                io = true;
                *error = QCoreApplication::translate ("MainWindow", "not enough memory for %1").arg (rel);
              }
            else
              *error = QCoreApplication::translate ("MainWindow", "invalid data in %1").arg (rel);
            return false;
          }
        QFile f {target};
        if (!f.open (QIODevice::WriteOnly) || f.write (raw) != raw.size ())
          {io = true; *error = QCoreApplication::translate ("MainWindow", "cannot write %1").arg (rel); return false;}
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
    {
      // prima di tutto (anche prima di aspettare le altre finestre)
      // voce 454 seguito: la cartella pronta puo' essere rimasta in %TEMP% per giorni (pulizia di Windows, antivirus):
      // se manca un file o cambia una dimensione non si installa a meta', si riscarica
      QFile mark {readyPath (stagedVersion_)};
      QByteArray text;
      if (mark.open (QIODevice::ReadOnly)) text = mark.read (512);
      mark.close ();
      qint64 files = 0, bytes = 0;
      countFiles (stagedDir_, &files, &bytes);
      if (!version::readyMatches (text, stagedDigest_, files, bytes))
        {
          LOG_WARN ("AGGIORNAMENTO: i file pronti della " << stagedVersion_.toStdString () << " in "
                    << QDir::toNativeSeparators (stagedDir_).toStdString () << " non sono piu' completi (" << files
                    << " file): non installo, li riscarico");
          setStatus (QCoreApplication::translate ("MainWindow", "The prepared files of version %1 are incomplete: downloading them again").arg (stagedVersion_));
          if (lock_)
            {
              mark.remove ();
              removeTree (stagedDir_);
            }
          stagedVersion_.clear ();
          stagedDir_.clear ();
          stagedDigest_.clear ();
          confirmed_ = false;
          askTimer_->stop ();
          QTimer::singleShot (5000, this, [this] {checkNow (false);});
          return false;
        }
    }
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
    // IC8TEM-Claude (17/12, voce 454 seguito, sessione generale): sui PC vecchi il disco e' piccolo. Senza spazio per la
    // copia di riserva e per la crescita dei file non si aggiorna (una copia a meta' lascerebbe NBMODES rotto).
    {
      qint64 backup = 0;
      qint64 const need = spaceNeeded (stagedDir_, inst, &backup);
      QStorageInfo const disk {inst};
      if (disk.isValid () && disk.bytesAvailable () >= 0 && disk.bytesAvailable () < need)
        {
          LOG_WARN ("AGGIORNAMENTO: spazio insufficiente su " << QDir::toNativeSeparators (disk.rootPath ()).toStdString () << ": "
                    << disk.bytesAvailable () / (1024 * 1024) << " MB liberi, ne servono " << need / (1024 * 1024)
                    << " (copia di riserva " << backup / (1024 * 1024) << " MB): non aggiorno");
          setStatus (QCoreApplication::translate ("MainWindow", "Not enough disk space on %1 to update safely: %2 MB free, %3 MB needed")
                     .arg (QDir::toNativeSeparators (disk.rootPath ())).arg (disk.bytesAvailable () / (1024 * 1024)).arg (need / (1024 * 1024)));
          return false;
        }
    }
    auto const pid = QString::number (QCoreApplication::applicationPid ());
    auto const nat =[] (QString const& p) {return QDir::toNativeSeparators (p);};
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
    env.insert ("NBM_UPD_BAK", nat (QDir {inst}.filePath (".nbm-old")));
    QString const script = applyScript (pid);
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
    // seconda revisione avversaria: i tentativi si contano per versione (prima un fallimento della 1.11 pesava sulla 1.12)
    int const before = settings_->value ("NBM/Update/Pending").toString () == stagedVersion_
                           ? settings_->value ("NBM/Update/PendingTries", 0).toInt () : 0;
    settings_->setValue ("NBM/Update/Pending", stagedVersion_);
    settings_->setValue ("NBM/Update/PendingFrom", current_);
    settings_->setValue ("NBM/Update/PendingTries", before + 1);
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
        removeTree (stagingRoot ());   // il lucchetto di un'altra istanza viva resta (aperto, non si cancella)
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
