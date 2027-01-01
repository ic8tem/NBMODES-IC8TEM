// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 928): decoder WSPR guasto o mancante, NBMODES resta aperto (widgets/NbmWsprdFault.hpp)
#include <QtTest>
#include <QCoreApplication>
#include <QFile>
#include <QProcess>

#include <cstdio>
#include <cstring>

#include "widgets/NbmWsprdFault.hpp"

using nbm::wsprdfault::Outcome;
using nbm::wsprdfault::Series;
using nbm::wsprdfault::outcome;

namespace
{
  QString source (char const * name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR) + QLatin1Char ('/') + QLatin1String (name)};
    return f.open (QIODevice::ReadOnly) ? QString::fromUtf8 (f.readAll ()).remove (QLatin1Char ('\r')) : QString {};
  }

  QString body (QString const& text, char const * from)
  {
    int const at = text.indexOf (QLatin1String (from));
    return at < 0 ? QString {} : text.mid (at, text.indexOf (QLatin1String ("\n}\n"), at) - at);
  }

  // un processo collegato come p1 in MainWindow
  struct Run
  {
    QProcess p;
    int startErrors {0};
    int exits {0};
    int finishedBeforeExit {0};
    int code {0};
    bool crashed {false};
    bool finished {false};

    explicit Run (QString const& program, QStringList const& arguments = {})
    {
      QObject::connect (&p, &QProcess::readyReadStandardOutput, [this] {
          while (p.canReadLine ()) if (p.readLine ().contains ("<DecodeFinished>")) finished = true;
        });
      QObject::connect (&p, &QProcess::errorOccurred, [this] (QProcess::ProcessError e) {if (QProcess::FailedToStart == e) ++startErrors;});
      QObject::connect (&p, static_cast<void (QProcess::*) (int, QProcess::ExitStatus)> (&QProcess::finished),
                        [this] (int c, QProcess::ExitStatus s) {++exits; code = c; crashed = QProcess::NormalExit != s; finishedBeforeExit = finished;});
      p.start (program, arguments);
    }
    bool wait () {return QTest::qWaitFor ([this] {return startErrors + exits > 0;}, 20000);}
  };
}

class TestNbmWsprdFault : public QObject
{
  Q_OBJECT

private slots:
  void comeEFinita ()
  {
    QCOMPARE (outcome (true, 0, false), Outcome::Fine);
    QCOMPARE (outcome (true, 1, false), Outcome::FineButExit);
    QCOMPARE (outcome (true, 0, true), Outcome::FineButExit);
    QCOMPARE (outcome (false, 1, false), Outcome::Failed);
    QCOMPARE (outcome (false, 0, true), Outcome::Failed);
    QCOMPARE (outcome (false, 0, false), Outcome::Failed);   // uscito zitto: niente decodifica
  }

  void unAvvisoPerSerie ()
  {
    Series s;
    QVERIFY (!s.worked ());
    QVERIFY (s.failed ());
    for (int i = 0; i < 100; ++i) QVERIFY (!s.failed ());
    QCOMPARE (s.count (), 101);
    QVERIFY (s.worked ());
    QVERIFY (!s.worked ());
    QVERIFY (s.failed ());   // guasto di nuovo, dopo aver funzionato: si ridice
  }

