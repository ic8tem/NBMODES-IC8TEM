# Voce 468 – piano per dividere `widgets/mainwindow_nbmlayout.cpp`

IC8TEM, 17/12: «si procedi» sulla proposta 1 di `docs/CRITICITA-E-LEZIONI.md` (sezione 13). La sessione generale ha
deciso che la divisione vera si fa **subito dopo la compilazione della prossima versione**, come primo passo del giro
successivo. Si fa con lo strumento qui descritto: oggi nel file ci sono ancora sei lavori in fila (440, 415, 445,
402, 454, 456), e dividerlo prima romperebbe le loro patch.

## Perché

- Il file ha 20 174 righe (rel1100 22e56a74c) e quasi tutte le voci di interfaccia lo toccano. Dal 14/12 lo modifica
  una sessione alla volta, in fila, e le patch che aspettano il turno si perdono (sezione 8 di CRITICITA).
- Diviso per zona, più sessioni possono lavorare insieme se toccano zone diverse, e una modifica di una riga non
  ricompila più 20 000 righe.
- Per gli utenti, e per i PC vecchi, non cambia niente: stesse funzioni, stesso eseguibile (vedi «Prova» sotto).

## Lo strumento

`tools/dividi-nbmlayout.mjs` (node, senza pacchetti; niente Python) e le regole `tools/dividi-nbmlayout-zone.json`.

```bash
node tools/dividi-nbmlayout.mjs            # prova a vuoto: stampa file, righe, funzioni e aiutanti comuni
node tools/dividi-nbmlayout.mjs --scrivi   # scrive i file e aggiorna CMake/Sources.cmake
```

- **Cosa sposta.** Le funzioni `MainWindow::` vanno nella zona della prima regola del JSON che ne descrive il nome;
  quelle senza regola restano in `mainwindow_nbmlayout.cpp`. I testi si copiano tali e quali, commenti compresi,
  nell'ordine originale.
- **Gli aiutanti** (classi, funzioni e costanti dei namespace anonimi, funzioni `static`, `extern`):
  - quelli usati da una zona sola vanno in quella zona;
  - quelli usati da più zone vanno in `widgets/mainwindow_nbmlayout_comune.hpp`, insieme a tutti gli `#include`
    dell'originale. Questo succede solo se duplicarli è innocuo: tipi, dichiarazioni, funzioni a collegamento interno
    senza `static` locali, costanti;
  - un aiutante con stato che servirebbe a più zone (variabile, `static` locale, funzione esterna) **ferma** lo
    strumento, che indica quali funzioni mettere nella stessa zona. Si corregge il JSON, mai il codice. Oggi
    `nbmShrinkFixedSpacers` ha uno `static` locale ed è usata solo dalla zona «viste»: va bene così.
- **I tipi dell'intestazione.** Un tipo del namespace anonimo copiato in un'intestazione sarebbe un tipo
  diverso in ogni file .cpp, con il suo typeinfo. Ne verrebbero due guai:
  - i `dynamic_cast` fra file diversi darebbero sempre nullptr, senza nessun avviso. `NbmBodySplitter`,
    `NbmVScroll`, `NbmHScroll` e `NbmLeftColumn` nascono in `nbmBuildMockupLayout` (zona «barre») e si cercano
    con `dynamic_cast` in `nbmFitMainArrangement` e `nbmSetAsideWindow` («viste») e in `nbmRefreshWspr`
    («stato»). La finestra separata della colonna e l'adattamento della vista smetterebbero di funzionare;
  - `struct MainWindow::NbmMockup` ha un campo `MsLevelBar *`: gcc lo segnala con `-Wsubobject-linkage`, che con
    `-Werror` ferma la build, ed e' una violazione dell'ODR.

  Per questo lo strumento mette **tutti** i tipi anonimi che vanno nell'intestazione (oggi 9: NbmCpuState,
  MsLevelBar, NbmArrangeWatch, NbmLeftColumn, NbmVScroll, NbmBodyHandle, NbmBodySplitter, NbmHScroll,
  NbmSliderValue) nel namespace `nbm_layout_comune`, seguito da `using nbm_layout_comune::Nome;`. Il testo della
  classe non cambia, il nome si trova come prima e il tipo e' uno solo in tutto il programma. Le loro funzioni
  membro sono tutte scritte dentro la classe, quindi inline: nessuna definizione doppia. (Trovato dalla revisione
  avversaria del 17/12; nella prima stesura solo MsLevelBar era spostato.)
