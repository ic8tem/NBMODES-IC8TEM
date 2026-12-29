// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_MSK_SIGNAL_HPP
#define NBM_MSK_SIGNAL_HPP
// Voce 820: un flusso I/Q a 96 kHz con rumore e ping MSK144, coi dB di msk144sim (sul rumore in 2500 Hz)
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstring>
#include <random>
#include <string>
#include <vector>

extern "C" void genmsk_128_90_ (char const *, int * ichk, char * sent, int * tone, int * itype, size_t, size_t);

struct MskScene
{
  static int constexpr Fs = 96000;
  std::vector<std::complex<float>> x;
  std::mt19937_64 rng {820};

  explicit MskScene (double seconds)
    : x (std::size_t (seconds * Fs))
  {
    std::normal_distribution<float> g (0.f, float (std::sqrt (Fs / 2500.0 / 2)));
    for (auto& v : x) v = {g (rng), g (rng)};
  }

  // width: la durata del ping di msk144sim (sale e scende: t * exp (-t)); 0 = segnale fisso fino alla fine
  void add (double at, double hz, double db, double width, char const * text)
  {
    double const pi2 = 2 * std::acos (-1.0);
    char message[37], sent[37];
    int tone[144], check = 0, type = 1;
    std::memset (message, ' ', sizeof message);
    std::memcpy (message, text, std::strlen (text));
    genmsk_128_90_ (message, &check, sent, tone, &type, 37, 37);
    double const amp = std::pow (10.0, db / 20);
    double phase = 0.7;
    std::size_t const first = std::size_t (at * Fs);
    std::size_t const n = width > 0 ? std::min (x.size () - first, std::size_t (10 * width * Fs)) : x.size () - first;
    for (std::size_t i = 0; i < n; ++i)
      {
        double const t = width > 0 ? i / (Fs * width) : 1, a = width > 0 ? amp * 2.718 * t * std::exp (-t) : amp;
        x[first + i] += std::complex<float> (float (a * std::cos (phase)), float (a * std::sin (phase)));
        phase = std::fmod (phase + pi2 * (hz + (tone[i / 48 % 144] ? 500 : -500)) / Fs, pi2);
      }
  }
};

#endif
