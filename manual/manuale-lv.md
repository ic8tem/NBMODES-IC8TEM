---
title: "NBMODES-IC8TEM — Lietotāja rokasgrāmata"
subtitle: "Versija 1.19.0 · 2027. gada janvāris"
lang: lv
toc-title: "Saturs"
---

# Kas ir NBMODES

NBMODES-IC8TEM ir programma radioamatieru digitālajiem režīmiem. Tā balstās uz **WSJT-X 3.3.0-beta8** (K1JT un WSJT komanda) un saglabā visus tās režīmus un dekoderus. Tā pievieno funkcijas no **JTDX** un **MSHV** (LZ2HV) un citas, kas uzrakstītas īpaši darbam VHF, meteoru izkliedē, EME un HF DX.

Programma ir paredzēta **arī veciem datoriem**: pietiek ar Windows 7, 4 GB RAM un 2 kodoliem. Katra smaga funkcija pielāgojas datora jaudai, un RAM un CPU lietojumu var redzēt izvēlnē **Palīdzība › Resursi (RAM un CPU)…**.

Īsumā, salīdzinot ar WSJT-X, tu iegūsti:

- pārveidotu galveno logu ar komandu kolonnu labajā pusē un automātiskiem izkārtojumiem maziem ekrāniem;
- FT8/FT4 **vēlo fāzi**, kas katru periodu nolasa vēlreiz ar citiem dekoderiem un atgūst vājākos signālus;
- MSHV **Multi Answer** (vairāki QSO vienlaikus, saliktie ziņojumi) un **Medības W&P+**;
- MSHV meteoru izkliedes režīmus (FSK441, JTMS, ISCAT, JT6M) un **MS displeju** pingiem;
- KST čatu, DX cluster, aircraft scatter, EME logu, rotatoru, tropo/Es atvēršanās brīdinājumus;
- SDR avotus (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) un **platjoslas klausīšanos** HF;
- **a priori filtru**, kas aiztur apšaubāmās AP dekodēšanas, līdz tās ir apstiprinātas;
- automātiskus atjauninājumus ar apstiprinājumu, detalizētu žurnālu un pogu problēmu ziņošanai.

Šī rokasgrāmata atveras arī programmā: **Palīdzība › NBMODES rokasgrāmata…** parāda logu ar noklikšķināmu saturu, meklēšanu (Ctrl+F) un pogu **Atvērt PDF** drukāšanai.

> **Par nosaukumiem.** Šajā rokasgrāmatā komandas ir rakstītas tā, kā tās izskatās latviski: *Izvēlne › Apakšizvēlne › Vienums*. Citā valodā nosaukumi mainās, bet atrašanās vieta paliek tā pati. Kopš versijas 1.11.0 katrā skatā ir viena izvēlne, **☰** (arī **Ctrl+Shift+M**): *Fails › …* nozīmē *☰ › Fails › …*.

# Kas jauns versijā 1.19.0

## Dekodēšana

- **MSK144:** MSHV dekoders tagad darbojas arī MSK144 režīmā, līdzās WSJT-X dekoderim. Jaunums ir arī palīdzība no diviem zināmajiem izsaukuma signāliem (zīme «a2»), vājā signāla meklēšana zem spēcīgā un dziļāka kļūdu labošana. Tas viss papildina to, kas tika dekodēts līdz šim.
- **FSK441:** pilna «(N)» rinda ar diviem pareiziem izsaukuma signāliem virza QSO uz priekšu. Rindas, kurās nekas nav atpazīstams, ir pelēkas. **Nenolasīti: N** glabā pēdējos 20 nenolasītos pingus: ar vienu klikšķi var mēģināt vēlreiz.
- **FT8, vairāk vāju signālu:** vairāk gājienu vēlajā fāzē, smagākie tikai ātros datoros. Robežgadījumu signāli ir pelēki ar «?»: tie nesāk automātisku atbildi un netiek sūtīti uz PSK Reporter.
- **FT8, dB kā WSJT-X:** spēcīgām stacijām nosūtītie raporti ir augstāki nekā iepriekš.
- **FT4:** vēl viens gājiens vājiem signāliem un mazāk darba datoram. Jutīgais dzinējs vienmēr ir ieslēgts, un nekas nav jāizvēlas.
- **QO-100 un satelīti:** ja ieslēgta **Dreifa atgūšana**, no 144 MHz uz augšu tiek atgūti FT8 signāli, kuru frekvence slīd. Pēc noklusējuma izslēgta, tikai ātriem datoriem.
- **Q65:** redzams, cik periodu ir vidējots. EME režīmā brīdinājums parādās 10, 3 un 1 minūti pirms kopīgā Mēness loga beigām.
- **Cik droša ir rinda:** paturi peli virs FT8 vai FT4 rindas, un rīkpadoms pateiks «droša», «laba» vai «robežgadījums».

## Raidīšanas drošība

- **PTT sargs** (Windows): neliela atsevišķa programma atlaiž PTT, ja NBMODES avarē vai tiek aizvērts piespiedu kārtā.
- **TX bez operatora:** apstājas pēc tevis izvēlētā minūšu skaita. Pēc noklusējuma izslēgts, atrodams Iestatījumi › Vispārīgi.
- **Dekoders, kas nepalaižas no jauna:** NBMODES paliek atvērts, aptur TX un mēģina vēlreiz pēc 5, 15 un 60 sekundēm. MSK144 režīmā vari turpināt raidīt.
- **Multi Answer** vienmēr ir izslēgts, kad NBMODES tiek palaists.
- **Aizvēršana QSO laikā:** vari izvēlēties **Aizvērt QSO beigās**.
- **Hound:** saukšanas minūtes nosaka Iestatījumos.

## Logi

- **Izvēlne vienmēr redzama** (IK0NHT, Pierluigi): izvēles rūtiņas, kas to paslēpa, vairs nav.
- **Jau nostrādātās stacijas pārsvītrotas katrā ziņojumā** (IZ8EDJ, Oreste), ne tikai CQ un 73.
- **Brīdinājums «jūs sauc»** (IZ0BTV, Simone): ar «CQ: None» tas paliek ekrānā, kamēr kāds tevi sauc. Ja brīdinājumu ir vairāki, tie mainās pēc kārtas.
- **Divi augsta kontrasta motīvi**, melns un balts, un vieglāk lasāmi tumšie motīvi.
- **Ctrl un peles ritenītis** maina dekodējumu izmēru. Pamīšus ēnotas rindas ieslēdz izvēlnē Skats.
- **Divkārša klausīšanās** (IK0NHT): «[S]» apzīmē rindas, ko dzirdējis tikai SDR. Platjoslas klausīšanās aptver arī 160 un 80 metrus.

## Žurnāls, tīkls un faili

- **eQSL, QRZ un Club Log:** bez tīkla QSO gaida un pēc tam aiziet paši. **Nenosūtīti** žurnāla logā parāda, kuru trūkst un kāpēc. Pēc labojuma NBMODES jautā, vai sūtīt QSO vēlreiz.
- **eQSL parole** ir sistēmas atslēgu glabātuvē, vairs ne atklātā tekstā. Ja atgriezies pie vecākas versijas, tā jāievada no jauna.
- **ASV štati pa diapazoniem:** nostrādāto un apstiprināto štatu tabula žurnāla loga izvēlnē.
- **JTAlert un GridTracker** saņem arī filtru paslēptās rindas. Cita programma vairs nevar aizvērt NBMODES.
- **KiwiSDR:** tā dzirdētais vairs netiek sūtīts uz PSK Reporter un LiveCQ.
- **Saglabātie WAV faili:** ne vairāk kā 5 GB vai tevis izvēlētais apjoms. Pirmajā reizē brīdinājums parādās trīs dienas pirms dzēšanas.
- **Pēdējās 10 audio minūtes** atkārtotai dekodēšanai. Pēc noklusējuma izslēgts.
- **Bojāti iestatījumi:** NBMODES pats atjauno kādas iepriekšējas dienas kopiju un par to paziņo.
- **WSJT-X konfigurācijas** var importēt kā pilnus profilus.

## Vieglāk

- MSHV dzinēji aizņem par 71-78 MB mazāk atmiņas, un programmas žurnāls tiek rakstīts diskā daudz retāk.

Šīs funkcijas ir pārbaudītas datorā, vēl ne ēterā. Ja tās lieto, pastāsti mums, kā gāja.

# Kas jauns versijā 1.18.0

## QSO un dekodēšana

- **Multi Answer, TX, kas palika izslēgts** (IZ0BTV, Simone): NBMODES tagad pats atgriežas pie CQ, arī tad, ja otra stacija nesaņem tavu RR73 un atkārto raportu. Žurnāls pieraksta, kāpēc TX izslēdzās. RR73 tiek nosūtīts vēlreiz uzreiz, arī ja «CQ:» ir izslēgts.
- **Multi Answer ar vairākiem slotiem** (IW0QOX, Andrea): stacijas, kas QSO jau pabeigušas, saņem 73, nevis vēl vienu RR73.
- **Apšaubāms lokators:** FT8 un FT4 režīmā zīme «⚠» parāda lokatoru, kas ir tālu no izsaukuma signāla valsts. Rinda paliek, bet netiek skaitīta kā jauns kvadrāts.
- **Izsaukuma signāls un lokators bez CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» vairs netiek rādīts kā Japāna; valsts ir izsaukuma signāla valsts.
- **Dubultklikšķis uz salikta izsaukuma signāla 73** (IZ7NLJ): rindā, piemēram, «IU5SEY/7 \<E21EIC\> 73» tagad tiek saukts E21EIC. Agrāk palika iepriekšējais DX, un 73 saņēma tas.
- **MSK144:** vēl viens mēģinājums pingos, kuros signāla fāze nobīdās. Tas papildina līdzšinējo dekoderi, to nemainot.
- **FSK441, otrais dekoders (N):** tagad pēc noklusējuma ieslēgts, un vienu reizi tas ieslēdzas arī tiem, kas atjaunina. Ja to izslēdz, tas paliek izslēgts.
- **FT8, mazāk nepareizu raportu:** pazuduši tie, ko dekoderis pārnesa no iepriekšējā perioda.
- **Hound brīdinājums:** ziņojums pasaka, ja Hound vai SuperHound ir ieslēgts parastajā FT8 izsaukuma frekvencē.

## Logi

- **Logi pielāgojas labāk:** vienāds izmērs vienmēr dod vienādu izskatu, un pogas sašaurinās, nevis iziet ārpus malas.
- **Tās pašas komandas katrā skatā.** Viena režīma komandas redzamas tikai tajā režīmā.
- **QSO un kvadrātu skaitītājs** izmantotajam režīmam.
- **Žurnāla logs sakārtots pēc datuma un laika** (IC8FAX).
- **Krāsa visās rindās** (IK3BNO, Emiliano): ieslēgta pēc noklusējuma, vienu reizi arī tiem, kas atjaunina.
- **Ūdenskritums ar skalu augšā** (IC8AIK, Mario): pēc izvēles, spektra līniju un laika pogā.
- **Tumšie motīvi:** «jau strādāts» zaļā krāsa ir tumšāka, un tekstu var izlasīt.
- **Mazāki izsaukuma signāli starp < >** (IZ7NLJ): izvēle izvēlnē Skats, pēc noklusējuma izslēgta. Garās rindas aizņem mazāk vietas, un valsti ir vieglāk izlasīt.
- **Frekvenču saraksts** (IZ7NLJ): sadaļā Iestatījumi › Vispārīgi vari izvēlēties tā fontu un līdzinājumu. Lapā Frekvences ir trīs iekšējās cilnes un filtri Diapazons un Režīms, un tā ir salasāma arī 1024x768 izšķirtspējā.
- **JTDX skats** (IZ7NLJ): joslu starp abiem dekodēšanas logiem var pavilkt tālāk pa labi.

## Radio un SDR

- **Klikšķis uz režīma** (IK0NHT, Pierluigi): atgriež radio datu režīmā, ja cita programma to atstājusi LSB vai CW.
- **IC-7610 kā SDR** (IK0XBX): viens vienīgs ieraksts, «IC-7610 (automātiski)», pats atrod pareizo ceļu.
- **KiwiSDR un tīkla SDR:** ielīmē tīmekļa lapas adresi; nesen lietotie un iecienītie uztvērēji tiek saglabāti.
- **MAP65 un QMAP ar vairāk uztvērējiem:** RTL-SDR, Airspy, HackRF, SoapySDR un HPSDR, arī ar divām antenām. Linrad darbojas kā līdz šim. Tie seko radio pat tad, ja SDR ir pie tā IF izejas.
- **Platjosla cilnēs** (IK0NHT): HF un 50 MHz, VHF ar transverteri, MAP65 un QMAP, katrai savi kanāli.
- **MSKMAP, eksperimentāla:** atsevišķa programma, kas dekodē MSK144 visā SDR platumā. Veic dubultklikšķi uz stacijas, un NBMODES pāriet turp ar jau aizpildītu izsaukuma signālu; TX ieslēdz tu pats.
- **Profili** (DK5EW): izsaukuma signāls un lokators jau ir aizpildīti, un poga izveido profilu citam radio. **Pārvērst par vienas radiostacijas profilu…** piešķir savu radio un audio profilam, kas mainīja tikai izsaukuma signālu.

## Tīkls un žurnāls

- **N6NU LiveCQ:** vari sūtīt savus dekodējumus un lasīt citu. Pēc noklusējuma izslēgts.
- **DX cluster** (IC8FAX): fonta izvēle, iestatījumi tajā pašā logā, automātisks katra QSO spots (pēc noklusējuma izslēgts).
- **LoTW** (DD0VF, Steffen): beigu datums pēc tavas izvēles, un opcijas atveras arī no Filtriem.
- **QRZ un Club Log** (IU8MHG, Gianni): kopā ar atslēgu nokopētās atstarpes tiek noņemtas, un atslēgu var ievadīt no jauna no izvēlnes.
- **QSO imports no Log4OM un CQRLOG:** frekvence, diena un laiks ir pareizi. Ja jau importēji no CQRLOG vai cita SQLite žurnāla, pirms jauna importa izdzēs šos QSO, citādi tie būs dubulti.
- **Precīzāks ASV štats:** ja kvadrāts aptver vairākus štatus, tiek izmantots CALL3 lokators, un štats nonāk arī žurnālā. **Aizpildīt trūkstošos ASV štatus…** žurnāla loga izvēlnē papildina vecos QSO: vispirms parāda skaitļus un pajautā.
- **Saglabātie WAV faili** arī tikai **1 dienu**: Fails › Saglabāt › Paturēt saglabātos WAV failus.

## Vieglāk

- CALL3.TXT ikstundas saglabāšana no apmēram 3,5 sekundēm samazinās līdz 0,3. Komandu panelis vairs netiek mērīts no jauna katrā TX sākumā un beigās. Ārpus FT8 un FT4 tiek atbrīvoti apmēram 50 MB.

Šīs funkcijas ir pārbaudītas datorā, vēl ne ēterā. Ja tās lieto, pastāsti mums, kā gāja.

