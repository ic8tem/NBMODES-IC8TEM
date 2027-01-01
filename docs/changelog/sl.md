# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · **Slovenščina** · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Kaj je novega v 1.19.0

### Dekodiranje

- **MSK144:** dekodirnik MSHV zdaj dela tudi v MSK144, poleg dekodirnika WSJT-X. Novo je še: pomoč dveh znanih klicnih znakov (oznaka »a2«), iskanje šibkega signala pod močnim in globlje popravljanje napak. Vse se doda tistemu, kar se je dekodiralo že prej.
- **FSK441:** cela vrstica »(N)« z obema pravilnima klicnima znakoma premakne zvezo naprej. Vrstice, v katerih ni mogoče ničesar prepoznati, so sive. **Neprebrani: N** hrani zadnjih 20 neprebranih pingov: s klikom poskusite znova.
- **FT8, več šibkih signalov:** več prehodov v pozni fazi, zahtevnejši samo na hitrih računalnikih. Signali na meji so sivi z »?«: ne sprožijo samodejnega odgovora in ne gredo na PSK Reporter.
- **FT8, dB kot v WSJT-X:** raporti, poslani močnim postajam, so višji kot prej.
- **FT4:** en prehod več za šibke signale in manj dela za računalnik. Občutljivi pogon je vedno vklopljen in ni treba ničesar izbirati.
- **QO-100 in sateliti:** ko je vklopljena **Obnova lezenja**, se obnovijo signali FT8, ki lezejo po frekvenci, od 144 MHz navzgor. Privzeto izklopljeno, samo za hitre računalnike.
- **Q65:** vidi se, koliko obdobij se povpreči. Pri EME pride opozorilo 10, 3 in 1 minuto pred koncem skupnega okna Lune.
- **Kako zanesljiva je vrstica:** pridržite miško na vrstici FT8 ali FT4 in namig pove »zanesljiva«, »dobra« ali »na meji«.

### Varnost oddaje

- **Varuh PTT** (Windows): majhen ločen program spusti PTT, če se NBMODES sesuje ali ga kdo nasilno zapre.
- **TX brez operaterja:** ustavi se po toliko minutah, kolikor jih izberete. Privzeto izklopljeno, v Nastavitve › Splošno.
- **Dekodirnik, ki se ne zažene znova:** NBMODES ostane odprt, ustavi TX in poskusi znova po 5, 15 in 60 sekundah. V MSK144 lahko oddajate naprej.
- **Multi Answer** je ob zagonu NBMODES vedno izklopljen.
- **Zapiranje med zvezo:** izberete lahko **Zapri ob koncu zveze**.
- **Hound:** koliko minut naj kliče, se nastavi v Nastavitvah.

### Okna

- **Meni je vedno viden** (IK0NHT, Pierluigi): potrditvenega polja, ki ga je skrivalo, ni več.
- **Delane postaje so prečrtane v vsakem sporočilu** (IZ8EDJ, Oreste), ne samo v CQ in 73.
- **Opozorilo »vas kliče«** (IZ0BTV, Simone): pri »CQ: Brez« ostane na zaslonu, dokler vas kdo kliče. Če je opozoril več, se izmenjujejo.
- **Dve temi z visokim kontrastom**, črna in bela, ter bolj berljive temne teme.
- **Ctrl in kolesce miške** spremenita velikost dekodiranih vrstic. Izmenično ozadje vrstic je v meniju Pogled.
- **Dvojni sprejem** (IK0NHT): »[S]« označuje vrstice, ki jih je slišal samo SDR. Širokopasovni sprejem zajema tudi 160 in 80 metrov.

### Dnevnik, omrežje in datoteke

- **eQSL, QRZ in Club Log:** brez omrežja zveze počakajo in se pošljejo same. **Neposlano** v oknu Dnevnik pove, katere manjkajo in zakaj. Po popravku NBMODES vpraša, ali naj zvezo pošlje znova.
- **Geslo za eQSL** je v sistemski shrambi ključev in ne več v berljivi obliki. Če se vrnete na starejšo različico, ga morate vpisati znova.
- **Zvezne države ZDA po pasovih:** tabela delanih in potrjenih držav, v meniju okna Dnevnik.
- **JTAlert in GridTracker** dobita tudi vrstice, ki jih skrijejo filtri. Drug program ne more več zapreti NBMODES.
- **KiwiSDR:** kar sliši, ne gre več na PSK Reporter in LiveCQ.
- **Shranjene datoteke WAV:** največ 5 GB ali kolikor izberete. Prvič pride opozorilo tri dni, preden se karkoli izbriše.
- **Zadnjih 10 minut zvoka** za ponovno dekodiranje. Privzeto izklopljeno.
- **Poškodovane nastavitve:** NBMODES sam vrne kopijo iz enega od prejšnjih dni in vam to sporoči.
- **Konfiguracije WSJT-X** lahko uvozite kot popolne profile.

### Lažje

- Pogoni MSHV rezervirajo 71–78 MB manj pomnilnika, dnevnik pa se na disk zapisuje precej redkeje.

Te funkcije so bile preizkušene na računalniku, ne še na pasu. Če jih uporabljate, nam sporočite, kako je šlo.

---

## Kaj je novega v 1.18.0

### Zveze in dekodiranje

