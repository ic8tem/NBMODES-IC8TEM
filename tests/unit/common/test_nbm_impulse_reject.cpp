// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 210, IC8TEM: «idea interessante, manda a compilare»): scarto degli impulsi a larga banda
// (lib/nbm_impulse_reject.hpp, idea dalla guida RTL-SDR di M1GEO: il termostato del vicino). Segnali sintetici a
// 11025 Hz: impulsi di rumore bianco da 2 a 40 ms e ping FSK441 a fase continua (specifica K1JT 2001) da 10 a 100 ms,
// da 0 a +30 dB nei 2500 Hz. Regola ferma: nessun ping vero scartato.
#include <QtTest>
#include <cmath>
#include <random>
#include <string>
#include <vector>
#include "lib/nbm_impulse_reject.hpp"

namespace
{
  int constexpr kFs = 11025;
  double constexpr kSigma = 300.0;

  // simboli FSK441 di «IC8TEM OH5K 26 » (alfabeto c_FSK441_RX di MSHV: nc = 16*d0 + 4*d1 + d2)
  std::vector<int> tones ()
  {
    static char const kCharset[] = " 123456789.,?/# $ABCD FGHIJKLMNOPQRSTUVWXY 0EZ*!";
    std::vector<int> t;
    for (char c : std::string {"IC8TEM OH5K 26 "})
      {
        int nc = 0;
        for (int i = 0; i < 48; ++i) if (kCharset[i] == c) {nc = i; break;}
        t.push_back (nc / 16);
        t.push_back ((nc / 4) % 4);
        t.push_back (nc % 4);
      }
    return t;
  }

  // la finestra passata alla funzione e' larga come quella di MSHV (20 ms prima, 50 ms dopo)
  nbm::impulse::Verdict judge (std::vector<double> const& x, int a, int b)
  {
    return nbm::impulse::judge (x.data (), int (x.size ()), a - 220, b + 550);
  }
}

class TestNbmImpulseReject : public QObject
{
  Q_OBJECT

private:
  // impulso di rumore bianco amp volte il rumore di fondo
  int impulses (double durS, double amp, unsigned seed)
  {
    std::mt19937 rng (seed);
    std::normal_distribution<double> g (0, kSigma);
    int rejected = 0;
    for (int k = 0; k < 20; ++k)
      {
        std::vector<double> x (size_t (2 * kFs));
        for (auto& v : x) v = g (rng);
        int const a = kFs / 2, b = a + int (durS * kFs);
        for (int i = a; i < b; ++i) x[size_t (i)] += amp * g (rng);
        rejected += judge (x, a, b).impulse;
      }
    return rejected;
  }

  int pings (double durS, double snrDb, unsigned seed)
  {
    std::mt19937 rng (seed);
    std::normal_distribution<double> g (0, kSigma);
    auto const tt = tones ();
    double const amp = std::sqrt (2 * kSigma * kSigma * 2500.0 / (kFs / 2.0) * std::pow (10.0, snrDb / 10));
    int rejected = 0;
    for (int k = 0; k < 20; ++k)
      {
        std::vector<double> x (size_t (2 * kFs));
        for (auto& v : x) v = g (rng);
        int const a = kFs / 2, b = a + int (durS * kFs);
        double ph = 0;
        int const s0 = int (rng () % 1000);
        double const df = std::uniform_real_distribution<double> (-400, 400) (rng);
        for (int i = a; i < b; ++i)
          {
            int const s = s0 + (i - a) / 25;
            ph += 2 * M_PI * (441.0 * (2 + tt[size_t (s) % tt.size ()]) + df) / kFs;
            double const r = std::min (1.0, std::min ((i - a) / 33.0, (b - i) / 33.0));   // fronti da 3 ms
            x[size_t (i)] += amp * r * std::sin (ph);
          }
        rejected += judge (x, a, b).impulse;
      }
    return rejected;
  }

  // ping FSK441 a fase continua in x[a, b)
  void addPing (std::vector<double>& x, int a, int b, double snrDb, double df, std::mt19937& rng)
  {
    auto const tt = tones ();
    double const pa = std::sqrt (2 * kSigma * kSigma * 2500.0 / (kFs / 2.0) * std::pow (10.0, snrDb / 10));
    double ph = 0;
    int const s0 = int (rng () % 1000);
    for (int i = a; i < b && i < int (x.size ()); ++i)
      {
        ph += 2 * M_PI * (441.0 * (2 + tt[size_t (s0 + (i - a) / 25) % tt.size ()]) + df) / kFs;
        x[size_t (i)] += pa * std::sin (ph);
      }
  }

private Q_SLOTS:
  void shortImpulsesRejected ()
  {
    int tot = 0, n = 0;
    for (double d : {0.005, 0.01, 0.02})
      for (double amp : {10.0, 30.0})
        {
          int const r = impulses (d, amp, unsigned (d * 1000 + amp));
          qInfo ("impulso %2.0f ms x%-2.0f: scartati %2d/20", d * 1000, amp, r);
          QVERIFY2 (r >= 12, "impulso corto e forte non scartato");
          tot += r;
          n += 20;
        }
    qInfo ("impulsi da 5-20 ms scartati: %d su %d", tot, n);
  }

