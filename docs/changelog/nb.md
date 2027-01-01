# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · **Norsk bokmål** · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Nytt i 1.19.0

### Dekoding

- **MSK144:** MSHV-dekoderen arbeider nå også i MSK144, ved siden av den fra WSJT-X. Også nytt: hjelp fra de to kjente kallesignalene (merket «a2»), søk etter det svake signalet under det sterke og dypere feilretting. Alt kommer i tillegg til det som ble dekodet før.
- **FSK441:** en hel «(N)»-linje med de to riktige kallesignalene fører QSO-en videre. Linjer uten noe gjenkjennelig er grå. **Uleste: N** tar vare på de siste 20 pingene som ikke ble lest: ett klikk prøver igjen.
- **FT8, flere svake signaler:** flere gjennomganger i den sene fasen, de tyngste bare på raske PC-er. Signaler på grensen er grå med «?»: de starter ikke noe automatisk svar og går ikke til PSK Reporter.
- **FT8, dB som i WSJT-X:** rapportene til sterke stasjoner er høyere enn før.
- **FT4:** én gjennomgang til for svake signaler og mindre arbeid for PC-en. Den følsomme motoren er alltid på, og det er ingenting å velge.
- **QO-100 og satellitter:** med **Driftgjenvinning** på hentes FT8-signaler som glir i frekvens, fram igjen fra 144 MHz og oppover. Av som standard, bare for raske PC-er.
- **Q65:** du ser hvor mange perioder som er midlet. I EME kommer et varsel 10, 3 og 1 minutt før slutten på det felles månevinduet.
- **Hvor sikker en linje er:** hold musen i ro over en FT8- eller FT4-linje, så sier verktøytipset «sikker», «god» eller «på grensen».

### Sikkerhet ved sending

- **PTT-vakt** (Windows): et lite eget program slipper PTT hvis NBMODES krasjer eller tvinges til å lukke.
- **TX uten operatør:** stopper etter så mange minutter som du velger. Av som standard, i Innstillinger › Generelt.
- **Dekoder som ikke starter igjen:** NBMODES forblir åpent, stopper TX og prøver på nytt etter 5, 15 og 60 sekunder. I MSK144 kan du fortsette å sende.
- **Multi Answer** er alltid av når NBMODES starter.
- **Lukking under en QSO:** du kan velge **Lukk når QSO er ferdig**.
- **Hound:** hvor mange minutter det kalles, velger du i Innstillinger.

### Vinduer

- **Menyen alltid synlig** (IK0NHT, Pierluigi): ruten som skjulte den, er borte.
- **Arbeidede stasjoner gjennomstreket i alle meldinger** (IZ8EDJ, Oreste), ikke bare i CQ og 73.
- **Varselet «kaller deg»** (IZ0BTV, Simone): med «CQ: None» blir det stående på skjermen så lenge noen kaller deg. Er det flere varsler, vises de etter tur.
- **To temaer med høy kontrast**, svart og hvitt, og mørke temaer som er lettere å lese.
- **Ctrl og musehjulet** endrer størrelsen på dekodingene. Vekslende linjebakgrunn finnes i Vis-menyen.
- **Dobbel lytting** (IK0NHT): «[S]» merker linjene som bare SDR-en har hørt. Bredbåndslyttingen dekker nå også 160 og 80 meter.

### Logg, nettverk og filer

- **eQSL, QRZ og Club Log:** uten nettverk venter QSO-ene og sendes av seg selv senere. **Ikke sendt** i loggvinduet sier hvilke som mangler og hvorfor. Etter en retting spør NBMODES om QSO-en skal sendes på nytt.
- **eQSL-passordet** ligger i systemets nøkkelring, ikke lenger i klartekst. Går du tilbake til en eldre versjon, må du skrive det inn igjen.
- **Amerikanske stater per bånd:** en tabell over arbeidede og bekreftede stater, i menyen i loggvinduet.
- **JTAlert og GridTracker** får også linjene som filtrene skjuler. Et annet program kan ikke lenger lukke NBMODES.
- **KiwiSDR:** det den hører, går ikke lenger til PSK Reporter eller LiveCQ.
- **Lagrede WAV-filer:** høyst 5 GB, eller den størrelsen du velger. Den første gangen kommer et varsel tre dager før noe slettes.
- **De siste 10 minuttene med lyd** kan dekodes på nytt. Av som standard.
- **Skadde innstillinger:** NBMODES legger selv tilbake kopien fra en tidligere dag og sier fra til deg.
- **WSJT-X-konfigurasjoner** kan importeres som fullstendige profiler.

### Lettere

- MSHV-motorene tar 71-78 MB mindre minne, og loggen skrives mye sjeldnere til disken.

Disse funksjonene er testet på en PC, ennå ikke på lufta. Hvis du bruker dem, så fortell oss gjerne hvordan det gikk.

---

## Nytt i 1.18.0

### QSO-er og dekoding

