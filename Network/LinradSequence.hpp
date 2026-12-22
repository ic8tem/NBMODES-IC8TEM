// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): pacchetti persi nella
// ricezione dalla rete di MAP65 e QMAP. I due programmi mettono i campioni uno in fila all'altro: un pacchetto perso
// (PC lento, antivirus, Wi-Fi) spostava tutto il resto del minuto e la decodifica saltava. Il numero di blocco di Linrad
// dice quanti ne mancano: al loro posto va silenzio, e i tempi restano giusti. Chi manda sempre lo stesso numero, o numeri
// a caso, non viene toccato: la numerazione si usa solo dopo averla vista andare avanti di uno per volta.
#ifndef LINRAD_SEQUENCE_HPP
#define LINRAD_SEQUENCE_HPP

#include <algorithm>
#include <cstdint>

class LinradSequence
{
public:
  // memoria del socket: 2 MB, circa 2,5 s a 96 kHz (prima 0,18 s: bastava una pausa del PC)
  static constexpr int SocketBytes {2000000};

  void reset () noexcept {known_ = false; run_ = refused_ = 0;}

  // pacchetti mancanti prima di questo; -1 = pacchetto ripetuto o arrivato in ritardo, da ignorare
  int missing (std::uint16_t block) noexcept
  {
    std::uint16_t const step = std::uint16_t (block - last_);
    if (known_ && run_ >= Trust && (step == 0 || step > 65536 - Late))
      {
        if (++refused_ <= Late) return -1;
        reset ();                               // rifiutati tutti per un secondo: adesso manda un altro programma
      }
    refused_ = 0;
    if (!known_)
      {
        known_ = true;
        last_ = block;
        return 0;
      }
    if (step == 1)
      {
        if (run_ < Trust) ++run_;
        last_ = block;
        return 0;
      }
    if (run_ < Trust)
      {
        run_ = 0;
        last_ = block;
        return 0;
      }
    last_ = block;
    return step - 1;
  }

  // Il pacchetto e' piu' avanti dell'orologio: con il programma fermo a cavallo del minuto in coda c'e' ancora la fine di
  // quello prima, e messa all'inizio del nuovo lo sposterebbe tutto. Si salta (il numero di blocco e' gia' contato).
  static bool early (long long msOfPeriod, double rate, int k) noexcept
  {
    return k > (double (msOfPeriod) + 250.0) * rate / 1000.0;
  }

  // Quanti pacchetti di silenzio mettere davvero: mai oltre l'ora dell'orologio (il programma che trasmette puo' essere
  // ripartito con altri numeri, o il buco puo' essere a cavallo del minuto). msOfPeriod = millisecondi dall'inizio del
  // periodo, frames = campioni per pacchetto, k = campioni gia' in memoria, rate = campioni al secondo.
  static int fill (int missing, long long msOfPeriod, int frames, double rate, int k) noexcept
  {
    if (missing <= 0 || frames <= 0) return 0;
    double const room = (double (msOfPeriod) + 100.0) * rate / 1000.0 - k;
    return room <= 0 ? 0 : std::min (missing, int (room / frames));
  }

private:
  static constexpr int Trust {64};              // un decimo di secondo di numeri in fila
  static constexpr int Late {512};              // un pacchetto fuori ordine: al massimo un secondo indietro

  std::uint16_t last_ {0};
  int run_ {0}, refused_ {0};
  bool known_ {false};
};

#endif
