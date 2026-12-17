---
title: "NBMODES-IC8TEM — Felhasználói kézikönyv"
subtitle: "1.5.0-s verzió · 2026. december"
lang: hu
toc-title: "Tartalom"
---

# Mi az NBMODES

Az NBMODES-IC8TEM rádióamatőr digitális üzemmódokhoz készült program. A **WSJT-X 3.3.0-beta8** (K1JT és a WSJT csapat) alapjain áll, és megtartja annak minden üzemmódját és dekóderét. Hozzáad a **JTDX**-ből és az **MSHV**-ből (LZ2HV) átvett funkciókat, valamint olyanokat, amelyeket kifejezetten VHF-re, meteorszórásra, EME-re és HF DX munkára írtak.

A program **régi PC-kre is** készült: elég a Windows 7, 4 GB RAM és 2 mag. Minden nehéz funkció a PC teljesítményéhez igazodik, a RAM- és CPU-használat pedig a **Súgó › Erőforrások (RAM és CPU)…** menüpontban látható.

Röviden, a WSJT-X-hez képest ezt kapod:

- újratervezett főablak jobb oldali parancsoszloppal és kis képernyőkhöz automatikus elrendezésekkel;
- FT8/FT4 **késői fázis**, amely minden periódust más dekóderekkel újra beolvas, és visszanyeri a leggyengébb jeleket;
- az MSHV **Multi Answer** funkciója (több QSO egyszerre, összetett üzenetek) és a **Vadászat WP+**;
- az MSHV meteorszórásos üzemmódjai (FSK441, JTMS, ISCAT, JT6M) és **MS kijelző** a pingekhez;
- KST chat, DX cluster, aircraft scatter, EME ablak, rotor, tropo/Es nyitás riasztások;
- SDR források (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel) és **szélessávú vétel** HF-en;
- az **a priori szűrő**, amely a kétes AP dekódolásokat visszatartja, amíg meg nem erősítik őket;
- csendes frissítések, részletes napló és gomb a problémák bejelentéséhez.

Ez a kézikönyv a programon belül is megnyílik: a **Súgó › NBMODES kézikönyv…** egy ablakot mutat kattintható tartalomjegyzékkel, kereséssel (Ctrl+F) és a nyomtatáshoz **PDF megnyitása** gombbal.

> **A nevekről.** Ebben a kézikönyvben a parancsok úgy szerepelnek, ahogy magyarul megjelennek: *Menü › Almenü › Menüpont*. Más nyelven a nevek változnak, de a helyük ugyanaz marad.

# Újdonságok az 1.5.0-s verzióban

- **MSHV nézet** (*Nézet › A főablak elrendezése › MSHV nézet*): egyetlen ablak, mint az MSHV-ben, benne az MS kijelzővel (aktuális és előző periódus, Tone/Contrast, 2D/1D, D1/D2, Speed, Start és Band, Save 1/Save 2, ZAP, NB2), a Sávaktivitás és az RX frekvencia egymás mellett. Ugyanebben a menüben térhetsz vissza a normál vagy a kompakt nézethez.
- **Icom LAN**: új «Icom LAN» rádió a *Beállítások › Rádió* alatt: CAT, PTT és 48 kHz-es hang a hálózati kábelen, hangkártya és USB-kábel nélkül; a felhasználónév és a jelszó a rendszer kulcstartójában, a modellt automatikusan felismeri. *Valódi rádióval még nincs kipróbálva.*
- **Egyetlen Szűrők ablak**: a WSJT-X Szűrők lapja most az NBMODES Szűrők ablakának része; az elrejtendő kulcsszavak és hívójelek egyetlen mezőben vannak.
- **Meteorszórás**: a «Fast Graph» most *Nézet › Meteorszórás kijelző*; a kijelző már nem nagyítja ki a kiválasztott pinget, van egy «Fehér vonal szintje» csúszkája (±20 dB), és nincs «Ping dekódolások» panelje. MSK144/FSK441 módban a TX gomb felirata «TX 1./páratlan» / «TX 2./páros». A kijelzőn kattintásra indított dekódolás külön fut, és már nem fagyasztja le az ablakot.
- **MSK144**: minden ping azonnal a WSJT-X és az MSHV dekóderhez is eljut, és azonnal megjelenik a Sávaktivitásban; meteorszórásos üzemmódokban egyetlen szűrő sem távolít el sorokat; az «Automatikus» mindig mindkét dekódert használja.
- **Új KST chat**: legördülő szobaválasztó, távolság szerinti szűrők, «Nekem», «Csak QRV az üzemmódban», «Megdolgozottak elrejtése»; az üzenetek kompakt táblázatban, gombok a DX híváshoz, Sked?, QRV itt, rotor, aircraft scatter.
- **Dekódolások, mint a JTDX 2.2.160-ban**: a JTDX-ből átvett alapértelmezett színek; a CQ/73 sorokon a háttér a pontnál megáll; a színes sorokon a szöveg világos háttéren fekete, sötéten fehér, témaváltás után is. Ha egy periódusban nincs sor, a szürke vonala nem marad meg: a következő periódus vonala váltja fel.
- **Menük**: «FT8 Activity» nap nélkül; az «FT8 AGC-kompenzáció» közvetlenül a «Téves dekódolások csökkentése» alatt; mindkét teljesítményteszt az *Eszközök › Tesztek és összehasonlítások* alatt; lefordított témanevek.
- **Részletes napló**: a fájl csak az utolsó napot tartja meg, a többi az archívumba kerül (*Fájl › Részletes napló*).
- **EME és tesztpad**: a Doppler összevetve az MSHV-IC8TEM-mel és egy független számítással (az NBMODES 10 GHz-ig pontos); a Q65-60D és az Echo szimulált jelekkel tesztelve; az LDPC(128,90) és az LDPC(174,91) összehasonlítása a `docs/LDPC-128-90-vs-174-91.md` fájlban.
- **Linux**: csak az x86_64 csomag maradt.

# Újdonságok az 1.4.1-es és 1.4.2-es verzióban

