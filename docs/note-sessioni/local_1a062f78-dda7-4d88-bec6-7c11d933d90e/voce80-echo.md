# Voce 80: Own Echo col Tx Shift come MSHV (in corso)

Ramo `v80-echo-txshift` (worktree src-v80, build wsjtx-build-v80, script build-v80.sh), da lavoro-locale e134a447c.

## Cosa si è scoperto
- La formula di MSHV (Own Echo: RX = Sked + eco propria, TX = Sked + Tx Shift) è **già** in lavoro-locale dal banco 25-27-76 (commit 4bdf5904d, `Astro::dopplerCorrection` case 3) ed è confrontata in test_astro.
- **Difetto trovato**: in `Astro::astroUpdate` `correction.shift=ibShift` veniva copiato PRIMA di leggere il Tx Shift, e `ibShift` non era inizializzato. Così, al primo giro o appena si accende o cambia lo shift, lo scarto dell'eco (`echoAudioOffset`, CFOM/Own Echo) esce di milioni di Hz.

## Fatto (commit «in corso»)
- `widgets/nbm_echo_txshift.hpp`: funzioni pure txShiftHz, ownEchoCorrection, echoAudioOffset; le usa astro.cpp.
- astro.cpp/astro.h: shift letto prima di copiarlo; `ibShift {0}`.
- `tests/unit/common/test_echo_txshift.cpp` registrata in CMakeLists (shift 0, +2, -600, ±999,999 MHz, con e senza Doppler).
- Manuale it/en (riga EME), guida en vhf-features (Own Echo), riga 80 di COMMIT-MANCANTI (la colonna stato dice ancora «ESITO»: va riempita).
- Prova a vista: NBM_GRAB_VIEW accetta `echo`, `astro`, `ownecho`; NBM_GRAB_ASTRO=<png> salva la finestra Astro.

## Passo successivo
1. Finire la compilazione: `NBM_TARGETS="wsjtx test_echo_txshift test_astro" bash build-v80.sh` (log build-v80-1.log), poi eseguire test_echo_txshift e test_astro.
2. Prova a vista: un primo avvio per creare l'ini (qttest/NBMODES-IC8TEM - prova-v80 - test), poi impostare [Astro] ShiftValue=2 e MyGrid. Infine avviare con NBM_TEST_GUI=1 NBM_GRAB=… NBM_GRAB_ASTRO=… NBM_GRAB_VIEW=echo,astro,ownecho tramite avvia-prova.sh wsjtx-build-v80 --test-mode --rig-name=prova-v80, con timeout.
3. Riempire «ESITO» nella riga 80 e fare il commit finale.

## Stato 9/12 sera (fermato da IC8TEM per upgrade memoria)
- 18f1f32e7 compilato: test_echo_txshift 13/13, test_astro 24 passate e 1 saltata. Foto in NBMODES-build/v80-shots (echo-principale.png, echo-astro.png; ini di prova-v80 gia preparato).
- Nella foto la riga Tx dello sked restava 144,120 invece di 146,120: corretto nel commit successivo (show_sked_tx), NON ancora compilato.
- Prossimo passo: rilanciare build-v80.sh con NBM_TARGETS="wsjtx test_echo_txshift test_astro", le due prove e la foto (stesso comando), riempire ESITO nella riga 80 e fare il commit finale.
