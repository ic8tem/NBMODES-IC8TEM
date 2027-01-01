---
title: "NBMODES-IC8TEM — Felhasználói kézikönyv"
subtitle: "1.19.0-s verzió · 2027. január"
lang: hu
toc-title: "Tartalom"
---

# Mi az NBMODES

Az NBMODES-IC8TEM rádióamatőr digitális üzemmódokhoz készült program. A **WSJT-X 3.3.0-beta8** (K1JT és a WSJT csapat) alapjain áll, és megtartja annak minden üzemmódját és dekóderét. Hozzáad a **JTDX**-ből és az **MSHV**-ből (LZ2HV) átvett funkciókat, valamint olyanokat, amelyeket kifejezetten VHF-re, meteorszórásra, EME-re és HF DX munkára írtak.

A program **régi PC-kre is** készült: elég a Windows 7, 4 GB RAM és 2 mag. Minden nehéz funkció a PC teljesítményéhez igazodik, a RAM- és CPU-használat pedig a **Súgó › Erőforrások (RAM és CPU)…** menüpontban látható.

Röviden, a WSJT-X-hez képest ezt kapod:

- újratervezett főablak jobb oldali parancsoszloppal és kis képernyőkhöz automatikus elrendezésekkel;
- FT8/FT4 **késői fázis**, amely minden periódust más dekóderekkel újra beolvas, és visszanyeri a leggyengébb jeleket;
- az MSHV **Multi Answer** funkciója (több QSO egyszerre, összetett üzenetek) és a **Vadászat W&P+**;
- az MSHV meteorszórásos üzemmódjai (FSK441, JTMS, ISCAT, JT6M) és **MS kijelző** a pingekhez;
- KST chat, DX cluster, aircraft scatter, EME ablak, rotor, tropo/Es nyitás riasztások;
- SDR források (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) és **szélessávú vétel** HF-en;
- az **a priori szűrő**, amely a kétes AP dekódolásokat visszatartja, amíg meg nem erősítik őket;
- automatikus frissítések megerősítéssel, részletes napló és gomb a problémák bejelentéséhez.

Ez a kézikönyv a programon belül is megnyílik: a **Súgó › NBMODES kézikönyv…** egy ablakot mutat kattintható tartalomjegyzékkel, kereséssel (Ctrl+F) és a nyomtatáshoz **PDF megnyitása** gombbal.

> **A nevekről.** Ebben a kézikönyvben a parancsok úgy szerepelnek, ahogy magyarul megjelennek: *Menü › Almenü › Menüpont*. Más nyelven a nevek változnak, de a helyük ugyanaz marad. Az 1.11.0 óta minden nézetben egyetlen menü van, a **☰** (**Ctrl+Shift+M**-mel is): a *Fájl › …* jelentése *☰ › Fájl › …*.

# Újdonságok az 1.19.0-s verzióban

## Dekódolás

- **MSK144:** az MSHV dekódere most MSK144-ben is dolgozik, a WSJT-X-é mellett. További újdonság: segítség a két ismert hívójelből («a2» jel), a gyenge jel keresése az erős alatt, és mélyebb hibajavítás. Mindez hozzáadódik ahhoz, amit a program eddig is dekódolt.
- **FSK441:** egy teljes «(N)» sor a két helyes hívójellel továbbviszi a QSO-t. A semmi felismerhetőt nem tartalmazó sorok szürkék. A **Nem olvasott: N** megőrzi az utolsó 20 el nem olvasott pinget: egy kattintással újra próbálhatod.
- **FT8, több gyenge jel:** több menet a késői fázisban, a nehezebbek csak gyors PC-ken. A határeset jelek szürkék, «?» jellel: nem indítanak automatikus választ, és nem mennek a PSK Reporterre.
- **FT8, a WSJT-X-ével egyező dB:** az erős állomásoknak küldött riportok magasabbak, mint korábban.
- **FT4:** eggyel több menet a gyenge jelekhez, és kevesebb munka a PC-nek. Az érzékeny motor mindig be van kapcsolva, nincs mit választani.
- **QO-100 és műholdak:** bekapcsolt **Drift helyreállítás** mellett a program 144 MHz-től felfelé visszanyeri a frekvenciában elcsúszó FT8 jeleket. Alapból kikapcsolva, csak gyors PC-khez.
- **Q65:** látszik, hány periódus átlagolódik. EME-ben figyelmeztetés jön 10, 3 és 1 perccel a közös Hold-ablak vége előtt.
- **Mennyire biztos egy sor:** vidd az egeret egy FT8 vagy FT4 sor fölé, és a buboréksúgó kiírja: «biztos», «jó» vagy «határeset».

## Az adás biztonsága

- **PTT-őr** (Windows): egy kis külön program elengedi a PTT-t, ha az NBMODES összeomlik vagy erőszakkal bezárják.
- **TX operátor nélkül:** az általad választott számú perc után leáll. Alapból kikapcsolva, a Beállítások › Általános lapon.
- **Nem újrainduló dekóder:** az NBMODES nyitva marad, leállítja a TX-et, és 5, 15, majd 60 másodperc múlva újra próbálkozik. MSK144-ben tovább adhatsz.
- A **Multi Answer** mindig ki van kapcsolva, amikor az NBMODES elindul.
- **Bezárás QSO közben:** választhatod a **Bezárás a QSO végén** lehetőséget.
- **Hound:** a hívás percei a Beállításokban adhatók meg.

## Ablakok

- **Mindig látható menü** (IK0NHT, Pierluigi): az a jelölőnégyzet, amely elrejtette, megszűnt.
- **A már dolgozott állomások minden üzenetben áthúzva** (IZ8EDJ, Oreste), nem csak CQ-ban és 73-ban.
- **«Hív téged» figyelmeztetés** (IZ0BTV, Simone): a «CQ: nincs» beállításnál a képernyőn marad, amíg valaki hív. Ha több figyelmeztetés van, felváltva látszanak.
- **Két nagy kontrasztú téma**, fekete és fehér, és jobban olvasható sötét témák.
- **A Ctrl és az egérgörgő** a dekódolások méretét változtatja. A váltakozó sorárnyékolás a Nézet menüben van.
- **Kettős vétel** (IK0NHT): az «[S]» azokat a sorokat jelöli, amelyeket csak az SDR hallott. A szélessávú vétel a 160 és a 80 méterre is kiterjed.

## Napló, hálózat és fájlok

- **eQSL, QRZ és Club Log:** hálózat nélkül a QSO-k várnak, majd maguktól elmennek. A Napló ablakban az **El nem küldött** megmondja, melyek hiányoznak és miért. Javítás után az NBMODES megkérdezi, újraküldje-e a QSO-t.
- **Az eQSL jelszó** a rendszer kulcstartójában van, már nem olvasható szövegként. Ha visszatérsz egy régebbi verzióra, újra be kell írnod.
- **USA-államok sávonként:** táblázat a dolgozott és a visszaigazolt államokról, a Napló ablak menüjében.
- **A JTAlert és a GridTracker** a szűrők által elrejtett sorokat is megkapja. Más program már nem tudja bezárni az NBMODES-t.
- **KiwiSDR:** amit hall, az már nem megy a PSK Reporterre és a LiveCQ-ra.
- **Mentett WAV fájlok:** legfeljebb 5 GB, vagy az általad választott méret. Első alkalommal három nappal a törlés előtt figyelmeztetés jön.
- **Az utolsó 10 perc hangja** újra dekódolható. Alapból kikapcsolva.
- **Sérült beállítások:** az NBMODES magától visszaállítja egy korábbi nap másolatát, és szól róla.
- **A WSJT-X konfigurációi** teljes profilként importálhatók.

## Könnyedebb

- Az MSHV motorjai 71-78 MB-tal kevesebb memóriát foglalnak, és a program naplója sokkal ritkábban íródik a lemezre.

Ezeket a funkciókat PC-n teszteltük, adásban még nem. Ha használod őket, kérjük, írd meg, hogyan sikerült.

# Újdonságok az 1.18.0-s verzióban

## QSO-k és dekódolás

- **Multi Answer, kikapcsolva maradó TX** (IZ0BTV, Simone): az NBMODES most magától visszatér a CQ-hoz, akkor is, ha a másik állomás nem veszi az RR73-adat, és megismétli a riportot. A napló leírja, miért kapcsolt ki a TX. Az RR73 azonnal újra kimegy, kikapcsolt «CQ:» mellett is.
- **Multi Answer több slottal** (IW0QOX, Andrea): azok az állomások, amelyek már lezárták a QSO-t, 73-at kapnak, nem újabb RR73-at.
- **Kétes lokátor:** FT8 és FT4 módban egy «⚠» jel mutatja azt a lokátort, amely messze van a hívójel országától. A sor megmarad, de nem számít új négyzetnek.
- **Hívójel és lokátor CQ nélkül** (IZ7NLJ, Fabio): az «IZ0DZX JN61» már nem Japánként jelenik meg; az ország a hívójelé.
- **Dupla kattintás egy összetett hívójel 73-jára** (IZ7NLJ): egy «IU5SEY/7 \<E21EIC\> 73» sornál most az E21EIC-et hívja. Korábban az előző DX maradt, és az kapta a 73-at.
- **MSK144:** még egy próbálkozás azoknál a pingeknél, ahol a jel fázisa elmozdul. A korábbi dekódert egészíti ki, anélkül hogy megváltoztatná.
- **FSK441, második dekóder (N):** most alapból bekapcsolva, és egyszer a frissítőknél is bekapcsol. Ha kikapcsolod, kikapcsolva marad.
- **FT8, kevesebb hibás riport:** eltűntek azok, amelyeket a dekóder az előző periódusból hozott át.
- **Hound figyelmeztetés:** üzenet szól, ha a Hound vagy a SuperHound be van kapcsolva a szokásos FT8 hívófrekvencián.

## Ablakok

- **Jobban alkalmazkodó ablakok:** azonos méretnél mindig ugyanaz a kinézet, és a gombok összébb húzódnak, ahelyett hogy kilógnának a szélen.
- **Ugyanazok a parancsok minden nézetben.** Az egyetlen üzemmódhoz tartozók csak abban az üzemmódban látszanak.
- **QSO- és négyzetszámláló** a használt üzemmódhoz.
- **A Log ablak dátum és idő szerint rendezve** (IC8FAX).
- **Szín minden sorban** (IK3BNO, Emiliano): alapból bekapcsolva, és egyszer a frissítőknél is.
- **Vízesés felül lévő skálával** (IC8AIK, Mario): választható, a spektrum vonalak és idő gombjában.
- **Sötét témák:** a «már dolgozott» zöldje sötétebb, a szöveg olvasható.
- **Kisebb hívójelek a < > között** (IZ7NLJ): választható a Nézet menüben, alapból kikapcsolva. A hosszú sorok kevesebb helyet foglalnak, és az ország jobban olvasható.
- **Frekvenciák listája** (IZ7NLJ): a Beállítások › Általános lapon megadhatod a betűtípusát és az igazítását. A Frekvenciák lapon három belső fül, valamint Sáv és Mód szűrő van, és 1024x768-on is olvasható.
- **JTDX nézet** (IZ7NLJ): a két dekódolási ablak közötti elválasztó tovább húzható jobbra.

## Rádió és SDR