  // quello su cui conta la finestra: un guasto arriva una volta sola, e lo stesso QProcess riparte al periodo dopo
  void iSegnaliDiQProcess ()
  {
    auto const self = QCoreApplication::applicationFilePath ();
    {
      Run r {QCoreApplication::applicationDirPath () + QStringLiteral ("/non-esiste-928")};
      QVERIFY (r.wait ());
      QTest::qWait (100);
      QCOMPARE (r.startErrors, 1);
      QCOMPARE (r.exits, 0);
      QCOMPARE (r.p.state (), QProcess::NotRunning);
      r.p.start (self, {QStringLiteral ("--decodifica"), QStringLiteral ("0")});
      QVERIFY (QTest::qWaitFor ([&r] {return r.exits > 0;}, 20000));
      QCOMPARE (outcome (r.finishedBeforeExit, r.code, r.crashed), Outcome::Fine);
    }
    {
      Run r {self, {QStringLiteral ("--decodifica"), QStringLiteral ("3")}};
      QVERIFY (r.wait ());
      QCOMPARE (r.exits, 1);
      QCOMPARE (outcome (r.finishedBeforeExit, r.code, r.crashed), Outcome::FineButExit);
    }
    {
      Run r {self, {QStringLiteral ("--guasto"), QStringLiteral ("1")}};
      QVERIFY (r.wait ());
      QCOMPARE (r.exits, 1);
      QCOMPARE (r.code, 1);
      QCOMPARE (outcome (r.finishedBeforeExit, r.code, r.crashed), Outcome::Failed);
    }
    {
      Run r {self, {QStringLiteral ("--fermo"), QStringLiteral ("0")}};   // non risponde: chiuso da NBMODES
      QVERIFY (r.p.waitForStarted (20000));
      r.p.kill ();
      QVERIFY (r.wait ());
      QTest::qWait (100);
      QCOMPARE (r.startErrors, 0);
      QCOMPARE (r.exits, 1);
      QCOMPARE (outcome (r.finishedBeforeExit, r.code, r.crashed), Outcome::Failed);
    }
  }

  void iCollegamenti ()
  {
    auto const window = source ("widgets/mainwindow.cpp");
    QVERIFY (window.contains ("nbmWsprdDone (true, 0, false)") && window.contains ("nbmWsprdDone (false, exitCode,"));
    auto const start = body (window, "void MainWindow::startP1()");
    QVERIFY (start.indexOf ("p1.state ()") > 0 && start.indexOf ("p1.state ()") < start.indexOf ("p1.start ("));
    QVERIFY (start.contains ("m_nbmWsprdFinished = false;"));
    QVERIFY (body (window, "void MainWindow::p1ReadFromStdout()").contains ("m_nbmWsprdFinished = true;"));

    auto const own = source ("widgets/mainwindow_v928.cpp");
    auto const done = body (own, "void MainWindow::nbmWsprdDone");
    for (auto never : {"close ())", "m_valid", ".exec (", "critical_message", "nbmDecoderLostStopTx", "nbmDecoderMissingPopup"})
      QVERIFY2 (!done.contains (never), never);
    QVERIFY (done.contains ("setModal (false)"));
    // libera a ogni guasto; TX e avviso solo al primo, e solo se il modo e' ancora WSPR
    int const freed = done.indexOf ("endDecode (DecodeOwner::Wsprd, DecodeEndState::Aborted)");
    int const first = done.indexOf ("if (!first || m_mode != \"WSPR\") return;");
    QVERIFY (freed > 0 && first > freed);
    QVERIFY (done.indexOf ("requestTxStop (") > first && done.indexOf ("nbmWsprdAlert (stopTx)") > first);
    // un wsprd muto si chiude in ogni modo, anche coi WAV
    QVERIFY (body (own, "void MainWindow::nbmWsprdTick").contains ("p1.kill ()"));
    QVERIFY (source ("widgets/mainwindow_nbmlayout.cpp").contains ("nbmWsprdTick (now);"));
    QVERIFY (done.contains ("nbmFaultTxHold ();"));
  }
};

int main (int argc, char * argv[])
{
  // il finto wsprd
  if (argc == 3 && !std::strncmp (argv[1], "--", 2))
    {
      if (!std::strcmp (argv[1], "--fermo")) QThread::sleep (30);
      if (!std::strcmp (argv[1], "--decodifica")) std::puts ("<DecodeFinished>");
      else std::fputs ("guasto di prova\n", stderr);
      return argv[2][0] - '0';
    }
  QCoreApplication app {argc, argv};
  TestNbmWsprdFault test;
  return QTest::qExec (&test, argc, argv);
}

#include "test_nbm_wsprd_fault.moc"
