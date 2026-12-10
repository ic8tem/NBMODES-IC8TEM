# Voce 34 (V8) — parte senza rete: stato DXCC e avviso ATNO

Ramo locale `v34-atno` (worktree `src-v34`, build `wsjtx-build-v34`), da `lavoro-locale` cdd80da1d.

## Cosa fa
- `logbook/NbmDxccStatus.hpp` (logica pura): stato DXCC dal log locale — lavorato / confermato LoTW / mai lavorato
  (ATNO), sulla banda e in totale (`WorkedBefore::counts` e `distinct_counts`, quindi rispetta filtro e azzeramento del
  log); decisione ATNO / nuova banda; freno di 10 minuti per paese+banda.
- `widgets/NbmDxccAlert.*`: notifica del desktop **senza suono** (Windows: `Shell_NotifyIcon` con `NIIF_NOSOUND`,
  perché `QSystemTrayIcon::showMessage` di Qt 5 fa suonare Windows 10) + barra di stato + riga nel registro.
- Impostazioni › Notifiche: due caselle nuove, spente di serie (`NBM/Notify/DesktopAtno`, `NBM/Notify/DesktopNewBand`).
- Aggancio: una riga in `widgets/mainwindow.cpp` accanto a `nbmNotifyBeep` (dopo `classifyDecode`), più l'include e
  una demo solo-prova (`NBM_TEST_GUI` + `NBM_DXCC_DEMO`) nel costruttore. `mainwindow_nbmlayout.cpp` NON toccato.
- Prova `test_nbm_dxcc_alert` (ADIF e cty.dat finti).

## File toccati (per l'unione)
`CMake/Sources.cmake` (una riga dopo NbmNotifyPage.cpp), `tests/unit/common/CMakeLists.txt` (in coda),
`logbook/NbmNotify.hpp`, `widgets/NbmNotifyPage.{hpp,cpp}`, `widgets/mainwindow.cpp`, `manual/manuale-{it,en}.md`
(sezione Notifiche), `docs/COMMIT-MANCANTI.md` (voce 34 e riga della tabella).

## Da fare altrove
- Traduzione italiana delle stringhe nuove (contesti `nbm::DxccAlert`, `nbm::NotifyPage`) in `translations/wsjtx_it.ts`.
- Parte online (Club Log, Telegram, credenziali): descritta in COMMIT-MANCANTI voce 34.
