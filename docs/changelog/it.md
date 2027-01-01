# NBMODES-IC8TEM · changelog

**Italiano** · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Novità della 1.19.0

### Decodifica

- **MSK144:** il decoder MSHV lavora anche in MSK144, accanto a quello di WSJT-X. In più: aiuto coi due nominativi noti (sigla «a2»), ricerca del segnale debole sotto quello forte e correzione più profonda. Tutto si aggiunge a quello che si decodificava prima.
- **FSK441:** una riga «(N)» intera coi due nominativi giusti manda avanti il QSO. Le righe senza niente di riconoscibile sono in grigio. **Non letti: N** tiene gli ultimi 20 ping non letti: con un clic si riprova.
- **FT8, più segnali deboli:** passaggi in più nella fase tardiva, i più pesanti solo sui PC veloci. I segnali al limite sono in grigio con «?»: non fanno partire risposte automatiche e non vanno a PSK Reporter.
- **FT8, dB come WSJT-X:** i rapporti mandati alle stazioni forti sono più alti di prima.
- **FT4:** un passaggio in più per i segnali deboli e meno lavoro per il PC. Il motore sensibile è sempre acceso e non c'è niente da scegliere.
- **QO-100 e satelliti:** con **Recupero drift** acceso si recuperano i segnali FT8 che scivolano in frequenza, da 144 MHz in su. Spento di serie, solo PC veloci.
- **Q65:** si vede quanti periodi sono sommati. In EME un avviso arriva 10, 3 e 1 minuto prima della fine della finestra comune della Luna.
- **Quanto è sicura una riga:** ferma il mouse su una riga FT8 o FT4 e il fumetto dice «sicura», «buona» o «al limite».

### Sicurezza in trasmissione

- **Guardiano del PTT** (Windows): un piccolo programma a parte toglie il PTT se NBMODES cade o viene chiuso di forza.
- **TX senza operatore:** si ferma dopo i minuti che scegli tu. Spento di serie, in Impostazioni › Generale.
- **Decoder che non riparte:** NBMODES resta aperto, ferma la TX e riprova dopo 5, 15 e 60 secondi. In MSK144 si può continuare a trasmettere.
- **Multi Answer** è sempre spenta all'avvio di NBMODES.
- **Chiusura durante un QSO:** puoi scegliere **Chiudi a fine QSO**.
- **Hound:** i minuti di chiamata si scelgono nelle Impostazioni.

### Finestre

- **Menu sempre in vista** (IK0NHT, Pierluigi): la casella che lo nascondeva non c'è più.
- **Già lavorati barrati in ogni messaggio** (IZ8EDJ, Oreste), non solo in CQ e 73.
- **Avviso «ti chiama»** (IZ0BTV, Simone): con «CQ: nessuno» resta a video finché qualcuno ti chiama. Se gli avvisi sono più d'uno si vedono a turno.
- **Due temi ad alto contrasto**, nero e bianco, e temi scuri più leggibili.
- **Ctrl e rotella del mouse** cambiano la grandezza delle decodifiche. Le righe alterne sono nel menu Vista.
- **Doppio ascolto** (IK0NHT): «[S]» segna le righe sentite solo dall'SDR. L'ascolto a banda larga arriva anche a 160 e 80 metri.

### Log, rete e file

- **eQSL, QRZ e Club Log:** senza rete i QSO aspettano e partono da soli. **Non inviati**, nella finestra Log, dice quali mancano e perché. Dopo una correzione NBMODES chiede se rimandare il QSO.
- **Password di eQSL** nel portachiavi del sistema, non più in chiaro. Se torni a una versione più vecchia devi riscriverla.
- **Stati USA per banda:** tabella degli stati lavorati e confermati, nel menu della finestra Log.
- **JTAlert e GridTracker** ricevono anche le righe nascoste dai filtri. Un altro programma non può più chiudere NBMODES.
- **KiwiSDR:** quello che sente non va più a PSK Reporter né a LiveCQ.
- **WAV salvati:** al massimo 5 GB, o quanto scegli tu. La prima volta un avviso arriva tre giorni prima di cancellare.
- **Ultimi 10 minuti di audio** da decodificare di nuovo. Spento di serie.
- **Impostazioni rovinate:** NBMODES rimette da solo la copia di un giorno prima e lo dice.
- **Configurazioni di WSJT-X** importate come profili completi.

### Più leggero

- I motori MSHV impegnano 71-78 MB di memoria in meno e il registro si scrive molto meno spesso sul disco.

Queste funzioni sono provate al PC, non ancora in aria. Se le usi, dicci com'è andata.

---

## Novità della 1.18.0

### QSO e decodifica

