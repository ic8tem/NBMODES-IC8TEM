// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 504, IU8MHG: «POWER: 0mWatts» anche col PTT acceso, FT-847 su 144 MHz): potenza in
// TX dell'Yaesu FT-847 come la mostra JTDX. L'FT-847 non ha un wattmetro in Hamlib (niente
// RIG_LEVEL_RFPOWER_METER_WATTS): ha solo il comando di stato TX 0xF7, che porta nei 5 bit bassi il misuratore
// PO/ALC del pannello (0-31). La Hamlib ufficiale lo da' come RIG_LEVEL_ALC (n/31); la Hamlib del fork JTDX lo
// da' anche come RIG_LEVEL_RFPOWER e lo passa in milliwatt con la tabella di ft847_power2mW (sotto, stessi
// numeri). Qui solo la logica pura, provata da tests/unit/common/test_nbm_ft847_meter.cpp.
//  - Solo il modello FT-847 (Hamlib 1001). L'FT-847UNI (1038) e' a senso unico: Hamlib risponde «non
//    implementato» a ogni lettura. Il mcHF QRP usa lo stesso file ma e' un'altra radio: escluso.
//  - Solo se l'operatore ha spuntato «Leggere e visualizzare PWR e SWR» e la radio non ha gia' un wattmetro vero.
//  - Il misuratore mostra PO o ALC secondo il tasto METER della radio: NBMODES non puo' saperlo (nemmeno
//    Hamlib); con METER su PO il valore e' la potenza d'uscita, in watt indicativi (non un wattmetro tarato).
#ifndef NBM_FT847_METER_HPP__
#define NBM_FT847_METER_HPP__

#include <cmath>

namespace nbm
{
  namespace ft847
  {
    constexpr unsigned kModel = 1001u;   // RIG_MODEL_FT847 (controllato con static_assert in HamlibTransceiver.cpp)

    // milliwatt per ogni tacca 0-31 del misuratore PO (ft847_power2mW del fork Hamlib di JTDX)
    constexpr int kPoTableMilliwatts[32] = {
          0,  2000,  3000,  4000,  5000,  6000,  7000,  8000,  9000, 10000, 11000, 12000, 14000, 16000, 18000, 20000,
      23000, 26000, 30000, 34000, 39000, 44000, 50000, 56000, 62000, 69000, 76000, 84000, 92000, 100000, 109000, 120000,
    };

    inline bool usesPoMeter (unsigned model, bool power_requested, bool has_wattmeter, bool has_alc_level)
    {
      return kModel == model && power_requested && !has_wattmeter && has_alc_level;
    }

    // livello Hamlib 0.0-1.0 (n/31) -> milliwatt. Arrotonda la tacca (JTDX tronca: 30/31*31 puo' dare 29,999 e
    // scendere di una tacca) e resta dentro la tabella anche con valori fuori scala o non numeri.
    inline int poLevelToMilliwatts (float level)
    {
      if (!(level > 0.f)) return 0;   // anche NaN
      // il fuori scala si ferma PRIMA di arrotondare: lround di un infinito e' indefinito (su Windows dava un long
      // negativo) e con -O3 il compilatore toglieva il controllo «step < 0» (test_nbm_ft847_meter, 18/12)
      if (level >= 1.f) return kPoTableMilliwatts[31];
      int const step = static_cast<int> (std::lround (level * 31.f));   // 0-31: level e' in (0, 1)
      return kPoTableMilliwatts[step < 0 ? 0 : step > 31 ? 31 : step];
    }
  }
}

#endif
