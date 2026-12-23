// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 651, sessione generale: «decoder mancante o bloccato dall'antivirus, la TX resta accesa finche'
// il popup e' aperto»): un messaggio che blocca la finestra (exec ()) lascia girare gli eventi: NBMODES continua a trasmettere
// e Halt TX non si puo' premere. Regole dei messaggi di guasto (decoder, scheda audio, radio, processi lanciati da NBMODES):
//  - prima di aprirli la TX si ferma come con Halt TX: Abilita TX, Tune, accordatore, Multi Answer, Caccia e Aggancio;
//  - finche' uno e' aperto nessuna strada la riaccende (Reply UDP di JTAlert e GridTracker, pedale, testi JTTY di N1MM);
//  - dopo l'OK NBMODES riceve come prima. Una TX che era accesa la riaccende l'operatore (nbmFaultTxHoldEnd): fino ad allora
//    tacciono anche Wait & Reply, l'Hound, lo Sprint NCCC e i Reply via UDP (nbmFaultTxHold). Lo stesso quando non si apre
//    nessun messaggio: radio persa a Impostazioni chiuse, audio fermo, standby, finestra bloccata;
//  - se la TX deve continuare (un vuoto nell'audio, lo script della stazione) niente finestra: basta il riquadro rosso.
// Pure (test_nbm_decoder_missing); le usano mainwindow_slots.cpp, mainwindow_v496.cpp e mainwindow_show_messages.cpp
#ifndef NBM_TX_MESSAGE_HPP
#define NBM_TX_MESSAGE_HPP

namespace nbm
{
  namespace txmsg
  {
    // quello che si ferma prima del messaggio
    struct Tx
    {
      bool enabled {false};    // Abilita TX
      bool onAir {false};      // trasmissione, Tune, PTT o testo JTTY
      bool starting {false};   // parte fra un attimo: radio attesa, ritardo del PTT, giro dopo (TxAgainTimer)
      bool tuner {false};      // accordatore della radio, anche in attesa
    };

    inline bool on (Tx const& t) {return t.enabled || t.onAir || t.starting || t.tuner;}

    // Abilita TX, Tune e i testi JTTY si rifiutano, da ogni origine. decoderLost: NBMODES aspetta un OK e poi si chiude (voce 604)
    inline bool refused (bool decoderLost, int open) {return decoderLost || open > 0;}

    // conta i messaggi aperti: possono essere piu' d'uno, perche' con il primo aperto gli eventi girano ancora
    class Hold
    {
    public:
      explicit Hold (int& open) : m_open (open) {++m_open;}
      ~Hold () {--m_open;}
      Hold (Hold const&) = delete;
      Hold& operator= (Hold const&) = delete;

    private:
      int& m_open;
    };
  }
}

#endif