- **Traduzioni.** L'intestazione va anche in `CMake/Sources.cmake`, come le altre `.hpp` dell'elenco, cosi'
  lupdate legge il `tr()` di MsLevelBar.
- **Gli avvisi.** Nell'intestazione, le pragma tolgono solo «definito ma non usato» per gli aiutanti che un file non
  usa: `-Wunused-function` e `-Wunused-variable`, più per clang `-Wunused-const-variable` e
  `-Wunneeded-internal-declaration`.
- **Si ferma da solo** in questi casi:
  - `#if` o `#define` al primo livello;
  - funzioni `MainWindow::` dichiarate inline o template;
  - graffe non bilanciate;
  - file già diviso;
  - una riga di codice dell'originale che non si ritrova nell'uscita;
  - una funzione o un aiutante che non sta una volta sola nel file previsto, o che sta anche in un altro;
  - un aiutante usato da un file che non lo contiene e non lo trova nell'intestazione (per esempio
    `constexpr int nbmBandColsGood = 47, nbmBandColsMax = 60;`: nella prima stesura si registrava solo il primo
    nome e `nbmBandColsMax` mancava al file base);
  - `CMake/Sources.cmake` senza la riga del file, o un file di zona che esiste gia' (si controlla prima di
    scrivere: niente divisioni a meta').

## Le zone (prova del 17/12 su rel1100 22e56a74c)

| File | Contenuto | Righe | Funzioni |
|---|---|---|---|
| `mainwindow_nbmlayout_comune.hpp` | include e 33 aiutanti comuni (9 tipi in `nbm_layout_comune`) | 1 747 | 0 |
| `mainwindow_nbmlayout.cpp` | il resto: impostazioni, colori, primo avvio, prove, import | 2 422 | 26 |
| `mainwindow_nbmlayout_barre.cpp` | barre e fasce della vista normale (bozzetto), cifre della frequenza, fumetti | 4 778 | 11 |
| `mainwindow_nbmlayout_viste.cpp` | viste compatta, JTDX, MSHV, normale; adattamento e menu delle viste | 4 308 | 34 |
| `mainwindow_nbmlayout_ascolto.cpp` | ascolto largo, filtri, cluster e spot, statistiche | 1 723 | 19 |
| `mainwindow_nbmlayout_sdr.cpp` | CAT e rete, SDR e secondo canale, display dei ping | 1 479 | 25 |
| `mainwindow_nbmlayout_ms.cpp` | FSK441, JT65 VHF, onda TX MS | 390 | 18 |
| `mainwindow_nbmlayout_stato.cpp` | scheda Stato, WSPR, attività FT8, aerei, KST, EME, caccia, aggiornamenti | 3 446 | 62 |

`nbmBuildMockupLayout` da sola ha 3 726 righe e resta intera nella zona «barre»: dividerla vorrebbe dire cambiare il
codice, e non è lo scopo di questa voce.

## Come si applica (sessione generale, dopo la versione)

1. Tutte le patch in fila sul file sono applicate e unite in rel; nessuna sessione ha modifiche aperte sul file.
2. `node tools/dividi-nbmlayout.mjs`: le funzioni nuove nate dopo il 17/12 restano nel file base. Se si vuole, si
   aggiungono al JSON nella loro zona e si rilancia la prova a vuoto.
3. Se lo strumento si ferma su un aiutante con stato, si spostano nel JSON le funzioni indicate nella stessa zona.
4. `node tools/dividi-nbmlayout.mjs --scrivi`, poi build col turno comune, test e foto delle quattro viste,
   confrontate con quelle di prima (vedi «Prova»).
5. Commit unico: «Voce 468: divisione di mainwindow_nbmlayout.cpp (nessuna riga di logica cambiata)», con i nomi
   dei file e il comando usato.
