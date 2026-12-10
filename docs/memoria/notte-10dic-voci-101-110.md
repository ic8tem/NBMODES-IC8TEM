# Notte 9-10/12: voci 101-110 (una sessione per voce)

IC8TEM, 9/12 ore 23: «scegli altri 10 commit che mancano di essere programmati e procedi, aprendo singole sessioni per ogni commit».
Le sessioni le ha aperte la sessione della voce 98, che le coordina. Quando una voce è completa, la sessione viene archiviata e se ne aprono altre.

## Regole comuni (oltre a `memoria/regole.md`)
- Solo italiano, anche nei commit. Commit con la riga finale `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Niente push.
- Worktree proprio:
  `git -C NBMODES-build/src-fix worktree add ../src-vNNN -b vNNN-<nome> lavoro-locale`
  La voce 101 parte invece da `v99-wp-menu`.
- Compilazione in `wsjtx-build-vNNN` con `-j 2`. Lo script si copia da `NBMODES-build/build-v98.sh`: cambiare solo le cartelle; con `NBM_TARGETS` si compilano solo i bersagli scelti.
- Il programma si avvia solo con `bash avvia-prova.sh wsjtx-build-vNNN --test-mode --rig-name=prova-vNNN`, sempre con `timeout`. Le foto si fanno come in `NBMODES-build/foto-v98.sh`.
- Le prove QtTest in offscreen vanno lanciate con `QT_QPA_FONTDIR=C:/Windows/Fonts`; l'uscita si cattura con `-o file,txt`.
- Si aggiungono i file uno per uno. Mai `docs/OSSERVAZIONI-IC8TEM.md`, mai `receive-reference-apply.dat`, mai dati personali.
- Prima di consegnare: riga nel proprio `docs/COMMIT-MANCANTI.md` (in «Rami pronti») e `memoria/voce-NNN-<nome>.md`.
- Consegna entro le 5.30 del 10/12: alle 6.30 si compilano la 1.7.0 (beta tester) e la 1.7.1 (con i collaudi guidati IC-7300 HF). Si unisce solo ciò che è committato, compilato e provato.
- Il resoconto finale dice: hash, ramo, prove (numeri), foto, cosa non è verificato.

## Voci
| N. | Ramo | Cosa |
|---|---|---|
| 101 | v101-wp-collaudo | Collaudo delle impostazioni di Wait & Pounce e del tasto destro su Abilita TX (aggancio del DX della casella) |
| 102 | v102-collaudo-ic7300 | Collaudi guidati IC-7300 in HF (per la 1.7.1) |
| 103 | v103-prove-rosse | Le 5 prove rosse note (virgola italiana, font in offscreen) |
| 104 | v104-compatta-750 | Vista compatta larga almeno 750 px; frequenza tagliata a 960 px in tedesco |
| 105 | v105-indirizzi | Voce 30, il resto: controllo degli indirizzi di rete a fine modifica |
| 106 | v106-offset-aiuto | Aiuto sul segno dell'offset del transverter |
| 107 | v107-echo-cfom | Voce 79: Echo con CFOM, arrotondamento delle correzioni RX/TX |
| 108 | v108-lingue-nuove | Stringhe da tradurre nelle 15 lingue nuove (ora al 7%) |
| 109 | v109-righe-banda | Righe di Attività di banda tagliate a destra e pallino mancante (foto IU1TKT/IW1DQS) |
| 110 | v110-fsk441-resto | Voce 10, il resto: periodo, soglia bassa, testo parziale in FSK441 |

## Voci 112-121 (10/12 mattina, IC8TEM: «scegli altri 10 commit e preparane le schede»)
Il numero 111 è già usato (v111-spazio-vuoto, avviata da un'altra sessione). Valgono le stesse regole comuni; worktree `src-vNNN` creato da `lavoro-locale`.
| N. | Ramo | Cosa |
|---|---|---|
| 112 | v112-ft8-activity | Voce 15: un solo comando FT8 Activity; correggere setChecked(false) che non fa ripartire nbmSetFt8Activity; auto-mercoledì anche sul comportamento |
| 113 | v113-rotella | Voce 32: la rotella cambia caselle numeriche e tendine solo dopo un clic |
| 114 | v114-mio-continente | Voce 37: filtro «nascondi il mio continente» (mai nascondere i messaggi per me) |
| 115 | v115-applica-5 | Voce 22, il resto: «Applica» che prende 4 frequenze su 5 (canale fuori banda saltato in silenzio) |
| 116 | v116-wae-ih9 | Voce 35: prova WAE con IH9 e con il cty.dat vero |
| 117 | v117-superfox | Voce 7, il resto: SuperFox riconosciuto anche in FT8 normale |
| 118 | v118-striscia-spettro | Voce 60, il resto: striscia colorata dell'istanza (3 px) sulla finestra Spettro e sulla barra delle applicazioni |
| 119 | v119-traduzioni-19 | Voce 14: circa 135 voci nuove nelle 19 lingue straniere storiche e 33 voci senza contesto |
| 120 | v120-tci-robusto | Voce 36, il resto: TCI riconnessione, frequenza rifiutata senza caduta, eco Fake It, potenza dell'SDR (con un server TCI finto) |
| 121 | v121-ma-compatta | Voce 60, il resto: scheda Multi Answer della compatta nella forma del bozzetto |
