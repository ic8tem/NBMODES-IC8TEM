---
title: "NBMODES-IC8TEM — Brugervejledning"
subtitle: "Version 1.19.0 · januar 2027"
lang: da
toc-title: "Indhold"
---

# Hvad NBMODES er

NBMODES-IC8TEM er et program til amatørradioens digitale modes. Det bygger på **WSJT-X 3.3.0-beta8** (K1JT og WSJT-holdet) og beholder alle dets modes og dekodere. Det tilføjer funktioner fra **JTDX** og **MSHV** (LZ2HV) og andre, der er skrevet specielt til VHF, meteorscatter, EME og DX på HF.

Programmet er lavet **også til gamle pc'er**: Windows 7, 4 GB RAM og 2 kerner er nok. Hver tung funktion tilpasser sig pc'ens ydeevne, og forbruget af RAM og CPU ses i **Hjælp › Ressourcer (RAM og CPU)…**.

Kort sagt får du i forhold til WSJT-X:

- et nyt hovedvindue med en kommandokolonne til højre og automatiske layouts til små skærme;
- den **sene fase** i FT8/FT4, som læser hver periode igen med andre dekodere og redder de svageste signaler;
- **Multi Answer** fra MSHV (flere QSO'er på én gang, sammensatte beskeder) og **Jagt W&P+**;
- meteorscatter-modes fra MSHV (FSK441, JTMS, ISCAT, JT6M) og en **MS-visning** til pings;
- KST-chat, DX cluster, aircraft scatter, EME-vindue, rotor, varsler om tropo/Es-åbninger;
- SDR-kilder (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) og **bredbåndslytning** på HF;
- **a priori-filteret**, som holder tvivlsomme AP-dekodninger tilbage, til de er bekræftet;
- automatiske opdateringer med bekræftelse, en detaljeret log og en knap til at rapportere problemer.

Vejledningen åbnes også inde i programmet: **Hjælp › NBMODES-manual…** viser et vindue med klikbar indholdsfortegnelse, søgning (Ctrl+F) og knappen **Åbn PDF** til udskrift.

> **Om navnene.** I vejledningen er kommandoerne skrevet, som de vises på dansk: *Menu › Undermenu › Punkt*. På et andet sprog ændres navnene, men placeringen er den samme. Fra 1.11.0 er der én enkelt menu, **☰**, i alle visninger (også **Ctrl+Shift+M**): *Fil › …* betyder *☰ › Fil › …*.

# Nyt i 1.19.0

## Dekodning

- **MSK144:** MSHV-dekoderen arbejder nu også i MSK144, ved siden af den fra WSJT-X. Også nyt: hjælp fra de to kendte kaldesignaler (mærket «a2»), søgning efter det svage signal under det kraftige og dybere fejlretning. Alt lægges oven i det, der blev dekodet før.
- **FSK441:** en hel «(N)»-linje med de to rigtige kaldesignaler fører QSO'en videre. Linjer uden noget genkendeligt er grå. **Ulæste: N** gemmer de sidste 20 pings, der ikke blev læst: ét klik prøver igen.
- **FT8, flere svage signaler:** flere gennemløb i den sene fase, de tungeste kun på hurtige pc'er. Signaler på grænsen er grå med «?»: de starter intet automatisk svar og går ikke til PSK Reporter.
- **FT8, dB som WSJT-X:** rapporterne til kraftige stationer er højere end før.
- **FT4:** ét gennemløb mere til svage signaler og mindre arbejde for pc'en. Den følsomme motor er altid slået til, og der er intet at vælge.
- **QO-100 og satellitter:** med **Drift-genopretning** slået til hentes FT8-signaler, der glider i frekvens, frem igen fra 144 MHz og op. Slået fra som standard, kun til hurtige pc'er.
- **Q65:** du kan se, hvor mange perioder der er lagt sammen. I EME kommer der en advarsel 10, 3 og 1 minut før det fælles månevindue slutter.
- **Hvor sikker en linje er:** hold musen stille over en FT8- eller FT4-linje, og værktøjstippet siger «sikker», «god» eller «på grænsen».

## Sikkerhed under udsendelse

- **PTT-vagt** (Windows): et lille separat program slipper PTT, hvis NBMODES går ned eller tvinges til at lukke.
- **TX uden operatøren:** stopper efter det antal minutter, du vælger. Slået fra som standard, i Indstillinger › Generel.
- **Dekoder, der ikke genstarter:** NBMODES bliver åbent, stopper TX og prøver igen efter 5, 15 og 60 sekunder. I MSK144 kan du fortsætte med at sende.
- **Multi Answer** er altid slået fra, når NBMODES starter.
- **Lukning under en QSO:** du kan vælge **Luk når QSO er slut**.
- **Hound:** hvor mange minutter der kaldes, vælges i Indstillinger.

## Vinduer

- **Menuen altid synlig** (IK0NHT, Pierluigi): feltet, der skjulte den, er væk.
- **Kørte stationer overstreget i alle beskeder** (IZ8EDJ, Oreste), ikke kun i CQ og 73.
- **Advarslen «kalder dig»** (IZ0BTV, Simone): med «CQ: Ingen» bliver den på skærmen, så længe nogen kalder dig. Er der flere advarsler, vises de på skift.
- **To temaer med høj kontrast**, sort og hvidt, og mørke temaer, der er lettere at læse.
- **Ctrl og musehjulet** ændrer dekodningernes størrelse. Skiftende linjebaggrund findes i menuen Vis.
- **Dobbelt lytning** (IK0NHT): «[S]» markerer de linjer, som kun SDR'en har hørt. Bredbåndslytning dækker nu også 160 og 80 meter.

## Log, netværk og filer

- **eQSL, QRZ og Club Log:** uden netværk venter QSO'erne og sendes af sig selv senere. **Ikke sendt** i Log-vinduet fortæller, hvilke der mangler og hvorfor. Efter en rettelse spørger NBMODES, om QSO'en skal sendes igen.
- **Adgangskoden til eQSL** ligger i systemets nøglering, ikke længere i klar tekst. Går du tilbage til en ældre version, skal du skrive den igen.
- **Amerikanske stater pr. bånd:** en tabel over kørte og bekræftede stater, i Log-vinduets menu.
- **JTAlert og GridTracker** får også de linjer, som filtrene skjuler. Et andet program kan ikke længere lukke NBMODES.
- **KiwiSDR:** det, den hører, går ikke længere til PSK Reporter eller LiveCQ.
- **Gemte WAV-filer:** højst 5 GB, eller den størrelse du vælger. Første gang kommer der en advarsel tre dage før, noget slettes.
- **De sidste 10 minutters lyd** kan dekodes igen. Slået fra som standard.
- **Beskadigede indstillinger:** NBMODES lægger selv kopien fra en tidligere dag tilbage og siger det til dig.
- **WSJT-X-konfigurationer** kan importeres som fulde profiler.

## Lettere

- MSHV-motorerne optager 71-78 MB mindre hukommelse, og loggen skrives meget sjældnere til disken.

Disse funktioner er testet på en pc, endnu ikke i luften. Hvis du bruger dem, så fortæl os, hvordan det gik.

# Nyt i 1.18.0

## QSO'er og dekodning

- **Multi Answer, TX der blev ved med at være slukket** (IZ0BTV, Simone): NBMODES går nu selv tilbage til CQ, også når den anden station ikke får din RR73 og gentager rapporten. Loggen fortæller, hvorfor TX blev slukket. RR73 sendes straks igen, også når «CQ:» er slået fra.
- **Multi Answer med flere slots** (IW0QOX, Andrea): stationer, der allerede har afsluttet QSO'en, får 73, ikke endnu en RR73.
- **Tvivlsom lokator:** i FT8 og FT4 viser et «⚠»-mærke en lokator, der ligger langt fra kaldesignalets land. Linjen bliver, men den tæller ikke som et nyt felt.
- **Kaldesignal og lokator uden CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» vises ikke længere som Japan; landet følger kaldesignalet.
- **Dobbeltklik på 73 fra et sammensat kaldesignal** (IZ7NLJ): på en linje som «IU5SEY/7 \<E21EIC\> 73» kaldes nu E21EIC. Før blev den forrige DX stående og fik 73.
- **MSK144:** et ekstra forsøg på pings, hvor signalets fase flytter sig. Det lægges oven i den tidligere dekoder uden at ændre den.
- **FSK441, anden dekoder (N):** nu slået til som standard, og én gang også for dem, der opdaterer. Slår du den fra, forbliver den slået fra.
- **FT8, færre forkerte rapporter:** dem, dekoderen tog med fra den forrige periode, er væk.
- **Hound-advarsel:** en besked siger til, hvis Hound eller SuperHound er slået til på den normale FT8-kaldefrekvens.

## Vinduer

- **Vinduer, der tilpasser sig bedre:** samme størrelse giver altid samme udseende, og knapperne bliver smallere i stedet for at gå ud over kanten.
- **De samme kommandoer i alle visninger.** Dem, der hører til én mode, vises kun i den mode.
- **Tæller for QSO'er og felter** for den mode, der bruges.
- **Log-vinduet sorteret efter dato og tid** (IC8FAX).
- **Farve på alle linjer** (IK3BNO, Emiliano): slået til som standard, og én gang også for dem der opdaterer.
- **Vandfald med skalaen øverst** (IC8AIK, Mario): valgfrit, i knappen for linjer og tid i spektret.
- **Mørke temaer:** den grønne farve for «allerede kørt» er mørkere, og teksten kan læses.
- **Mindre kaldesignaler mellem < >** (IZ7NLJ): et valg i menuen Vis, slået fra som standard. Lange linjer fylder mindre, og landet er lettere at læse.
- **Frekvenslisten** (IZ7NLJ): i Indstillinger › Generel vælger du skrifttype og justering. Siden Frekvenser har tre indre faner og filtrene Bånd og Mode og kan læses selv på 1024x768.
- **JTDX-visning** (IZ7NLJ): bjælken mellem de to dekodningsvinduer kan trækkes længere til højre.

## Radio og SDR

- **Klik på moden** (IK0NHT, Pierluigi): sætter radioen tilbage i datamode, hvis et andet program har efterladt den i LSB eller CW.
- **IC-7610 som SDR** (IK0XBX): ét punkt, «IC-7610 (automatisk)», finder selv den rigtige vej.
- **KiwiSDR og SDR på netværk:** indsæt adressen på websiden; de senest brugte modtagere og favoritterne gemmes.
- **MAP65 og QMAP med flere modtagere:** RTL-SDR, Airspy, HackRF, SoapySDR og HPSDR, også med to antenner. Linrad virker som før. De følger radioen, også når SDR'en sidder på dens MF-udgang.
- **Bredbånd i faner** (IK0NHT): HF og 50 MHz, VHF med transverter, MAP65 og QMAP, hver med sine egne kanaler.
- **MSKMAP, eksperimentelt:** et separat program, der dekoder MSK144 over hele SDR'ens bredde. Dobbeltklik på en station, og NBMODES skifter dertil med kaldesignalet udfyldt; TX slår du selv til.
- **Profiler** (DK5EW): kaldesignal og lokator er allerede udfyldt, og en knap laver profilen til en anden radio. **Lav om til en profil for én radio…** giver en profil, der kun ændrede kaldesignalet, sin egen radio og lyd.

## Netværk og log

- **LiveCQ af N6NU:** du kan sende dine dekodninger og læse andres. Slået fra som standard.
- **DX cluster** (IC8FAX): valgfri skrifttype, indstillinger i samme vindue, automatisk spot af hver QSO (slået fra som standard).
- **LoTW** (DD0VF, Steffen): en slutdato efter eget valg, og valgmulighederne kan også åbnes fra Filtre.
- **QRZ og Club Log** (IU8MHG, Gianni): mellemrum, der kopieres med nøglen, fjernes, og nøglen kan skrives igen fra menuen.
- **Import af QSO'er fra Log4OM og CQRLOG:** frekvens, dag og tid er rigtige. Har du allerede importeret fra CQRLOG eller en anden SQLite-log, så slet de QSO'er før en ny import, ellers står de dobbelt.
- **Mere præcis amerikansk stat:** når et felt dækker flere stater, bruges lokatoren fra CALL3, og staten skrives også i loggen. **Udfyld manglende amerikanske stater…** i Log-vinduets menu udfylder de gamle QSO'er: den viser tallene og spørger først.
- **Gemte WAV-filer** også kun i **1 dag**: Fil › Gem › Behold gemte WAV-filer.

## Lettere

- Den timelige lagring af CALL3.TXT går fra cirka 3,5 til 0,3 sekunder. Kommandopanelet måles ikke længere op igen ved hver start og slutning på TX. Uden for FT8 og FT4 frigøres der cirka 50 MB.

Disse funktioner er testet på en pc, endnu ikke i luften. Hvis du bruger dem, så fortæl os, hvordan det gik.

# Nyt i 1.11.0

1.11.0 rydder op i brugerfladen (én ☰-menu i alle visninger, de samme kommandoer i alle visninger, værktøjstip i menuerne), henter fremhævningen fra JTDX og en langt mere komplet import af indstillingerne, gør de automatiske opdateringer og oprydningen i de gemte filer sikre og tilføjer rotoren på hot spots, KiwiSDR og SpyServer samt tekstvinduer til clusteret og flyene. Så længe en ny funktion er slået fra, er dekodninger, filer og skærm som før.

## Sådan går du over til 1.11.0 (læs dette først)

- **Har du 1.9.0 eller 1.10.0, skal du installere 1.11.0 eller nyere én gang i hånden.** De versioner kan ikke se den nye opdateringspakke (`.nbmpkg2`). Hent installationsprogrammet på NBMODES-IC8TEM's udgivelsesside på GitHub: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) til 64-bit Windows, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) til 32-bit Windows, altså samme type, som du havde. Installer det oven på den gamle version: indstillinger og log bliver.
- **Derefter kommer opdateringerne automatisk, med bekræftelse**: NBMODES henter og kontrollerer selv den nye version, spørger så **Install now?** (Installer nu?) og installerer kun, når stationen er i ro (se «Automatiske opdateringer» i kapitlet **Kontrolværktøjer**).
- Det nye pakkenavn beskytter dem, der bruger 32-bit-versionen: før risikerede de at få 64-bit-pakken, og så startede NBMODES ikke længere.

## Én ☰-menu og værktøjstip i menuerne

- **Én menu i alle visninger.** I normal visning og JTDX-visning har den blå bjælke øverst kun **☰ Menu** (ordene Fil, Vis, Dekod… står der ikke længere); i kompakt visning og MSHV-visning er der den sædvanlige knap **☰**. **Ctrl+Shift+M** åbner den i alle visninger. Øverst står **Automation** (automatisering) med Multi Answer, Jagt W&P+, Wait and Pounce, Svar på CQ, DXpedition Fox/Hound, Locatorer og DXCC; nedenunder som før Fil, Vis, Dekod, Tilbehør, Værktøjer, Profiler og Hjælp. Punkterne i Automation findes stadig også i Tilbehør. I denne vejledning betyder «Fil › …» «☰ › Fil › …». Tastaturgenvejene er de samme.
- **Menu tooltips** (værktøjstip i menuerne): holder du musen stille over et menupunkt, ser du, hvad det gør, om det får dig til at sende, og hvorfor det er gråt. Du slår dem fra med **☰ › Vis › Menu tooltips** (slået til som standard).
- I vinduer med faner bliver fanernes navne ikke længere skåret af.

## Visningerne: de samme kommandoer overalt

- **En kommando er den samme i alle visninger**: **Auto Sekv**, **Kun CQ**, **F Tol**, **Tx CQ** og **Hold Tx Frekv** (i JTDX-visning hedder den **Tx/Rx Split**) virker ens i alle visninger, og kopierne er grå, når den rigtige kommando er grå. Viser en visning ikke en kommando, der er slået til, siger den det: **⚠ Active, not shown here: …** (aktiv, vises ikke her: …).
- **Profil, Mode og Bånd i den blå bjælke**: **profilvælgeren** med profilens navn (med «+» til at oprette en ny profil) står i den blå bjælke øverst, lige efter titlen og før ☰ Menu. Er den blå bjælke for smal (vinduer under cirka 900 pixel), giver profilvælgeren plads til en knap med profilens navn nederst i vinduet; i kompakt visning og MSHV-visning står knappen i den nederste strimmel. Rækkerne Mode og Bånd kan skjules med **Vis › Show the Mode and Band rows** (vis rækkerne Mode og Bånd) eller med **Indstillinger › Diverse › Mode and Band rows:** (rækkerne Mode og Bånd), med værdierne **Automatisk**, **Always shown** (altid vist) og **Always hidden** (altid skjult). Med **Automatisk** (standard) skjules de, når vinduet er smallere end 1100 pixel; når de er skjult, vises rullelisterne **Mode** og **Bånd** i den blå bjælke, med de samme modes og bånd som knapperne.
- **Normal visning i små vinduer**: under cirka 1440×900 foldes Status-kolonnen sammen til en knap **Status**; under 1100 pixel bliver dekodningsvinduerne bredere.
- **Kompakt visning**: med Multi Answer slået fra er der feltet **Commands** (kommandoer) med kortets kommandoer, og under knapperne altid **Vol RX**, **Vol TX** og **Hold Tx Frekv**.
- **JTDX-visning**: skillelinjen mellem dekodningerne og den højre del kan flyttes og bliver gemt; Fox-kortet vises helt ved 1024×768.
- **JTDX-visning med tre kolonner**: på 15"-skærme (1366×768, 1280×720) står Båndaktivitet, Rx frekvens og kommandoerne side om side. **JTDX view, two columns** (JTDX-visning, to kolonner) er det andet valg i **☰ › Vis › Hovedvinduets layout**: dekodningerne side om side i fuld bredde og kommandoerne i en strimmel nedenunder. Op til 1366 pixel er Multi Answer-kortet mere kompakt.
- **Maksimeret vindue ved første start**: første gang åbner hovedvinduet maksimeret; derefter åbner det igen, som det var, da det blev lukket.
- **MSHV-visning**: når pladsen er knap, giver spektret sig først, så dekodninger og kommandoer forbliver hele; ved skift til MSK144 hopper kommandoerne ikke længere ud af deres plads.
- **Smallere spektrum**: på 4:3-skærme går vandfaldet ned til 0–3000 Hz på 1024 pixel, overskriften ombrydes, og der er feltet **Scale** (skala) som i JTDX.
- **Lydspektrum fra 0 til 3000 Hz** som standard: første gang spektret åbnes, viser det 0–3000 Hz, og **Start** er altid synlig i overskriften. **Dekodningen** når dog altid mindst op til 4000 Hz: signaler over 3000 Hz dekodes, selv om du ikke ser dem i spektret.
- **MS-visning i et separat vindue**, en tredjedel mindre, med samme tekststørrelse.
- **Hjulet først efter et klik**: Vol RX, Vol TX, AGC og niveau ændres kun med musehjulet efter et klik på skyderen, så du ikke ændrer dem ved en fejl, når musen kører hen over dem.

Se kapitlet **Hovedvinduet**.

## Fox, Hound, SuperFox og SuperHound i alle visninger

Undermenuen **DXpedition (Fox/Hound)** i **☰ › Automation** og i **☰ › Dekod › Mode** har ét markeret valg (Fra, Hound, SuperHound, Fox, SuperFox) plus «Automatisk Hound, når en Fox høres» og «Genkend SuperFox i normal FT8»; en rød knap viser tilstanden. Med Fox eller SuperFox slås Multi Answer fra og kommer tilbage med normal FT8. Når du forlader FT8, slår Fox og Hound sig selv fra, sammen med Aktiver Tx.

## Filtre, Bypass, fremhævning og røde linjer

- **Knappen Bypass** i overskriften på Båndaktivitet, i alle visninger: den viser alt et øjeblik; den er aldrig slået til samtidig med Filtre og CQ/73.
- **Den samme lytteblok i alle visninger**: Dybde, NB2, ZAP, AGCc, Filtre, Bypass, CQ/73 og **More…** (mere…), og menuen **☰ › Dekod** er ordnet i de samme grupper (**Signal cleaning** (signalrensning), **Lines to show** (linjer, der vises), Meteor scatter). Ingen indstilling er fjernet.
- **Highlight callsigns, grids and countries** (fremhæv kaldesignaler, locatorer og lande) som i JTDX: de linjer, du leder efter, med kursive versaler i den farve, du vælger, uden at noget skjules. I JTDX-visning fremhæver de tre rækker «kaldesignaler / locatorer / lande» nu i stedet for at skjule.
- **Den, der kalder dig, er altid rød**: rød baggrund og sort tekst i alle visninger og vinduer.
- **Filterfelter uden længdegrænse**, og det korte landenavn virker også i DXCC-filtrene («Germany»).
- «Kun CQ/73» filtrerer også i SWL-visningen og på de bekræftede AP-linjer.

Se kapitlet **Farver, meddelelser og filtre**.

## Mere komplet import fra JTDX

**☰ › Fil › Importer indstillinger fra WSJT-X / JTDX / MSHV…** henter nu fra JTDX begge farvesæt (lyst og mørkt), beskedfiltrene, Ønskede-listerne, alarmerne og locatoren på op til 8 tegn; med TCI-lyd slår den også TX-lyd via TCI til. Den henter også de ønskede lande (også WAE-enhederne), JTDX-filtrene, der skjuler kaldesignaler eller lande (hvis de var slået til i JTDX), **Hide partially transmitted messages** (skjul delvist sendte beskeder) og antallet af FT8-gennemløb. Adgangskoder og tokens tages aldrig med. Se kapitlet **Installation og første start**.

## Dekodning

- **Sammensatte kaldesignaler**: en ekstra hukommelse i den flertrådede FT8-dekoder, slået til som standard, finder flere linjer med sammensatte kaldesignaler eller «< >».
- **JTDX rc9-frontend** og **WSJT-X b8 i tillæg**: to eksperimentelle indstillinger i FT8-dekoderen, slået fra som standard.
- **MSK144**: et ping dekodes kun én gang, ingen dobbelte linjer.
- **Opslag af locator** (knappen **Slå op**, Ctrl+L, dobbeltklik) også ud over én million linjer i CALL3.TXT: før blev kaldesignalerne efter OM6KDD ikke fundet.
- **Dekodning mindst op til 4000 Hz**: også den sene fase og den anden SDR-kanal, som før stoppede ved 3200 Hz.
- **Tx CQ gråt med det samme**, når kaldesignalet bliver sammensat, også når Indstillinger lukkes, og når underprofilen skifter; CQ-frekvensen kan kun skrives ind med **Tx CQ** slået til.
- **To NBMODES åbne**: den sene fases dekodninger blandes ikke længere mellem de to kopier.

## Radio og CAT

- **TX på samme frekvens som DX'en**: det nye felt **Allow TX on the same frequency as the DX** (tillad TX på samme frekvens som DX'en) i boksen **Opførsel** under *Indstillinger › Generel* er **slået til som standard**, også for dem, der opdaterer. I FT8 og FT4 er WSJT-X' anti-QRM-stop væk: kalder du DX'en på dens egen frekvens, og den svarer en anden, fortsætter udsendelsen. Stoppet bliver i Fox/Hound, i contests, med Jagt W&P+ og med Multi Answer. Vil du have WSJT-X' og JTDX' opførsel, så fjern fluebenet. Ønsket af IK0NHT.
- **Tænd og sluk radioen** fra programmet, som i JTDX: **☰ › Værktøjer › Radio power** (radio tænd/sluk) og to felter i **Indstillinger › Radio**.
- **Split «Fake It»**: en VFO B, der er tilbage fra en anden brug, bliver ikke længere til sendefrekvensen; sendefrekvensen kontrolleres før PTT.
- **Uden CAT** starter programmet igen fra den senest brugte frekvens.
- **ALC**: grænsen for Vol TX står fast og falder ikke længere med radioer, der kun sender ALC som 0 eller 100 %.
- **Dobbeltklik på et spot med Aktiver Tx slået til**: båndet skifter, og Aktiver Tx slås fra, så den gamle besked ikke går ud på det nye bånd.
- På Linux er rullelisten med lydkort en almindelig liste med rullebjælke.
- **Radioer på TCI**: holder SDR-programmet (ExpertSDR, Thetis…) op med at svare, mens forbindelsen stadig er åben, eller kommer RX-lyden ikke længere frem, opdager NBMODES det, siger det i statuslinjen og genforbinder selv hvert 5. sekund; den sender ikke, før forbindelsen er tilbage.
- **Et andet NBMODES på samme radio**: styrer et andet NBMODES allerede den samme radio (samme COM-port eller samme TCI), starter den anden kopi **uden CAT, kun lytning**: den modtager lyden, styrer ikke radioen og sender ikke. Indstillingerne ændres ikke.
- **CAT hænger i driveren**: svarer radioen ikke i 45 sekunder, fortæller en advarsel, hvad du skal gøre (tag USB-kablet ud i nogle sekunder); NBMODES genforbinder selv. Linket **Detaljer** i den røde boks viser de sidste Hamlib-beskeder, og Hamlib-fejlen skrives i én sætning.
- **Kopi, der hænger ved start**: er en kopi af NBMODES blevet hængende under lukningen, kan du ved start lukke den og starte normalt.
- **Uret rettes af sig selv**: går pc'ens ur for hurtigt eller for langsomt, måler NBMODES det med NTP-serveren (eller, hvis ingen server svarer, med dekodningernes gennemsnitlige DT) og retter op til 3 sekunder for modtagelse og udsendelse, uden at røre Windows-uret. Se «Ur og periode» i kapitlet **Hovedvinduet**.

