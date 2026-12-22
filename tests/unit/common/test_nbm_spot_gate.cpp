// IC8TEM-Claude (22/12, voce 579, registro di IK0NHT): spot solo con una frequenza vera
#include <QtTest>
#include "widgets/NbmSpotGate.hpp"

using namespace nbm::spotgate;

class TestNbmSpotGate : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void rigFrequency_data ()
  {
    QTest::addColumn<bool> ("active");
    QTest::addColumn<bool> ("manual");
    QTest::addColumn<bool> ("answered");
    QTest::addColumn<bool> ("stuck");
    QTest::addColumn<bool> ("known");
    QTest::newRow ("IK0NHT: tentativo in corso, mai risposto") << true << false << false << false << false;
    QTest::newRow ("radio che ha risposto") << true << false << true << false << true;
    QTest::newRow ("radio chiusa") << false << false << false << false << false;
    QTest::newRow ("radio chiusa dopo una risposta") << false << false << true << false << false;
    QTest::newRow ("thread della radio fermo") << true << false << true << true << false;
    QTest::newRow ("None, banda a mano") << true << true << false << false << true;
    QTest::newRow ("None non ancora aperta") << false << true << false << false << false;
  }
  void rigFrequency ()
  {
    QFETCH (bool, active);
    QFETCH (bool, manual);
    QFETCH (bool, answered);
    QFETCH (bool, stuck);
    QTEST (rigFrequencyKnown (active, manual, answered, stuck), "known");
  }

  // la radio risponde a meta' periodo su 40 m e NBMODES la riporta sui 3,573 ricordati: quel periodo non si segnala
  void answerHalfwayWithTheRememberedDial ()
  {
    PeriodWatch w;
    qint64 const T {15000};
    for (qint64 t = 0; t < 10000; t += 1000) QVERIFY (!w.tick (false, false, t, T, 3573000, 3573000));
    QVERIFY (!w.capture (10000, T));
    QVERIFY (w.tick (true, false, 10000, T, 3573000, 3573000));    // risponde adesso
    QVERIFY (!w.tick (true, false, 11000, T, 3573000, 3573000));   // una volta sola
    QVERIFY (!w.periodKnown ());
    QVERIFY (!w.capture (14000, T));
    QVERIFY (w.capture (17500, T));
    w.tick (true, false, 24000, T, 3573000, 3573000);
    QVERIFY (!w.periodKnown ());
    w.tick (true, false, 25000, T, 3573000, 3573000);              // un periodo intero: ora vale
    QVERIFY (w.periodKnown ());
  }

  void anotherDialWaitsForItsOwnCapture ()
  {
    PeriodWatch w;
    w.tick (true, false, 0, 15000, 3573000, 7074000);
    w.tick (true, false, 60000, 15000, 3573000, 7074000);
    QVERIFY (!w.periodKnown ());                                   // il periodo porta ancora la frequenza ricordata
    w.setPeriodKnown (w.capture (60000, 15000));                   // 7,074 presa a radio che risponde
    QVERIFY (w.periodKnown ());
    // cambio di banda normale: il periodo di prima resta vero anche se la dial e' gia' un'altra
    w.tick (true, false, 61000, 15000, 7074000, 14074000);
    QVERIFY (w.periodKnown ());
  }

  void aLostRadioStartsAgain ()
  {
    PeriodWatch w;
    w.tick (true, false, 0, 15000, 7074000, 7074000);
    w.tick (true, false, 15000, 15000, 7074000, 7074000);
    QVERIFY (w.periodKnown ());
    w.closed ();
    QVERIFY (!w.periodKnown ());
    QVERIFY (!w.capture (99000, 15000));
    QVERIFY (w.tick (true, false, 100000, 15000, 7074000, 7074000));
    QVERIFY (!w.periodKnown ());
  }

  // driver fermo e poi ripartito, senza chiusura della radio: intanto la manopola puo' essere stata girata
  void aStuckDriverStartsAgainToo ()
  {
    PeriodWatch w;
    w.tick (true, false, 0, 15000, 7074000, 7074000);
    w.tick (true, false, 15000, 15000, 7074000, 7074000);
    QVERIFY (w.periodKnown ());
    w.tick (false, false, 16000, 15000, 7074000, 7074000);
    QVERIFY (!w.periodKnown ());
    QVERIFY (w.tick (true, false, 80000, 15000, 7074000, 14074000));
    w.tick (true, false, 99000, 15000, 7074000, 14074000);
    QVERIFY (!w.periodKnown ());
  }

  void withoutCatTheOperatorDecides ()
  {
    PeriodWatch w;
    w.tick (true, true, 0, 15000, 7074000, 7074000);
    QVERIFY (w.periodKnown ());
    QVERIFY (w.capture (0, 15000));
  }
};

QTEST_APPLESS_MAIN (TestNbmSpotGate)
#include "test_nbm_spot_gate.moc"
