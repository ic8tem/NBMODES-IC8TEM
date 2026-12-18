// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 504, IU8MHG: col suo FT-847 il cursore Potenza spariva senza dire perche'):
// Transceiver::rf_power_level (available, percent) con available = false nascondeva sempre il cursore.
// Ora, con available = false, percent = kRfPowerFixedOnRig vuol dire «radio aperta via CAT che non accetta
// la potenza via CAT» (in Hamlib manca il get o il set di RIG_LEVEL_RFPOWER): al posto del cursore c'e' una
// scritta breve. Ogni altro caso con available = false (nessuna radio, solo PTT, radio chiusa, TCI, lettura
// fallita) resta com'era: tutto nascosto. Logica pura provata da tests/unit/common/test_nbm_ft847_meter.cpp.
#ifndef NBM_RF_POWER_LEVEL_HPP__
#define NBM_RF_POWER_LEVEL_HPP__

namespace nbm
{
  namespace rfpower
  {
    constexpr int kRfPowerFixedOnRig = -1;

    enum class View {Hidden, Slider, FixedNote};

    inline View viewFor (bool available, int percent)
    {
      if (available) return View::Slider;
      return kRfPowerFixedOnRig == percent ? View::FixedNote : View::Hidden;
    }
  }
}

#endif
