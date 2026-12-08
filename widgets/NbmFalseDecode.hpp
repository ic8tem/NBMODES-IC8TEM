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

  // N5 (8/12, voce 24): righe sospette nei modi meteor scatter a testo senza controllo d'errore (JTMS, FSK441,
  // ISCAT, JT6M). Si segnano soltanto (grigie con ⚠), mai tolte da Attivita' di banda (voce 74).
  // Regola scelta da IC8TEM: sospetta la riga con meno di due nominativi; con CQ, QRZ, RRR, RR73, RO, 73 o un
  // rapporto MS (26..39, R26..R39) ne basta uno, e vale anche un pezzo finale del mio nominativo o di quello del
  // DX (FSK441: «RRR TEM»); i messaggi brevi da soli (RRR, 73, R27) non sono sospetti
  bool n5MsTextMode (QString const& mode);
  bool n5MsSuspect (QString const& message, QString const& myCall = {}, QString const& dxCall = {});
  // modo vero della riga veloce in arrivo (le righe di MSHV entrano in Attivita' di banda con m_mode = MSK144 e il
  // loro modo in m_nbmFastModeLabel); lo scrive nbmFastDecodeLine a ogni riga, displayDecodedText lo legge solo in MSK144
  QString& n5LineMode ();
}

#endif
