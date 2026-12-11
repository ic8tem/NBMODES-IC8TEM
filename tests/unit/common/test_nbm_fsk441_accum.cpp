// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 150): FSK441, somma dei ping deboli e vincolo del QSO (idee di FSK441-PLUS di GW4WND,
// licenza MIT; widgets/NbmFsk441Accum.hpp). Prima le funzioni pure con pezzi finti, poi il decoder FSK441 di MSHV
// (DecoderMs) su periodi sintetici: generatore FSK441 di MSHV (nbm_ms_txgen) + rumore gaussiano + ping rettangolari,
// come test_nbm_fsk441_resto. Nessun WAV dei tester. NBM_FSK441_BANCO=1 stampa la tabella completa della misura.
#include <QtTest>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QTimer>
#include <cmath>
#include <random>
#include <vector>
#include "nbm_ms_txgen.hpp"
#include "HvDecoderMs/decoderms.h"
#undef I
#include "widgets/NbmFsk441Rx.hpp"
#include "widgets/NbmFsk441Accum.hpp"

namespace acc = nbm::fsk441acc;

namespace
{
  // probabilita' di un carattere: conf sul carattere giusto, il resto sparso su tutti
  acc::Probs probsFor (char ch, float conf)
  {
    acc::Probs p;
    p.fill ((1.0f - conf) / acc::kN);
    p[acc::alphaIndex (ch)] += conf;
    return p;
  }

  // pezzo del messaggio ripetuto: da phase, len caratteri
  acc::Fragment frag (std::string const& msg, int phase, int len, float conf, double weight, double df)
  {
    acc::Fragment f;
    for (int i = 0; i < len; ++i) f.probs.push_back (probsFor (msg[(phase + i) % msg.size ()], conf));
    f.weight = weight;
    f.df = df;
    static int serial = 0;
    f.t = 3.0 + 2.0 * (serial++ % 12);   // ping diversi nel tempo
    f.ms = 120;
    f.db = 3;
    return f;
  }

  int const kFsk441 = 2;
  QString const kText = QStringLiteral ("IC8TEM OH5K 26");

  struct Ping {double t0; double dur; double amp;};
  struct Line {QString msg; int ms; bool accum;};

