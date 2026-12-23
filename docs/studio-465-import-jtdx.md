# Voce 465 — studio dell'importazione da JTDX (colori, Notifications e altre schede)

IC8TEM, 17/12, con la foto della scheda Notifications e il suo `JTDX.ini`: «studia i colori di jtdx, le impostazioni,
così migliori l'import delle impostazioni».

Fonte: una copia del JTDX.ini di IC8TEM (JTDX 2.2.160 rc9, 646 righe, 638 chiavi), letta solo dalla copia; il codice
pubblico di JTDX (github jtdx-project/jtdx, `Configuration.cpp`); il codice di importazione di NBMODES
(`widgets/NbmSettingsImport.cpp`, `NbmJtdxNotifyImport.hpp`, `NbmJtdxFullImport.hpp`, `NbmNotifyPage.cpp`).
Qui non c'è nessun valore personale (nominativi, liste, porte, password): solo nomi delle chiavi e significati.

## Come JTDX scrive le chiavi

| Cosa | Formato nel .ini | Come lo legge NBMODES |
|---|---|---|
| Colori | `@Variant(\0\0\0\x43\x1\xff\xff RRRR GGGG BBBB \0\0)`: QColor serializzato (tipo 0x43, spec RGB, alfa e componenti a 16 bit). Fra virgolette quando i byte contengono `;` o `,` (es. `colorNewITUZBand_dark="@Variant(...;;...)"`) | QSettings lo decodifica da solo (anche fra virgolette). **Nuovo (465)**: si accetta anche il testo `#rrggbb`, `#aarrggbb` o un nome (JTDX vecchi); l'alfa si toglie, le righe sono sempre opache |
| Serie | `colorX` = stile chiaro, `colorX_dark` = stile scuro (`UseDarkStyle`). In più `ccolorCQ` (refuso vecchio) e `colorCQ` (2.2.160): vale `colorCQ` | tutte e due le serie (**nuovo, 465**) |
| Booleani | testo `true`/`false` | `true` o `1` = acceso |
| Liste | testo fra virgolette, separato da virgole (`"A,B,C"`) | QString o QStringList, tutte e due |
| Profilo contest | `JTDX_contest\colorX...` (seconda serie di colori e scelte per JTDX contest 3.0) | non si legge (decisione del 7/12) |
| Segreti | `EQSLPasswd` (l'unica nel file di IC8TEM) | **mai** importata: non è fra le chiavi lette, è nell'elenco «mai importate». Il registro ha solo conteggi |

Significato dei colori (codice JTDX): con «Inverse text/background color» (`txtColor`) spento il colore del messaggio
(CQ, My Call, Other standard) è il **testo** e i colori New*/Worked sono lo **sfondo**; acceso si scambiano. `colorTxMsg`
è sempre lo sfondo della riga trasmessa. NBMODES fa lo stesso (scheda Notifiche, C13).

## Scheda Notifications (foto del 17/12)

Stato: **importata** = c'era già (7/12, voce 122); **nuova** = aggiunta con la 465; **manca** = NBMODES non ha la funzione.

| Chiave JTDX | Significato | Equivalente NBMODES | Stato |
|---|---|---|---|
| `new<Cat>` (CQZ, ITUZ, DXCC, State, Grid, Px, Call) | Check and highlight new … | Notifiche › casella della categoria (modello dei colori) | importata |
| `new<Cat>Band` | per band | Notifiche › per banda | importata |
| `new<Cat>BandMode` | per mode | `NBM/Notify/<cat>/PerMode` | importata |
| `BeepOnNew<Cat>` | Beep as well | `NBM/Notify/<cat>/Beep` | tolta con la voce 688: NBMODES non suona mai |
| `workedColor` | Highlight worked ones | `NBM/WorkedBackground` | importata |
| `workedStriked` / `workedUnderlined` | strike it / underline it (si escludono) | `NBM/WorkedStrike` / `NBM/WorkedUnderline` | importata |
| `workedDontShow` | don't show it | `NBM/HideWorked` (Nascondi già lavorati) | importata (vedi domanda 1) |
| `txtColor` | Inverse text/background color | `NBM/Notify/Inverse` | importata |
| `newPotential` | Highlight other standard messages | `NBM/ColorEveryLine` | importata |
| `ShowDX` | Show DX | `NBM/Notify/ShowDx` | importata |
| `BeepOnMyCall` / `BeepOnFirstMsg` | Beep on my call / on 1st decoded message | `NBM/Notify/BeepMyCall` / `BeepFirst` | tolta con la voce 688 |
| `OtherStandardMessagesMarker` | Markers › Other standard messages | `NBM/Notify/MarkOtherStd` | importata |
| `redMarker` / `blueMarker` | red / my call in message, blue / my call at QSO | `NBM/Notify/MarkMyCall` / `MarkQsoPartner` | importata |
| `hidehintMarker` | Hide hint char | `NBM/Notify/HideHint` | importata |
| `73RR73Marker` | casella «RR73/73» accanto a «CQ/73 in message» | `Configuration/Highlight73` (scheda Registro, specchio in Notifiche) | **nuova** |
| `colorCQ` (`ccolorCQ`) | CQ/73 in message (testo) | primo piano di CQ | importata, ora anche serie dell'altro tema |
| `colorMyCall` | My Call in message (testo) | primo piano di MyCall | importata, ora anche l'altra serie |
| `colorTxMsg` | Transmitted message (sfondo) | sfondo di Tx | importata, ora anche l'altra serie |
| `colorStandardCall` | Other standard message | `NBM/Notify/OtherStdColor` + serie | importata, ora anche l'altra serie |
| `colorNew<Cat>` / `colorNew<Cat>Band` | New … / New … on Band/Mode (sfondo) | sfondo della categoria | importata, ora anche l'altra serie |
| `colorWorkedCall` | Worked one (sfondo) | `NBM/WorkedColor` + serie | importata, ora anche l'altra serie |
| tutte le `_dark` | serie dello stile scuro | serie «tema scuro» di NBMODES (`NBM/NotifySet...`) | **nuova**: prima si prendeva solo la serie del tema in uso, l'altra restava quella di serie di NBMODES |

## Altre schede: cosa ha un equivalente

| Chiave JTDX | Significato | Equivalente NBMODES | Stato |
|---|---|---|---|
| `HideFreeMsgs` | Filters › nascondi messaggi liberi | Vista › Hide free-text messages (`NBM/HideFreeText`) | **nuova** |
| `Common/HideFTContestMessages` | nascondi messaggi di contest | Vista › Hide contest messages (`NBM/HideContest`) | **nuova** |
| `Common/HideTelemetryMessages` | nascondi telemetria | Vista › Hide telemetry messages (`NBM/HideTelemetry`) | **nuova** |
| `HideMsgsWithOwnContinent` | nascondi il mio continente | Filtri › «nascondi il mio continente» (`NBM/Filter/HideMyContinent`); acceso accende anche i Filtri (`NBM/Filter/On`), se no non vale; ma se i Filtri sono spenti con altri filtri già preparati (DXCC, locatori, continenti, solo nuovi) non li accende e lo dice nell'elenco dei non importati | **nuova** |
| `MainWindow/WantedCallCommaList` | Wanted: nominativi | elenco Ricercati (`NBM/Wanted`): solo le voci nuove, che al riavvio si **aggiungono** all'elenco di quel momento (chiave `NBM/Wanted+` nel file dei valori in attesa), così le voci tolte o aggiunte fra l'importazione e il riavvio non si perdono; le voci scartate sono elencate | **nuova** |
| `MainWindow/WantedPrefixCommaList` | Wanted: prefissi | elenco Ricercati, con l'asterisco (`DU7` → `DU7*`) | **nuova** |
| `MainWindow/WantedGridCommaList` | Wanted: locatori | elenco Ricercati (4 caratteri, solo locatori validi) | **nuova** |
| `Common/ClearWCallAtLog` | togli il Wanted dopo il log | `NBM/WantedClearAtLog` (in NBMODES toglie nominativo, paese e locatore insieme) | **nuova** |
| `AlertOnMyCall`, `AlertOnDXCall`, `AlertOnNewDXCC(OB)`, `AlertOnNewGrid(OB)`, `AlertOnNewCQZ(OB)`, `AlertOnNewITUZ(OB)` | scheda Alerts di rc9 (OB = sulla banda) | nessuno: dal 22/12 (voce 597) non si portano più, perché NBMODES non suona mai (IC8TEM: «avvisi sonori mai»). Dalla 465 finivano nella linguetta Avvisi sonori, tolta con la 597 | **mai** |
| `HideMsgsWith2ndCallAsHash`, `HideMsgsWithUnknownDXCC`, `ShowCQRRR73MsgsOnly`, `SeqHaltTxReplyOther`, `StrictDirectionalCQ`, `hide<Continente>` | filtri e sequenza | voci 251-252 e filtri per continente | importata |
| `countryName` | mostra il paese | `DXCCEntity` | importata |
| tutte le altre della tabella della voce 122 (stazione, decoder, cascata, cambio banda, log, radio) | — | `NbmJtdxFullImport.hpp` | importata |

## Cosa manca in NBMODES (non inventato: proposte per IC8TEM)

| Chiave JTDX | Significato | Proposta |
|---|---|---|
| `MainWindow/WantedCountryCommaList` | Wanted per paese, scritti per **prefisso DXCC** (es. S0, JD1/O) | **fatta** (risposta 2): nome dal cty.dat, WAE comprese |
| `MainWindow/ShowWanted`, `WantedStateCommaList` | mostra i Wanted; Wanted per stato USA | NBMODES colora i Ricercati sempre; gli stati USA come Ricercati non ci sono |
| `Common/ClearWGridAtLog`, `ClearStateAtLog` | togli locatore / stato dopo il log, separato dai nominativi | NBMODES ha un interruttore solo |
| `EnableCallsignFilter` + `CallsignFilterList`, `EnableCountryFilter` + `CountryFilterList` | filtri di JTDX: **nascondono** le righe dei nominativi / paesi della lista | **fatta** (risposta 3): elenco ignorati + «Nascondi › elenco ignorati», e Filtri › DXCC no |
| `EnableContent` + `Content` | nasconde i messaggi liberi con quelle parole (AVI, GIF, JPG…) | manca; si può fare come lista nera di parole |
| `ShowCQMsgsOnly`, `ShowCQ73MsgsOnly` | solo CQ; solo CQ e 73 | c'è solo «CQ, RR73 e 73» (`ShowCQRRR73MsgsOnly`) e la casella «CQ only» di WSJT-X |
| `HideTxMessages` | «Hide partially transmitted messages»: la riga TX di un messaggio cambiato entro 2 s non resta (corretto il 17/12: prima qui c'era «non scrive le proprie TX») | **fatta** (`NBM/HidePartialTx`) |
| `countryPrefix`, `stateName` | prefisso al posto del nome; stato USA dal locatore | **fatte**: prefisso accanto al nome (`NBM/PrefixBesideCountry`), stato = `MapGridEntity` |
| `callsignLogFiltering`, `gridLogFiltering`, `timeFromLogFiltering` | «già lavorato» calcolato dal log a partire da una data | manca (NBMODES guarda tutto il log) |
| `differentBackground`, `cyanBackground`, `yellowBackground` | colore di fondo della finestra della frequenza RX (solo rc9) | da capire in JTDX rc9 (non nel codice pubblico) |
| `AlertOnNewPx`, `AlertOnNewPxOB` | avviso sonoro per prefisso nuovo | **mai**, come gli altri avvisi sonori (voce 597) |
| `SeqAnswerCQCount(Value)`, `SeqAnswerInCallCount(Value)`, `SeqSentRReportCount(Value)`, `SeqSentRR7373Count(Value)` | limiti di ripetizione della sequenza | mancano |
| `UseSchedBands`, `Sched_hh/mm/band/mix_1..5` | bande programmate per orario | mancano (JTDX-2) |
| `Common/AnswerWorkedB4`, `CallWorkedB4`, `CallPriorityCQ`, `MaxDistance`, `CallHigherNewCall`, `SingleShotQSO`, `ReportMessagePriority` | risposte automatiche di JTDX | NBMODES ha le sue regole (Multi Answer, Best S+P): significati diversi, non si traducono |
| `RigPower`, `RigPower_off` | accendi/spegni la radio | in NBMODES ci sono (voce 428) ma nel .ini **della radio**: si potrebbero portare lì |
| `UDP2Server(Port)`, `TCPServer(Port)`, `EnableUDP1adifSending`, `EnableUDP2adifBroadcast`, `EnableTCPConnection` | secondo UDP, ADIF via UDP/TCP | da verificare uno per uno con le voci della rete |
| `Common/FT8*`, `FT4*`, `FT2*`, `Bg*`, `NFT8SWL*`, `nTrials*`, `Aggressive`, `HarmonicsDecodingDepth` | decoder di JTDX (scale diverse) | non equivalenti: restano «senza equivalente» |
| `SpecialOp*`, `ContestUi*`, `JTDX_contest\…` | profili contest e attività speciali | non si leggono |
| `Scroll`, `NotDecoded`, `AutoErase`, `EraseWindowsAtBandChange`, `ColorTxMessageButtons`, `ShowMainWindowTooltips` e simili | comodità della finestra | da valutare una per una |

## Conteggi sul file di IC8TEM (17/12)

| Gruppo | Chiavi |
|---|---|
| tabella completa (voce 122 + 465) | 171 (prima 153) |
| scheda Notifications | 81 (prima 80) |
| stazione, radio, audio (percorso interattivo) | 25 |
| mai importate (finestre, cartelle, macro, piano frequenze, password) | 26 |
| senza equivalente | 335 (prima 354) |

Il registro verboso ora ha una riga così (solo numeri):
`Importazione JTDX: 638 chiavi nel file, N importate, M ignorate (...)`.

## Risposte di IC8TEM (17/12) e cosa è cambiato

1. «Sì, va bene così»: nessun cambio.
2. «i nomi dei paesi ricercati vanno secondo i prefissi, compreso della lista wae (is0 it9)»: `WantedCountryCommaList` → Ricercati, ogni prefisso col nome del suo paese dal cty.dat (`widgets/NbmCtyPrefix.hpp`; IS0 «"Sardinia"», IT9 «"Sicily"», JD1/O «"Ogasawara"»); un prefisso sconosciuto finisce nell'elenco dei non importati.
3. «Nascondere, come JTDX»: `CallsignFilterList` → elenco ignorati (`ignore.list`, al riavvio) + «Nascondi › elenco ignorati»; `CountryFilterList` → «DXCC no» col prefisso principale. Solo se il filtro è acceso in JTDX.
4. «Nascondi le mie TX» e «Prefisso e stato». **Correzione dello studio**: nel codice di JTDX `HideTxMessages` è «Hide partially transmitted messages» (tooltip: la riga del messaggio trasmesso per meno di 2 s non resta), non «non scrive le proprie TX». Fatta così (`NBM/HidePartialTx`); per non vedere affatto le proprie TX c'è `Tx2QSO`, già importata. `countryPrefix` in JTDX scrive il prefisso al posto del nome (in NBMODES c'era già: `PrincipalPrefix`); per IC8TEM «accanto»: `NBM/PrefixBesideCountry`, «IT9 Sicily». `stateName` → `Configuration/MapGridEntity` (già in NBMODES). Poi IC8TEM: «USA e Canada»: anche la provincia canadese, dal nominativo (lo `state_data.bin` di JTDX ha solo gli stati USA).

## Domande per IC8TEM (17/12, con le risposte sopra)

1. In JTDX «don't show it» nasconde le righe dei già lavorati; in NBMODES va su «Nascondi già lavorati» (`HideB4`),
   che nasconde anche i CQ di chi hai già collegato. Va bene così?
2. I paesi Wanted di JTDX sono prefissi DXCC (S0, YN, JD1/O): li converto in nomi di paese col cty.dat all'importazione?
3. I filtri «callsign» e «country» di JTDX **nascondono** le righe. Li importo nella lista nera e in «Filtri › DXCC no»,
   oppure, visto che con la 441 le tre caselle della vista JTDX **evidenziano**, li porto nell'evidenziazione?
4. Quali fra le funzioni mancanti vuoi in NBMODES (es. nascondi le mie TX, solo CQ, filtro di parole, bande a orario)?
