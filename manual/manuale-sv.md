---
title: "NBMODES-IC8TEM — Användarhandbok"
subtitle: "Version 1.19.0 · januari 2027"
lang: sv
toc-title: "Innehåll"
---

# Vad NBMODES är

NBMODES-IC8TEM är ett program för amatörradions digitala trafiksätt. Det bygger på **WSJT-X 3.3.0-beta8** (K1JT och WSJT-teamet) och behåller alla dess trafiksätt och avkodare. Det lägger till funktioner från **JTDX** och **MSHV** (LZ2HV) och andra som skrivits särskilt för VHF, meteorscatter, EME och DX på HF.

Programmet är gjort **även för gamla datorer**: Windows 7, 4 GB RAM och 2 kärnor räcker. Varje tung funktion anpassar sig efter datorns kapacitet, och användningen av RAM och CPU syns i **Hjälp › Resurser (RAM och CPU)…**.

Kort sagt får du jämfört med WSJT-X:

- ett omgjort huvudfönster med en kommandokolumn till höger och automatiska layouter för små skärmar;
- den **sena fasen** för FT8/FT4, som läser varje period igen med andra avkodare och räddar de svagaste signalerna;
- **Multi Answer** från MSHV (flera QSO samtidigt, sammansatta meddelanden) och **Jakt W&P+**;
- meteorscattersätten från MSHV (FSK441, JTMS, ISCAT, JT6M) och en **MS-display** för pingarna;
- KST-chatt, DX cluster, aircraft scatter, EME-fönster, rotor, larm för tropo/Es-öppningar;
- SDR-källor (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) och **bredbandsavlyssning** på HF;
- **a priori-filtret**, som håller tillbaka tveksamma AP-avkodningar tills de bekräftas;
- automatiska uppdateringar med bekräftelse, en detaljerad logg och en knapp för att rapportera problem.

Handboken öppnas även inne i programmet: **Hjälp › NBMODES-handbok…** visar ett fönster med klickbar innehållsförteckning, sökning (Ctrl+F) och knappen **Öppna PDF** för utskrift.

> **Om namnen.** I handboken skrivs kommandona som de visas på svenska: *Meny › Undermeny › Post*. På ett annat språk ändras namnen, men placeringen är densamma. Sedan 1.11.0 finns en enda meny, **☰**, i alla vyer (även **Ctrl+Skift+M**): *Fil › …* betyder *☰ › Fil › …*.

# Nytt i 1.19.0

## Avkodning

- **MSK144:** MSHV-avkodaren arbetar nu även i MSK144, vid sidan av WSJT-X:s. Också nytt: hjälp av de två kända anropssignalerna (märket «a2»), sökning efter den svaga signalen under den starka och djupare felrättning. Allt läggs till det som avkodades tidigare.
- **FSK441:** en hel «(N)»-rad med de två rätta anropssignalerna för QSO:t vidare. Rader utan något igenkännligt är grå. **Olästa: N** sparar de senaste 20 pingarna som inte lästes: ett klick försöker igen.
- **FT8, fler svaga signaler:** fler pass i den sena fasen, de tyngsta bara på snabba datorer. Signaler på gränsen är grå med «?»: de startar inget automatiskt svar och går inte till PSK Reporter.
- **FT8, dB som i WSJT-X:** rapporterna till starka stationer är högre än förut.
- **FT4:** ett pass till för svaga signaler och mindre arbete för datorn. Den känsliga motorn är alltid på och det finns inget att välja.
- **QO-100 och satelliter:** med **Driftåterhämtning** på återvinns FT8-signaler som glider i frekvens, från 144 MHz och uppåt. Av som standard, bara för snabba datorer.
- **Q65:** du ser hur många perioder som har summerats. I EME kommer en varning 10, 3 och 1 minut innan det gemensamma månfönstret slutar.
- **Hur säker en rad är:** håll musen stilla över en FT8- eller FT4-rad så säger verktygstipset «säker», «god» eller «på gränsen».

## Säkerhet vid sändning

- **PTT-vakt** (Windows): ett litet separat program släpper PTT om NBMODES kraschar eller tvingas stänga.
- **TX utan operatör:** stoppas efter så många minuter som du väljer. Av som standard, i Inställningar › Allmänt.
- **Avkodare som inte startar om:** NBMODES förblir öppet, stoppar TX och försöker igen efter 5, 15 och 60 sekunder. I MSK144 kan du fortsätta sända.
- **Multi Answer** är alltid av när NBMODES startar.
- **Stänga under ett QSO:** du kan välja **Stäng när QSO är klart**.
- **Hound:** hur många minuter man anropar ställs in i Inställningar.

## Fönster

- **Menyn syns alltid** (IK0NHT, Pierluigi): rutan som dolde den är borta.
- **Körda stationer överstrukna i alla meddelanden** (IZ8EDJ, Oreste), inte bara i CQ och 73.
- **Varningen «anropar dig»** (IZ0BTV, Simone): med «CQ: Ingen» ligger den kvar på skärmen så länge någon anropar dig. Finns det flera varningar visas de i tur och ordning.
- **Två teman med hög kontrast**, svart och vitt, och mörka teman som är lättare att läsa.
- **Ctrl och mushjulet** ändrar avkodningarnas storlek. Växlande radbakgrund finns i menyn Visa.
- **Dubbel avlyssning** (IK0NHT): «[S]» märker de rader som bara SDR:en har hört. Bredbandslyssningen omfattar nu även 160 och 80 meter.

## Logg, nätverk och filer

- **eQSL, QRZ och Club Log:** utan nätverk väntar QSO:na och skickas av sig själva senare. **Inte skickade** i Loggfönstret talar om vilka som saknas och varför. Efter en rättning frågar NBMODES om QSO:t ska skickas igen.
- **Lösenordet till eQSL** ligger i systemets nyckelring, inte längre i klartext. Går du tillbaka till en äldre version måste du skriva in det igen.
- **Amerikanska delstater per band:** en tabell över körda och bekräftade delstater, i Loggfönstrets meny.
- **JTAlert och GridTracker** får även raderna som filtren döljer. Ett annat program kan inte längre stänga NBMODES.
- **KiwiSDR:** det den hör går inte längre till PSK Reporter eller LiveCQ.
- **Sparade WAV-filer:** högst 5 GB, eller den storlek du väljer. Första gången kommer en varning tre dagar innan något raderas.
- **De senaste 10 minuternas ljud** kan avkodas igen. Av som standard.
- **Skadade inställningar:** NBMODES lägger själv tillbaka kopian från en tidigare dag och talar om det för dig.
- **WSJT-X-konfigurationer** kan importeras som fullständiga profiler.

## Lättare

- MSHV-motorerna tar 71-78 MB mindre minne, och loggen skrivs mycket mer sällan till disken.

De här funktionerna har testats på en PC, ännu inte i luften. Om du använder dem, berätta gärna hur det gick.

# Nytt i 1.18.0

## QSO och avkodning

- **Multi Answer, TX som förblev av** (IZ0BTV, Simone): NBMODES går nu själv tillbaka till CQ, även när den andra stationen missar din RR73 och upprepar rapporten. Loggen talar om varför TX stängdes av. RR73 skickas genast igen, även när «CQ:» är av.
- **Multi Answer med flera slots** (IW0QOX, Andrea): stationer som redan har avslutat QSO:t får 73, inte ännu en RR73.
- **Tveksam lokator:** i FT8 och FT4 visar ett «⚠»-märke en lokator långt från anropssignalens land. Raden finns kvar, men den räknas inte som en ny ruta.
- **Anropssignal och lokator utan CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» visas inte längre som Japan; landet är anropssignalens.
- **Dubbelklick på 73 från en sammansatt anropssignal** (IZ7NLJ): på en rad som «IU5SEY/7 \<E21EIC\> 73» anropas nu E21EIC. Förut stod den tidigare DX-stationen kvar och fick 73.
- **MSK144:** ett extra försök på pingar där signalens fas flyttar sig. Det läggs till den tidigare avkodaren utan att ändra den.
- **FSK441, andra avkodaren (N):** nu på som standard, och påslagen en gång även för den som uppdaterar. Stänger du av den förblir den av.
- **FT8, färre felaktiga rapporter:** de som avkodaren tog med sig från förra perioden är borta.
- **Hound-varning:** ett meddelande säger till om Hound eller SuperHound är på vid den vanliga FT8-anropsfrekvensen.

## Fönster

- **Fönster som anpassar sig bättre:** samma storlek ger alltid samma utseende, och knapparna blir smalare i stället för att hamna utanför kanten.
- **Samma kommandon i alla vyer.** De som hör till ett enda trafiksätt visas bara i det trafiksättet.
- **Räknare för QSO och rutor** för det trafiksätt som används.
- **Loggfönstret sorterat efter datum och tid** (IC8FAX).
- **Färg på alla rader** (IK3BNO, Emiliano): på från början, och en gång även för den som uppdaterar.
- **Vattenfall med skalan överst** (IC8AIK, Mario): valfritt, i knappen för linjer och tid i spektrumet.
- **Mörka teman:** det gröna för «redan kört» är mörkare och texten går att läsa.
- **Mindre anropssignaler mellan < >** (IZ7NLJ): ett val i menyn Visa, av som standard. Långa rader tar mindre plats och landet är lättare att läsa.
- **Frekvenslistan** (IZ7NLJ): i Inställningar › Allmänt väljer du typsnitt och justering. Sidan Frekvenser har tre inre flikar och filtren Band och Mod, och går att läsa även på 1024x768.
- **JTDX-vyn** (IZ7NLJ): listen mellan de två avkodningsfönstren kan dras längre åt höger.

## Radio och SDR

- **Klick på trafiksättet** (IK0NHT, Pierluigi): sätter radion tillbaka i dataläge om ett annat program har lämnat den i LSB eller CW.
- **IC-7610 som SDR** (IK0XBX): ett enda val, «IC-7610 (automatiskt)», hittar själv rätt väg.
- **KiwiSDR och SDR i nätverket:** klistra in webbsidans adress; de senast använda mottagarna och favoriterna sparas.
- **MAP65 och QMAP med fler mottagare:** RTL-SDR, Airspy, HackRF, SoapySDR och HPSDR, även med två antenner. Linrad fungerar som förut. De följer radion även när SDR:en sitter på dess MF-utgång.
- **Bredband i flikar** (IK0NHT): HF och 50 MHz, VHF med transverter, MAP65 och QMAP, var och en med egna kanaler.
- **MSKMAP, experimentellt:** ett separat program som avkodar MSK144 över SDR:ens hela bredd. Dubbelklicka på en station så går NBMODES dit med anropssignalen ifylld; TX slår du på själv.
- **Profiler** (DK5EW): anropssignal och lokator är redan ifyllda, och en knapp skapar profilen för en annan radio. **Gör om till en profil för en radio…** ger en egen radio och eget ljud till en profil som bara ändrade anropssignalen.

