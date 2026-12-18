---
title: "NBMODES-IC8TEM — Användarhandbok"
subtitle: "Version 1.5.0 · december 2026"
lang: sv
toc-title: "Innehåll"
---

# Vad NBMODES är

NBMODES-IC8TEM är ett program för amatörradions digitala trafiksätt. Det bygger på **WSJT-X 3.3.0-beta8** (K1JT och WSJT-teamet) och behåller alla dess trafiksätt och avkodare. Det lägger till funktioner från **JTDX** och **MSHV** (LZ2HV) och andra som skrivits särskilt för VHF, meteorscatter, EME och DX på HF.

Programmet är gjort **även för gamla datorer**: Windows 7, 4 GB RAM och 2 kärnor räcker. Varje tung funktion anpassar sig efter datorns kapacitet, och användningen av RAM och CPU syns i **Hjälp › Resurser (RAM och CPU)…**.

Kort sagt får du jämfört med WSJT-X:

- ett omgjort huvudfönster med en kommandokolumn till höger och automatiska layouter för små skärmar;
- den **sena fasen** för FT8/FT4, som läser varje period igen med andra avkodare och räddar de svagaste signalerna;
- **Multi Answer** från MSHV (flera QSO samtidigt, sammansatta meddelanden) och **Jakt WP+**;
- meteorscattersätten från MSHV (FSK441, JTMS, ISCAT, JT6M) och en **MS-display** för pingarna;
- KST-chatt, DX cluster, aircraft scatter, EME-fönster, rotor, larm för tropo/Es-öppningar;
- SDR-källor (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel) och **bredbandsavlyssning** på HF;
- **a priori-filtret**, som håller tillbaka tveksamma AP-avkodningar tills de bekräftas;
- tysta uppdateringar, en detaljerad logg och en knapp för att rapportera problem.

Handboken öppnas även inne i programmet: **Hjälp › NBMODES-handbok…** visar ett fönster med klickbar innehållsförteckning, sökning (Ctrl+F) och knappen **Öppna PDF** för utskrift.

> **Om namnen.** I handboken skrivs kommandona som de visas på svenska: *Meny › Undermeny › Post*. På ett annat språk ändras namnen, men placeringen är densamma.

# Nytt i 1.5.0