- **JTDX-stílusú dekódolások**: a pozitív és negatív DT ugyanabban az oszlopban; a LoTW pontos karakter közvetlenül a periódus szürke vonala után jön; utána az ország és az a priori jelölés (a1…a9, (L)). Egy újdonság (DXCC, lokátor, prefixum, hívójel) az egész sor hátterét színezi, félkövéren.
- **Kompakt nézet**: a frekvencia, az óra és a «TX 00/30» csak a felső sávban; a hat nagy gomb 2×3-as rácsban; keskeny Tx1–Tx6, jobbra tőlük oszlopban az RX hangerő, az AGC, a TX hangerő és a szint; **Szűrők** gomb a «TX 00/30» mellett (kattintás = szűrők be/ki, zöld = be; jobb kattintás = szűrők ablak).
- **Normál nézet**: ha nincs hely a nagy gombok mellett, a hangerők a Tx1–Tx6 jobb oldalán egy oszlopba kerülnek. Kisebb nagy gombok (10 pt) és keskenyebb oldalmargók.
- **«Malva» (mályva) téma** a *Nézet › Téma* alatt.
- **FT8, mint a JTDX 2.2.160-ban**: AGC-kompenzáció (*Dekódolás › FT8 AGC-kompenzáció*, alapból kikapcsolva: csak bekapcsolt rádiós AGC mellett kapcsold be) és automatikus DT-középre állítás.
- **Multi Answer**: ha több RR73 van, mint időrés, csak azok a QSO-k kerülnek a naplóba, amelyek RR73-a ténylegesen adásba megy.
- **CALL3.TXT**: egyetlen fájl 1 324 009 hívójellel (letöltött források, IC8TEM naplóiból származó rögzített lokátorok, vhf.csv, JTDX call3) és a **DM4X** cluster, amely kijavítja az állomások által megadott lokátorokat.
- **FT8 Activity**: nap és idő UTC-ben, beküldendő ADIF-kivonat az est végén vagy bezáráskor, lokátor több forrás összevetéséből (lásd az FT8 Activity fejezetet).
- **Szélessávú vétel**: a Frekvenciák mező elfogadja a «7.074.000», «14074 kHz», «28.074FT4» alakot is, és jelzi, mit nem értett.
- **EME**: Tx Shift ±999,999 MHz-ig 1 kHz-es lépésekben, a valódi adási frekvenciával.
- **Linux**: csomagok Arch Linux ARM-hez (aarch64) és Arch/Manjaro/EndeavourOS-hez (x86_64), telepítő (`sudo pacman -U …`) vagy telepítés nélkül használható archívum (`./nbmodes.sh`).

# Telepítés és első indítás

## Telepítés

1. Futtasd a `NBMODES-IC8TEM-…-win64.exe` telepítőt, és kövesd a lépéseket. Az NBMODES a WSJT-X és a JTDX mellé települ, azokhoz nem nyúl: a mappák, beállítások és naplók külön vannak.
2. A telepítő nem tartalmazza az SDRplay API-t és az ExtIO-hoz szükséges Icom DLL-t: ha kellenek, töltsd le őket a gyártók oldaláról.
3. Az első indításkor lefut az **automatikus átvételi teszt**: ellenőrzi a hangot, a CAT-ot, a dekódert teszt WAV fájlokon, a mappákat és a hálózatot, és az eredményt a részletes naplóba írja (`COLLAUDO` sorok). Soha nem ad.

## Vezetett első indítás

Az első indításkor egy ablak lépésről lépésre felajánlja:

- a **beállítások importálását** a WSJT-X-ből, JTDX-ből vagy MSHV-ből (**Fájl › Beállítások importálása WSJT-X / JTDX / MSHV programból…**). A többi program fájljait csak olvassa: előnézetet látsz, és a beállítások az OK megnyomásakor lépnek életbe;
- a **napló importálását** QLog, Log4OM, CQRLOG programból vagy ADIF fájlból (**Fájl › Napló › QSO-k importálása**). Az eredeti naplóhoz soha nem nyúl;
- a **hívójel, a lokátor és a hangkártya** ellenőrzését. Ha hiányzik a hangkártya, egy figyelmeztetés azonnal jelzi.

Ha mindent elölről akarsz kezdeni, használd a **Fájl › Vezetett újrakonfigurálás…** menüpontot, amely ugyanazokon a lépéseken megy végig.

## Állomásprofilok

Ha több rádiót vagy állomást használsz, minden WSJT-X konfiguráció egy **profil**. A menüsor **Profilok** menüje felsorolja őket: az aktív be van jelölve, a többit egy kattintással lehet aktiválni (a rádió, a hang és a profil összes beállítása együtt változik).

# A főablak

## Az ablak részei

- **Sávaktivitás** (bal oldalt): a periódus összes dekódolása.
- **RX frekvencia**: a vételi frekvenciád és a folyamatban lévő QSO sorai.
- **Parancskártya**: Tx1–Tx6 üzenetek, frekvencia, óra, nagy gombok (TX engedélyezése, TX leállítása, Monitor, Hangolás), RX és TX hangerő.
- **Jobb oldali oszlop**: az összecsukható **Állapot**, **Várólisták és listák**, **Dekódolás**, FT8 Activity és Szűrők kártyák. A szélén lévő csíkot húzva szélesítheted vagy keskenyítheted; dupla kattintás visszaállítja az automatikus szélességet.
- **Üzemmód- és sávgombok**: felül vagy jobb oldalt egy oszlopban (**Nézet › Sávok és módok jobb oldalon**). A **Nézet › Üzemmód- és sávgombok…** menüpontban választod ki, mely gombok látszanak.

## Automatikus elrendezés és kis képernyők

A **Nézet › A főablak elrendezése** három lehetőséget kínál:

- **Automatikus**: az NBMODES az ablak szélessége és magassága alapján választ elrendezést;
- **Sávaktivitás teljes magasságban**: a dekódolások bal oldalt teljes magasságban, a parancsok jobb oldalt;
- **Klasszikus**: a WSJT-X elrendezése.

Ha a választott elrendezés nem fér el az ablakban, az NBMODES a legközelebbi elférőt használja, és ezt a naplóba írja («Disposizione finestra» sor).

### Kompakt nézet (két NBMODES egymás mellett)

A **Nézet › Kompakt nézet** (Ctrl+Shift+P) arra való, hogy két NBMODES egymás mellett legyen egy 1920×1080-as képernyőn, például rádiónként egy. A menüsor és a gombok helyett egyetlen sor van:

- a **☰** megnyitja az összes menüt (Ctrl+Shift+M-mel is);
- a **példány neve** (a `-r` kapcsolóval megadott, például `nbmodes.exe -r "IC-9700"`) a saját színében; a szín egyben a sor felső széle is, és a **Nézet › A példány színe…** menüpontban változtatható;
- a **Sáv** és **Üzemmód** legördülő listák, majd frekvencia, UTC idő, TX periódus, hangszint és CAT állapot.

A Sávaktivitás bal oldalt a teljes magasságot elfoglalja; jobb oldalt marad az RX frekvencia, a parancskártya és alatta a **Multi Answer** (kikapcsolva: kis kártya **Bekapcsolás** gombbal). Az Állapot, a Várólisták és listák és a Dekódolás kártya, a jelmagyarázat és a gombok eltűnnek. WSPR-ben a kártyaoszlop megmarad. A teljes ablakhoz való visszatéréshez nyomd meg újra a Ctrl+Shift+P-t.