# Kas jauns versijā 1.11.0

Versija 1.11.0 sakārto saskarni (viena ☰ izvēlne katrā skatā, katrā skatā tās pašas komandas, rīka padomi izvēlnēs), pārņem no JTDX izcelšanu un daudz pilnīgāku iestatījumu importu, padara drošus automātiskos atjauninājumus un saglabāto failu tīrīšanu un pievieno rotatoru uz karstajiem punktiem, KiwiSDR un SpyServer, kā arī teksta logus cluster un lidmašīnām. Ja jaunā funkcija ir izslēgta, dekodēšanas, faili un ekrāns paliek tādi paši kā iepriekš.

## Kā pāriet uz 1.11.0 (izlasi vispirms)

- **Ja tev ir 1.9.0 vai 1.10.0, versija 1.19.0 vienreiz jāinstalē ar roku.** Šīs versijas neredz jauno atjauninājuma pakotni (`.nbmpkg2`). Lejupielādē instalētāju no NBMODES-IC8TEM laidienu lapas GitHub: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) 64 bitu Windows, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) 32 bitu Windows, tā paša veida, kāds tev bija. Instalē to pāri vecajai versijai: iestatījumi un žurnāls paliek.
- **Pēc tam atjauninājumi ir automātiski ar apstiprinājumu**: NBMODES pats lejupielādē un pārbauda jauno versiju, tad jautā «**Install now?**» (instalēt tagad?) un instalē tikai tad, kad stacija ir dīkstāvē (skat. «Automātiskie atjauninājumi» nodaļā **Pārbaudes rīki**).
- Jaunais pakotnes nosaukums aizsargā tos, kas lieto 32 bitu versiju: agrāk viņi varēja saņemt 64 bitu pakotni, un NBMODES vairs nestartēja.

## Viena ☰ izvēlne un rīka padomi izvēlnēs

- **Viena izvēlne katrā skatā.** Parastajā un JTDX skatā augšējā zilajā joslā ir tikai **☰ Izvēlne** (vārdu Fails, Skats, Dekodēšana… tur vairs nav); kompaktajā un MSHV skatā ir ierastā poga **☰**. **Ctrl+Shift+M** to atver katrā skatā. Pašā augšā ir **Automation** (automatizācija): Multi Answer, Medības W&P+, Wait and Pounce, Atbilde uz CQ, DXpedition (Fox/Hound), Lokatori un DXCC; zem tās, kā līdz šim, Fails, Skats, Dekodēšana, Piederumi, Rīki, Profili un Palīdzība. Automation vienumi paliek arī izvēlnē Piederumi. Šajā rokasgrāmatā «Fails › …» nozīmē «☰ › Fails › …». Īsinājumtaustiņi paliek tie paši.
- **Menu tooltips** (rīka padomi izvēlnēs): ja apturi peli virs izvēlnes vienuma, redzi, ko tas dara, vai tas liek tev raidīt un kāpēc tas ir pelēks. Tos izslēdz ar **☰ › Skats › Menu tooltips** (pēc noklusējuma ieslēgti).
- Logos ar cilnēm cilņu nosaukumi vairs netiek apgriezti.

## Skati: visur tās pašas komandas

- **Komanda ir viena un tā pati katrā skatā**: Auto Seq, Tikai CQ, F pielaide, «Tx CQ» un Fiksēt Tx frekv. (JTDX skatā saukta **Tx/Rx Split**) katrā skatā darbojas vienādi, un kopijas ir pelēkas, kad īstā komanda ir pelēka. Ja skats nerāda ieslēgtu komandu, tas to pasaka: «**⚠ Active, not shown here: …**» (aktīvs, šeit netiek rādīts).
- **Profils, Režīms un Josla zilajā joslā**: **profila pārslēgs** (profila nosaukums, ar «+» jauna profila izveidei) ir augšējā zilajā joslā, tūlīt aiz virsraksta un pirms ☰ Izvēlne. Ja zilā josla ir par šauru (logs šaurāks par aptuveni 900 pikseļiem), profila pārslēga vietā apakšā parādās poga ar profila nosaukumu; kompaktajā un MSHV skatā šī poga ir apakšējā joslā. Režīmu un joslu rindas var paslēpt ar **Skats › Show the Mode and Band rows** (rādīt režīmu un joslu rindas) vai ar **Iestatījumi › Dažādi › Mode and Band rows:** (režīmu un joslu rindas): Automātisks / **Always shown** (vienmēr redzamas) / **Always hidden** (vienmēr paslēptas). Ar **Automātisks** (pēc noklusējuma) tās ir paslēptas, kad logs ir šaurāks par 1100 pikseļiem; tad zilajā joslā parādās nolaižamie saraksti **Režīms** un **Josla** ar tiem pašiem režīmiem un joslām kā pogas.
- **Parastais skats mazā logā**: zem aptuveni 1440×900 kolonna Statuss saliecas pogā **Statuss**; zem 1100 pikseļiem dekodēšanas logi kļūst platāki.
- **Kompaktais skats**: ar izslēgtu Multi Answer ir lodziņš **Commands** (komandas) ar kartītes komandām, un zem pogām vienmēr ir **Vol RX**, **Vol TX** un **Fiksēt Tx frekv.**
- **JTDX skats**: atdalītāju starp dekodēšanām un labo daļu var pārvietot, un tā vieta tiek saglabāta; Fox kartīte ir redzama pilnībā pie 1024×768.
- **JTDX skats ar trim kolonnām**: 15 collu ekrānos (1366×768, 1280×720) Joslas aktivitāte, Rx frekvence un komandas ir blakus. **JTDX view, two columns** (JTDX skats, divas kolonnas) ir otrā izvēle izvēlnē **☰ › Skats › Galvenā loga izkārtojums**: dekodēšanas blakus pilnā platumā un komandas joslā zem tām. Līdz 1366 pikseļiem Multi Answer kartīte ir kompaktāka.
- **Maksimizēts logs pirmajā palaišanā**: pirmo reizi galvenais logs atveras maksimizēts; pēc tam tas atveras tāds, kāds bija aizverot.
- **MSHV skats**: kad vietas ir maz, pirmais piekāpjas spektrs, tāpēc dekodēšanas un komandas paliek veselas; pārslēdzoties uz MSK144, komandas vairs nepārlec no savas vietas.
- **Šaurāks spektrs**: 4:3 monitoros ūdenskritums 1024 pikseļos var aptvert tikai 0–3000 Hz, galvene pārnesas vairākās rindās, un ir lodziņš **Scale** (mērogs) kā JTDX.
- **Audio spektrs no 0 līdz 3000 Hz** pēc noklusējuma: pirmo reizi atverot, spektrs rāda 0–3000 Hz, un **Sākums** galvenē vienmēr paliek redzams. Taču **dekodēšana** vienmēr aptver vismaz 4000 Hz: signāli virs 3000 Hz tiek dekodēti arī tad, ja tu tos spektrā neredzi.
- **MS displejs atsevišķā logā**, par trešdaļu mazāks, ar to pašu teksta izmēru.
- **Ritenītis tikai pēc klikšķa**: Vol RX, Vol TX, AGC un jauda mainās ar peles ritenīti tikai pēc klikšķa uz slīdņa, tāpēc tu tos nejauši nemaini, kad pele pārvietojas tiem pāri.

Skat. nodaļu **Galvenais logs**.

## Fox, Hound, SuperFox un SuperHound katrā skatā

Apakšizvēlne **DXpedition (Fox/Hound)** (DX ekspedīcija) ir izvēlnēs **☰ › Automation** un **☰ › Dekodēšana › Režīms**, ar vienu atzīmētu izvēli (Izslēgts, Hound, SuperHound, Fox, SuperFox), kā arī «Automātisks Hound, kad dzirdams Fox» un «Atpazīt SuperFox arī parastajā FT8»; sarkana poga rāda stāvokli. Ar Fox vai SuperFox Multi Answer izslēdzas un atgriežas ar parasto FT8. Izejot no FT8, Fox un Hound izslēdzas paši, kopā ar Iespējot Tx.

## Filtri, Bypass, izcelšana un sarkanās rindas

- **Poga Bypass** Joslas aktivitātes galvenē, katrā skatā: uz brīdi parāda visu; tā nekad nav ieslēgta kopā ar Filtri un CQ/73.
- **Tas pats klausīšanās bloks katrā skatā**: Dziļums, NB2, ZAP, AGCc, Filtri, Bypass, CQ/73 un **More…** (vairāk…), un izvēlne **☰ › Dekodēšana** sakārtota tajās pašās grupās: **Signal cleaning** (signāla tīrīšana), **Lines to show** (rādāmās rindas), Meteoru izkliede. Neviena opcija nav noņemta.
- **Highlight callsigns, grids and countries** (izcelt izsaukuma signālus, lokatorus un valstis) kā JTDX: meklētās rindas slīprakstā ar lielajiem burtiem tevis izvēlētajā krāsā, neko neslēpjot. JTDX skatā trīs rindas «izsaukuma signāli / lokatori / valstis» tagad izceļ, nevis slēpj.
- **Tas, kas tevi sauc, vienmēr ir sarkans**: sarkans fons un melns teksts katrā skatā un logā.
- **Filtru lodziņi bez garuma ierobežojuma**, un DXCC filtros darbojas arī īsais valsts nosaukums («Germany»).
- «Tikai CQ/73» filtrē arī SWL skatā un apstiprinātajās AP rindās.

Skat. nodaļu **Krāsas, paziņojumi un filtri**.

## Pilnīgāks imports no JTDX

**☰ › Fails › Importēt iestatījumus no WSJT-X / JTDX / MSHV…** tagad no JTDX pārņem abus krāsu komplektus (gaišo un tumšo), ziņojumu filtrus, meklēto sarakstus, brīdinājumus un lokatoru līdz 8 rakstzīmēm; ar TCI audio tas ieslēdz arī TX audio caur TCI. Tas pārņem arī meklētās valstis (ieskaitot WAE vienības), JTDX filtrus, kas slēpj izsaukuma signālus vai valstis (ja tie JTDX bija ieslēgti), **Hide partially transmitted messages** (slēpt daļēji noraidītus ziņojumus) un FT8 pāreju skaitu. Paroles un žetoni nekad netiek pārņemti. Skat. nodaļu **Instalēšana un pirmā palaišana**.

## Dekodēšana

- **Saliktie izsaukuma signāli**: papildu atmiņa daudzpavedienu FT8 dekoderā, pēc noklusējuma ieslēgta, atrod vairāk rindu ar saliktiem izsaukuma signāliem vai «< >».
- **JTDX rc9 front end** un **WSJT-X b8 in addition**: divas eksperimentālas FT8 dekodera opcijas, pēc noklusējuma izslēgtas.
- **MSK144**: pings tiek dekodēts tikai vienreiz, bez dubultām rindām.
- **Lokatora meklēšana** (poga Meklēt, Ctrl+L, dubultklikšķis) arī aiz CALL3.TXT miljonās rindas: agrāk izsaukuma signāli pēc OM6KDD netika atrasti.
- **Dekodēšana vismaz līdz 4000 Hz**: arī vēlā fāze un otrais SDR kanāls, kas agrāk apstājās pie 3200 Hz.
- **Tx CQ uzreiz pelēks**, kad izsaukuma signāls kļūst salikts, arī aizverot iestatījumus un mainot apakšprofilu; CQ frekvenci var ierakstīt tikai ar ieslēgtu **Tx CQ**.
- **Divi atvērti NBMODES**: vēlās fāzes dekodēšanas vairs nesajaucas starp abām kopijām.

## Iekārta un CAT

- **TX tajā pašā frekvencē, kur DX**: jaunais lodziņš **Allow TX on the same frequency as the DX** (atļaut raidīt tajā pašā frekvencē, kur DX; *Iestatījumi › Vispārīgi*, lodziņš **Uzvedība**) ir **pēc noklusējuma ieslēgts**, arī tiem, kas atjaunina. FT8 un FT4 režīmā WSJT-X apstāšanās pret QRM ir noņemta: ja tu sauc DX viņa paša frekvencē un viņš atbild kādam citam, TX turpinās. Apstāšanās paliek Fox/Hound, sacensībās, ar Medības W&P+ un ar Multi Answer. Ja vēlies WSJT-X un JTDX uzvedību, noņem atzīmi. Pēc IK0NHT lūguma.
- **Iekārtas ieslēgšana un izslēgšana** no programmas, kā JTDX: **☰ › Rīki › Radio power** (iekārtas barošana) un divi lodziņi izvēlnē **Iestatījumi › Iekārta**.
- **Split «Imitēt»**: no citas lietošanas palicis VFO B vairs nekļūst par raidīšanas frekvenci; raidīšanas frekvence tiek pārbaudīta pirms PTT.
- **Bez CAT** programma atsāk no pēdējās izmantotās frekvences.
- **ALC**: Vol TX ierobežojums paliek fiksēts un vairs nekrīt ar iekārtām, kas sūta ALC tikai kā 0 vai 100 %.
- **Dubultklikšķis uz spota ar ieslēgtu Iespējot Tx**: josla mainās un Iespējot Tx izslēdzas, lai vecais ziņojums neaizietu ēterā jaunajā joslā.
- Linux vidē skaņas kartes nolaižamais saraksts ir parasts saraksts ar ritjoslu.
- **Iekārtas ar TCI**: ja SDR programma (ExpertSDR, Thetis…) pārstāj atbildēt, kamēr savienojums vēl ir atvērts, vai RX audio vairs nepienāk, NBMODES to pamana, paziņo statusa joslā un ik pēc 5 sekundēm pats savienojas no jauna; kamēr savienojums nav atjaunots, tas neraida.
- **Otrs NBMODES tajā pašā iekārtā**: ja cits NBMODES jau vada to pašu iekārtu (tas pats COM ports vai tas pats TCI), otrā kopija startē **bez CAT, tikai klausīšanās režīmā**: tā uztver audio, nevada iekārtu un neraida. Iestatījumi nemainās.
- **Draiverī iestrēdzis CAT**: ja iekārta neatbild 45 sekundes, brīdinājums pasaka, ko darīt (uz dažām sekundēm atvieno USB kabeli); NBMODES pats savienojas no jauna. Saite **Detaļas** sarkanajā lodziņā rāda pēdējos Hamlib ziņojumus, un Hamlib kļūda tiek uzrakstīta vienā teikumā.
- **Startējot iestrēgusi kopija**: ja kāda NBMODES kopija iestrēga aizverot, startējot to var aizvērt un palaist normāli.
- **Pulkstenis tiek labots pats**: ja datora pulkstenis steidzas vai atpaliek, NBMODES to mēra ar NTP serveri (vai, ja neviens serveris neatbild, ar dekodēšanu vidējo DT) un labo līdz 3 sekundēm uztveršanai un raidīšanai, neaizskarot Windows pulksteni. Skat. «Pulkstenis un periods» nodaļā **Galvenais logs**.

## Žurnāls

