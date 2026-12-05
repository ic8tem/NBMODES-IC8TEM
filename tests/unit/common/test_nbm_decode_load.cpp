// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, D11): regolatore del carico di decodifica (solo logica, NbmDecodeLoad.hpp).
// Gradini FT8 multithread con la riduzione dei candidati Automatica o fissata dall'utente, e il
// regolatore su sequenze di tempi come quelle misurate sul PC lento simulato (1 core).
#include <QTest>

#include "NbmDecodeLoad.hpp"

class TestNbmDecodeLoad : public QObject
{
  Q_OBJECT

private slots:
  void automaticSteps ()
  {
    int const exp[][3] = {{100, 3, 3}, {60, 3, 3}, {40, 3, 3}, {25, 3, 3},
                          {25, 3, 2}, {25, 2, 2}, {25, 1, 2}, {25, 1, 1}};
    QCOMPARE (nbm::ft8_max_level (3, 3), 7);
    for (int n = 0; n <= 7; ++n)
      {
        auto const w = nbm::ft8_work_at (3, 3, n);
        QCOMPARE (w.candthin, exp[n][0]);
        QCOMPARE (w.cycles, exp[n][1]);
        QCOMPARE (w.sensitivity, exp[n][2]);
      }
  }

  void fixedThinningSkipsThinSteps ()
  {
    QCOMPARE (nbm::ft8_thin_steps (0), nbm::kThinSteps);     // Automatica
    QCOMPARE (nbm::ft8_thin_steps (100), 0);                 // Spenta
    QCOMPARE (nbm::ft8_thin_steps (25), 0);                  // fissa
    QCOMPARE (nbm::ft8_thin_steps (5), nbm::kThinSteps);     // valore non valido = Automatica
    QCOMPARE (nbm::ft8_max_level (3, 3, 0), 4);
    // il primo gradino toglie subito lavoro vero (sensibilita' 3 -> 2), i candidati restano al 100%
    auto const w1 = nbm::ft8_work_at (3, 3, 1, 0);
    QCOMPARE (w1.candthin, 100);
    QCOMPARE (w1.sensitivity, 2);
    QCOMPARE (w1.cycles, 3);
    auto const w4 = nbm::ft8_work_at (3, 3, 4, 0);
    QCOMPARE (w4.cycles, 1);
    QCOMPARE (w4.sensitivity, 1);
  }

  void farOverJumpsToThinFloor ()
  {
    // due decodifiche di fila oltre il 25% del tempo: al 25% dei candidati (livello 3), non 60% e 40% uno per periodo
    nbm::DecodeLoadGovernor g;
    QVERIFY (g.observe (5400, 4000, 7, nbm::kThinSteps));
    QCOMPARE (g.level (), 1);
    QVERIFY (g.observe (5400, 4000, 7, nbm::kThinSteps));
    QCOMPARE (g.level (), 3);
    // gia' oltre il pavimento: il salto non abbassa mai il livello, vale il +1 solito
    QVERIFY (g.observe (5400, 4000, 7, nbm::kThinSteps));
    QCOMPARE (g.level (), 4);
    // una sola decodifica lenta (antivirus, primo avvio) in mezzo a decodifiche nel tempo: un gradino solo
    nbm::DecodeLoadGovernor t;
    QVERIFY (t.observe (5400, 4000, 7, nbm::kThinSteps));
    QVERIFY (!t.observe (3500, 4000, 7, nbm::kThinSteps));
    QVERIFY (t.observe (5400, 4000, 7, nbm::kThinSteps));
    QCOMPARE (t.level (), 2);
    // poco oltre (fino al 25%): un gradino per volta
    nbm::DecodeLoadGovernor h;
    QVERIFY (h.observe (4900, 4000, 7, nbm::kThinSteps));
    QVERIFY (h.observe (4900, 4000, 7, nbm::kThinSteps));
    QCOMPARE (h.level (), 2);
    // senza pavimento (riduzione fissata, FT4): comportamento di prima
    nbm::DecodeLoadGovernor k;
    QVERIFY (k.observe (5400, 4000, 4, 0));
    QVERIFY (k.observe (5400, 4000, 4, 0));
    QCOMPARE (k.level (), 2);
    // molto oltre (+2) e pavimento: vince il piu' alto
    nbm::DecodeLoadGovernor m;
    QVERIFY (m.observe (7100, 4000, 7, nbm::kThinSteps));
    QCOMPARE (m.level (), 2);
    QVERIFY (m.observe (5400, 4000, 7, nbm::kThinSteps));
    QCOMPARE (m.level (), 3);
    // pavimento oltre il massimo: si resta nel massimo
    nbm::DecodeLoadGovernor n;
    n.observe (5400, 4000, 2, nbm::kThinSteps);
    n.observe (5400, 4000, 2, nbm::kThinSteps);
    QCOMPARE (n.level (), 2);
    // reset azzera anche il conteggio
    n.reset ();
    QVERIFY (n.observe (5400, 4000, 7, nbm::kThinSteps));
    QCOMPARE (n.level (), 1);
  }

  void slowPcClimbsAndHolds ()
  {
    // mediane misurate sul PC lento simulato (1 core, 30 WAV FT8 affollati del 1/12), livelli 0..7
    qint64 const ms[] = {5325, 4995, 4768, 4312, 2740, 1848, 965, 737};
    nbm::DecodeLoadGovernor g;
    for (int p = 0; p < 40; ++p) g.observe (ms[g.level ()], nbm::decode_budget_ms (15.), 7, nbm::kThinSteps);
    int const settled = g.level ();
    QVERIFY (ms[settled] <= 4000);
    QCOMPARE (settled, 4);   // 25% dei candidati e sensibilita 2: 68% del tempo, -0,8% di righe
    // il carico cala (meno segnali): torna verso le impostazioni dell'utente
    for (int p = 0; p < 200; ++p) g.observe (1000, nbm::decode_budget_ms (15.), 7);
    QCOMPARE (g.level (), 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmDecodeLoad)
#include "test_nbm_decode_load.moc"