## Nätverk och logg

- **LiveCQ av N6NU:** du kan skicka dina avkodningar och läsa andras. Avstängt som standard.
- **DX cluster** (IC8FAX): valfritt teckensnitt, inställningar i samma fönster, automatisk spot av varje QSO (avstängt som standard).
- **LoTW** (DD0VF, Steffen): ett valfritt slutdatum, och alternativen går även att öppna från Filter.
- **QRZ och Club Log** (IU8MHG, Gianni): mellanslag som följt med när nyckeln kopierades tas bort, och nyckeln kan skrivas in igen från menyn.
- **Importera QSO:n från Log4OM och CQRLOG:** frekvens, dag och tid är rätt. Har du redan importerat från CQRLOG eller en annan SQLite-logg, ta bort de QSO:na före en ny import, annars blir de dubbla.
- **Noggrannare amerikansk delstat:** när en lokatorruta täcker flera delstater används lokatorn från CALL3, och delstaten skrivs även i loggen. **Fyll i saknade amerikanska delstater…** i Loggfönstrets meny kompletterar de gamla QSO:na: den visar siffrorna och frågar först.
- **Sparade WAV-filer** även i bara **1 dag**: Fil › Spara › Behåll sparade WAV-filer.

## Lättare

- Sparandet av CALL3.TXT varje timme går från cirka 3,5 till 0,3 sekunder. Kommandopanelen mäts inte längre om vid varje start och slut av TX. Utanför FT8 och FT4 frigörs cirka 50 MB.

De här funktionerna har testats på en PC, ännu inte i luften. Om du använder dem, berätta gärna hur det gick.

# Nytt i 1.11.0

1.11.0 städar upp i gränssnittet (en enda ☰-meny i alla vyer, samma kommandon i alla vyer, verktygstips i menyerna), hämtar markeringen från JTDX och en mycket mer komplett import av inställningarna, gör de automatiska uppdateringarna och rensningen av sparade filer säkra och lägger till rotorn på de heta punkterna, KiwiSDR och SpyServer samt textfönster för klustret och flygplanen. Så länge en ny funktion är avstängd är avkodningar, filer och skärm som förut.

## Så går du över till 1.11.0 (läs detta först)

- **Har du 1.9.0 eller 1.10.0 måste du installera 1.11.0 eller senare en gång för hand.** De versionerna ser inte det nya uppdateringspaketet (`.nbmpkg2`). Ladda ner installationsprogrammet från NBMODES-IC8TEM:s versionssida (Releases) på GitHub: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) för 64-bitars Windows, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) för 32-bitars Windows, alltså samma typ som du hade. Installera det ovanpå den gamla versionen: inställningar och logg finns kvar.
- **Därefter kommer uppdateringarna automatiskt, med bekräftelse**: NBMODES laddar ner och kontrollerar den nya versionen själv, frågar sedan **Install now?** (Installera nu?) och installerar bara när stationen är i vila (se «Automatiska uppdateringar» i kapitlet **Kontrollverktyg**).
- Det nya paketnamnet skyddar dem som använder 32-bitarsversionen: förut riskerade de att få 64-bitarspaketet, och då startade NBMODES inte längre.

## En enda ☰-meny och verktygstips i menyerna

- **En enda meny i alla vyer.** I normal vy och JTDX-vy har den blå listen överst bara **☰ Meny** (orden Fil, Visa, Avkoda… finns inte längre där); i kompakt vy och MSHV-vy finns den vanliga knappen **☰**. **Ctrl+Skift+M** öppnar den i alla vyer. Överst finns **Automation** (automatisering) med Multi Answer, Jakt W&P+, Wait and Pounce, Svar på CQ, DXpedition Fox/Hound, Lokatorer och DXCC; därunder som förut Fil, Visa, Avkoda, Tillbehör, Verktyg, Profiler och Hjälp. Posterna i Automation finns kvar även i Tillbehör. I den här handboken betyder «Fil › …» «☰ › Fil › …». Kortkommandona är desamma.
- **Menu tooltips** (verktygstips i menyerna): om du håller musen still över en menypost ser du vad den gör, om den får dig att sända och varför den är grå. Du stänger av dem med **☰ › Visa › Menu tooltips** (på som standard).
- I fönster med flikar kapas flikarnas namn inte längre.

## Vyerna: samma kommandon överallt

- **Ett kommando är detsamma i alla vyer**: **Auto Seq**, **Endast CQ**, **F Tol**, **Tx CQ** och **Lås Tx-frekv** (i JTDX-vyn heter det **Tx/Rx Split**) fungerar likadant i alla vyer, och kopiorna är grå när det riktiga kommandot är grått. Om en vy inte visar ett kommando som är på säger den det: **⚠ Active, not shown here: …** (aktivt, visas inte här: …).
- **Profil, Läge och Band i den blå listen**: **profilväljaren** med profilens namn (med «+» för att skapa en ny profil) finns i den blå listen överst, direkt efter titeln och före ☰ Meny. Om den blå listen är för smal (fönster under ungefär 900 pixlar) ger profilväljaren plats åt en knapp med profilens namn längst ner i fönstret; i kompakt vy och MSHV-vy finns knappen i den nedre remsan. Raderna Läge och Band kan döljas med **Visa › Show the Mode and Band rows** (visa raderna Läge och Band) eller med **Inställningar › Diverse › Mode and Band rows:** (raderna Läge och Band), med värdena **Automatisk**, **Always shown** (alltid visade) och **Always hidden** (alltid dolda). Med **Automatisk** (standard) döljs de när fönstret är smalare än 1100 pixlar; när de är dolda visas rullgardinslistorna **Läge** och **Band** i den blå listen, med samma trafiksätt och band som knapparna.
- **Normal vy i små fönster**: under ungefär 1440×900 fälls Status-kolumnen ihop till en knapp **Status**; under 1100 pixlar blir avkodningsfönstren bredare.
- **Kompakt vy**: med Multi Answer avstängt finns rutan **Commands** (kommandon) med kortets kommandon, och under knapparna alltid **Vol RX**, **Vol TX** och **Lås Tx-frekv**.
- **JTDX-vy**: avdelaren mellan avkodningarna och den högra delen kan flyttas och sparas; Fox-kortet visas helt vid 1024×768.
- **JTDX-vy med tre kolumner**: på 15"-skärmar (1366×768, 1280×720) står Bandaktivitet, Rx-frekvens och kommandona sida vid sida. **JTDX view, two columns** (JTDX-vy, två kolumner) är det andra valet i **☰ › Visa › Huvudfönstrets layout**: avkodningarna sida vid sida i full bredd och kommandona i en remsa under dem. Upp till 1366 pixlar är Multi Answer-kortet mer kompakt.
- **Maximerat fönster vid första starten**: första gången öppnas huvudfönstret maximerat; sedan öppnas det igen så som det var när det stängdes.
- **MSHV-vy**: när utrymmet är knappt ger spektrumet vika först, så att avkodningar och kommandon förblir hela; vid byte till MSK144 hoppar kommandona inte längre ur sin plats.
- **Smalare spektrum**: på 4:3-skärmar går vattenfallet ner till 0–3000 Hz på 1024 pixlar, rubriken radbryts och rutan **Scale** (skala) finns som i JTDX.
- **Ljudspektrum från 0 till 3000 Hz** som standard: första gången spektrumet öppnas visar det 0–3000 Hz och **Start** syns alltid i rubriken. **Avkodningen** når dock alltid minst 4000 Hz: signaler över 3000 Hz avkodas även om du inte ser dem i spektrumet.
- **MS-displayen i ett eget fönster**, en tredjedel mindre, med samma textstorlek.
- **Rullhjulet först efter ett klick**: Vol RX, Vol TX, AGC och nivå ändras med rullhjulet bara efter ett klick på reglaget, så att du inte ändrar dem av misstag när musen passerar över dem.

Se kapitlet **Huvudfönstret**.

## Fox, Hound, SuperFox och SuperHound i alla vyer

Undermenyn **DXpedition (Fox/Hound)** i **☰ › Automation** och i **☰ › Avkoda › Läge** har ett enda markerat val (Av, Hound, SuperHound, Fox, SuperFox), plus «Automatisk Hound när en Fox hörs» och «Känn igen SuperFox i normal FT8»; en röd knapp visar läget. Med Fox eller SuperFox stängs Multi Answer av och kommer tillbaka med vanlig FT8. När du lämnar FT8 stängs Fox och Hound av av sig själva, tillsammans med Aktivera Tx.

## Filter, Bypass, markering och röda rader

- **Knappen Bypass** i rubriken på Bandaktivitet, i alla vyer: den visar allt en kort stund; den är aldrig på samtidigt med Filter och CQ/73.
- **Samma lyssningsblock i alla vyer**: Djup, NB2, ZAP, AGCc, Filter, Bypass, CQ/73 och **More…** (mer…), och menyn **☰ › Avkoda** är ordnad i samma grupper (**Signal cleaning** (signalrensning), **Lines to show** (rader som visas), Meteorscatter). Inget alternativ har tagits bort.
- **Highlight callsigns, grids and countries** (markera signaler, rutor och länder) som i JTDX: raderna du letar efter visas med kursiva versaler i den färg du väljer, utan att något döljs. I JTDX-vyn markerar de tre raderna «signaler / rutor / länder» nu i stället för att dölja.
- **Den som anropar dig är alltid röd**: röd bakgrund och svart text i alla vyer och fönster.
- **Filterrutor utan längdgräns**, och det korta landsnamnet fungerar också i DXCC-filtren («Germany»).
- «Endast CQ/73» filtrerar också i SWL-vyn och på de bekräftade AP-raderna.

Se kapitlet **Färger, aviseringar och filter**.

