// IC8TEM-Claude (17/12, voce 481, IC8TEM: «abbiamo troppa ram consumata»): guardia della memoria con la cascata su GPU
// (widgets/NbmGpuLeakGuard.hpp). Campioni ogni 10 s come il cane da guardia della RAM di MainWindow.
#include <QtTest>
#include <algorithm>
#include <cmath>
#include <functional>

#include "widgets/NbmGpuLeakGuard.hpp"

namespace
{
  // la guardia accesa a t = 0; campioni ogni 10 s fino a 'endS'; -1 se non scatta mai, altrimenti il secondo dello scatto
  int run (std::function<double (int)> commitAt, int endS, double * grown = nullptr)
  {
    nbm::GpuLeakGuard g;
    g.start (0);
    for (int s = 10; s <= endS; s += 10)
      if (g.sample (qint64 (s) * 1000, commitAt (s)))
        {
          if (grown) *grown = g.grownMB ();
          return s;
        }
    return -1;
  }
}

class TestNbmGpuLeakGuard : public QObject
{
  Q_OBJECT
private slots:
  // IC8TEM (18/12): in «Auto» la scheda resta sul processore per 7 giorni, non 30
  void leakMemoSevenDays ()
  {
    QString const card {"Intel(R) UHD Graphics"};
    QDate const d {2026, 12, 18};
    QString const memo = card + "|2026-12-18";
    QVERIFY (nbm::gpuLeakMemoActive (memo, card, d));
    QVERIFY (nbm::gpuLeakMemoActive (memo, card, d.addDays (6)));
    QVERIFY (!nbm::gpuLeakMemoActive (memo, card, d.addDays (7)));
    QVERIFY (!nbm::gpuLeakMemoActive (memo, card, d.addDays (30)));
    QVERIFY (!nbm::gpuLeakMemoActive (memo, card, d.addDays (-1)));   // data nel futuro (orologio spostato)
    QVERIFY (!nbm::gpuLeakMemoActive (memo, "NVIDIA GeForce GTX 1050", d));
    QVERIFY (!nbm::gpuLeakMemoActive (card + "|rotta", card, d));
    QVERIFY (!nbm::gpuLeakMemoActive ({}, card, d));
    QVERIFY (nbm::gpuLeakMemoActive ("A|B|2026-12-18", "A|B", d));   // nome con «|»: vale l'ultimo
  }
  // la perdita del registro di IK0LYL: circa 35 MB a periodo di 15 s, senza fermarsi
  void ik0lylLeak ()
  {
    double grown = 0;
    int const s = run ([] (int t) {return 800. + 35. / 15. * t;}, 3600, &grown);
    QVERIFY2 (s > 0, "la perdita di IK0LYL non e' stata vista");
    QVERIFY2 (s >= 180 && s <= 300, qPrintable (QString {"scattata a %1 s"}.arg (s)));
    QVERIFY2 (grown < 500., qPrintable (QString {"crescita allo scatto %1 MB"}.arg (grown)));
  }
  // una perdita di 30 MB al minuto (1,8 GB l'ora) si ferma, solo piu' tardi
  void slowerLeak ()
  {
    int const s = run ([] (int t) {return 600. + 0.5 * t;}, 4 * 3600);
    QVERIFY (s > 0);
    QVERIFY (s < 1200);
  }
  // crescita lenta e giusta per 24 ore (storico, heap, aggiornamenti): 17 MB l'ora, cioe' +400 MB in tutto: mai
  void slowGrowthAllDay ()
  {
    QCOMPARE (run ([] (int t) {return 400. + 17. * t / 3600. + 10. * std::sin (t * 0.37);}, 24 * 3600), -1);
  }
  // memoria piatta con rumore di +-20 MB per 6 ore: mai
  void flatWithNoise ()
  {
    QCOMPARE (run ([] (int t) {return 400. + 20. * std::sin (t * 0.37);}, 6 * 3600), -1);
  }
  // picchi giusti: aggiornamento completo di CALL3 o sua verifica, anche +450 MB per 50 s, ogni ora
  void shortPeaks ()
  {
    QCOMPARE (run ([] (int t) {return 400. + (t % 3600 >= 1800 && t % 3600 < 1850 ? 450. : 0.);}, 6 * 3600), -1);
  }
  // crescite giuste che restano: CALL3 riscritto (+80 MB), carichi tardivi (+120 MB) a 15 minuti l'uno dall'altro: mai
  void permanentSteps ()
  {
    QCOMPARE (run ([] (int t) {return 400. + (t > 600 ? 80. : 0.) + (t > 1500 ? 120. : 0.) + (t > 2400 ? 80. : 0.);},
                   6 * 3600), -1);
  }
  // nel primo minuto il driver prepara le sue strutture: quella crescita non conta
  void settleIgnored ()
  {
    QCOMPARE (run ([] (int t) {return t <= 50 ? 300. + 12. * t : 900.;}, 3600), -1);
  }
  // memoria non nota (Linux, chiamata fallita): mai
  void unknownCommit ()
  {
    QCOMPARE (run ([] (int) {return -1.;}, 3600), -1);
  }
  // PC con poca RAM libera: il cane da guardia spegne la GPU prima dello scatto (pause); se la memoria scende di
  // 300 MB o piu' nei 40 s dopo, la memoria la teneva la cascata su GPU
  void releaseProof ()
  {
    nbm::GpuLeakGuard g;
    g.start (0);
    for (int s = 10; s <= 120; s += 10) QVERIFY (!g.sample (s * 1000, 800. + 2.3 * s));
    g.pause (125000, 1100.);
    QVERIFY (!g.running ());
    QVERIFY (g.watching ());
    QVERIFY (!g.sample (130000, 1050.));
    QVERIFY (g.sample (140000, 760.));
    QVERIFY (g.byRelease ());
    QCOMPARE (g.grownMB (), 340.);
    QVERIFY (!g.watching ());
  }
  // MainWindow legge la memoria prima di distruggere la vista, ma se il valore arriva gia' basso (o non noto) vale
  // l'ultimo campione: la prova al rilascio scatta lo stesso
  void releaseProofAfterRelease ()
  {
    nbm::GpuLeakGuard g;
    g.start (0);
    for (int s = 10; s <= 120; s += 10) QVERIFY (!g.sample (s * 1000, 800. + 2.3 * s));
    g.pause (125000, 760.);
    QVERIFY (g.watching ());
    QVERIFY (g.sample (130000, 760.));
    QVERIFY (g.byRelease ());
    QCOMPARE (g.grownMB (), 800. + 2.3 * 120 - 760.);
    g.start (0);
    for (int s = 10; s <= 120; s += 10) QVERIFY (!g.sample (s * 1000, 800. + 2.3 * s));
    g.pause (125000, -1.);
    QVERIFY (g.sample (130000, 700.));
  }
  // spegnimento per poca RAM senza perdita: cala solo il driver OpenGL (30-75 MB) e dopo 40 s non si guarda piu'
  void releaseWithoutLeak ()
  {
    nbm::GpuLeakGuard g;
    g.start (0);
    for (int s = 10; s <= 300; s += 10) QVERIFY (!g.sample (s * 1000, 450.));
    g.pause (305000, 450.);
    QVERIFY (!g.sample (310000, 390.));
    QVERIFY (!g.sample (350000, 380.));
    QVERIFY (!g.watching ());
    QVERIFY (!g.sample (360000, 10.));
  }
  // dopo lo scatto la guardia si ferma; con la CPU (stop) non guarda; a ogni accensione riparte da capo
  void stopAndRestart ()
  {
    nbm::GpuLeakGuard g;
    QVERIFY (!g.running ());
    QVERIFY (!g.sample (100000, 5000.));
    g.pause (100000, 5000.);   // spenta: la pausa non fa niente
    QVERIFY (!g.watching ());
    g.start (0);
    QVERIFY (g.running ());
    bool fired = false;
    int s = 10;
    for (; s <= 3600 && !fired; s += 10) fired = g.sample (s * 1000, 800. + 3. * s);
    QVERIFY (fired);
    QVERIFY (!g.byRelease ());
    QVERIFY (!g.running ());
    QVERIFY (!g.sample (s * 1000 + 10000, 99999.));
    g.start (s * 1000);
    QVERIFY (!g.sample (s * 1000 + 70000, 400.));
    g.stop ();
    QVERIFY (!g.sample (s * 1000 + 400000, 99999.));
  }
};

QTEST_GUILESS_MAIN (TestNbmGpuLeakGuard)
#include "test_nbm_gpu_leak_guard.moc"
