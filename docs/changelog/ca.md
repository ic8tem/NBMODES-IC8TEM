# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · **Català** · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Novetats de la 1.19.0

### Descodificació

- **MSK144:** el descodificador de MSHV treballa ara també en MSK144, al costat del de WSJT-X. A més: ajuda amb els dos indicatius coneguts (marca «a2»), cerca del senyal feble que hi ha sota del fort i correcció d'errors més profunda. Tot s'afegeix al que ja es descodificava.
- **FSK441:** una línia «(N)» sencera amb els dos indicatius correctes fa avançar el QSO. Les línies sense res de recognoscible surten en gris. **No llegits: N** desa els últims 20 pings que no s'han llegit: amb un clic es torna a provar.
- **FT8, més senyals febles:** més passades a la fase tardana, les més pesades només als PC ràpids. Els senyals al límit surten en gris amb «?»: no inicien cap resposta automàtica i no van a PSK Reporter.
- **FT8, dB com a WSJT-X:** els reports enviats a les estacions fortes són més alts que abans.
- **FT4:** una passada més per als senyals febles i menys feina per al PC. El motor sensible està sempre activat i no hi ha res a triar.
- **QO-100 i satèl·lits:** amb **Recuperació de la deriva** activada es recuperen els senyals FT8 que es desplacen en freqüència, des de 144 MHz. Desactivada per defecte, només per a PC ràpids.
- **Q65:** es veu quants períodes s'han sumat a la mitjana. En EME un avís arriba 10, 3 i 1 minut abans del final de la finestra lunar comuna.
- **Com de segura és una línia:** deixa el ratolí quiet sobre una línia FT8 o FT4 i el text emergent diu «segura», «bona» o «al límit».

### Seguretat en transmissió

- **Guardià del PTT** (Windows): un petit programa a part deixa anar el PTT si NBMODES falla o es tanca a la força.
- **TX sense l'operador:** s'atura després dels minuts que triïs. Desactivat per defecte, a Configuració › General.
- **Descodificador que no torna a arrencar:** NBMODES es queda obert, atura la TX i ho torna a provar al cap de 5, 15 i 60 segons. En MSK144 pots continuar transmetent.
- **Multi Answer** sempre està apagat quan arrenca NBMODES.
- **Tancament durant un QSO:** pots triar **Tanca en acabar el QSO**.
- **Hound:** els minuts de crida es fixen a la Configuració.

### Finestres

- **Menú sempre a la vista** (IK0NHT, Pierluigi): la casella que l'amagava ja no existeix.
- **Estacions ja treballades ratllades en tots els missatges** (IZ8EDJ, Oreste), no només en CQ i 73.
- **Avís «et crida»** (IZ0BTV, Simone): amb «CQ: cap» es queda a la pantalla mentre algú et crida. Si hi ha diversos avisos, es mostren per torns.
- **Dos temes d'alt contrast**, negre i blanc, i temes foscos més llegibles.
- **Ctrl i la roda del ratolí** canvien la mida de les descodificacions. Les línies alternes són al menú Visualitza.
- **Escolta doble** (IK0NHT): «[S]» marca les línies que només ha sentit l'SDR. L'escolta de banda ampla arriba també a 160 i 80 metres.

### Log, xarxa i fitxers

- **eQSL, QRZ i Club Log:** sense xarxa els QSO esperen i surten sols. **No enviats**, a la finestra Log, diu quins falten i per què. Després d'una correcció NBMODES pregunta si vols tornar a enviar el QSO.
- **Contrasenya d'eQSL** al clauer del sistema, ja no en text clar. Si tornes a una versió anterior, l'hauràs de tornar a escriure.
- **Estats dels EUA per banda:** una taula dels estats treballats i confirmats, al menú de la finestra Log.
- **JTAlert i GridTracker** reben també les línies amagades pels filtres. Un altre programa ja no pot tancar NBMODES.
- **KiwiSDR:** el que sent ja no va a PSK Reporter ni a LiveCQ.
- **Fitxers WAV desats:** com a màxim 5 GB, o la mida que triïs. La primera vegada arriba un avís tres dies abans d'esborrar res.
- **Últims 10 minuts d'àudio** per tornar a descodificar. Desactivat per defecte.
- **Configuració malmesa:** NBMODES recupera tot sol la còpia d'un dia anterior i t'ho diu.
- **Configuracions de WSJT-X** que es poden importar com a perfils complets.

### Més lleuger

- Els motors de MSHV ocupen 71-78 MB menys de memòria, i el registre s'escriu al disc molt menys sovint.

Aquestes funcions s'han provat en un PC, encara no en l'aire. Si les fas servir, explica'ns com ha anat.

---

## Novetats de la 1.18.0

### QSO i descodificació