## Mer komplett import från JTDX

**☰ › Fil › Importera inställningar från WSJT-X / JTDX / MSHV…** hämtar nu från JTDX båda färguppsättningarna (ljus och mörk), meddelandefiltren, listorna över Eftersökta, larmen och lokatorn med upp till 8 tecken; med TCI-ljud slår den också på TX-ljud via TCI. Den hämtar också de eftersökta länderna (även WAE-enheterna), JTDX-filtren som döljer signaler eller länder (om de var på i JTDX), **Hide partially transmitted messages** (dölj delvis sända meddelanden) och antalet FT8-pass. Lösenord och token tas aldrig med. Se kapitlet **Installation och första start**.

## Avkodning

- **Sammansatta signaler**: ett extra minne i den flertrådiga FT8-avkodaren, på som standard, hittar fler rader med sammansatta signaler eller «< >».
- **JTDX rc9-frontend** och **WSJT-X b8 dessutom**: två experimentella alternativ i FT8-avkodaren, av som standard.
- **MSK144**: en ping avkodas bara en gång, inga dubbla rader.
- **Uppslag av lokator** (knappen **Slå upp**, Ctrl+L, dubbelklick) även efter en miljon rader i CALL3.TXT: förut hittades inte signalerna efter OM6KDD.
- **Avkodning minst upp till 4000 Hz**: även den sena fasen och den andra SDR-kanalen, som förut stannade vid 3200 Hz.
- **Tx CQ grått direkt** när signalen blir sammansatt, även när Inställningar stängs och när underprofilen byts; CQ-frekvensen kan bara skrivas in med **Tx CQ** på.
- **Två NBMODES öppna**: den sena fasens avkodningar blandas inte längre mellan de två kopiorna.

## Radio och CAT

- **TX på samma frekvens som DX-stationen**: den nya rutan **Allow TX on the same frequency as the DX** (tillåt TX på samma frekvens som DX-stationen) i gruppen **Beteende** under *Inställningar › Allmänt* är **på som standard**, även för dem som uppdaterar. I FT8 och FT4 är WSJT-X:s anti-QRM-stopp borta: anropar du DX-stationen på dess egen frekvens och den svarar någon annan, fortsätter sändningen. Stoppet finns kvar i Fox/Hound, i tester, med Jakt W&P+ och med Multi Answer. Vill du ha WSJT-X:s och JTDX:s beteende, avmarkera rutan. Önskat av IK0NHT.
- **Slå på och av radion** från programmet, som i JTDX: **☰ › Verktyg › Radio power** (radio på/av) och två rutor i **Inställningar › Radio**.
- **Split «Fake It»**: en VFO B som blivit kvar från annan användning blir inte längre sändningsfrekvens; sändningsfrekvensen kontrolleras före PTT.
- **Utan CAT** startar programmet igen från den senast använda frekvensen.
- **ALC**: gränsen för Vol TX står fast och sjunker inte längre med radioapparater som bara skickar ALC som 0 eller 100 %.
- **Dubbelklick på en spot med Aktivera Tx på**: bandet byts och Aktivera Tx stängs av, så att det gamla meddelandet inte går ut på det nya bandet.
- På Linux är rullgardinslistan med ljudkort en vanlig lista med rullningslist.
- **Radioapparater på TCI**: om SDR-programmet (ExpertSDR, Thetis…) slutar svara medan anslutningen fortfarande är öppen, eller om RX-ljudet inte längre kommer fram, märker NBMODES det, säger det i statusraden och återansluter av sig själv var 5:e sekund; den sänder inte förrän anslutningen är tillbaka.
- **En andra NBMODES på samma radio**: om en annan NBMODES redan styr samma radio (samma COM-port eller samma TCI) startar den andra kopian **utan CAT, bara lyssning**: den tar emot ljudet, styr inte radion och sänder inte. Inställningarna ändras inte.
- **CAT fast i drivrutinen**: om radion inte svarar på 45 sekunder säger en varning vad du ska göra (dra ur USB-kabeln några sekunder); NBMODES återansluter av sig själv. Länken **Detaljer** i den röda rutan visar de senaste Hamlib-meddelandena, och Hamlib-felet skrivs i en enda mening.
- **Kopia som hängt sig vid start**: om en kopia av NBMODES har hängt sig vid stängningen kan du stänga den vid start och starta normalt.
- **Klockan rättas av sig själv**: om datorns klocka går före eller efter mäter NBMODES det med NTP-servern (eller, om ingen server svarar, med avkodningarnas genomsnittliga DT) och rättar upp till 3 sekunder för mottagning och sändning, utan att röra Windows-klockan. Se «Klocka och period» i kapitlet **Huvudfönstret**.

## Logg

- Efter varje loggat QSO säger statusraden «QSO with … logged (band trafiksätt)» (QSO med … loggat).
- RX-frekvensen i loggen beräknas med RX-ljudet, och fältet **TX Frequency** (TX-frekvens) finns i fönstret **Logga QSO**: idéer från PA1HD för QO-100.
- Loggfönstret uppdateras efter varje QSO.

## SDR, bredbandsavlyssning, kluster och flygplan

- **KiwiSDR** (I/Q och ljud) och **SpyServer**: nätverksmottagare, bara mottagning.
- Fliken **DX alerts** (DX-larm) i HF-bredbandsavlyssning: en rad för varje DX-station att anropa, med de band och trafiksätt där den hörs.
- **Dubbel avlyssning SDR + radio** med korrekta räknare och en broms för avlägsna mottagare.
- **ExtIO med samma arkitektur som programmet**: 64-bitars NBMODES (x64) läser in 64-bitars ExtIO-DLL:er, 32-bitars NBMODES (x86) läser in 32-bitars ExtIO-DLL:er (nästan alla som gjorts för HDSDR). En DLL med fel arkitektur ger ett tydligt meddelande: installera den NBMODES som har samma arkitektur som DLL:en.
- Fönstret **Telnet cluster** (Telnet-kluster) med serverns text och fönstret **Aircraft data** (flygplansdata) med varje utbyte med airplanes.live, VHF e Superiori och OpenSky.
- Andra kanalen och breda kanaler i en egen tråd: ungefär en fjärdedel mindre CPU med fyra kanaler eller fler.

## Rotorn och fönstret «Station»

- **☰ › Verktyg › Station (rotator, power, SWR)…** (station: rotor, effekt, SVF): rotor (knapparna Turn, Stop, To DX, Long path) och radions effektmätare i ett fönster.
- **Rotor på de heta punkterna A/B** i meteorscattersätten, med den sida som valdes i början av skeden.

## Makron som i MSHV

Makrona Tx1–Tx7 som i MSHV, även för MSK144, FT8, FT4, Q65 och JT65, finns på fliken **Tx-makron** i Inställningar; **☰ › Verktyg › MS macros (as MSHV)…** (MS-makron som i MSHV) öppnar den fliken. Standardmakrona ger samma meddelanden som förut.

## Minne på datorer med lite RAM

- **Vattenfall och grafikkort**: med vissa grafikkort fortsatte vattenfallet som ritas av GPU:n att ta minne. Nu märker NBMODES det, flyttar ritningen till processorn och säger det i statusraden. Med **☰ › Visa › Utseende › Ritning av vattenfall och spektrum › Automatiskt (GPU om lämplig)** provar den GPU:n igen efter 7 dagar; med **Alltid med GPU:n** stannar den på GPU:n.
- **Panelernas historik**: på datorer med 4 GB RAM eller mindre behåller avkodningspanelerna de senaste 1000 raderna (2000 till och med 1.13; i 32-bitarsversionen med mer än 4 GB är det 2000), så att minnet inte växer under långa sessioner.
- **Snabbare CALL3.TXT**: den läses på en bråkdel av en sekund, den sena fasen håller ingen extra kopia av den i minnet, och filen sparas högst en gång i timmen och vid stängning.

## Stängning, häng och loggar

- **Inget mer häng vid stängning**: på radion väntas det högst 10 sekunder och CALL3.TXT skrivs i bakgrunden; NBMODES stängs även om radion eller en anslutning inte svarar.
- **Varning vid häng**: om NBMODES står fryst i 60 sekunder säger ett fönster «NBMODES is not responding» (NBMODES svarar inte) det och förbereder på skrivbordet en zip-fil för support att skicka till IC8TEM. Du kan välja **Wait** (vänta) eller **Stäng**.
- **«Preparing the callsign list…»** (förbereder signallistan…): den här raden visas i statusraden medan NBMODES läser in signallistan igen, så att det inte ser ut som om programmet har frusit.
- **Detaljerade loggar**: de senaste 30 dagarna sparas, sedan tas de bort av sig själva.

## Säkrare uppdateringar och sparade filer

- **Uppdateringar med bekräftelse**: bara officiella versioner, inget token att skapa, aldrig under sändning, en enda nedladdad kopia, en säkerhetskopia före installationen och återgång till föregående version om något går fel.
- **Rensning av sparade filer**: «Ta bort sparade filer efter 30 dagar» och «Behåll sparade WAV-filer» tar bara bort filerna med de namn som programmet ger dem; förut tog den första bort allt gammalt i mappen.
- **Kontroll av uppdateringar högst en gång om dagen** (till och med 1.12): NBMODES frågar inte GitHub vid varje start; **Kontrollera nu** kontrollerar alltid direkt.
- **Startskärm**: om du har kryssat i **Do not show this again** (visa inte detta igen) visas den igen en gång med varje ny version; nu tar rutan alltid emot klicket.

## Senaste tilläggen i 1.11.0