- **MSHV-vy** (*Visa › Huvudfönstrets layout › MSHV-vy*): ett enda fönster som i MSHV, med MS-displayen inuti (aktuell och föregående period, Tone/Contrast, 2D/1D, D1/D2, Speed, Start och Band, Save 1/Save 2, ZAP, NB2) och Bandaktivitet och Rx-frekvens sida vid sida. Med samma meny går du tillbaka till normal eller kompakt vy.
- **Icom LAN**: ny radio «Icom LAN» i *Inställningar › Radio*: CAT, PTT och 48 kHz-ljud via nätverkskabeln, utan ljudkort eller USB-kabel; användare och lösenord i systemets nyckelring, modellen identifieras automatiskt. *Ännu inte testad med en riktig radio.*
- **Ett enda Filter-fönster**: WSJT-X:s flik Filter ingår nu i NBMODES Filter-fönster; nyckelord och signaler att dölja står i ett och samma fält.
- **Meteorscatter**: «Snabbgraf» heter nu *Visa › Meteorscatterdisplay*; displayen förstorar inte längre den valda pingen, har ett reglage «Nivå för vit linje» (±20 dB) och ingen panel «Ping-avkodningar». I MSK144/FSK441 står det «TX 1st/odd» / «TX 2nd/even» på TX-knappen. Avkodningen av ett klick på displayen körs separat och fryser inte längre fönstret.
- **MSK144**: varje ping går genast till både WSJT-X:s och MSHV:s avkodare och syns genast i Bandaktivitet; i meteorscattersätten tar inget filter bort rader; «Automatiskt» använder alltid båda avkodarna.
- **Ny KST-chatt**: rum i en rullgardinslista, filter efter avstånd, «Till mig», «Bara QRV i trafiksättet», «Dölj körda»; meddelanden i en kompakt tabell och knappar för DX-signal, Sked?, QRV här, rotor, aircraft scatter.
- **Avkodningar som i JTDX 2.2.160**: standardfärger hämtade från JTDX; på CQ/73-rader slutar bakgrunden vid punkten; på färgade rader är texten svart på ljusa bakgrunder och vit på mörka, även efter byte av tema. När en period inte visar någon rad blir dess grå linje inte kvar: nästa periods linje ersätter den.
- **Menyer**: «FT8 Activity» utan veckodagen; «FT8 AGC-kompensation» direkt under «Minska falska avkodningar»; båda benchmarkerna i *Verktyg › Tester och jämförelser*; översatta temanamn.
- **Detaljerad logg**: filen behåller bara den senaste dagen, resten går till arkivet (*Fil › Detaljerad logg*).
- **EME och testbänk**: Dopplern jämförd med MSHV-IC8TEM och med en oberoende beräkning (NBMODES har rätt upp till 10 GHz); Q65-60D och Echo testade med simulerade signaler; jämförelse mellan LDPC(128,90) och LDPC(174,91) i `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: bara x86_64-paketet finns kvar.

# Nytt i 1.4.1 och 1.4.2

- **Avkodningar i JTDX-stil**: positivt och negativt DT står i samma kolumn; tecknet med LoTW-punkten kommer direkt efter periodens grå linje; därefter landet och a priori-märket (a1…a9, (L)). Något nytt (DXCC, ruta, prefix, signal) färgar bakgrunden på hela raden, i fetstil.
- **Kompakt vy**: frekvens, klocka och «TX 00/30» bara i den övre remsan; de sex stora knapparna i ett 2×3-rutnät; smala Tx1–Tx6 med Vol RX, AGC, Vol TX och nivå i en kolumn till höger om dem; en knapp **Filter** bredvid «TX 00/30» (klick = filter på/av, grön = på; högerklick = filterfönstret).
- **Normal vy**: när det inte finns plats bredvid de stora knapparna hamnar volymerna i en kolumn till höger om Tx1–Tx6. Mindre stora knappar (10 pt) och smalare sidomarginaler.
- **Temat «Malva»** (malvafärgat) i *Visa › Tema*.
- **FT8 som i JTDX 2.2.160**: AGC-kompensation (*Avkoda › FT8 AGC-kompensation*, av som standard: slå på den bara när radions AGC är på) och automatisk centrering av DT.
- **Multi Answer**: med fler RR73 än slots loggas bara de QSO vars RR73 verkligen går ut i luften.
- **CALL3.TXT**: en enda fil med 1 324 009 signaler (nedladdade källor, fasta lokatorer från IC8TEM:s loggar, vhf.csv, JTDX:s call3) och **DM4X**-klustret, som rättar de lokatorer som stationerna själva uppger.
- **FT8 Activity**: dag och tid i UTC, ADIF-utdrag att skicka in i slutet av kvällen eller vid stängning, lokator utifrån en jämförelse av flera källor (se kapitlet FT8 Activity).
- **Bredbandsavlyssning**: fältet Frekvenser accepterar också «7.074.000», «14074 kHz», «28.074FT4» och säger vad det inte förstod.
- **EME**: Tx Shift upp till ±999,999 MHz i steg om 1 kHz, med den verkliga TX-frekvensen.
- **Linux**: paket för Arch Linux ARM (aarch64) och Arch/Manjaro/EndeavourOS (x86_64), installationsprogram (`sudo pacman -U …`) eller arkiv att använda utan installation (`./nbmodes.sh`).

# Installation och första start

## Installera

1. Kör installationsprogrammet `NBMODES-IC8TEM-…-win64.exe` och följ stegen. NBMODES installeras bredvid WSJT-X och JTDX utan att röra dem: mappar, inställningar och loggar hålls åtskilda.
2. Installationsprogrammet innehåller inte SDRplay-API:t eller Icoms DLL för ExtIO: behöver du dem, ladda ner dem från tillverkarnas webbplatser.
3. Vid första starten körs det **automatiska acceptanstestet**: det kontrollerar ljud, CAT, avkodaren på test-WAV-filer, mappar och nätverk, och skriver resultatet i den detaljerade loggen (rader `COLLAUDO`). Det sänder aldrig.

## Guidad första start

Vid första starten föreslår ett fönster, steg för steg, att:

- **importera inställningarna** från WSJT-X, JTDX eller MSHV (**Fil › Importera inställningar från WSJT-X / JTDX / MSHV…**). De andra programmens filer läses bara: du ser en förhandsvisning och inställningarna gäller när du trycker OK;
- **importera loggen** från QLog, Log4OM, CQRLOG eller från en ADIF-fil (**Fil › Logg › Importera QSO:n**). Originalloggen rörs aldrig;
- kontrollera **anropssignal, lokator och ljudkort**. Om ljudkortet saknas säger en varning det direkt.

För att göra om allt från början, använd **Fil › Guidad omkonfiguration…**, som går igenom samma steg.

## Stationsprofiler

Om du använder flera radioapparater eller stationer är varje WSJT-X-konfiguration en **profil**. Menyn **Profiler** i menyraden listar dem: den aktiva är markerad, de andra aktiveras med ett klick (radio, ljud och alla profilens inställningar byts samtidigt).

# Huvudfönstret

## Fönstrets delar

- **Bandaktivitet** (till vänster): alla avkodningar i perioden.
- **Rx-frekvens**: raderna på din mottagningsfrekvens och i pågående QSO.
- **Kommandokortet**: meddelandena Tx1–Tx6, frekvens, klocka, stora knappar (Aktivera Tx, Stoppa Tx, Övervaka, Justera), volym RX och TX.
- **Högerkolumnen**: de hopfällbara korten **Status**, **Köer och listor**, **Avkoda**, FT8 Activity och Filter. Dra i remsan vid kanten för att göra den bredare eller smalare; dubbelklicka för att återgå till automatisk bredd.
- **Knappar för trafiksätt och band**: överst eller till höger i en kolumn (**Visa › Band och lägen till höger**). Med **Visa › Mod- och bandknappar…** väljer du vilka knappar som visas.

## Automatisk layout och små skärmar

**Visa › Huvudfönstrets layout** har tre val:

- **Automatisk**: NBMODES väljer layout efter fönstrets bredd och höjd;
- **Bandaktivitet i full höjd**: avkodningar till vänster i full höjd, kommandon till höger;
- **Klassisk**: WSJT-X:s layout.

Om den valda layouten inte får plats använder NBMODES den närmaste som får plats och skriver det i loggen (raden «Disposizione finestra»).

### Kompakt vy (två NBMODES sida vid sida)

**Visa › Kompakt vy** (Ctrl+Skift+P) är till för att ha två NBMODES bredvid varandra på en 1920×1080-skärm, till exempel en per radio. I stället för menyraden och knapparna finns en enda rad:

- **☰** öppnar alla menyer (även med Ctrl+Skift+M);
- **instansens namn** (det som angavs med `-r`, till exempel `nbmodes.exe -r "IC-9700"`) i sin färg; färgen är också radens överkant och ändras med **Visa › Instansens färg…**;
- rullgardinslistorna **Band** och **Trafiksätt**, sedan frekvens, UTC-tid, TX-period, ljudnivå och CAT-status.

Bandaktiviteten tar hela höjden till vänster; till höger finns Rx-frekvens, kommandokortet och under det **Multi Answer** (avstängd: ett litet kort med **Slå på**). Korten Status, Köer och listor och Avkoda, teckenförklaringen och knapparna försvinner. I WSPR finns kortkolumnen kvar. Tryck Ctrl+Skift+P igen för att återgå till hela fönstret.

På skärmar mindre än 1600×900 har **Inställningar › Allmänt › Skärm** posten **Liten skärm**: smalare knappar och fält och typsnittet MS Shell Dlg 2 i 8 punkter. Med **Automatisk** bestämmer programmet vid start.

## Statuskortet

Kortet **Status** visar i ett rutnät: radio och CAT, TX, effekt och SVF, pågående aktivitet, senaste sändning, Doppler, nätverk, ljud, användning av RAM och CPU. Om radion inte svarar, om ljudet saknas i mer än 10 sekunder eller om CAT tappar svar visas varningen här och inte i ett popup-fönster.

## Klocka och period

- Den stora **UTC-klockan** visar också avvikelsen från NTP-servern (som standard `pool.ntp.org`, ändras med högerknappen). Över ±0,5 s blir den röd.
- **Periodstapeln** är grön i din period, grå vid mottagning och röd vid sändning.
- Rutan **TX 15/45** (eller 00/30) talar om i vilken halva av minuten du sänder.

## Frekvens: klick och rullhjul

På frekvensen (QRG) kan du:

- **vänsterklicka på en siffra** för att sänka den och **högerklicka** för att höja den, som i JTDX;
- använda musens **rullhjul** utan att klicka: över en siffra ändras den siffran, annars flyttas frekvensen ±1 kHz. Frekvensen skickas till radion 150 ms efter sista steget. Under sändning gör hjulet ingenting.

# Inställningar

Öppna dem med **Fil › Inställningar...** eller **F2**. Öppnar du dem under mottagning väntar öppningen till periodens slut: du förlorar inga avkodningar. På små skärmar stannar fönstret inom skärmen och varje sida rullar.

> **Rullhjulet på fält.** En sifferruta eller en rullgardinslista ändrar värde med hjulet **först efter ett klick i fältet**. Utan klick rullar hjulet sidan: inget ändras av misstag.

## Radio (CAT)

- Välj radio, port och hastighet som i WSJT-X. För SDR-radioapparater finns **TCI** (ExpertSDR, SunSDR och kompatibla), med RX- och TX-ljud via TCI utan omstart.
- **CAT-sökning**: om du inte vet vilka inställningar du ska använda provar den automatiska sökningen port, hastighet, handskakning och RTS. Den sänder aldrig. Den startar också från radions felfönster.
- **Split**: «Rigg» eller «Fake It». Om ExpertSDR slår på split av sig självt slår NBMODES av det igen.
- **Transverterförskjutningar**: i **Inställningar › Frekvenser**, för varje band, med separata RX- och TX-förskjutningar (kolumnen *Offset TX*; tom = som RX).
- Om ett band **vägras av radion** (till exempel 144 MHz på en ren HF-radio) visas en varning direkt och frekvensen går fortfarande att ändra.
- **Enstaka CI-V-fel** (IC-7300 och liknande): Hamlib försöker tre gånger innan styrningen stängs. Råd: *CI-V Transceive* av och inget annat program på samma CI-V-port.

### Flera program på samma radio

NBMODES erbjuder en **rigctld-server** (127.0.0.1:4532) och en **TCI-server** (ws://127.0.0.1:41001) åt andra program: **Verktyg › Servrar för andra program**. Det är bättre än en portdelare: om NBMODES ser svar avsedda för ett annat program på sin CAT-port, säger den det i statuskortet («CAT: saknade svar»).

## Ljud

Som i WSJT-X. Dessutom har statuskortet en indikator för ingångsnivån och varnar när ljud saknas. Volymerna **Vol RX** och **Vol TX** finns i raden med de stora knapparna; dB-värdet kan skrivas in för hand.

## Allmänt: automatisk sekvens

- **TX-vakt**: minuter av sändning utan ingrepp efter vilka sändningen stoppas. Samma värde finns också i huvudfönstret.
- **Upprepningar utan svar** och **sedan CQ**: efter hur många sändningar av samma meddelande utan svar den automatiska sekvensen ger upp (4 som standard, 0 = aldrig). Med *sedan CQ* av (standard) stoppas sändningen (Aktivera Tx av, DX-signalen blir kvar); med *sedan CQ* på rensas DX-stationen och programmet går tillbaka till CQ. Gäller med *Auto Seq* på, inte med Multi Answer, Fox/Hound och tester.
- **MS: ge upp efter**: i slumpmässiga QSO via meteorscatter (MSK144, FSK441, JTMS, ISCAT, JT6M), med Auto på, efter hur många minuter utan en ping från stationen du anropar programmet går tillbaka till CQ (10 som standard, 0 = aldrig).
- **Filtrering av loggen** (under stationsuppgifterna): «Använd aktuell signal» och «Filtrera loggen från datum/tid». De ser till att bara rätt QSO räknas som «körda tidigare».

## Logg och LoTW

LoTW-användare: en signal räknas som LoTW-användare om den laddat upp för mindre än N dagar sedan **eller** efter ett valt datum. LoTW-märket i slutet av raden slås på i **Visa › Utseende**.

# Avkodning

## FT8 och FT4 i tre steg

NBMODES avkodar varje FT8-period vid tre tillfällen:

1. **tidiga avkodningar** vid ungefär 11,8 och 13,5 s, för att se starka signaler direkt;
2. **slutlig avkodning** vid ungefär 14,7 s, den som styr den automatiska sekvensen;
3. **sen fas** (*Avkoda › Sen fas FT8/FT4 (3:e avkodningen: beta8, MSHV, Decodium)*): under nästa period, i en separat process, läses samma ljud igen av beta8-avkodaren, av MSHV och av Decodium. Rader som hittas så får **(L)** i anteckningskolumnen och passerar ett filter mot falska avkodningar (format, ALLCALL7/CALL3, signaler hörda den senaste timmen).

Den sena fasen är **automatisk**: den stängs av om den slutliga avkodningen kommer sent eller datorn är vid sin gräns, och slås på igen när allt är i tid. Raderna `FASE TARDIVA` i loggen berättar vad den gjort. I tester gav den omkring 4 % fler rader i FT8.

Sena rader kan klickas som andra. Är en sen rad ett svar till dig och kommer **inom 3 sekunder** från periodens början (1,8 s i FT4), svarar Multi Answer direkt i denna period.

> På Windows 7 startar inte Decodium (det kräver Qt6): den sena fasen fortsätter med beta8 och MSHV.

## Långsamma datorer: färre kandidater

Hinner inte avkodningen med lättar NBMODES den i steg (**Avkoda › Datorns kapacitet**):

1. först minskas FT8-kandidaterna till 60 %, 40 % och 25 %, utan att rader går förlorade;
2. sedan sänks känslighet och cykler, bara om det fortfarande behövs.

Med **Minskning av kandidater (FT8): Automatisk** sköter den allt själv; du kan också låsa den eller stänga av den. Raderna `NBM decode load level` i loggen visar vilket steg du är på.

## Drift (från 144 MHz)

På VHF och högre band, när DX-stationen (eller en signal nära din RX-frekvens) inte avkodas, letar NBMODES efter en **linjär drift** på upp till ±5 Hz/s (ställbar från ±2 till ±6 på fliken Avkoda), korrigerar den och försöker igen. Rader som räddas så slutar med **d**. MadModem-metoden av IZ6NNH.

## A priori-avkodningar (AP) och a priori-filtret

A priori-avkodningar (märkta a1…a9, q1…q3) är de svagaste men också de mest utsatta för fel. **A priori-filtret** (**Visa › A priori-benchmark**):

- håller tillbaka AP-avkodningar svagare än tröskeln (som standard −22 dB) och skriver dem bara i ALL.TXT;
- visar dem med märket **[PSK]** när avsändaren varit aktiv på PSK Reporter de senaste 5 minuterna, eller **[BIS]** när samma meddelande kommer tillbaka i en senare period;
- **visar alltid direkt** meddelanden till dig från stationen du har QSO med.

Från 50 MHz och uppåt är filtret avstängt som standard (rutan «Även från 50 MHz»). Benchmark-fönstret visar statistik och låter dig visa tillbakahållna rader för hand (märket **[MAN]**, skickas aldrig till den automatiska sekvensen) eller lita på en avsändare under sessionen.

## Brus och störningar

- **NB2** (FT8, «med och utan»): ett pass med störningsbegränsaren och ett utan.
- **AGC −60 dB**: om radion inte låter dig ändra AGC via CAT finns en dämpning av RX i programvaran, ställbar per band.

# Färger, aviseringar och filter

## Radernas färger

Färgerna följer JTDX: **färgen gäller alltid hela raden**.

- **Texten** visar meddelandetypen: CQ i svart, meddelanden till dig i rött och fetstil, rader från din DX-station med andra i grått.
- **Bakgrunden** visar vad som är nytt: DXCC, ruta, prefix, signal, även «på bandet» eller «i bandgruppen».
- **Körda tidigare**: genomstrukna.
- Färger används bara för rader att köra (CQ, 73, den som anropar dig), för att undvika en «harlekin»-effekt.

Prioritetsordning och färger ändras i **Inställningar › Färger**, för alla band eller per grupp (HF, VHF, UHF, Up).

### Mörkt tema: grå rader och feta rader

I de mörka temana är vanlig text nästan vit, så grått och fetstil syns mer än i det ljusa temat. Det är inga fel: de säger vad raden är.

- **Grå** (färgen «andra standardmeddelanden», #9eb3a9 som standard i det mörka temat, ändras under Inställningar › Aviseringar):
  - **din DX** (anropssignalen i DX-fältet) kör QSO med en annan station: hans rader blir grå, så du ser att han är upptagen och att de inte ska klickas;
  - med **«färga varje rad»** påslaget, alla rader från QSO mellan andra (rapporter, R-xx, RR73) som inte är CQ eller 73;
  - **osäkra avkodningar** (a priori med «?») i färgen «osäker».
- **Fetstil**:
  - meddelanden **till dig** (din anropssignal först) i färgen «min anropssignal» (ljusgrön i mörkt tema, mörkröd i ljust), som i JTDX;
  - rader med något **nytt** (ny DXCC, lokator, prefix eller anropssignal): hela raden får bakgrunden i färgen för det nya.

CQ- och 73-rader har textfärgen «CQ» (nästan vit i mörkt tema, svart i ljust) och bakgrunden för det nya, om det finns.


## Körd per bandgrupp

I kortet Filter, **«Körd = hela bandgruppen»**: en signal körd på ett band i gruppen (HF 1,8–28 MHz, eller från 50 MHz) räknas som körd på alla. Från 50 MHz är ett nytt DXCC eller en ny ruta på bandet fortfarande kvar att köra.

## Aviseringar

**Inställningar › Aviseringar** har JTDX:s fyra poster: andra standardmeddelanden, RR73/73, inverterad text och bakgrund, och **märkena** (rött/blått, dölj AP-tecknet). **Ljudlarm** är avstängda med avsikt.

## Filter

- **Verktyg › Filter: DXCC, rutor, kontinenter…**: kontinenter som knappar, DXCC och rutor att visa eller dölja, «bara nya», och knappen **dölj min kontinent** (hämtad från din signal, som i JTDX). Filtrerade rader finns kvar i ALL.TXT; **rader till dig passerar alltid**.
- **Meddelandefilter** (som i JTDX): dölj fri text, testmeddelanden och telemetri.
- **Endast LoTW-stationer** och **Dölj stationer som inte använder LoTW**.
- **UDP-filter**: bara CQ och meddelanden till dig går till JTAlert, GridTracker och liknande, aldrig osäkra avkodningar.

# Köra ett QSO

## Dubbelklick och första meddelande

Ett **dubbelklick** på en avkodning förbereder QSO:t. Du kan välja att börja med **Tx1** (signaler och lokator) eller direkt med **rapporten** (Tx2). Med ett **högerklick** på en rad väljer du «Anropa med lokator (Tx1)» eller «Anropa med rapport (Tx2)» bara för det QSO:t.

Med sammansatta eller icke-standard signaler krävs Tx1. I Fox/Hound bestämmer dubbelklicket; med Multi Answer på köar dubbelklicket stationen.

## Automatisk sekvens

- Den fungerar som i WSJT-X, plus JTDX-regeln: om stationen du anropar inte svarar men en station du anropat de senaste 2 minuterna svarar, **följer** den automatiska sekvensen den (rader `W2` i loggen). Gäller inte under Multi Answer med slots.
- Sändningen startar inte om det är för sent: i FT8 inom 4,5 s från periodens början, i FT4 inom 1,8 s. Senare kunde det avkortade meddelandet inte längre avkodas.
- QSO:t loggas som i WSJT-X. Med Multi Answer loggas samma signal inte två gånger inom 10 minuter.

## Eftersökta och DXpeditioner

**Tillbehör › FT8/FT4 › Listor för Eftersökta (WP) och DXpeditioner…**: signaler, prefix (med `*`), DXCC-enheter och lokatorer. Rader som matchar får sin färg. När du loggar ett QSO med en eftersökt station tas den bort ur listan av sig själv.

# Multi Answer

**Multi Answer** (från LZ2HV:s MSHV) svarar flera stationer: en efter en, eller samtidigt i **parallella slots** som WSJT-X:s Fox. Slå på det med **Tillbehör › FT8/FT4 › Multi Answer**; alternativen finns i **Alternativ för Multi Answer…**.

## Kön

Stationer som anropar dig hamnar i en kö, ordnad så här:

1. stationer med **«Svara nu»** (högerklick på en rad);
2. stationer **mitt i ett QSO** (de har redan skickat R+rapport eller RRR till dig);
3. sedan enligt ditt val: nyheter (DXCC, ruta), den längst bort, den starkaste eller ankomstordning.

Redan körda stationer hoppas över. Dubbelklick på en rad = köa den; Ctrl+klick = ta bort den. Klickar du på en station som inte anropade dig börjar QSO:t från Tx1.

## Parallella slots och sammansatta meddelanden

- Med flera slots summeras signalerna med 60 Hz mellanrum, som Fox. Två stationer besvaras samtidigt med det sammansatta meddelandet **SMSG** («C1 RR73; C2 <JAG> rapport»), bara med standardsignaler.
- Sammansatta eller icke-standard signaler skickas inom **< >** som WSJT-X gör.
- Med färre QSO än slots **ropar en ledig slot CQ** (som i MSHV).
- Märken för slots och kö syns i spektrumet.

## Gränser och upplåsning

Utan upplåsning tillåts flera slots bara på HF mer än 4 kHz från standardfrekvenserna. På VHF (≥ 50 MHz), nära standardfrekvenserna och med FT8 Activity finns **1 slot**. Rutan **Lås upp** (som i MSHV-IC8TEM) tar bort dessa gränser: använd den med omdöme.

## Sen fas och Multi Answer

- Ett anrop som den sena fasen hittar inom 3 s, med tom kö, besvaras direkt i samma period.
- Långsamma avkodningar från tidigare perioder **hamnar alltid i kön** till nästa period.
- Multi Answer stoppas bara av Stoppa Tx, TX-vakten eller ett fel. Varje val finns i loggen (rader `MULTI ANSWER`).

# Jakt WP+

**Jakt WP+** (från WSJT-Z-varianterna) letar upp intressanta stationer och anropar dem själv. Slå på den med knappen **Jakt WP+** i QSO-kortet; knappen ⚙ öppnar alternativen.

- **Prioritetskö**: Ctrl+dubbelklick på en rad (▶ n i slutet av raden).
- **Val av nästa**: nytt DXCC, ny ruta eller nytt band, med SNR, LoTW, kontinent («utanför min kontinent») eller «den längst bort»; först de som hör dig på PSK Reporter (📶).
- **Pounce**: upp till 8 anrop till en station, sedan går den vidare; aldrig två gånger samma station på bandet.
- **Auto CQ**, **Auto Answer** (den som svarar på ditt CQ kommer direkt efter kön), växling, QSO-gräns, lyssning utan TX, snabb RR73, stopp vid inaktivitet.

Jakten och Multi Answer **fungerar inte samtidigt**: att slå på den ena stänger av den andra. FT8 Activity stänger också av Jakten. Varje val finns i loggen (rader `CACCIA`).

# FT8 Activity på onsdagar

För kvällen på **ft8activity.it**: **Tillbehör › FT8/FT4 › Wednesday FT8 Activity**.

- När du slår på den, välj **kvällens starttid**: tidigare QSO räknas inte som körda. Loggen ändras inte.
- En enda slot, ingen SMSG. Resultattavlan räknar QSO, multiplikatorer (4-teckens rutor) och poäng.
- När den slås på kontrollerar NBMODES **CALL3.TXT** och startar alla uppdateringar (LoTW, CALL3, saknade lokatorer från G7VRD) med en sammanfattning.
- **Dag och tid** (*Alternativ för FT8 Activity…*): rekommenderat är alltid **onsdag 17:00–21:00 UTC**, vilket också är standard; andra dagar och tider kan väljas, alltid i UTC. Är den på vid start men det i dag inte är den valda dagen, förblir den avstängd den dagen och kommer tillbaka av sig själv nästa gång.
- **ADIF-utdrag att skicka in**: vid sluttiden visas kvällens sammanfattning med frågan «Vill du ha ADIF-utdraget av loggen att skicka in?»; samma fråga är en kryssruta i programmets stängningsruta. Svarar du ja väljer du var det ska sparas (`FT8Activity_<date>_<call>.adi`) och filen öppnas. Med «Stoppa FT8 Activity av sig själv vid sluttiden» stannar även resultattavlan.
- **QSO:ts lokator**: med aktiviteten på kommer den loggade lokatorn från en jämförelse av källorna, i denna ordning: avkodningar, ON4KST-chatten (om du är ansluten), PSK Reporter, DM4X-klustret. En lägre källa kan bara förfina lokatorn med 6 tecken inom samma ruta. Jämförelsen står i den detaljerade loggen (rader «FT8 Activity, locatore»).

# Meteorscatter

## MSK144

- **T/R-period per band**: 30 s på 2 m, 15 s på 6 och 4 m (ställbart). Korta meddelanden **Sh** är av som standard. **F Tol** är på max som standard (500 Hz).
- **Alla pingar**: varje ping med sitt eget SNR, som i MSHV.
- **MSK144-avkodare** (*Avkoda › MSK144-avkodare*): **Automatiskt** (standard) använder WSJT-X och MSHV tillsammans på snabba datorer och bara MSHV på långsamma (2 kärnor eller färre, eller WSJT-X-avkodaren över 35 % av tiden: raden «Decoder MSK144» i loggen); du kan också välja WSJT-X + MSHV, bara WSJT-X eller bara MSHV. Med båda märks raderna **(W)**, **(M)** eller **(WM)** om båda hittar dem. MSHV:s dB räknas om till WSJT-X:s skala.
- **WAV-filer**: med «Spara avkodade» en kort WAV-fil per avkodad ping (0,5 s före och 1,5 s efter), inte hela perioden.
- **ZAP och NB2**: de tar bort fasta bärvågor och korta pulser utan att röra pingarna.
- I MS-sätten **måste AGC vara avstängd**: NBMODES frågar i ett fönster och stänger av den via CAT när det går.

## MS-displayen

I meteorscattersätten öppnas **MS-displayen** (i stället för WSJT-X:s Snabbgraf):

- förstoring av pingen och hela perioden med vattenfall och effektkurva;
- röda linjer vid avkodningarna och en **lista över alla pingar i perioden**, även de som inte avkodats (grå rad med «—»): **dubbelklick** på en ej avkodad ping = avkoda den, högerklick = smalt eller dubbelt fönster;
- under listan **sessionens statistik**: perioder med pingar, hittade och avkodade pingar (%), rader, genomsnittlig och längsta längd, bästa signal;
- **vänsterklick** på en ping = smal avkodning, **högerklick** = bredare avkodning, alltid med största djup;
- rutan **Auto (neuralt nätverk)**: ett litet nätverk känner igen meteorer, flygplan, gnistor och bärvågor och väljer själv vilka zoner som ska avkodas igen, med en bråkdel av CPU:n.

## FSK441, JTMS, ISCAT, JT6M, FSK315 och MSKMS

Dessa sätt använder **MSHV:s avkodare och generatorer** inne i NBMODES, vid mottagning och sändning. Trafiksättet väljs i MS-displayen. Raderna går till Bandaktivitet och ALL.TXT med trafiksättets namn. MSHV-avkodaren visar redan alla pingar.

## Heta punkter

På MS-sättens rader visas **vinklarna för de heta punkterna** A och B (direkt azimut ± δ, AMS-tabell), som i MSHV.

# EME

- **Q65 Pile-up** (*Avkoda › Q65 Pile-up (EME-DXpedition)*): lista över anropare i Q65-kortet, klick = anropa, # = har tagit emot dig, flera FTOL.
- **EME-fönster…** (*Tillbehör › EME*): tabell över VHF+-spots med månens azimut och elevation för dig och för DX-stationen, Dgrd och märket ✓ när månen syns för båda. Dubbelklick = DX-signal.
- **Öppna EME-chatt (emechat.com)**: öppnas i den externa webbläsaren (Edge). Har Edge eller WebView2 problem, använd **Reparera Edge / WebView2…**.
- **EME-brustemperaturer…**: mottagarens brustemperatur per band, som används i beräkningen av Dgrd.

# VHF: tropo, flygplan, chatt och rotor

## Aircraft scatter

**Tillbehör › Aircraft scatter**: från 144 MHz, med DX-stationens lokator, läser NBMODES flygplanens positioner (airplanes.live, OpenSky som reserv) och varnar dig när ett flygplan korsar den gemensamma volymen. Fönstret visar flygplan, höjd (FL och meter), fönstrets början och längd och Dopplern. Alternativen utesluter flygplan under din horisont och de med för hög ankomstvinkel; du kan skicka fönstren till DX-stationen via KST.

## KST-chatt

**Tillbehör › Chat & Cluster › KST-chatt…**: ON4KST-klient i tre paneler (meddelanden, stationer, skrivning), med avstånd och azimut till varje station, en flygplanspunkt (lila = nu, röd = inom 3 minuter) och en grön ruta om stationen är bekräftad på PSK Reporter. Lösenordet finns bara i Windows nyckelring. På 160/80 m används rummet Low Band.

## DX cluster

**Tillbehör › Chat & Cluster › DX cluster…**: fönster med band- och trafiksättsfilter; klick = QSY och DX-signal, dubbelklick = anrop. Från högerklicket på en avkodning kan du skicka en spot till klustret eller till DXSummit (alltid med bekräftelse).

**DM4X-klustret** (dm4x.ddns.net:8500, spots från PSK Reporter): det ansluter av sig självt när PSK Reporter-understrykningen är på, med din signal och «-7». Den som spottar dig stryks genast under med gult, i 30 minuter; lokatorn med 6 tecken som spottaren uppger rättar CALL3.TXT. Anslutningen inväntas i upp till 60 s, nya försök från 60 s och uppåt.

## Vem hör mig och tropo/Es-larm

- **Tillbehör › Fönster › Vem hör mig (PSK Reporter)…**: land, stationer, avstånd, SNR och azimut den senaste halvtimmen.
- **Tropo/Es-larm**: visar dina avkodningar avstånd över 800 km på 2 m eller över 1500 km på 6 m, varnar NBMODES dig med riktning och stationer. Det använder bara dina avkodningar, inget nätverk.

## Rotor

**Verktyg › Rotor (rotctld)…**: med Hamlibs rotctld-server vrider ett dubbelklick på en avkodning antennen mot DX-stationen; en varning säger när DX-stationen är utanför loben. För aircraft scatter finns också PstRotator via UDP (port 12040).

# Satelliter och crossband

**Verktyg › Crossband RX/TX (satelliter, split)...** är till för att ta emot och sända på olika band:

- **QO-100** (FT8/FT4, icke-inverterande);
- **RS-44** (inverterande: upplänken går i LSB);
- **160 m Asien** (split 1840/1908 kHz);
- ett **eget par**.

Så fungerar det:

1. Du behöver **Split-drift «Rigg» eller «Fake It»**: RX och TX går till radion var för sig.
2. Oscillatorerna i transvertrar, konvertrar eller LNB anges i **Inställningar › Frekvenser**: RX-förskjutning på nedlänkbandet, TX-förskjutning på upplänkbandet.
3. Paret är aktivt bara när RX-frekvensen är nära dess frekvens. Under frekvensen visas «⇄ TX … MHz» (orange om sändningen skulle vägras).
4. **Sändning är aldrig automatisk** och vägras om radion inte står på den beräknade TX-frekvensen eller upplänken ligger utanför transpondern.
5. QSO:t loggas så som LoTW vill ha det: upplänk i FREQ/BAND, nedlänk i FREQ_RX/BAND_RX, PROP_MODE SAT och SAT_NAME.

**RX-korrigeringen** kompenserar driften i QO-100-LNB:n: justera den tills fyren hamnar där den ska.

# SDR och bredbandsavlyssning

## SDR-källor

**Fil › SDR-mottagningskälla…** ansluter en SDR i stället för (eller bredvid) radions ljud:

- **SDRplay** (RSP1 och familj) med SDRplay-API:t installerat separat;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** för HDSDR, inklusive IC-7610:s I/Q-utgång med Icoms DLL;
- **RTL-SDR via nätverk (rtl_tcp)**: adress och alternativ i fältet «Fil eller DLL», till exempel `192.168.1.20:1234 gain=30 ppm=-2`; tomt = 127.0.0.1:1234;
- **SDRangel** via REST-API:t.

SDR:er som NBMODES inte styr direkt styrs med SDRangel.

### Dubbel avlyssning

Från samma I/Q-ström kan NBMODES lyssna på **två frekvenser samtidigt** (till exempel MSK144 på 144,360 och FSK441 på 144,370), med två avkodare och två MS-displayer. Det finns fortfarande bara en sändning, från radion.

## HF-bredbandsavlyssning

**Verktyg › HF-bredbandsavlyssning (SDR)…** avkodar många kanaler samtidigt för att hitta var DXpeditionerna kör:

- skriv frekvenserna åtskilda med kommatecken, även med trafiksätt (`14.074, 14.080 FT4, 14.090 FT8+FT4`), eller använd **Fyll** för en kanal var 2,8 kHz över hela det digitala segmentet;
- trafiksätten kan vara FT8, FT4, FT2 eller blandade (FT8+FT4, FT8+FT4+FT2);
- fliken **Hörda DX** framhäver nya DXCC; spots till klustret eller DXSummit kräver alltid bekräftelse; PSK Reporter är valfritt och avstängt;
- ett litet neuralt nätverk tittar på varje kanals spektrum och ger företräde åt dem med signal.

**Hur många kanaler?** På en gammal dator (2 kärnor, 4 GB): högst omkring **8 kanaler FT8 eller FT4, eller 4 FT2, eller 4 FT8+FT4**. På en ny dator: upp till 20 kanaler FT8 eller FT4. Hinner datorn inte med säger statusraden «N perioder överhoppade».

# Logg och nätverkstjänster

- **ADIF-logg**: som i WSJT-X. «Körd tidigare» läses direkt från ADIF-loggen.
- **QRZ Logbook och Club Log**: *Fil › Logg › Logguppladdning (QRZ, Club Log)*. När QSO:t är klart laddas det upp; inloggningsuppgifterna stannar i nyckelringen; misslyckas en uppladdning stannar den i en kö.
- **Alternativ från JTDX** (av som standard): avstånd i QSO-kommentaren, dubbelklick som kopierar signalen, DX Call och Grid tömda vid avslut.
- **Bandschema för FT8**: en tabell över 24 timmar UTC med band för varje timme; bytet sker aldrig under sändning eller QSO.
- **CALL3.TXT och LoTW**: *Fil › Listor och databaser* uppdaterar CALL3.TXT och LoTW-listan, även dagligen, och fyller i saknade lokatorer från G7VRD. Den CALL3.TXT som installeras med programmet innehåller redan de fasta lokatorerna från IC8TEM:s loggar (blocket `// [NBMODES-FISSI]`), vhf.csv och JTDX:s call3; vid första starten av en ny version skrivs din CALL3.TXT om en gång (den föregående finns kvar i CALL3.bak). Dina manuella poster har fortfarande företräde framför allt annat.
- **Ändrade lokatorer**: när en station sänder en annan lokator än CALL3 under minst 3 perioder i 2 olika minuter, uppdaterar NBMODES den. Ett litet nätverk lär sig av verkliga utfall och kan bara bli strängare.

