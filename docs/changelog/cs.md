# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · **Čeština** · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Co je nového v 1.19.0

### Dekódování

- **MSK144:** dekodér MSHV teď pracuje i v MSK144, vedle dekodéru WSJT-X. Nové je také: pomoc dvou známých značek (označení „a2“), hledání slabého signálu pod silným a hlubší oprava chyb. Vše se přidává k tomu, co se dekódovalo dříve.
- **FSK441:** celý řádek „(N)“ s oběma správnými značkami posune QSO dál. Řádky, ve kterých se nedá nic poznat, jsou šedé. **Nepřečtené: N** uchovává posledních 20 nepřečtených pingů: stačí kliknout a zkusí se to znovu.
- **FT8, více slabých signálů:** více průchodů v pozdní fázi, ty náročnější jen na rychlých PC. Signály na hranici jsou šedé s „?“: nespouštějí žádnou automatickou odpověď a neodesílají se na PSK Reporter.
- **FT8, dB jako ve WSJT-X:** reporty vysílané silným stanicím jsou vyšší než dříve.
- **FT4:** o jeden průchod více pro slabé signály a méně práce pro PC. Citlivé jádro je vždy zapnuté a není co vybírat.
- **QO-100 a satelity:** se zapnutou **Korekcí driftu** se zachrání signály FT8, které ujíždějí ve frekvenci, od 144 MHz výše. Ve výchozím stavu vypnuto, jen pro rychlé PC.
- **Q65:** je vidět, kolik period se průměruje. V EME přijde upozornění 10, 3 a 1 minutu před koncem společného okna Měsíce.
- **Jak spolehlivý je řádek:** podržte myš na řádku FT8 nebo FT4 a bublina řekne „jistá“, „dobrá“ nebo „na hranici“.

### Bezpečnost vysílání

- **Hlídač PTT** (Windows): malý samostatný program uvolní PTT, pokud NBMODES spadne nebo je násilně ukončen.
- **TX bez operátora:** zastaví se po tolika minutách, kolik si zvolíte. Ve výchozím stavu vypnuto, v Nastavení › Obecné.
- **Dekodér, který se znovu nespustí:** NBMODES zůstane otevřený, zastaví TX a zkusí to znovu po 5, 15 a 60 sekundách. V MSK144 můžete vysílat dál.
- **Multi Answer** je po spuštění NBMODES vždy vypnutý.
- **Zavření během QSO:** můžete zvolit **Zavřít po skončení QSO**.
- **Hound:** kolik minut se má volat, se nastavuje v Nastavení.

### Okna

- **Nabídka je vždy vidět** (IK0NHT, Pierluigi): políčko, které ji skrývalo, zmizelo.
- **Navázané stanice jsou přeškrtnuté v každé zprávě** (IZ8EDJ, Oreste), nejen v CQ a 73.
- **Upozornění „vás volá“** (IZ0BTV, Simone): s „CQ: Žádný“ zůstává na obrazovce, dokud vás někdo volá. Je-li upozornění víc, střídají se.
- **Dva motivy s vysokým kontrastem**, černý a bílý, a lépe čitelné tmavé motivy.
- **Ctrl a kolečko myši** mění velikost dekódování. Střídavé pozadí řádků je v nabídce Zobrazení.
- **Dvojitý poslech** (IK0NHT): „[S]“ označuje řádky, které slyšel jen SDR. Širokopásmový poslech pokrývá i 160 a 80 metrů.

### Log, síť a soubory

- **eQSL, QRZ a Club Log:** bez sítě QSO čekají a odejdou sama. **Neodesláno** v okně Log ukáže, která chybějí a proč. Po opravě se NBMODES zeptá, zda QSO odeslat znovu.
- **Heslo eQSL** je v systémové klíčence, už ne v čitelné podobě. Pokud se vrátíte ke starší verzi, musíte ho zadat znovu.
- **Státy USA podle pásem:** tabulka navázaných a potvrzených států, v nabídce okna Log.
- **JTAlert a GridTracker** dostávají i řádky skryté filtry. Jiný program už nemůže NBMODES zavřít.
- **KiwiSDR:** co slyší, už nejde na PSK Reporter ani na LiveCQ.
- **Uložené soubory WAV:** nejvýše 5 GB, nebo kolik si zvolíte. Poprvé přijde upozornění tři dny předtím, než se cokoli smaže.
- **Posledních 10 minut zvuku** k novému dekódování. Ve výchozím stavu vypnuto.
- **Poškozené nastavení:** NBMODES sám vrátí kopii z některého z předchozích dnů a oznámí to.
- **Konfigurace WSJT-X** lze importovat jako úplné profily.

### Lehčí

- Jádra MSHV rezervují o 71–78 MB méně paměti a log se na disk zapisuje mnohem méně často.

Tyto funkce byly vyzkoušeny na počítači, zatím ne na pásmu. Pokud je používáte, napište nám, jak to dopadlo.

---

## Co je nového v 1.18.0

### QSO a dekódování

