#ifndef NBM_TEST_NO_NET_HPP_
#define NBM_TEST_NO_NET_HPP_
// IC8TEM-Claude (18/12, voce 492 secondo punto, IC8TEM: «Sì, niente download in prova»): con --test-mode NBMODES non
// scarica niente da internet: niente aggiornamento di CALL3.TXT (quotidiano o dal menu) e niente controllo degli
// aggiornamenti del programma (nbm::Updater). Al loro posto una riga nel registro verboso. Le prove della voce 29
// restano: con NBM_UPDATE_RELEASES_FILE l'elenco delle release viene da un file, senza rete ne' scaricamento.
// Qui solo la decisione: la prova test_nbm_call3_lookup (testNoNet).
namespace nbm
{
  namespace testnet
  {
    enum class Net {Allowed, FakeList, Blocked};
    // aggiornamento di CALL3.TXT dalle fonti (WSJT-X Improved, W7GJ, JTDX)
    inline Net call3Update (bool testMode) {return testMode ? Net::Blocked : Net::Allowed;}
    // controllo degli aggiornamenti del programma su GitHub; in prova solo l'elenco finto da file
    inline Net programUpdate (bool testMode, bool fakeListSet)
    {
      if (!testMode) return Net::Allowed;
      return fakeListSet ? Net::FakeList : Net::Blocked;
    }
    // IC8TEM-Claude (18/12, voce 492 terzo punto, IC8TEM: «niente download in prova»): i file scaricati da
    // Impostazioni dalla parte WSJT-X: CALL3.TXT di WSJT-X Improved (pulsanti CALL3 e CALL3 EME), cty.dat,
    // l'elenco LoTW (all'avvio, una volta al giorno o dal pulsante), libhamlib-4.dll, Aiuto -> «Scarica campioni»
    // (elenco e file) e «Aggiorna ora» del calendario DXpedition. In prova si usa il file che c'e'
    inline Net fileDownload (bool testMode) {return testMode ? Net::Blocked : Net::Allowed;}
    // LoTW: in prova il file si legge se c'e', ma non si scarica mai (neanche se manca)
    inline bool lotwFetch (bool fetch, bool testMode) {return fetch && fileDownload (testMode) == Net::Allowed;}
  }
}
#endif