- **Multi Answer, TX que es quedava apagada** (IZ0BTV, Simone): ara NBMODES torna tot sol al CQ, també quan l'altra estació no rep el teu RR73 i repeteix el report. El registre diu per què s'ha apagat la TX. L'RR73 es torna a enviar de seguida, també amb «CQ:» desactivat.
- **Multi Answer amb diversos slots** (IW0QOX, Andrea): les estacions que ja han tancat el QSO reben 73, no un altre RR73.
- **Locator dubtós:** en FT8 i FT4 una marca «⚠» assenyala un locator lluny del país de l'indicatiu. La línia es manté, però no compta com a quadrícula nova.
- **Indicatiu i locator sense CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» ja no surt com a Japó; el país és el de l'indicatiu.
- **Doble clic al 73 d'un indicatiu compost** (IZ7NLJ): en una línia com «IU5SEY/7 \<E21EIC\> 73» ara es crida E21EIC. Abans es mantenia el DX anterior, que rebia el 73.
- **MSK144:** un intent més en els pings en què la fase del senyal es desplaça. S'afegeix al descodificador anterior sense canviar-lo.
- **FSK441, segon descodificador (N):** ara està activat per defecte, i s'activa una vegada també per a qui actualitza. Si el desactives, queda desactivat.
- **FT8, menys reportaments erronis:** han desaparegut els que el descodificador arrossegava del període anterior.
- **Avís Hound:** un missatge t'avisa si Hound o SuperHound està activat a la freqüència de crida normal de FT8.

### Finestres

- **Finestres que s'adapten millor:** amb la mateixa mida l'aspecte és sempre el mateix, i els botons s'estrenyen en lloc de sortir de la vora.
- **Les mateixes ordres a totes les vistes.** Les d'un sol mode només es veuen en aquell mode.
- **Comptador de QSO i quadrícules** per al mode en ús.
- **Finestra Log ordenada per data i hora** (IC8FAX).
- **Color a totes les línies** (IK3BNO, Emiliano): activat per defecte, i una vegada també per a qui actualitza.
- **Cascada amb l'escala a dalt** (IC8AIK, Mario): opcional, al botó de línies i hora de l'espectre.
- **Temes foscos:** el verd de «ja treballat» és més fosc i el text es llegeix.
- **Indicatius entre \< \> més petits** (IZ7NLJ): una opció del menú Visualitza, desactivada per defecte. Les línies llargues ocupen menys lloc i el país es llegeix millor.
- **Llista de freqüències** (IZ7NLJ): a Configuració › General es trien la lletra i l'alineació. La pàgina Freqüències té tres pestanyes internes i els filtres Banda i Mode, i es llegeix fins i tot a 1024x768.
- **Vista JTDX** (IZ7NLJ): la barra entre les dues finestres de descodificacions es pot arrossegar més a la dreta.

### Ràdio i SDR

- **Clic al mode** (IK0NHT, Pierluigi): torna la ràdio al mode de dades si un altre programa l'ha deixada en LSB o CW.
- **IC-7610 com a SDR** (IK0XBX): una sola entrada, «IC-7610 (automàtic)», troba sola el camí correcte.
- **KiwiSDR i SDR en xarxa:** enganxa l'adreça de la pàgina web; es conserven els últims receptors usats i els preferits.
- **MAP65 i QMAP amb més receptors:** RTL-SDR, Airspy, HackRF, SoapySDR i HPSDR, també amb dues antenes. Linrad funciona com abans. Segueixen la ràdio fins i tot amb l'SDR a la seva sortida de FI.
- **Banda ampla en pestanyes** (IK0NHT): HF i 50 MHz, VHF amb transverter, MAP65 i QMAP, cadascun amb els seus canals.
- **MSKMAP, experimental:** un programa a part que descodifica MSK144 en tota l'amplada de l'SDR. Amb un doble clic en una estació NBMODES hi va amb l'indicatiu ja posat; la TX l'actives tu.
- **Perfils** (DK5EW): l'indicatiu i el locator ja vénen omplerts, i un botó crea el perfil per a una altra ràdio. **Converteix en perfil per a una ràdio…** dona ràdio i àudio propis a un perfil que només canviava l'indicatiu.

### Xarxa i log

- **LiveCQ de N6NU:** pots enviar les teves descodificacions i llegir les dels altres. Desactivat per defecte.
- **DX cluster** (IC8FAX): tipus de lletra a triar, configuració a la mateixa finestra, spot automàtic de cada QSO (desactivat per defecte).
- **LoTW** (DD0VF, Steffen): una data final a triar, i les opcions també s'obren des dels Filtres.
- **QRZ i Club Log** (IU8MHG, Gianni): s'eliminen els espais copiats amb la clau, i la clau es pot tornar a escriure des del menú.
- **Importar QSO de Log4OM i CQRLOG:** freqüència, dia i hora correctes. Si ja havies importat de CQRLOG o d'un altre registre SQLite, esborra aquells QSO abans de tornar a importar; si no, sortiran duplicats.
- **Estat dels EUA més exacte:** quan una quadrícula abasta diversos estats es fa servir el locator de CALL3, i l'estat també va al log. **Completa els estats dels EUA que falten…**, al menú de la finestra Log, completa els QSO antics: abans mostra les xifres i pregunta.
- **Fitxers WAV desats** també durant només **1 dia**: Fitxer › Guardar › Conserva els fitxers WAV desats.

### Més lleuger

- El desament de CALL3.TXT cada hora passa d'uns 3,5 a 0,3 segons. El tauler d'ordres ja no es torna a mesurar a cada inici i final de TX. Fora de FT8 i FT4 s'alliberen uns 50 MB.

Aquestes funcions s'han provat en un PC, encara no en l'aire. Si les fas servir, explica'ns com ha anat.
