---
title: "NBMODES-IC8TEM — Lietotāja rokasgrāmata"
subtitle: "Versija 1.5.0 · 2026. gada decembris"
lang: lv
toc-title: "Saturs"
---

# Kas ir NBMODES

NBMODES-IC8TEM ir programma radioamatieru digitālajiem režīmiem. Tā balstās uz **WSJT-X 3.3.0-beta8** (K1JT un WSJT komanda) un saglabā visus tās režīmus un dekoderus. Tā pievieno funkcijas no **JTDX** un **MSHV** (LZ2HV) un citas, kas uzrakstītas īpaši darbam VHF, meteoru izkliedē, EME un HF DX.

Programma ir paredzēta **arī veciem datoriem**: pietiek ar Windows 7, 4 GB RAM un 2 kodoliem. Katra smaga funkcija pielāgojas datora jaudai, un RAM un CPU lietojumu var redzēt izvēlnē **Palīdzība › Resursi (RAM un CPU)…**.

Īsumā, salīdzinot ar WSJT-X, tu iegūsti:

- pārveidotu galveno logu ar komandu kolonnu labajā pusē un automātiskiem izkārtojumiem maziem ekrāniem;
- FT8/FT4 **vēlo fāzi**, kas katru periodu nolasa vēlreiz ar citiem dekoderiem un atgūst vājākos signālus;
- MSHV **Multi Answer** (vairāki QSO vienlaikus, saliktie ziņojumi) un **Medības WP+**;
- MSHV meteoru izkliedes režīmus (FSK441, JTMS, ISCAT, JT6M) un **MS displeju** pingiem;
- KST čatu, DX cluster, aircraft scatter, EME logu, rotatoru, tropo/Es atvēršanās brīdinājumus;
- SDR avotus (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel) un **platjoslas klausīšanos** HF;
- **a priori filtru**, kas aiztur apšaubāmās AP dekodēšanas, līdz tās ir apstiprinātas;
- klusus atjauninājumus, detalizētu žurnālu un pogu problēmu ziņošanai.

Šī rokasgrāmata atveras arī programmā: **Palīdzība › NBMODES rokasgrāmata…** parāda logu ar noklikšķināmu saturu, meklēšanu (Ctrl+F) un pogu **Atvērt PDF** drukāšanai.

> **Par nosaukumiem.** Šajā rokasgrāmatā komandas ir rakstītas tā, kā tās izskatās latviski: *Izvēlne › Apakšizvēlne › Vienums*. Citā valodā nosaukumi mainās, bet atrašanās vieta paliek tā pati.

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

1. Palaid instalētāju `NBMODES-IC8TEM-…-win64.exe` un seko soļiem. NBMODES instalējas blakus WSJT-X un JTDX, tos neaizskarot: mapes, iestatījumi un žurnāli ir atsevišķi.
2. Instalētājs nesatur SDRplay API un Icom DLL priekš ExtIO: ja tie vajadzīgi, lejupielādē tos no ražotāju vietnēm.
3. Pirmajā palaišanā darbojas **automātiskais pieņemšanas tests**: tas pārbauda audio, CAT, dekoderu ar testa WAV failiem, mapes un tīklu un ieraksta rezultātu detalizētajā žurnālā (rindas `COLLAUDO`). Tas nekad neraida.

## Vadīta pirmā palaišana

Pirmajā palaišanā logs soli pa solim piedāvā:

- **importēt iestatījumus** no WSJT-X, JTDX vai MSHV (**Fails › Importēt iestatījumus no WSJT-X / JTDX / MSHV…**). Citu programmu faili tiek tikai lasīti: tu redzi priekšskatījumu, un iestatījumi stājas spēkā, kad nospied OK;
- **importēt žurnālu** no QLog, Log4OM, CQRLOG vai no ADIF faila (**Fails › Žurnāls › Importēt QSO**). Sākotnējais žurnāls nekad netiek mainīts;
- pārbaudīt **izsaukuma signālu, lokatoru un skaņas karti**. Ja skaņas kartes nav, brīdinājums to pasaka uzreiz.

