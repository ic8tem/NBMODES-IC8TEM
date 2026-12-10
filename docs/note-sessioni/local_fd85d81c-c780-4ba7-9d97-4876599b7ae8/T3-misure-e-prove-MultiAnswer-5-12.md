# T3 misure banda larga + prove simulate Multi Answer (5/12)

## Commit
- 395d281b5 Prove simulate: Multi Answer e RR73 tardivo con decodifiche finte
  - widgets/NbmMaLogic.hpp (funzioni pure, namespace nbm::ma), mainwindow_multianswer.cpp le usa (revisione: equivalente)
  - tests/unit/common/test_nbm_multianswer_sim.cpp: 21 PASS + 1 XFAIL
  - XFAIL rr73BeyondSlotsLoggedWithoutTx: con piu' RR73 che slot composeTx registra tutti gli slot, ma in aria vanno solo i primi nmax -> QSO a log senza RR73 trasmesso. Difetto preesistente, NON corretto.
- 19090bba2 T3: correzione del blocco dell'ascolto a banda larga (NbmMshvEngine + decoderms.h nbmThreadBusy)
  - DecoderMs emette EmitDecode(false) prima di azzerare thred_busy; SetDecode subito dopo tornava in silenzio -> coda ferma per sempre (WideWatch e fase tardiva). Ora attesa 20 ms x max 100, poi finished comunque; gen_ per richieste sostituite; reqMode_ per cambio modo durante l'attesa.
  - Revisione indipendente fatta. Limite noto: SetDecode torna in silenzio anche sotto le lunghezze minime MSHV (FT8 6 s, FT4 4 s, FT2 2 s), oggi nessun chiamante le passa.
  - Deve entrare nella 1.3.19.
- 53ea83982 T3: misura RAM/CPU (docs/REQUISITI-IC8TEM.md, sezione «T3 – misura» dopo D11; righe T3 aggiornate)
  - La riga S4 rtl_tcp (riga 46) nel working tree NON e' mia: lasciata fuori dal commit.

## Risultati (binario t3-bin-19090bba2, 2 core logici = 1 core fisico i7-7700)
CPU % dei 2 core logici: FT8 5/10/20 = 8,5/17,4/39,0; FT4 = 6,2/16,8/38,4; FT2 = 17,8/43,9/50,3 (FT2 20: solo 62% decodificato, tetto = 1 thread MSHV).
RAM nbmodes 147-186 MB (base 109), impegnata 687-732 MB (base 620); decoder 18 MB.
Consigliati PC vecchio: 8 FT8, 8 FT4, 4 FT2 (misti: FT2 conta doppio, max 8).

## Da sistemare (non fatti)
- NBM/Wide/Mode salvato ma non ripristinato all'avvio (sempre FT8).
- Riga di stato: «N periodi saltati» sovrascritta dalla decodifica dopo.
- Ascolto multimodo FT8+FT4 insieme (richiesta IC8TEM 5/12): job.mode e setMode per periodo gia' ci sono; mancano modo e periodo per canale in WideWatch (addSamples usa mode_ unico).

## Strumenti (scratchpad, possono sparire)
C:\Users\IC8TEM\AppData\Local\Temp\claude\s\066948269991\scratchpad\t3\ : gen_iq.py, run_t3.ps1 (-Bin), batch.ps1, uia.ps1, analyze3.py, run_fx_*.csv/.log

## Aggiornamento 5/12 pomeriggio: ascolto multimodo FT8+FT4(+FT2)
- 8c5ed22f1: multimodo (modi «FT8+FT4», «FT8+FT4+FT2» nella finestra, o per frequenza: «14.074, 14.080 FT4»); corsie per canale e modo;
  modo salvato riparte all'avvio; saltati restano in stato. Test test_nbm_wide_modes 6/6 (3 stringhe nuove da tradurre).
- 2e34cf32e: le righe FT8/FT4 di MSHV arrivano un passaggio di coda dopo la fine: finivano sul periodo dopo. Corretto (fine differita + runGen_).
- 1006c3745: REQUISITI aggiornato (sezione «T3 – misura», righe T3). 94e601987: solo un commento.
- Verifica col binario t3-bin-2e34cf32e, file misto 20 canali, tabella letta (500 righe): 489 giuste, 9 dal canale vicino
  (DF>3000 Hz, RF giusta), 2 a priori sbagliate dello stesso segnale, 0 sul periodo/modo sbagliato. CPU 19,3% (10 ch), 43,6% (20 ch).
- Script in scratchpad t3/: verify_table.ps1 + check_table.py (lettura tabella via UIA e confronto col file).
- Da valutare: righe doppie tra canali vicini con «Riempi» a 2,8 kHz (si potrebbe tenere solo DF 200-3000 Hz quando il canale sopra c'e').
