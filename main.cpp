#include <iostream>
#include "widgets/NbmResizeBorder.hpp"
#include <cstdlib>
#include <exception>
#include <stdexcept>
#include <string>
#include <iterator>
#include <algorithm>
#include <ios>
#include <locale>
#include <memory>
#include <fftw3.h>

#include <QApplication>
#include <QIcon>
#include <QAction>
#include <QProcessEnvironment>
#include <QTemporaryFile>
#include <QTemporaryDir>
#include <QDateTime>
#include <QLocale>
#include <QTranslator>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QObject>
#include <QSettings>
#include <QSysInfo>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringList>
#include <QTextStream>
#include <QLockFile>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QSplashScreen>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QTimer>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QByteArray>
#include <QBitArray>
#include <QMetaType>
#include <QPushButton>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QProgressDialog>

#include "ExceptionCatchingApplication.hpp"
#include "lib/nbm_qt_thread_stack.hpp"   // IC8TEM-Claude (20/12, voce 551)
#include "Logger.hpp"
#include "Audio/NbmIqSourceServer.hpp"   // voce 813
#include "PerformanceTrace.hpp"
#include "prerelease_expiry.h"
#include "revision_utils.hpp"
#include "nbm_build_info.h"
#include "nbm_variant.h"   // IC8TEM-Claude 4/12: nome dell'applicazione (normale o COLLAUDO)
#include "widgets/NbmGpu.hpp"
#include "widgets/NbmHostDialogs.hpp"   // voce 481 A14: nbm::totalRamMB
#include "logbook/NbmMaLogFile.hpp"     // voce 584: nbm::malog::farewell
#include "widgets/NbmPanelLines.hpp"
#include "widgets/displaytext.h"
#include <cstring>
#include "widgets/NbmTheme.hpp"
#include "widgets/NbmUiMetrics.hpp"   // IC8TEM-Claude 22/12 voce 554: margini compatti uguali sui tre sistemi
#include "widgets/NbmToolTipWrap.hpp"   // IC8TEM-Claude 9/12 voce 88: fumetti su piu' righe
#include "widgets/NbmWheelGuard.hpp"     // IC8TEM-Claude 10/12 voce 113: rotella su caselle e tendine solo dopo un clic
#include "MetaDataRegistry.hpp"
#include "qt_helpers.hpp"
#include "L10nLoader.hpp"
#include "widgets/NbmStationCheck.hpp"   // IC8TEM-Claude (10/12, voce 211)
#include "widgets/NbmViewCfg.hpp"   // IC8TEM-Claude (11/12, voce 310): testo di --view-cfg
#include "widgets/NbmConsoleOut.hpp"   // IC8TEM-Claude (11/12, voce 310): risposte su file o pipe se l'uscita e' rediretta
#include <QSerialPortInfo>
#include "SettingsGroup.hpp"
//#include "TraceFile.hpp"
#include "WSJTXLogging.hpp"
#include "widgets/NbmCrashReport.hpp"   // IC8TEM-Claude (11/12, voce MSHV 230)
#include "widgets/NbmPowerEvents.hpp"   // IC8TEM-Claude (22/12, voce 604): noReopenQuestion
#include "MultiSettings.hpp"
#include "widgets/NbmImportPending.hpp"
#include "widgets/NbmSupportBundle.hpp"   // IC8TEM-Claude (10/12, voce 153): --support-bundle
#include "widgets/NbmGuiWatch.hpp"        // IC8TEM-Claude (17/12, voce 487): cane da guardia della finestra
#include "widgets/NbmG7.hpp"              // IC8TEM-Claude (17/12, voce 487): attesa della scrittura di CALL3 alla chiusura
#include "widgets/NbmMshvEngine.hpp"      // IC8TEM-Claude (22/12, voce 551): thread di MSHV ancora vivi alla chiusura
#include "widgets/NbmHousekeeping.hpp"   // IC8TEM-Claude (17/12, voce 487): registri vecchi e avanzo della 484
#include <QtConcurrent/QtConcurrentRun>
#include <boost/log/core.hpp>
#include "widgets/NbmInstance.hpp"   // IC8TEM-Claude (10/12, voce 118): gruppo della barra delle applicazioni
#include "widgets/NbmInstanceLock.hpp"   // IC8TEM-Claude (17/12, voce 479): copia appesa, blocco orfano, seconda istanza
#include "widgets/NbmCloseOrder.hpp"     // voce 652: nessuna attesa senza fine alla chiusura
#include "widgets/NbmCloseGuard.hpp"     // voce 652
#include <QElapsedTimer>
#include <QThread>
#include "widgets/NbmKeychain.hpp"   // IC8TEM-Claude (10/12, voce 203): chiave Wavelog nel portachiavi
#include "Configuration.hpp"
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <cerrno>     // voce 652: la copia rimasta viva dopo la chiusura, su Mac e Linux
#include <csignal>
#ifdef Q_OS_MACOS
#include <libproc.h>
#endif
#endif
#include "widgets/mainwindow.h"
#include "Audio/AudioInputSource.hpp"
#include "Audio/soundout.h"
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
#include <QUuid>
#include "BestSPApplicationTestController.hpp"
#include "WaitFeaturesApplicationTestController.hpp"
#include "OperatingBandApplicationTestController.hpp"
#include "Audio/BWFFile.hpp"
#include "Audio/FixtureAudioInput.hpp"
#include "Audio/FixtureSoundOutput.hpp"
#include "Ft8TxLoopbackTestController.hpp"
#include "JttyTxLoopbackTestController.hpp"
#include "WavDecodeTestController.hpp"
#include "LiveAudioTestController.hpp"
#include "ReceiveHandoffTestController.hpp"
#include <QAudioFormat>
#endif
#include "commons.h"
#include "DecoderIpc.hpp"
#include "lib/init_random_seed.h"
#include "Radio.hpp"
#include "models/FrequencyList.hpp"
#include "widgets/SplashScreen.hpp"
#include "widgets/NbmSplashRule.hpp"   // IC8TEM-Claude 17/12, voce 489: una volta a ogni versione
#include "widgets/NbmFontEngine.hpp"   // IC8TEM-Claude 12/12, voce 390 B1
#include "widgets/NbmIniBackup.hpp"   // IC8TEM-Claude 18/12, voce 499: copia di sicurezza del .ini
#include "widgets/NbmFullCopy.hpp"   // IC8TEM-Claude 28/12, voce 798: copia completa in un file
#include "widgets/NbmUpdateRestart.hpp"   // IC8TEM-Claude 20/12, voce 546: riavvio dopo l'aggiornamento
#include "widgets/NbmEqslSecret.hpp"   // IC8TEM-Claude (1/1/2027, voce 942): password eQSL nel portachiavi
#include "widgets/NbmFullProfiles.hpp"   // IC8TEM-Claude 22/12, voce 650: --config e --rig-name
#include "widgets/NbmIqPrograms.hpp"   // voce 650: riavvio se la radio di prima resta bloccata
#include "widgets/MessageBox.hpp"       // last to avoid nasty MS macro definitions
#include "widgets/NbmAircraftAsync.hpp"

extern "C" {
  // Fortran procedures we need
  void four2a_(_Complex float *, int * nfft, int * ndim, int * isign, int * iform, int len);
  void jtty_release_fft_resources();
}

namespace
{
  // IC8TEM-Claude (10/12, voce 203): segreti della Configurazione (chiave API Wavelog/Cloudlog) nel portachiavi del
  // sistema. Un posto per istanza (--rig-name: il nome dell'applicazione lo contiene); in --test-mode un posto a
  // parte, cosi' le prove non toccano mai la chiave vera dell'operatore.
  // voce 942: quelli di eQSL hanno gia' l'istanza nel nome (NbmEqslSecret.hpp), e un'altra istanza puo' leggerli per copiarli
  QString secretService (QString const& account)
  {
    auto const test = QStandardPaths::isTestModeEnabled () ? QStringLiteral ("-test") : QString {};
    if (nbm::eqslsecret::isEqsl (account)) return QStringLiteral ("NBMODES-IC8TEM/eqsl") + test;
    return QStringLiteral ("NBMODES-IC8TEM/wavelog") + test
      + QStringLiteral ("/") + QCoreApplication::applicationName ();
  }

  QString secretLoad (QString const& account)
  {
    return nbm::keychain::available () ? nbm::keychain::load (secretService (account), account) : QString {};
  }

  bool secretStore (QString const& account, QString const& secret)
  {
    if (!nbm::keychain::available ()) return false;
    if (secret.isEmpty ())
      {
        nbm::keychain::remove (secretService (account), account);
        return true;
      }
    return nbm::keychain::store (secretService (account), account, secret);
  }

#if QT_VERSION < QT_VERSION_CHECK (5, 15, 0)
  struct RNGSetup
  {
    RNGSetup ()
    {
      // one time seed of pseudo RNGs from current time
      auto seed = QDateTime::currentMSecsSinceEpoch ();
      qsrand (seed);            // this is good for rand() as well
    }
  } seeding;
#endif

  void safe_stream_QVariant (boost::log::record_ostream& os, QVariant const& v)
  {
    switch (static_cast<QMetaType::Type> (v.type ()))
      {
      case QMetaType::QByteArray:
        os << "0x"
#if QT_VERSION >= QT_VERSION_CHECK (5, 9, 0)
           << v.toByteArray ().toHex (':').toStdString ()
#else
           << v.toByteArray ().toHex ().toStdString ()
#endif
          ;
        break;

      case QMetaType::QBitArray:
        {
          auto const& bits = v.toBitArray ();
          os << "0b";
          for (int i = 0; i < bits.size (); ++ i)
            {
              os << (bits[i] ? '1' : '0');
            }
        }
        break;

      default:
        os << v.toString ();
      }
  }

  QString lock_file_details (QLockFile const& lock, QString const& path)
  {
    QStringList details {QCoreApplication::translate ("main", "Lock file: %1").arg (QDir::toNativeSeparators (path))};
    qint64 pid;
    QString hostname;
    QString appname;
    if (lock.getLockInfo (&pid, &hostname, &appname))
      {
        details << QCoreApplication::translate ("main", "Owner process: %1").arg (pid);
        if (!appname.isEmpty ())
          {
            details << QCoreApplication::translate ("main", "Owner application: %1").arg (appname);
          }
        if (!hostname.isEmpty ())
          {
            details << QCoreApplication::translate ("main", "Owner host: %1").arg (hostname);
          }
      }
    else
      {
        details << QCoreApplication::translate ("main", "Owner information is not available.");
      }
    return details.join ('\n');
  }

  QString diagnostic_text (QString text)
  {
    return text.replace ('\\', "\\\\")
      .replace ('\n', "\\n")
      .replace ('\r', "\\r")
      .replace ('\t', "\\t")
      .replace ('"', "\\\"");
  }

  char const * window_modality_name (Qt::WindowModality modality)
  {
    switch (modality)
      {
      case Qt::NonModal: return "NonModal";
      case Qt::WindowModal: return "WindowModal";
      case Qt::ApplicationModal: return "ApplicationModal";
      }
    return "Unknown";
  }

  void report_unexpected_modal (QWidget const& modal)
  {
    std::cerr << "WSJT-X startup smoke: unexpected modal window:"
              << " class=" << modal.metaObject ()->className ()
              << " objectName=\"" << diagnostic_text (modal.objectName ()).toStdString () << '"'
              << " title=\"" << diagnostic_text (modal.windowTitle ()).toStdString () << '"'
              << " visible=" << (modal.isVisible () ? "true" : "false")
              << " modal=" << (modal.isModal () ? "true" : "false")
              << " modality=" << window_modality_name (modal.windowModality ());

    if (auto const *message_box = qobject_cast<QMessageBox const *> (&modal))
      {
        std::cerr << " text=\"" << diagnostic_text (message_box->text ()).toStdString () << '"'
                  << " informativeText=\""
                  << diagnostic_text (message_box->informativeText ()).toStdString () << '"';
      }
    if (auto const *progress_dialog = qobject_cast<QProgressDialog const *> (&modal))
      {
        std::cerr << " labelText=\""
                  << diagnostic_text (progress_dialog->labelText ()).toStdString () << '"';
      }
    std::cerr << std::endl;
  }

  enum class LockFileAction
  {
    RemoveLockFile,
    Retry,
    Stop
  };

  struct LockFileRemovalResult
  {
    bool removed;
    QString error;
  };

  nbm::instance::LockOwner probe_lock_owner (QLockFile const& lock, QString const& lockPath, qint64& pid);

  LockFileRemovalResult remove_stale_lock_file (QLockFile& lock, QString const& path)
  {
    // voce 681: si guarda adesso, non quando si e' aperto il messaggio: intanto il blocco puo' averlo preso un'altra copia
    qint64 pid = 0;
    if (!nbm::instance::mayRemoveLock (probe_lock_owner (lock, path, pid))) return {false, QString {}};
    if (lock.removeStaleLockFile ())
      {
        return {true, QString {}};
      }

    QFile lock_file {path};
    if (!lock_file.exists ())
      {
        return {true, QString {}};
      }
    if (lock_file.remove ())
      {
        return {true, QString {}};
      }
    return {false, QCoreApplication::translate ("main", "Remove error: %1").arg (lock_file.errorString ())};
  }

  QString no_window_hint (nbm::instance::LockOwner const& owner, qint64 pid);

  // voce 651: i testi di WSJT-X dicono il nome di questo programma. Il testo da tradurre resta quello, tradotto in 37 lingue
  QString our_name (QString text) {return text.replace (QStringLiteral ("WSJT-X"), QStringLiteral (NBM_APP_LABEL));}

  LockFileAction query_lock_file_recovery (QLockFile const& lock, QString const& path)
  {
    qint64 pid = 0;
    auto const owner = probe_lock_owner (lock, path, pid);
    MessageBox message_box {MessageBox::Question
      , QCoreApplication::translate ("main", "Another instance may be running")
      , MessageBox::NoButton};
    message_box.setInformativeText (our_name (QCoreApplication::translate ("main", "WSJT-X could not lock its temporary instance file. "
                                                                 "\n\nIf another WSJT-X window is still running, choose No. "
                                                                 "\nUse a unique rig name to run more than one instance. "
                                                                 "\n\nIf WSJT-X crashed or will not restart, choose Remove Lock File. "
                                                                 "\nChoose Retry after closing the other instance."))
                                    + no_window_hint (owner, pid));
    message_box.setDetailedText (lock_file_details (lock, path));

    auto remove_button = message_box.addButton (QCoreApplication::translate ("main", "Remove Lock File"), MessageBox::ActionRole);
    auto retry_button = message_box.addButton (MessageBox::Retry);
    auto no_button = message_box.addButton (MessageBox::No);
    message_box.setDefaultButton (retry_button);
    message_box.setEscapeButton (no_button);

    if (message_box.exec () == -1)
      {
        return LockFileAction::Stop;
      }
    auto clicked_button = message_box.clickedButton ();
    if (remove_button == clicked_button)
      {
        return LockFileAction::RemoveLockFile;
      }
    if (retry_button == clicked_button)
      {
        return LockFileAction::Retry;
      }
    return LockFileAction::Stop;
  }

  // IC8TEM-Claude (17/12, voce 479, tester IK0LYL Gaetano, IC8TEM: «l'ho terminato con la X praticamente sperando che si
  // riprendesse al riavvio mi è uscita quella dice vuoi una seconda istanza [...] si è riavviato chiedendomi come se
  // fosse la prima volta»): il blocco dell'istanza era di una copia rimasta viva senza finestre dopo la X. Prima di
  // proporre la seconda istanza si guarda chi tiene il blocco (nbm::instance::judge, prova test_nbm_instance_lock):
  // morto -> si riprende la configurazione normale senza chiedere; vivo senza finestre -> si aspetta che finisca di
  // chiudersi; vivo e fermo -> per prima cosa «Chiudi la copia bloccata e riparti normalmente».
  enum class BusyLock
  {
    Retry,            // il blocco ora e' libero (o lo e' diventato): si riprova a prenderlo
    SecondInstance,   // l'operatore vuole una seconda istanza per un'altra radio
    Ask,              // NBMODES aperto davvero (o non si puo' sapere): le domande di sempre
    Quit              // annullato
  };

#ifdef Q_OS_WIN
  struct NbmWindowScan
  {
    DWORD pid;
    int visible = 0;
    int asked = 0;
    bool responds = false;
  };

  BOOL CALLBACK nbm_scan_windows (HWND hwnd, LPARAM lp)
  {
    auto * s = reinterpret_cast<NbmWindowScan *> (lp);
    DWORD p = 0;
    GetWindowThreadProcessId (hwnd, &p);
    if (p != s->pid || !IsWindowVisible (hwnd)) return TRUE;
    ++s->visible;
    // al piu' tre finestre interrogate, 2 s ciascuna: una finestra appesa con SMTO_ABORTIFHUNG risponde subito «no»
    if (!s->responds && s->asked < 3)
      {
        ++s->asked;
        DWORD_PTR result = 0;
        if (SendMessageTimeoutW (hwnd, WM_NULL, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 2000, &result)) s->responds = true;
      }
    return TRUE;
  }

  // percorso dell'eseguibile del processo (QueryFullProcessImageNameW: Windows Vista e successivi, quindi anche Win7)
  QString nbm_process_path (HANDLE h)
  {
    wchar_t buf[1024];
    DWORD n = sizeof buf / sizeof buf[0];
    return QueryFullProcessImageNameW (h, 0, buf, &n) ? QString::fromWCharArray (buf, int (n)) : QString {};
  }
#else
  bool nbm_process_alive (qint64 pid)
  {
    return pid > 0 && (::kill (static_cast<pid_t> (pid), 0) == 0 || EPERM == errno);
  }

  QString nbm_process_path (qint64 pid)
  {
#ifdef Q_OS_MACOS
    char buf[PROC_PIDPATHINFO_MAXSIZE];
    return proc_pidpath (static_cast<int> (pid), buf, sizeof buf) > 0 ? QFile::decodeName (buf) : QString {};
#else
    auto path = QFile::symLinkTarget (QStringLiteral ("/proc/%1/exe").arg (pid));
    auto const gone = QStringLiteral (" (deleted)");   // pacchetto aggiornato con NBMODES aperto
    if (path.endsWith (gone)) path.chop (gone.size ());
    return path;
#endif
  }
#endif

