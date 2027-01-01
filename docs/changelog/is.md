# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · **Íslenska** · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Nýtt í 1.19.0

### Afkóðun

- **MSK144:** MSHV afkóðarinn vinnur nú líka í MSK144, við hlið afkóðara WSJT-X. Einnig nýtt: hjálp frá kallmerkjunum tveimur sem eru þekkt (merkið «a2»), leit að veika merkinu undir því sterka og dýpri villuleiðrétting. Allt bætist þetta við það sem áður var afkóðað.
- **FSK441:** heil «(N)» lína með báðum réttu kallmerkjunum færir QSO áfram. Línur án nokkurs sem þekkja má eru gráar. **Ólesin: N** geymir síðustu 20 pingin sem ekki voru lesin: einn smellur reynir aftur.
- **FT8, fleiri veik merki:** fleiri umferðir í síðbúna fasanum, þær þyngri aðeins á hröðum tölvum. Merki á mörkunum eru grá með «?»: þau setja ekkert sjálfvirkt svar af stað og fara ekki til PSK Reporter.
- **FT8, dB eins og í WSJT-X:** skýrslur til sterkra stöðva eru hærri en áður.
- **FT4:** ein umferð í viðbót fyrir veik merki og minni vinna fyrir tölvuna. Næma vélin er alltaf á og ekkert þarf að velja.
- **QO-100 og gervihnettir:** þegar kveikt er á **Rekleiðrétting** nást aftur FT8 merki sem reka í tíðni, frá 144 MHz og upp úr. Sjálfgefið af, aðeins fyrir hraðar tölvur.
- **Q65:** þú sérð hve mörg tímabil eru í meðaltalinu. Í EME kemur viðvörun 10, 3 og 1 mínútu áður en sameiginlega tunglglugganum lýkur.
- **Hve örugg lína er:** haltu músinni kyrri yfir FT8 eða FT4 línu og ábendingin segir «örugg», «góður» eða «á mörkunum».

### Öryggi við sendingu

- **PTT-vörður** (Windows): lítið sérstakt forrit sleppir PTT ef NBMODES hrynur eða er þvingað til að loka.
- **TX án stjórnanda:** stöðvast eftir þann mínútufjölda sem þú velur. Sjálfgefið af, í Stillingar › Almennt.
- **Afkóðari sem fer ekki aftur í gang:** NBMODES helst opið, stöðvar TX og reynir aftur eftir 5, 15 og 60 sekúndur. Í MSK144 geturðu haldið áfram að senda.
- **Multi Answer** er alltaf slökkt þegar NBMODES ræsist.
- **Lokað meðan á QSO stendur:** þú getur valið **Loka í lok QSO**.
- **Hound:** hve margar mínútur er kallað er valið í Stillingum.

### Gluggar

- **Valmyndin alltaf sýnileg** (IK0NHT, Pierluigi): reiturinn sem faldi hana er horfinn.
- **Unnar stöðvar yfirstrikaðar í öllum skilaboðum** (IZ8EDJ, Oreste), ekki aðeins í CQ og 73.
- **Viðvörunin «kallar á þig»** (IZ0BTV, Simone): með «CQ: Ekkert» helst hún á skjánum meðan einhver kallar á þig. Ef viðvaranirnar eru fleiri birtast þær til skiptis.
- **Tvö þemu með miklum birtuskilum**, svart og hvítt, og dökk þemu sem auðveldara er að lesa.
- **Ctrl og músarhjólið** breyta stærð afkóðananna. Skygging annarrar hverrar línu er í valmyndinni Skoða.
- **Tvöföld hlustun** (IK0NHT): «[S]» merkir línurnar sem aðeins SDR heyrði. Breiðbandshlustun nær nú líka yfir 160 og 80 metra.

### Logg, net og skrár

