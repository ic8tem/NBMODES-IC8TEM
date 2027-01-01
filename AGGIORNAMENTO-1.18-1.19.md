# NBMODES-IC8TEM: novità dalla 1.18.0 alla 1.19.0

Elenco per voce di lavoro. Fra parentesi chi l'ha chiesto. Le decisioni di IC8TEM sono in `docs/REQUISITI-IC8TEM.md`. Le voci non sono ancora provate in aria.

**FT8**

- **Voci 888, 909, 911, 912 e 913 (IC8TEM):** in coda alla fase tardiva un passaggio che segue la fase del segnale e pesa meno i pezzi coperti da scariche o portanti. Solo sui PC veloci. Prova `test_nbm_ft8_phase`.
- **Voce 889 (IC8TEM):** la fase tardiva legge anche l'audio ripulito, per il seguito dei QSO in corso. Da 4 thread in su; con le voci 888 e 890 costa circa il 18% di CPU in più nella fase tardiva. Prova `test_nbm_late_clean`.
- **Voce 890 (IC8TEM):** segnali sovrapposti tolti insieme dall'audio, nel tempo che avanza.
- **Voce 891 (IC8TEM):** un nominativo mai sentito, trovato dalla fase tardiva, si vede in grigio con «?».
- **Voce 892 (IC8TEM):** lo stesso file WAV dà sempre le stesse righe.
- **Voce 893 (IC8TEM):** durante un QSO la zona della frequenza RX si legge per prima.
- **Voce 894 (IC8TEM):** MSHV toglie i segnali già letti con un conto più veloce: righe identiche, 20% di tempo in meno. Prova `test_nbm_sliding_lowpass`.
- **Voce 895 (IC8TEM):** dB del decoder multithread come WSJT-X.
- **Voci 910 e 916 (IC8TEM):** righe al limite in grigio con «?», mai nelle risposte automatiche né a PSK Reporter.
- **Voce 914 (IC8TEM):** il segnale del DX si confronta con le sue risposte possibili, sigla a0.
- **Voce 915 (IC8TEM):** si legge il CQ debole di chi ha chiamato negli ultimi minuti.
- **Voce 917 (IC8TEM):** nel passaggio tardivo chi chiama me viene subito dopo la frequenza RX.
- **Voce 920 (IC8TEM):** sicurezza della riga nel fumetto: «sicura», «buona», «al limite».
- **Voce 763 (IC8TEM):** segnali che scivolano in frequenza recuperati su tutta la banda, da 144 MHz, con «Recupero drift» acceso. Misurato solo su segnali simulati.
- **Voce 938 (IC8TEM):** senza un elenco PSK Reporter recente le a priori deboli dirette a me si vedono in grigio con «[?]».

**FT4, Q65 e altri modi**

- **Voci 861 e 911 (IC8TEM):** FT4, passaggio in più per i segnali deboli.
- **Voce 814, seguito (IC8TEM):** FT4, circa il 45% di CPU in meno a parità di righe.
- **Voce 918 (IC8TEM):** FT4, motore sensibile sempre acceso, solo sui 4 segnali migliori.
- **Voce 865 (IC8TEM):** Q65 EME, avvisi a 10, 3 e 1 minuto dalla fine della finestra della Luna. Prova `test_nbm_moon_end`.
- **Voce 866 (IC8TEM):** Q65, periodi sommati accanto ad «Abilita Media».
- **Voce 928 (IC8TEM):** col decoder WSPR guasto o mancante NBMODES resta aperto.

**Meteor scatter**

- **Voce 943 (IC8TEM):** in MSK144 il decoder MSHV lavora davvero, e il ping nuovo passa avanti agli altri lavori. Prova `test_nbm_mshv_msk144`.
- **Voci 900, 902 e 919 (IC8TEM):** MSK144, aiuto coi due nominativi noti (sigla a2), segnale debole sotto quello forte, correzione profonda.
- **Voce 904 (IC8TEM):** MSK144 sui PC lenti, avviso che suggerisce di stringere F Tol.
- **Voci 899, 905, 906 e 907 (IC8TEM):** FSK441, la riga (N) intera guida la sequenza; righe senza niente di riconoscibile in grigio; soglia «Auto» e ZAP/NB2, spenti di serie.
- **Voce 903 (IC8TEM):** ping forte non letto riprovato negli altri modi, spento di serie.
- **Voce 908 (IC8TEM):** elenco degli ultimi 20 ping non letti.

**Trasmissione e automatismi**

