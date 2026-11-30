// SPDX-License-Identifier: GPL-3.0-or-later
// N2 per i modi MS: periodo simulato a 11025 Hz con i generatori TX di MSHV (come il collaudo D5).
// Uso: nbm_ms_gen <modo> "<messaggio>" <ampiezza> <seme> <file.wav> [qrm]   (ampiezza 0 = solo rumore;
// qrm=1 aggiunge scintille, impulsi e portanti come i periodi di N1)
#include "nbm_ms_txgen.hpp"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <random>
#include <vector>

int main (int argc, char ** argv)
{
  if (argc < 6) return 2;
  int const mode = atoi (argv[1]);
  double const amp = atof (argv[3]);
  std::mt19937 rng (atoi (argv[4]));
  std::vector<float> w;
  int const n = nbm_ms_txgen (argv[2], mode, w);
  int const N = 15 * 11025;
  std::vector<short> raw (N);
  std::normal_distribution<double> g (0, 300);
  std::uniform_real_distribution<double> u (0.3, 13.5), tau (0.05, 0.8);
  // da 1 a 3 meteore con salita rapida e coda esponenziale
  double t0[3], ta[3];
  int const k = 1 + rng () % 3;
  for (int i = 0; i < k; ++i) {t0[i] = u (rng); ta[i] = tau (rng);}
  for (int i = 0; i < N; ++i)
    {
      double s = 0;
      if (amp > 0 && 4 * i + 3 < n) s = (w[4*i] + w[4*i+1] + w[4*i+2] + w[4*i+3]) / 4;
      double const t = i / 11025.0;
      double env = 0;
      for (int j = 0; j < k; ++j) if (t >= t0[j]) env += std::exp (-(t - t0[j]) / ta[j]);
      double const x = g (rng) + amp * env * s;
      raw[i] = short (std::max (-32767.0, std::min (32767.0, x)));
    }
  if (argc > 6 && atoi (argv[6]))
    {
      std::uniform_real_distribution<double> r01 (0, 1);
      std::vector<double> q (N, 0.);
      int const bursts = int (r01 (rng) * 5);
      for (int b = 0; b < bursts; ++b)          // scintille: gruppi di impulsi brevi e forti
        {
          double const tb = r01 (rng) * 14.5;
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
      if (r01 (rng) < 0.4)                        // portante
        {
          double const a0 = r01 (rng) * 10, a1 = std::min (15., a0 + 2 + r01 (rng) * 12);
          double const fr = 300 + 2400 * r01 (rng), amp = 300 * std::sqrt (2 * 0.42 * std::pow (10., (3 + 17 * r01 (rng)) / 10.));
          for (int i = int (a0 * 11025); i < int (a1 * 11025) && i < N; ++i) q[i] += amp * std::sin (2 * M_PI * fr * i / 11025.);
        }
      for (int i = 0; i < N; ++i) raw[i] = short (std::max (-32767.0, std::min (32767.0, raw[i] + q[i])));
    }
  FILE * f = std::fopen (argv[5], "wb");
  if (!f) return 1;
  auto w32 = [&] (unsigned v) {std::fwrite (&v, 4, 1, f);};
  auto w16 = [&] (unsigned short v) {std::fwrite (&v, 2, 1, f);};
  std::fwrite ("RIFF", 1, 4, f); w32 (36 + 2 * N); std::fwrite ("WAVEfmt ", 1, 8, f);
  w32 (16); w16 (1); w16 (1); w32 (11025); w32 (22050); w16 (2); w16 (16);
  std::fwrite ("data", 1, 4, f); w32 (2 * N); std::fwrite (raw.data (), 2, N, f);
  std::fclose (f);
  return 0;
}