Lai visu izdarītu no jauna, izmanto **Fails › Vadīta pārkonfigurēšana…**, kas iziet tos pašus soļus.

## Stacijas profili

Ja izmanto vairākas iekārtas vai stacijas, katra WSJT-X konfigurācija ir **profils**. Izvēlņu joslas izvēlne **Profili** tos uzskaita: aktīvais ir atzīmēts, pārējos aktivizē ar vienu klikšķi (iekārta, audio un visi profila iestatījumi mainās kopā).

# Galvenais logs

## Loga apgabali

- **Joslas aktivitāte** (pa kreisi): visas perioda dekodēšanas.
- **Rx frekvence**: rindas tavā uztveršanas frekvencē un notiekošā QSO rindas.
- **Komandu kartīte**: ziņojumi Tx1–Tx6, frekvence, pulkstenis, lielās pogas (Iespējot Tx, Apturēt Tx, Uztveršana, Skaņot), RX un TX skaļums.
- **Labā kolonna**: sakļaujamās kartītes **Statuss**, **Rindas un saraksti**, **Dekodēšana**, FT8 Activity un Filtri. Velc joslu malā, lai to paplašinātu vai sašaurinātu; dubultklikšķis atjauno automātisko platumu.
- **Režīmu un joslu pogas**: augšā vai labajā pusē kolonnā (**Skats › Joslas un režīmi labajā pusē**). Ar **Skats › Režīmu un joslu pogas…** izvēlies, kuras pogas rādīt.

## Automātiskais izkārtojums un mazi ekrāni

**Skats › Galvenā loga izkārtojums** piedāvā trīs izvēles:

- **Automātisks**: NBMODES izvēlas izkārtojumu pēc loga platuma un augstuma;
- **Joslas aktivitāte pilnā augstumā**: dekodēšanas pa kreisi pilnā augstumā, komandas pa labi;
- **Klasisks**: WSJT-X izkārtojums.

Ja izvēlētais izkārtojums logā neietilpst, NBMODES izmanto tuvāko, kas ietilpst, un ieraksta to žurnālā (rinda «Disposizione finestra»).

### Kompaktais skats (divi NBMODES blakus)

**Skats › Kompaktais skats** (Ctrl+Shift+P) ir paredzēts, lai turētu divus NBMODES blakus 1920×1080 ekrānā, piemēram, vienu katrai iekārtai. Izvēlņu joslas un pogu vietā ir viena rinda:

- **☰** atver visas izvēlnes (arī ar Ctrl+Shift+M);
- **instances nosaukums** (norādīts ar `-r`, piemēram, `nbmodes.exe -r "IC-9700"`) tās krāsā; krāsa ir arī rindas augšējā mala, un to maina ar **Skats › Instances krāsa…**;
- nolaižamie saraksti **Josla** un **Režīms**, tad frekvence, UTC laiks, TX periods, audio līmenis un CAT statuss.

Joslas aktivitāte aizņem visu augstumu pa kreisi; pa labi paliek Rx frekvence, komandu kartīte un zem tās **Multi Answer** (izslēgts: maza kartīte ar pogu **Ieslēgt**). Kartītes Statuss, Rindas un saraksti un Dekodēšana, leģenda un pogas pazūd. WSPR režīmā kartīšu kolonna paliek. Nospied vēlreiz Ctrl+Shift+P, lai atgrieztos pie pilnā loga.

Ekrānos, kas mazāki par 1600×900, izvēlnē **Iestatījumi › Vispārīgi › Ekrāns** ir vienums **Mazs ekrāns**: plānākas pogas un lauki un fonts MS Shell Dlg 2 8 punktu lielumā. Ar **Automātisks** programma izlemj startējot.

## Kartīte Statuss

Kartīte **Statuss** režģī rāda: iekārtu un CAT, TX, jaudu un SWR, pašreizējo aktivitāti, pēdējo raidījumu, Doplera nobīdi, tīklu, audio, RAM un CPU lietojumu. Ja iekārta neatbild, ja audio nav ilgāk par 10 sekundēm vai CAT zaudē atbildes, brīdinājums parādās šeit, nevis uznirstošā logā.