- **Multi Answer, TX, které zůstávalo vypnuté** (IZ0BTV, Simone): NBMODES se teď sám vrací k CQ, i když protistanice nezachytí vaše RR73 a opakuje report. V logu je napsáno, proč se TX vypnulo. RR73 se hned vyšle znovu, i s vypnutým „CQ:“.
- **Multi Answer s několika sloty** (IW0QOX, Andrea): stanice, které už QSO uzavřely, dostanou 73, ne další RR73.
- **Pochybný lokátor:** ve FT8 a FT4 značka „⚠“ ukazuje lokátor daleko od země dané značky. Řádek zůstane, ale nepočítá se jako nový čtverec.
- **Značka a lokátor bez CQ** (IZ7NLJ, Fabio): „IZ0DZX JN61“ se už nezobrazuje jako Japonsko; země se určí podle značky.
- **Dvojklik na 73 složené značky** (IZ7NLJ): na řádku jako „IU5SEY/7 \<E21EIC\> 73“ se teď volá E21EIC. Dříve zůstával předchozí DX a 73 dostal on.
- **MSK144:** ještě jeden pokus u pingů, kde se posouvá fáze signálu. Přidává se k dosavadnímu dekodéru a nemění ho.
- **FSK441, druhý dekodér (N):** teď ve výchozím stavu zapnutý, jednou se zapne i těm, kdo aktualizují. Když ho vypnete, zůstane vypnutý.
- **FT8, méně chybných reportů:** zmizely ty, které si dekodér přenášel z předchozí periody.
- **Upozornění na Hound:** zpráva vám řekne, že je Hound nebo SuperHound zapnutý na běžné volací frekvenci FT8.

### Okna

- **Okna se lépe přizpůsobují:** stejná velikost dá vždy stejný vzhled a tlačítka se zúží, místo aby vyjela z okraje.
- **Stejné ovládání v každém zobrazení.** Ovládání jednoho režimu je vidět jen v tomto režimu.
- **Počítadlo QSO a čtverců** pro používaný režim.
- **Okno logu seřazené podle data a času** (IC8FAX).
- **Barva na každém řádku** (IK3BNO, Emiliano): ve výchozím stavu zapnutá, jednou se zapne i těm, kdo aktualizují.
- **Vodopád se stupnicí nahoře** (IC8AIK, Mario): podle vaší volby, v tlačítku čar a času spektra.
- **Tmavé motivy:** zelená „již navázáno“ je tmavší a text je čitelný.
- **Menší značky mezi \< \>** (IZ7NLJ): volba v nabídce Zobrazení, ve výchozím stavu vypnutá. Dlouhé řádky zaberou méně místa a země se lépe čte.
- **Seznam frekvencí** (IZ7NLJ): v Nastavení › Obecné si zvolíte jeho písmo a zarovnání. Stránka Frekvence má tři vnitřní karty a filtry Pásmo a Režim a je čitelná i při 1024x768.
- **Zobrazení JTDX** (IZ7NLJ): lištu mezi dvěma okny dekódování lze přetáhnout dál doprava.

### Rádio a SDR

- **Kliknutí na režim** (IK0NHT, Pierluigi): vrátí rádio do datového režimu, pokud ho jiný program nechal v LSB nebo CW.
- **IC-7610 jako SDR** (IK0XBX): jediná položka „IC-7610 (automaticky)“ sama najde správnou cestu.
- **KiwiSDR a síťové SDR:** vložte adresu webové stránky; poslední a oblíbené přijímače se pamatují.
- **MAP65 a QMAP s více přijímači:** RTL-SDR, Airspy, HackRF, SoapySDR a HPSDR, i se dvěma anténami. Linrad funguje jako dříve. Sledují rádio, i když je SDR na jeho výstupu IF.
- **Široké pásmo na kartách** (IK0NHT): KV a 50 MHz, VKV s transvertorem, MAP65 a QMAP, každá s vlastními kanály.
- **MSKMAP, experimentální:** samostatný program, který dekóduje MSK144 v celé šířce SDR. Dvakrát klikněte na stanici a NBMODES na ni přejde s vyplněnou značkou; TX zapnete vy.
- **Profily** (DK5EW): značka a lokátor jsou už vyplněné a tlačítko vytvoří profil pro další rádio. **Změnit na profil pro jedno rádio…** dá vlastní rádio a zvuk profilu, který měnil jen značku.

### Síť a log

- **LiveCQ od N6NU:** můžete posílat svá dekódování a číst cizí. Ve výchozím stavu vypnuto.
- **DX cluster** (IC8FAX): volba písma, nastavení ve stejném okně, automatický spot každého QSO (ve výchozím stavu vypnutý).
- **LoTW** (DD0VF, Steffen): koncové datum podle vaší volby a možnosti se otevřou i z Filtrů.
- **QRZ a Club Log** (IU8MHG, Gianni): mezery zkopírované s klíčem se odstraní a klíč lze znovu zadat z nabídky.
- **Import QSO z Log4OM a CQRLOG:** frekvence, den a čas jsou správně. Pokud jste už importovali z CQRLOG nebo jiného logu SQLite, před novým importem tato QSO odstraňte, jinak je budete mít dvakrát.
- **Přesnější stát USA:** když čtverec zasahuje do více států, použije se lokátor z CALL3 a stát se zapíše i do logu. **Doplnit chybějící státy USA…** v nabídce okna Log doplní stará QSO: ukáže počty a nejdřív se zeptá.
- **Uložené soubory WAV** i jen na **1 den**: Soubor › Uložit › Uchovávat uložené soubory WAV.

### Lehčí

- Hodinové ukládání CALL3.TXT se zkrátilo z asi 3,5 na 0,3 sekundy. Panel ovládání se už neměří znovu při každém začátku a konci TX. Mimo FT8 a FT4 se uvolní asi 50 MB.

Tyto funkce byly vyzkoušeny na počítači, zatím ne na pásmu. Pokud je používáte, napište nám, jak to dopadlo.
