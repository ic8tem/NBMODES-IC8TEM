// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 745): «Attendi e chiama» resta armato dopo uno stop per QRM (widgets/NbmWaitCallKeep.hpp).
// Il piano vero dell'auto-sequenza (stop o no) e' in test_auto_sequence_reaction (waitCallNotStoppedWhenDxCloses).
#include <QtTest>
#include <QFile>

#include "widgets/NbmCallArm.hpp"
#include "widgets/NbmWaitCallKeep.hpp"

using namespace nbm::waitcall;

class TestNbmWaitCallKeep final
  : public QObject
{
  Q_OBJECT

  static QString source (QString const& name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + name};
    return f.open (QIODevice::ReadOnly | QIODevice::Text) ? QString::fromUtf8 (f.readAll ()) : QString {};
  }
  static QString body (QString const& text, QString const& signature)
  {
    int const at = text.indexOf (signature);
    int const end = at < 0 ? -1 : text.indexOf (QStringLiteral ("\n}\n"), at);
    return at < 0 ? QString {} : text.mid (at, end - at);
  }

private slots:
  void afterStop ()
  {
    QVERIFY (AfterBusyStop::Keep == afterBusyStop (true, true, false, 0, 12));
    QVERIFY (AfterBusyStop::Keep == afterBusyStop (true, true, false, 11, 12));
    QVERIFY (AfterBusyStop::WatchdogSpent == afterBusyStop (true, true, false, 12, 12));
    QVERIFY (AfterBusyStop::Off == afterBusyStop (false, true, false, 0, 12));   // pulsante spento: non si accende da solo
    QVERIFY (AfterBusyStop::Off == afterBusyStop (true, false, false, 0, 12));   // Fox, Hound, contest
    QVERIFY (AfterBusyStop::Off == afterBusyStop (true, true, true, 0, 12));     // Caccia o Multi Answer
  }

  // un DX che lavora la fila per ore: una TX a ogni richiamo, poi lo stop. La somma resta nel watchdog
  void neverMoreThanTheWatchdog ()
  {
    for (int watchdog : {0, 1, 6, 90})
      for (double tr : {7.5, 15.0, 60.0})
        {
          int const maxTx = nbm::CallArm::maxCycles (watchdog, tr);
          int tx = 0, stops = 0;
          while (stops < 10000)
            {
              ++tx;
              ++stops;
              if (AfterBusyStop::Keep != afterBusyStop (true, true, false, tx, maxTx)) break;
            }
          QCOMPARE (tx, maxTx);
        }
  }

  void place ()
  {
    Where const at {"K1ABC", "FT8", "20m", 15.0};
    QVERIFY (samePlace (at, at));
    QVERIFY (!samePlace (at, {"K1ABD", "FT8", "20m", 15.0}));
    QVERIFY (!samePlace (at, {"K1ABC", "FT4", "20m", 7.5}));
    QVERIFY (!samePlace (at, {"K1ABC", "FT8", "40m", 15.0}));
    QVERIFY (!samePlace ({"K1ABC", "Q65", "6m", 30.0}, {"K1ABC", "Q65", "6m", 60.0}));
    QVERIFY (!samePlace ({"", "FT8", "20m", 15.0}, {"", "FT8", "20m", 15.0}));   // campo DX vuoto: niente attesa
  }

  void closing ()
  {
    for (auto const* e : {"RR73", "RRR", "73"}) QVERIFY2 (closesOtherQso (true, e), e);
    for (auto const* e : {"-10", "R-10", "FN42", "R", ""}) QVERIFY2 (!closesOtherQso (true, e), e);
    QVERIFY (!closesOtherQso (false, "RR73"));   // pulsante spento: la regola di sempre
  }

  // i collegamenti: solo lo stop per QRM tiene armato, tutti gli altri passano da requestTxStop senza la tenuta
  void onlyTheBusyStopKeeps ()
  {
    auto const slots_ = source ("widgets/mainwindow_slots.cpp");
    QVERIFY (body (slots_, "bool MainWindow::installAutoTxEnabled").contains ("!checked && !m_nbmWaitCallKeep && ui->DX_Call_Button->isChecked()"));
    QVERIFY (body (slots_, "void MainWindow::reset_transmit_controls_after_stop").contains ("!m_nbmWaitCallKeep && ui->DX_Call_Button->isChecked()"));
    auto const click = body (slots_, "void MainWindow::on_DX_Call_Button_clicked");
    QVERIFY (click.contains ("m_nbmWaitCallKept.reset ()") && click.contains ("m_nbmWaitCallTx = 0"));
    auto const arm = source ("widgets/mainwindow_nbmcallarm.cpp");
    auto const stop = body (arm, "void MainWindow::nbmWaitCallBusyStop ()");
    QVERIFY (stop.contains ("QScopedValueRollback<bool> keep {m_nbmWaitCallKeep"));
    QVERIFY (stop.contains ("requestTxStop (TxEvidence::TxStopReason::DxQsoOnTxFrequency)"));
    auto const main = source ("widgets/mainwindow.cpp");
    QCOMPARE (main.count ("nbmWaitCallBusyStop ()"), 1);
    QCOMPARE (main.count ("m_nbmWaitCallKeep"), 0);
    // il cambio di banda, modo o DX si guarda prima di chiamare
    auto const wait = body (main, "MainWindow::processWaitReplyCall(");
    int const check = wait.indexOf ("nbmWaitCallCheck ()");
    QVERIFY (check > 0 && check < wait.indexOf ("planWaitReplyCall"));
    QVERIFY (body (main, "void MainWindow::check_button_color()").contains ("nbmWaitCallCheck ()"));
    QVERIFY (body (arm, "void MainWindow::nbmCallArmQsoLogged").contains ("DX_Call_Button->click ()"));
    QVERIFY (body (arm, "void MainWindow::nbmCallArmDecorate ()").contains ("bool const waitCall"));   // stato armato in vista
  }
};

QTEST_GUILESS_MAIN (TestNbmWaitCallKeep)
#include "test_nbm_wait_call_keep.moc"