## Pulkstenis un periods

- Lielais **UTC pulkstenis** rāda arī nobīdi no NTP servera (pēc noklusējuma `pool.ntp.org`, maina ar labo pogu). Virs ±0,5 s tas kļūst sarkans.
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

### Vairākas programmas vienā iekārtā

NBMODES piedāvā citām programmām **rigctld serveri** (127.0.0.1:4532) un **TCI serveri** (ws://127.0.0.1:41001): **Rīki › Serveri citām programmām**. Tas ir labāk nekā porta sadalītājs: ja NBMODES savā CAT portā redz citai programmai domātas atbildes, tas to pasaka kartītē Statuss («CAT: missing replies»).

## Audio

Kā WSJT-X. Turklāt kartītē Statuss ir ieejas līmeņa indikators, un tā ziņo par audio trūkumu. Skaļumi **Vol RX** un **Vol TX** ir lielo pogu rindā; dB vērtību var ierakstīt ar roku.

## Vispārīgi: automātiskā secība

- **TX sargs**: raidīšanas minūtes bez iejaukšanās, pēc kurām TX apstājas. Tā pati vērtība ir arī galvenajā logā.
- **Atkārtojumi bez atbildes** un **tad CQ**: pēc cik viena un tā paša ziņojuma raidījumiem bez atbildes automātiskā secība padodas (pēc noklusējuma 4, 0 = nekad). Ar izslēgtu *tad CQ* (pēc noklusējuma) raidīšana apstājas (Iespējot Tx izslēgts, DX izsaukums paliek); ar ieslēgtu *tad CQ* DX tiek notīrīts un programma atgriežas pie CQ. Darbojas ar ieslēgtu *Auto Seq*, ne ar Multi Answer, Fox/Hound un sacensībās.
- **MS: atteikties pēc**: meteoru izkliedes nejaušajos QSO (MSK144, FSK441, JTMS, ISCAT, JT6M), ar ieslēgtu Auto, pēc cik minūtēm bez sauktās stacijas pinga programma atgriežas pie CQ (pēc noklusējuma 10, 0 = nekad).
- **Žurnāla filtrēšana** (zem stacijas datiem): «Izmantot pašreizējo izsaukuma signālu» un «Filtrēt žurnālu no datuma/laika». Tās nodrošina, ka par «jau nostrādātiem» uzskata tikai pareizos QSO.

## Žurnāls un LoTW

LoTW lietotāji: izsaukuma signālu uzskata par LoTW lietotāju, ja tas augšupielādēja mazāk nekā pirms N dienām **vai** pēc izvēlēta datuma. LoTW zīmi rindas beigās ieslēdz izvēlnē **Skats › Izskats**.

# Dekodēšana

## FT8 un FT4 trīs soļos

NBMODES dekodē katru FT8 periodu trīs brīžos:

1. **agrās dekodēšanas** ap 11,8 un 13,5 s, lai stipros signālus redzētu uzreiz;
2. **galīgā dekodēšana** ap 14,7 s, kas vada automātisko secību;
3. **vēlā fāze** (*Dekodēšana › FT8/FT4 vēlā fāze (3. dekodēšana: beta8, MSHV, Decodium)*): nākamā perioda laikā atsevišķā procesā to pašu audio vēlreiz nolasa beta8 dekoders, MSHV un Decodium. Tā atrastajām rindām piezīmju kolonnā ir **(L)**, un tās iziet caur filtru pret viltus dekodēšanām (formāts, ALLCALL7/CALL3, pēdējās stundas laikā dzirdētie izsaukuma signāli).

Vēlā fāze ir **automātiska**: tā pati izslēdzas, ja galīgā dekodēšana nāk vēlu vai dators ir uz robežas, un atkal ieslēdzas, kad viss atkal ir laikā. Žurnāla rindas `FASE TARDIVA` stāsta, ko tā darīja. Testos tā deva FT8 režīmā apmēram par 4% vairāk rindu.

Uz vēlajām rindām var klikšķināt tāpat kā uz citām. Ja vēlā rinda ir atbilde tev un pienāk **3 sekunžu laikā** no perioda sākuma (FT4 režīmā 1,8 s), Multi Answer atbild uzreiz šajā periodā.

> Windows 7 vidē Decodium nestartē (tam vajag Qt6): vēlā fāze turpinās ar beta8 un MSHV.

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

## Troksnis un traucējumi

- **NB2** (FT8, «ar un bez»): viena pāreja ar trokšņu slāpētāju un viena bez.
- **AGC −60 dB**: ja iekārta neļauj mainīt AGC caur CAT, ir programmatūras RX vājināšana, regulējama katrai joslai.

# Krāsas, paziņojumi un filtri

## Rindu krāsas

Krāsas ir kā JTDX: **krāsa vienmēr attiecas uz visu rindu**.

- **Teksts** pasaka ziņojuma veidu: CQ melns, ziņojumi tev sarkani un treknrakstā, tava DX rindas ar citiem pelēkas.
- **Fons** pasaka, kas ir jauns: DXCC, kvadrāts, prefikss, izsaukuma signāls, arī «joslā» vai «joslu grupā».
- **Jau nostrādāti**: pārsvītroti.
- Krāsas lieto tikai rindām, ar kurām strādāt (CQ, 73, kas tevi sauc), lai izvairītos no «arlekīna» efekta.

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
- **UDP filtri**: uz JTAlert, GridTracker un līdzīgiem iet tikai CQ un ziņojumi tev, nekad nedrošas dekodēšanas.

# QSO veikšana

## Dubultklikšķis un pirmais ziņojums

**Dubultklikšķis** uz dekodēšanas sagatavo QSO. Vari izvēlēties sākt ar **Tx1** (izsaukuma signāli un lokators) vai uzreiz ar **raportu** (Tx2). Ar **labo klikšķi** uz rindas izvēlies «Izsaukt ar lokatoru (Tx1)» vai «Izsaukt ar raportu (Tx2)» tikai šim QSO.

Ar saliktiem vai nestandarta izsaukuma signāliem Tx1 ir obligāts. Fox/Hound režīmā izlemj dubultklikšķis; ar ieslēgtu Multi Answer dubultklikšķis ieliek staciju rindā.

## Automātiskā secība

- Darbojas kā WSJT-X, plus JTDX noteikums: ja sauktā stacija neatbild, bet atbild stacija, ko sauci pēdējo 2 minūšu laikā, automātiskā secība **seko tai** (rindas `W2` žurnālā). Neattiecas uz Multi Answer ar laika logiem.
- TX nesākas, ja ir par vēlu: FT8 režīmā 4,5 s laikā no perioda sākuma, FT4 režīmā 1,8 s laikā. Pēc tam saīsināto ziņojumu vairs nevarētu dekodēt.
- QSO tiek ierakstīts kā WSJT-X. Ar Multi Answer to pašu izsaukuma signālu 10 minūšu laikā neieraksta divreiz.

## Meklētie un DX ekspedīcijas

**Piederumi › FT8/FT4 › Meklēto (WP) un DX ekspedīciju saraksti…**: izsaukuma signāli, prefiksi (ar `*`), DXCC vienības un lokatori. Atbilstošās rindas iegūst savu krāsu. Kad ieraksti QSO ar meklētu staciju, tā pati pazūd no saraksta.

# Multi Answer

**Multi Answer** (no LZ2HV MSHV) atbild vairākām stacijām: vienai pēc otras vai kopā **vienlaicīgos laika logos**, kā WSJT-X Fox. Ieslēdz to ar **Piederumi › FT8/FT4 › Multi Answer**; opcijas ir **Multi Answer opcijas…**.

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

# Medības WP+

**Medības WP+** (no WSJT-Z atzariem) meklē interesantas stacijas un pats tās sauc. Ieslēdz ar pogu **Medības WP+** QSO kartītē; poga ⚙ atver opcijas.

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
- **MSK144 dekoderi** (*Dekodēšana › MSK144 dekoderi*): **Automātiski** (pēc noklusējuma) ātros datoros izmanto WSJT-X un MSHV kopā un lēnos tikai MSHV (2 kodoli vai mazāk vai WSJT-X dekoders virs 35% laika: rinda «Decoder MSK144» žurnālā); var izvēlēties arī WSJT-X + MSHV, tikai WSJT-X vai tikai MSHV. Ar abiem rindas atzīmē ar **(W)**, **(M)** vai **(WM)**, ja tās atrod abi. MSHV dB vērtības pārrēķina WSJT-X skalā.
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

## FSK441, JTMS, ISCAT, JT6M, FSK315 un MSKMS

Šie režīmi izmanto **MSHV dekoderus un ģeneratorus** NBMODES iekšienē, uztverot un raidot. Režīmu izvēlas MS displejā. Rindas nonāk Joslas aktivitātē un ALL.TXT ar režīma nosaukumu. MSHV dekoders jau rāda visus pingus.

## Karstie punkti

MS režīmu rindās parādās **karsto punktu leņķi** A un B (tiešais azimuts ± δ, AMS tabula), kā MSHV.

# EME

- **Q65 Pile-up** (*Dekodēšana › Q65 Pile-up (EME DX ekspedīcija)*): saucēju saraksts Q65 kartītē, klikšķis = izsaukt, # = tevi uztvēris, vairākkārtējs FTOL.
- **EME logs…** (*Piederumi › EME*): VHF+ spotu tabula ar Mēness azimutu un augstumu tev un DX, Dgrd un zīmi ✓, kad Mēness ir redzams abiem. Dubultklikšķis = DX izsaukums.
- **Atvērt EME čatu (emechat.com)**: atveras ārējā pārlūkā (Edge). Ja Edge vai WebView2 ir problēmas, izmanto **Labot Edge / WebView2…**.
- **EME trokšņu temperatūras…**: uztvērēja trokšņu temperatūra katrai joslai, ko izmanto Dgrd aprēķinā.

# VHF: tropo, lidmašīnas, čats un rotators

## Aircraft scatter

**Piederumi › Aircraft scatter**: no 144 MHz uz augšu, ar DX lokatoru, NBMODES nolasa lidmašīnu pozīcijas (airplanes.live, rezervē OpenSky) un brīdina, kad lidmašīna šķērso kopējo tilpumu. Uznirstošais logs rāda lidmašīnu, augstumu (FL un metri), loga sākumu un ilgumu un Doplera nobīdi. Opcijas izslēdz lidmašīnas zem tava horizonta un tās ar pārāk lielu ienākšanas leņķi; logus var nosūtīt DX caur KST.

## KST čats

**Piederumi › Chat & Cluster › KST čats…**: ON4KST klients trīs rūtīs (ziņojumi, stacijas, rakstīšana), ar katras stacijas attālumu un azimutu, lidmašīnas punktu (violets = tagad, sarkans = 3 minūšu laikā) un zaļu kvadrātu, ja stacija ir apstiprināta PSK Reporter. Parole paliek tikai Windows atslēgu glabātuvē. 160/80 m joslā izmanto Low Band istabu.

## DX cluster

**Piederumi › Chat & Cluster › DX cluster…**: logs ar joslu un režīmu filtriem; klikšķis = QSY un DX izsaukums, dubultklikšķis = izsaukt. Ar labo klikšķi uz dekodēšanas vari nosūtīt spotu uz cluster vai DXSummit (vienmēr ar apstiprinājumu).

**DM4X cluster** (dm4x.ddns.net:8500, PSK Reporter spoti): tas pieslēdzas pats, kad ir ieslēgta PSK Reporter pasvītrošana, ar tavu izsaukuma signālu un «-7». Kas tevi spoto, tas uzreiz tiek pasvītrots dzeltenā krāsā uz 30 minūtēm; spototāja norādītais 6 rakstzīmju lokators labo CALL3.TXT. Savienojumu gaida līdz 60 s, jauni mēģinājumi no 60 s uz augšu.

## Kas mani dzird un tropo/Es brīdinājums

- **Piederumi › Logi › Kas mani dzird (PSK Reporter)…**: pēdējā pusstundas valsts, stacijas, attālums, SNR un azimuts.
- **Tropo/Es brīdinājums**: ja tavas dekodēšanas rāda attālumus virs 800 km 2 m joslā vai virs 1500 km 6 m joslā, NBMODES tevi brīdina ar virzienu un stacijām. Izmanto tikai tavas dekodēšanas, bez tīkla.

## Rotators

**Rīki › Rotators (rotctld)…**: ar Hamlib rotctld serveri dubultklikšķis uz dekodēšanas pagriež antenu pret DX; brīdinājums pasaka, kad DX ir ārpus staru kūļa. Aircraft scatter ir arī PstRotator caur UDP (ports 12040).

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
- **ExtIO** priekš HDSDR, ieskaitot IC-7610 I/Q izeju ar Icom DLL;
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
- mazs neironu tīkls skatās katra kanāla spektru un dod priekšroku tiem, kuros ir signāls.

**Cik kanālu?** Vecā datorā (2 kodoli, 4 GB): ne vairāk kā aptuveni **8 FT8 vai FT4 kanāli, vai 4 FT2, vai 4 FT8+FT4**. Jaunā datorā: līdz 20 FT8 vai FT4 kanāliem. Ja dators netiek līdzi, statusa rinda saka «N periodi izlaisti».

# Žurnāls un tīkla pakalpojumi

- **ADIF žurnāls**: kā WSJT-X. «Jau nostrādāti» tiek nolasīts tieši no ADIF žurnāla.
- **QRZ Logbook un Club Log**: *Fails › Žurnāls › Žurnāla augšupielāde (QRZ, Club Log)*. QSO beigās tas tiek augšupielādēts; akreditācijas dati paliek atslēgu glabātuvē; ja augšupielāde neizdodas, tā paliek rindā.
- **Opcijas no JTDX** (pēc noklusējuma izslēgtas): attālums QSO komentārā, dubultklikšķis, kas kopē izsaukuma signālu, tukši DX Call un Grid izejot.
- **FT8 joslu grafiks**: 24 stundu UTC tabula ar joslu katrai stundai; maiņa nekad nenotiek TX vai QSO laikā.
- **CALL3.TXT un LoTW**: *Fails › Saraksti un datubāzes* atjaunina CALL3.TXT un LoTW sarakstu, arī katru dienu, un aizpilda trūkstošos lokatorus no G7VRD. Ar programmu instalētais CALL3.TXT jau satur fiksētos lokatorus no IC8TEM žurnāliem (bloks `// [NBMODES-FISSI]`), vhf.csv un JTDX call3; pirmajā jaunas versijas palaišanā tavs CALL3.TXT tiek vienreiz pārrakstīts (iepriekšējais paliek CALL3.bak). Tavi manuālie ieraksti paliek pāri visam.
- **Mainīti lokatori**: kad stacija vismaz 3 periodos 2 dažādās minūtēs raida lokatoru, kas atšķiras no CALL3, NBMODES to atjaunina. Mazs tīkls mācās no reāliem rezultātiem un var kļūt tikai stingrāks.

# Pārbaudes rīki

## Detalizētais žurnāls

Katra testa versija raksta detalizēto žurnālu `NBMODES-verbose.log` datu mapē (`%LOCALAPPDATA%\NBMODES-IC8TEM`), ar laikiem **UTC**. Tas satur datora raksturlielumus, katru dekodēšanu, katru automātiskās secības, Multi Answer, Medību un vēlās fāzes izvēli, katru mainīto opciju (pirms → pēc) un resursu mērījumus. Tas ir pirmais, kas jāsūta, kad kaut kas noiet greizi.

## Ziņot par problēmu

**Palīdzība › Ziņot par problēmu…** sagatavo zip ar detalizēto žurnālu, ALL.TXT un ekrānuzņēmumiem, ko nosūtīt IC8TEM.

## Resursi

**Palīdzība › Resursi (RAM un CPU)…** rāda katra procesa RAM un CPU kā datora procentus. Virs 30% (60 s vidējais) sākas brīdinājums. Tie paši mērījumi ir žurnālā (rindas `RISORSE`) ik pēc 5 minūtēm.

## Automātiskie atjauninājumi

**Palīdzība › Automātiskie atjauninājumi…**: NBMODES pārbauda GitHub ik pēc 30 minūtēm (pēc tīkla kļūdas mēģina vēlreiz pēc stundas) un klusi lejupielādē jauno versiju. Tā instalējas tikai tad, kad stacija ir dīkstāvē: nav TX, Iespējot Tx izslēgts un neviens logs nav atvērts vismaz 2 minūtes. Tad NBMODES restartējas ar to pašu iekārtu.

## FT8 dekoderu salīdzinājums

**Skats › FT8 dekoderu salīdzinājums…** katram FT8 periodam rāda, no kurienes nāk katra dekodēšana:

| Kolonna | Nozīme |
|---|---|
| UTC datums un laiks, josla, MHz, režīms | periods |
| Dekoders | *beta8* (vienpavediena dekoders) vai *daudzpavedienu* |
| Kopā | visas perioda rindas |
| b8 pāreja 1, 2, 3 un b8 kopā | WSJT-X 3.3.0-beta8 FT8 dekodera trīs pārejas |
| SD | daudzpavedienu dekodera SD dekoders |
| superldpc | Decodium LDPC, kad ar BP un OSD nepietiek |
| BP+OSD | daudzpavedienu dekodera parastais LDPC |
| FT8S | daudzpavedienu dekodera FT8S dekoders |
| Citi | dreifa atgūšana, NB2, a7, a8 |

beta8 pārejas ir tikai ar vienpavediena dekoderu; SD, superldpc, BP+OSD un FT8S tikai ar daudzpavedienu. Kopsummas ir loga apakšā. Tie paši dati nonāk failā **NBMODES-decoder-benchmark.csv** (blakus ALL.TXT, atveras ar Excel vai LibreOffice) un detalizētajā žurnālā (rindas `BENCHMARK DECODER`). Vēlās fāzes dekodēšanas šeit netiek skaitītas: tām ir savas rindas `FASE TARDIVA`.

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
| Logs neietilpst ekrānā | *Skats › Galvenā loga izkārtojums › Automātisks* un zem 1600×900 *Mazs ekrāns* |
| Programma aizveras vai sastingst | *Palīdzība › Ziņot par problēmu…* un nosūti zip |

# Noderīgi īsinājumtaustiņi

| Taustiņš | Darbība |
|---|---|
| F1 | WSJT-X tiešsaistes lietotāja rokasgrāmata |
| F2 | Iestatījumi |
| F3 | Īsinājumtaustiņi |
| Esc | Apturēt TX |
| Alt+F1…F6 | Iespējot TX un raidīt Tx1…Tx6 |
| Ctrl+Shift+P | Kompaktais skats |

Pilns saraksts ir izvēlnēs **Palīdzība › Īsinājumtaustiņi** un **Palīdzība › Īpašās peles komandas**.

# Pateicības

NBMODES-IC8TEM ir **IC8TEM** brīvā programmatūra (GPL-3.0), kas balstās uz:

- **WSJT-X** no K1JT, K9AN, G4WJS un WSJT komandas;
- **JTDX** (krāsas, filtri, automātiskā secība, tulkojumi);
- **MSHV** no LZ2HV (Multi Answer, meteoru izkliedes režīmi, FT8/FT4 dekoderi);
- **Decodium** (vēlās fāzes trešais dekoders);
- **WSJT-Z** un tā atzariem (Medības WP+);
- **VU2CPL** (idejas kopējai bāzei);
- **MadModem** no IZ6NNH (dreifa atgūšana).

Īpaša pateicība **beta testētājiem**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Ermanno, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG

un visiem radioamatieriem, kas izmēģina testa versijas un sūta savus žurnālus.
