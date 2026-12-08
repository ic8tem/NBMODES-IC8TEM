// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 23 = #12): banco del riconoscitore MS a priori sui periodi di prova MS.
// FSK441 (o un altro modo a caratteri di MSHV): periodi simulati come nbm_ms_gen (1-3 meteore, rumore, a volte
// scintille e portanti) con messaggi IARU fra il mio nominativo e un DX preso a caso da CALL3.TXT, e periodi di solo
// rumore con disturbi; MSK144: i WAV dati con --msk (es. samples/MSK144) e periodi di solo rumore a 12 kHz.
// Ogni periodo passa dal decoder di MSHV (DecoderMs) e ogni riga dal riconoscitore (stessa logica del programma).
// Righe «vere» = periodo con un messaggio e testo che ne ripete almeno 3 caratteri di fila; «false» = periodi di solo
// rumore e righe di un periodo con messaggio che non gli somigliano. Stampa quante righe vere e false finiscono
// grigie, i pezzi completati giusti e sbagliati e il tempo del riconoscitore. Niente rete, finestre o radio.
// Uso: nbm_ms_priori_bench <CALL3.TXT> [periodi=120] [seme=1] [modo MSHV=2] [--msk file.wav ...]
#include "nbm_ms_txgen.hpp"
#include "HvDecoderMs/decoderms.h"
#include "widgets/NbmMsPriori.hpp"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QTimer>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

using namespace nbm;

namespace
{
  struct Stats
  {
    int t {0}, tDoubt {0}, tGuess {0}, guessOk {0}, guessBad {0};
    int f {0}, fDoubt {0}, fGuess {0};
  };

  QStringList decode (DecoderMs * d, std::vector<int>& raw, QString const& utc)
  {
    QStringList lines;
    QEventLoop loop;
    auto c1 = QObject::connect (d, &DecoderMs::EmitDecodetText, &loop, [&] (QStringList l, bool, bool) {lines << l.join (" | ");});
    auto c2 = QObject::connect (d, &DecoderMs::EmitDecode, &loop, [&] (bool busy, int) {
        if (!busy) QTimer::singleShot (50, &loop, &QEventLoop::quit);   // le ultime righe arrivano in coda
      });
    QTimer::singleShot (0, &loop, [&] {d->SetDecode (raw.data (), int (raw.size ()), utc, 0, 0, false, false, false);});
    QTimer::singleShot (15000, &loop, &QEventLoop::quit);
    loop.exec ();
    QObject::disconnect (c1);
    QObject::disconnect (c2);
    return lines;
  }

  // periodo simulato a 11025 Hz come nbm_ms_gen (tools/mshv_ms/ms_gen.cpp)
  std::vector<int> simulate (char const * msg, int mode, double amp, bool qrm, std::mt19937& rng)
  {
    std::vector<float> w;
    int const n = amp > 0 ? nbm_ms_txgen (msg, mode, w) : 0;
    int const N = 15 * 11025;
    std::vector<double> x (N);
    std::normal_distribution<double> g (0, 300);
    std::uniform_real_distribution<double> u (0.3, 13.5), tau (0.05, 0.8), r01 (0, 1);
    double t0[3], ta[3];
    int const k = 1 + int (rng () % 3);
    for (int i = 0; i < k; ++i) {t0[i] = u (rng); ta[i] = tau (rng);}
    for (int i = 0; i < N; ++i)
      {
        double s = 0;
        if (amp > 0 && 4 * i + 3 < n) s = (w[4*i] + w[4*i+1] + w[4*i+2] + w[4*i+3]) / 4;
        double const t = i / 11025.0;
        double env = 0;
        for (int j = 0; j < k; ++j) if (t >= t0[j]) env += std::exp (-(t - t0[j]) / ta[j]);
        x[i] = g (rng) + amp * env * s;
      }
    if (qrm)
      {
        int const bursts = int (r01 (rng) * 5);
        for (int b = 0; b < bursts; ++b)
          {
            double const tb = r01 (rng) * 14.5;
            int const nimp = 1 + int (r01 (rng) * 15);
            for (int i = 0; i < nimp; ++i)
              {
                int const j = int ((tb + i * (0.005 + 0.045 * r01 (rng))) * 11025);
                int const L = 10 + int (r01 (rng) * 40);
                double const a = 300 * (10 + 50 * r01 (rng)) * (r01 (rng) < 0.5 ? -1 : 1);
                double const w0 = 0.5 + 2 * r01 (rng);
                for (int m = 0; m < L && j + m < N; ++m) x[j + m] += a * std::exp (-m / 8.) * std::cos (m * w0);
              }
          }
        if (r01 (rng) < 0.4)
          {
            double const a0 = r01 (rng) * 10, a1 = std::min (15., a0 + 2 + r01 (rng) * 12);
            double const fr = 300 + 2400 * r01 (rng), am = 300 * std::sqrt (2 * 0.42 * std::pow (10., (3 + 17 * r01 (rng)) / 10.));
            for (int i = int (a0 * 11025); i < int (a1 * 11025) && i < N; ++i) x[i] += am * std::sin (2 * M_PI * fr * i / 11025.);
          }
      }
    std::vector<int> raw (N);
    for (int i = 0; i < N; ++i) raw[i] = int (std::max (-32767.0, std::min (32767.0, x[i])));
    return raw;
  }

