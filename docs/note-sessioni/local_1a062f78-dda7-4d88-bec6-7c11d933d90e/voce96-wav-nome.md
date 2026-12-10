# Voce 96 — WAV col nome del periodo dopo? (sessione v96, 9/12)

Worktree `src-v96`, ramo `v96-wav-nome` (da lavoro-locale d9f20ecab), ancora senza modifiche e senza commit.

## Esito: i nomi dei WAV sono giusti; sbagliata è la decodifica del clic del display MS
Prove sui WAV e sul log del tester (copie nello scratchpad della sessione 93, mai nel repository):
- Le righe W in tempo reale tornano con il file dello stesso nome:
  - 151800 18,4 s SM7WW → `151800.wav` a 18,3 s;
  - 160100 21,6 s → `160100.wav`;
  - 174930 17,6 s 4O7XX → `174930.wav`.
  Nei file vicini non c'è niente.
- Periodi di TX (15:16:30, 15:17:30, 15:18:30): mancano i file 151630, 151730 e 151830. Gli altri file sono scritti alla fine del loro periodo.
- IK8IUQ trasmette nei periodi :00, con segnale continuo (troposfera):
  - è in `161700`, `161800` e `161900.wav` per tutti i 30 s;
  - non c'è in nessuno dei file :30;
  - le decodifiche in tempo reale (PSK spot) di IK8IUQ arrivano solo fra :00 e :29.
- Le righe «Display MS, decodifica dal clic: 161630 … CQ IK8IUQ» delle 16:17:00 sono false attribuzioni.

## Causa probabile
`nbm_msk144_pick` (`lib/nbm_mskpick.f90`) chiama lo stesso `mskrtd` di `hspec`:
- `mskrtd` ha uno stato `save`: cdat, pnoise, tsec0, msglast, recent_shmsgs…;
- il clic gira in un thread a parte (`QtConcurrent`, `nbmPingPick`) protetto da `pickMutex`, che serializza solo i clic fra loro;
- `hspec`/`mskrtd` intanto gira nel thread principale sull'audio del periodo nuovo.

Al cambio di periodo la decodifica automatica del periodo appena finito (`runAuto`) corre insieme a `mskrtd` in tempo reale sul periodo nuovo. Così escono righe del periodo nuovo con l'ora del periodo vecchio. Senza TX succede a ogni periodo; dopo una TX `mskrtd` non ha segnale e il problema non si vede.

## Correzione proposta (non fatta)
- Un mutex comune per tutte le chiamate a `mskrtd`: `hspec` in `fastSink` e `nbm_msk144_pick`.
- In alternativa, il clic nel thread principale fra un blocco e l'altro.
- QtTest/banco: due thread che chiamano `mskrtd` su audio diversi non devono mai restituire il messaggio dell'altro.

## Aggiornamento (9/12 sera): FATTA
- Commit 40963d21f sul ramo v96-wav-nome (da lavoro-locale 4bc843251), niente push.
- Correzione: lock comune per mskrtd con precedenza a hspec, più lo stato in copia durante il clic.
- QtTest test_mskrtd_threads: fallisce senza la correzione, passa con la correzione.
- Prova in --test-mode fatta. Dettagli in memoria/voce-96-mskrtd-clic.md.
