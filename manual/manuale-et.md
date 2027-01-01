---
title: "NBMODES-IC8TEM — Kasutusjuhend"
subtitle: "Versioon 1.19.0 · jaanuar 2027"
lang: et
toc-title: "Sisukord"
---

# Mis on NBMODES

NBMODES-IC8TEM on raadioamatööride digitaalsete režiimide programm. See põhineb **WSJT-X 3.3.0-beta8**-l (K1JT ja WSJT meeskond) ning säilitab kõik selle režiimid ja dekooderid. Lisatud on funktsioonid **JTDX**-ist ja **MSHV**-st (LZ2HV) ning teised, mis on kirjutatud spetsiaalselt VHF-i, meteoorhajumise, EME ja HF DX-töö jaoks.

Programm on mõeldud **ka vanadele arvutitele**: piisab Windows 7-st, 4 GB RAM-ist ja 2 tuumast. Iga raske funktsioon kohandub arvuti võimsusega ning RAM-i ja CPU kasutust näeb menüüst **Abi › Ressursid (RAM ja CPU)…**.

Lühidalt saad WSJT-X-iga võrreldes:

- ümberkujundatud põhiakna, paremal käsuveeru ja väikeste ekraanide jaoks automaatsed paigutused;
- FT8/FT4 **hilise faasi**, mis loeb iga perioodi teiste dekooderitega uuesti ja taastab kõige nõrgemad signaalid;
- MSHV **Multi Answer**-i (mitu QSO-d korraga, liitsõnumid) ja **Jaht W&P+**;
- MSHV meteoorhajumise režiimid (FSK441, JTMS, ISCAT, JT6M) ja **MS-ekraani** pingide jaoks;
- KST vestluse, DX-klastri, aircraft scatteri, EME akna, pöördseadme, tropo/Es avanemise hoiatused;
- SDR-allikad (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) ja HF-i **lairiba kuulamise**;
- **a priori filtri**, mis hoiab kahtlased AP dekodeeringud kinni, kuni need on kinnitatud;
- kinnitusega automaatsed uuendused, üksikasjaliku logi ja nupu probleemidest teatamiseks.

See juhend avaneb ka programmis: **Abi › NBMODES-i juhend…** näitab akent klõpsatava sisukorra, otsingu (Ctrl+F) ja printimiseks mõeldud nupuga **Ava PDF**.

> **Nimedest.** Selles juhendis on käsud kirjutatud nii, nagu need eesti keeles paistavad: *Menüü › Alammenüü › Kirje*. Teises keeles nimed muutuvad, aga asukoht jääb samaks. Alates versioonist 1.11.0 on igas vaates üks menüü, **☰** (ka **Ctrl+Shift+M**): *Fail › …* tähendab *☰ › Fail › …*.

# Mis on uut versioonis 1.19.0

## Dekodeerimine

- **MSK144:** MSHV dekooder töötab nüüd ka MSK144-s, WSJT-X-i dekoodri kõrval. Uus on ka abi kahest teadaolevast kutsungist (märk «a2»), nõrga signaali otsimine tugeva alt ja sügavam veaparandus. Kõik see lisandub varem dekodeeritule.
- **FSK441:** terve «(N)» rida kahe õige kutsungiga viib QSO edasi. Read, milles pole midagi äratuntavat, on hallid. **Lugemata: N** hoiab alles viimased 20 lugemata pingi: ühe klõpsuga saab uuesti proovida.
- **FT8, rohkem nõrku signaale:** hilises faasis on rohkem läbimisi, raskemad ainult kiiretes arvutites. Piiripealsed signaalid on hallid, märgiga «?»: need ei käivita automaatset vastust ega lähe PSK Reporterisse.
- **FT8, dB nagu WSJT-X-is:** tugevatele jaamadele saadetavad raportid on kõrgemad kui varem.
- **FT4:** üks läbimine rohkem nõrkade signaalide jaoks ja arvutile vähem tööd. Tundlik mootor on alati sees ja midagi pole vaja valida.
- **QO-100 ja satelliidid:** kui **Triivi taastamine** on sees, taastatakse alates 144 MHz-st FT8 signaalid, mille sagedus libiseb. Vaikimisi väljas, ainult kiiretele arvutitele.
- **Q65:** on näha, mitu perioodi on keskmistatud. EME-s tuleb hoiatus 10, 3 ja 1 minut enne ühise Kuu akna lõppu.
- **Kui kindel rida on:** hoia hiirt FT8 või FT4 real ja kohtspikker ütleb «kindel», «hea» või «piiripealne».

## Saatmise ohutus

- **PTT valvur** (Windows): väike eraldi programm vabastab PTT, kui NBMODES kokku jookseb või jõuga suletakse.
- **TX ilma operaatorita:** peatub sinu valitud arvu minutite järel. Vaikimisi väljas, menüüs Seaded › Üldine.
- **Dekooder, mis ei käivitu uuesti:** NBMODES jääb avatuks, peatab TX-i ja proovib uuesti 5, 15 ja 60 sekundi pärast. MSK144-s saad saatmist jätkata.
- **Multi Answer** on NBMODES-i käivitumisel alati väljas.
- **Sulgemine QSO ajal:** saad valida **Sulge QSO lõpus**.
- **Hound:** kutsumise minutid määratakse seadetes.

## Aknad

- **Menüü alati nähtaval** (IK0NHT, Pierluigi): märkeruutu, mis selle peitis, enam pole.
- **Juba töötatud jaamad igas teates läbi kriipsutatud** (IZ8EDJ, Oreste), mitte ainult CQ ja 73 puhul.
- **Hoiatus «kutsub sind»** (IZ0BTV, Simone): valikuga «CQ: None» jääb see ekraanile senikauaks, kui keegi sind kutsub. Kui hoiatusi on mitu, näidatakse neid kordamööda.
- **Kaks suure kontrastiga teemat**, must ja valge, ning paremini loetavad tumedad teemad.
- **Ctrl ja hiireratas** muudavad dekodeeringute suurust. Vahelduv reataust on menüüs Vaade.
- **Topeltkuulamine** (IK0NHT): «[S]» tähistab ridu, mida kuulis ainult SDR. Lairibakuulamine katab ka 160 ja 80 meetrit.

## Logi, võrk ja failid

- **eQSL, QRZ ja Club Log:** ilma võrguta jäävad QSO-d ootele ja lähevad hiljem ise välja. **Saatmata** logi aknas ütleb, millised on puudu ja miks. Pärast parandust küsib NBMODES, kas saata QSO uuesti.
- **eQSL-i parool** on süsteemi võtmehoidjas, mitte enam loetava tekstina. Kui lähed tagasi vanemale versioonile, pead selle uuesti sisestama.
- **USA osariigid lainealade kaupa:** tabel töötatud ja kinnitatud osariikidest, logi akna menüüs.
- **JTAlert ja GridTracker** saavad ka filtritega peidetud read. Teine programm ei saa enam NBMODES-i sulgeda.
- **KiwiSDR:** selle kuuldu ei lähe enam PSK Reporterisse ega LiveCQ-sse.
- **Salvestatud WAV-failid:** kõige rohkem 5 GB või sinu valitud maht. Esimesel korral tuleb hoiatus kolm päeva enne, kui midagi kustutatakse.
- **Viimased 10 minutit heli** uuesti dekodeerimiseks. Vaikimisi väljas.
- **Kahjustatud seaded:** NBMODES taastab ise mõne varasema päeva koopia ja annab sellest teada.
- **WSJT-X-i konfiguratsioone** saab importida täisprofiilidena.

## Kergem

- MSHV mootorid võtavad 71–78 MB vähem mälu ja programmi logi kirjutatakse kettale palju harvemini.

Neid funktsioone on katsetatud arvutis, mitte veel eetris. Kui sa neid kasutad, anna meile teada, kuidas läks.

# Mis on uut versioonis 1.18.0

## QSO-d ja dekodeerimine

- **Multi Answer, TX, mis jäi välja** (IZ0BTV, Simone): NBMODES naaseb nüüd ise CQ juurde, ka siis, kui teine jaam sinu RR73 kätte ei saa ja raportit kordab. Logi kirjutab, miks TX välja läks. RR73 saadetakse kohe uuesti, ka siis, kui «CQ:» on väljas.
- **Multi Answer mitme pesaga** (IW0QOX, Andrea): jaamad, kes on QSO juba lõpetanud, saavad 73, mitte uue RR73.
- **Kahtlane lokaator:** FT8-s ja FT4-s näitab märk «⚠» lokaatorit, mis on kutsungi riigist kaugel. Rida jääb alles, kuid ei loe uue ruuduna.
- **Kutsung ja lokaator ilma CQ-ta** (IZ7NLJ, Fabio): «IZ0DZX JN61» ei ole enam märgitud Jaapaniks; riik on kutsungi oma.
- **Topeltklõps liitkutsungi 73-l** (IZ7NLJ): real nagu «IU5SEY/7 \<E21EIC\> 73» kutsutakse nüüd jaama E21EIC. Varem jäi alles eelmine DX ja 73 läks sellele.
- **MSK144:** veel üks katse pingidel, kus signaali faas nihkub. See lisandub senisele dekoodrile seda muutmata.
- **FSK441, teine dekooder (N):** nüüd vaikimisi sees ja uuendajatel lülitatakse see ühe korra sisse. Kui sa selle välja lülitad, jääb see välja.
- **FT8, vähem valesid raporteid:** kadunud on need, mille dekooder kandis üle eelmisest perioodist.
- **Houndi hoiatus:** teade ütleb, kui Hound või SuperHound on sees FT8 tavalisel väljakutsesagedusel.

## Aknad

- **Aknad kohanduvad paremini:** sama suurus annab alati sama välimuse ja nupud tõmbuvad kitsamaks, mitte ei lähe üle serva.
- **Samad käsud igas vaates.** Ühe režiimi käsud on näha ainult selles režiimis.
- **QSO-de ja ruutude loendur** kasutatava režiimi jaoks.
- **Logi aken on järjestatud kuupäeva ja kellaaja järgi** (IC8FAX).
- **Värv kõigil ridadel** (IK3BNO, Emiliano): vaikimisi sees, üks kord ka uuendajatel.
- **Kosk skaalaga ülal** (IC8AIK, Mario): valikuline, spektri joonte ja kellaaja nupus.
- **Tumedad teemad:** «juba töötatud» roheline on tumedam ja tekst on loetav.
- **Väiksemad kutsungid märkide < > vahel** (IZ7NLJ): valik menüüs Vaade, vaikimisi väljas. Pikad read võtavad vähem ruumi ja riiki on kergem lugeda.
- **Sageduste loend** (IZ7NLJ): menüüs Seaded › Üldine saad valida selle kirjatüübi ja joonduse. Lehel Sagedused on kolm sisemist vahekaarti ning laineala ja režiimi filtrid ja see on loetav ka suurusel 1024x768.
- **JTDX-vaade** (IZ7NLJ): kahe dekodeerimisakna vahelist riba saab lohistada kaugemale paremale.

## Raadio ja SDR

- **Klõps režiimil** (IK0NHT, Pierluigi): viib raadio tagasi andmerežiimi, kui mõni muu programm jättis selle LSB või CW peale.
- **IC-7610 SDR-ina** (IK0XBX): üksainus valik, «IC-7610 (automaatne)», leiab õige tee ise.
- **KiwiSDR ja võrgu-SDR-id:** kleebi veebilehe aadress; hiljutised ja lemmikvastuvõtjad jäetakse meelde.
- **MAP65 ja QMAP rohkemate vastuvõtjatega:** RTL-SDR, Airspy, HackRF, SoapySDR ja HPSDR, ka kahe antenniga. Linrad töötab nagu varem. Need järgivad raadiot ka siis, kui SDR on raadio IF-väljundis.
- **Lairiba vahekaartidel** (IK0NHT): HF ja 50 MHz, VHF transverteriga, MAP65 ja QMAP, igaüks oma kanalitega.
- **MSKMAP, katseline:** eraldi programm, mis dekodeerib MSK144 kogu SDR-i laiuses. Topeltklõpsa jaamal ja NBMODES läheb sinna, kutsung juba täidetud; TX-i lülitad sisse sina.
- **Profiilid** (DK5EW): kutsung ja lokaator on juba täidetud ning nupp teeb profiili teise raadio jaoks. **Muuda ühe raadio profiiliks…** annab oma raadio ja heli profiilile, mis muutis ainult kutsungit.

## Võrk ja logi

- **N6NU LiveCQ:** saad saata oma dekodeeringuid ja lugeda teiste omi. Vaikimisi väljas.
- **DX cluster** (IC8FAX): kirjatüübi valik, seaded samas aknas, iga QSO automaatne spott (vaikimisi väljas).
- **LoTW** (DD0VF, Steffen): lõppkuupäev sinu valikul ja suvandid avanevad ka Filtritest.
- **QRZ ja Club Log** (IU8MHG, Gianni): võtmega kaasa kopeeritud tühikud eemaldatakse ja võtme saab menüüst uuesti sisestada.
- **QSO-de import Log4OM-ist ja CQRLOG-ist:** sagedus, päev ja kellaaeg on õiged. Kui oled juba CQRLOG-ist või muust SQLite-logist importinud, kustuta need QSO-d enne uut importi, muidu on need topelt.
- **Täpsem USA osariik:** kui ruut ulatub mitmesse osariiki, kasutatakse CALL3 lokaatorit ja osariik läheb ka logisse. **Täida puuduvad USA osariigid…** logi akna menüüs täiendab vanu QSO-sid: see näitab arve ja küsib enne.
- **Salvestatud WAV-failid** ka ainult **1 päevaks**: Fail › Salvesta › Säilita salvestatud WAV-failid.

## Kergem

- CALL3.TXT iga tunni salvestamine kestab nüüd umbes 3,5 sekundi asemel 0,3 sekundit. Käsupaneeli ei mõõdeta enam iga TX alguses ja lõpus uuesti. Väljaspool FT8 ja FT4 vabaneb umbes 50 MB.

Neid funktsioone on katsetatud arvutis, mitte veel eetris. Kui sa neid kasutad, anna meile teada, kuidas läks.

# Mis on uut versioonis 1.11.0

