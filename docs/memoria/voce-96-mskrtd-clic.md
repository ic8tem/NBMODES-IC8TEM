# Voce 96 — MSK144: righe del periodo nuovo con l'ora del periodo vecchio

Stato: scritta e provata, commit sul ramo `v96-wav-nome` (da lavoro-locale 4bc843251), niente push.
Worktree `src-v96`, compilazione in `wsjtx-build-v96`, script `build-v96.sh`.

## Il sospetto iniziale era sbagliato
- La voce era nata come «il WAV prende il nome del periodo dopo».
- I nomi dei WAV sono giusti. Le prove:
  - le righe W tornano sempre con il file dello stesso nome;
  - per i periodi di TX non c'è nessun file;
  - le decodifiche in tempo reale (PSK spot) di IK8IUQ cadono solo fra :00 e :29, e il suo segnale sta solo nei file :00.
- Sbagliate erano le righe «Display MS, decodifica dal clic: 161630 …» delle :00.

## Causa
- `nbm_msk144_pick` (clic e decodifica automatica di fine periodo del display MS) gira in un thread a parte.
- Chiama lo stesso `mskrtd` di `hspec`, cioè il tempo reale nel thread principale.
- `mskrtd` ha stato `save` (cdat, rumore, dupe-check) e non è rientrante.
- Il `pickMutex` serializzava solo i clic fra loro.
- Al cambio di periodo le due chiamate si mescolano: il clic restituisce il messaggio che il tempo reale sta leggendo nel periodo nuovo.

## Correzione
- `lib/nbm_mskrtd_lock.c`: un lock solo per tutte le chiamate a `mskrtd`.
  - `hspec` usa `nbm_mskrtd_lock_live`.
  - Il clic usa `nbm_mskrtd_lock`, per ogni finestra, e cede il passo se il tempo reale aspetta.
  - Lezione: il lock di Windows (SRW) non è equo. Senza la precedenza il clic se lo riprendeva subito e `hspec` restava fermo fino a 2,4 s.
- `nbm_msk_pick_call=1` (modulo `nbm_mskavg`): `mskrtd` lavora su una copia dello stato. A fine chiamata rimette tsec0, nutc00, pnoise, msglast e nsnrlast del tempo reale.

## Prove
- QtTest `tests/unit/msk/test_mskrtd_threads.cpp`, sul campione `samples/MSK144/181211_120500.wav` (è da 15 s, non da 30).
  - Il tempo reale gira su `hspec`, il clic su rumore puro.
  - Senza correzione: il tempo reale perde la decodifica K1JT WA4CQG.
  - Con la correzione: passa, e `hspec` resta fermo al massimo 574 ms.
- La prova dura ~50-130 s col PC carico: per questo `QTEST_FUNCTION_TIMEOUT=840000`.
- Trappola: gli eseguibili delle prove non scrivono sulla console di Git Bash. Usare `-o file.txt,txt`.
- In `--test-mode` (rig prova-v96): `NBM_TEST_GUI=1 NBM_PING_DEMO=<wav>` fa il clic sul periodo intero in thread. Nel registro: «094000 K1JT WA4CQG».
- Resta da provare in aria, in MSK144 senza TX: alle :00 e alle :30 le righe del clic devono avere l'ora del periodo giusto.
