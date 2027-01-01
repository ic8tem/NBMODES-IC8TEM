# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · **Svenska** · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Nytt i 1.19.0

### Avkodning

- **MSK144:** MSHV-avkodaren arbetar nu även i MSK144, vid sidan av WSJT-X:s. Också nytt: hjälp av de två kända anropssignalerna (märket «a2»), sökning efter den svaga signalen under den starka och djupare felrättning. Allt läggs till det som avkodades tidigare.
- **FSK441:** en hel «(N)»-rad med de två rätta anropssignalerna för QSO:t vidare. Rader utan något igenkännligt är grå. **Olästa: N** sparar de senaste 20 pingarna som inte lästes: ett klick försöker igen.
- **FT8, fler svaga signaler:** fler pass i den sena fasen, de tyngsta bara på snabba datorer. Signaler på gränsen är grå med «?»: de startar inget automatiskt svar och går inte till PSK Reporter.
- **FT8, dB som i WSJT-X:** rapporterna till starka stationer är högre än förut.
- **FT4:** ett pass till för svaga signaler och mindre arbete för datorn. Den känsliga motorn är alltid på och det finns inget att välja.
- **QO-100 och satelliter:** med **Driftåterhämtning** på återvinns FT8-signaler som glider i frekvens, från 144 MHz och uppåt. Av som standard, bara för snabba datorer.
- **Q65:** du ser hur många perioder som har summerats. I EME kommer en varning 10, 3 och 1 minut innan det gemensamma månfönstret slutar.
- **Hur säker en rad är:** håll musen stilla över en FT8- eller FT4-rad så säger verktygstipset «säker», «god» eller «på gränsen».

### Säkerhet vid sändning

- **PTT-vakt** (Windows): ett litet separat program släpper PTT om NBMODES kraschar eller tvingas stänga.
- **TX utan operatör:** stoppas efter så många minuter som du väljer. Av som standard, i Inställningar › Allmänt.
- **Avkodare som inte startar om:** NBMODES förblir öppet, stoppar TX och försöker igen efter 5, 15 och 60 sekunder. I MSK144 kan du fortsätta sända.
- **Multi Answer** är alltid av när NBMODES startar.
- **Stänga under ett QSO:** du kan välja **Stäng när QSO är klart**.
- **Hound:** hur många minuter man anropar ställs in i Inställningar.

### Fönster

- **Menyn syns alltid** (IK0NHT, Pierluigi): rutan som dolde den är borta.
- **Körda stationer överstrukna i alla meddelanden** (IZ8EDJ, Oreste), inte bara i CQ och 73.
- **Varningen «anropar dig»** (IZ0BTV, Simone): med «CQ: Ingen» ligger den kvar på skärmen så länge någon anropar dig. Finns det flera varningar visas de i tur och ordning.
- **Två teman med hög kontrast**, svart och vitt, och mörka teman som är lättare att läsa.
- **Ctrl och mushjulet** ändrar avkodningarnas storlek. Växlande radbakgrund finns i menyn Visa.
- **Dubbel avlyssning** (IK0NHT): «[S]» märker de rader som bara SDR:en har hört. Bredbandslyssningen omfattar nu även 160 och 80 meter.

### Logg, nätverk och filer

- **eQSL, QRZ och Club Log:** utan nätverk väntar QSO:na och skickas av sig själva senare. **Inte skickade** i Loggfönstret talar om vilka som saknas och varför. Efter en rättning frågar NBMODES om QSO:t ska skickas igen.
- **Lösenordet till eQSL** ligger i systemets nyckelring, inte längre i klartext. Går du tillbaka till en äldre version måste du skriva in det igen.
- **Amerikanska delstater per band:** en tabell över körda och bekräftade delstater, i Loggfönstrets meny.
- **JTAlert och GridTracker** får även raderna som filtren döljer. Ett annat program kan inte längre stänga NBMODES.
- **KiwiSDR:** det den hör går inte längre till PSK Reporter eller LiveCQ.
- **Sparade WAV-filer:** högst 5 GB, eller den storlek du väljer. Första gången kommer en varning tre dagar innan något raderas.
- **De senaste 10 minuternas ljud** kan avkodas igen. Av som standard.
- **Skadade inställningar:** NBMODES lägger själv tillbaka kopian från en tidigare dag och talar om det för dig.
- **WSJT-X-konfigurationer** kan importeras som fullständiga profiler.

### Lättare

- MSHV-motorerna tar 71-78 MB mindre minne, och loggen skrivs mycket mer sällan till disken.

De här funktionerna har testats på en PC, ännu inte i luften. Om du använder dem, berätta gärna hur det gick.

---

## Nytt i 1.18.0

### QSO och avkodning

