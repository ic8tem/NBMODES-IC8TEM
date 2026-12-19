// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): ripresa dopo standby o ibernazione
#include <QtTest>
#include "widgets/NbmResume.hpp"
#include "widgets/NbmPowerEvents.hpp"

using nbm::resume::Detector;
using nbm::resume::kGapMs;
using nbm::resume::kQuietMs;
using nbm::resume::kClockJumpMs;

class TestNbmResume : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void normalTicksAreQuiet ()
  {
    Detector d;
    QVERIFY (!d.tick (0, 1000000));   // primo giro: solo la partenza
    for (qint64 t = 1000; t < 600000; t += 1000) QVERIFY (!d.tick (t, 1000000 + t));
  }

  void monotonicGapIsAResume ()
  {
    // il tempo dall'avvio del PC (GetTickCount64, CLOCK_BOOTTIME) va avanti anche in standby
    Detector d;
    d.tick (0, 0);
    d.tick (1000, 1000);
    QVERIFY (d.tick (1000 + kGapMs + 1, 1000 + kGapMs + 1));
    QVERIFY (!d.tick (2000 + kGapMs + 1, 2000 + kGapMs + 1));
  }

  // IC8TEM-Claude (18/12, voce 495, generale: «un salto dell'ora dovuto alla correzione non deve sembrare uno
  // standby»): la voce 476 sposta l'ora di Windows (NTP o DT medio). Prima su Linux un salto avanti di un'ora era uno
  // standby; ora decide solo il tempo dall'avvio del PC e il salto si legge in clockJumpMs per il registro
  void clockSetForwardIsNotAResume ()
  {
    Detector d;
    d.tick (0, 0);
    QVERIFY (!d.tick (1000, 3601000));          // ora di Windows avanti di un'ora in un giro di 1 s
    QCOMPARE (d.clockJumpMs (), qint64 {3600000});
    QVERIFY (!d.tick (2000, 3602000));          // il giro dopo e' normale
    QCOMPARE (d.clockJumpMs (), qint64 {0});
  }

  void clockSetBackwardsIsNot ()
  {
    Detector d;
    d.tick (0, 3600000);
    QVERIFY (!d.tick (1000, 0));   // orologio del PC corretto all'indietro
    QCOMPARE (d.clockJumpMs (), qint64 {-3601000});
  }

  void smallCorrectionIsNotLogged ()
  {
    // la 476 di solito sposta l'ora di poco (DT medio): sotto kClockJumpMs niente riga nel registro
    Detector d;
    d.tick (0, 0);
    QVERIFY (!d.tick (1000, 1000 + kClockJumpMs));
    QCOMPARE (d.clockJumpMs (), qint64 {0});
    QVERIFY (!d.tick (2000, 2000 + kClockJumpMs + kClockJumpMs + 1));
    QCOMPARE (d.clockJumpMs (), kClockJumpMs + 1);
  }

  void standbyAndClockJumpTogetherIsAResume ()
  {
    // standby vero mentre l'ora e' stata corretta: conta lo standby, e il salto non si scrive a parte
    Detector d;
    d.tick (0, 0);
    QVERIFY (d.tick (1000 + kGapMs + 1, 7200000));
    QCOMPARE (d.clockJumpMs (), qint64 {0});
  }

  void shortFreezeIsNot ()
  {
    Detector d;
    d.tick (0, 0);
    QVERIFY (!d.tick (kGapMs, kGapMs));   // un minuto esatto: non ancora
  }

  void windowsMessageAndGapCountOnce ()
  {
    Detector d;
    d.tick (0, 0);
    QVERIFY (d.event (500000));              // avviso di Windows al risveglio
    QVERIFY (!d.event (500100));             // lo stesso avviso a un'altra finestra
    QVERIFY (!d.tick (500200, 500200));      // e il buco del timer dello stesso risveglio
    QVERIFY (d.event (500000 + kQuietMs));   // un altro standby, piu' tardi: si'
  }

  void onlyUptimeGapCounts ()
  {
    // l'ora di Windows ferma (o tornata indietro) mentre il tempo dall'avvio salta di oltre un minuto: standby
    Detector d;
    d.tick (0, 3600000);
    QVERIFY (!d.tick (1000, 3600000));
    QVERIFY (d.tick (1000 + kGapMs + 1, 3600000));
  }

  void secondStandbySoonAfterCounts ()
  {
    // revisione: coperchio richiuso subito dopo il risveglio: il secondo risveglio conta anche entro kQuietMs
    Detector d;
    d.tick (0, 0);
    QVERIFY (d.event (100000));
    d.suspending ();
    QVERIFY (d.event (130000));
    QVERIFY (!d.event (130500));   // lo stesso avviso a un'altra finestra
  }

  void uptimeMovesForward ()
  {
    // nbm::power::uptimeMs: mai 0 (0 = «mai» nei controlli) e sempre in avanti
    qint64 const a = nbm::power::uptimeMs ();
    QTest::qSleep (60);
    qint64 const b = nbm::power::uptimeMs ();
    QVERIFY (a > 0);
    QVERIFY (b - a >= 30);
    QVERIFY (b - a < 10000);
  }

  void gapThenMessageCountOnce ()
  {
    Detector d;
    d.tick (0, 0);
    QVERIFY (d.tick (400000, 400000));
    QVERIFY (!d.event (401000));
  }
};

QTEST_GUILESS_MAIN (TestNbmResume)
#include "test_nbm_resume.moc"
