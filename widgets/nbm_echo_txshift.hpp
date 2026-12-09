#ifndef NBM_ECHO_TXSHIFT_HPP
#define NBM_ECHO_TXSHIFT_HPP

// NBMODES-IC8TEM voce 80 (IC8TEM 8/12: «Come MSHV»): Own Echo col Tx Shift,
// come MSHV-IC8TEM (HvAstroDataW::ComputeDoppler, metodo Own Echo).
//
// MSHV, Own Echo: RX = sked + eco propria (dop00), TX = sked + 0, poi a ogni
// metodo aggiunge il Tx Shift alla sola TX. Quindi
//   rx = dop00
//   tx = shift
// Lo shift compensa il transverter: in aria la TX resta sullo sked e l'eco
// torna a sked + dop00, cioe' proprio dove ascolta la RX: in audio l'eco cade
// sul tono (scarto 0), con o senza shift.
//
// Funzioni pure, senza Qt, per provarle in test_echo_txshift.

#include <cmath>

namespace nbm
{
  namespace echo
  {
    struct RxTx
    {
      long long rx;   // correzione RX dallo sked, Hz
      long long tx;   // correzione TX dallo sked, Hz (Tx Shift compreso)
    };

    // Tx Shift della finestra Astro (MHz, voce 26: fino a +/-999,999 MHz) in Hz
    // interi, arrotondato al piu' vicino come qRound; spento = 0.
    inline long long txShiftHz (bool enabled, double mhz)
    {
      if (!enabled) return 0;
      double const hz = mhz * 1000000.0;
      return hz >= 0. ? static_cast<long long> (hz + 0.5)
                      : -static_cast<long long> (-hz + 0.5);
    }

    // Correzione Own Echo come MSHV-IC8TEM
    inline RxTx ownEchoCorrection (long long dop00, long long shift)
    {
      return {dop00, shift};
    }

    // Dove cade la propria eco rispetto al tono (Hz audio), date le correzioni
    // davvero date alla radio: l'eco torna a TX + dop00 e la radio ascolta a
    // RX; il Tx Shift (compreso in tx) non sposta l'eco e si toglie.
    inline long long echoAudioOffset (double dop00, long long rx, long long tx, long long shift)
    {
      return std::llround (dop00 + double (tx - shift) - double (rx));
    }
  }
}

#endif