# Kontrollverktyg

## Detaljerad logg

Varje testversion skriver den detaljerade loggen `NBMODES-verbose.log` i datamappen (`%LOCALAPPDATA%\NBMODES-IC8TEM`), med tider i **UTC**. Den innehåller datorns egenskaper, varje avkodning, varje val av den automatiska sekvensen, Multi Answer, Jakten och den sena fasen, varje ändrat alternativ (före → efter) och resursmätningar. Det är det första du ska skicka när något går fel.

## Rapportera ett problem

**Hjälp › Rapportera ett problem…** förbereder en zip med den detaljerade loggen, ALL.TXT och skärmbilder, att skicka till IC8TEM.

## Resurser

**Hjälp › Resurser (RAM och CPU)…** visar varje process RAM och CPU i procent av datorn. Över 30 % (medel över 60 s) utlöses en varning. Samma mätningar finns i loggen (rader `RISORSE`) var 5:e minut.

## Automatiska uppdateringar

**Hjälp › Automatiska uppdateringar…**: NBMODES kontrollerar GitHub var 30:e minut (efter ett nätverksfel försöker den igen efter en timme) och laddar ner den nya versionen tyst. Den installeras bara när stationen är i vila: ingen sändning, Aktivera Tx av och inget fönster öppet på minst 2 minuter. Sedan startar NBMODES om med samma radio.

