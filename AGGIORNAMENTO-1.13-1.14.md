# NBMODES-IC8TEM: novità dalla 1.13.0 alla 1.14.0

Elenco per voce di lavoro. Fra parentesi chi l'ha segnalato o chiesto. Le decisioni di IC8TEM sono in `docs/REQUISITI-IC8TEM.md`.

## Decodifica
- **Voce 744:** FT8 a più thread, conti più veloci (BP e OSD): CPU −61% nella prova con 2 thread, stesse righe su 12.108. L'OSD cerca il pivot fino in fondo.
- **Voce 757 (IC8TEM):** Decodium tolto da FT8 e FT4, sia nella fase tardiva sia nel decoder principale.
- **Voci 716 e 758 (IC8TEM):** metrica di Bessel nel Q65, accesa di serie, segno (B); documenti in italiano, inglese e tedesco in `docs/Q65-BESSEL-*.md`.
- **Voce 717 (IC8TEM):** Q65 con la media accesa, le altre stazioni in banda non spariscono più.
- **Voce 690:** FT8 a più thread, le righe non dipendono più da quale thread arriva prima.
- **Voce 746 (IC8TEM):** FT4, il Motore sensibile si accende da solo sui PC veloci.
- **Voce 742 (IC8TEM):** decoder FT8 leggero o pieno, domanda alla prima installazione sui PC con 2 core e 4 GB.
- **Voci 702 e 703:** nominativi col prefisso lungo quanto il nominativo; una riga trattenuta va una volta sola in ALL.TXT. **Voce 723:** le righe tardive nascoste dai filtri vanno in ALL.TXT.

## QSO e caccia al DX
- **Voce 748 (IC8TEM):** DX in FT4 mentre si è in FT8, avviso e cambio con un clic.
- **Voci 765 e 766:** spot del cluster, POTA e Telnet: frequenza e modo insieme, dial di lavoro e nota RX sul DX; il doppio clic non si perde più se la radio risponde piano.
- **Voce 745 (IC8TEM):** «Attendi e chiama» resta armato dopo uno stop per QRM.
- **Voce 747 (IC8TEM):** FT4, casella per rispondere subito anche alle decodifiche tardive, spenta di serie.
- **Voce 752 (IK0NHT):** «Ferma la TX se il DX non è decodificato» vale anche nei richiami dell'attesa.
- **Voci 768, 769 e 770 (DK5EW), in Q65:** avviso se qualcuno chiama con «CQ: nessuno»; a QSO finito e nel log si vuotano nominativo e Tx1-Tx5; ritorno al CQ a scelta, spento di serie.
- **Voce 701:** in Fox il rapporto di chi è già in QSO non si trattiene.

## Finestra e impostazioni
- **Voce 767 (DK5EW, IC8TEM):** «×» dentro la casella del nominativo DX, in tutte le viste.
- **Voce 740 (IC8TEM):** più decodifiche sugli schermi piccoli nelle viste normale, MSHV e compatta; «Righe più fitte» a scelta, spenta di serie.
- **Voce 741 (IC8TEM):** 12 comandi che mancavano nelle viste JTDX, 1024 e compatta.
- **Voce 737 (IC8TEM):** nominativi sopra i segnali nello Spettro in FT8 e FT4, spenti di serie.
- **Voce 738 (IC8TEM):** 1000 righe nei pannelli sui PC da 4 GB. **Voce 739 (IC8TEM):** copie delle impostazioni degli ultimi 7 giorni.
- **Voce 755 (IK0NHT):** il barrato del già lavorato vale anche senza «Colore su tutte le righe».
- **Voce 688:** tolte le caselle dei bip che non suonavano mai. **Voce 721:** a 1024x768 le Impostazioni non scorrono di lato in greco, russo e ucraino.

## Lingue e manuale
- **Voce 751 (IC8TEM):** sloveno. **Voce 764 (IC8TEM):** complete altre 15 lingue. Traduzioni automatiche, da far rileggere.
- **Voci 725 e 735 (IC8TEM):** capitoli del manuale sull'autoadattività e sulle ottimizzazioni.

## Correzioni nate dallo studio della beta 14 di WSJT-X
- **Voci 724 e 726:** JTTY. **Voce 727:** HRD, DXLab, OmniRig, Hamlib. **Voce 728:** TCI. **Voce 729:** finestra, log e scaricamenti. **Voce 730:** decoder, contest EME e QMAP. **Voce 731:** audio e WAV.
- **Voce 736:** sul Mac l'avviso delle impostazioni di serie non ferma più la chiusura.
