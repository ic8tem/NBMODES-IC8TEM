// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7, IC8TEM: «entrambim che vanno nelle loro sessioni», «ora riprendi KiwiSDR»): KiwiSDR
// in modo audio USB gia' demodulato dal ricevitore. E' la sorgente piu' leggera in rete: circa 48 kbit/s con la
// compressione IMA ADPCM del KiwiSDR (di serie), 192 kbit/s senza (comp=0). L'audio arriva a circa 12 kHz (12001,xxx
// misurati dal KiwiSDR; 20250 sui modelli a banda larga). Solo ricezione: la TX resta alla radio dell'operatore.
// La connessione, i comandi e i rifiuti del server sono quelli comuni del client I/Q (Audio/NbmKiwiIq.*, Options::audio):
// qui c'e' solo il decodificatore dell'audio compresso.
#ifndef NBM_KIWI_AUDIO_HPP
#define NBM_KIWI_AUDIO_HPP

#include <vector>

namespace nbm
{
  namespace kiwi
  {
    // banda passante chiesta al KiwiSDR (Hz sopra la portante): quella del canalizzatore I/Q (50-4950 Hz)
    int constexpr AudioLowCut = 100;
    int constexpr AudioHighCut = 4900;

    // IMA ADPCM del KiwiSDR (4 bit per campione, prima il nibble basso). Lo stato continua da un frame all'altro (come
    // kiwiclient fuori dal modo «camp»); si azzera a ogni nuova connessione
    class ImaAdpcm
    {
    public:
      void reset () {index_ = 0; prev_ = 0;}
      // aggiunge 2 campioni per byte a out, in [-1, 1)
      void decode (unsigned char const * data, int bytes, std::vector<float>& out);
      float next (int code) {return float (decodeNibble (code)) / 32768.0f;}   // un nibble -> un campione
      int index () const {return index_;}
      int prev () const {return prev_;}

    private:
      int decodeNibble (int code);
      int index_ {0};
      int prev_ {0};
    };
  }
}

#endif
