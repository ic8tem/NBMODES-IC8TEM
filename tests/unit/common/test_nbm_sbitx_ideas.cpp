// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voci 181, 183, 184, 185): prove delle funzioni pure scritte da zero a partire da quattro idee
// del firmware sBITX di VU3EXH (FEATURES.md di github.com/vroOoms/sbitx-vu3exh). Valori finti, niente radio, niente
// TX. La voce 182 (andamento dell'SNR nella coda) e' provata in test_nbm_multianswer_sim.
#include <QTest>
#include <QElapsedTimer>
#include <QRandomGenerator>

#include <cmath>
#include <vector>

#include "widgets/NbmTxGap.hpp"
#include "widgets/NbmMissedCq.hpp"

namespace
{
  // una riga finta di cascata in dB: rumore attorno a 0 dB, piu' «portanti» o segnali ai Hz dati
  std::vector<float> line (int n, double startHz, double hzPerPx, std::vector<double> const& carriersHz, float db = 20.f,
                           quint32 seed = 1)
  {
    QRandomGenerator rng {seed};
    std::vector<float> v (n);
    for (int i = 0; i < n; ++i) v[i] = float (rng.bounded (2.0) - 1.0);
    for (double hz : carriersHz)
      {
        int const i = int ((hz - startHz) / hzPerPx);
        if (i >= 0 && i < n) v[i] = db;
      }
    return v;
  }

  // frequenza del pixel dove line () mette la portante (passo 2,93 Hz)
  double px (double hz, double hzPerPx = 2.93) {return int (hz / hzPerPx) * hzPerPx;}
}

class TestNbmSbitxIdeas : public QObject
{
  Q_OBJECT

private slots:
  // --- voce 181: TX nel buco libero --------------------------------------------------------------

  void txGapWidestMiddle ()
  {
    // FT8 (50 Hz): occupati 300-350, 600-650, 1500-1550 -> il buco piu' largo e' 1550-2950, TX al centro
    auto const p = nbm::txgap::pickFreeGap ({300, 600, 1500}, 50, 1000);
    QVERIFY (p.ok);
    QCOMPARE (p.gapLo, 1550);
    QCOMPARE (p.gapHi, 2950);
    QCOMPARE (p.txHz, (1550 + 2950 - 50) / 2);
    // il segnale scelto sta tutto dentro il buco
    QVERIFY (p.txHz >= p.gapLo && p.txHz + 50 <= p.gapHi);
  }

  void txGapEdgesAndOverlaps ()
  {
    // nessuna decodifica: tutto il tratto e' libero
    auto p = nbm::txgap::pickFreeGap ({}, 50, 1500);
    QVERIFY (p.ok);
    QCOMPARE (p.gapLo, 250);
    QCOMPARE (p.gapHi, 2950);
    // segnali sovrapposti e fuori tratto (100 Hz e 3000 Hz) non rompono niente
    p = nbm::txgap::pickFreeGap ({100, 3000, 1000, 1020, 1040, 2000}, 50, 1500);
    QVERIFY (p.ok);
    QCOMPARE (p.gapLo, 1090);
    QCOMPARE (p.gapHi, 2000);
    // banda piena: ogni 50 Hz un segnale -> nessun buco largo abbastanza
    std::vector<int> full;
    for (int f = 250; f < 2950; f += 50) full.push_back (f);
    QVERIFY (!nbm::txgap::pickFreeGap (full, 50, 1500).ok);
    // a pari larghezza vince il buco piu' vicino alla TX attuale
    p = nbm::txgap::pickFreeGap ({1000, 1600, 2200}, 50, 2300, 400, 2800);
    // buchi: 400-1000 (600), 1050-1600 (550), 1650-2200 (550), 2250-2800 (550) -> 400-1000 il piu' largo
    QCOMPARE (p.gapLo, 400);
    p = nbm::txgap::pickFreeGap ({1000, 1600, 2200}, 50, 2300, 450, 2800);
    // ora tutti 550: vince 2250-2800, vicino ai 2300 Hz attuali
    QCOMPARE (p.gapLo, 2250);
    // FT4 (84 Hz) e modi senza scelta
    QCOMPARE (nbm::txgap::signalWidthHz ("FT4"), 84);
    QCOMPARE (nbm::txgap::signalWidthHz ("Q65"), 0);
    QVERIFY (!nbm::txgap::pickFreeGap ({}, 0, 1500).ok);
  }

  void txGapHistoryFourPeriods ()
  {
    nbm::txgap::History h;
    h.add ("120000", 500);
    h.add ("120015", 700);
    h.add ("120030", 900);
    h.add ("120045", 1100);
    h.add ("120045", 1300);
    QCOMPARE (h.periods (), 4);
    QCOMPARE (int (h.offsets ().size ()), 5);
    h.add ("120100", 1500);             // il quinto periodo fa uscire il primo
    QCOMPARE (h.periods (), 4);
    auto const o = h.offsets ();
    QVERIFY (std::find (o.begin (), o.end (), 500) == o.end ());
    for (int i = 0; i < 500; ++i) h.add ("120100", 2000);   // memoria fissa per periodo
    QVERIFY (int (h.offsets ().size ()) <= 4 * nbm::txgap::kPerPeriod);
    h.clear ();
    QCOMPARE (h.periods (), 0);
  }

  // --- voce 183: CQ persi ------------------------------------------------------------------------

  void missedCqCountsAndWorked ()
  {
    nbm::missedcq::Store s;
    s.note ("K1ABC", "20m", "FT8", -12, 1000, "l1", false);
    s.note ("K1ABC", "20m", "FT8", -8, 16000, "l2", false);
    s.note ("K1ABC", "40m", "FT8", -20, 17000, "l3", false);   // altra banda: voce a parte
    s.note ("JA1XYZ", "20m", "FT8", -18, 2000, "l4", true);    // gia' lavorato: non e' perso
    QCOMPARE (s.size (), 2);
    auto l = s.sorted ();
    QCOMPARE (l[0].band, QString {"40m"});                     // il piu' recente prima
    QCOMPARE (l[1].count, 2);
    QCOMPARE (l[1].snr, -8);
    QCOMPARE (l[1].line, QString {"l2"});
    QCOMPARE (l[1].firstMs, qint64 (1000));
    // lavorato sulla banda (lo dice la riga dopo il QSO, o il log): esce solo da quella banda
    s.worked ("K1ABC", "20m");
    QCOMPARE (s.size (), 1);
    s.note ("K1ABC", "40m", "FT8", -20, 18000, "l5", true);
    QCOMPARE (s.size (), 0);
  }

  void missedCqCapOldestOut ()
  {
    nbm::missedcq::Store s {500};
    for (int i = 0; i < 600; ++i) s.note (QStringLiteral ("C%1").arg (i), "20m", "FT8", -10, 1000 + i, {}, false);
    QCOMPARE (s.size (), 500);
    auto const l = s.sorted ();
    QCOMPARE (l.first ().call, QString {"C599"});
    QCOMPARE (l.last ().call, QString {"C100"});               // i primi 100 (i piu' vecchi) sono usciti
    QCOMPARE (nbm::missedcq::ago (45000), QString {"45 s"});
    QCOMPARE (nbm::missedcq::ago (185000), QString {"3 min"});
    QCOMPARE (nbm::missedcq::ago (4800000), QString {"1 h 20 min"});
  }

};
QTEST_GUILESS_MAIN (TestNbmSbitxIdeas)
#include "test_nbm_sbitx_ideas.moc"
