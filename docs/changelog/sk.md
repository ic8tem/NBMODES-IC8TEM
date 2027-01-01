# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · **Slovenčina** · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Čo je nové v 1.19.0

### Dekódovanie

- **MSK144:** dekodér MSHV teraz pracuje aj v MSK144, vedľa dekodéra WSJT-X. Nové je aj: pomoc dvoch známych značiek (označenie „a2“), hľadanie slabého signálu pod silným a hlbšia oprava chýb. Všetko sa pridáva k tomu, čo sa dekódovalo predtým.
- **FSK441:** celý riadok „(N)“ s oboma správnymi značkami posunie QSO ďalej. Riadky, v ktorých sa nedá nič rozpoznať, sú sivé. **Neprečítané: N** uchováva posledných 20 neprečítaných pingov: stačí kliknúť a skúsi sa to znova.
- **FT8, viac slabých signálov:** viac prechodov v neskorej fáze, tie náročnejšie len na rýchlych PC. Signály na hranici sú sivé s „?“: nespúšťajú žiadnu automatickú odpoveď a neodosielajú sa na PSK Reporter.
- **FT8, dB ako vo WSJT-X:** reporty vysielané silným staniciam sú vyššie ako predtým.
- **FT4:** o jeden prechod viac pre slabé signály a menej práce pre PC. Citlivé jadro je vždy zapnuté a netreba nič vyberať.
- **QO-100 a satelity:** so zapnutou **Korekciou driftu** sa zachránia signály FT8, ktoré sa posúvajú vo frekvencii, od 144 MHz vyššie. Predvolene vypnuté, len pre rýchle PC.
- **Q65:** vidno, koľko periód sa priemeruje. V EME príde upozornenie 10, 3 a 1 minútu pred koncom spoločného okna Mesiaca.
- **Aký spoľahlivý je riadok:** podržte myš na riadku FT8 alebo FT4 a bublina povie „istá“, „dobrá“ alebo „na hranici“.

### Bezpečnosť vysielania

- **Strážca PTT** (Windows): malý samostatný program uvoľní PTT, ak NBMODES spadne alebo je násilne ukončený.
- **TX bez operátora:** zastaví sa po toľkých minútach, koľko si zvolíte. Predvolene vypnuté, v Nastavenia › Všeobecné.
- **Dekodér, ktorý sa znova nespustí:** NBMODES zostane otvorený, zastaví TX a skúsi to znova po 5, 15 a 60 sekundách. V MSK144 môžete vysielať ďalej.
- **Multi Answer** je po spustení NBMODES vždy vypnutý.
- **Zatvorenie počas QSO:** môžete zvoliť **Zavrieť po skončení QSO**.
- **Hound:** koľko minút sa má volať, sa nastavuje v Nastaveniach.

### Okná

- **Ponuka je vždy viditeľná** (IK0NHT, Pierluigi): políčko, ktoré ju skrývalo, už nie je.
- **Spojené stanice sú prečiarknuté v každej správe** (IZ8EDJ, Oreste), nielen v CQ a 73.
- **Upozornenie „vás volá“** (IZ0BTV, Simone): s „CQ: žiadny“ zostáva na obrazovke, kým vás niekto volá. Ak je upozornení viac, striedajú sa.
- **Dva motívy s vysokým kontrastom**, čierny a biely, a lepšie čitateľné tmavé motívy.
- **Ctrl a koliesko myši** menia veľkosť dekódovaní. Striedavé pozadie riadkov je v ponuke Zobrazenie.
- **Dvojité počúvanie** (IK0NHT): „[S]“ označuje riadky, ktoré počul len SDR. Širokopásmové počúvanie pokrýva aj 160 a 80 metrov.

### Log, sieť a súbory