1600×900-nál kisebb képernyőn a **Beállítások › Általános › Képernyő** alatt található a **Kis képernyő** menüpont: vékonyabb gombok és mezők, valamint 8 pontos MS Shell Dlg 2 betűtípus. **Automatikus** esetén a program induláskor dönt.

## Az Állapot kártya

Az **Állapot** kártya rácsban mutatja: rádió és CAT, TX, teljesítmény és SWR, aktuális tevékenység, utolsó adás, Doppler, hálózat, hang, RAM- és CPU-használat. Ha a rádió nem válaszol, ha a hang 10 másodpercnél tovább hiányzik, vagy a CAT válaszokat veszít, a figyelmeztetés itt jelenik meg, nem felugró ablakban.

## Óra és periódus

- A nagy **UTC óra** az NTP kiszolgálótól való eltérést is mutatja (alapértelmezés `pool.ntp.org`, jobb gombbal módosítható). ±0,5 s felett pirosra vált.
- A **periódussáv** a saját periódusodban zöld, vétel közben szürke, adás közben piros.
- A **TX 15/45** (vagy 00/30) mező megmondja, a perc melyik felében adsz.

## Frekvencia: kattintások és görgő

A frekvencián (QRG) a következőket teheted:

- egy **számjegyre bal kattintással** csökkentheted, **jobb kattintással** növelheted, mint a JTDX-ben;
- kattintás nélkül használhatod az egér **görgőjét**: egy számjegy fölött azt a számjegyet változtatja, máshol ±1 kHz-cel léptet. A frekvencia az utolsó lépés után 150 ms-mal megy a rádióra. Adás közben a görgő nem csinál semmit.

# Beállítások

A **Fájl › Beállítások...** menüponttal vagy az **F2** billentyűvel nyílnak meg. Ha vétel közben nyitod meg, a megnyitás megvárja a periódus végét: nem veszítesz dekódolást. Kis képernyőn az ablak a képernyőn belül marad, és minden oldal görgethető.

> **Görgő a mezőkön.** Egy számmező vagy legördülő lista a görgővel **csak a mezőre kattintás után** változtat értéket. Kattintás nélkül a görgő az oldalt görgeti: semmi sem változik véletlenül.

## Rádió (CAT)

- Válaszd ki a rádiót, a portot és a sebességet, mint a WSJT-X-ben. SDR rádiókhoz ott a **TCI** (ExpertSDR, SunSDR és kompatibilisek), RX és TX hanggal TCI-n keresztül újraindítás nélkül.
- **CAT keresés**: ha nem tudod, milyen beállításokat használj, az automatikus keresés kipróbálja a portot, a sebességet, a kézfogást és az RTS-t. Soha nem ad. A rádióhiba felugró ablakából is elindul.
- **Split**: «Rádió» vagy «Szimulál». Ha az ExpertSDR magától visszakapcsolja a splitet, az NBMODES újra kikapcsolja.
- **Transzverter eltolások**: a **Beállítások › Frekvenciák** alatt, sávonként, külön RX és TX eltolással (*Offset TX* oszlop; üres = ugyanaz, mint az RX).
- Ha a **rádió elutasít egy sávot** (például 144 MHz-et egy csak HF-es rádión), azonnal megjelenik egy figyelmeztetés, és a frekvencia szerkeszthető marad.
- **Egyedi CI-V hibák** (IC-7300 és hasonlók): a Hamlib háromszor próbálkozik, mielőtt bezárja a vezérlést. Tanács: *CI-V Transceive* kikapcsolva, és ugyanazon a CI-V porton ne legyen más program.

### Több program ugyanazon a rádión

