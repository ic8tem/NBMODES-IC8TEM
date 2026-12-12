// IC8TEM-Claude (12/12, log di IZ7NLJ): coda dei clic del display MS (ultimi 3, pausa attorno al cambio di periodo)
// e riepilogo delle righe ripetute del registro verboso (nbm::LogTally)
#include <QtTest>
#include "widgets/NbmMsPickQueue.hpp"
#include "widgets/NbmLogTally.hpp"

using namespace nbm;

class TestNbmMsPickQueue : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void onlyLastThreeClicks ()
  {
    // 12 clic di fila come IZ7NLJ alle 09:28:29: al suo turno ogni clic guarda quanti ne sono arrivati dopo
    int const latest = 12;
    int kept = 0;
    for (int seq = 1; seq <= latest; ++seq)
      if (!mspick::stale (seq, latest)) ++kept;
    QCOMPARE (kept, 3);
    QVERIFY (!mspick::stale (12, 12));
    QVERIFY (!mspick::stale (10, 12));
    QVERIFY (mspick::stale (9, 12));
    QVERIFY (!mspick::stale (1, 1));       // un clic solo si decodifica sempre
  }

  void pauseAroundPeriodChange ()
  {
    int const p = 30000;                   // MSK144, T/R 30 s
    qint64 const base = qint64 (1000) * p; // un multiplo del periodo: inizio di un periodo
    QCOMPARE (mspick::boundaryWaitMs (base + 15000, p), 0);       // a meta' periodo: subito
    QCOMPARE (mspick::boundaryWaitMs (base + 1000, p), 0);        // 1 s dopo l'inizio: subito
    QCOMPARE (mspick::boundaryWaitMs (base + 29000, p), 0);       // 1 s prima della fine: subito
    QCOMPARE (mspick::boundaryWaitMs (base + 200, p), 800);       // appena cominciato: fino a 1 s
    QCOMPARE (mspick::boundaryWaitMs (base + 29500, p), 1500);    // a 0,5 s dalla fine: fino a 1 s dopo il cambio
    QCOMPARE (mspick::boundaryWaitMs (base + 29999, p), 1001);
    // clic destro di ~4,5 s (durata misurata + margine): deve finire 1 s prima del cambio
    QCOMPARE (mspick::boundaryWaitMs (base + 24000, p, 4500), 0);
    QCOMPARE (mspick::boundaryWaitMs (base + 25000, p, 4500), 6000);   // partirebbe e finirebbe sull'avvio della TX
    QCOMPARE (mspick::boundaryWaitMs (base + 500, p, 4500), 500);
    QCOMPARE (mspick::boundaryWaitMs (base + 100, p, 28000), 0);       // non c'e' posto: subito
    QCOMPARE (mspick::boundaryWaitMs (base + 7000, 15000, 4500), 0);
    QCOMPARE (mspick::boundaryWaitMs (base + 10000, 15000, 4500), 6000);
    QCOMPARE (mspick::boundaryWaitMs (base + 14700, 15000), 1300); // T/R 15 s
    QCOMPARE (mspick::boundaryWaitMs (base + 100, 2500), 0);       // periodo troppo corto: mai
    QCOMPARE (mspick::boundaryWaitMs (base + 100, 0), 0);
    QCOMPARE (mspick::boundaryWaitMs (-100, p), 1100);             // ora negativa: resto positivo
  }

  // revisione delle unioni 1.10.0, punto 4: la pausa si interrompe alla chiusura del programma
  void pauseStopsOnQuit ()
  {
    int slept = 0, calls = 0;
    bool quit = false;
    auto q = [&] {return quit;};
    auto s = [&] (int ms) {slept += ms; ++calls; if (slept >= 300) quit = true;};
    QVERIFY (mspick::pauseUnlessQuit (0, q, s));                     // niente pausa: si decodifica
    QCOMPARE (calls, 0);
    QVERIFY (!mspick::pauseUnlessQuit (6000, q, s));                 // chiusura dopo 0,3 s: interrotta
    QCOMPARE (slept, 300);
    QVERIFY (!mspick::pauseUnlessQuit (0, q, s));                    // gia' in chiusura: nemmeno senza pausa
    quit = false;
    slept = 0;
    auto never = [] {return false;};
    QVERIFY (mspick::pauseUnlessQuit (250, never, [&] (int ms) {slept += ms;}));
    QCOMPARE (slept, 250);                                           // 100 + 100 + 50
  }

  void tallyFirstLinesThenSummary ()
  {
    LogTally t {5, 300000};
    qint64 now = 0;
    for (int i = 0; i < 5; ++i)
      QCOMPARE (t.note (now += 1000), LogTally::Say::Full);
    QCOMPARE (t.note (now += 1000), LogTally::Say::Quiet);        // la sesta: solo contata
    for (int i = 0; i < 100; ++i) QCOMPARE (t.note (now += 1000), LogTally::Say::Quiet);
    QCOMPARE (t.pending (), 101);
    QCOMPARE (t.sinceMs (), qint64 {6000});                       // il riepilogo conta dalla sesta
    QCOMPARE (t.note (5000 + 300000), LogTally::Say::Summary);    // 5 minuti dopo l'ultima riga scritta
    QCOMPARE (t.take (), 102);
    QCOMPARE (t.pending (), 0);
    QCOMPARE (t.note (5000 + 301000), LogTally::Say::Quiet);
    QCOMPARE (t.sinceMs (), qint64 {306000});
    QCOMPARE (t.note (5000 + 600000), LogTally::Say::Summary);
    QCOMPARE (t.take (), 2);
  }

  void tallyRestartsAfterLongPause ()
  {
    LogTally t {2, 60000};
    QCOMPARE (t.note (0), LogTally::Say::Full);
    QCOMPARE (t.note (10), LogTally::Say::Full);
    QCOMPARE (t.note (20), LogTally::Say::Quiet);
    QCOMPARE (t.note (60010), LogTally::Say::Summary);
    QCOMPARE (t.take (), 2);
    QCOMPARE (t.note (200000), LogTally::Say::Full);   // pausa lunga e niente in sospeso: di nuovo righe intere
    QCOMPARE (t.note (200010), LogTally::Say::Full);
    QCOMPARE (t.note (200020), LogTally::Say::Quiet);
    QCOMPARE (t.note (400000), LogTally::Say::Summary); // pausa lunga ma una riga in sospeso: prima il riepilogo
    QCOMPARE (t.take (), 2);
  }
};

QTEST_GUILESS_MAIN (TestNbmMsPickQueue)
#include "test_nbm_ms_pick_queue.moc"