  // un impulso lungo (40 ms) non e' piu' «corto»: resta, nel dubbio
  void longImpulseKept ()
  {
    QCOMPARE (impulses (0.04, 10, 7), 0);
  }

  void realPingsNeverRejected ()
  {
    for (double d : {0.01, 0.02, 0.03, 0.05, 0.1})
      for (double snr : {0.0, 6.0, 10.0, 15.0, 30.0})
        {
          int const r = pings (d, snr, unsigned (d * 1000 + snr + 100));
          if (r) qInfo ("ping FSK441 %3.0f ms %+3.0f dB: %d scartati", d * 1000, snr, r);
          QCOMPARE (r, 0);
        }
  }

  // revisione: un clic che cade dentro un ping vero (40-80 ms, da +3 dB), con la finestra che MSHV costruisce attorno al
  // clic (20 ms prima, 40 ms di larghezza minima, 50 ms dopo), non porta via il ping
  void clickOverPingKept ()
  {
    std::mt19937 rng (11);
    std::normal_distribution<double> g (0, kSigma);
    for (double snr : {3.0, 6.0, 10.0})
      for (double pd : {0.04, 0.08, 0.3})
        {
          int rejected = 0;
          for (int k = 0; k < 20; ++k)
            {
              std::vector<double> x (size_t (2 * kFs));
              for (auto& v : x) v = g (rng);
              int const a = kFs / 2, len = int (pd * kFs);
              addPing (x, a, a + len, snr, std::uniform_real_distribution<double> (-400, 400) (rng), rng);
              int const c = a + int (rng () % unsigned (len - 60));
              for (int i = c; i < c + 55; ++i) x[size_t (i)] += 30 * g (rng);
              rejected += nbm::impulse::judge (x.data (), int (x.size ()), c - 220, c + 990).impulse;
            }
          if (rejected) qInfo ("clic dentro un ping di %+.0f dB, %.0f ms: %d scartati", snr, pd * 1000, rejected);
          QCOMPARE (rejected, 0);
        }
  }

  // revisione: un segnale vero e fermo attorno al clic (stazione forte per tutto il periodo) rende il «rumore vicino»
  // uguale al segnale; restano i suoi simboli fuori dal clic
  void clickOverSteadySignalKept ()
  {
    std::mt19937 rng (12);
    std::normal_distribution<double> g (0, kSigma);
    for (double snr : {3.0, 6.0, 10.0})
      {
        int rejected = 0;
        for (int k = 0; k < 10; ++k)
          {
            std::vector<double> x (size_t (4 * kFs));
            for (auto& v : x) v = g (rng);
            addPing (x, 0, int (x.size ()), snr, 100, rng);
            int const c = kFs + int (rng () % unsigned (kFs));
            for (int i = c; i < c + 55; ++i) x[size_t (i)] += 30 * g (rng);
            rejected += nbm::impulse::judge (x.data (), int (x.size ()), 0, 2 * kFs + 770).impulse;   // motore N, 2 s
            rejected += nbm::impulse::judge (x.data (), int (x.size ()), c - 220, c + 990).impulse;   // MSHV
          }
        QCOMPARE (rejected, 0);
      }
  }

  void verdictValues ()
  {
    std::mt19937 rng (5);
    std::normal_distribution<double> g (0, kSigma);
    std::vector<double> x (size_t (2 * kFs));
    for (auto& v : x) v = g (rng);
    // portante pura da 15 ms: corta ma non piatta e con un tono FSK441 pieno
    int const a = kFs / 2, b = a + int (0.015 * kFs);
    for (int i = a; i < b; ++i) x[size_t (i)] += 30 * kSigma * std::sin (2 * M_PI * 1323.0 * i / kFs);
    auto const v = judge (x, a, b);
    QVERIFY (!v.impulse);
    QVERIFY (v.ms <= 25);
    QVERIFY (v.flatness < 0.35);
    // finestra vuota o fuori dall'audio: nessun verdetto
    QVERIFY (!nbm::impulse::judge (x.data (), int (x.size ()), 10, 20).impulse);
    QVERIFY (!nbm::impulse::judge<double> (nullptr, 0, 0, 100).impulse);
  }

  // costo: i ping lunghi escono subito (solo l'inviluppo)
  void timing ()
  {
    std::mt19937 rng (9);
    std::normal_distribution<double> g (0, kSigma);
    std::vector<double> x (size_t (2 * kFs));
    for (auto& v : x) v = g (rng);
    int const a = kFs / 2, b = a + int (0.01 * kFs);
    for (int i = a; i < b; ++i) x[size_t (i)] += 10 * g (rng);
    QElapsedTimer t;
    t.start ();
    int r = 0;
    for (int k = 0; k < 100; ++k) r += judge (x, a, b).impulse;
    double const ms = t.nsecsElapsed () / 1e6 / 100;
    qInfo ("un impulso giudicato in %.2f ms", ms);
    QVERIFY (r == 100 || r == 0);
    QVERIFY (ms < 20);
  }
};

QTEST_GUILESS_MAIN (TestNbmImpulseReject)
#include "test_nbm_impulse_reject.moc"