- Pēc katra ierakstīta QSO statusa josla paziņo, ka QSO ir ierakstīts žurnālā (izsaukuma signāls, josla un režīms).
- Žurnāla RX frekvence tiek aprēķināta ar RX audio, un QSO ierakstīšanas logā ir lauks **TX Frequency**: PA1HD idejas QO-100.
- Žurnāla logs tiek atjaunināts pēc katra QSO.

## SDR, platjoslas klausīšanās, cluster un lidmašīnas

- **KiwiSDR** (I/Q un audio) un **SpyServer**: tīkla uztvērēji, tikai uztveršanai.
- Cilne **DX alerts** (DX brīdinājumi) HF platjoslas klausīšanās logā: viena rinda katram izsaucamajam DX, ar joslām un režīmiem, kuros tas dzirdams.
- **Dubultā klausīšanās SDR + iekārta** ar pareiziem skaitītājiem un bremzi tāliem uztvērējiem.
- **ExtIO ar tādu pašu arhitektūru kā programmai**: 64 bitu NBMODES (x64) ielādē 64 bitu ExtIO DLL, 32 bitu NBMODES (x86) ielādē 32 bitu ExtIO DLL (gandrīz visas, kas izveidotas HDSDR). Nepareizas arhitektūras DLL dod skaidru ziņojumu: instalē NBMODES ar tādu pašu arhitektūru kā DLL.
- Logs **Telnet cluster** ar servera tekstu un logs **Aircraft data** (lidmašīnu dati) ar katru datu apmaiņu ar airplanes.live, VHF e Superiori un OpenSky.
- Otrais kanāls un platie kanāli atsevišķā pavedienā: ar četriem vai vairāk kanāliem par aptuveni ceturtdaļu mazāk CPU.

## Rotators un logs «Station»

- **☰ › Rīki › Station (rotator, power, SWR)…** (stacija: rotators, jauda, SWR): rotators (Turn, Stop, To DX, Long path) un iekārtas jaudas mērītājs vienā logā.
- **Rotators uz karstajiem punktiem A/B** meteoru izkliedes režīmos, ar pusi, kas izvēlēta skeda sākumā.

## Makro kā MSHV

Tx1–Tx7 makro kā MSHV, arī MSK144, FT8, FT4, Q65 un JT65, ir iestatījumu cilnē **Tx makro**; **☰ › Rīki › MS macros (as MSHV)…** (MS makro kā MSHV) atver šo cilni. Noklusējuma makro dod tos pašus ziņojumus kā iepriekš.

## Atmiņa datoros ar mazu RAM

- **Ūdenskritums un grafiskā karte**: ar dažām grafiskajām kartēm GPU zīmētais ūdenskritums aizņēma arvien vairāk atmiņas. Tagad NBMODES to pamana, pārceļ zīmēšanu uz procesoru un paziņo par to statusa joslā. Ar **☰ › Skats › Izskats › Ūdenskrituma un spektra zīmēšana › Automātiski (GPU, ja piemērots)** tas pēc 7 dienām atkal mēģina GPU; ar **Vienmēr ar GPU** tas paliek uz GPU.
- **Paneļu vēsture**: datoros ar 4 GB RAM vai mazāk dekodēšanas paneļi glabā pēdējās 1000 rindas (līdz 1.13 bija 2000; 32 bitu versijā ar vairāk nekā 4 GB ir 2000), tāpēc garās sesijās atmiņa neaug.
- **Ātrāks CALL3.TXT**: tas tiek nolasīts sekundes daļā, vēlā fāze netur atmiņā tā otru kopiju, un fails tiek saglabāts ne biežāk kā reizi stundā un aizverot.

## Aizvēršana, sastingšana un žurnāli

- **Vairs nesastingst aizverot**: iekārtu gaida ne ilgāk par 10 sekundēm, un CALL3.TXT tiek rakstīts fonā; NBMODES aizveras arī tad, ja iekārta vai kāds savienojums neatbild.
- **Brīdinājums par sastingšanu**: ja NBMODES 60 sekundes paliek sastindzis, logs «NBMODES is not responding» (NBMODES neatbild) to pasaka un sagatavo uz darbvirsmas atbalsta zip failu, ko nosūtīt IC8TEM. Vari izvēlēties **Wait** (gaidīt) vai **Aizvērt**.
- **«Preparing the callsign list…»** (sagatavo izsaukuma signālu sarakstu…): šī rinda parādās statusa joslā, kamēr NBMODES no jauna nolasa izsaukuma signālu sarakstu, lai neizskatītos, ka tas ir sastindzis.
- **Detalizētie žurnāli**: tiek glabātas pēdējās 30 dienas, vecākie tiek izdzēsti paši.

## Drošāki atjauninājumi un saglabātie faili

- **Atjauninājumi ar apstiprinājumu**: tikai oficiālās versijas, nav jāveido žetons, nekad raidīšanas laikā, viena lejupielādēta kopija, rezerves kopija pirms instalēšanas un atgriešanās pie iepriekšējās versijas, ja kaut kas noiet greizi.
- **Saglabāto failu tīrīšana**: «Dzēst saglabātos failus pēc 30 dienām» un «Paturēt saglabātos WAV failus» dzēš tikai failus ar nosaukumiem, ko tiem devusi programma; agrāk pirmā opcija dzēsa visus vecos failus mapē.
- **Atjauninājumu pārbaude ne biežāk kā reizi dienā**: NBMODES nejautā GitHub katrā palaišanā; **Pārbaudīt tagad** vienmēr pārbauda uzreiz.
- **Sākuma ekrāns**: ja atzīmēji **Do not show this again** (vairs nerādīt), tas parādās vēlreiz vienu reizi ar katru jaunu versiju; lodziņš tagad vienmēr pieņem klikšķi.

## Pēdējie papildinājumi versijā 1.11.0

- **Datoros, kas netiek galā** (490. punkts): pirmā dekodēšana iet līdz 3000 Hz, nevis 4000, pēc tam tiek samazināti cikli un jutība; kad datoram atkal ir rezerve, tā pati atgriežas pie 4000 Hz. Skat. nodaļas **Dekodēšana** sadaļu «Lēni datori».
- **JTDX skats** (500. punkts): pie pogām **Meklēt** un **Pievienot** tu vari nolasīt DX azimutu un attālumu (**Az** un **km**; MS režīmos arī **HOT** un **El**), kā JTDX. Pogas Tx1–Tx6 var nolasīt arī ar šauru logu, un atsevišķais logs **Statuss un dekodēšana** atveras blakus galvenajam.
- **Kompaktais skats: «Kas mani uztver»** (503. punkts): ar izslēgtu Multi Answer tā kartīte rāda **Kas mani uztver**, pēdējās stacijas, kas tevi uztvēra pēc PSK Reporter (izsaukuma signāls, dB, attālums, pirms cik minūtēm); «recent/far» (nesenās/tālākās) maina secību, bet ⧉ atver pilnu sarakstu, kas ir arī izvēlnē **Logi › Stacijas, kas mani uztver (PSK Reporter)**.
- **Nav sarkanā un zilā izcēluma** (502. punkts): sarkanais (DX izsaukuma signāls) un zilais (DX lokators) izcēlums, kas mantots no WSJT-X Improved, ir noņemts visos skatos; abi lodziņi no Iestatījumiem ir pazuduši.
- **Multi Answer** (499. punkts): no rindas paņemta stacija, kas nekad neatbild, tiek atstāta pēc 3 izsaukumiem; tā, kas jau ir atbildējusi, seko iestatījumam «Mēģinājumi slotā pirms tā atstāšanas». Ja tā sauc atkal, tā atgriežas rindā. Ja joslu nomaina ar iekārtas pogu, Multi Answer un Medības W&P+ apstājas.
- **FT-847** (504. punkts): atzīmē **Nolasīt un rādīt PWR un SWR** (Iestatījumi › Iekārta) un iestatī iekārtas METER taustiņu uz PO: raidīšanā NBMODES rāda jaudu kā JTDX (orientējoši vati). FT-847 jaudu nevar iestatīt caur CAT: **Jauda** slīdņa vietā ir teksts «Jauda: radio».
- **CAT ports** (499. punkts): ja CAT COM ports pazūd, programma pati savienojas no jauna, kad tas atgriežas (TX paliek izslēgts). Nepareizu iekārtas režīmu NBMODES izlabo pats (497. punkts). **Pārbaudīt CAT** kopijā, kas tikai klausās, paliek sarkans («Radio jau tiek izmantots») (491. punkts).
- **Palīdzība un pirmā palaišana** (491. punkts): **Palīdzība › Rādīt sākuma ekrānu vēlreiz**; jaunas versijas pirmajā palaišanā parādās neliels logs ar jaunumiem un **Atvērt rokasgrāmatu**, tikai vienu reizi; otrajam MS displejam ir savi iestatījumi; JTDX imports atnes arī iekārtas ieslēgšanu un izslēgšanu (RigPower); atbalsta zip failam ir nosaukums `NBMODES-support-…zip`.
- **Iestrēgšana raidīšanas laikā** (494. punkts): ja NBMODES raidīšanas laikā iestrēgst ilgāk par 15 sekundēm, tas pats atlaiž PTT un audio un izslēdz Iespējot Tx: raidīšana neatsākas, kamēr tu to atkal neieslēdz.
- **Disks** (494. punkts): detalizētie žurnāli kopā nepārsniedz 200 MB; ja diskā ir mazāk par 500 MB brīvas vietas, NBMODES izdzēš saglabātos WAV failus, kas vecāki par vienu dienu (nekad pēdējās dienas failus).
- **Audio un gaidstāve** (495. punkts): apstājies audio: brīdinājums pēc 5 s un jauns mēģinājums; pēc gaidstāves izslēdz Iespējot Tx un no jauna savieno iekārtu un audio (pulksteņa labojums nav gaidstāve); UDP ports jau aizņemts: logs piedāvā jaunus portus vai meklē citus.
- **Pašlabošanās** (496. punkts): dekoderis, kas aizveras, pats startē no jauna; bloķēts ADIF žurnāls: rezerves fails un jauns mēģinājums; logi ārpus ekrāna atgriežas ekrānā. Ja antivīruss ievieto karantīnā dekoderi vai kādu no tā DLL, NBMODES neaizveras: brīdinājums pasaka, kāds fails trūkst un kā to atjaunot (vai pārinstalēt), ar **Mēģināt vēlreiz**; kamēr fails trūkst, to atgādina nemainīgs sarkans teksts, un klikšķis uz tā atkal atver brīdinājumu.
- **Atmiņa, ALL.TXT, dublikāti, .ini** (497. un 499. punkts): 32 bitu versija ar maz atmiņas atbrīvo daļu un brīdina vienreiz; ALL.TXT ir viens fails mēnesī; dublikāta QSO tomēr tiek ierakstīts, ar brīdinājumu; bojāts iestatījumu .ini tiek pats nomainīts ar rezerves kopiju.
- **Testi (`--test-mode`)** (492. punkts): NBMODES neko nelejupielādē no interneta (CALL3, LoTW, cty.dat, Hamlib, paraugi, DX ekspedīciju kalendārs). Iemācītie lokatori iet uz `CALL3-in-attesa.txt` un aizverot uz CALL3.TXT; CALL3.TXT ar dubultiem blokiem beigās pats sevi iztīra, nezaudējot ierakstus; manuālie, fiksētie un cluster ieraksti vairs nemainās līdz ar spotiem.

### JTAlert lietošana ar NBMODES-IC8TEM

JTAlert vēl nepazīst NBMODES-IC8TEM pēc nosaukuma: startējot tas meklē WSJT-X (`wsjtx.exe`) un UDP portu ņem no tā iestatījumiem. Tāpēc vienreiz palaid WSJT-X pirms NBMODES.

1. WSJT-X programmā, Settings › Reporting, pieraksti «UDP Server» adresi un portu (parasti `127.0.0.1` un `2237`); atstāj «Accept UDP requests» ieslēgtu.
2. NBMODES tajā pašā cilnē (Iestatījumi › Ziņošana): **tā pati adrese un tas pats ports**, «Pieņemt UDP pieprasījumus» ieslēgts un «Identificēties kā WSJT-X caur UDP» ieslēgts. Aizver NBMODES.
3. Palaid WSJT-X, tad JTAlert; pagaidi, kamēr tas pieslēdzas.
4. Aizver WSJT-X; **JTAlert atstāj darbojamies**.
5. Atver NBMODES: pēc dažām sekundēm JTAlert saņem dekodēšanas, brīdinājumus un ierakstītos QSO, un dubultklikšķis uz izsaukuma signāla JTAlert logā atbild tam NBMODES.

Nekad nedarbini WSJT-X un NBMODES vienlaikus ar vienu un to pašu UDP portu vai vienu un to pašu iekārtu. Portam jābūt vienādam abās programmās, un JTAlert to nolasa tikai startējot: ja to maini, aizver visu un sāc no jauna. Ja pārstartē JTAlert, atkārto 3.–5. soli. Atstāj «Identificēties kā WSJT-X caur UDP» ieslēgtu. Ar `--rig-name` abiem lieto vienu un to pašu nosaukumu. JTAlert 2.100 un jaunāki nedarbojas operētājsistēmās Windows 7 un 8.

## Paldies

Paldies **NB2** filtru (NR0V, LZ2HV, DL2FW) un **ZAP** (K1JT un WSJT Development Group) ideju autoriem, PA1HD par QO-100 idejām un testētājiem, kas izmēģināja šo versiju: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY un citiem. Testētāji ir minēti arī nodaļā **Pateicības**.

# Kas jauns versijā 1.5.0