## Log

- Efter hver logget QSO skriver statuslinjen «QSO with … logged (bånd mode)» (QSO med … logget).
- RX-frekvensen i loggen beregnes med RX-lyden, og der er feltet **TX Frequency** (TX-frekvens) i vinduet **Log QSO**: idéer fra PA1HD til QO-100.
- Logvinduet opdateres efter hver QSO.

## SDR, bredbåndslytning, cluster og fly

- **KiwiSDR** (I/Q og lyd) og **SpyServer**: netværksmodtagere, kun modtagelse.
- Fanen **DX alerts** (DX-varsler) i HF-bredbåndslytning: én række for hver DX, der skal kaldes, med de bånd og modes, hvor den høres.
- **Dobbelt lytning SDR + radio** med korrekte tællere og en bremse for fjerne modtagere.
- **ExtIO med samme arkitektur som programmet**: 64-bit NBMODES (x64) indlæser 64-bit ExtIO-DLL'er, 32-bit NBMODES (x86) indlæser 32-bit ExtIO-DLL'er (næsten alle dem, der er lavet til HDSDR). En DLL med forkert arkitektur giver en klar besked: installer den NBMODES, der har samme arkitektur som DLL'en.
- Vinduet **Telnet cluster** (Telnet-cluster) med serverens tekst og vinduet **Aircraft data** (flydata) med hver udveksling med airplanes.live, VHF e Superiori og OpenSky.
- Anden kanal og brede kanaler i en separat tråd: cirka en fjerdedel mindre CPU med fire kanaler eller flere.