Az NBMODES **rigctld kiszolgálót** (127.0.0.1:4532) és **TCI kiszolgálót** (ws://127.0.0.1:41001) kínál más programoknak: **Eszközök › Kiszolgálók más programoknak**. Ez jobb, mint egy portelosztó: ha az NBMODES a saját CAT portján másik programnak szóló válaszokat lát, ezt az Állapot kártyán jelzi («CAT: missing replies»).

## Hang

Mint a WSJT-X-ben. Ezen felül az Állapot kártyán van egy bemeneti szintjelző, és jelzi a hang hiányát. A **Vol RX** és **Vol TX** hangerő a nagy gombok sorában van; a dB érték kézzel is beírható.

## Általános: automatikus sorrend

- **TX felügyelet**: beavatkozás nélküli adási percek, amelyek után a TX leáll. Ugyanez az érték a főablakban is megtalálható.
- **Ismétlések válasz nélkül** és **majd CQ**: ugyanazt az üzenetet hányszor küldve válasz nélkül adja fel az automatikus sorrend (alapértelmezés 4, 0 = soha). Kikapcsolt *majd CQ* mellett (alapértelmezés) az adás leáll (TX engedélyezése kikapcsol, a DX hívás megmarad); bekapcsolt *majd CQ* mellett a DX törlődik, és a program visszatér a CQ-hoz. Bekapcsolt *Auto-Vál.* mellett érvényes, Multi Answer, Fox/Hound és versenyek esetén nem.
- **MS: feladás ennyi után**: véletlen meteorszórásos QSO-kban (MSK144, FSK441, JTMS, ISCAT, JT6M), bekapcsolt Auto mellett, hány perc után tér vissza a program a CQ-hoz, ha nincs ping a hívott állomástól (alapértelmezés 10, 0 = soha).
- **A napló szűrése** (az állomásadatok alatt): «A jelenlegi hívójel használata» és «Napló szűrése dátumtól/időtől». Ezek biztosítják, hogy csak a megfelelő QSO-k számítsanak «korábbi QSO»-nak.

## Napló és LoTW

LoTW felhasználók: egy hívójel akkor számít LoTW felhasználónak, ha N napnál rövidebb ideje **vagy** egy választott dátum után töltött fel. A sor végi LoTW jelet a **Nézet › Megjelenés** alatt lehet bekapcsolni.

# Dekódolás

## FT8 és FT4 három lépésben

Az NBMODES minden FT8 periódust három időpontban dekódol:

1. **korai dekódolások** kb. 11,8 és 13,5 s-nál, hogy az erős jelek azonnal látszódjanak;
2. **végső dekódolás** kb. 14,7 s-nál, ez vezérli az automatikus sorrendet;
3. **késői fázis** (*Dekódolás › FT8/FT4 késői fázis (3. dekódolás: beta8, MSHV, Decodium)*): a következő periódus alatt, külön folyamatban, ugyanazt a hangot újra beolvassa a beta8 dekóder, az MSHV és a Decodium. Az így talált sorok megjegyzés oszlopában **(L)** áll, és átmennek egy téves dekódolások elleni szűrőn (formátum, ALLCALL7/CALL3, az utolsó órában hallott hívójelek).

A késői fázis **automatikus**: magától kikapcsol, ha a végső dekódolás késve érkezik, vagy a PC a határán van, és újra bekapcsol, amikor minden ismét időben van. A naplóban lévő `FASE TARDIVA` sorok elmondják, mit csinált. A teszteken FT8-ban kb. 4%-kal több sort adott.

A késői sorokra ugyanúgy lehet kattintani, mint a többire. Ha egy késői sor neked szóló válasz, és a periódus kezdetétől számított **3 másodpercen belül** érkezik (FT4-ben 1,8 s), a Multi Answer azonnal válaszol ebben a periódusban.

> Windows 7-en a Decodium nem indul el (Qt6 kell neki): a késői fázis a beta8-cal és az MSHV-vel folytatódik.

## Lassú PC-k: a jelöltlista ritkítása

Ha a dekódolás nem győzi, az NBMODES lépésenként könnyít rajta (**Dekódolás › A PC teljesítménye**):

1. először sorvesztés nélkül 60, 40 és 25%-ra csökkenti az FT8 jelölteket;
2. majd csökkenti az érzékenységet és a ciklusokat, csak ha még mindig szükséges.

A **Jelöltlista ritkítása (FT8): Automatikus** beállítással mindent maga végez; rögzítheted vagy ki is kapcsolhatod. A naplóban lévő `NBM decode load level` sorok megmondják, melyik lépésnél tartasz.

## Elcsúszás (144 MHz-től)

VHF-en és magasabb sávokon, ha a DX (vagy az RX frekvenciádhoz közeli jel) nincs dekódolva, az NBMODES ±5 Hz/s-ig terjedő **lineáris elcsúszást** keres (a Dekódolás lapon ±2 és ±6 között állítható), korrigálja és újrapróbálja. Az így visszanyert sorok **d** betűvel végződnek. IZ6NNH MadModem módszere.

## A priori (AP) dekódolások és az a priori szűrő

Az a priori dekódolások (a1…a9, q1…q3 jelöléssel) a leggyengébbek, de a legnagyobb a hibakockázatuk is. Az **a priori szűrő** (**Nézet › A priori teljesítményteszt**):

- visszatartja a küszöbnél gyengébb AP dekódolásokat (alapértelmezés −22 dB), és csak az ALL.TXT-be írja őket;
- **[PSK]** jellel mutatja őket, ha a küldő az utolsó 5 percben aktív a PSK Reporteren, vagy **[BIS]** jellel, ha ugyanaz az üzenet egy későbbi periódusban visszatér;
- **mindig azonnal mutatja** a neked szóló üzeneteket attól az állomástól, akivel QSO-ban vagy.

50 MHz-től felfelé a szűrő alapértelmezésben ki van kapcsolva («50 MHz-től felfelé is» jelölőnégyzet). A teszt ablak statisztikát mutat, és lehetővé teszi a visszatartott sorok kézi megjelenítését (**[MAN]** jel, soha nem kerül az automatikus sorrendbe), vagy egy küldő megbízhatónak jelölését a munkamenet idejére.

## Zaj és zavarok

- **NB2** (FT8, «vele és nélküle»): egy menet zajzárral és egy anélkül.
- **AGC −60 dB**: ha a rádió nem engedi az AGC CAT-on keresztüli módosítását, van sávonként állítható szoftveres RX csillapítás.

# Színek, értesítések és szűrők

## A sorok színei

A színek a JTDX-hez igazodnak: **a szín mindig az egész sorra vonatkozik**.

- A **szöveg** az üzenet típusát mutatja: CQ fekete, a neked szóló üzenetek pirosak és félkövérek, a DX-ed másokkal folytatott sorai szürkék.
- A **háttér** azt mutatja, mi új: DXCC, lokátornégyzet, prefix, hívójel, «a sávon» vagy «a sávcsoportban» is.
- **Korábbi QSO-k**: áthúzva.
- A színek csak a megdolgozandó sorokra (CQ, 73, aki hív téged) vonatkoznak, hogy elkerüljük a «harlekin» hatást.

A prioritási sorrend és a színek a **Beállítások › Színek** alatt változtathatók, minden sávra vagy csoportonként (HF, VHF, UHF, Up).

### Sötét téma: szürke és félkövér sorok

A sötét témákban a normál szöveg majdnem fehér, ezért a szürke és a félkövér jobban feltűnik, mint a világos témában. Ezek nem hibák: azt mutatják, mi a sor.

- **Szürke** (az «egyéb szabványos üzenetek» színe, sötét témában alapból #9eb3a9, a Beállítások › Értesítések alatt módosítható):
  - **a DX-ed** (a DX mezőben lévő hívójel) egy másik állomással forgalmaz: a sorai szürkék lesznek, így látod, hogy foglalt, és nem kell rájuk kattintani;
  - bekapcsolt **«minden sor színezése»** mellett a mások közötti QSO-k minden sora (riportok, R-xx, RR73), ami nem CQ vagy 73;
  - a **bizonytalan dekódolások** (a priori «?» jellel), a «bizonytalan» színben.
- **Félkövér**:
  - a **neked szóló** üzenetek (a hívójeled az első), a «saját hívójel» színében (sötét témában világoszöld, világosban sötétpiros), mint a JTDX-ben;
  - az **újdonságot** hozó sorok (új DXCC, lokátor, prefixum vagy hívójel): az egész sor az újdonság színét kapja háttérnek.

A CQ és 73 soroknak «CQ» szövegszíne van (sötét témában majdnem fehér, világosban fekete), és ha van, az újdonság háttere.


## Sávcsoport szerinti QSO

A Szűrők kártyán **«QSO = az egész sávcsoport»**: a csoport egyik sávján (HF 1,8–28 MHz vagy 50 MHz-től felfelé) megdolgozott hívójel mindegyiken megdolgozottnak számít. 50 MHz-től felfelé egy új DXCC vagy lokátornégyzet a sávon továbbra is megdolgozandó marad.

## Értesítések

A **Beállítások › Értesítések** alatt a JTDX négy menüpontja található: egyéb szabványos üzenetek, RR73/73, fordított szöveg és háttér, valamint a **jelek** (piros/kék, az AP karakter elrejtése). A **hangriasztások** szándékosan ki vannak kapcsolva.

## Szűrők

- **Eszközök › Szűrők: DXCC, lokátornégyzetek, kontinensek…**: kontinensek gombokként, megjelenítendő vagy elrejtendő DXCC-k és lokátornégyzetek, «csak újak» és a **saját kontinens elrejtése** gomb (a hívójeledből véve, mint a JTDX-ben). A kiszűrt sorok az ALL.TXT-ben maradnak; **a neked szóló sorok mindig átmennek**.
- **Üzenetszűrők** (mint a JTDX-ben): elrejtik a szabad szöveget, a verseny- és telemetriaüzeneteket.
- **Csak LoTW állomások** és **LoTW-t nem használó állomások elrejtése**.
- **UDP szűrők**: a JTAlert, GridTracker és hasonlók csak a CQ-kat és a neked szóló üzeneteket kapják, bizonytalan dekódolásokat soha.

# QSO lebonyolítása

## Dupla kattintás és első üzenet

Egy dekódolásra **dupla kattintás** előkészíti a QSO-t. Választhatsz, hogy **Tx1**-gyel (hívójelek és lokátor) vagy rögtön a **riporttal** (Tx2) kezdesz. Egy sorra **jobb kattintással** csak arra a QSO-ra választhatod a «Hívás lokátorral (Tx1)» vagy a «Hívás riporttal (Tx2)» lehetőséget.

Összetett vagy nem szabványos hívójeleknél a Tx1 kötelező. Fox/Hound módban a dupla kattintás dönt; bekapcsolt Multi Answer mellett a dupla kattintás várólistára teszi az állomást.

## Automatikus sorrend

- Úgy működik, mint a WSJT-X-ben, plusz a JTDX szabálya: ha a hívott állomás nem válaszol, de válaszol egy állomás, amelyet az utolsó 2 percben hívtál, az automatikus sorrend **őt követi** (`W2` sorok a naplóban). Időrésekkel működő Multi Answer esetén nem érvényes.
- A TX nem indul, ha túl késő: FT8-ban a periódus kezdetétől 4,5 s-on belül, FT4-ben 1,8 s-on belül. Utána a csonka üzenetet már nem lehetne dekódolni.
- A QSO naplózása úgy történik, mint a WSJT-X-ben. Multi Answerrel ugyanazt a hívójelet 10 percen belül nem naplózza kétszer.

## Keresettek és DXpedíciók

**Kiegészítők › FT8/FT4 › Keresett (WP) és DXpedíció listák…**: hívójelek, prefixek (`*`-gal), DXCC entitások és lokátorok. Az illeszkedő sorok saját színt kapnak. Ha egy keresett állomással QSO-t naplózol, magától lekerül a listáról.

# Multi Answer

A **Multi Answer** (LZ2HV MSHV-jéből) több állomásnak válaszol: egymás után vagy együtt, **egyidejű időrésekben**, mint a WSJT-X Fox. A **Kiegészítők › FT8/FT4 › Multi Answer** menüponttal kapcsolható be; a beállítások a **Multi Answer beállítások…** alatt vannak.

## A várólista

A téged hívó állomások várólistára kerülnek, ebben a sorrendben:

1. a **«Válaszolj most»** jelöléssel ellátott állomások (jobb kattintás a soron);
2. a **QSO közepén tartó** állomások (már küldtek neked R+riportot vagy RRR-t);
3. majd a választásod szerint: újdonságok (DXCC, lokátornégyzet), a legtávolabbiak, a legerősebbek vagy az érkezési sorrend.

A már megdolgozott állomásokat kihagyja. Dupla kattintás a soron = várólistára; Ctrl+kattintás = eltávolítás. Ha olyan állomásra kattintasz, amely nem hívott téged, a QSO a Tx1-gyel kezdődik.

## Egyidejű időrések és összetett üzenetek

- Több időrés esetén a jelek 60 Hz távolságra összeadódnak, mint a Foxnál. Két állomásnak együtt válaszol a **SMSG** összetett üzenettel («C1 RR73; C2 <SAJÁT> riport»), csak szabványos hívójelekkel.
- Az összetett vagy nem szabványos hívójeleket **< >** között küldi, mint a WSJT-X.
- Ha kevesebb QSO van, mint időrés, **egy szabad időrés CQ-t hív** (mint az MSHV-ben).
- Az időrések és a várólista jelei a spektrumon láthatók.

## Korlátok és feloldás

Feloldás nélkül több időrés csak HF-en, a szabványos frekvenciáktól 4 kHz-nél távolabb engedélyezett. VHF-en (≥ 50 MHz), a szabványos frekvenciák közelében és FT8 Activityvel **1 időrés** van. A **Feloldás** jelölőnégyzet (mint az MSHV-IC8TEM-ben) megszünteti ezeket a korlátokat: körültekintően használd.

## Késői fázis és Multi Answer

- A késői fázis által 3 s-on belül talált hívásra, üres várólista esetén, azonnal válaszol ugyanabban a periódusban.
- A korábbi periódusok lassú dekódolásai **mindig a várólistára kerülnek** a következő periódusra.
- A Multi Answer csak a TX leállítása, a felügyelet vagy egy hiba miatt áll le. Minden döntés a naplóban van (`MULTI ANSWER` sorok).

# Vadászat WP+

A **Vadászat WP+** (a WSJT-Z elágazásaiból) érdekes állomásokat keres, és magától hívja őket. A QSO kártya **Vadászat WP+** gombjával kapcsolható be; a ⚙ gomb megnyitja a beállításokat.

- **Elsőbbségi várólista**: Ctrl+dupla kattintás a soron (▶ n a sor végén).
- **A következő kiválasztása**: új DXCC, lokátornégyzet vagy sáv, SNR, LoTW, kontinens («a saját kontinensemen kívül») vagy «a legtávolabbi» alapján; először azok, akik hallanak téged a PSK Reporteren (📶).
- **Pounce**: legfeljebb 8 hívás egy állomásnak, aztán továbblép; soha nem kétszer ugyanaz az állomás a sávon.
- **Auto CQ**, **Auto Answer** (aki válaszol a CQ-dra, közvetlenül a várólista után jön), váltakozás, QSO-korlát, vétel TX nélkül, gyors RR73, leállás tétlenség esetén.

A Vadászat és a Multi Answer **nem működik együtt**: az egyik bekapcsolása kikapcsolja a másikat. Az FT8 Activity is kikapcsolja a Vadászatot. Minden döntés a naplóban van (`CACCIA` sorok).

# Szerdai FT8 Activity

Az **ft8activity.it** esthez: **Kiegészítők › FT8/FT4 › Szerdai FT8 Activity**.

- Bekapcsoláskor válaszd ki az **est kezdési idejét**: a korábbi QSO-k nem számítanak korábbi QSO-nak. A napló nem változik.
- Csak egy időrés, SMSG nélkül. Az eredménytábla a QSO-kat, a szorzókat (4 karakteres lokátornégyzetek) és a pontszámot számolja.
- Bekapcsoláskor az NBMODES ellenőrzi a **CALL3.TXT**-t, és elindít minden frissítést (LoTW, CALL3, hiányzó lokátorok a G7VRD-ből) összefoglalóval.
- **Nap és időpont** (*FT8 Activity beállítások…*): mindig ajánlott a **szerda 17:00–21:00 UTC**, ez az alapértelmezés is; más napok és időpontok is választhatók, mindig UTC-ben. Ha induláskor be van kapcsolva, de ma nem a választott nap van, aznap kikapcsolva marad, és legközelebb magától visszajön.
- **Beküldendő ADIF-kivonat**: a záró időpontban megjelenik az est összefoglalója a «Kéred a napló beküldendő ADIF-kivonatát?» kérdéssel; ugyanez a kérdés jelölőnégyzetként szerepel a program bezárásakor felugró ablakban. Igen válasz esetén kiválasztod, hová mentse (`FT8Activity_<date>_<call>.adi`), és a fájl megnyílik. Az «FT8 Activity magától leáll a záró időpontban» beállítással az eredménytábla is leáll.
- **A QSO lokátora**: bekapcsolt aktivitás mellett a naplózott lokátor a források összevetéséből származik, ebben a sorrendben: dekódolások, ON4KST chat (ha csatlakozva vagy), PSK Reporter, DM4X cluster. Egy alacsonyabb rendű forrás csak finomíthatja a 6 karakteres lokátort ugyanazon a négyzeten belül. Az összevetés a részletes naplóban van («FT8 Activity, locatore» sorok).

# Meteorszórás

## MSK144

- **T/R periódus sávonként**: 2 m-en 30 s, 6 és 4 m-en 15 s (állítható). Az **Sh** rövid üzenetek alapértelmezésben ki vannak kapcsolva. Az **F Tol** alapértelmezésben a maximumon van (500 Hz).
- **Minden ping**: minden ping a saját SNR-jével, mint az MSHV-ben.
- **MSK144 dekóderek** (*Dekódolás › MSK144 dekóderek*): az **Automatikus** (alapértelmezés) gyors PC-n együtt használja a WSJT-X-et és az MSHV-t, lassún csak az MSHV-t (2 mag vagy kevesebb, vagy a WSJT-X dekóder az idő 35%-ánál többet használ: «Decoder MSK144» sor a naplóban); választható a WSJT-X + MSHV, csak WSJT-X vagy csak MSHV is. Mindkettővel a sorok **(W)**, **(M)** vagy **(WM)** jelet kapnak, ha mindkettő megtalálja őket. Az MSHV dB értékeit a WSJT-X skálájára számolja át.
- **WAV fájlok**: a «Dekódoltak mentése» beállítással minden dekódolt pinghez egy rövid WAV (0,5 s előtte és 1,5 s utána), nem az egész periódus.
- **ZAP és NB2**: eltávolítják az állandó vivőket és a rövid impulzusokat, a pingekhez nem nyúlnak.
- MS üzemmódokban az **AGC-nek kikapcsolva kell lennie**: az NBMODES felugró ablakban kérdez, és ha tudja, CAT-on keresztül kikapcsolja.

## MS kijelző

Meteorszórásos üzemmódokban megnyílik az **MS kijelző** (a WSJT-X Fast Graph helyett):

- nagyítás a pingre és az egész periódus vízeséssel és teljesítménygörbével;
- piros vonalak a dekódolásokon és a **periódus összes pingjének listája**, a nem dekódoltaké is (szürke sor «—» jellel): **dupla kattintás** egy nem dekódolt pingen = dekódolja, jobb kattintás = keskeny vagy dupla ablak;
- a lista alatt a **munkamenet statisztikája**: pinges periódusok, talált és dekódolt pingek (%), sorok, átlagos és leghosszabb időtartam, legjobb jel;
- **bal kattintás** egy pingen = keskeny dekódolás, **jobb kattintás** = szélesebb dekódolás, mindig maximális mélységgel;
- **Auto (neurális hálózat)** jelölőnégyzet: egy kis hálózat felismeri a meteorokat, repülőgépeket, szikrákat és vivőket, és magától választja ki az újra dekódolandó zónákat, a CPU töredékével.

## FSK441, JTMS, ISCAT, JT6M, FSK315 és MSKMS

Ezek az üzemmódok az NBMODES-en belüli **MSHV dekódereket és generátorokat** használják vételben és adásban. Az üzemmódot az MS kijelzőn kell kiválasztani. A sorok az üzemmód nevével a Sávaktivitásba és az ALL.TXT-be kerülnek. Az MSHV dekóder már minden pinget mutat.

## Forró pontok

Az MS üzemmódú sorokon megjelennek a **forró pontok szögei** A és B (közvetlen azimut ± δ, AMS táblázat), mint az MSHV-ben.

# EME

- **Q65 Pile-up** (*Dekódolás › Q65 Pile-up (EME DXpedíció)*): a hívók listája a Q65 kártyán, kattintás = hívás, # = vett téged, többszörös FTOL.
- **EME ablak…** (*Kiegészítők › EME*): VHF+ spotok táblázata a Hold azimutjával és magasságával neked és a DX-nek, Dgrd és ✓ jel, ha a Hold mindkettőtöknek látható. Dupla kattintás = DX hívás.
- **EME chat megnyitása (emechat.com)**: a külső böngészőben (Edge) nyílik meg. Ha az Edge vagy a WebView2 gondot okoz, használd az **Edge / WebView2 javítása…** menüpontot.
- **EME zajhőmérsékletek…**: a vevő sávonkénti zajhőmérséklete, a Dgrd számításához.

# VHF: tropo, repülőgépek, chat és rotor

## Aircraft scatter

**Kiegészítők › Aircraft scatter**: 144 MHz-től felfelé, a DX lokátorával az NBMODES beolvassa a repülőgépek helyzetét (airplanes.live, tartalékként OpenSky), és figyelmeztet, amikor egy repülőgép keresztezi a közös térfogatot. A felugró ablak mutatja a repülőgépet, a magasságot (FL és méter), az ablak kezdetét és időtartamát, valamint a Dopplert. A beállítások kizárják a horizontod alatti és a túl nagy beesési szögű repülőgépeket; az ablakokat KST-n át elküldheted a DX-nek.

## KST chat

**Kiegészítők › Chat & Cluster › KST chat…**: ON4KST kliens három panelen (üzenetek, állomások, gépelés), minden állomás távolságával és azimutjával, repülőgép-ponttal (lila = most, piros = 3 percen belül) és zöld négyzettel, ha az állomás meg van erősítve a PSK Reporteren. A jelszó csak a Windows kulcstartójában marad. 160/80 m-en a Low Band szobát használja.

## DX cluster

**Kiegészítők › Chat & Cluster › DX cluster…**: ablak sáv- és üzemmódszűrőkkel; kattintás = QSY és DX hívás, dupla kattintás = hívás. Egy dekódoláson jobb kattintással spotot küldhetsz a clusterbe vagy a DXSummitra (mindig megerősítéssel).

**DM4X cluster** (dm4x.ddns.net:8500, PSK Reporter spotok): magától csatlakozik, ha a PSK Reporter aláhúzás be van kapcsolva, a hívójeleddel és «-7» utótaggal. Aki spotol téged, azonnal sárga aláhúzást kap 30 percre; a spotoló által megadott 6 karakteres lokátor kijavítja a CALL3.TXT-t. A kapcsolódásra legfeljebb 60 s-ot vár, új próbálkozások 60 s-tól felfelé.

## Ki hall engem és tropo/Es riasztás

- **Kiegészítők › Ablakok › Ki hall engem (PSK Reporter)…**: az utolsó fél óra országa, állomásai, távolsága, SNR-je és azimutja.
- **Tropo/Es riasztás**: ha a dekódolásaid 2 m-en 800 km-nél, 6 m-en 1500 km-nél nagyobb távolságokat mutatnak, az NBMODES iránnyal és állomásokkal figyelmeztet. Csak a saját dekódolásaidat használja, hálózatot nem.

## Rotor

**Eszközök › Rotor (rotctld)…**: a Hamlib rotctld kiszolgálójával egy dekódolásra dupla kattintás a DX felé fordítja az antennát; figyelmeztetés jelzi, ha a DX a nyalábon kívül van. Az aircraft scatterhez UDP-n keresztüli PstRotator is van (12040-es port).

# Műholdak és crossband

Az **Eszközök › Crossband RX/TX (műholdak, split)...** különböző sávokon való vételre és adásra szolgál:

- **QO-100** (FT8/FT4, nem invertáló);
- **RS-44** (invertáló: a feltöltés LSB-ben megy);
- **160 m Ázsia** (split 1840/1908 kHz);
- **egyéni pár**.

Hogyan működik:

1. **«Rádió» vagy «Szimulál» osztott (Split) működés** kell: az RX és a TX külön megy a rádióra.
2. A transzverterek, felkonverterek vagy LNB-k oszcillátorai a **Beállítások › Frekvenciák** alá kerülnek: RX eltolás a letöltési sávon, TX eltolás a feltöltési sávon.
3. A pár csak akkor aktív, ha az RX frekvencia a saját frekvenciája közelében van. A frekvencia alatt megjelenik a «⇄ TX … MHz» (narancssárga, ha a TX-et elutasítaná).
4. **Az adás soha nem automatikus**, és elutasítja, ha a rádió nincs a kiszámított TX frekvencián, vagy a feltöltés a transzponderen kívül esik.
5. A QSO-t úgy naplózza, ahogy a LoTW kéri: feltöltés a FREQ/BAND mezőben, letöltés a FREQ_RX/BAND_RX mezőben, PROP_MODE SAT és SAT_NAME.

Az **RX korrekció** a QO-100 LNB elcsúszását kompenzálja: állítsd addig, amíg a jeladó oda nem esik, ahová kell.

# SDR és szélessávú vétel

## SDR források

A **Fájl › SDR vételi forrás…** egy SDR-t csatlakoztat a rádió hangja helyett (vagy mellett):

- **SDRplay** (RSP1 és család) külön telepített SDRplay API-val;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** a HDSDR-hez, beleértve az IC-7610 I/Q kimenetét az Icom DLL-lel;
- **RTL-SDR hálózaton (rtl_tcp)**: cím és beállítások a «Fájl vagy DLL» mezőben, például `192.168.1.20:1234 gain=30 ppm=-2`; üres = 127.0.0.1:1234;
- **SDRangel** REST API-n keresztül.

Azokat az SDR-eket, amelyeket az NBMODES nem vezérel közvetlenül, az SDRangellel lehet vezérelni.

### Kettős vétel

Ugyanabból az I/Q folyamból az NBMODES **két frekvenciát hallgathat egyszerre** (például MSK144-et 144,360-on és FSK441-et 144,370-en), két dekóderrel és két MS kijelzővel. Az adás továbbra is egy, a rádióból.

## HF szélessávú vétel

Az **Eszközök › HF szélessávú vétel (SDR)…** sok csatornát dekódol egyszerre, hogy megtalálja, hol dolgoznak a DXpedíciók:

- írd be a frekvenciákat vesszővel elválasztva, üzemmóddal is (`14.074, 14.080 FT4, 14.090 FT8+FT4`), vagy használd a **Kitöltés** gombot, hogy a teljes digitális szegmensben 2,8 kHz-enként legyen egy csatorna;
- az üzemmódok lehetnek FT8, FT4, FT2 vagy vegyesek (FT8+FT4, FT8+FT4+FT2);
- a **Hallott DX** lap kiemeli az új DXCC-ket; a clusterbe vagy DXSummitra küldött spotok mindig megerősítést kérnek; a PSK Reporter opcionális és ki van kapcsolva;
- egy kis neurális hálózat megnézi minden csatorna spektrumát, és elsőbbséget ad a jelet tartalmazóknak.

**Hány csatorna?** Régi PC-n (2 mag, 4 GB): legfeljebb kb. **8 FT8 vagy FT4 csatorna, vagy 4 FT2, vagy 4 FT8+FT4**. Új PC-n: legfeljebb 20 FT8 vagy FT4 csatorna. Ha a PC nem bírja, az állapotsor «N periódus kihagyva» üzenetet ír.

# Napló és hálózati szolgáltatások

- **ADIF napló**: mint a WSJT-X-ben. A «korábbi QSO» közvetlenül az ADIF naplóból olvasható.
- **QRZ Logbook és Club Log**: *Fájl › Napló › Napló feltöltése (QRZ, Club Log)*. A QSO végén feltölti; a hitelesítő adatok a kulcstartóban maradnak; ha egy feltöltés sikertelen, várólistán marad.
- **Beállítások a JTDX-ből** (alapértelmezésben kikapcsolva): távolság a QSO megjegyzésben, a hívójelet másoló dupla kattintás, üres DX Call és Grid kilépéskor.
- **FT8 sávbeosztás**: 24 órás UTC táblázat minden órára egy sávval; a váltás soha nem történik TX vagy QSO közben.
- **CALL3.TXT és LoTW**: a *Fájl › Listák és adatbázisok* frissíti a CALL3.TXT-t és a LoTW listát, naponta is, és kitölti a hiányzó lokátorokat a G7VRD-ből. A programmal telepített CALL3.TXT már tartalmazza az IC8TEM naplóiból származó rögzített lokátorokat (`// [NBMODES-FISSI]` blokk), a vhf.csv-t és a JTDX call3-at; egy új verzió első indításakor a CALL3.TXT-d egyszer újraíródik (az előző a CALL3.bak fájlban marad). A kézi bejegyzéseid mindennél előrébb maradnak.
- **Megváltozott lokátorok**: ha egy állomás legalább 3 periódusban, 2 különböző percben a CALL3-tól eltérő lokátort ad, az NBMODES frissíti. Egy kis hálózat a valós eredményekből tanul, és csak szigorúbbá válhat.

# Ellenőrző eszközök

## Részletes napló

Minden tesztverzió a `NBMODES-verbose.log` részletes naplót írja az adatmappába (`%LOCALAPPDATA%\NBMODES-IC8TEM`), **UTC** időkkel. Tartalmazza a PC jellemzőit, minden dekódolást, minden automatikus sorrend, Multi Answer, Vadászat és késői fázis döntést, minden megváltoztatott beállítást (előtte → utána) és az erőforrás-méréseket. Ezt kell először elküldeni, ha valami rosszul megy.

## Probléma bejelentése

A **Súgó › Probléma bejelentése…** elkészít egy zipet a részletes naplóval, az ALL.TXT-vel és képernyőképekkel, hogy elküldd IC8TEM-nek.

## Erőforrások

A **Súgó › Erőforrások (RAM és CPU)…** minden folyamat RAM- és CPU-használatát a PC százalékában mutatja. 30% felett (60 s átlag) figyelmeztetés indul. Ugyanezek a mérések 5 percenként a naplóban is szerepelnek (`RISORSE` sorok).

## Automatikus frissítések

**Súgó › Automatikus frissítések…**: az NBMODES 30 percenként ellenőrzi a GitHubot (hálózati hiba után egy óra múlva próbálja újra), és csendben letölti az új verziót. Csak akkor települ, ha az állomás tétlen: nincs TX, a TX engedélyezése ki van kapcsolva, és legalább 2 percig nincs nyitott ablak. Ezután az NBMODES ugyanazzal a rádióval újraindul.

## FT8 dekóderek teljesítménytesztje

A **Nézet › FT8 dekóderek teljesítménytesztje…** minden FT8 periódusra megmutatja, honnan származik az egyes dekódolás:

| Oszlop | Jelentés |
|---|---|
| UTC dátum és idő, sáv, MHz, üzemmód | a periódus |
| Dekóder | *beta8* (egyszálú dekóder) vagy *többszálú* |
| Összesen | a periódus összes sora |
| b8 1., 2., 3. menet és b8 összesen | a WSJT-X 3.3.0-beta8 FT8 dekóderének három menete |
| SD | a többszálú dekóder SD dekódere |
| superldpc | a Decodium LDPC-je, amikor a BP és az OSD nem elég |
| BP+OSD | a többszálú dekóder szokásos LDPC-je |
| FT8S | a többszálú dekóder FT8S dekódere |
| Egyéb | elcsúszás-visszanyerés, NB2, a7, a8 |

A beta8 menetek csak az egyszálú dekóderrel léteznek; az SD, a superldpc, a BP+OSD és az FT8S csak a többszálúval. Az összesítések az ablak alján vannak. Ugyanezek az adatok a **NBMODES-decoder-benchmark.csv** fájlba (az ALL.TXT mellett, Excellel vagy LibreOffice-szal nyitható) és a részletes naplóba (`BENCHMARK DECODER` sorok) is kerülnek. A késői fázis dekódolásait itt nem számolja: azoknak saját `FASE TARDIVA` soraik vannak.

## JTDX párhuzamosan

**Eszközök › Tesztek és összehasonlítások › JTDX párhuzamosan (összehasonlítás)**: CAT és PTT nélkül megnyitja a JTDX-et ugyanazon a hangon, és periódusonként összehasonlítja a dekódolásokat. Bezáráskor minden visszaáll a korábbi állapotra.

# Gyakori problémák

| Tünet | Mit kell ellenőrizni |
|---|---|
| Nincs dekódolás | Állapot kártya: van hang? Piros az óra? (NTP eltérés 0,5 s felett) |
| Késő dekódolások, elveszett periódusok | *Dekódolás › A PC teljesítménye*: hagyd a jelöltritkítást Automatikus értéken; zárd be a többi programot; nézd meg az `NBM decode load level` sorokat |
| «CAT: missing replies» | Egy másik program ugyanazt a CAT portot használja: csatlakoztasd az NBMODES rigctld kiszolgálójához |
| A TX nem indul | Lejárt a felügyelet? Túl késő a periódusban (FT8-ban 4,5 s után)? Crossband aktív split nélkül? |
| A rádió elutasította a sávot | A rádión nincs ilyen sáv: válassz más frekvenciát vagy transzvertert |
| Az AP sorok későn jelennek meg | Ez az a priori szűrő: várd meg a megerősítést, vagy csökkentsd a küszöböt a tesztben |
| Az ablak nem fér el a képernyőn | *Nézet › A főablak elrendezése › Automatikus* és 1600×900 alatt *Kis képernyő* |
| A program bezáródik vagy lefagy | *Súgó › Probléma bejelentése…* és küldd el a zipet |

# Hasznos gyorsbillentyűk

| Billentyű | Művelet |
|---|---|
| F1 | WSJT-X online felhasználói útmutató |
| F2 | Beállítások |
| F3 | Gyorsbillentyűk |
| Esc | TX leállítása |
| Alt+F1…F6 | TX engedélyezése és Tx1…Tx6 küldése |
| Ctrl+Shift+P | Kompakt nézet |

A teljes lista a **Súgó › Gyorsbillentyűk** és a **Súgó › Speciális egérparancsok** alatt található.

# Köszönetnyilvánítás

Az NBMODES-IC8TEM **IC8TEM** szabad szoftvere (GPL-3.0), amely a következőkre épül:

- K1JT, K9AN, G4WJS és a WSJT csapat **WSJT-X** programja;
- **JTDX** (színek, szűrők, automatikus sorrend, fordítások);
- LZ2HV **MSHV** programja (Multi Answer, meteorszórásos üzemmódok, FT8/FT4 dekóderek);
- **Decodium** (a késői fázis harmadik dekódere);
- **WSJT-Z** és elágazásai (Vadászat WP+);
- **VU2CPL** (ötletek a közös alaphoz);
- IZ6NNH **MadModem** módszere (elcsúszás-visszanyerés).

Külön köszönet a **béta tesztelőknek**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Ermanno, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG

és minden rádióamatőrnek, aki kipróbálja a tesztverziókat és elküldi a naplóit.