- **Kattintás az üzemmódra** (IK0NHT, Pierluigi): visszaállítja a rádiót adat üzemmódba, ha egy másik program LSB-ben vagy CW-ben hagyta.
- **IC-7610 SDR-ként** (IK0XBX): egyetlen bejegyzés, az «IC-7610 (automatikus)», magától megtalálja a megfelelő utat.
- **KiwiSDR és hálózati SDR-ek:** illeszd be a weboldal címét; a legutóbb használt és a kedvenc vevők megmaradnak.
- **MAP65 és QMAP több vevővel:** RTL-SDR, Airspy, HackRF, SoapySDR és HPSDR, két antennával is. A Linrad a korábbiak szerint működik. Akkor is követik a rádiót, ha az SDR annak KF kimenetén van.
- **Széles sáv füleken** (IK0NHT): HF és 50 MHz, VHF transzverterrel, MAP65 és QMAP, mindegyik a saját csatornáival.
- **MSKMAP, kísérleti:** külön program, amely az SDR teljes szélességében dekódolja az MSK144-et. Kattints duplán egy állomásra, és az NBMODES odahangol, a hívójelet kitöltve; a TX-et te kapcsolod be.
- **Profilok** (DK5EW): a hívójel és a lokátor már ki van töltve, és egy gomb elkészíti a profilt egy másik rádióhoz. Az **Átalakítás egy rádió profiljává…** saját rádiót és hangot ad annak a profilnak, amely csak a hívójelet cserélte.

## Hálózat és napló

- **N6NU LiveCQ-ja:** elküldheted a saját dekódolásaidat, és olvashatod másokét. Alapból kikapcsolva.
- **DX cluster** (IC8FAX): választható betűtípus, beállítások ugyanabban az ablakban, minden QSO automatikus spotja (alapból kikapcsolva).
- **LoTW** (DD0VF, Steffen): tetszőleges záródátum, és a lehetőségek a Szűrőkből is megnyílnak.
- **QRZ és Club Log** (IU8MHG, Gianni): a kulccsal együtt másolt szóközök törlődnek, és a kulcs a menüből újra beírható.
- **QSO-k importálása Log4OM-ból és CQRLOG-ból:** a frekvencia, a nap és az idő helyes. Ha már importáltál CQRLOG-ból vagy más SQLite naplóból, az új importálás előtt töröld azokat a QSO-kat, különben kétszer szerepelnek.
- **Pontosabb USA-állam:** ha egy négyzet több államra is kiterjed, a program a CALL3 lokátorát használja, és az állam a naplóba is bekerül. A **Hiányzó USA-államok kitöltése…** a Napló ablak menüjében kiegészíti a régi QSO-kat: előbb megmutatja a számokat, és rákérdez.
- **Mentett WAV fájlok** akár csak **1 napig** is: Fájl › Mentés › Mentett WAV fájlok megtartása.

## Könnyedebb

- A CALL3.TXT óránkénti mentése kb. 3,5 másodpercről 0,3 másodpercre csökkent. A parancspanelt a program már nem méri újra a TX minden elején és végén. Az FT8-on és FT4-en kívül kb. 50 MB szabadul fel.

Ezeket a funkciókat PC-n teszteltük, adásban még nem. Ha használod őket, kérjük, írd meg, hogyan sikerült.

# Újdonságok az 1.11.0-s verzióban

Az 1.11.0 rendet tesz a kezelőfelületen (egyetlen ☰ menü minden nézetben, minden nézetben ugyanazok a parancsok, buboréksúgók a menükben), átveszi a JTDX-ből a kiemelést és a beállítások sokkal teljesebb importálását, biztonságossá teszi az automatikus frissítéseket és a mentett fájlok takarítását, és hozzáadja a rotort a forró pontokon, a KiwiSDR-t és a SpyServert, valamint szöveges ablakokat a clusterhez és a repülőgépekhez. Ahol egy új funkció ki van kapcsolva, a dekódolások, a fájlok és a képernyő ugyanolyanok maradnak, mint korábban.

## Hogyan válts az 1.11.0-ra (ezt olvasd el először)

- **Ha az 1.9.0-s vagy az 1.10.0-s verzió van fent, az 1.19.0-t egyszer kézzel kell telepítened.** Ezek a verziók nem látják az új frissítési csomagot (`.nbmpkg2`). Töltsd le a telepítőt az NBMODES-IC8TEM GitHubos kiadási oldaláról: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) 64 bites Windowshoz, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) 32 bites Windowshoz, ugyanazt a típust, amelyik eddig is volt. Telepítsd a régi verzió fölé: a beállítások és a napló megmaradnak.
- **Ezután a frissítések automatikusak, megerősítéssel**: az NBMODES magától letölti és ellenőrzi az új verziót, majd megkérdezi: «**Install now?**» (Telepítsem most?), és csak akkor telepít, amikor az állomás tétlen (lásd az «Automatikus frissítések» részt az **Ellenőrző eszközök** fejezetben).
- Az új csomagnév a 32 bites verzió használóit védi: korábban megtörténhetett, hogy a 64 bites csomagot kapták meg, és az NBMODES többé nem indult el.

## Egyetlen ☰ menü és buboréksúgók a menükben

- **Egyetlen menü minden nézetben.** A normál és a JTDX nézetben a felső kék sávban csak a **☰ Menü** van (a Fájl, Nézet, Dekódolás… szavak már nincsenek ott); a kompakt és az MSHV nézetben a szokásos **☰** gomb van. A **Ctrl+Shift+M** minden nézetben megnyitja. Legfelül az **Automation** (Automatizálás) áll (Multi Answer, Vadászat W&P+, Wait and Pounce, Válasz CQ-ra, DXpedition (Fox/Hound), Lokátorok és DXCC); alatta, mint eddig, a Fájl, Nézet, Dekódolás, Kiegészítők, Eszközök, Profilok és Súgó. Az Automation menüpontjai a Kiegészítők alatt is megmaradnak. Ebben a kézikönyvben a «Fájl › …» jelentése «☰ › Fájl › …». A gyorsbillentyűk nem változnak.
- **Menu tooltips** (buboréksúgók a menükben): ha az egeret egy menüpont fölött megállítod, látod, mit csinál, adásba kapcsol-e, és miért szürke. A **☰ › Nézet › Menu tooltips** menüponttal kapcsolhatod ki (alapból be van kapcsolva).
- A lapokkal ellátott ablakokban a lapok neve már nem csonkul.

## A nézetek: mindenhol ugyanazok a parancsok

- **Egy parancs minden nézetben ugyanaz**: az Auto-Vál., a Csak CQ, az F Tol, a «Tx CQ» és a Tx frekv.marad (a JTDX nézetben a neve **Tx/Rx Split**) minden nézetben ugyanúgy működik, és a másolatok szürkék, ha a valódi parancs szürke. Ha egy nézet nem mutat egy bekapcsolt parancsot, ezt kiírja: «**⚠ Active, not shown here: …**» (aktív, de itt nem látható).
- **Profil, Üzemmód és Sáv a kék sávban**: a **profilválasztó** (a profil neve, «+» jellel új profilhoz) a felső kék sávban van, közvetlenül a cím után és a ☰ Menü előtt. Ha a kék sáv túl keskeny (kb. 900 pixelnél keskenyebb ablak), a profilválasztó helyett alul egy gomb jelenik meg a profil nevével; a kompakt és az MSHV nézetben ez a gomb az alsó sávban van. Az Üzemmód és Sáv sorok elrejthetők a **Nézet › Show the Mode and Band rows** (az Üzemmód és Sáv sorok megjelenítése) menüponttal vagy a **Beállítások › Egyebek › Mode and Band rows:** (Üzemmód és Sáv sorok) beállítással (Automatikus / **Always shown** (mindig látható) / **Always hidden** (mindig rejtett)). **Automatikus** esetén (alapértelmezés) el vannak rejtve, ha az ablak 1100 pixelnél keskenyebb; ilyenkor a kék sávban megjelennek az **Üzemmód** és **Sáv** legördülő listák, ugyanazokkal az üzemmódokkal és sávokkal, mint a gombok.
- **Normál nézet kis ablakban**: kb. 1440×900 alatt az Állapot oszlop egy **Állapot** gombbá csukódik össze; 1100 pixel alatt a dekódolási ablakok szélesebbek lesznek.
- **Kompakt nézet**: kikapcsolt Multi Answer mellett ott van a **Commands** (Parancsok) doboz a kártya parancsaival, a gombok alatt pedig mindig a **Vol RX**, a **Vol TX** és a **Tx frekv.marad**.
- **JTDX nézet**: a dekódolások és a jobb oldali rész közötti elválasztó mozgatható, és a helyzete megmarad; a Fox kártya 1024×768-on is teljes egészében látszik.
- **JTDX nézet három oszloppal**: 15 hüvelykes képernyőkön (1366×768, 1280×720) a Sávaktivitás, az RX frekvencia és a parancsok egymás mellett vannak. A **JTDX view, two columns** (JTDX nézet, két oszlop) a második lehetőség a **☰ › Nézet › A főablak elrendezése** alatt: a dekódolások teljes szélességben egymás mellett, a parancsok alattuk egy sávban. 1366 pixelig a Multi Answer kártya tömörebb.
- **Teljes méretű ablak az első indításkor**: első alkalommal a főablak teljes képernyőre nagyítva nyílik meg; utána úgy nyílik meg, ahogy bezártad.
- **MSHV nézet**: ha kevés a hely, először a spektrum enged, így a dekódolások és a parancsok teljesek maradnak; MSK144-re váltva a parancsok már nem ugranak el a helyükről.
- **Keskenyebb spektrum**: 4:3-as monitorokon a vízesés 1024 pixelen 0–3000 Hz-ig szűkülhet, a fejléc több sorba tördelődik, és van **Scale** (Skála) mező, mint a JTDX-ben.
- **Hangspektrum 0-tól 3000 Hz-ig** alapértelmezésben: első megnyitáskor a spektrum 0–3000 Hz-et mutat, és a **Kezdő** mező mindig látható marad a fejlécben. A **dekódolás** viszont mindig legalább 4000 Hz-ig ér: a 3000 Hz feletti jeleket akkor is dekódolja, ha a spektrumon nem látod őket.
- **MS kijelző külön ablakban**, egyharmaddal kisebb, ugyanakkora betűmérettel.
- **Görgő csak kattintás után**: a Vol RX, a Vol TX, az AGC és a teljesítmény csak a csúszkára kattintás után változik az egér görgőjével, így nem állítod el őket véletlenül, amikor az egér áthalad fölöttük.

Lásd **A főablak** fejezetet.

## Fox, Hound, SuperFox és SuperHound minden nézetben

**DXpedition (Fox/Hound)** (DXpedíció) almenü a **☰ › Automation** és a **☰ › Dekódolás › Üzemmód** alatt, egyetlen bejelölt választással (Ki, Hound, SuperHound, Fox, SuperFox), valamint «Automatikus Hound, ha Fox hallható» és «SuperFox felismerése normál FT8-ban»; egy piros gomb mutatja az állapotot. Fox vagy SuperFox esetén a Multi Answer kikapcsol, és a normál FT8-cal visszajön. Ha elhagyod az FT8-at, a Fox és a Hound magától kikapcsol, a TX engedélyezésével együtt.

## Szűrők, Bypass, kiemelés és piros sorok

- **Bypass gomb** a Sávaktivitás fejlécében, minden nézetben: egy pillanatra mindent megmutat; soha nincs bekapcsolva együtt a Szűrőkkel és a CQ/73-mal.
- **Ugyanaz a vételi blokk minden nézetben**: Mélység, NB2, ZAP, AGCc, Szűrők, Bypass, CQ/73 és **More…** (Továbbiak…), a **☰ › Dekódolás** menü pedig ugyanazokba a csoportokba rendezve: **Signal cleaning** (jeltisztítás), **Lines to show** (megjelenítendő sorok), Meteor scatter. Egyetlen beállítás sem tűnt el.
- **Highlight callsigns, grids and countries** (hívójelek, lokátorok és országok kiemelése), mint a JTDX-ben: a keresett sorok dőlt nagybetűkkel, a választott színben jelennek meg, és semmi sem rejtődik el. A JTDX nézetben a «hívójelek / lokátorok / országok» három sora most kiemel, nem elrejt.
- **Aki téged hív, mindig piros**: piros háttér és fekete szöveg minden nézetben és ablakban.
- **Hosszkorlát nélküli szűrőmezők**, és a DXCC szűrőkben a rövid országnév is működik («Germany»).
- A «Csak CQ/73» az SWL nézetben és a megerősített AP sorokon is szűr.