- **eQSL, QRZ a Club Log:** bez siete QSO čakajú a odídu samy. **Neodoslané** v okne Log ukáže, ktoré chýbajú a prečo. Po oprave sa NBMODES spýta, či QSO odoslať znova.
- **Heslo eQSL** je v systémovej kľúčenke, už nie v čitateľnej podobe. Ak sa vrátite k staršej verzii, musíte ho zadať znova.
- **Štáty USA podľa pásiem:** tabuľka spojených a potvrdených štátov, v ponuke okna Log.
- **JTAlert a GridTracker** dostávajú aj riadky skryté filtrami. Iný program už nemôže NBMODES zatvoriť.
- **KiwiSDR:** čo počuje, už nejde na PSK Reporter ani na LiveCQ.
- **Uložené súbory WAV:** najviac 5 GB alebo koľko si zvolíte. Prvýkrát príde upozornenie tri dni predtým, než sa čokoľvek vymaže.
- **Posledných 10 minút zvuku** na nové dekódovanie. Predvolene vypnuté.
- **Poškodené nastavenia:** NBMODES sám vráti kópiu z niektorého predchádzajúceho dňa a oznámi to.
- **Konfigurácie WSJT-X** možno importovať ako úplné profily.

### Ľahšie

- Jadrá MSHV rezervujú o 71–78 MB menej pamäte a log sa na disk zapisuje oveľa zriedkavejšie.

Tieto funkcie boli vyskúšané na počítači, zatiaľ nie na pásme. Ak ich používate, napíšte nám, ako to dopadlo.

---

## Čo je nové v 1.18.0

### QSO a dekódovanie

- **Multi Answer, TX, ktoré zostávalo vypnuté** (IZ0BTV, Simone): NBMODES sa teraz sám vráti k CQ, aj keď protistanica nezachytí vaše RR73 a opakuje report. V logu je napísané, prečo sa TX vyplo. RR73 sa hneď vyšle znova, aj s vypnutým „CQ:“.
- **Multi Answer s viacerými slotmi** (IW0QOX, Andrea): stanice, ktoré už QSO uzavreli, dostanú 73, nie ďalšie RR73.
- **Pochybný lokátor:** vo FT8 a FT4 značka „⚠“ ukazuje lokátor ďaleko od krajiny danej značky. Riadok zostane, ale nepočíta sa ako nový štvorec.
- **Značka a lokátor bez CQ** (IZ7NLJ, Fabio): „IZ0DZX JN61“ sa už nezobrazuje ako Japonsko; krajina sa určí podľa značky.
- **Dvojklik na 73 zloženej značky** (IZ7NLJ): na riadku ako „IU5SEY/7 \<E21EIC\> 73“ sa teraz volá E21EIC. Predtým zostával predchádzajúci DX a 73 dostal on.
- **MSK144:** ešte jeden pokus pri pingoch, kde sa posúva fáza signálu. Pridáva sa k doterajšiemu dekodéru a nemení ho.
- **FSK441, druhý dekodér (N):** teraz predvolene zapnutý, raz sa zapne aj tým, ktorí aktualizujú. Ak ho vypnete, zostane vypnutý.
- **FT8, menej chybných reportov:** zmizli tie, ktoré si dekodér prenášal z predchádzajúcej periódy.
- **Upozornenie na Hound:** správa vám povie, že je Hound alebo SuperHound zapnutý na bežnej volacej frekvencii FT8.

### Okná

