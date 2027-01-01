// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 110 = resto della voce 10): FSK441, periodo T/R, soglia bassa dei ping e testo parziale
// dei ping corti. Solo segnali sintetici: generatore FSK441 di MSHV (nbm_ms_txgen) + rumore gaussiano + ping a
// inviluppo rettangolare, decodificati dal decoder FSK441 di MSHV (DecoderMs). Nessun WAV dei tester.
// Con NBM_FSK441_BANCO=1 stampa anche la tabella completa della misura.
#include <QtTest>
#include <QEventLoop>
#include <QTimer>
#include <cmath>
#include <random>
#include <vector>
#include "nbm_ms_txgen.hpp"
#include "HvDecoderMs/decoderms.h"
#undef I
#include "widgets/NbmFsk441Rx.hpp"
#include <random>

namespace
{
  int const kFsk441 = 2;
  QString const kText = QStringLiteral ("IC8TEM OH5K 26");

  struct Ping {double t0; double dur; double amp;};
  struct Line {QString msg; int ms; bool partial;};

  // un periodo a 11025 Hz: rumore (sigma 300) + ping rettangolari (salita e discesa di 3 ms) del messaggio ripetuto
  std::vector<int> period (QList<Ping> const& pings, unsigned seed, int seconds = 30)
  {
    static std::vector<float> w;
    if (w.empty ()) nbm_ms_txgen (kText.toLatin1 ().constData (), kFsk441, w);
    int const N = seconds * 11025;
    std::vector<int> raw (N);
    std::mt19937 rng (seed);
    std::normal_distribution<double> g (0, 300);
    for (int i = 0; i < N; ++i)
      {
        double const t = i / 11025.0;
        double s = 0;
        for (auto const& p : pings)
          if (t >= p.t0 && t < p.t0 + p.dur && 4 * i + 3 < int (w.size ()))
            {
              double const r = std::min ({1.0, (t - p.t0) / 0.003, (p.t0 + p.dur - t) / 0.003});
              s += p.amp * r * (w[4*i] + w[4*i+1] + w[4*i+2] + w[4*i+3]) / 4;
            }
        raw[i] = int (std::max (-32767.0, std::min (32767.0, g (rng) + s)));
      }
    return raw;
  }

  // ampiezza del tono FSK441 per un SNR (dB) in 2500 Hz col rumore di sigma 300 a 11025 Hz
  double ampForSnr (double snrDb)
  {
    double const noise2500 = 300.0 * 300.0 * 2500.0 / 5512.5;
    return std::sqrt (2 * noise2500 * std::pow (10.0, snrDb / 10));
  }

  QList<Line> decode (DecoderMs& d, std::vector<int>& raw)
  {
    QList<Line> out;
    auto c = QObject::connect (&d, &DecoderMs::EmitDecodetText, [&] (QStringList l, bool, bool) {
        if (l.size () > 6) out << Line {l[6].trimmed (), l[2].toInt (), l.value (8) == "p"};
        if (qEnvironmentVariableIsSet ("NBM_FSK441_RIGHE")) qInfo ("riga: %s", qPrintable (l.join (" | ")));
      });
    QEventLoop loop;
    auto c2 = QObject::connect (&d, &DecoderMs::EmitDecode, &loop, [&] (bool busy, int) {if (!busy) loop.quit ();});
    QTimer::singleShot (0, [&] {d.SetDecode (raw.data (), int (raw.size ()), "120000", 0, 0, false, false, false);});
    QTimer::singleShot (15000, &loop, &QEventLoop::quit);
    loop.exec ();
    QObject::disconnect (c);
    QObject::disconnect (c2);
    // MSHV emette la fine prima di azzerare il thread: si aspetta che sia davvero libero
    for (int i = 0; i < 200 && d.nbmThreadBusy (); ++i) QTest::qWait (10);
    return out;
  }

  // testo vero: la riga contiene un pezzo giusto del messaggio ripetuto di almeno 4 caratteri di fila. Il decoder di
  // MSHV legge da 20 ms prima a 50 ms dopo il ping: ai lati ci sono caratteri di rumore (circa 3 prima e 7 dopo)
  int longestGenuineRun (QString const& msg)
  {
    QString const rep = (kText + QLatin1Char {32}).repeated (8);
    int best = 0;
    for (int i = 0; i < msg.size (); ++i)
      for (int len = best + 1; i + len <= msg.size (); ++len)
        if (rep.contains (msg.mid (i, len))) best = len; else break;
    return best;
  }
  bool genuine (QString const& msg) {return longestGenuineRun (msg) >= 4;}

  struct Score {int pings {0}; int found {0}; int genuineLines {0}; int lines {0}; int partial {0};};

