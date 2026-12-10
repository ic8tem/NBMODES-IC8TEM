# Voce 80 – Own Echo col Tx Shift, come MSHV

Ramo `v80-echo-txshift`, worktree `src-v80`, build `wsjtx-build-v80` (script `build-v80.sh`).
Commit finale `5ae13d7c1` (prima `18f1f32e7` e `ff9b2e768`): compila, prove verdi, foto fatta.
Non ancora unito né spinto.

## La formula (come MSHV-IC8TEM, HvAstroDataW::ComputeDoppler)
- Own Echo: RX = Sked + eco propria (dop00); TX = Sked + Tx Shift.
- MSHV aggiunge il Tx Shift alla sola TX, in tutti i metodi.
- Lo shift compensa il transverter: in aria la TX resta sullo sked.
- L'eco torna a sked + dop00, dove ascolta la RX: in audio cade sul tono (scarto 0), con o senza shift.
- Lo scarto in audio è dop00 + (tx − shift) − rx: lo shift va tolto.

## Dove sta nel codice
- La formula era già in lavoro-locale dal banco 25-27-76 (commit `4bdf5904d`).
- `widgets/nbm_echo_txshift.hpp`: funzioni pure `txShiftHz`, `ownEchoCorrection`, `echoAudioOffset`.
- `widgets/astro.cpp`: `Astro::dopplerCorrection`, case 3 (Own Echo), le usa. `Astro::echoAudioOffset` le delega.
- `widgets/astro.cpp`, `Astro::astroUpdate`: calcola `ibShift` e `correction.shift`.
- `widgets/mainwindow.cpp`, `MainWindow::astroUpdate`: arrotonda al passo della radio e calcola `m_echoAudioOffset`. Il blocco Echo del decoder passa nDop ad avecho.

## Difetti trovati e corretti
- `correction.shift = ibShift` veniva copiato PRIMA di leggere il Tx Shift dalla finestra.
- E `ibShift` non era inizializzato.
- Effetto: al primo giro, o appena si accendeva o cambiava lo shift, lo scarto dell'eco (CFOM/Own Echo) usciva di milioni di Hz.
- Ora lo shift si legge prima e `ibShift {0}`.
- Riga «Tx» dello sked nella finestra Astro: si aggiornava solo al cambio di frequenza, non al cambio dello shift. Corretto con `show_sked_tx` (in `ff9b2e768`, provato: Tx 146,120 con Rx 144,120 e shift 2 MHz).
- Nota: `EnableShift` si salva ma non si rilegge all'avvio (riga commentata, come in WSJT-X).

## Come si prova
- `test_echo_txshift` (QtTest, in `tests/unit/common`): shift 0, +2, −600, ±999,999 MHz, con e senza Doppler, passo della radio, MHz→Hz. 13/13.
- `test_astro`: confronto dei metodi con le formule MSHV. 24 passate, 1 saltata.
- L'output delle QtTest su Windows non compare in console: usare `-o file.txt,txt`.
- Prova a vista (solo con `NBM_TEST_GUI`):
  - `NBM_GRAB_VIEW=echo,astro,ownecho` sceglie il modo Echo, apre Astro e accende Doppler tracking, Own Echo e Tx Shift;
  - `NBM_GRAB_ASTRO=<png>` salva la finestra Astro.
- Ini di prova: `qttest/NBMODES-IC8TEM - prova-v80 - test`, con `[Astro] ShiftValue=2` e `MyGrid`.
- Foto in `NBMODES-build/v80-shots`.

## Stato
- Finita il 9/12. Resta solo l'unione in lavoro-locale, quando IC8TEM lo decide.
