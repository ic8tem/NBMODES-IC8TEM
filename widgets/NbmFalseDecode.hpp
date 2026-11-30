// NBMODES-IC8TEM - N2: rete piccola (solo CPU) che stima se una decodifica FT8/FT4 e' falsa (GPLv3)
// Non cancella mai nulla da sola: la riga dubbia viene segnata (e, a scelta, nascosta).
// Ingressi uguali a tools/n2/feat.py: SNR, DT, forma del messaggio, forma dei nominativi,
// entita' DXCC trovata, distanza fra locatore ed entita', segni '?' e AP del decoder.
#ifndef NBM_FALSE_DECODE_HPP
#define NBM_FALSE_DECODE_HPP

#include <QString>
#include <vector>

class AD1CCty;

namespace nbm
{
  // probabilita' (0..1) che la decodifica sia vera; line = riga del decoder senza le aggiunte
  // myCall: i messaggi per me non vengono mai giudicati dubbi (meglio un falso in piu' che un QSO perso)
  float n2TrueProbability (QString const& line, AD1CCty const * cty, QString const& myCall = {});
  std::vector<float> n2Features (QString const& line, AD1CCty const * cty);
  constexpr float kN2Threshold = 0.2f;
}

#endif
