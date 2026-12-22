// IC8TEM-Claude (22/12, voce 559, tester IU1DOF): i processi figli della finestra alla chiusura (NbmChildProcess.hpp).
// Caso vero (registro di IU1DOF, 18/12 14:56:31 e 20/12 09:26:26 UTC): chiusura con la fase tardiva in corso, «QProcess:
// Destroyed while process nbmodes-decoder.exe is still running» e crash; il 20/12 l'aggiornamento e' rimasto a meta'.
// Il processo figlio e' questo stesso eseguibile con --dormi: nessuna finestra (offscreen), nessun programma vero.
#include <QtTest>
#include <QApplication>
#include <QElapsedTimer>
#include <QPointer>
#include <QThread>
#include <QWidget>
#include <cstring>
#include "widgets/NbmChildProcess.hpp"

using nbm::childproc::Stop;
using nbm::childproc::stopSilently;

namespace
{
  int g_qprocessWarnings = 0;
  QtMessageHandler g_previous = nullptr;
  void countWarnings (QtMsgType type, QMessageLogContext const& c, QString const& m)
  {
    if (m.startsWith ("QProcess: Destroyed while process")) ++g_qprocessWarnings;
    if (g_previous) g_previous (type, c, m);
  }

  // vive fuori dalla finestra: cosi' la prova guarda senza toccare memoria liberata
  struct Seen {bool membersGone {false}; int finished {0}; int finishedAfterMembers {0};};

  struct Member   // come m_mode, m_nbmLateSeen...: un membro della finestra
  {
    Seen& s;
    ~Member () {s.membersGone = true;}
  };

  class Window : public QWidget
  {
  public:
    Window (Seen& s, bool cured) : seen_ (s), member_ {s}, cured_ {cured}
    {
      proc_ = new QProcess {this};
      // come in mainwindow_late.cpp
      connect (proc_.data (), QOverload<int, QProcess::ExitStatus>::of (&QProcess::finished), this,
               [&s] (int, QProcess::ExitStatus) {++s.finished; if (s.membersGone) ++s.finishedAfterMembers;});
    }
    ~Window () override {if (cured_) stopSilently (proc_.data ());}
    bool run (QString const& arg)
    {
      proc_->start (QCoreApplication::applicationFilePath (), {arg});
      return proc_->waitForStarted (10000);
    }
    QProcess * proc () const {return proc_.data ();}

  private:
    Seen& seen_;
    Member member_;
    bool cured_;
    QPointer<QProcess> proc_;
  };
}

class TestNbmChildProcess : public QObject
{
  Q_OBJECT

private slots:
  // il difetto: senza fermarlo prima, finished() arriva alla finestra con i membri gia' distrutti
  void withoutStopTheDeadWindowIsCalled ()
  {
    Seen s;
    {
      Window w {s, false};
      QVERIFY (w.run ("--dormi"));
      QTest::ignoreMessage (QtWarningMsg, QRegularExpression {"QProcess: Destroyed while process .* is still running"});
    }
    QCOMPARE (s.finishedAfterMembers, 1);
  }

  // la cura: nessun segnale, nessun avviso di Qt, chiusura subito
  void stoppedBeforeTheWindowGoes ()
  {
    Seen s;
    QElapsedTimer t;
    g_qprocessWarnings = 0;
    g_previous = qInstallMessageHandler (countWarnings);
    bool started = false;
    {
      Window w {s, true};
      started = w.run ("--dormi");
      t.start ();
    }
    qInstallMessageHandler (g_previous);
    QVERIFY (started);
    QCOMPARE (g_qprocessWarnings, 0);
    QVERIFY (s.membersGone);
    QCOMPARE (s.finished, 0);
    QVERIFY2 (t.elapsed () < 5000, qPrintable (QString::number (t.elapsed ())));
  }

  // closeEvent e poi il distruttore: la seconda volta non fa niente
  void twiceAndNull ()
  {
    Seen s;
    Window w {s, true};
    QVERIFY (stopSilently (nullptr) == Stop::NotRunning);
    QVERIFY (w.run ("--dormi"));
    QVERIFY (stopSilently (w.proc ()) == Stop::Stopped);
    QCOMPARE (w.proc ()->state (), QProcess::NotRunning);
    QVERIFY (stopSilently (w.proc ()) == Stop::NotRunning);
    QCOMPARE (s.finished, 0);
  }

  // finito da solo prima della chiusura: il segnale e' arrivato una volta, a finestra intera
  void alreadyFinished ()
  {
    Seen s;
    {
      Window w {s, true};
      QVERIFY (w.run ("--esci"));
      QTRY_COMPARE_WITH_TIMEOUT (s.finished, 1, 10000);
      QVERIFY (stopSilently (w.proc ()) == Stop::NotRunning);
    }
    QCOMPARE (s.finished, 1);
    QCOMPARE (s.finishedAfterMembers, 0);
  }

  // come p1 (wsprd in WSPR): il processo e' un membro e il segnale non ha un oggetto che lo riceve
  void memberProcess ()
  {
    Seen s;
    {
      QProcess p;
      Member m {s};   // distrutto prima di p
      connect (&p, QOverload<int, QProcess::ExitStatus>::of (&QProcess::finished),
               [&s] (int, QProcess::ExitStatus) {++s.finished; if (s.membersGone) ++s.finishedAfterMembers;});
      p.start (QCoreApplication::applicationFilePath (), {"--dormi"});
      QVERIFY (p.waitForStarted (10000));
      QVERIFY (stopSilently (&p) == Stop::Stopped);
    }
    QCOMPARE (s.finished, 0);
  }
};

int main (int argc, char * argv[])
{
  if (argc > 1 && !std::strcmp (argv[1], "--dormi")) {QThread::sleep (20); return 0;}
  if (argc > 1 && !std::strcmp (argv[1], "--esci")) return 0;
  qputenv ("QT_QPA_PLATFORM", "offscreen");
  QApplication app {argc, argv};
  TestNbmChildProcess t;
  return QTest::qExec (&t, argc, argv);
}

#include "test_nbm_child_process.moc"
