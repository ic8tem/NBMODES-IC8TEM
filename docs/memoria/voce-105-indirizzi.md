# Voce 105: controllo degli indirizzi di rete (resto della voce 30)

Ramo `v105-indirizzi`, 9-10/12.

- Regole in `NbmAddressCheck.hpp` (puro, niente DNS): `nbm::address::check (testo, Field)`; Field = Udp, Adif, Cat, Tci, Cluster, Kst. Prova `test_nbm_address_check`.
- Il messaggio (⚠) sta sotto il campo; nessuna finestra, OK e Salva non si bloccano. Si ricontrolla a fine modifica e all'apertura delle Impostazioni.
- Un campo di rete nuovo: aggiungere un Field e la riga accanto, non una finestra.
- UDP: l'indirizzo scritto male non fa partire la ricerca DNS; nome non trovato e multicast «MAC ambiguo» non aprono più finestre (il secondo svuota ancora il campo, come WSJT-X).
- Inoltro ADIF: `mainwindow.cpp` usa `QHostAddress{...}`, quindi i nomi (anche `localhost`) non funzionano: la riga lo dice.
- DX cluster e KST dividono «computer:porta» con `splitHostPort` (ora anche `[IPv6]:porta`).
- PSK Reporter non ha un campo indirizzo: resta la riga che c'era per chi lo scrive nel campo UDP o ADIF.
- Non controllato: indirizzo di rotctld (finestrella «Rotatore») e CQRLOG, fuori dal compito.
- Resta com'era: OK premuto mentre il nome UDP è ancora in ricerca mostra «Pending DNS lookup».
- Foto: `NBM_SETTINGS_DEMO=<scheda> NBM_SETTINGS_GRAB=<png>`; DX cluster `NBM_CLUSTER_DEMO=settings NBM_CLUSTER_GRAB=<png>`; KST `NBM_KST_GRAB=<png>` (sempre con `NBM_TEST_GUI=1`).
- Prove 10/12: test_nbm_address_check 86/86, kst_parse 7/7, configuration_udp_destinations 37/38 (rossa già prima, stessa in wsjtx-tests-fix). Foto in `v105-shots/`: impostazioni-reporting, impostazioni-radio, dxcluster, kst. Non provati: digitazione dal vivo, nome DNS inesistente, caso TCI e multicast MAC-ambiguo a vista.