  Score run (DecoderMs& d, QList<QList<Ping>> const& periods, unsigned seed0)
  {
    Score s;
    unsigned seed = seed0;
    for (auto const& ps : periods)
      {
        auto raw = period (ps, seed++);
        auto const lines = decode (d, raw);
        s.pings += ps.size ();
        s.lines += lines.size ();
        bool any = false;
        for (auto const& l : lines)
          {
            if (genuine (l.msg)) {++s.genuineLines; any = true;}
            if (l.partial) ++s.partial;
          }
        if (any) ++s.found;
      }
    return s;
  }

  void setup (DecoderMs& d, int sdb, bool partial)
  {
    d.SetDfSdb (sdb, nbm::fsk441rx::kDfTolMax);
    DecoderMs::nbm_fsk_partial = partial;
    DecoderMs::nbm_fsk_min_width_ms = partial ? nbm::fsk441rx::kPartialMinWidthMs : nbm::fsk441rx::kMshvMinWidthMs;
    DecoderMs::nbm_fsk_partial_max_s = nbm::fsk441rx::kPartialMaxS;
  }
}

class TestNbmFsk441Resto : public QObject
{
  Q_OBJECT

private:
  DecoderMs * d_ {nullptr};
  bool bench_ {false};

  QList<QList<Ping>> pingSet (double dur, double snr, int count, unsigned seed)
  {
    QList<QList<Ping>> out;
    std::mt19937 rng (seed);
    std::uniform_real_distribution<double> u (2.0, 26.0);
    for (int i = 0; i < count; ++i) out << QList<Ping> {Ping {u (rng), dur, ampForSnr (snr)}};
    return out;
  }

private Q_SLOTS:
  void initTestCase ()
  {
    DecoderMs::nbm_lazy_subdecoders = true;
    d_ = new DecoderMs {""};
    d_->setMode (kFsk441);
    bench_ = qEnvironmentVariableIsSet ("NBM_FSK441_BANCO");
  }

  void cleanupTestCase ()
  {
    setup (*d_, nbm::fsk441rx::kThresholdMshv, false);
    delete d_;
  }

  // (1) periodo T/R
  void periodValues ()
  {
    using namespace nbm::fsk441rx;
    QVERIFY (validPeriod (15) && validPeriod (30));
    QVERIFY (!validPeriod (5) && !validPeriod (10) && !validPeriod (60));
    QCOMPARE (snapPeriod (5), 15);
    QCOMPARE (snapPeriod (10), 15);
    QCOMPARE (snapPeriod (30), 30);
    QCOMPARE (defaultPeriod ("2m"), 30);
    QCOMPARE (defaultPeriod ("70cm"), 30);
    QCOMPARE (defaultPeriod ("6m"), 15);
    QCOMPARE (defaultPeriod ("4m"), 15);
    QCOMPARE (periodKey ("2m"), QStringLiteral ("TRPeriod_FSK441_2m"));
    QCOMPARE (periodKey ("4m"), QStringLiteral ("TRPeriod_FSK441_6m"));
    QCOMPARE (periodKey ("70cm"), QStringLiteral ("TRPeriod_FSK441"));
  }

  void periodPolicy ()
  {
    nbm::fsk441rx::PeriodPolicy p;
    // spento (MSK144): non tocca niente
    QCOMPARE (p.onValue (10, "2m", false), 10);
    // MSK144 su 2 m era a 15 s: passando a FSK441 si mette il periodo FSK441 di serie (30)
    QCOMPARE (p.enter ("2m"), 30);
    QVERIFY (p.active ());
    // il ripristino del periodo MSK144 da programma (stessa banda) non vale in FSK441
    QCOMPARE (p.onValue (15, "2m", false), 30);
    // l'operatore sceglie 15 s: resta e si ricorda
    QCOMPARE (p.onValue (15, "2m", true), 15);
    QCOMPARE (p.saved ("2m"), 15);
    // l'operatore scende a 10 o 5 (valori di MSK144): FSK441 tiene 15
    QCOMPARE (p.onValue (10, "2m", true), 15);
    QCOMPARE (p.onValue (5, "2m", true), 15);
    // cambio banda a 6 m: periodo FSK441 di 6 m (di serie 15), qualunque cosa abbia messo il cambio banda
    QCOMPARE (p.onValue (30, "6m", false), 15);
    QCOMPARE (p.onValue (30, "6m", true), 30);   // l'operatore su 6 m sceglie 30
    // ritorno a 2 m: torna il 15 scelto su 2 m
    QCOMPARE (p.onValue (30, "2m", false), 15);
    QCOMPARE (p.saved ("6m"), 30);
    QCOMPARE (p.saved ("4m"), 30);   // 6 m e 4 m condividono il periodo come in MSK144
    // ritorno a MSK144: di nuovo libero
    p.leave ();
    QCOMPARE (p.onValue (5, "2m", true), 5);
    // un valore salvato non valido (impostazioni vecchie o rovinate) non passa
    nbm::fsk441rx::PeriodPolicy q;
    q.setSaved ("2m", 10);
    QCOMPARE (q.enter ("2m"), 30);
  }