- **eQSL, QRZ og Club Log:** án nets bíða QSO og fara síðan af sjálfu sér. **Ósend** í Log-glugganum segir hver vantar og hvers vegna. Eftir leiðréttingu spyr NBMODES hvort senda eigi QSO aftur.
- **Lykilorð eQSL** er í lyklakippu kerfisins, ekki lengur sem læsilegur texti. Ef þú ferð aftur í eldri útgáfu þarftu að slá það inn á ný.
- **Bandarísk ríki eftir böndum:** tafla yfir unnin og staðfest ríki, í valmynd Log-gluggans.
- **JTAlert og GridTracker** fá líka línurnar sem síurnar fela. Annað forrit getur ekki lengur lokað NBMODES.
- **KiwiSDR:** það sem hann heyrir fer ekki lengur til PSK Reporter eða LiveCQ.
- **Vistaðar WAV-skrár:** mest 5 GB, eða sú stærð sem þú velur. Í fyrsta skiptið kemur viðvörun þremur dögum áður en nokkru er eytt.
- **Síðustu 10 mínútur af hljóði** til að afkóða aftur. Sjálfgefið af.
- **Skemmdar stillingar:** NBMODES setur sjálft aftur inn afrit frá fyrri degi og lætur þig vita.
- **Uppsetningar WSJT-X** má flytja inn sem heil snið.

### Léttara

- MSHV vélarnar taka frá 71-78 MB minna minni og loggið er skrifað mun sjaldnar á diskinn.

Þessir eiginleikar hafa verið prófaðir á tölvu, ekki enn í loftinu. Ef þú notar þá, segðu okkur endilega hvernig gekk.

---

## Nýtt í 1.18.0

### QSO og afkóðun

- **Multi Answer, TX sem hélst af** (IZ0BTV, Simone): NBMODES fer nú sjálft aftur í CQ, líka þegar hin stöðin missir af RR73 frá þér og endurtekur skýrsluna. Loggið segir hvers vegna slokknaði á TX. RR73 er sent strax aftur, líka þegar «CQ:» er af.
- **Multi Answer með nokkrum raufum** (IW0QOX, Andrea): stöðvar sem hafa þegar lokið QSO fá 73, ekki annað RR73.
- **Vafasamur reitur:** í FT8 og FT4 sýnir «⚠» merki reit sem er langt frá landi kallmerkisins. Línan helst, en telst ekki sem nýr reitur.
- **Kallmerki og reitur án CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» er ekki lengur sýnt sem Japan; landið er land kallmerkisins.
- **Tvísmellur á 73 frá samsettu kallmerki** (IZ7NLJ): á línu eins og «IU5SEY/7 \<E21EIC\> 73» er nú kallað á E21EIC. Áður hélst fyrri DX inni og fékk 73.
- **MSK144:** ein tilraun í viðbót á pingum þar sem fasi merkisins færist til. Hún bætist við fyrri afkóðarann án þess að breyta honum.
- **FSK441, annar afkóðari (N):** nú sjálfgefið á, og kveikt á honum einu sinni hjá þeim sem uppfæra. Ef þú slekkur á honum helst hann af.
- **FT8, færri rangar skýrslur:** þær sem afkóðarinn flutti með sér úr fyrra tímabili eru horfnar.
- **Hound viðvörun:** skilaboð láta þig vita ef Hound eða SuperHound er á á venjulegri FT8 kalltíðni.

### Gluggar

- **Gluggar sem laga sig betur að:** sama stærð gefur alltaf sama útlit, og hnappar mjókka í stað þess að fara út fyrir brúnina.
- **Sömu skipanir í öllum sýnum.** Þær sem tilheyra einum ham birtast aðeins í þeim ham.
- **Teljari fyrir QSO og reiti** í þeim ham sem er í notkun.
- **Log-glugginn raðaður eftir dagsetningu og tíma** (IC8FAX).
- **Litur á öllum línum** (IK3BNO, Emiliano): sjálfgefið á, og kveikt á honum einu sinni hjá þeim sem uppfæra.
- **Fossafall með kvarðann efst** (IC8AIK, Mario): að eigin vali, í hnappnum fyrir línur og tíma í rófinu.
- **Dökk þemu:** græni liturinn fyrir «unnið áður» er dekkri og textinn læsilegur.
- **Minni kallmerki milli \< \>** (IZ7NLJ): val í valmyndinni Skoða, sjálfgefið af. Langar línur taka minna pláss og auðveldara er að lesa landið.
- **Tíðnilistinn** (IZ7NLJ): í Stillingar › Almennt velur þú letur hans og jöfnun. Síðan Tíðnir er með þrjá innri flipa og síurnar Band og Hamur, og er læsileg jafnvel á 1024x768.
- **JTDX-sýn** (IZ7NLJ): stikuna milli afkóðunarglugganna tveggja má draga lengra til hægri.