Lásd a **Színek, értesítések és szűrők** fejezetet.

## Teljesebb importálás a JTDX-ből

A **☰ › Fájl › Beállítások importálása WSJT-X / JTDX / MSHV programból…** most a JTDX-ből átveszi a két színkészletet (világos és sötét), az üzenetszűrőket, a keresettek listáit, a riasztásokat és a legfeljebb 8 karakteres lokátort; TCI hang esetén a TCI-n keresztüli TX hangot is bekapcsolja. Átveszi a keresett országokat is (a WAE entitásokkal együtt), a JTDX szűrőit, amelyek hívójeleket vagy országokat rejtenek el (ha a JTDX-ben be voltak kapcsolva), a **Hide partially transmitted messages** (részben elküldött üzenetek elrejtése) beállítást és az FT8 menetek számát. Jelszavakat és tokeneket soha nem vesz át. Lásd a **Telepítés és első indítás** fejezetet.

## Dekódolás

- **Összetett hívójelek**: a többszálú FT8 dekóder egy plusz memóriája, alapból bekapcsolva, több összetett vagy «< >» közötti hívójeles sort talál.
- **JTDX rc9 front end** és **WSJT-X b8 in addition**: az FT8 dekóder két kísérleti beállítása, alapból kikapcsolva.
- **MSK144**: egy pinget csak egyszer dekódol, nincsenek dupla sorok.
- **Lokátorkeresés** (Keresés gomb, Ctrl+L, dupla kattintás) a CALL3.TXT egymillió során túl is: korábban az OM6KDD utáni hívójeleket nem találta meg.
- **Dekódolás legalább 4000 Hz-ig**: a késői fázis és a második SDR csatorna is, amely korábban 3200 Hz-nél megállt.
- **A Tx CQ azonnal szürke**, amikor a hívójel összetetté válik, a Beállítások bezárásakor és alprofil-váltáskor is; a CQ frekvencia csak bekapcsolt **Tx CQ** mellett írható be.
- **Két nyitott NBMODES**: a késői fázis dekódolásai már nem keverednek a két példány között.

## Rádió és CAT

- **TX a DX frekvenciáján**: az új **Allow TX on the same frequency as the DX** (adás engedélyezése a DX-szel azonos frekvencián) jelölőnégyzet (*Beállítások › Általános*, **Viselkedés** csoport) **alapból be van kapcsolva**, frissítés után is. FT8-ban és FT4-ben megszűnt a WSJT-X QRM elleni leállítása: ha a DX-et a saját frekvenciáján hívod, és ő másnak válaszol, a TX folytatódik. A leállítás megmarad Fox/Hound módban, versenyekben, a Vadászat W&P+-szal és a Multi Answerrel. Ha a WSJT-X és a JTDX viselkedését szeretnéd, vedd ki a pipát. IK0NHT kérésére.
- **A rádió be- és kikapcsolása** a programból, mint a JTDX-ben: **☰ › Eszközök › Radio power** (a rádió tápellátása), és két jelölőnégyzet a **Beállítások › Rádió** alatt.
- **«Szimulál» split**: egy más használatból ott maradt VFO B már nem válik adási frekvenciává; az adási frekvenciát a PTT előtt ellenőrzi.
- **CAT nélkül** a program az utoljára használt frekvenciáról indul újra.
- **ALC**: a Vol TX korlátja rögzített marad, és már nem csökken azoknál a rádióknál, amelyek az ALC-t csak 0 vagy 100%-ként küldik.
- **Dupla kattintás egy spotra bekapcsolt TX engedélyezése mellett**: a sáv megváltozik, és a TX engedélyezése kikapcsol, így a régi üzenet nem megy ki az új sávon.
- Linuxon a hangkártya legördülő listája normál lista görgetősávval.
- **TCI-s rádiók**: ha az SDR program (ExpertSDR, Thetis…) nyitott kapcsolat mellett nem válaszol többé, vagy nem érkezik RX hang, az NBMODES ezt észreveszi, kiírja az állapotsorba, és 5 másodpercenként magától újracsatlakozik; amíg a kapcsolat vissza nem áll, nem ad.
- **Második NBMODES ugyanazon a rádión**: ha egy másik NBMODES már vezérli ugyanazt a rádiót (ugyanaz a COM port vagy ugyanaz a TCI), a második példány **CAT nélkül, csak vételre** indul: veszi a hangot, nem vezérli a rádiót, és nem ad. A beállítások nem változnak.
- **A meghajtóban elakadt CAT**: ha a rádió 45 másodpercig nem válaszol, egy figyelmeztetés elmondja, mit tegyél (húzd ki néhány másodpercre az USB-kábelt); az NBMODES magától újracsatlakozik. A piros mezőben a **Részletek** hivatkozás mutatja az utolsó Hamlib üzeneteket, a Hamlib hibáját pedig egyetlen mondatban írja ki.
- **Indításkor elakadt példány**: ha az NBMODES egy példánya bezáráskor elakadt, indításkor bezárhatod, és normálisan indíthatsz.
- **Magától javított óra**: ha a PC órája siet vagy késik, az NBMODES az NTP kiszolgálóval (vagy ha egyik kiszolgáló sem válaszol, a dekódolások átlagos DT-jével) méri, és vételhez és adáshoz legfeljebb 3 másodpercet javít, a Windows órájához nem nyúlva. Lásd az «Óra és periódus» részt **A főablak** fejezetben.

## Napló

- Minden naplózott QSO után az állapotsor kiírja, hogy a QSO bekerült a naplóba (hívójel, sáv és üzemmód).
- A napló RX frekvenciáját az RX hanggal számolja, és a QSO naplózási ablakában van **TX Frequency** mező: PA1HD ötletei a QO-100-hoz.
- A naplóablak minden QSO után frissül.

## SDR, szélessávú vétel, cluster és repülőgépek

- **KiwiSDR** (I/Q és hang) és **SpyServer**: hálózati vevők, csak vételre.
- **DX alerts** (DX riasztások) lap a HF szélessávú vételben: minden hívandó DX-nek egy sor, azokkal a sávokkal és üzemmódokkal, ahol hallható.
- **Kettős vétel SDR + rádió** helyes számlálókkal és fékkel a távoli vevőkhöz.
- **A programmal azonos architektúrájú ExtIO**: a 64 bites NBMODES (x64) 64 bites ExtIO DLL-eket tölt be, a 32 bites NBMODES (x86) 32 biteseket (ilyen szinte az összes, amit a HDSDR-hez készítettek). Rossz architektúrájú DLL esetén világos üzenet jelenik meg: telepítsd a DLL-lel azonos architektúrájú NBMODES-t.
- **Telnet cluster** ablak a kiszolgáló szövegével, és **Aircraft data** (repülőgépadatok) ablak minden adatcserével az airplanes.live, a VHF e Superiori és az OpenSky felé.
- A második csatorna és a széles csatornák külön szálon futnak: négy vagy több csatornánál kb. negyedével kevesebb CPU.

## A rotor és a «Station» ablak

- **☰ › Eszközök › Station (rotator, power, SWR)…** (állomás: rotor, teljesítmény, SWR): a rotor (Turn, Stop, To DX, Long path) és a rádió teljesítménymérője egy ablakban.
- **Rotor a forró pontokra (HOT A/B)** a meteorszórásos üzemmódokban, a sked elején választott oldallal.

## Makrók, mint az MSHV-ben

A Tx1–Tx7 makrók az MSHV mintájára, MSK144-hez, FT8-hoz, FT4-hez, Q65-höz és JT65-höz is, a Beállítások **Tx Makrók** lapján vannak; a **☰ › Eszközök › MS macros (as MSHV)…** (MS makrók, mint az MSHV-ben) megnyitja ezt a lapot. Az alapértelmezett makrók ugyanazokat az üzeneteket adják, mint korábban.

## Memória kevés RAM-mal

- **Vízesés és grafikus kártya**: egyes grafikus kártyákkal a GPU által rajzolt vízesés egyre több memóriát foglalt. Most az NBMODES ezt észreveszi, a rajzolást a processzorra helyezi át, és ezt az állapotsorban jelzi. A **☰ › Nézet › Megjelenés › Vízesés és spektrum rajzolása › Automatikus (GPU, ha alkalmas)** beállítással 7 nap múlva újra megpróbálja a GPU-t; a **Mindig a GPU-val** beállítással a GPU-n marad.
- **A panelek előzményei**: 4 GB vagy kevesebb RAM-mal rendelkező PC-ken a dekódolási panelek az utolsó 1000 sort őrzik meg (az 1.13-ig 2000; a 32 bites verzióban 4 GB-nál több RAM-mal 2000), így hosszú munkamenetekben sem nő a memória.
- **Gyorsabb CALL3.TXT**: a másodperc töredéke alatt beolvassa, a késői fázis nem tart belőle második példányt a memóriában, és a fájlt legfeljebb óránként egyszer és bezáráskor menti.

## Bezárás, lefagyások és naplók

- **Nincs több lefagyás bezáráskor**: a rádióra legfeljebb 10 másodpercig vár, a CALL3.TXT-t a háttérben írja; az NBMODES akkor is bezáródik, ha a rádió vagy egy kapcsolat nem válaszol.
- **Figyelmeztetés lefagyáskor**: ha az NBMODES 60 másodpercig lefagyva marad, egy «NBMODES is not responding» (az NBMODES nem válaszol) ablak jelzi ezt, és az Asztalon elkészít egy támogatási zip fájlt, amelyet elküldhetsz IC8TEM-nek. Választhatsz: **Wait** (Várakozás) vagy **Bezárás**.
- **«Preparing the callsign list…»** (a hívójellista előkészítése…): ez a sor jelenik meg az állapotsorban, amíg az NBMODES újra beolvassa a hívójellistát, így nem tűnik lefagyottnak.
- **Részletes naplók**: az utolsó 30 nap marad meg, a régebbiek maguktól törlődnek.

## Biztonságosabb frissítések és mentett fájlok

- **Frissítések megerősítéssel**: csak hivatalos verziók, nem kell tokent létrehozni, adás közben soha, egyetlen letöltött példány, biztonsági másolat telepítés előtt, és visszatérés az előző verzióra, ha valami rosszul sül el.
- **A mentett fájlok takarítása**: a «Mentett fájlok törlése 30 nap után» és a «Mentett WAV fájlok megtartása» csak azokat a fájlokat törli, amelyeknek a nevét a program adta; korábban az első a mappában minden régi fájlt törölt.
- **Frissítés-ellenőrzés legfeljebb naponta egyszer**: az NBMODES nem kérdezi a GitHubot minden indításkor; az **Ellenőrzés most** mindig azonnal ellenőriz.
- **Kezdőképernyő**: ha bejelölted a **Do not show this again** (ne mutassa többé) négyzetet, minden új verzióval egyszer újra megjelenik; a négyzet most mindig fogadja a kattintást.

## Az 1.11.0 utolsó kiegészítései