  void thresholdRange ()
  {
    using namespace nbm::fsk441rx;
    QCOMPARE (clampThreshold (-5), -2);
    QCOMPARE (clampThreshold (1), 1);
    QCOMPARE (clampThreshold (20), 6);
    // voce 906: «Auto» si salva, il decoder non la riceve mai cosi' com'e'
    QCOMPARE (savedThreshold (kThresholdAuto), kThresholdAuto);
    QCOMPARE (savedThreshold (-9), -2);
    QCOMPARE (savedThreshold (3), 3);
    QCOMPARE (clampThreshold (kThresholdAuto), -2);
    QCOMPARE (autoThreshold (0), kThresholdDefault);
    QCOMPARE (autoThreshold (100), kThresholdMax);
    for (double s = 0; s < 5; s += 0.1) QVERIFY (autoThreshold (s + 0.1) >= autoThreshold (s));
  }

  // (2) soglia bassa: piu' ping deboli decodificati
  void lowThresholdFindsWeakPings ()
  {
    QList<double> snrs {-2, 0, 2, 4};
    if (bench_)
      {
        for (int sdb : {1, 0, -1, -2})
          for (double snr : snrs)
            {
              setup (*d_, sdb, false);
              auto const s = run (*d_, pingSet (0.30, snr, 20, 7000 + int (snr * 10)), 100 + int (snr * 10));
              qInfo ("BANCO soglia %+d dB, ping 300 ms a SNR %+.0f dB: %d/%d ping con testo vero, righe %d (vere %d)",
                     sdb, snr, s.found, s.pings, s.lines, s.genuineLines);
            }
      }
    int foundMshv = 0, foundLow = 0;
    for (double snr : snrs)
      {
        auto const set = pingSet (0.30, snr, 12, 7000 + int (snr * 10));
        setup (*d_, nbm::fsk441rx::kThresholdMshv, false);
        foundMshv += run (*d_, set, 100 + int (snr * 10)).found;
        setup (*d_, nbm::fsk441rx::kThresholdMin, false);
        foundLow += run (*d_, set, 100 + int (snr * 10)).found;
      }
    qInfo ("soglia: ping deboli con testo vero %d (MSHV +1 dB) -> %d (-2 dB) su %d", foundMshv, foundLow, 12 * int (snrs.size ()));
    QVERIFY2 (foundLow > foundMshv, "la soglia bassa deve trovare piu' ping deboli");
  }

  // (2) rumore: quante righe false costa la soglia bassa
  void lowThresholdNoiseCost ()
  {
    QList<QList<Ping>> noise;
    for (int i = 0; i < 20; ++i) noise << QList<Ping> {};
    int linesMshv = 0, linesLow = 0;
    setup (*d_, nbm::fsk441rx::kThresholdMshv, false);
    linesMshv = run (*d_, noise, 900).lines;
    setup (*d_, nbm::fsk441rx::kThresholdMin, false);
    linesLow = run (*d_, noise, 900).lines;
    setup (*d_, nbm::fsk441rx::kThresholdMin, true);
    int const linesLowPartial = run (*d_, noise, 900).lines;
    qInfo ("rumore, 20 periodi da 30 s: righe false %d (MSHV) %d (soglia -2) %d (soglia -2 e parziali)", linesMshv, linesLow, linesLowPartial);
    // tetto largo: le false le segnano N5 e il riconoscitore a priori (grigie, niente auto-sequenza), ma non devono esplodere
    QVERIFY (linesLowPartial <= 20 * 3);
  }