Versioon 1.11.0 korrastab kasutajaliidese (üks ☰ menüü igas vaates, igas vaates samad käsud, kohtspikrid menüüdes), toob JTDX-ist esiletõstmise ja palju täielikuma seadete impordi, muudab automaatsed uuendused ja salvestatud failide koristamise ohutuks ning lisab pöördseadme suunamise kuumadele punktidele, KiwiSDR-i ja SpyServeri ning tekstiaknad klastri ja lennukite jaoks. Kui uus funktsioon on välja lülitatud, jäävad dekodeeringud, failid ja ekraan samaks nagu varem.

## Kuidas minna üle versioonile 1.11.0 (loe seda esimesena)

- **Kui sul on 1.9.0 või 1.10.0, pead 1.19.0 ühe korra käsitsi paigaldama.** Need versioonid ei näe uut uuenduspaketti (`.nbmpkg2`). Laadi paigaldusprogramm alla NBMODES-IC8TEM-i väljalasete lehelt GitHubis: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) 64-bitise Windowsi jaoks, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) 32-bitise Windowsi jaoks, sama tüüp, mis sul oli. Paigalda see vana versiooni peale: seaded ja logi jäävad alles.
- **Pärast seda on uuendused automaatsed ja kinnitusega**: NBMODES laadib uue versiooni ise alla ja kontrollib seda, siis küsib «**Install now?**» (kas paigaldada kohe?) ja paigaldab alles siis, kui jaam on jõude (vt «Automaatsed uuendused» peatükis **Kontrollitööriistad**).
- Uus paketinimi kaitseb 32-bitise versiooni kasutajaid: varem võisid nad saada 64-bitise paketi ja NBMODES ei käivitunud enam.

## Üks ☰ menüü ja menüüde kohtspikrid

- **Üks menüü igas vaates.** Tava- ja JTDX-vaates on ülemisel sinisel ribal ainult **☰ Menüü** (sõnu Fail, Vaade, Dekodeeri… seal enam pole); kompaktses ja MSHV vaates on tavaline nupp **☰**. **Ctrl+Shift+M** avab selle igas vaates. Kõige üleval on **Automation** (automatiseerimine): Multi Answer, Jaht W&P+, Wait and Pounce, Vastus CQ-le, DXpedition (Fox/Hound), Lokaatorid ja DXCC; selle all nagu varem Fail, Vaade, Dekodeeri, Lisad, Tööriistad, Profiilid ja Abi. Automation'i kirjed jäävad ka menüüsse Lisad. Selles juhendis tähendab «Fail › …» «☰ › Fail › …». Kiirklahvid jäävad samaks.
- **Menu tooltips** (menüüde kohtspikrid): kui peatad hiire menüükirje kohal, näed, mida see teeb, kas see paneb sind saatma ja miks see on hall. Need lülitatakse välja menüüga **☰ › Vaade › Menu tooltips** (vaikimisi sees).
- Vahekaartidega akendes ei lõigata vahekaartide nimesid enam ära.

## Vaated: igal pool samad käsud

- **Käsk on igas vaates üks ja sama**: Auto Seq, Ainult CQ, F tol, «Tx CQ» ja Hoia Tx sag. (JTDX-vaates nimega **Tx/Rx Split**) töötavad igas vaates ühtemoodi ja koopiad on hallid, kui päris käsk on hall. Kui vaade ei näita sisselülitatud käsku, ütleb ta seda: «**⚠ Active, not shown here: …**» (aktiivne, siin ei näidata).
- **Profiil, Režiim ja Sagedusala sinisel ribal**: **profiilivalija** (profiili nimi, «+»-ga uue profiili loomiseks) on ülemisel sinisel ribal, kohe pealkirja järel ja enne ☰ Menüüd. Kui sinine riba on liiga kitsas (aken kitsam kui umbes 900 pikslit), asendab profiilivalijat all nupp profiili nimega; kompaktses ja MSHV vaates on see nupp alumisel ribal. Režiimi ja sagedusala ridu saab peita menüüga **Vaade › Show the Mode and Band rows** (näita režiimi ja sagedusala ridu) või seadega **Seaded › Muu › Mode and Band rows:** (režiimi ja sagedusala read): Automaatne / **Always shown** (alati näha) / **Always hidden** (alati peidus). Valikuga **Automaatne** (vaikimisi) on need peidus, kui aken on kitsam kui 1100 pikslit; siis ilmuvad sinisele ribale ripploendid **Režiim** ja **Sagedusala**, samade režiimide ja sagedusaladega nagu nupud.
- **Tavavaade väikeses aknas**: alla umbes 1440×900 volditakse veerg Olek nupuks **Olek**; alla 1100 piksli lähevad dekodeeringute aknad laiemaks.
- **Kompaktne vaade**: kui Multi Answer on väljas, on kast **Commands** (käsud) kaardi käskudega ja nuppude all on alati **Hoia Tx sag.**, **Vol RX** ja **Vol TX**.
- **JTDX-vaade**: dekodeeringute ja parema osa vahelist eraldajat saab liigutada ja selle asend salvestatakse; Foxi kaart on 1024×768 juures täielikult näha.
- **JTDX-vaade kolme veeruga**: 15-tolliste ekraanidel (1366×768, 1280×720) on Sagedusala tegevus, Rx sagedus ja käsud kõrvuti. **JTDX view, two columns** (JTDX-vaade, kaks veergu) on teine valik menüüs **☰ › Vaade › Põhiakna paigutus**: dekodeeringud kõrvuti täislaiuses ja käsud nende all ribal. Kuni 1366 piksli laiuseni on Multi Answeri kaart kompaktsem.
- **Esimesel käivitamisel maksimeeritud aken**: esimesel korral avaneb põhiaken maksimeerituna; edaspidi avaneb see nii, nagu see sulgemisel oli.
- **MSHV vaade**: kui ruumi on vähe, annab esimesena järele spekter, nii et dekodeeringud ja käsud jäävad terveks; MSK144-le lülitudes ei hüppa käsud enam paigast.
- **Kitsam spekter**: 4:3 monitoridel läheb juga 1024 piksli laiuselt kuni 0–3000 Hz-ni, päis murdub mitmele reale ja on kast **Scale** (skaala) nagu JTDX-is.
- **Helispekter vaikimisi 0–3000 Hz**: esimesel avamisel näitab spekter 0–3000 Hz ja **Algus** jääb päises alati nähtavale. **Dekodeerimine** ulatub aga alati vähemalt 4000 Hz-ni: üle 3000 Hz signaalid dekodeeritakse ka siis, kui sa neid spektris ei näe.
- **MS-ekraan eraldi aknas**, kolmandiku võrra väiksem, sama tekstisuurusega.
- **Ratas alles pärast klõpsu**: Vol RX, Vol TX, AGC ja võimsus muutuvad hiirerattaga alles pärast liugurile klõpsamist, nii et sa ei muuda neid kogemata, kui hiir üle nende liigub.

Vt peatükki **Põhiaken**.

## Fox, Hound, SuperFox ja SuperHound igas vaates

Alammenüü **DXpedition (Fox/Hound)** (DX-ekspeditsioon) on menüüdes **☰ › Automation** ja **☰ › Dekodeeri › Režiim**, ühe märgitud valikuga (Väljas, Hound, SuperHound, Fox, SuperFox), lisaks «Automaatne Hound, kui Fox on kuulda» ja «Tuvasta SuperFox tavalises FT8-s»; punane nupp näitab olekut. Foxi või SuperFoxiga lülitub Multi Answer välja ja tuleb tavalise FT8-ga tagasi. FT8-st lahkudes lülituvad Fox ja Hound ise välja, koos Luba Tx-iga.

## Filtrid, Bypass, esiletõstmine ja punased read

- **Nupp Bypass** Sagedusala tegevuse päises, igas vaates: näitab hetkeks kõike; see pole kunagi sees koos Filtrite ja CQ/73-ga.
- **Sama kuulamisplokk igas vaates**: Sügavus, NB2, ZAP, AGCc, Filtrid, Bypass, CQ/73 ja **More…** (rohkem…), ning menüü **☰ › Dekodeeri** on jagatud samadesse rühmadesse: **Signal cleaning** (signaali puhastamine), **Lines to show** (näidatavad read), Meteoorhajumine. Ühtegi suvandit ei eemaldatud.
- **Highlight callsigns, grids and countries** (tõsta esile kutsungid, ruudud ja riigid) nagu JTDX-is: otsitavad read kaldkirjas suurtähtedega sinu valitud värvis, midagi peitmata. JTDX-vaates tõstavad kolm rida «kutsungid / ruudud / riigid» nüüd esile, mitte ei peida.
- **Kes sind kutsub, on alati punane**: punane taust ja must tekst igas vaates ja aknas.
- **Filtrikastid ilma pikkusepiiranguta**, ja DXCC filtrites töötab ka riigi lühinimi («Germany»).
- «Ainult CQ/73» filtreerib ka SWL-vaates ja kinnitatud AP ridadel.

Vt peatükki **Värvid, teavitused ja filtrid**.

## Täielikum import JTDX-ist

**☰ › Fail › Impordi seaded WSJT-X / JTDX / MSHV-st…** toob nüüd JTDX-ist kaasa mõlemad värvikomplektid (hele ja tume), sõnumifiltrid, otsitavate loendid, hoiatused ja kuni 8-märgilise lokaatori; TCI heli korral lülitab see sisse ka TX-heli üle TCI. Samuti tuuakse otsitud riigid (ka WAE üksused), JTDX-i filtrid, mis peidavad kutsungeid või riike (kui need olid JTDX-is sees), **Hide partially transmitted messages** (peida osaliselt saadetud sõnumid) ja FT8 läbimiste arv. Paroole ja tokeneid ei võeta kunagi. Vt peatükki **Paigaldamine ja esimene käivitamine**.

## Dekodeerimine

- **Liitkutsungid**: mitmelõimelise FT8 dekoodri lisamälu, vaikimisi sees, leiab rohkem ridu liitkutsungite või «< >»-ga.
- **JTDX rc9 front end** ja **WSJT-X b8 in addition**: FT8 dekoodri kaks eksperimentaalset suvandit, vaikimisi väljas.
- **MSK144**: ping dekodeeritakse ainult üks kord, topeltridu pole.
- **Lokaatori otsing** (nupp Otsi, Ctrl+L, topeltklõps) ka üle CALL3.TXT miljoni rea: varem ei leitud kutsungeid, mis tulid pärast OM6KDD-d.
- **Dekodeerimine vähemalt 4000 Hz-ni**: ka hiline faas ja teine SDR-kanal, mis varem peatusid 3200 Hz juures.
- **Tx CQ muutub kohe halliks**, kui kutsung muutub liitkutsungiks, ka seadete sulgemisel ja alamprofiili vahetamisel; CQ sagedust saab sisestada ainult siis, kui **Tx CQ** on sees.
- **Kaks avatud NBMODES-i**: hilise faasi dekodeeringud ei segune enam kahe eksemplari vahel.

## Raadio ja CAT

- **TX DX-iga samal sagedusel**: uus kast **Allow TX on the same frequency as the DX** (luba saatmine DX-iga samal sagedusel; *Seaded › Üldine*, kast **Käitumine**) on **vaikimisi sees**, ka uuendajatele. FT8-s ja FT4-s on WSJT-X-i QRM-vastane peatus kadunud: kui kutsud DX-i tema enda sagedusel ja ta vastab kellelegi teisele, TX jätkub. Peatus jääb Fox/Houndis, võistlustel, Jaht W&P+-ga ja Multi Answeriga. Kui soovid WSJT-X-i ja JTDX-i käitumist, võta linnuke ära. IK0NHT soovil.
- **Raadio sisse- ja väljalülitamine** programmist, nagu JTDX-is: **☰ › Tööriistad › Radio power** (raadio toide) ja kaks kasti menüüs **Seaded › Raadio**.
- **Split «Fake It»**: teisest kasutusest järele jäänud VFO B ei muutu enam saatesageduseks; saatesagedust kontrollitakse enne PTT-d.
- **Ilma CAT-ita** alustab programm uuesti viimati kasutatud sageduselt.
- **ALC**: Vol TX piir jääb fikseerituks ega lange enam raadiotega, mis saadavad ALC-d ainult kui 0 või 100%.
- **Topeltklõps spotil, kui Luba Tx on sees**: sagedusala vahetub ja Luba Tx lülitub välja, nii et vana sõnum ei lähe uuel sagedusalal välja.
- Linuxis on helikaardi ripploend tavaline loend kerimisribaga.
- **TCI-raadiod**: kui SDR-programm (ExpertSDR, Thetis…) lakkab avatud ühenduse korral vastamast või RX-heli enam ei tule, märkab NBMODES seda, ütleb seda olekuribal ja ühendub iga 5 sekundi järel ise uuesti; kuni ühendus pole tagasi, ei saada see.
- **Teine NBMODES samal raadiol**: kui teine NBMODES juba juhib sama raadiot (sama COM-port või sama TCI), käivitub teine eksemplar **ilma CAT-ita, ainult kuulamiseks**: see võtab heli vastu, ei juhi raadiot ega saada. Seaded ei muutu.
- **Draiverisse kinni jäänud CAT**: kui raadio ei vasta 45 sekundit, ütleb hoiatus, mida teha (ühenda USB-kaabel mõneks sekundiks lahti); NBMODES ühendub ise uuesti. Punase kasti link **Detailid** näitab viimaseid Hamlibi teateid ja Hamlibi viga kirjutatakse ühe lausena.
- **Käivitamisel kinni jäänud eksemplar**: kui NBMODES-i eksemplar jäi sulgemisel kinni, saad selle käivitamisel sulgeda ja tavaliselt alustada.
- **Kell parandatakse ise**: kui arvuti kell käib ette või taha, mõõdab NBMODES seda NTP-serveriga (või kui ükski server ei vasta, dekodeeringute keskmise DT-ga) ja parandab vastuvõtuks ja saatmiseks kuni 3 sekundit, Windowsi kella puutumata. Vt «Kell ja periood» peatükis **Põhiaken**.

## Logi

- Pärast iga logitud QSO-d ütleb olekuriba, et QSO on logitud (kutsung, sagedusala ja režiim).
- Logi RX-sagedus arvutatakse RX-heli järgi ja QSO logimise aknas on väli **TX Frequency**: PA1HD ideed QO-100 jaoks.
- Logiaken uueneb pärast iga QSO-d.

## SDR, lairiba kuulamine, klaster ja lennukid