- **Azokon a PC-ken, amelyek nem bírják** (490. tétel): az első dekódolás 4000 helyett 3000 Hz-ig megy, aztán a ciklusokat és az érzékenységet csökkenti; ha a PC-nek újra van tartaléka, magától visszatér 4000 Hz-re. Lásd a **Dekódolás** fejezet «Lassú PC-k» részét.
- **JTDX nézet** (500. tétel): a **Keresés** és a **Hozzáad** gomb mellett kiolvasod a DX azimutját és távolságát (**Az** és **km**; az MS üzemmódokban a **HOT** és az **El** is), mint a JTDX-ben. A Tx1–Tx6 gombok keskeny ablakban is olvashatók, a különálló **Állapot és dekódolás** ablak pedig a főablak mellett nyílik meg.
- **Kompakt nézet: «Ki vesz engem»** (503. tétel): kikapcsolt Multi Answer mellett a kártyája a **Ki vesz engem** feliratot mutatja: a PSK Reporter szerint a legutóbbi állomások, amelyek vettek téged (hívójel, dB, távolság, hány perce); a «recent/far» (friss/távoli) a sorrendet váltja, a ⧉ megnyitja a teljes listát, amely az **Ablakok › Engem vevő állomások (PSK Reporter)** alatt is megvan.
- **Nincs több piros és kék kiemelés** (502. tétel): a WSJT-X Improvedből örökölt piros (a DX hívójele) és kék (a DX lokátora) kiemelés minden nézetből eltűnt; a két jelölőnégyzet is kikerült a Beállításokból.
- **Multi Answer** (499. tétel): a várólistáról kivett állomást, amely sosem válaszol, 3 hívás után elhagyja; amelyik már válaszolt, arra a «Próbálkozások slotonként, mielőtt elhagyja» érvényes. Ha újra hív, visszakerül a várólistára. Ha a sávot a rádió tekerőgombjával váltod, a Multi Answer és a Vadászat W&P+ leáll.
- **FT-847** (504. tétel): jelöld be a **PWR és SWR kiolvasása és megjelenítése** jelölőnégyzetet (Beállítások › Rádió), a rádión pedig állítsd a METER gombot PO-ra: adáskor az NBMODES a teljesítményt úgy mutatja, mint a JTDX (tájékoztató wattok). Az FT-847 teljesítménye CAT-on nem állítható: a **Teljesítmény** csúszka helyett a «Teljesítmény: a rádión» szöveg áll.
- **CAT port** (499. tétel): ha a CAT COM portja eltűnik, magától újracsatlakozik, amint visszatér (az adás kikapcsolva marad). A rádió hibás üzemmódját az NBMODES kijavítja (497. tétel). A **CAT ellenőrzése** a csak hallgató másolatban piros marad («A rádió már használatban van») (491. tétel).
- **Súgó és első indítás** (491. tétel): **Súgó › Kezdőképernyő ismételt megjelenítése**; egy új verzió első indításakor megjelenik egy kis ablak az újdonságokkal és a **Kézikönyv megnyitása** gombbal, csak egyszer; a második MS kijelzőnek saját beállításai vannak; a JTDX-importálás a rádió be- és kikapcsolását (RigPower) is átveszi; a támogatási zip neve `NBMODES-support-…zip`.
- **Elakadás adás közben** (494. tétel): ha az NBMODES adás közben 15 másodpercnél tovább elakad, magától elengedi a PTT-t és a hangot, és kikapcsolja a TX engedélyezése jelölőnégyzetet: az adás addig nem indul újra, amíg újra be nem kapcsolod.
- **Lemez** (494. tétel): a részletes naplók együtt sem haladják meg a 200 MB-ot; ha 500 MB-nál kevesebb a szabad hely a lemezen, az NBMODES törli az egy napnál régebbi mentett WAV fájlokat (az utolsó nap fájljait soha).
- **Hang és készenlét** (495. tétel): leállt hang: figyelmeztetés 5 s után és új próbálkozás; készenlét után kikapcsolja a TX engedélyezését, és újracsatlakoztatja a rádiót és a hangot (az óra javítása nem készenlét); már foglalt UDP port: egy ablak új portokat ajánl, vagy másokat keres.
- **Önjavítás** (496. tétel): a bezáródó dekódoló magától újraindul; zárolt ADIF napló: tartalékfájl és új próbálkozás; a képernyőn kívülre került ablakok visszajönnek a képernyőre. Ha a víruskereső karanténba teszi a dekódolót vagy valamelyik DLL-jét, az NBMODES nem záródik be: a figyelmeztetés megmondja, melyik fájl hiányzik és hogyan állítható vissza (vagy telepítsd újra), az **Újra** gombbal; amíg hiányzik, egy rögzített piros szöveg emlékeztet rá, és a rákattintás újra megnyitja a figyelmeztetést.
- **Memória, ALL.TXT, duplikátumok, .ini** (497. és 499. tétel): a kevés memóriájú 32 bites változat felszabadít valamennyit, és egyszer figyelmeztet; az ALL.TXT havonta egy fájl; a dupla QSO-t mégis naplózza, figyelmeztetéssel; a sérült beállítás-.ini fájlt a biztonsági másolat magától cseréli ki.
- **Tesztek (`--test-mode`)** (492. tétel): az NBMODES semmit sem tölt le az internetről (CALL3, LoTW, cty.dat, Hamlib, minták, DXpedíciós naptár). A megtanult lokátorok a `CALL3-in-attesa.txt` fájlba kerülnek, bezáráskor pedig a CALL3.TXT-be; a végén duplikált blokkokat tartalmazó CALL3.TXT bejegyzések elvesztése nélkül magától megtisztul; a kézi, rögzített és cluster-bejegyzések már nem változnak a spotokkal.

### A JTAlert használata az NBMODES-IC8TEM-mel

A JTAlert még nem ismeri név szerint az NBMODES-IC8TEM-et: induláskor a WSJT-X-et (`wsjtx.exe`) keresi, és annak beállításaiból veszi az UDP portot. Ezért egyszer indítsd el a WSJT-X-et, az NBMODES előtt.

1. A WSJT-X-ben, Settings › Reporting, jegyezd fel az «UDP Server» címét és portját (általában `127.0.0.1` és `2237`); az «Accept UDP requests» maradjon bekapcsolva.
2. Az NBMODES-ben, ugyanezen a lapon (Beállítások › Jelentés): **ugyanaz a cím és ugyanaz a port**, az «UDP kérések elfogadása» bekapcsolva és az «Azonosítás WSJT-X-ként UDP-n» bekapcsolva. Zárd be az NBMODES-et.
3. Indítsd el a WSJT-X-et, utána a JTAlertet; várd meg, amíg csatlakozik.
4. Zárd be a WSJT-X-et; **a JTAlert maradjon futva**.
5. Nyisd meg az NBMODES-et: néhány másodperc múlva a JTAlert megkapja a dekódolásokat, a riasztásokat és a naplózott QSO-kat, a JTAlertben egy hívójelre kattintva pedig az NBMODES-ben válaszolsz neki.

Soha ne futtasd együtt a WSJT-X-et és az NBMODES-et ugyanazon az UDP porton vagy ugyanazzal a rádióval. A portnak mindkét programban ugyanannak kell lennie, a JTAlert pedig csak induláskor olvassa be: ha megváltoztatod, zárj be mindent, és indítsd újra. Ha újraindítod a JTAlertet, ismételd meg a 3-5. lépést. Az «Azonosítás WSJT-X-ként UDP-n» maradjon bekapcsolva. A `--rig-name` használatakor mindkettőnél ugyanazt a nevet add meg. A JTAlert 2.100 és újabb verziói nem futnak Windows 7-en és 8-on.

## Köszönet

Köszönet az **NB2** szűrők (NR0V, LZ2HV, DL2FW) és a **ZAP** (K1JT és a WSJT Development Group) ötleteinek szerzőinek, PA1HD-nak a QO-100-as ötletekért, valamint a tesztelőknek, akik kipróbálták ezt a verziót: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY és a többieknek. A tesztelők a **Köszönetnyilvánítás** fejezetben is szerepelnek.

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

