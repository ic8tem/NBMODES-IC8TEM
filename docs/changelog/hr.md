# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · **Hrvatski** · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Što je novo u 1.19.0

### Dekodiranje

- **MSK144:** dekoder MSHV sada radi i u MSK144, uz onaj iz WSJT-X-a. Novo je i: pomoć dvaju poznatih pozivnih znakova (oznaka «a2»), traženje slabog signala ispod jakog i dublje ispravljanje pogrešaka. Sve se dodaje onome što se dekodiralo i prije.
- **FSK441:** cijeli redak «(N)» s dva točna pozivna znaka pomiče QSO naprijed. Retci bez ičega prepoznatljivog su sivi. **Nepročitano: N** čuva posljednjih 20 nepročitanih pingova: jednim klikom pokušavate ponovno.
- **FT8, više slabih signala:** više prolaza u kasnoj fazi, oni zahtjevniji samo na brzim računalima. Granični signali su sivi s «?»: ne pokreću automatski odgovor i ne šalju se na PSK Reporter.
- **FT8, dB kao u WSJT-X-u:** raporti koji se šalju jakim postajama viši su nego prije.
- **FT4:** jedan prolaz više za slabe signale i manje posla za računalo. Osjetljivi motor uvijek je uključen i nema se što birati.
- **QO-100 i sateliti:** s uključenim **Oporavkom drifta** vraćaju se FT8 signali koji klize po frekvenciji, od 144 MHz naviše. Zadano isključeno, samo za brza računala.
- **Q65:** vidi se koliko je razdoblja zbrojeno. U EME-u upozorenje stiže 10, 3 i 1 minutu prije kraja zajedničkog prozora Mjeseca.
- **Koliko je redak siguran:** zadržite miš na FT8 ili FT4 retku i oblačić kaže «siguran», «dobar» ili «granični».

### Sigurnost odašiljanja

- **Čuvar PTT-a** (Windows): mali zasebni program otpušta PTT ako se NBMODES sruši ili se nasilno zatvori.
- **TX bez operatora:** zaustavlja se nakon onoliko minuta koliko odaberete. Zadano isključeno, u Postavke › Općenito.
- **Dekoder koji se ne pokreće ponovno:** NBMODES ostaje otvoren, zaustavlja TX i pokušava opet nakon 5, 15 i 60 sekundi. U MSK144 možete nastaviti odašiljati.
- **Multi Answer** je uvijek isključen kad se NBMODES pokrene.
- **Zatvaranje tijekom QSO-a:** možete odabrati **Zatvori na kraju QSO-a**.
- **Hound:** minute pozivanja biraju se u Postavkama.

### Prozori

- **Izbornik uvijek vidljiv** (IK0NHT, Pierluigi): okvir koji ga je skrivao više ne postoji.
- **Već odrađene postaje precrtane u svakoj poruci** (IZ8EDJ, Oreste), ne samo u CQ i 73.
- **Upozorenje «vas zove»** (IZ0BTV, Simone): s «CQ: Nitko» ostaje na zaslonu dok vas netko zove. Ako ih je više, izmjenjuju se.
- **Dvije teme visokog kontrasta**, crna i bijela, te čitljivije tamne teme.
- **Ctrl i kotačić miša** mijenjaju veličinu dekodiranja. Naizmjenično sjenčanje redaka nalazi se u izborniku Pogled.
- **Dvostruko slušanje** (IK0NHT): «[S]» označava retke koje je čuo samo SDR. Širokopojasno slušanje obuhvaća i 160 i 80 metara.

### Dnevnik, mreža i datoteke

- **eQSL, QRZ i Club Log:** bez mreže QSO-i čekaju i sami odlaze kad se mreža vrati. **Neposlano**, u prozoru Dnevnik, kaže koji nedostaju i zašto. Nakon ispravka NBMODES pita treba li ponovno poslati QSO.
- **Lozinka za eQSL** je u spremniku ključeva sustava, više nije u čitljivom obliku. Ako se vratite na stariju inačicu, morate je ponovno upisati.
- **Savezne države SAD-a po opsegu:** tablica odrađenih i potvrđenih država, u izborniku prozora Dnevnik.
- **JTAlert i GridTracker** primaju i retke koje skrivaju filtri. Drugi program više ne može zatvoriti NBMODES.
- **KiwiSDR:** ono što on čuje više se ne šalje ni na PSK Reporter ni na LiveCQ.
- **Spremljene WAV datoteke:** najviše 5 GB, ili koliko sami odaberete. Prvi put upozorenje stiže tri dana prije nego što se išta izbriše.
- **Posljednjih 10 minuta zvuka** za ponovno dekodiranje. Zadano isključeno.
- **Oštećene postavke:** NBMODES sam vraća kopiju od nekog prethodnog dana i to vam javi.
- **Konfiguracije WSJT-X-a** mogu se uvesti kao potpuni profili.

### Lakše

- MSHV motori zauzimaju 71-78 MB memorije manje, a dnevnik programa mnogo se rjeđe zapisuje na disk.

Ove su funkcije isprobane na računalu, još ne u eteru. Ako ih koristite, javite nam kako je prošlo.

---

## Što je novo u 1.18.0

### QSO-ovi i dekodiranje