- **KiwiSDR** (I/Q ja heli) ja **SpyServer**: võrguvastuvõtjad, ainult vastuvõtt.
- Vahekaart **DX alerts** (DX-hoiatused) HF lairiba kuulamises: üks rida iga kutsutava DX-i kohta, sagedusalade ja režiimidega, kus teda kuuldakse.
- **Topeltkuulamine SDR + raadio** õigete loendurite ja piduriga kaugete vastuvõtjate jaoks.
- **Programmiga sama arhitektuuriga ExtIO**: 64-bitine NBMODES (x64) laadib 64-bitiseid ExtIO DLL-e, 32-bitine NBMODES (x86) 32-bitiseid (selliseid on peaaegu kõik HDSDR-i jaoks tehtud). Vale arhitektuuriga DLL annab selge teate: paigalda DLL-iga sama arhitektuuriga NBMODES.
- Aken **Telnet cluster** serveri tekstiga ja aken **Aircraft data** (lennukiandmed) kõigi andmevahetustega airplanes.live'i, VHF e Superiori ja OpenSkyga.
- Teine kanal ja laiad kanalid eraldi lõimes: neljast kanalist alates umbes veerandi võrra vähem CPU-d.

## Pöördseade ja aken «Station»

- **☰ › Tööriistad › Station (rotator, power, SWR)…** (jaam: pöördseade, võimsus, SWR): pöördseade (Turn, Stop, To DX, Long path) ja raadio võimsusmõõtja ühes aknas.
- **Pöördseade kuumadele punktidele A/B** meteoorhajumise režiimides, skedi alguses valitud poolega.

## Makrod nagu MSHV-s

Tx1–Tx7 makrod nagu MSHV-s, ka MSK144, FT8, FT4, Q65 ja JT65 jaoks, on seadete vahekaardil **Tx Makrod**; **☰ › Tööriistad › MS macros (as MSHV)…** (MS-makrod nagu MSHV-s) avab selle vahekaardi. Vaikemakrod annavad samad sõnumid nagu varem.

## Mälu vähese RAM-iga arvutitel

- **Juga ja graafikakaart**: mõne graafikakaardiga võttis GPU joonistatud juga järjest rohkem mälu. Nüüd NBMODES märkab seda, viib joonistamise protsessorile ja ütleb seda olekureal. Valikuga **☰ › Vaade › Välimus › Joa ja spektri joonistamine › Automaatne (GPU, kui sobib)** proovib see 7 päeva pärast uuesti GPU-d; valikuga **Alati GPU-ga** jääb see GPU-le.
- **Paneelide ajalugu**: 4 GB või väiksema RAM-iga arvutitel hoiavad dekodeeringupaneelid viimast 1000 rida (kuni 1.13 oli 2000; 32-bitises versioonis rohkem kui 4 GB mäluga on 2000), nii et pikkadel seanssidel mälu ei kasva.
- **Kiirem CALL3.TXT**: see loetakse sisse sekundi murdosaga, hiline faas ei hoia sellest mälus teist koopiat ja fail salvestatakse kõige rohkem kord tunnis ning sulgemisel.

## Sulgemine, hangumised ja logid

- **Sulgemisel enam ei hangu**: raadiot oodatakse kõige rohkem 10 sekundit ja CALL3.TXT kirjutatakse taustal; NBMODES sulgub ka siis, kui raadio või mõni ühendus ei vasta.
- **Hangumise hoiatus**: kui NBMODES on 60 sekundit külmunud, ütleb seda aken «NBMODES is not responding» (NBMODES ei vasta) ja valmistab töölauale tugipaketi zip-faili, mille saad saata IC8TEM-ile. Saad valida **Wait** (oota) või **Sulge**.
- **«Preparing the callsign list…»** (kutsungite loendi ettevalmistamine…): see rida ilmub olekuribale, kui NBMODES loeb kutsungite loendit uuesti, et see ei paistaks külmunud.
- **Üksikasjalikud logid**: alles hoitakse viimased 30 päeva, vanemad kustutatakse ise.

## Turvalisemad uuendused ja salvestatud failid

- **Uuendused kinnitusega**: ainult ametlikud versioonid, tokenit pole vaja luua, mitte kunagi saatmise ajal, üks allalaaditud koopia, varukoopia enne paigaldamist ja tagasipöördumine eelmisele versioonile, kui midagi läheb valesti.
- **Salvestatud failide koristamine**: «Eemalda salvestatud failid 30 päeva järel» ja «Säilita salvestatud WAV-failid» kustutavad ainult faile, millele programm on ise nime andnud; varem kustutas esimene kaustast kõik vanad failid.
- **Uuenduste kontroll kõige rohkem kord päevas**: NBMODES ei küsi GitHubilt igal käivitamisel; **Kontrolli kohe** kontrollib alati kohe.
- **Avakuva**: kui märkisid **Do not show this again** (ära näita seda enam), ilmub see iga uue versiooniga üks kord uuesti; kast võtab nüüd klõpsu alati vastu.

## Viimased täiendused versioonis 1.11.0

- **Arvutitel, mis ei jõua** (punkt 490): esimene dekodeerimine ulatub 4000 asemel 3000 Hz-ni, seejärel vähendatakse tsükleid ja tundlikkust; kui arvutil on taas varu, läheb see ise tagasi 4000 Hz-le. Vt peatüki **Dekodeerimine** jaotist «Aeglased arvutid».
- **JTDX-vaade** (punkt 500): nuppude **Otsi** ja **Lisa** juures loed DX-i asimuuti ja kaugust (**Az** ja **km**; MS-režiimides ka **HOT** ja **El**), nagu JTDX-is. Nuppe Tx1–Tx6 saab lugeda ka kitsa aknaga ning eraldi aken **Olek ja dekodeerimine** avaneb põhiakna kõrvale.
- **Kompaktne vaade: «Kes mind kuuleb»** (punkt 503): kui Multi Answer on väljas, näitab selle kaart **Kes mind kuuleb**: viimased jaamad, mis sind PSK Reporteri järgi vastu võtsid (kutsung, dB, kaugus, mitu minutit tagasi); «recent/far» (hiljutised/kaugemad) muudab järjestust ja ⧉ avab täieliku loendi, mis on ka menüüs **Aknad › Jaamad, mis mind kuulevad (PSK Reporter)**.
- **Punast ja sinist esiletõstmist enam pole** (punkt 502): punane (DX-i kutsung) ja sinine (DX-i lokaator) esiletõstmine, mis oli päritud WSJT-X Improvedist, on kõigist vaadetest eemaldatud; need kaks kasti on Seadetest kadunud.
- **Multi Answer** (punkt 499): järjekorrast võetud jaam, mis kunagi ei vasta, jäetakse 3 kutse järel; see, kes on juba vastanud, järgib seadet «Katseid pesa kohta enne sellest loobumist». Kui ta kutsub uuesti, läheb ta tagasi järjekorda. Kui sagedusala vahetada raadio nupuga, Multi Answer ja Jaht W&P+ peatuvad.
- **FT-847** (punkt 504): märgi **Loe ja näita PWR ja SWR** (Seaded › Raadio) ja pane raadio METER-klahv asendisse PO: TX-is näitab NBMODES võimsust nagu JTDX (ligikaudsed vatid). FT-847 võimsust ei saa CAT-iga seada: liuguri **Võimsus** asemel on tekst «Võimsus: raadiol».
- **CAT-port** (punkt 499): kui CAT-i COM-port kaob, ühendub programm ise uuesti, kui see tagasi tuleb (TX jääb välja). Raadio vale režiimi parandab NBMODES ise (punkt 497). **Testi CAT-i** ainult kuulamise koopias jääb punaseks («Raadio on juba kasutusel») (punkt 491).
- **Abi ja esimene käivitamine** (punkt 491): **Abi › Näita avakuva uuesti**; uue versiooni esimesel käivitamisel ilmub väike aken uudistega ja nupuga **Ava käsiraamat**, ainult üks kord; teisel MS-ekraanil on oma seaded; JTDX-i import toob kaasa ka raadio sisse- ja väljalülitamise (RigPower); tugi-zip-faili nimi on `NBMODES-support-…zip`.
- **Kinni jäämine saatmise ajal** (punkt 494): kui NBMODES jääb saatmise ajal kauemaks kui 15 sekundiks kinni, vabastab ta ise PTT ja heli ning lülitab Luba Tx välja: saatmine ei alga uuesti enne, kui lülitad selle jälle sisse.
- **Ketas** (punkt 494): üksikasjalikud logid ei ületa kokku 200 MB; kui kettal on vähem kui 500 MB vaba ruumi, kustutab NBMODES salvestatud WAV-failid, mis on vanemad kui üks päev (viimase päeva omi mitte kunagi).
- **Heli ja ooterežiim** (punkt 495): peatunud heli: hoiatus 5 s pärast ja uus katse; pärast ooterežiimi lülitab Luba Tx välja ning ühendab raadio ja heli uuesti (kella parandus ei ole ooterežiim); UDP-port on juba hõivatud: aken pakub uusi porte või otsib teisi.
- **Isetaaste** (punkt 496): dekooder, mis sulgub, käivitub ise uuesti; lukus ADIF-logi: varufail ja uus katse; ekraanilt väljas olevad aknad tulevad ekraanile tagasi. Kui viirusetõrje paneb dekooderi või ühe selle DLL-i karantiini, NBMODES ei sulgu: hoiatus ütleb, milline fail puudub ja kuidas seda taastada (või uuesti paigaldada), nupuga **Proovi uuesti**; kuni fail puudub, tuletab seda meelde püsiv punane tekst ja sellele klõpsamine avab hoiatuse uuesti.
- **Mälu, ALL.TXT, duplikaadid, .ini** (punktid 497 ja 499): vähese mäluga 32-bitine versioon vabastab osa mälust ja hoiatab ühe korra; ALL.TXT on üks fail kuus; duplikaat-QSO logitakse siiski, hoiatusega; rikutud seadete .ini asendatakse ise varukoopiaga.
- **Testid (`--test-mode`)** (punkt 492): NBMODES ei laadi internetist midagi alla (CALL3, LoTW, cty.dat, Hamlib, näidised, DX-ekspeditsioonide kalender). Õpitud lokaatorid lähevad faili `CALL3-in-attesa.txt` ja sulgemisel faili CALL3.TXT; CALL3.TXT, mille lõpus on topeltblokid, puhastab end ise ilma kirjeid kaotamata; käsitsi, fikseeritud ja klastri kirjed ei muutu enam spotidega.

### JTAlerti kasutamine koos NBMODES-IC8TEM-iga

JTAlert ei tunne NBMODES-IC8TEM-i veel nime järgi: käivitamisel otsib see WSJT-X-i (`wsjtx.exe`) ja võtab UDP-pordi selle seadetest. Seepärast käivita kord WSJT-X, enne NBMODES-i.

1. WSJT-X-is, Settings › Reporting, märgi üles «UDP Server» aadress ja port (tavaliselt `127.0.0.1` ja `2237`); jäta «Accept UDP requests» sisse.
2. NBMODES-is samal kaardil (Seaded › Raporteerimine): **sama aadress ja sama port**, «Nõustu UDP taotlustega» sees ja «Esitle end UDP kaudu WSJT-X-ina» sees. Sulge NBMODES.
3. Käivita WSJT-X, siis JTAlert; oota, kuni see ühendub.
4. Sulge WSJT-X; **JTAlert jäta tööle**.
5. Ava NBMODES: mõne sekundi pärast saab JTAlert dekodeeringud, hoiatused ja logitud QSO-d ning topeltklõps kutsungil JTAlertis vastab sellele NBMODES-is.

Ära kunagi käivita WSJT-X-i ja NBMODES-i koos samal UDP-pordil ega samal raadiol. Port peab olema mõlemas sama ja JTAlert loeb seda ainult käivitamisel: kui sa seda muudad, sulge kõik ja käivita uuesti. Kui käivitad JTAlerti uuesti, korda samme 3-5. Hoia «Esitle end UDP kaudu WSJT-X-ina» sisse lülitatuna. Võtmega `--rig-name` kasuta mõlemal sama nime. JTAlert 2.100 ja uuemad ei tööta Windows 7-l ega 8-l.

## Tänud

Täname **NB2** filtrite (NR0V, LZ2HV, DL2FW) ja **ZAP**-i (K1JT ja WSJT Development Group) ideede autoreid, PA1HD-d QO-100 ideede eest ning testijaid, kes seda versiooni proovisid: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY ja teisi. Testijad on ka peatükis **Tänusõnad**.

# Mis on uut versioonis 1.5.0