- **På datorer som inte hänger med** (punkt 490): Den första avkodningen går upp till 3000 Hz i stället för 4000, sedan minskas antalet pass och känsligheten; när datorn har utrymme igen går den av sig själv tillbaka till 4000 Hz. Se avsnittet **Långsamma datorer: färre kandidater**.
- **JTDX-vy** (punkt 500): Under **Slå upp** och **Lägg till** läser du DX-stationens azimut och avstånd (**Az** och **km**; i MS-sätten även **HOT** och **El**), som i JTDX. Knapparna Tx1–Tx6 går att läsa med ett smalt fönster, och det avskilda fönstret **Status och avkodning** öppnas bredvid huvudfönstret.
- **Kompakt vy: «Vem tar emot mig»** (punkt 503): Med Multi Answer avstängt visar kortet **Vem tar emot mig** de senaste stationerna som har tagit emot dig enligt PSK Reporter (signal, dB, avstånd, minuter sedan); «senaste/längst bort» ändrar ordningen och ⧉ öppnar hela listan, som också finns under **Fönster › Stationer som tar emot mig (PSK Reporter)**.
- **Inga röda och blå markeringar** (punkt 502): De röda (DX-stationens signal) och blå (DX-stationens lokator) markeringarna som kom från WSJT-X Improved är borttagna i alla vyer; de två rutorna är borta från Inställningar.
- **Multi Answer** (punkt 499): En station från kön som aldrig svarar lämnas efter 3 anrop; en som redan har svarat följer inställningen «Försök per slot innan den lämnas». Om den anropar igen hamnar den tillbaka i kön. Om du byter band med radions ratt stannar Multi Answer och Jakt W&P+.
- **FT-847** (punkt 504): Kryssa i **Läs och visa PWR och SWR** (Inställningar › Radio) och ställ radions METER-knapp på PO: Vid TX visar NBMODES effekten som JTDX (ungefärliga watt). Effekten på FT-847 går inte att ställa in via CAT: I stället för reglaget **Effekt** finns texten «Effekt: på radion».
- **CAT-port** (punkt 499): Om COM-porten för CAT försvinner återansluter NBMODES av sig själv när den kommer tillbaka (TX förblir avstängt). Ett fel läge på radion rättas av NBMODES (punkt 497). **Testa CAT** i en kopia som bara lyssnar förblir röd («Radion används redan») (punkt 491).
- **Hjälp och första start** (punkt 491): **Hjälp › Visa startskärmen igen**; vid första starten av en ny version visas, bara en gång, ett litet fönster med nyheterna och knappen **Öppna handboken**; den andra MS-displayen har egna inställningar; JTDX-importen tar också med på- och avslagning av radion (RigPower); support-zip-filen heter `NBMODES-support-…zip`.
- **Fast under sändning** (punkt 494): Om NBMODES fastnar i mer än 15 sekunder under sändning släpper det själv PTT och ljud och stänger av **Aktivera Tx**: Sändningen startar inte igen förrän du slår på den på nytt.
- **Disk** (punkt 494): De detaljerade loggarna överstiger inte 200 MB totalt; med mindre än 500 MB ledigt på disken tar NBMODES bort de sparade WAV-filer som är äldre än en dag (aldrig de från den senaste dagen).
- **Ljud och viloläge** (punkt 495): Om ljudet står still kommer en varning efter 5 sekunder och ett nytt försök; efter viloläge stänger NBMODES av **Aktivera Tx** och återansluter radio och ljud (en klockrättning är inte viloläge); om UDP-porten redan är upptagen erbjuder ett fönster nya portar eller letar efter andra.
- **Självreparation** (punkt 496): En avkodare som stängs startar om av sig själv; en låst ADIF-logg: reservfil och nytt försök; fönster utanför skärmen kommer tillbaka till skärmen. Om antivirusprogrammet sätter avkodaren eller någon av dess DLL:er i karantän stängs inte NBMODES: En varning säger vilken fil som saknas och hur du återställer den (eller installerar om), med knappen **Försök igen**; så länge den saknas påminner en fast röd text om det, och ett klick på den öppnar varningen igen.
- **Minne, ALL.TXT, dubbletter, .ini** (punkt 497 och 499): 32-bitarsversionen med lite minne frigör en del och varnar en gång; ALL.TXT är en fil per månad; ett dubbelt QSO loggas ändå med en varning; en skadad .ini med inställningar ersätts av sig själv med säkerhetskopian.
- **Tester (`--test-mode`)** (punkt 492): NBMODES laddar inte ner något från internet (CALL3, LoTW, cty.dat, Hamlib, exempel, DXpedition-kalender). Inlärda lokatorer hamnar i `CALL3-in-attesa.txt` och i CALL3.TXT vid stängning; en CALL3.TXT med dubbla block på slutet städar upp sig själv utan att förlora poster; manuella, fasta och klusterposter ändras inte längre med spotarna.

### Så använder du JTAlert med NBMODES-IC8TEM

JTAlert känner ännu inte till NBMODES-IC8TEM vid namn: Vid start letar det efter WSJT-X (`wsjtx.exe`) och tar UDP-porten från dess inställningar. Starta därför WSJT-X en gång, före NBMODES.

1. Notera i WSJT-X under Inställningar › Reporting adressen och porten för «UDP Server» (oftast `127.0.0.1` och `2237`); låt «Accept UDP requests» vara på.
2. Skriv i NBMODES, på samma flik, **samma adress och samma port**, med «Accept UDP requests» och «Identify as WSJT-X over UDP» på. Stäng NBMODES.
3. Starta WSJT-X och sedan JTAlert; vänta tills det har kopplat upp sig.
4. Stäng WSJT-X; **låt JTAlert vara igång**.
5. Öppna NBMODES: Efter några sekunder får JTAlert avkodningar, larm och loggade QSO, och ett dubbelklick på en signal i JTAlert besvarar den i NBMODES.

Kör aldrig WSJT-X och NBMODES samtidigt på samma UDP-port eller samma radio. Porten måste vara densamma i båda, och JTAlert läser den bara vid start: Om du ändrar den, stäng allt och starta om. Om du startar om JTAlert, upprepa steg 3–5. Låt «Identify as WSJT-X over UDP» vara på. Med `--rig-name` använder du samma namn för båda. JTAlert 2.100 och senare går inte på Windows 7 eller 8.

## Tack för den här versionen

Tack till upphovsmännen till idéerna bakom filtren **NB2** (NR0V, LZ2HV, DL2FW) och **ZAP** (K1JT och WSJT Development Group), till PA1HD för idéerna till QO-100 och till testarna som har provat den här versionen: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY och de andra. Testarna finns också i kapitlet **Tack**.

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