1. Futtasd a `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (64 bites Windows) vagy a `…-windows-x86-setup.exe` (32 bites Windows) telepítőt, és kövesd a lépéseket. Az NBMODES a WSJT-X és a JTDX mellé települ, azokhoz nem nyúl: a mappák, beállítások és naplók külön vannak. Ha az 1.9.0-s vagy az 1.10.0-s verzió van fent, olvasd el a «Hogyan válts az 1.11.0-ra» részt.
2. A telepítő nem tartalmazza az SDRplay API-t és az ExtIO-hoz szükséges Icom DLL-t: ha kellenek, töltsd le őket a gyártók oldaláról.
3. Az első indításkor lefut az **automatikus átvételi teszt**: ellenőrzi a hangot, a CAT-ot, a dekódert teszt WAV fájlokon, a mappákat és a hálózatot, és az eredményt a részletes naplóba írja (`COLLAUDO` sorok). Soha nem ad.

## A kezdőképernyő és a főablak az első indításkor

Amíg az NBMODES indul, megjelenik a **kezdőképernyő**. Ha bejelölöd a **Do not show this again** (ne mutassa többé) négyzetet, többé nem látod, de az 1.11.0 óta **minden új verzióval egyszer** újra megjelenik. Az első indításkor a főablak **teljes képernyőre nagyítva** nyílik meg; utána úgy nyílik meg, ahogy bezártad.

## Vezetett első indítás

Az első indításkor egy ablak lépésről lépésre felajánlja:

- a **beállítások importálását** a WSJT-X-ből, JTDX-ből vagy MSHV-ből (**Fájl › Beállítások importálása WSJT-X / JTDX / MSHV programból…**). A többi program fájljait csak olvassa: előnézetet látsz, és a beállítások az OK megnyomásakor lépnek életbe. A JTDX-ből a színeket (világos és sötét), az üzenetszűrőket, a keresettek listáit, a riasztásokat és a legfeljebb 8 karakteres lokátort is átveszi, valamint a keresett országokat (a WAE entitásokat is, például IT9 Szicília), a JTDX szűrőit, amelyek hívójeleket vagy országokat rejtenek el (csak ha a JTDX-ben be voltak kapcsolva: a hívójelek az Ignore Listbe, az országok a DXCC szűrőkbe kerülnek), a **Hide partially transmitted messages** (részben elküldött üzenetek elrejtése) beállítást és az FT8 menetek számát; jelszavakat és tokeneket soha nem vesz át;
- a **napló importálását** QLog, Log4OM, CQRLOG programból vagy ADIF fájlból (**Fájl › Napló › QSO-k importálása**). Az eredeti naplóhoz soha nem nyúl;
- a **hívójel, a lokátor és a hangkártya** ellenőrzését. Ha hiányzik a hangkártya, egy figyelmeztetés azonnal jelzi.

Ha mindent elölről akarsz kezdeni, használd a **Fájl › Vezetett újrakonfigurálás…** menüpontot, amely ugyanazokon a lépéseken megy végig.

## Állomásprofilok

Ha több rádiót vagy állomást használsz, minden WSJT-X konfiguráció egy **profil**. A **☰ › Profilok** menü felsorolja őket: az aktív be van jelölve, a többit egy kattintással lehet aktiválni (a rádió, a hang és a profil összes beállítása együtt változik).

Az **alprofilok hívójelenként** mást jelentenek: csak a hívójelet és a lokátort változtatják (például IC8TEM otthon és IC8TEM/P hordozható állomásként), a dekódolások megmaradnak. A normál és a JTDX nézetben a felső kék sáv **profilválasztójából** választod ki őket, közvetlenül a cím után: a menüje felsorolja a profilokat (az aktív be van jelölve), a **New profile…** (új profil), **Edit this profile…** (a profil szerkesztése) és **Delete this profile…** (a profil törlése) menüpontokkal, a mellette lévő **«+»** pedig újat hoz létre. Ha a kék sáv túl keskeny (kb. 900 pixelnél keskenyebb ablak), a profilválasztó helyett alul egy gomb jelenik meg a profil nevével; a kompakt és az MSHV nézetben ez a gomb az alsó sávban van. Adás közben vagy félbehagyott QSO alatt a váltást elutasítja.

# A főablak

## Az ablak részei

- **Sávaktivitás** (bal oldalt): a periódus összes dekódolása.
- **RX frekvencia**: a vételi frekvenciád és a folyamatban lévő QSO sorai.
- **Parancskártya**: Tx1–Tx6 üzenetek, frekvencia, óra, nagy gombok (TX engedélyezése, TX leállítása, Monitor, Hangolás), RX és TX hangerő.
- **Jobb oldali oszlop**: az összecsukható **Állapot**, **Várólisták és listák**, **Dekódolás**, FT8 Activity és Szűrők kártyák. A szélén lévő csíkot húzva szélesítheted vagy keskenyítheted; dupla kattintás visszaállítja az automatikus szélességet.
- **Üzemmód- és sávgombok**: felül vagy jobb oldalt egy oszlopban (**Nézet › Sávok és módok jobb oldalon**). A **Nézet › Üzemmód- és sávgombok…** menüpontban választod ki, mely gombok látszanak. Ha a sorok nem férnek el, vagy kikapcsolt **Nézet › Show the Mode and Band rows** (az Üzemmód és Sáv sorok megjelenítése) mellett, az **Üzemmód** és a **Sáv** legördülő listává válik a felső kék sávban (*Beállítások › Egyebek › Mode and Band rows:* Automatikus / Always shown / Always hidden; az Automatikus 1100 pixelnél keskenyebb ablakban elrejti a sorokat).
- **Spektrum**: alapból 0–3000 Hz-et mutat; a dekódolás ettől még legalább 4000 Hz-ig ér (a késői fázis és a második SDR csatorna is; az alsó határ a **Kezdő** értéket követi).

## Automatikus elrendezés és kis képernyők

A **Nézet › A főablak elrendezése** három lehetőséget kínál:

- **Automatikus**: az NBMODES az ablak szélessége és magassága alapján választ elrendezést;
- **Sávaktivitás teljes magasságban**: a dekódolások bal oldalt teljes magasságban, a parancsok jobb oldalt;
- **Klasszikus**: a WSJT-X elrendezése.

Ugyanebben a menüben, a «Nézet» részben választod ki a nézetet: **Normál nézet**, **Kompakt nézet**, **MSHV nézet** vagy **JTDX nézet**. Az 1.11.0 óta a parancsok minden nézetben ugyanazok; egy bekapcsolt, de a nézetben nem látható parancsot a «**⚠ Active, not shown here: …**» (aktív, de itt nem látható) felirat jelez.

A **JTDX nézet** olyan, mint a JTDX-ben: a Sávaktivitás balra, teljes magasságban, a parancsok az RX frekvencia felett és alatt, keskeny gombokkal. Az 1.12.0 óta nincs többé három- és kétoszlopos forma.

Ha a választott elrendezés nem fér el az ablakban, az NBMODES a legközelebbi elférőt használja, és ezt a naplóba írja («Disposizione finestra» sor).

### Kompakt nézet (két NBMODES egymás mellett)

A **Nézet › Kompakt nézet** (Ctrl+Shift+P) arra való, hogy két NBMODES egymás mellett legyen egy 1920×1080-as képernyőn, például rádiónként egy. A menüsor és a gombok helyett egyetlen sor van:

- a **☰** megnyitja a menüt, ugyanazt, mint minden nézetben (Ctrl+Shift+M-mel is), legfelül az **Automation** (Automatizálás) menüvel;
- a **példány neve** (a `-r` kapcsolóval megadott, például `nbmodes.exe -r "IC-9700"`) a saját színében; a szín egyben a sor felső széle is, és a **Nézet › A példány színe…** menüpontban változtatható;
- a **Sáv** és **Üzemmód** legördülő listák, majd frekvencia, UTC idő, TX periódus, hangszint és CAT állapot.

A Sávaktivitás bal oldalt a teljes magasságot elfoglalja; jobb oldalt marad az RX frekvencia, a parancskártya és alatta a **Multi Answer** (kikapcsolva: kis kártya **Bekapcsolás** gombbal); kikapcsolt Multi Answer mellett ott van a **Commands** (Parancsok) doboz a kártya parancsaival, a gombok alatt pedig mindig a **Vol RX**, a **Vol TX** és a **Tx frekv.marad**. Az Állapot, a Várólisták és listák és a Dekódolás kártya, a jelmagyarázat és a gombok eltűnnek. WSPR-ben a kártyaoszlop megmarad. A teljes ablakhoz való visszatéréshez nyomd meg újra a Ctrl+Shift+P-t.

1600×900-nál kisebb képernyőn a **Beállítások › Általános › Képernyő** alatt található a **Kis képernyő** menüpont: vékonyabb gombok és mezők, valamint 8 pontos MS Shell Dlg 2 betűtípus. **Automatikus** esetén a program induláskor dönt.

## Az Állapot kártya

Az **Állapot** kártya rácsban mutatja: rádió és CAT, TX, teljesítmény és SWR, aktuális tevékenység, utolsó adás, Doppler, hálózat, hang, RAM- és CPU-használat. Ha a rádió nem válaszol, ha a hang 10 másodpercnél tovább hiányzik, vagy a CAT válaszokat veszít, a figyelmeztetés itt jelenik meg, nem felugró ablakban.

## Óra és periódus

- A nagy **UTC óra** a PC idejét mutatja. Az NTP kiszolgálótól való eltérés («NTP +0.03 s», alapértelmezés `pool.ntp.org`, jobb gombbal módosítható) a jobb alsó sávban látható, és ±0,5 s felett pirosra vált.
- **Automatikus órajavítás** (az 1.11.0 óta): az NBMODES az NTP kiszolgálóval méri az órát (vagy, ha 30 percnél hosszabb ideje egyik kiszolgáló sem válaszolt, az FT8/FT4 dekódolások átlagos DT-jével), és **magától javítja** legfeljebb ±3 s-ig, periódusonként egy lépéssel, adás vagy hangolás közben soha. Csak a saját periódusait tolja el (vétel, adás, a dekódolások UTC ideje); a Windows órájához nem nyúl. A javítás nem kerül mentésre. A főablak jobb felső részén egy kis ablak figyelmeztet, anélkül hogy bármit blokkolna, például «⚠ Clock ahead 0.72 s (NTP)», a **Correct … s** (Javítás … s) és a **Remove correction** (javítás eltávolítása) gombokkal és az **Automatikus javítás** jelölőnégyzettel. Ha az óra 3 s-nál többel tér el, azt kéri, hogy állítsd be a Windows idejét (*Beállítások › Dátum és idő › Szinkronizálás most*).
- **Jobb kattintás az NTP eltérésre** az alsó sávban: **Automatikus javítás** (alapból bekapcsolva; kikapcsolva az NBMODES csak figyelmeztet), **Remove correction (… s)** (javítás eltávolítása) és **NTP szerver...** más kiszolgáló választásához.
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
- **Radio power** (a rádió tápellátása): a **☰ › Eszközök › Radio power** be- és kikapcsolja a rádiót, mint a JTDX-ben (két jelölőnégyzet a *Beállítások › Rádió* alatt).
- **«Szimulál»** split mellett egy más használatból ott maradt VFO B már nem számít adási frekvenciának.
- **A rádió nem válaszol** (az 1.11.0 óta): a «Rig vezérlési hiba» piros mezőben a **Beállítások**, a **CAT beállítások keresése…** és a **Részletek** (az utolsó Hamlib üzenetek) hivatkozás van. Ha a rádió 45 másodperce nem válaszol (a kapcsolat elakadt a port meghajtójában), egy figyelmeztetés azt kéri, hogy húzd ki néhány másodpercre a rádió USB-kábelét (vagy kapcsold ki és be a rádiót); az NBMODES 5 másodpercenként, az első perc után 30 másodpercenként magától újracsatlakozik, és az adás kikapcsolva marad, amíg újra be nem kapcsolod.
- **TCI** (az 1.11.0 óta): ha az SDR program nyitott kapcsolat mellett nem válaszol többé, az NBMODES 10 másodperc után újra kéri az RX hangot, 20 másodperc életjel nélkül pedig bezárja a kapcsolatot, és 5 másodpercenként magától újracsatlakozik, adás közben soha. A «TCI connection lost» (a TCI kapcsolat megszakadt) mező ezt jelzi; amíg a kapcsolat vissza nem áll, semmit sem ad.
- **Bezárás és elakadt példány**: bezáráskor az NBMODES legfeljebb 10 másodpercig vár a rádióra. Ha a következő indításkor egy korábbi példány még elakadva fut, a **Close the stuck copy and start normally** (az elakadt példány bezárása és normál indítás) gomb bezárja.

### Több program ugyanazon a rádión

Az NBMODES **rigctld kiszolgálót** (127.0.0.1:4532) és **TCI kiszolgálót** (ws://127.0.0.1:41001) kínál más programoknak: **Eszközök › Kiszolgálók más programoknak**. Ez jobb, mint egy portelosztó: ha az NBMODES a saját CAT portján másik programnak szóló válaszokat lát, ezt az Állapot kártyán jelzi («CAT: missing replies»).

**Két NBMODES ugyanazon a rádión: csak vétel** (az 1.11.0 óta). Ha egy második NBMODES-t nyitsz meg ugyanazzal a rádióval (ugyanaz a COM port, vagy ugyanaz a TCI cím, port és vevő), megjelenik a «Radio already in use» (a rádió már használatban van) ablak, és a második példány **CAT nélkül, csak vételre** indul: veszi a hangot (TCI hanggal még azt sem), nem vezérli a rádiót, és nem ad; a TX engedélyezése, a Hangolás és a CQ szürke. A beállításaid nem változnak: ha onnan akarod vezérelni a rádiót, zárd be a másik NBMODES-t, és indítsd újra ezt. Nem vonatkozik a rigctld, az Omni-Rig, a DX Lab, a HRD és az FLRig esetére, amelyek már megosztják a rádiót; ugyanannak a TCI rádiónak az RX1 és RX2 vevője nem akadályozza egymást.

## Hang

Mint a WSJT-X-ben. Ezen felül az Állapot kártyán van egy bemeneti szintjelző, és jelzi a hang hiányát. A **Vol RX** és **Vol TX** hangerő a nagy gombok sorában van; a dB érték kézzel is beírható. A **Vol RX**, a **Vol TX**, az AGC és a teljesítmény csak a csúszkára kattintás után változik az egér görgőjével.

## Általános: automatikus sorrend

- **TX felügyelet**: beavatkozás nélküli adási percek, amelyek után a TX leáll. Ugyanez az érték a főablakban is megtalálható.
- **Ismétlések válasz nélkül** és **majd CQ**: ugyanazt az üzenetet hányszor küldve válasz nélkül adja fel az automatikus sorrend (alapértelmezés 4, 0 = soha). Kikapcsolt *majd CQ* mellett (alapértelmezés) az adás leáll (TX engedélyezése kikapcsol, a DX hívás megmarad); bekapcsolt *majd CQ* mellett a DX törlődik, és a program visszatér a CQ-hoz. Bekapcsolt *Auto-Vál.* mellett érvényes, Multi Answer, Fox/Hound és versenyek esetén nem.
- **Allow TX on the same frequency as the DX** (adás engedélyezése a DX-szel azonos frekvencián; **Viselkedés** csoport, alapból bekapcsolva): FT8/FT4-ben, ha a DX-et a saját frekvenciáján hívod, és ő másnak válaszol, a TX folytatódik. Kikapcsolva a TX leáll, mint a WSJT-X-ben és a JTDX-ben. Fox/Hound, versenyek, Vadászat W&P+ és Multi Answer esetén a leállítás megmarad.
- **MS: feladás ennyi után**: véletlen meteorszórásos QSO-kban (MSK144, FSK441, JTMS, ISCAT, JT6M), bekapcsolt Auto mellett, hány perc után tér vissza a program a CQ-hoz, ha nincs ping a hívott állomástól (alapértelmezés 10, 0 = soha).
- **A napló szűrése** (az állomásadatok alatt): «A jelenlegi hívójel használata» és «Napló szűrése dátumtól/időtől». Ezek biztosítják, hogy csak a megfelelő QSO-k számítsanak «korábbi QSO»-nak.

## Napló és LoTW

LoTW felhasználók: egy hívójel akkor számít LoTW felhasználónak, ha N napnál rövidebb ideje **vagy** egy választott dátum után töltött fel. A sor végi LoTW jelet a **Nézet › Megjelenés** alatt lehet bekapcsolni.

# Dekódolás

## FT8 és FT4 három lépésben

Az NBMODES minden FT8 periódust három időpontban dekódol:

1. **korai dekódolások** kb. 11,8 és 13,5 s-nál, hogy az erős jelek azonnal látszódjanak;
2. **végső dekódolás** kb. 14,7 s-nál, ez vezérli az automatikus sorrendet;
3. **késői fázis** (*Dekódolás › FT8/FT4 késői fázis*): a következő periódus alatt, külön folyamatban, ugyanazt a hangot újra beolvassa a beta8 dekóder és az MSHV. Az így talált sorok megjegyzés oszlopában **(L)** áll, és átmennek egy téves dekódolások elleni szűrőn (formátum, ALLCALL7/CALL3, az utolsó órában hallott hívójelek).

A késői fázis **automatikus**: magától kikapcsol, ha a végső dekódolás késve érkezik, vagy a PC a határán van, és újra bekapcsol, amikor minden ismét időben van. A naplóban lévő `FASE TARDIVA` sorok elmondják, mit csinált. A teszteken FT8-ban kb. 4%-kal több sort adott.

A késői sorokra ugyanúgy lehet kattintani, mint a többire. Ha egy késői sor neked szóló válasz, és a periódus kezdetétől számított **3 másodpercen belül** érkezik (FT4-ben 1,8 s), a Multi Answer azonnal válaszol ebben a periódusban.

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

### Hogyan működik, lépésről lépésre

Egy FT8- vagy FT4-üzenet 77 bitből áll: 29 az első hívójelé, 29 a másodiké, 19 a többié (riport, lokátor, RR73 és üzenettípus). Az adó hozzátesz 14 ellenőrző és 83 javító bitet: összesen 174. A dekóder így dolgozik:

1. Először segítség nélkül próbálja. Ha sikerül, a sor jelölés nélkül jelenik meg.
2. Ha nem sikerül, az üzenet egy részét, például a két hívójelet, ismertnek veszi, mintha tökéletesen vette volna, és csak a többit keresi.
3. Ellenőrzi az eredményt: egyeznie kell a jellel és a 14 ellenőrző bittel. Ha nem egyezik, semmi sem jelenik meg. Az ellenőrzés azonban tévedhet: véletlenül 16 384 próbából egy átmegy, és sok a próba. Innen származnak a hamis sorok.
4. Ha az ellenőrzés sikeres, a sor a használt segítség jelölésével jelenik meg.

| AP | Feltételezett bitek | Olvasandó bitek |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | egy sem: csak azt ellenőrzi, hogy ott van-e az üzenet |

A WSJT-X szerzői szerint az AP legfeljebb 4 dB nyereséget ad, valamivel több hamis dekódolással. Az **a7** és az **a8** másképp működik: a jelet teljes üzenetek listájával hasonlítja össze, és a leghasonlóbbat tartja meg.

### Milyen segítségeket próbál a QSO egyes pillanataiban

A kiválasztott üzenettől (Tx1…Tx6) függ, mert a dekóder ebből tudja, milyen válasz várható:

| Kiválasztott üzenet | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

Az a3, a4, a5 és a6 igényli a DX hívójelét a mezőjében. Az a7, a8 és a9 saját szabályokat követ, ezek a jelölések táblázatában vannak.

### Mikor nem segíthet az AP

- **A DX mező üres vagy hibás.** Üres: az a3…a6 kimarad. Hibás: a dekóder rossz állomást keres, és egy hamis sor éppen azt a hívójelet viselné. A QSO végén ürítsd ki a mezőt.
- **Távol a frekvenciádtól.** Az a3…a6 csak az RX frekvenciád közelében keres (FT8-ban a TX közelében is): ha a DX elmozdult, menj utána.
- **AP engedélyezése kikapcsolva**, vagy összetett hívójelek: a WSJT-X dekóderével néhány segítség kimarad.

### Hogyan ítélj meg egy AP sort

A **kiolvasott** részt nézd, ne a feltételezettet: az «IC8TEM K1ABC R-15 a3» sorban a dekóder csak az «R-15» részt olvasta ki. Bízz benne, ha az állomás már ott volt hasonló frekvenciával és DT-vel, és ha az üzenet az, amit a QSO adott pontján vársz. Kételkedj a soha nem hallott hívójelben, az országhoz nem illő lokátorban vagy a furcsa DT-ben. Ha bizonytalan vagy, várj még egy periódust: az igazi üzenet általában ismétlődik, a hamis szinte soha.

### Mit jelentenek a jelölések

A jelölés megmondja, **mit vett adottnak a dekóder**: az üzenetnek azt a részét nem a jelből olvasta ki, hanem feltételezte. A többit (a «???» részeket) valóban kiolvasta. Minél több részt vesz adottnak, annál több gyenge jel jön elő, de annál könnyebben lesz hibás a sor.

FT8-ban két dekóder dolgozik: a **többszálú** (alapértelmezett, a JTDX-ből származik) és a **WSJT-X** dekódere (kikapcsolt többszálú dekóderrel). Ugyanazokat keresik, néhány eltéréssel, amelyek a táblázatban szerepelnek. A példákban te vagy az IC8TEM, és a DX Call mezőben K1ABC áll (lokátor FN42).

| Jelölés | Mit vesz adottnak | Mikor jelenik meg | Mennyire megbízható, példa |
|---|---|---|---|
| **a1** | «CQ ??? ???»: csak azt, hogy CQ (versenyekben «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | amikor CQ-t hívsz vagy nem vagy QSO-ban, és a 73-ad után; a többszálúval akkor is, amikor egy DX-et hívsz vagy riportot küldesz a DX-nek | eléggé: a hívójel és a lokátor a jelből van kiolvasva; egy sosem hallott hívójelet ellenőrizz. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: a te hívójeled elöl | a többszálúval csak egy adásod utáni 2 percben; a WSJT-X-szel amikor CQ-t hívsz, DX-et hívsz, riportot vagy 73-at küldesz | eléggé: valaki téged hív, de a hívó állomás hívójele gyenge jelből van kiolvasva: ellenőrizd. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: a te hívójeled és a DX-é | QSO közben, normál hívójellel (furcsa `/` nélkül) a DX Call mezőben, csak az RX vagy TX frekvenciád közelében: HF-en 5 Hz-en, 6 és 4 m-en 15 Hz-en, 144 MHz-től felfelé 50 Hz-en belül (a WSJT-X-szel mindig 50 Hz) | jó: csak a riport, az R vagy a lokátor marad kiolvasandó. `IC8TEM K1ABC R-15 a3` |
| **a4** | a teljes «IC8TEM K1ABC RRR» üzenet | miután elküldted az R-t és a riportot (Tx3) vagy az RRR/RR73-at (Tx4), az RX-től vagy TX-től ugyanakkora távolságon belül, mint az a3 | a dekóder csak azt ellenőrzi, hogy ez az üzenet ott van-e: általában helyes, de nagyon gyenge jelen lehet téves. `IC8TEM K1ABC RRR a4` |
| **a5** | a teljes «IC8TEM K1ABC 73» üzenet | mint az a4 | mint az a4. `IC8TEM K1ABC 73 a5` |
| **a6** | a teljes «IC8TEM K1ABC RR73» üzenet | mint az a4 | mint az a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | egy 30 s-mal korábban dekódolt sor két hívójele (ugyanaz a periódus, páros vagy páratlan), ugyanazon a frekvencián és ugyanazzal a DT-vel. A dekóder minden lehetséges folytatást kipróbál (riport, R és riport, RRR, RR73, 73, lokátor), és a legtisztábbat tartja meg; ha a korábbi sor CQ volt, csak ugyanazt a CQ-t próbálja. Minden állomásra érvényes, nem csak a te QSO-dra | csak FT8. Általában a késői fázisból (MSHV dekóder), «a7 (L)» formában, kikapcsolt AP mellett is; a fő dekóderben csak kikapcsolt többszálú dekóderrel, bekapcsolt AP-vel és nem Fox/Hound módban | közepes: ha az állomás abbahagyta vagy frekvenciát váltott, lehet a korábbi sor «szelleme». Az a priori szűrő számára egy a7 nem erősít meg egy másik a7-et. `IK0NHT K1ABC RR73 a7` |
| **a8** | teljes üzenetek listája közted és a DX között: «IC8TEM K1ABC» magában vagy riporttal (−30-tól +30-ig), R és riport, RRR, RR73, 73 vagy lokátor, valamint «CQ K1ABC FN42» | csak FT8, csak az RX frekvenciádon (±5 Hz), ha a DX hívójele **és** lokátora a mezőkben van, az AP be van kapcsolva, nem Fox/Hound módban, és csak ha abban a periódusban nem jött ki sor az RX frekvenciádtól 3 Hz-en belül | a dekóder a lista azon üzenetét választja, amely a leginkább hasonlít a jelre. Segít lezárni egy nehéz QSO-t; «?» jellel kevéssé biztos. `IC8TEM K1ABC R-18 a8` |
| **a9** | a többszálú dekóder egyéb segítségei: a követett DX CQ-ja a lokátorral («CQ K1ABC FN42»), a DX RR73-ai és 73-ai bárkinek («??? K1ABC RR73»), összetett hívójellel is; a QSO-d várt üzenetei az RX frekvenciád közelében; a Hound segítségek. Továbbá a szélessávú vétel (MSHV) sorai 9-es vagy magasabb AP típussal | FT8, többszálú dekóder | a legkevésbé biztos: válasz előtt mindig ellenőrizd. `W1XYZ K1ABC RR73 a9` |
| **aN d** | mint aN (például «a3 d»): elcsúszással visszanyert sor, amelyet ezzel az a priori segítséggel találtak | FT8, elcsúszás-visszanyerés (144 MHz-től), bekapcsolt AP-vel | mint az aN jelzés; az a priori szűrő a többi AP-sorhoz hasonlóan visszatartja. `IC8TEM K1ABC -15 a3 d` |

Q65-ben a jelölés **q**-val kezdődik:

| Jelölés | Mit vesz adottnak | Mennyire megbízható, példa |
|---|---|---|
| **q0** | semmit: normál dekódolás, nem a priori | mint egy jelölés nélküli sor. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | mint az a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | mint az a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», vagy teljes üzenetek listája közted és a DX között, mint az a8 | mint az a3 vagy az a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», miután elküldted az R-t és a riportot | mint az a4 (ritka) |
| **q5** | a q3 listája, a jel elcsúszását is keresve | mint az a8 (ritka) |

A Q65 jelölés utáni számjegy az átlagolással összegzett periódusokat számolja («q32» = q3 2 perióduson át). A végén álló «#» azt jelenti, hogy az állomás (Q65 pile-up módban) jelzi: vette a partnere utolsó adását. Az a priori szűrő a q1…q5 jelöléseket úgy kezeli, mint az a1…a9-et; a q0-t nem.

Ugyanebben az oszlopban lévő egyéb jelek:

- **?** az üzenet után, szürke szöveg: gyenge minőségű AP dekódolás (vagy az érzékeny motor találta). Egy a8 akkor kapja meg, ha gyenge a hasonlóság a választott üzenettel. Egy a7-nél soha nincs.
- **(L)**: a sor a késői fázisból jön; állhat egy jelölés után («a7 (L)»). Magában nem a priori segítség.
- **d**: elcsúszással visszanyert sor (lásd «Elcsúszás (144 MHz-től)»). Ha a priori segítséggel találták, a jelzés a «d» előtt áll («a3 d», lásd a táblázatot), és az a priori szűrő a többi AP-sorhoz hasonlóan visszatartja.

A többi üzemmódban: az **FT4**-nek csak a1, a2, a3 és a6 jelölése van (az a3 és az a6 csak az RX frekvenciádtól 50 Hz-en belül, Fox/Hound módban nincs AP); az **FST4**-nek a1, a2, a3 és a6; a **JT65** AP-vel «aN» jelölést ad, egy további számjeggyel, ha átlagolást használ. Hound módban és versenyekben az a1…a6 tartalma kicsit változik (például a1 = «CQ TEST ???»), és Hound módban a többszálú dekóder az AP dekódolásai nagy részét a9-cel jelöli.

## Zaj és zavarok

- **NB2** (FT8, «vele és nélküle»): egy menet zajzárral és egy anélkül.
- **AGC −60 dB**: ha a rádió nem engedi az AGC CAT-on keresztüli módosítását, van sávonként állítható szoftveres RX csillapítás.

# Színek, értesítések és szűrők

## A sorok színei

A színek a JTDX-hez igazodnak: **a szín mindig az egész sorra vonatkozik**.

- A **szöveg** az üzenet típusát mutatja: CQ fekete, a neked szóló üzenetek pirosak és félkövérek, a DX-ed másokkal folytatott sorai szürkék.
- A **háttér** azt mutatja, mi új: DXCC, lokátornégyzet, prefix, hívójel, «a sávon» vagy «a sávcsoportban» is.
- **Korábbi QSO-k**: áthúzva.
- A színek minden sorra vonatkoznak, a riportokra, az RRR-re és az RR73-ra is.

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
- **UDP szűrők** (alapból kikapcsolva): a JTAlert, GridTracker és hasonlók csak a CQ-kat és a neked szóló üzeneteket kapják, bizonytalan dekódolásokat soha. Az 1.19.0-s verziótól a többi szűrő által elrejtett sorok is elmennek.
- **Bypass** (a Sávaktivitás fejlécében): egy pillanatra mindent megmutat; soha nincs bekapcsolva együtt a Szűrőkkel és a CQ/73-mal.
- **Highlight callsigns, grids and countries** (hívójelek, lokátorok és országok kiemelése), mint a JTDX-ben: a keresett sorok dőlt nagybetűkkel, a saját színedben jelennek meg, és semmi sem rejtődik el.
- Aki téged hív, mindig **piros** (piros háttér, fekete szöveg) minden nézetben.
- **☰ › Dekódolás › Lines to show › Hide partially transmitted messages** (megjelenítendő sorok › részben elküldött üzenetek elrejtése; az 1.11.0 óta, mint a JTDX-ben): ha az adás kezdetétől számított 2 másodpercen belül üzenetet váltasz, a félig elküldött üzenet sorát az új sor váltja fel.

# QSO lebonyolítása

## Dupla kattintás és első üzenet

Egy dekódolásra **dupla kattintás** előkészíti a QSO-t. Választhatsz, hogy **Tx1**-gyel (hívójelek és lokátor) vagy rögtön a **riporttal** (Tx2) kezdesz. Egy sorra **jobb kattintással** csak arra a QSO-ra választhatod a «Hívás lokátorral (Tx1)» vagy a «Hívás riporttal (Tx2)» lehetőséget.

Összetett vagy nem szabványos hívójeleknél a Tx1 kötelező. Fox/Hound módban a dupla kattintás dönt; bekapcsolt Multi Answer mellett a dupla kattintás várólistára teszi az állomást.

## Automatikus sorrend

- Úgy működik, mint a WSJT-X-ben, plusz a JTDX szabálya: ha a hívott állomás nem válaszol, de válaszol egy állomás, amelyet az utolsó 2 percben hívtál, az automatikus sorrend **őt követi** (`W2` sorok a naplóban). Időrésekkel működő Multi Answer esetén nem érvényes.
- A TX nem indul, ha túl késő: FT8-ban a periódus kezdetétől 4,5 s-on belül, FT4-ben 1,8 s-on belül. Utána a csonka üzenetet már nem lehetne dekódolni.
- A QSO naplózása úgy történik, mint a WSJT-X-ben. Multi Answerrel ugyanazt a hívójelet 10 percen belül nem naplózza kétszer.
- **Tx CQ**: a mellette lévő CQ frekvencia csak bekapcsolt **Tx CQ** mellett írható be. A rövid listán kívüli összetett hívójellel a **Tx CQ** szürke; az 1.11.0 óta azonnal szürkévé válik, a Beállítások bezárásakor és alprofil-váltáskor is.

## Keresettek és DXpedíciók

**Kiegészítők › FT8/FT4 › Keresett (W&P) és DXpedíció listák…**: hívójelek, prefixek (`*`-gal), DXCC entitások és lokátorok. Az illeszkedő sorok saját színt kapnak. Ha egy keresett állomással QSO-t naplózol, magától lekerül a listáról. A Fox, Hound, SuperFox és SuperHound a **☰ › Automation › DXpedition (Fox/Hound)** alatt választható (a *Dekódolás › Üzemmód* alatt is); egy piros gomb mutatja az állapotot. Ha elhagyod az FT8-at, a Fox és a Hound a TX engedélyezésével együtt kikapcsol.

# Multi Answer

A **Multi Answer** (LZ2HV MSHV-jéből) több állomásnak válaszol: egymás után vagy együtt, **egyidejű időrésekben**, mint a WSJT-X Fox. A **Kiegészítők › FT8/FT4 › Multi Answer** vagy a **☰ › Automation › Multi Answer** menüponttal kapcsolható be; a beállítások a **Multi Answer beállítások…** alatt vannak. Az 1.19.0-s verziótól az NBMODES indításakor mindig ki van kapcsolva.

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

# Vadászat W&P+

A **Vadászat W&P+** (a WSJT-Z elágazásaiból) érdekes állomásokat keres, és magától hívja őket. A QSO kártya **Vadászat W&P+** gombjával kapcsolható be (a **☰ › Automation** alatt is); a ⚙ gomb megnyitja a beállításokat.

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
- **MSK144 dekóderek** (*Dekódolás › MSK144 dekóderek*): az **Automatikus** (alapértelmezés) mindig mindkettőt, a WSJT-X-et és az MSHV-t is használja, lassú PC-n is; választható a WSJT-X + MSHV, csak WSJT-X vagy csak MSHV is. Mindkettővel a sorok **(W)**, **(M)** vagy **(WM)** jelet kapnak, ha mindkettő megtalálja őket. Az MSHV dB értékeit a WSJT-X skálájára számolja át.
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

Az 1.11.0 óta az MS kijelző ablaka egyharmaddal kisebb, ugyanakkora betűmérettel.

## FSK441, JTMS, ISCAT, JT6M, FSK315 és MSKMS

Ezek az üzemmódok az NBMODES-en belüli **MSHV dekódereket és generátorokat** használják vételben és adásban. Az üzemmódot az MS kijelzőn kell kiválasztani. A sorok az üzemmód nevével a Sávaktivitásba és az ALL.TXT-be kerülnek. Az MSHV dekóder már minden pinget mutat.

## Forró pontok

Az MS üzemmódú sorokon megjelennek a **forró pontok szögei** A és B (közvetlen azimut ± δ, AMS táblázat), mint az MSHV-ben.

## Makrók, mint az MSHV-ben

A Tx1–Tx7 makrók az MSHV mintájára (MSK144-hez, FT8-hoz, FT4-hez, Q65-höz és JT65-höz is) a Beállítások **Tx Makrók** lapján vannak; a **☰ › Eszközök › MS macros (as MSHV)…** (MS makrók, mint az MSHV-ben) megnyitja ezt a lapot. Az alapértelmezett makrók ugyanazokat az üzeneteket adják, mint korábban.

# EME

- **Q65 Pile-up** (*Dekódolás › Q65 Pile-up (EME DXpedíció)*): a hívók listája a Q65 kártyán, kattintás = hívás, # = vett téged, többszörös FTOL.
- **EME ablak…** (*Kiegészítők › EME*): VHF+ spotok táblázata a Hold azimutjával és magasságával neked és a DX-nek, Dgrd és ✓ jel, ha a Hold mindkettőtöknek látható. Dupla kattintás = DX hívás.
- **EME chat megnyitása (emechat.com)**: a külső böngészőben (Edge) nyílik meg. Ha az Edge vagy a WebView2 gondot okoz, használd az **Edge / WebView2 javítása…** menüpontot.
- **EME zajhőmérsékletek…**: a vevő sávonkénti zajhőmérséklete, a Dgrd számításához.

# VHF: tropo, repülőgépek, chat és rotor

## Aircraft scatter

**Kiegészítők › Aircraft scatter**: 144 MHz-től felfelé, a DX lokátorával az NBMODES beolvassa a repülőgépek helyzetét (adsb.fi, tartalékként OpenSky), és figyelmeztet, amikor egy repülőgép keresztezi a közös térfogatot. A felugró ablak mutatja a repülőgépet, a magasságot (FL és méter), az ablak kezdetét és időtartamát, valamint a Dopplert. A beállítások kizárják a horizontod alatti és a túl nagy beesési szögű repülőgépeket; az ablakokat KST-n át elküldheted a DX-nek. A **☰ › Eszközök › Aircraft data (exchange with the services)…** (repülőgépadatok: adatcsere a szolgáltatásokkal) ablak minden adatcserét mutat az adsb.fi, a VHF e Superiori és az OpenSky felé.

## KST chat

**Kiegészítők › Chat & Cluster › KST chat…**: ON4KST kliens három panelen (üzenetek, állomások, gépelés), minden állomás távolságával és azimutjával, repülőgép-ponttal (lila = most, piros = 3 percen belül) és zöld négyzettel, ha az állomás meg van erősítve a PSK Reporteren. A jelszó csak a Windows kulcstartójában marad. 160/80 m-en a Low Band szobát használja.

## DX cluster

**Kiegészítők › Chat & Cluster › DX cluster…**: ablak sáv- és üzemmódszűrőkkel; kattintás = QSY és DX hívás, dupla kattintás = hívás. Egy dekódoláson jobb kattintással spotot küldhetsz a clusterbe vagy a DXSummitra (mindig megerősítéssel). A **Telnet cluster** ablak a kiszolgáló szövegét mutatja.

**DM4X cluster** (dm4x.ddns.net:8500, PSK Reporter spotok): magától csatlakozik, ha a PSK Reporter aláhúzás be van kapcsolva, a hívójeleddel és «-7» utótaggal. Aki spotol téged, azonnal sárga aláhúzást kap 30 percre; a spotoló által megadott 6 karakteres lokátor kijavítja a CALL3.TXT-t. A kapcsolódásra legfeljebb 60 s-ot vár, új próbálkozások 60 s-tól felfelé.

## Ki hall engem és tropo/Es riasztás

- **Kiegészítők › Ablakok › Ki hall engem (PSK Reporter)…**: az utolsó fél óra országa, állomásai, távolsága, SNR-je és azimutja.
- **Tropo/Es riasztás**: ha a dekódolásaid 2 m-en 800 km-nél, 6 m-en 1500 km-nél nagyobb távolságokat mutatnak, az NBMODES iránnyal és állomásokkal figyelmeztet. Csak a saját dekódolásaidat használja, hálózatot nem.

## Rotor

**Eszközök › Rotor (rotctld)…**: a Hamlib rotctld kiszolgálójával egy dekódolásra dupla kattintás a DX felé fordítja az antennát; figyelmeztetés jelzi, ha a DX a nyalábon kívül van. Az aircraft scatterhez UDP-n keresztüli PstRotator is van (12040-es port). A **☰ › Eszközök › Station (rotator, power, SWR)…** (állomás: rotor, teljesítmény, SWR) egy ablakba gyűjti a rotort (Turn, Stop, To DX, Long path) és a rádió teljesítménymérőjét. Meteorszórásos üzemmódokban a rotor a forró pontokra (A/B) is fordítható.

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
- **ExtIO** a HDSDR-hez, beleértve az IC-7610 I/Q kimenetét az Icom DLL-lel; a DLL-nek ugyanolyan architektúrájúnak kell lennie, mint az NBMODES-nek (64 bites DLL az x64 verzióhoz, 32 bites az x86 verzióhoz);
- **KiwiSDR** (I/Q vagy hang) hálózaton, csak vételre;
- **SpyServer** (Airspy, HF+, RTL-SDR) hálózaton, csak vételre;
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
- a **DX alerts** (DX riasztások) lapon minden hívandó DX-nek egy sora van, azokkal a sávokkal és üzemmódokkal, ahol hallható;
- egy kis neurális hálózat megnézi minden csatorna spektrumát, és elsőbbséget ad a jelet tartalmazóknak.

**Hány csatorna?** Régi PC-n (2 mag, 4 GB): legfeljebb kb. **8 FT8 vagy FT4 csatorna, vagy 4 FT2, vagy 4 FT8+FT4**. Új PC-n: legfeljebb 20 FT8 vagy FT4 csatorna. Ha a PC nem bírja, az állapotsor «N periódus kihagyva» üzenetet ír.

# Napló és hálózati szolgáltatások

- **ADIF napló**: mint a WSJT-X-ben. A «korábbi QSO» közvetlenül az ADIF naplóból olvasható.
- **QRZ Logbook és Club Log**: *Fájl › Napló › Napló feltöltése (QRZ, Club Log)*. A QSO végén feltölti; a hitelesítő adatok a kulcstartóban maradnak; ha egy feltöltés sikertelen, várólistán marad.
- **Beállítások a JTDX-ből** (alapértelmezésben kikapcsolva): távolság a QSO megjegyzésben, a hívójelet másoló dupla kattintás, üres DX Call és Grid kilépéskor.
- **FT8 sávbeosztás**: 24 órás UTC táblázat minden órára egy sávval; a váltás soha nem történik TX vagy QSO közben.
- **CALL3.TXT és LoTW**: a *Fájl › Listák és adatbázisok* frissíti a CALL3.TXT-t és a LoTW listát, naponta is, és kitölti a hiányzó lokátorokat a G7VRD-ből. A programmal telepített CALL3.TXT már tartalmazza az IC8TEM naplóiból származó rögzített lokátorokat (`// [NBMODES-FISSI]` blokk), a vhf.csv-t és a JTDX call3-at; egy új verzió első indításakor a CALL3.TXT-d egyszer újraíródik (az előző a CALL3.bak fájlban marad). A kézi bejegyzéseid mindennél előrébb maradnak. Az 1.11.0 óta a CALL3.TXT-t a másodperc töredéke alatt beolvassa; a megtanult lokátorokat legfeljebb óránként egyszer és bezáráskor írja ki, és amíg a listát újra beolvassa, az állapotsorban a «Preparing the callsign list…» (a hívójellista előkészítése…) felirat látható.
- **Megváltozott lokátorok**: ha egy állomás legalább 3 periódusban, 2 különböző percben a CALL3-tól eltérő lokátort ad, az NBMODES frissíti. Egy kis hálózat a valós eredményekből tanul, és csak szigorúbbá válhat.

