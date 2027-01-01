// NBMODES-IC8TEM - voci 584 e 585: chiusura del programma con la Multi Answer a log diviso e coi QSO in sospeso.
// Le decisioni sono provate per intero; l'ordine dentro closeEvent si legge dal sorgente (MainWindow non si apre qui).
#include <QtTest>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QThread>
#include <atomic>

#include "logbook/NbmMaLogFile.hpp"
#include "widgets/NbmCloseGuard.hpp"
#include "widgets/NbmCloseOrder.hpp"
#include "widgets/NbmInstanceLock.hpp"
#include "widgets/NbmTxSwitch.hpp"

using namespace nbm;

namespace
{
  QString source (char const * name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + QLatin1String (name)};
    return f.open (QIODevice::ReadOnly) ? QString::fromUtf8 (f.readAll ()).remove ('\r') : QString {};
  }

  // il corpo di una funzione, senza i commenti
  QString body (QString const& text, QString const& signature)
  {
    int const from = text.indexOf (signature);
    if (from < 0) return {};
    int const to = text.indexOf (QStringLiteral ("\n}\n"), from);
    QStringList out;
    for (auto const& line : text.mid (from, to - from).split ('\n')) out << line.section (QStringLiteral ("//"), 0, 0);
    return out.join ('\n');
  }
}