  // il testo decodificato ripete almeno 3 caratteri di fila del messaggio trasmesso
  bool resembles (QString const& decoded, QString const& sent)
  {
    auto const d = decoded.toUpper ();
    for (auto const& tok : d.split (' ', Qt::SkipEmptyParts))
      for (int i = 0; i + 3 <= tok.size (); ++i)
        if (sent.contains (tok.mid (i, 3))) return true;
    return false;
  }

  QString pickCall (QByteArray const& blob, std::mt19937& rng)
  {
    for (int tries = 0; tries < 50; ++tries)
      {
        int p = int (rng () % quint32 (blob.size () - 1));
        int const a = blob.indexOf ('\n', p) + 1;
        int const b = blob.indexOf ('\n', a);
        if (a <= 0 || b <= a) continue;
        auto const c = QString::fromLatin1 (blob.mid (a, b - a));
        if (c.size () >= 4 && c.size () <= 6 && msLooksLikeCall (c)) return c;
      }
    return QStringLiteral ("DL5ABC");
  }

  void report (char const * what, Stats const& s)
  {
    std::printf ("%s: righe vere %d, grigie %d (%.1f%%), con pezzi completati %d (giusti %d, sbagliati %d)\n"
                 "%*s righe false %d, grigie %d (%.1f%%), con pezzi completati (tutti sbagliati) %d\n",
                 what, s.t, s.tDoubt, s.t ? 100.0 * s.tDoubt / s.t : 0.0, s.tGuess, s.guessOk, s.guessBad,
                 int (std::strlen (what)) + 1, "", s.f, s.fDoubt, s.f ? 100.0 * s.fDoubt / s.f : 0.0, s.fGuess);
  }
}

