# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · **Nederlands** · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Nieuw in 1.19.0

### Decoderen

- **MSK144:** de MSHV-decoder werkt nu ook in MSK144, naast die van WSJT-X. Ook nieuw: hulp van de twee bekende roepnamen (merkteken «a2»), zoeken naar het zwakke signaal onder het sterke en een diepere foutcorrectie. Alles komt bovenop wat eerder al werd gedecodeerd.
- **FSK441:** een volledige «(N)»-regel met de twee juiste roepnamen brengt het QSO verder. Regels zonder iets herkenbaars zijn grijs. **Ongelezen: N** bewaart de laatste 20 pings die niet zijn gelezen: met één klik probeer je het opnieuw.
- **FT8, meer zwakke signalen:** extra doorgangen in de late fase, de zwaarste alleen op snelle pc's. Signalen op de grens zijn grijs met «?»: ze starten geen automatisch antwoord en gaan niet naar PSK Reporter.
- **FT8, dB zoals WSJT-X:** de rapporten aan sterke stations zijn hoger dan vroeger.
- **FT4:** één doorgang extra voor zwakke signalen en minder werk voor de pc. De gevoelige engine staat altijd aan en er valt niets te kiezen.
- **QO-100 en satellieten:** met **Driftherstel** aan worden FT8-signalen die in frequentie verschuiven teruggehaald, vanaf 144 MHz. Standaard uit, alleen voor snelle pc's.
- **Q65:** je ziet hoeveel periodes zijn gemiddeld. Bij EME komt er 10, 3 en 1 minuut voor het einde van het gemeenschappelijke maanvenster een waarschuwing.
- **Hoe zeker een regel is:** houd de muis stil op een FT8- of FT4-regel en de tooltip zegt «zeker», «goed» of «op de grens».

### Veilig zenden

- **PTT-bewaker** (Windows): een klein apart programma laat de PTT los als NBMODES crasht of geforceerd wordt afgesloten.
- **TX zonder operator:** stopt na het aantal minuten dat je kiest. Standaard uit, in Instellingen › Algemeen.
- **Decoder die niet herstart:** NBMODES blijft open, stopt de TX en probeert het opnieuw na 5, 15 en 60 seconden. In MSK144 kun je blijven zenden.
- **Multi Answer** staat altijd uit als NBMODES start.
- **Sluiten tijdens een QSO:** je kunt **Sluiten na het QSO** kiezen.
- **Hound:** hoeveel minuten er wordt geroepen, stel je in bij Instellingen.

### Vensters

- **Menu altijd zichtbaar** (IK0NHT, Pierluigi): het vakje dat het verborg, is weg.
- **Gewerkte stations doorgehaald in elk bericht** (IZ8EDJ, Oreste), niet alleen in CQ en 73.
- **Waarschuwing «roept je»** (IZ0BTV, Simone): met «CQ: Geen» blijft die op het scherm zolang iemand je roept. Zijn er meer waarschuwingen, dan wisselen ze elkaar af.
- **Twee thema's met hoog contrast**, zwart en wit, en donkere thema's die beter leesbaar zijn.
- **Ctrl en het muiswiel** veranderen de grootte van de decoderingen. De afwisselende regelachtergrond staat in het menu Beeld.
- **Dubbel luisteren** (IK0NHT): «[S]» markeert de regels die alleen de SDR heeft gehoord. Breedbandluisteren omvat nu ook 160 en 80 meter.

### Log, netwerk en bestanden

- **eQSL, QRZ en Club Log:** zonder netwerk wachten de QSO's en gaan ze later vanzelf weg. **Niet verzonden**, in het logvenster, zegt welke ontbreken en waarom. Na een correctie vraagt NBMODES of het QSO opnieuw moet worden verzonden.
- **eQSL-wachtwoord** in de sleutelhanger van het systeem, niet meer als leesbare tekst. Ga je terug naar een oudere versie, dan moet je het opnieuw invullen.
- **Amerikaanse staten per band:** een tabel met gewerkte en bevestigde staten, in het menu van het logvenster.
- **JTAlert en GridTracker** krijgen ook de regels die de filters verbergen. Een ander programma kan NBMODES niet meer sluiten.
- **KiwiSDR:** wat hij hoort, gaat niet meer naar PSK Reporter of LiveCQ.
- **Opgeslagen WAV-bestanden:** hoogstens 5 GB, of de grootte die je kiest. De eerste keer komt er drie dagen voordat er iets wordt verwijderd een waarschuwing.
- **De laatste 10 minuten audio** om opnieuw te decoderen. Standaard uit.
- **Beschadigde instellingen:** NBMODES zet zelf de kopie van een eerdere dag terug en meldt het je.
- **WSJT-X-configuraties** kun je importeren als volledige profielen.

### Lichter

- De MSHV-engines nemen 71-78 MB minder geheugen in, en het log wordt veel minder vaak naar de schijf geschreven.

Deze functies zijn getest op een pc, nog niet in de lucht. Laat ons weten hoe het ging als je ze gebruikt.

---

## Nieuw in 1.18.0

### QSO's en decoderen

