# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · **Dansk** · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Nyt i 1.19.0

### Dekodning

- **MSK144:** MSHV-dekoderen arbejder nu også i MSK144, ved siden af den fra WSJT-X. Også nyt: hjælp fra de to kendte kaldesignaler (mærket «a2»), søgning efter det svage signal under det kraftige og dybere fejlretning. Alt lægges oven i det, der blev dekodet før.
- **FSK441:** en hel «(N)»-linje med de to rigtige kaldesignaler fører QSO'en videre. Linjer uden noget genkendeligt er grå. **Ulæste: N** gemmer de sidste 20 pings, der ikke blev læst: ét klik prøver igen.
- **FT8, flere svage signaler:** flere gennemløb i den sene fase, de tungeste kun på hurtige pc'er. Signaler på grænsen er grå med «?»: de starter intet automatisk svar og går ikke til PSK Reporter.
- **FT8, dB som WSJT-X:** rapporterne til kraftige stationer er højere end før.
- **FT4:** ét gennemløb mere til svage signaler og mindre arbejde for pc'en. Den følsomme motor er altid slået til, og der er intet at vælge.
- **QO-100 og satellitter:** med **Drift-genopretning** slået til hentes FT8-signaler, der glider i frekvens, frem igen fra 144 MHz og op. Slået fra som standard, kun til hurtige pc'er.
- **Q65:** du kan se, hvor mange perioder der er lagt sammen. I EME kommer der en advarsel 10, 3 og 1 minut før det fælles månevindue slutter.
- **Hvor sikker en linje er:** hold musen stille over en FT8- eller FT4-linje, og værktøjstippet siger «sikker», «god» eller «på grænsen».

### Sikkerhed under udsendelse

- **PTT-vagt** (Windows): et lille separat program slipper PTT, hvis NBMODES går ned eller tvinges til at lukke.
- **TX uden operatøren:** stopper efter det antal minutter, du vælger. Slået fra som standard, i Indstillinger › Generel.
- **Dekoder, der ikke genstarter:** NBMODES bliver åbent, stopper TX og prøver igen efter 5, 15 og 60 sekunder. I MSK144 kan du fortsætte med at sende.
- **Multi Answer** er altid slået fra, når NBMODES starter.
- **Lukning under en QSO:** du kan vælge **Luk når QSO er slut**.
- **Hound:** hvor mange minutter der kaldes, vælges i Indstillinger.

### Vinduer

- **Menuen altid synlig** (IK0NHT, Pierluigi): feltet, der skjulte den, er væk.
- **Kørte stationer overstreget i alle beskeder** (IZ8EDJ, Oreste), ikke kun i CQ og 73.
- **Advarslen «kalder dig»** (IZ0BTV, Simone): med «CQ: Ingen» bliver den på skærmen, så længe nogen kalder dig. Er der flere advarsler, vises de på skift.
- **To temaer med høj kontrast**, sort og hvidt, og mørke temaer, der er lettere at læse.
- **Ctrl og musehjulet** ændrer dekodningernes størrelse. Skiftende linjebaggrund findes i menuen Vis.
- **Dobbelt lytning** (IK0NHT): «[S]» markerer de linjer, som kun SDR'en har hørt. Bredbåndslytning dækker nu også 160 og 80 meter.

### Log, netværk og filer

- **eQSL, QRZ og Club Log:** uden netværk venter QSO'erne og sendes af sig selv senere. **Ikke sendt** i Log-vinduet fortæller, hvilke der mangler og hvorfor. Efter en rettelse spørger NBMODES, om QSO'en skal sendes igen.
- **Adgangskoden til eQSL** ligger i systemets nøglering, ikke længere i klar tekst. Går du tilbage til en ældre version, skal du skrive den igen.
- **Amerikanske stater pr. bånd:** en tabel over kørte og bekræftede stater, i Log-vinduets menu.
- **JTAlert og GridTracker** får også de linjer, som filtrene skjuler. Et andet program kan ikke længere lukke NBMODES.
- **KiwiSDR:** det, den hører, går ikke længere til PSK Reporter eller LiveCQ.
- **Gemte WAV-filer:** højst 5 GB, eller den størrelse du vælger. Første gang kommer der en advarsel tre dage før, noget slettes.
- **De sidste 10 minutters lyd** kan dekodes igen. Slået fra som standard.
- **Beskadigede indstillinger:** NBMODES lægger selv kopien fra en tidligere dag tilbage og siger det til dig.
- **WSJT-X-konfigurationer** kan importeres som fulde profiler.

### Lettere

- MSHV-motorerne optager 71-78 MB mindre hukommelse, og loggen skrives meget sjældnere til disken.

Disse funktioner er testet på en pc, endnu ikke i luften. Hvis du bruger dem, så fortæl os, hvordan det gik.

---

## Nyt i 1.18.0

### QSO'er og dekodning