6. Da lì ogni sessione dichiara quali file della zona tocca. La fila resta solo per chi tocca la stessa zona o
   l'intestazione comune.

Effetti da sapere:
- `git log`/`git blame` delle righe spostate ripartono dal commit della divisione. Per la storia vecchia si usa
  `git log --follow` sul file base, oppure `git blame -C -C`.
- Le patch scritte prima della divisione non si applicano più: vanno rifatte sul file della zona.
- Le traduzioni (`translations/wsjtx_it.ts`) non cambiano: il contesto di `tr()` è la classe, non il file. Alla
  prossima `lupdate` cambiano solo i riferimenti a file e riga.
- La build completa compila 7 file al posto di 1: ognuno legge gli stessi include, quindi il tempo di CPU totale
  cresce un po', ma i file vanno in parallelo e le build incrementali sono molto più corte.

## Prova (17/12, sulla copia nella cartella di lavoro, niente commit del file diviso)

Si confrontano la build di rel1100 e quella divisa, nello stesso albero
(`NBMODES-build/wsjtx-build-spunti`, col turno comune, -j 3):
- compilazione di `wsjtx` senza errori né avvisi nuovi (`-Werror` acceso);
- test `test_nbm_multianswer_sim`, `test_displaytext`, `test_nbm_ap_filter`, `test_nbm_version_compare`,
  `test_nbm_tx_window` e `test_mainwindow_compact_controls`: stessi risultati prima e dopo;
- foto delle viste normale, compatta, JTDX e MSHV (`NBM_GRAB`, `--test-mode`, radio di prova `laytest-spunti`,
  nessuna TX), confrontate prima e dopo;
- dimensione di `nbmodes.exe` prima e dopo.

Gli esiti sono in fondo a questo file.

## Esiti della prova (17/12, mattina)

Sorgenti: il ramo della sessione «spunti» (rel1100 22e56a74c più le voci 469-472, che non toccano il file),
cartella `NBMODES-build\wsjtx-build-spunti`, compilata col turno comune, -j 3, `-Werror` acceso.

| | Prima (file intero) | Dopo (`--scrivi`) |
|---|---|---|
| Compilazione | OK, 31 min da zero | OK, 5 min (rifatti solo gli 8 file del layout e il collegamento) |
| Avvisi | 1, `lib/ftrsd/decode_rs.c` (codice C di WSJT-X, non c'entra) | 0 nuovi |
| Test (7: multianswer_sim, displaytext, ap_filter, version_compare, tx_window, compact_controls e la sua versione in scala) | tutti passati | tutti passati |
| `nbmodes.exe` | 80 287 577 byte | 80 408 005 byte (+120 KB, +0,15 %: gli aiutanti comuni a collegamento interno sono copiati nei file che li usano) |
| Foto delle 4 viste a 1500x950 | `foto-468\prima` | `foto-468\dopo` |

**Foto.** Il confronto pixel per pixel (`foto-468\diff-*.png`, in rosso i pixel diversi) trova differenze solo in
orologi, avanzamento del periodo, ora del banner del collaudo e scarto NTP («+0,03 s» prima, «+0,01 s» dopo: la
scritta più stretta sposta di qualche pixel le voci vicine). Disposizione, colonne, divisori e barre sono identici
in tutte e quattro le viste.

**Tipi condivisi.** Nei file oggetto non c'è nessun typeinfo di `(anonymous namespace)::NbmBodySplitter`,
`NbmVScroll`, `NbmHScroll` o `NbmLeftColumn`. Nell'eseguibile c'è un solo typeinfo per ciascun tipo di
`nbm_layout_comune`, quindi i `dynamic_cast` fra zone trovano l'oggetto.

**Cosa non copre la prova:**
- nessun test compila il file del layout, quindi la prova vera sono le foto;
- la finestra separata della colonna (`nbmSetAsideWindow`) non è stata aperta: il suo `dynamic_cast` è lo stesso
  controllato sopra;
- la 32 bit (MXE) e il Mac non sono stati compilati.

Dopo la prova il worktree è tornato com'era: il file diviso non è nel repository.