# Ellenőrző eszközök

## Részletes napló

Minden tesztverzió a `NBMODES-verbose.log` részletes naplót írja az adatmappába (`%LOCALAPPDATA%\NBMODES-IC8TEM`), **UTC** időkkel. Tartalmazza a PC jellemzőit, minden dekódolást, minden automatikus sorrend, Multi Answer, Vadászat és késői fázis döntést, minden megváltoztatott beállítást (előtte → utána) és az erőforrás-méréseket. Ezt kell először elküldeni, ha valami rosszul megy.

A régi sorok a `verbose-archive` mappába kerülnek, naponta egy fájlba; az 1.11.0 óta a **Megtartás az archívumban** értéknél (alapból 30 nap) régebbi fájlok maguktól törlődnek. Az aktuális fájl soha nem törlődik.

## Probléma bejelentése

A **Súgó › Probléma bejelentése…** elkészít egy zipet a részletes naplóval, az ALL.TXT-vel és képernyőképekkel, hogy elküldd IC8TEM-nek.

## Ha az NBMODES nem válaszol

Az 1.11.0 óta az NBMODES figyeli a saját ablakát. Ha **60 másodpercig** lefagyva marad (közvetlenül indítás után, nyitott párbeszédablakkal vagy hosszú műveletek közben tovább vár), magától elkészíti a támogatási csomagot, és az **Asztalra** (vagy a Dokumentumok mappába) menti, majd megnyitja az **«NBMODES is not responding»** (az NBMODES nem válaszol) ablakot, amely megmutatja, hová tette a csomagot: küldd el IC8TEM-nek néhány szóval arról, mit csináltál. Válaszd a **Wait** (Várakozás) gombot (ha az NBMODES magához tér, az ablak magától eltűnik) vagy a **Bezárás** gombot (az NBMODES azonnal bezáródik). Az NBMODES soha nem záródik be magától.

