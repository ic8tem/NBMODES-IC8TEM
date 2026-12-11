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
  constexpr float kN2Threshold = 0.01f;   // uguale a n2::kThreshold dei pesi (static_assert in NbmFalseDecode.cpp)
  // IC8TEM-Claude (11/12, voce 11, revisione): pesi riaddestrati sulle decodifiche vere (tools/n2/addestra.js)? Solo
  // allora le righe dubbie si segnano in Attivita' di banda; con i pesi delle simulazioni del 30/11 solo il registro
  bool n2TrainedOnReal ();

  // IC8TEM-Claude (11/12, voce 11, IC8TEM: «Decodifica giudicata falsa (N2/N5): SEGNARLA, NON TOGLIERLA» e «Le reti
  // imparano anche IN LOCALE»): giudizio della riga con la correzione appresa in questa stazione. L'esito vero arriva
  // dalle decodifiche dopo: se il mittente torna in un altro periodo entro 30 minuti la riga era vera, se non torna
  // era (probabilmente) falsa. Le righe per me, i portatili, i messaggi composti e il testo libero non si imparano.
  struct N2Verdict
  {
    bool judged {false};     // giudicata dalla rete (non dalle regole davanti)
    double pBase {1.};       // probabilita' di serie
    double p {1.};           // probabilita' in uso (con la correzione appresa, se ha abbastanza esiti)
    bool doubtful {false};   // da segnare (mai da togliere)
  };
  // known: stazione gia' lavorata, utente LoTW o in CALL3.TXT (se non torna non conta come falsa)
  N2Verdict n2Judge (QString const& line, AD1CCty const * cty, QString const& myCall, QString const& sender,
                     QString const& period, qint64 nowMs, bool known = false);
  // ogni riga FT8/FT4 (anche quelle non giudicate): chiude gli esiti in attesa del mittente. context = banda e modo:
  // se cambia (o se non arrivano righe per piu' di 3 minuti: Monitor spento, PC in sospensione) le attese si scartano
  // senza imparare, perche' i mittenti non potrebbero tornare
  void n2Seen (QString const& sender, QString const& period, qint64 nowMs, QString const& context = {});
  constexpr qint64 kN2SilenceMs = 3 * 60 * 1000;
  class LearnedCalib;
  LearnedCalib& n2Calib ();
  int n2Pending ();
  void n2ResetLearning ();
  // la rete e' spenta dal tetto di CPU: le righe in attesa non vedrebbero tornare i mittenti (diventerebbero «false» a
  // torto), si scartano senza imparare
  void n2DropPending ();
  constexpr qint64 kN2OutcomeMs = 30 * 60 * 1000;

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