- **Multi Answer, TX som forble av** (IZ0BTV, Simone): NBMODES går nå selv tilbake til CQ, også når den andre stasjonen ikke får med seg RR73 fra deg og gjentar rapporten. Loggen sier hvorfor TX ble slått av. RR73 sendes straks på nytt, også når «CQ:» er av.
- **Multi Answer med flere slots** (IW0QOX, Andrea): stasjoner som allerede har avsluttet QSO-en, får 73, ikke enda en RR73.
- **Tvilsom lokator:** i FT8 og FT4 viser et «⚠»-merke en lokator langt fra landet til kallesignalet. Linjen blir stående, men teller ikke som en ny rute.
- **Kallesignal og lokator uten CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» vises ikke lenger som Japan; landet følger kallesignalet.
- **Dobbeltklikk på 73 fra et sammensatt kallesignal** (IZ7NLJ): på en linje som «IU5SEY/7 \<E21EIC\> 73» kalles nå E21EIC. Før ble den forrige DX-en stående og fikk 73.
- **MSK144:** ett forsøk til på ping der fasen i signalet flytter seg. Det kommer i tillegg til den tidligere dekoderen uten å endre den.
- **FSK441, andre dekoder (N):** nå på som standard, og slått på én gang også for dem som oppdaterer. Slår du den av, forblir den av.
- **FT8, færre feilaktige rapporter:** de som dekoderen dro med seg fra forrige periode, er borte.
- **Hound-varsel:** en melding sier fra hvis Hound eller SuperHound er på ved den vanlige FT8-kallefrekvensen.

### Vinduer

- **Vinduer som tilpasser seg bedre:** samme størrelse gir alltid samme utseende, og knappene blir smalere i stedet for å havne utenfor kanten.
- **De samme kommandoene i alle visninger.** De som hører til én enkelt modus, vises bare i den modusen.
- **Teller for QSO-er og ruter** for modusen som er i bruk.
- **Loggvinduet sortert etter dato og tid** (IC8FAX).
- **Farge på alle linjer** (IK3BNO, Emiliano): på som standard, og slått på én gang for dem som oppdaterer.
- **Fossefall med skalaen øverst** (IC8AIK, Mario): valgfritt, i knappen for linjer og tid i spektrumet.
- **Mørke temaer:** grønnfargen for «arbeidet før» er mørkere, og teksten er leselig.
- **Mindre kallesignaler mellom \< \>** (IZ7NLJ): et valg i Vis-menyen, av som standard. Lange linjer tar mindre plass, og landet er lettere å lese.
- **Frekvenslisten** (IZ7NLJ): i Innstillinger › Generelt velger du skrifttype og justering. Siden Frekvenser har tre indre faner og filtrene Bånd og Modus, og er leselig selv på 1024x768.
- **JTDX-visningen** (IZ7NLJ): linjen mellom de to dekodingsvinduene kan dras lenger mot høyre.

### Radio og SDR

- **Klikk på modusen** (IK0NHT, Pierluigi): setter radioen tilbake i datamodus hvis et annet program har latt den stå i LSB eller CW.
- **IC-7610 som SDR** (IK0XBX): ett enkelt valg, «IC-7610 (automatisk)», finner selv den rette veien.
- **KiwiSDR og SDR-er på nettverk:** lim inn adressen til nettsiden; de sist brukte mottakerne og favorittene tas vare på.
- **MAP65 og QMAP med flere mottakere:** RTL-SDR, Airspy, HackRF, SoapySDR og HPSDR, også med to antenner. Linrad virker som før. De følger radioen selv når SDR-en er koblet til MF-utgangen på den.
- **Bredbånd i faner** (IK0NHT): HF og 50 MHz, VHF med transverter, MAP65 og QMAP, hver med sine egne kanaler.
- **MSKMAP, eksperimentelt:** et eget program som dekoder MSK144 over hele bredden til SDR-en. Dobbeltklikk på en stasjon, så går NBMODES dit med kallesignalet fylt inn; TX slår du på selv.
- **Profiler** (DK5EW): kallesignal og lokator er allerede fylt inn, og en knapp lager profilen for en annen radio. **Gjør om til en profil for én radio…** gir egen radio og lyd til en profil som bare endret kallesignalet.

### Nettverk og logg

- **LiveCQ av N6NU:** du kan sende dekodingene dine og lese andres. Av som standard.
- **DX cluster** (IC8FAX): valgfri skrifttype, innstillinger i samme vindu, automatisk spot av hver QSO (av som standard).
- **LoTW** (DD0VF, Steffen): en sluttdato du velger selv, og valgene kan også åpnes fra Filtre.
- **QRZ og Club Log** (IU8MHG, Gianni): mellomrom som følger med når nøkkelen kopieres, fjernes, og nøkkelen kan skrives inn igjen fra menyen.
- **Import av QSO-er fra Log4OM og CQRLOG:** frekvens, dag og tid er riktige. Har du allerede importert fra CQRLOG eller en annen SQLite-logg, bør du slette de QSO-ene før en ny import, ellers får du dem dobbelt.
- **Mer nøyaktig amerikansk stat:** når en lokatorrute dekker flere stater, brukes lokatoren fra CALL3, og staten skrives også i loggen. **Fyll inn manglende amerikanske stater…** i menyen i loggvinduet fullfører de gamle QSO-ene: den viser tallene og spør først.
- **Lagrede WAV-filer** også i bare **1 dag**: Fil › Lagre › Behold lagrede WAV-filer.

### Lettere

- Lagringen av CALL3.TXT hver time går fra omtrent 3,5 til 0,3 sekunder. Kommandopanelet måles ikke lenger på nytt ved hver start og slutt på TX. Utenom FT8 og FT4 frigjøres omtrent 50 MB.

Disse funksjonene er testet på en PC, ennå ikke på lufta. Hvis du bruker dem, så fortell oss gjerne hvordan det gikk.