## Erőforrások

A **Súgó › Erőforrások (RAM és CPU)…** minden folyamat RAM- és CPU-használatát a PC százalékában mutatja. 30% felett (60 s átlag) figyelmeztetés indul. Ugyanezek a mérések 5 percenként a naplóban is szerepelnek (`RISORSE` sorok).

## Automatikus frissítések

**Súgó › Automatikus frissítések…** (csak Windowson): az NBMODES kb. 90 másodperccel **minden indítás** után ellenőrzi a GitHubot, majd amíg nyitva van, **24 óránként**; ha a GitHub nem válaszol, egy óra múlva újra próbálja. Az **Ellenőrzés most** mindig működik. Csak a hivatalos verziókat nézi. Az új verziót magától letölti, ellenőrzi (SHA-256), és megkérdezi: «**Install now?**» (Telepítsem most?). Az **Install now** (Telepítés most) választásával az NBMODES bezárul, és **azonnal** újraindul ugyanazzal a rádióval, ha az állomás tétlen. Ha éppen adsz, a TX engedélyezése be van kapcsolva, vagy más ablak van nyitva, egy értesítés megmondja, mit tegyél; ha nem teszel semmit, a frissítés magától elindul, miután az állomás, az egér és a billentyűzet 2 percig tétlen volt. A **Később** választásával a következő indításkor újra megkérdezi. Telepítés előtt biztonsági másolatot készít, és ha valami rosszul sül el, visszatér az előző verzióra. A biztonsági másolat (`.nbm-old` mappa) az új verzió első sikeres indításakor törlődik; ha az új verzió nem indul el, telepítsd újra az előzőt a kiadási oldalról. Adást soha nem szakít meg. GitHub token nem kell. Az 1.9.0-s vagy 1.10.0-s verzióról az 1.19.0-t egyszer kézzel kell telepíteni (lásd a «Hogyan válts az 1.11.0-ra» részt). A beállítás neve **Check, download and verify by itself, then ask before installing** (magától ellenőriz, letölt és hitelesít, majd telepítés előtt kérdez; alapból bekapcsolva).

