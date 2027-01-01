# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · **Magyar** · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Újdonságok az 1.19.0-s verzióban

### Dekódolás

- **MSK144:** az MSHV dekódere most MSK144-ben is dolgozik, a WSJT-X-é mellett. További újdonság: segítség a két ismert hívójelből («a2» jel), a gyenge jel keresése az erős alatt, és mélyebb hibajavítás. Mindez hozzáadódik ahhoz, amit a program eddig is dekódolt.
- **FSK441:** egy teljes «(N)» sor a két helyes hívójellel továbbviszi a QSO-t. A semmi felismerhetőt nem tartalmazó sorok szürkék. A **Nem olvasott: N** megőrzi az utolsó 20 el nem olvasott pinget: egy kattintással újra próbálhatod.
- **FT8, több gyenge jel:** több menet a késői fázisban, a nehezebbek csak gyors PC-ken. A határeset jelek szürkék, «?» jellel: nem indítanak automatikus választ, és nem mennek a PSK Reporterre.
- **FT8, a WSJT-X-ével egyező dB:** az erős állomásoknak küldött riportok magasabbak, mint korábban.
- **FT4:** eggyel több menet a gyenge jelekhez, és kevesebb munka a PC-nek. Az érzékeny motor mindig be van kapcsolva, nincs mit választani.
- **QO-100 és műholdak:** bekapcsolt **Drift helyreállítás** mellett a program 144 MHz-től felfelé visszanyeri a frekvenciában elcsúszó FT8 jeleket. Alapból kikapcsolva, csak gyors PC-khez.
- **Q65:** látszik, hány periódus átlagolódik. EME-ben figyelmeztetés jön 10, 3 és 1 perccel a közös Hold-ablak vége előtt.
- **Mennyire biztos egy sor:** vidd az egeret egy FT8 vagy FT4 sor fölé, és a buboréksúgó kiírja: «biztos», «jó» vagy «határeset».

### Az adás biztonsága

- **PTT-őr** (Windows): egy kis külön program elengedi a PTT-t, ha az NBMODES összeomlik vagy erőszakkal bezárják.
- **TX operátor nélkül:** az általad választott számú perc után leáll. Alapból kikapcsolva, a Beállítások › Általános lapon.
- **Nem újrainduló dekóder:** az NBMODES nyitva marad, leállítja a TX-et, és 5, 15, majd 60 másodperc múlva újra próbálkozik. MSK144-ben tovább adhatsz.
- A **Multi Answer** mindig ki van kapcsolva, amikor az NBMODES elindul.
- **Bezárás QSO közben:** választhatod a **Bezárás a QSO végén** lehetőséget.
- **Hound:** a hívás percei a Beállításokban adhatók meg.

### Ablakok

- **Mindig látható menü** (IK0NHT, Pierluigi): az a jelölőnégyzet, amely elrejtette, megszűnt.
- **A már dolgozott állomások minden üzenetben áthúzva** (IZ8EDJ, Oreste), nem csak CQ-ban és 73-ban.
- **«Hív téged» figyelmeztetés** (IZ0BTV, Simone): a «CQ: nincs» beállításnál a képernyőn marad, amíg valaki hív. Ha több figyelmeztetés van, felváltva látszanak.
- **Két nagy kontrasztú téma**, fekete és fehér, és jobban olvasható sötét témák.
- **A Ctrl és az egérgörgő** a dekódolások méretét változtatja. A váltakozó sorárnyékolás a Nézet menüben van.
- **Kettős vétel** (IK0NHT): az «[S]» azokat a sorokat jelöli, amelyeket csak az SDR hallott. A szélessávú vétel a 160 és a 80 méterre is kiterjed.

### Napló, hálózat és fájlok

