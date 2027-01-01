# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · **Eesti** · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Mis on uut versioonis 1.19.0

### Dekodeerimine

- **MSK144:** MSHV dekooder töötab nüüd ka MSK144-s, WSJT-X-i dekoodri kõrval. Uus on ka abi kahest teadaolevast kutsungist (märk «a2»), nõrga signaali otsimine tugeva alt ja sügavam veaparandus. Kõik see lisandub varem dekodeeritule.
- **FSK441:** terve «(N)» rida kahe õige kutsungiga viib QSO edasi. Read, milles pole midagi äratuntavat, on hallid. **Lugemata: N** hoiab alles viimased 20 lugemata pingi: ühe klõpsuga saab uuesti proovida.
- **FT8, rohkem nõrku signaale:** hilises faasis on rohkem läbimisi, raskemad ainult kiiretes arvutites. Piiripealsed signaalid on hallid, märgiga «?»: need ei käivita automaatset vastust ega lähe PSK Reporterisse.
- **FT8, dB nagu WSJT-X-is:** tugevatele jaamadele saadetavad raportid on kõrgemad kui varem.
- **FT4:** üks läbimine rohkem nõrkade signaalide jaoks ja arvutile vähem tööd. Tundlik mootor on alati sees ja midagi pole vaja valida.
- **QO-100 ja satelliidid:** kui **Triivi taastamine** on sees, taastatakse alates 144 MHz-st FT8 signaalid, mille sagedus libiseb. Vaikimisi väljas, ainult kiiretele arvutitele.
- **Q65:** on näha, mitu perioodi on keskmistatud. EME-s tuleb hoiatus 10, 3 ja 1 minut enne ühise Kuu akna lõppu.
- **Kui kindel rida on:** hoia hiirt FT8 või FT4 real ja kohtspikker ütleb «kindel», «hea» või «piiripealne».

### Saatmise ohutus

- **PTT valvur** (Windows): väike eraldi programm vabastab PTT, kui NBMODES kokku jookseb või jõuga suletakse.
- **TX ilma operaatorita:** peatub sinu valitud arvu minutite järel. Vaikimisi väljas, menüüs Seaded › Üldine.
- **Dekooder, mis ei käivitu uuesti:** NBMODES jääb avatuks, peatab TX-i ja proovib uuesti 5, 15 ja 60 sekundi pärast. MSK144-s saad saatmist jätkata.
- **Multi Answer** on NBMODES-i käivitumisel alati väljas.
- **Sulgemine QSO ajal:** saad valida **Sulge QSO lõpus**.
- **Hound:** kutsumise minutid määratakse seadetes.

### Aknad

- **Menüü alati nähtaval** (IK0NHT, Pierluigi): märkeruutu, mis selle peitis, enam pole.
- **Juba töötatud jaamad igas teates läbi kriipsutatud** (IZ8EDJ, Oreste), mitte ainult CQ ja 73 puhul.
- **Hoiatus «kutsub sind»** (IZ0BTV, Simone): valikuga «CQ: None» jääb see ekraanile senikauaks, kui keegi sind kutsub. Kui hoiatusi on mitu, näidatakse neid kordamööda.
- **Kaks suure kontrastiga teemat**, must ja valge, ning paremini loetavad tumedad teemad.
- **Ctrl ja hiireratas** muudavad dekodeeringute suurust. Vahelduv reataust on menüüs Vaade.
- **Topeltkuulamine** (IK0NHT): «[S]» tähistab ridu, mida kuulis ainult SDR. Lairibakuulamine katab ka 160 ja 80 meetrit.

### Logi, võrk ja failid