- **Multi Answer, TX, ki je ostal izklopljen** (IZ0BTV, Simone): NBMODES se zdaj sam vrne na CQ, tudi kadar druga postaja ne sprejme vašega RR73 in ponavlja raport. V dnevniku piše, zakaj se je TX izklopil. RR73 se takoj odda znova, tudi ko je »CQ:« izklopljen.
- **Multi Answer z več režami** (IW0QOX, Andrea): postaje, ki so zvezo že končale, dobijo 73 in ne še enega RR73.
- **Dvomljiv lokator:** v FT8 in FT4 znak »⚠« označi lokator, ki je daleč od države klicnega znaka. Vrstica ostane, vendar ne šteje kot nov kvadrat.
- **Klicni znak in lokator brez CQ** (IZ7NLJ, Fabio): »IZ0DZX JN61« ni več prikazan kot Japonska; država je tista od klicnega znaka.
- **Dvoklik na 73 sestavljenega klicnega znaka** (IZ7NLJ): pri vrstici, kot je »IU5SEY/7 \<E21EIC\> 73«, se zdaj kliče E21EIC. Prej je ostal prejšnji DX in 73 je dobil on.
- **MSK144:** še en poskus pri pingih, pri katerih se faza signala premika. Doda se prejšnjemu dekodirniku in ga ne spremeni.
- **FSK441, drugi dekodirnik (N):** zdaj privzeto vklopljen, enkrat se vklopi tudi tistim, ki posodobijo. Če ga izklopite, ostane izklopljen.
- **FT8, manj napačnih raportov:** tistih, ki jih je dekodirnik prenesel iz prejšnjega obdobja, ni več.
- **Opozorilo za Hound:** sporočilo pove, če je Hound ali SuperHound vklopljen na običajni klicni frekvenci FT8.

### Okna

- **Okna se bolje prilagajajo:** enaka velikost da vedno enak videz, gumbi pa se zožijo, namesto da bi šli čez rob.
- **Isti ukazi v vsakem pogledu.** Ukazi enega načina se vidijo samo v tem načinu.
- **Števec zvez in kvadratov** za način v uporabi.
- **Okno dnevnika, urejeno po datumu in uri** (IC8FAX).
- **Barva v vsaki vrstici** (IK3BNO, Emiliano): privzeto vklopljena, enkrat se vklopi tudi tistim, ki posodobijo.
- **Slap s skalo na vrhu** (IC8AIK, Mario): po vaši izbiri, v gumbu za črte in čas spektra.
- **Temne teme:** zelena »že delano« je temnejša in besedilo je berljivo.
- **Manjši klicni znaki med \< \>** (IZ7NLJ): izbira v meniju Pogled, privzeto izklopljena. Dolge vrstice zavzamejo manj prostora in država se lažje prebere.
- **Seznam frekvenc** (IZ7NLJ): v Nastavitve › Splošno izberete njegovo pisavo in poravnavo. Stran Frekvence ima tri notranje zavihke ter filtra Pas in Način in je berljiva tudi pri 1024x768.
- **Pogled JTDX** (IZ7NLJ): letvico med oknoma z dekodiranimi vrsticami lahko povlečete bolj v desno.

### Postaja in SDR

- **Klik na način** (IK0NHT, Pierluigi): vrne postajo v podatkovni način, če jo je drug program pustil v LSB ali CW.
- **IC-7610 kot SDR** (IK0XBX): en sam vnos, »IC-7610 (samodejno)«, sam najde pravo pot.
- **KiwiSDR in omrežni SDR:** prilepite naslov spletne strani; zadnji in priljubljeni sprejemniki se ohranijo.
- **MAP65 in QMAP z več sprejemniki:** RTL-SDR, Airspy, HackRF, SoapySDR in HPSDR, tudi z dvema antenama. Linrad deluje kot prej. Postaji sledita tudi, kadar je SDR na njenem izhodu IF.
- **Širok pas v zavihkih** (IK0NHT): KV in 50 MHz, UKV s transverterjem, MAP65 in QMAP, vsak s svojimi kanali.
- **MSKMAP, poskusno:** ločen program, ki dekodira MSK144 po vsej širini SDR. Dvokliknite postajo in NBMODES gre nanjo z že vpisanim klicnim znakom; TX vklopite vi.
- **Profili** (DK5EW): klicni znak in lokator sta že vpisana, gumb pa naredi profil za drugo postajo. **Spremeni v profil za eno postajo…** da svojo postajo in zvok profilu, ki je spreminjal samo klicni znak.

### Omrežje in dnevnik

- **LiveCQ, avtor N6NU:** svoje dekodirane vrstice lahko pošiljate in berete tuje. Privzeto izklopljeno.
- **DX cluster** (IC8FAX): izbira pisave, nastavitve v istem oknu, samodejni spot vsake zveze (privzeto izklopljen).
- **LoTW** (DD0VF, Steffen): končni datum po vaši izbiri, možnosti pa se odprejo tudi iz Filtrov.
- **QRZ in Club Log** (IU8MHG, Gianni): presledki, kopirani skupaj s ključem, se odstranijo, ključ pa lahko znova vpišete iz menija.
- **Uvoz zvez iz Log4OM in CQRLOG:** frekvenca, dan in ura so pravilni. Če ste že uvozili iz CQRLOG ali drugega dnevnika SQLite, te zveze pred novim uvozom odstranite, sicer jih boste imeli dvakrat.
- **Natančnejša zvezna država ZDA:** kadar kvadrat sega v več držav, se uporabi lokator iz CALL3, država pa se zapiše tudi v dnevnik. **Dopolni manjkajoče zvezne države ZDA…** v meniju okna Dnevnik dopolni stare zveze: pokaže številke in najprej vpraša.
- **Shranjene datoteke WAV** tudi samo za **1 dan**: Datoteka › Shrani › Hrani shranjene datoteke WAV.

### Lažje

- Urno shranjevanje CALL3.TXT se skrajša s približno 3,5 na 0,3 sekunde. Plošča z ukazi se ne meri več znova ob vsakem začetku in koncu TX. Zunaj FT8 in FT4 se sprosti približno 50 MB.

Te funkcije so bile preizkušene na računalniku, ne še na pasu. Če jih uporabljate, nam sporočite, kako je šlo.
