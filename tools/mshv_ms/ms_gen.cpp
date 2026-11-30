// SPDX-License-Identifier: GPL-3.0-or-later
// N2 per i modi MS: periodo simulato a 11025 Hz con i generatori TX di MSHV (come il collaudo D5).
// Uso: nbm_ms_gen <modo> "<messaggio>" <ampiezza> <seme> <file.wav>   (ampiezza 0 = solo rumore)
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