## Jämförelse av FT8-avkodare

**Visa › Jämförelse av FT8-avkodare…** visar för varje FT8-period varifrån varje avkodning kom:

| Kolumn | Betydelse |
|---|---|
| UTC-datum och tid, band, MHz, trafiksätt | perioden |
| Avkodare | *beta8* (entrådig avkodare) eller *flertrådig* |
| Totalt | alla rader i perioden |
| b8 pass 1, 2, 3 och b8 totalt | de tre passen i FT8-avkodaren i WSJT-X 3.3.0-beta8 |
| SD | SD-avkodaren i den flertrådiga avkodaren |
| superldpc | Decodiums LDPC, när BP och OSD inte räcker |
| BP+OSD | den vanliga LDPC:n i den flertrådiga avkodaren |
| FT8S | FT8S-avkodaren i den flertrådiga avkodaren |
| Övriga | driftkorrigering, NB2, a7, a8 |

Beta8-passen finns bara med den entrådiga avkodaren; SD, superldpc, BP+OSD och FT8S bara med den flertrådiga. Summorna står längst ner i fönstret. Samma data går till filen **NBMODES-decoder-benchmark.csv** (bredvid ALL.TXT, öppnas med Excel eller LibreOffice) och till den detaljerade loggen (rader `BENCHMARK DECODER`). Avkodningar från den sena fasen räknas inte här: de har egna rader `FASE TARDIVA`.