- **eQSL, QRZ és Club Log:** hálózat nélkül a QSO-k várnak, majd maguktól elmennek. A Napló ablakban az **El nem küldött** megmondja, melyek hiányoznak és miért. Javítás után az NBMODES megkérdezi, újraküldje-e a QSO-t.
- **Az eQSL jelszó** a rendszer kulcstartójában van, már nem olvasható szövegként. Ha visszatérsz egy régebbi verzióra, újra be kell írnod.
- **USA-államok sávonként:** táblázat a dolgozott és a visszaigazolt államokról, a Napló ablak menüjében.
- **A JTAlert és a GridTracker** a szűrők által elrejtett sorokat is megkapja. Más program már nem tudja bezárni az NBMODES-t.
- **KiwiSDR:** amit hall, az már nem megy a PSK Reporterre és a LiveCQ-ra.
- **Mentett WAV fájlok:** legfeljebb 5 GB, vagy az általad választott méret. Első alkalommal három nappal a törlés előtt figyelmeztetés jön.
- **Az utolsó 10 perc hangja** újra dekódolható. Alapból kikapcsolva.
- **Sérült beállítások:** az NBMODES magától visszaállítja egy korábbi nap másolatát, és szól róla.
- **A WSJT-X konfigurációi** teljes profilként importálhatók.

### Könnyedebb

- Az MSHV motorjai 71-78 MB-tal kevesebb memóriát foglalnak, és a program naplója sokkal ritkábban íródik a lemezre.

Ezeket a funkciókat PC-n teszteltük, adásban még nem. Ha használod őket, kérjük, írd meg, hogyan sikerült.

---

## Újdonságok az 1.18.0-s verzióban

### QSO-k és dekódolás

- **Multi Answer, kikapcsolva maradó TX** (IZ0BTV, Simone): az NBMODES most magától visszatér a CQ-hoz, akkor is, ha a másik állomás nem veszi az RR73-adat, és megismétli a riportot. A napló leírja, miért kapcsolt ki a TX. Az RR73 azonnal újra kimegy, kikapcsolt «CQ:» mellett is.
- **Multi Answer több slottal** (IW0QOX, Andrea): azok az állomások, amelyek már lezárták a QSO-t, 73-at kapnak, nem újabb RR73-at.
- **Kétes lokátor:** FT8 és FT4 módban egy «⚠» jel mutatja azt a lokátort, amely messze van a hívójel országától. A sor megmarad, de nem számít új négyzetnek.
- **Hívójel és lokátor CQ nélkül** (IZ7NLJ, Fabio): az «IZ0DZX JN61» már nem Japánként jelenik meg; az ország a hívójelé.
- **Dupla kattintás egy összetett hívójel 73-jára** (IZ7NLJ): egy «IU5SEY/7 \<E21EIC\> 73» sornál most az E21EIC-et hívja. Korábban az előző DX maradt, és az kapta a 73-at.
- **MSK144:** még egy próbálkozás azoknál a pingeknél, ahol a jel fázisa elmozdul. A korábbi dekódert egészíti ki, anélkül hogy megváltoztatná.
- **FSK441, második dekóder (N):** most alapból bekapcsolva, és egyszer a frissítőknél is bekapcsol. Ha kikapcsolod, kikapcsolva marad.
- **FT8, kevesebb hibás riport:** eltűntek azok, amelyeket a dekóder az előző periódusból hozott át.
- **Hound figyelmeztetés:** üzenet szól, ha a Hound vagy a SuperHound be van kapcsolva a szokásos FT8 hívófrekvencián.

### Ablakok

- **Jobban alkalmazkodó ablakok:** azonos méretnél mindig ugyanaz a kinézet, és a gombok összébb húzódnak, ahelyett hogy kilógnának a szélen.
- **Ugyanazok a parancsok minden nézetben.** Az egyetlen üzemmódhoz tartozók csak abban az üzemmódban látszanak.
- **QSO- és négyzetszámláló** a használt üzemmódhoz.
- **A Log ablak dátum és idő szerint rendezve** (IC8FAX).
- **Szín minden sorban** (IK3BNO, Emiliano): alapból bekapcsolva, és egyszer a frissítőknél is.
- **Vízesés felül lévő skálával** (IC8AIK, Mario): választható, a spektrum vonalak és idő gombjában.
- **Sötét témák:** a «már dolgozott» zöldje sötétebb, a szöveg olvasható.
- **Kisebb hívójelek a \< \> között** (IZ7NLJ): választható a Nézet menüben, alapból kikapcsolva. A hosszú sorok kevesebb helyet foglalnak, és az ország jobban olvasható.
- **Frekvenciák listája** (IZ7NLJ): a Beállítások › Általános lapon megadhatod a betűtípusát és az igazítását. A Frekvenciák lapon három belső fül, valamint Sáv és Mód szűrő van, és 1024x768-on is olvasható.
- **JTDX nézet** (IZ7NLJ): a két dekódolási ablak közötti elválasztó tovább húzható jobbra.