  // qrm: scintille (gruppi di impulsi brevi e forti) e a volte una portante, come nbm_ms_gen (tools/mshv_ms/ms_gen.cpp)
  std::vector<int> period (QList<Ping> const& pings, unsigned seed, int seconds = 30, bool qrm = false)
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
    if (qrm)
      {
        std::uniform_real_distribution<double> r01 (0, 1);
        std::vector<double> q (N, 0.);
        int const bursts = 1 + int (r01 (rng) * 6);
        for (int b = 0; b < bursts; ++b)
          {
            double const tb = r01 (rng) * (seconds - 0.5);
            int const nimp = 1 + int (r01 (rng) * 15);
            for (int i = 0; i < nimp; ++i)
              {
                int const j = int ((tb + i * (0.005 + 0.045 * r01 (rng))) * 11025);
                int const L = 10 + int (r01 (rng) * 40);
                double const a = 300 * (10 + 50 * r01 (rng)) * (r01 (rng) < 0.5 ? -1 : 1);
                double const w0 = 0.5 + 2 * r01 (rng);
                for (int m = 0; m < L && j + m < N; ++m) q[j + m] += a * std::exp (-m / 8.) * std::cos (m * w0);
              }
          }
        if (r01 (rng) < 0.4)
          {
            double const a0 = r01 (rng) * (seconds - 5), a1 = std::min (double (seconds), a0 + 2 + r01 (rng) * 12);
            double const fr = 300 + 2400 * r01 (rng), amp = 300 * std::sqrt (2 * 0.42 * std::pow (10., (3 + 17 * r01 (rng)) / 10.));
            for (int i = int (a0 * 11025); i < int (a1 * 11025) && i < N; ++i) q[i] += amp * std::sin (2 * M_PI * fr * i / 11025.);
          }
        for (int i = 0; i < N; ++i) raw[i] = int (std::max (-32767.0, std::min (32767.0, raw[i] + q[i])));
      }
    return raw;
  }

  double ampForSnr (double snrDb)
  {
    double const noise2500 = 300.0 * 300.0 * 2500.0 / 5512.5;
    return std::sqrt (2 * noise2500 * std::pow (10.0, snrDb / 10));
  }

  QList<Line> decode (DecoderMs& d, std::vector<int>& raw)
  {
    QList<Line> out;
    auto c = QObject::connect (&d, &DecoderMs::EmitDecodetText, [&] (QStringList l, bool, bool) {
        if (l.size () > 6) out << Line {l[6].trimmed (), l[2].toInt (), l.value (8) == "a"};
        if (qEnvironmentVariableIsSet ("NBM_FSK441_RIGHE")) qInfo ("riga: %s", qPrintable (l.join (" | ")));
      });
    QEventLoop loop;
    auto c2 = QObject::connect (&d, &DecoderMs::EmitDecode, &loop, [&] (bool busy, int) {if (!busy) loop.quit ();});
    QTimer::singleShot (0, [&] {d.SetDecode (raw.data (), int (raw.size ()), "120000", 0, 0, false, false, false);});
    QTimer::singleShot (15000, &loop, &QEventLoop::quit);
    loop.exec ();
    QObject::disconnect (c);
    QObject::disconnect (c2);
    for (int i = 0; i < 200 && d.nbmThreadBusy (); ++i) QTest::qWait (10);
    return out;
  }

  // testo vero: un pezzo giusto del messaggio ripetuto di almeno n caratteri di fila
  int longestGenuineRun (QString const& msg)
  {
    QString const rep = (kText + QLatin1Char {32}).repeated (8);
    int best = 0;
    for (int i = 0; i < msg.size (); ++i)
      for (int len = best + 1; i + len <= msg.size (); ++len)
        if (rep.contains (msg.mid (i, len))) best = len; else break;
    return best;
  }

  struct Score {int periods {0}; int singleFound {0}; int accumFound {0}; int accumOnly {0}; int accumLines {0}; int accumFalse {0}; int singleLines {0}; int singleFull {0}; int fullWithStar {0};};

  void setup (DecoderMs& d, bool accum)
  {
    d.SetDfSdb (nbm::fsk441rx::kThresholdDefault, nbm::fsk441rx::kDfTolMax);
    DecoderMs::nbm_fsk_partial = true;
    DecoderMs::nbm_fsk_min_width_ms = nbm::fsk441rx::kPartialMinWidthMs;
    DecoderMs::nbm_fsk_partial_max_s = nbm::fsk441rx::kPartialMaxS;
    DecoderMs::nbm_fsk_accum = accum;
  }
}

class TestNbmFsk441Accum : public QObject
{
  Q_OBJECT

private:
  DecoderMs * d_ {nullptr};
  bool bench_ {false};

  // periodi con n ping deboli (durata dur, SNR snr) della stessa stazione
  QList<QList<Ping>> weakSet (int n, double dur, double snr, int count, unsigned seed)
  {
    QList<QList<Ping>> out;
    std::mt19937 rng (seed);
    std::uniform_real_distribution<double> u (1.0, 27.5);
    for (int i = 0; i < count; ++i)
      {
        QList<Ping> ps;
        for (int k = 0; k < n; ++k) ps << Ping {u (rng), dur, ampForSnr (snr)};
        out << ps;
      }
    return out;
  }