- **Multi Answer, TX som förblev av** (IZ0BTV, Simone): NBMODES går nu själv tillbaka till CQ, även när den andra stationen missar din RR73 och upprepar rapporten. Loggen talar om varför TX stängdes av. RR73 skickas genast igen, även när «CQ:» är av.
- **Multi Answer med flera slots** (IW0QOX, Andrea): stationer som redan har avslutat QSO:t får 73, inte ännu en RR73.
- **Tveksam lokator:** i FT8 och FT4 visar ett «⚠»-märke en lokator långt från anropssignalens land. Raden finns kvar, men den räknas inte som en ny ruta.
- **Anropssignal och lokator utan CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» visas inte längre som Japan; landet är anropssignalens.
- **Dubbelklick på 73 från en sammansatt anropssignal** (IZ7NLJ): på en rad som «IU5SEY/7 \<E21EIC\> 73» anropas nu E21EIC. Förut stod den tidigare DX-stationen kvar och fick 73.
- **MSK144:** ett extra försök på pingar där signalens fas flyttar sig. Det läggs till den tidigare avkodaren utan att ändra den.
- **FSK441, andra avkodaren (N):** nu på som standard, och påslagen en gång även för den som uppdaterar. Stänger du av den förblir den av.
- **FT8, färre felaktiga rapporter:** de som avkodaren tog med sig från förra perioden är borta.
- **Hound-varning:** ett meddelande säger till om Hound eller SuperHound är på vid den vanliga FT8-anropsfrekvensen.

### Fönster

- **Fönster som anpassar sig bättre:** samma storlek ger alltid samma utseende, och knapparna blir smalare i stället för att hamna utanför kanten.
- **Samma kommandon i alla vyer.** De som hör till ett enda trafiksätt visas bara i det trafiksättet.
- **Räknare för QSO och rutor** för det trafiksätt som används.
- **Loggfönstret sorterat efter datum och tid** (IC8FAX).
- **Färg på alla rader** (IK3BNO, Emiliano): på från början, och en gång även för den som uppdaterar.
- **Vattenfall med skalan överst** (IC8AIK, Mario): valfritt, i knappen för linjer och tid i spektrumet.
- **Mörka teman:** det gröna för «redan kört» är mörkare och texten går att läsa.
- **Mindre anropssignaler mellan \< \>** (IZ7NLJ): ett val i menyn Visa, av som standard. Långa rader tar mindre plats och landet är lättare att läsa.
- **Frekvenslistan** (IZ7NLJ): i Inställningar › Allmänt väljer du typsnitt och justering. Sidan Frekvenser har tre inre flikar och filtren Band och Mod, och går att läsa även på 1024x768.
- **JTDX-vyn** (IZ7NLJ): listen mellan de två avkodningsfönstren kan dras längre åt höger.

### Radio och SDR

- **Klick på trafiksättet** (IK0NHT, Pierluigi): sätter radion tillbaka i dataläge om ett annat program har lämnat den i LSB eller CW.
- **IC-7610 som SDR** (IK0XBX): ett enda val, «IC-7610 (automatiskt)», hittar själv rätt väg.
- **KiwiSDR och SDR i nätverket:** klistra in webbsidans adress; de senast använda mottagarna och favoriterna sparas.
- **MAP65 och QMAP med fler mottagare:** RTL-SDR, Airspy, HackRF, SoapySDR och HPSDR, även med två antenner. Linrad fungerar som förut. De följer radion även när SDR:en sitter på dess MF-utgång.
- **Bredband i flikar** (IK0NHT): HF och 50 MHz, VHF med transverter, MAP65 och QMAP, var och en med egna kanaler.
- **MSKMAP, experimentellt:** ett separat program som avkodar MSK144 över SDR:ens hela bredd. Dubbelklicka på en station så går NBMODES dit med anropssignalen ifylld; TX slår du på själv.
- **Profiler** (DK5EW): anropssignal och lokator är redan ifyllda, och en knapp skapar profilen för en annan radio. **Gör om till en profil för en radio…** ger en egen radio och eget ljud till en profil som bara ändrade anropssignalen.

### Nätverk och logg

- **LiveCQ av N6NU:** du kan skicka dina avkodningar och läsa andras. Avstängt som standard.
- **DX cluster** (IC8FAX): valfritt teckensnitt, inställningar i samma fönster, automatisk spot av varje QSO (avstängt som standard).
- **LoTW** (DD0VF, Steffen): ett valfritt slutdatum, och alternativen går även att öppna från Filter.
- **QRZ och Club Log** (IU8MHG, Gianni): mellanslag som följt med när nyckeln kopierades tas bort, och nyckeln kan skrivas in igen från menyn.
- **Importera QSO:n från Log4OM och CQRLOG:** frekvens, dag och tid är rätt. Har du redan importerat från CQRLOG eller en annan SQLite-logg, ta bort de QSO:na före en ny import, annars blir de dubbla.
- **Noggrannare amerikansk delstat:** när en lokatorruta täcker flera delstater används lokatorn från CALL3, och delstaten skrivs även i loggen. **Fyll i saknade amerikanska delstater…** i Loggfönstrets meny kompletterar de gamla QSO:na: den visar siffrorna och frågar först.
- **Sparade WAV-filer** även i bara **1 dag**: Fil › Spara › Behåll sparade WAV-filer.

### Lättare

- Sparandet av CALL3.TXT varje timme går från cirka 3,5 till 0,3 sekunder. Kommandopanelen mäts inte längre om vid varje start och slut av TX. Utanför FT8 och FT4 frigörs cirka 50 MB.

De här funktionerna har testats på en PC, ännu inte i luften. Om du använder dem, berätta gärna hur det gick.
