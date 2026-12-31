// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 210): motore FSK441 «N» (widgets/NbmFsk441N). Segnali sintetici: FSK441 a fase continua
// (specifica K1JT 2001: 441 baud, toni 882/1323/1764/2205 Hz) generato a 12000 Hz come l'audio del programma, rumore
// gaussiano, ping a inviluppo rettangolare, impulsi di rumore a larga banda, portante fissa. Confronto col decoder
// FSK441 di MSHV (DecoderMs) sugli stessi periodi: righe di MSHV, righe N nuove (non doppioni) e righe false.
// Con NBM_FSK441N_BANCO=1 stampa la tabella completa; con NBM_FSK441N_WAV=<cartella> legge anche i WAV a 12000 Hz.
#include <QtTest>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QTimer>
#include <cmath>
#include <cstring>
#include <random>
#include <string>
#include <vector>
#include "widgets/NbmFsk441N.hpp"
#include "nbm_ms_txgen.hpp"
#include "HvDecoderMs/decoderms.h"
#undef I
#include "widgets/NbmFsk441Rx.hpp"
#include "lib/nbm_mscleaner.hpp"

using namespace nbm::fsk441n;

namespace
{
  int const kFsk441 = 2;
  std::string const kText = "IC8TEM OH5K 26";
  double const kSigma = 300.0;

  struct Ping {double t0; double dur; double snr; std::string text; double dfHz;};
  struct Imp {double t0; double dur; double amp;};

  std::vector<int> tonesOf (std::string const& msg)
  {
    std::vector<int> t;
    for (char c : msg + " ")
      {
        int nc = codeOf (c);
        if (nc < 0) nc = 0;
        t.push_back (nc / 16);
        t.push_back ((nc / 4) % 4);
        t.push_back (nc % 4);
      }
    return t;
  }

  // ampiezza del tono per un SNR (dB) in 2500 Hz col rumore di sigma kSigma a 12000 Hz
  double ampForSnr (double snrDb)
  {
    double const noise2500 = kSigma * kSigma * 2500.0 / 6000.0;
    return std::sqrt (2 * noise2500 * std::pow (10.0, snrDb / 10));
  }

  // periodo a 12000 Hz: rumore + ping FSK441 a fase continua (inizio a caso nel messaggio) + impulsi + portante
  std::vector<short> period (std::vector<Ping> const& ps, std::vector<Imp> const& im, unsigned seed, double secs = 30,
                             double carrierHz = 0, double carrierSnr = 0)
  {
    int const fs = 12000, N = int (secs * fs);
    std::vector<double> x (static_cast<size_t> (N));
    std::mt19937 rng (seed);
    std::normal_distribution<double> g (0, 1);
    for (auto& v : x) v = kSigma * g (rng);
    for (auto const& p : ps)
      {
        auto const tt = tonesOf (p.text);
        double const amp = ampForSnr (p.snr);
        double ph = 0;
        int const a = int (p.t0 * fs), b = std::min (N, int ((p.t0 + p.dur) * fs));
        double const sym0 = std::uniform_real_distribution<double> (0, 1000) (rng);
        for (int i = a; i < b; ++i)
          {
            double const t = (i - a) / double (fs);
            long const s = long (std::floor (sym0 + t * 441.0));
            int const tone = tt[size_t (s % long (tt.size ()))];
            ph += 2 * M_PI * (441.0 * (2 + tone) + p.dfHz) / fs;
            double const r = std::min (1.0, std::min ((i - a) / 36.0, (b - i) / 36.0));
            x[size_t (i)] += amp * r * std::sin (ph);
          }
      }
    for (auto const& m : im)
      {
        int const a = int (m.t0 * fs), b = std::min (N, int ((m.t0 + m.dur) * fs));
        for (int i = a; i < b; ++i) x[size_t (i)] += m.amp * kSigma * g (rng);
      }
    if (carrierHz > 0)
      for (int i = 0; i < N; ++i) x[size_t (i)] += ampForSnr (carrierSnr) * std::sin (2 * M_PI * carrierHz * i / fs);
    std::vector<short> out (static_cast<size_t> (N));
    for (int i = 0; i < N; ++i) out[size_t (i)] = short (std::max (-32767.0, std::min (32767.0, x[size_t (i)])));
    return out;
  }