- **Okná sa lepšie prispôsobujú:** rovnaká veľkosť dá vždy rovnaký vzhľad a tlačidlá sa zúžia, namiesto toho, aby vyšli za okraj.
- **Rovnaké ovládanie v každom zobrazení.** Ovládanie jedného režimu vidno len v tomto režime.
- **Počítadlo QSO a štvorcov** pre používaný režim.
- **Okno logu zoradené podľa dátumu a času** (IC8FAX).
- **Farba na každom riadku** (IK3BNO, Emiliano): predvolene zapnutá, raz sa zapne aj tým, ktorí aktualizujú.
- **Vodopád so stupnicou hore** (IC8AIK, Mario): podľa vašej voľby, v tlačidle čiar a času spektra.
- **Tmavé motívy:** zelená „už spojené“ je tmavšia a text je čitateľný.
- **Menšie značky medzi \< \>** (IZ7NLJ): voľba v ponuke Zobrazenie, predvolene vypnutá. Dlhé riadky zaberú menej miesta a krajina sa ľahšie číta.
- **Zoznam frekvencií** (IZ7NLJ): v Nastavenia › Všeobecné si zvolíte jeho písmo a zarovnanie. Stránka Frekvencie má tri vnútorné karty a filtre Pásmo a Režim a je čitateľná aj pri 1024x768.
- **Zobrazenie JTDX** (IZ7NLJ): lištu medzi dvoma oknami dekódovaní možno potiahnuť ďalej doprava.

### Rádio a SDR

- **Kliknutie na režim** (IK0NHT, Pierluigi): vráti rádio do dátového režimu, ak ho iný program nechal v LSB alebo CW.
- **IC-7610 ako SDR** (IK0XBX): jediná položka „IC-7610 (automaticky)“ sama nájde správnu cestu.
- **KiwiSDR a sieťové SDR:** vložte adresu webovej stránky; posledné a obľúbené prijímače sa pamätajú.
- **MAP65 a QMAP s viacerými prijímačmi:** RTL-SDR, Airspy, HackRF, SoapySDR a HPSDR, aj s dvoma anténami. Linrad funguje ako predtým. Sledujú rádio, aj keď je SDR na jeho výstupe IF.
- **Široké pásmo na kartách** (IK0NHT): KV a 50 MHz, VKV s transvertorom, MAP65 a QMAP, každá s vlastnými kanálmi.
- **MSKMAP, experimentálny:** samostatný program, ktorý dekóduje MSK144 v celej šírke SDR. Dvakrát kliknite na stanicu a NBMODES na ňu prejde s vyplnenou značkou; TX zapnete vy.
- **Profily** (DK5EW): značka a lokátor sú už vyplnené a tlačidlo vytvorí profil pre ďalšie rádio. **Zmeniť na profil pre jedno rádio…** dá vlastné rádio a zvuk profilu, ktorý menil len značku.

### Sieť a log

- **LiveCQ od N6NU:** môžete posielať svoje dekódovania a čítať cudzie. Predvolene vypnuté.
- **DX cluster** (IC8FAX): voľba písma, nastavenia v tom istom okne, automatický spot každého QSO (predvolene vypnutý).
- **LoTW** (DD0VF, Steffen): koncový dátum podľa vašej voľby a možnosti sa otvoria aj z Filtrov.
- **QRZ a Club Log** (IU8MHG, Gianni): medzery skopírované s kľúčom sa odstránia a kľúč možno znova zadať z ponuky.
- **Import QSO z Log4OM a CQRLOG:** frekvencia, deň a čas sú správne. Ak ste už importovali z CQRLOG alebo iného logu SQLite, pred novým importom tieto QSO odstráňte, inak ich budete mať dvakrát.
- **Presnejší štát USA:** keď štvorec zasahuje do viacerých štátov, použije sa lokátor z CALL3 a štát sa zapíše aj do logu. **Doplniť chýbajúce štáty USA…** v ponuke okna Log doplní staré QSO: ukáže počty a najprv sa spýta.
- **Uložené súbory WAV** aj len na **1 deň**: Súbor › Uložiť › Ponechať uložené súbory WAV.

### Ľahšie

- Hodinové ukladanie CALL3.TXT sa skrátilo z asi 3,5 na 0,3 sekundy. Panel ovládania sa už nemeria znova pri každom začiatku a konci TX. Mimo FT8 a FT4 sa uvoľní asi 50 MB.

Tieto funkcie boli vyskúšané na počítači, zatiaľ nie na pásme. Ak ich používate, napíšte nám, ako to dopadlo.
