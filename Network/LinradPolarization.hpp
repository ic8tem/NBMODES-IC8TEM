// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «sia in map65, sia in qmap deve partire un popup con la fonte scelta e
// l'assegnazione della polarizzazione» e «devi mantenere la compatibilità con linrad»): che cosa si fa dei pacchetti Linrad a
// due canali (userx_no 2 e -2), da qualunque programma arrivino. MAP65 li decodifica insieme: qui si scambiano, se il primo
// canale e' l'antenna verticale. QMAP ne decodifica uno: qui si sceglie quale, o la loro somma. I pacchetti a un canale
// passano come sono. Lo scelgono il popup (scrive) e il thread della rete (legge).
// Provato in tests/unit/network/test_nbm_linrad_polarization.cpp
#ifndef LINRAD_POLARIZATION_HPP
#define LINRAD_POLARIZATION_HPP

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

struct LinradPolarization
{
  enum Receive {First, Second, Plus45, Minus45};   // Minus45 = 135 gradi

  std::atomic<bool> swapped {false};               // MAP65: il primo canale e' l'antenna a 90 (o 135) gradi
  std::atomic<int> receive {First};                // QMAP

  static LinradPolarization& current ()
  {
    static LinradPolarization choice;
    return choice;
  }

  // frames: campioni di ognuno dei due canali
  static void swap (void * data, int nrx, int frames)
  {
    if (nrx == -2) swapPairs<float> (data, frames);
    else if (nrx == 2) swapPairs<std::int16_t> (data, frames);
  }

  // Da due canali a uno, sul posto; il risultato e' il numero di canali da dichiarare (1 o -1). A 45 gradi si divide per la
  // radice di due: il rumore resta quello di un'antenna
  static int toOne (void * data, int nrx, int frames, int receive)
  {
    if (nrx == -2)
      {
        one<float> (data, frames, receive);
        return -1;
      }
    if (nrx == 2)
      {
        one<std::int16_t> (data, frames, receive);
        return 1;
      }
    return nrx;
  }

private:
  template<typename T> static void swapPairs (void * data, int frames)
  {
    auto * at = static_cast<char *> (data);
    for (int i = 0; i < frames; ++i, at += 4 * sizeof (T))
      {
        T v[4];
        std::memcpy (v, at, sizeof v);
        T const w[4] {v[2], v[3], v[0], v[1]};
        std::memcpy (at, w, sizeof w);
      }
  }

  static float fit (float x, float) {return x;}
  static std::int16_t fit (float x, std::int16_t)
  {
    return static_cast<std::int16_t> (std::lround (std::max (-32768.f, std::min (32767.f, x))));
  }

  template<typename T> static void one (void * data, int frames, int receive)
  {
    auto * base = static_cast<char *> (data);
    float const half = 0.70710678f, sign = receive == Minus45 ? -half : half;
    for (int i = 0; i < frames; ++i)
      {
        T v[4], out[2];
        std::memcpy (v, base + i * 4 * sizeof (T), sizeof v);
        for (int k = 0; k < 2; ++k)
          out[k] = receive == First ? v[k] : receive == Second ? v[2 + k]
            : fit (half * float (v[k]) + sign * float (v[2 + k]), T {});
        std::memcpy (base + i * 2 * sizeof (T), out, sizeof out);   // mai oltre quello gia' letto
      }
  }
};

#endif
