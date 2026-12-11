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
#include "widgets/NbmSwrGuard.hpp"
#include "widgets/NbmCarrierMask.hpp"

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

  // --- voce 184: protezione SWR (valori finti, mai la radio) ---------------------------------------

  void swrGuardStopsAfterHold ()
  {
    nbm::SwrGuard g;
    // SWR 3,0 in TX con soglia 2,0 e 2 s: alle letture di 0, 1, 1,9 s niente; a 2 s si ferma
    QVERIFY (!g.feed (0, 300, true, 200, 2000));
    QCOMPARE (g.pendingMs (0, 2000), qint64 (2000));
    QVERIFY (!g.feed (1000, 310, true, 200, 2000));
    QVERIFY (!g.feed (1900, 300, true, 200, 2000));
    QVERIFY (g.feed (2000, 300, true, 200, 2000));
    QVERIFY (!g.high ());                                      // dopo lo stop il conto riparte
    // Hamlib manda solo i cambiamenti: una lettura sola e poi il ricontrollo a tempo (fresh = false)
    QVERIFY (!g.feed (10000, 300, true, 200, 2000));
    QVERIFY (!g.feed (11000, 300, true, 200, 2000, false));
    QVERIFY (g.feed (12000, 300, true, 200, 2000, false));
  }

  void swrGuardResets ()
  {
    nbm::SwrGuard g;
    // un picco breve: 3,65 e poi 1,3 -> niente stop
    QVERIFY (!g.feed (0, 365, true, 200, 2000));
    QVERIFY (!g.feed (500, 130, true, 200, 2000));
    QVERIFY (!g.feed (2500, 130, true, 200, 2000));
    QCOMPARE (g.pendingMs (2500, 2000), qint64 (-1));
    // in RX non si ferma niente (la radio ridà l'ultimo valore letto in TX)
    QVERIFY (!g.feed (3000, 400, false, 200, 2000));
    QVERIFY (!g.feed (6000, 400, false, 200, 2000));
    // una lettura 0 (TCI fra due TX, radio che non lo dice) azzera: niente stop su dati vecchi
    QVERIFY (!g.feed (7000, 300, true, 200, 2000));
    QVERIFY (!g.feed (8000, 0, true, 200, 2000));
    QVERIFY (!g.feed (9500, 300, true, 200, 2000));
    QVERIFY (!g.feed (11000, 300, true, 200, 2000));
    QVERIFY (g.feed (11500, 300, true, 200, 2000));
    // uguale alla soglia non e' sopra
    QVERIFY (!g.feed (20000, 200, true, 200, 0));
    QVERIFY (!g.feed (21000, 200, true, 200, 0));
  }

  void swrGuardSlowPolling ()
  {
    // 11/12, revisione: polling CAT a 5 s, tempo scelto 2 s -> almeno 5,5 s, cosi' la lettura bassa successiva
    // smentisce un picco isolato prima dello stop
    QCOMPARE (nbm::SwrGuard::effectiveHoldMs (2000, 1), 2000);
    QCOMPARE (nbm::SwrGuard::effectiveHoldMs (2000, 5), 5500);
    QCOMPARE (nbm::SwrGuard::effectiveHoldMs (0, 5), 0);        // due letture: invariato
    nbm::SwrGuard g;
    int const hold = nbm::SwrGuard::effectiveHoldMs (2000, 5);
    QVERIFY (!g.feed (0, 365, true, 250, hold));
    QVERIFY (!g.feed (2100, 365, true, 250, hold, false));      // ricontrollo a tempo: non basta
    QVERIFY (!g.feed (5000, 0, true, 250, hold));                // la lettura dopo: 0, il picco era un transitorio
    QVERIFY (!g.high ());
    QVERIFY (g.monoMs () >= 0);
  }

  void swrGuardZeroHoldIsTwoReadings ()
  {
    // 0 s: come prima (R4 del 30/11), due letture alte di fila, subito
    nbm::SwrGuard g;
    QVERIFY (!g.feed (0, 300, true, 250, 0));
    QVERIFY (!g.feed (0, 300, true, 250, 0, false));           // il ricontrollo non e' una lettura
    QVERIFY (g.feed (100, 300, true, 250, 0));
  }

  // --- voce 185: maschera delle portanti fisse (solo disegno) --------------------------------------

  void carrierMaskLearnsAndForgets ()
  {
    nbm::CarrierMask m;
    double const start = 0.0, hzpp = 2.93;     // 1 bin per pixel
    int const n = 1700;                        // fino a ~5000 Hz
    // portante fissa a 1000 Hz: dopo abbastanza righe e' mascherata
    int lines = 0;
    while (!m.isMasked (px (1000.0)) && lines < 1000)
      {
        auto v = line (n, start, hzpp, {1000.0}, 20.f, quint32 (lines + 7));
        m.process (v.data (), n, start, hzpp, true);
        ++lines;
      }
    QVERIFY2 (m.isMasked (px (1000.0)), qPrintable (QStringLiteral ("righe %1").arg (lines)));
    QVERIFY (lines >= 150 && lines <= 250);
    // il pixel mascherato si disegna al livello del rumore, gli altri restano com'erano
    auto v = line (n, start, hzpp, {1000.0, 2000.0}, 20.f, 99);
    auto const before = v;
    int const lowered = m.process (v.data (), n, start, hzpp, false);
    QVERIFY (lowered >= 1);
    QVERIFY (v[int (1000.0 / hzpp)] < 2.f);
    QCOMPARE (v[int (2000.0 / hzpp)], before[int (2000.0 / hzpp)]);
    // salvata e ripresa (fra un avvio e l'altro)
    nbm::CarrierMask r;
    r.restore (m.save ());
    QVERIFY (r.isMasked (px (1000.0)));
    QCOMPARE (r.maskedCount (), m.maskedCount ());
    // la portante sparisce: la maschera si spegne da sola
    lines = 0;
    while (m.isMasked (px (1000.0)) && lines < 1000)
      {
        auto w = line (n, start, hzpp, {}, 20.f, quint32 (5000 + lines));
        m.process (w.data (), n, start, hzpp, true);
        ++lines;
      }
    QVERIFY (!m.isMasked (px (1000.0)));
    QVERIFY (lines <= 200);
  }

  void carrierMaskIgnoresFt8Signals ()
  {
    // un segnale acceso 13 s su 15 a ogni periodo (come il Fox) non viene mai mascherato; ~5 righe al secondo
    nbm::CarrierMask m;
    double const hzpp = 2.93;
    int const n = 1700;
    for (int k = 0; k < 3000; ++k)
      {
        bool const on = (k % 75) < 63;
        auto v = line (n, 0.0, hzpp, on ? std::vector<double> {1500.0} : std::vector<double> {}, 20.f, quint32 (k));
        m.process (v.data (), n, 0.0, hzpp, true);
        QVERIFY (!m.isMasked (px (1500.0)));
      }
    // la riga di confine fra due periodi (valori 1e30) non si tocca
    std::vector<float> b (n, 1.0e30f);
    QCOMPARE (m.process (b.data (), n, 0.0, hzpp, true), 0);
    QCOMPARE (b[100], 1.0e30f);
  }

  void carrierMaskQsyEvidence ()
  {
    // portante a 800 Hz e segnale a 1800 Hz accesi da 120 righe (non ancora mascherati); la radio cambia frequenza:
    // la portante resta (stesso audio), il segnale no -> la portante passa sopra la soglia, il segnale scende
    nbm::CarrierMask m;
    double const hzpp = 2.93;
    int const n = 1700;
    for (int k = 0; k < 140; ++k)
      {
        auto v = line (n, 0.0, hzpp, {800.0, 1800.0}, 20.f, quint32 (k));
        m.process (v.data (), n, 0.0, hzpp, true);
      }
    QVERIFY (!m.isMasked (px (800.0)) && !m.isMasked (px (1800.0)));
    int const s800 = m.score (px (800.0)), s1800 = m.score (px (1800.0));
    m.noteDialChange ();
    for (int k = 0; k < nbm::CarrierMask::kQsyLines; ++k)
      {
        auto v = line (n, 0.0, hzpp, {800.0}, 20.f, quint32 (900 + k));
        m.process (v.data (), n, 0.0, hzpp, true);
      }
    QVERIFY (m.score (px (800.0)) > s800 + 50);
    QVERIFY (m.score (px (1800.0)) < s1800 - 50);
    QVERIFY (m.isMasked (px (800.0)));
  }

  void carrierMaskRadioFilter ()
  {
    // 11/12, revisione: filtro della radio da 2,7 kHz, fuori banda 25 dB piu' in basso. Con la mediana di tutta la
    // riga la banda passante intera risultava «accesa» e veniva mascherata; col rumore locale solo la portante
    nbm::CarrierMask m;
    double const hzpp = 2.93;
    int const n = 1700;
    for (int k = 0; k < 600; ++k)
      {
        auto v = line (n, 0.0, hzpp, {1000.0}, 45.f, quint32 (k));
        for (int i = 0; i < n; ++i)
          {
            double const hz = i * hzpp;
            if (hz >= 200.0 && hz <= 2900.0 && v[i] < 40.f) v[i] += 25.f;    // banda passante
          }
        m.process (v.data (), n, 0.0, hzpp, true);
      }
    QVERIFY (m.isMasked (px (1000.0)));
    for (double hz : {300.0, 1500.0, 2500.0, 2890.0, 210.0, 3200.0, 100.0})
      QVERIFY2 (!m.isMasked (hz), qPrintable (QString::number (hz)));
    QVERIFY (m.maskedCount () <= 3);
  }

  void carrierMaskWideSignalEveryPeriod ()
  {
    // un tratto occupato a ogni periodo (stazioni diverse, segnale largo 50 Hz) non e' una portante: mai mascherato
    nbm::CarrierMask m;
    double const hzpp = 2.93;
    int const n = 1700;
    for (int k = 0; k < 2000; ++k)
      {
        auto v = line (n, 0.0, hzpp, {}, 20.f, quint32 (k));
        for (int i = 0; i < n; ++i)
          if (i * hzpp >= 1500.0 && i * hzpp <= 1550.0) v[i] = 18.f;
        m.process (v.data (), n, 0.0, hzpp, true);
      }
    QCOMPARE (m.maskedCount (), 0);
  }

  void carrierMaskCost ()
  {
    // costo per riga con 1700 pixel (cascata larga, 1 bin per pixel), come su un PC vecchio la parte che conta:
    // una mediana e due giri sui pixel. Si stampa per il resoconto; il limite largo serve solo a vedere un errore grosso.
    nbm::CarrierMask m;
    int const n = 1700;
    std::vector<std::vector<float>> rows;
    for (int k = 0; k < 16; ++k) rows.push_back (line (n, 0.0, 2.93, {700.0, 1234.0}, 20.f, quint32 (k)));
    QElapsedTimer t;
    t.start ();
    int const N = 2000;
    for (int k = 0; k < N; ++k)
      {
        auto v = rows[k % rows.size ()];
        m.process (v.data (), n, 0.0, 2.93, true);
      }
    double const usPerLine = t.nsecsElapsed () / 1000.0 / N;
    qInfo ("MASCHERA PORTANTI: %.1f us per riga (%d pixel, copia della riga compresa)", usPerLine, n);
    QVERIFY (usPerLine < 2000.0);
  }
};

QTEST_GUILESS_MAIN (TestNbmSbitxIdeas)
#include "test_nbm_sbitx_ideas.moc"