class TestNbmCloseOrder : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void updateWaitsForTheLogWindow ()
  {
    closing::Station s;
    QVERIFY (closing::idleForUpdate (s));
    s.logWindow = true;
    QVERIFY (!closing::idleForUpdate (s));
    s.logWindow = false;
    s.logQueue = true;
    QVERIFY (!closing::idleForUpdate (s));
    s.logQueue = false;
    s.importing = true;   // voce 627
    QVERIFY (!closing::idleForUpdate (s));
    for (auto flag : {&closing::Station::transmitting, &closing::Station::autoTx, &closing::Station::tune,
                      &closing::Station::ptt, &closing::Station::modalWindow, &closing::Station::closing})
      {
        closing::Station one;
        one.*flag = true;
        QVERIFY (!closing::idleForUpdate (one));
      }
  }

  // voce 696 (IU1DOF, 22/12): l'aggiornamento si riavvia solo a mouse e tastiera fermi, e lo dice un minuto prima
  void updateRestartIsAnnounced ()
  {
    using Say = closing::UpdateWait::Say;
    closing::UpdateWait w;
    QList<Say> said;
    for (int i = 0; i < 5; ++i) said << w.step (true, 30000 + 20000 * i, false);
    QCOMPARE (said, (QList<Say> {Say::Nothing, Say::Nothing, Say::Announce, Say::Nothing, Say::Nothing}));
    QCOMPARE (w.step (true, 120000, false), Say::Restart);
    // il mouse si muove dopo l'avviso: si toglie l'avviso e si riparte da capo
    for (int i = 0; i < 3; ++i) w.step (true, 60000, false);
    QCOMPARE (w.step (true, 3000, false), Say::Withdraw);
    QCOMPARE (w.step (true, 3000, false), Say::Nothing);
    QCOMPARE (w.ticks, 0);
    // lo stesso se si accende la TX
    for (int i = 0; i < 4; ++i) w.step (true, 60000, false);
    QCOMPARE (w.step (false, 90000, false), Say::Withdraw);
    // operatore al PC: mai
    for (int i = 0; i < 50; ++i) QCOMPARE (w.step (true, 29999, false), Say::Nothing);
    // non si sa da quanto e' fermo: conta solo la stazione, sempre con l'avviso
    said.clear ();
    for (int i = 0; i < 6; ++i) said << w.step (true, -1, false);
    QCOMPARE (said.count (Say::Announce), 1);
    QCOMPARE (said.last (), Say::Restart);
    // MAP65 aperto: si prova senza annunciare; chiuso MAP65, prima l'avviso e poi un minuto intero
    said.clear ();
    for (int i = 0; i < 5; ++i) said << w.step (true, 60000, true);
    QCOMPARE (said.count (Say::Nothing), 5);
    QCOMPARE (w.step (true, 60000, false), Say::Announce);
    QCOMPARE (w.step (true, 60000, false), Say::Nothing);
    QCOMPARE (w.step (true, 60000, false), Say::Nothing);
    QCOMPARE (w.step (true, 60000, false), Say::Restart);

    // riavvio fallito (disco pieno): si riprova dopo mezz'ora e di nuovo con l'avviso, mai in silenzio
    w.failed ();
    for (int i = 0; i < 90; ++i) QCOMPARE (w.step (true, 60000, false), Say::Nothing);
    said.clear ();
    for (int i = 0; i < 6; ++i) said << w.step (true, 60000, false);
    QCOMPARE (said.count (Say::Announce), 1);
    QCOMPARE (said.last (), Say::Restart);

    auto const setup = body (source ("widgets/mainwindow_nbmlayout.cpp"), QStringLiteral ("void MainWindow::nbmSetupUpdater"));
    int const ask = setup.indexOf (QStringLiteral ("m_nbmUpdateWait.step (idle, nbm::Updater::inputIdleMs (), silent)"));
    QVERIFY (ask > 0);
    QVERIFY (ask < setup.indexOf (QStringLiteral ("nbmUpdateRestart ()")));
  }

  // voce 785 (DK5EW): «Installa ora» a stazione ferma riavvia subito, senza guardare mouse e tastiera; mai a stazione occupata
  void installNowDoesNotWait ()
  {
    auto const layout = source ("widgets/mainwindow_nbmlayout.cpp");
    QVERIFY (layout.contains (QStringLiteral ("&nbm::Updater::installRequested, this, &MainWindow::nbmUpdateInstallNow, Qt::QueuedConnection")));
    auto const now = body (layout, QStringLiteral ("void MainWindow::nbmUpdateInstallNow"));
    int const busy = now.indexOf (QStringLiteral ("if (!nbmUpdateIdle ())"));
    int const leave = now.indexOf (QStringLiteral ("return;"), busy);
    QVERIFY (busy > 0 && leave > busy && now.indexOf (QStringLiteral ("nbmUpdateRestart ()")) > leave);
    QVERIFY (!now.contains (QStringLiteral ("inputIdleMs")));
    auto const updater = source ("widgets/NbmUpdater.cpp");
    QVERIFY (updater.mid (updater.indexOf (QStringLiteral ("void Updater::installNow ()")), 900).contains (QStringLiteral ("Q_EMIT installRequested ()")));
  }

  void whoIsAskedAndWhoIsTold ()
  {
    QVERIFY (closing::askOperator (false, false, true, true, true, false));
    QVERIFY (!closing::askOperator (false, false, true, true, true, true));   // Windows si spegne
    QVERIFY (!closing::askOperator (false, true, true, true, true, false));   // aggiornamento
    QVERIFY (!closing::askOperator (true, false, true, true, true, false));
    QVERIFY (closing::tellAtExit (true, false));
    QVERIFY (!closing::tellAtExit (false, false));   // nessuno alla radio
    QVERIFY (!closing::tellAtExit (true, true));     // cambio di configurazione: lo dice la finestra nuova
  }

  // voce 935: «Chiudi a fine QSO»: si chiude dopo il mio ultimo messaggio, mai in mezzo
  void closeAtTheEndOfTheQso ()
  {
    using End = closing::ExitAtEnd;
    using Step = End::Step;
    auto const now = [] (bool open, bool tx, bool enable, bool window = false) {
        End::Now n;
        n.qsoOpen = open;
        n.transmitting = tx;
        n.enableTx = enable;
        n.window = window;
        return n;
      };
    End e;
    QVERIFY (!e.waiting ());
    QCOMPARE (e.step (now (false, false, false), 0), Step::Wait);        // mai chiesto

    // RR73 registrato durante la TX: si chiude quando la TX finisce, anche con «Abilita TX» acceso (poi il CQ ripartirebbe)
    e.arm (1000, 15.0);
    QVERIFY (e.waiting ());
    QCOMPARE (e.step (now (true, false, true), 2000), Step::Wait);
    QCOMPARE (e.step (now (true, true, true), 15000), Step::Wait);
    QCOMPARE (e.step (now (false, true, true), 20000), Step::Wait);
    QCOMPARE (e.step (now (false, false, true), 28000), Step::Stop);
    QVERIFY (!e.waiting ());                                             // lo stop che fa NBMODES non annulla
    QCOMPARE (e.step (now (false, true, false), 28500), Step::Wait);     // coda del PTT
    QCOMPARE (e.step (now (false, false, false), 29000), Step::Close);

    // finito in ricezione col mio 73 ancora da mandare: prima parte il 73
    e.arm (0, 15.0);
    QCOMPARE (e.step (now (true, true, true), 1000), Step::Wait);
    QCOMPARE (e.step (now (true, false, true), 13000), Step::Wait);
    QCOMPARE (e.step (now (false, false, true), 28000), Step::Wait);
    QCOMPARE (e.step (now (false, true, true), 30500), Step::Wait);
    QCOMPARE (e.step (now (false, false, false), 43000), Step::Close);

    // lasciato dal DX, TX spenta dal limite di ripetizioni: tre secondi; con la TX accesa e niente da mandare due periodi
    e.arm (0, 15.0);
    QCOMPARE (e.step (now (true, false, true), 1000), Step::Wait);
    QCOMPARE (e.step (now (false, false, false), 9000), Step::Wait);
    QCOMPARE (e.step (now (false, false, false), 11999), Step::Wait);
    QCOMPARE (e.step (now (false, false, false), 12000), Step::Close);
    e.arm (0, 15.0);
    QCOMPARE (e.step (now (false, false, true), 1000), Step::Wait);
    QCOMPARE (e.step (now (false, false, true), 30999), Step::Wait);
    QCOMPARE (e.step (now (false, false, true), 31000), Step::Stop);

    // il DX risponde ancora: il QSO si riapre e si aspetta di nuovo
    e.arm (0, 15.0);
    QCOMPARE (e.step (now (false, false, true), 1000), Step::Wait);
    QCOMPARE (e.step (now (true, false, true), 20000), Step::Wait);
    QCOMPARE (e.step (now (false, false, true), 40000), Step::Wait);

    // tetto: si ferma la TX e si chiude anche a QSO aperto; una TX che non si spegne non tiene acceso NBMODES
    QCOMPARE (End::capMs (15.0), 300000LL);
    QCOMPARE (End::capMs (60.0), 480000LL);
    QCOMPARE (End::capMs (1800.0), 1800000LL);
    e.arm (0, 15.0);
    QCOMPARE (e.step (now (true, true, true), 299999), Step::Wait);
    QCOMPARE (e.step (now (true, true, true), 300000), Step::Stop);
    QCOMPARE (e.step (now (true, true, false), 309999), Step::Wait);
    QCOMPARE (e.step (now (true, true, false), 310000), Step::Close);

    // finestra modale aperta: la principale non si chiude sotto di lei
    e.arm (0, 15.0);
    QCOMPARE (e.step (now (false, false, false, true), 0), Step::Wait);
    QCOMPARE (e.step (now (false, false, false, true), 5000), Step::Wait);
    QCOMPARE (e.step (now (false, false, false), 6000), Step::Close);
    e.arm (0, 15.0);
    e.cancel ();
    QCOMPARE (e.step (now (false, false, false), 400000), Step::Wait);

    // nel programma: Windows e aggiornamento non passano dalla domanda; Arresta TX annulla; la chiusura vera toglie l'attesa
    auto const close = body (source ("widgets/mainwindow.cpp"), QStringLiteral ("void MainWindow::closeEvent"));
    int const ask = close.indexOf (QStringLiteral ("closing::askOperator"));
    int const later = close.indexOf (QStringLiteral ("nbmExitAtEndArm (wantExtract)"));
    QVERIFY (ask > 0 && later > ask);
    QVERIFY (close.mid (later, 80).contains (QStringLiteral ("e->ignore ();")));
    QVERIFY (close.indexOf (QStringLiteral ("nbmExitAtEndDrop (nullptr)")) > later
             && close.indexOf (QStringLiteral ("nbmExitAtEndDrop (nullptr)")) < close.indexOf (QStringLiteral ("nbmTxOffNow ()")));
    auto const stop = body (source ("widgets/mainwindow_slots.cpp"), QStringLiteral ("void MainWindow::requestTxStop"));
    QVERIFY (stop.contains (QStringLiteral ("m_nbmExitAtEnd.waiting ()) nbmExitAtEndDrop (")));
    auto const session = body (source ("widgets/mainwindow.cpp"), QStringLiteral ("void MainWindow::nbmWindowsSessionEnds"));
    QVERIFY (session.contains (QStringLiteral ("nbmAcceptExitPrompt ()")));   // «Si'», mai «a fine QSO»
    // seguito: lo stop dell'auto-sequenza a QSO finito non annulla (Hound: la riga della Fox che chiude), «Abilita TX» tolto a mano si'
    QVERIFY (stop.contains (QStringLiteral ("UserHalt && !m_nbmSequenceStop && m_nbmExitAtEnd.waiting ()")));
    auto const main = source ("widgets/mainwindow.cpp");
    QVERIFY (body (main, QStringLiteral ("bool MainWindow::nbmHoundLine")).contains (QStringLiteral ("{m_nbmSequenceStop, true}")));
    QCOMPARE (main.count (QStringLiteral ("{m_nbmSequenceStop, true}")), 4);
    QVERIFY (body (source ("widgets/mainwindow_slots.cpp"), QStringLiteral ("bool MainWindow::setAutoTxEnabled"))
             .contains (QStringLiteral ("origin == TxControlOrigin::Local && wasAuto && m_nbmExitAtEnd.waiting ()) nbmExitAtEndDrop (")));
    // in attesa non si comincia con nessuno di nuovo: coda della Fox, Multi Answer, Caccia
    QVERIFY (main.contains (QStringLiteral ("while(!m_nbmExitAtEnd.waiting () && !m_nbmAway.finishing () && !m_houndQueue.isEmpty())")));
    auto const ma = source ("widgets/mainwindow_multianswer.cpp");
    QCOMPARE (ma.count (QStringLiteral ("!m_nbmExitAtEnd.waiting ()")), 2);   // W2 e CQ nello slot libero
    // chi si aspetta rientra dalla coda, gli altri no: clic, «rispondi subito», prossimo scelto, coda a uno e a piu' slot
    for (auto const * name : {"void MainWindow::nbmMaClickServe", "void MainWindow::nbmMaAnswerNow", "bool MainWindow::nbmMaNextChosen",
                              "bool MainWindow::nbmMaMultiStep"})
      QVERIFY2 (body (ma, QLatin1String (name)).contains (QStringLiteral ("nbmExitAtEndAllows (")), name);
    QCOMPARE (ma.count (QStringLiteral ("nbmExitAtEndAllows (")), 6);
    QVERIFY (body (main, QStringLiteral ("bool MainWindow::tryAutomaticSelection")).contains (QStringLiteral ("if (!nbmExitAtEndAllows (call)) return false;")));
    QVERIFY (source ("widgets/mainwindow_nbmlayout.cpp").contains (QStringLiteral ("bool const closing = m_nbmExitAtEnd.waiting ();")));
  }

  // voce 936 (IC8TEM: «ignorato sempre»): il Close via UDP di un altro programma si scrive nel registro e basta
  void udpCloseIsIgnored ()
  {
    auto const window = source ("widgets/mainwindow.cpp");
    int const at = window.indexOf (QStringLiteral ("&MessageClient::close, this,"));
    QVERIFY (at > 0);
    QCOMPARE (window.count (QStringLiteral ("&MessageClient::close")), 1);
    auto const handler = window.mid (at, window.indexOf (QStringLiteral ("});"), at) - at);
    QVERIFY (handler.contains (QStringLiteral ("LOG_WARN")));
    for (auto const * never : {" close (", "m_nbmExitConfirmed", "nbmAcceptExitPrompt", "quit"})
      QVERIFY2 (!handler.contains (QLatin1String (never)), never);
  }

  // voce 627: si dice solo se nel log non e' entrato niente
  void interruptedImport ()
  {
    QVERIFY (closing::importLost (true, true, 0));
    QVERIFY (closing::importLost (false, true, 0));    // errore o memoria finita
    QVERIFY (!closing::importLost (false, false, 0));  // finita, niente di nuovo
    QVERIFY (!closing::importLost (false, false, 120));
    QVERIFY (!closing::importLost (true, false, 120)); // la scrittura era gia' cominciata ed e' finita
  }

  // voci 623, 626 e 627: TX giu' prima di tutto, l'importazione si aspetta a radio lasciata, «blocked» spento per la finestra dopo
  void txFirstAndNothingLeftBehind ()
  {
    auto const close = body (source ("widgets/mainwindow.cpp"), QStringLiteral ("void MainWindow::closeEvent"));
    int const off = close.indexOf (QStringLiteral ("nbmTxOffNow ()"));
    int const busy = close.indexOf (QStringLiteral ("nbmTxBusyAtClose ="));
    int const firstQsos = close.indexOf (QStringLiteral ("nbmLogHeldQsosNow ()"));
    int const lastQsos = close.lastIndexOf (QStringLiteral ("nbmLogHeldQsosNow ()"));
    int const unblock = close.indexOf (QStringLiteral ("blocked = false"));
    int const closingFlag = close.indexOf (QStringLiteral ("m_closing = true"));
    int const rig = close.indexOf (QStringLiteral ("transceiver_offline ()"));
    int const wait = close.indexOf (QStringLiteral ("nbmImportStopAndWait ()"));
    int const settings = close.indexOf (QStringLiteral ("writeSettings ()"));
    QVERIFY2 (off > busy && off < firstQsos, "la TX si ferma per prima, dopo averne letto lo stato (voce 413)");
    QVERIFY2 (unblock > lastQsos && unblock < closingFlag, "blocked si spegne dopo l'ultimo QSO registrato");
    QVERIFY2 (wait > rig && wait < settings, "l'importazione si aspetta a radio lasciata");
    QVERIFY (close.indexOf (QStringLiteral ("*m_nbmImportStop = true")) < firstQsos);

    auto const tx = body (source ("widgets/mainwindow.cpp"), QStringLiteral ("void MainWindow::nbmTxOffNow"));
    int const decide = tx.indexOf (QStringLiteral ("nbmTxSwitchTxEnded (false)"));
    QVERIFY2 (decide > 0 && decide < tx.indexOf (QStringLiteral ("stopTx ()")), "prima si decide quali QSO valgono");
    QVERIFY2 (tx.indexOf (QStringLiteral ("stopTx2 ()")) > tx.indexOf (QStringLiteral ("stopTx ()")), "PTT giu' senza aspettare il timer");

    QVERIFY (tx.contains (QStringLiteral ("finalizeMmttyExternalAbort ()")));
    QVERIFY2 (close.mid (busy, 200).contains (QStringLiteral ("ptt0Timer.isActive ()")), "voce 413: la coda del PTT e' ancora TX");

    auto const session = body (source ("widgets/mainwindow.cpp"), QStringLiteral ("void MainWindow::nbmWindowsSessionEnds"));
    QVERIFY (session.indexOf (QStringLiteral ("nbmTxOffNow ()")) > 0);
    int const alc = session.indexOf (QStringLiteral ("nbmAlcCalAbortNow ()"));
    QVERIFY (alc > session.indexOf (QStringLiteral ("nbmTxOffNow ()")) && alc < session.indexOf (QStringLiteral ("writeSettings ()")));
    QVERIFY (session.indexOf (QStringLiteral ("nbmTxOffNow ()")) < session.indexOf (QStringLiteral ("nbmLogHeldQsosNow ()")));

    QVERIFY2 (source ("widgets/mainwindow_slots.cpp").contains (QStringLiteral ("if (blocked && (checked || !m_tune)) return;")),
              "lo stop di un Tune acceso passa sempre");
  }

  // voce 650: a un cambio di profilo completo prima vanno a log i QSO in sospeso (voci 585, 621 e 622) e si scrivono le impostazioni,
  // poi si prendono le righe a video e le code di invio per la finestra nuova; mai in una chiusura vera
  void profileSwitchLogsFirst ()
  {
    auto const close = body (source ("widgets/mainwindow.cpp"), QStringLiteral ("void MainWindow::closeEvent"));
    int const take = close.indexOf (QStringLiteral ("restarting ()) nbmFullTake ()"));
    QVERIFY (take > 0);
    QCOMPARE (close.count (QStringLiteral ("nbmFullTake ()")), 1);
    QVERIFY2 (close.lastIndexOf (QStringLiteral ("nbmLogHeldQsosNow ()")) < take, "prima i QSO in sospeso");
    QVERIFY2 (close.indexOf (QStringLiteral ("nbmTxOffNow ()")) < take, "TX giu' molto prima");
    QVERIFY2 (close.indexOf (QStringLiteral ("writeSettings ()")) < take, "le impostazioni del profilo che si lascia sono gia' scritte");
    QVERIFY2 (take < close.indexOf (QStringLiteral ("finished ()")), "la finestra nuova nasce dopo");
    // niente domanda «vuoi uscire?»: il profilo l'ha appena scelto l'operatore
    QVERIFY (close.contains (QStringLiteral ("|| (m_nbmSwitchByProgram && m_multi_settings->restarting ())) m_nbmExitConfirmed = true")));
  }

  // voce 625: nessun risultato dell'importazione o della guardia preso senza protezione
  void backgroundResultsAreSafe ()
  {
    auto const layout = source ("widgets/mainwindow_nbmlayout.cpp");
    QVERIFY (!layout.isEmpty ());
    QVERIFY (!layout.contains (QStringLiteral ("m_nbmImportWatch->result ()")));
    QVERIFY (!layout.contains (QStringLiteral ("m_nbmImportWatch->waitForFinished ()")));
    QVERIFY (!source ("widgets/mainwindow_qso.cpp").contains (QStringLiteral ("watch->result ()")));
  }

  // voce 652: il filo dell'audio fermo nel driver non tiene piu' acceso NBMODES senza finestre
  void aStuckThreadIsLeftBehind ()
  {
    std::atomic<bool> go {false};
    auto * stuck = QThread::create ([&go] {while (!go) QThread::msleep (5);});   // come una chiamata del driver che non torna
    stuck->start ();
    QElapsedTimer t;
    t.start ();
    QVERIFY (!stuck->wait (300));
    QVERIFY (t.elapsed () >= 250 && t.elapsed () < 5000);
    go = true;
    QVERIFY (stuck->wait (10000));
    delete stuck;
    QVERIFY (closing::kAudioWaitMs >= 4000 && closing::kAudioWaitMs <= 10000);
    QVERIFY (closing::kSdrWaitMs > 3000 && closing::kSdrWaitMs + 1000 <= closing::kAudioWaitMs);   // un SDR si prende fino a 3 s
  }

  // voce 652, revisione: tutta la chiusura ha un limite, non solo l'audio
  void theWholeCloseHasALimit ()
  {
    auto * guard = new closing::Guard;   // mai distrutto, come quello vero: il suo filo puo' dormire ancora
    static std::atomic<int> late;
    late = 0;
    QVERIFY (guard->start (100));                 // nessuno ha detto che cosa fare: niente
    QTest::qWait (300);
    guard->whenLate ([] {++late;});
    QVERIFY (guard->start (150));
    QCOMPARE (int (late), 0);
    QTRY_COMPARE_WITH_TIMEOUT (int (late), 1, 5000);
    QTest::qWait (300);
    QCOMPARE (int (late), 1);                     // una volta sola
    QVERIFY (guard->start (200));                 // la finestra torna (cambio di configurazione), o c'e' un messaggio
    guard->stop ();
    QTest::qWait (500);
    QCOMPARE (int (late), 1);
    QVERIFY (guard->start (100));
    QVERIFY (guard->start (600));                 // da capo: conta solo l'ultimo
    QTest::qWait (300);
    QCOMPARE (int (late), 1);
    QTRY_COMPARE_WITH_TIMEOUT (int (late), 2, 5000);

    // piu' di una chiusura lenta ma buona, e chi arriva dopo aspetta abbastanza da vederla finire (piu' i 2 s dell'uscita)
    QVERIFY (closing::kWholeMs >= 45000 && closing::kWholeMs <= 90000);
    // terza revisione: il foglietto nasce in closeEvent, prima dei testi JTTY e della radio da spegnere (5 s l'uno)
    QVERIFY (instance::kSaidClosingWaitMs >= closing::kWholeMs + 15000);
    QVERIFY (closing::kPoolWaitMs < closing::kWholeMs);
  }

  // voce 652, seconda revisione: prima di uscire si lasciano i blocchi (istanza, radio). Un disco fermo non trattiene l'uscita
  void theLocksAreLeftFirst ()
  {
    auto * guard = new closing::Guard;
    static std::atomic<int> left, seen;
    static std::atomic<bool> go;
    left = 0;
    seen = -1;
    go = false;
    guard->release ("istanza", [] {++left;});
    guard->release ("radio", [] {++left;});
    guard->release ("altro", [] {left += 100;});
    guard->release ("altro", {});                 // chi lo possiede lo distrugge: non si tocca piu'
    guard->whenLate ([] {seen = int (left);});
    QVERIFY (guard->start (100));
    QTRY_COMPARE_WITH_TIMEOUT (int (seen), 2, 5000);

    seen = -1;
    guard->release ("fermo", [] {while (!go) QThread::msleep (5);});
    QVERIFY (guard->start (100));
    QTRY_VERIFY_WITH_TIMEOUT (seen >= 0, 10000);
    go = true;
    QTRY_COMPARE_WITH_TIMEOUT (int (left), 4, 5000);
  }

  void whenTheExitIsDirect ()
  {
    QVERIFY (!closing::exitDirect (0, 0, true));   // la chiusura di sempre
    QVERIFY (closing::exitDirect (1, 0, true));    // MSHV ancora in decodifica (voce 551)
    QVERIFY (closing::exitDirect (0, 1, true));    // filo dell'audio abbandonato
    QVERIFY (closing::exitDirect (0, 0, false));   // un lavoro in sottofondo che non finisce
    QCOMPARE (int (closing::abandonedThreads ()), 0);
  }

  // l'ordine vero, letto dai sorgenti
  void theAudioWaitHasALimit ()
  {
    auto const window = source ("widgets/mainwindow.cpp");
    auto const end = body (window, QStringLiteral ("MainWindow::~MainWindow"));
    QVERIFY (!end.isEmpty ());
    QVERIFY2 (!end.contains (QStringLiteral ("m_audioThread.wait ()")), "nessuna attesa senza limite");
    int const quit = end.indexOf (QStringLiteral ("m_audioThread.quit ()"));
    int const wait = end.indexOf (QStringLiteral ("m_audioThread.wait (nbm::closing::kAudioWaitMs)"));
    QVERIFY (quit > 0 && wait > quit);
    QVERIFY (end.indexOf (QStringLiteral ("abandonedThreads ()")) > wait);
    // ~QThread con il filo vivo chiude il programma con un errore: l'oggetto sta nello heap
    QVERIFY (source ("widgets/mainwindow.h").contains (QStringLiteral ("QThread& m_audioThread {*new QThread};")));

    // closeEvent: QSO e importazione scritti, poi parte il limite di tutta la chiusura; impostazioni sul disco prima delle attese
    auto const close = body (window, QStringLiteral ("void MainWindow::closeEvent"));
    int previous = -1;
    for (auto const& step : {QStringLiteral ("nbmLogHeldQsosNow ()"), QStringLiteral ("m_closing = true;"),
                             // la chiusura e' decisa: lo si scrive prima delle attese, anche al cambio di configurazione (fuori
                             // dall'if di noDialogFromNow): senza, chi arrivava dopo dava per bloccata una copia sana
                             QStringLiteral ("restarting ())) nbm::crash::noDialogFromNow ();"),
                             QStringLiteral ("\n  if (auto const& note = nbm::instance::closingStarted ()) note ();"),
                             QStringLiteral ("drainJttyReceive()"),
                             QStringLiteral ("m_config.transceiver_offline ()"), QStringLiteral ("nbmImportStopAndWait ()"),
                             QStringLiteral ("nbm::closing::guard ().start ()"),
                             QStringLiteral ("m_nbmUdpPortsLock.reset ()"), QStringLiteral ("writeSettings ()"),
                             QStringLiteral ("m_config.save_settings_now ()"), QStringLiteral ("nbmLateShutdown ()"),
                             QStringLiteral ("shutdownAtClose ()")})
      {
        int const at = close.indexOf (step, previous + 1);
        QVERIFY2 (at > previous, qPrintable (step));
        previous = at;
      }
    // le finestre che si chiudono dopo salvano la loro posizione: sul disco prima della prima attesa del distruttore
    int const sync = end.indexOf (QStringLiteral ("m_settings->sync ()"));
    QVERIFY (sync > 0 && sync < end.indexOf (QStringLiteral ("waitForFinished ()")) && sync < quit);
  }

  void theEndOfMain ()
  {
    auto const main = source ("main.cpp");
    int const late = main.indexOf (QStringLiteral ("nbm::closing::guard ().whenLate ("));
    int const note = main.indexOf (QStringLiteral ("nbm::instance::noteClosing ("));
    int const run = main.indexOf (QStringLiteral ("result = a.exec();"));
    int const loop = main.lastIndexOf (QStringLiteral ("      do\n"), run);
    int const back = main.indexOf (QStringLiteral ("nbm::closing::guard ().stop ();"), loop);
    int const forget = main.indexOf (QStringLiteral ("nbm::instance::forgetClosing (instance_lock_path)"), loop);
    int const window = main.indexOf (QStringLiteral ("MainWindow w("), loop);
    QVERIFY (late > 0 && note > late && loop > note);
    // cambio di configurazione: il limite si ferma subito, il foglietto resta finche' la finestra nuova non c'e'
    QVERIFY (back > loop && window > back && forget > window && run > forget);
    // lo scrive closeEvent appena la chiusura e' decisa, e aboutToQuit per le altre strade
    int const started = main.indexOf (QStringLiteral ("nbm::instance::closingStarted () = nbm_note_closing;"));
    QVERIFY (started > note && started < loop);
    int const quitting = main.indexOf (QStringLiteral ("&QCoreApplication::aboutToQuit, nbm_note_closing)"));
    QVERIFY (quitting > note && quitting < loop);

    int const pool = main.indexOf (QStringLiteral ("waitForDone (nbm::closing::kPoolWaitMs)"));
    int const fft = main.indexOf (QStringLiteral ("fftwf_cleanup ()"), pool);
    int const held = main.indexOf (QStringLiteral ("nbm::closing::exitDirect (0,"), pool);
    int const direct = main.indexOf (QStringLiteral ("nbm::closing::exitDirect (nbm::MshvEngine"));
    QVERIFY (pool > run && held > pool && fft > held && direct > fft);
    QVERIFY2 (!main.contains (QStringLiteral ("waitForFinished ()")), "alla fine nessuna attesa senza limite");

    // l'avviso della Multi Answer divisa aspetta l'operatore: il limite si ferma prima
    auto const bye = body (main, QStringLiteral ("~NbmFarewellAtExit ()"));
    int const stop = bye.indexOf (QStringLiteral ("nbm::closing::guard ().stop ()"));
    QVERIFY (stop > 0 && stop < bye.indexOf (QStringLiteral ("box.exec ()")));

    // il foglietto dell'altra copia non si tocca: lo toglie solo chi ha preso il blocco
    QVERIFY (main.contains (QStringLiteral ("~NbmClosingNote () {if (ours) nbm::instance::forgetClosing (path);}")));
    int const locked = main.indexOf (QStringLiteral ("nbm_closing_note.ours = true;"));
    QVERIFY (locked > main.indexOf (QStringLiteral ("while (!instance_lock.tryLock ())")) && locked < late);

    // a tempo scaduto si lasciano anche i blocchi, e non si toccano piu' quando chi li possiede li distrugge
    int const given = main.indexOf (QStringLiteral ("nbm::closing::guard ().release (\"istanza\", [&instance_lock"));
    int const taken = main.indexOf (QStringLiteral ("nbm::closing::guard ().release (\"istanza\", {})"));
    QVERIFY (given > locked && taken > given && taken < late);
    // voce 650: se si stava cambiando profilo NBMODES non sparisce: tolto il blocco, riparte con quello scelto, una volta sola
    auto const letGo = main.mid (given, taken - given);
    int const relaunch = letGo.indexOf (QStringLiteral ("if (multi_settings.restarting ()) nbm_restart_with ("));
    QVERIFY (relaunch > letGo.indexOf (QStringLiteral ("nbm::instance::forgetClosing (instance_lock_path);")));
    int const forced = main.indexOf (QStringLiteral ("nbm::instance::beforeForcedExit () = [&instance_lock"));
    QVERIFY (forced > locked && main.mid (forced, given - forced).contains (QStringLiteral ("if (switching) nbm_restart_with (")));
    QVERIFY (main.contains (QStringLiteral ("if (done.exchange (true)) return;")));
    auto const config = source ("Configuration.cpp");
    QVERIFY (config.contains (QStringLiteral ("nbm::closing::guard ().release (\"radio\", [this]")));
    auto const gone = body (config, QStringLiteral ("Configuration::impl::~impl ()"));
    int const written = gone.lastIndexOf (QStringLiteral ("write_settings ();"));
    QVERIFY (written > 0 && gone.indexOf (QStringLiteral ("nbm::closing::guard ().release (\"radio\", {})")) > written);

    // chi ha aspettato la chiusura di un'altra copia si apre da quando prende il blocco
    QVERIFY (body (main, QStringLiteral ("nbm::instance::LockOwner probe_lock_owner")).contains (QStringLiteral ("openingAgeMs (")));
    // col foglietto e' quasi sempre una copia sana: Invio non la uccide
    QVERIFY (body (main, QStringLiteral ("BusyLock ask_about_stuck_copy"))
             .contains (QStringLiteral ("box.setDefaultButton (said ? cancel_button : close_button);")));

    // seconda revisione: il foglietto sparito o comparso nel frattempo conta, e una copia che si sta chiudendo si aspetta
    auto const busy = body (main, QStringLiteral ("BusyLock resolve_busy_lock"));
    QVERIFY (busy.contains (QStringLiteral ("nbm::instance::afterWait (owner, said)")));
    int const retry = busy.indexOf (QStringLiteral ("if (!waited && nbm::instance::judge (owner)"));
    QVERIFY (retry > 0 && retry < busy.indexOf (QStringLiteral ("ask_about_stuck_copy (")));
    // terza revisione: con due doppi clic il blocco puo' essere passato all'altro NBMODES nuovo, che non e' bloccato
    int const other = busy.indexOf (QStringLiteral ("if (pid != holder) return BusyLock::Retry;"));
    QVERIFY (other > retry && other < busy.indexOf (QStringLiteral ("ask_about_stuck_copy (")));

    // «chiudi la copia bloccata»: si guarda di nuovo prima di ucciderla
    auto const ask = body (main, QStringLiteral ("BusyLock ask_about_stuck_copy"));
    int const again = ask.indexOf (QStringLiteral ("probe_lock_owner ("));
    QVERIFY (again > ask.indexOf (QStringLiteral ("box.exec ()")) && again < ask.indexOf (QStringLiteral ("terminate_owner (")));
    QVERIFY (ask.contains (QStringLiteral ("nbm::instance::afterWait (now, said)")));
    // il consiglio c'e' nei due messaggi «gia' aperto» e, dalla voce 681, in quello che propone di togliere il blocco
    QCOMPARE (main.count (QStringLiteral ("no_window_hint (")), 5);   // dichiarazione, funzione e i tre messaggi
    // e si legge anche su uno schermo piccolo: la scritta di QInputDialog da sola non va a capo
    int const second = main.indexOf (QStringLiteral ("QInputDialog second;"));
    QVERIFY (second > 0 && main.mid (second, 1800).contains (QStringLiteral ("label->setWordWrap (true);")));
  }

  void noticeSurvivesTheRestart ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = malog::noticePath (dir.path ());
    QVERIFY (malog::readNotices (path).isEmpty ());
    QVERIFY (!malog::addNotice (path, QStringLiteral ("a.adi"), 0));
    QVERIFY (malog::addNotice (path, QStringLiteral ("C:/Attività radio/uno.adi"), 3));
    QVERIFY (malog::addNotice (path, QStringLiteral ("due.adi"), 1));
    QVERIFY (malog::addNotice (path, QStringLiteral ("C:/Attività radio/uno.adi"), 2));
    auto const list = malog::readNotices (path);
    QCOMPARE (list.size (), 2);
    QCOMPARE (list[0].file, QStringLiteral ("due.adi"));
    QCOMPARE (list[1].file, QStringLiteral ("C:/Attività radio/uno.adi"));
    QCOMPARE (list[1].qsos, 5);
    for (int i = 0; i < 30; ++i) QVERIFY (malog::addNotice (path, QString::number (i) + ".adi", 1));
    QCOMPARE (malog::readNotices (path).size (), 10);
  }

  void damagedNoticeIsIgnored ()
  {
    QTemporaryDir dir;
    auto const path = malog::noticePath (dir.path ());
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write ("\n\nxyz\n-4\tb.adi\n7\n2\tbuono.adi\n");
    f.close ();
    auto const list = malog::readNotices (path);
    QCOMPARE (list.size (), 1);
    QCOMPARE (list[0].qsos, 2);
  }

  void unconfirmedQsosAreListed ()
  {
    txswitch::OwedLogs<int> owed;
    owed.add ({QStringLiteral ("K1ABC"), false, true, 0, 1, false});
    owed.add ({QStringLiteral ("DK5EW"), false, false, 0, 2, false});
    QCOMPARE (owed.ready ({}, 0).size (), 1);
    QCOMPARE (owed.waiting (), QStringList {QStringLiteral ("DK5EW")});
  }

  // closeEvent: prima i QSO, poi (solo a TX ferma) la finestra dell'estratto, poi la radio; mai una finestra della MA
  void closeEventOrder ()
  {
    auto const close = body (source ("widgets/mainwindow.cpp"), QStringLiteral ("void MainWindow::closeEvent"));
    QVERIFY (!close.isEmpty ());
    int const busy = close.indexOf (QStringLiteral ("nbmTxBusyAtClose ="));
    int const qsos = close.indexOf (QStringLiteral ("nbmLogHeldQsosNow ()"));
    int const stop = close.indexOf (QStringLiteral ("requestTxStop ("));
    int const extract = close.indexOf (QStringLiteral ("nbmActivityExportExtract ()"));
    int const closingFlag = close.indexOf (QStringLiteral ("m_closing = true"));
    int const split = close.indexOf (QStringLiteral ("nbmMaSplitSessionEnd (true)"));
    int const rig = close.indexOf (QStringLiteral ("transceiver_offline ()"));
    QVERIFY (busy > 0);
    QVERIFY2 (qsos > busy, "i QSO in sospeso si registrano prima di chiudere");
    QVERIFY2 (stop > qsos, "la TX si ferma prima di aprire finestre");
    QVERIFY2 (extract > stop, "l'estratto si salva a TX ferma");
    QVERIFY (closingFlag > extract);
    QVERIFY2 (split > closingFlag, "l'avviso della Multi Answer viene quando la chiusura e' gia' partita");
    QVERIFY (rig > qsos);
    int const arm = close.indexOf (QStringLiteral ("nbmCallArmHalt ()"));
    QVERIFY2 (arm > qsos && arm < extract, "l'Aggancio si spegne prima della finestra dell'estratto");
    QVERIFY2 (close.indexOf (QStringLiteral ("nbmLogHeldQsosNow ()"), extract) < closingFlag
              && close.indexOf (QStringLiteral ("nbmLogHeldQsosNow ()"), extract) > extract,
              "i QSO confermati durante l'estratto vanno nel log");

    // Windows che si spegne: prima i QSO, poi TX e impostazioni
    auto const session = body (source ("widgets/mainwindow.cpp"), QStringLiteral ("void MainWindow::nbmWindowsSessionEnds"));
    QVERIFY (session.indexOf (QStringLiteral ("nbmLogHeldQsosNow ()")) > 0);
    QVERIFY (session.indexOf (QStringLiteral ("requestTxStop (")) > session.indexOf (QStringLiteral ("nbmLogHeldQsosNow ()")));
    QVERIFY (session.indexOf (QStringLiteral ("writeSettings ()")) > session.indexOf (QStringLiteral ("requestTxStop (")));
    QVERIFY (session.indexOf (QStringLiteral ("sync ()")) > session.indexOf (QStringLiteral ("writeSettings ()")));

    auto const enable = body (source ("widgets/mainwindow_slots.cpp"), QStringLiteral ("bool MainWindow::canEnableAutoTx"));
    QVERIFY2 (enable.contains (QStringLiteral ("m_nbmExitConfirmed")), "a uscita confermata la TX non si riaccende");

    auto const end = body (source ("widgets/mainwindow_multianswer.cpp"), QStringLiteral ("void MainWindow::nbmMaSplitSessionEnd"));
    QVERIFY (!end.isEmpty ());
    QVERIFY2 (!end.contains (QStringLiteral ("exec ()")), "alla chiusura nessuna finestra modale");
  }
};

QTEST_GUILESS_MAIN (TestNbmCloseOrder)

#include "test_nbm_close_order.moc"