  Score run (QList<QList<Ping>> const& periods, unsigned seed0, bool qrm = false)
  {
    Score s;
    unsigned seed = seed0;
    for (auto const& ps : periods)
      {
        auto raw = period (ps, seed++, 30, qrm);
        auto const lines = decode (*d_, raw);
        ++s.periods;
        // messaggio completo: i due nominativi giusti nella stessa riga
        auto const full = [] (QString const& m) {return m.contains ("IC8TEM") && m.contains ("OH5K");};
        bool sf = false, af = false;
        for (auto const& l : lines) {if (full (l.msg)) {if (l.accum) af = true; else sf = true;}}
        if (sf) ++s.singleFull;
        if (sf || af) ++s.fullWithStar;
        bool single = false, accum = false;
        for (auto const& l : lines)
          {
            bool const genuine = longestGenuineRun (l.msg) >= 5;
            if (l.accum)
              {
                ++s.accumLines;
                if (genuine) accum = true; else ++s.accumFalse;
                if (bench_) qInfo ("  ★ %s %s", qPrintable (l.msg), genuine ? "(vera)" : "(FALSA)");
              }
            else
              {
                ++s.singleLines;
                if (longestGenuineRun (l.msg) >= 4) single = true;
              }
          }
        if (single) ++s.singleFound;
        if (accum) ++s.accumFound;
        if (accum && !single) ++s.accumOnly;
      }
    return s;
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
    DecoderMs::nbm_fsk_partial = false;
    DecoderMs::nbm_fsk_min_width_ms = nbm::fsk441rx::kMshvMinWidthMs;
    delete d_;
  }

  // probabilita' dalle energie dei toni: tono 0, 1, 2 -> indice 6 = '6'
  void charProbsFromTones ()
  {
    double const e0[4] {9, 1, 1, 1}, e1[4] {1, 9, 1, 1}, e2[4] {1, 1, 9, 1};
    auto const p = acc::charProbs (e0, e1, e2);
    double tot = 0;
    for (auto v : p) tot += v;
    QVERIFY (std::fabs (tot - 1.0) < 1e-5);
    int b = int (std::max_element (p.begin (), p.end ()) - p.begin ());
    QCOMPARE (acc::alphabet ()[b], '6');
  }

  // due pezzi dello stesso messaggio presi a fasi diverse si fondono nel messaggio intero
  void shiftedFragmentsMerge ()
  {
    std::string const msg = "IC8TEM OH5K 26 ";
    std::vector<acc::Fragment> f {frag (msg, 0, 11, 0.6f, 4.0, 10.0), frag (msg, 7, 14, 0.6f, 3.0, -5.0)};
    auto const r = acc::accumulate (f, acc::Constraint {}, {});
    QCOMPARE (int (r.size ()), 1);
    QCOMPARE (QString::fromStdString (r[0].text), QStringLiteral ("IC8TEM OH5K 26"));
    QCOMPARE (r[0].fragments, 2);
    QCOMPARE (r[0].period, 15);
    QVERIFY (r[0].df > -5.0 && r[0].df < 10.0);
    QCOMPARE (r[0].ms, 240);
  }

  // due stazioni a DF lontani: due gruppi, due righe
  void twoDfTwoGroups ()
  {
    std::string const a = "IC8TEM OH5K 26 ", b = "CQ DL5EAG ";
    std::vector<acc::Fragment> f {frag (a, 0, 11, 0.6f, 4.0, 0.0), frag (b, 3, 12, 0.6f, 4.0, 300.0),
                                  frag (a, 7, 14, 0.6f, 3.0, 20.0), frag (b, 0, 9, 0.6f, 3.0, 310.0)};
    auto const r = acc::accumulate (f, acc::Constraint {}, {});
    QCOMPARE (int (r.size ()), 2);
    QStringList texts;
    for (auto const& x : r) texts << QString::fromStdString (x.text);
    QVERIFY2 (texts.contains ("IC8TEM OH5K 26"), qPrintable (texts.join (" | ")));
    QVERIFY2 (texts.contains ("CQ DL5EAG"), qPrintable (texts.join (" | ")));
    // un pezzo solo per DF: niente somma
    std::vector<acc::Fragment> g {frag (a, 0, 11, 0.6f, 4.0, 0.0), frag (a, 7, 14, 0.6f, 3.0, 200.0)};
    QVERIFY (acc::accumulate (g, acc::Constraint {}, {}).empty ());
  }