- **MSHV skats** (*Skats › Galvenā loga izkārtojums › MSHV skats*): viens logs kā MSHV, ar MS displeju iekšā (pašreizējais un iepriekšējais periods, Tone/Contrast, 2D/1D, D1/D2, Speed, Start un Band, Save 1/Save 2, ZAP, NB2), Joslas aktivitāte un Rx frekvence blakus. Ar to pašu izvēlni atgriežas pie parastā vai kompaktā skata.
- **Icom LAN**: jauna iekārta «Icom LAN» izvēlnē *Iestatījumi › Iekārta*: CAT, PTT un 48 kHz audio pa tīkla kabeli, bez skaņas kartes un USB kabeļa; lietotājvārds un parole sistēmas atslēgu glabātuvē, modelis tiek noteikts automātiski. *Vēl nav pārbaudīts ar īstu iekārtu.*
- **Viens Filtru logs**: WSJT-X cilne Filtri tagad ir daļa no NBMODES Filtru loga; slēpjamie atslēgvārdi un izsaukuma signāli ir vienā laukā.
- **Meteoru izkliede**: «Fast Graph» tagad ir *Skats › Meteoru izkliedes displejs*; displejs vairs nepalielina izvēlēto pingu, tam ir slīdnis «Baltās līnijas līmenis» (±20 dB) un nav rūts «Pingu dekodēšanas». MSK144/FSK441 režīmā TX poga rāda «TX 1./nepāra» / «TX 2./pāra». Klikšķa dekodēšana uz displeja darbojas atsevišķi un vairs nesasaldē logu.
- **MSK144**: katrs pings uzreiz nonāk abos dekoderos, WSJT-X un MSHV, un uzreiz parādās Joslas aktivitātē; meteoru izkliedes režīmos neviens filtrs neizņem rindas; «Automātiski» vienmēr izmanto abus dekoderus.
- **Jauns KST čats**: istabu nolaižamais saraksts, filtri pēc attāluma, «Man», «Tikai QRV režīmā», «Slēpt nostrādātos»; ziņojumi kompaktā tabulā un pogas DX izsaukumam, Sked?, QRV šeit, rotatoram, aircraft scatter.
- **Dekodēšanas kā JTDX 2.2.160**: noklusējuma krāsas ņemtas no JTDX; CQ/73 rindās fons apstājas pie punkta; krāsainās rindās teksts ir melns uz gaišiem foniem un balts uz tumšiem, arī pēc tēmas maiņas. Kad periodā nav nevienas rindas, tā pelēkā līnija nepaliek: to aizstāj nākamā perioda līnija.
- **Izvēlnes**: «FT8 Activity» bez dienas; «FT8 AGC kompensācija» tieši zem «Samazināt viltus dekodēšanas»; abi salīdzinājumi izvēlnē *Rīki › Testi un salīdzinājumi*; tulkoti tēmu nosaukumi.
- **Detalizētais žurnāls**: fails glabā tikai pēdējo dienu, pārējais nonāk arhīvā (*Fails › Detalizētais žurnāls*).
- **EME un testu stends**: Doplera nobīde salīdzināta ar MSHV-IC8TEM un ar neatkarīgu aprēķinu (NBMODES ir precīzs līdz 10 GHz); Q65-60D un Echo pārbaudīti ar simulētiem signāliem; LDPC(128,90) un LDPC(174,91) salīdzinājums failā `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: paliek tikai x86_64 pakotne.

# Kas jauns versijās 1.4.1 un 1.4.2

- **JTDX stila dekodēšanas**: pozitīvais un negatīvais DT ir vienā kolonnā; rakstzīme ar LoTW punktu nāk tūlīt pēc perioda pelēkās līnijas; tad valsts un a priori zīme (a1…a9, (L)). Kaut kas jauns (DXCC, kvadrāts, prefikss, izsaukuma signāls) iekrāso visas rindas fonu, treknrakstā.
- **Kompaktais skats**: frekvence, pulkstenis un «TX 00/30» tikai augšējā joslā; sešas lielās pogas 2×3 režģī; šauri Tx1–Tx6 ar RX skaļumu, AGC, TX skaļumu un līmeni kolonnā pa labi no tiem; poga **Filtri** blakus «TX 00/30» (klikšķis = filtri ieslēgti/izslēgti, zaļš = ieslēgti; labais klikšķis = filtru logs).
- **Parastais skats**: ja blakus lielajām pogām nav vietas, skaļumi nonāk kolonnā pa labi no Tx1–Tx6. Mazākas lielās pogas (10 pt) un šaurākas sānu malas.
- **Tēma «Malva»** (gaiši violeta) izvēlnē *Skats › Tēma*.
- **FT8 kā JTDX 2.2.160**: AGC kompensācija (*Dekodēšana › FT8 AGC kompensācija*, pēc noklusējuma izslēgta: ieslēdz to tikai ar ieslēgtu iekārtas AGC) un automātiska DT centrēšana.
- **Multi Answer**: ja RR73 ir vairāk nekā laika logu, žurnālā ieraksta tikai tos QSO, kuru RR73 tiešām tiek raidīts ēterā.
- **CALL3.TXT**: viens fails ar 1 324 009 izsaukuma signāliem (lejupielādēti avoti, fiksēti lokatori no IC8TEM žurnāliem, vhf.csv, JTDX call3) un **DM4X** cluster, kas labo staciju norādītos lokatorus.
- **FT8 Activity**: diena un laiks UTC, nosūtāms ADIF izraksts vakara beigās vai aizverot, lokators no vairāku avotu salīdzinājuma (skat. nodaļu FT8 Activity).
- **Platjoslas klausīšanās**: lauks Frekvences pieņem arī «7.074.000», «14074 kHz», «28.074FT4» un pasaka, ko nesaprata.
- **EME**: Tx Shift līdz ±999,999 MHz ar 1 kHz soli, ar reālo raidīšanas frekvenci.
- **Linux**: pakotnes Arch Linux ARM (aarch64) un Arch/Manjaro/EndeavourOS (x86_64), instalētājs (`sudo pacman -U …`) vai arhīvs lietošanai bez instalēšanas (`./nbmodes.sh`).

# Instalēšana un pirmā palaišana

## Instalēšana

1. Palaid instalētāju `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (64 bitu Windows) vai `…-windows-x86-setup.exe` (32 bitu Windows) un seko soļiem. NBMODES instalējas blakus WSJT-X un JTDX, tos neaizskarot: mapes, iestatījumi un žurnāli ir atsevišķi. Ja tev ir 1.9.0 vai 1.10.0, izlasi «Kā pāriet uz 1.11.0».
2. Instalētājs nesatur SDRplay API un Icom DLL priekš ExtIO: ja tie vajadzīgi, lejupielādē tos no ražotāju vietnēm.
3. Pirmajā palaišanā darbojas **automātiskais pieņemšanas tests**: tas pārbauda audio, CAT, dekoderu ar testa WAV failiem, mapes un tīklu un ieraksta rezultātu detalizētajā žurnālā (rindas `COLLAUDO`). Tas nekad neraida.

## Sākuma ekrāns un galvenais logs pirmajā palaišanā

Kamēr NBMODES startē, parādās **sākuma ekrāns**. Ja atzīmē **Do not show this again** (vairs nerādīt), tu to vairs neredzi, bet kopš versijas 1.11.0 tas parādās vēlreiz **vienu reizi ar katru jaunu versiju**. Pirmajā palaišanā galvenais logs atveras **maksimizēts**; pēc tam tas atveras tāds, kāds bija aizverot.

## Vadīta pirmā palaišana

Pirmajā palaišanā logs soli pa solim piedāvā:

- **importēt iestatījumus** no WSJT-X, JTDX vai MSHV (**Fails › Importēt iestatījumus no WSJT-X / JTDX / MSHV…**). Citu programmu faili tiek tikai lasīti: tu redzi priekšskatījumu, un iestatījumi stājas spēkā, kad nospied OK. No JTDX tiek pārņemtas arī krāsas (gaišās un tumšās), ziņojumu filtri, meklēto saraksti, brīdinājumi un lokators līdz 8 rakstzīmēm, meklētās valstis (arī WAE vienības, piemēram, IT9 Sicīlija), JTDX filtri, kas slēpj izsaukuma signālus vai valstis (tikai ja tie JTDX bija ieslēgti: izsaukuma signāli nonāk Ignore List, valstis DXCC filtros), **Hide partially transmitted messages** (slēpt daļēji noraidītus ziņojumus) un FT8 pāreju skaits; paroles un žetoni nekad netiek pārņemti;
- **importēt žurnālu** no QLog, Log4OM, CQRLOG vai no ADIF faila (**Fails › Žurnāls › Importēt QSO**). Sākotnējais žurnāls nekad netiek mainīts;
- pārbaudīt **izsaukuma signālu, lokatoru un skaņas karti**. Ja skaņas kartes nav, brīdinājums to pasaka uzreiz.

Lai visu izdarītu no jauna, izmanto **Fails › Vadīta pārkonfigurēšana…**, kas iziet tos pašus soļus.

## Stacijas profili

Ja izmanto vairākas iekārtas vai stacijas, katra WSJT-X konfigurācija ir **profils**. Izvēlne **☰ › Profili** tos uzskaita: aktīvais ir atzīmēts, pārējos aktivizē ar vienu klikšķi (iekārta, audio un visi profila iestatījumi mainās kopā).

**Apakšprofili katram izsaukuma signālam** ir kas cits: tie maina tikai izsaukuma signālu un lokatoru (piemēram, IC8TEM mājās un IC8TEM/P pārnēsājamā stacijā), un dekodēšanas paliek. Parastajā un JTDX skatā tos izvēlas augšējās zilās joslas **profila pārslēgā**, tūlīt aiz virsraksta: tā izvēlne uzskaita profilus (aktīvais ir atzīmēts) ar vienumiem **New profile…** (jauns profils), **Edit this profile…** (rediģēt šo profilu) un **Delete this profile…** (dzēst šo profilu), un **«+»** blakus tam izveido jaunu. Ja zilā josla ir par šauru (logs šaurāks par aptuveni 900 pikseļiem), profila pārslēga vietā apakšā parādās poga ar profila nosaukumu; kompaktajā un MSHV skatā šī poga ir apakšējā joslā. Pārslēgšana tiek atteikta, kamēr tu raidi vai QSO ir pusē.

# Galvenais logs

## Loga apgabali

- **Joslas aktivitāte** (pa kreisi): visas perioda dekodēšanas.
- **Rx frekvence**: rindas tavā uztveršanas frekvencē un notiekošā QSO rindas.
- **Komandu kartīte**: ziņojumi Tx1–Tx6, frekvence, pulkstenis, lielās pogas (Iespējot Tx, Apturēt Tx, Uztveršana, Skaņot), RX un TX skaļums.
- **Labā kolonna**: sakļaujamās kartītes **Statuss**, **Rindas un saraksti**, **Dekodēšana**, FT8 Activity un Filtri. Velc joslu malā, lai to paplašinātu vai sašaurinātu; dubultklikšķis atjauno automātisko platumu.
- **Režīmu un joslu pogas**: augšā vai labajā pusē kolonnā (**Skats › Joslas un režīmi labajā pusē**). Ar **Skats › Režīmu un joslu pogas…** izvēlies, kuras pogas rādīt. Ja rindas neietilpst vai ja **Skats › Show the Mode and Band rows** (rādīt režīmu un joslu rindas) ir izslēgts, **Režīms** un **Josla** kļūst par nolaižamajiem sarakstiem augšējā zilajā joslā (*Iestatījumi › Dažādi › Mode and Band rows:* Automātisks / Always shown / Always hidden; Automātisks paslēpj rindas, kad loga platums ir zem 1100 pikseļiem).
- **Spektrs**: pēc noklusējuma rāda 0–3000 Hz; dekodēšana joprojām aptver vismaz 4000 Hz (arī vēlā fāze un otrais SDR kanāls; apakšējā robeža seko laukam **Sākums**).

## Automātiskais izkārtojums un mazi ekrāni

**Skats › Galvenā loga izkārtojums** piedāvā trīs izvēles:

- **Automātisks**: NBMODES izvēlas izkārtojumu pēc loga platuma un augstuma;
- **Joslas aktivitāte pilnā augstumā**: dekodēšanas pa kreisi pilnā augstumā, komandas pa labi;
- **Klasisks**: WSJT-X izkārtojums.

Tajā pašā izvēlnē, sadaļā «Skats», izvēlies skatu: **Parastais skats**, **Kompaktais skats**, **MSHV skats** vai **JTDX skats**. Kopš versijas 1.11.0 komandas ir vienādas katrā skatā; ieslēgta komanda, ko skats nerāda, ir uzskaitīta kā «**⚠ Active, not shown here: …**» (aktīvs, šeit netiek rādīts).

**JTDX skats** ir kā JTDX: Joslas aktivitāte kreisajā pusē visā augstumā, komandas virs un zem Rx frekvences, ar šaurām pogām. Kopš 1.12.0 trīs un divu kolonnu formu vairs nav.

Ja izvēlētais izkārtojums logā neietilpst, NBMODES izmanto tuvāko, kas ietilpst, un ieraksta to žurnālā (rinda «Disposizione finestra»).

### Kompaktais skats (divi NBMODES blakus)

**Skats › Kompaktais skats** (Ctrl+Shift+P) ir paredzēts, lai turētu divus NBMODES blakus 1920×1080 ekrānā, piemēram, vienu katrai iekārtai. Izvēlņu joslas un pogu vietā ir viena rinda:

- **☰** atver izvēlni, to pašu kā katrā skatā (arī ar Ctrl+Shift+M), ar **Automation** (automatizācija) pašā augšā;
- **instances nosaukums** (norādīts ar `-r`, piemēram, `nbmodes.exe -r "IC-9700"`) tās krāsā; krāsa ir arī rindas augšējā mala, un to maina ar **Skats › Instances krāsa…**;
- nolaižamie saraksti **Josla** un **Režīms**, tad frekvence, UTC laiks, TX periods, audio līmenis un CAT statuss.

Joslas aktivitāte aizņem visu augstumu pa kreisi; pa labi paliek Rx frekvence, komandu kartīte un zem tās **Multi Answer** (izslēgts: maza kartīte ar pogu **Ieslēgt**); ar izslēgtu Multi Answer ir lodziņš **Commands** (komandas) ar kartītes komandām, un zem pogām vienmēr ir **Vol RX**, **Vol TX** un **Fiksēt Tx frekv.** Kartītes Statuss, Rindas un saraksti un Dekodēšana, leģenda un pogas pazūd. WSPR režīmā kartīšu kolonna paliek. Nospied vēlreiz Ctrl+Shift+P, lai atgrieztos pie pilnā loga.

Ekrānos, kas mazāki par 1600×900, izvēlnē **Iestatījumi › Vispārīgi › Ekrāns** ir vienums **Mazs ekrāns**: plānākas pogas un lauki un fonts MS Shell Dlg 2 8 punktu lielumā. Ar **Automātisks** programma izlemj startējot.

## Kartīte Statuss

Kartīte **Statuss** režģī rāda: iekārtu un CAT, TX, jaudu un SWR, pašreizējo aktivitāti, pēdējo raidījumu, Doplera nobīdi, tīklu, audio, RAM un CPU lietojumu. Ja iekārta neatbild, ja audio nav ilgāk par 10 sekundēm vai CAT zaudē atbildes, brīdinājums parādās šeit, nevis uznirstošā logā.

## Pulkstenis un periods

- Lielais **UTC pulkstenis** rāda datora laiku. Nobīde no NTP servera («NTP +0.03 s», pēc noklusējuma `pool.ntp.org`, maina ar labo pogu) ir joslā apakšā pa labi un virs ±0,5 s kļūst sarkana.
- **Automātiska pulksteņa korekcija** (kopš versijas 1.11.0): NBMODES mēra pulksteni ar NTP serveri (vai, ja neviens serveris nav atbildējis ilgāk par 30 minūtēm, ar FT8/FT4 dekodēšanu vidējo DT) un **labo to pats** līdz ±3 s, vienu soli katrā periodā, nekad raidīšanas vai skaņošanas laikā. Tas nobīda tikai savus periodus (uztveršana, raidīšana, dekodēšanu UTC laiks); Windows pulkstenis netiek aizskarts. Korekcija netiek saglabāta. Mazs logs galvenā loga augšējā labajā stūrī brīdina, neko nebloķējot, piemēram, «⚠ Clock ahead 0.72 s (NTP)», ar pogām **Correct … s** (labot … s) un **Remove correction** (noņemt korekciju) un lodziņu **Labot automātiski**. Ja pulkstenis atšķiras vairāk nekā par 3 s, tas aicina salabot Windows laiku (*Iestatījumi › Datums un laiks › Sinhronizēt tūlīt*).
- **Labais klikšķis uz NTP nobīdes** apakšējā joslā: **Labot automātiski** (pēc noklusējuma ieslēgts; izslēgts NBMODES tikai brīdina), **Remove correction (… s)** (noņemt korekciju) un **NTP serveris...**, lai izvēlētos citu serveri.
- **Perioda josla** ir zaļa tavā periodā, pelēka uztveršanas laikā un sarkana raidīšanas laikā.
- Lodziņš **TX 15/45** (vai 00/30) pasaka, kurā minūtes pusē tu raidi.