### Talstöð og SDR

- **Smellur á haminn** (IK0NHT, Pierluigi): setur talstöðina aftur í gagnaham ef annað forrit skildi hana eftir í LSB eða CW.
- **IC-7610 sem SDR** (IK0XBX): eitt val, «IC-7610 (sjálfvirkt)», finnur sjálft réttu leiðina.
- **KiwiSDR og SDR á neti:** límdu inn slóð vefsíðunnar; nýleg viðtæki og uppáhaldsviðtæki eru geymd.
- **MAP65 og QMAP með fleiri viðtækjum:** RTL-SDR, Airspy, HackRF, SoapySDR og HPSDR, líka með tveimur loftnetum. Linrad virkar eins og áður. Þau fylgja talstöðinni jafnvel þegar SDR er á millitíðniútgangi hennar.
- **Breiðband í flipum** (IK0NHT): HF og 50 MHz, VHF með transverter, MAP65 og QMAP, hvert með sínar eigin rásir.
- **MSKMAP, á tilraunastigi:** sérstakt forrit sem afkóðar MSK144 yfir alla breidd SDR. Tvísmelltu á stöð og NBMODES fer þangað með kallmerkið útfyllt; þú kveikir svo á TX.
- **Snið** (DK5EW): kallmerki og reitur eru þegar útfyllt, og hnappur býr til sniðið fyrir aðra talstöð. **Breyta í snið fyrir eina talstöð…** gefur sniði sem breytti aðeins kallmerkinu sína eigin talstöð og hljóð.

### Net og logg

- **LiveCQ frá N6NU:** þú getur sent afkóðanir þínar og lesið afkóðanir annarra. Sjálfgefið af.
- **DX cluster** (IC8FAX): val um letur, stillingar í sama glugga, sjálfvirkt spot fyrir hvert QSO (sjálfgefið af).
- **LoTW** (DD0VF, Steffen): lokadagsetning að eigin vali, og valkostina má líka opna úr Síum.
- **QRZ og Club Log** (IU8MHG, Gianni): bil sem afritast með lyklinum eru fjarlægð, og lykilinn má slá aftur inn úr valmyndinni.
- **Innflutningur QSO úr Log4OM og CQRLOG:** tíðni, dagur og tími eru rétt. Ef þú hefur þegar flutt inn úr CQRLOG eða öðru SQLite-loggi skaltu eyða þeim QSO áður en þú flytur inn aftur, annars verða þau tvöföld.
- **Nákvæmara bandarískt ríki:** þegar reitur nær yfir nokkur ríki er reiturinn úr CALL3 notaður, og ríkið fer líka í loggið. **Fylla inn bandarísk ríki sem vantar…** í valmynd Log-gluggans fyllir út gömlu QSO: það sýnir tölurnar og spyr fyrst.
- **Vistaðar WAV-skrár** líka í aðeins **1 dag**: Skrá › Vista › Geyma vistaðar WAV-skrár.

### Léttara

- Vistun CALL3.TXT á klukkutíma fresti fer úr um 3,5 í 0,3 sekúndur. Skipanaspjaldið er ekki lengur mælt upp á nýtt við hverja byrjun og lok TX. Utan FT8 og FT4 losna um 50 MB.

Þessir eiginleikar hafa verið prófaðir á tölvu, ekki enn í loftinu. Ef þú notar þá, segðu okkur endilega hvernig gekk.