  // il vincolo del QSO corregge un carattere incerto: al posto del «5» di OH5K i ping vedono un po' di piu' la «S»
  void constraintFixesUncertainChar ()
  {
    std::string const msg = "IC8TEM OH5K 26 ";
    std::vector<acc::Fragment> f {frag (msg, 0, 15, 0.7f, 4.0, 0.0), frag (msg, 5, 15, 0.7f, 3.0, 5.0)};
    for (auto& x : f)
      for (int j = 0; j < int (x.probs.size ()); ++j)
        if (msg[(j + (&x == &f[0] ? 0 : 5)) % msg.size ()] == '5')
          {
            x.probs[j].fill (0.4f / acc::kN);
            x.probs[j][acc::alphaIndex ('S')] += 0.32f;
            x.probs[j][acc::alphaIndex ('5')] += 0.28f;
          }
    auto const without = acc::accumulate (f, acc::Constraint {}, {});
    QCOMPARE (int (without.size ()), 1);
    QCOMPARE (QString::fromStdString (without[0].text), QStringLiteral ("IC8TEM OHSK 26"));   // senza nominativi: quello che si vede
    auto const c = acc::makeConstraint ("IC8TEM", "OH5K");
    QVERIFY (c.active);
    auto const with = acc::accumulate (f, c, {});
    QCOMPARE (int (with.size ()), 1);
    QCOMPARE (QString::fromStdString (with[0].text), QStringLiteral ("IC8TEM OH5K 26"));
    // un carattere forte contro il vincolo vince comunque
    for (auto& x : f)
      for (auto& p : x.probs)
        if (p[acc::alphaIndex ('5')] > 0.2f && p[acc::alphaIndex ('S')] > 0.2f)
          {
            p.fill (0.05f / acc::kN);
            p[acc::alphaIndex ('S')] += 0.95f;
          }
    auto const strong = acc::accumulate (f, c, {});
    QCOMPARE (int (strong.size ()), 1);
    QCOMPARE (QString::fromStdString (strong[0].text), QStringLiteral ("IC8TEM OHSK 26"));
  }

  // senza nominativi noti il vincolo non c'e'; con pezzi di rumore non esce niente, vincolo o no
  void noCallsNoInvention ()
  {
    QVERIFY (!acc::makeConstraint ("", "OH5K").active);
    QVERIFY (!acc::makeConstraint ("IC8TEM", " ").active);
    QVERIFY (!acc::makeConstraint ("IC8TEM", "IC8TEM").active);
    std::mt19937 rng (150);
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    auto const c = acc::makeConstraint ("IC8TEM", "OH5K");
    int lines = 0, linesC = 0;
    for (int trial = 0; trial < 300; ++trial)
      {
        std::vector<acc::Fragment> f;
        int const n = 2 + int (rng () % 6);
        for (int k = 0; k < n; ++k)
          {
            acc::Fragment x;
            int const len = 4 + int (rng () % 20);
            for (int j = 0; j < len; ++j)
              {
                // come i dit del rumore: energie dei 4 toni a caso (esponenziali)
                double e[3][4];
                for (auto& d : e) for (auto& v : d) v = -std::log (std::max (1e-6f, u (rng)));
                x.probs.push_back (acc::charProbs (e[0], e[1], e[2]));
              }
            x.weight = 1.5 + 2 * u (rng);
            x.df = 30 * u (rng);
            x.t = 30 * u (rng);
            f.push_back (x);
          }
        lines += int (acc::accumulate (f, acc::Constraint {}, {}).size ());
        linesC += int (acc::accumulate (f, c, {}).size ());
      }
    qInfo ("rumore puro, 300 prove: righe sommate %d senza vincolo, %d col vincolo", lines, linesC);
    QCOMPARE (lines, 0);
    QCOMPARE (linesC, 0);
  }