  nbm::instance::LockOwner probe_lock_owner (QLockFile const& lock, QString const& lockPath, qint64& pid)
  {
    nbm::instance::LockOwner o;
    QString host, app;
    pid = 0;
    if (!lock.getLockInfo (&pid, &host, &app) || pid <= 0) return o;
    o.infoKnown = true;
    o.sameHost = nbm::instance::sameComputer (host, QSysInfo::machineHostName ());
#ifndef Q_OS_WIN
    // voce 681: su Linux il nome del computer puo' cambiare con la rete, come sul Mac: se quel processo e' vivo qui ed e' questo
    // programma, il blocco e' di qui
    if (!o.sameHost && nbm_process_alive (pid))
      o.sameHost = nbm::instance::sameProgramName (nbm_process_path (pid), QCoreApplication::applicationFilePath ());
#endif
    if (!o.sameHost) return o;
    o.saidClosing = nbm::instance::saidClosing (lockPath, pid);   // voce 652
#ifdef Q_OS_WIN
    HANDLE h = OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, DWORD (pid));
    if (!h)
      {
        // processo che non si puo' aprire (altro utente, amministratore): esiste, ma non si decide al suo posto
        o.alive = GetLastError () == ERROR_ACCESS_DENIED;
        o.sameProgram = o.alive;
        return o;
      }
    o.alive = WaitForSingleObject (h, 0) == WAIT_TIMEOUT;
    {
      FILETIME created, exited, kernel, user, now;
      if (GetProcessTimes (h, &created, &exited, &kernel, &user))
        {
          GetSystemTimeAsFileTime (&now);
          auto const ticks = [] (FILETIME const& f) {return (qint64 (f.dwHighDateTime) << 32) | f.dwLowDateTime;};
          o.ageMs = (ticks (now) - ticks (created)) / 10000;   // unita' da 100 ns
          if (o.ageMs < 0) o.ageMs = -1;
          auto const taken = QFileInfo {lockPath}.lastModified ();   // voce 652
          if (taken.isValid ()) o.ageMs = nbm::instance::openingAgeMs (o.ageMs, taken.msecsTo (QDateTime::currentDateTime ()));
        }
    }
    auto const path = nbm_process_path (h);
    o.sameProgram = path.isEmpty () || nbm::instance::sameProgramName (path, QCoreApplication::applicationFilePath ());
    CloseHandle (h);
    if (o.alive && o.sameProgram)
      {
        NbmWindowScan scan {DWORD (pid)};
        EnumWindows (nbm_scan_windows, reinterpret_cast<LPARAM> (&scan));
        o.windows = scan.visible;
        o.responds = scan.responds;
      }
#else
    // fuori da Windows QLockFile toglie gia' da solo i blocchi dei processi morti: qui restano quelli vivi (voce 652: ma uno
    // puo' morire mentre lo si aspetta)
    o.alive = nbm_process_alive (pid);
    auto const path = nbm_process_path (pid);
    o.surelyOurs = nbm::instance::sameProgramName (path, QCoreApplication::applicationFilePath ());   // voce 681
    o.sameProgram = path.isEmpty () || nbm::instance::sameProgramName (path, QCoreApplication::applicationFilePath ());
#endif
    return o;
  }

  // aspetta che la copia senza finestre finisca di chiudersi da sola (con una finestrella e «Non aspettare»). Basta che
  // lasci il blocco: il processo puo' restare a dire dov'e' il file della Multi Answer (NbmFarewellAtExit)
  // Revisione: finisce anche se la copia si riprende la finestra (cambio di configurazione: il foglietto sparisce)
  bool wait_owner_exit (qint64 pid, QString const& lockPath, int ms, bool saidClosing)
  {
#ifdef Q_OS_WIN
    HANDLE h = OpenProcess (SYNCHRONIZE, FALSE, DWORD (pid));
    if (!h) return true;
    auto const ended = [h] {return WaitForSingleObject (h, 200) == WAIT_OBJECT_0;};
#else
    auto const ended = [pid] {QThread::msleep (200); return !nbm_process_alive (pid);};
#endif
    QProgressDialog progress {QCoreApplication::translate ("main", "The previous %1 is still closing: waiting for it to finish...")
                                .arg (NBM_APP_LABEL),
                              QCoreApplication::translate ("main", "Don't wait"), 0, ms};
    progress.setWindowTitle (NBM_APP_LABEL);
    progress.setMinimumDuration (500);
    progress.setAutoClose (false);
    QElapsedTimer t;
    t.start ();
    bool gone = false;
    while (!gone && t.elapsed () < ms && !progress.wasCanceled ())
      {
        gone = ended () || !QFile::exists (lockPath);
        if (!gone && saidClosing && !nbm::instance::saidClosing (lockPath, pid)) break;
        progress.setValue (int (std::min<qint64> (t.elapsed (), ms)));
        QCoreApplication::processEvents ();
      }
#ifdef Q_OS_WIN
    CloseHandle (h);
#endif
    return gone;
  }

  // chiude la copia bloccata (come da Gestione attivita'), solo se e' davvero il nostro eseguibile
  bool terminate_owner (qint64 pid, QString& why)
  {
#ifdef Q_OS_WIN
    HANDLE h = OpenProcess (PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, DWORD (pid));
    if (!h)
      {
        why = QStringLiteral ("OpenProcess non riuscito (errore %1)").arg (GetLastError ());
        return false;
      }
    auto const path = nbm_process_path (h);
    if (!path.isEmpty () && !nbm::instance::sameProgramName (path, QCoreApplication::applicationFilePath ()))
      {
        CloseHandle (h);
        why = QStringLiteral ("il PID %1 e' ora di un altro programma (%2)").arg (pid).arg (QFileInfo {path}.fileName ());
        return false;
      }
    bool ok = WaitForSingleObject (h, 0) == WAIT_OBJECT_0;   // si e' chiusa da sola nel frattempo
    if (!ok && TerminateProcess (h, 1))
      ok = WaitForSingleObject (h, 10000) == WAIT_OBJECT_0;
    if (!ok) why = QStringLiteral ("TerminateProcess non riuscito o processo non uscito entro 10 s (errore %1)").arg (GetLastError ());
    CloseHandle (h);
    return ok;
#else
    // «why» va solo nel registro: a video uscirebbe in italiano dentro un messaggio tradotto
    auto const path = nbm_process_path (pid);
    if (nbm_process_alive (pid) && !nbm::instance::sameProgramName (path, QCoreApplication::applicationFilePath ()))
      {
        why = path.isEmpty () ? QStringLiteral ("il PID %1 e' di un altro utente").arg (pid)
                              : QStringLiteral ("il PID %1 non e' questo programma (%2)").arg (pid).arg (QFileInfo {path}.fileName ());
        return false;
      }
    if (::kill (static_cast<pid_t> (pid), SIGKILL) && ESRCH != errno)
      {
        why = qt_error_string (errno);
        return false;
      }
    for (int i = 0; i < 50 && nbm_process_alive (pid); ++i) QThread::msleep (200);   // 10 s, come sopra
    if (!nbm_process_alive (pid)) return true;
    why = QStringLiteral ("processo non uscito entro 10 s");
    return false;
#endif
  }

  // voce 652: che cosa fare se dell'altra copia non si vede nessuna finestra (nbm::instance::mayHaveNoWindow)
  // «close this message»: nell'elenco dei programmi se no ce ne sono due uguali, e uno e' questo
  QString no_window_hint (nbm::instance::LockOwner const& owner, qint64 pid)
  {
    if (!nbm::instance::mayHaveNoWindow (owner)) return {};
#if defined (Q_OS_WIN)
    return QStringLiteral ("\n\n") + QCoreApplication::translate ("main", "If you do not see the window of the copy already open, "
                                                                  "wait a minute: it may still be starting. If nothing appears, "
                                                                  "close this message, end %1 (process %2) in Task Manager and "
                                                                  "start %3 again.")
      .arg (QFileInfo {QCoreApplication::applicationFilePath ()}.fileName ()).arg (pid).arg (NBM_APP_LABEL);
#elif defined (Q_OS_MACOS)
    Q_UNUSED (pid);
    return QStringLiteral ("\n\n") + QCoreApplication::translate ("main", "If you do not see the window of the copy already open, "
                                                                  "wait a minute: it may still be starting. If nothing appears, "
                                                                  "close this message, press Option-Command-Esc, choose %1 "
                                                                  "in the list, click Force Quit and start it again.")
      .arg (NBM_APP_LABEL);
#else
    return QStringLiteral ("\n\n") + QCoreApplication::translate ("main", "If you do not see the window of the copy already open, "
                                                                  "wait a minute: it may still be starting. If nothing appears, "
                                                                  "close this message, close process %1 (system monitor, or "
                                                                  "kill -9 %1) and start %2 again.")
      .arg (pid).arg (NBM_APP_LABEL);
#endif
  }

  BusyLock ask_about_stuck_copy (QLockFile& lock, QString const& path, qint64 pid, bool said, bool offerSecond, QStringList& notes)
  {
    // voce 652: col foglietto e' quasi sempre una copia sana che salva o finisce un'importazione di QSO (la chiusura l'aspetta
    // senza limite), o l'operatore non ha voluto aspettare: lo si dice, e Invio non la uccide mentre scrive il log. Per una
    // copia bloccata il pulsante di serie resta quello della voce 479
    QMessageBox box {QMessageBox::Warning, NBM_APP_LABEL,
                     (said ? QCoreApplication::translate ("main", "%1 is still closing: it may be saving its files or "
                                                                  "finishing a QSO import.")
                           : QCoreApplication::translate ("main", "%1 is already running, but that copy does not respond "
                                                                  "(it may have got stuck while closing).")).arg (NBM_APP_LABEL)};
    if (said)
      {
        box.setInformativeText (QCoreApplication::translate ("main", "Wait a minute, then start it again. Closing it by force "
                                                                     "now could leave the log half written."));
      }
    else
      {
#ifdef Q_OS_WIN
        box.setInformativeText (QCoreApplication::translate ("main", "«Close the stuck copy and start normally» closes it as "
                                                                     "Task Manager would and starts with your usual settings."));
#else
        box.setInformativeText (QCoreApplication::translate ("main", "«Close the stuck copy and start normally» closes it and "
                                                                     "starts with your usual settings."));
#endif
      }
    auto * close_button = box.addButton (QCoreApplication::translate ("main", "Close the stuck copy and start normally"),
                                         QMessageBox::AcceptRole);
    QPushButton * second_button = offerSecond
      ? box.addButton (QCoreApplication::translate ("main", "Second instance for another radio..."), QMessageBox::ActionRole)
      : nullptr;
    auto * cancel_button = box.addButton (QMessageBox::Cancel);
    box.setDefaultButton (said ? cancel_button : close_button);
    box.setEscapeButton (cancel_button);
    box.exec ();
    if (box.clickedButton () == close_button)
      {
        // voce 652, revisione: mentre il messaggio era a video quella copia puo' essersi chiusa, o avere di nuovo la finestra
        // (cambio di configurazione) e trasmettere: si guarda ancora, e si uccide solo se e' bloccata adesso
        qint64 pid_now = 0;
        auto const now = probe_lock_owner (lock, path, pid_now);
        auto const verdict = pid_now == pid ? nbm::instance::afterWait (now, said) : nbm::instance::LockVerdict::Orphan;
        if (verdict == nbm::instance::LockVerdict::Running) return BusyLock::Ask;
        if (verdict != nbm::instance::LockVerdict::Hung) return BusyLock::Retry;
        QString why;
        if (terminate_owner (pid, why))
          {
            notes << QStringLiteral ("Avvio: copia bloccata (PID %1) chiusa su richiesta dell'operatore, si riparte "
                                     "con la configurazione normale").arg (pid);
            return BusyLock::Retry;
          }
        notes << QStringLiteral ("Avvio: la copia bloccata (PID %1) non si e' potuta chiudere: %2").arg (pid).arg (why);
#ifndef Q_OS_WIN
        QMessageBox::warning (nullptr, NBM_APP_LABEL,
                              QCoreApplication::translate ("main", "The stuck copy could not be closed. Restart the "
                                                                   "computer, then start %1 again.").arg (NBM_APP_LABEL));
#else
        // IC8TEM-Claude (17/12, voce 479, IK0LYL: «impossibile chiudere da gestione attività in windows»): se nemmeno
        // TerminateProcess la chiude, la copia e' ferma dentro il driver della porta della radio (USB-seriale): Windows
        // la chiude solo quando il driver molla la chiamata, e di solito basta staccare il cavo USB della radio
        QMessageBox::warning (nullptr, NBM_APP_LABEL,
                              QCoreApplication::translate ("main", "Windows cannot close the stuck copy (%1): it is "
                                                                   "held inside the driver of the radio's port.\n\n"
                                                                   "Unplug the radio's USB cable for a few seconds (or "
                                                                   "switch the radio off), plug it in again and start %2 "
                                                                   "again. If it is still stuck, restart Windows.").arg (why, NBM_APP_LABEL));
#endif
        return BusyLock::Quit;
      }
    if (second_button && box.clickedButton () == second_button) return BusyLock::SecondInstance;
    return BusyLock::Quit;
  }

  BusyLock resolve_busy_lock (QLockFile& lock, QString const& path, bool offerSecond, QStringList& notes)
  {
    qint64 pid = 0;
    auto owner = probe_lock_owner (lock, path, pid);
    auto verdict = nbm::instance::judge (owner);
    bool const waited = verdict == nbm::instance::LockVerdict::Closing;
    if (waited)
      {
        auto const wait = nbm::instance::closingWaitMs (owner);
        bool const said = owner.saidClosing;
        notes << QStringLiteral ("Avvio: la copia precedente (PID %1) e' viva senza finestre, si aspetta che finisca di "
                                 "chiudersi (al massimo %2 s)").arg (pid).arg (wait / 1000);
        wait_owner_exit (pid, path, wait, said);
        owner = probe_lock_owner (lock, path, pid);
        verdict = owner.infoKnown ? nbm::instance::afterWait (owner, said) : nbm::instance::LockVerdict::Orphan;
      }
    auto const holder = pid;
    switch (verdict)
      {
      case nbm::instance::LockVerdict::Orphan:
        {
          auto const removal = remove_stale_lock_file (lock, path);
          notes << QStringLiteral ("Avvio: blocco dell'istanza orfano (PID %1 non piu' attivo): %2").arg (pid)
            .arg (removal.removed ? QStringLiteral ("tolto, configurazione normale") : QStringLiteral ("non tolto: ")
                  + (removal.error.isEmpty () ? QStringLiteral ("l'ha preso un'altra copia") : removal.error));
          return removal.removed ? BusyLock::Retry : BusyLock::Ask;
        }
      case nbm::instance::LockVerdict::Hung:
        // revisione: una finestra occupata per piu' di 2 s (decodifica pesante su un PC lento) non e' una copia
        // bloccata: si riprova due volte, 3 s l'una dall'altra, prima di proporre di chiuderla
        for (int again = 0; again < 2 && owner.windows > 0 && !owner.responds; ++again)
          {
            QThread::msleep (3000);
            owner = probe_lock_owner (lock, path, pid);
            // voce 652: la finestra era ferma dentro la chiusura, e adesso non c'e' piu': al giro dopo la si aspetta
            if (!waited && nbm::instance::judge (owner) == nbm::instance::LockVerdict::Closing) return BusyLock::Retry;
          }
        if (!owner.infoKnown || !owner.alive) return BusyLock::Retry;   // si e' chiusa nel frattempo
        // voce 652, terza revisione: con due doppi clic il blocco puo' averlo preso l'altro NBMODES nuovo, ancora alla schermata
        // d'avvio: non e' lui che non risponde
        if (pid != holder) return BusyLock::Retry;
        if (owner.windows > 0 && owner.responds) return BusyLock::Ask;
        notes << QStringLiteral ("Avvio: la copia precedente (PID %1, finestre visibili %2) non risponde").arg (pid).arg (owner.windows);
        return ask_about_stuck_copy (lock, path, pid, owner.saidClosing, offerSecond, notes);
      case nbm::instance::LockVerdict::Closing:   // voce 652: ha cominciato a chiudersi mentre si aspettava: ancora un giro
        return BusyLock::Retry;
      case nbm::instance::LockVerdict::Running:
        break;
      }
    return BusyLock::Ask;
  }

  bool test_mode_requested (int argc, char * argv[])
  {
    for (int i = 1; i < argc; ++i)
      {
        if (QByteArray {argv[i]} == QByteArrayLiteral ("--test-mode")) return true;
      }
    return false;
  }
}

namespace
{
  // IC8TEM-Claude (22/12, voce 584): file della Multi Answer divisa, detto a chi ha risposto «Si'» alla chiusura. Si dichiara
  // prima del blocco dell'istanza e della memoria del decoder, cosi' il suo distruttore gira dopo i loro: radio e TX chiuse,
  // finestra principale distrutta, tutto salvato, e NBMODES si puo' gia' riaprire mentre l'avviso resta a video
  struct NbmFarewellAtExit
  {
    ~NbmFarewellAtExit ()
    {
      auto const bye = nbm::malog::farewell ();
      if (bye.text.isEmpty ()) return;
      try
        {
          QSqlDatabase::database (QLatin1String (QSqlDatabase::defaultConnection), false).close ();
          QFile::remove (bye.noticeFile);   // prima della finestra: un NBMODES riaperto intanto puo' scriverne uno suo
          QMessageBox box {QMessageBox::Information, bye.title, bye.text, QMessageBox::NoButton, nullptr};
          auto * open = box.addButton (bye.openLabel, QMessageBox::ActionRole);
          auto * close = box.addButton (bye.closeLabel, QMessageBox::RejectRole);
          box.setDefaultButton (close);
          box.setEscapeButton (close);
          box.setTextInteractionFlags (Qt::TextSelectableByMouse);
          nbm::closing::guard ().stop ();   // voce 652: qui si aspetta l'operatore
          box.exec ();
          if (box.clickedButton () == open) QDesktopServices::openUrl (QUrl::fromLocalFile (bye.dir));
          nbm::closing::guard ().start ();
        }
      catch (...) {}
    }
  };
}

