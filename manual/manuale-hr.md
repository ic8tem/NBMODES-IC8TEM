---
title: "NBMODES-IC8TEM — Korisnički priručnik"
subtitle: "Inačica 1.19.0 · siječanj 2027."
lang: hr
toc-title: "Sadržaj"
---

# Što je NBMODES

NBMODES-IC8TEM je program za digitalne vrste rada u radioamaterizmu. Temelji se na **WSJT-X 3.3.0-beta8** (K1JT i WSJT tim) i zadržava sve njegove vrste rada i dekodere. Dodaje funkcije preuzete iz **JTDX-a** i **MSHV-a** (LZ2HV) te druge, napisane posebno za rad na VHF-u, meteor scatter, EME i HF DX.

Program je zamišljen **i za stara računala**: dovoljni su Windows 7, 4 GB RAM-a i 2 jezgre. Svaka zahtjevna funkcija prilagođava se snazi računala, a potrošnja RAM-a i CPU-a vidi se u **Pomoć › Resursi (RAM i CPU)…**.

Ukratko, u usporedbi s WSJT-X-om dobivate:

- preuređen glavni prozor sa stupcem naredbi desno i automatskim rasporedima za male zaslone;
- **kasnu fazu** FT8/FT4, koja svako razdoblje ponovno čita drugim dekoderima i vraća najslabije signale;
- **Multi Answer** iz MSHV-a (više QSO-ova odjednom, složene poruke) i **Lov W&P+**;
- meteor scatter vrste rada iz MSHV-a (FSK441, JTMS, ISCAT, JT6M) i **MS prikaz** za pingove;
- KST chat, DX cluster, aircraft scatter, EME prozor, rotator, upozorenja na tropo/Es otvaranja;
- SDR izvore (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) i **širokopojasno slušanje** na HF-u;
- **a priori filtar**, koji zadržava sumnjiva AP dekodiranja dok se ne potvrde;
- automatska ažuriranja uz potvrdu, detaljan dnevnik i gumb za prijavu problema.

Ovaj se priručnik otvara i u programu: **Pomoć › Priručnik NBMODES…** prikazuje prozor sa sadržajem na koji se može kliknuti, pretraživanjem (Ctrl+F) i gumbom **Otvori PDF** za ispis.

> **O nazivima.** U ovom su priručniku naredbe napisane onako kako izgledaju na hrvatskom: *Izbornik › Podizbornik › Stavka*. Na drugom jeziku nazivi se mijenjaju, ali položaj ostaje isti. Od inačice 1.11.0 postoji jedan izbornik, **☰**, u svim prikazima (i **Ctrl+Shift+M**): *Datoteka › …* znači *☰ › Datoteka › …*.

# Što je novo u 1.19.0

## Dekodiranje

- **MSK144:** dekoder MSHV sada radi i u MSK144, uz onaj iz WSJT-X-a. Novo je i: pomoć dvaju poznatih pozivnih znakova (oznaka «a2»), traženje slabog signala ispod jakog i dublje ispravljanje pogrešaka. Sve se dodaje onome što se dekodiralo i prije.
- **FSK441:** cijeli redak «(N)» s dva točna pozivna znaka pomiče QSO naprijed. Retci bez ičega prepoznatljivog su sivi. **Nepročitano: N** čuva posljednjih 20 nepročitanih pingova: jednim klikom pokušavate ponovno.
- **FT8, više slabih signala:** više prolaza u kasnoj fazi, oni zahtjevniji samo na brzim računalima. Granični signali su sivi s «?»: ne pokreću automatski odgovor i ne šalju se na PSK Reporter.
- **FT8, dB kao u WSJT-X-u:** raporti koji se šalju jakim postajama viši su nego prije.
- **FT4:** jedan prolaz više za slabe signale i manje posla za računalo. Osjetljivi motor uvijek je uključen i nema se što birati.
- **QO-100 i sateliti:** s uključenim **Oporavkom drifta** vraćaju se FT8 signali koji klize po frekvenciji, od 144 MHz naviše. Zadano isključeno, samo za brza računala.
- **Q65:** vidi se koliko je razdoblja zbrojeno. U EME-u upozorenje stiže 10, 3 i 1 minutu prije kraja zajedničkog prozora Mjeseca.
- **Koliko je redak siguran:** zadržite miš na FT8 ili FT4 retku i oblačić kaže «siguran», «dobar» ili «granični».

## Sigurnost odašiljanja

- **Čuvar PTT-a** (Windows): mali zasebni program otpušta PTT ako se NBMODES sruši ili se nasilno zatvori.
- **TX bez operatora:** zaustavlja se nakon onoliko minuta koliko odaberete. Zadano isključeno, u Postavke › Općenito.
- **Dekoder koji se ne pokreće ponovno:** NBMODES ostaje otvoren, zaustavlja TX i pokušava opet nakon 5, 15 i 60 sekundi. U MSK144 možete nastaviti odašiljati.
- **Multi Answer** je uvijek isključen kad se NBMODES pokrene.
- **Zatvaranje tijekom QSO-a:** možete odabrati **Zatvori na kraju QSO-a**.
- **Hound:** minute pozivanja biraju se u Postavkama.

## Prozori

- **Izbornik uvijek vidljiv** (IK0NHT, Pierluigi): okvir koji ga je skrivao više ne postoji.
- **Već odrađene postaje precrtane u svakoj poruci** (IZ8EDJ, Oreste), ne samo u CQ i 73.
- **Upozorenje «vas zove»** (IZ0BTV, Simone): s «CQ: Nitko» ostaje na zaslonu dok vas netko zove. Ako ih je više, izmjenjuju se.
- **Dvije teme visokog kontrasta**, crna i bijela, te čitljivije tamne teme.
- **Ctrl i kotačić miša** mijenjaju veličinu dekodiranja. Naizmjenično sjenčanje redaka nalazi se u izborniku Pogled.
- **Dvostruko slušanje** (IK0NHT): «[S]» označava retke koje je čuo samo SDR. Širokopojasno slušanje obuhvaća i 160 i 80 metara.

## Dnevnik, mreža i datoteke

- **eQSL, QRZ i Club Log:** bez mreže QSO-i čekaju i sami odlaze kad se mreža vrati. **Neposlano**, u prozoru Dnevnik, kaže koji nedostaju i zašto. Nakon ispravka NBMODES pita treba li ponovno poslati QSO.
- **Lozinka za eQSL** je u spremniku ključeva sustava, više nije u čitljivom obliku. Ako se vratite na stariju inačicu, morate je ponovno upisati.
- **Savezne države SAD-a po opsegu:** tablica odrađenih i potvrđenih država, u izborniku prozora Dnevnik.
- **JTAlert i GridTracker** primaju i retke koje skrivaju filtri. Drugi program više ne može zatvoriti NBMODES.
- **KiwiSDR:** ono što on čuje više se ne šalje ni na PSK Reporter ni na LiveCQ.
- **Spremljene WAV datoteke:** najviše 5 GB, ili koliko sami odaberete. Prvi put upozorenje stiže tri dana prije nego što se išta izbriše.
- **Posljednjih 10 minuta zvuka** za ponovno dekodiranje. Zadano isključeno.
- **Oštećene postavke:** NBMODES sam vraća kopiju od nekog prethodnog dana i to vam javi.
- **Konfiguracije WSJT-X-a** mogu se uvesti kao potpuni profili.

## Lakše

- MSHV motori zauzimaju 71-78 MB memorije manje, a dnevnik programa mnogo se rjeđe zapisuje na disk.

Ove su funkcije isprobane na računalu, još ne u eteru. Ako ih koristite, javite nam kako je prošlo.

# Što je novo u 1.18.0

## QSO-ovi i dekodiranje

- **Multi Answer, TX koji je ostajao isključen** (IZ0BTV, Simone): NBMODES se sada sam vraća na CQ, i kad druga postaja ne primi vaš RR73 pa ponovi raport. Zapisnik kaže zašto se TX isključio. RR73 se odmah šalje ponovno, i kad je «CQ:» isključen.
- **Multi Answer s više slotova** (IW0QOX, Andrea): postaje koje su već zaključile QSO dobivaju 73, a ne još jedan RR73.
- **Sumnjiv lokator:** u FT8 i FT4 oznaka «⚠» pokazuje lokator daleko od države pozivnog znaka. Redak ostaje, ali se ne računa kao novo polje.
- **Pozivna oznaka i lokator bez CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» više se ne prikazuje kao Japan; država je ona pozivne oznake.
- **Dvostruki klik na 73 složenog pozivnog znaka** (IZ7NLJ): na retku kao što je «IU5SEY/7 \<E21EIC\> 73» sada se poziva E21EIC. Prije je ostajao prethodni DX i on je dobivao 73.
- **MSK144:** još jedan pokušaj na pingovima kod kojih se faza signala pomiče. Dodaje se prijašnjem dekoderu, a da ga ne mijenja.
- **FSK441, drugi dekoder (N):** sada je zadano uključen, a jednom se uključuje i onima koji nadograđuju. Ako ga isključite, ostaje isključen.
- **FT8, manje pogrešnih raporta:** nestali su oni koje je dekoder prenosio iz prethodnog perioda.
- **Upozorenje Hound:** poruka vam javlja je li Hound ili SuperHound uključen na uobičajenoj pozivnoj frekvenciji FT8.

## Prozori

- **Prozori koji se bolje prilagođavaju:** ista veličina uvijek daje isti izgled, a gumbi se sužavaju umjesto da izlaze preko ruba.
- **Iste naredbe u svim prikazima.** Naredbe samo jednog moda vide se samo u tom modu.
- **Brojač QSO-a i polja** za mod koji se koristi.
- **Prozor Log poredan po datumu i vremenu** (IC8FAX).
- **Boja u svim redovima** (IK3BNO, Emiliano): uključena od početka, a jednom i za one koji nadograđuju.
- **Vodopad sa skalom gore** (IC8AIK, Mario): po izboru, u gumbu za linije i vrijeme u spektru.
- **Tamne teme:** zelena za «već rađeno» je tamnija i tekst se čita.
- **Manji pozivni znakovi između < >** (IZ7NLJ): izbor u izborniku Pogled, zadano isključen. Dugi retci zauzimaju manje mjesta, a država se lakše čita.
- **Popis frekvencija** (IZ7NLJ): u Postavke › Općenito birate mu font i poravnanje. Stranica Frekvencije ima tri unutarnje kartice i filtre Opseg i Način rada, a čitljiva je i na 1024x768.
- **JTDX prikaz** (IZ7NLJ): razdjelnik između dvaju prozora dekodiranja može se povući još više udesno.

## Radio i SDR

- **Klik na mod** (IK0NHT, Pierluigi): vraća radio u podatkovni mod ako ga je drugi program ostavio na LSB-u ili CW-u.
- **IC-7610 kao SDR** (IK0XBX): jedna stavka, «IC-7610 (automatski)», sama pronalazi pravi put.
- **KiwiSDR i mrežni SDR:** zalijepite adresu web-stranice; čuvaju se posljednje korišteni i omiljeni prijemnici.
- **MAP65 i QMAP s više prijemnika:** RTL-SDR, Airspy, HackRF, SoapySDR i HPSDR, također s dvije antene. Linrad radi kao i prije. Prate radio i kad je SDR na njegovu MF izlazu.
- **Široki pojas u karticama** (IK0NHT): KV i 50 MHz, VHF s transverterom, MAP65 i QMAP, svaki sa svojim kanalima.
- **MSKMAP, eksperimentalno:** zaseban program koji dekodira MSK144 po cijeloj širini SDR-a. Dvaput kliknite postaju i NBMODES odlazi onamo s već upisanim pozivnim znakom; TX uključujete vi.
- **Profili** (DK5EW): pozivni znak i lokator već su upisani, a gumb izrađuje profil za drugi radio. **Pretvori u profil za jednu radiostanicu…** daje vlastiti radio i zvuk profilu koji je mijenjao samo pozivni znak.

## Mreža i dnevnik

- **LiveCQ od N6NU:** možete slati svoja dekodiranja i čitati tuđa. Prema zadanim postavkama isključeno.
- **DX cluster** (IC8FAX): izbor fonta, postavke u istom prozoru, automatski spot svakog QSO-a (prema zadanim postavkama isključen).
- **LoTW** (DD0VF, Steffen): završni datum po izboru, a opcije se otvaraju i iz Filtara.
- **QRZ i Club Log** (IU8MHG, Gianni): razmaci kopirani s ključem uklanjaju se, a ključ se može ponovno upisati iz izbornika.
- **Uvoz QSO-a iz Log4OM i CQRLOG:** frekvencija, dan i vrijeme su točni. Ako ste već uvozili iz CQRLOG-a ili drugog SQLite dnevnika, izbrišite te QSO-e prije novog uvoza, inače će biti dvostruki.
- **Točnija savezna država SAD-a:** kad se polje lokatora proteže na više država, koristi se lokator iz CALL3, a država se upisuje i u dnevnik. **Dopuni američke države koje nedostaju…**, u izborniku prozora Dnevnik, dopunjuje stare QSO-e: najprije pokaže brojke i pita.
- **Spremljene WAV datoteke** i samo na **1 dan**: Datoteka › Spremanje › Čuvaj spremljene WAV datoteke.

## Lakše

- Spremanje datoteke CALL3.TXT svakog sata skraćeno je s približno 3,5 na 0,3 sekunde. Ploča s naredbama više se ne mjeri ponovno pri svakom početku i kraju TX-a. Izvan FT8 i FT4 oslobađa se približno 50 MB.

Ove su funkcije isprobane na računalu, još ne u eteru. Ako ih koristite, javite nam kako je prošlo.

# Što je novo u 1.11.0

Inačica 1.11.0 uvodi red u sučelje (jedan izbornik ☰ u svim prikazima, iste naredbe u svim prikazima, opisi u izbornicima), donosi iz JTDX-a isticanje i mnogo potpuniji uvoz postavki, čini sigurnima automatska ažuriranja i čišćenje spremljenih datoteka te dodaje rotator na vrućim točkama, KiwiSDR i SpyServer te tekstne prozore za cluster i zrakoplove. Dok je neka nova funkcija isključena, dekodiranja, datoteke i zaslon ostaju kao prije.