int main (int argc, char ** argv)
{
  QCoreApplication app (argc, argv);
  if (argc < 2)
    {
      std::fprintf (stderr, "uso: nbm_ms_priori_bench <CALL3.TXT> [periodi] [seme] [modo MSHV] [--msk file.wav ...]\n");
      return 2;
    }
  QStringList mskWavs;
  QStringList pos;
  for (int a = 1; a < argc; ++a)
    {
      if (QString {argv[a]} == "--msk") {for (++a; a < argc; ++a) mskWavs << QString::fromLocal8Bit (argv[a]); break;}
      pos << QString::fromLocal8Bit (argv[a]);
    }
  int const periods = pos.value (1, "120").toInt ();
  std::mt19937 rng (pos.value (2, "1").toUInt ());
  int const mode = pos.value (3, "2").toInt ();
  QString const myCall {"IC8TEM"};

  QFile f3 {pos[0]};
  if (!f3.open (QIODevice::ReadOnly)) {std::fprintf (stderr, "non leggo %s\n", argv[1]); return 1;}
  QElapsedTimer clock;
  clock.start ();
  auto const call3 = std::make_shared<MsCall3Index const> (MsCall3Index::fromText (f3.readAll ()));
  std::printf ("CALL3: %d nominativi indicizzati in %lld ms\n", call3->size (), clock.elapsed ());

  MsPrioriCore core;
  core.setMyCall (myCall);
  core.setCall3 (call3);
  auto * d = new DecoderMs {""};
  d->setMode (mode);

  char const * modeName = mode == 1 ? "JTMS" : mode == 2 ? "FSK441" : mode == 3 ? "FSK315" : mode == 4 ? "ISCAT-A"
    : mode == 5 ? "ISCAT-B" : mode == 6 ? "JT6M" : "?";
  Stats st;
  double judgeMs = 0, judgeMax = 0;
  int judged = 0;
  QStringList const templates {"%1 %2 26", "%2 %1 R26", "CQ %2", "%1 %2 RRR", "%1 %2 R27 R27"};
  for (int k = 0; k < periods; ++k)
    {
      bool const noise = k % 3 == 0;
      QString const dx = pickCall (call3->blob (), rng);
      bool const qso = !noise && rng () % 2;
      bool const psk = !noise && !qso && rng () % 4 == 0;
      QString msg = noise ? QString {} : templates[int (rng () % quint32 (templates.size ()))];
      msg.replace ("%1", myCall).replace ("%2", dx);
      double const amps[] {400, 800, 1500, 3000};
      double const amp = noise ? 0 : amps[rng () % 4];
      bool const qrm = noise || rng () % 3 == 0;
      auto raw = simulate (msg.toLatin1 ().constData (), mode, amp, qrm, rng);
      int const sec = k * 15;
      QString const utc = QString::asprintf ("%02d%02d%02d", 12 + sec / 3600, (sec / 60) % 60, sec % 60);
      core.setQsoCalls (qso ? QStringList {dx} : QStringList {});
      core.setPskActive (psk ? QSet<QString> {dx} : QSet<QString> {});
      for (auto const& l : decode (d, raw, utc))
        {
          auto const c = l.split (" | ");
          if (c.size () <= 6) continue;
          auto const text = c[6].trimmed ();
          if (text.isEmpty ()) continue;
          MsPrioriInput in;
          in.mode = modeName;
          in.utc = utc;
          in.message = text;
          in.snr = c[3].trimmed ().toInt ();
          QElapsedTimer jt;
          jt.start ();
          auto const v = core.judge (in, qint64 (sec) * 1000);
          double const ms = jt.nsecsElapsed () / 1e6;
          judgeMs += ms;
          judgeMax = std::max (judgeMax, ms);
          ++judged;
          bool const truth = !noise && resembles (text, msg);
          if (truth)
            {
              ++st.t;
              st.tDoubt += v.doubtful;
              if (!v.guesses.isEmpty ()) ++st.tGuess;
              for (auto const& g : v.guesses) (g.call == myCall || g.call == dx ? st.guessOk : st.guessBad) += 1;
            }
          else
            {
              ++st.f;
              st.fDoubt += v.doubtful;
              if (!v.guesses.isEmpty ()) ++st.fGuess;
            }
          std::printf ("%s %s %-5s %-6s %s | %s%s\n", utc.toLatin1 ().constData (), truth ? "VERA " : "FALSA",
                       v.doubtful ? "GRIGIA" : "", qso ? "QSO" : psk ? "PSK" : "", text.toLatin1 ().constData (),
                       v.mark ().toLatin1 ().constData (), noise ? "" : qPrintable (QStringLiteral ("  [inviato: %1]").arg (msg)));
        }
    }
  report (modeName, st);

  if (!mskWavs.isEmpty () || periods > 0)
    {
      // MSK144: WAV veri a 12 kHz (righe vere) e periodi di solo rumore con disturbi (righe false)
      Stats ms;
      d->setMode (0);
      int idx = 0;
      auto run = [&] (std::vector<int>& raw, bool truth) {
          int const sec = 3600 + 15 * idx++;
          QString const utc = QString::asprintf ("%02d%02d%02d", 12 + sec / 3600, (sec / 60) % 60, sec % 60);
          for (auto const& l : decode (d, raw, utc))
            {
              auto const c = l.split (" | ");
              if (c.size () <= 6) continue;
              auto const text = c[6].trimmed ();
              if (text.isEmpty ()) continue;
              MsPrioriInput in;
              in.mode = "MSK144";
              in.utc = utc;
              in.message = text;
              in.snr = c[3].trimmed ().toInt ();
              auto const v = core.judge (in, qint64 (sec) * 1000);
              (truth ? ms.t : ms.f) += 1;
              (truth ? ms.tDoubt : ms.fDoubt) += v.doubtful;
              std::printf ("MSK144 %s %s %-6s %s | %s (%s)\n", utc.toLatin1 ().constData (), truth ? "VERA " : "FALSA",
                           v.doubtful ? "GRIGIA" : "", text.toLatin1 ().constData (), v.mark ().toLatin1 ().constData (),
                           v.reason.toLatin1 ().constData ());
            }
        };
      core.setQsoCalls ({});
      core.setPskActive ({});
      for (auto const& w : mskWavs)
        {
          QFile f {w};
          if (!f.open (QIODevice::ReadOnly)) continue;
          QByteArray const b = f.readAll ().mid (44);
          std::vector<int> raw (size_t (b.size () / 2));
          auto const * s = reinterpret_cast<short const *> (b.constData ());
          for (size_t i = 0; i < raw.size (); ++i) raw[i] = s[i];
          run (raw, true);
        }
      int const noisePeriods = std::max (10, periods / 3);
      for (int k = 0; k < noisePeriods; ++k)
        {
          auto n11 = simulate ("", mode, 0, true, rng);   // rumore e disturbi a 11025 Hz, riportati a 12 kHz
          std::vector<int> raw (size_t (15 * 12000));
          for (size_t i = 0; i < raw.size (); ++i) raw[i] = n11[std::min (n11.size () - 1, size_t (i * 11025.0 / 12000.0))];
          run (raw, false);
        }
      report ("MSK144", ms);
    }
  std::printf ("riconoscitore: %d righe, %.2f ms in media, %.1f ms al massimo; apprese %d vere e %d non confermate\n",
               judged, judged ? judgeMs / judged : 0.0, judgeMax, core.learnedTrue (), core.learnedFalse ());
  for (auto fam : {MsFamily::Msk, MsFamily::Text})
    {
      std::printf ("pesi %s (%d aggiornamenti):", fam == MsFamily::Msk ? "MSK" : "TXT", core.gate ().updates (fam));
      for (double w : core.gate ().weights (fam)) std::printf (" %.2f", w);
      std::printf ("\n");
    }
  return 0;
}
