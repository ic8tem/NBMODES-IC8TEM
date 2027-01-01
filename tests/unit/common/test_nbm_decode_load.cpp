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

  // IC8TEM-Claude (18/12, voce 490): spare = gradini gia' presi dalla banda (prima la banda, poi cicli e sensibilita')
  void spareTakesOneStep ()
  {
    nbm::DecodeLoadGovernor g;
    QVERIFY (!g.observe (4500, 4000, 7, nbm::kThinSteps, 1));   // in ritardo: il gradino lo ha preso la banda
    QCOMPARE (g.level (), 0);
    QVERIFY (g.observe (4500, 4000, 7, nbm::kThinSteps));
    QCOMPARE (g.level (), 1);
    nbm::DecodeLoadGovernor f;
    QVERIFY (!f.observe (7100, 4000, 7, nbm::kThinSteps, 1));    // molto oltre: «Prima i 3000 Hz», niente
    QCOMPARE (f.level (), 0);
    QVERIFY (f.observe (5400, 4000, 7, nbm::kThinSteps));        // la prima a 3000 Hz: non conta quella a 4000
    QCOMPARE (f.level (), 1);
    QVERIFY (f.observe (5400, 4000, 7, nbm::kThinSteps));        // seconda oltre il 125%: salto ai candidati come prima
    QCOMPARE (f.level (), nbm::kThinSteps);
    nbm::DecodeLoadGovernor b;                                   // conto delle buone azzerato anche dalla banda
    b.observe (4500, 4000, 7);
    for (int i = 0; i < 5; ++i) b.observe (1000, 4000, 7);
    QVERIFY (!b.observe (4500, 4000, 7, 0, 1));
    for (int i = 0; i < 5; ++i) b.observe (1000, 4000, 7);
    QCOMPARE (b.level (), 1);
    QVERIFY (b.observe (1000, 4000, 7));
    QCOMPARE (b.level (), 0);
    nbm::DecodeLoadGovernor q;
    QVERIFY (!q.observe (1000, 4000, 7, nbm::kThinSteps, 1));    // in tempo: spare non cambia niente
    QCOMPARE (q.level (), 0);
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

  // IC8TEM-Claude (11/12, voce 191): Q65 adattato con la profondita', come FT4 e FT8 a un thread
  void q65AdaptsByDepth ()
  {
    QVERIFY (nbm::adapt_mode ("Q65"));
    QVERIFY (nbm::adapt_by_depth ("Q65", false));
    QVERIFY (nbm::adapt_by_depth ("Q65", true));     // il multithread dell'FT8 non c'entra
    QVERIFY (!nbm::adapt_by_depth ("FT8", true));
    QVERIFY (nbm::adapt_by_depth ("FT8", false));
    QVERIFY (!nbm::adapt_mode ("JT65"));
    QVERIFY (!nbm::adapt_mode ("MSK144"));
    // Q65-60 su PC lento fuori dall'EME: 9 s con Deep (8 s per rispondere puntuale) -> Medium, poi Quick, mai sotto
    nbm::DecodeLoadGovernor g;
    QCOMPARE (nbm::q65_budget_ms (60.), qint64 (8000));
    QCOMPARE (nbm::q65_budget_ms (15.), qint64 (4000));
    QCOMPARE (nbm::q65_budget_ms (300.), qint64 (15000));
    QVERIFY (g.observe (9000, nbm::q65_budget_ms (60.), nbm::q65_max_level (3, false)));
    QCOMPARE (nbm::depth_at (3, g.level ()), 2);
    g.observe (20000, nbm::q65_budget_ms (60.), nbm::q65_max_level (3, false));
    QCOMPARE (nbm::depth_at (3, g.level ()), 1);
    g.observe (20000, nbm::q65_budget_ms (60.), nbm::q65_max_level (3, false));
    QCOMPARE (nbm::depth_at (3, g.level ()), 1);
    // in EME la profondita' (iterazioni e spread Doppler della lista) non si tocca
    nbm::DecodeLoadGovernor e;
    QVERIFY (!e.observe (30000, nbm::q65_budget_ms (60.), nbm::q65_max_level (3, true)));
    QCOMPARE (e.level (), 0);
  }

  void modeChangeResetsLevel ()
  {
    nbm::DecodeLoadGovernor g;
    QVERIFY (!g.follow_mode ("FT8"));                 // primo modo: niente da azzerare
    g.observe (9000, nbm::decode_budget_ms (15.), 7);
    QVERIFY (g.level () > 0);
    QVERIFY (!g.follow_mode ("FT8"));                 // stesso modo: il livello resta
    QVERIFY (g.level () > 0);
    QVERIFY (g.follow_mode ("Q65"));                  // livello dell'FT8 multithread non vale nel Q65
    QCOMPARE (g.level (), 0);
    g.observe (40000, nbm::q65_budget_ms (300.), 2);
    QVERIFY (g.level () > 0);
    QVERIFY (g.follow_mode ("Q65/15"));               // anche un altro periodo riparte da 0
    QCOMPARE (g.level (), 0);
  }

  // voce 931: decoder al minimo e ancora in ritardo, una volta per sessione
  void floorLateWarnsOnce ()
  {
    qint64 const budget = nbm::decode_budget_ms (15.);
    nbm::FloorLateWatch w;
    for (int i = 0; i < 20; ++i) QVERIFY (!w.observe ("FT8", false, 9000, budget));   // c'e' ancora da togliere
    for (int i = 0; i < 3; ++i) QVERIFY (!w.observe ("FT8", true, 5000, budget));
    QVERIFY (!w.observe ("FT8", true, 3000, budget));                                  // in tempo: non avvisa adesso
    QVERIFY (w.observe ("FT8", true, 5000, budget));                                   // 4 delle ultime 6
    for (int i = 0; i < 20; ++i) QVERIFY (!w.observe ("FT8", true, 9000, budget));     // mai due volte
    for (int i = 0; i < 20; ++i) QVERIFY (!w.observe ("FT4", true, 9000, 2000));
  }

  void floorLateIgnoresTheOddSlowOne ()
  {
    nbm::FloorLateWatch w;
    for (int i = 0; i < 60; ++i) QVERIFY (!w.observe ("FT8", true, i % 2 ? 3900 : 4100, 4000));   // meta': 3 su 6
    // cambio di modo o livello tolto dal minimo: si riparte da capo
    for (int i = 0; i < 3; ++i) QVERIFY (!w.observe ("FT4", true, 2500, 2000));
    for (int i = 0; i < 3; ++i) QVERIFY (!w.observe ("FT8", true, 5000, 4000));
    QVERIFY (!w.observe ("FT8", false, 5000, 4000));
    for (int i = 0; i < 3; ++i) QVERIFY (!w.observe ("FT8", true, 5000, 4000));
    for (int i = 0; i < 20; ++i) QVERIFY (!w.observe ("Q65", true, 90000, 8000));                  // il Q65 ha il suo (791)
    for (int i = 0; i < 20; ++i) QVERIFY (!w.observe ("FT4", true, 2000, 2000));                   // giusto in tempo
  }

  // col regolatore vero: PC che non ce la fa nemmeno al minimo
  void floorLateWithTheGovernor ()
  {
    nbm::DecodeLoadGovernor g;
    nbm::FloorLateWatch w;
    int const maxLevel = nbm::ft8_max_level (3, 3);
    int warnedAt = -1, floorAt = -1;
    for (int i = 0; i < 30; ++i)
      {
        bool const floor = g.level () >= maxLevel;
        if (floor && floorAt < 0) floorAt = i;
        if (w.observe ("FT8", floor, 6000, 4000)) {QCOMPARE (warnedAt, -1); warnedAt = i;}
        g.observe (6000, 4000, maxLevel, nbm::kThinSteps);
      }
    QVERIFY (floorAt > 0);
    QCOMPARE (warnedAt, floorAt + nbm::FloorLateWatch::kLate - 1);
  }

  void q65Hints ()
  {
    QCOMPARE (nbm::q65_hints (100, 0), int (nbm::Q65HintNone));
    QCOMPARE (nbm::q65_hints (200, 0), int (nbm::Q65HintFtol));
    QCOMPARE (nbm::q65_hints (50, 50), int (nbm::Q65HintDrift));
    QCOMPARE (nbm::q65_hints (300, 10), int (nbm::Q65HintFtol | nbm::Q65HintDrift));
  }
};

QTEST_GUILESS_MAIN (TestNbmDecodeLoad)
#include "test_nbm_decode_load.moc"