## Kako prijeći na 1.11.0 (najprije pročitajte ovo)

- **Ako imate 1.9.0 ili 1.10.0, inačicu 1.19.0 morate jednom instalirati ručno.** Te inačice ne vide novi paket za ažuriranje (`.nbmpkg2`). Preuzmite instalacijski program sa stranice izdanja (releases) NBMODES-IC8TEM na GitHubu: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) za 64-bitni Windows, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) za 32-bitni Windows, iste vrste kakvu ste imali. Instalirajte ga preko stare inačice: postavke i dnevnik ostaju.
- **Nakon toga ažuriranja su automatska, uz potvrdu**: NBMODES sam preuzima i provjerava novu inačicu, zatim pita **«Install now?»** (instalirati sada?) i instalira tek kad je stanica neaktivna (vidi «Automatska ažuriranja» u poglavlju **Alati za provjeru**).
- Novi naziv paketa štiti one koji koriste 32-bitnu inačicu: prije su mogli dobiti 64-bitni paket, nakon čega se NBMODES više nije pokretao.

## Jedan izbornik ☰ i opisi u izbornicima

- **Jedan izbornik u svim prikazima.** U normalnom i JTDX prikazu plava traka na vrhu ima samo **☰ Izbornik** (riječi Datoteka, Pogled, Dekodiranje… više nisu ondje); u kompaktnom i MSHV prikazu tu je uobičajeni gumb **☰**. **Ctrl+Shift+M** ga otvara u svim prikazima. Na vrhu je **Automation** (automatizacija: Multi Answer, Lov W&P+, Wait and Pounce, Odgovor na CQ, DXpedition Fox/Hound, Lokatori i DXCC); ispod su Datoteka, Pogled, Dekodiranje, Dodaci, Alati, Profili i Pomoć, kao prije. Stavke iz Automation ostaju i u Dodacima. U ovom priručniku «Datoteka › …» znači «☰ › Datoteka › …». Prečaci na tipkovnici su isti.
- **Menu tooltips** (opisi u izbornicima): ako zadržite miš na stavci izbornika, vidite što radi, pokreće li odašiljanje i zašto je siva. Isključuju se u **☰ › Pogled › Menu tooltips** (zadano uključeni).
- U prozorima s karticama nazivi kartica više nisu odrezani.

## Prikazi: iste naredbe posvuda

- **Naredba je jedna te ista u svim prikazima**: Auto Seq, Samo CQ, F Tol, «Tx CQ» i Zadrži Tx frek. (u JTDX prikazu zove se **Tx/Rx Split**) rade jednako u svim prikazima, a kopije su sive kad je prava naredba siva. Ako prikaz ne pokazuje naredbu koja je uključena, to i javlja: «⚠ Active, not shown here: …» (aktivno, ovdje nije prikazano).
- **Profil, vrsta rada i opseg u plavoj traci**: **birač profila** (gumb s nazivom profila, s «+» za izradu novog profila) nalazi se u plavoj traci na vrhu, odmah iza naslova, a prije ☰ Izbornik. Ako je plava traka preuska (prozori uži od otprilike 900 piksela), birač profila ustupa mjesto gumbu s nazivom profila na dnu; u kompaktnom i MSHV prikazu gumb je u donjoj traci. Redovi tipki Vrsta rada i Opseg mogu se sakriti s **Pogled › Show the Mode and Band rows** (prikaži redove Vrsta rada i Opseg) ili s **Postavke › Razno › Mode and Band rows:** (redovi Vrsta rada i Opseg: Automatski / Always shown, uvijek prikazani / Always hidden, uvijek skriveni). S **Automatski** (zadano) skriveni su kad je prozor uži od 1100 piksela; kad su skriveni, u plavoj traci pojavljuju se padajući popisi **Vrsta rada** i **Opseg**, s istim vrstama rada i opsezima kao na tipkama.
- **Normalni prikaz u malim prozorima**: ispod otprilike 1440×900 stupac Stanje sklapa se u gumb **Stanje**; ispod 1100 piksela prozori dekodiranja postaju širi.
- **Kompaktni prikaz**: s isključenim Multi Answerom postoji okvir **Commands** (naredbe) s naredbama kartice, a ispod gumba uvijek su **Vol RX**, **Vol TX** i **Zadrži Tx frek.**
- **JTDX prikaz**: razdjelnik između dekodiranja i desnog dijela može se pomicati i njegov se položaj sprema; kartica Fox vidi se cijela na 1024×768.
- **JTDX prikaz u tri stupca**: na zaslonima od 15" (1366×768, 1280×720) Aktivnost na opsegu, RX frekvencija i naredbe stoje jedna uz drugu. **JTDX view, two columns** (JTDX prikaz, dva stupca) drugi je izbor u **☰ › Pogled › Raspored glavnog prozora**: dekodiranja jedno uz drugo u punoj širini, a naredbe u traci ispod. Do 1366 piksela kartica Multi Answera je kompaktnija.
- **Uvećan prozor pri prvom pokretanju**: prvi put se glavni prozor otvara uvećan (maksimiziran); poslije se otvara onako kako je bio kad ste ga zatvorili.
- **MSHV prikaz**: kad nema dovoljno mjesta, prvi popušta spektar, pa dekodiranja i naredbe ostaju cijeli; pri prelasku na MSK144 naredbe više ne iskaču sa svog mjesta.
- **Uži spektar**: na monitorima 4:3 vodopad se sužava do 0-3000 Hz u 1024 piksela, zaglavlje se prelama u dva reda i postoji okvir **Scale** (ljestvica), kao u JTDX-u.
- **Zvučni spektar od 0 do 3000 Hz** kao zadano: pri prvom otvaranju spektar prikazuje 0-3000 Hz, a **Početak** je uvijek vidljiv u zaglavlju. **Dekodiranje** ipak uvijek seže najmanje do 4000 Hz: signali iznad 3000 Hz dekodiraju se i ako ih ne vidite na spektru.
- **MS prikaz u zasebnom prozoru**, za trećinu manjem, s tekstom iste veličine.
- **Kotačić tek nakon klika**: Vol RX, Vol TX, AGC i snaga mijenjaju se kotačićem miša tek nakon klika na klizač, da ih ne promijenite slučajno kad miš prijeđe preko njih.

Pogledajte poglavlje **Glavni prozor**.

## Fox, Hound, SuperFox i SuperHound u svim prikazima

Podizbornik **DXpedition (Fox/Hound)** u **☰ › Automation** i u **☰ › Dekodiranje › Vrsta rada**, s jednim označenim izborom (Isključeno, Hound, SuperHound, Fox, SuperFox), uz «Automatski Hound kad se čuje Fox» i «Prepoznaj SuperFox u normalnom FT8»; crveni gumb pokazuje stanje. S Foxom ili SuperFoxom Multi Answer se isključuje i vraća se s normalnim FT8. Pri izlasku iz FT8 Fox i Hound sami se isključuju, zajedno s Omogući TX.

## Filtri, Bypass, isticanje i crveni redovi

- **Gumb Bypass** u zaglavlju Aktivnosti na opsegu, u svim prikazima: na trenutak prikazuje sve; nikad nije uključen zajedno s **Filteri** i CQ/73.
- **Isti blok za slušanje u svim prikazima**: Dubina, NB2, ZAP, AGCc, Filteri, Bypass, CQ/73 i **More…** (više), a izbornik **☰ › Dekodiranje** složen je u iste skupine (**Signal cleaning**, čišćenje signala; **Lines to show**, redovi za prikaz; **Meteorsko raspršenje**). Nijedna opcija nije uklonjena.
- **Highlight callsigns, grids and countries** (istakni pozivne znakove, lokatore i države), kao u JTDX-u: redovi koje tražite ispisuju se velikim kosim slovima u boji koju odaberete, a ništa se ne skriva. U JTDX prikazu tri reda «pozivni znakovi / lokatori / države» sada ističu umjesto da skrivaju.
- **Tko vas zove, uvijek je crven**: crvena pozadina i crni tekst u svim prikazima i prozorima.
- **Polja filtara bez ograničenja duljine**, a kratki naziv države radi i u DXCC filtrima («Germany»).
- Filtar «samo CQ/73» filtrira i u SWL prikazu i na potvrđenim AP redovima.

Pogledajte poglavlje **Boje, obavijesti i filtri**.

## Potpuniji uvoz iz JTDX-a

**☰ › Datoteka › Uvezi postavke iz WSJT-X / JTDX / MSHV…** sada iz JTDX-a preuzima oba skupa boja (svijetli i tamni), filtre poruka, popise traženih, upozorenja i lokator do 8 znakova; sa zvukom preko TCI-ja uključuje i TX zvuk preko TCI-ja. Preuzima i tražene države (uključujući WAE entitete), JTDX filtre koji skrivaju pozivne znakove ili države (ako su bili uključeni u JTDX-u), **Hide partially transmitted messages** (sakrij djelomično poslane poruke) i broj FT8 prolaza. Lozinke i tokeni nikad se ne preuzimaju. Pogledajte poglavlje **Instalacija i prvo pokretanje**.

## Dekodiranje

- **Složeni pozivni znakovi**: dodatna memorija u višedretvenom FT8 dekoderu, zadano uključena, pronalazi više redova sa složenim pozivnim znakovima ili «< >».
- **JTDX rc9 front end** i **WSJT-X b8 kao dodatak**: dvije eksperimentalne opcije FT8 dekodera, zadano isključene.
- **MSK144**: ping se dekodira samo jednom, bez dvostrukih redova.
- **Traženje lokatora** (gumb Potraži, Ctrl+L, dvostruki klik) i nakon milijun redova CALL3.TXT-a: prije se pozivni znakovi iza OM6KDD nisu pronalazili.
- **Dekodiranje najmanje do 4000 Hz**: i kasna faza i drugi SDR kanal, koji su prije stajali na 3200 Hz.
- **Tx CQ odmah siv** kad pozivni znak postane složen, i pri zatvaranju Postavki i pri promjeni podprofila; CQ frekvencija može se upisati samo s uključenim **Tx CQ**.
- **Dva otvorena NBMODES-a**: dekodiranja kasne faze više se ne miješaju između dviju kopija.

## Uređaj i CAT

- **TX na istoj frekvenciji kao DX**: novi okvir **Allow TX on the same frequency as the DX** (dopusti TX na istoj frekvenciji kao DX), u *Postavke › Općenito*, skupina **Ponašanje**, **zadano je uključen**, i za one koji ažuriraju. U FT8 i FT4 više nema anti-QRM zaustavljanja iz WSJT-X-a: ako zovete DX na njegovoj frekvenciji, a on odgovori nekom drugom, TX se nastavlja. Zaustavljanje ostaje u Fox/Houndu, u natjecanjima, s Lovom W&P+ i s Multi Answerom. Ako želite ponašanje kao u WSJT-X-u i JTDX-u, isključite ga. Zatražio IK0NHT.
- **Uključivanje i isključivanje uređaja** iz programa, kao u JTDX-u: **☰ › Alati › Radio power** (napajanje uređaja) i dva okvira u **Postavke › Radio**.
- **Split «Fake It»**: VFO B zaostao od neke druge uporabe više ne postaje frekvencija odašiljanja; frekvencija odašiljanja provjerava se prije PTT-a.
- **Bez CAT-a** program ponovno kreće od zadnje korištene frekvencije.
- **ALC**: ograničenje Vol TX ostaje fiksno i više ne pada s uređajima koji ALC šalju samo kao 0 ili 100%.
- **Dvostruki klik na spot s uključenim Omogući TX**: opseg se mijenja, a Omogući TX se isključuje, da stara poruka ne ode u eter na novom opsegu.
- Na Linuxu je padajući popis zvučnih kartica običan popis s klizačem.
- **Uređaji na TCI-ju**: ako SDR program (ExpertSDR, Thetis…) prestane odgovarati dok je veza još otvorena, ili ako RX zvuk više ne stiže, NBMODES to primijeti, javi u traci stanja i sam se ponovno spaja svakih 5 sekundi; ne odašilje dok se veza ne vrati.
- **Drugi NBMODES na istom uređaju**: ako drugi NBMODES već upravlja istim uređajem (isti COM priključak ili isti TCI), druga kopija pokreće se **bez CAT-a, samo za slušanje**: prima zvuk, ne upravlja uređajem i ne odašilje. Postavke se ne mijenjaju.
- **CAT zaglavljen u upravljačkom programu**: ako uređaj ne odgovara 45 sekundi, upozorenje vam kaže što učiniti (izvući USB kabel na nekoliko sekundi); NBMODES se sam ponovno spaja. Poveznica **Detalji** u crvenom okviru prikazuje zadnje Hamlibove poruke, a Hamlibova greška ispisuje se u jednoj rečenici.
- **Zaglavljena kopija pri pokretanju**: ako je neka kopija NBMODES-a zaglavila pri zatvaranju, pri pokretanju je možete zatvoriti i normalno pokrenuti program.
- **Sat se sam ispravlja**: ako sat računala žuri ili kasni, NBMODES ga mjeri prema NTP poslužitelju (ili, ako nijedan poslužitelj ne odgovara, prema prosječnom DT-u dekodiranja) i ispravlja do 3 sekunde za prijam i odašiljanje, bez diranja Windowsova sata. Pogledajte «Sat i razdoblje» u poglavlju **Glavni prozor**.

## Dnevnik

- Nakon svakog upisanog QSO-a traka stanja javlja «QSO s … upisan u dnevnik (opseg vrsta rada)».
- RX frekvencija u dnevniku izračunava se iz RX zvuka, a u prozoru za upis QSO-a postoji polje za TX frekvenciju: ideje PA1HD-a za QO-100.
- Prozor dnevnika osvježava se nakon svakog QSO-a.