- **Voce 926 (IC8TEM):** guardiano che toglie il PTT se NBMODES sparisce in TX, solo Windows. Da provare con una radio vera. Prova `test_nbm_ptt_guard`.
- **Voce 927 (IC8TEM):** limite alla TX senza operatore, spento di serie.
- **Voce 929 (IC8TEM):** decoder che non riparte: TX ferma, riprove dopo 5, 15 e 60 secondi, poi NBMODES resta aperto con «Riprova». In MSK144 la TX resta permessa.
- **Voce 933 (IC8TEM):** Multi Answer sempre spenta all'avvio.
- **Voce 935 (IC8TEM):** uscita in TX o a metà QSO, con «Chiudi a fine QSO».
- **Voce 937 (IC8TEM):** Hound, minuti di chiamata nelle Impostazioni.
- **Voce 859 (IC8TEM):** Wait and Pounce che resta armato dopo ogni stazione, spento di serie.
- **Voce 860 (IC8TEM):** slot simultanei della Multi Answer anche in FT4, spenti di serie.
- **Voce 884 (IC8TEM):** slot ridotti con un RR73 da mandare: prima l'RR73, poi scendono.

**Finestre**

- **Voce 922 (IK0NHT, Pierluigi):** il menu si vede sempre, via la casella «Menù».
- **Voce 924 (IZ8EDJ, Oreste):** già lavorati barrati in ogni messaggio.
- **Voci 874 e 921 (IC8TEM; IZ0BTV, Simone):** avvisi a turno nel riquadro rosso; «ti chiama» resta con «CQ: nessuno».
- **Voce 864 (IC8TEM):** due temi ad alto contrasto, nero e bianco. Ritocchi a tutti i temi scuri.
- **Voci 862 e 863 (IC8TEM):** righe alterne, spente di serie; Ctrl e rotella per il carattere.
- **Voci 878, 879 e 880 (IC8TEM):** colori importati da JTDX leggibili nei temi scuri; «Colori predefiniti» come alla prima installazione; livello audio nella vista JTDX stretta.
- **Voce 931 (IC8TEM):** avviso quando il PC non ce la fa nemmeno col decoder al minimo.
- **Voce 868 (IC8TEM):** pacchetto per l'assistenza con la foto della finestra, in fondo al menu ☰.

**Log, rete e SDR**

- **Voci 939, 940, 941 e 942 (IC8TEM):** eQSL nella coda su disco; QSO corretto, domanda per rimandarlo; elenco «Non inviati» con «Rimanda»; password di eQSL nel portachiavi.
- **Voce 867 (IC8TEM):** tabella degli stati USA per banda.
- **Voce 871 (IC8TEM):** JTAlert e GridTracker ricevono anche le righe nascoste dai filtri.
- **Voce 936 (IC8TEM):** il «Close» via UDP degli altri programmi si ignora sempre.
- **Voce 872 (IC8TEM):** niente spot a PSK Reporter e LiveCQ quando riceve un KiwiSDR.
- **Voce 873 (IC8TEM):** «IZ0DZX JN61FW», il paese viene dal nominativo.
- **Voce 875 (IC8TEM):** cambiato il nominativo col profilo leggero, la chat KST e DM4X rientrano da sole.
- **Voci 881 e 882 (IC8TEM):** QSO importati senza banda; configurazioni di WSJT-X come profili completi.
- **Voce 771 (IK0NHT, Pierluigi):** doppio ascolto, «[S]» per le righe del solo SDR.
- **Voci 883 e 923 (IC8TEM; IK0NHT):** banda larga, cambio di linguetta in TX; 160 e 80 metri.

**File e memoria**

- **Voce 932 (IC8TEM):** spazio massimo per i WAV salvati, 5 GB di serie.
- **Voce 869 (IC8TEM):** ultimi 10 minuti di audio da decodificare di nuovo, spento di serie.
- **Voce 930 (IC8TEM):** impostazioni e copia rovinate: si rimette la copia di un giorno prima.
- **Voce 934 (IC8TEM):** il PC resta sveglio col Monitor acceso, solo Windows.
- **Voce 925 (IC8TEM):** con i motori MSHV più leggeri il programma impegna 71-78 MB in meno.
- **Voci 885, 886 e 887 (IC8TEM):** registro scritto a gruppi, codice morto tolto, indice di CALL3.TXT più piccolo.
- **Voce 896 (IC8TEM):** strumento per confrontare di notte due versioni sulle stesse registrazioni.
