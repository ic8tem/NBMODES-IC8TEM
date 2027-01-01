# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · **Lietuvių** · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Kas naujo 1.19.0 versijoje

### Dekodavimas

- **MSK144:** MSHV dekoderis dabar veikia ir MSK144 režimu, šalia WSJT-X dekoderio. Taip pat nauja: pagalba iš dviejų žinomų šaukinių (žyma «a2»), silpno signalo paieška po stipriuoju ir gilesnis klaidų taisymas. Visa tai papildo tai, kas buvo dekoduojama anksčiau.
- **FSK441:** visa «(N)» eilutė su dviem teisingais šaukiniais pastumia QSO į priekį. Eilutės, kuriose nėra nieko atpažįstamo, yra pilkos. **Neperskaityta: N** saugo paskutinius 20 neperskaitytų pingų: vienu spustelėjimu bandoma iš naujo.
- **FT8, daugiau silpnų signalų:** daugiau praėjimų vėlyvojoje fazėje, sunkesnieji tik greituose kompiuteriuose. Ribiniai signalai yra pilki su «?»: jie nepaleidžia automatinio atsakymo ir nesiunčiami į PSK Reporter.
- **FT8, dB kaip WSJT-X:** stiprioms stotims siunčiami raportai yra aukštesni nei anksčiau.
- **FT4:** vienu praėjimu daugiau silpniems signalams ir mažiau darbo kompiuteriui. Jautrusis variklis visada įjungtas, nieko rinktis nereikia.
- **QO-100 ir palydovai:** įjungus **Dreifo atstatymą**, nuo 144 MHz ir aukščiau atkuriami FT8 signalai, kurių dažnis slenka. Pagal nutylėjimą išjungta, tik greitiems kompiuteriams.
- **Q65:** matoma, kiek periodų suvidurkinta. Dirbant EME, įspėjimas pasirodo likus 10, 3 ir 1 minutei iki bendro Mėnulio lango pabaigos.
- **Kiek eilutė patikima:** palaikykite pelę ant FT8 arba FT4 eilutės, ir patarimas parodys «patikima», «gera» arba «ribinė».

### Perdavimo sauga

- **PTT sargas** (Windows): maža atskira programa atleidžia PTT, jei NBMODES nulūžta arba uždaromas priverstinai.
- **TX be operatoriaus:** sustoja po jūsų pasirinkto minučių skaičiaus. Pagal nutylėjimą išjungta, Nustatymai › Bendri.
- **Nepasileidžiantis dekoderis:** NBMODES lieka atidarytas, sustabdo TX ir bando dar kartą po 5, 15 ir 60 sekundžių. MSK144 režimu galite perduoti toliau.
- **Multi Answer** visada išjungtas, kai NBMODES paleidžiamas.
- **Uždarymas QSO metu:** galite pasirinkti **Uždaryti pasibaigus QSO**.
- **Hound:** šaukimo minutės nustatomos Nustatymuose.

### Langai

- **Meniu visada matomas** (IK0NHT, Pierluigi): jį slėpusio žymimojo langelio nebėra.
- **Stotys, su kuriomis jau susisiekta, perbrauktos kiekviename pranešime** (IZ8EDJ, Oreste), ne tik CQ ir 73.
- **Įspėjimas «jus šaukia»** (IZ0BTV, Simone): pasirinkus «CQ: nėra», jis lieka ekrane, kol kas nors jus šaukia. Jei įspėjimų keli, jie rodomi paeiliui.
- **Dvi didelio kontrasto temos**, juoda ir balta, ir lengviau skaitomos tamsios temos.
- **Ctrl ir pelės ratukas** keičia dekodavimų dydį. Pakaitinis eilučių fonas yra meniu Rodymas.
- **Dvigubas klausymas** (IK0NHT): «[S]» žymi eilutes, kurias girdėjo tik SDR. Plačiajuostis klausymas apima ir 160 bei 80 metrų.

### Žurnalas, tinklas ir failai