## SDR, širokopojasno slušanje, cluster i zrakoplovi

- **KiwiSDR** (I/Q i zvuk) i **SpyServer**: mrežni prijamnici, samo prijam.
- Kartica **DX alerts** (DX upozorenja) u širokopojasnom HF slušanju: jedan red za svaki DX koji treba pozvati, s opsezima i vrstama rada na kojima se čuje.
- **Dvostruko slušanje SDR + uređaj** s ispravnim brojačima i kočnicom za udaljene prijamnike.
- **ExtIO iste arhitekture kao program**: 64-bitni NBMODES (x64) učitava 64-bitne ExtIO DLL-ove, 32-bitni NBMODES (x86) učitava 32-bitne ExtIO DLL-ove (gotovo sve one napravljene za HDSDR). DLL pogrešne arhitekture daje jasnu poruku: instalirajte NBMODES iste arhitekture kao DLL.
- Prozor **Telnet cluster** s tekstom poslužitelja i prozor **Aircraft data** (podaci o zrakoplovima) sa svakom razmjenom s airplanes.live, VHF e Superiori i OpenSky.
- Drugi kanal i široki kanali u zasebnoj dretvi: otprilike četvrtina manje CPU-a s četiri ili više kanala.

## Rotator i prozor «Station»

- **☰ › Alati › Station (rotator, power, SWR)…** (stanica: rotator, snaga, SWR): rotator (okreni, zaustavi, prema DX-u, dugi put) i mjerač snage uređaja u jednom prozoru.
- **Rotator na vruće točke A/B** u meteor scatter vrstama rada, sa stranom odabranom na početku skeda.

## Makroi kao u MSHV-u

Makroi Tx1–Tx7 kao u MSHV-u, i za MSK144, FT8, FT4, Q65 i JT65, nalaze se na kartici **Tx makroi** u Postavkama; **☰ › Alati › MS macros (as MSHV)…** (MS makroi kao u MSHV-u) otvara tu karticu. Zadani makroi daju iste poruke kao prije.

## Memorija na računalima s malo RAM-a

- **Vodopad i grafička kartica**: s nekim grafičkim karticama vodopad koji crta GPU neprestano je zauzimao memoriju. Sada NBMODES to primijeti, prebaci crtanje na procesor i javi to u traci stanja. S **☰ › Pogled › Izgled › Iscrtavanje vodopada i spektra › Automatski (GPU ako je prikladan)** nakon 7 dana ponovno pokušava s GPU-om; s **Uvijek s GPU-om** ostaje na GPU-u.
- **Povijest okna**: na računalima s 4 GB RAM-a ili manje okna dekodiranja čuvaju zadnjih 1000 redova (2000 do 1.13; u 32-bitnoj inačici s više od 4 GB ima ih 2000), da memorija ne raste u dugim sesijama.
- **Brži CALL3.TXT**: čita se u djeliću sekunde, kasna faza ne drži njegovu drugu kopiju u memoriji, a datoteka se sprema najviše jednom na sat i pri zatvaranju.

## Zatvaranje, zamrzavanja i dnevnici

- **Nema više zamrzavanja pri zatvaranju**: na uređaj se čeka najviše 10 sekundi, a CALL3.TXT se zapisuje u pozadini; NBMODES se zatvara i ako uređaj ili neka veza ne odgovara.
- **Upozorenje o zamrzavanju**: ako se NBMODES zamrzne na 60 sekundi, prozor «NBMODES is not responding» (NBMODES ne odgovara) to javlja i na Radnoj površini priprema zip datoteku za podršku koju šaljete IC8TEM-u. Možete odabrati **Wait** (čekaj) ili **Zatvori**.
- **«Preparing the callsign list…»** (pripremam popis pozivnih znakova…): ovaj se red pojavljuje u traci stanja dok NBMODES ponovno čita popis pozivnih znakova, da ne izgleda zamrznuto.
- **Detaljni dnevnici**: čuva se zadnjih 30 dana, zatim se sami brišu.

## Sigurnija ažuriranja i spremljene datoteke

- **Ažuriranja uz potvrdu**: samo službene inačice, nikakav token za izradu, nikad tijekom odašiljanja, samo jedna preuzeta kopija, sigurnosna kopija prije instalacije i povratak na prethodnu inačicu ako nešto pođe po zlu.
- **Čišćenje spremljenih datoteka**: «Ukloni spremljene datoteke nakon 30 dana» i «Čuvaj spremljene WAV datoteke» brišu samo datoteke s nazivima koje im daje program; prije je prva opcija brisala sve staro u mapi.
- **Provjera ažuriranja najviše jednom dnevno**: NBMODES ne pita GitHub pri svakom pokretanju; **Provjeri sada** uvijek odmah provjerava.
- **Početni zaslon**: ako ste označili **Do not show this again** (ne prikazuj ponovno), on se ponovno pojavi jednom sa svakom novom inačicom; sada okvir uvijek prihvaća klik.

## Zadnje dopune u 1.11.0

- **Na računalima koja ne stižu** (stavka 490): prvo dekodiranje ide do 3000 Hz umjesto do 4000, zatim se smanjuju ciklusi i osjetljivost; kad računalo opet ima mjesta, samo se vraća na 4000 Hz. Pogledajte odjeljak **Spora računala** u poglavlju **Dekodiranje**.
- **JTDX prikaz** (stavka 500): uz **Potraži** i **Dodaj** čitate azimut i udaljenost DX-a (**Az** i **km**; u MS vrstama rada i **HOT** i **El**), kao u JTDX-u. Tipke Tx1–Tx6 mogu se čitati i s uskim prozorom, a odvojeni prozor **Stanje i dekodiranje** otvara se uz glavni.
- **Kompaktni prikaz: «Tko me prima»** (stavka 503): s isključenim Multi Answerom njegova kartica pokazuje **Tko me prima**, zadnje postaje koje su vas primile prema PSK Reporteru (pozivni znak, dB, udaljenost, prije koliko minuta); «recent/far» (nedavno/daleko) mijenja redoslijed, a ⧉ otvara cijeli popis, koji je i u **Prozori › Postaje koje me primaju (PSK Reporter)**.
- **Bez crvenih i plavih isticanja** (stavka 502): crvena (pozivni znak DX-a) i plava (lokator DX-a) isticanja naslijeđena iz WSJT-X Improved uklonjena su u svim prikazima; dva okvira nestala su iz Postavki.
- **Multi Answer** (stavka 499): postaja uzeta iz reda koja nikad ne odgovori napušta se nakon 3 poziva; ona koja je već odgovorila slijedi «Pokušaja po slotu prije napuštanja». Ako ponovno zove, vraća se u red. Ako opseg promijenite okretnim gumbom na uređaju, Multi Answer i Lov W&P+ se zaustavljaju.
- **FT-847** (stavka 504): označite **Očitaj i prikaži PWR i SWR** (Postavke › Radio) i na uređaju postavite tipku METER na PO: u TX-u NBMODES prikazuje snagu kao JTDX (okvirni vati). Snaga FT-847 ne može se podesiti preko CAT-a: umjesto klizača **Snaga** stoji tekst «Snaga: na radiju».
- **CAT priključak** (stavka 499): ako COM priključak za CAT nestane, ponovno se spaja sam kad se vrati (TX ostaje isključen). Pogrešnu vrstu rada na uređaju NBMODES sam ispravlja (stavka 497). **Isprobaj CAT** u kopiji samo za slušanje ostaje crven («Radio je već u upotrebi») (stavka 491).
- **Pomoć i prvo pokretanje** (stavka 491): **Pomoć › Ponovno prikaži početni zaslon**; pri prvom pokretanju nove inačice pojavi se mali prozor s novostima i **Otvori priručnik**, samo jednom; drugi MS prikaz ima vlastite postavke; JTDX uvoz donosi i uključivanje/isključivanje uređaja (RigPower); zip za podršku zove se `NBMODES-support-…zip`.
- **Zaglavljen tijekom odašiljanja** (stavka 494): ako NBMODES ostane zaglavljen dulje od 15 sekundi dok odašilje, sam otpušta PTT i zvuk i isključuje Omogući TX: odašiljanje se ne pokreće ponovno dok ga opet ne uključite.
- **Disk** (stavka 494): detaljni dnevnici ukupno ne prelaze 200 MB; s manje od 500 MB slobodnog mjesta na disku NBMODES briše spremljene WAV datoteke starije od jednog dana (nikad one iz zadnjeg dana).
- **Zvuk i stanje mirovanja** (stavka 495): zaustavljen zvuk: upozorenje nakon 5 s i novi pokušaj; nakon stanja mirovanja isključuje Omogući TX i ponovno spaja uređaj i zvuk (ispravak sata nije stanje mirovanja); UDP priključak već zauzet: prozor nudi nove priključke ili traži druge.
- **Samopopravak** (stavka 496): dekoder koji se zatvori sam se ponovno pokreće; zaključani ADIF dnevnik: pričuvna datoteka i novi pokušaj; prozori izvan zaslona vraćaju se na zaslon. Ako antivirus stavi dekoder ili neku njegovu DLL datoteku u karantenu, NBMODES se ne zatvara: upozorenje kaže koja datoteka nedostaje i kako je vratiti (ili ponovno instalirati), uz **Pokušaj ponovno**; dok datoteka nedostaje, stalni crveni tekst podsjeća na to, a klik na njega ponovno otvara upozorenje.
- **Memorija, ALL.TXT, duplikati, .ini** (stavke 497 i 499): 32-bitna inačica s malo memorije oslobađa dio memorije i jednom upozorava; ALL.TXT je jedna datoteka po mjesecu; dvostruki QSO ipak se upisuje, uz upozorenje; oštećeni .ini s postavkama sam se zamjenjuje sigurnosnom kopijom.
- **Ispitivanja (`--test-mode`)** (stavka 492): NBMODES ne preuzima ništa s interneta (CALL3, LoTW, cty.dat, Hamlib, uzorke, kalendar DXpedicija). Naučeni lokatori idu u `CALL3-in-attesa.txt` i pri zatvaranju u CALL3.TXT; CALL3.TXT s dvostrukim blokovima na kraju sam se očisti bez gubitka unosa; ručni, fiksni i cluster unosi više se ne mijenjaju sa spotovima.

### Korištenje JTAlerta s NBMODES-IC8TEM

JTAlert još ne poznaje NBMODES-IC8TEM po imenu: pri pokretanju traži WSJT-X (`wsjtx.exe`) i iz njegovih postavki uzima UDP priključak. Zato jednom pokrenite WSJT-X, prije NBMODES-a.

1. U WSJT-X-u, Postavke › Izvještavanje, zapišite adresu i priključak «UDP Server» (obično `127.0.0.1` i `2237`); ostavite uključeno «Accept UDP requests» (prihvati UDP zahtjeve).
2. U NBMODES-u, ista kartica: **ista adresa i isti priključak**, «Prihvatite UDP zahtjeve» uključeno i «Predstavi se kao WSJT-X preko UDP-a» uključeno. Zatvorite NBMODES.
3. Pokrenite WSJT-X, zatim JTAlert; pričekajte da se spoji.
4. Zatvorite WSJT-X; **JTAlert ostavite da radi**.
5. Otvorite NBMODES: nakon nekoliko sekundi JTAlert prima dekodiranja, upozorenja i upisane QSO-e, a dvostruki klik na pozivni znak u JTAlertu odgovara mu u NBMODES-u.

Nikad ne pokrećite WSJT-X i NBMODES zajedno na istom UDP priključku ili istom uređaju. Priključak mora biti isti u oba programa, a JTAlert ga čita samo pri pokretanju: ako ga promijenite, zatvorite sve i pokrenite iznova. Ako ponovno pokrenete JTAlert, ponovite korake 3-5. «Predstavi se kao WSJT-X preko UDP-a» neka ostane uključeno. S `--rig-name` upotrijebite isto ime u oba programa. JTAlert 2.100 i noviji ne rade na Windowsima 7 i 8.

## Zahvale za ovu inačicu

Hvala autorima ideja za filtre **NB2** (NR0V, LZ2HV, DL2FW) i **ZAP** (K1JT i WSJT Development Group), PA1HD-u za ideje za QO-100 te testerima koji su isprobali ovu inačicu: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY i ostalima. Testeri su navedeni i u poglavlju **Zahvale**.

# Što je novo u 1.5.0