1. Kör installationsprogrammet `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (64-bitars Windows) eller `…-windows-x86-setup.exe` (32-bitars Windows) och följ stegen. NBMODES installeras bredvid WSJT-X och JTDX utan att röra dem: mappar, inställningar och loggar hålls åtskilda. Har du 1.9.0 eller 1.10.0, läs «Så går du över till 1.11.0».
2. Installationsprogrammet innehåller inte SDRplay-API:t eller Icoms DLL för ExtIO: behöver du dem, ladda ner dem från tillverkarnas webbplatser.
3. Vid första starten körs det **automatiska acceptanstestet**: det kontrollerar ljud, CAT, avkodaren på test-WAV-filer, mappar och nätverk, och skriver resultatet i den detaljerade loggen (rader `COLLAUDO`). Det sänder aldrig.

## Startskärmen och huvudfönstret vid första starten

Medan NBMODES startar visas **startskärmen**. Om du kryssar i **Do not show this again** (visa inte detta igen) ser du den inte längre, men från 1.11.0 visas den igen **en gång med varje ny version**. Vid första starten öppnas huvudfönstret **maximerat**; sedan öppnas det igen så som det var när det stängdes.

## Guidad första start

Vid första starten föreslår ett fönster, steg för steg, att:

- **importera inställningarna** från WSJT-X, JTDX eller MSHV (**Fil › Importera inställningar från WSJT-X / JTDX / MSHV…**). De andra programmens filer läses bara: du ser en förhandsvisning och inställningarna gäller när du trycker OK. Från JTDX kommer också färgerna (ljusa och mörka), meddelandefiltren, listorna över Eftersökta, larmen och lokatorn med upp till 8 tecken, de eftersökta länderna (även WAE-enheterna, som IT9 Sicilien), JTDX-filtren som döljer signaler eller länder (bara om de var på i JTDX: signalerna hamnar i ignoreringslistan, länderna i DXCC-filtren), **Hide partially transmitted messages** (dölj delvis sända meddelanden) och antalet FT8-pass; lösenord och token tas aldrig med;
- **importera loggen** från QLog, Log4OM, CQRLOG eller från en ADIF-fil (**Fil › Logg › Importera QSO:n**). Originalloggen rörs aldrig;
- kontrollera **anropssignal, lokator och ljudkort**. Om ljudkortet saknas säger en varning det direkt.

För att göra om allt från början, använd **Fil › Guidad omkonfiguration…**, som går igenom samma steg.

## Stationsprofiler

Om du använder flera radioapparater eller stationer är varje WSJT-X-konfiguration en **profil**. Menyn **☰ › Profiler** listar dem: den aktiva är markerad, de andra aktiveras med ett klick (radio, ljud och alla profilens inställningar byts samtidigt).

**Underprofiler per anropssignal** är något annat: de ändrar bara anropssignal och lokator (till exempel IC8TEM hemma och IC8TEM/P portabel), och avkodningarna finns kvar. I normal vy och JTDX-vy väljer du dem med **profilväljaren** i den blå listen överst, direkt efter titeln: dess meny listar profilerna (den aktiva är markerad) med **New profile…** (ny profil…), **Edit this profile…** (redigera den här profilen…) och **Delete this profile…** (ta bort den här profilen…), och **«+»** bredvid skapar en ny. Om den blå listen är för smal (fönster under ungefär 900 pixlar) ger profilväljaren plats åt en knapp med profilens namn längst ner i fönstret; i kompakt vy och MSHV-vy finns knappen i den nedre remsan. Bytet nekas medan du sänder eller har ett halvfärdigt QSO.

# Huvudfönstret

## Fönstrets delar

- **Bandaktivitet** (till vänster): alla avkodningar i perioden.
- **Rx-frekvens**: raderna på din mottagningsfrekvens och i pågående QSO.
- **Kommandokortet**: meddelandena Tx1–Tx6, frekvens, klocka, stora knappar (Aktivera Tx, Stoppa Tx, Övervaka, Justera), volym RX och TX.
- **Högerkolumnen**: de hopfällbara korten **Status**, **Köer och listor**, **Avkoda**, FT8 Activity och Filter. Dra i remsan vid kanten för att göra den bredare eller smalare; dubbelklicka för att återgå till automatisk bredd.
- **Knappar för trafiksätt och band**: överst eller till höger i en kolumn (**Visa › Band och lägen till höger**). Med **Visa › Mod- och bandknappar…** väljer du vilka knappar som visas. Om raderna inte får plats, eller om **Visa › Show the Mode and Band rows** (visa raderna Läge och Band) är av, blir **Läge** och **Band** rullgardinslistor i den blå listen överst (*Inställningar › Diverse › Mode and Band rows:* Automatisk / Always shown / Always hidden; Automatisk döljer raderna när fönstret är smalare än 1100 pixlar).
- **Spektrum**: som standard visar det 0–3000 Hz; avkodningen når ändå minst 4000 Hz (även den sena fasen och den andra SDR-kanalen; den nedre gränsen följer **Start**).

## Automatisk layout och små skärmar

**Visa › Huvudfönstrets layout** har tre val:

- **Automatisk**: NBMODES väljer layout efter fönstrets bredd och höjd;
- **Bandaktivitet i full höjd**: avkodningar till vänster i full höjd, kommandon till höger;
- **Klassisk**: WSJT-X:s layout.

I samma meny, avsnittet «Visa», väljer du vy: **Normal vy**, **Kompakt vy**, **MSHV-vy** eller **JTDX-vy**. Sedan 1.11.0 är kommandona desamma i alla vyer; ett kommando som är på men inte visas i vyn listas som **⚠ Active, not shown here: …** (aktivt, visas inte här: …).

**JTDX-vyn** är som i JTDX: Bandaktivitet till vänster i full höjd, kommandona över och under Rx-frekvens, med smala knappar. Från 1.12.0 finns formerna med tre och med två kolumner inte längre.

Om den valda layouten inte får plats använder NBMODES den närmaste som får plats och skriver det i loggen (raden «Disposizione finestra»).

### Kompakt vy (två NBMODES sida vid sida)

**Visa › Kompakt vy** (Ctrl+Skift+P) är till för att ha två NBMODES bredvid varandra på en 1920×1080-skärm, till exempel en per radio. I stället för menyraden och knapparna finns en enda rad:

- **☰** öppnar menyn, samma som i alla vyer (även med Ctrl+Skift+M), med **Automation** överst;
- **instansens namn** (det som angavs med `-r`, till exempel `nbmodes.exe -r "IC-9700"`) i sin färg; färgen är också radens överkant och ändras med **Visa › Instansens färg…**;
- rullgardinslistorna **Band** och **Trafiksätt**, sedan frekvens, UTC-tid, TX-period, ljudnivå och CAT-status.

Bandaktiviteten tar hela höjden till vänster; till höger finns Rx-frekvens, kommandokortet och under det **Multi Answer** (avstängd: ett litet kort med **Slå på**); med Multi Answer avstängt finns rutan **Commands** (kommandon) med kortets kommandon, och under knapparna alltid **Vol RX**, **Vol TX** och **Lås Tx-frekv**. Korten Status, Köer och listor och Avkoda, teckenförklaringen och knapparna försvinner. I WSPR finns kortkolumnen kvar. Tryck Ctrl+Skift+P igen för att återgå till hela fönstret.

På skärmar mindre än 1600×900 har **Inställningar › Allmänt › Skärm** posten **Liten skärm**: smalare knappar och fält och typsnittet MS Shell Dlg 2 i 8 punkter. Med **Automatisk** bestämmer programmet vid start.

## Statuskortet

Kortet **Status** visar i ett rutnät: radio och CAT, TX, effekt och SVF, pågående aktivitet, senaste sändning, Doppler, nätverk, ljud, användning av RAM och CPU. Om radion inte svarar, om ljudet saknas i mer än 10 sekunder eller om CAT tappar svar visas varningen här och inte i ett popup-fönster.

## Klocka och period

- Den stora **UTC-klockan** visar datorns tid. Avvikelsen från NTP-servern («NTP +0.03 s», som standard `pool.ntp.org`, ändras med högerknappen) står i remsan längst ner till höger och blir röd över ±0,5 s.
- **Automatisk korrigering av klockan** (sedan 1.11.0): NBMODES mäter klockan med NTP-servern (eller, om ingen server har svarat på mer än 30 minuter, med den genomsnittliga DT:n för FT8/FT4-avkodningarna) och **rättar den av sig själv** upp till ±3 s, ett steg per period, aldrig medan du sänder eller justerar. Den förskjuter bara sina egna perioder (mottagning, sändning, avkodningarnas UTC-tid); Windows-klockan rörs inte. Korrigeringen sparas inte. Ett litet fönster uppe till höger i huvudfönstret varnar utan att blockera något, till exempel «⚠ Klockan går 0.72 s före (NTP)», med knapparna **Correct … s** (korrigera) och **Remove correction** (ta bort korrigeringen) och rutan **Korrigera automatiskt**. Om klockan avviker mer än 3 s säger den att du ska rätta Windows-tiden (*Inställningar › Datum och tid › Synkronisera nu*).
- **Högerklick på NTP-avvikelsen** i den nedre remsan: **Korrigera automatiskt** (på som standard; när den är av varnar NBMODES bara), **Remove correction (… s)** (ta bort korrigeringen) och **NTP-server...** för att välja en annan server.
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
- **Radio power** (radio på/av): **☰ › Verktyg › Radio power** slår på och av radion, som i JTDX (två rutor i *Inställningar › Radio*).
- Med split **Fake It** tas en VFO B som blivit kvar från annan användning inte längre som sändningsfrekvens.
- **Radion svarar inte** (sedan 1.11.0): den röda rutan «Fel i riggstyrningen» har länkarna **Inställningar**, **Hitta CAT-inställningar…** och **Detaljer** (de senaste Hamlib-meddelandena). Om radion inte har svarat på 45 sekunder (anslutningen har fastnat i drivrutinen för dess port) säger en varning att du ska dra ur radions USB-kabel några sekunder (eller stänga av och slå på radion); NBMODES återansluter av sig själv var 5:e sekund, efter den första minuten var 30:e sekund, och sändningen förblir av tills du slår på den igen.
- **TCI** (sedan 1.11.0): om SDR-programmet slutar svara medan anslutningen fortfarande är öppen begär NBMODES RX-ljudet igen efter 10 sekunder och stänger efter 20 sekunder utan livstecken anslutningen och återansluter av sig själv var 5:e sekund, aldrig medan du sänder. Rutan «TCI connection lost» (TCI-anslutningen förlorad) säger det; inget sänds förrän anslutningen är tillbaka.
- **Stängning och kopia som hängt sig**: vid stängning väntar NBMODES högst 10 sekunder på radion. Om en tidigare kopia fortfarande hänger vid nästa start stänger knappen **Close the stuck copy and start normally** (stäng kopian som hängt sig och starta normalt) den.

### Flera program på samma radio

NBMODES erbjuder en **rigctld-server** (127.0.0.1:4532) och en **TCI-server** (ws://127.0.0.1:41001) åt andra program: **Verktyg › Servrar för andra program**. Det är bättre än en portdelare: om NBMODES ser svar avsedda för ett annat program på sin CAT-port, säger den det i statuskortet («CAT: saknade svar»).

**Två NBMODES på samma radio: bara lyssning** (sedan 1.11.0). Om du öppnar en andra NBMODES med samma radio (samma COM-port, eller samma TCI-adress, port och mottagare) visas rutan «Radio already in use» (radion används redan) och den andra kopian startar **utan CAT, bara lyssning**: den tar emot ljudet (med TCI-ljud inte ens det), styr inte radion och sänder inte; Aktivera Tx, Justera och CQ är grå. Dina inställningar ändras inte: för att styra radion därifrån, stäng den andra NBMODES och starta om den här. Det gäller inte rigctld, Omni-Rig, DX Lab, HRD och FLRig, som redan delar radion; RX1 och RX2 på samma TCI-radio blockerar inte varandra.

## Ljud

Som i WSJT-X. Dessutom har statuskortet en indikator för ingångsnivån och varnar när ljud saknas. Volymerna **Vol RX** och **Vol TX** finns i raden med de stora knapparna; dB-värdet kan skrivas in för hand. **Vol RX**, **Vol TX**, AGC och nivå ändras med rullhjulet bara efter ett klick på reglaget.

## Allmänt: automatisk sekvens

- **TX-vakt**: minuter av sändning utan ingrepp efter vilka sändningen stoppas. Samma värde finns också i huvudfönstret.
- **Upprepningar utan svar** och **sedan CQ**: efter hur många sändningar av samma meddelande utan svar den automatiska sekvensen ger upp (4 som standard, 0 = aldrig). Med *sedan CQ* av (standard) stoppas sändningen (Aktivera Tx av, DX-signalen blir kvar); med *sedan CQ* på rensas DX-stationen och programmet går tillbaka till CQ. Gäller med *Auto Seq* på, inte med Multi Answer, Fox/Hound och tester.
- **Allow TX on the same frequency as the DX** (tillåt TX på samma frekvens som DX-stationen; gruppen **Beteende**, på som standard): i FT8/FT4, om du anropar DX-stationen på dess frekvens och den svarar någon annan, fortsätter sändningen. Av: sändningen stoppas, som i WSJT-X och JTDX. Fox/Hound, tester, Jakt W&P+ och Multi Answer behåller stoppet.
- **MS: ge upp efter**: i slumpmässiga QSO via meteorscatter (MSK144, FSK441, JTMS, ISCAT, JT6M), med Auto på, efter hur många minuter utan en ping från stationen du anropar programmet går tillbaka till CQ (10 som standard, 0 = aldrig).
- **Filtrering av loggen** (under stationsuppgifterna): «Använd aktuell signal» och «Filtrera loggen från datum/tid». De ser till att bara rätt QSO räknas som «körda tidigare».

## Logg och LoTW

LoTW-användare: en signal räknas som LoTW-användare om den laddat upp för mindre än N dagar sedan **eller** efter ett valt datum. LoTW-märket i slutet av raden slås på i **Visa › Utseende**.

# Avkodning

## FT8 och FT4 i tre steg

NBMODES avkodar varje FT8-period vid tre tillfällen:

1. **tidiga avkodningar** vid ungefär 11,8 och 13,5 s, för att se starka signaler direkt;
2. **slutlig avkodning** vid ungefär 14,7 s, den som styr den automatiska sekvensen;
3. **sen fas** (*Avkoda › Sen fas FT8/FT4*): under nästa period, i en separat process, läses samma ljud igen av beta8-avkodaren och av MSHV. Rader som hittas så får **(L)** i anteckningskolumnen och passerar ett filter mot falska avkodningar (format, ALLCALL7/CALL3, signaler hörda den senaste timmen).

Den sena fasen är **automatisk**: den stängs av om den slutliga avkodningen kommer sent eller datorn är vid sin gräns, och slås på igen när allt är i tid. Raderna `FASE TARDIVA` i loggen berättar vad den gjort. I tester gav den omkring 4 % fler rader i FT8.

Sena rader kan klickas som andra. Är en sen rad ett svar till dig och kommer **inom 3 sekunder** från periodens början (1,8 s i FT4), svarar Multi Answer direkt i denna period.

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

### Så fungerar det, steg för steg

Ett FT8- eller FT4-meddelande har 77 bitar: 29 för den första anropssignalen, 29 för den andra och 19 för resten (rapport, lokator, RR73 och meddelandetyp). Sändaren lägger till 14 kontrollbitar och 83 korrigeringsbitar: totalt 174. Avkodaren arbetar så här:

1. Först försöker den utan hjälp. Lyckas det kommer raden utan märke.
2. Annars antar den en del av meddelandet, till exempel de två anropssignalerna, som om den hade tagits emot perfekt, och söker bara resten.
3. Den kontrollerar resultatet: det måste stämma med signalen och med de 14 kontrollbitarna. Annars kommer ingenting. Kontrollen kan ändå ta fel: av en slump passerar ett försök av 16 384, och försöken är många. Därifrån kommer de falska raderna.
4. Går kontrollen bra kommer raden med märket för den använda hjälpen.

| AP | Antagna bitar | Bitar att läsa |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | inga: den kontrollerar bara om meddelandet finns där |

Enligt WSJT-X författare ger AP upp till 4 dB, med något fler falska avkodningar. **a7** och **a8** arbetar på ett annat sätt: de jämför signalen med en lista över hela meddelanden och behåller det mest lika.

### Vilken hjälp den provar i varje skede av QSO:t

Det beror på det valda meddelandet (Tx1…Tx6), för det visar avkodaren vilket svar som är att vänta:

| Valt meddelande | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 och a6 behöver DX-signalen i sitt fält. a7, a8 och a9 har egna regler, som står i tabellen över märken.

### När AP inte kan hjälpa

- **DX-fältet är tomt eller fel.** Tomt: a3…a6 provas inte. Fel: avkodaren söker fel station, och en falsk rad skulle bära just den signalen. Töm fältet när QSO:t är klart.
- **Långt från din frekvens.** a3…a6 söks bara nära din RX-frekvens (i FT8 även TX): har DX flyttat sig, flytta med.
- **Aktivera AP avstängt**, eller sammansatta anropssignaler: med WSJT-X-avkodaren provas en del av hjälpen inte.

### Så bedömer du en AP-rad

Titta på den **lästa** delen, inte den antagna: i «IC8TEM K1ABC R-15 a3» har avkodaren bara läst «R-15». Lita på den om stationen redan fanns där med liknande frekvens och DT, och om meddelandet är det du väntar dig i det skedet av QSO:t. Tvivla på en signal du aldrig har hört, en lokator som inte passar landet eller en konstig DT. Vänta en period till om du är osäker: ett äkta meddelande upprepas oftast, ett falskt nästan aldrig.

### Vad varje märke betyder

Märket säger **vad avkodaren har tagit för givet**: den delen av meddelandet har den inte läst ur signalen, den har antagit den. Resten (de «???») har den verkligen läst. Ju fler delar som tas för givna, desto fler svaga signaler kommer fram, men desto lättare blir raden fel.

I FT8 arbetar två avkodare: den **flertrådiga** (standard, kommer från JTDX) och den från **WSJT-X** (med den flertrådiga avstängd). De letar efter samma saker, med några skillnader som står i tabellen. I exemplen är du IC8TEM och i rutan DX Call står K1ABC (lokator FN42).

| Märke | Vad det tar för givet | När det visas | Hur mycket du kan lita på det, exempel |
|---|---|---|---|
| **a1** | «CQ ??? ???»: bara att det är ett CQ (i tester «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | när du ropar CQ eller inte är i QSO, och efter din 73; med den flertrådiga också när du anropar en DX-station eller skickar rapporten till den | ganska mycket: anropssignal och lokator läses ur signalen; kontrollera en anropssignal du aldrig hört. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: din anropssignal först | med den flertrådiga bara de 2 minuterna efter en av dina sändningar; med WSJT-X när du ropar CQ, anropar en DX-station, skickar rapporten eller 73 | ganska mycket: någon anropar dig, men den anropande stationens anropssignal läses ur en svag signal: kontrollera den. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: din anropssignal och DX-stationens | under QSO:t, med en normal anropssignal (utan konstiga `/`) i rutan DX Call, bara nära din RX- eller TX-frekvens: inom 5 Hz på HF, 15 Hz på 6 och 4 m, 50 Hz från 144 MHz och uppåt (med WSJT-X alltid 50 Hz) | bra: bara rapporten, R:et eller lokatorn återstår att läsa. `IC8TEM K1ABC R-15 a3` |
| **a4** | hela meddelandet «IC8TEM K1ABC RRR» | efter att du skickat R och rapport (Tx3) eller RRR/RR73 (Tx4), på samma avstånd från RX eller TX som a3 | avkodaren kontrollerar bara att meddelandet finns där: oftast rätt, men på en mycket svag signal kan det vara falskt. `IC8TEM K1ABC RRR a4` |
| **a5** | hela meddelandet «IC8TEM K1ABC 73» | som a4 | som a4. `IC8TEM K1ABC 73 a5` |
| **a6** | hela meddelandet «IC8TEM K1ABC RR73» | som a4 | som a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | de två anropssignalerna från en rad avkodad 30 s tidigare (samma period, jämn eller udda), på samma frekvens och med samma DT. Avkodaren provar alla möjliga fortsättningar (rapport, R och rapport, RRR, RR73, 73, lokator) och behåller den tydligaste; var raden innan ett CQ provar den bara samma CQ. Gäller alla stationer, inte bara ditt QSO | bara FT8. Oftast från den sena fasen (MSHV-avkodaren), som «a7 (L)», även med AP av; i huvudavkodaren bara med den flertrådiga avstängd, med AP på och inte i Fox/Hound | medel: har stationen slutat eller bytt frekvens kan det vara ett «spöke» av raden innan. För a priori-filtret bekräftar en a7 inte en annan a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | en lista med hela meddelanden mellan dig och DX-stationen: «IC8TEM K1ABC» ensamt eller med rapport (från −30 till +30), R och rapport, RRR, RR73, 73 eller lokator, och «CQ K1ABC FN42» | bara FT8, bara på din RX-frekvens (±5 Hz), med DX-stationens anropssignal **och** lokator i rutorna, AP på, inte i Fox/Hound, och bara om ingen rad har kommit fram inom 3 Hz från din RX-frekvens under den perioden | avkodaren väljer det meddelande i listan som liknar signalen mest. Hjälper att avsluta ett svårt QSO; med «?» är den inte särskilt säker. `IC8TEM K1ABC R-18 a8` |
| **a9** | den flertrådiga avkodarens andra hjälpmedel: CQ från DX-stationen du följer, med lokator («CQ K1ABC FN42»), DX-stationens RR73 och 73 till vem som helst («??? K1ABC RR73»), även med en sammansatt anropssignal; de väntade meddelandena i ditt QSO nära din RX-frekvens; hjälpmedlen i Hound. Även raderna från bredbandsavlyssningen (MSHV) med en AP-typ från 9 och uppåt | FT8, flertrådig avkodare | minst säker: kontrollera den alltid innan du svarar. `W1XYZ K1ABC RR73 a9` |
| **aN d** | som aN (till exempel «a3 d»): rad räddad med drift och hittad med den a priori-hjälpen | FT8, driftsräddning (från 144 MHz), med AP på | som koden aN; a priori-filtret håller tillbaka den som de andra AP-raderna. `IC8TEM K1ABC -15 a3 d` |

I Q65 börjar märket med **q**:

| Märke | Vad det tar för givet | Hur mycket du kan lita på det, exempel |
|---|---|---|
| **q0** | inget: vanlig avkodning, inte a priori | som en rad utan märke. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | som a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | som a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», eller en lista med hela meddelanden mellan dig och DX-stationen, som a8 | som a3 eller a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», efter att du skickat R och rapport | som a4 (sällsynt) |
| **q5** | listan från q3, där även signalens drift söks | som a8 (sällsynt) |

Siffran efter Q65-märket räknar perioderna som summerats med medelvärdet («q32» = q3 över 2 perioder). «#» i slutet betyder att stationen (i läget Q65 Pile-up) meddelar att den tagit emot motstationens senaste sändning. A priori-filtret behandlar q1…q5 som a1…a9; q0 inte.

Övriga tecken i samma kolumn:

- **?** efter meddelandet, grå text: AP-avkodning av låg kvalitet (eller i FT4 hittad av den känsliga motorn, som alltid är på sedan 1.19.0). En a8 får det när likheten med det valda meddelandet är dålig. En a7 har det aldrig.
- **(L)**: raden kommer från den sena fasen; det kan stå efter ett märke («a7 (L)»). Ensamt är det ingen a priori-hjälp.
- **d**: rad räddad med drift (se «Drift (från 144 MHz)»). Har den hittats med en a priori-hjälp står koden före «d» («a3 d», se tabellen), och a priori-filtret håller tillbaka den som de andra AP-raderna.

I de andra trafiksätten: **FT4** har bara a1, a2, a3 och a6 (a3 och a6 bara inom 50 Hz från din RX-frekvens, ingen AP i Fox/Hound); **FST4** har a1, a2, a3 och a6; **JT65** med AP har «aN», med en siffra till när den använder medelvärde. I Hound och i tester ändras innehållet i a1…a6 lite (till exempel a1 = «CQ TEST ???»), och den flertrådiga avkodaren märker i Hound de flesta av sina AP-avkodningar med a9.

## Brus och störningar

- **NB2** (FT8, «med och utan»): ett pass med störningsbegränsaren och ett utan.
- **AGC −60 dB**: om radion inte låter dig ändra AGC via CAT finns en dämpning av RX i programvaran, ställbar per band.

# Färger, aviseringar och filter

## Radernas färger

Färgerna följer JTDX: **färgen gäller alltid hela raden**.

- **Texten** visar meddelandetypen: CQ i svart, meddelanden till dig i rött och fetstil, rader från din DX-station med andra i grått.
- **Bakgrunden** visar vad som är nytt: DXCC, ruta, prefix, signal, även «på bandet» eller «i bandgruppen».
- **Körda tidigare**: genomstrukna.
- Färger används på alla rader, även rapporter, RRR och RR73.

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
- **UDP** (Inställningar › Rapportering): två rutor, av som standard, skickar bara CQ och meddelanden till dig, eller inga osäkra avkodningar («?»), till JTAlert, GridTracker och liknande. Rader som filtren döljer skickas ändå (sedan 1.19.0). Om ett annat program ber NBMODES att stänga («Close») ignoreras det alltid.
- **Bypass** (rubriken på Bandaktivitet): visar allt en kort stund; aldrig på samtidigt med Filter och CQ/73.
- **Highlight callsigns, grids and countries** (markera signaler, rutor och länder) som i JTDX: raderna du letar efter med kursiva versaler i din färg, utan att något döljs.
- Den som anropar dig är alltid **röd** (röd bakgrund, svart text) i alla vyer.
- **☰ › Avkoda › Lines to show › Hide partially transmitted messages** (rader som visas › dölj delvis sända meddelanden; sedan 1.11.0, som i JTDX): om du byter meddelande inom 2 sekunder från sändningens början ersätts raden med det halvsända meddelandet av det nya.

# Köra ett QSO

## Dubbelklick och första meddelande

Ett **dubbelklick** på en avkodning förbereder QSO:t. Du kan välja att börja med **Tx1** (signaler och lokator) eller direkt med **rapporten** (Tx2). Med ett **högerklick** på en rad väljer du «Anropa med lokator (Tx1)» eller «Anropa med rapport (Tx2)» bara för det QSO:t.

Med sammansatta eller icke-standard signaler krävs Tx1. I Fox/Hound bestämmer dubbelklicket; med Multi Answer på köar dubbelklicket stationen.

## Automatisk sekvens

- Den fungerar som i WSJT-X, plus JTDX-regeln: om stationen du anropar inte svarar men en station du anropat de senaste 2 minuterna svarar, **följer** den automatiska sekvensen den (rader `W2` i loggen). Gäller inte under Multi Answer med slots.
- Sändningen startar inte om det är för sent: i FT8 inom 4,5 s från periodens början, i FT4 inom 1,8 s. Senare kunde det avkortade meddelandet inte längre avkodas.
- QSO:t loggas som i WSJT-X. Med Multi Answer loggas samma signal inte två gånger inom 10 minuter.
- **Tx CQ**: CQ-frekvensen bredvid kan bara skrivas in med **Tx CQ** på. Med en sammansatt signal utanför den korta listan är **Tx CQ** grått; sedan 1.11.0 blir det grått direkt, även när du stänger Inställningar eller byter underprofil.

## Eftersökta och DXpeditioner

**Tillbehör › FT8/FT4 › Listor för Eftersökta (W&P) och DXpeditioner…**: signaler, prefix (med `*`), DXCC-enheter och lokatorer. Rader som matchar får sin färg. När du loggar ett QSO med en eftersökt station tas den bort ur listan av sig själv.

Fox, Hound, SuperFox och SuperHound väljs i **☰ › Automation › DXpedition (Fox/Hound)** (även i *Avkoda › Läge*); en röd knapp visar läget. När du lämnar FT8 stängs Fox och Hound av tillsammans med Aktivera Tx.

# Multi Answer

**Multi Answer** (från LZ2HV:s MSHV) svarar flera stationer: en efter en, eller samtidigt i **parallella slots** som WSJT-X:s Fox. Slå på det med **Tillbehör › FT8/FT4 › Multi Answer** eller **☰ › Automation › Multi Answer**; alternativen finns i **Alternativ för Multi Answer…**. När NBMODES startar är det alltid av (sedan 1.19.0).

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

# Jakt W&P+

**Jakt W&P+** (från WSJT-Z-varianterna) letar upp intressanta stationer och anropar dem själv. Slå på den med knappen **Jakt W&P+** i QSO-kortet (även i **☰ › Automation**); knappen ⚙ öppnar alternativen.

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
- **MSK144-avkodare** (*Avkoda › MSK144-avkodare*): **Automatiskt** (standard) använder alltid WSJT-X och MSHV tillsammans, även på långsamma datorer; du kan också välja WSJT-X + MSHV, bara WSJT-X eller bara MSHV. Med båda märks raderna **(W)**, **(M)** eller **(WM)** om båda hittar dem. MSHV:s dB räknas om till WSJT-X:s skala.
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

Sedan 1.11.0 är MS-displayens fönster en tredjedel mindre, med samma textstorlek.

## FSK441, JTMS, ISCAT, JT6M, FSK315 och MSKMS

Dessa sätt använder **MSHV:s avkodare och generatorer** inne i NBMODES, vid mottagning och sändning. Trafiksättet väljs i MS-displayen. Raderna går till Bandaktivitet och ALL.TXT med trafiksättets namn. MSHV-avkodaren visar redan alla pingar.

## Heta punkter

På MS-sättens rader visas **vinklarna för de heta punkterna** A och B (direkt azimut ± δ, AMS-tabell), som i MSHV.

## Makron som i MSHV

Makrona Tx1–Tx7 som i MSHV (även för MSK144, FT8, FT4, Q65 och JT65) finns på fliken **Tx-makron** i Inställningar; **☰ › Verktyg › MS macros (as MSHV)…** (MS-makron som i MSHV) öppnar den. Standardmakrona ger samma meddelanden som förut.

# EME

- **Q65 Pile-up** (*Avkoda › Q65 Pile-up (EME-DXpedition)*): lista över anropare i Q65-kortet, klick = anropa, # = har tagit emot dig, flera FTOL.
- **EME-fönster…** (*Tillbehör › EME*): tabell över VHF+-spots med månens azimut och elevation för dig och för DX-stationen, Dgrd och märket ✓ när månen syns för båda. Dubbelklick = DX-signal.
- **Öppna EME-chatt (emechat.com)**: öppnas i den externa webbläsaren (Edge). Har Edge eller WebView2 problem, använd **Reparera Edge / WebView2…**.
- **EME-brustemperaturer…**: mottagarens brustemperatur per band, som används i beräkningen av Dgrd.

# VHF: tropo, flygplan, chatt och rotor

## Aircraft scatter

**Tillbehör › Aircraft scatter**: från 144 MHz, med DX-stationens lokator, läser NBMODES flygplanens positioner (adsb.fi, OpenSky som reserv) och varnar dig när ett flygplan korsar den gemensamma volymen. Fönstret visar flygplan, höjd (FL och meter), fönstrets början och längd och Dopplern. Alternativen utesluter flygplan under din horisont och de med för hög ankomstvinkel; du kan skicka fönstren till DX-stationen via KST. Fönstret **☰ › Verktyg › Aircraft data (exchange with the services)…** (flygplansdata, utbyte med tjänsterna) visar varje utbyte med adsb.fi, VHF e Superiori och OpenSky.

## KST-chatt

**Tillbehör › Chat & Cluster › KST-chatt…**: ON4KST-klient i tre paneler (meddelanden, stationer, skrivning), med avstånd och azimut till varje station, en flygplanspunkt (lila = nu, röd = inom 3 minuter) och en grön ruta om stationen är bekräftad på PSK Reporter. Lösenordet finns bara i Windows nyckelring. På 160/80 m används rummet Low Band.

## DX cluster

**Tillbehör › Chat & Cluster › DX cluster…**: fönster med band- och trafiksättsfilter; klick = QSY och DX-signal, dubbelklick = anrop. Från högerklicket på en avkodning kan du skicka en spot till klustret eller till DXSummit (alltid med bekräftelse). Fönstret **Telnet cluster** (Telnet-kluster) visar serverns text.

**DM4X-klustret** (dm4x.ddns.net:8500, spots från PSK Reporter): det ansluter av sig självt när PSK Reporter-understrykningen är på, med din signal och «-7». Den som spottar dig stryks genast under med gult, i 30 minuter; lokatorn med 6 tecken som spottaren uppger rättar CALL3.TXT. Anslutningen inväntas i upp till 60 s, nya försök från 60 s och uppåt.

## Vem hör mig och tropo/Es-larm

- **Tillbehör › Fönster › Vem hör mig (PSK Reporter)…**: land, stationer, avstånd, SNR och azimut den senaste halvtimmen.
- **Tropo/Es-larm**: visar dina avkodningar avstånd över 800 km på 2 m eller över 1500 km på 6 m, varnar NBMODES dig med riktning och stationer. Det använder bara dina avkodningar, inget nätverk.

## Rotor

**Verktyg › Rotor (rotctld)…**: med Hamlibs rotctld-server vrider ett dubbelklick på en avkodning antennen mot DX-stationen; en varning säger när DX-stationen är utanför loben. För aircraft scatter finns också PstRotator via UDP (port 12040).

**☰ › Verktyg › Station (rotator, power, SWR)…** (station: rotor, effekt, SVF) samlar rotorn (knapparna Turn, Stop, To DX, Long path) och radions effektmätare i ett fönster. I meteorscattersätten kan rotorn peka mot de heta punkterna A/B.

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
- **ExtIO** för HDSDR, inklusive IC-7610:s I/Q-utgång med Icoms DLL; DLL:en måste ha samma arkitektur som NBMODES (64-bitars DLL med x64-versionen, 32-bitars med x86-versionen);
- **RTL-SDR via nätverk (rtl_tcp)**: adress och alternativ i fältet «Fil eller DLL», till exempel `192.168.1.20:1234 gain=30 ppm=-2`; tomt = 127.0.0.1:1234;
- **KiwiSDR** (I/Q eller ljud) via nätverket, bara mottagning;
- **SpyServer** (Airspy, HF+, RTL-SDR) via nätverket, bara mottagning;
- **SDRangel** via REST-API:t.

SDR:er som NBMODES inte styr direkt styrs med SDRangel.

### Dubbel avlyssning

Från samma I/Q-ström kan NBMODES lyssna på **två frekvenser samtidigt** (till exempel MSK144 på 144,360 och FSK441 på 144,370), med två avkodare och två MS-displayer. Det finns fortfarande bara en sändning, från radion.

## HF-bredbandsavlyssning

**Verktyg › HF-bredbandsavlyssning (SDR)…** avkodar många kanaler samtidigt för att hitta var DXpeditionerna kör:

- skriv frekvenserna åtskilda med kommatecken, även med trafiksätt (`14.074, 14.080 FT4, 14.090 FT8+FT4`), eller använd **Fyll** för en kanal var 2,8 kHz över hela det digitala segmentet;
- trafiksätten kan vara FT8, FT4, FT2 eller blandade (FT8+FT4, FT8+FT4+FT2);
- fliken **Hörda DX** framhäver nya DXCC; spots till klustret eller DXSummit kräver alltid bekräftelse; PSK Reporter är valfritt och avstängt;
- fliken **DX alerts** (DX-larm) har en rad för varje DX-station att anropa, med de band och trafiksätt där den hörs;
- ett litet neuralt nätverk tittar på varje kanals spektrum och ger företräde åt dem med signal.

**Hur många kanaler?** På en gammal dator (2 kärnor, 4 GB): högst omkring **8 kanaler FT8 eller FT4, eller 4 FT2, eller 4 FT8+FT4**. På en ny dator: upp till 20 kanaler FT8 eller FT4. Hinner datorn inte med säger statusraden «N perioder överhoppade».

# Logg och nätverkstjänster

- **ADIF-logg**: som i WSJT-X. «Körd tidigare» läses direkt från ADIF-loggen.
- **QRZ Logbook och Club Log**: *Fil › Logg › Logguppladdning (QRZ, Club Log)*. När QSO:t är klart laddas det upp; inloggningsuppgifterna stannar i nyckelringen; misslyckas en uppladdning stannar den i en kö.
- **Alternativ från JTDX** (av som standard): avstånd i QSO-kommentaren, dubbelklick som kopierar signalen, DX Call och Grid tömda vid avslut.
- **Bandschema för FT8**: en tabell över 24 timmar UTC med band för varje timme; bytet sker aldrig under sändning eller QSO.
- **CALL3.TXT och LoTW**: *Fil › Listor och databaser* uppdaterar CALL3.TXT och LoTW-listan, även dagligen, och fyller i saknade lokatorer från G7VRD. Den CALL3.TXT som installeras med programmet innehåller redan de fasta lokatorerna från IC8TEM:s loggar (blocket `// [NBMODES-FISSI]`), vhf.csv och JTDX:s call3; vid första starten av en ny version skrivs din CALL3.TXT om en gång (den föregående finns kvar i CALL3.bak). Dina manuella poster har fortfarande företräde framför allt annat. Sedan 1.11.0 läses CALL3.TXT på en bråkdel av en sekund; de inlärda lokatorerna skrivs högst en gång i timmen och vid stängning, och medan listan läses in igen visar statusraden «Preparing the callsign list…» (förbereder signallistan…).
- **Ändrade lokatorer**: när en station sänder en annan lokator än CALL3 under minst 3 perioder i 2 olika minuter, uppdaterar NBMODES den. Ett litet nätverk lär sig av verkliga utfall och kan bara bli strängare.

