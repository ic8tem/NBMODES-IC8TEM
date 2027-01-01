---
title: "NBMODES-IC8TEM — Manual d'usuari"
subtitle: "Versió 1.19.0 · gener de 2027"
lang: ca
toc-title: "Índex"
---

# Què és NBMODES

NBMODES-IC8TEM és un programa per als modes digitals de radioaficionat. Està basat en **WSJT-X 3.3.0-beta8** (K1JT i l'equip WSJT) i en conserva tots els modes i descodificadors. Hi afegeix funcions preses de **JTDX** i **MSHV** (LZ2HV) i d'altres escrites especialment per a VHF, meteor scatter, EME i DX en HF.

El programa està pensat **també per a PC antics**: n'hi ha prou amb Windows 7, 4 GB de RAM i 2 nuclis. Cada funció pesada s'adapta a la potència del PC, i l'ús de RAM i CPU es veu a **Ajuda › Recursos (RAM i CPU)…**.

En resum, respecte de WSJT-X tens:

- una finestra principal redissenyada, amb una columna d'ordres a la dreta i disposicions automàtiques per a pantalles petites;
- la **fase tardana** FT8/FT4, que rellegeix cada període amb altres descodificadors i recupera els senyals més febles;
- el **Multi Answer** de MSHV (diversos QSO alhora, missatges compostos) i la **Caça W&P+**;
- els modes meteor scatter de MSHV (FSK441, JTMS, ISCAT, JT6M) i una **pantalla MS** per als pings;
- xat KST, DX cluster, aircraft scatter, finestra EME, rotor, avisos d'obertura tropo/Es;
- fonts SDR (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) i **escolta de banda ampla** en HF;
- el **filtre a priori**, que reté les descodificacions AP dubtoses fins que es confirmen;
- actualitzacions automàtiques amb confirmació, un registre detallat i un botó per informar de problemes.

Aquest manual també s'obre dins el programa: **Ajuda › Manual de NBMODES…** mostra una finestra amb índex clicable, cerca (Ctrl+F) i el botó **Obre el PDF** per imprimir-lo.

> **Sobre els noms.** En aquest manual les ordres s'escriuen tal com apareixen en català: *Menú › Submenú › Element*. En una altra llengua els noms canvien, però la posició és la mateixa. Des de la 1.11.0 hi ha un sol menú, **☰**, a totes les vistes (també **Ctrl+Maj+M**): *Fitxer › …* vol dir *☰ › Fitxer › …*.

# Novetats de la 1.19.0

## Descodificació

- **MSK144:** el descodificador de MSHV treballa ara també en MSK144, al costat del de WSJT-X. A més: ajuda amb els dos indicatius coneguts (marca «a2»), cerca del senyal feble que hi ha sota del fort i correcció d'errors més profunda. Tot s'afegeix al que ja es descodificava.
- **FSK441:** una línia «(N)» sencera amb els dos indicatius correctes fa avançar el QSO. Les línies sense res de recognoscible surten en gris. **No llegits: N** desa els últims 20 pings que no s'han llegit: amb un clic es torna a provar.
- **FT8, més senyals febles:** més passades a la fase tardana, les més pesades només als PC ràpids. Els senyals al límit surten en gris amb «?»: no inicien cap resposta automàtica i no van a PSK Reporter.
- **FT8, dB com a WSJT-X:** els reports enviats a les estacions fortes són més alts que abans.
- **FT4:** una passada més per als senyals febles i menys feina per al PC. El motor sensible està sempre activat i no hi ha res a triar.
- **QO-100 i satèl·lits:** amb **Recuperació de la deriva** activada es recuperen els senyals FT8 que es desplacen en freqüència, des de 144 MHz. Desactivada per defecte, només per a PC ràpids.
- **Q65:** es veu quants períodes s'han sumat a la mitjana. En EME un avís arriba 10, 3 i 1 minut abans del final de la finestra lunar comuna.
- **Com de segura és una línia:** deixa el ratolí quiet sobre una línia FT8 o FT4 i el text emergent diu «segura», «bona» o «al límit».

## Seguretat en transmissió

- **Guardià del PTT** (Windows): un petit programa a part deixa anar el PTT si NBMODES falla o es tanca a la força.
- **TX sense l'operador:** s'atura després dels minuts que triïs. Desactivat per defecte, a Configuració › General.
- **Descodificador que no torna a arrencar:** NBMODES es queda obert, atura la TX i ho torna a provar al cap de 5, 15 i 60 segons. En MSK144 pots continuar transmetent.
- **Multi Answer** sempre està apagat quan arrenca NBMODES.
- **Tancament durant un QSO:** pots triar **Tanca en acabar el QSO**.
- **Hound:** els minuts de crida es fixen a la Configuració.

## Finestres

- **Menú sempre a la vista** (IK0NHT, Pierluigi): la casella que l'amagava ja no existeix.
- **Estacions ja treballades ratllades en tots els missatges** (IZ8EDJ, Oreste), no només en CQ i 73.
- **Avís «et crida»** (IZ0BTV, Simone): amb «CQ: cap» es queda a la pantalla mentre algú et crida. Si hi ha diversos avisos, es mostren per torns.
- **Dos temes d'alt contrast**, negre i blanc, i temes foscos més llegibles.
- **Ctrl i la roda del ratolí** canvien la mida de les descodificacions. Les línies alternes són al menú Visualitza.
- **Escolta doble** (IK0NHT): «[S]» marca les línies que només ha sentit l'SDR. L'escolta de banda ampla arriba també a 160 i 80 metres.

## Log, xarxa i fitxers

- **eQSL, QRZ i Club Log:** sense xarxa els QSO esperen i surten sols. **No enviats**, a la finestra Log, diu quins falten i per què. Després d'una correcció NBMODES pregunta si vols tornar a enviar el QSO.
- **Contrasenya d'eQSL** al clauer del sistema, ja no en text clar. Si tornes a una versió anterior, l'hauràs de tornar a escriure.
- **Estats dels EUA per banda:** una taula dels estats treballats i confirmats, al menú de la finestra Log.
- **JTAlert i GridTracker** reben també les línies amagades pels filtres. Un altre programa ja no pot tancar NBMODES.
- **KiwiSDR:** el que sent ja no va a PSK Reporter ni a LiveCQ.
- **Fitxers WAV desats:** com a màxim 5 GB, o la mida que triïs. La primera vegada arriba un avís tres dies abans d'esborrar res.
- **Últims 10 minuts d'àudio** per tornar a descodificar. Desactivat per defecte.
- **Configuració malmesa:** NBMODES recupera tot sol la còpia d'un dia anterior i t'ho diu.
- **Configuracions de WSJT-X** que es poden importar com a perfils complets.

## Més lleuger

- Els motors de MSHV ocupen 71-78 MB menys de memòria, i el registre s'escriu al disc molt menys sovint.

Aquestes funcions s'han provat en un PC, encara no en l'aire. Si les fas servir, explica'ns com ha anat.

# Novetats de la 1.18.0

## QSO i descodificació

- **Multi Answer, TX que es quedava apagada** (IZ0BTV, Simone): ara NBMODES torna tot sol al CQ, també quan l'altra estació no rep el teu RR73 i repeteix el report. El registre diu per què s'ha apagat la TX. L'RR73 es torna a enviar de seguida, també amb «CQ:» desactivat.
- **Multi Answer amb diversos slots** (IW0QOX, Andrea): les estacions que ja han tancat el QSO reben 73, no un altre RR73.
- **Locator dubtós:** en FT8 i FT4 una marca «⚠» assenyala un locator lluny del país de l'indicatiu. La línia es manté, però no compta com a quadrícula nova.
- **Indicatiu i locator sense CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» ja no surt com a Japó; el país és el de l'indicatiu.
- **Doble clic al 73 d'un indicatiu compost** (IZ7NLJ): en una línia com «IU5SEY/7 \<E21EIC\> 73» ara es crida E21EIC. Abans es mantenia el DX anterior, que rebia el 73.
- **MSK144:** un intent més en els pings en què la fase del senyal es desplaça. S'afegeix al descodificador anterior sense canviar-lo.
- **FSK441, segon descodificador (N):** ara està activat per defecte, i s'activa una vegada també per a qui actualitza. Si el desactives, queda desactivat.
- **FT8, menys reportaments erronis:** han desaparegut els que el descodificador arrossegava del període anterior.
- **Avís Hound:** un missatge t'avisa si Hound o SuperHound està activat a la freqüència de crida normal de FT8.

## Finestres

- **Finestres que s'adapten millor:** amb la mateixa mida l'aspecte és sempre el mateix, i els botons s'estrenyen en lloc de sortir de la vora.
- **Les mateixes ordres a totes les vistes.** Les d'un sol mode només es veuen en aquell mode.
- **Comptador de QSO i quadrícules** per al mode en ús.
- **Finestra Log ordenada per data i hora** (IC8FAX).
- **Color a totes les línies** (IK3BNO, Emiliano): activat per defecte, i una vegada també per a qui actualitza.
- **Cascada amb l'escala a dalt** (IC8AIK, Mario): opcional, al botó de línies i hora de l'espectre.
- **Temes foscos:** el verd de «ja treballat» és més fosc i el text es llegeix.
- **Indicatius entre < > més petits** (IZ7NLJ): una opció del menú Visualitza, desactivada per defecte. Les línies llargues ocupen menys lloc i el país es llegeix millor.
- **Llista de freqüències** (IZ7NLJ): a Configuració › General es trien la lletra i l'alineació. La pàgina Freqüències té tres pestanyes internes i els filtres Banda i Mode, i es llegeix fins i tot a 1024x768.
- **Vista JTDX** (IZ7NLJ): la barra entre les dues finestres de descodificacions es pot arrossegar més a la dreta.

## Ràdio i SDR

- **Clic al mode** (IK0NHT, Pierluigi): torna la ràdio al mode de dades si un altre programa l'ha deixada en LSB o CW.
- **IC-7610 com a SDR** (IK0XBX): una sola entrada, «IC-7610 (automàtic)», troba sola el camí correcte.
- **KiwiSDR i SDR en xarxa:** enganxa l'adreça de la pàgina web; es conserven els últims receptors usats i els preferits.
- **MAP65 i QMAP amb més receptors:** RTL-SDR, Airspy, HackRF, SoapySDR i HPSDR, també amb dues antenes. Linrad funciona com abans. Segueixen la ràdio fins i tot amb l'SDR a la seva sortida de FI.
- **Banda ampla en pestanyes** (IK0NHT): HF i 50 MHz, VHF amb transverter, MAP65 i QMAP, cadascun amb els seus canals.
- **MSKMAP, experimental:** un programa a part que descodifica MSK144 en tota l'amplada de l'SDR. Amb un doble clic en una estació NBMODES hi va amb l'indicatiu ja posat; la TX l'actives tu.
- **Perfils** (DK5EW): l'indicatiu i el locator ja vénen omplerts, i un botó crea el perfil per a una altra ràdio. **Converteix en perfil per a una ràdio…** dona ràdio i àudio propis a un perfil que només canviava l'indicatiu.

## Xarxa i log

- **LiveCQ de N6NU:** pots enviar les teves descodificacions i llegir les dels altres. Desactivat per defecte.
- **DX cluster** (IC8FAX): tipus de lletra a triar, configuració a la mateixa finestra, spot automàtic de cada QSO (desactivat per defecte).
- **LoTW** (DD0VF, Steffen): una data final a triar, i les opcions també s'obren des dels Filtres.
- **QRZ i Club Log** (IU8MHG, Gianni): s'eliminen els espais copiats amb la clau, i la clau es pot tornar a escriure des del menú.
- **Importar QSO de Log4OM i CQRLOG:** freqüència, dia i hora correctes. Si ja havies importat de CQRLOG o d'un altre registre SQLite, esborra aquells QSO abans de tornar a importar; si no, sortiran duplicats.
- **Estat dels EUA més exacte:** quan una quadrícula abasta diversos estats es fa servir el locator de CALL3, i l'estat també va al log. **Completa els estats dels EUA que falten…**, al menú de la finestra Log, completa els QSO antics: abans mostra les xifres i pregunta.
- **Fitxers WAV desats** també durant només **1 dia**: Fitxer › Guardar › Conserva els fitxers WAV desats.

## Més lleuger

- El desament de CALL3.TXT cada hora passa d'uns 3,5 a 0,3 segons. El tauler d'ordres ja no es torna a mesurar a cada inici i final de TX. Fora de FT8 i FT4 s'alliberen uns 50 MB.

Aquestes funcions s'han provat en un PC, encara no en l'aire. Si les fas servir, explica'ns com ha anat.

# Novetats de la 1.11.0

La 1.11.0 posa ordre a la interfície (un sol menú ☰ a totes les vistes, les mateixes ordres a totes les vistes, descripcions emergents als menús), porta de JTDX el ressaltat i una importació de la configuració molt més completa, fa segures les actualitzacions automàtiques i la neteja dels fitxers desats, i hi afegeix el rotor als punts calents, KiwiSDR i SpyServer, i finestres de text per al cluster i els avions. Mentre una funció nova està apagada, descodificacions, fitxers i pantalla queden com abans.

## Com passar a la 1.11.0 (llegeix-ho primer)

- **Si tens la 1.9.0 o la 1.10.0, has d'instal·lar la 1.19.0 una vegada a mà.** Aquestes versions no veuen el nou paquet d'actualització (`.nbmpkg2`). Baixa l'instal·lador de la pàgina de versions (releases) de NBMODES-IC8TEM a GitHub: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) per a Windows de 64 bits, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) per a Windows de 32 bits, del mateix tipus que tenies. Instal·la'l per sobre de la versió antiga: la configuració i el log es conserven.
- **A partir d'aquí, les actualitzacions són automàtiques amb confirmació**: NBMODES baixa i comprova la versió nova tot sol, després pregunta «**Install now?**» (Instal·lar ara?) i només instal·la quan l'estació està en repòs (mira «Actualitzacions automàtiques» al capítol **Eines de control**).
- El nom nou del paquet protegeix qui fa servir la versió de 32 bits: abans corria el risc d'agafar el paquet de 64 bits, i NBMODES ja no s'engegava.

## Un sol menú ☰ i descripcions als menús

- **Un sol menú a totes les vistes.** A les vistes normal i JTDX la barra blava de dalt només té **☰ Menú** (les paraules Fitxer, Visualitza, Descodificar… ja no hi són); a les vistes compacta i MSHV hi ha el botó **☰** de sempre. **Ctrl+Maj+M** l'obre a totes les vistes. A dalt de tot hi ha **Automation** (automatització: Multi Answer, Caça W&P+, Wait and Pounce, Resposta als CQ, DXpedition Fox/Hound, Locators i DXCC); a sota, Fitxer, Visualitza, Descodificar, Accessoris, Eines, Perfils i Ajuda com abans. Els elements d'Automation continuen també a Accessoris. En aquest manual «Fitxer › …» vol dir «☰ › Fitxer › …». Les dreceres de teclat no canvien.
- **Menu tooltips** (descripcions emergents dels menús): si deixes el ratolí quiet sobre un element de menú, veus què fa, si et fa transmetre i per què està en gris. Les desactives amb **☰ › Visualitza › Menu tooltips** (activades per defecte).
- A les finestres amb pestanyes els noms de les pestanyes ja no es tallen.

## Les vistes: les mateixes ordres a tot arreu

- **Una ordre és la mateixa a totes les vistes**: Seqüència Automàtica, només CQ, F Tol, «TX CQ» i Mantén freq. TX (que a la vista JTDX es diu **Tx/Rx Split**) funcionen igual a totes les vistes, i les còpies estan en gris quan l'ordre real està en gris. Si una vista no mostra una ordre que està activada, ho diu: «⚠ Active, not shown here: …» (activa, no es mostra aquí).
- **Perfil, Mode i Banda a la barra blava**: el selector de perfil (amb «+» per crear un perfil nou) és a la barra blava de dalt, just després del títol i abans de ☰ Menú. Si la barra blava és massa estreta (finestres de menys d'uns 900 píxels), el perfil deixa el lloc a un botó amb el seu nom a baix; a les vistes compacta i MSHV el botó és a la franja de baix. Les files de Mode i Banda es poden amagar amb **Visualitza › Show the Mode and Band rows** (mostra les files de Mode i Banda), o amb **Configuració › Divers › Mode and Band rows:** (files de Mode i Banda: **Automàtica** / **Always shown**, sempre visibles / **Always hidden**, sempre amagades). Amb **Automàtica** (per defecte) s'amaguen quan la finestra fa menys de 1100 píxels d'amplada; quan estan amagades, les llistes desplegables **Mode** i **Banda** apareixen a la barra blava, amb els mateixos modes i bandes que els botons.
- **Vista normal en finestres petites**: per sota d'uns 1440×900 la columna Estat es plega en un botó **Estat**; per sota de 1100 píxels les finestres de descodificacions s'eixamplen.
- **Vista compacta**: amb Multi Answer apagat hi ha el requadre **Commands** (ordres) amb les ordres de la targeta, i a sota dels botons sempre **Vol RX**, **Vol TX** i **Mantén freq. TX**.
- **Vista JTDX**: el separador entre les descodificacions i la part dreta es pot moure i queda desat; la targeta Fox es mostra sencera a 1024×768.
- **Vista JTDX amb tres columnes**: a les pantalles de 15" (1366×768, 1280×720) Activitat de banda, Freqüència RX i les ordres queden una al costat de l'altra. **JTDX view, two columns** (vista JTDX, dues columnes) és la segona opció a **☰ › Visualitza › Disposició de la finestra principal**: descodificacions una al costat de l'altra a tota l'amplada i ordres en una franja a sota. Fins a 1366 píxels la targeta Multi Answer és més compacta.
- **Finestra maximitzada a la primera engegada**: el primer cop, la finestra principal s'obre maximitzada; després es torna a obrir com estava en tancar-la.
- **Vista MSHV**: quan falta espai, el primer que cedeix és l'espectre, i així descodificacions i ordres queden senceres; en passar a MSK144 les ordres ja no se surten de lloc.
- **Espectre més estret**: als monitors 4:3 la cascada baixa a 0-3000 Hz en 1024 píxels, la capçalera passa a dues línies i hi ha el camp **Scale** (escala) com a JTDX.
- **Espectre d'àudio de 0 a 3000 Hz** per defecte: el primer cop que s'obre, l'espectre mostra 0-3000 Hz i **Inici** queda sempre a la vista a la capçalera. La **descodificació**, en canvi, arriba sempre com a mínim a 4000 Hz: els senyals per sobre de 3000 Hz es descodifiquen encara que no els vegis a l'espectre.
- **Pantalla MS en una finestra a part**, un terç més petita, amb la mateixa mida de text.
- **Roda només després d'un clic**: Vol RX, Vol TX, AGC i Potència canvien amb la roda del ratolí només després d'un clic al control lliscant, així no els canvies per error quan el ratolí hi passa per sobre.

Mira el capítol **La finestra principal**.

## Fox, Hound, SuperFox i SuperHound a totes les vistes

Submenú **DXpedition (Fox/Hound)** a **☰ › Automation** i a **☰ › Descodificar › Mode**, amb una sola opció marcada (Desactivat, Hound, SuperHound, Fox, SuperFox), més «Hound automàtic quan se sent un Fox» i «Reconeix el SuperFox també en FT8 normal»; un botó vermell mostra l'estat. Amb Fox o SuperFox el Multi Answer s'apaga i torna amb l'FT8 normal. En sortir de l'FT8, Fox i Hound s'apaguen sols, juntament amb Activa TX.

## Filtres, Bypass, ressaltat i línies vermelles

- **Botó Bypass** a la capçalera de l'Activitat de banda, a totes les vistes: ho mostra tot durant un moment; mai no està actiu alhora que Filtres i CQ/73.
- **El mateix bloc d'escolta a totes les vistes**: Profunditat, NB2, ZAP, AGCc, Filtres, Bypass, CQ/73 i **More…** (més…), amb el menú **☰ › Descodificar** ordenat en els mateixos grups (**Signal cleaning**, neteja del senyal; **Lines to show**, línies per mostrar; Meteor scatter). No s'ha tret cap opció.
- **Highlight callsigns, grids and countries** (ressalta indicatius, quadrícules i països) com a JTDX: les línies que busques en majúscules cursives del color que triïs, sense amagar res. A la vista JTDX les tres files «indicatius / quadrícules / països» ara ressalten en lloc d'amagar.
- **Qui et crida sempre és vermell**: fons vermell i text negre a totes les vistes i finestres.
- **Camps dels filtres sense límit de llargada**, i el nom curt del país també funciona als filtres DXCC («Germany»).
- El filtre «CQ/73» també actua a la vista SWL i a les línies AP confirmades.

Mira el capítol **Colors, notificacions i filtres**.

## Importació més completa des de JTDX

**☰ › Fitxer › Importa la configuració de WSJT-X / JTDX / MSHV…** ara porta de JTDX els dos jocs de colors (clar i fosc), els filtres de missatges, les llistes de buscats, els avisos i el locator de fins a 8 caràcters; amb l'àudio TCI també activa l'àudio TX per TCI. També porta els països buscats (entitats WAE incloses), els filtres de JTDX que amaguen indicatius o països (si estaven activats a JTDX), **Hide partially transmitted messages** (amaga els missatges transmesos a mitges) i el nombre de passades FT8. Mai no es prenen contrasenyes ni tokens. Mira el capítol **Instal·lació i primera engegada**.

## Descodificació

- **Indicatius compostos**: una memòria addicional al descodificador FT8 multifil, activada per defecte, troba més línies amb indicatius compostos o «< >».
- **Front end JTDX rc9** i **WSJT-X b8 a més**: dues opcions experimentals del descodificador FT8, apagades per defecte.
- **MSK144**: un ping es descodifica una sola vegada, sense línies dobles.
- **Cerca del locator** (botó Cercar, Ctrl+L, doble clic) també més enllà del milió de línies de CALL3.TXT: abans no es trobaven els indicatius posteriors a OM6KDD.
- **Descodificació com a mínim fins a 4000 Hz**: també la fase tardana i el segon canal SDR, que abans s'aturaven a 3200 Hz.
- **TX CQ en gris de seguida** quan l'indicatiu passa a ser compost, també en tancar la Configuració i en canviar de subperfil; la freqüència del CQ només es pot escriure amb **TX CQ** activat.
- **Dos NBMODES oberts**: les descodificacions de la fase tardana ja no es barregen entre les dues còpies.

## Ràdio i CAT

- **TX a la mateixa freqüència del DX**: la casella nova **Allow TX on the same frequency as the DX** (permet la TX a la mateixa freqüència del DX), a *Configuració › General*, requadre **Comportament**, està **activada per defecte**, també per a qui actualitza. En FT8 i FT4 desapareix l'aturada anti-QRM de WSJT-X: si crides el DX a la seva pròpia freqüència i ell respon a un altre, la TX continua. L'aturada es manté en Fox/Hound, en concursos, amb la Caça W&P+ i amb Multi Answer. Si vols el comportament de WSJT-X i JTDX, desmarca-la. A petició d'IK0NHT.
- **Engegar i apagar la ràdio** des del programa, com a JTDX: **☰ › Eines › Radio power** (alimentació de la ràdio), i dues caselles a **Configuració › Ràdio**.
- **Split «Falseja-ho» (Fake It)**: un VFO B que havia quedat d'un altre ús ja no es converteix en la freqüència de transmissió; la freqüència de transmissió es comprova abans del PTT.
- **Sense CAT**, el programa torna a començar des de la darrera freqüència feta servir.
- **ALC**: el límit de Vol TX es queda fix i ja no baixa amb les ràdios que envien l'ALC només com a 0 o 100 %.
- **Doble clic en un spot amb Activa TX encès**: la banda canvia i Activa TX s'apaga, perquè el missatge anterior no surti a la banda nova.
- A Linux la llista desplegable de la targeta de so és una llista normal amb barra de desplaçament.
- **Ràdios per TCI**: si el programa SDR (ExpertSDR, Thetis…) deixa de respondre amb la connexió encara oberta, o l'àudio RX ja no arriba, NBMODES se n'adona, ho diu a la barra d'estat i es torna a connectar sol cada 5 segons; no transmet fins que torna la connexió.
- **Un segon NBMODES a la mateixa ràdio**: si un altre NBMODES ja controla la mateixa ràdio (mateix port COM o mateix TCI), la segona còpia arrenca **sense CAT, només escolta**: rep l'àudio, no controla la ràdio i no transmet. La configuració no canvia.
- **CAT encallat al controlador**: si la ràdio no respon durant 45 segons, un avís et diu què has de fer (desconnectar el cable USB uns segons); NBMODES es torna a connectar sol. L'enllaç **Detalls** del requadre vermell mostra els darrers missatges de Hamlib, i l'error de Hamlib s'escriu en una sola frase.
- **Còpia encallada en engegar**: si una còpia de NBMODES s'ha quedat encallada mentre es tancava, en engegar la pots tancar i engegar amb normalitat.
- **Rellotge corregit sol**: si el rellotge del PC va avançat o endarrerit, NBMODES el mesura amb el servidor NTP (o, si no respon cap servidor, amb el DT mitjà de les descodificacions) i corregeix fins a 3 segons per rebre i transmetre, sense tocar el rellotge de Windows. Mira «Rellotge i període» al capítol **La finestra principal**.

## Log

- Després de cada QSO registrat la barra d'estat diu «QSO with … logged (band mode)» (QSO amb … registrat, banda i mode).
- Freqüència RX del log calculada amb l'àudio RX, i camp **TX Frequency** (freqüència de TX) a la finestra de registre del QSO: idees de PA1HD per a QO-100.
- La finestra del log s'actualitza després de cada QSO.

## SDR, escolta de banda ampla, cluster i avions

- **KiwiSDR** (I/Q i àudio) i **SpyServer**: receptors en xarxa, només recepció.
- Pestanya **DX alerts** (avisos DX) a l'escolta de banda ampla HF: una fila per cada DX per cridar, amb les bandes i els modes on se sent.
- **Escolta doble SDR + ràdio** amb comptadors correctes i un fre per als receptors llunyans.
- **ExtIO de la mateixa arquitectura que el programa**: NBMODES de 64 bits (x64) carrega DLL ExtIO de 64 bits, NBMODES de 32 bits (x86) carrega DLL ExtIO de 32 bits (gairebé totes les fetes per a HDSDR). Una DLL de l'arquitectura equivocada dona un missatge clar: instal·la el NBMODES de la mateixa arquitectura que la DLL.
- Finestra **Telnet cluster** amb el text del servidor, i finestra **Aircraft data** (dades d'avions) amb cada intercanvi amb airplanes.live, VHF e Superiori i OpenSky.
- Segon canal i canals amples en un fil a part: prop d'un quart menys de CPU amb quatre canals o més.

## Rotor i la finestra «Station»

- **☰ › Eines › Station (rotator, power, SWR)…** (estació: rotor, potència, ROE): rotor (girar, aturar, cap al DX, camí llarg) i mesurador de potència de la ràdio en una sola finestra.
- **Rotor als punts calents A/B** en els modes meteor scatter, amb el costat triat a l'inici del sked.

## Macros com a MSHV

Les macros Tx1–Tx7 com a MSHV, també per a MSK144, FT8, FT4, Q65 i JT65, són a la pestanya **Macros de TX** de la Configuració; **☰ › Eines › MS macros (as MSHV)…** (macros MS com a MSHV) obre aquesta pestanya. Les macros per defecte donen els mateixos missatges que abans.

## Memòria en PC amb poca RAM

- **Cascada i targeta gràfica**: amb algunes targetes gràfiques, la cascada dibuixada per la GPU anava ocupant cada cop més memòria. Ara NBMODES se n'adona, passa el dibuix al processador i ho indica a la barra d'estat. Amb **☰ › Visualitza › Aparença › Dibuix de la cascada i l'espectre › Automàtic (GPU si és adequada)** torna a provar la GPU al cap de 7 dies; amb **Sempre amb la GPU** es queda a la GPU.
- **Historial dels panells**: als PC amb 4 GB de RAM o menys els panells de descodificacions guarden les darreres 1000 línies (2000 fins a la 1.13; a la versió de 32 bits amb més de 4 GB en són 2000), perquè la memòria no creixi en les sessions llargues.
- **CALL3.TXT més ràpid**: es llegeix en una fracció de segon, la fase tardana no en guarda una segona còpia a la memòria, i el fitxer es desa com a màxim un cop per hora i en tancar.

## Tancament, bloquejos i registres

- **Prou bloquejos en tancar**: s'espera la ràdio com a màxim 10 segons i CALL3.TXT s'escriu en segon pla; NBMODES es tanca encara que la ràdio o una connexió no responguin.
- **Avís de bloqueig**: si NBMODES es queda congelat 60 segons, una finestra «NBMODES is not responding» (NBMODES no respon) ho diu i prepara a l'Escriptori un fitxer zip de suport per enviar a IC8TEM. Pots triar **Wait** (espera) o **Tanca**.
- **«Preparing the callsign list…»** (s'està preparant la llista d'indicatius…): aquesta línia apareix a la barra d'estat mentre NBMODES torna a llegir la llista d'indicatius, perquè no sembli congelat.
- **Registres detallats**: es guarden els darrers 30 dies; després s'esborren sols.

## Actualitzacions i fitxers desats més segurs

- **Actualitzacions amb confirmació**: només versions oficials, cap token per crear, mai durant la transmissió, una sola còpia baixada, una còpia de seguretat abans d'instal·lar i tornada a la versió anterior si alguna cosa va malament.
- **Neteja dels fitxers desats**: «Elimina els arxius desats després de 30 dies» i «Conserva els fitxers WAV desats» esborren només els fitxers amb els noms que els dona el programa; abans, la primera opció esborrava tot el que era antic a la carpeta.
- **Comprovació d'actualitzacions com a màxim un cop al dia**: NBMODES no consulta GitHub a cada engegada; **Comprova ara** comprova sempre de seguida.
- **Pantalla d'inici**: si has marcat **Do not show this again** (no ho tornis a mostrar), torna a aparèixer un cop amb cada versió nova; ara la casella sempre agafa el clic.

## Darreres novetats de la 1.11.0

- **En PC que no donen l'abast** (punt 490): la primera descodificació arriba fins a 3000 Hz en lloc de 4000, després es redueixen els cicles i la sensibilitat; torna sola a 4000 Hz quan el PC té altra vegada marge. Mira «PC lents: reducció de candidats» al capítol **Descodificació**.
- **Vista JTDX** (punt 500): sota **Cercar** i **Afegir** es llegeixen l'azimut i la distància del DX (**Az** i **km**; en els modes MS també **HOT** i **El**), com a JTDX. Els botons Tx1–Tx6 es poden llegir amb la finestra estreta, i la finestra separada **Estat i descodificació** s'obre al costat de la principal.
- **Vista compacta: «Qui em rep»** (punt 503): amb Multi Answer apagat, la seva targeta mostra **Qui em rep**, les darreres estacions que t'han rebut segons PSK Reporter (indicatiu, dB, distància, minuts enrere); «recents/llunyanes» canvia l'ordre i ⧉ obre la llista completa, que també és a **Finestres › Estacions que em reben (PSK Reporter)**.
- **Sense ressaltats vermell i blau** (punt 502): els ressaltats vermell (indicatiu del DX) i blau (locator del DX) heretats de WSJT-X Improved s'han tret a totes les vistes; les dues caselles ja no són a la Configuració.
- **Multi Answer** (punt 499): una estació treta de la cua que no respon mai es deixa després de 3 crides; la que ja ha respost segueix «Intents per slot abans d'abandonar-lo». Si torna a cridar, torna a la cua. Si canvies de banda amb el comandament de la ràdio, Multi Answer i la Caça W&P+ s'aturen.
- **FT-847** (punt 504): marca **Llegeix i mostra PWR i SWR** (Configuració › Ràdio) i posa la tecla METER de la ràdio en PO: en TX NBMODES mostra la potència com JTDX (watts indicatius). La potència de l'FT-847 no es pot ajustar per CAT: en lloc del control lliscant **Potència** hi ha el text «Potència: a la ràdio».
- **Port CAT** (punt 499): si el port COM del CAT desapareix, es torna a connectar sol quan torna (la TX es queda apagada). NBMODES corregeix un mode de ràdio equivocat (punt 497). **Prova de CAT** en una còpia de només escolta es queda en vermell («Ràdio ja en ús») (punt 491).
- **Ajuda i primera engegada** (punt 491): **Ajuda › Torna a mostrar la pantalla d'inici**; a la primera engegada d'una versió nova apareix una finestra petita amb les novetats i **Obre el manual**, una sola vegada; la segona pantalla MS té la seva pròpia configuració; la importació de JTDX porta també l'engegada i l'apagada de la ràdio (RigPower); el zip de suport es diu `NBMODES-support-…zip`.
- **Encallat mentre transmet** (punt 494): si NBMODES es queda encallat més de 15 segons mentre transmet, deixa anar sol el PTT i l'àudio i apaga **Activa TX**: la transmissió no torna a començar fins que l'activis una altra vegada.
- **Disc** (punt 494): els registres detallats no superen els 200 MB en total; amb menys de 500 MB lliures al disc, NBMODES esborra els WAV desats de més d'un dia (mai els de l'últim dia).
- **Àudio i suspensió** (punt 495): àudio aturat: avís als 5 s i nou intent; després d'una suspensió apaga Activa TX i torna a connectar ràdio i àudio (una correcció del rellotge no és una suspensió); port UDP ja ocupat: una finestra proposa ports nous o en busca d'altres.
- **Autoreparació** (punt 496): un descodificador que es tanca es reinicia sol; un log ADIF bloquejat: fitxer de reserva i nou intent; les finestres fora de la pantalla tornen a la pantalla. Si l'antivirus posa en quarantena el descodificador o una de les seves DLL, NBMODES no es tanca: un avís diu quin fitxer falta i com recuperar-lo (o reinstal·lar), amb **Torna-ho a provar**; mentre falta, un text vermell fix t'ho recorda i un clic al damunt torna a obrir l'avís.
- **Memòria, ALL.TXT, duplicats, .ini** (punts 497 i 499): la versió de 32 bits amb poca memòria n'allibera una mica i avisa una sola vegada; ALL.TXT és un fitxer per mes; un QSO duplicat es registra igualment amb un avís; un .ini de configuració malmès se substitueix sol per la còpia de seguretat.
- **Proves (`--test-mode`)** (punt 492): NBMODES no descarrega res d'internet (CALL3, LoTW, cty.dat, Hamlib, mostres, calendari de DXpedicions). Els locators apresos van a `CALL3-in-attesa.txt` i a CALL3.TXT en tancar; un CALL3.TXT amb blocs duplicats al final es neteja sol sense perdre entrades; les entrades manuals, fixes i del clúster ja no canvien amb els spots.

### Fer servir JTAlert amb NBMODES-IC8TEM

JTAlert encara no coneix NBMODES-IC8TEM pel nom: en engegar busca WSJT-X (`wsjtx.exe`) i pren el port UDP de la seva configuració. Per això cal engegar WSJT-X una vegada, abans de NBMODES.

1. A WSJT-X, Configuració › Informes, anota l'adreça i el port del «Servidor UDP» (normalment `127.0.0.1` i `2237`); deixa activada «Accepta sol·licituds UDP».
2. A NBMODES, a la mateixa pestanya: **la mateixa adreça i el mateix port**, «Accepta sol·licituds UDP» activada i «Identifica't com a WSJT-X per UDP» activada. Tanca NBMODES.
3. Engega WSJT-X i després JTAlert; espera que es connecti.
4. Tanca WSJT-X; **deixa JTAlert en marxa**.
5. Obre NBMODES: al cap de pocs segons JTAlert rep les descodificacions, els avisos i els QSO registrats, i amb un doble clic en un indicatiu a JTAlert se li respon a NBMODES.

No facis servir mai WSJT-X i NBMODES alhora al mateix port UDP ni amb la mateixa ràdio. El port ha de ser el mateix als dos i JTAlert només el llegeix en engegar: si el canvies, tanca-ho tot i torna a començar. Si reinicies JTAlert, repeteix els passos 3-5. Deixa activada «Identifica't com a WSJT-X per UDP». Amb `--rig-name`, fes servir el mateix nom als dos. JTAlert 2.100 i posteriors no funcionen a Windows 7 ni a 8.

## Gràcies

Gràcies als autors de les idees dels filtres **NB2** (NR0V, LZ2HV, DL2FW) i **ZAP** (K1JT i el WSJT Development Group), a PA1HD per les idees per a QO-100 i als testers que han provat aquesta versió: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY i els altres. Mira també el capítol **Agraïments**.

# Novetats de la 1.5.0

- **Vista MSHV** (*Visualitza › Disposició de la finestra principal › Vista MSHV*): una sola finestra com a MSHV, amb la pantalla MS a dins (període actual i anterior, To/Contrast, 2D/1D, D1/D2, Velocitat, Inici i Banda, Desa 1/Desa 2, ZAP, NB2), Activitat de banda i Freqüència RX l'una al costat de l'altra. Des del mateix menú es torna a la vista normal o compacta.
- **Icom LAN**: nova ràdio «Icom LAN» a *Configuració › Ràdio*: CAT, PTT i àudio a 48 kHz pel cable de xarxa, sense targeta de so ni cable USB; usuari i contrasenya al clauer del sistema, model reconegut automàticament. *Encara no provat amb una ràdio real.*
- **Una sola finestra Filtres**: la pestanya Filtres de WSJT-X passa a formar part de la finestra Filtres de NBMODES; les paraules clau i els indicatius per amagar són en un sol camp.
- **Meteor scatter**: el «Gràfic ràpid» ara és *Visualitza › Pantalla de meteor scatter*; la pantalla ja no amplia el ping seleccionat, té un control lliscant «Nivell de la línia blanca» (±20 dB) i ja no té el panell «Descodificacions de pings». En MSK144/FSK441 el botó TX diu «TX 1st/odd» / «TX 2nd/even». La descodificació d'un clic a la pantalla s'executa a part i ja no bloqueja la finestra.
- **MSK144**: cada ping va de seguida als descodificadors de WSJT-X i de MSHV i apareix de seguida a l'Activitat de banda; en els modes meteor scatter cap filtre no treu línies; «Automàtic» fa servir sempre tots dos descodificadors.
- **Xat KST nou**: sala en llista desplegable, filtres per distància, «Per a mi», «Només QRV en aquest mode», «Amaga treballats»; missatges en una taula compacta i botons per a indicatiu DX, Sked?, QRV aquí, rotor, aircraft scatter.
- **Descodificacions com a JTDX 2.2.160**: colors per defecte presos de JTDX; a les línies CQ/73 el fons arriba fins al punt; a les línies acolorides el text és negre sobre fons clars i blanc sobre fons foscos, també després de canviar de tema. Quan un període no mostra cap línia, la seva línia grisa no es queda: la substitueix la del període següent.
- **Menús**: «FT8 Activity» sense el dia; «Compensació AGC FT8» just a sota de «Redueix les descodificacions falses»; els dos bancs de proves a *Eines › Proves i comparacions*; noms dels temes traduïts.
- **Registre detallat**: el fitxer només conserva el darrer dia, la resta va a l'arxiu (*Fitxer › Registre detallat*).
- **EME i banc de proves**: Doppler comparat amb MSHV-IC8TEM i amb un càlcul independent (NBMODES és correcte fins a 10 GHz); Q65-60D i Echo provats amb senyals simulats; comparació LDPC(128,90) i LDPC(174,91) a `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: només queda el paquet x86_64.

# Novetats de la 1.4.1 i la 1.4.2

- **Descodificacions a l'estil de JTDX**: el DT positiu i el negatiu són a la mateixa columna; el caràcter amb el punt LoTW va just després de la línia grisa del període; després el país i la marca a priori (a1…a9, (L)). Una novetat (DXCC, quadrícula, prefix, indicatiu) acoloreix el fons de tota la línia, en negreta.
- **Vista compacta**: freqüència, rellotge i «TX 00/30» només a la franja superior; els sis botons grans en una graella de 2×3; Tx1–Tx6 estrets amb Vol RX, AGC, Vol TX i nivell en columna a la seva dreta; un botó **Filtres** al costat de «TX 00/30» (clic = filtres activats/desactivats, verd = activats; clic dret = finestra dels filtres).
- **Vista normal**: quan no hi ha lloc al costat dels botons grans, els volums van en columna a la dreta de Tx1–Tx6. Botons grans més petits (10 pt) i marges laterals més estrets.
- **Tema «Malva»** a *Visualitza › Tema*.
- **FT8 com a JTDX 2.2.160**: compensació de l'AGC (*Descodificar › Compensació AGC FT8*, apagada per defecte: activa-la només amb l'AGC de la ràdio encès) i DT center automàtic.
- **Multi Answer**: amb més RR73 que slots, només es registren els QSO el RR73 dels quals surt realment a l'aire.
- **CALL3.TXT**: un sol fitxer amb 1.324.009 indicatius (fonts baixades, locators fixos dels logs d'IC8TEM, vhf.csv, call3 de JTDX) i el cluster **DM4X**, que corregeix els locators declarats per les estacions.
- **FT8 Activity**: dia i hora en UTC, extracte ADIF per enviar al final de la vetllada o en tancar, locator a partir de la comparació de diverses fonts (mira el capítol FT8 Activity).
- **Escolta de banda ampla**: el camp Freqüències també accepta «7.074.000», «14074 kHz», «28.074FT4» i diu què no ha entès.
- **EME**: Tx Shift fins a ±999,999 MHz en passos d'1 kHz, amb la freqüència de TX real.
- **Linux**: paquets per a Arch Linux ARM (aarch64) i Arch/Manjaro/EndeavourOS (x86_64), instal·lador (`sudo pacman -U …`) o arxiu per fer servir sense instal·lar (`./nbmodes.sh`).

# Instal·lació i primera engegada

## Instal·lar

1. Executa l'instal·lador `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (Windows de 64 bits) o `…-windows-x86-setup.exe` (Windows de 32 bits) i segueix els passos. NBMODES s'instal·la al costat de WSJT-X i JTDX sense tocar-los: carpetes, configuració i registres van separats. Si tens la 1.9.0 o la 1.10.0, llegeix «Com passar a la 1.11.0».
2. L'instal·lador no conté l'API de SDRplay ni la DLL d'Icom per a ExtIO: si les necessites, baixa-les dels webs dels fabricants.
3. A la primera engegada s'executa la **prova d'acceptació automàtica**: comprova l'àudio, el CAT, el descodificador amb fitxers WAV de prova, les carpetes i la xarxa, i escriu el resultat al registre detallat (línies `COLLAUDO`). Mai no transmet.

## La pantalla d'inici i la finestra principal a la primera engegada

Mentre NBMODES s'engega apareix la **pantalla d'inici**. Si marques **Do not show this again** (no ho tornis a mostrar) ja no la veus, però des de la 1.11.0 torna a aparèixer **un cop amb cada versió nova**. A la primera engegada la finestra principal s'obre **maximitzada**; després es torna a obrir com estava en tancar-la.

## Primera engegada guiada

A la primera engegada una finestra proposa, pas a pas:

- **importar la configuració** de WSJT-X, JTDX o MSHV (**Fitxer › Importa la configuració de WSJT-X / JTDX / MSHV…**). Els fitxers dels altres programes només es llegeixen: en veus una vista prèvia i la configuració s'aplica quan prems D'acord. De JTDX també porta els colors (clars i foscos), els filtres de missatges, les llistes de buscats, els avisos i el locator de fins a 8 caràcters, els països buscats (també les entitats WAE, com IT9 Sicília), els filtres de JTDX que amaguen indicatius o països (només si estaven activats a JTDX: els indicatius van a la Ignore List, els països als filtres DXCC), **Hide partially transmitted messages** (amaga els missatges transmesos a mitges) i el nombre de passades FT8; mai no es prenen contrasenyes ni tokens;
- **importar el log** de QLog, Log4OM, CQRLOG o d'un fitxer ADIF (**Fitxer › Log › Importa QSO**). El log original no es toca mai;
- comprovar **indicatiu, locator i targeta de so**. Si falta la targeta de so, un avís ho diu de seguida.

Per refer-ho tot des del principi fes servir **Fitxer › Reconfiguració guiada…**, que segueix els mateixos passos.

## Perfils d'estació

Si fas servir diverses ràdios o estacions, cada configuració de WSJT-X és un **perfil**. El menú **☰ › Perfils** els mostra: l'actiu està marcat i els altres s'activen amb un clic (ràdio, àudio i tota la configuració del perfil canvien alhora).

Els **subperfils per indicatiu** són una altra cosa: canvien només l'indicatiu i el locator (per exemple IC8TEM a casa i IC8TEM/P en portable), i les descodificacions es queden. A les vistes normal i JTDX els tries amb el **selector de perfil** a la barra blava de dalt, just després del títol: el seu menú mostra els perfils (la marca és a l'actiu) amb **New profile…** (perfil nou), **Edit this profile…** (edita aquest perfil) i **Delete this profile…** (esborra aquest perfil), i el **«+»** del costat en crea un de nou. Si la barra blava és massa estreta (finestra de menys d'uns 900 píxels), el selector deixa el lloc a un botó amb el nom del perfil a baix; a les vistes compacta i MSHV el botó és a la franja de baix. El canvi es rebutja mentre transmets o tens un QSO a mitges.

# La finestra principal

## Les zones de la finestra

- **Activitat de banda** (a l'esquerra): totes les descodificacions del període.
- **Freqüència RX**: les línies de la teva freqüència de recepció i del QSO en curs.
- **Targeta d'ordres**: missatges Tx1–Tx6, freqüència, rellotge, botons grans (Activa TX, Atura TX, Monitor, Sintonitzar), volums RX i TX.
- **Columna dreta**: les targetes plegables **Estat**, **Cues i llistes**, **Descodificar**, FT8 Activity i Filtres. Arrossega la franja de la vora per eixamplar-la o estrènyer-la; doble clic per tornar a l'amplada automàtica.
- **Botons de modes i bandes**: a dalt o a la dreta en columna (**Visualitza › Bandes i modes a la dreta**). Amb **Visualitza › Botons de modes i bandes…** tries quins botons es mostren. Si les files no hi caben, o amb **Visualitza › Show the Mode and Band rows** (mostra les files de Mode i Banda) desactivat, **Mode** i **Banda** es converteixen en llistes desplegables a la barra blava de dalt (*Configuració › Divers › Mode and Band rows:* Automàtica / Always shown / Always hidden, és a dir, automàtica, sempre visibles, sempre amagades; Automàtica amaga les files quan la finestra fa menys de 1100 píxels d'amplada).
- **Espectre**: per defecte mostra 0-3000 Hz; la descodificació arriba igualment com a mínim a 4000 Hz (també la fase tardana i el segon canal SDR; el límit inferior segueix **Inici**).

## Disposició automàtica i pantalles petites

**Visualitza › Disposició de la finestra principal** ofereix tres opcions:

- **Automàtica**: NBMODES tria la disposició segons l'amplada i l'alçada de la finestra;
- **Activitat de banda a tota l'alçada**: descodificacions a l'esquerra a tota l'alçada, ordres a la dreta;
- **Clàssica**: la disposició de WSJT-X.

Al mateix menú, a la part de les vistes, tries la vista: **Vista normal**, **Vista compacta**, **Vista MSHV** o **Vista JTDX**. Des de la 1.11.0 les ordres són les mateixes a totes les vistes; una ordre activada que la vista no mostra apareix a «⚠ Active, not shown here: …» (activa, no es mostra aquí).

La **Vista JTDX** és com a JTDX: Activitat de banda a l'esquerra a tota l'alçada, les ordres a sobre i a sota de Freqüència RX, amb botons estrets. Des de la 1.12.0 ja no hi ha les formes de tres i de dues columnes.

Si la disposició triada no hi cap, NBMODES fa servir la més propera que hi cap i ho escriu al registre (línia «Disposizione finestra»).

### Vista compacta (dos NBMODES l'un al costat de l'altre)

**Visualitza › Vista compacta** (Ctrl+Maj+P) serveix per tenir dos NBMODES l'un al costat de l'altre en una pantalla de 1920×1080, per exemple un per ràdio. En lloc de la barra de menús i dels botons hi ha una sola fila:

- **☰** obre el menú, el mateix que a totes les vistes (també amb Ctrl+Maj+M), amb **Automation** a dalt de tot;
- el **nom de la instància** (el donat amb `-r`, per exemple `nbmodes.exe -r "IC-9700"`) en el seu color; el color és també la vora superior de la fila i es canvia amb **Visualitza › Color de la instància…**;
- les llistes desplegables **Banda** i **Mode**, després freqüència, hora UTC, període TX, nivell d'àudio i estat del CAT.

L'Activitat de banda ocupa tota l'alçada a l'esquerra; a la dreta queden Freqüència RX, la targeta d'ordres i a sota **Multi Answer** (desactivat: una targeta petita amb **Activa**); amb Multi Answer apagat hi ha el requadre **Commands** (ordres) amb les ordres de la targeta, i a sota dels botons sempre **Vol RX**, **Vol TX** i **Mantén freq. TX**. Les targetes Estat, Cues i llistes i Descodificar, la llegenda i els botons desapareixen. En WSPR la columna de targetes es manté. Torna a prémer Ctrl+Maj+P per tornar a la finestra completa.

En pantalles més petites de 1600×900, **Configuració › General › Pantalla** té l'element **Pantalla petita**: botons i camps més prims i la lletra MS Shell Dlg 2 a 8 punts. Amb **Automàtica** decideix el programa en engegar.

## Targeta Estat

La targeta **Estat** mostra en una graella: ràdio i CAT, TX, potència i ROE, activitat en curs, darrera transmissió, Doppler, xarxa, àudio, ús de RAM i CPU. Si la ràdio no respon, si l'àudio falta més de 10 segons o si el CAT perd respostes, l'avís apareix aquí i no en una finestra emergent.

## Rellotge i període

- El gran **rellotge UTC** mostra l'hora del PC. La diferència amb el servidor NTP («NTP +0.03 s», per defecte `pool.ntp.org`, es canvia amb el botó dret) és a la franja de baix a la dreta i es torna vermella per sobre de ±0,5 s.
- **Correcció automàtica del rellotge** (des de la 1.11.0): NBMODES mesura el rellotge amb el servidor NTP (o, si cap servidor no ha respost en més de 30 minuts, amb el DT mitjà de les descodificacions FT8/FT4) i **el corregeix sol** fins a ±3 s, un pas per període, mai mentre transmets o sintonitzes. Desplaça només els seus propis períodes (recepció, transmissió, hora UTC de les descodificacions); el rellotge de Windows no es toca. La correcció no es desa. Una finestra petita a dalt a la dreta de la finestra principal avisa sense bloquejar res, per exemple «⚠ Rellotge avançat 0.72 s (NTP)», amb els botons **Correct … s** (corregeix … s) i **Remove correction** (treu la correcció) i la casella **Corregeix automàticament**. Si el rellotge està desviat més de 3 s, et diu que ajustis l'hora de Windows (*Configuració › Data i hora › Sincronitza ara*).
- **Clic dret sobre la diferència NTP** a la franja de baix: **Corregeix automàticament** (activat per defecte; apagat, NBMODES només avisa), **Remove correction (… s)** (treu la correcció) i **Servidor NTP...** per triar un altre servidor.
- La **barra del període** és verda en el teu període, grisa en recepció i vermella en transmissió.
- La casella **TX 15/45** (o 00/30) diu en quina meitat del minut transmets.

## Freqüència: clics i roda

Sobre la freqüència (QRG) pots:

- **fer clic esquerre en una xifra** per baixar-la i **dret** per pujar-la, com a JTDX;
- fer servir la **roda** del ratolí sense fer clic: sobre una xifra canvia aquesta xifra, en un altre lloc mou ±1 kHz. La freqüència va a la ràdio 150 ms després del darrer pas. En transmissió la roda no fa res.

# Configuració

Obre-la amb **Fitxer › Configuració...** o **F2**. Si l'obres en recepció, l'obertura espera el final del període: no perds cap descodificació. En pantalles petites la finestra es queda dins la pantalla i cada pàgina es desplaça.

> **La roda sobre els camps.** Una casella numèrica o una llista desplegable canvia de valor amb la roda **només després d'un clic al camp**. Sense clic, la roda desplaça la pàgina: res no canvia per error.

## Ràdio (CAT)

- Tria ràdio, port i velocitat com a WSJT-X. Per a les ràdios SDR hi ha el **TCI** (ExpertSDR, SunSDR i compatibles), amb àudio RX i TX per TCI sense reiniciar.
- **Cerca del CAT**: si no saps quina configuració fer servir, la cerca automàtica prova port, velocitat, control de flux i RTS. Mai no transmet. També s'engega des de la finestra d'error de la ràdio.
- **Split**: «Equip» o «Falseja-ho» (Fake It). Si ExpertSDR torna a activar el split tot sol, NBMODES el torna a apagar.
- **Desplaçaments dels transverters**: a **Configuració › Freqüències**, per a cada banda, amb desplaçaments RX i TX separats (columna *Offset TX*; buida = com RX).
- Si una banda és **rebutjada per la ràdio** (per exemple 144 MHz en un equip només HF), apareix un avís de seguida i la freqüència continua editable.
- **Errors aïllats del CI-V** (IC-7300 i similars): Hamlib ho torna a provar tres vegades abans de tancar el control. Consell: *CI-V Transceive* apagat i cap altre programa al mateix port CI-V.
- **Radio power** (alimentació de la ràdio): **☰ › Eines › Radio power** engega i apaga la ràdio, com a JTDX (dues caselles a *Configuració › Ràdio*).
- Amb el split **Falseja-ho** (Fake It), un VFO B que havia quedat d'un altre ús ja no es pren com a freqüència de transmissió.
- **La ràdio no respon** (des de la 1.11.0): el requadre vermell «Error del control de l'equip» té els enllaços **Configuració**, **Cerca la configuració CAT…** i **Detalls** (els darrers missatges de Hamlib). Si la ràdio no ha respost en 45 segons (la connexió està encallada dins el controlador del seu port), un avís et diu que desconnectis el cable USB de la ràdio uns segons (o que apaguis i engeguis la ràdio); NBMODES es torna a connectar sol cada 5 s, després del primer minut cada 30 s, i la transmissió continua apagada fins que la tornis a activar.
- **TCI** (des de la 1.11.0): si el programa SDR deixa de respondre amb la connexió encara oberta, NBMODES torna a demanar l'àudio RX als 10 segons i, després de 20 segons sense senyals de vida, tanca la connexió i es torna a connectar sol cada 5 segons, mai mentre transmets. El requadre «TCI connection lost» (connexió TCI perduda) ho indica; no es transmet res fins que torna la connexió.
- **Tancament i còpia encallada**: en tancar, NBMODES espera la ràdio com a màxim 10 segons. Si a l'engegada següent una còpia anterior continua encallada, el botó **Close the stuck copy and start normally** (tanca la còpia encallada i engega amb normalitat) la tanca.

### Diversos programes a la mateixa ràdio

NBMODES ofereix un **servidor rigctld** (127.0.0.1:4532) i un **servidor TCI** (ws://127.0.0.1:41001) per a altres programes: **Eines › Servidors per a altres programes**. És millor que un repartidor de ports: si NBMODES veu al seu port CAT respostes adreçades a un altre programa, t'ho indica a la targeta Estat («CAT: falten respostes»).

**Dos NBMODES a la mateixa ràdio: només escolta** (des de la 1.11.0). Si obres un segon NBMODES amb la mateixa ràdio (mateix port COM, o mateixa adreça, port i receptor TCI), apareix el requadre «Radio already in use» (ràdio ja en ús) i la segona còpia arrenca **sense CAT, només escolta**: rep l'àudio (amb l'àudio TCI ni tan sols això), no controla la ràdio i no transmet; Activa TX, Sintonitzar i CQ estan en gris. La teva configuració no canvia: per controlar la ràdio des d'aquí, tanca l'altre NBMODES i reinicia aquest. No s'aplica a rigctld, Omni-Rig, DX Lab, HRD i FLRig, que ja comparteixen la ràdio; RX1 i RX2 de la mateixa ràdio TCI no es bloquegen entre si.

## Àudio

Com a WSJT-X. A més, la targeta Estat té un indicador del nivell d'entrada i avisa si falta l'àudio. Els volums **Vol RX** i **Vol TX** són a la fila dels botons grans; el valor en dB es pot escriure a mà. **Vol RX**, **Vol TX**, AGC i Potència canvien amb la roda del ratolí només després d'un clic al control lliscant.

## General: seqüència automàtica

- **Vigilant de TX**: minuts de transmissió sense intervenció després dels quals la TX s'atura. El mateix valor també és a la finestra principal.
- **Repeticions sense resposta** i **després CQ**: després de quantes transmissions del mateix missatge sense resposta la seqüència automàtica es rendeix (4 per defecte, 0 = mai). Amb *després CQ* apagat (per defecte) la transmissió s'atura (Activa TX apagat, l'indicatiu DX es queda); amb *després CQ* activat s'esborra el DX i el programa torna al CQ. Val amb *Seqüència Automàtica* activada, no amb Multi Answer, Fox/Hound i concursos.
- **Allow TX on the same frequency as the DX** (permet la TX a la mateixa freqüència del DX; requadre **Comportament**, activada per defecte): en FT8/FT4, si crides el DX a la seva freqüència i ell respon a un altre, la TX continua. Desactivada: la TX s'atura, com a WSJT-X i JTDX. Fox/Hound, concursos, Caça W&P+ i Multi Answer mantenen l'aturada.
- **MS: abandona després de**: en els QSO aleatoris per meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), amb Auto activat, després de quants minuts sense un ping de l'estació cridada el programa torna al CQ (10 per defecte, 0 = mai).
- **Filtratge del log** (sota les dades de l'estació): «Fes servir l'indicatiu actual» i «Filtra el log a partir de la data/hora». Garanteixen que només comptin com a «ja treballats» els QSO correctes.

## Log i LoTW

Usuaris de LoTW: un indicatiu compta com a usuari de LoTW si ha pujat fa menys de N dies **o** després d'una data triada. La marca LoTW al final de la línia s'activa a **Visualitza › Aparença**.

# Descodificació

## FT8 i FT4 en tres temps

NBMODES descodifica cada període FT8 en tres moments:

1. **descodificacions anticipades** cap a 11,8 i 13,5 s, per veure de seguida els senyals forts;
2. **descodificació final** cap a 14,7 s, la que guia la seqüència automàtica;
3. **fase tardana** (*Descodificar › Fase tardana FT8/FT4*): durant el període següent, en un procés a part, el mateix àudio el tornen a llegir el descodificador beta8 i MSHV. Les línies trobades així porten **(L)** a la columna d'anotacions i passen un filtre contra descodificacions falses (format, ALLCALL7/CALL3, indicatius sentits durant la darrera hora).

La fase tardana és **automàtica**: s'apaga si la descodificació final arriba tard o el PC és al límit, i es torna a encendre quan tot torna a temps. Les línies `FASE TARDIVA` del registre diuen què ha fet. A les proves va donar prop d'un 4 % més de línies en FT8.

Les línies tardanes es poden clicar com les altres. Si una línia tardana és una resposta per a tu i arriba **dins de 3 segons** de l'inici del període (1,8 s en FT4), Multi Answer respon de seguida en aquest període.

## PC lents: reducció de candidats

Si la descodificació no hi arriba, NBMODES l'alleugereix per graons (**Descodificar › Potència del PC**):

1. primer redueix els candidats FT8 al 60 %, 40 % i 25 %, sense perdre línies;
2. després abaixa sensibilitat i cicles, només si encara cal.

Amb **Reducció de candidats (FT8): Automàtica** ho fa tot sol; també la pots fixar o apagar. Les línies `NBM decode load level` del registre diuen en quin graó ets.

## Deriva (des de 144 MHz)

En VHF i bandes superiors, quan el DX (o un senyal prop de la teva freqüència RX) no es descodifica, NBMODES busca una **deriva lineal** de fins a ±5 Hz/s (ajustable de ±2 a ±6 a la pestanya Descodificar), la corregeix i ho torna a provar. Les línies recuperades així acaben en **d**. Mètode MadModem d'IZ6NNH.

## Descodificacions a priori (AP) i filtre a priori

Les descodificacions a priori (marcades a1…a9, q1…q3) són les més febles però també les més exposades a errors. El **filtre a priori** (**Visualitza › Banc de proves a priori**):

- reté les descodificacions AP més febles que el llindar (per defecte −22 dB) i les escriu només a ALL.TXT;
- les mostra amb la marca **[PSK]** quan l'emissor és actiu a PSK Reporter els darrers 5 minuts, o **[BIS]** quan el mateix missatge torna en un període posterior;
- **mostra sempre de seguida** els missatges per a tu de l'estació amb qui fas el QSO.

Des de 50 MHz el filtre està apagat per defecte (casella «També des de 50 MHz»). La finestra del banc de proves mostra estadístiques i permet mostrar a mà les línies retingudes (marca **[MAN]**, mai passada a la seqüència automàtica) o fiar-se d'un emissor durant la sessió.

### Com funciona, pas a pas

Un missatge FT8 o FT4 té 77 bits: 29 per al primer indicatiu, 29 per al segon i 19 per a la resta (report, locator, RR73 i tipus de missatge). Qui transmet hi afegeix 14 bits de control i 83 de correcció: 174 en total. El descodificador treballa així:

1. Primer ho prova sense cap ajuda. Si ho aconsegueix, la línia surt sense sigla.
2. Si no, suposa una part del missatge, per exemple els dos indicatius, com si l'hagués rebuda perfectament, i busca només la resta.
3. Comprova el resultat: ha de concordar amb el senyal i amb els 14 bits de control. Si no, no surt res. El control es pot equivocar: per atzar passa un intent de cada 16.384, i els intents són molts. D'aquí vénen les línies falses.
4. Si la comprovació passa, la línia surt amb la sigla de l'ajuda feta servir.

| AP | Bits suposats | Bits per llegir |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | cap: només comprova si aquell missatge hi és |

Segons els autors de WSJT-X, l'AP fa guanyar fins a 4 dB, amb alguna descodificació falsa més. **a7** i **a8** treballen d'una altra manera: comparen el senyal amb una llista de missatges complets i es queden el més semblant.

### Quines ajudes prova en cada moment del QSO

Depèn del missatge que has triat (Tx1…Tx6), perquè així el descodificador sap quina resposta pots esperar:

| Missatge triat | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 i a6 necessiten l'indicatiu del DX a la seva casella. a7, a8 i a9 tenen regles pròpies, a la taula de les sigles.

### Quan l'AP no pot ajudar

- **Casella del DX buida o equivocada.** Buida: a3…a6 no es proven. Equivocada: el descodificador busca l'estació que no és, i una línia falsa portaria justament aquell indicatiu. Neteja la casella en acabar el QSO.
- **Lluny de la teva freqüència.** a3…a6 es busquen només a prop de la teva freqüència RX (en FT8 també TX): si el DX s'ha mogut, mou-te també.
- **Activa AP desactivat**, o indicatius compostos: amb el descodificador de WSJT-X algunes ajudes no es proven.

### Com jutjar una línia AP

Mira la part **llegida**, no la suposada: a «IC8TEM K1ABC R-15 a3» el descodificador només ha llegit «R-15». Refia-te'n si l'estació ja hi era, amb freqüència i DT semblants, i si el missatge és el que esperes en aquell punt del QSO. Dubta d'un indicatiu mai sentit, d'un locator que no lliga amb el país o d'un DT estrany. En cas de dubte espera un altre període: un missatge de veritat normalment es repeteix, un de fals gairebé mai.

### Què vol dir cada sigla

La sigla diu **què ha donat per conegut el descodificador**: aquella part del missatge no l'ha llegida del senyal, l'ha suposada. La resta (els «???») sí que l'ha llegida. Com més parts dona per conegudes, més senyals febles surten, però més fàcil és que la línia sigui errònia.

A l'FT8 treballen dos descodificadors: el **multifil** (per defecte, ve de JTDX) i el de **WSJT-X** (amb el multifil apagat). Busquen les mateixes coses, amb alguna diferència escrita a la taula. Als exemples tu ets IC8TEM i a la casella DX Call hi ha K1ABC (locator FN42).

| Sigla | Què dona per conegut | Quan apareix | Quant te'n pots fiar, exemple |
|---|---|---|---|
| **a1** | «CQ ??? ???»: només que és un CQ (en concursos «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | quan crides CQ o no ets en QSO, i després del teu 73; amb el multifil també quan crides un DX o li envies el report | bastant: indicatiu i locator es llegeixen del senyal; comprova un indicatiu que no has sentit mai. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: el teu indicatiu al principi | amb el multifil només els 2 minuts després d'una transmissió teva; amb WSJT-X quan crides CQ, crides un DX, envies el report o el 73 | bastant: algú et crida, però l'indicatiu d'aquella estació es llegeix d'un senyal feble: comprova'l. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: el teu indicatiu i el del DX | durant el QSO, amb un indicatiu normal (sense `/` estranyes) a la casella DX Call, només prop de la teva freqüència RX o TX: dins de 5 Hz en HF, 15 Hz a 6 i 4 m, 50 Hz des de 144 MHz (amb WSJT-X sempre 50 Hz) | bona: només queda per llegir el report, la R o el locator. `IC8TEM K1ABC R-15 a3` |
| **a4** | tot el missatge «IC8TEM K1ABC RRR» | després d'enviar la R i report (Tx3) o RRR/RR73 (Tx4), a la mateixa distància de la RX o TX que a3 | el descodificador només comprova que aquell missatge hi sigui: normalment és correcta, però en un senyal feblíssim pot ser falsa. `IC8TEM K1ABC RRR a4` |
| **a5** | tot el missatge «IC8TEM K1ABC 73» | com a4 | com a4. `IC8TEM K1ABC 73 a5` |
| **a6** | tot el missatge «IC8TEM K1ABC RR73» | com a4 | com a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | els dos indicatius d'una línia descodificada 30 s abans (mateix període, parell o senar), a la mateixa freqüència i amb el mateix DT. El descodificador prova totes les continuacions possibles (report, R i report, RRR, RR73, 73, locator) i es queda la més clara; si la línia d'abans era un CQ només prova el mateix CQ. Val per a totes les estacions, no només per al teu QSO | només FT8. Normalment de la fase tardana (descodificador MSHV), com a «a7 (L)», fins i tot amb AP apagat; al descodificador principal només amb el multifil apagat, amb AP encès i fora de Fox/Hound | mitjana: si l'estació ha parat o ha canviat de freqüència, pot ser un «fantasma» de la línia d'abans. Per al filtre a priori una a7 no confirma una altra a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | una llista de missatges complets entre tu i el DX: «IC8TEM K1ABC» sol o amb report (de −30 a +30), R i report, RRR, RR73, 73 o locator, i «CQ K1ABC FN42» | només FT8, només a la teva freqüència RX (±5 Hz), amb indicatiu **i** locator del DX a les caselles, AP encès, fora de Fox/Hound, i només si en aquell període no ha sortit cap línia a menys de 3 Hz de la teva freqüència RX | el descodificador tria el missatge de la llista més semblant al senyal. Serveix per tancar un QSO difícil; amb el «?» és poc segura. `IC8TEM K1ABC R-18 a8` |
| **a9** | les altres ajudes del multifil: el CQ del DX que segueixes, amb el seu locator («CQ K1ABC FN42»), els RR73 i 73 d'aquest DX cap a qualsevol («??? K1ABC RR73»), també amb un indicatiu compost; els missatges del teu QSO esperats prop de la teva freqüència RX; les ajudes en Hound. També les línies de la descodificació de banda ampla (MSHV) amb un tipus d'AP de 9 o més | FT8, descodificador multifil | la menys segura: comprova-la sempre abans de respondre. `W1XYZ K1ABC RR73 a9` |
| **aN d** | com aN (per exemple «a3 d»): línia recuperada amb la deriva i trobada amb aquella ajuda a priori | FT8, recuperació de la deriva (des de 144 MHz), amb AP activat | com la sigla aN; el filtre a priori la reté com les altres línies AP. `IC8TEM K1ABC -15 a3 d` |

A Q65 la sigla comença per **q**:

| Sigla | Què dona per conegut | Quant te'n pots fiar, exemple |
|---|---|---|
| **q0** | res: descodificació normal, no a priori | com una línia sense sigla. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | com a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | com a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», o bé una llista de missatges complets entre tu i el DX, com a8 | com a3 o a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», després d'enviar la R i report | com a4 (rara) |
| **q5** | la llista de q3, buscant també la deriva del senyal | com a8 (rara) |

La xifra després de la sigla Q65 compta els períodes sumats amb la mitjana («q32» = q3 en 2 períodes). El «#» final vol dir que l'estació (en mode pile-up Q65) indica que ha copiat l'última transmissió del seu corresponsal. El filtre a priori tracta q1…q5 com a1…a9; q0 no.

Altres signes a la mateixa columna:

- **?** després del missatge, text gris: descodificació AP de qualitat baixa o senyal al límit en FT8 i FT4 (en FT4 el motor sensible està sempre activat des de la 1.19.0). Una a8 el porta quan la semblança amb el missatge triat és escassa. Una a7 no el porta mai.
- **(L)**: la línia ve de la fase tardana; pot seguir una sigla («a7 (L)»). Tota sola no és una ajuda a priori.
- **d**: línia recuperada amb la deriva (mira «Deriva (des de 144 MHz)»). Si s'ha trobat amb una ajuda a priori, la sigla va abans de la «d» («a3 d», mira la taula) i el filtre a priori la reté com les altres línies AP.

En els altres modes: **FT4** només té a1, a2, a3 i a6 (a3 i a6 només a menys de 50 Hz de la teva freqüència RX, sense AP en Fox/Hound); **FST4** té a1, a2, a3 i a6; **JT65** amb AP té «aN», amb una xifra més si fa servir la mitjana. En Hound i en els concursos el contingut d'a1…a6 canvia una mica (per exemple a1 = «CQ TEST ???»), i en Hound el multifil marca a9 gran part de les seves descodificacions AP.

## Soroll i interferències

- **NB2** (FT8, «amb i sense»): una passada amb el noise blanker i una sense.
- **AGC −60 dB**: si la ràdio no permet canviar l'AGC per CAT, hi ha una atenuació RX per programari ajustable per banda.

# Colors, notificacions i filtres

## Colors de les línies

Els colors segueixen JTDX: **el color s'aplica sempre a tota la línia**.

- El **text** diu el tipus de missatge: CQ en negre, missatges per a tu en vermell i negreta, línies del teu DX amb altres en gris.
- El **fons** diu què és nou: DXCC, quadrícula, prefix, indicatiu, també «a la banda» o «al grup de bandes».
- **Ja treballats**: ratllats.
- Els colors es fan servir a totes les línies, també als informes, RRR i RR73.

L'ordre de prioritat i els colors es canvien a **Configuració › Colors**, per a totes les bandes o per grups (HF, VHF, UHF, Up).

### Tema fosc: línies grises i línies en negreta

En els temes foscos el text normal és gairebé blanc, per això el gris i la negreta es noten més que amb el tema clar. No són errors: diuen què és la línia.

- **Gris** (color «altres missatges estàndard», #9eb3a9 per defecte en el tema fosc, es canvia a Configuració › Notificacions):
  - **el teu DX** (l'indicatiu del camp DX) està en QSO amb una altra estació: les seves línies passen a gris, així veus que està ocupat i que no cal clicar-les;
  - amb **«acoloreix cada línia»** activat, totes les línies de QSO entre altres (reports, R-xx, RR73) que no són CQ o 73;
  - les **descodificacions dubtoses** (a priori amb «?»), en el color «dubtós».
- **Negreta**:
  - els missatges **per a tu** (el teu indicatiu primer), en el color «el meu indicatiu» (verd clar en el tema fosc, vermell fosc en el clar), com a JTDX;
  - les línies que porten una **novetat** (DXCC, quadrícula, prefix o indicatiu nous): tota la línia pren el fons del color de la novetat.

Les línies CQ i 73 tenen el color de text «CQ» (gairebé blanc en el tema fosc, negre en el clar) i el fons de la novetat, si n'hi ha.


## Treballat per grup de bandes

A la targeta Filtres, **«Treballat = tot el grup de bandes»**: un indicatiu treballat en una banda del grup (HF 1,8–28 MHz, o des de 50 MHz) compta com a treballat a totes. Des de 50 MHz un DXCC o una quadrícula nous a la banda continuen per treballar.

## Notificacions

**Configuració › Notificacions** té els quatre elements de JTDX: altres missatges estàndard, RR73/73, text i fons invertits, i les **marques** (vermell/blau, amaga el caràcter AP). Els **avisos sonors** estan apagats per decisió.

## Filtres

- **Eines › Filtres: DXCC, quadrícules, continents…**: continents com a botons, DXCC i quadrícules per mostrar o amagar, «només nous», i el botó **amaga el meu continent** (pres del teu indicatiu, com a JTDX). Les línies filtrades es queden a ALL.TXT; **les línies per a tu passen sempre**.
- **Filtres de missatges** (com a JTDX): amaga el text lliure, els missatges de concurs i de telemetria.
- **Només estacions LoTW** i **Amaga les estacions que no usen LoTW**.
- **Filtres UDP** (desactivats per defecte): només els CQ i els missatges per a tu van a JTAlert, GridTracker i similars, mai les descodificacions dubtoses. Des de la 1.19.0 les línies amagades pels altres filtres s'envien igualment.
- **Bypass** (capçalera de l'Activitat de banda): ho mostra tot durant un moment; mai no està actiu alhora que Filtres i CQ/73.
- **Highlight callsigns, grids and countries** (ressalta indicatius, quadrícules i països) com a JTDX: les línies que busques en majúscules cursives del teu color, sense amagar res.
- Qui et crida és sempre **vermell** (fons vermell, text negre) a totes les vistes.
- **☰ › Descodificar › Lines to show › Hide partially transmitted messages** (línies per mostrar › amaga els missatges transmesos a mitges; des de la 1.11.0, com a JTDX): si canvies de missatge en els 2 segons següents a l'inici de la transmissió, la línia del missatge enviat a mitges se substitueix per la nova.

# Fer un QSO

## Doble clic i primer missatge

Un **doble clic** en una descodificació prepara el QSO. Pots triar començar amb **Tx1** (indicatius i locator) o directament amb el **report** (Tx2). Amb un **clic dret** en una línia tries «Crida amb el locator (Tx1)» o «Crida amb el report (Tx2)» només per a aquest QSO.

Amb indicatius compostos o no estàndard Tx1 és obligatori. En Fox/Hound decideix el doble clic; amb Multi Answer activat, el doble clic posa l'estació a la cua.

## Seqüència automàtica

- Funciona com a WSJT-X, més la regla de JTDX: si l'estació cridada no respon i respon una estació cridada els darrers 2 minuts, la seqüència automàtica **la segueix** (línies `W2` al registre). No val sota Multi Answer per slots.
- La TX no s'engega si és massa tard: en FT8 dins de 4,5 s de l'inici del període, en FT4 dins de 1,8 s. Més enllà, el missatge truncat ja no es podria descodificar.
- El QSO es registra com a WSJT-X. Amb Multi Answer el mateix indicatiu no es registra dues vegades en 10 minuts.
- **TX CQ**: la freqüència del CQ del costat només es pot escriure amb **TX CQ** activat. Amb un indicatiu compost fora de la llista curta **TX CQ** està en gris; des de la 1.11.0 es posa gris de seguida, també quan tanques la Configuració o canvies de subperfil.

## Buscats i DXpeditions

**Accessoris › FT8/FT4 › Llistes de buscats (W&P) i DXpedition…**: indicatius, prefixos (amb `*`), entitats DXCC i locators. Les línies que hi coincideixen prenen el seu color. Quan registres un QSO amb una estació buscada, surt sola de la llista. Fox, Hound, SuperFox i SuperHound es trien a **☰ › Automation › DXpedition (Fox/Hound)** (també a *Descodificar › Mode*); un botó vermell mostra l'estat. En sortir de l'FT8, Fox i Hound s'apaguen juntament amb Activa TX.

# Multi Answer

**Multi Answer** (del MSHV de LZ2HV) respon a diverses estacions: l'una darrere l'altra, o juntes en **slots simultanis** com el Fox de WSJT-X. Activa'l amb **Accessoris › FT8/FT4 › Multi Answer** o **☰ › Automation › Multi Answer**; les opcions són a **Opcions de Multi Answer…**. Des de la 1.19.0 sempre està apagat en arrencar NBMODES: cal activar-lo cada vegada.

## La cua

Les estacions que et criden entren en una cua, ordenada així:

1. les estacions amb **«Respon ara»** (clic dret en una línia);
2. les estacions **a mig QSO** (ja t'han enviat R+report o RRR);
3. després segons la teva tria: novetats (DXCC, quadrícula), la més llunyana, la més forta o l'ordre d'arribada.

Les estacions ja treballades se salten. Doble clic en una línia = posar-la a la cua; Ctrl+clic = treure-la. Si cliques una estació que no et cridava, el QSO comença des de Tx1.

## Slots simultanis i missatges compostos

- Amb diversos slots, els senyals se sumen a 60 Hz de distància, com el Fox. Dues estacions reben resposta juntes amb el missatge compost **SMSG** («C1 RR73; C2 <JO> report»), només amb indicatius estàndard.
- Els indicatius compostos o no estàndard s'envien entre **< >** com fa WSJT-X.
- Amb menys QSO que slots, un **slot lliure crida CQ** (com a MSHV).
- Les marques dels slots i de la cua es veuen a l'espectre.

## Límits i desbloqueig

Sense desbloqueig, diversos slots només es permeten en HF a més de 4 kHz de les freqüències estàndard. En VHF (≥ 50 MHz), prop de les freqüències estàndard i amb FT8 Activity hi ha **1 slot**. La casella **Desbloqueja** (com a MSHV-IC8TEM) treu aquests límits: fes-la servir amb criteri.

## Fase tardana i Multi Answer

- Una crida trobada per la fase tardana dins de 3 s, amb la cua buida, rep resposta de seguida en el mateix període.
- Les descodificacions lentes de períodes passats **van sempre a la cua** per al període següent.
- Multi Answer només s'atura amb Atura TX, el vigilant o un error. Cada tria és al registre (línies `MULTI ANSWER`).

# Caça W&P+

La **Caça W&P+** (dels derivats de WSJT-Z) busca estacions interessants i les crida tota sola. Activa-la amb el botó **Caça W&P+** de la targeta QSO (també a **☰ › Automation**); el botó ⚙ obre les opcions.

- **Cua prioritària**: Ctrl+doble clic en una línia (▶ n al final de la línia).
- **Tria de la següent**: DXCC, quadrícula o banda nous, amb SNR, LoTW, continent («fora del meu continent») o «la més llunyana»; primer les que et senten a PSK Reporter (📶).
- **Pounce**: fins a 8 crides a una estació, després passa a una altra; mai dues vegades la mateixa estació a la banda.
- **Auto CQ**, **Auto Answer** (qui respon el teu CQ va just després de la cua), alternança, límit de QSO, escolta sense TX, RR73 ràpid, aturada per inactivitat.

La Caça i Multi Answer **no funcionen junts**: activar-ne un apaga l'altre. FT8 Activity també apaga la Caça. Cada tria és al registre (línies `CACCIA`).

# FT8 Activity del dimecres

Per a la vetllada de **ft8activity.it**: **Accessoris › FT8/FT4 › FT8 Activity del dimecres**.

- En activar-la, tria l'**hora d'inici de la vetllada**: els QSO anteriors no compten com a ja treballats. El log no es modifica.
- Un sol slot, sense SMSG. El marcador compta QSO, multiplicadors (quadrícules de 4 caràcters) i puntuació.
- En activar-la NBMODES comprova **CALL3.TXT** i engega totes les actualitzacions (LoTW, CALL3, locators que falten des de G7VRD) amb un resum.
- **Dia i hora** (*Opcions de FT8 Activity…*): sempre es recomana **dimecres 17:00–21:00 UTC**, que també és el valor per defecte; es poden triar altres dies i hores, sempre en UTC. Si està activada en engegar però avui no és el dia triat, queda apagada aquell dia i torna sola la vegada següent.
- **Extracte ADIF per enviar**: a l'hora de final apareix el resum de la vetllada amb la pregunta «Vols l'extracte ADIF del registre per enviar?»; la mateixa pregunta és una casella a la finestra de tancament del programa. Si respons que sí, tries on desar-lo (`FT8Activity_<date>_<call>.adi`) i el fitxer s'obre. Amb «Atura FT8 Activity tota sola a l'hora de final» també s'atura el marcador.
- **Locator del QSO**: amb l'activitat activada, el locator registrat surt de la comparació de les fonts, en aquest ordre: descodificacions, xat ON4KST (si hi estàs connectat), PSK Reporter, cluster DM4X. Una font inferior només pot afinar el locator de 6 caràcters dins del mateix quadrat. La comparació és al registre detallat (línies «FT8 Activity, locatore»).

# Meteor scatter

## MSK144

- **Període T/R per banda**: 30 s a 2 m, 15 s a 6 i 4 m (ajustable). Els missatges curts **Sh** estan apagats per defecte. **F Tol** és al màxim per defecte (500 Hz).
- **Tots els pings**: cada ping amb el seu propi SNR, com a MSHV.
- **Descodificadors MSK144** (*Descodificar › Descodificadors MSK144*): **Automàtic** (per defecte) fa servir sempre WSJT-X i MSHV junts, també als PC lents; també pots triar WSJT-X + MSHV, només WSJT-X o només MSHV. Amb tots dos, les línies es marquen **(W)**, **(M)** o **(WM)** si tots dos les troben. Els dB de MSHV es converteixen a l'escala de WSJT-X.
- **Fitxers WAV**: amb «Desa les descodificades», un WAV curt per cada ping descodificat (0,5 s abans i 1,5 s després), no el període sencer.
- **ZAP i NB2**: treuen les portadores fixes i els impulsos curts sense tocar els pings.
- En els modes MS l'**AGC ha d'estar apagat**: NBMODES ho demana amb una finestra i l'apaga per CAT quan pot.

## Pantalla MS

En els modes meteor scatter s'obre la **pantalla MS** (en lloc del Gràfic ràpid de WSJT-X):

- ampliació del ping i període sencer amb cascada i corba de potència;
- línies vermelles a les descodificacions i **llista de tots els pings del període**, també els no descodificats (línia grisa amb «—»): **doble clic** en un ping no descodificat = descodificar-lo, clic dret = finestra estreta o doble;
- sota la llista l'**estadística de la sessió**: períodes amb pings, pings trobats i descodificats (%), línies, durada mitjana i màxima, millor senyal;
- **clic esquerre** en un ping = descodificació estreta, **clic dret** = descodificació més ampla, sempre a la profunditat màxima;
- casella **Auto (xarxa neuronal)**: una petita xarxa reconeix meteors, avions, guspires i portadores i tria tota sola les zones per tornar a descodificar, amb una fracció de la CPU.

Des de la 1.11.0 la finestra de la pantalla MS és un terç més petita, amb la mateixa mida de text.

## FSK441, JTMS, ISCAT, JT6M, FSK315 i MSKMS

Aquests modes fan servir els **descodificadors i generadors de MSHV** dins de NBMODES, en recepció i en transmissió. El mode es tria a la pantalla MS. Les línies van a l'Activitat de banda i a ALL.TXT amb el nom del mode. El descodificador de MSHV ja mostra tots els pings.

## Punts calents

A les línies dels modes MS apareixen els **angles dels punts calents** A i B (azimut directe ± δ, taula AMS), com a MSHV.

## Macros com a MSHV

Les macros Tx1–Tx7 com a MSHV (també per a MSK144, FT8, FT4, Q65 i JT65) són a la pestanya **Macros de TX** de la Configuració; **☰ › Eines › MS macros (as MSHV)…** (macros MS com a MSHV) l'obre. Les macros per defecte donen els mateixos missatges que abans.

# EME

- **Q65 Pile-up** (*Descodificar › Q65 Pile-up (DXpedition EME)*): llista dels que criden a la targeta Q65, clic = cridar, # = t'ha copiat, FTOL múltiple.
- **Finestra EME…** (*Accessoris › EME*): taula de spots VHF+ amb azimut i elevació de la Lluna per a tu i per al DX, Dgrd i la marca ✓ quan la Lluna és visible per a tots dos. Doble clic = indicatiu DX.
- **Obre el xat EME (emechat.com)**: s'obre al navegador extern (Edge). Si Edge o WebView2 donen problemes, fes servir **Repara Edge / WebView2…**.
- **Temperatures de soroll EME…**: la temperatura de soroll del receptor per banda, que s'usa en el càlcul del Dgrd.

# VHF: tropo, avions, xat i rotor

## Aircraft scatter

**Accessoris › Aircraft scatter**: des de 144 MHz, amb el locator del DX, NBMODES llegeix les posicions dels avions (adsb.fi, OpenSky com a reserva) i t'avisa quan un avió travessa el volum comú. La finestra mostra avió, altitud (FL i metres), inici i durada de la finestra i el Doppler. Les opcions exclouen els avions sota el teu horitzó i els que tenen un angle d'arribada massa alt; pots enviar les finestres al DX per KST. La finestra **☰ › Eines › Aircraft data (exchange with the services)…** (dades d'avions, intercanvi amb els serveis) mostra cada intercanvi amb adsb.fi, VHF e Superiori i OpenSky.

## Xat KST

**Accessoris › Chat & Cluster › Xat KST…**: client ON4KST en tres panells (missatges, estacions, escriptura), amb distància i azimut de cada estació, un punt d'avió (lila = ara, vermell = dins de 3 minuts) i un quadrat verd si l'estació està confirmada a PSK Reporter. La contrasenya es queda només al magatzem de credencials de Windows. A 160/80 m fa servir la sala Low Band.

## DX cluster

**Accessoris › Chat & Cluster › DX cluster…**: finestra amb filtres de banda i mode; clic = QSY i indicatiu DX, doble clic = cridar. Des del clic dret en una descodificació pots enviar un spot al cluster o a DXSummit (sempre amb confirmació). La finestra **Telnet cluster** mostra el text del servidor.

**Cluster DM4X** (dm4x.ddns.net:8500, spots de PSK Reporter): es connecta sol quan el subratllat de PSK Reporter està activat, amb el teu indicatiu i «-7». Qui et fa un spot queda subratllat en groc de seguida, durant 30 minuts; el locator de 6 caràcters declarat per qui fa l'spot corregeix CALL3.TXT. La connexió s'espera fins a 60 s, i els nous intents es fan a partir de 60 s.

## Qui em sent i avís tropo/Es

- **Accessoris › Finestres › Qui em sent (PSK Reporter)…**: país, estacions, distància, SNR i azimut de la darrera mitja hora.
- **Avís tropo/Es**: si les teves descodificacions mostren distàncies de més de 800 km a 2 m o de més de 1500 km a 6 m, NBMODES t'avisa amb la direcció i les estacions. Només fa servir les teves descodificacions, sense xarxa.

## Rotor

**Eines › Rotor (rotctld)…**: amb el servidor rotctld de Hamlib, un doble clic en una descodificació gira l'antena cap al DX; un avís indica quan el DX és fora del lòbul. Per a l'aircraft scatter també hi ha PstRotator per UDP (port 12040). **☰ › Eines › Station (rotator, power, SWR)…** (estació: rotor, potència, ROE) reuneix el rotor (girar, aturar, cap al DX, camí llarg) i el mesurador de potència de la ràdio en una sola finestra. En els modes meteor scatter el rotor pot apuntar als punts calents A/B.

# Satèl·lits i crossband

**Eines › Crossband RX/TX (satèl·lits, split)...** serveix per rebre i transmetre en bandes diferents:

- **QO-100** (FT8/FT4, no inversor);
- **RS-44** (inversor: la pujada va en LSB);
- **160 m Àsia** (split 1840/1908 kHz);
- un **parell personalitzat**.

Com funciona:

1. Cal **Operació Split «Equip» o «Falseja-ho»**: RX i TX van a la ràdio per separat.
2. Els oscil·ladors dels transverters, convertidors o LNB van a **Configuració › Freqüències**: desplaçament RX a la banda de baixada, desplaçament TX a la banda de pujada.
3. El parell només és actiu quan el dial RX és prop de la seva freqüència. Sota la freqüència apareix «⇄ TX … MHz» (taronja si la TX seria rebutjada).
4. **La transmissió mai no és automàtica** i es rebutja si la ràdio no és a la freqüència TX calculada o la pujada és fora del transponedor.
5. El QSO es registra com ho vol LoTW: pujada a FREQ/BAND, baixada a FREQ_RX/BAND_RX, PROP_MODE SAT i SAT_NAME.

La **correcció RX** compensa la deriva del LNB de QO-100: ajusta-la fins que la balisa caigui on ha de caure.

# SDR i escolta de banda ampla

## Fonts SDR

**Fitxer › Font de recepció SDR…** connecta un SDR en lloc (o al costat) de l'àudio de la ràdio:

- **SDRplay** (RSP1 i família) amb l'API de SDRplay instal·lada a part;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** per a HDSDR, inclosa la sortida I/Q de l'IC-7610 amb la DLL d'Icom; la DLL ha de tenir la mateixa arquitectura que NBMODES (DLL de 64 bits amb la versió x64, de 32 bits amb la versió x86);
- **KiwiSDR** (I/Q o àudio) per xarxa, només recepció;
- **SpyServer** (Airspy, HF+, RTL-SDR) per xarxa, només recepció;
- **RTL-SDR per xarxa (rtl_tcp)**: adreça i opcions al camp «Fitxer o DLL», per exemple `192.168.1.20:1234 gain=30 ppm=-2`; buit = 127.0.0.1:1234;
- **SDRangel** per l'API REST.

Els SDR que NBMODES no controla directament es controlen amb SDRangel.

### Escolta doble

Des del mateix flux I/Q NBMODES pot escoltar **dues freqüències alhora** (per exemple MSK144 a 144,360 i FSK441 a 144,370), amb dos descodificadors i dues pantalles MS. Continua havent-hi una sola transmissió, des de la ràdio.

## Escolta de banda ampla HF

**Eines › Escolta de banda ampla HF (SDR)…** descodifica molts canals alhora per trobar on treballen les DXpeditions:

- escriu les freqüències separades per comes, també amb el mode (`14.074, 14.080 FT4, 14.090 FT8+FT4`), o fes servir **Omple** per a un canal cada 2,8 kHz a tot el segment digital;
- els modes poden ser FT8, FT4, FT2 o mixtos (FT8+FT4, FT8+FT4+FT2);
- la pestanya **DX sentits** destaca els DXCC nous; els spots al cluster o a DXSummit sempre demanen confirmació; PSK Reporter és opcional i està apagat;
- la pestanya **DX alerts** (avisos DX) té una fila per cada DX per cridar, amb les bandes i els modes on se sent;
- una petita xarxa neuronal mira l'espectre de cada canal i dona prioritat als que tenen senyal.

**Quants canals?** En un PC antic (2 nuclis, 4 GB): com a molt uns **8 canals FT8 o FT4, o 4 FT2, o 4 FT8+FT4**. En un PC recent: fins a 20 canals FT8 o FT4. Si el PC no hi arriba, la línia d'estat diu «N períodes saltats».

# Log i serveis de xarxa

- **Log ADIF**: com a WSJT-X. «Ja treballat» es llegeix directament del log ADIF.
- **QRZ Logbook i Club Log**: *Fitxer › Log › Pujada del registre (QRZ, Club Log)*. Al final del QSO es puja; les credencials es queden al magatzem; si una pujada falla, queda en cua.
- **Opcions de JTDX** (apagades per defecte): distància al comentari del QSO, doble clic que copia l'indicatiu, DX Call i Grid buits en sortir.
- **Horari de bandes FT8**: una taula de 24 hores UTC amb la banda de cada hora; el canvi mai no passa durant la TX o un QSO.
- **CALL3.TXT i LoTW**: *Fitxer › Llistes i bases de dades* actualitza CALL3.TXT i la llista LoTW, també cada dia, i omple els locators que falten des de G7VRD. El CALL3.TXT instal·lat amb el programa ja conté els locators fixos dels logs d'IC8TEM (bloc `// [NBMODES-FISSI]`), vhf.csv i el call3 de JTDX; a la primera engegada d'una versió nova el teu CALL3.TXT es reescriu una sola vegada (l'anterior es queda a CALL3.bak). Les teves entrades manuals es queden per sobre de tot. Des de la 1.11.0 CALL3.TXT es llegeix en una fracció de segon; els locators apresos s'escriuen com a màxim un cop per hora i en tancar, i mentre la llista es torna a llegir la barra d'estat mostra «Preparing the callsign list…» (s'està preparant la llista d'indicatius…).
- **Locators canviats**: quan una estació transmet un locator diferent del de CALL3 durant almenys 3 períodes en 2 minuts diferents, NBMODES l'actualitza. Una petita xarxa aprèn dels resultats reals i només pot tornar-se més estricta.

# Eines de control

## Registre detallat

Cada versió de prova escriu el registre detallat `NBMODES-verbose.log` a la carpeta de dades (`%LOCALAPPDATA%\NBMODES-IC8TEM`), amb les hores en **UTC**. Conté les característiques del PC, cada descodificació, cada tria de la seqüència automàtica, de Multi Answer, de la Caça i de la fase tardana, cada opció canviada (abans → després) i les mesures de recursos. És el primer que cal enviar quan alguna cosa va malament.

Les línies antigues van a la carpeta `verbose-archive`, un fitxer per dia; des de la 1.11.0 els fitxers més antics que **Conserva a l'arxiu** (30 dies per defecte) s'esborren sols. El fitxer actual no s'esborra mai.

## Informar d'un problema

**Ajuda › Informa d'un problema…** prepara un zip amb el registre detallat, ALL.TXT i captures de pantalla, per enviar a IC8TEM.

## Quan NBMODES no respon

Des de la 1.11.0 NBMODES vigila la seva pròpia finestra. Si es queda congelat **60 segons** (més temps just després d'engegar, amb una finestra de diàleg oberta o durant operacions llargues), prepara sol el paquet de suport i el desa a l'**Escriptori** (o a Documents), i després obre la finestra **«NBMODES is not responding»** (NBMODES no respon) amb el lloc on ha posat el paquet, per enviar a IC8TEM amb unes paraules sobre el que estaves fent. Tria **Wait** (espera; si NBMODES es recupera, la finestra desapareix sola) o **Tanca** (NBMODES es tanca de seguida). NBMODES no es tanca mai sol.

## Recursos

**Ajuda › Recursos (RAM i CPU)…** mostra RAM i CPU de cada procés en percentatge del PC. Per sobre del 30 % (mitjana de 60 s) salta un avís. Les mateixes mesures són al registre (línies `RISORSE`) cada 5 minuts.

## Actualitzacions automàtiques

**Ajuda › Actualitzacions automàtiques…** (només a Windows): NBMODES consulta GitHub uns 90 segons després de **cada engegada** i després, mentre continua obert, **cada 24 hores**; si GitHub no respon, ho torna a provar al cap d'una hora. **Comprova ara** funciona sempre. Només mira les versions oficials. Baixa la versió nova tot sol, la comprova (SHA-256) i pregunta «**Install now?**» (Instal·lar ara?). Amb **Install now** (instal·la ara) NBMODES es tanca i es reinicia **de seguida** amb la mateixa ràdio, si l'estació està en repòs. Si estàs transmetent, si Activa TX està activat o si hi ha una altra finestra oberta, un avís et diu què has de fer; si no fas res, l'actualització comença sola després de 2 minuts amb l'estació, el ratolí i el teclat quiets; amb **Més tard** torna a preguntar a la propera engegada. Abans d'instal·lar guarda una còpia de seguretat i torna a la versió anterior si alguna cosa va malament. La còpia de seguretat (carpeta `.nbm-old`) s'esborra a la primera engegada correcta de la versió nova; si la versió nova no s'engega, reinstal·la l'anterior des de la pàgina de versions. Mai no interromp una transmissió. No cal cap token de GitHub. Des de la 1.9.0 o la 1.10.0 instal·la la versió actual una vegada a mà (mira «Com passar a la 1.11.0»). L'opció es diu **Check, download and verify by itself, then ask before installing** (comprova, baixa i verifica tot sol, i després pregunta abans d'instal·lar; activada per defecte).

## Fitxers desats

«Elimina els arxius desats després de 30 dies» i «Conserva els fitxers WAV desats» esborren només els fitxers amb els noms que els dona el programa, mai altres fitxers de la carpeta. Des de la 1.19.0 els WAV desats ocupen com a màxim 5 GB, o la mida que triïs a *Fitxer › Guardar › Espai màxim per als WAV desats*.

## Banc de proves dels descodificadors FT8

**Visualitza › Banc de proves dels descodificadors FT8…** mostra, per a cada període FT8, d'on ve cada descodificació:

| Columna | Significat |
|---|---|
| Data i hora UTC, banda, MHz, mode | el període |
| Descodificador | *beta8* (descodificador d'un fil) o *multifil* |
| Total | totes les línies del període |
| b8 passada 1, 2, 3 i total b8 | les tres passades del descodificador FT8 de WSJT-X 3.3.0-beta8 |
| SD | el descodificador SD del descodificador multifil |
| BP+OSD | el LDPC normal del descodificador multifil |
| FT8S | el descodificador FT8S del descodificador multifil |
| Altres | recuperació de la deriva, NB2, a7, a8 |

Les passades beta8 només existeixen amb el descodificador d'un fil; SD, BP+OSD i FT8S només amb el multifil. Els totals són al peu de la finestra. Les mateixes dades van al fitxer **NBMODES-decoder-benchmark.csv** (al costat d'ALL.TXT, s'obre amb Excel o LibreOffice) i al registre detallat (línies `BENCHMARK DECODER`). Les descodificacions de la fase tardana no es compten aquí: tenen les seves pròpies línies `FASE TARDIVA`.

## JTDX en paral·lel

**Eines › Proves i comparacions › JTDX en paral·lel (comparació)**: obre JTDX sense CAT ni PTT sobre el mateix àudio i compara les descodificacions període a període. En tancar, tot torna com era.

# Problemes freqüents

| Símptoma | Què cal comprovar |
|---|---|
| Cap descodificació | Targeta Estat: hi ha àudio? Rellotge vermell? (diferència NTP de més de 0,5 s) |
| Descodificacions tardanes, períodes perduts | *Descodificar › Potència del PC*: deixa la reducció de candidats en Automàtica; tanca altres programes; mira les línies `NBM decode load level` |
| «CAT: falten respostes» | Un altre programa fa servir el mateix port CAT: connecta'l al servidor rigctld de NBMODES |
| La TX no s'engega | Vigilant esgotat? Massa tard en el període (més de 4,5 s en FT8)? Crossband actiu sense split? |
| Banda rebutjada per la ràdio | La ràdio no té aquesta banda: tria una altra freqüència o un transverter |
| Línies AP que arriben tard | És el filtre a priori: espera la confirmació o abaixa el llindar al banc de proves |
| La finestra no cap a la pantalla | *Visualitza › Disposició de la finestra principal › Automàtica* i, per sota de 1600×900, *Pantalla petita*; o la vista compacta o JTDX |
| No arriben les actualitzacions (1.9.0 o 1.10.0) | Instal·la la 1.19.0 una vegada a mà amb l'instal·lador x64 o x86 de GitHub |
| Un segon NBMODES no pot transmetre («només escolta») | Un altre NBMODES controla la mateixa ràdio: tanca'l i reinicia aquest |
| La ràdio no respon, requadre vermell després de 45 s | Desconnecta el cable USB de la ràdio uns segons (o apaga i engega la ràdio): NBMODES es torna a connectar sol |
| El programa es tanca o es bloqueja | Si es congela 60 s, la finestra «NBMODES is not responding» (NBMODES no respon) prepara un zip a l'Escriptori: envia'l a IC8TEM. Si no, *Ajuda › Informa d'un problema…* i envia el zip |

# Dreceres útils

| Tecla | Acció |
|---|---|
| F1 | Guia d'usuari en línia de WSJT-X |
| F2 | Configuració |
| F3 | Dreceres de teclat |
| Ctrl+Maj+M | Menú ☰ (totes les vistes) |
| Esc | Atura TX |
| Alt+F1…F6 | Activa TX i envia Tx1…Tx6 |
| Ctrl+Maj+P | Vista compacta |

La llista completa és a **Ajuda › Dreceres de teclat** i **Ajuda › Ordres especials del ratolí**.

# Agraïments

NBMODES-IC8TEM és programari lliure (GPL-3.0) d'**IC8TEM**, basat en:

- **WSJT-X** de K1JT, K9AN, G4WJS i l'equip WSJT;
- **JTDX** (colors, filtres, seqüència automàtica, traduccions);
- **MSHV** de LZ2HV (Multi Answer, modes meteor scatter, descodificadors FT8/FT4);
- **WSJT-Z** i els seus derivats (Caça WP+);
- **VU2CPL** (idees per a la base comuna);
- **MadModem** d'IZ6NNH (recuperació de la deriva).

Un agraïment especial als **beta testers**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

i a tots els radioaficionats que proven les versions de prova i envien els seus registres.
