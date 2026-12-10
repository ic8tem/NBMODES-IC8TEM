# Voce 117 – SuperFox riconosciuto anche in FT8 normale (10/12)

- Ramo `v117-superfox` (worktree `src-v117`, build `wsjtx-build-v117`, script `build-v117.sh` -j 1), da `rel172`. Resto della voce 7 (Hound automatico).
- Perché non si vedeva: in FT8 normale `b_superfox` è falso e `ft8_engine_kernel` non chiama mai `sfrx_decode`; il SuperFox (750-2260 Hz, 151 simboli QPC) non somiglia all'FT8, quindi nessuna riga.
- Soluzione senza toccare il decoder SuperFox ufficiale: `lib/nbm_sfprobe.f90` chiama `sfrx_decode` così com'è (sincronia 750 ± 200 Hz) con un suo «sink» che scrive le righe in `nbm_superfox.txt` (cartella temporanea), non in Attività di banda come FT8.
- Condizioni nel kernel: bit 25 di `nexp_decode` (bit 24 = AGCc), FT8 (`nmode` 8), `nzhsym` 50, periodo pari, non Fox/Hound, non riprova (`nagain`), non EME.
- Finestra: `widgets/mainwindow_superfox.cpp`. Menu Modo › «Riconosci il SuperFox anche in FT8 normale» (`NBM/SuperFoxProbe`, accesa di serie solo con ≥ 4 thread: costa una decodifica in più ogni 30 s). Il file si legge in `finishDecodeUi` e si cancella.
- Righe in Attività di banda: «SuperFox HHMMSS snr  messaggio», sfondo giallo. Il doppio clic su una riga SuperFox NON chiama in FT8: passa in Hound SuperFox (RX 750, DX = Fox, TX spento). Aggancio in testa a `handleDecodeSelection`.
- Hound automatico (voce 7): `HoundAuto::Decode::superFox`; solo righe marcate possono riconoscere un SuperFox (2 periodi), mai i messaggi FT8 normali. Al passaggio si accende/spegne il SuperFox della configurazione (`toggle_SF`) secondo il tipo di Fox e al ritorno (anche uscita a mano) si rimette com'era. Prima un Fox classico con il SuperFox acceso finiva in Hound SuperFox.
- Prove: `test_hound_auto_tracker` (7 prove nuove `superFox*`), `test_nbm_sfprobe` (Fortran: SuperFox finto dal trasmettitore ufficiale → righe; rumore e portanti a 750 Hz → nessuna riga). Con un argomento scrive il WAV del SuperFox finto per la prova a vista.
- Trappola: `superfox_callback` ha `user_context` non usato → `-Wno-unused-dummy-argument` per `lib/nbm_sfprobe.f90` in `CMake/Sources.cmake`.

## Stato al 10/12 (INTERROTTO: cambio di account di IC8TEM)
- Commit «INTERROTTO:» sul ramo `v117-superfox`. Codice tutto scritto; compilazione fermata a mano a meta' (-j 1).
- Compilati senza errori: `lib/nbm_sfprobe.f90`, `lib/ft8_engine_kernel.f90` (con l'aggancio). NON ancora compilati: `HoundAutoTracker.cpp`, `widgets/mainwindow_superfox.cpp`, `mainwindow*.cpp`, le due prove.
- Da fare: finire `bash build-v117.sh` (il CMakeCache c'e', riparte da dove si e' fermata), eseguire `test_hound_auto_tracker` (offscreen, QT_QPA_FONTDIR) e `test_nbm_sfprobe` (prima prova vera: verifica che il SuperFox finto a -12 dB si decodifichi e che rumore/portanti non diano righe; se il finto non si decodifica controllare tempo di inizio 0,5 s e ampiezza 60), prova a vista con il WAV scritto da `test_nbm_sfprobe <nome>.wav` (nome tipo 261210_120000.wav, periodo pari) aperto in `avvia-prova.sh wsjtx-build-v117 --test-mode --rig-name=prova-v117`, riga in «Rami pronti» di COMMIT-MANCANTI con i numeri.