## Rotoren og vinduet «Station»

- **☰ › Værktøjer › Station (rotator, power, SWR)…** (station: rotor, effekt, SWR): rotor (knapperne Turn, Stop, To DX, Long path) og radioens effektmåler i ét vindue.
- **Rotor på hot spots A/B** i meteorscatter-modes, med den side, der blev valgt ved skeddets start.

## Makroer som i MSHV

Makroerne Tx1–Tx7 som i MSHV, også til MSK144, FT8, FT4, Q65 og JT65, findes på fanen **Tx-makroer** i Indstillinger; **☰ › Værktøjer › MS macros (as MSHV)…** (MS-makroer som i MSHV) åbner den fane. Standardmakroerne giver de samme beskeder som før.

## Hukommelse på pc'er med lidt RAM

- **Vandfald og grafikkort**: med nogle grafikkort blev vandfaldet, som GPU'en tegner, ved med at tage hukommelse. Nu opdager NBMODES det, flytter tegningen over på processoren og siger det i statuslinjen. Med **☰ › Vis › Udseende › Tegning af vandfald og spektrum › Automatisk (GPU hvis egnet)** prøver den GPU'en igen efter 7 dage; med **Altid med GPU'en** bliver den på GPU'en.
- **Panelernes historik**: på pc'er med 4 GB RAM eller mindre beholder dekodningspanelerne de sidste 1000 linjer (2000 til og med 1.13; i 32-bit-versionen med mere end 4 GB er det 2000), så hukommelsen ikke vokser i lange sessioner.
- **Hurtigere CALL3.TXT**: den læses på en brøkdel af et sekund, den sene fase holder ikke en ekstra kopi af den i hukommelsen, og filen gemmes højst én gang i timen og ved lukning.

## Lukning, hæng og logge

- **Ingen hæng mere ved lukning**: der ventes højst 10 sekunder på radioen, og CALL3.TXT skrives i baggrunden; NBMODES lukker, selv om radioen eller en forbindelse ikke svarer.
- **Advarsel ved hæng**: står NBMODES frosset i 60 sekunder, siger et vindue «NBMODES is not responding» (NBMODES svarer ikke) det og lægger en zip-fil til support på skrivebordet, som du sender til IC8TEM. Du kan vælge **Wait** (vent) eller **Luk**.
- **«Preparing the callsign list…»** (forbereder listen over kaldesignaler…): denne linje vises i statuslinjen, mens NBMODES læser listen over kaldesignaler igen, så det ikke ser ud, som om programmet er frosset.
- **Detaljerede logge**: de sidste 30 dage gemmes, derefter slettes de af sig selv.

## Sikrere opdateringer og gemte filer

- **Opdateringer med bekræftelse**: kun officielle versioner, intet token at oprette, aldrig under udsendelse, én enkelt hentet kopi, en sikkerhedskopi før installationen og tilbagevenden til den forrige version, hvis noget går galt.
- **Oprydning i gemte filer**: «Fjern gemte filer efter 30 dage» og «Behold gemte WAV-filer» sletter kun filerne med de navne, programmet giver dem; før slettede den første alt gammelt i mappen.
- **Søgning efter opdateringer højst én gang om dagen** (til og med 1.12): NBMODES spørger ikke GitHub ved hver start; **Tjek nu** tjekker altid med det samme.
- **Startskærm**: har du sat flueben i **Do not show this again** (vis ikke dette igen), vises den igen én gang ved hver ny version; nu tager feltet altid imod klikket.

## Sidste tilføjelser i 1.11.0

- **På pc'er, der ikke kan følge med** (punkt 490): Den første dekodning går op til 3000 Hz i stedet for 4000, derefter nedsættes antal gennemløb og følsomhed; når pc'en igen har plads, går den af sig selv tilbage til 4000 Hz. Se afsnittet **Langsomme pc'er: færre kandidater**.
- **JTDX-visning** (punkt 500): Under **Slå op** og **Tilføj** kan du læse DX'ens azimut og afstand (**Az** og **km**; i MS-modes også **HOT** og **El**), som i JTDX. Knapperne Tx1–Tx6 kan læses med et smalt vindue, og det frigjorte vindue **Status and decoding** (Status og dekodning) åbner ved siden af hovedvinduet.
- **Kompakt visning: «Hvem hører mig»** (punkt 503): Med Multi Answer slået fra viser kortet **Hvem hører mig** de seneste stationer, der har hørt dig ifølge PSK Reporter (kaldesignal, dB, afstand, minutter siden); «nyeste/fjerneste» ændrer rækkefølgen, og ⧉ åbner den fulde liste, som også findes under **Vinduer › Stationer, der hører mig (PSK Reporter)**.
- **Ingen røde og blå fremhævninger** (punkt 502): De røde (DX'ens kaldesignal) og blå (DX'ens locator) fremhævninger, der stammede fra WSJT-X Improved, er fjernet i alle visninger; de to felter er væk fra Indstillinger.
- **Multi Answer** (punkt 499): En station fra køen, der aldrig svarer, forlades efter 3 kald; en, der allerede har svaret, følger indstillingen «Forsøg pr. slot, før det forlades». Kalder den igen, kommer den tilbage i køen. Skifter du bånd med radioens knap, stopper Multi Answer og Jagt W&P+.
- **FT-847** (punkt 504): Sæt flueben i **Læs og vis PWR samt SWR** (Indstillinger › Radio), og sæt radioens METER-tast på PO: Under TX viser NBMODES effekten som JTDX (vejledende watt). Effekten på FT-847 kan ikke indstilles via CAT: I stedet for skyderen **Effekt** står teksten «Effekt: på radioen».
- **CAT-port** (punkt 499): Forsvinder COM-porten til CAT, forbinder NBMODES sig selv igen, når den kommer tilbage (TX forbliver slået fra). En forkert mode på radioen rettes af NBMODES (punkt 497). **Test CAT** i en kopi, der kun lytter, forbliver rød («Radioen er allerede i brug») (punkt 491).
- **Hjælp og første start** (punkt 491): **Hjælp › Vis startskærmen igen**; ved første start af en ny version vises, kun én gang, et lille vindue med nyhederne og knappen **Åbn manualen**; den anden MS-visning har sine egne indstillinger; JTDX-importen henter også tænd/sluk af radioen (RigPower); support-zip-filen hedder `NBMODES-support-…zip`.
- **Hænger under udsendelse** (punkt 494): Hænger NBMODES i mere end 15 sekunder under udsendelse, frigiver det selv PTT og lyd og slår **Aktiver Tx** fra: Udsendelsen starter først igen, når du slår den til igen.
- **Disk** (punkt 494): De detaljerede logge overskrider ikke 200 MB i alt; med under 500 MB fri plads på disken sletter NBMODES de gemte WAV-filer, der er ældre end en dag (aldrig dem fra den seneste dag).
- **Lyd og standby** (punkt 495): Står lyden stille, kommer der en advarsel efter 5 sekunder og et nyt forsøg; efter standby slår NBMODES **Aktiver Tx** fra og forbinder radio og lyd igen (en rettelse af uret er ikke standby); er UDP-porten allerede optaget, tilbyder et vindue nye porte eller leder efter andre.
- **Selvreparation** (punkt 496): En dekoder, der lukker, starter igen af sig selv; en låst ADIF-log: reservefil og nyt forsøg; vinduer uden for skærmen kommer tilbage på skærmen. Sætter antivirusprogrammet dekoderen eller en af dens DLL'er i karantæne, lukker NBMODES ikke: En advarsel siger, hvilken fil der mangler, og hvordan du får den tilbage (eller geninstallerer), med knappen **Prøv igen**; så længe den mangler, minder en fast rød tekst dig om det, og et klik på den åbner advarslen igen.
- **Hukommelse, ALL.TXT, dubletter, .ini** (punkt 497 og 499): 32-bit-versionen med lidt hukommelse frigør noget og advarer én gang; ALL.TXT er én fil pr. måned; en dublet-QSO logges alligevel med en advarsel; en beskadiget .ini med indstillinger erstattes af sig selv med sikkerhedskopien.
- **Tests (`--test-mode`)** (punkt 492): NBMODES henter intet fra internettet (CALL3, LoTW, cty.dat, Hamlib, eksempler, DXpedition-kalender). Lærte locatorer går til `CALL3-in-attesa.txt` og til CALL3.TXT ved lukning; en CALL3.TXT med dobbelte blokke til sidst rydder op i sig selv uden at miste punkter; manuelle, faste og cluster-punkter ændrer sig ikke længere med spots.

### Sådan bruger du JTAlert med NBMODES-IC8TEM

JTAlert kender endnu ikke NBMODES-IC8TEM ved navn: Ved start leder det efter WSJT-X (`wsjtx.exe`) og tager UDP-porten fra dets indstillinger. Start derfor WSJT-X én gang, før NBMODES.

1. Notér i WSJT-X under Indstillinger › Reporting adressen og porten for «UDP Server» (som regel `127.0.0.1` og `2237`); lad «Accept UDP requests» være slået til.
2. Skriv i NBMODES, på samme fane, **den samme adresse og den samme port**, med «Accept UDP requests» og «Identify as WSJT-X over UDP» slået til. Luk NBMODES.
3. Start WSJT-X og derefter JTAlert; vent, til det har tilsluttet sig.
4. Luk WSJT-X; **lad JTAlert køre**.
5. Åbn NBMODES: Efter få sekunder får JTAlert dekodninger, alarmer og loggede QSO'er, og et dobbeltklik på et kaldesignal i JTAlert besvarer det i NBMODES.

Kør aldrig WSJT-X og NBMODES sammen på den samme UDP-port eller den samme radio. Porten skal være den samme i begge, og JTAlert læser den kun ved start: Ændrer du den, så luk alt og start forfra. Genstarter du JTAlert, så gentag trin 3–5. Lad «Identify as WSJT-X over UDP» være slået til. Med `--rig-name` bruger du det samme navn til begge. JTAlert 2.100 og nyere kører ikke på Windows 7 eller 8.

## Tak for denne version

Tak til ophavsmændene til idéerne bag filtrene **NB2** (NR0V, LZ2HV, DL2FW) og **ZAP** (K1JT og WSJT Development Group), til PA1HD for idéerne til QO-100 og til testerne, der har prøvet denne version: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY og de andre. Testerne står også i kapitlet **Tak**.

# Nyt i 1.5.0