- **MSHV vaade** (*Vaade › Põhiakna paigutus › MSHV vaade*): üks aken nagu MSHV-s, mille sees on MS-ekraan (praegune ja eelmine periood, Tone/Contrast, 2D/1D, D1/D2, Speed, Start ja Band, Save 1/Save 2, ZAP, NB2) ning Sagedusala tegevus ja Rx sagedus kõrvuti. Sama menüüga naased tavalisse või kompaktsesse vaatesse.
- **Icom LAN**: uus raadio «Icom LAN» menüüs *Seaded › Raadio*: CAT, PTT ja 48 kHz heli üle võrgukaabli, ilma helikaardi ja USB-kaablita; kasutaja ja parool süsteemi võtmehoidjas, mudel tuvastatakse automaatselt. *Päris raadioga veel testimata.*
- **Üks Filtrite aken**: WSJT-X-i vahekaart Filtrid on nüüd osa NBMODES-i Filtrite aknast; peidetavad märksõnad ja kutsungid on ühel väljal.
- **Meteoorhajumine**: «Fast Graph» on nüüd *Vaade › Meteoorhajumise ekraan*; ekraan ei suurenda enam valitud pingi, sellel on liugur «Valge joone tase» (±20 dB) ja pole enam paneeli «Pingide dekodeeringud». MSK144/FSK441 puhul on TX-nupul kiri «TX 1st/odd» / «TX 2nd/even». Ekraanil klõpsu dekodeerimine töötab eraldi ega külmuta enam akent.
- **MSK144**: iga ping läheb kohe nii WSJT-X-i kui ka MSHV dekoodrisse ja ilmub kohe Sagedusala tegevusse; meteoorhajumise režiimides ei eemalda ükski filter ridu; «Automaatne» kasutab alati mõlemat dekoodrit.
- **Uus KST vestlus**: tuba ripploendist, filtrid kauguse järgi, «Mulle», «Ainult režiimis QRV», «Peida töötatud»; sõnumid kompaktses tabelis ja nupud DX kutsungi, Sked?, QRV siin, pöördseadme ja aircraft scatteri jaoks.
- **Dekodeeringud nagu JTDX 2.2.160-s**: vaikevärvid võetud JTDX-ist; CQ/73 ridadel lõpeb taust punkti juures; värvilistel ridadel on tekst heledal taustal must ja tumedal valge, ka pärast teema vahetamist. Kui periood ei näita ühtegi rida, ei jää selle hall joon alles: järgmise perioodi joon asendab selle.
- **Menüüd**: «FT8 Activity» ilma nädalapäevata; «FT8 AGC kompenseerimine» kohe «Vähenda valedekodeeringuid» all; mõlemad võrdlustestid menüüs *Tööriistad › Testid ja võrdlused*; tõlgitud teemade nimed.
- **Üksikasjalik logi**: fail hoiab ainult viimast päeva, ülejäänu läheb arhiivi (*Fail › Üksikasjalik logi*).
- **EME ja katsestend**: Doppler võrreldud MSHV-IC8TEM-i ja sõltumatu arvutusega (NBMODES on õige kuni 10 GHz-ni); Q65-60D ja Echo testitud simuleeritud signaalidega; LDPC(128,90) ja LDPC(174,91) võrdlus failis `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: alles jääb ainult x86_64 pakett.

# Mis on uut versioonides 1.4.1 ja 1.4.2

- **JTDX-stiilis dekodeeringud**: positiivne ja negatiivne DT on samas veerus; LoTW punktiga märk tuleb kohe perioodi halli joone järel; seejärel riik ja a priori märgis (a1…a9, (L)). Midagi uut (DXCC, ruut, prefiks, kutsung) värvib kogu rea tausta, paksus kirjas.
- **Kompaktne vaade**: sagedus, kell ja «TX 00/30» ainult ülemisel ribal; kuus suurt nuppu 2×3 ruudustikus; kitsad Tx1–Tx6, mille paremal on veerus Vol RX, AGC, Vol TX ja tase; nupp **Filtrid** «TX 00/30» kõrval (klõps = filtrid sisse/välja, roheline = sees; paremklõps = filtrite aken).
- **Tavaline vaade**: kui suurte nuppude kõrval pole ruumi, lähevad helitugevused veergu Tx1–Tx6 paremale. Väiksemad suured nupud (10 pt) ja kitsamad külgveerised.
- **Teema «Malva»** (kahvatulilla) menüüs *Vaade › Teema*.
- **FT8 nagu JTDX 2.2.160-s**: AGC kompenseerimine (*Dekodeeri › FT8 AGC kompenseerimine*, vaikimisi väljas: lülita see sisse ainult siis, kui raadio AGC on sees) ja automaatne DT tsentreerimine.
- **Multi Answer**: kui RR73-sid on rohkem kui pesi, logitakse ainult need QSO-d, mille RR73 tõesti eetrisse läheb.
- **CALL3.TXT**: üks fail 1 324 009 kutsungiga (allalaaditud allikad, IC8TEM-i logidest pärit püsivad lokaatorid, vhf.csv, JTDX-i call3) ja **DM4X** klaster, mis parandab jaamade enda deklareeritud lokaatoreid.
- **FT8 Activity**: päev ja kellaaeg UTC-s, saatmiseks mõeldud ADIF-väljavõte õhtu lõpus või sulgemisel, lokaator mitme allika võrdlusest (vt peatükki FT8 Activity).
- **Lairiba kuulamine**: väli Sagedused aktsepteerib ka «7.074.000», «14074 kHz», «28.074FT4» ja ütleb, millest see aru ei saanud.
- **EME**: Tx Shift kuni ±999,999 MHz 1 kHz sammuga, tegeliku TX-sagedusega.
- **Linux**: paketid Arch Linux ARM-ile (aarch64) ja Arch/Manjaro/EndeavourOS-ile (x86_64), paigaldaja (`sudo pacman -U …`) või arhiiv kasutamiseks ilma paigaldamata (`./nbmodes.sh`).

# Paigaldamine ja esimene käivitamine

## Paigaldamine

1. Käivita paigaldusprogramm `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (64-bitine Windows) või `…-windows-x86-setup.exe` (32-bitine Windows) ja järgi samme. NBMODES paigaldub WSJT-X-i ja JTDX-i kõrvale neid puutumata: kaustad, seaded ja logid on eraldi. Kui sul on 1.9.0 või 1.10.0, loe osa «Kuidas minna üle versioonile 1.11.0».
2. Paigaldusprogramm ei sisalda SDRplay API-t ega ExtIO jaoks vajalikku Icomi DLL-i: vajadusel laadi need alla tootjate saitidelt.
3. Esimesel käivitamisel töötab **automaatne vastuvõtutest**: see kontrollib heli, CAT-i, dekoodrit test-WAV-failidel, kaustu ja võrku ning kirjutab tulemuse üksikasjalikku logisse (read `COLLAUDO`). See ei saada kunagi.

## Avakuva ja põhiaken esimesel käivitamisel

NBMODES-i käivitumise ajal ilmub **avakuva**. Kui märgid **Do not show this again** (ära näita seda enam), siis sa seda enam ei näe, aga alates versioonist 1.11.0 ilmub see uuesti **üks kord iga uue versiooniga**. Esimesel käivitamisel avaneb põhiaken **maksimeerituna**; edaspidi avaneb see nii, nagu see sulgemisel oli.

## Juhendatud esimene käivitamine

Esimesel käivitamisel pakub aken samm-sammult:

- **seadete importimist** WSJT-X-ist, JTDX-ist või MSHV-st (**Fail › Impordi seaded WSJT-X / JTDX / MSHV-st…**). Teiste programmide faile ainult loetakse: näed eelvaadet ja seaded jõustuvad, kui vajutad OK. JTDX-ist tuuakse ka värvid (hele ja tume), sõnumifiltrid, otsitavate loendid, hoiatused ja kuni 8-märgiline lokaator, otsitud riigid (ka WAE üksused, näiteks IT9 Sitsiilia), JTDX-i filtrid, mis peidavad kutsungeid või riike (ainult kui need olid JTDX-is sees: kutsungid lähevad Ignore Listi, riigid DXCC filtritesse), **Hide partially transmitted messages** (peida osaliselt saadetud sõnumid) ja FT8 läbimiste arv; paroole ja tokeneid ei võeta kunagi;
- **logi importimist** QLogist, Log4OM-ist, CQRLOG-ist või ADIF-failist (**Fail › Logi › Impordi QSO-d**). Algset logi ei muudeta kunagi;
- **kutsungi, lokaatori ja helikaardi** kontrolli. Kui helikaart puudub, ütleb hoiatus seda kohe.

Kõige uuesti tegemiseks kasuta **Fail › Juhendatud ümberseadistamine…**, mis läbib samad sammud.

## Jaama profiilid

Kui kasutad mitut raadiot või jaama, on iga WSJT-X konfiguratsioon **profiil**. Menüü **☰ › Profiilid** loetleb need: aktiivne on märgitud, teised aktiveeritakse ühe klõpsuga (raadio, heli ja kõik profiili seaded muutuvad koos).

**Alamprofiilid kutsungi kaupa** on midagi muud: need muudavad ainult kutsungit ja lokaatorit (näiteks IC8TEM kodus ja IC8TEM/P portatiivina) ning dekodeeringud jäävad alles. Tava- ja JTDX-vaates valid need ülemise sinise riba **profiilivalijast**, kohe pealkirja järel: selle menüü loetleb profiilid (aktiivne on märgitud) koos kirjetega **New profile…** (uus profiil), **Edit this profile…** (muuda seda profiili) ja **Delete this profile…** (kustuta see profiil), ning kõrval olev **«+»** loob uue. Kui sinine riba on liiga kitsas (aken kitsam kui umbes 900 pikslit), asendab profiilivalijat all nupp profiili nimega; kompaktses ja MSHV vaates on see nupp alumisel ribal. Vahetus lükatakse tagasi, kui saadad või QSO on pooleli.

# Põhiaken

## Akna alad

- **Sagedusala tegevus** (vasakul): kõik perioodi dekodeeringud.
- **Rx sagedus**: sinu vastuvõtusageduse ja käimasoleva QSO read.
- **Käsukaart**: sõnumid Tx1–Tx6, sagedus, kell, suured nupud (Luba Tx, Peata Tx, Monitor, Häälesta), RX ja TX helitugevus.
- **Parem veerg**: kokkuvolditavad kaardid **Olek**, **Järjekorrad ja loendid**, **Dekodeeri**, FT8 Activity ja Filtrid. Lohista serval olevat riba, et seda laiendada või kitsendada; topeltklõps taastab automaatse laiuse.
- **Režiimi- ja sagedusalanupud**: üleval või paremal veerus (**Vaade › Sagedusalad ja režiimid paremal**). Menüüga **Vaade › Režiimi- ja lainealanupud…** valid, milliseid nuppe näidata. Kui read ei mahu või kui **Vaade › Show the Mode and Band rows** (näita režiimi ja sagedusala ridu) on väljas, muutuvad **Režiim** ja **Sagedusala** ülemisel sinisel ribal ripploenditeks (*Seaded › Muu › Mode and Band rows:* Automaatne / Always shown / Always hidden; Automaatne peidab read, kui akna laius on alla 1100 piksli).
- **Spekter**: vaikimisi näitab see 0–3000 Hz; dekodeerimine ulatub ikkagi vähemalt 4000 Hz-ni (ka hiline faas ja teine SDR-kanal; alumine piir järgib välja **Algus**).

## Automaatne paigutus ja väikesed ekraanid

**Vaade › Põhiakna paigutus** pakub kolme valikut:

- **Automaatne**: NBMODES valib paigutuse akna laiuse ja kõrguse järgi;
- **Sagedusala tegevus täiskõrguses**: dekodeeringud vasakul täiskõrguses, käsud paremal;
- **Klassikaline**: WSJT-X paigutus.

Samas menüüs, osas «Vaade», valid vaate: **Tavavaade**, **Kompaktne vaade**, **MSHV vaade** või **JTDX-vaade**. Alates versioonist 1.11.0 on käsud igas vaates samad; sisselülitatud käsk, mida vaade ei näita, on loetletud kirjega «**⚠ Active, not shown here: …**» (aktiivne, siin ei näidata).

**JTDX-vaade** on nagu JTDX-is: Sagedusala tegevus vasakul täiskõrguses, käsud Rx sageduse kohal ja all, kitsaste nuppudega. Alates 1.12.0 kolme ja kahe veeruga kujusid enam ei ole.

Kui valitud paigutus aknasse ei mahu, kasutab NBMODES lähimat, mis mahub, ja kirjutab selle logisse (rida «Disposizione finestra»).

### Kompaktne vaade (kaks NBMODES-i kõrvuti)

**Vaade › Kompaktne vaade** (Ctrl+Shift+P) on mõeldud kahe NBMODES-i kõrvuti hoidmiseks 1920×1080 ekraanil, näiteks üks iga raadio jaoks. Menüüriba ja nuppude asemel on üks rida:

- **☰** avab menüü, sama mis igas vaates (ka Ctrl+Shift+M), kõige üleval **Automation** (automatiseerimine);
- **eksemplari nimi** (antud võtmega `-r`, näiteks `nbmodes.exe -r "IC-9700"`) selle värvis; värv on ka rea ülemine serv ja seda muudetakse menüüs **Vaade › Eksemplari värv…**;
- ripploendid **Sagedusala** ja **Režiim**, siis sagedus, UTC aeg, TX periood, helitase ja CAT olek.

Sagedusala tegevus võtab vasakul kogu kõrguse; paremale jäävad Rx sagedus, käsukaart ja selle all **Multi Answer** (väljas: väike kaart nupuga **Lülita sisse**); kui Multi Answer on väljas, on kast **Commands** (käsud) kaardi käskudega ja nuppude all on alati **Hoia Tx sag.**, **Vol RX** ja **Vol TX**. Kaardid Olek, Järjekorrad ja loendid ning Dekodeeri, legend ja nupud kaovad. WSPR-is kaardiveerg jääb. Täisaknasse naasmiseks vajuta uuesti Ctrl+Shift+P.

Ekraanidel, mis on väiksemad kui 1600×900, on menüüs **Seaded › Üldine › Ekraan** kirje **Väike ekraan**: õhemad nupud ja väljad ning font MS Shell Dlg 2 suurusega 8 punkti. Valikuga **Automaatne** otsustab programm käivitamisel.

## Kaart Olek

Kaart **Olek** näitab ruudustikus: raadio ja CAT, TX, võimsus ja SWR, praegune tegevus, viimane saade, Doppler, võrk, heli, RAM-i ja CPU kasutus. Kui raadio ei vasta, kui heli puudub üle 10 sekundi või kui CAT kaotab vastuseid, ilmub hoiatus siia, mitte hüpikaknasse.

## Kell ja periood

- Suur **UTC kell** näitab arvuti aega. Erinevus NTP-serverist («NTP +0.03 s», vaikimisi `pool.ntp.org`, muudetakse paremklõpsuga) on all paremal ribal ja muutub üle ±0,5 s punaseks.
- **Automaatne kellaparandus** (alates versioonist 1.11.0): NBMODES mõõdab kella NTP-serveriga (või kui ükski server pole vastanud üle 30 minuti, FT8/FT4 dekodeeringute keskmise DT-ga) ja **parandab selle ise** kuni ±3 s, üks samm perioodi kohta, mitte kunagi saatmise ega häälestamise ajal. See nihutab ainult oma perioode (vastuvõtt, saatmine, dekodeeringute UTC aeg); Windowsi kella ei puudutata. Parandust ei salvestata. Väike aken põhiakna paremas ülanurgas hoiatab midagi blokeerimata, näiteks «⚠ Clock ahead 0.72 s (NTP)», nuppudega **Correct … s** (paranda … s) ja **Remove correction** (eemalda parandus) ning kastiga **Paranda automaatselt**. Kui kell on vale rohkem kui 3 s, palub see Windowsi aja korda teha (*Sätted › Kuupäev ja kellaaeg › Sünkrooni kohe*).
- **Paremklõps NTP erinevusel** alumisel ribal: **Paranda automaatselt** (vaikimisi sees; väljas olles NBMODES ainult hoiatab), **Remove correction (… s)** (eemalda parandus) ja **NTP server...** teise serveri valimiseks.
- **Perioodiriba** on sinu perioodis roheline, vastuvõtul hall ja saatmisel punane.
- Kast **TX 15/45** (või 00/30) ütleb, millises minutipoolel sa saadad.

