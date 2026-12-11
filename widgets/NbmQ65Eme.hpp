// NBMODES-IC8TEM - Q65 in EME: chiusura e ripetizione (GPLv3)
// IC8TEM-Claude (10/12, voce 190 = proposta Q7 di studi/PROPOSTE-Q65.md, IC8TEM: «Q1 Q2 Q5 Q7 sono d'accordo»):
// la guida di W7GJ per le DXpedition EME in Q65-60A (p.2) chiede RRR e mai RR73 (l'RR73 parte una volta sola e il
// QSO si registra anche se l'altro non l'ha copiato) e di ripetere l'RRR finche' arriva il 73. Prima NBMODES
// mandava RR73 se l'operatore l'aveva scelto (o per il partner che chiude con «R <locatore>», voce 81) e senza
// «Tx fino al 73» chiudeva il QSO dopo il primo RRR. Funzioni pure: le prova test_nbm_q65_eme.
#ifndef NBM_Q65_EME_HPP
#define NBM_Q65_EME_HPP

#include <QString>

namespace nbm
{
  namespace q65eme
  {
    // Q65 con «Decode after EME delay» (visibile solo con le funzioni VHF): e' il segno che si lavora in EME
    inline bool active (QString const& mode, bool vhfFeatures, bool emeDelay)
    {
      return mode == QLatin1String ("Q65") && vhfFeatures && emeDelay;
    }

    // Tx4: RR73 solo fuori dall'EME; in EME sempre RRR, qualunque sia la scelta salvata
    inline bool sendRr73 (bool emeActive, bool rr73Otherwise)
    {
      return !emeActive && rr73Otherwise;
    }

    // «Tx fino al 73» (RRR ripetuto fino al 73 dell'altro): in EME sempre acceso; il valore salvato non cambia
    inline bool repeatTx (bool emeActive, bool repeatSetting)
    {
      return repeatSetting || emeActive;
    }

    // dopo l'invio del 73: la ripetizione imposta dall'EME non scavalca «Disabilita Tx dopo l'invio 73» scelto
    // dall'operatore (revisione: senza questo il 73 ripartiva per 20 periodi invece di uno solo)
    inline bool repeatAfter73 (bool emeActive, bool repeatSetting, bool disableOn73)
    {
      return repeatSetting || (emeActive && !disableOn73);
    }

    // doppio clic su Tx4: in EME il Tx4 mostrato e' sempre RRR, quindi si inverte la scelta salvata e non quella
    // mostrata (revisione: invertire quella mostrata accendeva RR73 a ogni doppio clic senza poterlo spegnere)
    inline bool rr73Toggled (bool emeActive, bool savedRr73, bool shownRr73)
    {
      return emeActive ? !savedRr73 : !shownRr73;
    }
  }
}

#endif