- **Multi Answer, TX che restava spenta** (IZ0BTV, Simone): NBMODES ora torna da solo al CQ, anche quando l'altro non riceve il tuo RR73 e ripete il rapporto. Il registro scrive perché la TX si è spenta. L'RR73 riparte subito anche con «CQ:» spento.
- **Multi Answer con più slot** (IW0QOX, Andrea): a chi ha già chiuso il QSO manda 73, non un altro RR73.
- **Locatore dubbio:** in FT8 e FT4 «⚠ locatore?» segna un locatore lontano dal paese del nominativo. La riga resta, ma non conta come quadrato nuovo.
- **Nominativo e locatore senza CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» non è più segnato Giappone; il paese è quello del nominativo.
- **Doppio clic sul 73 di un nominativo composto** (IZ7NLJ): su una riga come «IU5SEY/7 \<E21EIC\> 73» ora si chiama E21EIC. Prima restava il DX precedente, che riceveva il 73.
- **MSK144:** un tentativo in più sui ping in cui la fase del segnale si sposta. Si aggiunge al decoder di prima, non lo cambia.
- **FSK441, secondo decoder (N):** ora è acceso di serie, e si accende una volta anche a chi aggiorna. Se lo spegni resta spento.
- **FT8, meno rapporti sbagliati:** tolti quelli che il decoder riportava dal periodo prima.
- **Avviso Hound:** un messaggio ti avverte se Hound o SuperHound è acceso sulla normale frequenza di chiamata FT8.

### Finestre

- **Finestre che si adattano meglio:** alla stessa misura c'è sempre lo stesso aspetto, e i pulsanti si stringono invece di uscire dal bordo.
- **Stessi comandi in tutte le viste.** Quelli di un modo si vedono solo in quel modo.
- **Contatore di QSO e quadrati** nel modo in uso.
- **Finestra Log in ordine di data e ora** (IC8FAX).
- **Colore su tutte le righe** (IK3BNO, Emiliano): acceso di serie, una volta anche per chi aggiorna.
- **Cascata con la scala in alto** (IC8AIK, Mario): a scelta, in «Linee e ora» dello Spettro.
- **Temi scuri:** il verde del «già lavorato» è più scuro e il testo si legge.
- **Nominativi fra \< \> più piccoli** (IZ7NLJ): una scelta nel menu Vista, spenta di serie. Le righe lunghe occupano meno posto e il paese si legge meglio.
- **Elenco delle frequenze** (IZ7NLJ): in Impostazioni › Generale scegli carattere e allineamento. La scheda Frequenze ha tre linguette interne e i filtri Banda e Modo, e si legge anche a 1024x768.
- **Vista JTDX** (IZ7NLJ): la barra fra le due finestre delle decodifiche si può tirare più a destra.

### Radio e SDR

- **Clic sul modo** (IK0NHT, Pierluigi): riporta la radio nel modo dati se un altro programma l'ha lasciata in LSB o CW.
- **IC-7610 come SDR** (IK0XBX): una voce sola, «IC-7610 (automatico)», che cerca da sola la strada giusta.
- **KiwiSDR e SDR in rete:** si incolla l'indirizzo della pagina web; ci sono gli ultimi usati e i preferiti.
- **MAP65 e QMAP con più ricevitori:** RTL-SDR, Airspy, HackRF, SoapySDR e HPSDR, anche con due antenne. Linrad funziona come prima. Seguono la radio anche con l'SDR sulla sua uscita IF.
- **Banda larga a linguette** (IK0NHT): HF e 50 MHz, VHF con transverter, MAP65 e QMAP, ognuna con i suoi canali.
- **MSKMAP, sperimentale:** un programma a parte che decodifica MSK144 su tutta la larghezza dell'SDR. Con un doppio clic su una stazione NBMODES ci va, col nominativo già scritto; la TX la accendi tu.
- **Profili** (DK5EW): nominativo e locatore sono già scritti, e c'è un pulsante per il profilo di un'altra radio. **Trasforma in profilo per una radio…** dà radio e audio propri a un profilo che cambiava solo il nominativo.

### Rete e log

- **LiveCQ di N6NU:** puoi mandare le tue decodifiche e leggere quelle degli altri. Spento di serie.
- **DX cluster** (IC8FAX): carattere a scelta, impostazioni nella stessa finestra, spot automatico di ogni QSO (spento di serie).
- **LoTW** (DD0VF, Steffen): data finale a scelta, e le opzioni si aprono anche dai Filtri.
- **QRZ e Club Log** (IU8MHG, Gianni): gli spazi copiati con la chiave si tolgono da soli, e la chiave si può riscrivere dal menu.
- **Importa QSO da Log4OM e CQRLOG:** frequenza, giorno e ora giusti. Chi aveva già importato da CQRLOG o da un altro log SQLite tolga quei QSO prima di reimportare, altrimenti li trova doppi.
- **Stato USA più giusto:** se il quadrato è a cavallo di più stati si guarda il locatore di CALL3, e lo stato va anche nel log. **Completa gli stati USA mancanti…**, nel menu della finestra Log, sistema i QSO vecchi: prima mostra i numeri e chiede.
- **WAV salvati** anche per **1 giorno** solo: File › Salva › Conserva i WAV salvati.

### Più leggero

- Il salvataggio di CALL3.TXT ogni ora passa da circa 3,5 a 0,3 secondi. La scheda dei comandi non si rimisura più a ogni inizio e fine TX. Fuori da FT8 e FT4 si liberano circa 50 MB.

Queste funzioni sono provate al PC, non ancora in aria. Se le usi, dicci com'è andata.
