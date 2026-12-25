# NBMODES-IC8TEM: novità dalla 1.15.0 alla 1.16.0

Elenco per voce di lavoro. Fra parentesi chi l'ha chiesto. Le decisioni di IC8TEM sono in `docs/REQUISITI-IC8TEM.md`.

- **Voce 778:** Echo, il rumore si misura con una finestra di Hann: SNR giusto anche con echi forti e stretti. Prova `test_echo_snr_strong`.
- **Voce 779:** banco di prova del Q65 con registrazioni vere e segnali simulati (`tools/`), per misurare ogni modifica al decoder.
- **Voce 780:** Q65, segnali coi toni sopra i 3000 Hz letti anche lontano dalla frequenza RX. Prova `test_q65_above_3000`.
- **Voce 782 (IK6BFH, Paolino):** «Stazioni che mi ricevono» in tabella con distanza, azimut e livello, ordinabile. Prova `test_heard_table`.
- **Voce 783:** decoder MSHV (FT8, FT4, FT2, SuperFox), l'ultima cella della finestra del filtro di sottrazione non era azzerata: ogni tanto si perdevano righe.
- **Voce 784 (IC8TEM):** Q65 con «FTOL multiplo», su un PC lento la decodifica di tutti i giorni non finisce più tardi. Nel Pile-up a volte sì. Misure in `docs/MISURA-Q65-FTOL-EME.md`.
- **Voce 785 (DK5EW):** aggiornamento automatico, «Installa ora» installa subito a stazione ferma. Vale dall'aggiornamento successivo a questo.
- **Voce 786 (DK5EW):** barra del periodo verde anche in ricezione, con Abilita TX acceso.
- **Voce 787 (IC8TEM):** Q65 e JT65, «EME» sulle righe col ritardo della Luna al posto di «DT?».
- **Voce 788 (DK5EW):** Q65, nominativo, locatore e Tx1-Tx5 si vuotano subito dopo il 73, anche col CQ già in aria.

La voce 781 era solo una misura.