int main(int argc, char *argv[])
{
  // NBMODES-IC8TEM (P1): sonda della GPU in un processo separato, cosi' il driver OpenGL
  // (decine di MB) si carica nel programma solo se il waterfall usa davvero la GPU
  for (int i = 1; i < argc; ++i)
    if (0 == std::strcmp (argv[i], "--nbm-gpu-probe")) return nbm::runGpuProbe (argc, argv);
  // IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): il ricevitore di MAP65 e
  // QMAP aperti da soli, in un processo senza finestra e senza radio (Audio/NbmIqSourceLink.hpp)
  for (int i = 1; i < argc; ++i)
    if (0 == std::strcmp (argv[i], "--iq-source")) return nbm::iqSourceMain (argc, argv);

  PerformanceTrace::begin_run ("startup", "initial");
  PerformanceTrace::Phase process_bootstrap {"process.bootstrap"};
  init_random_seed ();

  // make the Qt type magic happen
  Radio::register_types ();
  register_types ();

  if (test_mode_requested (argc, argv)) QStandardPaths::setTestModeEnabled (true);
  QApplication::setAttribute (Qt::AA_EnableHighDpiScaling);

  auto env = QProcessEnvironment::systemEnvironment ();
  // IC8TEM-Claude (20/12, voce 546, IU1DOF, IC8TEM: «appena si aggiorna lui si riavvia e recupera le impostazioni»):
  // questo NBMODES l'ha avviato lo script di aggiornamento? (variabile NBM_UPD_RESTART, vedi widgets/NbmUpdateRestart.hpp).
  // Le variabili si tolgono subito, anche da «env» (che MainWindow passa al decoder): i processi figli e un NBMODES
  // riavviato piu' tardi non le ereditano
  auto const nbm_update_restart = nbm::updrestart::fromEnvironment (env);
  nbm::updrestart::clearEnvironment ();
  for (auto const& n : nbm::updrestart::envNames ()) env.remove (n);

  // IC8TEM-Claude (12/12, voce 390 B1, IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU e
  // RAM»; scelto «A1 A2 B1 B5»): motore dei caratteri FreeType al posto di GDI (widgets/NbmFontEngine.hpp). Si passa
  // con QT_QPA_PLATFORM solo per la nascita di QApplication e poi si toglie: argv resta quello vero (Qt rilegge gli
  // argomenti Unicode da Windows solo se argv non è cambiato: --rig-name con lettere accentate) e i processi figli
  // non ereditano niente. Non se chi avvia ha già scelto la piattaforma (-platform o QT_QPA_PLATFORM)
#ifdef Q_OS_WIN
  bool nbm_freetype = false;
  bool nbm_platform_given = false;   // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): per il menu Vista (nbmFontEngineForced)
  {
    bool platformGiven = qEnvironmentVariableIsSet ("QT_QPA_PLATFORM");
    for (int i = 1; i < argc && !platformGiven; ++i)
      platformGiven = 0 == std::strcmp (argv[i], "-platform") || 0 == std::strcmp (argv[i], "--platform");
    nbm_platform_given = platformGiven;
    if (!platformGiven && nbm::fontengine::wantFreeType (test_mode_requested (argc, argv)))
      {
        qputenv ("QT_QPA_PLATFORM", "windows:fontengine=freetype");
        nbm_freetype = true;
      }
  }
#endif
  // IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»): fuori da Windows
  // SIGPIPE ignorato prima di tutto (una scrittura su un socket o una pipe chiusa da' EPIPE invece di chiudere il
  // programma senza traccia). Su Windows non fa niente.
  nbm::crash::ignoreBrokenPipe ();
  nbm::noReopenQuestion ();   // voce 604: solo Mac
  ExceptionCatchingApplication a(argc, argv);
  // IC8TEM-Claude (20/12, voce 551): pool globale di QtConcurrent (decodifica veloce JT9, WAV, ricerca della radio con
  // Hamlib...) con la pila sicura sul Mac (16 MB invece di 512 KB) prima che nasca il primo thread; Windows invariato
  nbm::applySafeStack (QThreadPool::globalInstance ());
#ifdef Q_OS_WIN
  if (nbm_freetype) qunsetenv ("QT_QPA_PLATFORM");
#endif
#ifdef Q_OS_WIN
  a.setProperty ("nbmFontEngine", nbm_freetype ? QStringLiteral ("FreeType") : QStringLiteral ("GDI"));   // voce 390 B1: per il registro e il menu Vista
  // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): piattaforma scelta da chi avvia (-platform o QT_QPA_PLATFORM):
  // la voce FreeType del menu Vista non cambierebbe niente al riavvio, va disattivata come con NBM_FONT_ENGINE
  a.setProperty ("nbmFontEngineForced", nbm_platform_given);
  // revisione: il menu Vista scrive lo stesso file letto qui (le prove automatiche accendono il modo prova dopo)
  a.setProperty ("nbmFontTestMode", test_mode_requested (argc, argv));
#endif
  // IC8TEM-Claude (22/12, voce 554, IW1ACL: «troppo spazio perso» su Linux e Mac): margini, spazi e barre compatti come su
  // Windows, qualunque sia lo stile del sistema; prima dei fogli di stile, che si appoggiano a questo stile
  nbm::uimetrics::install (a, test_mode_requested (argc, argv));
  nbm::installToolTipWrap (&a);   // IC8TEM-Claude 9/12 voce 88: fumetti lunghi a capo in tutto il programma
  nbm::installWheelGuard (&a);     // IC8TEM-Claude 10/12 voce 113: rotella su caselle e tendine solo dopo un clic
  bool startup_smoke_test {false};
  bool automated_test {false};
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
  bool live_audio_test {false};
  bool jtty_live_audio_test {false};
  bool jtty_tx_loopback_test {false};
  bool ft8_tx_loopback_test {false};
  bool receive_handoff_test {false};
  bool qso_completion_test {false};
  bool best_sp_test {false};
  bool wait_features_test {false};
  bool operating_band_test {false};
  bool jt4_wav_test {false};
  bool jt9_wav_test {false};
  bool jt65_wav_test {false};
  bool q65_wav_test {false};
  bool fst4_wav_test {false};
  bool fst4w_wav_test {false};
  unsigned test_audio_speed {1};
#endif
  try
    {
      // LOG_INfO ("+++++++++++++++++++++++++++ Resources ++++++++++++++++++++++++++++");
      // {
      //   QDirIterator resources_iter {":/", QDirIterator::Subdirectories};
      //   while (resources_iter.hasNext ())
      //     {
      //       LOG_INFO (resources_iter.next ());
      //     }
      // }
      // LOG_INFO ("--------------------------- Resources ----------------------------");

      QLocale locale;              // get the current system locale

      // reset the C+ & C global locales to the classic C locale
      std::locale::global (std::locale::classic ());

      // Override programs executable basename as application name.
      a.setApplicationName (NBM_APP_NAME); // IC8TEM: own name, own settings folder, UDP id (NBMODES-COLLAUDO nella build di collaudo)
      a.setApplicationVersion (QStringLiteral (NBM_VERSION_STR)); // IC8TEM: NBMODES-IC8TEM version; WSJT-X base in program_title
      a.setWindowIcon (QIcon {QStringLiteral (":/icon_128x128.png")}); // IC8TEM: icona NBM in tutte le finestre
      nbm::installResizeBorder ();   // IC8TEM: bordi delle finestre piu' facili da prendere (Windows)

      QCommandLineParser parser;
      parser.setApplicationDescription ("\n" PROJECT_DESCRIPTION);
      auto help_option = parser.addHelpOption ();
      auto version_option = parser.addVersionOption ();

      // support for multiple instances running from a single installation
      QCommandLineOption rig_option (QStringList {} << "r" << "rig-name"
                                     , "Where <rig-name> is for multi-instance support."
                                     , "rig-name");
      parser.addOption (rig_option);

      QCommandLineOption n1mm_tcp_port_option (QStringList {} << "p" << "n1mm-tcp-port" << "n1mm_tcp_port"
                                        , "N1MM Logger+ TCP port number."
                                        , "TCP port");
      parser.addOption (n1mm_tcp_port_option);

      QCommandLineOption mode_option (QStringList {} << "mode"
                                     , "Startup mode (ft8, ft4, jtty)."
                                     , "mode");
      parser.addOption (mode_option);

      // support for start up configuration
      QCommandLineOption cfg_option (QStringList {} << "c" << "config"
                                     , "Start with this profile (radio, audio and settings). With --rig-name, a profile that only "
                                       "the main instance has is copied from there."   // voce 650
                                     , "profile");
      parser.addOption (cfg_option);

      // support for UI language override (useful on Windows)
      QCommandLineOption lang_option (QStringList {} << "l" << "language"
                                     , "Where <language> is <lang-code>[-<country-code>]."
                                     , "language");
      parser.addOption (lang_option);

      QCommandLineOption test_option (QStringList {} << "test-mode"
                                      , "Writable files in test location.  Use with caution, for testing only.");
      parser.addOption (test_option);

      QCommandLineOption startup_smoke_test_option (
        QStringList {} << "startup-smoke-test",
        "Start the application, process initial GUI events, and exit.");
      parser.addOption (startup_smoke_test_option);

      // NBMODES-IC8TEM (rc5): collaudo automatico completo, senza radio, risultati in C:\nbtests
      QCommandLineOption nbm_autotest_option (QStringList {} << "collaudo-auto",
        "NBMODES: run the unattended test suite (no radio, never transmits), then exit.");
      parser.addOption (nbm_autotest_option);
      // IC8TEM-Claude (10/12, voce 147, IU5HIU: «un parametro che forza il setup», «uno che tipo --display che gli fa dire
      // dove prende i vari cfg di setup», «--force-setup e --view-cfg tipo», «i soliti minimali di tutti i sw»):
      // --help e --version c'erano gia'
      QCommandLineOption nbm_force_setup_option (QStringList {} << "force-setup",
        "Show the first-run setup window again (import of QSOs and of settings from WSJT-X/JTDX/MSHV, then Settings). "
        "Nothing is deleted.");
      parser.addOption (nbm_force_setup_option);
      QCommandLineOption nbm_view_cfg_option (QStringList {} << "view-cfg",
        "Show where this instance keeps its settings (.ini), logs, error reports, CALL3.TXT, data and WAV folders, "
        "the radio, callsign and locator set, whether the first-run setup is done and the serial ports found, then exit. "
        "Use it with --rig-name=<name> for another instance.");
      parser.addOption (nbm_view_cfg_option);
      // IC8TEM-Claude (10/12, voce 153): pacchetto per l'assistenza dalla riga di comando, accanto a --view-cfg
      QCommandLineOption nbm_support_bundle_option (QStringList {} << "support-bundle",
        "Create the support package (.zip with the verbose log, the settings without passwords and a system "
        "description) on the Desktop, then exit. Use it with --rig-name=<name> for another instance.");
      parser.addOption (nbm_support_bundle_option);
      // IC8TEM-Claude (10/12, voce 211, idea da Shack-Doctor di KF0OZX): controllo della stazione senza aprire il
      // programma, accanto a --view-cfg. Legge soltanto.
      QCommandLineOption nbm_check_option (QStringList {} << "check",
        "Check this station (COM ports, sound cards, other radio programs, Windows clock, UDP to the log, what changed) "
        "without starting the program, then exit. Read-only. Use it with --rig-name=<name> for another instance.");
      parser.addOption (nbm_check_option);

#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
      QCommandLineOption live_audio_test_option (
        QStringList {} << "live-audio-test",
        "Feed a WAV fixture through the live receive path.", "wav-path");
      parser.addOption (live_audio_test_option);
      QCommandLineOption live_audio_expected_option (
        QStringList {} << "live-audio-expected",
        "Expected decoder output used by --live-audio-test.", "expected-path");
      parser.addOption (live_audio_expected_option);
      QCommandLineOption live_audio_data_dir_option (
        QStringList {} << "live-audio-data-dir",
        "Shipped decoder data used by --live-audio-test.", "directory");
      parser.addOption (live_audio_data_dir_option);
      QCommandLineOption live_audio_scheduling_option (
        QStringList {} << "live-audio-ft8-stages",
        "Check ordinary FT8 scheduling with two or three stages.", "count");
      parser.addOption (live_audio_scheduling_option);
      QCommandLineOption jtty_live_audio_test_option (
        QStringList {} << "jtty-live-audio-test",
        "Feed a WAV fixture through the live JTTY receive path.", "wav-path");
      parser.addOption (jtty_live_audio_test_option);
      QCommandLineOption jtty_live_audio_expected_option (
        QStringList {} << "jtty-live-audio-expected",
        "Expected message used by --jtty-live-audio-test.", "text-path");
      parser.addOption (jtty_live_audio_expected_option);
      QCommandLineOption jtty_tx_loopback_test_option (
        QStringList {} << "jtty-tx-loopback-test",
        "Capture two gaplessly queued JTTY messages to a WAV file.", "wav-path");
      parser.addOption (jtty_tx_loopback_test_option);
      QCommandLineOption ft8_tx_loopback_test_option (
        QStringList {} << "ft8-tx-loopback-test",
        "Capture one period-aligned FT8 transmission to a WAV file.", "wav-path");
      parser.addOption (ft8_tx_loopback_test_option);
      QCommandLineOption receive_handoff_test_option (
        QStringList {} << "receive-handoff-test",
        "Backlog two synthetic periods at the MainWindow receive boundary.");
      parser.addOption (receive_handoff_test_option);
      QCommandLineOption qso_completion_test_option (
        QStringList {} << "qso-completion-test",
        "Exercise QSO completion with automatic, prompt, or disabled logging; append -keep, -keep-call, or -keep-grid to retain fields.", "profile");
      parser.addOption (qso_completion_test_option);
      QCommandLineOption best_sp_test_option (
        QStringList {} << "best-sp-test",
        "Exercise Best S+P through the application with a scripted decoder and silent audio.");
      parser.addOption (best_sp_test_option);
      QCommandLineOption wait_features_test_option (
        QStringList {} << "wait-features-test",
        "Exercise Wait features through the application with a scripted decoder and silent audio.");
      parser.addOption (wait_features_test_option);
      QCommandLineOption operating_band_test_option (
        QStringList {} << "operating-band-test",
        "Exercise operating-band transitions and frequency-editor presentation with isolated fixtures.");
      parser.addOption (operating_band_test_option);
      QCommandLineOption jt4_wav_test_option (
        QStringList {} << "jt4-wav-test",
        "Decode a JT4 WAV through the application and repeat the decode.", "wav-path");
      parser.addOption (jt4_wav_test_option);
      QCommandLineOption jt4_wav_expected_option (
        QStringList {} << "jt4-wav-expected",
        "Message that must appear during both JT4 WAV decodes.", "message");
      parser.addOption (jt4_wav_expected_option);
      QCommandLineOption jt9_wav_test_option (
        QStringList {} << "jt9-wav-test",
        "Decode a JT9 WAV through the application and repeat the decode.", "wav-path");
      parser.addOption (jt9_wav_test_option);
      QCommandLineOption jt9_wav_expected_option (
        QStringList {} << "jt9-wav-expected",
        "Message that must appear during both JT9 WAV decodes.", "message");
      parser.addOption (jt9_wav_expected_option);
      QCommandLineOption jt65_wav_test_option (
        QStringList {} << "jt65-wav-test",
        "Decode a JT65 WAV through the application and repeat the decode.", "wav-path");
      parser.addOption (jt65_wav_test_option);
      QCommandLineOption jt65_wav_expected_option (
        QStringList {} << "jt65-wav-expected",
        "Message that must appear during both JT65 WAV decodes.", "message");
      parser.addOption (jt65_wav_expected_option);
      QCommandLineOption q65_wav_test_option (
        QStringList {} << "q65-wav-test",
        "Decode a Q65 WAV through the application and repeat the decode.", "wav-path");
      parser.addOption (q65_wav_test_option);
      QCommandLineOption q65_wav_expected_option (
        QStringList {} << "q65-wav-expected",
        "Message that must appear during both Q65 WAV decodes.", "message");
      parser.addOption (q65_wav_expected_option);
      QCommandLineOption fst4_wav_test_option (
        QStringList {} << "fst4-wav-test",
        "Decode a FST4 WAV through the application and repeat the decode.", "wav-path");
      parser.addOption (fst4_wav_test_option);
      QCommandLineOption fst4_wav_expected_option (
        QStringList {} << "fst4-wav-expected",
        "Message that must appear during both FST4 WAV decodes.", "message");
      parser.addOption (fst4_wav_expected_option);
      QCommandLineOption fst4w_wav_test_option (
        QStringList {} << "fst4w-wav-test",
        "Decode a FST4W WAV through the application and repeat the decode.", "wav-path");
      parser.addOption (fst4w_wav_test_option);
      QCommandLineOption fst4w_wav_expected_option (
        QStringList {} << "fst4w-wav-expected",
        "Message that must appear during both FST4W WAV decodes.", "message");
      parser.addOption (fst4w_wav_expected_option);
      QCommandLineOption test_audio_speed_option (
        QStringList {} << "test-audio-speed",
        "JTTY fixture delivery speed (integer 1 through 4).", "factor", "1");
      parser.addOption (test_audio_speed_option);
#endif

      if (!parser.parse (a.arguments ()))
        {
#if defined (Q_OS_WIN)
          // IC8TEM-Claude (11/12, voce 310): con l'uscita di errore rediretta (2> errore.txt) il testo va li', senza finestra
          if (!nbm::console::writeIfRedirected (parser.errorText (), true))
            MessageBox::critical_message (nullptr, "Command line error", parser.errorText ());
#else
          std::cerr << parser.errorText ().toLocal8Bit ().constData () << std::endl;
#endif
          process_bootstrap.cancel ();
          return -1;
        }
      else
        {
          if (parser.isSet (help_option))
            {
#if defined (Q_OS_WIN)
              // Windows keeps the boxes: the release build (WSJT_CREATE_WINMAIN) has no console
              // IC8TEM-Claude (11/12, voce 310): uscita rediretta (> aiuto.txt, | findstr, script) -> testo li', senza finestra
              if (!nbm::console::writeIfRedirected (parser.helpText ()))
                MessageBox::information_message (nullptr, "Command line help", parser.helpText ());
#else
              std::cout << parser.helpText ().toLocal8Bit ().constData () << std::flush;
#endif
              process_bootstrap.cancel ();
              return 0;
            }
          else if (parser.isSet (version_option))
            {
#if defined (Q_OS_WIN)
              // IC8TEM-Claude (11/12, voce 310, IC8TEM: «--version / -v: solo la versione, per esempio YA-ROT 0.7.3»):
              // nome e versione, non solo il numero
              // con l'uscita rediretta (> versione.txt) la riga va li': la prova dell'installatore si fa da uno script
              if (!nbm::console::writeIfRedirected (QStringLiteral (NBM_APP_LABEL " ") + a.applicationVersion ()))
                MessageBox::information_message (nullptr, "Application version", QStringLiteral (NBM_APP_LABEL " ") + a.applicationVersion ());
#else
              std::cout << (QStringLiteral (NBM_APP_LABEL " ") + a.applicationVersion ()).toLocal8Bit ().constData ()
                        << std::endl;
#endif
              process_bootstrap.cancel ();
              return 0;
            }
          else if (parser.isSet ("help-all"))
            {
              // parse() accepts --help-all; only process() prints it (and exits)
              parser.process (a);
            }
        }

      startup_smoke_test = parser.isSet (startup_smoke_test_option);
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
      live_audio_test = parser.isSet (live_audio_test_option);
      jtty_live_audio_test = parser.isSet (jtty_live_audio_test_option);
      jtty_tx_loopback_test = parser.isSet (jtty_tx_loopback_test_option);
      ft8_tx_loopback_test = parser.isSet (ft8_tx_loopback_test_option);
      receive_handoff_test = parser.isSet (receive_handoff_test_option);
      qso_completion_test = parser.isSet (qso_completion_test_option);
      auto const qso_completion_profile = parser.value (qso_completion_test_option);
      auto const qso_logging_profile = qso_completion_profile.section ('-', 0, 0);
      auto const qso_field_profile = qso_completion_profile.mid (qso_logging_profile.size ());
      bool const qso_keep_call = qso_field_profile == "-keep" || qso_field_profile == "-keep-call";
      bool const qso_keep_grid = qso_field_profile == "-keep" || qso_field_profile == "-keep-grid";
      if (qso_completion_test
          && (!QStringList {"automatic", "prompt", "disabled"}.contains (qso_logging_profile)
              || !QStringList {"", "-keep", "-keep-call", "-keep-grid"}.contains (qso_field_profile)))
        {
          std::cerr << "--qso-completion-test requires automatic, prompt, or disabled, optionally suffixed with -keep, -keep-call, or -keep-grid" << std::endl;
          return EXIT_FAILURE;
        }
      best_sp_test = parser.isSet (best_sp_test_option);
      wait_features_test = parser.isSet (wait_features_test_option);
      operating_band_test = parser.isSet (operating_band_test_option);
      jt4_wav_test = parser.isSet (jt4_wav_test_option);
      jt9_wav_test = parser.isSet (jt9_wav_test_option);
      jt65_wav_test = parser.isSet (jt65_wav_test_option);
      q65_wav_test = parser.isSet (q65_wav_test_option);
      fst4_wav_test = parser.isSet (fst4_wav_test_option);
      fst4w_wav_test = parser.isSet (fst4w_wav_test_option);
      bool audio_speed_valid {false};
      test_audio_speed = parser.value (test_audio_speed_option).toUInt (&audio_speed_valid);
      if (!audio_speed_valid || test_audio_speed < 1 || test_audio_speed > 4
          || (parser.isSet (test_audio_speed_option)
              && !jtty_live_audio_test && !jtty_tx_loopback_test))
        {
          std::cerr << "--test-audio-speed requires a JTTY audio test and an integer from 1 through 4"
                    << std::endl;
          return EXIT_FAILURE;
        }
      if (live_audio_test != parser.isSet (live_audio_expected_option)
          || live_audio_test != parser.isSet (live_audio_data_dir_option))
        {
          std::cerr << "--live-audio-test, --live-audio-expected, and "
                       "--live-audio-data-dir must be used together"
                    << std::endl;
          return EXIT_FAILURE;
        }
      auto const ft8_stages = parser.value (live_audio_scheduling_option);
      if (parser.isSet (live_audio_scheduling_option)
          && (!live_audio_test || (ft8_stages != "2" && ft8_stages != "3")))
        {
          std::cerr << "--live-audio-ft8-stages requires --live-audio-test and 2 or 3"
                    << std::endl;
          return EXIT_FAILURE;
        }
      if (jtty_live_audio_test != parser.isSet (jtty_live_audio_expected_option))
        {
          std::cerr << "--jtty-live-audio-test and --jtty-live-audio-expected "
                       "must be used together" << std::endl;
          return EXIT_FAILURE;
        }
      if (jt4_wav_test != parser.isSet (jt4_wav_expected_option)
          || (jt4_wav_test && parser.value (jt4_wav_expected_option).trimmed ().isEmpty ()))
        {
          std::cerr << "--jt4-wav-test and a nonempty --jt4-wav-expected must be used together"
                    << std::endl;
          return EXIT_FAILURE;
        }
      if (jt9_wav_test != parser.isSet (jt9_wav_expected_option)
          || (jt9_wav_test && parser.value (jt9_wav_expected_option).trimmed ().isEmpty ()))
        {
          std::cerr << "--jt9-wav-test and a nonempty --jt9-wav-expected must be used together"
                    << std::endl;
          return EXIT_FAILURE;
        }
      if (jt65_wav_test != parser.isSet (jt65_wav_expected_option)
          || (jt65_wav_test && parser.value (jt65_wav_expected_option).trimmed ().isEmpty ()))
        {
          std::cerr << "--jt65-wav-test and a nonempty --jt65-wav-expected must be used together"
                    << std::endl;
          return EXIT_FAILURE;
        }
      if (q65_wav_test != parser.isSet (q65_wav_expected_option)
          || (q65_wav_test && parser.value (q65_wav_expected_option).trimmed ().isEmpty ()))
        {
          std::cerr << "--q65-wav-test and a nonempty --q65-wav-expected must be used together"
                    << std::endl;
          return EXIT_FAILURE;
        }
      if (fst4_wav_test != parser.isSet (fst4_wav_expected_option)
          || (fst4_wav_test && parser.value (fst4_wav_expected_option).trimmed ().isEmpty ()))
        {
          std::cerr << "--fst4-wav-test and a nonempty --fst4-wav-expected must be used together"
                    << std::endl;
          return EXIT_FAILURE;
        }
      if (fst4w_wav_test != parser.isSet (fst4w_wav_expected_option)
          || (fst4w_wav_test && parser.value (fst4w_wav_expected_option).trimmed ().isEmpty ()))
        {
          std::cerr << "--fst4w-wav-test and a nonempty --fst4w-wav-expected must be used together"
                    << std::endl;
          return EXIT_FAILURE;
        }
      if ((startup_smoke_test ? 1 : 0) + (live_audio_test ? 1 : 0)
          + (jtty_live_audio_test ? 1 : 0)
          + (jtty_tx_loopback_test ? 1 : 0)
          + (ft8_tx_loopback_test ? 1 : 0)
          + (receive_handoff_test ? 1 : 0) + (qso_completion_test ? 1 : 0)
          + (jt4_wav_test ? 1 : 0) + (jt9_wav_test ? 1 : 0)
          + (best_sp_test ? 1 : 0)
          + (wait_features_test ? 1 : 0)
          + (operating_band_test ? 1 : 0)
          + (jt65_wav_test ? 1 : 0) + (q65_wav_test ? 1 : 0) + (fst4_wav_test ? 1 : 0)
          + (fst4w_wav_test ? 1 : 0) > 1)
        {
          std::cerr << "Startup, audio, WAV, and receive-handoff tests are mutually exclusive"
                    << std::endl;
          return EXIT_FAILURE;
        }
      if (live_audio_test)
        {
          QDir const decoderDataDir {parser.value (live_audio_data_dir_option)};
          QFileInfo const allCallsigns {
            decoderDataDir.absoluteFilePath ("ALLCALL7.TXT")};
          if (!allCallsigns.isFile () || !allCallsigns.isReadable ())
            {
              std::cerr << "--live-audio-data-dir does not contain a readable "
                           "ALLCALL7.TXT"
                        << std::endl;
              return EXIT_FAILURE;
            }
        }
      automated_test = startup_smoke_test || live_audio_test
        || jtty_live_audio_test || jtty_tx_loopback_test || ft8_tx_loopback_test
        || receive_handoff_test || qso_completion_test || best_sp_test || wait_features_test || operating_band_test
        || jt4_wav_test || jt9_wav_test || jt65_wav_test || q65_wav_test || fst4_wav_test || fst4w_wav_test;
#else
      automated_test = startup_smoke_test;
#endif
      auto const smoke_phase = [startup_smoke_test] (char const *phase) {
        if (startup_smoke_test)
          {
            std::cerr << "WSJT-X startup smoke: " << phase << std::endl;
          }
      };
      smoke_phase ("command line accepted");
      QStandardPaths::setTestModeEnabled (parser.isSet (test_option) || automated_test);
      if (parser.isSet (nbm_autotest_option)) qputenv ("NBM_AUTOTEST", "1");
      if (parser.isSet (nbm_force_setup_option)) qputenv ("NBM_FORCE_SETUP", "1");   // voce 147: letto da MainWindow
      bool const nbm_view_cfg = parser.isSet (nbm_view_cfg_option);
      bool const nbm_support_bundle = parser.isSet (nbm_support_bundle_option);   // voce 153
      bool const nbm_check = parser.isSet (nbm_check_option);   // voce 211

      QStringList nbm_lock_notes;   // voce 479: cosa si e' deciso sul blocco dell'istanza, nel registro appena c'e'
      // IC8TEM-Claude (17/12, voce 479, revisione): le finestre sul blocco dell'istanza (copia appesa, seconda istanza)
      // compaiono prima che si carichi la lingua (piu' sotto, «load UI translations»): si carica qui dall'ini
      // principale, come fa --check, e si toglie appena prima della lingua vera (i QTranslator si staccano da soli)
      std::unique_ptr<L10nLoader> nbm_early_l10n;
      if (!nbm_view_cfg && !nbm_support_bundle && !nbm_check)
        {
          auto language = parser.value (lang_option);
          if (!parser.isSet (lang_option))
            {
              QDir const cfgDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)};
              QSettings const st {cfgDir.absoluteFilePath (a.applicationName () + ".ini"), QSettings::IniFormat};
              language = st.value ("MultiSettings/UiLanguage").toString ();
              if (!L10nLoader::available_languages ().contains (language)) language.clear ();
            }
          nbm_early_l10n.reset (new L10nLoader {&a, locale, language});
        }
      // support for multiple instances running from a single installation
      if (parser.isSet (rig_option) || parser.isSet (test_option) || automated_test)
        {
          auto temp_name = parser.value (rig_option);
          if (!temp_name.isEmpty ())
            {
              // IC8TEM-Claude (29/12, voce 825): su Windows anche  : * ? " < > |  (con «IC9700:1» il programma non partiva e
              // non diceva perche')
#if defined (Q_OS_WIN)
              QRegularExpression const bad_name {R"RX([\\/,:*?"<>|])RX"};
#else
              QRegularExpression const bad_name {R"([\\/,])"};
#endif
              if (temp_name.contains (bad_name))
                {
                  std::cerr << "Invalid rig name - these characters are not allowed: \\ / , : * ? \" < > |" << std::endl;
                  parser.showHelp (-1);
                }
                
              a.setApplicationName (a.applicationName () + " - " + temp_name);
            }

          if (parser.isSet (test_option) || automated_test)
            {
              a.setApplicationName (a.applicationName () + " - test");
            }
        }
      // voce 147: --view-cfg legge solo i percorsi, non chiede il nome di una seconda istanza se NBMODES e' gia' aperto
      else if (!nbm_view_cfg && !nbm_support_bundle && !nbm_check)   // voce 153: anche il pacchetto per l'assistenza legge soltanto; voce 211: anche --check
        {
          // NBMODES-IC8TEM: configurazione unica per istanza. Se NBMODES-IC8TEM e' gia' aperto senza -r,
          // invece di fermarsi propone una seconda istanza (per un'altra radio) con un nome proprio,
          // come avviarlo con -r <radio>.
          QDir const temp {QStandardPaths::writableLocation (QStandardPaths::TempLocation)};
          auto const probe_path = temp.absoluteFilePath (a.applicationName () + ".lock");
          QLockFile probe {probe_path};
          probe.setStaleLockTime (0);
          qint64 pid = 0;
          QString host, app;
          // voce 479: prima si guarda chi tiene il blocco (copia morta, in chiusura, appesa); la seconda istanza solo
          // se NBMODES e' aperto davvero o se l'operatore la sceglie
          auto busy = BusyLock::Retry;
          for (int round = 0; round < 3 && busy == BusyLock::Retry; ++round)
            {
              if (probe.tryLock (0))
                {
                  probe.unlock ();   // libero: lo prende il blocco vero, piu' avanti, senza domande
                  break;
                }
              if (probe.error () != QLockFile::LockFailedError || !probe.getLockInfo (&pid, &host, &app) || pid <= 0)
                break;   // come prima: ci pensa il blocco vero, con la sua domanda
              busy = resolve_busy_lock (probe, probe_path, nbm::updrestart::offerSecondInstance (nbm_update_restart),
                                        nbm_lock_notes);
              if (busy == BusyLock::Quit) return 0;
            }
          // IC8TEM-Claude (20/12, voce 546, IU1DOF 20/12 10:48: «esce questa finestra ogni 15min»): il riavvio fatto
          // dallo script di aggiornamento che trova NBMODES gia' aperto (riaperto a mano dall'operatore, o la versione
          // vecchia che non si e' chiusa) non chiede il nome di una seconda istanza: esce senza finestre, con una riga
          // in apply.log (la legge il prossimo avvio). La copia aperta resta quella dell'operatore, con le sue impostazioni
          // Se invece chi teneva il blocco non c'e' piu' (blocco orfano non tolto) niente domanda: ci pensa il blocco
          // vero, piu' sotto, che non propone la seconda istanza
          if (busy == BusyLock::Ask && nbm_update_restart.active)
            {
              qint64 owner_pid = 0;
              auto const owner = probe_lock_owner (probe, probe_path, owner_pid);
              // revisione: solo se e' davvero un NBMODES vivo su questo PC (un PID riusato da un altro programma no)
              if (owner.infoKnown && owner.sameHost && owner.alive && owner.sameProgram)
                {
                  nbm::updrestart::noteInApplyLog (nbm_update_restart,
                      QStringLiteral ("riavvio dopo l'aggiornamento: NBMODES gia' aperto (PID %1), nessuna seconda istanza, "
                                      "esco senza finestre").arg (owner_pid));
                  return 0;
                }
              busy = BusyLock::Retry;
            }
          if (busy == BusyLock::Ask || busy == BusyLock::SecondInstance)
            {
              qint64 owner_pid = 0;
              auto const owner = busy == BusyLock::Ask ? probe_lock_owner (probe, probe_path, owner_pid)
                                                       : nbm::instance::LockOwner {};
              // IC8TEM-Claude (29/12, voce 825, DK5EW): un'istanza con questo nome e' gia' aperta? Prima si scopriva dopo, con la
              // finestra «could not lock its temporary instance file», e il nome proposto era sempre IC9700
              auto const instance_open = [&temp, &a] (QString const& name) {
                  auto const path = temp.absoluteFilePath (a.applicationName () + " - " + name + ".lock");
                  if (!QFileInfo::exists (path)) return false;
                  QLockFile lock {path};
                  lock.setStaleLockTime (0);
                  qint64 pid = 0;
                  auto const holder = probe_lock_owner (lock, path, pid);
                  // una copia appesa o in chiusura no: di quelle si occupa il blocco vero, piu' avanti
                  return nbm::instance::LockVerdict::Running == nbm::instance::judge (holder);
                };
              QInputDialog second;
              second.setWindowTitle (NBM_APP_LABEL);
              auto const explain =
                  a.translate ("main", "%1 is already open.\n\n"
                                       "To use another radio at the same time, give this instance a name "
                                       "(e.g. IC9700). It starts with a copy of your settings, without the radio: "
                                       "choose its radio in Settings › Radio. Next time you can start it directly "
                                       "with  -r <name>.").arg (NBM_APP_LABEL) + no_window_hint (owner, owner_pid);
              second.setLabelText (explain);
              second.setTextValue (instance_open ("IC9700") ? QString {} : QString {"IC9700"});
              // voce 652, terza revisione: la scritta di QInputDialog non va a capo: su uno schermo piccolo la fine delle righe
              // (che cosa fare se non si vede nessuna finestra) e i pulsanti restavano fuori
              if (auto * label = second.findChild<QLabel *> ())
                {
                  label->setWordWrap (true);
                  label->setMinimumWidth (label->fontMetrics ().averageCharWidth () * 85);
                }
              QString name;
              // voce 825: un nome che non va si dice e si riscrive; prima il programma usciva in silenzio
              for (;;)
                {
                  if (QDialog::Accepted != second.exec ()) return 0;
                  name = second.textValue ().trimmed ();
                  auto why = nbm::instance::secondInstanceNameProblem (name);
                  if (why.isEmpty ()) why = nbm::instance::secondInstanceNameProblem (name, instance_open (name));
                  if (why.isEmpty ()) break;
                  second.setLabelText ((why == "name" ? a.translate ("main", "Enter a name.")
                                        : why == "used" ? a.translate ("main", "%1 is already open with this name: choose another one.").arg (NBM_APP_LABEL)
                                        : a.translate ("main", "The name cannot contain \\ / , : * ? \" < > | or end with a dot."))
                                       + "\n\n" + explain);
                  second.adjustSize ();
                }
              // voce 479: la seconda istanza nuova parte dalle impostazioni della principale (senza la radio), non da un
              // .ini vuoto che sembra un primo avvio
              QDir const cfg {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)};
              auto const base_ini = cfg.absoluteFilePath (a.applicationName () + ".ini");
              a.setApplicationName (a.applicationName () + " - " + name);
              // la cartella di configurazione dipende dal nome dell'applicazione (MultiSettings: ConfigLocation/<nome>.ini)
              auto const new_ini = QDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)}
                .absoluteFilePath (a.applicationName () + ".ini");
              if (nbm::instance::prepareSecondInstanceIni (base_ini, new_ini))
                nbm_lock_notes << QStringLiteral ("Avvio: seconda istanza «%1» nuova, impostazioni copiate dalla principale "
                                                  "senza radio (CAT None, PTT VOX)").arg (name);
            }
        }