# Kontrollverktyg

## Detaljerad logg

Varje testversion skriver den detaljerade loggen `NBMODES-verbose.log` i datamappen (`%LOCALAPPDATA%\NBMODES-IC8TEM`), med tider i **UTC**. Den innehåller datorns egenskaper, varje avkodning, varje val av den automatiska sekvensen, Multi Answer, Jakten och den sena fasen, varje ändrat alternativ (före → efter) och resursmätningar. Det är det första du ska skicka när något går fel.

Gamla rader flyttas till mappen `verbose-archive`, en fil per dag; sedan 1.11.0 tas filerna som är äldre än **Behåll i arkivet** (30 dagar som standard) bort av sig själva. Den aktuella filen tas aldrig bort.

## Rapportera ett problem

**Hjälp › Rapportera ett problem…** förbereder en zip med den detaljerade loggen, ALL.TXT och skärmbilder, att skicka till IC8TEM.

## När NBMODES inte svarar

Sedan 1.11.0 övervakar NBMODES sitt eget fönster. Om NBMODES står fryst i **60 sekunder** (längre direkt efter start, med ett dialogfönster öppet eller under långa åtgärder) förbereder programmet själv supportpaketet och sparar det på **skrivbordet** (eller i Dokument), och öppnar sedan fönstret **«NBMODES is not responding»** (NBMODES svarar inte), som visar var paketet ligger; skicka det till IC8TEM med några ord om vad du höll på med. Välj **Wait** (vänta; om NBMODES återhämtar sig försvinner fönstret av sig självt) eller **Stäng** (NBMODES stängs direkt). NBMODES stängs aldrig av sig självt.

