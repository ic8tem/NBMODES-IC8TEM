// IC8TEM-Claude (9/12, voce 31): riconnessione automatica ogni 5 s del CAT e della scheda audio
#include <QtTest>
#include "widgets/NbmReconnect.hpp"

using nbm::Reconnect;

class TestNbmReconnect : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void idleNeverDue ()
  {
    Reconnect r;
    QVERIFY (!r.retrying ());
    QVERIFY (!r.due (0));
    QVERIFY (!r.due (1000000));
    QCOMPARE (r.attempt (10), 0);            // nessun tentativo se non c'e' un guasto
    QVERIFY (!r.restored (20));              // niente da dire nel registro
    QCOMPARE (r.secondsToNext (0), 0);
  }

  void firstAttemptAtOnceThenEveryFiveSeconds ()
  {
    Reconnect r;
    r.failed (1000);
    QVERIFY (r.retrying ());
    QVERIFY (r.due (1000));                  // il primo subito
    QCOMPARE (r.attempt (1000), 1);
    QVERIFY (!r.due (1500));
    QVERIFY (!r.due (5999));
    QCOMPARE (r.secondsToNext (1500), 5);    // arrotondato per eccesso: 4,5 s -> 5
    QCOMPARE (r.secondsToNext (5001), 1);
    QVERIFY (r.due (6000));                  // poi ogni 5 s
    QCOMPARE (r.attempt (6000), 2);
    QVERIFY (!r.due (10999));
    QVERIFY (r.due (11000));
    QCOMPARE (r.attempt (11250), 3);         // il controllo gira ogni 500 ms: si conta dall'ora del tentativo
    QVERIFY (!r.due (16000));
    QVERIFY (r.due (16250));
  }

  void firstDelay ()
  {
    Reconnect r;
    r.failed (0, 5000);                      // il primo tentativo immediato l'ha gia' fatto chi chiama
    QVERIFY (!r.due (4999));
    QVERIFY (r.due (5000));
  }

  void repeatedFailuresDoNotPostpone ()
  {
    Reconnect r;
    r.failed (0);
    QCOMPARE (r.attempt (0), 1);
    r.failed (300);                          // il tentativo fallisce: il guasto arriva di nuovo
    r.failed (2000);
    QCOMPARE (r.attempts (), 1);             // il conto non riparte
    QVERIFY (r.due (5000));                  // e il prossimo resta a 5 s dal tentativo
    QCOMPARE (r.downMs (7000), qint64 {7000});
  }

  void pausedDuringTransmission ()
  {
    Reconnect r;
    r.failed (0);
    QVERIFY (!r.due (0, true));              // in trasmissione mai
    QVERIFY (!r.due (60000, true));
    QVERIFY (r.due (60000, false));          // finita la trasmissione: subito
    QCOMPARE (r.attempt (60000), 1);
  }

  void restoredOnceAndReset ()
  {
    Reconnect r;
    r.failed (1000);
    r.attempt (1000);
    r.attempt (6000);
    QVERIFY (r.restored (8500));
    QCOMPARE (r.lastDownMs (), qint64 {7500});
    QVERIFY (!r.retrying ());
    QVERIFY (!r.due (20000));
    QVERIFY (!r.restored (9000));            // una volta sola
    QCOMPARE (r.downMs (9000), qint64 {0});
    r.failed (30000);                        // un guasto nuovo riparte da 1
    QCOMPARE (r.attempts (), 0);
    QCOMPARE (r.attempt (30000), 1);
    r.reset ();
    QVERIFY (!r.retrying ());
    QVERIFY (!r.restored (31000));           // rinuncia: niente «tornato» nel registro
  }

  void audioAfterAttempt ()
  {
    Reconnect r;
    QVERIFY (!r.dataAfterAttempt (100));     // nessun guasto
    r.failed (10000);
    QVERIFY (!r.dataAfterAttempt (9990));    // l'ultimo blocco prima del guasto non conta
    QVERIFY (!r.dataAfterAttempt (10500));   // e neanche uno prima del primo riavvio
    r.attempt (10000);
    QVERIFY (!r.dataAfterAttempt (10000));
    QVERIFY (r.dataAfterAttempt (10200));    // audio arrivato dopo il riavvio: tornato
  }

  // IC8TEM-Claude (12/12, log di IZ7NLJ): CAT senza risposta per 33 minuti, 369 tentativi ogni 5 s
  void slowAfterFirstMinute ()
  {
    Reconnect r;
    r.setSlowAfter (60000);
    r.failed (0);
    qint64 t = 0;
    int n = 0;
    while (t < 60000)
      {
        QVERIFY (r.due (t));
        n = r.attempt (t);
        t += Reconnect::kIntervalMs;
      }
    QCOMPARE (n, 12);                        // primo minuto: ogni 5 s
    QVERIFY (r.due (60000));
    QCOMPARE (r.attempt (60000), 13);        // da qui ogni 30 s
    QVERIFY (!r.due (65000));
    QVERIFY (!r.due (89999));
    QVERIFY (r.due (90000));
    QVERIFY (r.restored (91000));
    r.failed (100000);                       // un guasto nuovo riparte veloce
    QCOMPARE (r.attempt (100000), 1);
    QVERIFY (r.due (105000));
    // revisione delle unioni 1.10.0, punto 3: nel registro del CAT una riga al minuto anche a 30 s (shouldLog,
    // legata al numero, ne scriveva una ogni 6 minuti). Come nbmCatReconnectStart: primo tentativo dopo 5 s
    {
      Reconnect c;
      c.setSlowAfter (60000);
      c.failed (0, 5000);
      QList<qint64> logged;
      for (qint64 now = 0; now <= 600000; now += 1000)
        if (c.due (now))
          {
            int const k = c.attempt (now);
            if (c.logThis (k)) logged << now;
            QVERIFY (c.logThis (c.attempts ()) == c.logThis (k));   // la riga «non riuscito» decide uguale
          }
      QCOMPARE (logged.mid (0, 5), (QList<qint64> {5000, 10000, 15000, 20000, 25000}));
      QCOMPARE (logged.mid (5), (QList<qint64> {60000, 120000, 180000, 240000, 300000, 360000, 420000, 480000, 540000, 600000}));
      Reconnect f;                           // senza setSlowAfter: come shouldLog
      f.failed (0, 5000);
      for (qint64 now = 0; now <= 300000; now += 1000)
        if (f.due (now))
          {
            int const k = f.attempt (now);
            QCOMPARE (f.logThis (k), Reconnect::shouldLog (k));
          }
    }
    Reconnect a;                             // senza setSlowAfter (scheda audio): sempre 5 s
    a.failed (0);
    a.attempt (120000);
    QVERIFY (a.due (125000));
  }

  void logThrottle ()
  {
    QVERIFY (!Reconnect::shouldLog (0));
    for (int i = 1; i <= 5; ++i) QVERIFY (Reconnect::shouldLog (i));
    QVERIFY (!Reconnect::shouldLog (6));
    QVERIFY (!Reconnect::shouldLog (11));
    QVERIFY (Reconnect::shouldLog (12));     // poi una riga al minuto
    QVERIFY (!Reconnect::shouldLog (13));
    QVERIFY (Reconnect::shouldLog (24));
  }

  // voce 592: Test CAT riuscito durante i tentativi e poi Annulla: la radio di prova si chiude, va riaperta quella di prima
  void settingsCancelledAfterAGoodTestCat ()
  {
    Reconnect r;
    r.failed (0);
    bool const was = r.retrying ();
    QVERIFY (!Reconnect::reopenAfterCancel (false, was, r.retrying (), false));   // Test CAT fallito o non fatto: si riprova gia'
    r.restored (1000);                                                     // Test CAT verde
    QVERIFY (Reconnect::reopenAfterCancel (false, was, r.retrying (), false));
    QVERIFY (!Reconnect::reopenAfterCancel (false, was, r.retrying (), true));    // radio rimasta aperta
    QVERIFY (!Reconnect::reopenAfterCancel (false, false, false, false));  // chiusa gia' prima (radio spenta a mano)
    QVERIFY (Reconnect::reopenAfterCancel (true, false, false, false));    // caduta a Impostazioni aperte
    QVERIFY (!Reconnect::reopenAfterCancel (true, false, false, true));
  }
};

QTEST_GUILESS_MAIN (TestNbmReconnect)
#include "test_nbm_reconnect.moc"