#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
      if (best_sp_test || wait_features_test || operating_band_test || qso_completion_test)
        a.setApplicationName (a.applicationName () + (qso_completion_test ? " - QsoCompletion-"
                              : operating_band_test ? " - OperatingBand-"
                              : wait_features_test ? " - WaitFeatures-" : " - BestSP-")
                              + QUuid::createUuid ().toString (QUuid::WithoutBraces));
      auto scripted_test_environment = best_sp_test || wait_features_test || operating_band_test || qso_completion_test
        ? std::make_unique<BestSPTestEnvironment> () : nullptr;
      // IC8TEM-Claude (9/12, voce 103): la prova della banda digita «7.074» e cerca messaggi in inglese; con
      // Windows in italiano il validatore rifiuta il punto e i testi sono tradotti. Solo in questa prova:
      // lingua C (numeri e traduzioni), come nella CI.
      if (operating_band_test)
        {
          locale = QLocale::c ();
          QLocale::setDefault (locale);
        }
#endif
#ifdef Q_OS_WIN
      // IC8TEM-Claude (10/12, voce 118): ogni istanza con nome (-r) ha il suo gruppo nella barra delle applicazioni,
      // cosi' il suo pulsante mostra l'icona col quadratino del suo colore invece di finire nel gruppo comune.
      // SetCurrentProcessExplicitAppUserModelID esiste da Windows 7: cercata a mano, se manca non succede nulla.
      // L'istanza senza nome resta nel gruppo di sempre. Va chiamata prima di aprire qualsiasi finestra.
      {
        auto const id = nbm::instance::taskbarId (nbm::instance::nameFromAppName (a.applicationName ()));
        if (!id.isEmpty ())
          if (HMODULE shell = LoadLibraryW (L"shell32.dll"))
            {
              using SetId = HRESULT (WINAPI *) (PCWSTR);
              if (auto set = reinterpret_cast<SetId> (reinterpret_cast<void *> (
                    GetProcAddress (shell, "SetCurrentProcessExplicitAppUserModelID"))))
                set (reinterpret_cast<PCWSTR> (id.utf16 ()));
            }
      }
