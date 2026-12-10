PIANO T1 – SECONDO GIRO (meno RAM e CPU, nessuna decodifica persa)
Per IC8TEM. Punto di partenza (30/11, FT8 su 40 m): nbmodes.exe 212,5 MB e 4% CPU; nbmodes-decoder.exe 70,8 MB.
Due parole usate qui sotto:
- "RAM vera" (working set) è la memoria fisica occupata davvero, cioè la colonna "Memoria" di Gestione attività.
- "Prenotata" (commit) è la memoria promessa a Windows. Conta sul limite RAM + file di paging, e su un PC Win7 con 4 GB è quella che fa saltare tutto.

| # | Cosa | Dove (file:riga) | Tipo | Processo | Risparmio stimato | Rischio | Ore |
|---|------|------------------|------|----------|-------------------|---------|-----|
| 1 | Fase tardiva MSHV: crea 6 decoder FT8 + 1 SuperFox ma ne usa 1 | mshv/HvDecoderMs/decoderms.cpp:632-668, 40, 2773-2821 | RAM | GUI | ~110 MB prenotata, ~27 MB RAM vera | basso | 2 |
| 2 | Tabelle MSK144 (12,6 MB) riempite anche in FT8/FSK441/JTMS/ISCAT | decoderms.cpp:185-186; decodermsk144.cpp:179-196 | RAM | GUI | 12,6 MB RAM vera per motore (25 MB prenotata) | basso | 2-3 |
| 3 | Array JT65/Q65 e buffer da 130 s mai usabili dal motore NBMODES | decoderms.h:738,1197-1198,1221; NbmMshvEngine.cpp:18-28 | RAM | GUI | ~78 MB prenotata per motore, ~0 RAM vera | basso | 3 |
| 4 | Lista locatori G7VRD: ogni 10 min riscrive e rilegge tutto CALL3.TXT | widgets/NbmG7.cpp:143-144, 311-391, 86 | RAM+CPU | GUI | picco di 30-50 MB ogni 10 min eliminato; 0,5-1 s di CPU | basso | 3-4 |
| 5 | Logbook "già lavorati": copia completa tenuta nel risultato del caricamento | logbook/WorkedBefore.cpp:1338,1350-1351,1432 | RAM | GUI | ~30-35 MB RAM vera | basso | 1-2 |
| 6 | Decoder della fase tardiva azzera 43 MB per un file FT8 di 0,36 MB | lib/jt9.f90:479,525 | RAM+CPU | decoder | picco di 43 MB per periodo, 5-15 ms | basso | 1 |
| 7 | Array dd da 86 MB nel decoder, serve solo a JT9+JT65 | lib/decoder.f90:40,48,195 | RAM | decoder | ~83 MB prenotata, RAM vera ~0 | nullo | 0,5 |
| 8 | Cascata OpenGL accesa in automatico anche sui PC da 4 GB | widgets/NbmGpu.cpp:219-233; widgets/plotter.cpp:174-211 | RAM+CPU | GUI | 10-40 MB (da MISURARE) | nullo | 1 |
| 9 | Motori MSHV mai liberati; il distruttore non cancella i sotto-decoder | mainwindow_late.cpp:117; decoderms.cpp:245-248; NbmMshvEngine.cpp:80-87 | RAM | GUI | solo dopo un cambio modo: 115-240 MB prenotata | medio (liberare solo quando il motore è fermo) | 3 |
| 10 | Logbook: 15 indici, 10 superflui; banda e modo copiati per ogni QSO | WorkedBefore.cpp:195-288, 918 | RAM | GUI | 12-17 MB RAM vera | medio | 6-8 |
| 11 | Aggiornamento giornaliero CALL3: picco grosso 20 s dopo l'avvio | widgets/NbmCall3.cpp:111-137; mainwindow.cpp:2190-2193 | RAM | GUI | picco di 40-70 MB una volta al giorno | basso | 3 |
| 12 | Utenti LoTW: copia doppia nel risultato e voci "gonfiate" a 16 byte | Network/LotWUsers.cpp:36-67,134,151 | RAM | GUI | ~4,7 MB | nullo | 1 |
| 13 | Stati USA in una tabella pesante (92.754 voci) | logbook/AD1CCty.cpp:180, 823-843 | RAM | GUI | ~4 MB RAM vera, 12-16 MB all'avvio | nullo | 2 |
| 14 | Produttore audio con un blocco dec_data completo (gli serve solo d2) | ReceiveAudio.hpp:46,94 | RAM | GUI | ~5 MB prenotata | nullo | 1 |
| 15 | Cascata: due strati trasparenti a piena finestra fusi a ogni movimento del mouse | widgets/plotter.cpp:117-120,150-167,1125 | CPU+RAM | GUI | 3,2 MB; 30-120 ms/s col mouse sopra | nullo | 3 |
| 16 | Storico cascata largo 2048 px, fatto scorrere tutto a ogni riga | plotter.cpp:22,232,136; lib/plotsave.f90:34-36 | CPU+RAM | GUI | 2-6 MB; 1-3 ms/s; resize molto più leggero | basso | 5 |
| 17 | Fase tardiva senza limite di tempo: può sovrapporsi al periodo dopo | mainwindow_late.cpp:94-101,173,193,219,230 | CPU | entrambi | conta solo sui PC lenti a 2-4 core | basso | 4 |
| 18 | Regolatore D11: livello 0 al 100% dei candidati; il test interno al 60% dà le stesse righe | NbmDecodeLoad.hpp:16-21 | CPU | decoder | -6% tempo di decodifica FT8 | medio (da validare) | 0,5+test |
| 19 | Piccoli timer della GUI: stili rifatti ogni secondo, NTP 4 volte/s, barra periodo 5 volte/s, pill bande, mockup | mainwindow.cpp:9178,9284,4371,4396; mainwindow_nbmlayout.cpp:1829-1850,666-712,2147-2187,2401-2427 | CPU | GUI | in tutto ~2-5 ms/s e ~5-9 risvegli/s | nullo | 3 |
| 20 | Spettro ss (5 MB) copiato in memoria condivisa per i modi che non lo leggono | DecoderIpc.cpp:444-451 | CPU | entrambi | piccolo (~6 MB di pagine condivise) | basso | 2 |
| 21 | Scansione di tutto wsjtx.log per ogni riga decodificata (solo con le opzioni Hide/Highlight/pounce) | mainwindow.cpp:17423-17434,3490,17863,18070 | CPU | GUI | 0 di default; centinaia di ms/periodo con log grandi | nullo | 3 |
| 22 | Casi rari: WideWatch lavora a finestra chiusa, Decodium riprovato ogni 15 s su Win7, "Chi mi sente" interroga ogni 5 min, cluster, logger opzioni ogni 10 s | NbmWideWatch.cpp:165,181-207; mainwindow_late.cpp:182-193; mainwindow_nbmnew.cpp:289; mainwindow_nbmlayout.cpp:4475,2010-2040 | CPU | GUI | solo se usati | nullo | 4 |

