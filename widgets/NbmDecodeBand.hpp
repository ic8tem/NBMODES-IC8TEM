#ifndef NBM_DECODE_BAND_HPP
#define NBM_DECODE_BAND_HPP

// IC8TEM-Claude (17/12, voce 483 seguito, IC8TEM: «Decodifica sempre fino a 4000 Hz»): lo spettro parte di base da
// 0-3000 Hz (voce 483), ma il limite alto della decodifica (nfb) non segue piu' il bordo destro dello spettro quando e'
// piu' basso: e' almeno 4000 Hz. Se lo spettro va oltre, vale il bordo dello spettro, come prima (WideGraph::Fmax ()
// arriva al massimo a 5000 Hz). Vale per il decoder principale, la fase tardiva e il secondo canale SDR del doppio
// ascolto; non cambia le eccezioni dei modi (Hound a 1000 Hz, FST4 coi suoi limiti, filtro RX della radio della voce 253).

#include <algorithm>

namespace nbm
{
  namespace decodeband
  {
    int constexpr kMinHighHz = 4000;

    // limite alto della decodifica dato il bordo destro dello spettro (Hz)
    constexpr int highHz (int spectrumHighHz)
    {
      return std::max (kMinHighHz, spectrumHighHz);
    }
  }
}

#endif
