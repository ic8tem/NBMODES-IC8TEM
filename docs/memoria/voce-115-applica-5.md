# Voce 115: «Applica» 4 su 5 (resto della voce 22)

Ramo `v115-applica-5` (da rel172), 10/12. Build `wsjtx-build-v115`, script `build-v115.sh` (-j 1).

- Ascolto a banda larga (`widgets/NbmWideWatch.*`, parti pure in `widgets/NbmWideModes.hpp`, canali in `Audio/NbmSdrInput.cpp` `applyDial`).
- Perché un canale spariva: l'SDR salta i canali che non stanno nella sua banda (`IqChannel::inBand`: audio 100-4900 Hz entro ±fs/2 dal centro) e lo diceva solo nel registro («fuori banda N»).
- Errore vero trovato: un numero in kHz senza unità («14074») diventava 14074 MHz = canale a 14 GHz, fuori banda, saltato zitto. Ora un numero 1800-54000 che letto in kHz cade in una banda HF/6 m è kHz (`looksLikeHfKHz`); 1296, 2400, 3400, 5760, 10368, 10489.5 restano MHz.
- Seconda correzione: con l'SDR usato solo per la banda larga (niente canale principale né secondo, non IC-7610) il centro si sposta dove ci stanno tutti i canali, se la loro distesa ci sta (`wide::wideCenter`, riga dello zero fuori dall'audio dei canali). Prima restava il centro delle impostazioni.
- Avviso: segnale `SdrAudioInput::wideBand(fuori, loRf, hiRf)` mandato quando cambia; la finestra mostra un riquadro rosso (`nbmErrorBanner`) «Fuori dalla banda dell'SDR (a-b MHz), non decodificati: canale 5 (24.915 MHz)… Spostare il centro…» (max 6 nomi, poi «e altri N»); LOG_WARN con le frequenze.
- Il criterio della finestra (`wide::channelInBand`) è provato uguale a `IqChannel::inBand` (la prova linka `lib/nbm_iqchan.cpp`).
- Le stringhe dell'avviso stanno in `NbmWideModes.hpp` con `QCoreApplication::translate("nbm::WideWatch", …)` non letterale: lupdate non le trova, sono messe a mano in `wsjtx_it.ts`.
- Con la lista di serie (14 frequenze su 7 bande) e un SDR a 192 kS/s l'avviso elenca quasi tutti i canali: è giusto, non è un difetto.

## Stato 10/12 (INTERROTTO, commit 9fc37a677)
- Codice e prova scritti e committati; test_nbm_wide_modes 15/15 compilato a mano con g++.
- Build `wsjtx-build-v115` fermata al 79% (`bash build-v115.sh` la riprende, -j 1): NbmSdrInput, NbmWideWatch, mainwindow_nbmlayout non ancora compilati.
- Mancano: compilazione completa, ctest (WSJT_ENABLE_TESTS=ON c'è già nello script), prova a vista con `avvia-prova.sh wsjtx-build-v115 --test-mode --rig-name=prova-v115`, prova con un SDR vero.
