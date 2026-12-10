#ifndef TRANSVERTER_OFFSET_HPP
#define TRANSVERTER_OFFSET_HPP

// NBMODES (voce 106): il conto dell'offset del transverter, in un posto solo.
//   offset = frequenza della radio - frequenza mostrata
//   radio  = frequenza mostrata + offset   (come FrequencyAdapter::Projection::encode senza taratura)
// Esempio: radio a 144 MHz per mostrare 10368 MHz -> offset -10224 MHz.
// Serve all'aiuto e all'anteprima nelle Impostazioni (tabella Stazioni) e alla prova test_transverter_offset.

#include "Radio.hpp"

namespace TransverterOffset
{
  // offset da scrivere nella tabella, date la frequenza della radio e quella da mostrare
  inline Radio::FrequencyDelta offset_for (Radio::Frequency radio, Radio::Frequency shown)
  {
    return static_cast<Radio::FrequencyDelta> (radio) - static_cast<Radio::FrequencyDelta> (shown);
  }

  // frequenza a cui andrà la radio; 0 se l'offset la porta a zero o sotto (segno sbagliato)
  inline Radio::Frequency radio_frequency (Radio::Frequency shown, Radio::FrequencyDelta offset)
  {
    if (!shown) return 0;
    auto const radio = static_cast<Radio::FrequencyDelta> (shown) + offset;
    return radio > 0 ? static_cast<Radio::Frequency> (radio) : 0;
  }

  // frequenza mostrata quando la radio è a «radio»; 0 se non ha senso
  inline Radio::Frequency shown_frequency (Radio::Frequency radio, Radio::FrequencyDelta offset)
  {
    if (!radio) return 0;
    auto const shown = static_cast<Radio::FrequencyDelta> (radio) - offset;
    return shown > 0 ? static_cast<Radio::Frequency> (shown) : 0;
  }
}

#endif
