# NBMODES-IC8TEM: novità dalla 1.17.0 alla 1.18.0

Elenco per voce di lavoro. Fra parentesi chi l'ha chiesto. Le decisioni di IC8TEM sono in `docs/REQUISITI-IC8TEM.md`.

- **Voci 811 e 824 (IC8TEM):** LiveCQ di N6NU, invio delle proprie decodifiche Q65 e JT65 e lettura di quelle dell'ultima ora. Spento di serie. Da provare col sito vero.
- **Voce 851 (IC8TEM):** MSKMAP parte sempre in 2 m; il doppio clic scrive in NBMODES anche nominativo e locatore, a TX spenta; ogni stazione sentita su un'altra frequenza dà un avviso breve. Prove `test_nbm_mskmap_window`, `test_wsjtx_mskmap_qsy`.
- **Voce 813 (IC8TEM):** MAP65 e QMAP con RTL-SDR, Airspy, Airspy HF+, HackRF, SoapySDR e HPSDR; due antenne con RSPduo, SoapySDR, HPSDR e schede a 4 ingressi; finestra di scelta all'avvio, Linrad di serie. Da provare coi ricevitori veri.
- **Voce 814 (IC8TEM):** confronto con WSJT-X 3.2; in FT8 tolti i rapporti inventati nelle righe lette coi modelli del periodo prima, e il rapporto ripetuto quando il corrispondente l'ha già confermato.
- **Voce 815 (IC8TEM):** ogni comando in tutte le viste; quelli di un modo solo in quel modo. Prova `test_wsjtx_comandi_ovunque`.
- **Voce 816 (IC8TEM):** archivi senza installare, rpm, Slackware e pacchetti ARM64. Compilati da GitHub, da provare su PC veri.
- **Voce 817 (IC8TEM):** avviso se Hound o SuperHound è acceso sulla frequenza di chiamata FT8.
- **Voce 818 (idea di PA1HD):** contatore di QSO e quadrati nel modo in uso. Prova `test_nbm_qso_count`.
- **Voce 819 (IC8TEM):** finestre a percentuali, stesso aspetto alla stessa misura. Prove `test_wsjtx_percent_*`.
- **Voce 820 (IC8TEM):** MSKMAP, programma a parte per MSK144 a banda larga. Sperimentale.
- **Voce 821 (IC8TEM):** MAP65 e QMAP seguono la radio con l'SDR sulla sua uscita IF.
- **Voce 825 (DK5EW):** profili nuovi con nominativo e locatore già scritti, pulsante per il profilo di un'altra radio, seconda istanza che spiega perché un nome non va.
- **Voce 827 (DD0VF, Steffen):** LoTW con data finale; opzioni LoTW anche dai Filtri.
- **Voce 828 (IC8TEM):** MSK144, fase mobile: un tentativo in più dove il decoder non trova niente.
- **Voce 829 (IK0NHT, Pierluigi):** banda larga in tre linguette, ognuna coi suoi canali.
- **Voce 831 (IW0QOX, Andrea):** Multi Answer a più slot, 73 a chi ha già chiuso. Prova `closedPartnerGets73`.
- **Voce 832 (IC8TEM):** KiwiSDR dall'indirizzo della pagina web, ultimi usati e preferiti. Un indirizzo `http://nome` senza porta usa ora la porta 80.
- **Voce 833 (IK0XBX):** «IC-7610 (automatico)». Da provare con la radio vera.
- **Voce 834 (IC8TEM):** ottimizzazioni di CPU e RAM, in `docs/OTTIMIZZAZIONI.md`. Decoder FT8 della 1.18.0 contro la 1.17.0, su 70 periodi: 2013 righe contro 2003, stessa CPU.
- **Voce 835 (IU8MHG, Gianni):** chiavi di QRZ e Club Log senza gli spazi copiati, chiave di QRZ dal menu.
- **Voci 837-839 (IC8FAX):** log in ordine di data e ora; spot automatico di ogni QSO, spento di serie; finestra Telnet con carattere e impostazioni.
- **Voce 840 (IC8TEM):** «⚠ locatore?» se il locatore è lontano dal paese del nominativo. Prova `test_nbm_grid_country`.
- **Voce 842 (IK0NHT, Pierluigi):** il clic su un modo digitale riporta la radio in dati, una volta.
- **Voce 843 (IZ0BTV, Simone):** Multi Answer, la TX non resta più spenta in tre casi. Prova `test_wsjtx_ma_tx`.
- **Voce 845 (DK5EW):** «Trasforma in profilo per una radio…» per chi ha profili che cambiano solo il nominativo; avviso, una volta sola, se si cambia radio o audio con più profili di questi; negli elenchi ogni profilo completo mostra la sua radio. Prove `test_nbm_profiles`.
- **Voce 846 (IC8TEM):** importazione QSO da Log4OM con la frequenza giusta (era in kHz, finiva nel log come 14074 MHz) e da CQRLOG con giorno e ora giusti. Si leggono anche i file `.cqrlog` della 4.0 e, con MySQL, la tabella dei QSO: prima non si importava niente. Da tutti i log l'ora senza fuso si legge come UTC: da un altro log SQLite poteva finire una o due ore prima, e da KLog si perdevano i QSO fra le 02:00 e le 03:00 UTC del giorno in cui comincia l'ora legale. Se nel log ci sono già QSO presi da CQRLOG o da un altro log SQLite con giorno o ora sbagliati, vanno tolti prima di reimportare, se no restano doppi. Da Log4OM non nascono doppioni, ma la frequenza dei QSO già importati resta sbagliata. Prove `test_nbm_import` e `test_nbm_import_window`; CQRLOG con MySQL da provare.
- **Voce 844 (IZ7NLJ, Fabio):** in un testo libero «nominativo locatore» (4 caratteri) il paese è quello del nominativo: «IZ0DZX JN61» non è più Giappone. Prova `test_decoded_message_fields`.
- **Voce 849 (IZ7NLJ):** i due righi dei messaggi composti delle DXpedition hanno un solo spazio dopo il «~», come le altre righe. Prova `test_displaytext`.
- **Voce 847 (IK3BNO, Emiliano):** «Colore su tutte le righe» acceso di serie, e una volta sola per chi aggiorna. Si spegne in Vista › Aspetto › Già lavorato. Prova `test_nbm_profiles_everyLine*`.
- **Voce 848 (IC8AIK, Mario):** scala delle frequenze coi segni RX e TX sopra la cascata, a scelta. Spenta di serie. Prova `test_widegraph_look`.
- **Voce 850 (IC8TEM):** nei temi scuri il verde del «già lavorato» è più scuro: il testo si legge e le novità restano più in vista. Un colore scelto a mano resta. Prova `test_nbm_notify_colors`.
- **Voce 853 (IZ7NLJ, Fabio):** nominativi fra < > un punto più piccoli, a scelta (☰ › Vista), spenta di serie. Prova `test_displaytext`.
- **Voce 852 (IZ7NLJ, Fabio):** vista JTDX, la barra fra le decodifiche va più a destra: i comandi in alto e Tx1-Tx6 si stringono. Prova `test_wsjtx_percent_Jtdx_tirata`.
- **Voce 854 (IZ7NLJ, Fabio):** carattere e allineamento dell'elenco delle frequenze in Impostazioni › Generale. Prova `test_nbm_cfg_more`.
- **Voce 855 (IZ7NLJ, Fabio):** scheda Frequenze a tre linguette interne con filtri Banda e Modo. Prova `frequenciesPageFitsSmallScreens` in `test_nbm_cfg_more`.
- **Voce 856 (IZ7NLJ, Fabio):** doppio clic su «IU5SEY/7 <E21EIC> 73»: si prende E21EIC. Prova `clickOnCompoundForeignSignoffTakesTheSender` in `test_qso_reaction`.
