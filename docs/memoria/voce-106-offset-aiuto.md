# Voce 106 — aiuto sul segno dell'offset del transverter (10/12 notte)

- Ramo `v106-offset-aiuto` (da `lavoro-locale` b9f683a72), worktree `src-v106`, compilazione `wsjtx-build-v106`.
- Regola: **offset = frequenza della radio − frequenza mostrata** (radio a 144 MHz per mostrare 10368 → −10224 MHz;
  QO-100 radio a 432 per mostrare 2400 → −1968 MHz). È lo stesso conto di `FrequencyAdapter::Projection::encode`
  (radio = mostrata + offset).
- Il conto sta in `models/TransverterOffset.hpp` (solo intestazione): `offset_for`, `radio_frequency`, `shown_frequency`;
  0 = la radio andrebbe a zero o sotto (segno sbagliato).
- Impostazioni › Frequenze, riquadro Stazioni: sotto la tabella una riga d'aiuto (`transverter_offset_help_label`) con la
  formula, l'esempio e l'anteprima della riga scelta «3cm: per mostrare X MHz la radio andrà a Y MHz (TX Z MHz)».
  La frequenza d'esempio è quella di lavoro della banda nella lista Frequenze (filtrata per modo), altrimenti l'inizio banda.
  Fumetti con formula ed esempio su celle e intestazioni di Offset e TX offset. Traduzioni solo in `wsjtx_it.ts`.
- Prova QtTest `test_transverter_offset` (conto + confronto con FrequencyAdapter senza taratura).
- Foto: `foto-v106.sh` usa `NBM_GRAB_VIEW=freqsettings` (nuovo, solo prove): apre le Impostazioni, aggiunge una riga
  Stazioni da `NBM_GRAB_STATION=banda:offset_Hz`, salva `NBM_GRAB_SETTINGS` e il testo dell'aiuto in `<foto>.txt`,
  poi Annulla (niente salvato).
- Esito (10/12 mattina, oltre la consegna delle 5.30): commit **56b536799** sul ramo `v106-offset-aiuto`, senza push.
  Compila (log `build-v106-1.log` e `-2.log`); `test_transverter_offset` 9/9, `test_frequency_adapter` 114/114;
  ctest completo NON lanciato. Foto e testi in `v106-shots/dopo` (3cm −10224 → 144,200; 2m −116 → 28,170;
  2m −1000 → avviso del segno).
- Lezione: negli script node scritti con heredoc, `\n` dentro un template JS diventa un vero a-capo nel C++
  (stringhe spezzate, errore «missing terminating "»). Meglio `String.fromCharCode(92)` o lo strumento Edit.
- Non fatto: la colonna Offset resta stretta («-10.22… MHz», a capo) perché l'ultima colonna (Offset TX) prende
  tutto lo spazio; già così prima della voce 106. Le altre 36 lingue non hanno le stringhe nuove (le vedono in inglese).