DA FARE PER PRIMI, E PERCHÉ
1) #1 + #2 insieme, nello stesso file decoderms.cpp. Danno il guadagno più grande sulla RAM vera nell'uso normale FT8 (~40 MB) e ~135 MB di prenotata. Le decodifiche non cambiano: i decoder 1-5 non vengono mai chiamati (nthr=1). Attenzione per #2: le tabelle MSK vanno inizializzate dopo DEC_SAMPLE_RATE (decoderms.cpp:679-680) e di nuovo a ogni ritorno in MSK144.
2) #5. Si toglie una copia intera del logbook (~30 MB) in un'ora o due, senza toccare la logica.
3) #4. Toglie il "dente di sega" che si vede nel log RISORSE (+37..+41 MB a hh:x0:55). I locatori imparati sono già in memoria (overlay_), quindi la rilettura non serve.
4) #3 + #7 + #6. Lavoro breve, solo sulla memoria prenotata e sui picchi. Fanno la differenza sui PC Win7 da 4 GB con file di paging piccolo. Per #7: dd(60*12000), non 52*12000. Per #6: azzerare almeno 180000 campioni anche in FT4.
5) #8. Va prima misurato (vedi sotto): se il driver OpenGL pesa davvero 10-40 MB, sui PC da 4 GB si passa la cascata alla CPU, e #15 la rende anche più leggera.
#9 va fatto solo insieme alla correzione del distruttore di DecoderMs: liberare il motore senza quella correzione fa CRESCERE la memoria.

COSA MISURARE SUL PC VERO (prima e dopo ogni passo)
In Gestione attività > Dettagli, aggiungere le colonne "Working set privato", "Dimensione commit" e "CPU", per nbmodes.exe e nbmodes-decoder.exe. Per i picchi usare le righe RISORSE del log verbose.
- FT8 in ascolto, tra un periodo e l'altro: RAM vera e prenotata dopo 5 min, cioè dopo almeno una fase tardiva (#1, #2, #3, #5, #7). Atteso: GUI -40 MB vera, circa -220 MB prenotata.
- FT8 che decodifica (banda piena): numero di righe decodificate per periodo, che non deve calare. Tempo della decodifica finale nel log D11, CPU media su 10 min. Righe RISORSE alle hh:x0:55 per il picco G7 (#4). Picco del decoder della fase tardiva (#6).
- Stesso set di WAV FT8 rielaborato prima e dopo, per contare le righe. Per #18 serve anche un set da contest prima di cambiare il default.
- MSK144: le decodifiche devono restare uguali (le tabelle ora si creano solo qui). Passare da FT8 a MSK144 e tornare a FT8 più volte: la RAM non deve salire a ogni giro.
- Modi MS di MSHV (FSK441/JTMS/ISCAT/JT6M) e doppio ascolto: RAM vera con 1, 2 e 3 motori attivi (#2, #3). Cambio FT8 -> FT4 -> modo MS: la prenotata non deve accumularsi (#9).
- Cascata: RAM e CPU con Vista > "Sempre con la CPU" acceso e spento (#8), CPU tenendo il mouse fermo sopra la cascata (#15), tempo di un ridimensionamento della finestra (#16).
- Ascolto largo (WideWatch con SDR): CPU e RAM con la finestra aperta, poi chiusa (#22). La CPU deve tornare al valore di riposo.
- Avvio a freddo del giorno dopo: picco al ventesimo secondo, quando partono insieme l'aggiornamento CALL3, il logbook e LoTW (#11).
Fuori da T1, ma da guardare a parte: lib/jt65_host_support.f90:19-34 legge solo le prime 10.000 righe di CALL3.TXT (che ne ha 296.165, in ordine alfabetico), quindi la ricerca profonda JT65 vede solo i nominativi fino a circa la "D".