- **eQSL, QRZ ja Club Log:** ilma võrguta jäävad QSO-d ootele ja lähevad hiljem ise välja. **Saatmata** logi aknas ütleb, millised on puudu ja miks. Pärast parandust küsib NBMODES, kas saata QSO uuesti.
- **eQSL-i parool** on süsteemi võtmehoidjas, mitte enam loetava tekstina. Kui lähed tagasi vanemale versioonile, pead selle uuesti sisestama.
- **USA osariigid lainealade kaupa:** tabel töötatud ja kinnitatud osariikidest, logi akna menüüs.
- **JTAlert ja GridTracker** saavad ka filtritega peidetud read. Teine programm ei saa enam NBMODES-i sulgeda.
- **KiwiSDR:** selle kuuldu ei lähe enam PSK Reporterisse ega LiveCQ-sse.
- **Salvestatud WAV-failid:** kõige rohkem 5 GB või sinu valitud maht. Esimesel korral tuleb hoiatus kolm päeva enne, kui midagi kustutatakse.
- **Viimased 10 minutit heli** uuesti dekodeerimiseks. Vaikimisi väljas.
- **Kahjustatud seaded:** NBMODES taastab ise mõne varasema päeva koopia ja annab sellest teada.
- **WSJT-X-i konfiguratsioone** saab importida täisprofiilidena.

### Kergem

- MSHV mootorid võtavad 71–78 MB vähem mälu ja programmi logi kirjutatakse kettale palju harvemini.

Neid funktsioone on katsetatud arvutis, mitte veel eetris. Kui sa neid kasutad, anna meile teada, kuidas läks.

---

## Mis on uut versioonis 1.18.0

### QSO-d ja dekodeerimine

- **Multi Answer, TX, mis jäi välja** (IZ0BTV, Simone): NBMODES naaseb nüüd ise CQ juurde, ka siis, kui teine jaam sinu RR73 kätte ei saa ja raportit kordab. Logi kirjutab, miks TX välja läks. RR73 saadetakse kohe uuesti, ka siis, kui «CQ:» on väljas.
- **Multi Answer mitme pesaga** (IW0QOX, Andrea): jaamad, kes on QSO juba lõpetanud, saavad 73, mitte uue RR73.
- **Kahtlane lokaator:** FT8-s ja FT4-s näitab märk «⚠» lokaatorit, mis on kutsungi riigist kaugel. Rida jääb alles, kuid ei loe uue ruuduna.
- **Kutsung ja lokaator ilma CQ-ta** (IZ7NLJ, Fabio): «IZ0DZX JN61» ei ole enam märgitud Jaapaniks; riik on kutsungi oma.
- **Topeltklõps liitkutsungi 73-l** (IZ7NLJ): real nagu «IU5SEY/7 \<E21EIC\> 73» kutsutakse nüüd jaama E21EIC. Varem jäi alles eelmine DX ja 73 läks sellele.
- **MSK144:** veel üks katse pingidel, kus signaali faas nihkub. See lisandub senisele dekoodrile seda muutmata.
- **FSK441, teine dekooder (N):** nüüd vaikimisi sees ja uuendajatel lülitatakse see ühe korra sisse. Kui sa selle välja lülitad, jääb see välja.
- **FT8, vähem valesid raporteid:** kadunud on need, mille dekooder kandis üle eelmisest perioodist.
- **Houndi hoiatus:** teade ütleb, kui Hound või SuperHound on sees FT8 tavalisel väljakutsesagedusel.

### Aknad

- **Aknad kohanduvad paremini:** sama suurus annab alati sama välimuse ja nupud tõmbuvad kitsamaks, mitte ei lähe üle serva.
- **Samad käsud igas vaates.** Ühe režiimi käsud on näha ainult selles režiimis.
- **QSO-de ja ruutude loendur** kasutatava režiimi jaoks.
- **Logi aken on järjestatud kuupäeva ja kellaaja järgi** (IC8FAX).
- **Värv kõigil ridadel** (IK3BNO, Emiliano): vaikimisi sees, üks kord ka uuendajatel.
- **Kosk skaalaga ülal** (IC8AIK, Mario): valikuline, spektri joonte ja kellaaja nupus.
- **Tumedad teemad:** «juba töötatud» roheline on tumedam ja tekst on loetav.
- **Väiksemad kutsungid märkide \< \> vahel** (IZ7NLJ): valik menüüs Vaade, vaikimisi väljas. Pikad read võtavad vähem ruumi ja riiki on kergem lugeda.
- **Sageduste loend** (IZ7NLJ): menüüs Seaded › Üldine saad valida selle kirjatüübi ja joonduse. Lehel Sagedused on kolm sisemist vahekaarti ning laineala ja režiimi filtrid ja see on loetav ka suurusel 1024x768.
- **JTDX-vaade** (IZ7NLJ): kahe dekodeerimisakna vahelist riba saab lohistada kaugemale paremale.