## Frekvence: klikšķi un ritenītis

Frekvencē (QRG) vari:

- ar **kreiso klikšķi uz cipara** to samazināt un ar **labo klikšķi** palielināt, kā JTDX;
- lietot peles **ritenīti** bez klikšķa: virs cipara tas maina šo ciparu, citur pārvieto par ±1 kHz. Frekvence nonāk iekārtā 150 ms pēc pēdējā soļa. Raidīšanas laikā ritenītis neko nedara.

# Iestatījumi

Atver tos ar **Fails › Iestatījumi...** vai **F2**. Ja atver tos uztveršanas laikā, atvēršana gaida perioda beigas: dekodēšanas nezūd. Mazos ekrānos logs paliek ekrānā, un katru lapu var ritināt.

> **Ritenītis uz laukiem.** Skaitļa lauks vai nolaižamais saraksts maina vērtību ar ritenīti **tikai pēc klikšķa uz lauka**. Bez klikšķa ritenītis ritina lapu: nekas nemainās nejauši.

## Iekārta (CAT)

- Izvēlies iekārtu, portu un ātrumu kā WSJT-X. SDR iekārtām ir **TCI** (ExpertSDR, SunSDR un saderīgas), ar RX un TX audio caur TCI bez restartēšanas.
- **CAT meklēšana**: ja nezini, kādus iestatījumus izmantot, automātiskā meklēšana izmēģina portu, ātrumu, rokasspiedienu un RTS. Tā nekad neraida. Tā sākas arī no iekārtas kļūdas loga.
- **Split**: «Iekārta» vai «Imitēt». Ja ExpertSDR pats atkal ieslēdz split, NBMODES to atkal izslēdz.
- **Transvertera nobīdes**: izvēlnē **Iestatījumi › Frekvences**, katrai joslai, ar atsevišķām RX un TX nobīdēm (kolonna *Offset TX*; tukšs = kā RX).
- Ja **iekārta atteic joslu** (piemēram, 144 MHz tikai HF iekārtai), uzreiz parādās brīdinājums, un frekvence paliek rediģējama.
- **Atsevišķas CI-V kļūdas** (IC-7300 un līdzīgas): Hamlib mēģina trīs reizes, pirms aizver vadību. Ieteikums: *CI-V Transceive* izslēgts un neviena cita programma tajā pašā CI-V portā.
- **Radio power** (iekārtas barošana): **☰ › Rīki › Radio power** ieslēdz un izslēdz iekārtu, kā JTDX (divi lodziņi izvēlnē *Iestatījumi › Iekārta*).
- Ar **«Imitēt»** split no citas lietošanas palicis VFO B vairs netiek ņemts par raidīšanas frekvenci.
- **Iekārta neatbild** (kopš versijas 1.11.0): sarkanajā lodziņā «Raidītāja vadības kļūda» ir saites **Iestatījumi**, **Atrast CAT iestatījumus…** un **Detaļas** (pēdējie Hamlib ziņojumi). Ja iekārta nav atbildējusi 45 sekundes (savienojums ir iestrēdzis porta draiverī), brīdinājums aicina uz dažām sekundēm atvienot iekārtas USB kabeli (vai izslēgt un ieslēgt iekārtu); NBMODES pats savienojas no jauna ik pēc 5 s, pēc pirmās minūtes ik pēc 30 s, un raidīšana paliek izslēgta, līdz tu to atkal ieslēdz.
- **TCI** (kopš versijas 1.11.0): ja SDR programma pārstāj atbildēt, kamēr savienojums vēl ir atvērts, NBMODES pēc 10 sekundēm vēlreiz pieprasa RX audio un pēc 20 sekundēm bez dzīvības pazīmēm aizver savienojumu un ik pēc 5 sekundēm pats savienojas no jauna, nekad raidīšanas laikā. Lodziņš «TCI connection lost» (TCI savienojums zaudēts) to pasaka; kamēr savienojums nav atjaunots, nekas netiek raidīts.
- **Aizvēršana un iestrēgusi kopija**: aizverot NBMODES gaida iekārtu ne ilgāk par 10 sekundēm. Ja nākamajā palaišanā iepriekšējā kopija joprojām ir iestrēgusi, poga **Close the stuck copy and start normally** (aizvērt iestrēgušo kopiju un palaist normāli) to aizver.

### Vairākas programmas vienā iekārtā

