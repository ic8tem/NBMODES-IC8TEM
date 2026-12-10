# Stato di NBMODES-IC8TEM in percentuale (8/12/2026 sera, sola lettura)

Scala: 0 da scrivere · 10-30 decisioni prese o pezzi sparsi · 50 scritto e compilato con prove automatiche, NON unito
(modifiche non salvate nel worktree) · 55-65 unito in lavoro-locale, compilato, prove automatiche · 70-85 provato a vista
in laytest o in un installatore uscito · 90 in uso, manca solo il collaudo mirato · 100 provato in aria (o voce di solo
banco/documento, dove l'aria non serve: 25, 35, 38, 71, 76).
Peso: breve 1, media 2, lunga 4 (dimensione di COMMIT-MANCANTI). Totale = media pesata.

Risultati: 1.5.0 ≈ 81% · 1.5.1 (voci 77-84 + O3/O4/O8) ≈ 52% · 1.5.1 con le voci delle sessioni (0, 9, 23, 24, 60) ≈ 51%
· programma intero (tutte le voci aperte, 207 punti di peso) ≈ 40%; senza le voci lunghe ancora a zero ≈ 55%.
Provato in aria: quasi nulla oltre MSK144 della 1.4.2 (QSO con DM5KM, 8/12).

Rami non uniti: mshv-67 (3 commit: blocco compatta, tendina banda, waterfall O9 — gli ultimi forse già ripresi in 32f3dc639),
jtdx-fase1 (fec2ee42b pallino a 42), banco-25-27-76 (4c274c53e = correzione eco CFOM, voce 27/79).
v0, v9, v10, v23, v24, v60: 0 commit, tutto il lavoro è in modifiche non salvate nei worktree src-v*.
Il calcolo è in C:\Users\IC8TEM\AppData\Local\Temp\claude\s\313284752867\scratchpad\calc.py.

## Excel rinumerato (9/12)
File: C:\Users\IC8TEM\Documents\NBMODES-build\NBMODES-commit-tracker-2026-12-09.xlsx (caselle Collaudo RX/TX ☐/☑/—).
Per rigenerarlo: C:/msys64/ucrt64/bin/python.exe -I tracker-excel.py <src-fix>/docs/COMMIT-MANCANTI.md <uscita.xlsx> <hash> tracker-excel-stati.txt
(tracker-excel-stati.txt: stati delle voci delle sessioni, da aggiornare dopo le unioni delle 6.30).
