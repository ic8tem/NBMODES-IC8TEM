// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 906, SOLO BANCO: soglia dei ping FSK441 secondo il rumore. Stessi periodi (rumore della banda di una radio, che respira
// di «fade» dB) con ogni soglia da -2 a +6: righe vere e false, e la misura del rumore usata dalla soglia «Auto».
// Uso: banco_fsk_soglia <fade dB> <ms> <dB> <n ping> <periodi> <seme> [banda Hz]   (n ping 0 = solo rumore)
#define main banco_fsk_main
#include "banco_fsk.cpp"
#undef main
#include "../../widgets/NbmFsk441Rx.hpp"
int main (int argc, char ** argv)
{
  qputenv ("QT_QPA_PLATFORM", "offscreen");
  QCoreApplication app (argc, argv);
  std::setvbuf (stdout, nullptr, _IONBF, 0);
  auto * d = new DecoderMs {""};
  d->setMode (2);
  DecoderMs::nbm_fsk_partial = true; DecoderMs::nbm_fsk_min_width_ms = 20; DecoderMs::nbm_fsk_partial_max_s = 0.12;
  DecoderMs::nbm_fsk_accum = false; DecoderMs::nbm_fsk_impulse_reject = true;
  auto const arg = [&] (int i, double v) {return argc > i ? atof (argv[i]) : v;};
  double const fade = arg (1, 0), ms = arg (2, 100), db = arg (3, 3); int const np = int (arg (4, 4)), per = int (arg (5, 10)), seme = int (arg (6, 1));
  double const banda = arg (7, 2700), sn = 300;
  int const N = 30 * 11025;
  std::mt19937 r (seme); std::normal_distribution<double> G (0, 1); std::uniform_real_distribution<double> U (0, 1);
  // passa banda 300..banda Hz, 101 prese
  std::vector<double> h (101); double hh = 0;
  for (int i = 0; i < 101; ++i)
    {
      double const k = i - 50, a = 2 * banda / 11025, b = 2 * 300.0 / 11025, w = 0.54 - 0.46 * std::cos (2 * M_PI * i / 100);
      h[i] = w * (k == 0 ? a - b : (std::sin (M_PI * a * k) - std::sin (M_PI * b * k)) / (M_PI * k)); hh += h[i] * h[i];
    }
  long vere[9] {}, false_[9] {}, letti[9] {}; long av = 0, af = 0, al = 0; std::vector<double> spread; std::map<int, int> scelte;
  for (int p = 0; p < per; ++p)
    {
      std::vector<double> w (N + 100), y (N);
      for (auto & v : w) v = G (r);
      // livello che respira: rumore gaussiano passa basso (circa 2 Hz), deviazione «fade» dB
      double lento = 0; double const a = std::exp (-2 * M_PI * 2 / 11025), g = std::sqrt (1 - a * a);
      for (int i = 0; i < N; ++i)
        {
          double s = 0; for (int k = 0; k < 101; ++k) s += h[k] * w[i + k];
          lento = a * lento + g * G (r);
          y[i] = sn * s / std::sqrt (hh) * std::pow (10, fade * lento / 20);
        }
      auto const ca = nominativo (r), cb = nominativo (r); auto const li = lista (ca, cb); std::string const m = li[r () % 4];
      double const A = sn * std::sqrt (2 * 2500.0 / (banda - 300)) * std::pow (10, db / 20), f0 = 200 * (U (r) - 0.5);
      for (int q = 0; q < np; ++q) metti (y, dit (d, m), int ((2 + (q + 0.6 * U (r)) * 26.0 / np) * 11025), int (ms * 11.025), A, f0, 0, r);
      std::vector<int> raw (N);
      for (int i = 0; i < N; ++i) raw[i] = int (std::max (-32000.0, std::min (32000.0, y[i])));
      double const sp = nbm::fsk441rx::noiseSpreadDb (raw.data (), N, 11025);
      int const autoT = nbm::fsk441rx::autoThreshold (sp);
      spread.push_back (sp); ++scelte[autoT];
      for (int s = -2; s <= 6; ++s)
        {
          d->SetDfSdb (s, 400);
          bool l = false; int v = 0, f = 0;
          for (auto const & x : mshvPeriodo (d, raw)) if (np && completo (x.msg, acc::detail::tokens (m))) {++v; l = true;} else ++f;
          vere[s + 2] += v; false_[s + 2] += f; letti[s + 2] += l;
          if (s == autoT) {av += v; af += f; al += l;}
        }
    }
  std::sort (spread.begin (), spread.end ());
  std::printf ("fade %g ms %g dB %g np %d periodi %d | respiro %.2f (%.2f..%.2f) | ", fade, ms, db, np, per, spread[per / 2], spread.front (), spread.back ());
  for (int i = 0; i < 9; ++i) std::printf ("%+d: %ld/%ld ", i - 2, vere[i], false_[i]);
  std::printf ("| Auto %ld/%ld, messaggi letti -1: %ld Auto: %ld | scelte", av, af, letti[1], al);
  for (auto const & x : scelte) std::printf (" %+d x%d", x.first, x.second);
  std::printf ("\n");
  return 0;
}