- **MSHV prikaz** (*Pogled › Raspored glavnog prozora › MSHV prikaz*): jedan prozor kao u MSHV-u, s MS prikazom unutra (trenutno i prethodno razdoblje, Tone/Contrast, 2D/1D, D1/D2, Speed, Start i Band, Save 1/Save 2, ZAP, NB2), Aktivnost na opsegu i RX frekvencija jedna uz drugu. Istim se izbornikom vraćate na normalni ili kompaktni prikaz.
- **Icom LAN**: novi uređaj «Icom LAN» u *Postavke › Uređaj*: CAT, PTT i zvuk od 48 kHz preko mrežnog kabela, bez zvučne kartice i USB kabela; korisničko ime i lozinka u spremištu ključeva sustava, model se prepoznaje automatski. *Još nije isprobano sa stvarnim uređajem.*
- **Jedan prozor Filtri**: kartica Filtri iz WSJT-X-a sada je dio prozora Filtri NBMODES-a; ključne riječi i pozivni znakovi za skrivanje su u jednom polju.
- **Meteor scatter**: «Fast Graph» je sada *Pogled › Meteor scatter prikaz*; prikaz više ne povećava odabrani ping, ima klizač «Razina bijele crte» (±20 dB) i nema okno «Dekodiranja pingova». U MSK144/FSK441 gumb TX glasi «TX 1./neparno» / «TX 2./parno». Dekodiranje klika na prikazu radi zasebno i više ne zamrzava prozor.
- **MSK144**: svaki ping ide odmah u oba dekodera, WSJT-X i MSHV, i odmah se pojavljuje u Aktivnosti na opsegu; u meteor scatter vrstama rada nijedan filtar ne uklanja redove; «Automatski» uvijek koristi oba dekodera.
- **Novi KST chat**: padajući popis soba, filtri po udaljenosti, «Za mene», «Samo QRV u vrsti rada», «Sakrij odrađene»; poruke u kompaktnoj tablici i gumbi za DX poziv, Sked?, QRV ovdje, rotator, aircraft scatter.
- **Dekodiranja kao u JTDX-u 2.2.160**: zadane boje preuzete iz JTDX-a; na CQ/73 redovima pozadina staje na točki; na obojenim redovima tekst je crn na svijetlim pozadinama i bijel na tamnim, i nakon promjene teme. Kad razdoblje ne prikaže nijedan red, njegova siva crta ne ostaje: zamjenjuje je crta sljedećeg razdoblja.
- **Izbornici**: «FT8 Activity» bez dana; «FT8 AGC kompenzacija» odmah ispod «Smanji lažna dekodiranja»; obje usporedbe u *Alati › Testovi i usporedbe*; prevedeni nazivi tema.
- **Detaljni dnevnik**: datoteka čuva samo zadnji dan, ostalo ide u arhivu (*Datoteka › Detaljni dnevnik*).
- **EME i ispitni stol**: Doppler uspoređen s MSHV-IC8TEM i s neovisnim izračunom (NBMODES je točan do 10 GHz); Q65-60D i Echo ispitani simuliranim signalima; usporedba LDPC(128,90) i LDPC(174,91) u `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: ostaje samo paket za x86_64.

# Što je novo u 1.4.1 i 1.4.2

- **Dekodiranja u stilu JTDX-a**: pozitivni i negativni DT su u istom stupcu; znak s točkom LoTW-a dolazi odmah nakon sive crte razdoblja; zatim država i a priori oznaka (a1…a9, (L)). Novost (DXCC, lokator, prefiks, pozivni znak) boji pozadinu cijelog reda, podebljano.
- **Kompaktni prikaz**: frekvencija, sat i «TX 00/30» samo u gornjoj traci; šest velikih gumba u mreži 2×3; uski Tx1–Tx6 s glasnoćom RX, AGC-om, glasnoćom TX i razinom u stupcu desno od njih; gumb **Filtri** pokraj «TX 00/30» (klik = filtri uključeni/isključeni, zeleno = uključeni; desni klik = prozor filtara).
- **Normalni prikaz**: kad nema mjesta pokraj velikih gumba, glasnoće idu u stupac desno od Tx1–Tx6. Manji veliki gumbi (10 pt) i uže bočne margine.
- **Tema «Malva»** (sljez) u *Pogled › Tema*.
- **FT8 kao u JTDX-u 2.2.160**: AGC kompenzacija (*Dekodiranje › FT8 AGC kompenzacija*, zadano isključena: uključite je samo s uključenim AGC-om uređaja) i automatsko centriranje DT-a.
- **Multi Answer**: s više RR73 nego utora, upisuju se samo QSO-ovi čiji RR73 stvarno ide u eter.
- **CALL3.TXT**: jedna datoteka s 1.324.009 pozivnih znakova (preuzeti izvori, fiksni lokatori iz IC8TEM-ovih dnevnika, vhf.csv, JTDX call3) i cluster **DM4X**, koji ispravlja lokatore koje stanice prijavljuju.
- **FT8 Activity**: dan i vrijeme u UTC-u, ADIF izvadak za slanje na kraju večeri ili pri zatvaranju, lokator iz usporedbe više izvora (vidi poglavlje FT8 Activity).
- **Širokopojasno slušanje**: polje Frekvencije prihvaća i «7.074.000», «14074 kHz», «28.074FT4» i javlja što nije razumjelo.
- **EME**: Tx Shift do ±999,999 MHz u koracima od 1 kHz, sa stvarnom frekvencijom odašiljanja.
- **Linux**: paketi za Arch Linux ARM (aarch64) i Arch/Manjaro/EndeavourOS (x86_64), instalacijski paket (`sudo pacman -U …`) ili arhiva za korištenje bez instalacije (`./nbmodes.sh`).

# Instalacija i prvo pokretanje

## Instalacija

1. Pokrenite instalacijski program `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (64-bitni Windows) ili `…-windows-x86-setup.exe` (32-bitni Windows) i slijedite korake. NBMODES se instalira pokraj WSJT-X-a i JTDX-a bez diranja: mape, postavke i dnevnici su odvojeni. Ako imate 1.9.0 ili 1.10.0, pročitajte «Kako prijeći na 1.11.0».
2. Instalacijski program ne sadrži SDRplay API ni Icomov DLL za ExtIO: ako vam trebaju, preuzmite ih s web-stranica proizvođača.
3. Pri prvom pokretanju radi **automatski prijemni test**: provjerava zvuk, CAT, dekoder na testnim WAV datotekama, mape i mrežu te rezultat zapisuje u detaljan dnevnik (redovi `COLLAUDO`). Nikad ne odašilje.

## Početni zaslon i glavni prozor pri prvom pokretanju

Dok se NBMODES pokreće, pojavljuje se **početni zaslon**. Ako označite **Do not show this again** (ne prikazuj ponovno), više ga ne vidite, ali od inačice 1.11.0 ponovno se pojavi **jednom sa svakom novom inačicom**. Pri prvom pokretanju glavni prozor otvara se **uvećan** (maksimiziran); poslije se otvara onako kako je bio kad ste ga zatvorili.

## Vođeno prvo pokretanje

Pri prvom pokretanju prozor korak po korak nudi:

- **uvoz postavki** iz WSJT-X-a, JTDX-a ili MSHV-a (**Datoteka › Uvezi postavke iz WSJT-X / JTDX / MSHV…**). Datoteke drugih programa samo se čitaju: vidite pregled, a postavke stupaju na snagu kad pritisnete OK. Iz JTDX-a preuzima i boje (svijetle i tamne), filtre poruka, popise traženih, upozorenja i lokator do 8 znakova, tražene države (i WAE entitete, kao IT9 Sicilija), JTDX filtre koji skrivaju pozivne znakove ili države (samo ako su bili uključeni u JTDX-u: pozivni znakovi idu u Ignore List, države u DXCC filtre), **Hide partially transmitted messages** (sakrij djelomično poslane poruke) i broj FT8 prolaza; lozinke i tokeni nikad se ne preuzimaju;
- **uvoz dnevnika** iz QLog-a, Log4OM-a, CQRLOG-a ili iz ADIF datoteke (**Datoteka › Dnevnik › Uvezi QSO-ove**). Izvorni dnevnik se nikad ne dira;
- provjeru **pozivnog znaka, lokatora i zvučne kartice**. Ako zvučna kartica nedostaje, upozorenje to odmah kaže.

Da biste sve ponovili od početka, upotrijebite **Datoteka › Vođena ponovna konfiguracija…**, koja prolazi iste korake.

## Profili stanice

Ako koristite više uređaja ili stanica, svaka konfiguracija WSJT-X-a je **profil**. Izbornik **☰ › Profili** ih navodi: aktivni je označen, ostali se aktiviraju jednim klikom (uređaj, zvuk i sve postavke profila mijenjaju se zajedno).

**Podprofili po pozivnom znaku** su nešto drugo: mijenjaju samo pozivni znak i lokator (na primjer IC8TEM kod kuće i IC8TEM/P na terenu), a dekodiranja ostaju. U normalnom i JTDX prikazu birate ih u **biraču profila** u plavoj traci na vrhu, odmah iza naslova: njegov izbornik navodi profile (kvačica je na aktivnom) uz **New profile…** (novi profil), **Edit this profile…** (uredi ovaj profil) i **Delete this profile…** (izbriši ovaj profil), a **«+»** pokraj njega stvara novi. Ako je plava traka preuska (prozor uži od otprilike 900 piksela), birač profila ustupa mjesto gumbu s nazivom profila na dnu; u kompaktnom i MSHV prikazu gumb je u donjoj traci. Promjena se odbija dok odašiljate ili imate QSO na pola.

# Glavni prozor

## Područja prozora

- **Aktivnost na opsegu** (lijevo): sva dekodiranja razdoblja.
- **RX frekvencija**: redovi na vašoj prijamnoj frekvenciji i trenutnog QSO-a.
- **Kartica naredbi**: poruke Tx1–Tx6, frekvencija, sat, veliki gumbi (Omogući TX, Zaustavi TX, Monitor, Ugađanje), glasnoća RX i TX.
- **Desni stupac**: sklopive kartice **Stanje**, **Redovi čekanja i popisi**, **Dekodiranje**, FT8 Activity i Filtri. Povucite traku na rubu da ga proširite ili suzite; dvostruki klik vraća automatsku širinu.
- **Tipke vrsta rada i opsega**: gore ili desno u stupcu (**Pogled › Opsezi i načini desno**). U **Pogled › Tipke vrsta rada i opsega…** birate koje tipke prikazati. Ako redovi tipki ne stanu, ili s isključenim **Pogled › Show the Mode and Band rows** (prikaži redove Vrsta rada i Opseg), **Vrsta rada** i **Opseg** postaju padajući popisi u plavoj traci na vrhu (*Postavke › Razno › Mode and Band rows:*, redovi Vrsta rada i Opseg: Automatski / Always shown, uvijek prikazani / Always hidden, uvijek skriveni; Automatski skriva redove kad je prozor uži od 1100 piksela).
- **Spektar**: zadano prikazuje 0-3000 Hz; dekodiranje i dalje seže najmanje do 4000 Hz (i kasna faza i drugi SDR kanal; donja granica slijedi **Početak**).

## Automatski raspored i mali zasloni

**Pogled › Raspored glavnog prozora** nudi tri izbora:

- **Automatski**: NBMODES bira raspored prema širini i visini prozora;
- **Aktivnost na opsegu u punoj visini**: dekodiranja lijevo u punoj visini, naredbe desno;
- **Klasični**: raspored WSJT-X-a.

U istom izborniku, u dijelu s prikazima, birate prikaz: **Normalni prikaz**, **Kompaktni prikaz**, **MSHV prikaz** ili **JTDX prikaz**. Od inačice 1.11.0 naredbe su iste u svim prikazima; naredba koja je uključena, a prikaz je ne pokazuje, navodi se u «⚠ Active, not shown here: …» (aktivno, ovdje nije prikazano).

**JTDX prikaz** je kao u JTDX-u: Aktivnost na opsegu lijevo po cijeloj visini, naredbe iznad i ispod RX frekvencije, s uskim gumbima. Od 1.12.0 više nema oblika s tri i s dva stupca.

Ako odabrani raspored ne stane u prozor, NBMODES koristi najbliži koji stane i zapisuje to u dnevnik (red «Disposizione finestra»).

### Kompaktni prikaz (dva NBMODES-a jedan uz drugi)

**Pogled › Kompaktni prikaz** (Ctrl+Shift+P) služi za držanje dvaju NBMODES-a jedan uz drugi na zaslonu 1920×1080, na primjer jedan po uređaju. Umjesto trake izbornika i tipki postoji jedan red:

- **☰** otvara izbornik, isti kao u svim prikazima (i s Ctrl+Shift+M), s **Automation** (automatizacija) na vrhu;
- **naziv instance** (zadan s `-r`, na primjer `nbmodes.exe -r "IC-9700"`) u njezinoj boji; boja je i gornji rub reda, a mijenja se u **Pogled › Boja instance…**;
- padajući popisi **Opseg** i **Vrsta rada**, zatim frekvencija, UTC vrijeme, TX razdoblje, razina zvuka i stanje CAT-a.

Aktivnost na opsegu zauzima punu visinu lijevo; desno ostaju RX frekvencija, kartica naredbi i ispod nje **Multi Answer** (isključen: mala kartica s gumbom **Uključi**); s isključenim Multi Answerom postoji okvir **Commands** (naredbe) s naredbama kartice, a ispod gumba uvijek su **Vol RX**, **Vol TX** i **Zadrži Tx frek.** Kartice Stanje, Redovi čekanja i popisi te Dekodiranje, legenda i tipke nestaju. U WSPR-u stupac kartica ostaje. Ponovno pritisnite Ctrl+Shift+P za povratak na puni prozor.

Na zaslonima manjim od 1600×900, u **Postavke › Općenito › Zaslon** postoji stavka **Mali zaslon**: tanji gumbi i polja te font MS Shell Dlg 2 veličine 8 točaka. S **Automatski** program odlučuje pri pokretanju.

## Kartica Stanje

Kartica **Stanje** u mreži prikazuje: uređaj i CAT, TX, snagu i SWR, trenutnu aktivnost, zadnje odašiljanje, Doppler, mrežu, zvuk, potrošnju RAM-a i CPU-a. Ako uređaj ne odgovara, ako zvuka nema dulje od 10 sekundi ili ako CAT gubi odgovore, upozorenje se pojavljuje ovdje, a ne u skočnom prozoru.

## Sat i razdoblje

- Veliki **UTC sat** prikazuje vrijeme računala. Odstupanje od NTP poslužitelja («NTP +0.03 s», zadano `pool.ntp.org`, mijenja se desnim gumbom) nalazi se u traci dolje desno i postaje crveno iznad ±0,5 s.
- **Automatski ispravak sata** (od inačice 1.11.0): NBMODES mjeri sat prema NTP poslužitelju (ili, ako nijedan poslužitelj ne odgovara dulje od 30 minuta, prema prosječnom DT-u FT8/FT4 dekodiranja) i **sam ga ispravlja** do ±3 s, jedan korak po razdoblju, nikad dok odašiljate ili ugađate. Pomiče samo vlastita razdoblja (prijam, odašiljanje, UTC vrijeme dekodiranja); Windowsov sat se ne dira. Ispravak se ne sprema. Mali prozor gore desno u glavnom prozoru upozorava ne blokirajući ništa, na primjer «⚠ Sat žuri 0.72 s (NTP)», s gumbima **Correct … s** (ispravi … s) i **Remove correction** (ukloni ispravak) te okvirom **Ispravi automatski**. Ako sat odstupa više od 3 s, kaže vam da namjestite vrijeme u Windowsu (*Postavke › Datum i vrijeme › Sinkroniziraj sada*).
- **Desni klik na NTP odstupanje** u donjoj traci: **Ispravi automatski** (zadano uključeno; kad je isključeno, NBMODES samo upozorava), **Remove correction (… s)** (ukloni ispravak) i **NTP poslužitelj...** za izbor drugog poslužitelja.
- **Traka razdoblja** je zelena u vašem razdoblju, siva tijekom prijama i crvena tijekom odašiljanja.
- Okvir **TX 15/45** (ili 00/30) govori u kojoj polovini minute odašiljate.

