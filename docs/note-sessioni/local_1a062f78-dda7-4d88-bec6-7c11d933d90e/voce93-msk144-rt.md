# Voce 93 — MSK144 in tempo reale (worktree src-v93ms, ramo v93-msk144-rt, build wsjtx-build-v93ms) — INTERROTTA per spegnimento PC
- Compilazione finita (esito 0): nbmodes.exe, msk144_gui_model, test_streaming_msk144, msk144sim. Niente commit.
- Unica modifica non salvata in commit: tests/unit/streaming/msk144_gui_model.f90, parole chiave `clean <zap> <nb>` e `gain <f>` (pulizia MS e volume RX come fastSink).
- Log IC8FAX: Ftol_MSK144 = 50 salvato dall'operatore per tutto l'8/12 e il 9/12 fino alle 14:47:36 (poi 450/500). mskrtd e il clic (nbm_msk144_pick) usano Rx ± F Tol; il display MS segna i ping su 200-2800 Hz.
  L'unica decodifica era a 1456 Hz (dentro 1500±50). Le righe in tempo reale (W) passano da nbmFastDecodeLine, che non scrive "RX MSK144:", quindi la mancanza di quella riga non prova niente.
- Tra 1.6.0 (cdd80da) e lavoro-locale nessuna differenza in hspec/mskrtd/cleaner/pick/fastSink. Le voci 73-74 sono già in 1.6.0 (il clic gira in thread: nel log ~0,1 s).
- Misure: clic (pick, F Tol 200) su msk144sim 0-30 dB: decodifiche uguali con o senza ZAP/NB2.
  Tempo reale (msk144_gui_model, Rx 1500), decodifiche per F Tol 50 | 50+ZAP+NB | 500 | 500+ZAP | 500+NB | 500+ZAP+NB e -20 dB:
  1500 Hz: 50/50/50/50/50/57; 1540: 52/52/52/52/52/50; 1560: 24/24/50/50/50/57; 1600: 0/0/44/44/44/49 (le altre righe interrotte).
  => ZAP, NB2 e volume -20 dB non tolgono decodifiche; la causa è F Tol 50 con stazioni fuori 1450-1550 Hz.
- Da fare: finire la matrice (1600 s20/s3, 1700), poi decidere se serve una correzione (es. avviso se un ping marcato è fuori Rx±F Tol); altrimenti chiudere come «nessun guasto».

## Chiusura (10/12)
- Nessun difetto del decodificatore: la causa era F Tol 50 salvato. Correzione a920aff94: MSK144 riparte sempre da 500.
- WAV del tester (431 su 803): con F Tol 50 33 righe in 15 WAV, con F Tol 500 33 righe in 16 WAV. Un periodo si decodifica solo a 500.
- Ping deboli non letti da mskrtd nemmeno a 500: li legge il clic.
- Unito in lavoro-locale (1.7.1).
