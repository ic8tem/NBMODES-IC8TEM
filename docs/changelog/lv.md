# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · **Latviešu** · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Kas jauns versijā 1.19.0

### Dekodēšana

- **MSK144:** MSHV dekoders tagad darbojas arī MSK144 režīmā, līdzās WSJT-X dekoderim. Jaunums ir arī palīdzība no diviem zināmajiem izsaukuma signāliem (zīme «a2»), vājā signāla meklēšana zem spēcīgā un dziļāka kļūdu labošana. Tas viss papildina to, kas tika dekodēts līdz šim.
- **FSK441:** pilna «(N)» rinda ar diviem pareiziem izsaukuma signāliem virza QSO uz priekšu. Rindas, kurās nekas nav atpazīstams, ir pelēkas. **Nenolasīti: N** glabā pēdējos 20 nenolasītos pingus: ar vienu klikšķi var mēģināt vēlreiz.
- **FT8, vairāk vāju signālu:** vairāk gājienu vēlajā fāzē, smagākie tikai ātros datoros. Robežgadījumu signāli ir pelēki ar «?»: tie nesāk automātisku atbildi un netiek sūtīti uz PSK Reporter.
- **FT8, dB kā WSJT-X:** spēcīgām stacijām nosūtītie raporti ir augstāki nekā iepriekš.
- **FT4:** vēl viens gājiens vājiem signāliem un mazāk darba datoram. Jutīgais dzinējs vienmēr ir ieslēgts, un nekas nav jāizvēlas.
- **QO-100 un satelīti:** ja ieslēgta **Dreifa atgūšana**, no 144 MHz uz augšu tiek atgūti FT8 signāli, kuru frekvence slīd. Pēc noklusējuma izslēgta, tikai ātriem datoriem.
- **Q65:** redzams, cik periodu ir vidējots. EME režīmā brīdinājums parādās 10, 3 un 1 minūti pirms kopīgā Mēness loga beigām.
- **Cik droša ir rinda:** paturi peli virs FT8 vai FT4 rindas, un rīkpadoms pateiks «droša», «laba» vai «robežgadījums».

### Raidīšanas drošība

- **PTT sargs** (Windows): neliela atsevišķa programma atlaiž PTT, ja NBMODES avarē vai tiek aizvērts piespiedu kārtā.
- **TX bez operatora:** apstājas pēc tevis izvēlētā minūšu skaita. Pēc noklusējuma izslēgts, atrodams Iestatījumi › Vispārīgi.
- **Dekoders, kas nepalaižas no jauna:** NBMODES paliek atvērts, aptur TX un mēģina vēlreiz pēc 5, 15 un 60 sekundēm. MSK144 režīmā vari turpināt raidīt.
- **Multi Answer** vienmēr ir izslēgts, kad NBMODES tiek palaists.
- **Aizvēršana QSO laikā:** vari izvēlēties **Aizvērt QSO beigās**.
- **Hound:** saukšanas minūtes nosaka Iestatījumos.

### Logi

- **Izvēlne vienmēr redzama** (IK0NHT, Pierluigi): izvēles rūtiņas, kas to paslēpa, vairs nav.
- **Jau nostrādātās stacijas pārsvītrotas katrā ziņojumā** (IZ8EDJ, Oreste), ne tikai CQ un 73.
- **Brīdinājums «jūs sauc»** (IZ0BTV, Simone): ar «CQ: None» tas paliek ekrānā, kamēr kāds tevi sauc. Ja brīdinājumu ir vairāki, tie mainās pēc kārtas.
- **Divi augsta kontrasta motīvi**, melns un balts, un vieglāk lasāmi tumšie motīvi.
- **Ctrl un peles ritenītis** maina dekodējumu izmēru. Pamīšus ēnotas rindas ieslēdz izvēlnē Skats.
- **Divkārša klausīšanās** (IK0NHT): «[S]» apzīmē rindas, ko dzirdējis tikai SDR. Platjoslas klausīšanās aptver arī 160 un 80 metrus.

### Žurnāls, tīkls un faili