  // pezzi sovrapposti dello stesso ping (MSHV li stacca a 40 ms) non bastano: ci vogliono due ping diversi
  void samePingNotEnough ()
  {
    std::string const msg = "IC8TEM OH5K 26 ";
    std::vector<acc::Fragment> f {frag (msg, 0, 11, 0.6f, 4.0, 0.0), frag (msg, 7, 14, 0.6f, 3.0, 5.0)};
    f[1].t = f[0].t + 0.04;
    QVERIFY (acc::accumulate (f, acc::Constraint {}, {}).empty ());
    f[1].t = f[0].t + 1.0;
    QCOMPARE (int (acc::accumulate (f, acc::Constraint {}, {}).size ()), 1);
  }

  // una riga sommata che non aggiunge niente a quelle dei ping singoli non si mostra
  void nothingNewNotShown ()
  {
    std::string const msg = "IC8TEM OH5K 26 ";
    std::vector<acc::Fragment> f {frag (msg, 0, 11, 0.6f, 4.0, 0.0), frag (msg, 7, 14, 0.6f, 3.0, 5.0)};
    QVERIFY (acc::accumulate (f, acc::Constraint {}, {"26 IC8TEM OH5K 26 IC8"}).empty ());
    QCOMPARE (int (acc::accumulate (f, acc::Constraint {}, {"6 IC8TEM O"}).size ()), 1);
  }

  // decoder di MSHV: i ping forti singoli danno le stesse righe di prima e nessuna ★ in piu'
  void strongPingsUnchanged ()
  {
    auto const set = weakSet (1, 0.4, 12.0, 6, 1500);
    for (int i = 0; i < set.size (); ++i)
      {
        setup (*d_, false);
        auto raw = period (set[i], 1600 + i);
        auto const off = decode (*d_, raw);
        setup (*d_, true);
        auto const on = decode (*d_, raw);
        QStringList a, b;
        for (auto const& l : off) a << l.msg;
        for (auto const& l : on) if (!l.accum) b << l.msg;
        QCOMPARE (b, a);
        int accum = 0;
        for (auto const& l : on) if (l.accum) ++accum;
        QCOMPARE (accum, 0);
      }
  }

  // decoder di MSHV: piu' ping deboli nello stesso periodo -> righe ★ che i ping da soli non danno
  void weakPingsAccumulate ()
  {
    d_->nbmSetFskQso (QString {}, QString {});
    if (bench_)
      for (int n : {2, 3, 4})
        for (double dur : {0.10, 0.20, 0.30})
          for (double snr : {-2.0, 0.0, 2.0, 4.0})
            {
              setup (*d_, true);
              auto const s = run (weakSet (n, dur, snr, 12, 2000 + n * 100 + int (dur * 100) + int (snr * 3)), 3000);
              qInfo ("BANCO %d ping da %3.0f ms a %+2.0f dB: periodi con testo vero dai singoli %2d/%d, dalla ★ %2d (solo ★ %2d), righe ★ %2d (false %d); messaggio completo %2d -> %2d",
                     n, dur * 1000, snr, s.singleFound, s.periods, s.accumFound, s.accumOnly, s.accumLines, s.accumFalse, s.singleFull, s.fullWithStar);
            }
    setup (*d_, true);
    Score tot;
    for (double snr : {1.0, 2.0})
      {
        auto const s = run (weakSet (3, 0.2, snr, 15, 4100 + int (snr)), 4200 + int (snr));
        tot.periods += s.periods;
        tot.singleFull += s.singleFull;
        tot.fullWithStar += s.fullWithStar;
        tot.accumLines += s.accumLines;
        tot.accumFalse += s.accumFalse;
      }
    qInfo ("3 ping da 200 ms a +1 e +2 dB: periodi col messaggio completo (IC8TEM e OH5K in una riga) %d/%d dai ping singoli, "
           "%d con la ★; righe ★ %d (senza 5 caratteri giusti di fila %d)",
           tot.singleFull, tot.periods, tot.fullWithStar, tot.accumLines, tot.accumFalse);
    QVERIFY2 (tot.fullWithStar > tot.singleFull, "la somma deve dare messaggi completi che i ping singoli non danno");
    QVERIFY (tot.accumFalse * 10 <= tot.accumLines);
  }