- **Multi Answer, TX die uit bleef** (IZ0BTV, Simone): NBMODES gaat nu vanzelf terug naar CQ, ook als het andere station je RR73 mist en het rapport herhaalt. Het log zegt waarom de TX uitging. RR73 wordt meteen opnieuw verzonden, ook met «CQ:» uit.
- **Multi Answer met meer slots** (IW0QOX, Andrea): stations die het QSO al hebben afgesloten, krijgen 73 en niet nog een RR73.
- **Twijfelachtige locator:** in FT8 en FT4 wijst een «⚠»-teken op een locator ver van het land van de roepnaam. De regel blijft staan, maar telt niet als nieuwe grid.
- **Roepnaam en locator zonder CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» wordt niet meer als Japan getoond; het land is dat van de roepnaam.
- **Dubbelklik op de 73 van een samengestelde roepnaam** (IZ7NLJ): op een regel als «IU5SEY/7 \<E21EIC\> 73» wordt nu E21EIC geroepen. Vroeger bleef de vorige DX staan en kreeg die de 73.
- **MSK144:** één poging extra bij pings waarbij de fase van het signaal verschuift. Die komt bovenop de vorige decoder en verandert hem niet.
- **FSK441, tweede decoder (N):** nu standaard aan, en één keer aangezet voor wie bijwerkt. Zet je hem uit, dan blijft hij uit.
- **FT8, minder foute rapporten:** de rapporten die de decoder uit de vorige periode meenam, zijn weg.
- **Hound-waarschuwing:** een melding zegt het je als Hound of SuperHound aan staat op de normale FT8-oproepfrequentie.

### Vensters

- **Vensters die zich beter aanpassen:** dezelfde grootte geeft altijd hetzelfde beeld, en knoppen worden smaller in plaats van buiten de rand te vallen.
- **Dezelfde opdrachten in elke weergave.** Die van één enkele modus verschijnen alleen in die modus.
- **Teller van QSO's en grids** voor de modus die in gebruik is.
- **Logvenster gesorteerd op datum en tijd** (IC8FAX).
- **Kleur op elke regel** (IK3BNO, Emiliano): standaard aan, en één keer aangezet voor wie bijwerkt.
- **Waterval met de schaal bovenaan** (IC8AIK, Mario): naar keuze, met de knop voor lijnen en tijd in het spectrum.
- **Donkere thema's:** het groen voor «eerder gewerkt» is donkerder en de tekst is leesbaar.
- **Kleinere roepnamen tussen \< \>** (IZ7NLJ): een keuze in het menu Beeld, standaard uit. Lange regels nemen minder ruimte in en het land is beter te lezen.
- **Frequentielijst** (IZ7NLJ): in Instellingen › Algemeen kies je het lettertype en de uitlijning. De pagina Frequenties heeft drie tabbladen en de filters Band en Modus, en is zelfs op 1024x768 leesbaar.
- **JTDX-weergave** (IZ7NLJ): de balk tussen de twee decodeervensters kun je verder naar rechts slepen.

### Radio en SDR

- **Klik op de modus** (IK0NHT, Pierluigi): zet de radio terug in de datamodus als een ander programma hem in LSB of CW heeft achtergelaten.
- **IC-7610 als SDR** (IK0XBX): één enkele keuze, «IC-7610 (automatisch)», vindt zelf de juiste weg.
- **KiwiSDR en SDR's via het netwerk:** plak het adres van de webpagina; de laatst gebruikte en favoriete ontvangers blijven bewaard.
- **MAP65 en QMAP met meer ontvangers:** RTL-SDR, Airspy, HackRF, SoapySDR en HPSDR, ook met twee antennes. Linrad werkt zoals voorheen. Ze volgen de radio ook als de SDR op de MF-uitgang zit.
- **Breedband in tabbladen** (IK0NHT): HF en 50 MHz, VHF met transverter, MAP65 en QMAP, elk met eigen kanalen.
- **MSKMAP, experimenteel:** een apart programma dat MSK144 over de hele breedte van de SDR decodeert. Dubbelklik op een station en NBMODES gaat ernaartoe met de roepnaam al ingevuld; de TX zet je zelf aan.
- **Profielen** (DK5EW): roepnaam en locator zijn al ingevuld, en een knop maakt het profiel voor een andere radio. **Omzetten in een profiel voor één radio…** geeft een profiel dat alleen de roepnaam veranderde een eigen radio en audio.

### Netwerk en log

- **LiveCQ van N6NU:** je kunt je decoderingen verzenden en die van anderen lezen. Standaard uit.
- **DX-cluster** (IC8FAX): lettertype naar keuze, instellingen in hetzelfde venster, automatische spot van elk QSO (standaard uit).
- **LoTW** (DD0VF, Steffen): een einddatum naar keuze, en de opties zijn ook vanuit Filters te openen.
- **QRZ en Club Log** (IU8MHG, Gianni): spaties die met de sleutel zijn meegekopieerd, worden verwijderd, en de sleutel kun je vanuit het menu opnieuw invullen.
- **QSO's importeren uit Log4OM en CQRLOG:** frequentie, dag en tijd kloppen. Had je al geïmporteerd uit CQRLOG of een ander SQLite-log, verwijder die QSO's dan voordat je opnieuw importeert, anders staan ze er dubbel in.
- **Nauwkeuriger Amerikaanse staat:** als een gridvak meer staten beslaat, wordt de locator uit CALL3 gebruikt, en de staat komt ook in het log. **Ontbrekende Amerikaanse staten aanvullen…**, in het menu van het logvenster, vult de oude QSO's aan: het toont de aantallen en vraagt het eerst.
- **Opgeslagen WAV-bestanden** ook maar **1 dag**: Bestand › Opslaan › Opgeslagen WAV-bestanden bewaren.

### Lichter

- CALL3.TXT elk uur opslaan duurt nog 0,3 seconden in plaats van ongeveer 3,5. Het bedieningspaneel wordt niet meer bij elk begin en einde van de TX opnieuw gemeten. Buiten FT8 en FT4 komt ongeveer 50 MB vrij.

Deze functies zijn getest op een pc, nog niet in de lucht. Laat ons weten hoe het ging als je ze gebruikt.
