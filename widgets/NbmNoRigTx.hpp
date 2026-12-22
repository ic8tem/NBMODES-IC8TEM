// NBMODES-IC8TEM - Niente TX finche' la radio non ha dato la sua frequenza (GPLv3)
// IC8TEM-Claude (22/12, voce 591): mentre il CAT si sta aprendo il PTT restava in coda dietro l'apertura: appena la radio
// rispondeva andava in trasmissione sulla SUA frequenza, con un'altra a video. Con la radio scollegata, poi, la TX «a vuoto»
// veniva scritta in ALL.TXT e il QSO nel registro. La regola e' una sola, per la finestra (TX, Tune, JTTY) e per
// Configuration (PTT e accordatore della radio). Con radio «Nessuno» la frequenza la sceglie l'operatore: TX come sempre.
// Le prove sono in test_nbm_no_rig_tx e, con la Configurazione vera e il simulatore TCI, in test_configuration_radio.
#ifndef NBM_NO_RIG_TX_HPP
#define NBM_NO_RIG_TX_HPP

namespace nbm
{
  namespace norigtx
  {
    //  - active: radio aperta o in apertura;
    //  - openedNone: la radio aperta adesso e' «Nessuno» (anche solo provata nelle Impostazioni, o il solo ascolto, che
    //    ha gia' il suo blocco nella finestra);
    //  - chosenNone: nelle Impostazioni confermate c'e' «Nessuno»: vale a radio chiusa;
    //  - answered: la radio ha dato una frequenza da quando e' stata aperta (voce 579).
    // Il thread fermo nel driver qui non conta: se la radio aveva gia' risposto decide la voce 479, come prima
    inline bool awaitsFrequency (bool active, bool openedNone, bool chosenNone, bool answered)
    {
      if (active ? openedNone : chosenNone) return false;
      return !(active && answered);
    }

    // Multi Answer a piu' slot: il QSO si registra mentre si compone l'RR73. Se la TX e' spenta, o la radio non ha ancora
    // risposto, si aspetta che l'RR73 parta davvero
    inline bool logWhenSent (bool txEnabled, bool awaits) {return !txEnabled || awaits;}
  }
}

#endif