  // diagnosi (NBM_FSK441_DIAG=1): i ping raccolti dal decoder in alcuni periodi deboli e la somma con soglie larghe
  void diagnose ()
  {
    if (!qEnvironmentVariableIsSet ("NBM_FSK441_DIAG")) QSKIP ("NBM_FSK441_DIAG non impostata");
    setup (*d_, true);
    // NBM_FSK441_DIAG=1: 40 periodi di rumore; altrimenti SNR = valore - 10 dB, 3 ping da 200 ms; NBM_FSK441_DIAG_N periodi
    int const dv = qEnvironmentVariableIntValue ("NBM_FSK441_DIAG");
    int const np = qEnvironmentVariableIsSet ("NBM_FSK441_DIAG_N") ? qEnvironmentVariableIntValue ("NBM_FSK441_DIAG_N") : 6;
    QList<QList<Ping>> set;
    if (dv == 1) for (int i = 0; i < np; ++i) set << QList<Ping> {};
    else set = weakSet (3, 0.2, dv - 10, np, 4100);
    bool const quiet = qEnvironmentVariableIsSet ("NBM_FSK441_DIAG_Q");
    if (!qEnvironmentVariableIsSet ("NBM_FSK441_DIAG_QSO")) d_->nbmSetFskQso (QString {}, QString {});
    else d_->nbmSetFskQso ("IC8TEM", qEnvironmentVariable ("NBM_FSK441_DIAG_QSO"));
    auto const cons = d_->nbm_fsk_qso_;
    unsigned seed = 4200;
    for (auto const& ps : set)
      {
        auto raw = period (ps, seed++);
        auto const lines = decode (*d_, raw);
        if (!quiet) qInfo ("periodo: ping veri %d, righe %d", int (ps.size ()), int (lines.size ()));
        for (auto const& l : lines) if (!quiet || l.accum) qInfo ("  riga%s: %s", l.accum ? " *" : "", qPrintable (l.msg));
        for (auto const& fr : d_->nbm_fsk_frags_)
          {
            std::string txt;
            double cs = 0;
            for (auto const& p : fr.probs)
              {
                int b = int (std::max_element (p.begin (), p.end ()) - p.begin ());
                txt += acc::alphabet ()[b];
                cs += p[b];
              }
            if (!quiet) qInfo ("  ping t=%.2f w=%.2f df=%.0f conf=%.2f [%s]", fr.t, fr.weight, fr.df, cs / fr.probs.size (), txt.c_str ());
          }
        acc::Params p;
        p.meanConfMin = 0;
        p.maxUncovered = 1;
        p.maxGarbage = 1;
        for (auto const& r : acc::accumulate (d_->nbm_fsk_frags_, cons, {}, p))
          qInfo ("  somma: [%s] P=%d pezzi=%d conf=%.2f", r.text.c_str (), r.period, r.fragments, r.meanConf);
      }
  }

  // decoder di MSHV: rumore puro, con e senza nominativi noti (il vincolo non deve inventare il DX)
  void noiseNoStar ()
  {
    QList<QList<Ping>> noise;
    for (int i = 0; i < 20; ++i) noise << QList<Ping> {};
    setup (*d_, true);
    d_->nbmSetFskQso (QString {}, QString {});
    int const before = DecoderMs::nbm_fsk_accum_stats[0];
    auto const a = run (noise, 900);
    auto const aq = run (noise, 950, true);
    d_->nbmSetFskQso ("IC8TEM", "OH5K");
    auto const b = run (noise, 900);
    auto const bq = run (noise, 950, true);
    d_->nbmSetFskQso (QString {}, QString {});
    qInfo ("rumore, 20+20 periodi da 30 s (gaussiano, con scintille e portanti): righe ★ %d+%d senza nominativi, %d+%d "
           "con IC8TEM/OH5K; ping raccolti per la somma %d", a.accumLines, aq.accumLines, b.accumLines, bq.accumLines,
           DecoderMs::nbm_fsk_accum_stats[0] - before);
    QCOMPARE (a.accumLines + aq.accumLines, 0);
    QCOMPARE (b.accumLines + bq.accumLines, 0);
  }

