// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): ripresa dopo standby o ibernazione
#include <QtTest>
#include "widgets/NbmResume.hpp"

using nbm::resume::Detector;
using nbm::resume::kGapMs;
using nbm::resume::kQuietMs;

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
    // Windows: l'orologio monotono va avanti anche in standby
    Detector d;
    d.tick (0, 0);
    d.tick (1000, 1000);
    QVERIFY (d.tick (1000 + kGapMs + 1, 1000 + kGapMs + 1));
    QVERIFY (!d.tick (2000 + kGapMs + 1, 2000 + kGapMs + 1));
  }

  void wallClockGapIsAResume ()
  {
    // Linux: l'orologio monotono si ferma in standby, quello del PC no
    Detector d;
    d.tick (0, 0);
    QVERIFY (d.tick (1000, 3600000));
  }

  void clockSetBackwardsIsNot ()
  {
    Detector d;
    d.tick (0, 3600000);
    QVERIFY (!d.tick (1000, 0));   // orologio del PC corretto all'indietro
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

  void windowsIgnoresWallClockJumps ()
  {
    // revisione: su Windows conta l'avviso del sistema; l'orologio del PC sincronizzato in avanti non e' uno standby
    Detector d;
    d.tick (0, 0, false);
    QVERIFY (!d.tick (1000, 3600000, false));
    QVERIFY (d.tick (1000 + kGapMs + 1, 3600000, false));   // il monotono fermo da oltre un minuto si'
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