#endif
      // IC8TEM-Claude (10/12, voce 147): --view-cfg mostra i percorsi di questa istanza ed esce. Solo lettura: si
      // ferma prima del registro (che all'avvio riordina NBMODES-verbose.log, magari di un'istanza in aria), prima di
      // MultiSettings (che con -c <nome> sposta davvero la configurazione attiva nel .ini) e prima del blocco
      // dell'istanza. Non crea file ne' cartelle: un'istanza mai avviata e' segnalata come tale.
      // IC8TEM-Claude (11/12, voce 310, IC8TEM: l'elenco di YA-ROT): ora anche log giornalieri, errori, CALL3.TXT, radio,
      // nominativo e locatore, primo avvio e porte COM, nella lingua dell'operatore (il testo e' in nbm::viewcfg). Le
      // porte si elencano soltanto (QSerialPortInfo, nessuna porta aperta), come in --check.
      if (nbm_view_cfg)
        {
          QDir const cfgDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)};
          nbm::viewcfg::Inputs in;
          in.label = QStringLiteral (NBM_APP_LABEL);
          in.version = a.applicationVersion ();
          in.instance = a.applicationName ();
          in.iniPath = cfgDir.absoluteFilePath (a.applicationName () + ".ini");
          in.dataDir = QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation);
          in.tempDir = QDir {QStandardPaths::writableLocation (QStandardPaths::TempLocation)}.absoluteFilePath (a.applicationName ());
          in.programDir = QCoreApplication::applicationDirPath ();
          if (parser.isSet (cfg_option)) in.configAsked = parser.value (cfg_option);
          for (auto const& p : QSerialPortInfo::availablePorts ()) in.serialPorts << p.portName ();
          auto language = parser.value (lang_option);
          if (!parser.isSet (lang_option))
            {
              if (QFileInfo::exists (in.iniPath))
                {
                  QSettings const st {in.iniPath, QSettings::IniFormat};   // solo lettura
                  language = st.value ("MultiSettings/UiLanguage").toString ();
                }
              if (!L10nLoader::available_languages ().contains (language)) language.clear ();
            }
          L10nLoader l10n {&a, locale, language};
          QString const text = nbm::viewcfg::text (in);
#if defined (Q_OS_WIN)
          if (!nbm::console::writeIfRedirected (text))   // voce 310: > percorsi.txt scrive li', senza finestra
            MessageBox::information_message (nullptr, QCoreApplication::translate ("NbmViewCfg", "Configuration paths"), text);
#else
          std::cout << text.toLocal8Bit ().constData () << std::endl;
#endif
          process_bootstrap.cancel ();
          return 0;
        }
      // IC8TEM-Claude (10/12, voce 153): --support-bundle crea il pacchetto per l'assistenza ed esce. Come --view-cfg si
      // ferma prima del registro (che all'avvio riordina NBMODES-verbose.log, magari di un'istanza in aria) e del blocco
      // dell'istanza: legge soltanto e scrive solo lo zip. La lingua viene dal .ini (le traduzioni si caricano piu' avanti).
      // Prima dello zip mostra l'elenco di cosa contiene; NBM_SUPPORT_BUNDLE_YES=1 (prove) lo crea senza finestre e
      // NBM_SUPPORT_BUNDLE_DIR=<cartella> sceglie dove (di serie il Desktop).
      if (nbm_support_bundle)
        {
          nbm::support::Inputs in;
          in.iniPath = QDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)}.absoluteFilePath (a.applicationName () + ".ini");
          in.dataDir = QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation);
          in.homeDir = QDir::homePath ();
          in.instance = a.applicationName ();
          in.testMode = QStandardPaths::isTestModeEnabled ();
          auto language = parser.value (lang_option);
          if (!parser.isSet (lang_option))
            {
              QFile iniFile {in.iniPath};
              if (iniFile.open (QIODevice::ReadOnly) && iniFile.size () < 8ll * 1024 * 1024)
                language = nbm::support::iniValue (iniFile.readAll (), QStringLiteral ("MultiSettings"), QStringLiteral ("UiLanguage"));   // IC8TEM-Claude (11/12, revisione dell'unione 1.8.0): la lingua sta in [MultiSettings]
              if (!L10nLoader::available_languages ().contains (language)) language.clear ();
            }
          L10nLoader l10n {&a, locale, language};
          auto const folder = qEnvironmentVariable ("NBM_SUPPORT_BUNDLE_DIR");
          bool done = false;
          if (qEnvironmentVariableIsSet ("NBM_SUPPORT_BUNDLE_YES"))
            {
              auto const zipPath = QDir {folder.isEmpty () ? nbm::support::defaultFolder () : folder}
                                     .filePath (nbm::support::fileName (QDateTime::currentDateTimeUtc ()));
              QString error;
              done = nbm::support::create (zipPath, in, nbm::support::plan (in), &error);
              std::cout << (done ? QDir::toNativeSeparators (zipPath) : error).toLocal8Bit ().constData () << std::endl;
            }
          else
            done = nbm::support::showAndCreate (nullptr, in, folder);
          process_bootstrap.cancel ();
          return done ? 0 : 1;
        }
      // IC8TEM-Claude (10/12, voce 211): --check apre il Controllo della stazione ed esce. Come --view-cfg si ferma
      // prima del registro, di MultiSettings e del blocco dell'istanza (che puo' essere aperta e in aria): legge il
      // .ini, l'elenco delle porte e delle schede audio, i nomi dei processi. Non scrive niente, salvo l'impronta di
      // riferimento se l'operatore preme il pulsante apposito.
      if (nbm_check)
        {
          auto language = parser.value (lang_option);
          if (!parser.isSet (lang_option))
            {
              QDir const cfgDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)};
              QSettings const st {cfgDir.absoluteFilePath (a.applicationName () + ".ini"), QSettings::IniFormat};
              language = st.value ("MultiSettings/UiLanguage").toString ();
              if (!L10nLoader::available_languages ().contains (language)) language.clear ();
            }
          L10nLoader l10n {&a, locale, language};
          nbm::station::Context ctx;
          ctx.appName = a.applicationName ();
          nbm::station::showWindow (nullptr, ctx);
          process_bootstrap.cancel ();
          return 0;
        }
      // IC8TEM-Claude (11/12, voce MSHV 230, come MSHV-IC8TEM): rapporto di crash. Prima che il registro verboso riparta si
      // completano i rapporti del crash precedente con le sue ultime righe; poi si registra il gestore (costo nullo)
      {
        QDir const crashData {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)};
        auto const crashDir = crashData.absoluteFilePath ("CrashReports");
        nbm::crash::finalizePending (crashDir, crashData.absoluteFilePath ("NBMODES-verbose.log"));
        nbm::crash::install (crashDir, QStringLiteral (NBM_VERSION_STR));
      }
      // now we have the application name we can open the logging and settings
      WSJTXLogging lg;
      LOG_INFO (program_title (revision ()) << " - Program startup");
      // NBMODES-IC8TEM: marca di provenienza della build (commit, ramo, data, CI, ufficiale/modificata)
      LOG_INFO ("BUILD commit " NBM_BUILD_COMMIT " ramo " NBM_BUILD_BRANCH " del " NBM_BUILD_DATE
                << " (" NBM_BUILD_KIND ")" << (NBM_BUILD_CI_RUN[0] ? " CI #" NBM_BUILD_CI_RUN " " NBM_BUILD_CI_URL : ""));
      for (auto const& note : nbm_lock_notes) LOG_INFO (note.toStdString ());   // voce 479
      nbm_lock_notes.clear ();
      process_bootstrap.finish ();
      PerformanceTrace::milestone ("logging.ready");
      PerformanceTrace::Phase process_prepare {"process.prepare"};
      QString settings_file;
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
      std::unique_ptr<QTemporaryDir> qso_test_directory;
      if (qso_completion_test)
        {
          qso_test_directory = std::make_unique<QTemporaryDir> (
            QDir::tempPath () + "/wsjtx-qso-completion-XXXXXX");
          if (!qso_test_directory->isValid ())
            throw std::runtime_error {"Cannot create a temporary QSO test directory"};
          settings_file = qso_test_directory->filePath ("settings.ini");
        }
#endif
      // NBMODES rc5: il collaudo automatico usa un profilo suo, copiato da quello principale la prima volta,
      // con la radio tolta (scelta di IC8TEM: senza radio, niente CAT ne' TCI)
      bool const nbm_autotest = parser.isSet (nbm_autotest_option);
      if (nbm_autotest && settings_file.isEmpty ())
        {
          QDir const cfg {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)};
          auto const mine = cfg.absoluteFilePath (a.applicationName () + ".ini");
          auto const base = cfg.absoluteFilePath (a.applicationName ().section (" - ", 0, 0) + ".ini");
          if (!QFileInfo::exists (mine) && QFileInfo::exists (base) && mine != base) QFile::copy (base, mine);
        }
#ifdef NBM_COLLAUDO
      // IC8TEM-Claude 4/12: la build di collaudo ha ini e cartella dati propri (NBMODES-COLLAUDO).
      // La prima volta copia la configurazione e il log ADIF della versione normale, cosi' radio,
      // audio, nominativo e «gia' collegati» sono gia' quelli dell'utente.
      bool nbm_collaudo_first = false;
      if (settings_file.isEmpty () && a.applicationName () == NBM_APP_NAME)
        {
          QDir const cfg {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)};
          auto const mine = cfg.absoluteFilePath (QStringLiteral (NBM_APP_NAME ".ini"));
          auto const base = cfg.absoluteFilePath (QStringLiteral ("NBMODES-IC8TEM.ini"));
          if (!QFileInfo::exists (mine))
            {
              nbm_collaudo_first = true;
              if (QFileInfo::exists (base)) QFile::copy (base, mine);
              QDir const data {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)};
              QDir const normal {QString {data.absolutePath ()}.replace (QStringLiteral (NBM_APP_NAME), QStringLiteral ("NBMODES-IC8TEM"))};
              data.mkpath (QStringLiteral ("."));
              for (auto const& f : normal.entryList ({QStringLiteral ("*.adi")}, QDir::Files))
                if (!QFileInfo::exists (data.absoluteFilePath (f)))
                  QFile::copy (normal.absoluteFilePath (f), data.absoluteFilePath (f));
            }
        }
#endif
      // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Copia di sicurezza»): .ini che c'e' ma non si legge o e' rovinato
      // (corrente staccata mentre Windows lo scriveva): prima di aprirlo si rimette l'ultima copia buona
      // (widgets/NbmIniBackup.hpp). Qui il nome dell'istanza e' gia' quello giusto (-r, seconda istanza) e un'altra
      // copia con lo stesso nome non c'e' (il controllo del blocco e' sopra). L'avviso dopo la lingua, piu' sotto
      nbm::inibackup::Restore nbm_ini_restore;
      QString nbm_ini_path;
      if (settings_file.isEmpty ())
        {
          nbm_ini_path = QDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)}
            .absoluteFilePath (a.applicationName () + ".ini");
          // voce 930: con la copia di prima dell'aggiornamento buona, quella di un giorno non serve (e' piu' vecchia)
          nbm_ini_restore = nbm::inibackup::checkAtStartup (nbm_ini_path, QDateTime::currentDateTime (),
            nbm::inibackup::Health::Good != nbm::inibackup::checkFile (nbm::updrestart::settingsBackupPath (nbm_ini_path)));
        }
      // IC8TEM-Claude (20/12, voce 546, IU1DOF «ha perso tutte impostazioni», IC8TEM: «recupera le impostazioni»): primo
      // avvio dopo un aggiornamento (c'e' <nome>.ini.nbm-update, scritta da Updater::applyAndRestart). Dopo la voce 499:
      // se il .ini manca, e' rovinato senza .lastgood buona, o e' di serie senza nominativo mentre la copia ce l'ha, si
      // rimette la copia da solo. Negli avvii normali costa un QFileInfo::exists
      // Revisione: con -r il blocco dell'istanza si guarda solo piu' sotto; se e' ancora tenuto (copia vecchia viva) il
      // .ini non si giudica ne' si riscrive adesso: la copia resta per l'avvio dopo
      bool nbm_upd_lock_busy = false;
      auto const nbm_data_path = QStandardPaths::writableLocation (QStandardPaths::DataLocation);
      bool const nbm_copy_waiting = !nbm_ini_path.isEmpty () && QFileInfo::exists (nbm::fullcopy::pendingPath (nbm_data_path));
      if (!nbm_ini_path.isEmpty () && (nbm_copy_waiting || QFileInfo::exists (nbm::updrestart::settingsBackupPath (nbm_ini_path))
                                       || nbm::inibackup::restorePending (nbm_ini_path)))
        {
          QLockFile peek {QDir {QStandardPaths::writableLocation (QStandardPaths::TempLocation)}
                            .absoluteFilePath (a.applicationName () + ".lock")};
          peek.setStaleLockTime (0);
          if (peek.tryLock (0)) peek.unlock ();
          else nbm_upd_lock_busy = peek.error () == QLockFile::LockFailedError;
          if (nbm_upd_lock_busy)
            LOG_INFO ("AGGIORNAMENTO e ripristino: istanza ancora aperta, le impostazioni si guardano al prossimo avvio");
        }
      if (!nbm_ini_path.isEmpty () && !nbm_upd_lock_busy)
        {
          auto const upd = nbm::updrestart::recoverAfterUpdate (nbm_ini_path);
          if (upd.what == nbm::updrestart::Recover::Restored)
            LOG_WARN ("AGGIORNAMENTO: le impostazioni erano " << (upd.noCall ? "senza nominativo (di serie)"
                                                                  : nbm::inibackup::healthText (upd.found))
                      << ": rimesse quelle di prima dell'aggiornamento ("
                      << nbm::updrestart::settingsBackupPath (nbm_ini_path).toStdString () << ")"
                      << (upd.keptAs.isEmpty () ? std::string {} : ", quelle trovate tenute come " + upd.keptAs.toStdString ()));
          else if (upd.what != nbm::updrestart::Recover::NoBackup)
            LOG_INFO ("AGGIORNAMENTO: primo avvio dopo l'aggiornamento"
                      << (nbm_update_restart.active ? " (riavviato dallo script, dalla " + nbm_update_restart.from.toStdString ()
                                                      + " alla " + nbm_update_restart.to.toStdString () + ")" : std::string {})
                      << ": " << nbm::updrestart::recoverText (upd.what));
          // IC8TEM-Claude (28/12, voce 798): copia completa scelta in File › «Rimetti una copia completa…»: qui log e liste; il .ini
          // lo prepara e lo rimette applyRestore, subito sotto
          if (nbm_copy_waiting)
            {
              auto& copy = nbm::fullcopy::lastResult ();
              copy = nbm::fullcopy::applyPending (nbm_data_path, nbm_ini_path, QDir::homePath ());
              if (copy.restored)
                LOG_WARN ("Copia completa: rimessi " << copy.files << " file, " << copy.qsosKept << " QSO di questo PC tenuti nel log; quelli di prima in "
                          << copy.keptIn.toStdString ());
              else if (copy.asked)
                LOG_ERROR ("Copia completa NON rimessa: " << copy.error.toStdString ());
            }
          // IC8TEM-Claude (23/12, voce 739, IC8TEM: «Sì, ultimi 7 giorni»): copia scelta in File › «Impostazioni dei giorni
          // scorsi…». Per ultima: la scelta dell'operatore vince sui recuperi automatici qui sopra
          auto const daily = nbm::inibackup::applyRestore (nbm_ini_path);
          if (daily.restored)
            LOG_WARN ("Impostazioni: rimesse quelle del giorno scelto dall'operatore; quelle di prima tenute in "
                      << nbm::inibackup::beforeRestorePath (nbm_ini_path).toStdString ());
          else if (daily.asked)
            LOG_ERROR ("Impostazioni: la copia scelta dall'operatore NON e' stata rimessa (copia: "
                       << nbm::inibackup::healthText (daily.copy) << "), restano quelle di adesso");
        }
      // IC8TEM-Claude (22/12, voce 650, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB): --config=<profilo>, anche con
      // --rig-name. Un'istanza -r che non ha quel profilo lo copia dalla principale. Qui si apre solo il file, col profilo
      // dell'ultima volta: lo scambio si fa piu' sotto, col blocco dell'istanza preso (se questa istanza e' gia' aperta il suo .ini
      // e' in uso e si mescolerebbero le impostazioni dei due) e dopo i valori importati, che sono del profilo dell'ultima volta
      auto const nbm_profile = parser.value (cfg_option);
      auto const nbm_borrow_profile = [&] {
          auto const rig = parser.value (rig_option);
          if (nbm_profile.isEmpty () || rig.isEmpty () || !settings_file.isEmpty ()) return;
          auto const instance = a.applicationName ();
          auto const ini = [&a] {return QDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)}
                                 .absoluteFilePath (a.applicationName () + ".ini");};   // la cartella dipende dal nome dell'applicazione
          auto const mine = ini ();
          int const at = instance.indexOf (" - " + rig);
          if (at < 0) return;
          a.setApplicationName (QString {instance}.remove (at, rig.size () + 3));
          auto const main_ini = ini ();
          a.setApplicationName (instance);
          if (nbm::fullprof::borrow (main_ini, mine, nbm_profile))
            LOG_INFO ("PROFILO COMPLETO: " << nbm_profile.toStdString () << " copiato dall'istanza principale");
        };
      MultiSettings multi_settings {QString {}, settings_file};
      if (nbm_ini_restore.found != nbm::inibackup::Health::Good && nbm_ini_restore.found != nbm::inibackup::Health::Missing)
        {
          if (nbm_ini_restore.restored)
            LOG_WARN ("Impostazioni: " << nbm_ini_path.toStdString () << " era " << nbm::inibackup::healthText (nbm_ini_restore.found)
                      << ": rimessa " << (nbm_ini_restore.day.isValid ()
                                          ? "la copia di un giorno (.lastgood era " + std::string {nbm::inibackup::healthText (nbm_ini_restore.backup)}
                                            + "; " + nbm::inibackup::dailyPath (nbm_ini_path, nbm_ini_restore.day).toStdString ()
                                          : "l'ultima copia buona (" + nbm::inibackup::backupPath (nbm_ini_path).toStdString ())
                      << "), quello rovinato tenuto come " << nbm_ini_restore.keptAs.toStdString ());
          else
            LOG_ERROR ("Impostazioni: " << nbm_ini_path.toStdString () << " era " << nbm::inibackup::healthText (nbm_ini_restore.found)
                       << " e la copia di sicurezza e' " << nbm::inibackup::healthText (nbm_ini_restore.backup)
                       << ", nessuna copia dei giorni scorsi buona: niente da rimettere");
        }
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
      if (best_sp_test || wait_features_test || operating_band_test)
        {
          auto const error = operating_band_test
            ? OperatingBandApplicationTestController::prepareSettings (multi_settings.settings ())
            : wait_features_test
            ? WaitFeaturesApplicationTestController::prepareSettings (multi_settings.settings ())
            : BestSPApplicationTestController::prepareSettings (multi_settings.settings ());
          if (!error.isEmpty ()) throw std::runtime_error {error.toStdString ()};
        }