NBMODES piedāvā citām programmām **rigctld serveri** (127.0.0.1:4532) un **TCI serveri** (ws://127.0.0.1:41001): **Rīki › Serveri citām programmām**. Tas ir labāk nekā porta sadalītājs: ja NBMODES savā CAT portā redz citai programmai domātas atbildes, tas to pasaka kartītē Statuss («CAT: missing replies»).

**Divi NBMODES vienā iekārtā: tikai klausīšanās** (kopš versijas 1.11.0). Ja atver otru NBMODES ar to pašu iekārtu (tas pats COM ports vai tā pati TCI adrese, ports un uztvērējs), parādās lodziņš «Radio already in use» (iekārta jau tiek izmantota), un otrā kopija startē **bez CAT, tikai klausīšanās režīmā**: tā uztver audio (ar TCI audio pat ne to), nevada iekārtu un neraida; Iespējot Tx, Skaņot un CQ ir pelēki. Tavi iestatījumi netiek mainīti: lai vadītu iekārtu no turienes, aizver otru NBMODES un palaid šo no jauna. Tas neattiecas uz rigctld, Omni-Rig, DX Lab, HRD un FLRig, kas jau koplieto iekārtu; vienas TCI iekārtas RX1 un RX2 viens otru nebloķē.

## Audio

Kā WSJT-X. Turklāt kartītē Statuss ir ieejas līmeņa indikators, un tā ziņo par audio trūkumu. Skaļumi **Vol RX** un **Vol TX** ir lielo pogu rindā; dB vērtību var ierakstīt ar roku. **Vol RX**, **Vol TX**, AGC un jauda mainās ar peles ritenīti tikai pēc klikšķa uz slīdņa.

## Vispārīgi: automātiskā secība

- **TX sargs**: raidīšanas minūtes bez iejaukšanās, pēc kurām TX apstājas. Tā pati vērtība ir arī galvenajā logā.
- **Atkārtojumi bez atbildes** un **tad CQ**: pēc cik viena un tā paša ziņojuma raidījumiem bez atbildes automātiskā secība padodas (pēc noklusējuma 4, 0 = nekad). Ar izslēgtu *tad CQ* (pēc noklusējuma) raidīšana apstājas (Iespējot Tx izslēgts, DX izsaukums paliek); ar ieslēgtu *tad CQ* DX tiek notīrīts un programma atgriežas pie CQ. Darbojas ar ieslēgtu *Auto Seq*, ne ar Multi Answer, Fox/Hound un sacensībās.
- **Allow TX on the same frequency as the DX** (atļaut raidīt tajā pašā frekvencē, kur DX; lodziņš **Uzvedība**, pēc noklusējuma ieslēgts): FT8/FT4 režīmā, ja tu sauc DX viņa frekvencē un viņš atbild kādam citam, TX turpinās. Izslēgts: TX apstājas, kā WSJT-X un JTDX. Fox/Hound, sacensības, Medības W&P+ un Multi Answer apstāšanos saglabā.
- **MS: atteikties pēc**: meteoru izkliedes nejaušajos QSO (MSK144, FSK441, JTMS, ISCAT, JT6M), ar ieslēgtu Auto, pēc cik minūtēm bez sauktās stacijas pinga programma atgriežas pie CQ (pēc noklusējuma 10, 0 = nekad).
- **Žurnāla filtrēšana** (zem stacijas datiem): «Izmantot pašreizējo izsaukuma signālu» un «Filtrēt žurnālu no datuma/laika». Tās nodrošina, ka par «jau nostrādātiem» uzskata tikai pareizos QSO.

## Žurnāls un LoTW

LoTW lietotāji: izsaukuma signālu uzskata par LoTW lietotāju, ja tas augšupielādēja mazāk nekā pirms N dienām **vai** pēc izvēlēta datuma. LoTW zīmi rindas beigās ieslēdz izvēlnē **Skats › Izskats**.

# Dekodēšana

## FT8 un FT4 trīs soļos

NBMODES dekodē katru FT8 periodu trīs brīžos:

1. **agrās dekodēšanas** ap 11,8 un 13,5 s, lai stipros signālus redzētu uzreiz;
2. **galīgā dekodēšana** ap 14,7 s, kas vada automātisko secību;
3. **vēlā fāze** (*Dekodēšana › FT8/FT4 vēlā fāze*): nākamā perioda laikā atsevišķā procesā to pašu audio vēlreiz nolasa beta8 dekoders un MSHV. Tā atrastajām rindām piezīmju kolonnā ir **(L)**, un tās iziet caur filtru pret viltus dekodēšanām (formāts, ALLCALL7/CALL3, pēdējās stundas laikā dzirdētie izsaukuma signāli).

Vēlā fāze ir **automātiska**: tā pati izslēdzas, ja galīgā dekodēšana nāk vēlu vai dators ir uz robežas, un atkal ieslēdzas, kad viss atkal ir laikā. Žurnāla rindas `FASE TARDIVA` stāsta, ko tā darīja. Testos tā deva FT8 režīmā apmēram par 4% vairāk rindu.

Uz vēlajām rindām var klikšķināt tāpat kā uz citām. Ja vēlā rinda ir atbilde tev un pienāk **3 sekunžu laikā** no perioda sākuma (FT4 režīmā 1,8 s), Multi Answer atbild uzreiz šajā periodā.

## Lēni datori: kandidātu saraksta retināšana

Ja dekodēšana netiek līdzi, NBMODES to atvieglo pakāpeniski (**Dekodēšana › Datora jauda**):

1. vispirms samazina FT8 kandidātus līdz 60%, 40% un 25%, nezaudējot rindas;
2. tad samazina jutību un ciklus, tikai ja joprojām vajag.

Ar **Kandidātu saraksta retināšana (FT8): Automātisks** tas visu dara pats; to var arī fiksēt vai izslēgt. Žurnāla rindas `NBM decode load level` pasaka, kurā solī tu esi.

## Dreifs (no 144 MHz)

VHF un augstākās joslās, kad DX (vai signāls tuvu tavai RX frekvencei) nav dekodēts, NBMODES meklē **lineāru dreifu** līdz ±5 Hz/s (regulējams no ±2 līdz ±6 cilnē Dekodēšana), to izlabo un mēģina vēlreiz. Tā atgūtās rindas beidzas ar **d**. IZ6NNH MadModem metode.

## A priori (AP) dekodēšanas un a priori filtrs

A priori dekodēšanas (atzīmētas a1…a9, q1…q3) ir visvājākās, bet arī visvairāk pakļautas kļūdām. **A priori filtrs** (**Skats › A priori salīdzinājums**):

- aiztur AP dekodēšanas, kas vājākas par slieksni (pēc noklusējuma −22 dB), un ieraksta tās tikai ALL.TXT;
- rāda tās ar zīmi **[PSK]**, kad sūtītājs pēdējās 5 minūtēs ir aktīvs PSK Reporter, vai **[BIS]**, kad tas pats ziņojums atgriežas vēlākā periodā;
- **vienmēr uzreiz rāda** ziņojumus tev no stacijas, ar kuru esi QSO.

No 50 MHz uz augšu filtrs pēc noklusējuma ir izslēgts (lodziņš «Arī no 50 MHz»). Salīdzinājuma logs rāda statistiku un ļauj aizturētās rindas rādīt ar roku (zīme **[MAN]**, nekad netiek nodota automātiskajai secībai) vai uzticēties sūtītājam uz sesijas laiku.

### Kā tas darbojas, soli pa solim

FT8 vai FT4 ziņojumā ir 77 biti: 29 pirmajam izsaukuma signālam, 29 otrajam un 19 pārējam (raports, lokators, RR73 un ziņojuma veids). Raidītājs pievieno 14 kontroles bitus un 83 labošanas bitus: kopā 174. Dekoders strādā šādi:

1. Vispirms tas mēģina bez palīdzības. Ja izdodas, rinda parādās bez zīmes.
2. Ja neizdodas, tas pieņem daļu ziņojuma, piemēram, abus izsaukuma signālus, it kā tā būtu saņemta nevainojami, un meklē tikai pārējo.
3. Tas pārbauda rezultātu: tam jāsaskan ar signālu un 14 kontroles bitiem. Ja nesaskan, nekas neparādās. Pārbaude tomēr var kļūdīties: nejauši iziet viens mēģinājums no 16 384, un mēģinājumu ir daudz. No turienes rodas nepatiesās rindas.
4. Ja pārbaude izdodas, rinda parādās ar izmantotās palīdzības zīmi.

| AP | Pieņemtie biti | Nolasāmie biti |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | neviens: tikai pārbauda, vai šis ziņojums ir |

Pēc WSJT-X autoru teiktā, AP dod līdz 4 dB, ar nedaudz vairāk nepatiesu dekodējumu. **a7** un **a8** darbojas citādi: tie salīdzina signālu ar pilnu ziņojumu sarakstu un patur līdzīgāko.

### Kādu palīdzību tas izmēģina katrā QSO brīdī

Tas atkarīgs no izvēlētā ziņojuma (Tx1…Tx6), jo pēc tā dekoders zina, kāda atbilde gaidāma:

| Izvēlētais ziņojums | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 un a6 vajag DX izsaukuma signālu tā laukā. a7, a8 un a9 ir savi noteikumi, tie ir zīmju tabulā.

### Kad AP nevar palīdzēt

- **DX lauks ir tukšs vai nepareizs.** Tukšs: a3…a6 netiek mēģināti. Nepareizs: dekoders meklē ne to staciju, un nepatiesa rinda nestu tieši šo signālu. Pēc QSO beigām notīri lauku.
- **Tālu no tavas frekvences.** a3…a6 meklē tikai pie tavas RX frekvences (FT8 arī TX): ja DX ir pārvietojies, pārvietojies arī tu.
- **Ieslēgt AP izslēgts** vai salikti izsaukuma signāli: ar WSJT-X dekoderu daļa palīdzības netiek mēģināta.

### Kā vērtēt AP rindu

Skaties uz **nolasīto** daļu, nevis pieņemto: rindā «IC8TEM K1ABC R-15 a3» dekoders nolasīja tikai «R-15». Uzticies, ja stacija tur jau bija ar līdzīgu frekvenci un DT un ja ziņojums ir tas, ko gaidi šajā QSO brīdī. Šaubies par nekad nedzirdētu signālu, lokatoru, kas neatbilst valstij, vai dīvainu DT. Ja šaubies, pagaidi vēl vienu periodu: īsts ziņojums parasti atkārtojas, nepatiess gandrīz nekad.

### Ko nozīmē katra zīme

Zīme pasaka, **ko dekoders pieņēma kā zināmu**: šo ziņojuma daļu tas nenolasīja no signāla, bet pieņēma. Pārējo («???») tas tiešām nolasīja. Jo vairāk daļu pieņemts kā zināmas, jo vairāk vāju signālu iznāk, bet jo vieglāk rinda var būt kļūdaina.

FT8 režīmā strādā divi dekoderi: **daudzpavedienu** (pēc noklusējuma, nāk no JTDX) un **WSJT-X** dekoders (ar izslēgtu daudzpavedienu). Tie meklē tās pašas lietas, ar dažām atšķirībām, kas ierakstītas tabulā. Piemēros tu esi IC8TEM, un DX izsaukuma lodziņā ir K1ABC (lokators FN42).

| Zīme | Ko pieņem kā zināmu | Kad parādās | Cik uzticēties, piemērs |
|---|---|---|---|
| **a1** | «CQ ??? ???»: tikai to, ka tas ir CQ (sacensībās «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | kad sauc CQ vai neesi QSO, un pēc tava 73; ar daudzpavedienu arī tad, kad sauc DX vai sūti DX raportu | diezgan: izsaukuma signāls un lokators ir nolasīti no signāla; nekad nedzirdētu izsaukuma signālu pārbaudi. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: tavs izsaukuma signāls sākumā | ar daudzpavedienu tikai 2 minūtes pēc tava raidījuma; ar WSJT-X, kad sauc CQ, sauc DX, sūti raportu vai 73 | diezgan: kāds sauc tevi, bet šīs stacijas izsaukuma signāls ir nolasīts no vāja signāla: pārbaudi to. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: tavs un DX izsaukuma signāls | QSO laikā, ar parastu izsaukuma signālu (bez dīvainiem `/`) DX izsaukuma lodziņā, tikai tuvu tavai RX vai TX frekvencei: līdz 5 Hz HF joslās, 15 Hz 6 un 4 m joslā, 50 Hz no 144 MHz uz augšu (ar WSJT-X vienmēr 50 Hz) | laba: jānolasa tikai raports, R vai lokators. `IC8TEM K1ABC R-15 a3` |
| **a4** | viss ziņojums «IC8TEM K1ABC RRR» | pēc R un raporta nosūtīšanas (Tx3) vai RRR/RR73 nosūtīšanas (Tx4), tādā pašā attālumā no RX vai TX kā a3 | dekoders tikai pārbauda, vai šis ziņojums tur ir: parasti pareizi, bet ļoti vājā signālā tas var būt viltus. `IC8TEM K1ABC RRR a4` |
| **a5** | viss ziņojums «IC8TEM K1ABC 73» | kā a4 | kā a4. `IC8TEM K1ABC 73 a5` |
| **a6** | viss ziņojums «IC8TEM K1ABC RR73» | kā a4 | kā a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | abi izsaukuma signāli no rindas, kas dekodēta 30 s agrāk (tas pats periods, pāra vai nepāra), tajā pašā frekvencē un ar to pašu DT. Dekoders izmēģina visus iespējamos turpinājumus (raports, R un raports, RRR, RR73, 73, lokators) un patur skaidrāko; ja iepriekšējā rinda bija CQ, tas izmēģina tikai to pašu CQ. Darbojas visām stacijām, ne tikai tavam QSO | tikai FT8. Parasti no vēlās fāzes (MSHV dekoders), kā «a7 (L)», arī ar izslēgtu AP; galvenajā dekoderā tikai ar izslēgtu daudzpavedienu, ar ieslēgtu AP un ne Fox/Hound režīmā | vidēji: ja stacija beigusi raidīt vai mainījusi frekvenci, tas var būt iepriekšējās rindas «spoks». A priori filtram viena a7 neapstiprina citu a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | pilnu ziņojumu saraksts starp tevi un DX: «IC8TEM K1ABC» viens pats vai ar raportu (no −30 līdz +30), R un raports, RRR, RR73, 73 vai lokators, un «CQ K1ABC FN42» | tikai FT8, tikai tavā RX frekvencē (±5 Hz), ar DX izsaukuma signālu **un** lokatoru lodziņos, ar ieslēgtu AP, ne Fox/Hound režīmā, un tikai ja šajā periodā 3 Hz robežās no tavas RX frekvences nav iznākusi neviena rinda | dekoders izvēlas saraksta ziņojumu, kas visvairāk līdzinās signālam. Palīdz pabeigt grūtu QSO; ar «?» tā nav īsti droša. `IC8TEM K1ABC R-18 a8` |
| **a9** | pārējā daudzpavedienu dekodera palīdzība: sekotās DX stacijas CQ ar tās lokatoru («CQ K1ABC FN42»), tās RR73 un 73 jebkuram («??? K1ABC RR73»), arī ar saliktu izsaukuma signālu; tava QSO gaidītie ziņojumi tuvu tavai RX frekvencei; palīdzība Hound režīmā. Arī platjoslas klausīšanās (MSHV) rindas ar AP tipu 9 vai vairāk | FT8, daudzpavedienu dekoders | vismazāk droša: vienmēr pārbaudi pirms atbildes. `W1XYZ K1ABC RR73 a9` |
| **aN d** | kā aN (piemēram «a3 d»): ar dreifa labošanu atgūta rinda, atrasta ar šo a priori palīdzību | FT8, dreifa atgūšana (no 144 MHz), ar ieslēgtu AP | kā apzīmējums aN; a priori filtrs to aiztur kā citas AP rindas. `IC8TEM K1ABC -15 a3 d` |

Q65 režīmā zīme sākas ar **q**:

| Zīme | Ko pieņem kā zināmu | Cik uzticēties, piemērs |
|---|---|---|
| **q0** | neko: parasta dekodēšana, nav a priori | kā rinda bez zīmes. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | kā a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | kā a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???» vai pilnu ziņojumu saraksts starp tevi un DX, kā a8 | kā a3 vai a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», pēc R un raporta nosūtīšanas | kā a4 (reti) |
| **q5** | q3 saraksts, meklējot arī signāla dreifu | kā a8 (reti) |

Cipars pēc Q65 zīmes skaita periodus, kas saskaitīti ar vidējošanu («q32» = q3 no 2 periodiem). «#» beigās nozīmē, ka stacija (Q65 pile-up režīmā) paziņo, ka uztvērusi sava korespondenta pēdējo raidījumu. A priori filtrs q1…q5 apstrādā kā a1…a9; q0 ne.

Citas zīmes tajā pašā kolonnā:

- **?** pēc ziņojuma, pelēks teksts: zemas kvalitātes AP dekodēšana (vai atrasta ar jutīgo dzinēju). a8 to saņem, kad līdzība ar izvēlēto ziņojumu ir vāja. a7 tās nekad nav.
- **(L)**: rinda nāk no vēlās fāzes; tā var sekot zīmei («a7 (L)»). Viena pati tā nav a priori palīdzība.
- **d**: rinda, kas atgūta ar dreifa labošanu (skat. «Dreifs (no 144 MHz)»). Ja tā atrasta ar a priori palīdzību, apzīmējums ir pirms «d» («a3 d», skat. tabulu), un a priori filtrs to aiztur kā citas AP rindas.

Citos režīmos: **FT4** ir tikai a1, a2, a3 un a6 (a3 un a6 tikai 50 Hz robežās no tavas RX frekvences, Fox/Hound režīmā bez AP); **FST4** ir a1, a2, a3 un a6; **JT65** ar AP ir «aN», ar vienu ciparu vairāk, ja izmanto vidējošanu. Hound režīmā un sacensībās a1…a6 saturs nedaudz mainās (piemēram, a1 = «CQ TEST ???»), un daudzpavedienu dekoders Hound režīmā lielāko daļu savu AP dekodēšanu atzīmē ar a9.

## Troksnis un traucējumi

- **NB2** (FT8, «ar un bez»): viena pāreja ar trokšņu slāpētāju un viena bez.
- **AGC −60 dB**: ja iekārta neļauj mainīt AGC caur CAT, ir programmatūras RX vājināšana, regulējama katrai joslai.

# Krāsas, paziņojumi un filtri

## Rindu krāsas

Krāsas ir kā JTDX: **krāsa vienmēr attiecas uz visu rindu**.

- **Teksts** pasaka ziņojuma veidu: CQ melns, ziņojumi tev sarkani un treknrakstā, tava DX rindas ar citiem pelēkas.
- **Fons** pasaka, kas ir jauns: DXCC, kvadrāts, prefikss, izsaukuma signāls, arī «joslā» vai «joslu grupā».
- **Jau nostrādāti**: pārsvītroti.
- Krāsas lieto visām rindām, arī raportiem, RRR un RR73.

Prioritāšu secību un krāsas maina izvēlnē **Iestatījumi › Krāsas**, visām joslām vai pa grupām (HF, VHF, UHF, Up).

### Tumšā tēma: pelēkas un treknas rindas

Tumšajās tēmās parastais teksts ir gandrīz balts, tāpēc pelēkais un treknraksts pamanās vairāk nekā gaišajā tēmā. Tās nav kļūdas: tās parāda, kas ir rinda.

- **Pelēks** (krāsa «citi standarta ziņojumi», tumšajā tēmā pēc noklusējuma #9eb3a9, maina Iestatījumi › Paziņojumi):
  - **tavs DX** (izsaukuma signāls DX laukā) veic QSO ar citu staciju: viņa rindas kļūst pelēkas, redzi, ka viņš ir aizņemts un uz tām nav jāklikšķina;
  - ar ieslēgtu **«krāsot katru rindu»** visas citu savstarpējo QSO rindas (atskaites, R-xx, RR73), kas nav CQ vai 73;
  - **nedrošas dekodēšanas** (a priori ar «?»), krāsā «nedrošs».
- **Treknraksts**:
  - ziņojumi **tev** (tavs izsaukuma signāls pirmais), krāsā «mans izsaukuma signāls» (tumšajā tēmā gaiši zaļš, gaišajā tumši sarkans), kā JTDX;
  - rindas ar **jaunumu** (jauns DXCC, lokators, prefikss vai izsaukuma signāls): visa rinda saņem jaunuma krāsas fonu.

CQ un 73 rindām ir teksta krāsa «CQ» (tumšajā tēmā gandrīz balta, gaišajā melna) un jaunuma fons, ja tāds ir.


## Nostrādāts pēc joslu grupas

Kartītē Filtri **«Nostrādāts = visa joslu grupa»**: izsaukuma signāls, kas nostrādāts vienā grupas joslā (HF 1,8–28 MHz vai no 50 MHz uz augšu), skaitās nostrādāts visās. No 50 MHz uz augšu jauns DXCC vai kvadrāts joslā joprojām paliek nostrādājams.

## Paziņojumi

**Iestatījumi › Paziņojumi** satur četrus JTDX vienumus: citi standarta ziņojumi, RR73/73, apgriezts teksts un fons un **zīmes** (sarkana/zila, slēpt AP rakstzīmi). **Skaņas brīdinājumi** ir apzināti izslēgti.

## Filtri

- **Rīki › Filtri: DXCC, kvadrāti, kontinenti…**: kontinenti kā pogas, rādāmie vai slēptie DXCC un kvadrāti, «tikai jaunie» un poga **slēpt manu kontinentu** (ņemts no tava izsaukuma signāla, kā JTDX). Izfiltrētās rindas paliek ALL.TXT; **tev domātās rindas vienmēr iziet cauri**.
- **Ziņojumu filtri** (kā JTDX): slēpj brīvo tekstu, sacensību un telemetrijas ziņojumus.
- **Tikai LoTW stacijas** un **Slēpt stacijas, kas neizmanto LoTW**.
- **UDP filtri** (pēc noklusējuma izslēgti): uz JTAlert, GridTracker un līdzīgiem iet tikai CQ un ziņojumi tev, nekad nedrošas dekodēšanas. No versijas 1.19.0 tiek sūtītas arī citu filtru paslēptās rindas.
- **Bypass** (Joslas aktivitātes galvenē): uz brīdi parāda visu; nekad nav ieslēgts kopā ar Filtri un CQ/73.
- **Highlight callsigns, grids and countries** (izcelt izsaukuma signālus, lokatorus un valstis) kā JTDX: meklētās rindas slīprakstā ar lielajiem burtiem tavā krāsā, neko neslēpjot.
- Tas, kas tevi sauc, katrā skatā vienmēr ir **sarkans** (sarkans fons, melns teksts).
- **☰ › Dekodēšana › Lines to show › Hide partially transmitted messages** (rādāmās rindas › slēpt daļēji noraidītus ziņojumus; kopš versijas 1.11.0, kā JTDX): ja maini ziņojumu 2 sekunžu laikā no raidījuma sākuma, pusē noraidītā ziņojuma rindu aizstāj jaunā.

# QSO veikšana

## Dubultklikšķis un pirmais ziņojums

**Dubultklikšķis** uz dekodēšanas sagatavo QSO. Vari izvēlēties sākt ar **Tx1** (izsaukuma signāli un lokators) vai uzreiz ar **raportu** (Tx2). Ar **labo klikšķi** uz rindas izvēlies «Izsaukt ar lokatoru (Tx1)» vai «Izsaukt ar raportu (Tx2)» tikai šim QSO.

Ar saliktiem vai nestandarta izsaukuma signāliem Tx1 ir obligāts. Fox/Hound režīmā izlemj dubultklikšķis; ar ieslēgtu Multi Answer dubultklikšķis ieliek staciju rindā.

## Automātiskā secība

- Darbojas kā WSJT-X, plus JTDX noteikums: ja sauktā stacija neatbild, bet atbild stacija, ko sauci pēdējo 2 minūšu laikā, automātiskā secība **seko tai** (rindas `W2` žurnālā). Neattiecas uz Multi Answer ar laika logiem.
- TX nesākas, ja ir par vēlu: FT8 režīmā 4,5 s laikā no perioda sākuma, FT4 režīmā 1,8 s laikā. Pēc tam saīsināto ziņojumu vairs nevarētu dekodēt.
- QSO tiek ierakstīts kā WSJT-X. Ar Multi Answer to pašu izsaukuma signālu 10 minūšu laikā neieraksta divreiz.
- **Tx CQ**: CQ frekvenci blakus tam var ierakstīt tikai ar ieslēgtu **Tx CQ**. Ar saliktu izsaukuma signālu, kas nav īsajā sarakstā, **Tx CQ** ir pelēks; kopš versijas 1.11.0 tas kļūst pelēks uzreiz, arī aizverot iestatījumus vai mainot apakšprofilu.

## Meklētie un DX ekspedīcijas

**Piederumi › FT8/FT4 › Meklēto (W&P) un DX ekspedīciju saraksti…**: izsaukuma signāli, prefiksi (ar `*`), DXCC vienības un lokatori. Atbilstošās rindas iegūst savu krāsu. Kad ieraksti QSO ar meklētu staciju, tā pati pazūd no saraksta. Fox, Hound, SuperFox un SuperHound izvēlas izvēlnē **☰ › Automation › DXpedition (Fox/Hound)** (arī *Dekodēšana › Režīms*); sarkana poga rāda stāvokli. Izejot no FT8, Fox un Hound izslēdzas kopā ar Iespējot Tx.

# Multi Answer

**Multi Answer** (no LZ2HV MSHV) atbild vairākām stacijām: vienai pēc otras vai kopā **vienlaicīgos laika logos**, kā WSJT-X Fox. Ieslēdz to ar **Piederumi › FT8/FT4 › Multi Answer** vai **☰ › Automation › Multi Answer**; opcijas ir **Multi Answer opcijas…**. No versijas 1.19.0, palaižot NBMODES, tas vienmēr ir izslēgts.

## Rinda

Stacijas, kas tevi sauc, nonāk rindā, kas sakārtota šādi:

1. stacijas ar **«Atbildēt tagad»** (labais klikšķis uz rindas);
2. stacijas **QSO vidū** (tev jau nosūtījušas R+raportu vai RRR);
3. tad pēc tavas izvēles: jaunumi (DXCC, kvadrāts), tālākās, stiprākās vai ierašanās secība.

Jau nostrādātās stacijas tiek izlaistas. Dubultklikšķis uz rindas = rindā; Ctrl+klikšķis = noņemt. Ja noklikšķini uz stacijas, kas tevi nesauca, QSO sākas no Tx1.

## Vienlaicīgi laika logi un saliktie ziņojumi

- Ar vairākiem laika logiem signāli tiek summēti ar 60 Hz atstarpi, kā Fox. Divām stacijām atbild kopā ar salikto ziņojumu **SMSG** («C1 RR73; C2 <MANS> raports»), tikai ar standarta izsaukuma signāliem.
- Saliktos vai nestandarta izsaukuma signālus sūta starp **< >**, kā WSJT-X.
- Ja QSO ir mazāk nekā laika logu, **brīvais logs sauc CQ** (kā MSHV).
- Laika logu un rindas zīmes ir redzamas spektrā.

## Ierobežojumi un atbloķēšana

Bez atbloķēšanas vairāki laika logi ir atļauti tikai HF, tālāk par 4 kHz no standarta frekvencēm. VHF (≥ 50 MHz), tuvu standarta frekvencēm un ar FT8 Activity ir **1 laika logs**. Lodziņš **Atbloķēt** (kā MSHV-IC8TEM) noņem šos ierobežojumus: lieto to apdomīgi.

## Vēlā fāze un Multi Answer

- Uz izsaukumu, ko vēlā fāze atrod 3 s laikā, ar tukšu rindu atbild uzreiz tajā pašā periodā.
- Pagājušo periodu lēnās dekodēšanas **vienmēr nonāk rindā** nākamajam periodam.
- Multi Answer apstājas tikai ar Apturēt Tx, sargu vai kļūdu. Katra izvēle ir žurnālā (rindas `MULTI ANSWER`).

# Medības W&P+

**Medības W&P+** (no WSJT-Z atzariem) meklē interesantas stacijas un pats tās sauc. Ieslēdz ar pogu **Medības W&P+** QSO kartītē (arī izvēlnē **☰ › Automation**); poga ⚙ atver opcijas.

- **Prioritāšu rinda**: Ctrl+dubultklikšķis uz rindas (▶ n rindas beigās).
- **Nākamās izvēle**: jauns DXCC, kvadrāts vai josla, ar SNR, LoTW, kontinentu («ārpus mana kontinenta») vai «tālākā»; vispirms tie, kas tevi dzird PSK Reporter (📶).
- **Pounce**: līdz 8 izsaukumiem stacijai, tad iet tālāk; nekad divreiz tā pati stacija joslā.
- **Auto CQ**, **Auto Answer** (kas atbild uz tavu CQ, nāk tūlīt pēc rindas), mainīšanās, QSO ierobežojums, klausīšanās bez TX, ātrs RR73, apstāšanās neaktivitātes gadījumā.

Medības un Multi Answer **nedarbojas kopā**: viena ieslēgšana izslēdz otru. Arī FT8 Activity izslēdz Medības. Katra izvēle ir žurnālā (rindas `CACCIA`).

# Trešdienas FT8 Activity

Vakaram **ft8activity.it**: **Piederumi › FT8/FT4 › Wednesday FT8 Activity**.

- Ieslēdzot izvēlies **vakara sākuma laiku**: agrākie QSO neskaitās jau nostrādāti. Žurnāls netiek mainīts.
- Tikai viens laika logs, bez SMSG. Rezultātu tabula skaita QSO, reizinātājus (4 rakstzīmju kvadrāti) un punktus.
- Ieslēdzot NBMODES pārbauda **CALL3.TXT** un sāk visus atjauninājumus (LoTW, CALL3, trūkstošie lokatori no G7VRD) ar kopsavilkumu.
- **Diena un laiks** (*FT8 Activity opcijas…*): vienmēr ieteicams **trešdiena 17:00–21:00 UTC**, kas ir arī noklusējums; var izvēlēties arī citas dienas un laikus, vienmēr UTC. Ja startējot tas ir ieslēgts, bet šodien nav izvēlētā diena, tajā dienā tas paliek izslēgts un nākamreiz atgriežas pats.
- **Nosūtāmais ADIF izraksts**: beigu laikā parādās vakara kopsavilkums ar jautājumu «Vai vēlies žurnāla ADIF izrakstu nosūtīšanai?»; tas pats jautājums ir izvēles rūtiņa programmas aizvēršanas logā. Atbildot jā, izvēlies, kur to saglabāt (`FT8Activity_<date>_<call>.adi`), un fails atveras. Ar «Apturēt FT8 Activity pašu beigu laikā» apstājas arī rezultātu tabula.
- **QSO lokators**: ar ieslēgtu aktivitāti žurnālā ierakstītais lokators nāk no avotu salīdzinājuma šādā secībā: dekodēšanas, ON4KST čats (ja esi pieslēdzies), PSK Reporter, DM4X cluster. Zemāks avots var tikai precizēt 6 rakstzīmju lokatoru tā paša kvadrāta robežās. Salīdzinājums ir detalizētajā žurnālā (rindas «FT8 Activity, locatore»).

# Meteoru izkliede

## MSK144

- **T/R periods pēc joslas**: 30 s 2 m joslā, 15 s 6 un 4 m joslā (regulējams). Īsie ziņojumi **Sh** pēc noklusējuma ir izslēgti. **F Tol** pēc noklusējuma ir maksimālais (500 Hz).
- **Visi pingi**: katrs pings ar savu SNR, kā MSHV.
- **MSK144 dekoderi** (*Dekodēšana › MSK144 dekoderi*): **Automātiski** (pēc noklusējuma) vienmēr izmanto gan WSJT-X, gan MSHV, arī lēnos datoros; var izvēlēties arī WSJT-X + MSHV, tikai WSJT-X vai tikai MSHV. Ar abiem rindas atzīmē ar **(W)**, **(M)** vai **(WM)**, ja tās atrod abi. MSHV dB vērtības pārrēķina WSJT-X skalā.
- **WAV faili**: ar «Saglabāt dekodētos» viens īss WAV katram dekodētajam pingam (0,5 s pirms un 1,5 s pēc), nevis viss periods.
- **ZAP un NB2**: noņem pastāvīgus nesējus un īsus impulsus, neaizskarot pingus.
- MS režīmos **AGC jābūt izslēgtam**: NBMODES jautā ar uznirstošu logu un izslēdz to caur CAT, kad var.

## MS displejs

Meteoru izkliedes režīmos atveras **MS displejs** (WSJT-X Fast Graph vietā):

- pinga tālummaiņa un viss periods ar ūdenskritumu un jaudas līkni;
- sarkanas līnijas uz dekodēšanām un **visu perioda pingu saraksts**, arī nedekodēto (pelēka rinda ar «—»): **dubultklikšķis** uz nedekodēta pinga = dekodēt to, labais klikšķis = šaurs vai dubults logs;
- zem saraksta **sesijas statistika**: periodi ar pingiem, atrastie un dekodētie pingi (%), rindas, vidējais un garākais ilgums, labākais signāls;
- **kreisais klikšķis** uz pinga = šaura dekodēšana, **labais klikšķis** = platāka dekodēšana, vienmēr ar maksimālo dziļumu;
- lodziņš **Auto (neironu tīkls)**: mazs tīkls atpazīst meteorus, lidmašīnas, dzirksteles un nesējus un pats izvēlas zonas atkārtotai dekodēšanai, izmantojot daļu CPU.

Kopš versijas 1.11.0 MS displeja logs ir par trešdaļu mazāks, ar to pašu teksta izmēru.

## FSK441, JTMS, ISCAT, JT6M, FSK315 un MSKMS

Šie režīmi izmanto **MSHV dekoderus un ģeneratorus** NBMODES iekšienē, uztverot un raidot. Režīmu izvēlas MS displejā. Rindas nonāk Joslas aktivitātē un ALL.TXT ar režīma nosaukumu. MSHV dekoders jau rāda visus pingus.

## Karstie punkti

MS režīmu rindās parādās **karsto punktu leņķi** A un B (tiešais azimuts ± δ, AMS tabula), kā MSHV.

## Makro kā MSHV

Tx1–Tx7 makro kā MSHV (arī MSK144, FT8, FT4, Q65 un JT65) ir iestatījumu cilnē **Tx makro**; **☰ › Rīki › MS macros (as MSHV)…** (MS makro kā MSHV) to atver. Noklusējuma makro dod tos pašus ziņojumus kā iepriekš.

# EME

- **Q65 Pile-up** (*Dekodēšana › Q65 Pile-up (EME DX ekspedīcija)*): saucēju saraksts Q65 kartītē, klikšķis = izsaukt, # = tevi uztvēris, vairākkārtējs FTOL.
- **EME logs…** (*Piederumi › EME*): VHF+ spotu tabula ar Mēness azimutu un augstumu tev un DX, Dgrd un zīmi ✓, kad Mēness ir redzams abiem. Dubultklikšķis = DX izsaukums.
- **Atvērt EME čatu (emechat.com)**: atveras ārējā pārlūkā (Edge). Ja Edge vai WebView2 ir problēmas, izmanto **Labot Edge / WebView2…**.
- **EME trokšņu temperatūras…**: uztvērēja trokšņu temperatūra katrai joslai, ko izmanto Dgrd aprēķinā.

# VHF: tropo, lidmašīnas, čats un rotators

## Aircraft scatter

**Piederumi › Aircraft scatter**: no 144 MHz uz augšu, ar DX lokatoru, NBMODES nolasa lidmašīnu pozīcijas (adsb.fi, rezervē OpenSky) un brīdina, kad lidmašīna šķērso kopējo tilpumu. Uznirstošais logs rāda lidmašīnu, augstumu (FL un metri), loga sākumu un ilgumu un Doplera nobīdi. Opcijas izslēdz lidmašīnas zem tava horizonta un tās ar pārāk lielu ienākšanas leņķi; logus var nosūtīt DX caur KST. Logs **☰ › Rīki › Aircraft data (exchange with the services)…** (lidmašīnu dati: apmaiņa ar pakalpojumiem) rāda katru datu apmaiņu ar adsb.fi, VHF e Superiori un OpenSky.

## KST čats

**Piederumi › Chat & Cluster › KST čats…**: ON4KST klients trīs rūtīs (ziņojumi, stacijas, rakstīšana), ar katras stacijas attālumu un azimutu, lidmašīnas punktu (violets = tagad, sarkans = 3 minūšu laikā) un zaļu kvadrātu, ja stacija ir apstiprināta PSK Reporter. Parole paliek tikai Windows atslēgu glabātuvē. 160/80 m joslā izmanto Low Band istabu.

## DX cluster

**Piederumi › Chat & Cluster › DX cluster…**: logs ar joslu un režīmu filtriem; klikšķis = QSY un DX izsaukums, dubultklikšķis = izsaukt. Ar labo klikšķi uz dekodēšanas vari nosūtīt spotu uz cluster vai DXSummit (vienmēr ar apstiprinājumu). Logs **Telnet cluster** rāda servera tekstu.

**DM4X cluster** (dm4x.ddns.net:8500, PSK Reporter spoti): tas pieslēdzas pats, kad ir ieslēgta PSK Reporter pasvītrošana, ar tavu izsaukuma signālu un «-7». Kas tevi spoto, tas uzreiz tiek pasvītrots dzeltenā krāsā uz 30 minūtēm; spototāja norādītais 6 rakstzīmju lokators labo CALL3.TXT. Savienojumu gaida līdz 60 s, jauni mēģinājumi no 60 s uz augšu.

## Kas mani dzird un tropo/Es brīdinājums

- **Piederumi › Logi › Kas mani dzird (PSK Reporter)…**: pēdējā pusstundas valsts, stacijas, attālums, SNR un azimuts.
- **Tropo/Es brīdinājums**: ja tavas dekodēšanas rāda attālumus virs 800 km 2 m joslā vai virs 1500 km 6 m joslā, NBMODES tevi brīdina ar virzienu un stacijām. Izmanto tikai tavas dekodēšanas, bez tīkla.

## Rotators

**Rīki › Rotators (rotctld)…**: ar Hamlib rotctld serveri dubultklikšķis uz dekodēšanas pagriež antenu pret DX; brīdinājums pasaka, kad DX ir ārpus staru kūļa. Aircraft scatter ir arī PstRotator caur UDP (ports 12040). **☰ › Rīki › Station (rotator, power, SWR)…** (stacija: rotators, jauda, SWR) apvieno vienā logā rotatoru (Turn, Stop, To DX, Long path) un iekārtas jaudas mērītāju. Meteoru izkliedes režīmos rotators var pagriezties uz karstajiem punktiem A/B.

# Pavadoņi un crossband

**Rīki › Crossband RX/TX (pavadoņi, split)...** ir paredzēts uztveršanai un raidīšanai dažādās joslās:

- **QO-100** (FT8/FT4, neinvertējošs);
- **RS-44** (invertējošs: augšupsaite iet LSB);
- **160 m Āzija** (split 1840/1908 kHz);
- **pielāgots pāris**.

Kā tas darbojas:

1. Vajadzīga **Split darbība «Iekārta» vai «Imitēt»**: RX un TX iet uz iekārtu atsevišķi.
2. Transverteru, augšuppārveidotāju vai LNB oscilatori iet izvēlnē **Iestatījumi › Frekvences**: RX nobīde lejupsaites joslā, TX nobīde augšupsaites joslā.
3. Pāris ir aktīvs tikai tad, kad RX frekvence ir tuvu tā frekvencei. Zem frekvences parādās «⇄ TX … MHz» (oranžs, ja TX tiktu atteikts).
4. **Raidīšana nekad nav automātiska** un tiek atteikta, ja iekārta nav aprēķinātajā TX frekvencē vai augšupsaite ir ārpus transpondera.
5. QSO tiek ierakstīts tā, kā to vēlas LoTW: augšupsaite FREQ/BAND, lejupsaite FREQ_RX/BAND_RX, PROP_MODE SAT un SAT_NAME.

**RX korekcija** kompensē QO-100 LNB dreifu: regulē to, līdz bāka nonāk tur, kur tai jābūt.

# SDR un platjoslas klausīšanās

## SDR avoti

**Fails › SDR uztveršanas avots…** pievieno SDR iekārtas audio vietā (vai blakus):

- **SDRplay** (RSP1 un saime) ar atsevišķi instalētu SDRplay API;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** priekš HDSDR, ieskaitot IC-7610 I/Q izeju ar Icom DLL; DLL jābūt ar tādu pašu arhitektūru kā NBMODES (64 bitu DLL ar x64 versiju, 32 bitu ar x86 versiju);
- **KiwiSDR** (I/Q vai audio) caur tīklu, tikai uztveršanai;
- **SpyServer** (Airspy, HF+, RTL-SDR) caur tīklu, tikai uztveršanai;
- **RTL-SDR caur tīklu (rtl_tcp)**: adrese un opcijas laukā «Fails vai DLL», piemēram, `192.168.1.20:1234 gain=30 ppm=-2`; tukšs = 127.0.0.1:1234;
- **SDRangel** caur REST API.

SDR, kurus NBMODES nevada tieši, vada ar SDRangel.

### Dubultā klausīšanās

No tās pašas I/Q plūsmas NBMODES var klausīties **divas frekvences kopā** (piemēram, MSK144 uz 144,360 un FSK441 uz 144,370), ar diviem dekoderiem un diviem MS displejiem. Raidījums joprojām ir viens, no iekārtas.

## HF platjoslas klausīšanās

**Rīki › HF platjoslas klausīšanās (SDR)…** dekodē daudz kanālu kopā, lai atrastu, kur strādā DX ekspedīcijas:

- ieraksti frekvences, atdalot ar komatiem, arī ar režīmu (`14.074, 14.080 FT4, 14.090 FT8+FT4`), vai izmanto **Aizpildīt**, lai iegūtu kanālu ik pēc 2,8 kHz visā digitālajā segmentā;
- režīmi var būt FT8, FT4, FT2 vai jaukti (FT8+FT4, FT8+FT4+FT2);
- cilne **Dzirdētie DX** izceļ jaunus DXCC; spoti uz cluster vai DXSummit vienmēr prasa apstiprinājumu; PSK Reporter ir neobligāts un izslēgts;
- cilnē **DX alerts** (DX brīdinājumi) ir viena rinda katram izsaucamajam DX, ar joslām un režīmiem, kuros tas dzirdams;
- mazs neironu tīkls skatās katra kanāla spektru un dod priekšroku tiem, kuros ir signāls.

**Cik kanālu?** Vecā datorā (2 kodoli, 4 GB): ne vairāk kā aptuveni **8 FT8 vai FT4 kanāli, vai 4 FT2, vai 4 FT8+FT4**. Jaunā datorā: līdz 20 FT8 vai FT4 kanāliem. Ja dators netiek līdzi, statusa rinda saka «N periodi izlaisti».

# Žurnāls un tīkla pakalpojumi

- **ADIF žurnāls**: kā WSJT-X. «Jau nostrādāti» tiek nolasīts tieši no ADIF žurnāla.
- **QRZ Logbook un Club Log**: *Fails › Žurnāls › Žurnāla augšupielāde (QRZ, Club Log)*. QSO beigās tas tiek augšupielādēts; akreditācijas dati paliek atslēgu glabātuvē; ja augšupielāde neizdodas, tā paliek rindā.
- **Opcijas no JTDX** (pēc noklusējuma izslēgtas): attālums QSO komentārā, dubultklikšķis, kas kopē izsaukuma signālu, tukši DX Call un Grid izejot.
- **FT8 joslu grafiks**: 24 stundu UTC tabula ar joslu katrai stundai; maiņa nekad nenotiek TX vai QSO laikā.
- **CALL3.TXT un LoTW**: *Fails › Saraksti un datubāzes* atjaunina CALL3.TXT un LoTW sarakstu, arī katru dienu, un aizpilda trūkstošos lokatorus no G7VRD. Ar programmu instalētais CALL3.TXT jau satur fiksētos lokatorus no IC8TEM žurnāliem (bloks `// [NBMODES-FISSI]`), vhf.csv un JTDX call3; pirmajā jaunas versijas palaišanā tavs CALL3.TXT tiek vienreiz pārrakstīts (iepriekšējais paliek CALL3.bak). Tavi manuālie ieraksti paliek pāri visam. Kopš versijas 1.11.0 CALL3.TXT tiek nolasīts sekundes daļā; apgūtie lokatori tiek rakstīti ne biežāk kā reizi stundā un aizverot, un, kamēr saraksts tiek nolasīts no jauna, statusa joslā redzams «Preparing the callsign list…» (sagatavo izsaukuma signālu sarakstu…).
- **Mainīti lokatori**: kad stacija vismaz 3 periodos 2 dažādās minūtēs raida lokatoru, kas atšķiras no CALL3, NBMODES to atjaunina. Mazs tīkls mācās no reāliem rezultātiem un var kļūt tikai stingrāks.

# Pārbaudes rīki

## Detalizētais žurnāls

Katra testa versija raksta detalizēto žurnālu `NBMODES-verbose.log` datu mapē (`%LOCALAPPDATA%\NBMODES-IC8TEM`), ar laikiem **UTC**. Tas satur datora raksturlielumus, katru dekodēšanu, katru automātiskās secības, Multi Answer, Medību un vēlās fāzes izvēli, katru mainīto opciju (pirms → pēc) un resursu mērījumus. Tas ir pirmais, kas jāsūta, kad kaut kas noiet greizi.

Vecās rindas nonāk mapē `verbose-archive`, viens fails dienā; kopš versijas 1.11.0 faili, kas vecāki par **Glabāt arhīvā** (pēc noklusējuma 30 dienas), tiek izdzēsti paši. Pašreizējais fails nekad netiek dzēsts.

## Ziņot par problēmu

**Palīdzība › Ziņot par problēmu…** sagatavo zip ar detalizēto žurnālu, ALL.TXT un ekrānuzņēmumiem, ko nosūtīt IC8TEM.

## Kad NBMODES neatbild

Kopš versijas 1.11.0 NBMODES uzrauga savu logu. Ja tas **60 sekundes** paliek sastindzis (ilgāk tūlīt pēc palaišanas, ar atvērtu dialoga logu vai garu darbību laikā), tas pats sagatavo atbalsta paketi un saglabā to uz **darbvirsmas** (vai mapē Dokumenti), tad atver logu **«NBMODES is not responding»** (NBMODES neatbild), kurā redzams, kur pakete ir saglabāta; nosūti to IC8TEM ar dažiem vārdiem par to, ko tu darīji. Izvēlies **Wait** (gaidīt; ja NBMODES atkopjas, logs pazūd pats) vai **Aizvērt** (NBMODES aizveras uzreiz). NBMODES nekad neaizveras pats.

## Resursi

**Palīdzība › Resursi (RAM un CPU)…** rāda katra procesa RAM un CPU kā datora procentus. Virs 30% (60 s vidējais) sākas brīdinājums. Tie paši mērījumi ir žurnālā (rindas `RISORSE`) ik pēc 5 minūtēm.

## Automātiskie atjauninājumi

**Palīdzība › Automātiskie atjauninājumi…** (tikai Windows): NBMODES pārbauda GitHub aptuveni 90 sekundes pēc **katras palaišanas** un pēc tam, kamēr tas ir atvērts, **ik pēc 24 stundām**; ja GitHub neatbild, tas mēģina vēlreiz pēc stundas. **Pārbaudīt tagad** darbojas vienmēr. Tiek skatītas tikai oficiālās versijas. Tas pats lejupielādē jauno versiju, pārbauda to (SHA-256) un jautā «**Install now?**» (instalēt tagad?). Ar **Install now** (instalēt tagad) NBMODES aizveras un **uzreiz** palaižas no jauna ar to pašu iekārtu, ja stacija ir dīkstāvē. Ja tu raidi, ir ieslēgts Iespējot Tx vai ir atvērts cits logs, paziņojums pasaka, ko darīt; ja neko nedari, atjaunināšana sākas pati, kad stacija, pele un tastatūra 2 minūtes ir bijušas dīkstāvē. Ar **Vēlāk** tas jautā vēlreiz nākamajā palaišanā. Pirms instalēšanas tas saglabā rezerves kopiju un atgriežas pie iepriekšējās versijas, ja kaut kas noiet greizi. Rezerves kopija (mape `.nbm-old`) tiek izdzēsta pirmajā veiksmīgajā jaunās versijas palaišanā; ja jaunā versija nestartē, instalē iepriekšējo vēlreiz no laidienu lapas. Tas nekad nepārtrauc raidījumu. GitHub žetons nav vajadzīgs. No 1.9.0 vai 1.10.0 instalē 1.19.0 vienreiz ar roku (skat. «Kā pāriet uz 1.11.0»). Opcijas nosaukums ir **Check, download and verify by itself, then ask before installing** (pārbaudīt, lejupielādēt un verificēt pašam, tad jautāt pirms instalēšanas; pēc noklusējuma ieslēgta).

## Saglabātie faili

«Dzēst saglabātos failus pēc 30 dienām» un «Paturēt saglabātos WAV failus» dzēš tikai failus ar nosaukumiem, ko tiem devusi programma, nekad citus failus mapē. No versijas 1.19.0 saglabātie WAV faili aizņem ne vairāk kā 5 GB vai tevis izvēlēto apjomu (**Fails › Saglabāt › Maksimālā vieta saglabātajiem WAV failiem**).

## FT8 dekoderu salīdzinājums

**Skats › FT8 dekoderu salīdzinājums…** katram FT8 periodam rāda, no kurienes nāk katra dekodēšana:

| Kolonna | Nozīme |
|---|---|
| UTC datums un laiks, josla, MHz, režīms | periods |
| Dekoders | *beta8* (vienpavediena dekoders) vai *daudzpavedienu* |
| Kopā | visas perioda rindas |
| b8 pāreja 1, 2, 3 un b8 kopā | WSJT-X 3.3.0-beta8 FT8 dekodera trīs pārejas |
| SD | daudzpavedienu dekodera SD dekoders |
| BP+OSD | daudzpavedienu dekodera parastais LDPC |
| FT8S | daudzpavedienu dekodera FT8S dekoders |
| Citi | dreifa atgūšana, NB2, a7, a8 |

beta8 pārejas ir tikai ar vienpavediena dekoderu; SD, BP+OSD un FT8S tikai ar daudzpavedienu. Kopsummas ir loga apakšā. Tie paši dati nonāk failā **NBMODES-decoder-benchmark.csv** (blakus ALL.TXT, atveras ar Excel vai LibreOffice) un detalizētajā žurnālā (rindas `BENCHMARK DECODER`). Vēlās fāzes dekodēšanas šeit netiek skaitītas: tām ir savas rindas `FASE TARDIVA`.

## JTDX paralēli

**Rīki › Testi un salīdzinājumi › JTDX paralēli (salīdzināšana)**: atver JTDX bez CAT un PTT uz tā paša audio un salīdzina dekodēšanas periodu pa periodam. Aizverot viss atgriežas kā iepriekš.

# Biežākās problēmas

| Simptoms | Ko pārbaudīt |
|---|---|
| Nav dekodēšanu | Kartīte Statuss: vai ir audio? Sarkans pulkstenis? (NTP nobīde virs 0,5 s) |
| Vēlas dekodēšanas, zaudēti periodi | *Dekodēšana › Datora jauda*: atstāj kandidātu retināšanu uz Automātisks; aizver citas programmas; skaties rindas `NBM decode load level` |
| «CAT: missing replies» | Cita programma izmanto to pašu CAT portu: savieno to ar NBMODES rigctld serveri |
| TX nesākas | Sargs beidzies? Par vēlu periodā (virs 4,5 s FT8)? Crossband aktīvs bez split? |
| Iekārta atteica joslu | Iekārtai nav šīs joslas: izvēlies citu frekvenci vai transverteru |
| AP rindas parādās vēlu | Tas ir a priori filtrs: gaidi apstiprinājumu vai samazini slieksni salīdzinājumā |
| Logs neietilpst ekrānā | *Skats › Galvenā loga izkārtojums › Automātisks* un zem 1600×900 *Mazs ekrāns*; vai kompaktais vai JTDX skats |
| Otrs NBMODES nevar raidīt («tikai klausīšanās») | Cits NBMODES vada to pašu iekārtu: aizver to un palaid šo no jauna |
| Iekārta neatbild, sarkans lodziņš pēc 45 s | Uz dažām sekundēm atvieno iekārtas USB kabeli (vai izslēdz un ieslēdz iekārtu): NBMODES pats savienojas no jauna |
| Programma aizveras vai sastingst | Ja tā sastingst uz 60 s, logs «NBMODES is not responding» (NBMODES neatbild) sagatavo zip uz darbvirsmas: nosūti to IC8TEM. Citādi *Palīdzība › Ziņot par problēmu…* un nosūti zip |
| Atjauninājumi nepienāk (1.9.0 vai 1.10.0) | Instalē 1.19.0 vienreiz ar roku ar x64 vai x86 instalētāju no GitHub |

# Noderīgi īsinājumtaustiņi

| Taustiņš | Darbība |
|---|---|
| F1 | WSJT-X tiešsaistes lietotāja rokasgrāmata |
| F2 | Iestatījumi |
| F3 | Īsinājumtaustiņi |
| Ctrl+Shift+M | ☰ izvēlne (katrā skatā) |
| Esc | Apturēt TX |
| Alt+F1…F6 | Iespējot TX un raidīt Tx1…Tx6 |
| Ctrl+Shift+P | Kompaktais skats |

Pilns saraksts ir izvēlnēs **Palīdzība › Īsinājumtaustiņi** un **Palīdzība › Īpašās peles komandas**.

# Pateicības

NBMODES-IC8TEM ir **IC8TEM** brīvā programmatūra (GPL-3.0), kas balstās uz:

- **WSJT-X** no K1JT, K9AN, G4WJS un WSJT komandas;
- **JTDX** (krāsas, filtri, automātiskā secība, tulkojumi);
- **MSHV** no LZ2HV (Multi Answer, meteoru izkliedes režīmi, FT8/FT4 dekoderi);
- **WSJT-Z** un tā atzariem (Medības WP+);
- **VU2CPL** (idejas kopējai bāzei);
- **MadModem** no IZ6NNH (dreifa atgūšana).

Īpaša pateicība **beta testētājiem**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

un visiem radioamatieriem, kas izmēģina testa versijas un sūta savus žurnālus.
