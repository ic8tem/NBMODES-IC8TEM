# NBMODES-IC8TEM: novità dalla 1.16.0 alla 1.17.0

Elenco per voce di lavoro. Fra parentesi chi l'ha chiesto. Le decisioni di IC8TEM sono in `docs/REQUISITI-IC8TEM.md`.

- **Voce 789 (IC8TEM):** QSO di altri programmi nel log via UDP (porta 2334) e uscita ADIF con la somma dei log. Invio ai log in rete a scelta. Tutto spento di serie. Da provare con un programma di log vero.
- **Voce 790 (IC8TEM):** col Doppler acceso, la frequenza scritta a mano è lo sked.
- **Voce 791 (IC8TEM):** Q65 con «FTOL multiplo», avviso una volta sola se il PC non ci sta dietro.
- **Voce 792 (IC8FAX):** il DX cluster entra col nominativo del profilo in uso. Prova `test_nbm_cluster_call`.
- **Voce 793 (IK4ICZ):** vista JTDX, tendina del modo a destra della banda.
- **Voce 794 (IK4ICZ):** Ricercati in grassetto e, a scelta, anche in Frequenza RX.
- **Voci 796-800 (idee da Signal DX di K9CJS):** token di Club Log, LoTW automatico con TQSL (spento di serie, mai durante la TX o la decodifica), copia completa in un file, fumetto su `<...>`, asterisco nell'elenco esclusi.
- **Voce 801 (IU1TKT, Tamara):** pulsanti H (Hound) e SH (SuperHound) sempre visibili in ogni vista. Prova `test_nbm_dxped`.
- **Voce 802 (DK5EW):** rotella sulla frequenza senza salti con le radio lente. Prova `test_nbm_wheel_dial`.
- **Voce 803 (DD0VF, Steffen):** filtro dei paesi, a QSO finito chi chiama il DX resta nascosto.
- **Voce 804 (IZ8ESX, Davide):** Caccia W&P+, stati USA e quadrati nuovi scelti ognuno per conto suo.
- **Voce 805 (IZ8ESX, Davide):** QSO nuovi anche nel log di JTDX, WSJT-X o MSHV, spento di serie. Da provare con JTDX vero.
- **Voce 806 (IK0NHT, Pierluigi):** IC-7610 col driver ExtIO, il cambio di banda non sposta più la radio di 30 kHz. Da provare con la radio vera.
- **Voce 807 (IK0LYL, Gaetano):** avviso DM4X come informazione e non più come guasto.
- **Voce 808 (IU1DOF, Mario, e IK6BFH, Paolino):** «Chi mi riceve» in tabella con l'azimut, e finestra da ogni vista.
- **Voce 809 (IC8TEM):** CPU, GPU e RAM. Misure in `docs/OTTIMIZZAZIONI.md`. Da misurare su un vero PC da 4 GB.
- **Voce 810 (IC8TEM):** paracadute, la radio che si sposta da sola. Provato con una radio simulata.
- **Corretti anche:** titoli delle colonne tagliati nelle viste 1024 e MSHV, quadrato bianco nelle tabelle col tema scuro.
