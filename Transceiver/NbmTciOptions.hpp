// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 254, IC8TEM: «da 250 a 255», JTDX 2.2.160 rc4): ritardo dell'audio TX TCI scritto dalle
// Impostazioni (Radio) e letto dal thread della radio all'avvio dell'audio.
// - txBufferMs: «tx_stream_audio_buffering» in ms (0 = non si manda, vale quello del programma SDR).
// L'audio TCI a 12000 Hz (JTDX rc8) NON c'e': il generatore TX del TCI e' scritto per 48000 Hz (simboli, rampe, onde
// precalcolate, CW ID, controllo del TX_CHRONO) e con 12000 la TX uscirebbe 4 volte piu' lenta o muta (revisione 11/12).
#pragma once

#include <atomic>

namespace nbm
{
  namespace tciopt
  {
    inline std::atomic<int> txBufferMs {0};
  }
}