## JTDX parallellt

**Verktyg › Tester och jämförelser › JTDX parallellt (jämförelse)**: öppnar JTDX utan CAT och PTT på samma ljud och jämför avkodningarna period för period. När det stängs återgår allt som det var.

# Vanliga problem

| Symptom | Vad du ska kontrollera |
|---|---|
| Inga avkodningar | Statuskortet: finns ljud? Röd klocka? (NTP-avvikelse över 0,5 s) |
| Sena avkodningar, förlorade perioder | *Avkoda › Datorns kapacitet*: låt minskningen av kandidater stå på Automatisk; stäng andra program; titta på raderna `NBM decode load level` |
| «CAT: saknade svar» | Ett annat program använder samma CAT-port: anslut det till NBMODES rigctld-server |
| Sändningen startar inte | Har TX-vakten löst ut? För sent i perioden (över 4,5 s i FT8)? Crossband aktivt utan split? |
| Band vägrat av radion | Radion har inte det bandet: välj en annan frekvens eller en transverter |
| AP-rader som kommer sent | Det är a priori-filtret: vänta på bekräftelse eller sänk tröskeln i benchmark |
| Fönstret får inte plats på skärmen | *Visa › Huvudfönstrets layout › Automatisk* och, under 1600×900, *Liten skärm* |
| Programmet stängs eller hänger sig | *Hjälp › Rapportera ett problem…* och skicka zip-filen |

# Användbara kortkommandon

| Tangent | Funktion |
|---|---|
| F1 | WSJT-X:s användarhandbok på nätet |
| F2 | Inställningar |
| F3 | Kortkommandon |
| Esc | Stoppa TX |
| Alt+F1…F6 | Aktivera TX och sänd Tx1…Tx6 |
| Ctrl+Skift+P | Kompakt vy |

Hela listan finns i **Hjälp › Kortkommandon** och **Hjälp › Särskilda muskommandon**.

# Tack

NBMODES-IC8TEM är fri programvara (GPL-3.0) av **IC8TEM**, baserad på:

- **WSJT-X** av K1JT, K9AN, G4WJS och WSJT-teamet;
- **JTDX** (färger, filter, automatisk sekvens, översättningar);
- **MSHV** av LZ2HV (Multi Answer, meteorscattersätt, FT8/FT4-avkodare);
- **Decodium** (tredje avkodaren i den sena fasen);
- **WSJT-Z** och dess varianter (Jakt WP+);
- **VU2CPL** (idéer till den gemensamma basen);
- **MadModem** av IZ6NNH (driftkorrigering).

Ett särskilt tack till **betatestarna**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Ermanno, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG

och till alla radioamatörer som provar testversionerna och skickar sina loggar.