## Sagedus: klõpsud ja ratas

Sagedusel (QRG) saad:

- **vasakklõpsuga numbril** seda vähendada ja **paremklõpsuga** suurendada, nagu JTDX-is;
- kasutada hiire **ratast** klõpsamata: numbri kohal muudab see seda numbrit, mujal liigutab ±1 kHz. Sagedus läheb raadiole 150 ms pärast viimast sammu. Saatmise ajal ratas ei tee midagi.

# Seaded

Ava need menüüga **Fail › Seaded...** või klahviga **F2**. Kui avad need vastuvõtu ajal, ootab avamine perioodi lõppu: dekodeeringuid ei kao. Väikestel ekraanidel jääb aken ekraanile ja iga lehte saab kerida.

> **Ratas väljadel.** Arvuväli või ripploend muudab väärtust rattaga **alles pärast väljale klõpsamist**. Ilma klõpsuta kerib ratas lehte: midagi ei muutu kogemata.

## Raadio (CAT)

- Vali raadio, port ja kiirus nagu WSJT-X-is. SDR-raadiote jaoks on **TCI** (ExpertSDR, SunSDR ja ühilduvad), RX ja TX heli üle TCI ilma taaskäivituseta.
- **CAT-otsing**: kui sa ei tea, milliseid seadeid kasutada, proovib automaatne otsing porti, kiirust, kättlust ja RTS-i. See ei saada kunagi. Käivitub ka raadio veaaknast.
- **Split**: «Rig» või «Fake It». Kui ExpertSDR lülitab spliti ise uuesti sisse, lülitab NBMODES selle jälle välja.
- **Transverteri nihked**: menüüs **Seaded › Sagedused**, iga sagedusala jaoks eraldi RX ja TX nihkega (veerg *Offset TX*; tühi = sama mis RX).
- Kui **raadio lükkab sagedusala tagasi** (näiteks 144 MHz ainult HF-raadiol), ilmub kohe hoiatus ja sagedus jääb muudetavaks.
- **Üksikud CI-V vead** (IC-7300 ja sarnased): Hamlib proovib kolm korda, enne kui juhtimise sulgeb. Soovitus: *CI-V Transceive* väljas ja samal CI-V pordil pole teist programmi.
- **Radio power** (raadio toide): **☰ › Tööriistad › Radio power** lülitab raadio sisse ja välja, nagu JTDX-is (kaks kasti menüüs *Seaded › Raadio*).
- **«Fake It»** spliti korral ei võeta teisest kasutusest järele jäänud VFO B-d enam saatesageduseks.
- **Raadio ei vasta** (alates versioonist 1.11.0): punases kastis «Jaama juhtimise viga» on lingid **Seaded**, **Otsi CAT seadeid…** ja **Detailid** (viimased Hamlibi teated). Kui raadio pole 45 sekundit vastanud (ühendus on jäänud kinni pordi draiverisse), palub hoiatus raadio USB-kaabli mõneks sekundiks lahti ühendada (või raadio välja ja sisse lülitada); NBMODES ühendub ise uuesti iga 5 s järel, pärast esimest minutit iga 30 s järel, ja saatmine jääb välja, kuni selle uuesti sisse lülitad.
- **TCI** (alates versioonist 1.11.0): kui SDR-programm lakkab avatud ühenduse korral vastamast, küsib NBMODES 10 sekundi pärast RX-heli uuesti ja 20 sekundi järel ilma elumärkideta sulgeb ühenduse ning ühendub iga 5 sekundi järel ise uuesti, mitte kunagi saatmise ajal. Kast «TCI connection lost» (TCI ühendus katkes) ütleb seda; kuni ühendus pole tagasi, ei saadeta midagi.
- **Sulgemine ja kinni jäänud eksemplar**: sulgemisel ootab NBMODES raadiot kõige rohkem 10 sekundit. Kui järgmisel käivitamisel on eelmine eksemplar ikka kinni, sulgeb nupp **Close the stuck copy and start normally** (sulge kinni jäänud eksemplar ja alusta tavaliselt) selle.

### Mitu programmi samal raadiol