#endif
#ifdef NBM_COLLAUDO
      // IC8TEM-Claude 4/12: collaudo mirato Multi Answer + MAP. Al primo avvio: Multi Answer acceso
      // (2 slot, SMSG), tutto il resto che puo' confondere il collaudo spento. La radio resta
      // quella dell'utente. Dopo il primo avvio l'utente puo' cambiare tutto liberamente.
      if (nbm_collaudo_first || !multi_settings.settings ()->value ("NBM/CollaudoInit", false).toBool ())
        {
          auto * st = multi_settings.settings ();
#ifdef NBM_COLLAUDO_ARIA
          // voce 135: collaudo in aria RX/TX: Multi Answer spento (un QSO alla volta), letture di potenza/ROS/ALC
          // accese (le valuta il collaudo)
          // (voce 933: la Multi Answer parte sempre spenta)
          st->setValue ("Configuration/PWRandSWR", true);
#else
          // voce 933: la Multi Answer parte sempre spenta, la accende chi collauda
          st->setValue ("NBM/MultiAnswer/MaxSlots", 2);
          st->setValue ("NBM/MultiAnswer/Smsg", true);
#endif
          for (auto const * key : {"NBM/Late/On", "NBM/Late/Mshv", "NBM/Ft8Activity",
                                   "NBM/Activity/On", "NBM/PskUnderline", "NBM/Rotor/On", "NBM/Upload/Qrz",
                                   "NBM/Upload/ClubLog", "NBM/Upload/Lotw", "NBM/AS/On", "NBM/Update/Enabled",
                                   "NBM/Cluster/Connected", "NBM/JtdxParallel", "NBM/Sdr/Enabled"})
            st->setValue (key, false);
          st->setValue ("NBM/CollaudoInit", true);
          st->sync ();
        }
#endif

      // find the temporary files path
      QDir temp_dir {QStandardPaths::writableLocation (QStandardPaths::TempLocation)};
      Q_ASSERT (temp_dir.exists ()); // sanity check

      // disallow multiple instances with same instance key
      NbmFarewellAtExit nbm_farewell;   // voce 584: prima di instance_lock e decoderSession
      auto const instance_lock_path = temp_dir.absoluteFilePath (a.applicationName () + ".lock");
      // voce 652: il foglietto «mi sto chiudendo» sparisce subito dopo il blocco. Revisione: solo se il blocco e' nostro. Una
      // seconda copia a cui si risponde «Annulla» cancellava quello della prima, che al tentativo dopo sembrava aperta
      struct NbmClosingNote
      {
        QString path;
        bool ours;
        ~NbmClosingNote () {if (ours) nbm::instance::forgetClosing (path);}
      } nbm_closing_note {instance_lock_path, false};
      QLockFile instance_lock {instance_lock_path};
      instance_lock.setStaleLockTime (0);
      int nbm_lock_rounds = 0;
      while (!instance_lock.tryLock ())
        {
          if (QLockFile::LockFailedError == instance_lock.error ())
            {
              // IC8TEM-Claude (17/12, voce 479, IK0LYL): anche qui (istanze con -r, o dopo la scelta della seconda
              // istanza) prima si guarda chi tiene il blocco: orfano -> tolto; copia appesa -> «chiudi la copia bloccata»
              if (nbm_lock_rounds++ < 3)
                {
                  auto const busy = resolve_busy_lock (instance_lock, instance_lock_path, false, nbm_lock_notes);
                  for (auto const& note : nbm_lock_notes) LOG_INFO (note.toStdString ());
                  nbm_lock_notes.clear ();
                  if (busy == BusyLock::Retry) continue;
                  if (busy == BusyLock::Quit) return 0;   // annullato dall'operatore (o copia non chiudibile, gia' detto)
                  // voce 546: istanza con -r riavviata dallo script di aggiornamento e gia' aperta: niente domande
                  // revisione: solo se chi tiene il blocco e' un NBMODES vivo; un blocco orfano che non si toglie
                  // (antivirus sul file) va alla finestra di sempre, l'operatore non resta senza programma
                  qint64 owner_pid = 0;
                  auto const owner = busy == BusyLock::Ask && nbm_update_restart.active
                    ? probe_lock_owner (instance_lock, instance_lock_path, owner_pid) : nbm::instance::LockOwner {};
                  if (owner.infoKnown && owner.sameHost && owner.alive && owner.sameProgram)
                    {
                      LOG_INFO ("Avvio: riavvio dopo l'aggiornamento, " << a.applicationName ().toStdString ()
                                << " gia' aperto: esco senza finestre");
                      nbm::updrestart::noteInApplyLog (nbm_update_restart,
                          QStringLiteral ("riavvio dopo l'aggiornamento: istanza gia' aperta, esco senza finestre"));
                      return 0;
                    }
                }
              switch (query_lock_file_recovery (instance_lock, instance_lock_path))
                {
                case LockFileAction::RemoveLockFile:
                  {
                    auto const removal = remove_stale_lock_file (instance_lock, instance_lock_path);
                    if (!removal.removed)
                    {
                      auto details = lock_file_details (instance_lock, instance_lock_path);
                      if (!removal.error.isEmpty ())
                        {
                          details += '\n';
                          details += removal.error;
                        }
                      qint64 owner_pid = 0;   // voce 681: copia viva, magari senza finestre: si dice come chiuderla
                      auto const owner = probe_lock_owner (instance_lock, instance_lock_path, owner_pid);
                      MessageBox::warning_message (nullptr
                                                   , a.translate ("main", "Unable to remove stale lock file")
                                                   , our_name (a.translate ("main", "Close any running WSJT-X instance or remove the lock file manually after confirming WSJT-X is not running."))
                                                     + no_window_hint (owner, owner_pid)
                                                   , details);
                    }
                  }
                  break;

                case LockFileAction::Retry:
                  break;

                case LockFileAction::Stop:
                  throw std::runtime_error {"Multiple instances must have unique rig names"};
                }
            }
          else
            {
              throw std::runtime_error {"Failed to access lock file"};
            }
        }

      nbm_closing_note.ours = true;

      // IC8TEM-Claude (10/12, voce 122): valori importati da JTDX messi da parte con il programma aperto;
      // si applicano qui, con il blocco d'istanza preso e prima che Configuration e MainWindow li leggano
      auto const nbm_apply_import = [&multi_settings] {
        auto const pending_file = nbm::importPending::path (QStandardPaths::writableLocation (QStandardPaths::DataLocation));
        auto const applied = nbm::importPending::apply (multi_settings.settings (), pending_file);
        if (!applied.isEmpty ())
          LOG_INFO ("Importazione impostazioni: applicati al riavvio " << applied.size () << " valori in attesa (" << applied.join (", ") << ")");
      };

      // IC8TEM-Claude (22/12, voce 650): se si stava cambiando profilo il programma non sparisce: riparte da solo con quello scelto.
      // Una volta sola: radio bloccata, cane da guardia e tempo scaduto (voce 652) sono thread diversi e possono arrivare insieme
      auto const nbm_restart_with = [&a] (QString const& profile) {
        static std::atomic<bool> done {false};
        if (done.exchange (true)) return;
        nbm::iqprograms::launch (a.applicationFilePath (), nbm::fullprof::restartArguments (
            a.arguments ().mid (1), nbm::instance::nameFromAppName (a.applicationName ()), profile, true));
        LOG_WARN ("PROFILO COMPLETO: chiusura bloccata, NBMODES riparte con " << nbm::fullprof::shown (profile).toStdString ());
      };

      // IC8TEM-Claude (17/12, voce 479, IK0LYL): se alla chiusura il thread della radio resta fermo nel driver,
      // Configuration esce di forza; prima toglie questo blocco (il processo puo' restare vivo finche' il driver tiene
      // la porta, e Gestione attivita' non lo chiude). La guardia stacca l'aggancio prima che il blocco sparisca
      // IC8TEM-Claude (17/12, voce 487, revisione): prima la scrittura di CALL3.TXT della chiusura (al massimo 10 s)
      // voce 650: in un cambio di profilo le impostazioni di quello scelto si mettono al loro posto. Dal cane da guardia (altro
      // thread, finestra ferma) non si toccano: allo scambio pensa la copia nuova, all'avvio
      nbm::instance::beforeForcedExit () = [&instance_lock, instance_lock_path, &multi_settings, &nbm_apply_import, &nbm_restart_with, &a] {
          nbm::G7Locator::waitCloseWrite (10000);
          bool const switching = multi_settings.restarting ();
          if (switching && QThread::currentThread () == a.thread ())
            {
              nbm_apply_import ();
              multi_settings.exit ();
              multi_settings.settings ()->sync ();
            }
          instance_lock.unlock ();
          nbm::instance::forgetClosing (instance_lock_path);   // voce 652
          if (switching) nbm_restart_with (multi_settings.configuration_name ());
        };
      // voce 652: lo stesso a tempo scaduto (qui sotto), ma senza aspettare CALL3.TXT
      nbm::closing::guard ().release ("istanza", [&instance_lock, instance_lock_path, &multi_settings, &nbm_restart_with] {
        instance_lock.unlock ();
        nbm::instance::forgetClosing (instance_lock_path);
        if (multi_settings.restarting ()) nbm_restart_with (multi_settings.configuration_name ());   // voce 650
      });
      struct NbmForcedExitGuard
      {
        ~NbmForcedExitGuard ()
        {
          nbm::instance::beforeForcedExit () = nullptr;
          nbm::instance::closingStarted () = nullptr;
          nbm::closing::guard ().release ("istanza", {});
        }
      } nbm_forced_exit_guard;
      Q_UNUSED (nbm_forced_exit_guard);

      // IC8TEM-Claude (22/12, voce 652, revisione): limite di tutta la chiusura (NbmCloseGuard.hpp). A tempo scaduto QSO e log
      // sono gia' scritti: il processo esce e basta. La riga nel registro in un filo suo: con il disco fermo si ferma anche lei,
      // e NBMODES deve finire lo stesso
      nbm::closing::guard ().whenLate ([automated_test] {
          try
            {
              std::thread {[] {
                  LOG_ERROR ("Chiusura: non finita entro " << nbm::closing::kWholeMs / 1000 << " s (un disco, una scheda o un"
                             " driver che non risponde): QSO e log sono gia' scritti, NBMODES esce lo stesso");
                  boost::log::core::get ()->flush ();
                }}.detach ();
            }
          catch (...) {}
          QThread::msleep (2000);
          int const code = automated_test ? EXIT_FAILURE : EXIT_SUCCESS;
#ifdef Q_OS_WIN
          TerminateProcess (GetCurrentProcess (), static_cast<UINT> (code));
#endif
          std::_Exit (code);
        });
      // lo scrive closeEvent appena la chiusura e' decisa, e aboutToQuit per le altre strade: da li' NBMODES non ha piu'
      // finestre. Prima di chi ferma la Icom in rete, che puo' aspettare il DNS (stesso segnale)
      auto const nbm_note_closing = [instance_lock_path] {
        nbm::instance::noteClosing (instance_lock_path, QCoreApplication::applicationPid ());
      };
      nbm::instance::closingStarted () = nbm_note_closing;
      QObject::connect (&a, &QCoreApplication::aboutToQuit, nbm_note_closing);

      nbm_apply_import ();
      if (!nbm_profile.isEmpty ())   // voce 650: adesso il .ini e' solo nostro
        {
          // prima volta con questa versione: di chi sono i QSO rimasti in coda (MainWindow::nbmFullOpen)
          if (!multi_settings.settings ()->contains (nbm::fullprof::kLastFull))
            multi_settings.settings ()->setValue (nbm::fullprof::kLastFull, multi_settings.configuration_name ());
          nbm_borrow_profile ();
          multi_settings.open_configuration (nbm_profile);
        }
      if (nbm_autotest)   // dopo la scelta del profilo: la radio da non aprire e' quella del profilo in uso
        {
          auto * st = multi_settings.settings ();
          st->setValue ("Configuration/Rig", "None");
          st->setValue ("NBM/JtdxParallel", false);
          st->setValue ("NBM/AS/On", false);
          st->setValue ("NBM/Sdr/Enabled", false);
          st->sync ();
        }
      // IC8TEM-Claude (22/12, voce 650): anche a un cambio di profilo, finche' in cima al .ini c'e' ancora quello in cui si e' importato
      auto const nbm_leave_window = [&] {
        if (multi_settings.restarting ()) nbm_apply_import ();
        return multi_settings.exit ();
      };

      // Release the mapping before the instance lock, including on startup failure.
      DecoderIpc::Session decoderSession;

      // load UI translations
      nbm_early_l10n.reset ();   // voce 479: quella provvisoria delle finestre sul blocco
      auto language = parser.value (lang_option);
      if (!parser.isSet (lang_option))
        {
          language = multi_settings.common_value ("UiLanguage").toString ();
          if (!L10nLoader::available_languages ().contains (language)) language.clear ();
        }
      L10nLoader l10n {&a, locale, language};
      // IC8TEM-Claude (18/12, voce 499): l'avviso del .ini rimesso, nella lingua dell'operatore (prima della schermata
      // d'avvio). Niente finestre nelle prove automatiche
      if (nbm_ini_restore.restored && !automated_test && !nbm_autotest)
        MessageBox::warning_message (nullptr,
          a.translate ("main", "The settings file was damaged (probably the PC was switched off while it was being saved)."),
          nbm_ini_restore.day.isValid ()
          // voce 930: anche .lastgood non era buona, si dice di che giorno sono le impostazioni
          ? a.translate ("main", "The last good copy could not be used either: NBMODES has put back the settings of %1 by itself. Check the "
                                 "radio and audio settings; changes made since then are missing.\n\nThe damaged file is kept as:\n%2")
            .arg (QLocale {}.toString (nbm_ini_restore.day, QLocale::ShortFormat), QDir::toNativeSeparators (nbm_ini_restore.keptAs))
          : a.translate ("main", "NBMODES has put back the last good copy of your settings by itself. Check the radio and audio "
                               "settings; changes made after that copy may be missing.\n\nThe damaged file is kept as:\n%1")
            .arg (QDir::toNativeSeparators (nbm_ini_restore.keptAs)));

      // Create a unique writeable temporary directory in a suitable location
      bool temp_ok {false};
      QString unique_directory {ExceptionCatchingApplication::applicationName ()};
      do
        {
          if (!temp_dir.mkpath (unique_directory)
              || !temp_dir.cd (unique_directory))
            {
              MessageBox::critical_message (nullptr,
                                            a.translate ("main", "Failed to create a temporary directory"),
                                            a.translate ("main", "Path: \"%1\"").arg (temp_dir.absolutePath ()));
              throw std::runtime_error {"Failed to create a temporary directory"};
            }
          if (!temp_dir.isReadable () || !(temp_ok = QTemporaryFile {temp_dir.absoluteFilePath ("test")}.open ()))
            {
              auto button =  MessageBox::critical_message (nullptr,
                                                           a.translate ("main", "Failed to create a usable temporary directory"),
                                                           a.translate ("main", "Another application may be locking the directory"),
                                                           a.translate ("main", "Path: \"%1\"").arg (temp_dir.absolutePath ()),
                                                           MessageBox::Retry | MessageBox::Cancel);
              if (MessageBox::Cancel == button)
                {
                  throw std::runtime_error {"Failed to create a usable temporary directory"};
                }
              temp_dir.cdUp ();  // revert to parent as this one is no good
            }
        }
      while (!temp_ok);

      SplashScreen splash;
      {
        // IC8TEM-Claude (17/12, voce 489, decisione di IC8TEM): la schermata spenta con «Non mostrare più» ricompare
        // una volta a ogni versione nuova. Si ricorda la versione per cui e' stata spenta (NbmSplashOffForVersion) al
        // posto della chiave fissa Splash_v1.7 di WSJT-X, che qui si converte e si toglie (regole in NbmSplashRule.hpp)
        auto const splash_version = QCoreApplication::applicationVersion ();
        auto const splash_legacy = multi_settings.common_value (nbm::splash::legacyKey (), QVariant {});
        auto const splash_off_for = nbm::splash::migratedOffVersion (
            multi_settings.common_value (nbm::splash::offForVersionKey ()).toString (),
            splash_legacy.isValid (), splash_legacy.toBool ());
        if (splash_legacy.isValid ())
          {
            if (!splash_off_for.isEmpty ())
              multi_settings.set_common_value (nbm::splash::offForVersionKey (), splash_off_for);
            multi_settings.remove_common_value (nbm::splash::legacyKey ());
          }
#if defined(WSJT_TSAN_TEST_PROFILE)
        // GCC TSan cannot track Qt's instrumented SVG setjmp/longjmp rasterizer.
        auto const skip_splash = automated_test;
#else
        auto const skip_splash = false;
#endif
        if (!skip_splash
            && nbm::splash::shouldShow (splash_off_for, splash_version))
          {
            QObject::connect (&splash, &SplashScreen::disabled, [&, splash_version] {
                multi_settings.set_common_value (nbm::splash::offForVersionKey (), splash_version);
                splash.close ();
              });
            splash.show ();
            a.processEvents ();
          }
      }

      // create writeable data directory if not already there
      auto writeable_data_dir = QDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
      if (!writeable_data_dir.mkpath ("."))
        {
          MessageBox::critical_message (nullptr, a.translate ("main", "Failed to create data directory"),
                                        a.translate ("main", "path: \"%1\"").arg (writeable_data_dir.absolutePath ()));
          throw std::runtime_error {"Failed to create data directory"};
        }

      // set up SQLite database
      if (!QSqlDatabase::drivers ().contains ("QSQLITE"))
        {
          throw std::runtime_error {"Failed to find SQLite Qt driver"};
        }
      auto db = QSqlDatabase::addDatabase ("QSQLITE");
      db.setDatabaseName (writeable_data_dir.absoluteFilePath ("db.sqlite"));
      if (!db.open ())
        {
          throw std::runtime_error {("Database Error: " + db.lastError ().text ()).toStdString ()};
        }
      smoke_phase ("SQLite opened");
      // better performance traded for a risk of d/b corruption
      // on system crash or application crash
      // db.exec ("PRAGMA synchronous=OFF"); // system crash risk
      // db.exec ("PRAGMA journal_mode=MEMORY"); // application crash risk
      db.exec ("PRAGMA locking_mode=EXCLUSIVE");
      process_prepare.finish ();

      int result;
      bool startup_smoke_ready {false};
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
      bool qso_completion_succeeded {false};