## Mentett fájlok

A «Mentett fájlok törlése 30 nap után» és a «Mentett WAV fájlok megtartása» csak azokat a fájlokat törli, amelyeknek a nevét a program adta, a mappában lévő más fájlokat soha. Az 1.19.0-s verziótól a mentett WAV fájlok legfeljebb 5 GB-ot foglalnak, vagy az általad választott méretet (**Fájl › Mentés › A mentett WAV fájlok legnagyobb helye**).

## FT8 dekóderek teljesítménytesztje

A **Nézet › FT8 dekóderek teljesítménytesztje…** minden FT8 periódusra megmutatja, honnan származik az egyes dekódolás:

| Oszlop | Jelentés |
|---|---|
| UTC dátum és idő, sáv, MHz, üzemmód | a periódus |
| Dekóder | *beta8* (egyszálú dekóder) vagy *többszálú* |
| Összesen | a periódus összes sora |
| b8 1., 2., 3. menet és b8 összesen | a WSJT-X 3.3.0-beta8 FT8 dekóderének három menete |
| SD | a többszálú dekóder SD dekódere |
| BP+OSD | a többszálú dekóder szokásos LDPC-je |
| FT8S | a többszálú dekóder FT8S dekódere |
| Egyéb | elcsúszás-visszanyerés, NB2, a7, a8 |

A beta8 menetek csak az egyszálú dekóderrel léteznek; az SD, a BP+OSD és az FT8S csak a többszálúval. Az összesítések az ablak alján vannak. Ugyanezek az adatok a **NBMODES-decoder-benchmark.csv** fájlba (az ALL.TXT mellett, Excellel vagy LibreOffice-szal nyitható) és a részletes naplóba (`BENCHMARK DECODER` sorok) is kerülnek. A késői fázis dekódolásait itt nem számolja: azoknak saját `FASE TARDIVA` soraik vannak.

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
| Az ablak nem fér el a képernyőn | *Nézet › A főablak elrendezése › Automatikus* és 1600×900 alatt *Kis képernyő*; vagy a kompakt vagy a JTDX nézet |
| Egy második NBMODES nem tud adni («csak vétel») | Egy másik NBMODES vezérli ugyanazt a rádiót: zárd be, és indítsd újra ezt |
| A rádió nem válaszol, piros mező 45 s után | Húzd ki néhány másodpercre a rádió USB-kábelét (vagy kapcsold ki és be a rádiót): az NBMODES magától újracsatlakozik |
| A program bezáródik vagy lefagy | Ha 60 s-ig lefagy, az «NBMODES is not responding» (az NBMODES nem válaszol) ablak egy zipet készít az Asztalon: küldd el IC8TEM-nek. Egyébként *Súgó › Probléma bejelentése…* és küldd el a zipet |
| Nem érkeznek frissítések (1.9.0 vagy 1.10.0) | Telepítsd az 1.19.0-t egyszer kézzel a GitHubról letöltött x64 vagy x86 telepítővel |

# Hasznos gyorsbillentyűk

| Billentyű | Művelet |
|---|---|
| F1 | WSJT-X online felhasználói útmutató |
| F2 | Beállítások |
| F3 | Gyorsbillentyűk |
| Ctrl+Shift+M | ☰ menü (minden nézetben) |
| Esc | TX leállítása |
| Alt+F1…F6 | TX engedélyezése és Tx1…Tx6 küldése |
| Ctrl+Shift+P | Kompakt nézet |

A teljes lista a **Súgó › Gyorsbillentyűk** és a **Súgó › Speciális egérparancsok** alatt található.

# Köszönetnyilvánítás

Az NBMODES-IC8TEM **IC8TEM** szabad szoftvere (GPL-3.0), amely a következőkre épül:

- K1JT, K9AN, G4WJS és a WSJT csapat **WSJT-X** programja;
- **JTDX** (színek, szűrők, automatikus sorrend, fordítások);
- LZ2HV **MSHV** programja (Multi Answer, meteorszórásos üzemmódok, FT8/FT4 dekóderek);
- **WSJT-Z** és elágazásai (Vadászat WP+);
- **VU2CPL** (ötletek a közös alaphoz);
- IZ6NNH **MadModem** módszere (elcsúszás-visszanyerés).

Külön köszönet a **béta tesztelőknek**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

és minden rádióamatőrnek, aki kipróbálja a tesztverziókat és elküldi a naplóit.