### Rádió és SDR

- **Kattintás az üzemmódra** (IK0NHT, Pierluigi): visszaállítja a rádiót adat üzemmódba, ha egy másik program LSB-ben vagy CW-ben hagyta.
- **IC-7610 SDR-ként** (IK0XBX): egyetlen bejegyzés, az «IC-7610 (automatikus)», magától megtalálja a megfelelő utat.
- **KiwiSDR és hálózati SDR-ek:** illeszd be a weboldal címét; a legutóbb használt és a kedvenc vevők megmaradnak.
- **MAP65 és QMAP több vevővel:** RTL-SDR, Airspy, HackRF, SoapySDR és HPSDR, két antennával is. A Linrad a korábbiak szerint működik. Akkor is követik a rádiót, ha az SDR annak KF kimenetén van.
- **Széles sáv füleken** (IK0NHT): HF és 50 MHz, VHF transzverterrel, MAP65 és QMAP, mindegyik a saját csatornáival.
- **MSKMAP, kísérleti:** külön program, amely az SDR teljes szélességében dekódolja az MSK144-et. Kattints duplán egy állomásra, és az NBMODES odahangol, a hívójelet kitöltve; a TX-et te kapcsolod be.
- **Profilok** (DK5EW): a hívójel és a lokátor már ki van töltve, és egy gomb elkészíti a profilt egy másik rádióhoz. Az **Átalakítás egy rádió profiljává…** saját rádiót és hangot ad annak a profilnak, amely csak a hívójelet cserélte.

### Hálózat és napló

- **N6NU LiveCQ-ja:** elküldheted a saját dekódolásaidat, és olvashatod másokét. Alapból kikapcsolva.
- **DX cluster** (IC8FAX): választható betűtípus, beállítások ugyanabban az ablakban, minden QSO automatikus spotja (alapból kikapcsolva).
- **LoTW** (DD0VF, Steffen): tetszőleges záródátum, és a lehetőségek a Szűrőkből is megnyílnak.
- **QRZ és Club Log** (IU8MHG, Gianni): a kulccsal együtt másolt szóközök törlődnek, és a kulcs a menüből újra beírható.
- **QSO-k importálása Log4OM-ból és CQRLOG-ból:** a frekvencia, a nap és az idő helyes. Ha már importáltál CQRLOG-ból vagy más SQLite naplóból, az új importálás előtt töröld azokat a QSO-kat, különben kétszer szerepelnek.
- **Pontosabb USA-állam:** ha egy négyzet több államra is kiterjed, a program a CALL3 lokátorát használja, és az állam a naplóba is bekerül. A **Hiányzó USA-államok kitöltése…** a Napló ablak menüjében kiegészíti a régi QSO-kat: előbb megmutatja a számokat, és rákérdez.
- **Mentett WAV fájlok** akár csak **1 napig** is: Fájl › Mentés › Mentett WAV fájlok megtartása.

### Könnyedebb

- A CALL3.TXT óránkénti mentése kb. 3,5 másodpercről 0,3 másodpercre csökkent. A parancspanelt a program már nem méri újra a TX minden elején és végén. Az FT8-on és FT4-en kívül kb. 50 MB szabadul fel.

Ezeket a funkciókat PC-n teszteltük, adásban még nem. Ha használod őket, kérjük, írd meg, hogyan sikerült.