- **eQSL, QRZ ir Club Log:** be tinklo QSO laukia ir vėliau išsiunčiami patys. **Neišsiųsta** žurnalo lange parodo, kurių trūksta ir kodėl. Po pataisymo NBMODES paklausia, ar išsiųsti QSO iš naujo.
- **eQSL slaptažodis** laikomas sistemos raktų saugykloje, nebe atviru tekstu. Grįžus prie senesnės versijos, jį reikės įvesti iš naujo.
- **JAV valstijos pagal diapazoną:** lentelė su valstijomis, su kuriomis susisiekta ir kurios patvirtintos, žurnalo lango meniu.
- **JTAlert ir GridTracker** gauna ir filtrų paslėptas eilutes. Kita programa nebegali uždaryti NBMODES.
- **KiwiSDR:** tai, ką jis girdi, nebesiunčiama į PSK Reporter ir LiveCQ.
- **Įrašyti WAV failai:** daugiausia 5 GB arba jūsų pasirinktas dydis. Pirmą kartą įspėjimas pasirodo likus trims dienoms iki bet kokio ištrynimo.
- **Paskutinės 10 minučių garso** dekoduoti iš naujo. Pagal nutylėjimą išjungta.
- **Sugadinti nustatymai:** NBMODES pats grąžina ankstesnės dienos kopiją ir apie tai praneša.
- **WSJT-X konfigūracijas** galima importuoti kaip visaverčius profilius.

### Lengviau

- MSHV varikliai užima 71-78 MB mažiau atminties, o programos žurnalas į diską rašomas daug rečiau.

Šios funkcijos išbandytos kompiuteryje, dar ne eteryje. Jei jas naudojate, parašykite mums, kaip sekėsi.

---

## Kas naujo 1.18.0 versijoje

### QSO ir dekodavimas

- **Multi Answer, išjungtas likdavęs TX** (IZ0BTV, Simone): NBMODES dabar pats grįžta prie CQ, taip pat ir tada, kai kita stotis negauna jūsų RR73 ir kartoja raportą. Žurnale parašyta, kodėl TX išsijungė. RR73 iš karto siunčiamas dar kartą, net jei «CQ:» išjungtas.
- **Multi Answer su keliais lizdais** (IW0QOX, Andrea): stotys, jau baigusios QSO, gauna 73, o ne dar vieną RR73.
- **Abejotinas lokatorius:** FT8 ir FT4 režimais ženklas «⚠» rodo lokatorių, esantį toli nuo šaukinio šalies. Eilutė lieka, bet nelaikoma nauju kvadratu.
- **Šaukinys ir lokatorius be CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» nebelaikomas Japonija; šalis nustatoma pagal šaukinį.
- **Dvigubas spustelėjimas ant sudėtinio šaukinio 73** (IZ7NLJ): eilutėje, pavyzdžiui, «IU5SEY/7 \<E21EIC\> 73» dabar šaukiama E21EIC. Anksčiau likdavo ankstesnis DX, ir 73 gaudavo jis.
- **MSK144:** dar vienas bandymas su pingais, kurių signalo fazė slenka. Jis papildo ankstesnį dekoderį jo nekeisdamas.
- **FSK441, antrasis dekoderis (N):** dabar pagal nutylėjimą įjungtas, o atnaujinantiems vieną kartą įjungiamas. Jei jį išjungsite, jis liks išjungtas.
- **FT8, mažiau klaidingų raportų:** nebėra tų, kuriuos dekoderis perkeldavo iš ankstesnio periodo.
- **Hound įspėjimas:** pranešimas parodo, kad Hound arba SuperHound įjungtas įprastame FT8 šaukimo dažnyje.

### Langai

- **Geriau prisitaikantys langai:** tas pats dydis visada atrodo vienodai, o mygtukai susitraukia, užuot išlindę už krašto.
- **Tos pačios komandos kiekviename rodinyje.** Vieno režimo komandos rodomos tik tuo režimu.
- **QSO ir kvadratų skaitiklis** naudojamam režimui.
- **Žurnalo langas surūšiuotas pagal datą ir laiką** (IC8FAX).
- **Spalva visose eilutėse** (IK3BNO, Emiliano): pagal nutylėjimą įjungta, o atnaujinantiems vieną kartą įjungiama.
- **Krioklys su skale viršuje** (IC8AIK, Mario): pasirinktinai, spektro lango linijų ir laiko mygtuke.
- **Tamsios temos:** «anksčiau susisiekta» žalia spalva tamsesnė, tekstas įskaitomas.
- **Mažesni šaukiniai tarp \< \>** (IZ7NLJ): pasirinkimas meniu Rodymas, pagal nutylėjimą išjungtas. Ilgos eilutės užima mažiau vietos, lengviau perskaityti šalį.
- **Dažnių sąrašas** (IZ7NLJ): Nustatymai › Bendri galite pasirinkti jo šriftą ir lygiavimą. Dažnių puslapyje yra trys vidinės kortelės bei Diapazono ir Režimo filtrai, jis įskaitomas net 1024x768 ekrane.
- **JTDX rodinys** (IZ7NLJ): skirtuką tarp dviejų dekodavimo langų galima patraukti toliau į dešinę.