## Resurser

**Hjälp › Resurser (RAM och CPU)…** visar varje process RAM och CPU i procent av datorn. Över 30 % (medel över 60 s) utlöses en varning. Samma mätningar finns i loggen (rader `RISORSE`) var 5:e minut.

## Automatiska uppdateringar

**Hjälp › Automatiska uppdateringar…**: NBMODES kontrollerar GitHub ungefär 90 sekunder efter **varje start** och därefter **var 24:e timme**; om GitHub inte svarar försöker den igen efter en timme (**Kontrollera nu** fungerar alltid). Bara i Windows. Den tittar bara på de officiella versionerna. Den laddar ner den nya versionen själv, kontrollerar den (SHA-256) och frågar **Install now?** (Installera nu?). Med **Install now** (installera nu) stängs NBMODES **direkt** om stationen är i vila och startar om med samma radio. Om du sänder, om **Aktivera Tx** är på eller om ett annat fönster är öppet talar ett meddelande om vad du ska göra; gör du ingenting startar uppdateringen av sig själv när station, mus och tangentbord har varit i vila i 2 minuter. Med **Senare** frågar den igen vid nästa start. Före installationen sparar den en säkerhetskopia och går tillbaka till föregående version om något går fel. Säkerhetskopian (mappen `.nbm-old`) tas bort vid den nya versionens första lyckade start; om den nya versionen inte startar, installera om den föregående från releasesidan. Den avbryter aldrig en sändning. Inget GitHub-token behövs. Från 1.9.0 eller 1.10.0 installerar du 1.19.0 en gång för hand (se «Så går du över till 1.11.0»). Alternativet heter **Check, download and verify by itself, then ask before installing** (kontrollera, ladda ner och verifiera själv, fråga sedan före installation; på som standard).