### Raadio ja SDR

- **Klõps režiimil** (IK0NHT, Pierluigi): viib raadio tagasi andmerežiimi, kui mõni muu programm jättis selle LSB või CW peale.
- **IC-7610 SDR-ina** (IK0XBX): üksainus valik, «IC-7610 (automaatne)», leiab õige tee ise.
- **KiwiSDR ja võrgu-SDR-id:** kleebi veebilehe aadress; hiljutised ja lemmikvastuvõtjad jäetakse meelde.
- **MAP65 ja QMAP rohkemate vastuvõtjatega:** RTL-SDR, Airspy, HackRF, SoapySDR ja HPSDR, ka kahe antenniga. Linrad töötab nagu varem. Need järgivad raadiot ka siis, kui SDR on raadio IF-väljundis.
- **Lairiba vahekaartidel** (IK0NHT): HF ja 50 MHz, VHF transverteriga, MAP65 ja QMAP, igaüks oma kanalitega.
- **MSKMAP, katseline:** eraldi programm, mis dekodeerib MSK144 kogu SDR-i laiuses. Topeltklõpsa jaamal ja NBMODES läheb sinna, kutsung juba täidetud; TX-i lülitad sisse sina.
- **Profiilid** (DK5EW): kutsung ja lokaator on juba täidetud ning nupp teeb profiili teise raadio jaoks. **Muuda ühe raadio profiiliks…** annab oma raadio ja heli profiilile, mis muutis ainult kutsungit.

### Võrk ja logi

- **N6NU LiveCQ:** saad saata oma dekodeeringuid ja lugeda teiste omi. Vaikimisi väljas.
- **DX cluster** (IC8FAX): kirjatüübi valik, seaded samas aknas, iga QSO automaatne spott (vaikimisi väljas).
- **LoTW** (DD0VF, Steffen): lõppkuupäev sinu valikul ja suvandid avanevad ka Filtritest.
- **QRZ ja Club Log** (IU8MHG, Gianni): võtmega kaasa kopeeritud tühikud eemaldatakse ja võtme saab menüüst uuesti sisestada.
- **QSO-de import Log4OM-ist ja CQRLOG-ist:** sagedus, päev ja kellaaeg on õiged. Kui oled juba CQRLOG-ist või muust SQLite-logist importinud, kustuta need QSO-d enne uut importi, muidu on need topelt.
- **Täpsem USA osariik:** kui ruut ulatub mitmesse osariiki, kasutatakse CALL3 lokaatorit ja osariik läheb ka logisse. **Täida puuduvad USA osariigid…** logi akna menüüs täiendab vanu QSO-sid: see näitab arve ja küsib enne.
- **Salvestatud WAV-failid** ka ainult **1 päevaks**: Fail › Salvesta › Säilita salvestatud WAV-failid.

### Kergem

- CALL3.TXT iga tunni salvestamine kestab nüüd umbes 3,5 sekundi asemel 0,3 sekundit. Käsupaneeli ei mõõdeta enam iga TX alguses ja lõpus uuesti. Väljaspool FT8 ja FT4 vabaneb umbes 50 MB.

Neid funktsioone on katsetatud arvutis, mitte veel eetris. Kui sa neid kasutad, anna meile teada, kuidas läks.