  // pezzo giusto piu' lungo del messaggio ripetuto (testo vero se >= 4 caratteri di fila)
  int genuineRun (std::string const& line, std::string const& text)
  {
    std::string rep;
    for (int i = 0; i < 12; ++i) rep += text + " ";
    int best = 0;
    for (size_t i = 0; i < line.size (); ++i)
      for (size_t len = size_t (best) + 1; i + len <= line.size (); ++len)
        if (rep.find (line.substr (i, len)) != std::string::npos) best = int (len); else break;
    return best;
  }

  bool genuineAny (std::string const& line, std::vector<std::string> const& texts)
  {
    for (auto const& t : texts) if (genuineRun (line, t) >= 4) return true;
    return false;
  }

  // decoder FSK441 di MSHV sullo stesso audio (12000 -> 11025 Hz come nel programma, qui lineare)
  std::vector<MainLine> mshvDecode (DecoderMs& d, std::vector<short> const& x)
  {
    auto const y = resample12kTo11025 (x.data (), int (x.size ()));
    std::vector<int> raw (y.size ());
    for (size_t i = 0; i < y.size (); ++i) raw[i] = int (std::lround (y[i]));
    std::vector<MainLine> out;
    auto c = QObject::connect (&d, &DecoderMs::EmitDecodetText, [&] (QStringList l, bool, bool) {
        if (l.size () > 7) out.push_back ({l[1].toDouble (), l[2].toInt (), l[5].remove ('*').trimmed ().toInt (),
                                           l[6].trimmed ().toStdString ()});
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

  struct Score
  {
    int periods {0}, mshvLines {0}, mshvTrue {0}, mshvFalse {0}, nLines {0}, nNew {0}, nNewTrue {0}, nNewFalse {0};
    int mshvFound {0}, nFound {0}, bothFound {0};
  };
}

class TestNbmFsk441N : public QObject
{
  Q_OBJECT

private:
  DecoderMs * d_ {nullptr};
  bool bench_ {false};

  // un periodo: righe di MSHV e righe N nuove, vere o false rispetto ai testi trasmessi
  void score (Score& s, std::vector<short> const& x, std::vector<std::string> const& texts)
  {
    auto const m = mshvDecode (*d_, x);
    auto const n = decode (x.data (), int (x.size ()));
    ++s.periods;
    bool mOk = false, nOk = false;
    for (auto const& l : m)
      {
        ++s.mshvLines;
        if (genuineAny (l.text, texts)) {++s.mshvTrue; mOk = true;} else ++s.mshvFalse;
      }
    for (auto const& l : n)
      {
        ++s.nLines;
        if (genuineAny (l.text, texts)) nOk = true;
        if (duplicateOf (l, m)) continue;
        ++s.nNew;
        if (genuineAny (l.text, texts)) ++s.nNewTrue;
        else
          {
            ++s.nNewFalse;
            if (bench_) qInfo ("  N nuova falsa: [%s] conf %.2f ms %d", l.text.c_str (), l.conf, l.ms);
          }
      }
    s.mshvFound += mOk;
    s.nFound += nOk;
    s.bothFound += mOk || nOk;
  }

private Q_SLOTS:
  void initTestCase ()
  {
    DecoderMs::nbm_lazy_subdecoders = true;
    d_ = new DecoderMs {""};
    d_->setMode (kFsk441);
    // come nel programma (voce 110): soglia di serie, F Tol 400, testo parziale dei ping corti acceso
    d_->SetDfSdb (nbm::fsk441rx::kThresholdDefault, nbm::fsk441rx::kDfTolMax);
    DecoderMs::nbm_fsk_partial = true;
    DecoderMs::nbm_fsk_min_width_ms = nbm::fsk441rx::kPartialMinWidthMs;
    DecoderMs::nbm_fsk_partial_max_s = nbm::fsk441rx::kPartialMaxS;
    bench_ = qEnvironmentVariableIsSet ("NBM_FSK441N_BANCO");
  }

  void cleanupTestCase ()
  {
    DecoderMs::nbm_fsk_partial = false;
    delete d_;
  }

  void charset ()
  {
    QCOMPARE (charOf (0), ' ');
    QCOMPARE (charOf (17), 'A');
    QCOMPARE (charOf (43), '0');
    QCOMPARE (charOf (44), 'E');
    QCOMPARE (charOf (45), 'Z');
    QCOMPARE (charOf (48), '\0');
    for (char c : std::string {"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/ ?."}) QCOMPARE (charOf (codeOf (c)), c);
    // il tono 3 non inizia mai un carattere (nc <= 47 -> prima cifra in base 4 al massimo 2)
    for (char c : std::string {"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/ "}) QVERIFY (codeOf (c) / 16 <= 2);
  }

  void textRules ()
  {
    QCOMPARE (cleanText ("  IC8TEM   OH5K 26  "), std::string {"IC8TEM OH5K 26"});
    QVERIFY (plausibleText ("IC8TEM OH5K 26"));
    QVERIFY (plausibleText ("TEM OH5K 2"));
    QVERIFY (plausibleText ("R26 R26"));
    QVERIFY (plausibleText ("K 26 IC"));
    QVERIFY (!plausibleText ("E**"));
    QVERIFY (!plausibleText ("Q !3GL*"));
    QVERIFY (!plausibleText ("$#?/ .,"));
    QVERIFY (!plausibleText ("EP"));
    QVERIFY (sameText ("IC8TEM OH5K 26", "IC8TEM  OH5K 26"));
    QVERIFY (sameText ("XK 26 IC8TEM O", "26 IC8TEM OH5K"));
    QVERIFY (!sameText ("OH5K", "IC8T"));
    Line n;
    n.t = 5.0; n.ms = 290; n.df = 40; n.text = "K 26 IC8TEM OH5K";
    QVERIFY (duplicateOf (n, {{5.02, 300, 45, "26 IC8TEM OH5K 26 I"}}));
    QVERIFY (!duplicateOf (n, {{12.0, 300, 45, "26 IC8TEM OH5K 26 I"}}));   // altro ping
    QVERIFY (!duplicateOf (n, {{5.02, 300, 300, "26 IC8TEM OH5K 26 I"}}));  // altra stazione (DF)
    QVERIFY (!duplicateOf (n, {{5.02, 300, 45, "Q8 $X"}}));                 // stesso ping letto diverso: si mostra
    // revisione: il mio nominativo in comune non basta, la riga N piu' completa si mostra
    n.text = "IC8TEM IK0ABC 26";
    QVERIFY (!duplicateOf (n, {{5.02, 300, 45, "IC8TEM"}}));
    n.text = "IC8TEM";
    QVERIFY (duplicateOf (n, {{5.02, 300, 45, "IC8TEM IK0ABC 26"}}));
    // 11/12, prova a vista (periodo 120300): nel programma il DF di MSHV non e' noto, contano tempo e testo
    n.t = 27.1; n.ms = 520; n.df = 0; n.text = "RR RRR RRR RRR RRR RRR RRR RRR RRR RRR RRR RRR";
    QVERIFY (duplicateOf (n, {{27.1, 1140, kUnknownDf, "YHVJA #RR RRR RRR RRR RRR RRR RRR RRR RRR RRR"}}));
    QVERIFY (!duplicateOf (n, {{12.0, 1140, kUnknownDf, "YHVJA #RR RRR RRR RRR RRR RRR RRR RRR RRR RRR"}}));
  }

  void strongPing ()
  {
    auto const x = period ({{5.0, 0.3, 10, kText, 37}}, {}, 1);
    Stats st;
    auto const l = decode (x.data (), int (x.size ()), Params {}, &st);
    QCOMPARE (int (l.size ()), 1);
    QVERIFY2 (genuineRun (l[0].text, kText) >= 14, l[0].text.c_str ());
    QVERIFY (std::abs (l[0].df - 37) <= 25);
    QVERIFY (std::fabs (l[0].t - 5.0) < 0.05);
    QVERIFY (l[0].ms >= 250 && l[0].ms <= 330);
    QVERIFY (l[0].conf > 0.9);
  }

  // due ping uno dopo l'altro (250 ms fra gli inizi, DF diversi): due righe giuste, non una mescolata
  void twoPingsInARow ()
  {
    auto const x = period ({{4.0, 0.2, 6, kText, 0}, {4.25, 0.2, 6, "OH5K IC8TEM R26", 120}}, {}, 9);
    auto const l = decode (x.data (), int (x.size ()));
    QCOMPARE (int (l.size ()), 2);
    QVERIFY2 (genuineRun (l[0].text, kText) >= 8, l[0].text.c_str ());
    QVERIFY2 (genuineRun (l[1].text, "OH5K IC8TEM R26") >= 8, l[1].text.c_str ());
  }

  // due stazioni una dopo l'altra: la seconda trasmette di continuo da 12 a 30 s (oltre meta' periodo, la mediana di
  // MSHV sta sul suo segnale); il ping debole dell'altra nella parte quieta. Il rumore del blocco piu' silenzioso lo trova
  void twoStations ()
  {
    Score s;
    int nOnly = 0;
    for (int k = 0; k < 6; ++k)
      {
        std::vector<Ping> ps {{3.0 + k, 0.25, 2, kText, -50}, {12.0, 18.0, 6, "DL5EAG IK0NHT 26", 150}};
        auto const x = period (ps, {}, 300 + unsigned (k));
        auto const m = mshvDecode (*d_, x);
        auto const n = decode (x.data (), int (x.size ()));
        bool mOk = false, nOk = false;
        for (auto const& l : m) if (l.t < 11 && genuineRun (l.text, kText) >= 4) mOk = true;
        for (auto const& l : n) if (l.t < 11 && genuineRun (l.text, kText) >= 4) nOk = true;
        if (nOk && !mOk) ++nOnly;
        s.mshvFound += mOk;
        s.nFound += nOk;
      }
    qInfo ("due stazioni, ping debole nella parte quieta: MSHV %d/6, N %d/6, solo N %d", s.mshvFound, s.nFound, nOnly);
    QVERIFY (s.nFound >= 5);
  }

  // voce 907: ZAP e NB2 anche in FSK441. Con una portante forte o con impulsi le righe vere aumentano; senza disturbi non
  // se ne perdono (i 4 toni non devono passare per portanti)
  void cleaningHelpsAndDoesNoHarm ()
  {
    struct Case {char const * name; double carrier; double snr; bool imp;};
    for (Case const c : {Case {"pulito", 0, 0, false}, Case {"portante", 1530, 6, false}, Case {"impulsi", 0, 0, true}})
      {
        Score a, b;
        for (int k = 0; k < 8; ++k)
          {
            std::vector<Ping> ps;
            for (int i = 0; i < 3; ++i) ps.push_back ({6.0 + 7 * i + 0.3 * k, k % 4 == 3 ? 1.2 : 0.25, 3, kText, 40.0 * (k - 4)});
            std::vector<Imp> im;
            if (c.imp) for (int i = 0; i < 60; ++i) im.push_back ({1.0 + 0.47 * i, 0.003, 25});
            auto const x = period (ps, im, 9070 + unsigned (k), 30, c.carrier, c.snr);
            auto y = x;
            nbm_mscleaner_process_once (x.data (), y.data (), int (x.size ()), 1, 1);
            score (a, x, {kText});
            score (b, y, {kText});
          }
        qInfo ("%s: vere %d -> %d, false %d -> %d", c.name, a.mshvTrue + a.nNewTrue, b.mshvTrue + b.nNewTrue,
               a.mshvFalse + a.nNewFalse, b.mshvFalse + b.nNewFalse);
        if (c.carrier > 0 || c.imp) QVERIFY (b.mshvTrue + b.nNewTrue > a.mshvTrue + a.nNewTrue);
        else QVERIFY (b.mshvTrue + b.nNewTrue >= a.mshvTrue + a.nNewTrue - 1);
      }
  }

  // R26/R27/RRR/73 a tono singolo (controllo prima della ricerca completa)
  void shorthand ()
  {
    // ping a tono singolo: 1764 Hz = RRR
    int const fs = 12000;
    auto x = period ({}, {}, 77);
    for (int i = 0; i < int (0.2 * fs); ++i)
      x[size_t (8 * fs + i)] = short (x[size_t (8 * fs + i)] + ampForSnr (8) * std::sin (2 * M_PI * 1764.0 * i / fs));
    auto const l = decode (x.data (), int (x.size ()));
    QCOMPARE (int (l.size ()), 1);
    QCOMPARE (l[0].text, std::string {"RRR"});
    QVERIFY (l[0].shorthand);
  }

  // revisione: tono singolo spostato in frequenza = tono nominale piu' vicino (prima R27 a +150 Hz poteva uscire RRR)
  void shorthandWithDf ()
  {
    int const fs = 12000;
    struct C {double hz; char const * text; int df;};
    for (C const c : {C {1323.0 + 150, "R27", 150}, C {882.0 + 100, "R26", 100}, C {2205.0 - 180, "73", -180}})
      {
        auto x = period ({}, {}, 78);
        for (int i = 0; i < int (0.2 * fs); ++i)
          x[size_t (8 * fs + i)] = short (x[size_t (8 * fs + i)] + ampForSnr (8) * std::sin (2 * M_PI * c.hz * i / fs));
        auto const l = decode (x.data (), int (x.size ()));
        QCOMPARE (int (l.size ()), 1);
        QCOMPARE (l[0].text, std::string {c.text});
        QVERIFY2 (std::abs (l[0].df - c.df) <= 25, std::to_string (l[0].df).c_str ());
      }
  }

  // revisione: una portante di 5 s («Tune») e un CW nella banda non sono R26/R27/RRR/73
  void tuneAndCw ()
  {
    int const fs = 12000;
    {
      auto x = period ({}, {}, 79);
      for (int i = 0; i < 5 * fs; ++i)
        x[size_t (10 * fs + i)] = short (x[size_t (10 * fs + i)] + ampForSnr (10) * std::sin (2 * M_PI * 1323.0 * i / fs));
      Stats st;
      auto const l = decode (x.data (), int (x.size ()), Params {}, &st);
      for (auto const& e : l) qInfo ("tune: [%s] %d ms", e.text.c_str (), e.ms);
      QCOMPARE (int (l.size ()), 0);
    }
    {
      // CW a 20 parole al minuto: punto 60 ms, linea 180 ms, pause 60 ms, per 12 s
      auto x = period ({}, {}, 80);
      std::mt19937 rng (3);
      int i = 6 * fs;
      while (i < 18 * fs)
        {
          int const on = (rng () % 2 ? 180 : 60) * fs / 1000, off = (rng () % 3 ? 60 : 180) * fs / 1000;
          for (int j = 0; j < on; ++j) x[size_t (i + j)] = short (x[size_t (i + j)] + ampForSnr (10) * std::sin (2 * M_PI * 1764.0 * j / fs));
          i += on + off;
        }
      Stats st;
      auto const l = decode (x.data (), int (x.size ()), Params {}, &st);
      for (auto const& e : l) qInfo ("cw: [%s] %d ms", e.text.c_str (), e.ms);
      QCOMPARE (int (l.size ()), 0);
    }
  }

  // rumore, impulsi a larga banda (termostato, M1GEO) e portante fissa: nessuna riga
  void noiseImpulsesCarrier ()
  {
    int lines = 0;
    Stats tot;
    for (int k = 0; k < 40; ++k)
      {
        std::vector<Imp> im;
        std::mt19937 rng (77 + unsigned (k));
        std::uniform_real_distribution<double> u (1, 28), ud (0.005, 0.06), ua (3, 30);
        if (k % 2) for (int j = 0; j < 10; ++j) im.push_back ({u (rng), ud (rng), ua (rng)});
        auto const x = period ({}, im, 500 + unsigned (k), 30, k % 4 == 2 ? 1500.0 : 0.0, 10);
        Stats st;
        auto const l = decode (x.data (), int (x.size ()), Params {}, &st);
        lines += int (l.size ());
        tot.runs += st.runs;
        tot.impulses += st.impulses;
        tot.lowConf += st.lowConf;
        tot.implausible += st.implausible;
        for (auto const& e : l) qInfo ("riga falsa: [%s] conf %.2f", e.text.c_str (), e.conf);
      }
    qInfo ("40 periodi di rumore (20 con 10 impulsi, 10 con portante): corse %d, impulsi scartati %d, simboli incerti %d, "
           "testo senza senso %d, righe %d", tot.runs, tot.impulses, tot.lowConf, tot.implausible, lines);
    QCOMPARE (lines, 0);
  }

  // audio del generatore TX di MSHV (44100 Hz, un campione su 4 -> 11025 Hz)
  void mshvGenerator ()
  {
    std::vector<float> w;
    nbm_ms_txgen (kText.c_str (), kFsk441, w);
    QVERIFY (w.size () > 44100);
    int const n = 30 * 11025;
    std::vector<float> y (size_t (n), 0.f);
    std::mt19937 rng (5);
    std::normal_distribution<double> g (0, kSigma);
    for (int i = 0; i < n; ++i)
      {
        double s = 0;
        double const t = i / 11025.0;
        if (t >= 10 && t < 10.3 && 4 * i + 3 < int (w.size ())) s = ampForSnr (8) * (w[size_t (4 * i)] + w[size_t (4 * i + 1)] + w[size_t (4 * i + 2)] + w[size_t (4 * i + 3)]) / 4;
        y[size_t (i)] = float (g (rng) + s);
      }
    auto const l = decode11025 (y.data (), n);
    QCOMPARE (int (l.size ()), 1);
    QVERIFY2 (genuineRun (l[0].text, kText) >= 10, l[0].text.c_str ());
  }

  // confronto col decoder di MSHV su ping singoli a SNR e durate diverse
  void compareWithMshv ()
  {
    Score tot;
    int const reps = bench_ ? 20 : 6;
    for (double snr : {-2.0, 0.0, 2.0, 4.0, 8.0})
      for (double dur : {0.05, 0.1, 0.3})
        {
          Score s;
          std::mt19937 rng (unsigned (snr * 100 + 1000 + dur * 1000));
          std::uniform_real_distribution<double> u (2, 26), udf (-300, 300);
          for (int k = 0; k < reps; ++k)
            score (s, period ({{u (rng), dur, snr, kText, udf (rng)}}, {}, 2000 + unsigned (k)), {kText});
          if (bench_)
            qInfo ("SNR %+3.0f %3.0f ms: trovati MSHV %2d N %2d insieme %2d /%d | righe MSHV %2d (false %d) | N nuove %2d "
                   "(vere %d, false %d)", snr, dur * 1000, s.mshvFound, s.nFound, s.bothFound, reps, s.mshvLines,
                   s.mshvFalse, s.nNew, s.nNewTrue, s.nNewFalse);
          tot.periods += s.periods; tot.mshvLines += s.mshvLines; tot.mshvTrue += s.mshvTrue; tot.mshvFalse += s.mshvFalse;
          tot.nLines += s.nLines; tot.nNew += s.nNew; tot.nNewTrue += s.nNewTrue; tot.nNewFalse += s.nNewFalse;
          tot.mshvFound += s.mshvFound; tot.nFound += s.nFound; tot.bothFound += s.bothFound;
        }
    qInfo ("ping singoli, %d periodi: trovati MSHV %d, N %d, insieme %d | righe MSHV %d (false %d) | righe N %d, nuove %d "
           "(vere %d, false %d)", tot.periods, tot.mshvFound, tot.nFound, tot.bothFound, tot.mshvLines, tot.mshvFalse,
           tot.nLines, tot.nNew, tot.nNewTrue, tot.nNewFalse);
    QVERIFY (tot.bothFound >= tot.mshvFound);
    QVERIFY (tot.nNewTrue > 0);
    QVERIFY (tot.nNewFalse * 4 <= tot.nNewTrue + 4);   // le nuove false restano poche rispetto alle vere
  }

  // WAV a 12000 Hz di una cartella (NBM_FSK441N_WAV): righe di MSHV, righe N, nuove
  void wavFolder ()
  {
    QString const dir = qEnvironmentVariable ("NBM_FSK441N_WAV");
    if (dir.isEmpty ()) QSKIP ("NBM_FSK441N_WAV non impostata");
    int mshv = 0, nl = 0, nn = 0, mshvClick = 0, nClick = 0, impM = 0, impN = 0;
    for (auto const& fi : QDir {dir}.entryInfoList ({"*.wav"}, QDir::Files, QDir::Name))
      {
        QFile f {fi.absoluteFilePath ()};
        if (!f.open (QIODevice::ReadOnly)) continue;
        auto const data = f.readAll ();
        int const off = data.indexOf ("data") + 8;
        if (off < 8) continue;
        std::vector<short> x (size_t ((data.size () - off) / 2));
        std::memcpy (x.data (), data.constData () + off, x.size () * 2);
        auto const m = mshvDecode (*d_, x);
        auto const n = decode (x.data (), int (x.size ()));
        mshv += int (m.size ());
        nl += int (n.size ());
        // voce 210: le stesse righe con lo scarto degli impulsi acceso (MSHV e N)
        {
          DecoderMs::nbm_fsk_impulse_reject = true;
          int const before = DecoderMs::nbm_fsk_impulses;
          auto const m2 = mshvDecode (*d_, x);
          DecoderMs::nbm_fsk_impulse_reject = false;
          Params p;
          p.impulseReject = true;
          Stats st;
          auto const n2 = decode (x.data (), int (x.size ()), p, &st);
          mshvClick += int (m2.size ());
          nClick += int (n2.size ());
          impM += DecoderMs::nbm_fsk_impulses - before;
          impN += int (st.clicks.size ());
          for (auto const& l : m)
            {
              bool kept = false;
              for (auto const& l2 : m2) if (l2.text == l.text && std::fabs (l2.t - l.t) < 0.05) kept = true;
              if (!kept) qInfo ("%s MSHV tolta dallo scarto impulsi: t %.1f %d ms [%s]", qPrintable (fi.fileName ()), l.t, l.ms, l.text.c_str ());
            }
          for (auto const& l : n)
            {
              bool kept = false;
              for (auto const& l2 : n2) if (l2.text == l.text && std::fabs (l2.t - l.t) < 0.05) kept = true;
              if (!kept) qInfo ("%s N tolta dallo scarto impulsi: t %.1f %d ms [%s]", qPrintable (fi.fileName ()), l.t, l.ms, l.text.c_str ());
            }
        }
        for (auto const& l : m) qInfo ("%s MSHV  t %.1f %d ms DF %d [%s]", qPrintable (fi.fileName ()), l.t, l.ms, l.df, l.text.c_str ());
        for (auto const& l : n)
          {
            bool const dup = duplicateOf (l, m);
            nn += !dup;
            qInfo ("%s N%s t %.1f %d ms DF %d conf %.2f [%s]", qPrintable (fi.fileName ()), dup ? " (doppione)" : " (N)  ",
                   l.t, l.ms, l.df, l.conf, l.text.c_str ());
          }
      }
    qInfo ("WAV: righe MSHV %d, righe N %d, nuove (N) %d", mshv, nl, nn);
    qInfo ("WAV con lo scarto impulsi: righe MSHV %d (impulsi scartati %d), righe N %d (impulsi scartati %d)", mshvClick, impM, nClick, impN);
  }

  // IC8TEM-Claude (11/12, voce 210, IC8TEM: «idea interessante, manda a compilare»): scarto degli impulsi corti a larga
  // banda (lib/nbm_impulse_reject.hpp) nei due motori, spento e acceso sugli stessi periodi: righe false tolte e righe
  // vere perse (devono essere 0). Periodi con 10 impulsi da 2-25 ms e periodi con un ping vero (anche con impulsi)
  void impulseRejectBothEngines ()
  {
    struct Count {int mTrue = 0, mFalse = 0, nTrue = 0, nFalse = 0, nClicks = 0, mClicks = 0;};
    Count off, on;
    int lostM = 0, lostN = 0;
    int const reps = bench_ ? 40 : 12;
    for (int k = 0; k < reps; ++k)
      {
        std::mt19937 rng (900 + unsigned (k));
        std::uniform_real_distribution<double> u (1, 28), ud (0.002, 0.025), ua (5, 40), up (2, 26), udf (-300, 300);
        std::vector<Imp> im;
        for (int j = 0; j < 10; ++j) im.push_back ({u (rng), ud (rng), ua (rng)});
        std::vector<Ping> ps;
        double const snrs[] = {0, 4, 10, 20};
        double const durs[] = {0.03, 0.06, 0.15, 0.4};
        if (k % 3) ps.push_back ({up (rng), durs[k % 4], snrs[(k / 4) % 4], kText, udf (rng)});
        auto const x = period (ps, k % 3 == 1 ? std::vector<Imp> {} : im, 3000 + unsigned (k));
        for (int pass = 0; pass < 2; ++pass)
          {
            Count& c = pass ? on : off;
            DecoderMs::nbm_fsk_impulse_reject = pass == 1;
            int const before = DecoderMs::nbm_fsk_impulses;
            auto const m = mshvDecode (*d_, x);
            c.mClicks += DecoderMs::nbm_fsk_impulses - before;
            Params p;
            p.impulseReject = pass == 1;
            Stats st;
            auto const n = decode (x.data (), int (x.size ()), p, &st);
            c.nClicks += int (st.clicks.size ());
            int mt = 0, nt = 0;
            for (auto const& l : m) (genuineRun (l.text, kText) >= 4 ? (++c.mTrue, ++mt) : ++c.mFalse);
            for (auto const& l : n) (genuineRun (l.text, kText) >= 4 ? (++c.nTrue, ++nt) : ++c.nFalse);
            if (pass == 0) {lostM += mt; lostN += nt;}
            else {lostM -= mt; lostN -= nt;}
          }
      }
    DecoderMs::nbm_fsk_impulse_reject = false;
    qInfo ("impulsi, %d periodi | MSHV spento: righe vere %d false %d | acceso: vere %d false %d, impulsi scartati %d",
           reps, off.mTrue, off.mFalse, on.mTrue, on.mFalse, on.mClicks);
    qInfo ("impulsi, %d periodi | N spento: righe vere %d false %d | acceso: vere %d false %d, impulsi scartati %d",
           reps, off.nTrue, off.nFalse, on.nTrue, on.nFalse, on.nClicks);
    QCOMPARE (on.mTrue, off.mTrue);   // nessun ping vero perso
    QCOMPARE (on.nTrue, off.nTrue);
    QVERIFY (on.mFalse <= off.mFalse);
    QVERIFY (on.nFalse <= off.nFalse);
    QCOMPARE (lostM, 0);
    QCOMPARE (lostN, 0);
  }

  // costo: un periodo da 30 s (PC di sviluppo; sui PC vecchi circa 3-4 volte)
  void timing ()
  {
    auto const x = period ({{5.0, 0.3, 10, kText, 37}, {15.0, 1.0, 4, kText, -100}}, {{20, 0.02, 20}}, 3);
    QElapsedTimer t;
    t.start ();
    int const reps = 10;
    for (int i = 0; i < reps; ++i) decode (x.data (), int (x.size ()));
    double const ms = t.nsecsElapsed () / 1e6 / reps;
    qInfo ("motore N: %.1f ms per periodo da 30 s", ms);
    QVERIFY (ms < 300);
  }
};

QTEST_MAIN (TestNbmFsk441N)
#include "test_nbm_fsk441n.moc"