- **eQSL, QRZ un Club Log:** bez tīkla QSO gaida un pēc tam aiziet paši. **Nenosūtīti** žurnāla logā parāda, kuru trūkst un kāpēc. Pēc labojuma NBMODES jautā, vai sūtīt QSO vēlreiz.
- **eQSL parole** ir sistēmas atslēgu glabātuvē, vairs ne atklātā tekstā. Ja atgriezies pie vecākas versijas, tā jāievada no jauna.
- **ASV štati pa diapazoniem:** nostrādāto un apstiprināto štatu tabula žurnāla loga izvēlnē.
- **JTAlert un GridTracker** saņem arī filtru paslēptās rindas. Cita programma vairs nevar aizvērt NBMODES.
- **KiwiSDR:** tā dzirdētais vairs netiek sūtīts uz PSK Reporter un LiveCQ.
- **Saglabātie WAV faili:** ne vairāk kā 5 GB vai tevis izvēlētais apjoms. Pirmajā reizē brīdinājums parādās trīs dienas pirms dzēšanas.
- **Pēdējās 10 audio minūtes** atkārtotai dekodēšanai. Pēc noklusējuma izslēgts.
- **Bojāti iestatījumi:** NBMODES pats atjauno kādas iepriekšējas dienas kopiju un par to paziņo.
- **WSJT-X konfigurācijas** var importēt kā pilnus profilus.

### Vieglāk

- MSHV dzinēji aizņem par 71-78 MB mazāk atmiņas, un programmas žurnāls tiek rakstīts diskā daudz retāk.

Šīs funkcijas ir pārbaudītas datorā, vēl ne ēterā. Ja tās lieto, pastāsti mums, kā gāja.

---

## Kas jauns versijā 1.18.0

### QSO un dekodēšana

- **Multi Answer, TX, kas palika izslēgts** (IZ0BTV, Simone): NBMODES tagad pats atgriežas pie CQ, arī tad, ja otra stacija nesaņem tavu RR73 un atkārto raportu. Žurnāls pieraksta, kāpēc TX izslēdzās. RR73 tiek nosūtīts vēlreiz uzreiz, arī ja «CQ:» ir izslēgts.
- **Multi Answer ar vairākiem slotiem** (IW0QOX, Andrea): stacijas, kas QSO jau pabeigušas, saņem 73, nevis vēl vienu RR73.
- **Apšaubāms lokators:** FT8 un FT4 režīmā zīme «⚠» parāda lokatoru, kas ir tālu no izsaukuma signāla valsts. Rinda paliek, bet netiek skaitīta kā jauns kvadrāts.
- **Izsaukuma signāls un lokators bez CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» vairs netiek rādīts kā Japāna; valsts ir izsaukuma signāla valsts.
- **Dubultklikšķis uz salikta izsaukuma signāla 73** (IZ7NLJ): rindā, piemēram, «IU5SEY/7 \<E21EIC\> 73» tagad tiek saukts E21EIC. Agrāk palika iepriekšējais DX, un 73 saņēma tas.
- **MSK144:** vēl viens mēģinājums pingos, kuros signāla fāze nobīdās. Tas papildina līdzšinējo dekoderi, to nemainot.
- **FSK441, otrais dekoders (N):** tagad pēc noklusējuma ieslēgts, un vienu reizi tas ieslēdzas arī tiem, kas atjaunina. Ja to izslēdz, tas paliek izslēgts.
- **FT8, mazāk nepareizu raportu:** pazuduši tie, ko dekoderis pārnesa no iepriekšējā perioda.
- **Hound brīdinājums:** ziņojums pasaka, ja Hound vai SuperHound ir ieslēgts parastajā FT8 izsaukuma frekvencē.

### Logi