  // (3) ping corti: testo parziale mostrato invece di essere scartato
  void shortPingsPartialText ()
  {
    QList<double> durs {0.02, 0.03, 0.04, 0.06, 0.08, 0.10};
    if (bench_)
      for (double snr : {6.0, 10.0, 14.0})
        for (double dur : durs)
          for (bool partial : {false, true})
            {
              setup (*d_, nbm::fsk441rx::kThresholdMshv, partial);
              auto const s = run (*d_, pingSet (dur, snr, 20, 500 + int (dur * 1000)), 300 + int (dur * 1000));
              qInfo ("BANCO ping %3.0f ms SNR %+.0f dB parziali %s: %d/%d ping con testo vero, righe %d (vere %d, parziali %d)",
                     dur * 1000, snr, partial ? "si" : "no", s.found, s.pings, s.lines, s.genuineLines, s.partial);
            }
    int foundOff = 0, foundOn = 0, linesOn = 0, genuineOn = 0, partialOn = 0;
    QList<double> const shortDurs {0.02, 0.03, 0.04};
    for (double dur : shortDurs)
      {
        auto const set = pingSet (dur, 12.0, 12, 500 + int (dur * 1000));
        setup (*d_, nbm::fsk441rx::kThresholdMshv, false);
        auto const off = run (*d_, set, 300 + int (dur * 1000));
        setup (*d_, nbm::fsk441rx::kThresholdMshv, true);
        auto const on = run (*d_, set, 300 + int (dur * 1000));
        foundOff += off.found;
        foundOn += on.found;
        linesOn += on.lines;
        genuineOn += on.genuineLines;
        partialOn += on.partial;
        QVERIFY2 (off.partial == 0, "senza parziali nessuna riga deve avere il segno p");
      }
    qInfo ("ping corti 20-40 ms a +12 dB: ping con testo vero %d (MSHV) -> %d (parziali) su %d; righe %d, vere %d, parziali %d",
           foundOff, foundOn, 12 * int (shortDurs.size ()), linesOn, genuineOn, partialOn);
    QVERIFY2 (foundOn > foundOff, "coi parziali piu' ping corti devono dare testo");
    QVERIFY (partialOn > 0);
  }

  // i ping lunghi non cambiano: stesse righe con e senza parziali
  void longPingsUnchanged ()
  {
    auto const set = pingSet (0.40, 8.0, 8, 4242);
    setup (*d_, nbm::fsk441rx::kThresholdMshv, false);
    auto const off = run (*d_, set, 77);
    setup (*d_, nbm::fsk441rx::kThresholdMshv, true);
    auto const on = run (*d_, set, 77);
    qInfo ("ping lunghi 400 ms a +8 dB: righe %d (vere %d) senza parziali, %d (vere %d, parziali %d) con",
           off.lines, off.genuineLines, on.lines, on.genuineLines, on.partial);
    QVERIFY (off.found >= 6);
    QCOMPARE (on.genuineLines, off.genuineLines);
  }

  // voce 906: col rumore fermo la soglia resta quella di serie, anche con ping forti; se il rumore respira sale
  void autoThresholdFollowsTheNoise ()
  {
    using namespace nbm::fsk441rx;
    int const fs = 11025, n = 30 * fs;
    auto make = [&] (double fadeDb, int pings, unsigned seed) {
        std::mt19937 r {seed};
        std::normal_distribution<double> g {0, 1};
        std::vector<int> x (n);
        double slow = 0, a = std::exp (-2 * M_PI * 2 / fs), b = std::sqrt (1 - a * a), lp = 0;
        for (int i = 0; i < n; ++i)
          {
            slow = a * slow + b * g (r);
            lp = 0.4 * lp + g (r);
            x[i] = int (300 * lp * std::pow (10, fadeDb * slow / 20));
          }
        for (int p = 0; p < pings; ++p)
          for (int i = 0; i < fs / 4; ++i) x[(2 + 3 * p) * fs + i] += int (3000 * std::sin (2 * M_PI * 1323 * i / fs));
        return x;
      };
    for (unsigned seed : {1u, 2u, 3u})
      {
        auto const quiet = make (0, 0, seed), pings = make (0, 8, seed), fading = make (2, 0, seed), fadingPings = make (2, 8, seed);
        QCOMPARE (autoThreshold (noiseSpreadDb (quiet.data (), n, fs)), kThresholdDefault);
        QCOMPARE (autoThreshold (noiseSpreadDb (pings.data (), n, fs)), kThresholdDefault);
        QVERIFY (autoThreshold (noiseSpreadDb (fading.data (), n, fs)) >= 1);
        QVERIFY (std::abs (autoThreshold (noiseSpreadDb (fadingPings.data (), n, fs)) - autoThreshold (noiseSpreadDb (fading.data (), n, fs))) <= 1);
      }
    QCOMPARE (noiseSpreadDb (static_cast<int const *> (nullptr), 0, fs), 0.0);
    std::vector<int> const zero (n, 0);
    QCOMPARE (noiseSpreadDb (zero.data (), n, fs), 0.0);
  }
};

QTEST_GUILESS_MAIN (TestNbmFsk441Resto)
#include "test_nbm_fsk441_resto.moc"