  // per la prova a vista (NBM_FSK441_WAV): con NBM_FSK441_ACCUM_WAV=<cartella> scrive tre periodi da 30 s a 12000 Hz
  // (nome aammgg_hhmmss come i WAV di NBMODES): 3 ping deboli, 1 ping forte, 4 ping deboli
  void writeDemoWavs ()
  {
    QString const dir = qEnvironmentVariable ("NBM_FSK441_ACCUM_WAV");
    if (dir.isEmpty ()) QSKIP ("NBM_FSK441_ACCUM_WAV non impostata");
    QList<QPair<QString, QList<Ping>>> const sets {
      {"261210_120000", {Ping {4.0, 0.2, ampForSnr (1.0)}, Ping {11.5, 0.2, ampForSnr (1.0)}, Ping {19.0, 0.25, ampForSnr (0.0)}}},
      {"261210_120030", {Ping {8.0, 0.5, ampForSnr (12.0)}}},
      {"261210_120100", {Ping {3.0, 0.15, ampForSnr (2.0)}, Ping {9.0, 0.2, ampForSnr (0.0)}, Ping {16.0, 0.2, ampForSnr (1.0)},
                           Ping {24.0, 0.15, ampForSnr (2.0)}}}};
    unsigned seed = 5150;
    for (auto const& st : sets)
      {
        auto const raw = period (st.second, seed++);
        int const n12 = int (raw.size () * 12000.0 / 11025.0);
        QByteArray pcm (n12 * 2, 0);
        auto * o = reinterpret_cast<short *> (pcm.data ());
        for (int i = 0; i < n12; ++i)
          {
            double const x = i * 11025.0 / 12000.0;
            int const k = int (x);
            double const fr = x - k;
            double const v = k + 1 < int (raw.size ()) ? raw[k] * (1 - fr) + raw[k + 1] * fr : raw[k];
            o[i] = short (std::max (-32767.0, std::min (32767.0, v)));
          }
        QFile f {dir + '/' + st.first + ".wav"};
        QVERIFY (f.open (QIODevice::WriteOnly));
        auto const u32 = [&] (quint32 v) {f.write (reinterpret_cast<char const *> (&v), 4);};
        auto const u16 = [&] (quint16 v) {f.write (reinterpret_cast<char const *> (&v), 2);};
        f.write ("RIFF"); u32 (36 + pcm.size ()); f.write ("WAVEfmt "); u32 (16); u16 (1); u16 (1); u32 (12000); u32 (24000);
        u16 (2); u16 (16); f.write ("data"); u32 (pcm.size ()); f.write (pcm);
        qInfo ("scritto %s", qPrintable (f.fileName ()));
      }
  }

  // CPU: la somma di un periodo pieno (24 ping, il massimo, in 3 gruppi di DF da 8) sul PC di sviluppo
  void timing ()
  {
    std::string const msg = "IC8TEM OH5K 26 ";
    std::mt19937 rng (7);
    std::vector<acc::Fragment> f;
    for (int k = 0; k < 24; ++k) f.push_back (frag (msg, int (rng () % 15), 46, 0.3f, 1.5 + k % 5, double (k % 3) * 100));
    auto const c = acc::makeConstraint ("IC8TEM", "OH5K");
    QElapsedTimer t;
    t.start ();
    int n = 0;
    for (int i = 0; i < 20; ++i) n += int (acc::accumulate (f, c, {}).size ());
    double const ms = t.nsecsElapsed () / 1e6 / 20;
    qInfo ("somma di 24 ping da 46 caratteri in 3 gruppi: %.2f ms per periodo (righe %d)", ms, n / 20);
    QVERIFY (ms < 200);
  }
};

QTEST_MAIN (TestNbmFsk441Accum)
#include "test_nbm_fsk441_accum.moc"