- **Logi pielāgojas labāk:** vienāds izmērs vienmēr dod vienādu izskatu, un pogas sašaurinās, nevis iziet ārpus malas.
- **Tās pašas komandas katrā skatā.** Viena režīma komandas redzamas tikai tajā režīmā.
- **QSO un kvadrātu skaitītājs** izmantotajam režīmam.
- **Žurnāla logs sakārtots pēc datuma un laika** (IC8FAX).
- **Krāsa visās rindās** (IK3BNO, Emiliano): ieslēgta pēc noklusējuma, vienu reizi arī tiem, kas atjaunina.
- **Ūdenskritums ar skalu augšā** (IC8AIK, Mario): pēc izvēles, spektra līniju un laika pogā.
- **Tumšie motīvi:** «jau strādāts» zaļā krāsa ir tumšāka, un tekstu var izlasīt.
- **Mazāki izsaukuma signāli starp \< \>** (IZ7NLJ): izvēle izvēlnē Skats, pēc noklusējuma izslēgta. Garās rindas aizņem mazāk vietas, un valsti ir vieglāk izlasīt.
- **Frekvenču saraksts** (IZ7NLJ): sadaļā Iestatījumi › Vispārīgi vari izvēlēties tā fontu un līdzinājumu. Lapā Frekvences ir trīs iekšējās cilnes un filtri Diapazons un Režīms, un tā ir salasāma arī 1024x768 izšķirtspējā.
- **JTDX skats** (IZ7NLJ): joslu starp abiem dekodēšanas logiem var pavilkt tālāk pa labi.

### Radio un SDR

- **Klikšķis uz režīma** (IK0NHT, Pierluigi): atgriež radio datu režīmā, ja cita programma to atstājusi LSB vai CW.
- **IC-7610 kā SDR** (IK0XBX): viens vienīgs ieraksts, «IC-7610 (automātiski)», pats atrod pareizo ceļu.
- **KiwiSDR un tīkla SDR:** ielīmē tīmekļa lapas adresi; nesen lietotie un iecienītie uztvērēji tiek saglabāti.
- **MAP65 un QMAP ar vairāk uztvērējiem:** RTL-SDR, Airspy, HackRF, SoapySDR un HPSDR, arī ar divām antenām. Linrad darbojas kā līdz šim. Tie seko radio pat tad, ja SDR ir pie tā IF izejas.
- **Platjosla cilnēs** (IK0NHT): HF un 50 MHz, VHF ar transverteri, MAP65 un QMAP, katrai savi kanāli.
- **MSKMAP, eksperimentāla:** atsevišķa programma, kas dekodē MSK144 visā SDR platumā. Veic dubultklikšķi uz stacijas, un NBMODES pāriet turp ar jau aizpildītu izsaukuma signālu; TX ieslēdz tu pats.
- **Profili** (DK5EW): izsaukuma signāls un lokators jau ir aizpildīti, un poga izveido profilu citam radio. **Pārvērst par vienas radiostacijas profilu…** piešķir savu radio un audio profilam, kas mainīja tikai izsaukuma signālu.

### Tīkls un žurnāls

- **N6NU LiveCQ:** vari sūtīt savus dekodējumus un lasīt citu. Pēc noklusējuma izslēgts.
- **DX cluster** (IC8FAX): fonta izvēle, iestatījumi tajā pašā logā, automātisks katra QSO spots (pēc noklusējuma izslēgts).
- **LoTW** (DD0VF, Steffen): beigu datums pēc tavas izvēles, un opcijas atveras arī no Filtriem.
- **QRZ un Club Log** (IU8MHG, Gianni): kopā ar atslēgu nokopētās atstarpes tiek noņemtas, un atslēgu var ievadīt no jauna no izvēlnes.
- **QSO imports no Log4OM un CQRLOG:** frekvence, diena un laiks ir pareizi. Ja jau importēji no CQRLOG vai cita SQLite žurnāla, pirms jauna importa izdzēs šos QSO, citādi tie būs dubulti.
- **Precīzāks ASV štats:** ja kvadrāts aptver vairākus štatus, tiek izmantots CALL3 lokators, un štats nonāk arī žurnālā. **Aizpildīt trūkstošos ASV štatus…** žurnāla loga izvēlnē papildina vecos QSO: vispirms parāda skaitļus un pajautā.
- **Saglabātie WAV faili** arī tikai **1 dienu**: Fails › Saglabāt › Paturēt saglabātos WAV failus.

### Vieglāk

- CALL3.TXT ikstundas saglabāšana no apmēram 3,5 sekundēm samazinās līdz 0,3. Komandu panelis vairs netiek mērīts no jauna katrā TX sākumā un beigās. Ārpus FT8 un FT4 tiek atbrīvoti apmēram 50 MB.

Šīs funkcijas ir pārbaudītas datorā, vēl ne ēterā. Ja tās lieto, pastāsti mums, kā gāja.