## Frekvencija: klikovi i kotačić

Na frekvenciji (QRG) možete:

- **lijevim klikom na znamenku** smanjiti je, a **desnim klikom** povećati, kao u JTDX-u;
- koristiti **kotačić** miša bez klikanja: iznad znamenke mijenja tu znamenku, drugdje pomiče za ±1 kHz. Frekvencija ide uređaju 150 ms nakon zadnjeg koraka. Tijekom odašiljanja kotačić ne radi ništa.

# Postavke

Otvaraju se s **Datoteka › Postavke...** ili **F2**. Ako ih otvorite tijekom prijama, otvaranje čeka kraj razdoblja: ne gubite dekodiranja. Na malim zaslonima prozor ostaje unutar zaslona i svaka se stranica može pomicati.

> **Kotačić na poljima.** Brojčano polje ili padajući popis mijenja vrijednost kotačićem **tek nakon klika na polje**. Bez klika kotačić pomiče stranicu: ništa se ne mijenja slučajno.

## Uređaj (CAT)

- Odaberite uređaj, priključak i brzinu kao u WSJT-X-u. Za SDR uređaje postoji **TCI** (ExpertSDR, SunSDR i kompatibilni), sa zvukom RX i TX preko TCI-ja bez ponovnog pokretanja.
- **CAT pretraga**: ako ne znate koje postavke koristiti, automatska pretraga isprobava priključak, brzinu, rukovanje i RTS. Nikad ne odašilje. Pokreće se i iz skočnog prozora s greškom uređaja.
- **Split**: «Uređaj» ili «Fake It». Ako ExpertSDR sam ponovno uključi split, NBMODES ga opet isključuje.
- **Radio power** (napajanje uređaja): **☰ › Alati › Radio power** uključuje i isključuje uređaj, kao u JTDX-u (dva okvira u *Postavke › Radio*).
- S **Fake It** splitom VFO B zaostao od neke druge uporabe više se ne uzima kao frekvencija odašiljanja.
- **Pomaci transvertera**: u **Postavke › Frekvencije**, za svaki opseg, s odvojenim RX i TX pomacima (stupac *Offset TX*; prazno = kao RX).
- Ako **uređaj odbije opseg** (na primjer 144 MHz na uređaju samo za HF), odmah se pojavljuje upozorenje, a frekvencija ostaje promjenjiva.
- **Pojedinačne CI-V greške** (IC-7300 i slični): Hamlib pokušava tri puta prije nego zatvori upravljanje. Savjet: *CI-V Transceive* isključen i nijedan drugi program na istom CI-V priključku.
- **Uređaj ne odgovara** (od inačice 1.11.0): crveni okvir «Greška upravljanja uređajem» ima poveznice **Postavke**, **Pronađi CAT postavke…** i **Detalji** (zadnje Hamlibove poruke). Ako uređaj ne odgovara 45 sekundi (veza je zaglavila unutar upravljačkog programa njegova priključka), upozorenje vam kaže da na nekoliko sekundi izvučete USB kabel uređaja (ili da uređaj isključite i ponovno uključite); NBMODES se sam ponovno spaja svakih 5 s, nakon prve minute svakih 30 s, a odašiljanje ostaje isključeno dok ga ponovno ne uključite.
- **TCI** (od inačice 1.11.0): ako SDR program prestane odgovarati dok je veza još otvorena, NBMODES nakon 10 sekundi ponovno traži RX zvuk, a nakon 20 sekundi bez znakova života zatvara vezu i sam se ponovno spaja svakih 5 sekundi, nikad dok odašiljate. Okvir «TCI connection lost» (TCI veza izgubljena) to javlja; ništa se ne odašilje dok se veza ne vrati.
- **Zatvaranje i zaglavljena kopija**: pri zatvaranju NBMODES na uređaj čeka najviše 10 sekundi. Ako je pri sljedećem pokretanju prethodna kopija još zaglavljena, gumb **Close the stuck copy and start normally** (zatvori zaglavljenu kopiju i pokreni normalno) je zatvara.

### Više programa na istom uređaju