- **Multi Answer, TX koji je ostajao isključen** (IZ0BTV, Simone): NBMODES se sada sam vraća na CQ, i kad druga postaja ne primi vaš RR73 pa ponovi raport. Zapisnik kaže zašto se TX isključio. RR73 se odmah šalje ponovno, i kad je «CQ:» isključen.
- **Multi Answer s više slotova** (IW0QOX, Andrea): postaje koje su već zaključile QSO dobivaju 73, a ne još jedan RR73.
- **Sumnjiv lokator:** u FT8 i FT4 oznaka «⚠» pokazuje lokator daleko od države pozivnog znaka. Redak ostaje, ali se ne računa kao novo polje.
- **Pozivna oznaka i lokator bez CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» više se ne prikazuje kao Japan; država je ona pozivne oznake.
- **Dvostruki klik na 73 složenog pozivnog znaka** (IZ7NLJ): na retku kao što je «IU5SEY/7 \<E21EIC\> 73» sada se poziva E21EIC. Prije je ostajao prethodni DX i on je dobivao 73.
- **MSK144:** još jedan pokušaj na pingovima kod kojih se faza signala pomiče. Dodaje se prijašnjem dekoderu, a da ga ne mijenja.
- **FSK441, drugi dekoder (N):** sada je zadano uključen, a jednom se uključuje i onima koji nadograđuju. Ako ga isključite, ostaje isključen.
- **FT8, manje pogrešnih raporta:** nestali su oni koje je dekoder prenosio iz prethodnog perioda.
- **Upozorenje Hound:** poruka vam javlja je li Hound ili SuperHound uključen na uobičajenoj pozivnoj frekvenciji FT8.

### Prozori

- **Prozori koji se bolje prilagođavaju:** ista veličina uvijek daje isti izgled, a gumbi se sužavaju umjesto da izlaze preko ruba.
- **Iste naredbe u svim prikazima.** Naredbe samo jednog moda vide se samo u tom modu.
- **Brojač QSO-a i polja** za mod koji se koristi.
- **Prozor Log poredan po datumu i vremenu** (IC8FAX).
- **Boja u svim redovima** (IK3BNO, Emiliano): uključena od početka, a jednom i za one koji nadograđuju.
- **Vodopad sa skalom gore** (IC8AIK, Mario): po izboru, u gumbu za linije i vrijeme u spektru.
- **Tamne teme:** zelena za «već rađeno» je tamnija i tekst se čita.
- **Manji pozivni znakovi između \< \>** (IZ7NLJ): izbor u izborniku Pogled, zadano isključen. Dugi retci zauzimaju manje mjesta, a država se lakše čita.
- **Popis frekvencija** (IZ7NLJ): u Postavke › Općenito birate mu font i poravnanje. Stranica Frekvencije ima tri unutarnje kartice i filtre Opseg i Način rada, a čitljiva je i na 1024x768.
- **JTDX prikaz** (IZ7NLJ): razdjelnik između dvaju prozora dekodiranja može se povući još više udesno.

### Radio i SDR

- **Klik na mod** (IK0NHT, Pierluigi): vraća radio u podatkovni mod ako ga je drugi program ostavio na LSB-u ili CW-u.
- **IC-7610 kao SDR** (IK0XBX): jedna stavka, «IC-7610 (automatski)», sama pronalazi pravi put.
- **KiwiSDR i mrežni SDR:** zalijepite adresu web-stranice; čuvaju se posljednje korišteni i omiljeni prijemnici.
- **MAP65 i QMAP s više prijemnika:** RTL-SDR, Airspy, HackRF, SoapySDR i HPSDR, također s dvije antene. Linrad radi kao i prije. Prate radio i kad je SDR na njegovu MF izlazu.
- **Široki pojas u karticama** (IK0NHT): KV i 50 MHz, VHF s transverterom, MAP65 i QMAP, svaki sa svojim kanalima.
- **MSKMAP, eksperimentalno:** zaseban program koji dekodira MSK144 po cijeloj širini SDR-a. Dvaput kliknite postaju i NBMODES odlazi onamo s već upisanim pozivnim znakom; TX uključujete vi.
- **Profili** (DK5EW): pozivni znak i lokator već su upisani, a gumb izrađuje profil za drugi radio. **Pretvori u profil za jednu radiostanicu…** daje vlastiti radio i zvuk profilu koji je mijenjao samo pozivni znak.

### Mreža i dnevnik

- **LiveCQ od N6NU:** možete slati svoja dekodiranja i čitati tuđa. Prema zadanim postavkama isključeno.
- **DX cluster** (IC8FAX): izbor fonta, postavke u istom prozoru, automatski spot svakog QSO-a (prema zadanim postavkama isključen).
- **LoTW** (DD0VF, Steffen): završni datum po izboru, a opcije se otvaraju i iz Filtara.
- **QRZ i Club Log** (IU8MHG, Gianni): razmaci kopirani s ključem uklanjaju se, a ključ se može ponovno upisati iz izbornika.
- **Uvoz QSO-a iz Log4OM i CQRLOG:** frekvencija, dan i vrijeme su točni. Ako ste već uvozili iz CQRLOG-a ili drugog SQLite dnevnika, izbrišite te QSO-e prije novog uvoza, inače će biti dvostruki.
- **Točnija savezna država SAD-a:** kad se polje lokatora proteže na više država, koristi se lokator iz CALL3, a država se upisuje i u dnevnik. **Dopuni američke države koje nedostaju…**, u izborniku prozora Dnevnik, dopunjuje stare QSO-e: najprije pokaže brojke i pita.
- **Spremljene WAV datoteke** i samo na **1 dan**: Datoteka › Spremanje › Čuvaj spremljene WAV datoteke.

### Lakše

- Spremanje datoteke CALL3.TXT svakog sata skraćeno je s približno 3,5 na 0,3 sekunde. Ploča s naredbama više se ne mjeri ponovno pri svakom početku i kraju TX-a. Izvan FT8 i FT4 oslobađa se približno 50 MB.

Ove su funkcije isprobane na računalu, još ne u eteru. Ako ih koristite, javite nam kako je prošlo.