- **MSHV-visning** (*Vis › Hovedvinduets layout › MSHV-visning*): et enkelt vindue som MSHV, med MS-visningen indeni (nuværende og forrige periode, Tone/Contrast, 2D/1D, D1/D2, Speed, Start og Band, Save 1/Save 2, ZAP, NB2) og Båndaktivitet og Rx frekvens side om side. Med den samme menu går du tilbage til normal eller kompakt visning.
- **Icom LAN**: ny radio «Icom LAN» i *Indstillinger › Radio*: CAT, PTT og 48 kHz-lyd over netværkskablet, uden lydkort eller USB-kabel; bruger og adgangskode i systemets nøglering, modellen genkendes automatisk. *Endnu ikke testet med en rigtig radio.*
- **Ét samlet Filtre-vindue**: WSJT-X' fane Filtre er nu en del af NBMODES' Filtre-vindue; nøgleord og kaldesignaler, der skal skjules, står i ét felt.
- **Meteorscatter**: «Hurtig graf» hedder nu *Vis › Meteorscatter-visning*; visningen forstørrer ikke længere det valgte ping, har en skyder «Niveau for hvid linje» (±20 dB) og intet panel «Ping-dekodninger». I MSK144/FSK441 står der «TX 1st/odd» / «TX 2nd/even» på TX-knappen. Dekodningen af et klik på visningen kører for sig og fryser ikke længere vinduet.
- **MSK144**: hvert ping går straks til både WSJT-X' og MSHV's dekoder og vises straks i Båndaktivitet; i meteorscatter-modes fjerner intet filter linjer; «Automatisk» bruger altid begge dekodere.
- **Ny KST-chat**: rum i en rulleliste, filtre efter afstand, «Til mig», «Kun QRV i moden», «Skjul kørte»; beskeder i en kompakt tabel og knapper til DX-kaldesignal, Sked?, QRV her, rotor, aircraft scatter.
- **Dekodninger som i JTDX 2.2.160**: standardfarver hentet fra JTDX; på CQ/73-linjer stopper baggrunden ved prikken; på farvede linjer er teksten sort på lyse baggrunde og hvid på mørke, også efter skift af tema. Når en periode ikke viser nogen linje, bliver dens grå linje ikke stående: den næste periodes linje erstatter den.
- **Menuer**: «FT8 Activity» uden dagen; «FT8 AGC-kompensation» lige under «Reducer falske dekodninger»; begge benchmarks i *Værktøjer › Test og sammenligninger*; oversatte temanavne.
- **Detaljeret log**: filen beholder kun den sidste dag, resten går til arkivet (*Fil › Detaljeret log*).
- **EME og testbænk**: Doppler sammenlignet med MSHV-IC8TEM og med en uafhængig beregning (NBMODES har ret op til 10 GHz); Q65-60D og Echo testet med simulerede signaler; sammenligning af LDPC(128,90) og LDPC(174,91) i `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: kun x86_64-pakken er tilbage.

# Nyt i 1.4.1 og 1.4.2

- **Dekodninger i JTDX-stil**: positiv og negativ DT står i den samme kolonne; tegnet med LoTW-prikken kommer lige efter periodens grå linje; derefter landet og a priori-mærket (a1…a9, (L)). Noget nyt (DXCC, locatorfelt, præfiks, kaldesignal) farver baggrunden på hele linjen, med fed skrift.
- **Kompakt visning**: frekvens, ur og «TX 00/30» kun i den øverste strimmel; de seks store knapper i et 2×3-gitter; smalle Tx1–Tx6 med Vol RX, AGC, Vol TX og niveau i en kolonne til højre for dem; en knap **Filtre** ved siden af «TX 00/30» (klik = filtre til/fra, grøn = til; højreklik = filtervinduet).
- **Normal visning**: når der ikke er plads ved siden af de store knapper, kommer lydstyrkerne i en kolonne til højre for Tx1–Tx6. Mindre store knapper (10 pt) og smallere sidemargener.
- **Temaet «Malva»** (lyslilla) i *Vis › Tema*.
- **FT8 som i JTDX 2.2.160**: AGC-kompensation (*Dekod › FT8 AGC-kompensation*, slået fra som standard: slå den kun til, når radioens AGC er slået til) og automatisk centrering af DT.
- **Multi Answer**: med flere RR73 end slots logges kun de QSO'er, hvis RR73 faktisk kommer i luften.
- **CALL3.TXT**: én enkelt fil med 1.324.009 kaldesignaler (hentede kilder, faste locatorer fra IC8TEM's logge, vhf.csv, JTDX' call3) og **DM4X**-clusteret, som retter de locatorer, stationerne selv angiver.
- **FT8 Activity**: dag og tid i UTC, ADIF-uddrag til indsendelse ved aftenens slutning eller ved lukning, locator ud fra en sammenligning af flere kilder (se kapitlet FT8 Activity).
- **Bredbåndslytning**: feltet Frekvenser accepterer også «7.074.000», «14074 kHz», «28.074FT4» og siger, hvad det ikke forstod.
- **EME**: Tx Shift op til ±999,999 MHz i trin på 1 kHz, med den reelle TX-frekvens.
- **Linux**: pakker til Arch Linux ARM (aarch64) og Arch/Manjaro/EndeavourOS (x86_64), installationsprogram (`sudo pacman -U …`) eller arkiv til brug uden installation (`./nbmodes.sh`).

# Installation og første start

## Installation

1. Kør installationsprogrammet `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (64-bit Windows) eller `…-windows-x86-setup.exe` (32-bit Windows) og følg trinene. NBMODES installeres ved siden af WSJT-X og JTDX uden at røre dem: mapper, indstillinger og logge holdes adskilt. Har du 1.9.0 eller 1.10.0, så læs «Sådan går du over til 1.11.0».
2. Installationsprogrammet indeholder ikke SDRplay-API'et eller Icoms DLL til ExtIO: har du brug for dem, så hent dem på producenternes websteder.
3. Ved første start kører den **automatiske godkendelsestest**: den kontrollerer lyd, CAT, dekoderen på test-WAV-filer, mapper og netværk og skriver resultatet i den detaljerede log (linjer `COLLAUDO`). Den sender aldrig.

## Startskærmen og hovedvinduet ved første start

Mens NBMODES starter, vises **startskærmen**. Sætter du flueben i **Do not show this again** (vis ikke dette igen), ser du den ikke mere, men fra 1.11.0 vises den igen **én gang ved hver ny version**. Ved første start åbner hovedvinduet **maksimeret**; derefter åbner det igen, som det var, da det blev lukket.

## Guidet første start

Ved første start foreslår et vindue trin for trin at:

- **importere indstillingerne** fra WSJT-X, JTDX eller MSHV (**Fil › Importer indstillinger fra WSJT-X / JTDX / MSHV…**). De andre programmers filer bliver kun læst: du ser en forhåndsvisning, og indstillingerne træder i kraft, når du trykker OK. Fra JTDX kommer også farverne (lyse og mørke), beskedfiltrene, Ønskede-listerne, alarmerne og locatoren på op til 8 tegn, de ønskede lande (også WAE-enhederne, som IT9 Sicilien), JTDX-filtrene, der skjuler kaldesignaler eller lande (kun hvis de var slået til i JTDX: kaldesignalerne kommer på ignorerlisten, landene i DXCC-filtrene), **Hide partially transmitted messages** (skjul delvist sendte beskeder) og antallet af FT8-gennemløb; adgangskoder og tokens tages aldrig med;
- **importere loggen** fra QLog, Log4OM, CQRLOG eller fra en ADIF-fil (**Fil › Log › Importer QSO'er**). Den oprindelige log røres aldrig;
- kontrollere **kaldesignal, locator og lydkort**. Mangler lydkortet, siger en advarsel det med det samme.

For at gøre det hele om fra begyndelsen bruger du **Fil › Guidet omkonfiguration…**, som går de samme trin igennem.

## Stationsprofiler

Bruger du flere radioer eller stationer, er hver WSJT-X-konfiguration en **profil**. Menuen **☰ › Profiler** viser dem: den aktive er markeret, de andre aktiveres med et klik (radio, lyd og alle profilens indstillinger skiftes samtidig).

**Underprofiler pr. kaldesignal** er noget andet: de ændrer kun kaldesignal og locator (for eksempel IC8TEM hjemme og IC8TEM/P portabel), og dekodningerne bliver. I normal visning og JTDX-visning vælger du dem med **profilvælgeren** i den blå bjælke øverst, lige efter titlen: dens menu viser profilerne (den aktive er markeret) med **New profile…** (ny profil…), **Edit this profile…** (rediger denne profil…) og **Delete this profile…** (slet denne profil…), og **«+»** ved siden af opretter en ny. Er den blå bjælke for smal (vindue under cirka 900 pixel), giver profilvælgeren plads til en knap med profilens navn nederst i vinduet; i kompakt visning og MSHV-visning står knappen i den nederste strimmel. Skiftet afvises, mens du sender eller har en halvt færdig QSO.

# Hovedvinduet

## Vinduets dele

- **Båndaktivitet** (til venstre): alle dekodninger i perioden.
- **Rx frekvens**: linjerne på din modtagefrekvens og i den igangværende QSO.
- **Kommandokortet**: beskederne Tx1–Tx6, frekvens, ur, store knapper (Aktiver Tx, Afbryd Tx, Monitor, Tune), lydstyrke RX og TX.
- **Højre kolonne**: de sammenfoldelige kort **Status**, **Køer og lister**, **Dekod**, FT8 Activity og Filtre. Træk i strimlen ved kanten for at gøre den bredere eller smallere; dobbeltklik for at vende tilbage til automatisk bredde.
- **Knapper for modes og bånd**: øverst eller til højre i en kolonne (**Vis › Bånd og modes til højre**). Med **Vis › Knapper for modes og bånd…** vælger du, hvilke knapper der vises. Er der ikke plads til rækkerne, eller er **Vis › Show the Mode and Band rows** (vis rækkerne Mode og Bånd) slået fra, bliver **Mode** og **Bånd** til rullelister i den blå bjælke øverst (*Indstillinger › Diverse › Mode and Band rows:* Automatisk / Always shown / Always hidden; Automatisk skjuler rækkerne, når vinduet er smallere end 1100 pixel).
- **Spektrum**: som standard viser det 0–3000 Hz; dekodningen når stadig mindst op til 4000 Hz (også den sene fase og den anden SDR-kanal; den nedre grænse følger **Start**).

## Automatisk layout og små skærme

**Vis › Hovedvinduets layout** har tre valg:

- **Automatisk**: NBMODES vælger layout efter vinduets bredde og højde;
- **Båndaktivitet i fuld højde**: dekodninger til venstre i fuld højde, kommandoer til højre;
- **Klassisk**: WSJT-X' layout.

I samme menu, afsnittet «Vis», vælger du visningen: **Normal visning**, **Kompakt visning**, **MSHV-visning** eller **JTDX-visning**. Fra 1.11.0 er kommandoerne de samme i alle visninger; en kommando, der er slået til, men ikke vises i visningen, står som **⚠ Active, not shown here: …** (aktiv, vises ikke her: …).

**JTDX-visning** er som i JTDX: Båndaktivitet til venstre i fuld højde, kommandoerne over og under Rx frekvens, med smalle knapper. Fra 1.12.0 findes formerne med tre og to kolonner ikke længere.

Hvis det valgte layout ikke kan være i vinduet, bruger NBMODES det nærmeste, der kan, og skriver det i loggen (linjen «Disposizione finestra»).

### Kompakt visning (to NBMODES side om side)

**Vis › Kompakt visning** (Ctrl+Shift+P) er til at have to NBMODES ved siden af hinanden på en 1920×1080-skærm, for eksempel én pr. radio. I stedet for menulinjen og knapperne er der en enkelt linje:

- **☰** åbner menuen, den samme som i alle visninger (også med Ctrl+Shift+M), med **Automation** øverst;
- **instansens navn** (det, der blev givet med `-r`, for eksempel `nbmodes.exe -r "IC-9700"`) i sin farve; farven er også linjens øverste kant og ændres med **Vis › Instansens farve…**;
- rullelisterne **Bånd** og **Mode**, derefter frekvens, UTC-tid, TX-periode, lydniveau og CAT-status.

Båndaktiviteten fylder hele højden til venstre; til højre er der Rx frekvens, kommandokortet og under det **Multi Answer** (slået fra: et lille kort med **Slå til**); med Multi Answer slået fra er der feltet **Commands** (kommandoer) med kortets kommandoer, og under knapperne altid **Vol RX**, **Vol TX** og **Hold Tx Frekv**. Kortene Status, Køer og lister og Dekod, signaturforklaringen og knapperne forsvinder. I WSPR bliver kortkolonnen. Tryk Ctrl+Shift+P igen for at vende tilbage til det fulde vindue.

På skærme mindre end 1600×900 har **Indstillinger › Generel › Skærm** punktet **Lille skærm**: smallere knapper og felter og skrifttypen MS Shell Dlg 2 i 8 punkter. Med **Automatisk** bestemmer programmet ved start.

## Statuskortet

Kortet **Status** viser i et gitter: radio og CAT, TX, effekt og SWR, igangværende aktivitet, seneste udsendelse, Doppler, netværk, lyd, forbrug af RAM og CPU. Hvis radioen ikke svarer, hvis lyden mangler i mere end 10 sekunder, eller hvis CAT mister svar, vises advarslen her og ikke i et pop op-vindue.

## Ur og periode

- Det store **UTC-ur** viser pc'ens tid. Afvigelsen fra NTP-serveren («NTP +0.03 s», som standard `pool.ntp.org`, ændres med højre knap) står i strimlen nederst til højre og bliver rød over ±0,5 s.
- **Automatisk korrektion af uret** (fra 1.11.0): NBMODES måler uret med NTP-serveren (eller, hvis ingen server har svaret i mere end 30 minutter, med den gennemsnitlige DT for FT8/FT4-dekodningerne) og **retter det af sig selv** op til ±3 s, ét trin pr. periode, aldrig mens du sender eller tuner. Den forskyder kun sine egne perioder (modtagelse, udsendelse, dekodningernes UTC-tid); Windows-uret røres ikke. Korrektionen gemmes ikke. Et lille vindue øverst til højre i hovedvinduet advarer uden at blokere noget, for eksempel «⚠ Uret er 0.72 s foran (NTP)», med knapperne **Correct … s** (korriger) og **Remove correction** (fjern korrektion) og feltet **Korriger automatisk**. Afviger uret mere end 3 s, beder den dig rette Windows-tiden (*Indstillinger › Dato og klokkeslæt › Synkroniser nu*).
- **Højreklik på NTP-afvigelsen** i den nederste strimmel: **Korriger automatisk** (slået til som standard; er det slået fra, advarer NBMODES kun), **Remove correction (… s)** (fjern korrektion) og **NTP-server...** for at vælge en anden server.
- **Periodebjælken** er grøn i din periode, grå under modtagelse og rød under udsendelse.
- Feltet **TX 15/45** (eller 00/30) fortæller, i hvilken halvdel af minuttet du sender.

## Frekvens: klik og hjul

På frekvensen (QRG) kan du:

- **venstreklikke på et ciffer** for at sænke det og **højreklikke** for at hæve det, som i JTDX;
- bruge musens **hjul** uden at klikke: over et ciffer ændres det ciffer, ellers flyttes ±1 kHz. Frekvensen sendes til radioen 150 ms efter sidste trin. Under udsendelse gør hjulet ingenting.

# Indstillinger

Åbn dem med **Fil › Indstillinger...** eller **F2**. Åbner du dem under modtagelse, venter åbningen til periodens slutning: du mister ingen dekodninger. På små skærme bliver vinduet inden for skærmen, og hver side kan rulles.

> **Hjulet på felter.** Et talfelt eller en rulleliste skifter værdi med hjulet **først efter et klik i feltet**. Uden klik ruller hjulet siden: intet ændres ved en fejl.

## Radio (CAT)

- Vælg radio, port og hastighed som i WSJT-X. Til SDR-radioer findes **TCI** (ExpertSDR, SunSDR og kompatible), med RX- og TX-lyd via TCI uden genstart.
- **CAT-søgning**: ved du ikke, hvilke indstillinger du skal bruge, prøver den automatiske søgning port, hastighed, handshake og RTS. Den sender aldrig. Den starter også fra radioens fejlvindue.
- **Split**: «Radio» eller «Fake It». Slår ExpertSDR split til af sig selv, slår NBMODES det fra igen.
- **Transverter-forskydninger**: i **Indstillinger › Frekvenser**, for hvert bånd, med separate RX- og TX-forskydninger (kolonnen *Offset TX*; tom = som RX).
- Hvis et bånd **afvises af radioen** (for eksempel 144 MHz på en ren HF-radio), vises en advarsel med det samme, og frekvensen kan stadig ændres.
- **Enkeltstående CI-V-fejl** (IC-7300 og lignende): Hamlib prøver tre gange, før styringen lukkes. Råd: *CI-V Transceive* slået fra og intet andet program på den samme CI-V-port.
- **Radio power** (radio tænd/sluk): **☰ › Værktøjer › Radio power** tænder og slukker radioen, som i JTDX (to felter i *Indstillinger › Radio*).
- Med split **Fake It** bliver en VFO B, der er tilbage fra en anden brug, ikke længere taget som sendefrekvens.
- **Radioen svarer ikke** (fra 1.11.0): den røde boks «Fejl i radiostyring» har linkene **Indstillinger**, **Find CAT-indstillinger…** og **Detaljer** (de sidste Hamlib-beskeder). Har radioen ikke svaret i 45 sekunder (forbindelsen hænger i driveren til dens port), beder en advarsel dig tage radioens USB-kabel ud i nogle sekunder (eller slukke og tænde radioen); NBMODES genforbinder selv hvert 5. sekund, efter det første minut hvert 30. sekund, og udsendelsen forbliver slået fra, indtil du slår den til igen.
- **TCI** (fra 1.11.0): holder SDR-programmet op med at svare, mens forbindelsen stadig er åben, beder NBMODES om RX-lyden igen efter 10 sekunder og lukker efter 20 sekunder uden livstegn forbindelsen og genforbinder selv hvert 5. sekund, aldrig mens du sender. Boksen «TCI connection lost» (TCI-forbindelse mistet) siger det; intet sendes, før forbindelsen er tilbage.
- **Lukning og kopi, der hænger**: ved lukning venter NBMODES højst 10 sekunder på radioen. Hænger en tidligere kopi stadig ved næste start, lukker knappen **Close the stuck copy and start normally** (luk kopien, der hænger, og start normalt) den.

### Flere programmer på den samme radio

NBMODES tilbyder en **rigctld-server** (127.0.0.1:4532) og en **TCI-server** (ws://127.0.0.1:41001) til andre programmer: **Værktøjer › Servere til andre programmer**. Det er bedre end en portdeler: ser NBMODES svar beregnet til et andet program på sin CAT-port, fortæller den det i statuskortet («CAT: manglende svar»).

**To NBMODES på samme radio: kun lytning** (fra 1.11.0). Åbner du et andet NBMODES med den samme radio (samme COM-port, eller samme TCI-adresse, port og modtager), vises boksen «Radio already in use» (radioen er allerede i brug), og den anden kopi starter **uden CAT, kun lytning**: den modtager lyden (med TCI-lyd ikke engang det), styrer ikke radioen og sender ikke; Aktiver Tx, Tune og CQ er grå. Dine indstillinger ændres ikke: vil du styre radioen derfra, så luk det andet NBMODES og genstart dette. Det gælder ikke rigctld, Omni-Rig, DX Lab, HRD og FLRig, som allerede deler radioen; RX1 og RX2 på samme TCI-radio blokerer ikke hinanden.

## Lyd

Som i WSJT-X. Derudover har statuskortet en indikator for indgangsniveauet og advarer, når lyden mangler. Lydstyrkerne **Vol RX** og **Vol TX** er i rækken med de store knapper; dB-værdien kan skrives i hånden. **Vol RX**, **Vol TX**, AGC og niveau ændres kun med musehjulet efter et klik på skyderen.

## Generel: automatisk sekvens

- **TX-vagthund**: minutters udsendelse uden indgreb, hvorefter udsendelsen stoppes. Den samme værdi findes også i hovedvinduet.
- **Gentagelser uden svar** og **derefter CQ**: efter hvor mange udsendelser af den samme besked uden svar den automatiske sekvens giver op (4 som standard, 0 = aldrig). Med *derefter CQ* slået fra (standard) stopper udsendelsen (Aktiver Tx slås fra, DX-kaldesignalet bliver); med *derefter CQ* slået til ryddes DX'en, og programmet går tilbage til CQ. Gælder med *Auto Sekv* slået til, ikke med Multi Answer, Fox/Hound og contests.
- **Allow TX on the same frequency as the DX** (tillad TX på samme frekvens som DX'en; boksen **Opførsel**, slået til som standard): i FT8/FT4, hvis du kalder DX'en på dens frekvens, og den svarer en anden, fortsætter udsendelsen. Slået fra: udsendelsen stopper, som i WSJT-X og JTDX. Fox/Hound, contests, Jagt W&P+ og Multi Answer beholder stoppet.
- **MS: opgiv efter**: i tilfældige QSO'er via meteorscatter (MSK144, FSK441, JTMS, ISCAT, JT6M), med Auto slået til, efter hvor mange minutter uden et ping fra stationen, du kalder, programmet går tilbage til CQ (10 som standard, 0 = aldrig).
- **Filtrering af loggen** (under stationsdataene): «Brug det aktuelle kaldesignal» og «Filtrer loggen fra dato/tid». De sørger for, at kun de rigtige QSO'er tæller som «allerede kørt».

## Log og LoTW

LoTW-brugere: et kaldesignal tæller som LoTW-bruger, hvis det har uploadet for mindre end N dage siden **eller** efter en valgt dato. LoTW-mærket i slutningen af linjen slås til i **Vis › Udseende**.

# Dekodning

## FT8 og FT4 i tre trin

NBMODES dekoder hver FT8-periode på tre tidspunkter:

1. **tidlige dekodninger** ved cirka 11,8 og 13,5 s, for at se stærke signaler med det samme;
2. **endelig dekodning** ved cirka 14,7 s, den der styrer den automatiske sekvens;
3. **sen fase** (*Dekod › FT8/FT4 sen fase*): i den næste periode, i en separat proces, læses den samme lyd igen af beta8-dekoderen og af MSHV. Linjer fundet på denne måde har **(L)** i kolonnen med anmærkninger og går gennem et filter mod falske dekodninger (format, ALLCALL7/CALL3, kaldesignaler hørt inden for den seneste time).

Den sene fase er **automatisk**: den slår sig fra, hvis den endelige dekodning kommer for sent, eller pc'en er ved sin grænse, og slår sig til igen, når alt er til tiden. Linjerne `FASE TARDIVA` i loggen fortæller, hvad den har gjort. I test gav den omkring 4 % flere linjer i FT8.

Sene linjer kan klikkes som de andre. Er en sen linje et svar til dig og kommer **inden for 3 sekunder** fra periodens start (1,8 s i FT4), svarer Multi Answer med det samme i denne periode.

## Langsomme pc'er: færre kandidater

Kan dekodningen ikke følge med, letter NBMODES den i trin (**Dekod › PC'ens ydeevne**):

1. først skæres FT8-kandidaterne ned til 60 %, 40 % og 25 %, uden at miste linjer;
2. derefter sænkes følsomhed og cyklusser, kun hvis det stadig er nødvendigt.

Med **Reduktion af kandidater (FT8): Automatisk** klarer den det hele selv; du kan også låse den eller slå den fra. Linjerne `NBM decode load level` i loggen viser, hvilket trin du er på.

## Drift (fra 144 MHz)

På VHF og højere bånd, når DX'en (eller et signal nær din RX-frekvens) ikke bliver dekodet, søger NBMODES efter en **lineær drift** på op til ±5 Hz/s (kan indstilles fra ±2 til ±6 på fanen Dekod), retter den og prøver igen. Linjer, der reddes på denne måde, ender med **d**. MadModem-metoden af IZ6NNH.

## A priori-dekodninger (AP) og a priori-filteret

A priori-dekodninger (mærket a1…a9, q1…q3) er de svageste, men også de mest udsatte for fejl. **A priori-filteret** (**Vis › A priori-benchmark**):

- holder AP-dekodninger svagere end tærsklen (som standard −22 dB) tilbage og skriver dem kun i ALL.TXT;
- viser dem med mærket **[PSK]**, når afsenderen har været aktiv på PSK Reporter inden for de seneste 5 minutter, eller **[BIS]**, når den samme besked kommer igen i en senere periode;
- **viser altid med det samme** beskeder til dig fra den station, du har QSO med.

Fra 50 MHz og op er filteret slået fra som standard (feltet «Også fra 50 MHz»). Benchmark-vinduet viser statistik og lader dig vise tilbageholdte linjer i hånden (mærket **[MAN]**, sendes aldrig til den automatiske sekvens) eller stole på en afsender i sessionen.

### Sådan virker det, trin for trin

En FT8- eller FT4-besked har 77 bit: 29 til det første kaldesignal, 29 til det andet og 19 til resten (rapport, lokator, RR73 og beskedtype). Senderen tilføjer 14 kontrolbit og 83 korrektionsbit: 174 i alt. Dekoderen arbejder sådan:

1. Først prøver den uden hjælp. Lykkes det, kommer linjen uden mærke.
2. Hvis ikke, antager den en del af beskeden, for eksempel de to kaldesignaler, som om den var modtaget perfekt, og leder kun efter resten.
3. Den kontrollerer resultatet: det skal passe med signalet og med de 14 kontrolbit. Ellers kommer der intet. Kontrollen kan dog tage fejl: tilfældigt slipper ét af 16.384 forsøg igennem, og der er mange forsøg. Derfra kommer de falske linjer.
4. Består den kontrollen, kommer linjen med mærket for den brugte hjælp.

| AP | Antagne bit | Bit at læse |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | ingen: den kontrollerer kun, om beskeden er der |

Ifølge WSJT-X' forfattere giver AP op til 4 dB, med lidt flere falske dekodninger. **a7** og **a8** arbejder anderledes: de sammenligner signalet med en liste af hele beskeder og beholder den, der ligner mest.

### Hvilken hjælp den prøver på hvert tidspunkt i QSO'en

Det afhænger af den valgte besked (Tx1…Tx6), for den fortæller dekoderen, hvilket svar du kan vente:

| Valgt besked | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 og a6 kræver DX-kaldesignalet i sit felt. a7, a8 og a9 har egne regler, som står i tabellen over mærker.

### Når AP ikke kan hjælpe

- **DX-feltet er tomt eller forkert.** Tomt: a3…a6 prøves ikke. Forkert: dekoderen leder efter den forkerte station, og en falsk linje ville bære netop det kaldesignal. Ryd feltet, når QSO'en er slut.
- **Langt fra din frekvens.** a3…a6 søges kun nær din RX-frekvens (i FT8 også TX): har DX flyttet sig, så flyt med.
- **Aktiver AP er slået fra**, eller sammensatte kaldesignaler: med WSJT-X-dekoderen prøves noget af hjælpen ikke.

### Sådan bedømmer du en AP-linje

Se på den **læste** del, ikke den antagne: i «IC8TEM K1ABC R-15 a3» har dekoderen kun læst «R-15». Stol på den, hvis stationen var der i forvejen med lignende frekvens og DT, og hvis beskeden er den, du venter på det sted i QSO'en. Vær i tvivl ved et kaldesignal, du aldrig har hørt, en lokator, der ikke passer til landet, eller en mærkelig DT. Vent en periode mere, hvis du tvivler: en ægte besked gentages som regel, en falsk næsten aldrig.

### Hvad hvert mærke betyder

Mærket fortæller, **hvad dekoderen har taget for givet**: den del af beskeden har den ikke læst fra signalet, den har antaget den. Resten (de «???») har den virkelig læst. Jo flere dele der tages for givet, jo flere svage signaler kommer frem, men jo lettere bliver linjen forkert.

I FT8 arbejder to dekodere: den **flertrådede** (standard, kommer fra JTDX) og den fra **WSJT-X** (med den flertrådede slået fra). De leder efter de samme ting, med nogle forskelle, der står i tabellen. I eksemplerne er du IC8TEM, og i feltet DX Call står K1ABC (locator FN42).

| Mærke | Hvad det tager for givet | Hvornår det vises | Hvor meget du kan stole på det, eksempel |
|---|---|---|---|
| **a1** | «CQ ??? ???»: kun at det er et CQ (i contests «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | når du kalder CQ eller ikke er i QSO, og efter dit 73; med den flertrådede også når du kalder en DX eller sender rapporten til DX'en | ret meget: kaldesignal og locator er læst fra signalet; tjek et kaldesignal, du aldrig har hørt. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: dit kaldesignal først | med den flertrådede kun i de 2 minutter efter en af dine udsendelser; med WSJT-X når du kalder CQ, kalder en DX, sender rapporten eller 73 | ret meget: nogen kalder dig, men den kaldende stations kaldesignal er læst fra et svagt signal: tjek det. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: dit kaldesignal og DX'ens | under QSO'en, med et normalt kaldesignal (uden mærkelige `/`) i feltet DX Call, kun tæt på din RX- eller TX-frekvens: inden for 5 Hz på HF, 15 Hz på 6 og 4 m, 50 Hz fra 144 MHz og op (med WSJT-X altid 50 Hz) | god: kun rapporten, R'et eller locatoren mangler at blive læst. `IC8TEM K1ABC R-15 a3` |
| **a4** | hele beskeden «IC8TEM K1ABC RRR» | efter du har sendt R og rapport (Tx3) eller RRR/RR73 (Tx4), i samme afstand fra RX eller TX som a3 | dekoderen tjekker kun, at den besked er der: som regel rigtig, men på et meget svagt signal kan den være falsk. `IC8TEM K1ABC RRR a4` |
| **a5** | hele beskeden «IC8TEM K1ABC 73» | som a4 | som a4. `IC8TEM K1ABC 73 a5` |
| **a6** | hele beskeden «IC8TEM K1ABC RR73» | som a4 | som a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | de to kaldesignaler fra en linje dekodet 30 s før (samme periode, lige eller ulige), på samme frekvens og med samme DT. Dekoderen prøver alle mulige fortsættelser (rapport, R og rapport, RRR, RR73, 73, locator) og beholder den tydeligste; var linjen før et CQ, prøver den kun det samme CQ. Gælder alle stationer, ikke kun din QSO | kun FT8. Som regel fra den sene fase (MSHV-dekoderen), som «a7 (L)», også med AP slået fra; i hoveddekoderen kun med den flertrådede slået fra, med AP slået til og ikke i Fox/Hound | middel: er stationen holdt op eller har den skiftet frekvens, kan det være et «spøgelse» af linjen før. For a priori-filteret bekræfter en a7 ikke en anden a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | en liste over hele beskeder mellem dig og DX'en: «IC8TEM K1ABC» alene eller med rapport (fra −30 til +30), R og rapport, RRR, RR73, 73 eller locator, og «CQ K1ABC FN42» | kun FT8, kun på din RX-frekvens (±5 Hz), med DX'ens kaldesignal **og** locator i felterne, AP slået til, ikke i Fox/Hound, og kun hvis der i den periode ikke er kommet nogen linje inden for 3 Hz fra din RX-frekvens | dekoderen vælger den besked på listen, der ligner signalet mest. Hjælper med at afslutte en svær QSO; med «?» er den ikke ret sikker. `IC8TEM K1ABC R-18 a8` |
| **a9** | de andre hjælpemidler i den flertrådede dekoder: CQ fra den DX, du følger, med locator («CQ K1ABC FN42»), DX'ens RR73 og 73 til hvem som helst («??? K1ABC RR73»), også med et sammensat kaldesignal; de forventede beskeder i din QSO tæt på din RX-frekvens; hjælpemidlerne i Hound. Også linjerne fra bredbåndslytning (MSHV) med en AP-type fra 9 og op | FT8, flertrådet dekoder | den mindst sikre: tjek den altid, før du svarer. `W1XYZ K1ABC RR73 a9` |
| **aN d** | som aN (for eksempel «a3 d»): linje reddet med drift og fundet med den a priori-hjælp | FT8, drift-redning (fra 144 MHz), med AP slået til | som koden aN; a priori-filteret holder den tilbage som de andre AP-linjer. `IC8TEM K1ABC -15 a3 d` |

I Q65 begynder mærket med **q**:

| Mærke | Hvad det tager for givet | Hvor meget du kan stole på det, eksempel |
|---|---|---|
| **q0** | intet: normal dekodning, ikke a priori | som en linje uden mærke. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | som a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | som a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???» eller en liste over hele beskeder mellem dig og DX'en, som a8 | som a3 eller a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», efter du har sendt R og rapport | som a4 (sjælden) |
| **q5** | listen fra q3, hvor der også søges efter signalets drift | som a8 (sjælden) |

Cifret efter Q65-mærket tæller de perioder, der er lagt sammen med gennemsnittet («q32» = q3 over 2 perioder). «#» til sidst betyder, at stationen (i Q65 pile-up-tilstand) melder, at den har modtaget den sidste udsendelse fra sin modstation. A priori-filteret behandler q1…q5 som a1…a9; q0 ikke.

Andre tegn i samme kolonne:

- **?** efter beskeden, grå tekst: AP-dekodning af lav kvalitet (eller i FT4 fundet af den følsomme motor, som altid er slået til siden 1.19.0). En a8 får det, når ligheden med den valgte besked er ringe. En a7 har det aldrig.
- **(L)**: linjen kommer fra den sene fase; det kan stå efter et mærke («a7 (L)»). Alene er det ikke en a priori-hjælp.
- **d**: linje reddet med drift (se «Drift (fra 144 MHz)»). Er den fundet med en a priori-hjælp, står koden foran «d» («a3 d», se tabellen), og a priori-filteret holder den tilbage som de andre AP-linjer.

I de andre modes: **FT4** har kun a1, a2, a3 og a6 (a3 og a6 kun inden for 50 Hz fra din RX-frekvens, ingen AP i Fox/Hound); **FST4** har a1, a2, a3 og a6; **JT65** med AP har «aN», med et ciffer mere, når den bruger gennemsnit. I Hound og i contests ændres indholdet af a1…a6 lidt (for eksempel a1 = «CQ TEST ???»), og den flertrådede dekoder markerer i Hound de fleste af sine AP-dekodninger med a9.

## Støj og forstyrrelser

- **NB2** (FT8, «med og uden»): et gennemløb med støjbegrænseren og et uden.
- **AGC −60 dB**: tillader radioen ikke at ændre AGC via CAT, findes en RX-dæmpning i software, der kan indstilles pr. bånd.

# Farver, meddelelser og filtre

## Linjernes farver

Farverne følger JTDX: **farven gælder altid hele linjen**.

- **Teksten** viser beskedtypen: CQ i sort, beskeder til dig i rødt og fed, linjer fra din DX med andre i gråt.
- **Baggrunden** viser, hvad der er nyt: DXCC, locatorfelt, præfiks, kaldesignal, også «på båndet» eller «i båndgruppen».
- **Allerede kørt**: gennemstreget.
- Farver bruges på alle linjer, også rapporter, RRR og RR73.

Prioriteten og farverne ændres i **Indstillinger › Farver**, for alle bånd eller pr. gruppe (HF, VHF, UHF, Up).

### Mørkt tema: grå linjer og fede linjer

I de mørke temaer er almindelig tekst næsten hvid, så gråt og fed skrift springer mere i øjnene end i det lyse tema. Det er ikke fejl: de fortæller, hvad linjen er.

- **Grå** (farven «andre standardbeskeder», #9eb3a9 som standard i det mørke tema, ændres under Indstillinger › Notifikationer):
  - **din DX** (kaldesignalet i DX-feltet) er i QSO med en anden station: hans linjer bliver grå, så du ser, at han er optaget, og at de ikke skal klikkes;
  - med **«farv hver linje»** slået til, alle linjer fra QSO'er mellem andre (rapporter, R-xx, RR73), der ikke er CQ eller 73;
  - **usikre dekodninger** (a priori med «?») i farven «usikker».
- **Fed**:
  - beskeder **til dig** (dit kaldesignal først) i farven «mit kaldesignal» (lysegrøn i det mørke tema, mørkerød i det lyse), som i JTDX;
  - linjer med noget **nyt** (ny DXCC, lokator, præfiks eller kaldesignal): hele linjen får baggrunden i farven for det nye.

CQ- og 73-linjer har tekstfarven «CQ» (næsten hvid i det mørke tema, sort i det lyse) og baggrunden for det nye, hvis der er noget.


## Kørt pr. båndgruppe

I kortet Filtre, **«Kørt = hele båndgruppen»**: et kaldesignal kørt på ét bånd i gruppen (HF 1,8–28 MHz, eller fra 50 MHz og op) tæller som kørt på dem alle. Fra 50 MHz og op er et nyt DXCC eller locatorfelt på båndet stadig tilbage at køre.

## Meddelelser

**Indstillinger › Meddelelser** har JTDX' fire punkter: andre standardbeskeder, RR73/73, omvendt tekst og baggrund, og **mærkerne** (rød/blå, skjul AP-tegnet). **Lydalarmer** er slået fra med vilje.

## Filtre

- **Værktøjer › Filtre: DXCC, locatorer, kontinenter…**: kontinenter som knapper, DXCC og locatorfelter, der skal vises eller skjules, «kun nye», og knappen **skjul mit kontinent** (taget fra dit kaldesignal, som i JTDX). Filtrerede linjer bliver i ALL.TXT; **linjer til dig kommer altid igennem**.
- **Beskedfiltre** (som i JTDX): skjul fri tekst, contest- og telemetribeskeder.
- **Kun LoTW-stationer** og **Skjul stationer, der ikke bruger LoTW**.
- **UDP** (Indstillinger › Rapportering): to felter, slået fra som standard, sender kun CQ og beskeder til dig, eller ingen usikre dekodninger («?»), til JTAlert, GridTracker og lignende. Linjer, som filtrene skjuler, sendes alligevel (siden 1.19.0). Beder et andet program NBMODES om at lukke («Close»), ignoreres det altid.
- **Bypass** (overskriften på Båndaktivitet): viser alt et øjeblik; aldrig slået til samtidig med Filtre og CQ/73.
- **Highlight callsigns, grids and countries** (fremhæv kaldesignaler, locatorer og lande) som i JTDX: de linjer, du leder efter, med kursive versaler i din farve, uden at noget skjules.
- Den, der kalder dig, er altid **rød** (rød baggrund, sort tekst) i alle visninger.
- **☰ › Dekod › Lines to show › Hide partially transmitted messages** (linjer, der vises › skjul delvist sendte beskeder; fra 1.11.0, som i JTDX): skifter du besked inden for 2 sekunder efter udsendelsens start, erstattes linjen med den halvt sendte besked af den nye.

# Køre en QSO

## Dobbeltklik og første besked

Et **dobbeltklik** på en dekodning forbereder QSO'en. Du kan vælge at begynde med **Tx1** (kaldesignaler og locator) eller direkte med **rapporten** (Tx2). Med et **højreklik** på en linje vælger du «Kald med locator (Tx1)» eller «Kald med rapport (Tx2)» kun for den QSO.

Med sammensatte eller ikke-standard kaldesignaler kræves Tx1. I Fox/Hound bestemmer dobbeltklikket; med Multi Answer slået til sætter dobbeltklikket stationen i kø.

## Automatisk sekvens

- Den virker som i WSJT-X plus JTDX-reglen: svarer stationen, du kalder, ikke, men svarer en station, du har kaldt inden for de seneste 2 minutter, **følger** den automatiske sekvens den (linjer `W2` i loggen). Gælder ikke under Multi Answer med slots.
- Udsendelsen starter ikke, hvis det er for sent: i FT8 inden for 4,5 s fra periodens start, i FT4 inden for 1,8 s. Senere kunne den afkortede besked ikke længere dekodes.
- QSO'en logges som i WSJT-X. Med Multi Answer logges det samme kaldesignal ikke to gange inden for 10 minutter.
- **Tx CQ**: CQ-frekvensen ved siden af kan kun skrives ind med **Tx CQ** slået til. Med et sammensat kaldesignal uden for den korte liste er **Tx CQ** gråt; fra 1.11.0 bliver det gråt med det samme, også når du lukker Indstillinger eller skifter underprofil.

## Ønskede og DXpeditioner

**Tilbehør › FT8/FT4 › Lister over Ønskede (W&P) og DXpeditioner…**: kaldesignaler, præfikser (med `*`), DXCC-entiteter og locatorer. Linjer, der passer, får deres farve. Når du logger en QSO med en ønsket station, fjernes den selv fra listen.

Fox, Hound, SuperFox og SuperHound vælges i **☰ › Automation › DXpedition (Fox/Hound)** (også i *Dekod › Mode*); en rød knap viser tilstanden. Når du forlader FT8, slår Fox og Hound sig fra sammen med Aktiver Tx.

# Multi Answer

**Multi Answer** (fra LZ2HV's MSHV) svarer flere stationer: én efter én, eller samtidig i **parallelle slots** som WSJT-X' Fox. Slå det til med **Tilbehør › FT8/FT4 › Multi Answer** eller **☰ › Automation › Multi Answer**; indstillingerne findes i **Indstillinger for Multi Answer…**. Når NBMODES starter, er det altid slået fra (siden 1.19.0).

## Køen

Stationer, der kalder dig, kommer i en kø, ordnet sådan:

1. stationer med **«Svar nu»** (højreklik på en linje);
2. stationer **midt i en QSO** (de har allerede sendt dig R+rapport eller RRR);
3. derefter efter dit valg: nyheder (DXCC, locatorfelt), den fjerneste, den stærkeste eller ankomstrækkefølge.

Allerede kørte stationer springes over. Dobbeltklik på en linje = sæt den i kø; Ctrl+klik = fjern den. Klikker du på en station, der ikke kaldte dig, starter QSO'en fra Tx1.

## Parallelle slots og sammensatte beskeder

- Med flere slots lægges signalerne sammen med 60 Hz afstand, som Fox. To stationer får svar samtidig med den sammensatte besked **SMSG** («C1 RR73; C2 <MIG> rapport»), kun med standard-kaldesignaler.
- Sammensatte eller ikke-standard kaldesignaler sendes i **< >**, som WSJT-X gør.
- Med færre QSO'er end slots **kalder en ledig slot CQ** (som i MSHV).
- Mærker for slots og kø ses på spektret.

## Grænser og oplåsning

Uden oplåsning er flere slots kun tilladt på HF mere end 4 kHz fra standardfrekvenserne. På VHF (≥ 50 MHz), nær standardfrekvenserne og med FT8 Activity er der **1 slot**. Feltet **Lås op** (som i MSHV-IC8TEM) fjerner disse grænser: brug det med omtanke.

## Sen fase og Multi Answer

- Et kald, som den sene fase finder inden for 3 s, med tom kø, besvares med det samme i den samme periode.
- Langsomme dekodninger fra tidligere perioder **kommer altid i køen** til den næste periode.
- Multi Answer stopper kun med Afbryd Tx, vagthunden eller en fejl. Hvert valg står i loggen (linjer `MULTI ANSWER`).

# Jagt W&P+

**Jagt W&P+** (fra WSJT-Z-afledningerne) leder efter interessante stationer og kalder dem selv. Slå den til med knappen **Jagt W&P+** i QSO-kortet (også i **☰ › Automation**); knappen ⚙ åbner indstillingerne.

- **Prioritetskø**: Ctrl+dobbeltklik på en linje (▶ n i slutningen af linjen).
- **Valg af den næste**: nyt DXCC, locatorfelt eller bånd, med SNR, LoTW, kontinent («uden for mit kontinent») eller «den fjerneste»; først dem, der hører dig på PSK Reporter (📶).
- **Pounce**: op til 8 kald til en station, så går den videre; aldrig to gange den samme station på båndet.
- **Auto CQ**, **Auto Answer** (den, der svarer på dit CQ, kommer lige efter køen), skift, QSO-grænse, lytning uden TX, hurtig RR73, stop ved inaktivitet.

Jagten og Multi Answer **virker ikke samtidig**: at slå den ene til slår den anden fra. FT8 Activity slår også Jagten fra. Hvert valg står i loggen (linjer `CACCIA`).

# FT8 Activity om onsdagen

Til aftenen på **ft8activity.it**: **Tilbehør › FT8/FT4 › Wednesday FT8 Activity**.

- Når du slår den til, så vælg **aftenens starttidspunkt**: tidligere QSO'er tæller ikke som allerede kørt. Loggen ændres ikke.
- Kun én slot, ingen SMSG. Resultattavlen tæller QSO'er, multiplikatorer (locatorfelter på 4 tegn) og point.
- Når den slås til, kontrollerer NBMODES **CALL3.TXT** og starter alle opdateringer (LoTW, CALL3, manglende locatorer fra G7VRD) med en opsummering.
- **Dag og tid** (*FT8 Activity-indstillinger…*): anbefalet er altid **onsdag 17:00–21:00 UTC**, som også er standard; andre dage og tider kan vælges, altid i UTC. Er den slået til ved start, men i dag er ikke den valgte dag, forbliver den slået fra den dag og kommer selv tilbage næste gang.
- **ADIF-uddrag til indsendelse**: ved sluttidspunktet vises aftenens opsummering med spørgsmålet «Vil du have ADIF-uddraget af loggen til indsendelse?»; det samme spørgsmål er et afkrydsningsfelt i programmets lukke-pop op. Svarer du ja, vælger du, hvor det skal gemmes (`FT8Activity_<date>_<call>.adi`), og filen åbnes. Med «Stop FT8 Activity af sig selv ved sluttidspunktet» stopper resultattavlen også.
- **QSO'ens locator**: med aktiviteten slået til kommer den loggede locator fra en sammenligning af kilderne i denne rækkefølge: dekodninger, ON4KST-chat (hvis du er tilsluttet), PSK Reporter, DM4X-cluster. En lavere kilde kan kun forfine locatoren på 6 tegn inden for det samme locatorfelt. Sammenligningen står i den detaljerede log (linjer «FT8 Activity, locatore»).

# Meteorscatter

## MSK144

- **T/R-periode pr. bånd**: 30 s på 2 m, 15 s på 6 og 4 m (kan indstilles). Korte beskeder **Sh** er slået fra som standard. **F Tol** er på maksimum som standard (500 Hz).
- **Alle pings**: hvert ping med sit eget SNR, som i MSHV.
- **MSK144-dekodere** (*Dekod › MSK144-dekodere*): **Automatisk** (standard) bruger altid WSJT-X og MSHV sammen, også på langsomme pc'er; du kan også vælge WSJT-X + MSHV, kun WSJT-X eller kun MSHV. Med begge mærkes linjerne **(W)**, **(M)** eller **(WM)**, hvis begge finder dem. MSHV's dB omregnes til WSJT-X' skala.
- **WAV-filer**: med «Gem dekodede» en kort WAV-fil pr. dekodet ping (0,5 s før og 1,5 s efter), ikke hele perioden.
- **ZAP og NB2**: de fjerner faste bærebølger og korte impulser uden at røre pings.
- I MS-modes **skal AGC være slået fra**: NBMODES spørger i et vindue og slår den fra via CAT, når det kan.

## MS-visningen

I meteorscatter-modes åbnes **MS-visningen** (i stedet for WSJT-X' Hurtig graf):

- forstørrelse af pinget og hele perioden med vandfald og effektkurve;
- røde linjer ved dekodningerne og en **liste over alle periodens pings**, også dem, der ikke er dekodet (grå linje med «—»): **dobbeltklik** på et ikke-dekodet ping = dekod det, højreklik = smalt eller dobbelt vindue;
- under listen **sessionens statistik**: perioder med pings, fundne og dekodede pings (%), linjer, gennemsnitlig og længste varighed, bedste signal;
- **venstreklik** på et ping = smal dekodning, **højreklik** = bredere dekodning, altid med største dybde;
- feltet **Auto (neuralt netværk)**: et lille netværk genkender meteorer, fly, gnister og bærebølger og vælger selv de zoner, der skal dekodes igen, med en brøkdel af CPU'en.

Fra 1.11.0 er vinduet med MS-visningen en tredjedel mindre, med samme tekststørrelse.

## FSK441, JTMS, ISCAT, JT6M, FSK315 og MSKMS

Disse modes bruger **MSHV's dekodere og generatorer** inde i NBMODES, ved modtagelse og udsendelse. Moden vælges i MS-visningen. Linjerne går til Båndaktivitet og ALL.TXT med modens navn. MSHV-dekoderen viser allerede alle pings.

## Hot spots

På MS-modes' linjer vises **vinklerne for hot spots** A og B (direkte azimut ± δ, AMS-tabel), som i MSHV.

## Makroer som i MSHV

Makroerne Tx1–Tx7 som i MSHV (også til MSK144, FT8, FT4, Q65 og JT65) findes på fanen **Tx-makroer** i Indstillinger; **☰ › Værktøjer › MS macros (as MSHV)…** (MS-makroer som i MSHV) åbner den. Standardmakroerne giver de samme beskeder som før.

# EME

- **Q65 Pile-up** (*Dekod › Q65 Pile-up (EME DXpedition)*): liste over kaldere i Q65-kortet, klik = kald, # = har modtaget dig, flere FTOL.
- **EME-vindue…** (*Tilbehør › EME*): tabel over VHF+-spots med Månens azimut og elevation for dig og for DX'en, Dgrd og mærket ✓, når Månen er synlig for begge. Dobbeltklik = DX-kaldesignal.
- **Åbn EME-chat (emechat.com)**: åbnes i den eksterne browser (Edge). Har Edge eller WebView2 problemer, så brug **Reparer Edge / WebView2…**.
- **EME-støjtemperaturer…**: modtagerens støjtemperatur pr. bånd, som bruges i beregningen af Dgrd.

# VHF: tropo, fly, chat og rotor

## Aircraft scatter

**Tilbehør › Aircraft scatter**: fra 144 MHz og op, med DX'ens locator, læser NBMODES flyenes positioner (adsb.fi, OpenSky som reserve) og advarer dig, når et fly krydser det fælles volumen. Vinduet viser fly, højde (FL og meter), vinduets start og varighed og Doppleren. Indstillingerne udelukker fly under din horisont og dem med for høj ankomstvinkel; du kan sende vinduerne til DX'en via KST. Vinduet **☰ › Værktøjer › Aircraft data (exchange with the services)…** (flydata, udveksling med tjenesterne) viser hver udveksling med adsb.fi, VHF e Superiori og OpenSky.

## KST-chat

**Tilbehør › Chat & Cluster › KST-chat…**: ON4KST-klient i tre ruder (beskeder, stationer, indtastning), med afstand og azimut til hver station, en flyprik (lilla = nu, rød = inden for 3 minutter) og en grøn firkant, hvis stationen er bekræftet på PSK Reporter. Adgangskoden ligger kun i Windows' nøglering. På 160/80 m bruges rummet Low Band.

## DX cluster

**Tilbehør › Chat & Cluster › DX cluster…**: vindue med bånd- og modefiltre; klik = QSY og DX-kaldesignal, dobbeltklik = kald. Fra højreklikket på en dekodning kan du sende et spot til clusteret eller til DXSummit (altid med bekræftelse). Vinduet **Telnet cluster** (Telnet-cluster) viser serverens tekst.

**DM4X-cluster** (dm4x.ddns.net:8500, spots fra PSK Reporter): det tilslutter sig selv, når PSK Reporter-understregningen er slået til, med dit kaldesignal og «-7». Den, der spotter dig, understreges straks med gult i 30 minutter; locatoren på 6 tegn, som spotteren angiver, retter CALL3.TXT. Der ventes op til 60 s på forbindelsen, nye forsøg fra 60 s og op.

## Hvem hører mig og tropo/Es-varsel

- **Tilbehør › Vinduer › Hvem hører mig (PSK Reporter)…**: land, stationer, afstand, SNR og azimut den seneste halve time.
- **Tropo/Es-varsel**: viser dine dekodninger afstande over 800 km på 2 m eller over 1500 km på 6 m, advarer NBMODES dig med retning og stationer. Det bruger kun dine dekodninger, intet netværk.

## Rotor

**Værktøjer › Rotor (rotctld)…**: med Hamlibs rotctld-server drejer et dobbeltklik på en dekodning antennen mod DX'en; en advarsel fortæller, når DX'en er uden for loben. Til aircraft scatter findes også PstRotator via UDP (port 12040).

**☰ › Værktøjer › Station (rotator, power, SWR)…** (station: rotor, effekt, SWR) samler rotoren (knapperne Turn, Stop, To DX, Long path) og radioens effektmåler i ét vindue. I meteorscatter-modes kan rotoren pege mod hot spots A/B.

# Satellitter og crossband

**Værktøjer › Crossband RX/TX (satellitter, split)...** er til at modtage og sende på forskellige bånd:

- **QO-100** (FT8/FT4, ikke-inverterende);
- **RS-44** (inverterende: uplinket går i LSB);
- **160 m Asien** (split 1840/1908 kHz);
- et **eget par**.

Sådan virker det:

1. Du skal bruge **Split-drift «Radio» eller «Fake It»**: RX og TX går til radioen hver for sig.
2. Oscillatorerne i transvertere, konvertere eller LNB'er angives i **Indstillinger › Frekvenser**: RX-forskydning på downlink-båndet, TX-forskydning på uplink-båndet.
3. Parret er kun aktivt, når RX-frekvensen er nær dets frekvens. Under frekvensen vises «⇄ TX … MHz» (orange, hvis udsendelsen ville blive afvist).
4. **Udsendelse er aldrig automatisk** og afvises, hvis radioen ikke står på den beregnede TX-frekvens, eller uplinket ligger uden for transponderen.
5. QSO'en logges, som LoTW vil have det: uplink i FREQ/BAND, downlink i FREQ_RX/BAND_RX, PROP_MODE SAT og SAT_NAME.

**RX-korrektionen** udligner driften i QO-100-LNB'en: juster den, til fyret ligger, hvor det skal.

# SDR og bredbåndslytning

## SDR-kilder

**Fil › SDR-modtagekilde…** tilslutter en SDR i stedet for (eller ved siden af) radioens lyd:

- **SDRplay** (RSP1 og familie) med SDRplay-API'et installeret separat;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** til HDSDR, inklusive IC-7610's I/Q-udgang med Icoms DLL; DLL'en skal have samme arkitektur som NBMODES (64-bit DLL med x64-versionen, 32-bit med x86-versionen);
- **RTL-SDR via netværk (rtl_tcp)**: adresse og indstillinger i feltet «Fil eller DLL», for eksempel `192.168.1.20:1234 gain=30 ppm=-2`; tomt = 127.0.0.1:1234;
- **KiwiSDR** (I/Q eller lyd) via netværket, kun modtagelse;
- **SpyServer** (Airspy, HF+, RTL-SDR) via netværket, kun modtagelse;
- **SDRangel** via REST-API'et.

SDR'er, som NBMODES ikke styrer direkte, styres med SDRangel.

### Dobbelt lytning

Fra den samme I/Q-strøm kan NBMODES lytte på **to frekvenser samtidig** (for eksempel MSK144 på 144,360 og FSK441 på 144,370), med to dekodere og to MS-visninger. Der er stadig kun én udsendelse, fra radioen.

## HF-bredbåndslytning

**Værktøjer › HF-bredbåndslytning (SDR)…** dekoder mange kanaler samtidig for at finde, hvor DXpeditionerne kører:

- skriv frekvenserne adskilt af kommaer, også med mode (`14.074, 14.080 FT4, 14.090 FT8+FT4`), eller brug **Udfyld** til én kanal for hver 2,8 kHz over hele det digitale segment;
- modes kan være FT8, FT4, FT2 eller blandede (FT8+FT4, FT8+FT4+FT2);
- fanen **Hørte DX** fremhæver nye DXCC'er; spots til clusteret eller DXSummit kræver altid bekræftelse; PSK Reporter er valgfrit og slået fra;
- fanen **DX alerts** (DX-varsler) har én række for hver DX, der skal kaldes, med de bånd og modes, hvor den høres;
- et lille neuralt netværk kigger på hver kanals spektrum og giver forrang til dem med signal.

**Hvor mange kanaler?** På en gammel pc (2 kerner, 4 GB): højst omkring **8 kanaler FT8 eller FT4, eller 4 FT2, eller 4 FT8+FT4**. På en ny pc: op til 20 kanaler FT8 eller FT4. Kan pc'en ikke følge med, siger statuslinjen «N perioder sprunget over».

# Log og netværkstjenester

- **ADIF-log**: som i WSJT-X. «Allerede kørt» læses direkte fra ADIF-loggen.
- **QRZ Logbook og Club Log**: *Fil › Log › Log-upload (QRZ, Club Log)*. Når QSO'en er slut, uploades den; loginoplysningerne bliver i nøgleringen; mislykkes en upload, bliver den i en kø.
- **Indstillinger fra JTDX** (slået fra som standard): afstand i QSO-kommentaren, dobbeltklik der kopierer kaldesignalet, DX Call og Grid tømt ved afslutning.
- **FT8-båndplan**: en tabel over 24 timer UTC med båndet for hver time; skiftet sker aldrig under udsendelse eller en QSO.
- **CALL3.TXT og LoTW**: *Fil › Lister og databaser* opdaterer CALL3.TXT og LoTW-listen, også dagligt, og udfylder manglende locatorer fra G7VRD. Den CALL3.TXT, der installeres med programmet, indeholder allerede de faste locatorer fra IC8TEM's logge (blokken `// [NBMODES-FISSI]`), vhf.csv og JTDX' call3; ved første start af en ny version omskrives din CALL3.TXT én gang (den forrige bliver i CALL3.bak). Dine manuelle indtastninger har stadig forrang frem for alt andet. Fra 1.11.0 læses CALL3.TXT på en brøkdel af et sekund; de lærte locatorer skrives højst én gang i timen og ved lukning, og mens listen læses igen, viser statuslinjen «Preparing the callsign list…» (forbereder listen over kaldesignaler…).
- **Ændrede locatorer**: når en station sender en anden locator end CALL3 i mindst 3 perioder i 2 forskellige minutter, opdaterer NBMODES den. Et lille netværk lærer af virkelige udfald og kan kun blive strengere.

# Kontrolværktøjer

## Detaljeret log

Hver testversion skriver den detaljerede log `NBMODES-verbose.log` i datamappen (`%LOCALAPPDATA%\NBMODES-IC8TEM`), med tider i **UTC**. Den indeholder pc'ens egenskaber, hver dekodning, hvert valg i den automatiske sekvens, Multi Answer, Jagten og den sene fase, hver ændret indstilling (før → efter) og målinger af ressourcer. Det er det første, du skal sende, når noget går galt.

Gamle linjer flyttes til mappen `verbose-archive`, én fil pr. dag; fra 1.11.0 slettes filerne, der er ældre end **Behold i arkivet** (30 dage som standard), af sig selv. Den aktuelle fil slettes aldrig.

## Rapporter et problem

**Hjælp › Rapporter et problem…** forbereder en zip med den detaljerede log, ALL.TXT og skærmbilleder, der skal sendes til IC8TEM.

## Når NBMODES ikke svarer

Fra 1.11.0 holder NBMODES øje med sit eget vindue. Står NBMODES frosset i **60 sekunder** (længere lige efter start, med et dialogvindue åbent eller under lange operationer), forbereder programmet selv supportpakken og gemmer den på **skrivebordet** (eller i Dokumenter) og åbner så vinduet **«NBMODES is not responding»** (NBMODES svarer ikke), som fortæller, hvor pakken ligger; send den til IC8TEM med et par ord om, hvad du var i gang med. Vælg **Wait** (vent; kommer NBMODES sig, forsvinder vinduet af sig selv) eller **Luk** (NBMODES lukker med det samme). NBMODES lukker aldrig af sig selv.

## Ressourcer

**Hjælp › Ressourcer (RAM og CPU)…** viser hver proces' RAM og CPU i procent af pc'en. Over 30 % (gennemsnit over 60 s) udløses en advarsel. De samme målinger står i loggen (linjer `RISORSE`) hvert 5. minut.

## Automatiske opdateringer

**Hjælp › Automatiske opdateringer…**: NBMODES tjekker GitHub cirka 90 sekunder efter **hver start** og derefter **hver 24. time**; svarer GitHub ikke, prøver den igen efter en time (**Tjek nu** virker altid). Kun på Windows. Den ser kun på de officielle versioner. Den henter selv den nye version, kontrollerer den (SHA-256) og spørger **Install now?** (Installer nu?). Med **Install now** (installer nu) lukker NBMODES **med det samme**, hvis stationen er i ro, og genstarter med den samme radio. Hvis der sendes, **Aktiver Tx** er slået til, eller et andet vindue er åbent, fortæller en besked, hvad du skal gøre; gør du ingenting, starter opdateringen af sig selv, når station, mus og tastatur har været i ro i 2 minutter. Med **Senere** spørger den igen ved næste start. Før installationen gemmer den en sikkerhedskopi og går tilbage til den forrige version, hvis noget går galt. Sikkerhedskopien (mappen `.nbm-old`) slettes ved den nye versions første vellykkede start; starter den nye version ikke, så geninstaller den forrige fra udgivelsessiden. Den afbryder aldrig en udsendelse. Der kræves intet GitHub-token. Fra 1.9.0 eller 1.10.0 skal du installere 1.19.0 én gang i hånden (se «Sådan går du over til 1.11.0»). Indstillingen hedder **Check, download and verify by itself, then ask before installing** (tjek, hent og kontroller selv, og spørg så før installation; slået til som standard).

## Gemte filer

«Fjern gemte filer efter 30 dage» og «Behold gemte WAV-filer» sletter kun filerne med de navne, programmet giver dem, aldrig andre filer i mappen. Siden 1.19.0 fylder de gemte WAV-filer højst 5 GB, eller den størrelse du vælger (**Maksimal plads til gemte WAV-filer**).

## FT8-dekoder-benchmark

**Vis › FT8-dekoder-benchmark…** viser for hver FT8-periode, hvor hver dekodning kom fra:

| Kolonne | Betydning |
|---|---|
| UTC-dato og tid, bånd, MHz, mode | perioden |
| Dekoder | *beta8* (dekoder med én tråd) eller *flertrådet* |
| I alt | alle periodens linjer |
| b8 gennemløb 1, 2, 3 og b8 i alt | de tre gennemløb i FT8-dekoderen i WSJT-X 3.3.0-beta8 |
| SD | SD-dekoderen i den flertrådede dekoder |
| BP+OSD | den almindelige LDPC i den flertrådede dekoder |
| FT8S | FT8S-dekoderen i den flertrådede dekoder |
| Andre | driftkorrektion, NB2, a7, a8 |

Beta8-gennemløbene findes kun med dekoderen med én tråd; SD, BP+OSD og FT8S kun med den flertrådede. Summerne står nederst i vinduet. De samme data går til filen **NBMODES-decoder-benchmark.csv** (ved siden af ALL.TXT, åbnes med Excel eller LibreOffice) og til den detaljerede log (linjer `BENCHMARK DECODER`). Dekodninger fra den sene fase tælles ikke her: de har deres egne linjer `FASE TARDIVA`.

## JTDX parallelt

**Værktøjer › Test og sammenligninger › JTDX parallelt (sammenligning)**: åbner JTDX uden CAT og PTT på den samme lyd og sammenligner dekodningerne periode for periode. Når det lukkes, er alt som før.

# Almindelige problemer

| Symptom | Hvad du skal kontrollere |
|---|---|
| Ingen dekodninger | Statuskortet: er der lyd? Rødt ur? (NTP-afvigelse over 0,5 s) |
| Sene dekodninger, mistede perioder | *Dekod › PC'ens ydeevne*: lad reduktionen af kandidater stå på Automatisk; luk andre programmer; se på linjerne `NBM decode load level` |
| «CAT: manglende svar» | Et andet program bruger den samme CAT-port: forbind det til NBMODES' rigctld-server |
| Udsendelsen starter ikke | Er vagthunden udløbet? For sent i perioden (over 4,5 s i FT8)? Crossband aktivt uden split? |
| Bånd afvist af radioen | Radioen har ikke det bånd: vælg en anden frekvens eller en transverter |
| AP-linjer, der kommer for sent | Det er a priori-filteret: vent på bekræftelse eller sænk tærsklen i benchmark |
| Vinduet kan ikke være på skærmen | *Vis › Hovedvinduets layout › Automatisk* og, under 1600×900, *Lille skærm*; eller kompakt visning eller JTDX-visning |
| Opdateringerne kommer ikke (1.9.0 eller 1.10.0) | Installer 1.19.0 én gang i hånden med x64- eller x86-installationsprogrammet fra GitHub |
| Et andet NBMODES kan ikke sende («kun lytning») | Et andet NBMODES styrer den samme radio: luk det og genstart dette |
| Radioen svarer ikke, rød boks efter 45 s | Tag radioens USB-kabel ud i nogle sekunder (eller sluk og tænd radioen): NBMODES genforbinder selv |
| Programmet lukker eller hænger | Fryser det i 60 s, lægger vinduet «NBMODES is not responding» en zip på skrivebordet: send den til IC8TEM. Ellers *Hjælp › Rapporter et problem…* og send zip-filen |

# Nyttige genveje

| Tast | Funktion |
|---|---|
| F1 | WSJT-X' brugervejledning online |
| F2 | Indstillinger |
| F3 | Tastaturgenveje |
| Ctrl+Shift+M | Menuen ☰ (alle visninger) |
| Esc | Afbryd TX |
| Alt+F1…F6 | Aktiver TX og send Tx1…Tx6 |
| Ctrl+Shift+P | Kompakt visning |

Den fulde liste findes i **Hjælp › Tastaturgenveje** og **Hjælp › Specielle musekommandoer**.

# Tak

NBMODES-IC8TEM er fri software (GPL-3.0) af **IC8TEM**, baseret på:

- **WSJT-X** af K1JT, K9AN, G4WJS og WSJT-holdet;
- **JTDX** (farver, filtre, automatisk sekvens, oversættelser);
- **MSHV** af LZ2HV (Multi Answer, meteorscatter-modes, FT8/FT4-dekodere);
- **WSJT-Z** og dets afledninger (Jagt WP+);
- **VU2CPL** (idéer til den fælles base);
- **MadModem** af IZ6NNH (driftkorrektion).

En særlig tak til **betatesterne**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

og til alle de radioamatører, der prøver testversionerne og sender deres logge.