#endif
      auto const prerelease_expiration = QDateTime::fromSecsSinceEpoch (WSJT_PRERELEASE_EXPIRY, Qt::UTC);
      bool prerelease_notice_pending = WSJT_PRERELEASE_EXPIRY > 0;
      auto const original_style_sheet = a.styleSheet ();
      // NBMODES-IC8TEM: carattere Inter al 90% come nei bozzetti (non nelle prove automatiche)
      auto const original_font = (QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")) ? a.font () : nbm::defaultUiFont (a.font ());
      auto const apply_application_appearance = [&] {
        // IC8TEM-Claude (5/12): Schermo automatico / piccolo / normale (Impostazioni), prima del tema e della finestra
        // voce 650: a ogni finestra, ogni profilo completo ha la sua scelta (prima solo quella dell'avvio)
        nbm::setScreenSizeMode (multi_settings.settings ()->value ("NBM/ScreenSize", 0).toInt ());
        auto font = original_font;
        if (!font.fromString (multi_settings.settings ()->value (
                              "Configuration/Font", original_font.toString ()).toString ()))
          {
            font = original_font;
          }
        font = nbm::portableUiFont (font);   // voce 554: MS Shell Dlg 2 esiste solo su Windows

        // 1/12: chi aveva acceso lo stile scuro di WSJT-X e non ha mai scelto un tema NBMODES parte con il tema Notte
        if (!multi_settings.settings ()->contains ("NBM/Theme")
            && multi_settings.settings ()->value ("Common/DarkStyle", false).toBool ())
          multi_settings.settings ()->setValue ("NBM/Theme", QStringLiteral ("Notte"));
        auto const nbm_theme = (QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")) ? QString {"WSJT-X classico"}
          : multi_settings.settings ()->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
        auto const dark_style = multi_settings.settings ()->value (
          "Common/DarkStyle", false).toBool () && nbm::themeStyleSheet (nbm_theme).isEmpty ();
        QString dark_style_sheet;
        if (dark_style)
          {
            QFile file {":qdarkstyle/style.qss"};
            if (file.open (QFile::ReadOnly | QFile::Text))
              {
                dark_style_sheet = QTextStream {&file}.readAll ();
              }
          }

        // NBMODES (30/11): con i temi NBMODES il carattere e' sempre Inter come in YA-NEC; un carattere di
        // sistema salvato da una configurazione precedente (Segoe UI, MS Shell Dlg...) lo copriva
        if (!nbm::themeStyleSheet (nbm_theme).isEmpty () && nbm::loadInterFont ()
            && font.family () != QLatin1String {"Inter"})
          {
            font.setFamily (QStringLiteral ("Inter"));
            font.setPointSizeF (9.75);   // 13 px a 96 dpi, come YA-NEC
          }
        auto const style_sheet = nbm::applyThemeTo (main_window_style_sheet (
          original_style_sheet, dark_style_sheet, dark_style, font), nbm_theme);
        if (a.font () != font) a.setFont (font);
        if (a.styleSheet () != style_sheet) a.setStyleSheet (style_sheet);
      };
      // IC8TEM-Claude (17/12, voce 487, IC8TEM: «30 giorni» per i registri verbosi vecchi e «Sì, al primo avvio» per
      // %TEMP%\NBMODES-tardiva): pulizie in sottofondo, una volta per processo (widgets/NbmHousekeeping.hpp). Alla fine le
      // aspetta QThreadPool::waitForDone, prima di togliere i blocchi
      if (!automated_test)
        {
          auto old_late = QDir::temp ().absoluteFilePath (QStringLiteral ("NBMODES-tardiva"));
          if (QStandardPaths::isTestModeEnabled ())   // prove: mai la cartella vera, solo quella data
            old_late = qEnvironmentVariable ("NBM_TEST_OLD_LATE_DIR", QStringLiteral ("<nessuna>"));
          QDir const housekeeping_data {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)};
          QtConcurrent::run ([housekeeping_data, old_late] {
              for (auto const& line : nbm::housekeeping::runAtStart (housekeeping_data, old_late, QDateTime::currentDateTime ()))
                LOG_INFO (line.toStdString ());
            });
        }
      do
        {
          nbm::closing::guard ().stop ();   // voce 652: la finestra c'e', o torna (cambio di configurazione)
          PerformanceTrace::Phase runtime_prepare {"runtime.prepare"};
          // dump settings
          auto sys_lg = sys::get ();
          if (auto rec = sys_lg.open_record
              (
               boost::log::keywords::severity = boost::log::trivial::trace)
              )
            {
              boost::log::record_ostream strm (rec);
              strm << "++++++++++++++++++++++++++++ Settings ++++++++++++++++++++++++++++\n";
              for (auto const& key: multi_settings.settings ()->allKeys ())
                {
                  if (!key.contains (QRegularExpression {"^MultiSettings/[^/]*/"}))
                    {
                      auto const& value = multi_settings.settings ()->value (key);
                      // IC8TEM-Claude (10/12, voce 153, revisione): niente segreti nel registro (va nel pacchetto per l'assistenza)
                      if (nbm::support::isSecretKey (key))
                        strm << key << ": <removed>\n";
                      else if (value.canConvert<QVariantList> ())
                        {
                          auto const sequence = value.value<QSequentialIterable> ();
                          strm << key << ":\n";
                          for (auto const& item: sequence)
                            {
                              strm << "\t";
                              safe_stream_QVariant (strm, item);
                              strm << '\n';
                            }
                        }
                      else
                        {
                          strm << key << ": ";
                          safe_stream_QVariant (strm, value);
                          strm << '\n';
                        }
                    }
                }
              strm << "---------------------------- Settings ----------------------------\n";
              strm.flush ();
              sys_lg.push_record (boost::move (rec));
            }

          auto const sessionStatus = decoderSession.openInstance (instance_lock_path);
          if (DecoderIpc::Status::Ok == sessionStatus
              && decoderSession.name () != DecoderIpc::memoryName (instance_lock_path))
            LOG_WARN ("Decoder della sessione precedente ancora in funzione: si parte con una seconda memoria");
          if (DecoderIpc::Status::Ok != sessionStatus)
            {
              std::cerr << "WSJT-X startup: " << decoderSession.errorString ().toStdString ()
                        << std::endl;
              if (!automated_test)
                {
                  splash.hide ();
                  nbm::fullprof::hideNotice ();   // voce 650
                  // IC8TEM-Claude (22/12, voce 549, Mac): occupati tutti e due i nomi: detto in modo che chi legge
                  // sappia cosa fare
                  if (DecoderIpc::Status::Orphaned == sessionStatus)
                    MessageBox::critical_message (
                      nullptr, a.translate ("main", "The decoder of the previous session is still running"),
                      a.translate ("main", "NBMODES closed without stopping it. Wait a minute and start NBMODES again. "
                                   "If it happens again, restart the computer."),
                      decoderSession.errorString ());
                  else
                    MessageBox::critical_message (
                      nullptr, a.translate ("main", "Shared memory error"),
                      decoderSession.errorString ());
                }
              throw std::runtime_error {"Decoder session error"};
            }
          LOG_INFO ("shmem size: " << decoderSession.size ());

          unsigned downSampleFactor;
          {
            SettingsGroup {multi_settings.settings (), "Tune"};

            // deal with Windows Vista and earlier input audio rate
            // converter problems
            downSampleFactor = multi_settings.settings()->value(
                "Audio/DisableInputResampling",
#if defined (Q_OS_WIN)
                                                                  // default to true for
                (QOperatingSystemVersion::current() <
                 QOperatingSystemVersion(QOperatingSystemVersion::Windows, 6))
                    ? true
                    : false
#else
                                                                  false
#endif
                                                                  ).toBool () ? 1u : 4u;

#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
            if (live_audio_test)
              {
                BWFFile fixture {QAudioFormat {}, parser.value (live_audio_test_option)};
                if (fixture.open (BWFFile::ReadOnly))
                  {
                    downSampleFactor = fixture.format ().sampleRate () == 48000
                      ? 4u : 1u;
                  }
              }
            if (jtty_live_audio_test)
              {
                BWFFile fixture {QAudioFormat {},
                                 parser.value (jtty_live_audio_test_option)};
                if (fixture.open (BWFFile::ReadOnly))
                  {
                    downSampleFactor = fixture.format ().sampleRate () == 48000
                      ? 4u : 1u;
                  }
              }
            if (receive_handoff_test || qso_completion_test) downSampleFactor = 1u;
#endif

          }

          QDir::setCurrent(qApp->applicationDirPath()); //This helps to find the SF executables
          runtime_prepare.finish ();

          apply_application_appearance ();

          // run the application UI
          smoke_phase ("constructing MainWindow");
          PerformanceTrace::Phase main_window_construct {"mainwindow.construct"};
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
          FixtureAudioInput * fixture_input {nullptr};
          FixtureSoundOutput * fixture_output {nullptr};
          std::unique_ptr<AudioInputSource> audio_input;
          std::unique_ptr<AudioOutputSink> sound_output;
          std::unique_ptr<DecoderBackend> decoder_backend;
          DecoderBackend * scripted_test_backend {nullptr};
          if (best_sp_test || wait_features_test || operating_band_test)
            {
              audio_input = makeBestSPTestAudioInput ();
              sound_output = makeBestSPTestAudioOutput ();
              decoder_backend = makeBestSPTestBackend ();
              scripted_test_backend = decoder_backend.get ();
            }
          if (live_audio_test || jtty_live_audio_test || receive_handoff_test || qso_completion_test)
            {
              std::unique_ptr<FixtureAudioInput> fixture {
                new FixtureAudioInput {
                  (receive_handoff_test || qso_completion_test) ? QString {}
                    : parser.value (live_audio_test
                                    ? live_audio_test_option
                                    : jtty_live_audio_test_option),
                  (receive_handoff_test || qso_completion_test) ? FixtureAudioInput::Profile::ReceiveHandoff
                    : (live_audio_test ? FixtureAudioInput::Profile::Ft8
                                       : FixtureAudioInput::Profile::Jtty),
                  test_audio_speed}};
              fixture_input = fixture.get ();
              audio_input = std::move (fixture);
            }
          if (jtty_tx_loopback_test || ft8_tx_loopback_test || qso_completion_test)
            {
              std::unique_ptr<FixtureSoundOutput> fixture {
                new FixtureSoundOutput {
                  qso_completion_test ? temp_dir.absoluteFilePath ("qso-completion.wav")
                    : parser.value (jtty_tx_loopback_test
                                ? jtty_tx_loopback_test_option
                                : ft8_tx_loopback_test_option),
                  ft8_tx_loopback_test
                    ? FixtureSoundOutput::Profile::Ft8Period
                    : FixtureSoundOutput::Profile::JttyStrict,
                  test_audio_speed}};
              fixture_output = fixture.get ();
              sound_output = std::move (fixture);
            }
#else
          std::unique_ptr<AudioInputSource> audio_input;
#endif
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
          if (qso_completion_test)
            {
              auto * settings = multi_settings.settings ();
              settings->setValue ("Configuration/MyCall", "K1ABC");
              settings->setValue ("Configuration/MyGrid", "FN42");
              settings->setValue ("Configuration/RepeatTx", true);
              settings->setValue ("Configuration/AutoLog", qso_logging_profile == "automatic");
              settings->setValue ("Configuration/PromptToLog", qso_logging_profile == "prompt");
              settings->setValue ("Configuration/ContestingOnly", false);
              settings->setValue ("Configuration/clear_DXcall", !qso_keep_call);
              settings->setValue ("Configuration/clear_DXgrid", !qso_keep_grid);
            }
#endif
          Configuration::set_secret_store (&secretLoad, &secretStore);   // voce 203: prima della Configurazione
          {
            auto const eqsl = nbm::eqslsecret::migrate (*multi_settings.settings (), a.applicationName (), &secretLoad, &secretStore);
            if (eqsl.moved || eqsl.kept)
              LOG_INFO ("eQSL: password passate dal .ini al portachiavi: " << eqsl.moved << ", rimaste nel .ini: " << eqsl.kept
                        << ", copie di sicurezza ripulite: " << eqsl.copies << ", non ripulite: " << eqsl.dirty);
          }
          // IC8TEM-Claude (17/12, voce 481 A14, IC8TEM: «Sì, 2000 righe sui 4 GB»): storico dei pannelli piu' corto sui PC
          // con 4 GB o meno, prima di creare i pannelli
          DisplayText::setNbmMaxLines (nbm::panelMaxLines (nbm::totalRamMB ()));
          LOG_INFO ("Pannelli delle decodifiche: al massimo " << DisplayText::nbmMaxLines () << " righe (RAM " << nbm::totalRamMB () << " MB)");
          MainWindow w(temp_dir, &multi_settings, decoderSession, downSampleFactor, &splash, env,
                       automated_test, original_style_sheet, std::move (audio_input),
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
                       std::move (sound_output),
#else
                       {},
#endif
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
                       live_audio_test ? parser.value (live_audio_data_dir_option) : QString {}
#else
                       QString {}
#endif
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
                       , std::move (decoder_backend)
#endif
                       );
          main_window_construct.finish ();
          smoke_phase ("MainWindow constructed");
#ifdef Q_OS_WIN
          quint16 mmtty_port = 0;
          if (parser.isSet(n1mm_tcp_port_option)) {
              mmtty_port = parser.value(n1mm_tcp_port_option).toUShort();
          }
          
          if (mmtty_port > 0) {
              LOG_INFO("Starting JTTY/N1MM Logger interface on port: " << mmtty_port);
              w.initMMTTY(mmtty_port);
          } else {
              LOG_INFO("JTTY/N1MM Logger interface not enabled (no port or matching rig name provided).");
          }
#endif
          if (parser.isSet(mode_option)) {
              bool lock_mode = parser.isSet(n1mm_tcp_port_option);
              // IC8TEM-Claude (22/12, voce 650): solo all'avvio; dopo un cambio di profilo vale il modo di quel profilo
              // (tranne con N1MM, che tiene fisso il suo)
              static bool nbm_mode_applied = false;
              if (!nbm_mode_applied || lock_mode) w.set_mode_from_command_line(parser.value(mode_option), lock_mode);
              nbm_mode_applied = true;
          }

          w.show();
          PerformanceTrace::milestone ("ui.show_returned");
          smoke_phase ("MainWindow shown");
          if (prerelease_notice_pending)
            {
              prerelease_notice_pending = false;
              QTimer::singleShot (0, &w, [&w, automated_test, prerelease_expiration] {
                if (!automated_test)
                  {
                    auto const expiration_date = QLocale::c ().toString (
                      prerelease_expiration.date (), "MMMM d, yyyy");
                    MessageBox::critical_message (
                      &w,
                      "This is a pre-release version of " NBM_APP_LABEL " " + QCoreApplication::applicationVersion () + " made\n"
                      "available for testing purposes.  By design it will\n"
                      "be nonfunctional after " + expiration_date + ".");
                  }
                if (!automated_test && QDateTime::currentDateTimeUtc () >= prerelease_expiration)
                  {
                    w.close ();
                  }
              });
            }
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
          std::unique_ptr<LiveAudioTestController> live_audio_controller;
          std::unique_ptr<ReceiveHandoffTestController> receive_handoff_controller;
          std::unique_ptr<WavDecodeTestController> wav_decode_controller;
          std::unique_ptr<JttyTxLoopbackTestController> jtty_tx_controller;
          std::unique_ptr<Ft8TxLoopbackTestController> ft8_tx_controller;
          std::unique_ptr<BestSPApplicationTestController> best_sp_controller;
          std::unique_ptr<WaitFeaturesApplicationTestController> wait_features_controller;
          std::unique_ptr<OperatingBandApplicationTestController> operating_band_controller;
          if (best_sp_test)
            {
              a.setQuitOnLastWindowClosed (false);
              best_sp_controller.reset (new BestSPApplicationTestController {&w, scripted_test_backend});
              auto * controller = best_sp_controller.get ();
              QTimer::singleShot (0, controller, [controller] {controller->begin ();});
            }
          if (wait_features_test)
            {
              a.setQuitOnLastWindowClosed (false);
              wait_features_controller.reset (new WaitFeaturesApplicationTestController {&w, scripted_test_backend});
              auto * controller = wait_features_controller.get ();
              QTimer::singleShot (0, controller, [controller] {controller->begin ();});
            }
          if (operating_band_test)
            {
              a.setQuitOnLastWindowClosed (false);
              operating_band_controller.reset (new OperatingBandApplicationTestController {&w, scripted_test_backend});
              auto * controller = operating_band_controller.get ();
              QTimer::singleShot (0, controller, [controller] {controller->begin ();});
            }
          if (live_audio_test || jtty_live_audio_test)
            {
              a.setQuitOnLastWindowClosed (false);
              live_audio_controller.reset (new LiveAudioTestController {
                &w, fixture_input,
                parser.value (live_audio_test
                              ? live_audio_expected_option
                              : jtty_live_audio_expected_option),
                !live_audio_test ? LiveAudioTestController::Mode::Jtty
                  : ft8_stages == "2" ? LiveAudioTestController::Mode::Ft8TwoStage
                  : ft8_stages == "3" ? LiveAudioTestController::Mode::Ft8ThreeStage
                  : LiveAudioTestController::Mode::Ft8});
              auto * controller = live_audio_controller.get ();
              QTimer::singleShot (0, live_audio_controller.get (),
                                  [controller] {
                                    controller->begin ();
                                  });
            }
          if (jt4_wav_test || jt9_wav_test || jt65_wav_test || q65_wav_test || fst4_wav_test || fst4w_wav_test)
            {
              a.setQuitOnLastWindowClosed (false);
              wav_decode_controller.reset (new WavDecodeTestController {
                &w, parser.value (jt4_wav_test ? jt4_wav_test_option
                                  : jt9_wav_test ? jt9_wav_test_option
                                  : jt65_wav_test ? jt65_wav_test_option
                                  : q65_wav_test ? q65_wav_test_option
                                  : fst4_wav_test ? fst4_wav_test_option : fst4w_wav_test_option),
                parser.value (jt4_wav_test ? jt4_wav_expected_option
                              : jt9_wav_test ? jt9_wav_expected_option
                              : jt65_wav_test ? jt65_wav_expected_option
                              : q65_wav_test ? q65_wav_expected_option
                              : fst4_wav_test ? fst4_wav_expected_option : fst4w_wav_expected_option),
                jt4_wav_test ? WavDecodeTestController::Mode::Jt4
                  : jt9_wav_test ? WavDecodeTestController::Mode::Jt9
                  : jt65_wav_test ? WavDecodeTestController::Mode::Jt65
                                 : q65_wav_test ? WavDecodeTestController::Mode::Q65
                  : fst4_wav_test ? WavDecodeTestController::Mode::Fst4
                                 : WavDecodeTestController::Mode::Fst4w});
              auto * controller = wav_decode_controller.get ();
              QTimer::singleShot (0, controller, [controller] { controller->begin (); });
            }
          if (receive_handoff_test)
            {
              a.setQuitOnLastWindowClosed (false);
              receive_handoff_controller.reset (new ReceiveHandoffTestController {
                &w, fixture_input});
              auto * controller = receive_handoff_controller.get ();
              QTimer::singleShot (0, controller, [controller] { controller->begin (); });
            }
          if (qso_completion_test)
            {
              a.setQuitOnLastWindowClosed (false);
              QTimer::singleShot (0, &w, [&a, &w, &qso_completion_succeeded, qso_completion_profile] {
                auto const error = w.checkQsoCompletionTest (qso_completion_profile);
                qso_completion_succeeded = error.isEmpty ();
                std::cerr << "WSJT-X QSO completion test "
                          << (error.isEmpty () ? "passed" : "failed: ")
                          << error.toStdString () << std::endl;
                w.close ();
                a.exit (qso_completion_succeeded ? EXIT_SUCCESS : EXIT_FAILURE);
              });
            }
          if (jtty_tx_loopback_test)
            {
              a.setQuitOnLastWindowClosed (false);
              jtty_tx_controller.reset (new JttyTxLoopbackTestController {
                &w, fixture_output,
                parser.value (jtty_tx_loopback_test_option)});
              auto * controller = jtty_tx_controller.get ();
              QTimer::singleShot (0, jtty_tx_controller.get (),
                                  [controller] {
                                    controller->begin ();
                                  });
            }
          if (ft8_tx_loopback_test)
            {
              a.setQuitOnLastWindowClosed (false);
              ft8_tx_controller.reset (new Ft8TxLoopbackTestController {
                &w, fixture_output,
                parser.value (ft8_tx_loopback_test_option)});
              auto * controller = ft8_tx_controller.get ();
              QTimer::singleShot (0, ft8_tx_controller.get (),
                                  [controller] {
                                    controller->begin ();
                                  });
            }
#endif
          if (startup_smoke_test)
            {
              QString expectedMmttyMode;
              if (parser.isSet (n1mm_tcp_port_option))
                {
                  expectedMmttyMode = parser.isSet (mode_option)
                    ? parser.value (mode_option).toUpper () : QStringLiteral ("JTTY");
                  if (!parser.isSet (mode_option)) w.set_mode_from_command_line ("FT8");
                }
              QTimer::singleShot (1000, &w, [&a, &w, &smoke_phase, &startup_smoke_ready, expectedMmttyMode] {
                smoke_phase ("event loop reached");
                if (auto *modal = QApplication::activeModalWidget ())
                  {
                    report_unexpected_modal (*modal);
                    modal->close ();
                    w.close ();
                    a.exit (EXIT_FAILURE);
                    return;
                  }
                if (!expectedMmttyMode.isEmpty ())
                  {
                    auto * action = w.findChild<QAction *> ("action" + expectedMmttyMode);
                    if (!QMetaObject::invokeMethod (&w, "switchToJttyAfterMmttyStartup", Qt::DirectConnection))
                      {
                        std::cerr << "WSJT-X startup smoke: MMTTY startup callback was not found" << std::endl;
                        w.close ();
                        a.exit (EXIT_FAILURE);
                        return;
                      }
                    if (!action || !action->isChecked ())
                      {
                        std::cerr << "WSJT-X startup smoke: MMTTY startup did not preserve/select "
                                  << expectedMmttyMode.toStdString () << std::endl;
                        w.close ();
                        a.exit (EXIT_FAILURE);
                        return;
                      }
                    smoke_phase ("MMTTY startup mode verified");
                  }
                if (w.close ())
                  {
                    smoke_phase ("close accepted");
                    startup_smoke_ready = true;
                    a.quit ();
                  }
                else
                  {
                    std::cerr << "WSJT-X startup smoke: main window rejected close" << std::endl;
                    a.exit (EXIT_FAILURE);
                  }
              });
            }
          splash.raise ();
          QObject::connect (&a, SIGNAL (lastWindowClosed()), &a, SLOT (quit()));
          // IC8TEM-Claude (17/12, voce 487, IC8TEM: «se comunque dovesse bloccarsi, puoi proporre un popup in cui
          // annunci la chiusura per blocco e se riesci a preparare lo zip per l'assistenza»): cane da guardia della
          // finestra (widgets/NbmGuiWatch). Un battito al secondo dal ciclo degli eventi; non nelle prove automatiche
          if (!automated_test)
            {
              nbm::guiwatch::start (QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation),
                                    multi_settings.settings ()->fileName (), a.applicationName (), QDir::homePath (),
                                    QStandardPaths::isTestModeEnabled (), nbm::support::screensText ());
              auto * nbm_gui_beat = new QTimer {&w};
              QObject::connect (nbm_gui_beat, &QTimer::timeout, &w, [&w] {nbm::guiwatch::beat (w.decoderBusy (), QApplication::activeModalWidget () != nullptr);});
              nbm_gui_beat->start (1000);
            }
          // voce 652: solo adesso la finestra nuova c'e' e risponde. Nel cambio di configurazione rifarla puo' durare mezzo minuto
          nbm::instance::forgetClosing (instance_lock_path);
          result = a.exec();
          nbm::guiwatch::disarm ();
          PerformanceTrace::milestone ("event_loop.exit");
          if (startup_smoke_test && !startup_smoke_ready)
            {
              std::cerr << "WSJT-X startup smoke: application exited before readiness" << std::endl;
              result = EXIT_FAILURE;
            }
#ifdef WSJT_ENABLE_LIVE_AUDIO_TEST
          if (qso_completion_test && !qso_completion_succeeded) result = EXIT_FAILURE;
          if ((live_audio_test || jtty_live_audio_test)
              && (!live_audio_controller || !live_audio_controller->succeeded ()))
            {
              result = EXIT_FAILURE;
            }
          if (jtty_tx_loopback_test
              && (!jtty_tx_controller || !jtty_tx_controller->succeeded ()))
            {
              result = EXIT_FAILURE;
            }
          if (ft8_tx_loopback_test
              && (!ft8_tx_controller || !ft8_tx_controller->succeeded ()))
            {
              result = EXIT_FAILURE;
            }
          if ((jt4_wav_test || jt9_wav_test || jt65_wav_test || q65_wav_test || fst4_wav_test || fst4w_wav_test)
              && (!wav_decode_controller || !wav_decode_controller->succeeded ()))
            {
              result = EXIT_FAILURE;
            }
          if (receive_handoff_test
              && (!receive_handoff_controller
                  || !receive_handoff_controller->succeeded ()))
            {
              result = EXIT_FAILURE;
            }
          if (best_sp_test && (!best_sp_controller || !best_sp_controller->succeeded ()))
            result = EXIT_FAILURE;
          if (wait_features_test && (!wait_features_controller || !wait_features_controller->succeeded ()))
            result = EXIT_FAILURE;
          if (operating_band_test && (!operating_band_controller || !operating_band_controller->succeeded ()))
            result = EXIT_FAILURE;
#endif

        }
      while (!nbm_leave_window () && !result && !automated_test);
      nbm::guiwatch::stop ();   // IC8TEM-Claude (17/12, voce 487)
      // IC8TEM-Claude (17/12, voce 487, revisione): la scrittura di CALL3.TXT partita alla chiusura finisce prima che il
      // blocco dell'istanza si tolga (una copia avviata subito dopo non la incrocia); la finestra e' gia' sparita.
      // IC8TEM: «Fino a 30 s», poi si esce: ~QApplication aspetterebbe il thread senza limite, quindi uscita diretta.
      // Revisione: le impostazioni scritte alla chiusura stanno ancora nella memoria di QSettings (nessun sync):
      // prima il sync e il registro, poi TerminateProcess come nelle altre uscite forzate (Configuration.cpp, voce 479:
      // niente distacco delle DLL con un thread del pool ucciso a meta')
      if (!nbm::G7Locator::waitCloseWrite (30000))
        {
          // IC8TEM-Claude (18/12, voce 492, IC8TEM: «File a parte»): i locatori non scritti non si perdono piu'
          LOG_WARN ("CALL3.TXT: si esce senza aspettare oltre i 30 s: il file di prima resta intatto (salvataggio atomico),"
                    " i locatori di questa sessione restano in CALL3-in-attesa.txt ed entrano al prossimo avvio");
          multi_settings.settings ()->sync ();
          boost::log::core::get ()->flush ();
          std::fflush (nullptr);
          instance_lock.unlock ();
          nbm::instance::forgetClosing (instance_lock_path);   // voce 652
#ifdef Q_OS_WIN
          TerminateProcess (GetCurrentProcess (), static_cast<UINT> (result));
#endif
          std::_Exit (result);
        }

      // IC8TEM-Claude (22/12, voce 549, revisione): anche la pulizia dei registri finisce prima che i blocchi si tolgano:
      // una copia avviata subito dopo accorcerebbe gli stessi file. ~QApplication aspettava gia' questo thread
      // Voce 652: con lei tutti i lavori in sottofondo, e non piu' senza limite: uno fermo (disco di rete o iCloud che non
      // risponde, portachiavi del Mac) teneva acceso NBMODES senza finestre. Qui ~QApplication li aspettava gia'
      bool const poolDone = QThreadPool::globalInstance ()->waitForDone (nbm::closing::kPoolWaitMs)
        // IC8TEM-Claude (24/12): anche il calcolo degli aerei verso il DX, gia' annullato: puo' essere fermo su un disco lento
        && nbm::aircraft::PathWindowsJob::waitForDone (nbm::closing::kPoolWaitMs);

      // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Copia di sicurezza»): dopo l'ultimo salvataggio della chiusura, se il
      // .ini e' sano diventa la copia di sicurezza (durante la sessione lo fa MainWindow una volta al minuto)
      if (settings_file.isEmpty ())
        {
          multi_settings.settings ()->sync ();
          if (QSettings::NoError == multi_settings.settings ()->status ())
            nbm::inibackup::keep (multi_settings.settings ()->fileName ());
        }

      // clean up lazily initialized resources
      // voce 652, revisione: non sotto un lavoro che non ha finito (decodifica veloce: usa queste FFT). Si esce diretti, qui sotto
      if (!nbm::closing::exitDirect (0, nbm::closing::abandonedThreads (), poolDone))
        {
          jtty_release_fft_resources ();
          {
            int nfft {-1};
            int ndim {1};
            int isign {1};
            int iform {1};
            // free FFT plan resources
            four2a_ (nullptr, &nfft, &ndim, &isign, &iform, 0);
          }
          fftwf_forget_wisdom ();
          fftwf_cleanup ();
        }

      temp_dir.removeRecursively (); // clean up temp files
      if (startup_smoke_test && !result)
        {
          smoke_phase ("cleanup complete");
          std::cout << "WSJT-X startup smoke test passed" << std::endl;
        }
      // IC8TEM-Claude (22/12, voce 551, revisione avversaria): un thread di MSHV (fase tardiva FT8, WideWatch, secondo
      // canale) puo' star ancora decodificando a finestra chiusa, e nessuno lo aspettava: tornando da qui i distruttori
      // statici gli tolgono le tabelle che usa e NBMODES si chiudeva con un rapporto di crash (sul Mac «chiusura
      // inattesa» dopo un'uscita normale). Si aspetta al massimo 3 s; se non basta si esce senza distruttori, come per
      // CALL3.TXT qui sopra: le impostazioni e i file sono gia' scritti
      QElapsedTimer mshvWait;
      mshvWait.start ();
      while (nbm::MshvEngine::liveThreads () > 0 && mshvWait.elapsed () < 3000) QThread::msleep (20);
      // voce 652: lo stesso con il filo dell'audio abbandonato da ~MainWindow e con un lavoro in sottofondo che non finisce
      if (nbm::closing::exitDirect (nbm::MshvEngine::liveThreads (), nbm::closing::abandonedThreads (), poolDone))
        {
          if (nbm::MshvEngine::liveThreads () > 0) LOG_WARN ("Chiusura: decodifica di MSHV ancora in corso dopo 3 s, uscita diretta");
          if (nbm::closing::abandonedThreads () > 0) LOG_WARN ("Chiusura: filo dell'audio o ricevitore SDR ancora fermo, uscita diretta");
          if (!poolDone) LOG_WARN ("Chiusura: un lavoro in sottofondo non finisce, uscita diretta");
          multi_settings.settings ()->sync ();
          boost::log::core::get ()->flush ();
          std::fflush (nullptr);
          instance_lock.unlock ();
          nbm::instance::forgetClosing (instance_lock_path);
#ifdef Q_OS_WIN
          TerminateProcess (GetCurrentProcess (), static_cast<UINT> (result));
#endif
          std::_Exit (result);
        }
      return result;
    }
  catch (std::exception const& e)
    {
      nbm::closing::guard ().stop ();   // voce 652: il messaggio aspetta l'operatore
      if (!automated_test)
        {
          nbm::fullprof::hideNotice ();   // voce 650
          MessageBox::critical_message (nullptr, "Fatal error", e.what ());
        }
      std::cerr << "Error: " << e.what () << '\n';
    }
  catch (...)
    {
      nbm::closing::guard ().stop ();
      if (!automated_test)
        {
          nbm::fullprof::hideNotice ();
          MessageBox::critical_message (nullptr, "Unexpected fatal error");
        }
      std::cerr << "Unexpected fatal error\n";
      throw;			// hoping the runtime might tell us more about the exception
    }
  return -1;
}