NBMODES pakub teistele programmidele **rigctld-serverit** (127.0.0.1:4532) ja **TCI-serverit** (ws://127.0.0.1:41001): **Tööriistad › Serverid teistele programmidele**. See on parem kui pordijagur: kui NBMODES näeb oma CAT-pordil teisele programmile mõeldud vastuseid, ütleb ta seda kaardil Olek («CAT: missing replies»).

**Kaks NBMODES-i samal raadiol: ainult kuulamine** (alates versioonist 1.11.0). Kui avad teise NBMODES-i sama raadioga (sama COM-port või sama TCI aadress, port ja vastuvõtja), ilmub kast «Radio already in use» (raadio on juba kasutusel) ja teine eksemplar käivitub **ilma CAT-ita, ainult kuulamiseks**: see võtab heli vastu (TCI heliga isegi mitte seda), ei juhi raadiot ega saada; Luba Tx, Häälesta ja CQ on hallid. Sinu seadeid ei muudeta: et raadiot sealt juhtida, sulge teine NBMODES ja käivita see uuesti. See ei kehti rigctld, Omni-Rigi, DX Labi, HRD ja FLRigi kohta, mis juba jagavad raadiot; sama TCI-raadio RX1 ja RX2 ei blokeeri teineteist.

## Heli

Nagu WSJT-X-is. Lisaks on kaardil Olek sisendtaseme näidik ja see annab teada heli puudumisest. Helitugevused **Vol RX** ja **Vol TX** on suurte nuppude reas; dB väärtuse saab käsitsi sisestada. **Vol RX**, **Vol TX**, AGC ja võimsus muutuvad hiirerattaga alles pärast liugurile klõpsamist.

## Üldine: automaatjärjestus

- **TX valvekoer**: sekkumiseta saatmise minutid, mille järel TX peatub. Sama väärtus on ka põhiaknas.
- **Kordusi vastuseta** ja **siis CQ**: mitme vastuseta sama sõnumi saatmise järel automaatjärjestus loobub (vaikimisi 4, 0 = mitte kunagi). Kui *siis CQ* on väljas (vaikimisi), saatmine peatub (Luba Tx lülitub välja, DX kutsung jääb alles); kui *siis CQ* on sees, DX tühjendatakse ja programm naaseb CQ juurde. Kehtib, kui *Auto Seq* on sees, mitte Multi Answeri, Fox/Houndi ja võistluste puhul.
- **Allow TX on the same frequency as the DX** (luba saatmine DX-iga samal sagedusel; kast **Käitumine**, vaikimisi sees): FT8/FT4-s, kui kutsud DX-i tema sagedusel ja ta vastab kellelegi teisele, TX jätkub. Väljas: TX peatub, nagu WSJT-X-is ja JTDX-is. Fox/Hound, võistlused, Jaht W&P+ ja Multi Answer jätavad peatuse alles.
- **MS: loobu pärast**: meteoorhajumise juhuslikes QSO-des (MSK144, FSK441, JTMS, ISCAT, JT6M), kui Auto on sees, mitme minuti järel ilma kutsutava jaama pingita naaseb programm CQ juurde (vaikimisi 10, 0 = mitte kunagi).
- **Logi filtreerimine** (jaama andmete all): «Kasuta praegust kutsungit» ja «Filtreeri logi alates kuupäevast/kellaajast». Need tagavad, et «varem töötatuks» loetakse ainult õiged QSO-d.

## Logi ja LoTW

LoTW kasutajad: kutsung loetakse LoTW kasutajaks, kui see laadis üles vähem kui N päeva tagasi **või** pärast valitud kuupäeva. LoTW märk rea lõpus lülitatakse sisse menüüs **Vaade › Välimus**.

# Dekodeerimine

## FT8 ja FT4 kolmes etapis

NBMODES dekodeerib iga FT8 perioodi kolmel hetkel:

1. **varajased dekodeeringud** umbes 11,8 ja 13,5 s juures, et tugevaid signaale kohe näha;
2. **lõplik dekodeerimine** umbes 14,7 s juures, mis juhib automaatjärjestust;
3. **hiline faas** (*Dekodeeri › FT8/FT4 hiline faas*): järgmise perioodi ajal, eraldi protsessis, loevad sama heli uuesti beta8 dekooder ja MSHV. Nii leitud ridadel on märkuste veerus **(L)** ja need läbivad valedekodeeringute filtri (vorming, ALLCALL7/CALL3, viimase tunni jooksul kuuldud kutsungid).

Hiline faas on **automaatne**: see lülitub ise välja, kui lõplik dekodeerimine jõuab hilja või arvuti on piiril, ja lülitub uuesti sisse, kui kõik on taas õigel ajal. Logi read `FASE TARDIVA` räägivad, mida see tegi. Testides andis see FT8-s umbes 4% rohkem ridu.

Hiliseid ridu saab klõpsata nagu teisi. Kui hiline rida on vastus sulle ja jõuab **3 sekundi jooksul** perioodi algusest (FT4-s 1,8 s), vastab Multi Answer kohe samas perioodis.

## Aeglased arvutid: kandidaatide loendi hõrendamine

Kui dekodeerimine ei jõua järele, kergendab NBMODES seda astmeliselt (**Dekodeeri › Arvuti jõudlus**):

1. kõigepealt vähendab FT8 kandidaate 60, 40 ja 25 protsendini, ridu kaotamata;
2. siis alandab tundlikkust ja tsükleid, ainult kui veel vaja.

Valikuga **Kandidaatide loendi hõrendamine (FT8): Automaatne** teeb see kõik ise; seda saab ka fikseerida või välja lülitada. Logi read `NBM decode load level` ütlevad, millisel astmel oled.

## Triiv (alates 144 MHz)

VHF-il ja kõrgematel sagedusaladel, kui DX-i (või sinu RX-sageduse lähedast signaali) ei dekodeerita, otsib NBMODES **lineaarset triivi** kuni ±5 Hz/s (reguleeritav ±2 kuni ±6 vahekaardil Dekodeeri), parandab selle ja proovib uuesti. Nii taastatud read lõpevad tähega **d**. IZ6NNH MadModem meetod.

## A priori (AP) dekodeeringud ja a priori filter

A priori dekodeeringud (märgistusega a1…a9, q1…q3) on kõige nõrgemad, aga ka kõige suurema veariskiga. **A priori filter** (**Vaade › A priori võrdlustest**):

- hoiab kinni lävest nõrgemad AP dekodeeringud (vaikimisi −22 dB) ja kirjutab need ainult faili ALL.TXT;
- näitab neid märgiga **[PSK]**, kui saatja on viimase 5 minuti jooksul PSK Reporteris aktiivne, või **[BIS]**, kui sama sõnum tuleb hilisemas perioodis tagasi;
- **näitab alati kohe** sõnumeid sulle jaamalt, kellega oled QSO-s.

Alates 50 MHz on filter vaikimisi väljas (kast «Ka alates 50 MHz»). Võrdlustesti aken näitab statistikat ja lubab kinnihoitud ridu käsitsi näidata (märk **[MAN]**, ei lähe kunagi automaatjärjestusse) või usaldada saatjat seansi lõpuni.

### Kuidas see töötab, samm-sammult

FT8- või FT4-teates on 77 bitti: 29 esimese kutsungi, 29 teise ja 19 ülejäänu jaoks (raport, lokaator, RR73 ja teate tüüp). Saatja lisab 14 kontrollbitti ja 83 parandusbitti: kokku 174. Dekooder töötab nii:

1. Kõigepealt proovib ta ilma abita. Kui see õnnestub, tuleb rida ilma märgiseta.
2. Kui ei õnnestu, eeldab ta osa teatest, näiteks kaht kutsungit, nagu oleks see täiuslikult vastu võetud, ja otsib ainult ülejäänut.
3. Ta kontrollib tulemust: see peab sobima signaali ja 14 kontrollbitiga. Kui ei sobi, ei tule midagi. Kontroll võib siiski eksida: juhuslikult läheb läbi üks katse 16 384-st, ja katseid on palju. Sealt tulevad valed read.
4. Kui kontroll õnnestub, tuleb rida kasutatud abi märgisega.

| AP | Eeldatud bitid | Loetavad bitid |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | mitte ühtegi: kontrollib ainult, kas see teade on olemas |

WSJT-X autorite järgi annab AP kuni 4 dB võitu, valesid dekodeeringuid on veidi rohkem. **a7** ja **a8** töötavad teisiti: nad võrdlevad signaali täielike teadete loendiga ja jätavad alles kõige sarnasema.

### Milliseid abisid ta QSO igal hetkel proovib

See sõltub valitud teatest (Tx1…Tx6), sest selle järgi teab dekooder, millist vastust oodata:

| Valitud teade | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 ja a6 vajavad DX-i kutsungit oma väljal. a7, a8 ja a9 järgivad oma reegleid, need on märgiste tabelis.

### Millal AP aidata ei saa

- **DX-i väli on tühi või vale.** Tühi: a3…a6 ei proovita. Vale: dekooder otsib valet jaama ja vale rida kannaks just seda kutsungit. Tühjenda väli pärast QSO lõppu.
- **Kaugel sinu sagedusest.** a3…a6 otsitakse ainult sinu RX-sageduse lähedalt (FT8-s ka TX): kui DX on liikunud, liigu kaasa.
- **Luba AP on väljas** või liitkutsungid: WSJT-X dekoodriga jäävad mõned abid proovimata.

### Kuidas AP-rida hinnata

Vaata **loetud** osa, mitte eeldatut: reas «IC8TEM K1ABC R-15 a3» luges dekooder ainult «R-15». Usalda, kui jaam oli juba seal, sarnase sageduse ja DT-ga, ja kui teade on see, mida selles QSO punktis ootad. Kahtle, kui kutsungit pole kunagi kuuldud, lokaator ei sobi riigiga või DT on imelik. Kahtluse korral oota veel üks periood: õige teade tavaliselt kordub, vale peaaegu mitte kunagi.

### Mida iga märgis tähendab

Märgis ütleb, **mida dekooder pidas teadaolevaks**: seda sõnumi osa ta signaalist ei lugenud, vaid eeldas. Ülejäänu («???») luges ta päriselt. Mida rohkem osi peetakse teadaolevaks, seda rohkem nõrku signaale välja tuleb, aga seda kergemini võib rida olla vale.

FT8-s töötab kaks dekoodrit: **mitmelõimeline** (vaikimisi, pärineb JTDX-ist) ja **WSJT-X** dekooder (kui mitmelõimeline on väljas). Need otsivad samu asju, mõne erinevusega, mis on tabelis kirjas. Näidetes oled sina IC8TEM ja DX kutsungi kastis on K1ABC (lokaator FN42).

| Märgis | Mida peab teadaolevaks | Millal ilmub | Kui palju usaldada, näide |
|---|---|---|---|
| **a1** | «CQ ??? ???»: ainult et see on CQ (võistlustel «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | kui kutsud CQ-d või pole QSO-s, ja pärast sinu 73-t; mitmelõimelisega ka siis, kui kutsud DX-i või saadad talle raporti | üsna: kutsung ja lokaator on signaalist loetud; kutsung, mida pole kunagi kuulnud, kontrolli üle. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: sinu kutsung alguses | mitmelõimelisega ainult 2 minuti jooksul pärast sinu saatmist; WSJT-X-iga, kui kutsud CQ-d, kutsud DX-i, saadad raporti või 73 | üsna: keegi kutsub sind, aga tema kutsung on loetud nõrgast signaalist: kontrolli see üle. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: sinu kutsung ja DX-i kutsung | QSO ajal, kui DX kutsungi kastis on tavaline kutsung (ilma veidrate `/` märkideta), ainult sinu RX- või TX-sageduse lähedal: HF-il kuni 5 Hz, 6 ja 4 m-l 15 Hz, alates 144 MHz 50 Hz (WSJT-X-iga alati 50 Hz) | hea: lugeda jääb ainult raport, R või lokaator. `IC8TEM K1ABC R-15 a3` |
| **a4** | kogu sõnum «IC8TEM K1ABC RRR» | pärast seda, kui saatsid R-i ja raporti (Tx3) või RRR/RR73 (Tx4), RX- või TX-sagedusest sama kaugel kui a3 | dekooder kontrollib ainult, kas see sõnum on olemas: tavaliselt õige, aga väga nõrga signaali puhul võib olla vale. `IC8TEM K1ABC RRR a4` |
| **a5** | kogu sõnum «IC8TEM K1ABC 73» | nagu a4 | nagu a4. `IC8TEM K1ABC 73 a5` |
| **a6** | kogu sõnum «IC8TEM K1ABC RR73» | nagu a4 | nagu a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | 30 s varem dekodeeritud rea kaks kutsungit (sama periood, paaris või paaritu), samal sagedusel ja sama DT-ga. Dekooder proovib kõiki võimalikke jätke (raport, R ja raport, RRR, RR73, 73, lokaator) ja jätab kõige selgema; kui eelmine rida oli CQ, proovib ainult sama CQ-d. Kehtib kõigi jaamade kohta, mitte ainult sinu QSO puhul | ainult FT8. Tavaliselt hilisest faasist (MSHV dekooder), kujul «a7 (L)», ka siis, kui AP on väljas; põhidekoodris ainult siis, kui mitmelõimeline on väljas, AP on sees ja pole Fox/Houndi | keskmiselt: kui jaam lõpetas või vahetas sagedust, võib see olla eelmise rea «kummitus». A priori filtri jaoks ei kinnita üks a7 teist a7-t. `IK0NHT K1ABC RR73 a7` |
| **a8** | loend täielikest sõnumitest sinu ja DX-i vahel: «IC8TEM K1ABC» üksi või raportiga (−30 kuni +30), R ja raport, RRR, RR73, 73 või lokaator, ning «CQ K1ABC FN42» | ainult FT8, ainult sinu RX-sagedusel (±5 Hz), kui DX-i kutsung **ja** lokaator on kastides, AP on sees, pole Fox/Houndi, ja ainult siis, kui selles perioodis ei tulnud ühtegi rida sinu RX-sagedusest 3 Hz piires | dekooder valib loendist signaaliga kõige sarnasema sõnumi. Aitab lõpetada rasket QSO-d; «?»-ga pole see eriti kindel. `IC8TEM K1ABC R-18 a8` |
| **a9** | mitmelõimelise dekoodri muud abid: jälgitava DX-i CQ koos tema lokaatoriga («CQ K1ABC FN42»), tema RR73 ja 73 ükskõik kellele («??? K1ABC RR73»), ka liitkutsungiga; sinu QSO oodatavad sõnumid sinu RX-sageduse lähedal; abid Houndis. Ka lairiba kuulamise (MSHV) read, mille AP tüüp on 9 või suurem | FT8, mitmelõimeline dekooder | kõige vähem kindel: kontrolli alati enne vastamist. `W1XYZ K1ABC RR73 a9` |
| **aN d** | nagu aN (näiteks «a3 d»): triivi parandamisega taastatud rida, mis leiti selle a priori abiga | FT8, triivi taastamine (alates 144 MHz), AP sees | nagu tähis aN; a priori filter hoiab selle kinni nagu teised AP-read. `IC8TEM K1ABC -15 a3 d` |

Q65-s algab märgis tähega **q**:

| Märgis | Mida peab teadaolevaks | Kui palju usaldada, näide |
|---|---|---|
| **q0** | mitte midagi: tavaline dekodeerimine, mitte a priori | nagu märgiseta rida. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | nagu a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | nagu a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???» või loend täielikest sõnumitest sinu ja DX-i vahel, nagu a8 | nagu a3 või a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», pärast seda, kui saatsid R-i ja raporti | nagu a4 (harv) |
| **q5** | q3 loend, otsides ka signaali triivi | nagu a8 (harv) |

Q65 märgise järel olev number loeb keskmistamisega liidetud perioode («q32» = q3 2 perioodi peale). Lõpus olev «#» tähendab, et jaam (Q65 pile-up režiimis) annab teada, et sai kätte oma partneri viimase saate. A priori filter kohtleb q1…q5 nagu a1…a9; q0 mitte.

Muud märgid samas veerus:

- **?** sõnumi järel, hall tekst: madala kvaliteediga AP dekodeering (või tundliku mootori leitud). a8 saab selle, kui sarnasus valitud sõnumiga on nõrk. a7-l seda kunagi pole.
- **(L)**: rida tuleb hilisest faasist; võib olla märgise järel («a7 (L)»). Üksi pole see a priori abi.
- **d**: triivi parandamisega taastatud rida (vaata «Triiv (alates 144 MHz)»). Kui see leiti a priori abiga, on tähis enne «d»-d («a3 d», vaata tabelit) ja a priori filter hoiab selle kinni nagu teised AP-read.

Teistes režiimides: **FT4**-l on ainult a1, a2, a3 ja a6 (a3 ja a6 ainult sinu RX-sagedusest 50 Hz piires, Fox/Houndis AP-d pole); **FST4**-l on a1, a2, a3 ja a6; **JT65**-l on AP-ga «aN», ühe numbriga rohkem, kui kasutab keskmistamist. Houndis ja võistlustel muutub a1…a6 sisu veidi (näiteks a1 = «CQ TEST ???») ja mitmelõimeline dekooder märgib Houndis suurema osa oma AP dekodeeringutest a9-ks.

## Müra ja häired

- **NB2** (FT8, «koos ja ilma»): üks läbimine mürasummutiga ja üks ilma.
- **AGC −60 dB**: kui raadio ei luba AGC-d CAT-i kaudu muuta, on olemas sagedusalade kaupa reguleeritav tarkvaraline RX sumbumine.

# Värvid, teavitused ja filtrid

## Ridade värvid

Värvid on nagu JTDX-is: **värv kehtib alati kogu reale**.

- **Tekst** ütleb sõnumi tüübi: CQ must, sõnumid sulle punased ja paksus kirjas, sinu DX-i read teistega hallid.
- **Taust** ütleb, mis on uut: DXCC, ruut, prefiks, kutsung, ka «sagedusalal» või «sagedusalade rühmas».
- **Varem töötatud**: läbi kriipsutatud.
- Värve kasutatakse kõigil ridadel, ka raportite, RRR ja RR73 puhul.

Prioriteetide järjekorda ja värve muudetakse menüüs **Seaded › Värvid**, kõigile sagedusaladele või rühmade kaupa (HF, VHF, UHF, Up).

### Tume teema: hallid read ja paksus kirjas read

Tumedates teemades on tavaline tekst peaaegu valge, seega hall ja paks kiri paistavad rohkem silma kui heledas teemas. Need pole vead: need ütlevad, mis rida see on.

- **Hall** (värv «muud standardsõnumid», tumedas teemas vaikimisi #9eb3a9, muudetakse Seaded › Teavitused):
  - **sinu DX** (kutsung DX-väljal) peab QSO-d teise jaamaga: tema read lähevad halliks, näed, et ta on hõivatud ja neid ei tasu klõpsata;
  - kui **«värvi iga rida»** on sees, kõik teiste vaheliste QSO-de read (raportid, R-xx, RR73), mis pole CQ ega 73;
  - **ebakindlad dekodeeringud** (a priori koos «?»), värviga «ebakindel».
- **Paks kiri**:
  - sõnumid **sulle** (sinu kutsung esimesena) värviga «minu kutsung» (tumedas teemas heleroheline, heledas tumepunane), nagu JTDX-is;
  - read, mis toovad **uudise** (uus DXCC, ruut, prefiks või kutsung): kogu rida saab uudise värvi tausta.

CQ ja 73 ridadel on teksti värv «CQ» (tumedas teemas peaaegu valge, heledas must) ja uudise taust, kui see on olemas.


## Töötatud sagedusalade rühma järgi

Kaardil Filtrid **«Töötatud = kogu sagedusalade rühm»**: rühma ühel sagedusalal töötatud kutsung (HF 1,8–28 MHz või alates 50 MHz) loetakse töötatuks kõigil. Alates 50 MHz jääb uus DXCC või ruut sagedusalal endiselt töötamiseks.

## Teavitused

**Seaded › Teavitused** sisaldab nelja JTDX-i kirjet: muud standardsõnumid, RR73/73, ümberpööratud tekst ja taust ning **märgid** (punane/sinine, peida AP-märk). **Helihoiatused** on meelega välja lülitatud.

## Filtrid

- **Tööriistad › Filtrid: DXCC, ruudud, kontinendid…**: kontinendid nuppudena, näidatavad või peidetavad DXCC-d ja ruudud, «ainult uued» ning nupp **peida minu kontinent** (võetud sinu kutsungist, nagu JTDX-is). Välja filtreeritud read jäävad faili ALL.TXT; **sulle mõeldud read pääsevad alati läbi**.
- **Sõnumifiltrid** (nagu JTDX-is): peidavad vaba teksti, võistlus- ja telemeetriasõnumid.
- **Ainult LoTW jaamad** ja **Peida jaamad, mis ei kasuta LoTW-d**.
- **UDP-filtrid** (vaikimisi väljas): JTAlertile, GridTrackerile ja sarnastele lähevad ainult CQ-d ja sõnumid sulle, mitte kunagi ebakindlad dekodeeringud. Alates versioonist 1.19.0 saadetakse ka teiste filtritega peidetud read.
- **Bypass** (Sagedusala tegevuse päises): näitab hetkeks kõike; pole kunagi sees koos Filtrite ja CQ/73-ga.
- **Highlight callsigns, grids and countries** (tõsta esile kutsungid, ruudud ja riigid) nagu JTDX-is: otsitavad read kaldkirjas suurtähtedega sinu värvis, midagi peitmata.
- Kes sind kutsub, on igas vaates alati **punane** (punane taust, must tekst).
- **☰ › Dekodeeri › Lines to show › Hide partially transmitted messages** (näidatavad read › peida osaliselt saadetud sõnumid; alates versioonist 1.11.0, nagu JTDX-is): kui vahetad sõnumit 2 sekundi jooksul saate algusest, asendatakse poolelt saadetud sõnumi rida uuega.

# QSO pidamine

## Topeltklõps ja esimene sõnum

**Topeltklõps** dekodeeringul valmistab QSO ette. Saad valida, kas alustada **Tx1**-ga (kutsungid ja lokaator) või kohe **raportiga** (Tx2). **Paremklõpsuga** real valid ainult selle QSO jaoks «Kutsu lokaatoriga (Tx1)» või «Kutsu raportiga (Tx2)».

Liit- või mittestandardsete kutsungitega on Tx1 kohustuslik. Fox/Houndis otsustab topeltklõps; kui Multi Answer on sees, lisab topeltklõps jaama järjekorda.

## Automaatjärjestus

- Töötab nagu WSJT-X-is, lisaks JTDX-i reegel: kui kutsutav jaam ei vasta ja vastab jaam, keda kutsusid viimase 2 minuti jooksul, **järgib automaatjärjestus teda** (logis read `W2`). Ei kehti piludega Multi Answeri puhul.
- TX ei alga, kui on liiga hilja: FT8-s 4,5 s jooksul perioodi algusest, FT4-s 1,8 s jooksul. Pärast seda ei saaks kärbitud sõnumit enam dekodeerida.
- QSO logitakse nagu WSJT-X-is. Multi Answeriga ei logita sama kutsungit 10 minuti jooksul kaks korda.
- **Tx CQ**: selle kõrval olevat CQ sagedust saab sisestada ainult siis, kui **Tx CQ** on sees. Lühikesse loendisse mittekuuluva liitkutsungiga on **Tx CQ** hall; alates versioonist 1.11.0 muutub see kohe halliks, ka seadete sulgemisel või alamprofiili vahetamisel.

## Otsitud ja DX-ekspeditsioonid

**Lisad › FT8/FT4 › Otsitud (W&P) ja DX-ekspeditsioonide loendid…**: kutsungid, prefiksid (`*`-ga), DXCC üksused ja lokaatorid. Sobivad read saavad oma värvi. Kui logid QSO otsitud jaamaga, eemaldatakse see loendist ise. Fox, Hound, SuperFox ja SuperHound valitakse menüüs **☰ › Automation › DXpedition (Fox/Hound)** (ka *Dekodeeri › Režiim*); punane nupp näitab olekut. FT8-st lahkudes lülituvad Fox ja Hound välja koos Luba Tx-iga.

# Multi Answer

**Multi Answer** (LZ2HV MSHV-st) vastab mitmele jaamale: üksteise järel või koos **samaaegsetes pesades**, nagu WSJT-X-i Fox. Lülita see sisse menüüga **Lisad › FT8/FT4 › Multi Answer** või **☰ › Automation › Multi Answer**; suvandid on menüüs **Multi Answer suvandid…**. Alates versioonist 1.19.0 on see NBMODES-i käivitumisel alati väljas.

## Järjekord

Sind kutsuvad jaamad lähevad järjekorda, mis on järjestatud nii:

1. jaamad valikuga **«Vasta kohe»** (paremklõps real);
2. jaamad **QSO keskel** (on sulle juba saatnud R+raporti või RRR);
3. siis sinu valiku järgi: uudsused (DXCC, ruut), kõige kaugemad, kõige tugevamad või saabumise järjekord.

Juba töötatud jaamad jäetakse vahele. Topeltklõps real = järjekorda; Ctrl+klõps = eemalda. Kui klõpsad jaamal, kes sind ei kutsunud, algab QSO Tx1-st.

## Samaaegsed pesad ja liitsõnumid

- Mitme pesaga liidetakse signaalid 60 Hz vahega, nagu Foxis. Kahele jaamale vastatakse koos liitsõnumiga **SMSG** («C1 RR73; C2 <MINU> raport»), ainult standardsete kutsungitega.
- Liit- või mittestandardsed kutsungid saadetakse **< >** vahel nagu WSJT-X-is.
- Kui QSO-sid on vähem kui pesi, **kutsub vaba pesa CQ-d** (nagu MSHV-s).
- Pesade ja järjekorra märgid on spektril näha.

## Piirangud ja lukust avamine

Ilma lukust avamiseta on mitu pesa lubatud ainult HF-il, standardsagedustest kaugemal kui 4 kHz. VHF-il (≥ 50 MHz), standardsageduste lähedal ja FT8 Activityga on **1 pesa**. Kast **Ava lukust** (nagu MSHV-IC8TEM-is) eemaldab need piirangud: kasuta seda kaalutletult.

## Hiline faas ja Multi Answer

- Hilise faasi poolt 3 s jooksul leitud kutsele vastatakse tühja järjekorra korral kohe samas perioodis.
- Möödunud perioodide aeglased dekodeeringud **lähevad alati järjekorda** järgmise perioodi jaoks.
- Multi Answer peatub ainult nupuga Peata Tx, valvekoera või vea korral. Iga valik on logis (read `MULTI ANSWER`).

# Jaht W&P+

**Jaht W&P+** (WSJT-Z harudest) otsib huvitavaid jaamu ja kutsub neid ise. Lülita see sisse QSO kaardi nupuga **Jaht W&P+** (ka menüüs **☰ › Automation**); nupp ⚙ avab suvandid.

- **Prioriteetne järjekord**: Ctrl+topeltklõps real (rea lõpus ▶ n).
- **Järgmise valik**: uus DXCC, ruut või sagedusala, koos SNR-i, LoTW, kontinendi («väljaspool minu kontinenti») või «kõige kaugemaga»; esmalt need, kes kuulevad sind PSK Reporteris (📶).
- **Pounce**: kuni 8 kutset jaamale, siis liigub edasi; kunagi mitte kaks korda sama jaama sagedusalal.
- **Auto CQ**, **Auto Answer** (kes vastab sinu CQ-le, tuleb kohe pärast järjekorda), vaheldumine, QSO-de piirang, kuulamine ilma TX-ita, kiire RR73, peatus tegevusetuse korral.

Jaht ja Multi Answer **ei tööta koos**: ühe sisselülitamine lülitab teise välja. Ka FT8 Activity lülitab Jahi välja. Iga valik on logis (read `CACCIA`).

# Kolmapäevane FT8 Activity

Õhtu **ft8activity.it** jaoks: **Lisad › FT8/FT4 › Wednesday FT8 Activity**.

- Sisselülitamisel vali **õhtu algusaeg**: varasemaid QSO-sid ei loeta varem töötatuks. Logi ei muudeta.
- Ainult üks pesa, ilma SMSG-ta. Tulemustabel loeb QSO-sid, kordajaid (4-märgilised ruudud) ja punkte.
- Sisselülitamisel kontrollib NBMODES faili **CALL3.TXT** ja käivitab kõik uuendused (LoTW, CALL3, puuduvad lokaatorid G7VRD-st) koos kokkuvõttega.
- **Päev ja kellaaeg** (*FT8 Activity suvandid…*): alati soovitatav on **kolmapäev 17:00–21:00 UTC**, mis on ka vaikeväärtus; valida saab ka teisi päevi ja kellaaegu, alati UTC-s. Kui see on käivitamisel sees, aga täna pole valitud päev, jääb see sel päeval välja ja tuleb järgmisel korral ise tagasi.
- **Saatmiseks mõeldud ADIF-väljavõte**: lõpuajal ilmub õhtu kokkuvõte küsimusega «Kas soovid saatmiseks logi ADIF-väljavõtet?»; sama küsimus on märkeruut programmi sulgemise hüpikaknas. Jaatavalt vastates valid, kuhu see salvestada (`FT8Activity_<date>_<call>.adi`), ja fail avaneb. Valikuga «Peata FT8 Activity lõpuajal ise» peatub ka tulemustabel.
- **QSO lokaator**: kui tegevus on sees, tuleb logitav lokaator allikate võrdlusest, selles järjekorras: dekodeeringud, ON4KST vestlus (kui oled ühendatud), PSK Reporter, DM4X klaster. Madalam allikas saab ainult täpsustada 6-märgilist lokaatorit sama ruudu piires. Võrdlus on üksikasjalikus logis (read «FT8 Activity, locatore»).

# Meteoorhajumine

## MSK144

- **T/R periood sagedusala järgi**: 2 m-l 30 s, 6 ja 4 m-l 15 s (reguleeritav). Lühisõnumid **Sh** on vaikimisi väljas. **F Tol** on vaikimisi maksimumil (500 Hz).
- **Kõik pingid**: iga ping oma SNR-iga, nagu MSHV-s.
- **MSK144 dekooderid** (*Dekodeeri › MSK144 dekooderid*): **Automaatne** (vaikimisi) kasutab alati nii WSJT-X-i kui ka MSHV-d, ka aeglastel arvutitel; valida saab ka WSJT-X + MSHV, ainult WSJT-X või ainult MSHV. Mõlemaga on read märgitud **(W)**, **(M)** või **(WM)**, kui mõlemad need leiavad. MSHV dB-väärtused teisendatakse WSJT-X skaalale.
- **WAV-failid**: valikuga «Salvesta dekodeeritud» üks lühike WAV iga dekodeeritud pingi kohta (0,5 s enne ja 1,5 s pärast), mitte kogu periood.
- **ZAP ja NB2**: eemaldavad püsivad kandjad ja lühikesed impulsid pinge puutumata.
- MS-režiimides **peab AGC olema väljas**: NBMODES küsib hüpikaknaga ja lülitab selle võimaluse korral CAT-i kaudu välja.

## MS-ekraan

Meteoorhajumise režiimides avaneb **MS-ekraan** (WSJT-X Fast Graphi asemel):

- pingi suurendus ja kogu periood koos kosegraafiku ja võimsuskõveraga;
- punased jooned dekodeeringutel ja **perioodi kõigi pingide loend**, ka dekodeerimata (hall rida «—»-ga): **topeltklõps** dekodeerimata pingil = dekodeeri see, paremklõps = kitsas või topeltaken;
- loendi all **seansi statistika**: pingidega perioodid, leitud ja dekodeeritud pingid (%), read, keskmine ja pikim kestus, parim signaal;
- **vasakklõps** pingil = kitsas dekodeerimine, **paremklõps** = laiem dekodeerimine, alati maksimaalse sügavusega;
- kast **Auto (närvivõrk)**: väike võrk tunneb ära meteoorid, lennukid, sädemed ja kandjad ning valib ise uuesti dekodeeritavad alad, kasutades murdosa CPU-st.

Alates versioonist 1.11.0 on MS-ekraani aken kolmandiku võrra väiksem, sama tekstisuurusega.

## FSK441, JTMS, ISCAT, JT6M, FSK315 ja MSKMS

Need režiimid kasutavad NBMODES-i sees **MSHV dekoodreid ja generaatoreid**, nii vastuvõtul kui saatmisel. Režiim valitakse MS-ekraanil. Read lähevad Sagedusala tegevusse ja faili ALL.TXT režiimi nimega. MSHV dekooder näitab juba kõiki pinge.

## Kuumad punktid

MS-režiimi ridadel ilmuvad **kuumade punktide nurgad** A ja B (otsene asimuut ± δ, AMS tabel), nagu MSHV-s.

## Makrod nagu MSHV-s

Tx1–Tx7 makrod nagu MSHV-s (ka MSK144, FT8, FT4, Q65 ja JT65 jaoks) on seadete vahekaardil **Tx Makrod**; **☰ › Tööriistad › MS macros (as MSHV)…** (MS-makrod nagu MSHV-s) avab selle. Vaikemakrod annavad samad sõnumid nagu varem.

# EME

- **Q65 Pile-up** (*Dekodeeri › Q65 Pile-up (EME DX-ekspeditsioon)*): kutsujate loend Q65 kaardil, klõps = kutsu, # = sai sind kätte, mitmekordne FTOL.
- **EME aken…** (*Lisad › EME*): VHF+ spottide tabel Kuu asimuudi ja kõrgusega sinu ja DX-i jaoks, Dgrd ja märk ✓, kui Kuu on mõlemale nähtav. Topeltklõps = DX kutsung.
- **Ava EME vestlus (emechat.com)**: avaneb välises brauseris (Edge). Kui Edge'i või WebView2-ga on probleeme, kasuta **Paranda Edge / WebView2…**.
- **EME müratemperatuurid…**: vastuvõtja müratemperatuur sagedusalade kaupa, mida kasutatakse Dgrd arvutamisel.

# VHF: tropo, lennukid, vestlus ja pöördseade

## Aircraft scatter

**Lisad › Aircraft scatter**: alates 144 MHz, DX-i lokaatoriga, loeb NBMODES lennukite asukohti (adsb.fi, varuna OpenSky) ja hoiatab, kui lennuk ületab ühist ruumala. Hüpikaken näitab lennukit, kõrgust (FL ja meetrid), akna algust ja kestust ning Dopplerit. Suvandid jätavad välja lennukid sinu horisondi all ja liiga suure saabumisnurgaga; aknad saab KST kaudu DX-ile saata. Aken **☰ › Tööriistad › Aircraft data (exchange with the services)…** (lennukiandmed: andmevahetus teenustega) näitab kõiki andmevahetusi adsb.fi'i, VHF e Superiori ja OpenSkyga.

## KST vestlus

**Lisad › Chat & Cluster › KST vestlus…**: ON4KST klient kolmes paanis (sõnumid, jaamad, kirjutamine), iga jaama kauguse ja asimuudiga, lennukipunktiga (lilla = praegu, punane = 3 minuti jooksul) ja rohelise ruuduga, kui jaam on PSK Reporteris kinnitatud. Parool jääb ainult Windowsi võtmehoidjasse. 160/80 m-l kasutab Low Band tuba.

## DX-klaster

**Lisad › Chat & Cluster › DX-klaster…**: aken sagedusala- ja režiimifiltritega; klõps = QSY ja DX kutsung, topeltklõps = kutsu. Paremklõpsuga dekodeeringul saad saata spoti klastrisse või DXSummitisse (alati kinnitusega). Aken **Telnet cluster** näitab serveri teksti.

**DM4X klaster** (dm4x.ddns.net:8500, PSK Reporteri spotid): see ühendub ise, kui PSK Reporteri allajoonimine on sees, sinu kutsungi ja «-7»-ga. Kes sind spotib, joonitakse kohe kollasega alla, 30 minutiks; spottija deklareeritud 6-märgiline lokaator parandab CALL3.TXT-d. Ühendust oodatakse kuni 60 s, uued katsed alates 60 s-st.

## Kes mind kuuleb ja tropo/Es hoiatus

- **Lisad › Aknad › Kes mind kuuleb (PSK Reporter)…**: viimase poole tunni riik, jaamad, kaugus, SNR ja asimuut.
- **Tropo/Es hoiatus**: kui sinu dekodeeringud näitavad 2 m-l kaugusi üle 800 km või 6 m-l üle 1500 km, hoiatab NBMODES suuna ja jaamadega. Kasutab ainult sinu dekodeeringuid, võrku mitte.

## Pöördseade

**Tööriistad › Pöördseade (rotctld)…**: Hamlibi rotctld-serveriga pöörab topeltklõps dekodeeringul antenni DX-i suunas; hoiatus ütleb, kui DX on kiirest väljas. Aircraft scatteri jaoks on ka PstRotator üle UDP (port 12040). **☰ › Tööriistad › Station (rotator, power, SWR)…** (jaam: pöördseade, võimsus, SWR) koondab pöördseadme (Turn, Stop, To DX, Long path) ja raadio võimsusmõõtja ühte aknasse. Meteoorhajumise režiimides saab pöördseadme suunata kuumadele punktidele A/B.

# Satelliidid ja crossband

**Tööriistad › Crossband RX/TX (satelliidid, split)...** on vastuvõtuks ja saatmiseks erinevatel sagedusaladel:

- **QO-100** (FT8/FT4, mitteinverteeriv);
- **RS-44** (inverteeriv: üleslüli läheb LSB-s);
- **160 m Aasia** (split 1840/1908 kHz);
- **kohandatud paar**.

Kuidas see töötab:

1. Vaja on **Splitis töötamine «Rig» või «Fake It»**: RX ja TX lähevad raadiole eraldi.
2. Transverterite, üleskonverterite või LNB-de ostsillaatorid lähevad menüüsse **Seaded › Sagedused**: RX nihe alla-lüli sagedusalal, TX nihe üles-lüli sagedusalal.
3. Paar on aktiivne ainult siis, kui RX-sagedus on selle sageduse lähedal. Sageduse all ilmub «⇄ TX … MHz» (oranž, kui TX lükataks tagasi).
4. **Saatmine pole kunagi automaatne** ja lükatakse tagasi, kui raadio pole arvutatud TX-sagedusel või üleslüli on transponderist väljas.
5. QSO logitakse nii, nagu LoTW soovib: üleslüli FREQ/BAND-is, alla-lüli FREQ_RX/BAND_RX-is, PROP_MODE SAT ja SAT_NAME.

**RX parandus** kompenseerib QO-100 LNB triivi: reguleeri seda, kuni majakas langeb sinna, kuhu peab.

# SDR ja lairiba kuulamine

## SDR-allikad

**Fail › SDR vastuvõtuallikas…** ühendab SDR-i raadio heli asemel (või kõrval):

- **SDRplay** (RSP1 ja perekond) eraldi paigaldatud SDRplay API-ga;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** HDSDR-i jaoks, sh IC-7610 I/Q väljund Icomi DLL-iga; DLL-il peab olema sama arhitektuur kui NBMODES-il (64-bitine DLL x64 versiooniga, 32-bitine x86 versiooniga);
- **KiwiSDR** (I/Q või heli) üle võrgu, ainult vastuvõtt;
- **SpyServer** (Airspy, HF+, RTL-SDR) üle võrgu, ainult vastuvõtt;
- **RTL-SDR üle võrgu (rtl_tcp)**: aadress ja suvandid väljal «Fail või DLL», näiteks `192.168.1.20:1234 gain=30 ppm=-2`; tühi = 127.0.0.1:1234;
- **SDRangel** REST API kaudu.

SDR-e, mida NBMODES otse ei juhi, juhitakse SDRangeli kaudu.

### Topeltkuulamine

Samast I/Q voost saab NBMODES kuulata **kahte sagedust korraga** (näiteks MSK144 sagedusel 144,360 ja FSK441 sagedusel 144,370), kahe dekoodri ja kahe MS-ekraaniga. Saade on endiselt üks, raadiost.

## HF lairiba kuulamine

**Tööriistad › HF lairiba kuulamine (SDR)…** dekodeerib korraga palju kanaleid, et leida, kus DX-ekspeditsioonid töötavad:

- kirjuta sagedused komadega eraldatult, ka režiimiga (`14.074, 14.080 FT4, 14.090 FT8+FT4`), või kasuta nuppu **Täida**, et saada kanal iga 2,8 kHz järel kogu digitaalses lõigus;
- režiimid võivad olla FT8, FT4, FT2 või segatud (FT8+FT4, FT8+FT4+FT2);
- vahekaart **Kuuldud DX** tõstab esile uued DXCC-d; spotid klastrisse või DXSummitisse küsivad alati kinnitust; PSK Reporter on valikuline ja väljas;
- vahekaardil **DX alerts** (DX-hoiatused) on iga kutsutava DX-i kohta üks rida, sagedusalade ja režiimidega, kus teda kuuldakse;
- väike närvivõrk vaatab iga kanali spektrit ja annab eelise signaaliga kanalitele.

**Mitu kanalit?** Vanal arvutil (2 tuuma, 4 GB): kõige rohkem umbes **8 FT8 või FT4 kanalit või 4 FT2 või 4 FT8+FT4**. Uuel arvutil: kuni 20 FT8 või FT4 kanalit. Kui arvuti ei jõua järele, ütleb olekurida «N perioodi vahele jäetud».

# Logi ja võrguteenused

- **ADIF logi**: nagu WSJT-X-is. «Varem töötatud» loetakse otse ADIF logist.
- **QRZ Logbook ja Club Log**: *Fail › Logi › Logi üleslaadimine (QRZ, Club Log)*. QSO lõpus laaditakse see üles; mandaadid jäävad võtmehoidjasse; kui üleslaadimine ebaõnnestub, jääb see järjekorda.
- **Suvandid JTDX-ist** (vaikimisi väljas): kaugus QSO kommentaaris, kutsungit kopeeriv topeltklõps, tühjad DX Call ja Grid väljumisel.
- **FT8 sagedusalade ajakava**: 24-tunnine UTC tabel iga tunni sagedusalaga; vahetus ei toimu kunagi TX-i ega QSO ajal.
- **CALL3.TXT ja LoTW**: *Fail › Loendid ja andmebaasid* uuendab CALL3.TXT-d ja LoTW loendit, ka iga päev, ning täidab puuduvad lokaatorid G7VRD-st. Programmiga paigaldatud CALL3.TXT sisaldab juba IC8TEM-i logidest pärit püsivaid lokaatoreid (plokk `// [NBMODES-FISSI]`), vhf.csv-d ja JTDX-i call3-e; uue versiooni esimesel käivitamisel kirjutatakse sinu CALL3.TXT üks kord üle (eelmine jääb faili CALL3.bak). Sinu käsitsi tehtud kirjetel on endiselt eelis kõige muu ees. Alates versioonist 1.11.0 loetakse CALL3.TXT sisse sekundi murdosaga; õpitud lokaatorid kirjutatakse kõige rohkem kord tunnis ja sulgemisel ning loendi uuesti lugemise ajal näitab olekuriba «Preparing the callsign list…» (kutsungite loendi ettevalmistamine…).
- **Muutunud lokaatorid**: kui jaam saadab vähemalt 3 perioodi jooksul 2 erineval minutil CALL3-st erinevat lokaatorit, uuendab NBMODES selle. Väike võrk õpib tegelikest tulemustest ja saab muutuda ainult rangemaks.

# Kontrollitööriistad

## Üksikasjalik logi

Iga testversioon kirjutab üksikasjaliku logi `NBMODES-verbose.log` andmekausta (`%LOCALAPPDATA%\NBMODES-IC8TEM`), aegadega **UTC**-s. See sisaldab arvuti omadusi, iga dekodeeringut, iga automaatjärjestuse, Multi Answeri, Jahi ja hilise faasi valikut, iga muudetud suvandit (enne → pärast) ja ressursimõõtmisi. See on esimene asi, mida saata, kui midagi läheb valesti.

Vanad read lähevad kausta `verbose-archive`, üks fail päevas; alates versioonist 1.11.0 kustutatakse ise failid, mis on vanemad kui **Hoia arhiivis** (vaikimisi 30 päeva). Praegust faili ei kustutata kunagi.

## Teata probleemist

**Abi › Teata probleemist…** valmistab ette zip-faili üksikasjaliku logi, ALL.TXT-i ja ekraanipiltidega, et saata see IC8TEM-ile.

## Kui NBMODES ei vasta

Alates versioonist 1.11.0 jälgib NBMODES oma akent. Kui see on **60 sekundit** külmunud (kauem kohe pärast käivitamist, avatud dialoogiga või pikkade toimingute ajal), valmistab see ise tugipaketi ja salvestab selle **töölauale** (või kausta Dokumendid), seejärel avab akna **«NBMODES is not responding»** (NBMODES ei vasta), mis näitab, kuhu pakett pandi; saada see IC8TEM-ile koos mõne sõnaga sellest, mida sa tegid. Vali **Wait** (oota; kui NBMODES taastub, kaob aken ise) või **Sulge** (NBMODES sulgub kohe). NBMODES ei sulgu kunagi ise.

## Ressursid

**Abi › Ressursid (RAM ja CPU)…** näitab iga protsessi RAM-i ja CPU-d protsendina arvutist. Üle 30% (60 s keskmine) algab hoiatus. Samad mõõtmised on logis (read `RISORSE`) iga 5 minuti järel.

## Automaatsed uuendused

**Abi › Automaatsed uuendused…** (ainult Windows): NBMODES kontrollib GitHubi umbes 90 sekundit pärast **iga käivitamist** ja seejärel, kuni see on avatud, **iga 24 tunni järel**; kui GitHub ei vasta, proovib see tunni aja pärast uuesti. **Kontrolli kohe** töötab alati. Vaadatakse ainult ametlikke versioone. See laadib uue versiooni ise alla, kontrollib seda (SHA-256) ja küsib «**Install now?**» (kas paigaldada kohe?). Valikuga **Install now** (paigalda kohe) NBMODES sulgub ja käivitub **kohe** sama raadioga uuesti, kui jaam on jõude. Kui sa parajasti saadad, Luba Tx on sees või mõni muu aken on avatud, ütleb teade, mida teha; kui sa midagi ei tee, algab uuendus ise, kui jaam, hiir ja klaviatuur on olnud 2 minutit jõude. Valikuga **Hiljem** küsib see uuesti järgmisel käivitamisel. Enne paigaldamist teeb see varukoopia ja naaseb eelmisele versioonile, kui midagi läheb valesti. Varukoopia (kaust `.nbm-old`) kustutatakse uue versiooni esimesel õnnestunud käivitamisel; kui uus versioon ei käivitu, paigalda eelmine uuesti väljalasete lehelt. Saatmist ei katkestata kunagi. GitHubi tokenit pole vaja. Versioonilt 1.9.0 või 1.10.0 paigalda 1.19.0 üks kord käsitsi (vt «Kuidas minna üle versioonile 1.11.0»). Suvandi nimi on **Check, download and verify by itself, then ask before installing** (kontrolli, laadi alla ja kinnita ise, siis küsi enne paigaldamist; vaikimisi sees).

## Salvestatud failid

«Eemalda salvestatud failid 30 päeva järel» ja «Säilita salvestatud WAV-failid» kustutavad ainult faile, millele programm on ise nime andnud, mitte kunagi teisi kaustas olevaid faile. Alates versioonist 1.19.0 võtavad salvestatud WAV-failid kõige rohkem 5 GB või sinu valitud mahu (**Fail › Salvesta › Salvestatud WAV-failide suurim maht**).

## FT8 dekooderite võrdlustest

**Vaade › FT8 dekooderite võrdlustest…** näitab iga FT8 perioodi kohta, kust iga dekodeering pärineb:

| Veerg | Tähendus |
|---|---|
| UTC kuupäev ja kellaaeg, sagedusala, MHz, režiim | periood |
| Dekooder | *beta8* (ühelõimeline dekooder) või *mitmelõimeline* |
| Kokku | kõik perioodi read |
| b8 läbimine 1, 2, 3 ja b8 kokku | WSJT-X 3.3.0-beta8 FT8 dekoodri kolm läbimist |
| SD | mitmelõimelise dekoodri SD dekooder |
| BP+OSD | mitmelõimelise dekoodri tavaline LDPC |
| FT8S | mitmelõimelise dekoodri FT8S dekooder |
| Muud | triivi taastamine, NB2, a7, a8 |

beta8 läbimised on olemas ainult ühelõimelise dekoodriga; SD, BP+OSD ja FT8S ainult mitmelõimelisega. Kokkuvõtted on akna allosas. Samad andmed lähevad faili **NBMODES-decoder-benchmark.csv** (ALL.TXT kõrval, avaneb Exceli või LibreOffice'iga) ja üksikasjalikku logisse (read `BENCHMARK DECODER`). Hilise faasi dekodeeringuid siin ei loeta: neil on oma read `FASE TARDIVA`.

## JTDX paralleelselt

**Tööriistad › Testid ja võrdlused › JTDX paralleelselt (võrdlus)**: avab JTDX-i ilma CAT-i ja PTT-ta samal helil ja võrdleb dekodeeringuid perioodi kaupa. Sulgemisel läheb kõik tagasi nagu enne.

# Levinud probleemid

| Sümptom | Mida kontrollida |
|---|---|
| Dekodeeringuid pole | Kaart Olek: kas heli on? Punane kell? (NTP erinevus üle 0,5 s) |
| Hilised dekodeeringud, kaotatud perioodid | *Dekodeeri › Arvuti jõudlus*: jäta kandidaatide hõrendamine automaatseks; sulge teised programmid; vaata ridu `NBM decode load level` |
| «CAT: missing replies» | Teine programm kasutab sama CAT-porti: ühenda see NBMODES-i rigctld-serveriga |
| TX ei alga | Valvekoer aegus? Perioodis liiga hilja (FT8-s üle 4,5 s)? Crossband aktiivne ilma splitita? |
| Raadio lükkas sagedusala tagasi | Raadiol pole seda sagedusala: vali teine sagedus või transverter |
| AP read ilmuvad hilja | See on a priori filter: oota kinnitust või alanda võrdlustestis läve |
| Aken ei mahu ekraanile | *Vaade › Põhiakna paigutus › Automaatne* ja alla 1600×900 *Väike ekraan*; või kompaktne või JTDX-vaade |
| Teine NBMODES ei saa saata («ainult kuulamine») | Teine NBMODES juhib sama raadiot: sulge see ja käivita see NBMODES uuesti |
| Raadio ei vasta, punane kast 45 s järel | Ühenda raadio USB-kaabel mõneks sekundiks lahti (või lülita raadio välja ja sisse): NBMODES ühendub ise uuesti |
| Programm sulgub või hangub | Kui see on 60 s külmunud, valmistab aken «NBMODES is not responding» (NBMODES ei vasta) töölauale zip-faili: saada see IC8TEM-ile. Muidu *Abi › Teata probleemist…* ja saada zip |
| Uuendusi ei tule (1.9.0 või 1.10.0) | Paigalda 1.19.0 üks kord käsitsi GitHubist saadud x64 või x86 paigaldusprogrammiga |

# Kasulikud kiirklahvid

| Klahv | Toiming |
|---|---|
| F1 | WSJT-X veebijuhend |
| F2 | Seaded |
| F3 | Klaviatuuri kiirklahvid |
| Ctrl+Shift+M | ☰ menüü (igas vaates) |
| Esc | Peata TX |
| Alt+F1…F6 | Luba TX ja saada Tx1…Tx6 |
| Ctrl+Shift+P | Kompaktne vaade |

Täielik loend on menüüdes **Abi › Klaviatuuri kiirklahvid** ja **Abi › Hiire erikäsud**.

# Tänusõnad

NBMODES-IC8TEM on **IC8TEM**-i vaba tarkvara (GPL-3.0), mis põhineb järgmistel:

- **WSJT-X** autoritelt K1JT, K9AN, G4WJS ja WSJT meeskond;
- **JTDX** (värvid, filtrid, automaatjärjestus, tõlked);
- **MSHV** autorilt LZ2HV (Multi Answer, meteoorhajumise režiimid, FT8/FT4 dekooderid);
- **WSJT-Z** ja selle harud (Jaht WP+);
- **VU2CPL** (ideed ühise aluse jaoks);
- **MadModem** autorilt IZ6NNH (triivi taastamine).

Eriline tänu **beetatestijatele**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

ja kõigile raadioamatööridele, kes proovivad testversioone ja saadavad oma logisid.