NBMODES nudi **rigctld poslužitelj** (127.0.0.1:4532) i **TCI poslužitelj** (ws://127.0.0.1:41001) za druge programe: **Alati › Poslužitelji za druge programe**. To je bolje od razdjelnika priključka: ako NBMODES na svom CAT priključku vidi odgovore namijenjene drugom programu, javlja to u kartici Stanje («CAT: missing replies»).

**Dva NBMODES-a na istom uređaju: samo slušanje** (od inačice 1.11.0). Ako otvorite drugi NBMODES s istim uređajem (isti COM priključak, ili ista TCI adresa, priključak i prijamnik), pojavljuje se okvir «Radio already in use» (uređaj je već u uporabi), a druga kopija pokreće se **bez CAT-a, samo za slušanje**: prima zvuk (sa zvukom preko TCI-ja ni to), ne upravlja uređajem i ne odašilje; Omogući TX, Ugađanje i CQ su sivi. Vaše postavke se ne mijenjaju: da biste odande upravljali uređajem, zatvorite drugi NBMODES i ponovno pokrenite ovaj. Ne vrijedi za rigctld, Omni-Rig, DX Lab, HRD i FLRig, koji već dijele uređaj; RX1 i RX2 istog TCI uređaja ne blokiraju jedan drugoga.

## Zvuk

Kao u WSJT-X-u. Uz to, kartica Stanje ima pokazivač ulazne razine i javlja nedostatak zvuka. Glasnoće **Vol RX** i **Vol TX** su u redu velikih gumba; vrijednost u dB može se upisati ručno. **Vol RX**, **Vol TX**, AGC i snaga mijenjaju se kotačićem miša tek nakon klika na klizač.

## Općenito: automatski slijed

- **TX čuvar**: minute odašiljanja bez intervencije nakon kojih se TX zaustavlja. Ista vrijednost je i u glavnom prozoru.
- **Ponavljanja bez odgovora** i **zatim CQ**: nakon koliko slanja iste poruke bez odgovora automatski slijed odustaje (zadano 4, 0 = nikad). S isključenim *zatim CQ* (zadano) odašiljanje se zaustavlja (Omogući TX isključen, DX poziv ostaje); s uključenim *zatim CQ* DX se briše i program se vraća na CQ. Vrijedi s uključenim *Auto Seq*, ne s Multi Answerom, Fox/Houndom i u natjecanjima.
- **MS: odustani nakon**: u nasumičnim meteor scatter QSO-ovima (MSK144, FSK441, JTMS, ISCAT, JT6M), s uključenim Auto, nakon koliko minuta bez pinga stanice koju zovete se program vraća na CQ (zadano 10, 0 = nikad).
- **Allow TX on the same frequency as the DX** (dopusti TX na istoj frekvenciji kao DX; skupina **Ponašanje**, zadano uključeno): u FT8/FT4, ako zovete DX na njegovoj frekvenciji, a on odgovori nekom drugom, TX se nastavlja. Isključeno: TX se zaustavlja, kao u WSJT-X-u i JTDX-u. Fox/Hound, natjecanja, Lov W&P+ i Multi Answer zadržavaju zaustavljanje.
- **Filtriranje dnevnika** (ispod podataka stanice): «Koristi trenutni pozivni znak» i «Filtriraj dnevnik od datuma/vremena». Osiguravaju da se kao «već odrađeno» računaju samo pravi QSO-ovi.

## Dnevnik i LoTW

Korisnici LoTW-a: pozivni znak se smatra korisnikom LoTW-a ako je slao prije manje od N dana **ili** nakon odabranog datuma. Oznaka LoTW na kraju reda uključuje se u **Pogled › Izgled**.

# Dekodiranje

## FT8 i FT4 u tri koraka

NBMODES dekodira svako FT8 razdoblje u tri trenutka:

1. **rana dekodiranja** oko 11,8 i 13,5 s, da se jaki signali vide odmah;
2. **završno dekodiranje** oko 14,7 s, koje upravlja automatskim slijedom;
3. **kasna faza** (*Dekodiranje › Kasna faza FT8/FT4*): tijekom sljedećeg razdoblja, u zasebnom procesu, isti zvuk ponovno čitaju dekoder beta8 i MSHV. Tako pronađeni redovi imaju **(L)** u stupcu napomena i prolaze kroz filtar protiv lažnih dekodiranja (format, ALLCALL7/CALL3, pozivni znakovi čuti u zadnjem satu).

Kasna faza je **automatska**: sama se isključuje kad završno dekodiranje kasni ili je računalo na granici, a ponovno se uključuje kad je sve opet na vrijeme. Redovi `FASE TARDIVA` u dnevniku govore što je napravila. U testovima je dala oko 4% više redova u FT8.

Na kasne redove može se kliknuti kao na ostale. Ako je kasni red odgovor vama i stigne **unutar 3 sekunde** od početka razdoblja (1,8 s u FT4), Multi Answer odmah odgovara u tom razdoblju.

## Spora računala: prorjeđivanje popisa kandidata

Ako dekodiranje ne stiže, NBMODES ga rasterećuje u koracima (**Dekodiranje › Snaga računala**):

1. najprije smanjuje FT8 kandidate na 60%, 40% i 25%, bez gubitka redova;
2. zatim snižava osjetljivost i cikluse, samo ako je još potrebno.

S **Prorjeđivanje popisa kandidata (FT8): Automatski** sve radi sam; možete ga i fiksirati ili isključiti. Redovi `NBM decode load level` u dnevniku govore na kojem ste koraku.

## Drift (od 144 MHz)

Na VHF-u i višim opsezima, kad DX (ili signal blizu vaše RX frekvencije) nije dekodiran, NBMODES traži **linearni drift** do ±5 Hz/s (podesivo od ±2 do ±6 na kartici Dekodiranje), ispravlja ga i pokušava ponovno. Tako vraćeni redovi završavaju s **d**. Metoda MadModem autora IZ6NNH.

## A priori (AP) dekodiranja i a priori filtar

A priori dekodiranja (označena a1…a9, q1…q3) su najslabija, ali i najizloženija pogreškama. **A priori filtar** (**Pogled › A priori test**):

- zadržava AP dekodiranja slabija od praga (zadano −22 dB) i zapisuje ih samo u ALL.TXT;
- prikazuje ih s oznakom **[PSK]** kad je pošiljatelj aktivan na PSK Reporteru u zadnjih 5 minuta, ili **[BIS]** kad se ista poruka vrati u kasnijem razdoblju;
- **uvijek odmah prikazuje** poruke vama od stanice s kojom ste u QSO-u.

Od 50 MHz naviše filtar je zadano isključen (okvir «I od 50 MHz naviše»). Prozor testa prikazuje statistiku i omogućuje ručni prikaz zadržanih redova (oznaka **[MAN]**, nikad se ne prosljeđuju automatskom slijedu) ili povjerenje pošiljatelju za sesiju.

### Kako radi, korak po korak

Poruka FT8 ili FT4 ima 77 bitova: 29 za prvu pozivnu oznaku, 29 za drugu i 19 za ostalo (raport, lokator, RR73 i vrsta poruke). Odašiljač dodaje 14 kontrolnih bitova i 83 za ispravljanje: ukupno 174. Dekoder radi ovako:

1. Prvo pokušava bez pomoći. Ako uspije, red izlazi bez oznake.
2. Ako ne uspije, pretpostavlja dio poruke, na primjer dvije pozivne oznake, kao da ga je savršeno primio, i traži samo ostatak.
3. Provjerava rezultat: mora se slagati sa signalom i s 14 kontrolnih bitova. Ako se ne slaže, ništa ne izlazi. Provjera ipak može pogriješiti: slučajno prolazi jedan pokušaj od 16.384, a pokušaja je mnogo. Odatle dolaze lažni redovi.
4. Ako provjera prođe, red izlazi s oznakom korištene pomoći.

| AP | Pretpostavljeni bitovi | Bitovi za čitanje |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | nijedan: samo provjerava je li ta poruka prisutna |

Prema autorima WSJT-X-a AP donosi do 4 dB, uz nešto više lažnih dekodiranja. **a7** i **a8** rade drukčije: uspoređuju signal s popisom cijelih poruka i zadržavaju najsličniju.

### Koje pomoći pokušava u svakom trenutku QSO-a

Ovisi o odabranoj poruci (Tx1…Tx6), jer po njoj dekoder zna kakav odgovor očekivati:

| Odabrana poruka | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 i a6 trebaju pozivnu oznaku DX-a u njezinu polju. a7, a8 i a9 imaju svoja pravila, u tablici oznaka.

### Kada AP ne može pomoći

- **Polje DX-a prazno ili pogrešno.** Prazno: a3…a6 se ne pokušavaju. Pogrešno: dekoder traži krivu postaju, a lažni red nosio bi upravo tu oznaku. Očisti polje kad QSO završi.
- **Daleko od tvoje frekvencije.** a3…a6 traže se samo blizu tvoje RX frekvencije (u FT8 i TX): ako se DX pomaknuo, pomakni se i ti.
- **Omogući AP isključeno** ili složene pozivne oznake: s dekoderom WSJT-X neke se pomoći ne pokušavaju.

### Kako procijeniti AP red

Gledaj **pročitani** dio, ne pretpostavljeni: u «IC8TEM K1ABC R-15 a3» dekoder je pročitao samo «R-15». Vjeruj mu ako je postaja već bila tamo, sa sličnom frekvencijom i DT-om, i ako je to poruka koju očekuješ u tom trenutku QSO-a. Sumnjaj u oznaku koju nikad nisi čuo, u lokator koji ne odgovara zemlji ili u čudan DT. Ako sumnjaš, pričekaj još jedan period: prava se poruka obično ponavlja, lažna gotovo nikad.

### Što znači svaka oznaka

Oznaka govori **što je dekoder uzeo kao poznato**: taj dio poruke nije pročitao iz signala, nego ga je pretpostavio. Ostatak («???») zaista je pročitao. Što je više dijelova uzeto kao poznato, to izlazi više slabih signala, ali je i lakše da red bude pogrešan.

U FT8 rade dva dekodera: **višedretveni** (zadani, dolazi iz JTDX-a) i dekoder **WSJT-X** (s isključenim višedretvenim). Traže iste stvari, s nekoliko razlika navedenih u tablici. U primjerima ste vi IC8TEM, a u polju DX poziva je K1ABC (lokator FN42).

| Oznaka | Što uzima kao poznato | Kada se pojavljuje | Koliko joj vjerovati, primjer |
|---|---|---|---|
| **a1** | «CQ ??? ???»: samo da je to CQ (u natjecanjima «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | kad zovete CQ ili niste u QSO-u, i nakon vašeg 73; s višedretvenim i kad zovete DX ili šaljete raport DX-u | prilično: pozivni znak i lokator pročitani su iz signala; pozivni znak koji nikad niste čuli provjerite. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: vaš pozivni znak na početku | s višedretvenim samo u 2 minute nakon vašeg odašiljanja; s WSJT-X-om kad zovete CQ, zovete DX, šaljete raport ili 73 | prilično: netko zove vas, ali pozivni znak te stanice pročitan je iz slabog signala: provjerite ga. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: vaš pozivni znak i pozivni znak DX-a | tijekom QSO-a, s običnim pozivnim znakom (bez neobičnih `/`) u polju DX poziva, samo blizu vaše RX ili TX frekvencije: do 5 Hz na HF-u, 15 Hz na 6 i 4 m, 50 Hz od 144 MHz naviše (s WSJT-X-om uvijek 50 Hz) | dobro: ostaje pročitati samo raport, R ili lokator. `IC8TEM K1ABC R-15 a3` |
| **a4** | cijela poruka «IC8TEM K1ABC RRR» | nakon što ste poslali R i raport (Tx3) ili RRR/RR73 (Tx4), na istoj udaljenosti od RX ili TX kao a3 | dekoder samo provjerava je li ta poruka tu: obično je točno, ali na vrlo slabom signalu može biti lažno. `IC8TEM K1ABC RRR a4` |
| **a5** | cijela poruka «IC8TEM K1ABC 73» | kao a4 | kao a4. `IC8TEM K1ABC 73 a5` |
| **a6** | cijela poruka «IC8TEM K1ABC RR73» | kao a4 | kao a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | dva pozivna znaka iz reda dekodiranog 30 s ranije (isto razdoblje, parno ili neparno), na istoj frekvenciji i s istim DT-om. Dekoder isprobava sve moguće nastavke (raport, R i raport, RRR, RR73, 73, lokator) i zadržava najjasniji; ako je prethodni red bio CQ, isprobava samo isti CQ. Vrijedi za sve stanice, ne samo za vaš QSO | samo FT8. Obično iz kasne faze (dekoder MSHV), kao «a7 (L)», i s isključenim AP-om; u glavnom dekoderu samo s isključenim višedretvenim, s uključenim AP-om i ne u Fox/Houndu | srednje: ako je stanica prestala ili promijenila frekvenciju, može biti «duh» prethodnog reda. Za a priori filtar jedna a7 ne potvrđuje drugu a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | popis cijelih poruka između vas i DX-a: «IC8TEM K1ABC» samo ili s raportom (od −30 do +30), R i raport, RRR, RR73, 73 ili lokator, te «CQ K1ABC FN42» | samo FT8, samo na vašoj RX frekvenciji (±5 Hz), s pozivnim znakom **i** lokatorom DX-a u poljima, s uključenim AP-om, ne u Fox/Houndu, i samo ako u tom razdoblju nije izašao nijedan red unutar 3 Hz od vaše RX frekvencije | dekoder s popisa bira poruku najsličniju signalu. Služi za završetak teškog QSO-a; s «?» nije baš sigurna. `IC8TEM K1ABC R-18 a8` |
| **a9** | ostale pomoći višedretvenog dekodera: CQ DX stanice koju pratite, s njezinim lokatorom («CQ K1ABC FN42»), njezini RR73 i 73 bilo kome («??? K1ABC RR73»), i sa složenim pozivnim znakom; poruke vašeg QSO-a očekivane blizu vaše RX frekvencije; pomoći u Houndu. Također redovi širokopojasnog slušanja (MSHV) s AP tipom 9 ili većim | FT8, višedretveni dekoder | najmanje sigurna: uvijek je provjerite prije odgovora. `W1XYZ K1ABC RR73 a9` |
| **aN d** | kao aN (na primjer «a3 d»): red vraćen ispravljanjem drifta i pronađen uz tu a priori pomoć | FT8, vraćanje drifta (od 144 MHz), s uključenim AP | kao oznaka aN; a priori filtar ga zadržava kao i ostale AP retke. `IC8TEM K1ABC -15 a3 d` |

U Q65 oznaka počinje s **q**:

| Oznaka | Što uzima kao poznato | Koliko joj vjerovati, primjer |
|---|---|---|
| **q0** | ništa: obično dekodiranje, nije a priori | kao red bez oznake. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | kao a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | kao a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», ili popis cijelih poruka između vas i DX-a, kao a8 | kao a3 ili a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», nakon što ste poslali R i raport | kao a4 (rijetka) |
| **q5** | popis iz q3, uz traženje i drifta signala | kao a8 (rijetka) |

Znamenka nakon Q65 oznake broji razdoblja zbrojena usrednjavanjem («q32» = q3 iz 2 razdoblja). «#» na kraju znači da stanica (u Q65 pile-up načinu) javlja da je primila zadnje odašiljanje svog korespondenta. A priori filtar tretira q1…q5 kao a1…a9; q0 ne.

Ostali znakovi u istom stupcu:

- **?** nakon poruke, sivi tekst: AP dekodiranje niske kvalitete (ili pronađeno osjetljivim motorom). a8 ga dobiva kad je sličnost s odabranom porukom slaba. a7 ga nikad nema.
- **(L)**: red dolazi iz kasne faze; može stajati iza oznake («a7 (L)»). Sama nije a priori pomoć.
- **d**: red vraćen ispravljanjem drifta (vidite «Drift (od 144 MHz)»). Ako je pronađen uz a priori pomoć, oznaka stoji prije «d» («a3 d», vidite tablicu) i a priori filtar ga zadržava kao i ostale AP retke.

U ostalim vrstama rada: **FT4** ima samo a1, a2, a3 i a6 (a3 i a6 samo unutar 50 Hz od vaše RX frekvencije, bez AP-a u Fox/Houndu); **FST4** ima a1, a2, a3 i a6; **JT65** s AP-om ima «aN», s jednom znamenkom više kad koristi usrednjavanje. U Houndu i u natjecanjima sadržaj a1…a6 malo se mijenja (na primjer a1 = «CQ TEST ???»), a višedretveni dekoder u Houndu većinu svojih AP dekodiranja označava s a9.

## Šum i smetnje

- **NB2** (FT8, «s i bez»): jedan prolaz s noise blankerom i jedan bez.
- **AGC −60 dB**: ako uređaj ne dopušta mijenjanje AGC-a preko CAT-a, postoji programsko RX prigušenje podesivo po opsegu.

# Boje, obavijesti i filtri

## Boje redova

Boje su kao u JTDX-u: **boja se uvijek odnosi na cijeli red**.

- **Tekst** govori vrstu poruke: CQ crno, poruke vama crveno i podebljano, redovi vašeg DX-a s drugima sivo.
- **Pozadina** govori što je novo: DXCC, lokator, prefiks, pozivni znak, također «na opsegu» ili «u skupini opsega».
- **Već odrađeno**: precrtano.
- Boje se koriste za sve redove, i za raporte, RRR i RR73.

Redoslijed prioriteta i boje mijenjaju se u **Postavke › Boje**, za sve opsege ili po skupinama (HF, VHF, UHF, Up).

### Tamna tema: sivi redovi i podebljani redovi

U tamnim temama običan tekst je gotovo bijel, pa se sivo i podebljano više primjećuju nego u svijetloj temi. To nisu greške: govore što je red.

- **Sivo** (boja «ostale standardne poruke», zadano #9eb3a9 u tamnoj temi, mijenja se u Postavke › Obavijesti):
  - **tvoj DX** (pozivni znak u polju DX) radi QSO s drugom stanicom: njegovi redovi postaju sivi, vidiš da je zauzet i da ih ne treba kliknuti;
  - s uključenim **«oboji svaki red»**, svi redovi QSO-a između drugih (raporti, R-xx, RR73) koji nisu CQ ili 73;
  - **nesigurna dekodiranja** (a priori s «?»), u boji «nesigurno».
- **Podebljano**:
  - poruke **za tebe** (tvoj pozivni znak prvi), u boji «moj pozivni znak» (svijetlozelena u tamnoj temi, tamnocrvena u svijetloj), kao u JTDX-u;
  - redovi koji donose **novost** (novi DXCC, lokator, prefiks ili pozivni znak): cijeli red dobiva pozadinu u boji novosti.

CQ i 73 redovi imaju boju teksta «CQ» (gotovo bijela u tamnoj temi, crna u svijetloj) i pozadinu novosti, ako je ima.


## Odrađeno po skupini opsega

U kartici Filtri, **«Odrađeno = cijela skupina opsega»**: pozivni znak odrađen na jednom opsegu skupine (HF 1,8–28 MHz ili od 50 MHz naviše) računa se kao odrađen na svima. Od 50 MHz naviše novi DXCC ili lokator na opsegu i dalje ostaje za odraditi.

## Obavijesti

**Postavke › Obavijesti** ima četiri stavke iz JTDX-a: ostale standardne poruke, RR73/73, obrnuti tekst i pozadina te **oznake** (crvena/plava, sakrij AP znak). **Zvučna upozorenja** su namjerno isključena.

## Filtri

- **Alati › Filtri: DXCC, lokatori, kontinenti…**: kontinenti kao tipke, DXCC-ovi i lokatori za prikaz ili skrivanje, «samo novi» i tipka **sakrij moj kontinent** (uzeta iz vašeg pozivnog znaka, kao u JTDX-u). Filtrirani redovi ostaju u ALL.TXT; **redovi za vas uvijek prolaze**.
- **Filtri poruka** (kao u JTDX-u): skrivaju slobodan tekst, natjecateljske i telemetrijske poruke.
- **Samo LoTW stanice** i **Sakrij stanice koje ne koriste LoTW**.
- **UDP filtri** (zadano isključeni): JTAlertu, GridTrackeru i sličnima idu samo CQ-ovi i poruke vama, nikad nesigurna dekodiranja. Od inačice 1.19.0 šalju se i retci koje skrivaju ostali filtri.
- **Bypass** (zaglavlje Aktivnosti na opsegu): na trenutak prikazuje sve; nikad nije uključen zajedno s **Filteri** i CQ/73.
- **Highlight callsigns, grids and countries** (istakni pozivne znakove, lokatore i države), kao u JTDX-u: redovi koje tražite ispisuju se velikim kosim slovima u vašoj boji, a ništa se ne skriva.
- Tko vas zove, uvijek je **crven** (crvena pozadina, crni tekst) u svim prikazima.
- **☰ › Dekodiranje › Lines to show › Hide partially transmitted messages** (redovi za prikaz › sakrij djelomično poslane poruke; od inačice 1.11.0, kao u JTDX-u): ako promijenite poruku unutar 2 sekunde od početka odašiljanja, red napola poslane poruke zamjenjuje se novim.

# Održavanje QSO-a

## Dvostruki klik i prva poruka

**Dvostruki klik** na dekodiranje priprema QSO. Možete odabrati početak s **Tx1** (pozivni znakovi i lokator) ili odmah s **raportom** (Tx2). **Desnim klikom** na red birate «Pozovi s lokatorom (Tx1)» ili «Pozovi s raportom (Tx2)» samo za taj QSO.

Sa složenim ili nestandardnim pozivnim znakovima Tx1 je obavezan. U Fox/Houndu odlučuje dvostruki klik; s uključenim Multi Answerom dvostruki klik stavlja stanicu u red.

## Automatski slijed

- Radi kao u WSJT-X-u, uz pravilo JTDX-a: ako stanica koju zovete ne odgovara, a odgovara stanica koju ste zvali u zadnje 2 minute, automatski slijed **prelazi na nju** (redovi `W2` u dnevniku). Ne vrijedi za Multi Answer s utorima.
- TX ne kreće ako je prekasno: u FT8 unutar 4,5 s od početka razdoblja, u FT4 unutar 1,8 s. Nakon toga skraćena poruka se više ne bi mogla dekodirati.
- QSO se upisuje kao u WSJT-X-u. S Multi Answerom isti pozivni znak se ne upisuje dvaput unutar 10 minuta.
- **Tx CQ**: CQ frekvencija pokraj njega može se upisati samo s uključenim **Tx CQ**. Sa složenim pozivnim znakom izvan kratkog popisa **Tx CQ** je siv; od inačice 1.11.0 odmah postaje siv, i kad zatvorite Postavke ili promijenite podprofil.

## Traženi i DXpedicije

**Dodaci › FT8/FT4 › Popisi traženih (W&P) i DXpedicija…**: pozivni znakovi, prefiksi (s `*`), DXCC entiteti i lokatori. Odgovarajući redovi dobivaju svoju boju. Kad upišete QSO s traženom stanicom, ona sama nestaje s popisa.

Fox, Hound, SuperFox i SuperHound biraju se u **☰ › Automation › DXpedition (Fox/Hound)** (i u *Dekodiranje › Vrsta rada*); crveni gumb pokazuje stanje. Pri izlasku iz FT8 Fox i Hound isključuju se zajedno s Omogući TX.

# Multi Answer

**Multi Answer** (iz MSHV-a autora LZ2HV) odgovara više stanica: jednoj za drugom ili zajedno u **istodobnim utorima**, kao Fox u WSJT-X-u. Uključuje se s **Dodaci › FT8/FT4 › Multi Answer** ili **☰ › Automation › Multi Answer**; opcije su u **Opcije za Multi Answer…**. Od inačice 1.19.0 pri pokretanju NBMODES-a uvijek je isključen.

## Red čekanja

Stanice koje vas zovu ulaze u red, poredan ovako:

1. stanice s **«Odgovori odmah»** (desni klik na red);
2. stanice **na pola QSO-a** (već su vam poslale R+raport ili RRR);
3. zatim prema vašem izboru: novosti (DXCC, lokator), najudaljenije, najjače ili redoslijed dolaska.

Već odrađene stanice se preskaču. Dvostruki klik na red = u red; Ctrl+klik = ukloni. Ako kliknete stanicu koja vas nije zvala, QSO počinje od Tx1.

## Istodobni utori i složene poruke

- S više utora signali se zbrajaju na razmaku od 60 Hz, kao kod Foxa. Dvjema stanicama odgovara se zajedno složenom porukom **SMSG** («C1 RR73; C2 <MOJ> raport»), samo sa standardnim pozivnim znakovima.
- Složeni ili nestandardni pozivni znakovi šalju se između **< >** kao u WSJT-X-u.
- S manje QSO-ova nego utora, **slobodni utor zove CQ** (kao u MSHV-u).
- Oznake utora i reda vidljive su na spektru.

## Ograničenja i otključavanje

Bez otključavanja više utora dopušteno je samo na HF-u, dalje od 4 kHz od standardnih frekvencija. Na VHF-u (≥ 50 MHz), blizu standardnih frekvencija i s FT8 Activity postoji **1 utor**. Okvir **Otključaj** (kao u MSHV-IC8TEM) uklanja ta ograničenja: koristite ga razborito.

## Kasna faza i Multi Answer

- Na poziv koji kasna faza pronađe unutar 3 s, uz prazan red, odgovara se odmah u istom razdoblju.
- Spora dekodiranja prošlih razdoblja **uvijek idu u red** za sljedeće razdoblje.
- Multi Answer se zaustavlja samo sa Zaustavi TX, čuvarom ili greškom. Svaki izbor je u dnevniku (redovi `MULTI ANSWER`).

# Lov W&P+

**Lov W&P+** (iz grana WSJT-Z-a) traži zanimljive stanice i sam ih zove. Uključuje se gumbom **Lov W&P+** na kartici QSO (i u **☰ › Automation**); gumb ⚙ otvara opcije.

- **Prioritetni red**: Ctrl+dvostruki klik na red (▶ n na kraju reda).
- **Izbor sljedeće**: novi DXCC, lokator ili opseg, sa SNR-om, LoTW-om, kontinentom («izvan mog kontinenta») ili «najudaljenija»; najprije oni koji vas čuju na PSK Reporteru (📶).
- **Pounce**: do 8 poziva stanici, zatim ide dalje; nikad dvaput ista stanica na opsegu.
- **Auto CQ**, **Auto Answer** (tko odgovori na vaš CQ dolazi odmah nakon reda), izmjenjivanje, ograničenje QSO-ova, slušanje bez TX-a, brzi RR73, zaustavljanje pri neaktivnosti.

Lov i Multi Answer **ne rade zajedno**: uključivanje jednog isključuje drugi. I FT8 Activity isključuje Lov. Svaki izbor je u dnevniku (redovi `CACCIA`).

# FT8 Activity srijedom

Za večer **ft8activity.it**: **Dodaci › FT8/FT4 › FT8 Activity srijedom**.

- Pri uključivanju odaberite **vrijeme početka večeri**: raniji QSO-ovi se ne računaju kao već odrađeni. Dnevnik se ne mijenja.
- Samo jedan utor, bez SMSG. Tablica rezultata broji QSO-ove, množitelje (lokatori od 4 znaka) i bodove.
- Pri uključivanju NBMODES provjerava **CALL3.TXT** i pokreće sva ažuriranja (LoTW, CALL3, lokatori koji nedostaju iz G7VRD-a) sa sažetkom.
- **Dan i vrijeme** (*Opcije FT8 Activity…*): uvijek se preporučuje **srijeda 17:00–21:00 UTC**, što je i zadano; mogu se odabrati i drugi dani i vremena, uvijek u UTC-u. Ako je uključen pri pokretanju, a danas nije odabrani dan, taj dan ostaje isključen i sam se vraća sljedeći put.
- **ADIF izvadak za slanje**: u vrijeme završetka pojavljuje se sažetak večeri s pitanjem «Želite li ADIF izvadak dnevnika za slanje?»; isto je pitanje okvir za označavanje u skočnom prozoru pri zatvaranju programa. Ako odgovorite da, birate gdje ga spremiti (`FT8Activity_<date>_<call>.adi`) i datoteka se otvara. S «Sam zaustavi FT8 Activity u vrijeme završetka» zaustavlja se i tablica rezultata.
- **Lokator QSO-a**: s uključenom aktivnošću upisani lokator dolazi iz usporedbe izvora, ovim redom: dekodiranja, ON4KST chat (ako ste spojeni), PSK Reporter, DM4X cluster. Niži izvor može samo precizirati lokator od 6 znakova unutar istog kvadrata. Usporedba je u detaljnom dnevniku (redovi «FT8 Activity, locatore»).

# Meteor scatter

## MSK144

- **T/R razdoblje po opsegu**: 30 s na 2 m, 15 s na 6 i 4 m (podesivo). Kratke poruke **Sh** su zadano isključene. **F Tol** je zadano na maksimumu (500 Hz).
- **Svi pingovi**: svaki ping sa svojim SNR-om, kao u MSHV-u.
- **MSK144 dekoderi** (*Dekodiranje › MSK144 dekoderi*): **Automatski** (zadano) uvijek koristi i WSJT-X i MSHV, i na sporim računalima; može se odabrati i WSJT-X + MSHV, samo WSJT-X ili samo MSHV. S oba su redovi označeni **(W)**, **(M)** ili **(WM)** ako ih pronađu oba. dB vrijednosti MSHV-a pretvaraju se u ljestvicu WSJT-X-a.
- **WAV datoteke**: sa «Spremi dekodirano» jedna kratka WAV datoteka po dekodiranom pingu (0,5 s prije i 1,5 s poslije), a ne cijelo razdoblje.
- **ZAP i NB2**: uklanjaju stalne nosioce i kratke impulse bez diranja pingova.
- U MS vrstama rada **AGC mora biti isključen**: NBMODES pita skočnim prozorom i isključuje ga preko CAT-a kad može.

## MS prikaz

U meteor scatter vrstama rada otvara se **MS prikaz** (umjesto Fast Grapha iz WSJT-X-a):

- zum na ping i cijelo razdoblje s vodopadom i krivuljom snage;
- crvene crte na dekodiranjima i **popis svih pingova razdoblja**, i onih nedekodiranih (sivi red s «—»): **dvostruki klik** na nedekodirani ping = dekodiraj ga, desni klik = usko ili dvostruko prozorče;
- ispod popisa **statistika sesije**: razdoblja s pingovima, pronađeni i dekodirani pingovi (%), redovi, prosječno i najdulje trajanje, najbolji signal;
- **lijevi klik** na ping = usko dekodiranje, **desni klik** = šire dekodiranje, uvijek s najvećom dubinom;
- okvir **Auto (neuronska mreža)**: mala mreža prepoznaje meteore, zrakoplove, iskre i nosioce i sama bira zone za ponovno dekodiranje, uz djelić CPU-a.

Od inačice 1.11.0 prozor MS prikaza je za trećinu manji, s tekstom iste veličine.

## FSK441, JTMS, ISCAT, JT6M, FSK315 i MSKMS

Ove vrste rada koriste **dekodere i generatore MSHV-a** unutar NBMODES-a, u prijamu i odašiljanju. Vrsta rada se bira u MS prikazu. Redovi idu u Aktivnost na opsegu i ALL.TXT s nazivom vrste rada. Dekoder MSHV-a već prikazuje sve pingove.

## Vruće točke

Na redovima MS vrsta rada pojavljuju se **kutovi vrućih točaka** A i B (izravni azimut ± δ, tablica AMS), kao u MSHV-u.

## Makroi kao u MSHV-u

Makroi Tx1–Tx7 kao u MSHV-u (i za MSK144, FT8, FT4, Q65 i JT65) nalaze se na kartici **Tx makroi** u Postavkama; **☰ › Alati › MS macros (as MSHV)…** (MS makroi kao u MSHV-u) otvara tu karticu. Zadani makroi daju iste poruke kao prije.

# EME

- **Q65 Pile-up** (*Dekodiranje › Q65 Pile-up (EME DXpedicija)*): popis pozivatelja u kartici Q65, klik = pozovi, # = primio vas je, višestruki FTOL.
- **EME prozor…** (*Dodaci › EME*): tablica VHF+ spotova s azimutom i elevacijom Mjeseca za vas i DX, Dgrd i oznakom ✓ kad je Mjesec vidljiv obojici. Dvostruki klik = DX poziv.
- **Otvori EME chat (emechat.com)**: otvara se u vanjskom pregledniku (Edge). Ako Edge ili WebView2 imaju problema, upotrijebite **Popravi Edge / WebView2…**.
- **EME temperature šuma…**: temperatura šuma prijamnika po opsegu, koristi se u izračunu Dgrd.

# VHF: tropo, zrakoplovi, chat i rotator

## Aircraft scatter

**Dodaci › Aircraft scatter**: od 144 MHz naviše, s lokatorom DX-a, NBMODES čita položaje zrakoplova (adsb.fi, rezervno OpenSky) i upozorava vas kad zrakoplov prijeđe zajednički volumen. Skočni prozor prikazuje zrakoplov, visinu (FL i metri), početak i trajanje prozora te Doppler. Opcije isključuju zrakoplove ispod vašeg horizonta i one s prevelikim kutom dolaska; prozore možete poslati DX-u preko KST-a. Prozor **☰ › Alati › Aircraft data (exchange with the services)…** (podaci o zrakoplovima, razmjena sa servisima) prikazuje svaku razmjenu s adsb.fi, VHF e Superiori i OpenSky.

## KST chat

**Dodaci › Chat & Cluster › KST chat…**: ON4KST klijent u tri okna (poruke, stanice, pisanje), s udaljenošću i azimutom svake stanice, točkom zrakoplova (ljubičasta = sada, crvena = unutar 3 minute) i zelenim kvadratom ako je stanica potvrđena na PSK Reporteru. Lozinka ostaje samo u Windowsovom spremištu ključeva. Na 160/80 m koristi sobu Low Band.

## DX cluster

**Dodaci › Chat & Cluster › DX cluster…**: prozor s filtrima opsega i vrsta rada; klik = QSY i DX poziv, dvostruki klik = pozovi. Desnim klikom na dekodiranje možete poslati spot u cluster ili na DXSummit (uvijek s potvrdom). Prozor **Telnet cluster** prikazuje tekst poslužitelja.

**DM4X cluster** (dm4x.ddns.net:8500, spotovi PSK Reportera): spaja se sam kad je uključeno podcrtavanje PSK Reportera, s vašim pozivnim znakom i «-7». Tko vas spotira odmah se podcrtava žuto, na 30 minuta; lokator od 6 znakova koji prijavi spoter ispravlja CALL3.TXT. Spajanje se čeka do 60 s, novi pokušaji od 60 s naviše.

## Tko me čuje i tropo/Es upozorenje

- **Dodaci › Prozori › Tko me čuje (PSK Reporter)…**: država, stanice, udaljenost, SNR i azimut u zadnjih pola sata.
- **Tropo/Es upozorenje**: ako vaša dekodiranja pokazuju udaljenosti veće od 800 km na 2 m ili veće od 1500 km na 6 m, NBMODES vas upozorava sa smjerom i stanicama. Koristi samo vaša dekodiranja, bez mreže.

## Rotator

**Alati › Rotator (rotctld)…**: s Hamlibovim rotctld poslužiteljem dvostruki klik na dekodiranje okreće antenu prema DX-u; upozorenje javlja kad je DX izvan snopa. Za aircraft scatter postoji i PstRotator preko UDP-a (priključak 12040).

**☰ › Alati › Station (rotator, power, SWR)…** (stanica: rotator, snaga, SWR) okuplja u jednom prozoru rotator (okreni, zaustavi, prema DX-u, dugi put) i mjerač snage uređaja. U meteor scatter vrstama rada rotator može usmjeriti antenu na vruće točke A/B.

# Sateliti i crossband

**Alati › Crossband RX/TX (sateliti, split)...** služi za prijam i odašiljanje na različitim opsezima:

- **QO-100** (FT8/FT4, neinvertirajući);
- **RS-44** (invertirajući: uplink ide u LSB-u);
- **160 m Azija** (split 1840/1908 kHz);
- **prilagođeni par**.

Kako radi:

1. Potrebna je **Split operacija «Uređaj» ili «Fake It»**: RX i TX idu uređaju odvojeno.
2. Oscilatori transvertera, upkonvertera ili LNB-ova idu u **Postavke › Frekvencije**: RX pomak na opsegu downlinka, TX pomak na opsegu uplinka.
3. Par je aktivan samo kad je RX frekvencija blizu njegove frekvencije. Ispod frekvencije pojavljuje se «⇄ TX … MHz» (narančasto ako bi TX bio odbijen).
4. **Odašiljanje nikad nije automatsko** i odbija se ako uređaj nije na izračunatoj TX frekvenciji ili je uplink izvan transpondera.
5. QSO se upisuje kako to traži LoTW: uplink u FREQ/BAND, downlink u FREQ_RX/BAND_RX, PROP_MODE SAT i SAT_NAME.

**RX korekcija** kompenzira drift LNB-a za QO-100: podesite je dok beacon ne padne tamo gdje treba.

# SDR i širokopojasno slušanje

## SDR izvori

**Datoteka › SDR izvor za prijam…** spaja SDR umjesto zvuka uređaja (ili uz njega):

- **SDRplay** (RSP1 i obitelj) sa zasebno instaliranim SDRplay API-jem;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** za HDSDR, uključujući I/Q izlaz IC-7610 s Icomovim DLL-om; DLL mora imati istu arhitekturu kao NBMODES (64-bitni DLL s inačicom x64, 32-bitni s inačicom x86);
- **RTL-SDR preko mreže (rtl_tcp)**: adresa i opcije u polju «Datoteka ili DLL», na primjer `192.168.1.20:1234 gain=30 ppm=-2`; prazno = 127.0.0.1:1234;
- **KiwiSDR** (I/Q ili zvuk) preko mreže, samo prijam;
- **SpyServer** (Airspy, HF+, RTL-SDR) preko mreže, samo prijam;
- **SDRangel** preko REST API-ja.

SDR-ovima kojima NBMODES ne upravlja izravno upravlja se preko SDRangela.

### Dvostruko slušanje

Iz istog I/Q toka NBMODES može slušati **dvije frekvencije zajedno** (na primjer MSK144 na 144,360 i FSK441 na 144,370), s dva dekodera i dva MS prikaza. Odašiljanje je i dalje jedno, s uređaja.

## Širokopojasno HF slušanje

**Alati › Širokopojasno HF slušanje (SDR)…** dekodira mnogo kanala zajedno da bi pronašao gdje rade DXpedicije:

- upišite frekvencije odvojene zarezima, i s vrstom rada (`14.074, 14.080 FT4, 14.090 FT8+FT4`), ili upotrijebite **Popuni** za kanal svakih 2,8 kHz u cijelom digitalnom segmentu;
- vrste rada mogu biti FT8, FT4, FT2 ili miješane (FT8+FT4, FT8+FT4+FT2);
- kartica **Čuti DX** ističe nove DXCC-ove; spotovi u cluster ili na DXSummit uvijek traže potvrdu; PSK Reporter je neobavezan i isključen;
- kartica **DX alerts** (DX upozorenja) ima jedan red za svaki DX koji treba pozvati, s opsezima i vrstama rada na kojima se čuje;
- mala neuronska mreža gleda spektar svakog kanala i daje prednost onima sa signalom.

**Koliko kanala?** Na starom računalu (2 jezgre, 4 GB): najviše oko **8 FT8 ili FT4 kanala, ili 4 FT2, ili 4 FT8+FT4**. Na novom računalu: do 20 FT8 ili FT4 kanala. Ako računalo ne stiže, redak stanja kaže «N preskočenih razdoblja».

# Dnevnik i mrežne usluge

- **ADIF dnevnik**: kao u WSJT-X-u. «Već odrađeno» se čita izravno iz ADIF dnevnika.
- **QRZ Logbook i Club Log**: *Datoteka › Dnevnik › Slanje loga (QRZ, Club Log)*. Na kraju QSO-a se šalje; vjerodajnice ostaju u spremištu ključeva; ako slanje ne uspije, ostaje u redu.
- **Opcije iz JTDX-a** (zadano isključene): udaljenost u komentaru QSO-a, dvostruki klik koji kopira pozivni znak, prazni DX Call i Grid pri izlasku.
- **Raspored FT8 opsega**: 24-satna UTC tablica s opsegom za svaki sat; promjena se nikad ne događa tijekom TX-a ili QSO-a.
- **CALL3.TXT i LoTW**: *Datoteka › Popisi i baze podataka* ažurira CALL3.TXT i popis LoTW-a, i svaki dan, te popunjava lokatore koji nedostaju iz G7VRD-a. CALL3.TXT instaliran s programom već sadrži fiksne lokatore iz IC8TEM-ovih dnevnika (blok `// [NBMODES-FISSI]`), vhf.csv i JTDX call3; pri prvom pokretanju nove inačice vaš se CALL3.TXT jednom prepisuje (prethodni ostaje u CALL3.bak). Vaši ručni unosi ostaju iznad svega. Od inačice 1.11.0 CALL3.TXT se čita u djeliću sekunde; naučeni lokatori zapisuju se najviše jednom na sat i pri zatvaranju, a dok se popis ponovno čita, traka stanja prikazuje «Preparing the callsign list…» (pripremam popis pozivnih znakova…).
- **Promijenjeni lokatori**: kad stanica šalje lokator različit od CALL3 barem 3 razdoblja u 2 različite minute, NBMODES ga ažurira. Mala mreža uči iz stvarnih ishoda i može postati samo stroža.

# Alati za provjeru

## Detaljan dnevnik

Svaka testna inačica zapisuje detaljan dnevnik `NBMODES-verbose.log` u mapu podataka (`%LOCALAPPDATA%\NBMODES-IC8TEM`), s vremenima u **UTC-u**. Sadrži osobine računala, svako dekodiranje, svaki izbor automatskog slijeda, Multi Answera, Lova i kasne faze, svaku promijenjenu opciju (prije → poslije) i mjerenja resursa. To je prvo što treba poslati kad nešto pođe po zlu.

Stari redovi idu u mapu `verbose-archive`, jedna datoteka po danu; od inačice 1.11.0 datoteke starije od **Zadrži u arhivi** (zadano 30 dana) same se brišu. Trenutna datoteka se nikad ne briše.

## Prijavi problem

**Pomoć › Prijavi problem…** priprema zip s detaljnim dnevnikom, ALL.TXT-om i snimkama zaslona, za slanje IC8TEM-u.

## Kad NBMODES ne odgovara

Od inačice 1.11.0 NBMODES nadzire vlastiti prozor. Ako ostane zamrznut **60 sekundi** (dulje odmah nakon pokretanja, s otvorenim dijaloškim prozorom ili tijekom dugih radnji), sam priprema paket za podršku i sprema ga na **Radnu površinu** (ili u Dokumente), a zatim otvara prozor **«NBMODES is not responding»** (NBMODES ne odgovara) s mjestom gdje je spremio paket, koji šaljete IC8TEM-u uz nekoliko riječi o tome što ste radili. Odaberite **Wait** (čekaj; ako se NBMODES oporavi, prozor sam nestaje) ili **Zatvori** (NBMODES se odmah zatvara). NBMODES se nikad ne zatvara sam.

## Resursi

**Pomoć › Resursi (RAM i CPU)…** prikazuje RAM i CPU svakog procesa kao postotak računala. Iznad 30% (prosjek 60 s) počinje upozorenje. Ista mjerenja su u dnevniku (redovi `RISORSE`) svakih 5 minuta.

## Automatska ažuriranja

**Pomoć › Automatska ažuriranja…** (samo Windows): NBMODES provjerava GitHub oko 90 sekundi nakon **svakog pokretanja**, a zatim, dok je otvoren, **svaka 24 sata**; ako GitHub ne odgovori, ponovno pokušava nakon jednog sata. **Provjeri sada** uvijek radi. Gleda samo službene inačice. Sam preuzima novu inačicu, provjerava je (SHA-256) i pita **«Install now?»** (instalirati sada?). S **Install now** NBMODES se zatvara i **odmah** ponovno pokreće s istim uređajem ako je stanica neaktivna. Ako odašiljate, ako je Omogući TX uključen ili je otvoren drugi prozor, obavijest kaže što učiniti; ako ne učinite ništa, ažuriranje kreće samo od sebe nakon 2 minute mirovanja stanice, miša i tipkovnice. S **Kasnije** ponovno pita pri sljedećem pokretanju. Prije instalacije sprema sigurnosnu kopiju i vraća se na prethodnu inačicu ako nešto pođe po zlu. Sigurnosna kopija (mapa `.nbm-old`) briše se pri prvom uspješnom pokretanju nove inačice; ako se nova inačica ne pokrene, ponovno instalirajte prethodnu sa stranice izdanja (releases). Nikad ne prekida odašiljanje. GitHub token nije potreban. S inačice 1.9.0 ili 1.10.0 jednom ručno instalirajte 1.19.0 (vidi «Kako prijeći na 1.11.0»). Opcija se zove **Check, download and verify by itself, then ask before installing** (sam provjeri, preuzmi i potvrdi, zatim pitaj prije instalacije) i zadano je uključena.

## Spremljene datoteke

«Ukloni spremljene datoteke nakon 30 dana» i «Čuvaj spremljene WAV datoteke» brišu samo datoteke s nazivima koje im daje program, nikad druge datoteke u mapi. Od inačice 1.19.0 spremljene WAV datoteke zauzimaju najviše 5 GB, ili koliko sami odaberete (**Datoteka › Spremanje › Najveći prostor za spremljene WAV datoteke**).

## Usporedni test FT8 dekodera

**Pogled › Usporedni test FT8 dekodera…** prikazuje, za svako FT8 razdoblje, odakle dolazi svako dekodiranje:

| Stupac | Značenje |
|---|---|
| UTC datum i vrijeme, opseg, MHz, vrsta rada | razdoblje |
| Dekoder | *beta8* (jednodretveni dekoder) ili *višedretveni* |
| Ukupno | svi redovi razdoblja |
| b8 prolaz 1, 2, 3 i b8 ukupno | tri prolaza FT8 dekodera WSJT-X 3.3.0-beta8 |
| SD | SD dekoder višedretvenog dekodera |
| BP+OSD | uobičajeni LDPC višedretvenog dekodera |
| FT8S | FT8S dekoder višedretvenog dekodera |
| Ostalo | vraćanje drifta, NB2, a7, a8 |

Prolazi beta8 postoje samo s jednodretvenim dekoderom; SD, BP+OSD i FT8S samo s višedretvenim. Zbrojevi su na dnu prozora. Isti podaci idu u datoteku **NBMODES-decoder-benchmark.csv** (pokraj ALL.TXT, otvara se Excelom ili LibreOfficeom) i u detaljan dnevnik (redovi `BENCHMARK DECODER`). Dekodiranja kasne faze ovdje se ne broje: imaju svoje redove `FASE TARDIVA`.

## JTDX paralelno

**Alati › Testovi i usporedbe › JTDX paralelno (usporedba)**: otvara JTDX bez CAT-a i PTT-a na istom zvuku i uspoređuje dekodiranja razdoblje po razdoblje. Pri zatvaranju sve se vraća kao prije.

# Česti problemi

| Simptom | Što provjeriti |
|---|---|
| Nema dekodiranja | Kartica Stanje: ima li zvuka? Crveni sat? (NTP odstupanje iznad 0,5 s) |
| Zakašnjela dekodiranja, izgubljena razdoblja | *Dekodiranje › Snaga računala*: ostavite prorjeđivanje kandidata na Automatski; zatvorite druge programe; pogledajte redove `NBM decode load level` |
| «CAT: missing replies» | Drugi program koristi isti CAT priključak: spojite ga na rigctld poslužitelj NBMODES-a |
| TX ne kreće | Istekao čuvar? Prekasno u razdoblju (iznad 4,5 s u FT8)? Crossband aktivan bez splita? |
| Uređaj odbio opseg | Uređaj nema taj opseg: odaberite drugu frekvenciju ili transverter |
| AP redovi se pojavljuju kasno | To je a priori filtar: pričekajte potvrdu ili snizite prag u testu |
| Prozor ne stane na zaslon | *Pogled › Raspored glavnog prozora › Automatski* i, ispod 1600×900, *Mali zaslon*; ili kompaktni ili JTDX prikaz |
| Ažuriranja ne stižu (1.9.0 ili 1.10.0) | Jednom ručno instalirajte 1.19.0 instalacijskim programom x64 ili x86 s GitHuba |
| Drugi NBMODES ne može odašiljati («samo slušanje») | Drugi NBMODES upravlja istim uređajem: zatvorite ga i ponovno pokrenite ovaj |
| Uređaj ne odgovara, crveni okvir nakon 45 s | Izvucite USB kabel uređaja na nekoliko sekundi (ili isključite i ponovno uključite uređaj): NBMODES se sam ponovno spaja |
| Program se zatvara ili zamrzava | Ako se zamrzne na 60 s, prozor «NBMODES is not responding» priprema zip na Radnoj površini: pošaljite ga IC8TEM-u. Inače *Pomoć › Prijavi problem…* i pošaljite zip |

# Korisni prečaci

| Tipka | Radnja |
|---|---|
| F1 | WSJT-X korisnički priručnik na mreži |
| F2 | Postavke |
| F3 | Prečaci na tipkovnici |
| Ctrl+Shift+M | Izbornik ☰ (svi prikazi) |
| Esc | Zaustavi TX |
| Alt+F1…F6 | Omogući TX i pošalji Tx1…Tx6 |
| Ctrl+Shift+P | Kompaktni prikaz |

Potpun popis je u **Pomoć › Prečaci na tipkovnici** i **Pomoć › Posebne naredbe miša**.

# Zahvale

NBMODES-IC8TEM je slobodan softver (GPL-3.0) autora **IC8TEM**, zasnovan na:

- **WSJT-X** autora K1JT, K9AN, G4WJS i WSJT tima;
- **JTDX** (boje, filtri, automatski slijed, prijevodi);
- **MSHV** autora LZ2HV (Multi Answer, meteor scatter vrste rada, FT8/FT4 dekoderi);
- **WSJT-Z** i njegovim granama (Lov WP+);
- **VU2CPL** (ideje za zajedničku osnovu);
- **MadModem** autora IZ6NNH (vraćanje drifta).

Posebna zahvala **beta testerima**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

i svim radioamaterima koji isprobavaju testne inačice i šalju svoje dnevnike.