### Radijas ir SDR

- **Režimo spustelėjimas** (IK0NHT, Pierluigi): grąžina radiją į duomenų režimą, jei kita programa jį paliko LSB arba CW.
- **IC-7610 kaip SDR** (IK0XBX): vienas punktas «IC-7610 (automatiškai)» pats randa tinkamą būdą.
- **KiwiSDR ir tinklo SDR:** įklijuokite tinklalapio adresą; neseniai naudoti ir mėgstami imtuvai išsaugomi.
- **MAP65 ir QMAP su daugiau imtuvų:** RTL-SDR, Airspy, HackRF, SoapySDR ir HPSDR, taip pat su dviem antenomis. Linrad veikia kaip anksčiau. Jie seka radiją net tada, kai SDR prijungtas prie jo IF išėjimo.
- **Plačiajuostis klausymas kortelėse** (IK0NHT): HF ir 50 MHz, VHF su transverteriu, MAP65 ir QMAP, kiekviena su savo kanalais.
- **MSKMAP, eksperimentinė:** atskira programa, dekoduojanti MSK144 per visą SDR plotį. Dukart spustelėkite stotį, ir NBMODES pereis ten su jau įrašytu šaukiniu; TX įjungiate jūs.
- **Profiliai** (DK5EW): šaukinys ir lokatorius jau įrašyti, o mygtukas sukuria profilį kitam radijui. **Paversti vienos radijo stoties profiliu…** suteikia savo radiją ir garsą profiliui, kuris keitė tik šaukinį.

### Tinklas ir žurnalas

- **N6NU LiveCQ:** galite siųsti savo dekodavimus ir skaityti kitų. Pagal nutylėjimą išjungta.
- **DX klasteris** (IC8FAX): šrifto pasirinkimas, nustatymai tame pačiame lange, automatinis kiekvieno QSO spotas (pagal nutylėjimą išjungta).
- **LoTW** (DD0VF, Steffen): jūsų pasirinkta pabaigos data, o parinktys atidaromos ir iš Filtrų.
- **QRZ ir Club Log** (IU8MHG, Gianni): kartu su raktu nukopijuoti tarpai pašalinami, o raktą galima iš naujo įvesti iš meniu.
- **QSO importas iš Log4OM ir CQRLOG:** dažnis, diena ir laikas teisingi. Jei jau importavote iš CQRLOG ar kito SQLite žurnalo, prieš importuodami iš naujo tuos QSO pašalinkite, kitaip jie bus dvigubi.
- **Tikslesnė JAV valstija:** kai kvadratas apima kelias valstijas, naudojamas CALL3 lokatorius, o valstija įrašoma ir į žurnalą. **Užpildyti trūkstamas JAV valstijas…** žurnalo lango meniu papildo senus QSO: pirmiausia parodo skaičius ir paklausia.
- **Įrašyti WAV failai** gali būti laikomi ir tik **1 dieną**: Failas › Saugoti › Laikyti išsaugotus WAV failus.

### Lengviau

- Kasvalandinis CALL3.TXT įrašymas sutrumpėjo nuo maždaug 3,5 iki 0,3 sekundės. Komandų skydelis nebematuojamas iš naujo kiekvieną kartą prasidedant ir baigiantis TX. Ne FT8 ir FT4 režimais atlaisvinama apie 50 MB.

Šios funkcijos išbandytos kompiuteryje, dar ne eteryje. Jei jas naudojate, parašykite mums, kaip sekėsi.
