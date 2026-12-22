// NBMODES-IC8TEM - voci 584 e 585: chiusura del programma con la Multi Answer a log diviso e coi QSO in sospeso.
// Le decisioni sono provate per intero; l'ordine dentro closeEvent si legge dal sorgente (MainWindow non si apre qui).
#include <QtTest>
#include <QFile>
#include <QTemporaryDir>

#include "logbook/NbmMaLogFile.hpp"
#include "widgets/NbmCloseOrder.hpp"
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

  void whoIsAskedAndWhoIsTold ()
  {
    QVERIFY (closing::askOperator (false, false, true, true, true, false));
    QVERIFY (!closing::askOperator (false, false, true, true, true, true));   // Windows si spegne
    QVERIFY (!closing::askOperator (false, true, true, true, true, false));   // UDP o aggiornamento
    QVERIFY (!closing::askOperator (true, false, true, true, true, false));
    QVERIFY (closing::tellAtExit (true, false));
    QVERIFY (!closing::tellAtExit (false, false));   // nessuno alla radio
    QVERIFY (!closing::tellAtExit (true, true));     // cambio di configurazione: lo dice la finestra nuova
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