## Sparade filer

«Ta bort sparade filer efter 30 dagar» och «Behåll sparade WAV-filer» tar bara bort filerna med de namn som programmet ger dem, aldrig andra filer i mappen. Sedan 1.19.0 tar de sparade WAV-filerna högst 5 GB, eller den storlek du väljer (**Största utrymme för sparade WAV-filer**).

## Jämförelse av FT8-avkodare

**Visa › Jämförelse av FT8-avkodare…** visar för varje FT8-period varifrån varje avkodning kom:

| Kolumn | Betydelse |
|---|---|
| UTC-datum och tid, band, MHz, trafiksätt | perioden |
| Avkodare | *beta8* (entrådig avkodare) eller *flertrådig* |
| Totalt | alla rader i perioden |
| b8 pass 1, 2, 3 och b8 totalt | de tre passen i FT8-avkodaren i WSJT-X 3.3.0-beta8 |
| SD | SD-avkodaren i den flertrådiga avkodaren |
| BP+OSD | den vanliga LDPC:n i den flertrådiga avkodaren |
| FT8S | FT8S-avkodaren i den flertrådiga avkodaren |
| Övriga | driftkorrigering, NB2, a7, a8 |

Beta8-passen finns bara med den entrådiga avkodaren; SD, BP+OSD och FT8S bara med den flertrådiga. Summorna står längst ner i fönstret. Samma data går till filen **NBMODES-decoder-benchmark.csv** (bredvid ALL.TXT, öppnas med Excel eller LibreOffice) och till den detaljerade loggen (rader `BENCHMARK DECODER`). Avkodningar från den sena fasen räknas inte här: de har egna rader `FASE TARDIVA`.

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
| Fönstret får inte plats på skärmen | *Visa › Huvudfönstrets layout › Automatisk* och, under 1600×900, *Liten skärm*; eller kompakt vy eller JTDX-vy |
| Uppdateringarna kommer inte (1.9.0 eller 1.10.0) | Installera 1.19.0 en gång för hand med x64- eller x86-installationsprogrammet från GitHub |
| En andra NBMODES kan inte sända («bara lyssning») | En annan NBMODES styr samma radio: stäng den och starta om den här |
| Radion svarar inte, röd ruta efter 45 s | Dra ur radions USB-kabel några sekunder (eller stäng av och slå på radion): NBMODES återansluter av sig själv |
| Programmet stängs eller hänger sig | Om det fryser i 60 s lägger fönstret «NBMODES is not responding» en zip på skrivbordet: skicka den till IC8TEM. Annars *Hjälp › Rapportera ett problem…* och skicka zip-filen |

# Användbara kortkommandon

| Tangent | Funktion |
|---|---|
| F1 | WSJT-X:s användarhandbok på nätet |
| F2 | Inställningar |
| F3 | Kortkommandon |
| Ctrl+Skift+M | Menyn ☰ (alla vyer) |
| Esc | Stoppa TX |
| Alt+F1…F6 | Aktivera TX och sänd Tx1…Tx6 |
| Ctrl+Skift+P | Kompakt vy |

Hela listan finns i **Hjälp › Kortkommandon** och **Hjälp › Särskilda muskommandon**.

# Tack

NBMODES-IC8TEM är fri programvara (GPL-3.0) av **IC8TEM**, baserad på:

- **WSJT-X** av K1JT, K9AN, G4WJS och WSJT-teamet;
- **JTDX** (färger, filter, automatisk sekvens, översättningar);
- **MSHV** av LZ2HV (Multi Answer, meteorscattersätt, FT8/FT4-avkodare);
- **WSJT-Z** och dess varianter (Jakt WP+);
- **VU2CPL** (idéer till den gemensamma basen);
- **MadModem** av IZ6NNH (driftkorrigering).

Ett särskilt tack till **betatestarna**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

och till alla radioamatörer som provar testversionerna och skickar sina loggar.