- **Multi Answer, TX der blev ved med at være slukket** (IZ0BTV, Simone): NBMODES går nu selv tilbage til CQ, også når den anden station ikke får din RR73 og gentager rapporten. Loggen fortæller, hvorfor TX blev slukket. RR73 sendes straks igen, også når «CQ:» er slået fra.
- **Multi Answer med flere slots** (IW0QOX, Andrea): stationer, der allerede har afsluttet QSO'en, får 73, ikke endnu en RR73.
- **Tvivlsom lokator:** i FT8 og FT4 viser et «⚠»-mærke en lokator, der ligger langt fra kaldesignalets land. Linjen bliver, men den tæller ikke som et nyt felt.
- **Kaldesignal og lokator uden CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» vises ikke længere som Japan; landet følger kaldesignalet.
- **Dobbeltklik på 73 fra et sammensat kaldesignal** (IZ7NLJ): på en linje som «IU5SEY/7 \<E21EIC\> 73» kaldes nu E21EIC. Før blev den forrige DX stående og fik 73.
- **MSK144:** et ekstra forsøg på pings, hvor signalets fase flytter sig. Det lægges oven i den tidligere dekoder uden at ændre den.
- **FSK441, anden dekoder (N):** nu slået til som standard, og én gang også for dem, der opdaterer. Slår du den fra, forbliver den slået fra.
- **FT8, færre forkerte rapporter:** dem, dekoderen tog med fra den forrige periode, er væk.
- **Hound-advarsel:** en besked siger til, hvis Hound eller SuperHound er slået til på den normale FT8-kaldefrekvens.

### Vinduer

- **Vinduer, der tilpasser sig bedre:** samme størrelse giver altid samme udseende, og knapperne bliver smallere i stedet for at gå ud over kanten.
- **De samme kommandoer i alle visninger.** Dem, der hører til én mode, vises kun i den mode.
- **Tæller for QSO'er og felter** for den mode, der bruges.
- **Log-vinduet sorteret efter dato og tid** (IC8FAX).
- **Farve på alle linjer** (IK3BNO, Emiliano): slået til som standard, og én gang også for dem der opdaterer.
- **Vandfald med skalaen øverst** (IC8AIK, Mario): valgfrit, i knappen for linjer og tid i spektret.
- **Mørke temaer:** den grønne farve for «allerede kørt» er mørkere, og teksten kan læses.
- **Mindre kaldesignaler mellem \< \>** (IZ7NLJ): et valg i menuen Vis, slået fra som standard. Lange linjer fylder mindre, og landet er lettere at læse.
- **Frekvenslisten** (IZ7NLJ): i Indstillinger › Generel vælger du skrifttype og justering. Siden Frekvenser har tre indre faner og filtrene Bånd og Mode og kan læses selv på 1024x768.
- **JTDX-visning** (IZ7NLJ): bjælken mellem de to dekodningsvinduer kan trækkes længere til højre.

### Radio og SDR

- **Klik på moden** (IK0NHT, Pierluigi): sætter radioen tilbage i datamode, hvis et andet program har efterladt den i LSB eller CW.
- **IC-7610 som SDR** (IK0XBX): ét punkt, «IC-7610 (automatisk)», finder selv den rigtige vej.
- **KiwiSDR og SDR på netværk:** indsæt adressen på websiden; de senest brugte modtagere og favoritterne gemmes.
- **MAP65 og QMAP med flere modtagere:** RTL-SDR, Airspy, HackRF, SoapySDR og HPSDR, også med to antenner. Linrad virker som før. De følger radioen, også når SDR'en sidder på dens MF-udgang.
- **Bredbånd i faner** (IK0NHT): HF og 50 MHz, VHF med transverter, MAP65 og QMAP, hver med sine egne kanaler.
- **MSKMAP, eksperimentelt:** et separat program, der dekoder MSK144 over hele SDR'ens bredde. Dobbeltklik på en station, og NBMODES skifter dertil med kaldesignalet udfyldt; TX slår du selv til.
- **Profiler** (DK5EW): kaldesignal og lokator er allerede udfyldt, og en knap laver profilen til en anden radio. **Lav om til en profil for én radio…** giver en profil, der kun ændrede kaldesignalet, sin egen radio og lyd.

### Netværk og log

- **LiveCQ af N6NU:** du kan sende dine dekodninger og læse andres. Slået fra som standard.
- **DX cluster** (IC8FAX): valgfri skrifttype, indstillinger i samme vindue, automatisk spot af hver QSO (slået fra som standard).
- **LoTW** (DD0VF, Steffen): en slutdato efter eget valg, og valgmulighederne kan også åbnes fra Filtre.
- **QRZ og Club Log** (IU8MHG, Gianni): mellemrum, der kopieres med nøglen, fjernes, og nøglen kan skrives igen fra menuen.
- **Import af QSO'er fra Log4OM og CQRLOG:** frekvens, dag og tid er rigtige. Har du allerede importeret fra CQRLOG eller en anden SQLite-log, så slet de QSO'er før en ny import, ellers står de dobbelt.
- **Mere præcis amerikansk stat:** når et felt dækker flere stater, bruges lokatoren fra CALL3, og staten skrives også i loggen. **Udfyld manglende amerikanske stater…** i Log-vinduets menu udfylder de gamle QSO'er: den viser tallene og spørger først.
- **Gemte WAV-filer** også kun i **1 dag**: Fil › Gem › Behold gemte WAV-filer.

### Lettere

- Den timelige lagring af CALL3.TXT går fra cirka 3,5 til 0,3 sekunder. Kommandopanelet måles ikke længere op igen ved hver start og slutning på TX. Uden for FT8 og FT4 frigøres der cirka 50 MB.

Disse funktioner er testet på en pc, endnu ikke i luften. Hvis du bruger dem, så fortæl os, hvordan det gik.
