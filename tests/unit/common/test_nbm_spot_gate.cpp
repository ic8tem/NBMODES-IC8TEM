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

  // --- voce 596: la frequenza a video e' quella della radio? ------------------------------------------------------
  void dialOnTheScreen_data ()
  {
    QTest::addColumn<bool> ("known");
    QTest::addColumn<bool> ("manual");
    QTest::addColumn<bool> ("listenOnly");
    QTest::addColumn<bool> ("linkDown");
    QTest::addColumn<bool> ("pending");
    QTest::addColumn<bool> ("ok");
    QTest::newRow ("radio che risponde") << true << false << false << false << false << true;
    QTest::newRow ("radio che non ha risposto") << false << false << false << false << false << false;
    QTest::newRow ("banda scelta e non ancora mandata") << true << false << false << false << true << false;
    QTest::newRow ("None, banda a mano") << true << true << false << false << true << true;
    QTest::newRow ("copia in solo ascolto: risponde la radio finta") << true << false << true << false << false << false;
    QTest::newRow ("TCI caduto") << true << false << false << true << false << false;
  }
  void dialOnTheScreen ()
  {
    QFETCH (bool, known);
    QFETCH (bool, manual);
    QFETCH (bool, listenOnly);
    QFETCH (bool, linkDown);
    QFETCH (bool, pending);
    QTEST (dialTrue (known, manual, listenOnly, linkDown, pending), "ok");
  }

  // il TCI cade e torna: l'operatore ha cambiato banda sull'SDR nel frattempo, il periodo in corso non si segnala
  void tciLinkLostAndBack ()
  {
    PeriodWatch w;
    qint64 const T {15000};
    auto const second = [&] (bool down, qint64 t) {
        return w.tick (dialTrue (true, false, false, down, false), false, t, T, 14074000, 14074000);
      };
    for (qint64 t = 0; t <= 20000; t += 1000) second (false, t);
    QVERIFY (w.periodKnown ());
    second (true, 21000);
    QVERIFY (!w.periodKnown ());
    QVERIFY (!w.capture (40000, T));
    QVERIFY (second (false, 41000));
    QVERIFY (!w.capture (45000, T));
    second (false, 57000);
    QVERIFY (w.periodKnown ());
  }

  // I/Q diretto dell'IC-7610 di IK0NHT: il centro e' il Main, che si sa solo dal CAT. Le altre sorgenti restano come prima
  void wideListeningWithTheIc7610 ()
  {
    PeriodWatch w;
    auto const wide = [&w] (bool ic7610, bool dial, qint64 t) {return wideDialTrue (ic7610, dial, w.capture (t, 60000));};
    w.tick (false, false, 0, 15000, 14074000, 14074000);           // CAT su una porta sbagliata: 14,074 e' solo ricordata
    QVERIFY (!wide (true, false, 1000));
    QVERIFY (wide (false, false, 1000));                           // RSPlay, Airspy...: la frequenza e' dell'SDR
    w.tick (true, false, 10000, 15000, 14074000, 14074000);        // la radio risponde a meta' di un periodo
    QVERIFY (!wide (true, true, 17000));                           // la riga e' di un periodo cominciato prima
    QVERIFY (!wide (true, true, 39000));
    QVERIFY (wide (true, true, 40000));
    QVERIFY (!wide (true, false, 90000));                          // CAT perso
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

  // voce 872: con le orecchie di un KiwiSDR niente spot, e nemmeno per il periodo finito subito prima di lasciarlo
  void aKiwiSdrNeverSpots ()
  {
    using nbm::spotgate::heardElsewhere;
    for (auto const * kiwi : {"kiwisdr", "kiwisdr-audio"}) QVERIFY (heardElsewhere (kiwi, true, -1, 15000));
    QVERIFY (!heardElsewhere ("kiwisdr", false, -1, 15000));        // scelto, ma riceve la radio
    for (auto const * mine : {"", "rtlsdr", "extio", "ic7610", "tci"}) QVERIFY (!heardElsewhere (mine, true, -1, 15000));
    QVERIFY (heardElsewhere ("kiwisdr", false, 5000, 15000));
    QVERIFY (heardElsewhere ("rtlsdr", true, 5000, 15000));
    QVERIFY (!heardElsewhere ("rtlsdr", true, 30000, 15000));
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
