---
title: "NBMODES-IC8TEM — Manual de usuario"
subtitle: "Versión 1.19.0 · enero de 2027"
lang: es
toc-title: "Índice"
---

# Qué es NBMODES

NBMODES-IC8TEM es un programa para los modos digitales de radioaficionado. Está basado en **WSJT-X 3.3.0-beta8** (K1JT y el equipo WSJT) y conserva todos sus modos y decodificadores. Añade funciones tomadas de **JTDX** y **MSHV** (LZ2HV) y otras escritas especialmente para VHF, meteor scatter, EME y DX en HF.

El programa está pensado **también para PC antiguos**: bastan Windows 7, 4 GB de RAM y 2 núcleos. Cada función pesada se adapta a la potencia del PC, y el uso de RAM y CPU se ve en **Ayuda › Recursos (RAM y CPU)…**.

En resumen, respecto a WSJT-X tiene:

- una ventana principal rediseñada, con una columna de mandos a la derecha y disposiciones automáticas para pantallas pequeñas;
- la **fase tardía** FT8/FT4, que relee cada periodo con otros decodificadores y recupera las señales más débiles;
- el **Multi Answer** de MSHV (varios QSO a la vez, mensajes compuestos) y la **Caza W&P+**;
- los modos meteor scatter de MSHV (FSK441, JTMS, ISCAT, JT6M) y una **pantalla MS** para los pings;
- chat KST, DX cluster, aircraft scatter, ventana EME, rotor, avisos de apertura tropo/Es;
- fuentes SDR (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) y **escucha de banda ancha** en HF;
- el **filtro a priori**, que retiene las decodificaciones AP dudosas hasta que se confirman;
- actualizaciones automáticas con confirmación, un registro detallado y un botón para informar de problemas.

Este manual también se abre dentro del programa: **Ayuda › Manual de NBMODES…** muestra una ventana con índice cliqueable, búsqueda (Ctrl+F) y el botón **Abrir el PDF** para imprimirlo.

> **Sobre los nombres.** En este manual los mandos se escriben como aparecen en español: *Menú › Submenú › Elemento*. En otro idioma los nombres cambian, pero la posición es la misma. Desde la 1.11.0 hay un solo menú, **☰**, en todas las vistas (también **Ctrl+Mayús+M**): *Archivo › …* significa *☰ › Archivo › …*.

# Novedades de la 1.19.0

## Decodificación

- **MSK144:** el decodificador de MSHV trabaja ahora también en MSK144, junto al de WSJT-X. Además: ayuda con los dos indicativos conocidos (marca «a2»), búsqueda de la señal débil que hay debajo de la fuerte y corrección de errores más profunda. Todo se añade a lo que ya se decodificaba.
- **FSK441:** una línea «(N)» entera con los dos indicativos correctos hace avanzar el QSO. Las líneas sin nada reconocible salen en gris. **No leídos: N** guarda los últimos 20 pings que no se leyeron: con un clic se vuelve a intentar.
- **FT8, más señales débiles:** más pasadas en la fase tardía, las más pesadas solo en los PC rápidos. Las señales al límite salen en gris con «?»: no inician ninguna respuesta automática y no van a PSK Reporter.
- **FT8, dB como en WSJT-X:** los reportes enviados a las estaciones fuertes son más altos que antes.
- **FT4:** una pasada más para las señales débiles y menos trabajo para el PC. El motor sensible está siempre activado y no hay nada que elegir.
- **QO-100 y satélites:** con **Recuperación de deriva** activada se recuperan las señales FT8 que se desplazan en frecuencia, desde 144 MHz. Desactivada por defecto, solo para PC rápidos.
- **Q65:** se ve cuántos periodos se han sumado en el promedio. En EME un aviso llega 10, 3 y 1 minuto antes del final de la ventana lunar común.
- **Cuánto fiarse de una línea:** deje el ratón quieto sobre una línea FT8 o FT4 y el texto emergente dice «segura», «buena» o «al límite».

## Seguridad en transmisión

- **Guardián del PTT** (Windows): un pequeño programa aparte suelta el PTT si NBMODES falla o se cierra a la fuerza.
- **TX sin el operador:** se detiene después de los minutos que usted elija. Desactivado por defecto, en Ajustes › General.
- **Decodificador que no vuelve a arrancar:** NBMODES sigue abierto, detiene la TX y lo intenta de nuevo a los 5, 15 y 60 segundos. En MSK144 puede seguir transmitiendo.
- **Multi Answer** está siempre apagado cuando arranca NBMODES.
- **Cierre durante un QSO:** puede elegir **Cerrar al acabar el QSO**.
- **Hound:** los minutos de llamada se fijan en los Ajustes.

## Ventanas

- **Menú siempre a la vista** (IK0NHT, Pierluigi): la casilla que lo ocultaba ya no existe.
- **Estaciones ya trabajadas tachadas en todos los mensajes** (IZ8EDJ, Oreste), no solo en CQ y 73.
- **Aviso «le llama»** (IZ0BTV, Simone): con «CQ: ninguno» se queda en pantalla mientras alguien le llama. Si hay varios avisos, se muestran por turnos.
- **Dos temas de alto contraste**, negro y blanco, y temas oscuros más legibles.
- **Ctrl y la rueda del ratón** cambian el tamaño de las decodificaciones. Las líneas alternas están en el menú Ver.
- **Doble escucha** (IK0NHT): «[S]» marca las líneas que solo ha oído el SDR. La escucha de banda ancha llega también a 160 y 80 metros.

## Log, red y archivos

- **eQSL, QRZ y Club Log:** sin red los QSO esperan y salen solos. **No enviados**, en la ventana Log, dice cuáles faltan y por qué. Después de una corrección NBMODES pregunta si quiere enviar el QSO de nuevo.
- **Contraseña de eQSL** en el llavero del sistema, ya no en texto claro. Si vuelve a una versión anterior, tendrá que escribirla de nuevo.
- **Estados de EE. UU. por banda:** una tabla de los estados trabajados y confirmados, en el menú de la ventana Log.
- **JTAlert y GridTracker** reciben también las líneas ocultas por los filtros. Otro programa ya no puede cerrar NBMODES.
- **KiwiSDR:** lo que oye ya no va a PSK Reporter ni a LiveCQ.
- **Archivos WAV guardados:** como máximo 5 GB, o el tamaño que usted elija. La primera vez llega un aviso tres días antes de borrar nada.
- **Últimos 10 minutos de audio** para decodificar de nuevo. Desactivado por defecto.
- **Ajustes dañados:** NBMODES recupera por sí solo la copia de un día anterior y se lo dice.
- **Configuraciones de WSJT-X** que se pueden importar como perfiles completos.

## Más ligero

- Los motores de MSHV ocupan 71-78 MB menos de memoria, y el registro se escribe en el disco mucho menos a menudo.

Estas funciones se han probado en un PC, todavía no en el aire. Si las usa, díganos cómo le ha ido.

# Novedades de la 1.18.0

## QSO y decodificación

- **Multi Answer, TX que se quedaba apagada** (IZ0BTV, Simone): NBMODES vuelve ahora solo al CQ, también cuando la otra estación no recibe su RR73 y repite el reporte. El registro indica por qué se apagó la TX. El RR73 se envía de nuevo enseguida, también con «CQ:» desactivado.
- **Multi Answer con varios slots** (IW0QOX, Andrea): las estaciones que ya cerraron el QSO reciben 73, no otro RR73.
- **Locator dudoso:** en FT8 y FT4 una marca «⚠» señala un locator lejos del país del indicativo. La línea se mantiene, pero no cuenta como cuadrícula nueva.
- **Indicativo y locator sin CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» ya no sale como Japón; el país es el del indicativo.
- **Doble clic en el 73 de un indicativo compuesto** (IZ7NLJ): en una línea como «IU5SEY/7 \<E21EIC\> 73» ahora se llama a E21EIC. Antes se mantenía el DX anterior, que recibía el 73.
- **MSK144:** un intento más en los pings en los que la fase de la señal se desplaza. Se añade al decodificador anterior sin cambiarlo.
- **FSK441, segundo decodificador (N):** ahora está activado por defecto, y se activa una vez también para quien actualiza. Si lo desactiva, queda desactivado.
- **FT8, menos reportes erróneos:** han desaparecido los que el decodificador arrastraba del periodo anterior.
- **Aviso Hound:** un mensaje le avisa si Hound o SuperHound está activado en la frecuencia de llamada normal de FT8.

## Ventanas

- **Ventanas que se adaptan mejor:** con el mismo tamaño el aspecto es siempre el mismo, y los botones se estrechan en lugar de salirse del borde.
- **Los mismos mandos en todas las vistas.** Los de un solo modo se muestran únicamente en ese modo.
- **Contador de QSO y cuadrículas** para el modo en uso.
- **Ventana Log ordenada por fecha y hora** (IC8FAX).
- **Color en todas las líneas** (IK3BNO, Emiliano): activado de serie, y una vez también para quien actualiza.
- **Cascada con la escala arriba** (IC8AIK, Mario): opcional, en el botón de líneas y hora del espectro.
- **Temas oscuros:** el verde de «ya trabajado» es más oscuro y el texto se lee.
- **Indicativos entre < > más pequeños** (IZ7NLJ): una opción del menú Ver, desactivada por defecto. Las líneas largas ocupan menos sitio y el país se lee mejor.
- **Lista de frecuencias** (IZ7NLJ): en Ajustes › General se eligen la letra y la alineación. La página Frecuencias tiene tres pestañas internas y los filtros Banda y Modo, y se lee incluso a 1024x768.
- **Vista JTDX** (IZ7NLJ): la barra entre las dos ventanas de decodificaciones se puede arrastrar más a la derecha.

## Radio y SDR

- **Clic en el modo** (IK0NHT, Pierluigi): devuelve la radio al modo de datos si otro programa la dejó en LSB o CW.
- **IC-7610 como SDR** (IK0XBX): una sola entrada, «IC-7610 (automático)», encuentra sola el camino correcto.
- **KiwiSDR y SDR en red:** pegue la dirección de la página web; se conservan los últimos receptores usados y los favoritos.
- **MAP65 y QMAP con más receptores:** RTL-SDR, Airspy, HackRF, SoapySDR y HPSDR, también con dos antenas. Linrad funciona como antes. Siguen a la radio incluso con el SDR en su salida de FI.
- **Banda ancha en pestañas** (IK0NHT): HF y 50 MHz, VHF con transverter, MAP65 y QMAP, cada uno con sus propios canales.
- **MSKMAP, experimental:** un programa aparte que decodifica MSK144 en toda la anchura del SDR. Con un doble clic en una estación NBMODES va allí con el indicativo ya puesto; la TX la activa usted.
- **Perfiles** (DK5EW): el indicativo y el locator ya vienen rellenados, y un botón crea el perfil para otra radio. **Convertir en perfil para una radio…** da radio y audio propios a un perfil que solo cambiaba el indicativo.

## Red y log

- **LiveCQ de N6NU:** puede enviar sus decodificaciones y leer las de los demás. Desactivado por defecto.
- **DX cluster** (IC8FAX): tipo de letra a elegir, ajustes en la misma ventana, spot automático de cada QSO (desactivado por defecto).
- **LoTW** (DD0VF, Steffen): una fecha final a elegir, y las opciones también se abren desde los Filtros.
- **QRZ y Club Log** (IU8MHG, Gianni): se eliminan los espacios copiados con la clave, y la clave se puede volver a escribir desde el menú.
- **Importar QSO de Log4OM y CQRLOG:** frecuencia, día y hora correctos. Si ya había importado de CQRLOG o de otro registro SQLite, borre esos QSO antes de volver a importar; si no, saldrán duplicados.
- **Estado de EE. UU. más exacto:** cuando una cuadrícula abarca varios estados se usa el locator de CALL3, y el estado va también al log. **Completar los estados de EE. UU. que faltan…**, en el menú de la ventana Log, completa los QSO antiguos: antes muestra las cifras y pregunta.
- **Archivos WAV guardados** también durante **1 día** solo: Archivo › Guardar › Conservar los WAV guardados.

## Más ligero

- El guardado de CALL3.TXT cada hora pasa de unos 3,5 a 0,3 segundos. El panel de mandos ya no se vuelve a medir en cada inicio y fin de TX. Fuera de FT8 y FT4 se liberan unos 50 MB.

Estas funciones se han probado en un PC, todavía no en el aire. Si las usa, díganos cómo le ha ido.

# Novedades de la 1.11.0

La 1.11.0 pone orden en la interfaz (un solo menú ☰ en todas las vistas, los mismos mandos en todas las vistas, descripciones emergentes en los menús), trae de JTDX el resaltado y una importación de los ajustes mucho más completa, hace seguras las actualizaciones automáticas y la limpieza de los archivos guardados, y añade el rotor en los puntos calientes, KiwiSDR y SpyServer, y ventanas de texto para el cluster y los aviones. Mientras una función nueva está apagada, decodificaciones, archivos y pantalla quedan como antes.

## Cómo pasar a la 1.11.0 (léalo primero)

- **Si tiene la 1.9.0 o la 1.10.0, debe instalar la 1.19.0 una vez a mano.** Esas versiones no ven el nuevo paquete de actualización (`.nbmpkg2`). Descargue el instalador de la página de versiones (releases) de NBMODES-IC8TEM en GitHub: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) para Windows de 64 bits, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) para Windows de 32 bits, del mismo tipo que tenía. Instálelo encima de la versión antigua: los ajustes y el log se conservan.
- **A partir de ahí, las actualizaciones son automáticas con confirmación**: NBMODES descarga y comprueba la nueva versión por sí solo, luego pregunta «**Install now?**» (¿Instalar ahora?) y solo instala cuando la estación está en reposo (véase «Actualizaciones automáticas» en el capítulo **Herramientas de control**).
- El nuevo nombre del paquete protege a quien usa la versión de 32 bits: antes corría el riesgo de tomar el paquete de 64 bits, y NBMODES ya no arrancaba.

## Un solo menú ☰ y descripciones en los menús

- **Un solo menú en todas las vistas.** En las vistas normal y JTDX la barra azul de arriba solo tiene **☰ Menú** (las palabras Archivo, Ver, Decodifica… ya no están); en las vistas compacta y MSHV está el botón **☰** de siempre. **Ctrl+Mayús+M** lo abre en todas las vistas. Arriba está **Automation** (automatización: Multi Answer, Caza W&P+, Wait and Pounce, Respuesta a CQ, DXpedition Fox/Hound, Locators y DXCC); debajo, Archivo, Ver, Decodifica, Accesorios, Herramientas, Perfiles y Ayuda como antes. Los elementos de Automation siguen también en Accesorios. En este manual «Archivo › …» significa «☰ › Archivo › …». Los atajos de teclado no cambian.
- **Menu tooltips** (descripciones emergentes de los menús): si deja el ratón quieto sobre un elemento de menú, ve qué hace, si le hace transmitir y por qué está en gris. Se desactivan con **☰ › Ver › Menu tooltips** (activadas por defecto).
- En las ventanas con pestañas los nombres de las pestañas ya no se cortan.

## Las vistas: los mismos mandos en todas partes

- **Un mando es el mismo en todas las vistas**: Secuencia Auto., Solo CQ, F Tol, «TX CQ» y Mantener Frec. TX (llamado **Tx/Rx Split** en la vista JTDX) funcionan igual en todas las vistas, y las copias están en gris cuando el mando real está en gris. Si una vista no muestra un mando que está activado, lo dice: «⚠ Active, not shown here: …» (activo, no mostrado aquí).
- **Perfil, Modo y Banda en la barra azul**: el selector de perfil (con «+» para crear un perfil nuevo) está en la barra azul de arriba, justo después del título y antes de ☰ Menú. Si la barra azul es demasiado estrecha (ventanas de menos de unos 900 píxeles), el perfil deja su sitio a un botón con su nombre abajo; en las vistas compacta y MSHV el botón está en la franja de abajo. Las filas de Modo y Banda se pueden ocultar con **Ver › Show the Mode and Band rows** (mostrar las filas de Modo y Banda), o con **Ajustes › Otros › Mode and Band rows:** (filas de Modo y Banda: **Automática** / **Always shown**, siempre visibles / **Always hidden**, siempre ocultas). Con **Automática** (por defecto) se ocultan cuando la ventana mide menos de 1100 píxeles de ancho; cuando están ocultas, las listas desplegables **Modo** y **Banda** aparecen en la barra azul, con los mismos modos y bandas que los botones.
- **Vista normal en ventanas pequeñas**: por debajo de unos 1440×900 la columna Estado se pliega en un botón **Estado**; por debajo de 1100 píxeles las ventanas de decodificaciones se ensanchan.
- **Vista compacta**: con Multi Answer apagado está el recuadro **Commands** (mandos) con los mandos de la tarjeta, y debajo de los botones siempre **Vol RX**, **Vol TX** y **Mantener Frec. TX**.
- **Vista JTDX**: el separador entre las decodificaciones y la parte derecha se puede mover y queda guardado; la tarjeta Fox se muestra entera a 1024×768.
- **Vista JTDX con tres columnas**: en pantallas de 15" (1366×768, 1280×720) Actividad en la banda, Frecuencia de RX y los mandos quedan lado a lado. **JTDX view, two columns** (vista JTDX, dos columnas) es la segunda opción en **☰ › Ver › Disposición de la ventana principal**: decodificaciones lado a lado a todo el ancho y mandos en una franja debajo. Hasta 1366 píxeles la tarjeta Multi Answer es más compacta.
- **Ventana maximizada en el primer arranque**: la primera vez, la ventana principal se abre maximizada; después se vuelve a abrir como estaba al cerrarla.
- **Vista MSHV**: cuando falta espacio, lo primero que cede es el espectro, así decodificaciones y mandos quedan enteros; al pasar a MSK144 los mandos ya no se descolocan.
- **Espectro más estrecho**: en monitores 4:3 la cascada baja a 0-3000 Hz en 1024 píxeles, la cabecera pasa a dos líneas y está el campo **Scale** (escala) como en JTDX.
- **Espectro de audio de 0 a 3000 Hz** por defecto: la primera vez que se abre, el espectro muestra 0-3000 Hz e **Inicio** queda siempre a la vista en la cabecera. La **decodificación**, en cambio, llega siempre al menos a 4000 Hz: las señales por encima de 3000 Hz se decodifican aunque no las vea en el espectro.
- **Pantalla MS en una ventana aparte**, un tercio más pequeña, con el mismo tamaño de texto.
- **Rueda solo después de un clic**: Vol RX, Vol TX, AGC y Potencia cambian con la rueda del ratón solo después de un clic en el control deslizante, así no los cambia por error cuando el ratón pasa por encima.

Véase el capítulo **La ventana principal**.

## Fox, Hound, SuperFox y SuperHound en todas las vistas

Submenú **DXpedition (Fox/Hound)** en **☰ › Automation** y en **☰ › Decodifica › Modo**, con una sola opción marcada (Desactivado, Hound, SuperHound, Fox, SuperFox), más «Hound automático al oír un Fox» y «Reconocer SuperFox también en FT8 normal»; un botón rojo muestra el estado. Con Fox o SuperFox el Multi Answer se apaga y vuelve con el FT8 normal. Al salir de FT8, Fox y Hound se apagan solos, junto con Activar TX.

## Filtros, Bypass, resaltado y líneas rojas

- **Botón Bypass** en la cabecera de Actividad en la banda, en todas las vistas: lo muestra todo por un momento; nunca está activo junto con Filtros y CQ/73.
- **El mismo bloque de escucha en todas las vistas**: Profundidad, NB2, ZAP, AGCc, Filtros, Bypass, CQ/73 y **More…** (más…), con el menú **☰ › Decodifica** ordenado en los mismos grupos (**Signal cleaning**, limpieza de la señal; **Lines to show**, líneas que mostrar; Meteor scatter). No se ha quitado ninguna opción.
- **Highlight callsigns, grids and countries** (resaltar indicativos, cuadrículas y países) como en JTDX: las líneas que busca en mayúsculas cursivas del color que elija, sin ocultar nada. En la vista JTDX las tres filas «indicativos / cuadrículas / países» ahora resaltan en lugar de ocultar.
- **Quien le llama siempre está en rojo**: fondo rojo y texto negro en todas las vistas y ventanas.
- **Campos de los filtros sin límite de longitud**, y el nombre corto del país también funciona en los filtros DXCC («Germany»).
- El filtro «CQ/73» también actúa en la vista SWL y en las líneas AP confirmadas.

Véase el capítulo **Colores, notificaciones y filtros**.

## Importación más completa desde JTDX

**☰ › Archivo › Importar ajustes de WSJT-X / JTDX / MSHV…** ahora trae de JTDX los dos juegos de colores (claro y oscuro), los filtros de mensajes, las listas de buscados, los avisos y el locator de hasta 8 caracteres; con el audio TCI activa también el audio TX por TCI. También trae los países buscados (entidades WAE incluidas), los filtros de JTDX que ocultan indicativos o países (si estaban activados en JTDX), **Hide partially transmitted messages** (ocultar los mensajes transmitidos a medias) y el número de pasadas FT8. Nunca se toman contraseñas ni tokens. Véase el capítulo **Instalación y primer arranque**.

## Decodificación

- **Indicativos compuestos**: una memoria adicional en el decodificador FT8 multihilo, activada por defecto, encuentra más líneas con indicativos compuestos o «< >».
- **Front end JTDX rc9** y **WSJT-X b8 además**: dos opciones experimentales del decodificador FT8, apagadas por defecto.
- **MSK144**: un ping se decodifica una sola vez, sin líneas dobles.
- **Búsqueda del locator** (botón Buscar, Ctrl+L, doble clic) también más allá del millón de líneas de CALL3.TXT: antes no se encontraban los indicativos posteriores a OM6KDD.
- **Decodificación al menos hasta 4000 Hz**: también la fase tardía y el segundo canal SDR, que antes se paraban en 3200 Hz.
- **TX CQ en gris enseguida** cuando el indicativo pasa a ser compuesto, también al cerrar los Ajustes y al cambiar de subperfil; la frecuencia del CQ solo se puede escribir con **TX CQ** activado.
- **Dos NBMODES abiertos**: las decodificaciones de la fase tardía ya no se mezclan entre las dos copias.

## Radio y CAT

- **TX en la misma frecuencia del DX**: la nueva casilla **Allow TX on the same frequency as the DX** (permitir TX en la misma frecuencia del DX), en *Ajustes › General*, recuadro **Comportamiento**, está **activada por defecto**, también para quien actualiza. En FT8 y FT4 desaparece la parada anti-QRM de WSJT-X: si llama al DX en su propia frecuencia y él responde a otro, la TX sigue. La parada se mantiene en Fox/Hound, en concursos, con la Caza W&P+ y con Multi Answer. Si quiere el comportamiento de WSJT-X y JTDX, desmárquela. A petición de IK0NHT.
- **Encender y apagar la radio** desde el programa, como en JTDX: **☰ › Herramientas › Radio power** (alimentación de la radio), y dos casillas en **Ajustes › Radio**.
- **Split «Fingir "Split"» (Fake It)**: un VFO B que había quedado de otro uso ya no se convierte en la frecuencia de transmisión; la frecuencia de transmisión se comprueba antes del PTT.
- **Sin CAT**, el programa arranca de nuevo desde la última frecuencia usada.
- **ALC**: el límite de Vol TX se queda fijo y ya no baja con las radios que envían el ALC solo como 0 o 100 %.
- **Doble clic en un spot con Activar TX encendido**: la banda cambia y Activar TX se apaga, para que el mensaje anterior no salga en la banda nueva.
- En Linux la lista desplegable de la tarjeta de sonido es una lista normal con barra de desplazamiento.
- **Radios por TCI**: si el programa SDR (ExpertSDR, Thetis…) deja de responder con la conexión todavía abierta, o el audio RX ya no llega, NBMODES lo nota, lo dice en la barra de estado y se reconecta solo cada 5 segundos; no transmite hasta que vuelve la conexión.
- **Un segundo NBMODES en la misma radio**: si otro NBMODES ya controla la misma radio (mismo puerto COM o mismo TCI), la segunda copia arranca **sin CAT, solo escucha**: recibe el audio, no controla la radio y no transmite. Los ajustes no cambian.
- **CAT atascado en el controlador**: si la radio no responde durante 45 segundos, un aviso le dice qué hacer (desconectar el cable USB unos segundos); NBMODES se reconecta solo. El enlace **Detalles** del recuadro rojo muestra los últimos mensajes de Hamlib, y el error de Hamlib se escribe en una sola frase.
- **Copia bloqueada al arrancar**: si una copia de NBMODES se quedó bloqueada al cerrarse, al arrancar puede cerrarla y arrancar con normalidad.
- **Reloj corregido solo**: si el reloj del PC va adelantado o atrasado, NBMODES lo mide con el servidor NTP (o, si no responde ningún servidor, con el DT medio de las decodificaciones) y corrige hasta 3 segundos para recibir y transmitir, sin tocar el reloj de Windows. Véase «Reloj y periodo» en el capítulo **La ventana principal**.

## Log

- Después de cada QSO registrado la barra de estado dice «QSO with … logged (band mode)» (QSO con … registrado, banda y modo).
- Frecuencia RX del log calculada con el audio RX, y campo **TX Frequency** (frecuencia de TX) en la ventana de registro del QSO: ideas de PA1HD para QO-100.
- La ventana del log se actualiza después de cada QSO.

## SDR, escucha de banda ancha, cluster y aviones

- **KiwiSDR** (I/Q y audio) y **SpyServer**: receptores en red, solo recepción.
- Pestaña **DX alerts** (avisos DX) en la escucha de banda ancha en HF: una fila por cada DX que llamar, con las bandas y los modos en que se oye.
- **Escucha doble SDR + radio** con contadores correctos y un freno para los receptores lejanos.
- **ExtIO de la misma arquitectura que el programa**: NBMODES de 64 bits (x64) carga DLL ExtIO de 64 bits, NBMODES de 32 bits (x86) carga DLL ExtIO de 32 bits (casi todas las hechas para HDSDR). Una DLL de la arquitectura equivocada da un mensaje claro: instale el NBMODES de la misma arquitectura que la DLL.
- Ventana **Telnet cluster** con el texto del servidor, y ventana **Aircraft data** (datos de aviones) con cada intercambio con airplanes.live, VHF e Superiori y OpenSky.
- Segundo canal y canales anchos en un hilo aparte: cerca de un cuarto menos de CPU con cuatro canales o más.

## Rotor y la ventana «Station»

- **☰ › Herramientas › Station (rotator, power, SWR)…** (estación: rotor, potencia, ROE): rotor (girar, parar, hacia el DX, camino largo) y medidor de potencia de la radio en una sola ventana.
- **Rotor en los puntos calientes A/B** en los modos meteor scatter, con el lado elegido al inicio del sked.

## Macros como en MSHV

Las macros Tx1–Tx7 como en MSHV, también para MSK144, FT8, FT4, Q65 y JT65, están en la pestaña **Macros de TX** de los Ajustes; **☰ › Herramientas › MS macros (as MSHV)…** (macros MS como en MSHV) abre esa pestaña. Las macros por defecto dan los mismos mensajes que antes.

## Memoria en PC con poca RAM

- **Cascada y tarjeta gráfica**: con algunas tarjetas gráficas, la cascada dibujada por la GPU iba ocupando cada vez más memoria. Ahora NBMODES lo nota, pasa el dibujo al procesador y lo indica en la barra de estado. Con **☰ › Ver › Apariencia › Dibujo de la cascada y del espectro › Automático (GPU si es adecuada)** vuelve a probar la GPU al cabo de 7 días; con **Siempre con la GPU** se queda en la GPU.
- **Historial de los paneles**: en los PC con 4 GB de RAM o menos los paneles de decodificaciones guardan las últimas 1000 líneas (2000 hasta la 1.13; en la versión de 32 bits con más de 4 GB son 2000), para que la memoria no crezca en las sesiones largas.
- **CALL3.TXT más rápido**: se lee en una fracción de segundo, la fase tardía no guarda una segunda copia en memoria, y el archivo se guarda como mucho una vez por hora y al cerrar.

## Cierre, bloqueos y registros

- **Se acabaron los bloqueos al cerrar**: se espera a la radio como mucho 10 segundos y CALL3.TXT se escribe en segundo plano; NBMODES se cierra aunque la radio o una conexión no respondan.
- **Aviso de bloqueo**: si NBMODES se queda congelado 60 segundos, una ventana «NBMODES is not responding» (NBMODES no responde) lo dice y prepara en el Escritorio un archivo zip de soporte para enviar a IC8TEM. Puede elegir **Wait** (esperar) o **Cerrar**.
- **«Preparing the callsign list…»** (preparando la lista de indicativos…): esta línea aparece en la barra de estado mientras NBMODES vuelve a leer la lista de indicativos, para que no parezca congelado.
- **Registros detallados**: se guardan los últimos 30 días; después se borran solos.

## Actualizaciones y archivos guardados más seguros

- **Actualizaciones con confirmación**: solo versiones oficiales, ningún token que crear, nunca durante la transmisión, una sola copia descargada, una copia de seguridad antes de instalar y vuelta a la versión anterior si algo sale mal.
- **Limpieza de los archivos guardados**: «Eliminar archivos guardados después de 30 días» y «Conservar los WAV guardados» borran solo los archivos con los nombres que les da el programa; antes, la primera opción borraba todo lo antiguo de la carpeta.
- **Comprobación de actualizaciones como mucho una vez al día**: NBMODES no consulta GitHub en cada arranque; **Comprobar ahora** comprueba siempre enseguida.
- **Pantalla de inicio**: si marcó **Do not show this again** (no volver a mostrar), vuelve a aparecer una vez con cada versión nueva; ahora la casilla siempre recibe el clic.

## Últimas novedades de la 1.11.0

- **En PC que no dan abasto** (punto 490): la primera decodificación llega hasta 3000 Hz en lugar de 4000, luego se reducen los ciclos y la sensibilidad; vuelve sola a 4000 Hz cuando el PC tiene de nuevo margen. Véase «PC lentos: reducción de candidatos» en el capítulo **Decodificación**.
- **Vista JTDX** (punto 500): bajo **Buscar** y **Agregar** se leen el acimut y la distancia del DX (**Az** y **km**; en los modos MS también **HOT** y **El**), como en JTDX. Los botones Tx1–Tx6 se pueden leer con la ventana estrecha, y la ventana separada **Estado y decodificación** se abre junto a la principal.
- **Vista compacta: «Quién me recibe»** (punto 503): con Multi Answer apagado, su tarjeta muestra **Quién me recibe**, las últimas estaciones que le han recibido según PSK Reporter (indicativo, dB, distancia, minutos atrás); «recientes/lejanas» cambia el orden y ⧉ abre la lista completa, que también está en **Ventanas › Estaciones que me reciben (PSK Reporter)**.
- **Sin resaltados rojo y azul** (punto 502): los resaltados rojo (indicativo del DX) y azul (locator del DX) heredados de WSJT-X Improved se han quitado en todas las vistas; las dos casillas ya no están en los Ajustes.
- **Multi Answer** (punto 499): una estación sacada de la cola que nunca responde se deja después de 3 llamadas; la que ya ha respondido sigue «Intentos por slot antes de dejarlo». Si vuelve a llamar, regresa a la cola. Si cambia de banda con el mando de la radio, Multi Answer y la Caza W&P+ se detienen.
- **FT-847** (punto 504): marque **Leer y mostrar PWR y SWR** (Ajustes › Radio) y ponga la tecla METER de la radio en PO: en TX NBMODES muestra la potencia como JTDX (vatios indicativos). La potencia del FT-847 no se puede ajustar por CAT: en lugar del control deslizante **Potencia** hay el texto «Potencia: en la radio».
- **Puerto CAT** (punto 499): si el puerto COM del CAT desaparece, se reconecta solo cuando vuelve (la TX queda apagada). NBMODES corrige un modo de radio equivocado (punto 497). **Probar CAT** en una copia de solo escucha queda en rojo («Radio ya en uso») (punto 491).
- **Ayuda y primer arranque** (punto 491): **Ayuda › Mostrar de nuevo la pantalla de inicio**; en el primer arranque de una versión nueva aparece una ventana pequeña con las novedades y **Abrir el manual**, una sola vez; la segunda pantalla MS tiene sus propios ajustes; la importación de JTDX trae también el encendido y apagado de la radio (RigPower); el zip de soporte se llama `NBMODES-support-…zip`.
- **Atascado al transmitir** (punto 494): si NBMODES se queda atascado más de 15 segundos mientras transmite, suelta solo el PTT y el audio y apaga **Activar TX**: la transmisión no vuelve a empezar hasta que lo active de nuevo.
- **Disco** (punto 494): los registros detallados no superan 200 MB en total; con menos de 500 MB libres en el disco, NBMODES borra los WAV guardados con más de un día (nunca los del último día).
- **Audio y suspensión** (punto 495): audio detenido: aviso a los 5 s y nuevo intento; tras una suspensión apaga Activar TX y reconecta radio y audio (una corrección del reloj no es una suspensión); puerto UDP ya ocupado: una ventana propone puertos nuevos o busca otros.
- **Autorreparación** (punto 496): un decodificador que se cierra se reinicia solo; un log ADIF bloqueado: archivo de reserva y nuevo intento; las ventanas fuera de la pantalla vuelven a ella. Si el antivirus pone en cuarentena el decodificador o una de sus DLL, NBMODES no se cierra: un aviso dice qué archivo falta y cómo recuperarlo (o reinstalar), con **Reintentar**; mientras falta, un texto rojo fijo se lo recuerda y un clic en él vuelve a abrir el aviso.
- **Memoria, ALL.TXT, duplicados, .ini** (puntos 497 y 499): la versión de 32 bits con poca memoria libera algo y avisa una sola vez; ALL.TXT es un archivo por mes; un QSO duplicado se registra igualmente con un aviso; un .ini de ajustes dañado se sustituye solo por la copia de seguridad.
- **Pruebas (`--test-mode`)** (punto 492): NBMODES no descarga nada de internet (CALL3, LoTW, cty.dat, Hamlib, muestras, calendario de DXpeditions). Los locators aprendidos van a `CALL3-in-attesa.txt` y a CALL3.TXT al cerrar; un CALL3.TXT con bloques duplicados al final se limpia solo sin perder entradas; las entradas manuales, fijas y del cluster ya no cambian con los spots.

### Usar JTAlert con NBMODES-IC8TEM

JTAlert todavía no conoce NBMODES-IC8TEM por su nombre: al arrancar busca WSJT-X (`wsjtx.exe`) y toma el puerto UDP de sus ajustes. Por eso hay que arrancar WSJT-X una vez, antes que NBMODES.

1. En WSJT-X, Ajustes › Reportes, anote la dirección y el puerto de «Servidor UDP» (normalmente `127.0.0.1` y `2237`); deje activado «Aceptar solicitudes UDP».
2. En NBMODES, en la misma pestaña: **la misma dirección y el mismo puerto**, «Aceptar solicitudes UDP» activado e «Identificarse como WSJT-X por UDP» activado. Cierre NBMODES.
3. Arranque WSJT-X y después JTAlert; espere a que se conecte.
4. Cierre WSJT-X; **deje JTAlert en marcha**.
5. Abra NBMODES: pasados unos segundos JTAlert recibe las decodificaciones, los avisos y los QSO registrados, y con un doble clic en un indicativo en JTAlert se le responde en NBMODES.

Nunca use WSJT-X y NBMODES a la vez en el mismo puerto UDP ni con la misma radio. El puerto debe ser el mismo en los dos y JTAlert solo lo lee al arrancar: si lo cambia, cierre todo y empiece de nuevo. Si reinicia JTAlert, repita los pasos 3-5. Mantenga activado «Identificarse como WSJT-X por UDP». Con `--rig-name`, use el mismo nombre en los dos. JTAlert 2.100 y posteriores no funcionan en Windows 7 ni 8.

## Gracias

Gracias a los autores de las ideas de los filtros **NB2** (NR0V, LZ2HV, DL2FW) y **ZAP** (K1JT y el WSJT Development Group), a PA1HD por las ideas para QO-100 y a los testers que probaron esta versión: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY y los demás. Véase también el capítulo **Agradecimientos**.

# Novedades de la 1.5.0

- **Vista MSHV** (*Ver › Disposición de la ventana principal › Vista MSHV*): una sola ventana como en MSHV, con la pantalla MS dentro (periodo actual y anterior, Tono/Contraste, 2D/1D, D1/D2, Velocidad, Inicio y Banda, Guardar 1/Guardar 2, ZAP, NB2), Actividad en la banda y Frecuencia de RX una al lado de la otra. Desde el mismo menú se vuelve a la vista normal o compacta.
- **Icom LAN**: nueva radio «Icom LAN» en *Ajustes › Radio*: CAT, PTT y audio a 48 kHz por el cable de red, sin tarjeta de sonido ni cable USB; usuario y contraseña en el llavero del sistema, modelo reconocido automáticamente. *Aún no probado con una radio real.*
- **Una sola ventana de Filtros**: la pestaña Filtros de WSJT-X pasa a formar parte de la ventana Filtros de NBMODES; las palabras clave y los indicativos que ocultar están en un solo campo.
- **Meteor scatter**: el «Gráfico rápido» ahora es *Ver › Pantalla de meteor scatter*; la pantalla ya no amplía el ping seleccionado, tiene un control deslizante «Nivel de la línea blanca» (±20 dB) y ya no tiene el panel «Decodificaciones de pings». En MSK144/FSK441 el botón TX dice «TX 1st/odd» / «TX 2nd/even». La decodificación de un clic en la pantalla se ejecuta aparte y ya no bloquea la ventana.
- **MSK144**: cada ping va enseguida a los decodificadores de WSJT-X y de MSHV y aparece enseguida en Actividad en la banda; en los modos meteor scatter ningún filtro quita líneas; «Automático» usa siempre los dos decodificadores.
- **Nuevo chat KST**: sala en lista desplegable, filtros por distancia, «Para mí», «Solo QRV en este modo», «Ocultar trabajados»; mensajes en una tabla compacta y botones para indicativo DX, Sked?, QRV aquí, rotor, aircraft scatter.
- **Decodificaciones como en JTDX 2.2.160**: colores por defecto tomados de JTDX; en las líneas CQ/73 el fondo llega hasta el punto; en las líneas coloreadas el texto es negro sobre fondos claros y blanco sobre fondos oscuros, también tras cambiar de tema. Cuando un periodo no muestra ninguna línea, su línea gris no se queda: la sustituye la del periodo siguiente.
- **Menús**: «FT8 Activity» sin el día; «Compensación AGC FT8» justo debajo de «Reducir las falsas decodificaciones»; los dos bancos de pruebas en *Herramientas › Pruebas y comparaciones*; nombres de los temas traducidos.
- **Registro detallado**: el archivo guarda solo el último día, el resto va al archivo histórico (*Archivo › Registro detallado*).
- **EME y banco de pruebas**: Doppler comparado con MSHV-IC8TEM y con un cálculo independiente (NBMODES es correcto hasta 10 GHz); Q65-60D y Echo probados con señales simuladas; comparación LDPC(128,90) frente a LDPC(174,91) en `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: solo queda el paquete x86_64.

# Novedades de la 1.4.1 y la 1.4.2

- **Decodificaciones al estilo JTDX**: el DT positivo y el negativo están en la misma columna; el carácter con el punto LoTW va justo después de la línea gris del periodo; luego el país y la marca a priori (a1…a9, (L)). Una novedad (DXCC, cuadrícula, prefijo, indicativo) colorea el fondo de toda la línea, en negrita.
- **Vista compacta**: frecuencia, reloj y «TX 00/30» solo en la franja superior; los seis botones grandes en una cuadrícula de 2×3; Tx1–Tx6 estrechos con Vol RX, AGC, Vol TX y nivel en columna a su derecha; un botón **Filtros** junto a «TX 00/30» (clic = filtros activados/desactivados, verde = activados; clic derecho = ventana de filtros).
- **Vista normal**: cuando no hay sitio junto a los botones grandes, los volúmenes van en columna a la derecha de Tx1–Tx6. Botones grandes más pequeños (10 pt) y márgenes laterales más estrechos.
- **Tema «Malva»** en *Ver › Tema*.
- **FT8 como en JTDX 2.2.160**: compensación del AGC (*Decodifica › Compensación AGC FT8*, apagada por defecto: actívela solo con el AGC de la radio encendido) y DT center automático.
- **Multi Answer**: con más RR73 que slots, solo se registran los QSO cuyo RR73 sale realmente al aire.
- **CALL3.TXT**: un solo archivo con 1.324.009 indicativos (fuentes descargadas, locators fijos de los logs de IC8TEM, vhf.csv, call3 de JTDX) y el cluster **DM4X**, que corrige los locators declarados por las estaciones.
- **FT8 Activity**: día y hora en UTC, extracto ADIF para enviar al final de la velada o al cerrar, locator a partir de la comparación de varias fuentes (véase el capítulo FT8 Activity).
- **Escucha de banda ancha**: el campo Frecuencias acepta también «7.074.000», «14074 kHz», «28.074FT4» y dice qué no ha entendido.
- **EME**: Tx Shift hasta ±999,999 MHz en pasos de 1 kHz, con la frecuencia de TX real.
- **Linux**: paquetes para Arch Linux ARM (aarch64) y Arch/Manjaro/EndeavourOS (x86_64), instalador (`sudo pacman -U …`) o archivo para usar sin instalar (`./nbmodes.sh`).

# Instalación y primer arranque

## Instalar

1. Ejecute el instalador `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (Windows de 64 bits) o `…-windows-x86-setup.exe` (Windows de 32 bits) y siga los pasos. NBMODES se instala junto a WSJT-X y JTDX sin tocarlos: carpetas, ajustes y registros están separados. Si tiene la 1.9.0 o la 1.10.0, lea «Cómo pasar a la 1.11.0».
2. El instalador no contiene la API de SDRplay ni la DLL de Icom para ExtIO: si las necesita, descárguelas de las webs de los fabricantes.
3. En el primer arranque se ejecuta la **prueba de aceptación automática**: comprueba audio, CAT, el decodificador con archivos WAV de prueba, carpetas y red, y escribe el resultado en el registro detallado (líneas `COLLAUDO`). Nunca transmite.

## La pantalla de inicio y la ventana principal en el primer arranque

Mientras NBMODES arranca aparece la **pantalla de inicio**. Si marca **Do not show this again** (no volver a mostrar) ya no la ve, pero desde la 1.11.0 vuelve a aparecer **una vez con cada versión nueva**. En el primer arranque la ventana principal se abre **maximizada**; después se vuelve a abrir como estaba al cerrarla.

## Primer arranque guiado

En el primer arranque una ventana propone, paso a paso:

- **importar los ajustes** de WSJT-X, JTDX o MSHV (**Archivo › Importar ajustes de WSJT-X / JTDX / MSHV…**). Los archivos de los otros programas solo se leen: ve una vista previa y los ajustes se aplican al pulsar Aceptar. De JTDX trae también los colores (claros y oscuros), los filtros de mensajes, las listas de buscados, los avisos y el locator de hasta 8 caracteres, los países buscados (también las entidades WAE, como IT9 Sicilia), los filtros de JTDX que ocultan indicativos o países (solo si estaban activados en JTDX: los indicativos van a la Ignore List, los países a los filtros DXCC), **Hide partially transmitted messages** (ocultar los mensajes transmitidos a medias) y el número de pasadas FT8; nunca se toman contraseñas ni tokens;
- **importar el log** de QLog, Log4OM, CQRLOG o de un archivo ADIF (**Archivo › Log › Importar QSO**). El log original nunca se toca;
- comprobar **indicativo, locator y tarjeta de sonido**. Si falta la tarjeta de sonido, un aviso lo dice enseguida.

Para rehacerlo todo desde el principio use **Archivo › Reconfiguración guiada…**, que recorre los mismos pasos.

## Perfiles de estación

Si usa varias radios o estaciones, cada configuración de WSJT-X es un **perfil**. El menú **☰ › Perfiles** los muestra: el activo está marcado y los demás se activan con un clic (radio, audio y todos los ajustes del perfil cambian juntos).

Los **subperfiles por indicativo** son otra cosa: cambian solo el indicativo y el locator (por ejemplo IC8TEM en casa e IC8TEM/P en portable), y las decodificaciones se quedan. En las vistas normal y JTDX se eligen con el **selector de perfil** en la barra azul de arriba, justo después del título: su menú muestra los perfiles (la marca está en el activo) con **New profile…** (perfil nuevo), **Edit this profile…** (editar este perfil) y **Delete this profile…** (borrar este perfil), y el **«+»** de al lado crea uno nuevo. Si la barra azul es demasiado estrecha (ventana de menos de unos 900 píxeles), el selector deja su sitio a un botón con el nombre del perfil abajo; en las vistas compacta y MSHV el botón está en la franja de abajo. El cambio se rechaza mientras transmite o tiene un QSO a medias.

# La ventana principal

## Las zonas de la ventana

- **Actividad en la banda** (a la izquierda): todas las decodificaciones del periodo.
- **Frecuencia de RX**: las líneas de su frecuencia de recepción y del QSO en curso.
- **Tarjeta de mandos**: mensajes Tx1–Tx6, frecuencia, reloj, botones grandes (Activar TX, Detener TX, Monitor, TX Tono), volúmenes RX y TX.
- **Columna derecha**: las tarjetas plegables **Estado**, **Colas y listas**, **Decodifica**, FT8 Activity y Filtros. Arrastre la franja del borde para ensancharla o estrecharla; doble clic para volver al ancho automático.
- **Botones de modos y bandas**: arriba o a la derecha en columna (**Ver › Bandas y modos a la derecha**). Con **Ver › Botones de modos y bandas…** elige qué botones mostrar. Si las filas no caben, o con **Ver › Show the Mode and Band rows** (mostrar las filas de Modo y Banda) desactivado, **Modo** y **Banda** se convierten en listas desplegables en la barra azul de arriba (*Ajustes › Otros › Mode and Band rows:* Automática / Always shown / Always hidden, es decir, automática, siempre visibles, siempre ocultas; Automática oculta las filas cuando la ventana mide menos de 1100 píxeles de ancho).
- **Espectro**: por defecto muestra 0-3000 Hz; la decodificación llega de todos modos al menos a 4000 Hz (también la fase tardía y el segundo canal SDR; el límite inferior sigue a **Inicio**).

## Disposición automática y pantallas pequeñas

**Ver › Disposición de la ventana principal** ofrece tres opciones:

- **Automática**: NBMODES elige la disposición según el ancho y el alto de la ventana;
- **Actividad en la banda a toda altura**: decodificaciones a la izquierda a toda altura, mandos a la derecha;
- **Clásica**: la disposición de WSJT-X.

En el mismo menú, en la parte de las vistas, se elige la vista: **Vista normal**, **Vista compacta**, **Vista MSHV** o **Vista JTDX**. Desde la 1.11.0 los mandos son los mismos en todas las vistas; un mando activado que la vista no muestra aparece en «⚠ Active, not shown here: …» (activo, no mostrado aquí).

La **Vista JTDX** es como en JTDX: Actividad en la banda a la izquierda a toda la altura, los mandos encima y debajo de Frecuencia de RX, con botones estrechos. Desde la 1.12.0 ya no existen las formas de tres y de dos columnas.

Si la disposición elegida no cabe en la ventana, NBMODES usa la más cercana que cabe y lo escribe en el registro (línea «Disposizione finestra»).

### Vista compacta (dos NBMODES lado a lado)

**Ver › Vista compacta** (Ctrl+Mayús+P) sirve para tener dos NBMODES uno al lado del otro en una pantalla de 1920×1080, por ejemplo uno por radio. En lugar de la barra de menús y de los botones hay una sola fila:

- **☰** abre el menú, el mismo que en todas las vistas (también con Ctrl+Mayús+M), con **Automation** arriba;
- el **nombre de la instancia** (el dado con `-r`, por ejemplo `nbmodes.exe -r "IC-9700"`) en su color; el color es también el borde superior de la fila y se cambia con **Ver › Color de la instancia…**;
- las listas desplegables **Banda** y **Modo**, luego frecuencia, hora UTC, periodo TX, nivel de audio y estado del CAT.

La Actividad en la banda ocupa toda la altura a la izquierda; a la derecha quedan Frecuencia de RX, la tarjeta de mandos y debajo **Multi Answer** (desactivado: una tarjeta pequeña con **Activar**); con Multi Answer apagado está el recuadro **Commands** (mandos) con los mandos de la tarjeta, y debajo de los botones siempre **Vol RX**, **Vol TX** y **Mantener Frec. TX**. Las tarjetas Estado, Colas y listas y Decodifica, la leyenda y los botones desaparecen. En WSPR la columna de tarjetas se mantiene. Pulse de nuevo Ctrl+Mayús+P para volver a la ventana completa.

En pantallas menores de 1600×900, **Ajustes › General › Pantalla** tiene el elemento **Pantalla pequeña**: botones y campos más finos y la fuente MS Shell Dlg 2 a 8 puntos. Con **Automática** decide el programa al arrancar.

## Tarjeta Estado

La tarjeta **Estado** muestra en una cuadrícula: radio y CAT, TX, potencia y ROE, actividad en curso, última transmisión, Doppler, red, audio, uso de RAM y CPU. Si la radio no responde, si falta el audio más de 10 segundos o si el CAT pierde respuestas, el aviso aparece aquí y no en una ventana emergente.

## Reloj y periodo

- El gran **reloj UTC** muestra la hora del PC. La diferencia con el servidor NTP («NTP +0.03 s», por defecto `pool.ntp.org`, se cambia con el botón derecho) está en la franja de abajo a la derecha y se pone roja más allá de ±0,5 s.
- **Corrección automática del reloj** (desde la 1.11.0): NBMODES mide el reloj con el servidor NTP (o, si ningún servidor ha respondido en más de 30 minutos, con el DT medio de las decodificaciones FT8/FT4) y **lo corrige solo** hasta ±3 s, un paso por periodo, nunca mientras transmite o sintoniza. Desplaza solo sus propios periodos (recepción, transmisión, hora UTC de las decodificaciones); el reloj de Windows no se toca. La corrección no se guarda. Una pequeña ventana arriba a la derecha de la ventana principal avisa sin bloquear nada, por ejemplo «⚠ Reloj adelantado 0.72 s (NTP)», con los botones **Correct … s** (corregir … s) y **Remove correction** (quitar la corrección) y la casilla **Corregir automáticamente**. Si el reloj está desviado más de 3 s, le dice que ajuste la hora de Windows (*Configuración › Fecha y hora › Sincronizar ahora*).
- **Clic derecho sobre la diferencia NTP** en la franja de abajo: **Corregir automáticamente** (activado por defecto; apagado, NBMODES solo avisa), **Remove correction (… s)** (quitar la corrección) y **Servidor NTP...** para elegir otro servidor.
- La **barra del periodo** es verde en su periodo, gris en recepción y roja en transmisión.
- La casilla **TX 15/45** (o 00/30) indica en qué mitad del minuto transmite.

## Frecuencia: clics y rueda

Sobre la frecuencia (QRG) puede:

- **hacer clic izquierdo en una cifra** para bajarla y **derecho** para subirla, como en JTDX;
- usar la **rueda** del ratón sin hacer clic: sobre una cifra cambia esa cifra, en otro sitio mueve ±1 kHz. La frecuencia va a la radio 150 ms después del último paso. En transmisión la rueda no hace nada.

# Ajustes

Ábralos con **Archivo › Ajustes...** o **F2**. Si los abre en recepción, la apertura espera al final del periodo: no pierde decodificaciones. En pantallas pequeñas la ventana se queda dentro de la pantalla y cada página se desplaza.

> **La rueda sobre los campos.** Una casilla numérica o una lista desplegable cambia de valor con la rueda **solo después de un clic en el campo**. Sin clic, la rueda desplaza la página: nada cambia por error.

## Radio (CAT)

- Elija radio, puerto y velocidad como en WSJT-X. Para las radios SDR está el **TCI** (ExpertSDR, SunSDR y compatibles), con audio RX y TX por TCI sin reiniciar.
- **Búsqueda del CAT**: si no sabe qué ajustes usar, la búsqueda automática prueba puerto, velocidad, control de flujo y RTS. Nunca transmite. También arranca desde la ventana de error de la radio.
- **Split**: «Equipo» o «Fingir "Split"» (Fake It). Si ExpertSDR vuelve a activar el split solo, NBMODES lo apaga de nuevo.
- **Desplazamientos de los transverters**: en **Ajustes › Frecuencias**, para cada banda, con desplazamientos RX y TX separados (columna *Offset TX*; vacía = como RX).
- Si una banda es **rechazada por la radio** (por ejemplo 144 MHz en un equipo solo HF), aparece un aviso enseguida y la frecuencia sigue editable.
- **Errores aislados del CI-V** (IC-7300 y similares): Hamlib reintenta tres veces antes de cerrar el control. Consejo: *CI-V Transceive* apagado y ningún otro programa en el mismo puerto CI-V.
- **Radio power** (alimentación de la radio): **☰ › Herramientas › Radio power** enciende y apaga la radio, como en JTDX (dos casillas en *Ajustes › Radio*).
- Con el split **Fingir "Split"** (Fake It), un VFO B que había quedado de otro uso ya no se toma como frecuencia de transmisión.
- **La radio no responde** (desde la 1.11.0): el recuadro rojo «Error de control del equipo» tiene los enlaces **Ajustes**, **Buscar ajustes CAT…** y **Detalles** (los últimos mensajes de Hamlib). Si la radio no ha respondido en 45 segundos (la conexión está atascada dentro del controlador de su puerto), un aviso le dice que desconecte el cable USB de la radio unos segundos (o que apague y encienda la radio); NBMODES se reconecta solo cada 5 s, después del primer minuto cada 30 s, y la transmisión sigue apagada hasta que la vuelva a activar.
- **TCI** (desde la 1.11.0): si el programa SDR deja de responder con la conexión todavía abierta, NBMODES vuelve a pedir el audio RX a los 10 segundos y, tras 20 segundos sin señales de vida, cierra la conexión y se reconecta solo cada 5 segundos, nunca mientras transmite. El recuadro «TCI connection lost» (conexión TCI perdida) lo indica; no se transmite nada hasta que vuelve la conexión.
- **Cierre y copia bloqueada**: al cerrar, NBMODES espera a la radio como mucho 10 segundos. Si en el arranque siguiente una copia anterior sigue bloqueada, el botón **Close the stuck copy and start normally** (cerrar la copia bloqueada y arrancar con normalidad) la cierra.

### Varios programas en la misma radio

NBMODES ofrece un **servidor rigctld** (127.0.0.1:4532) y un **servidor TCI** (ws://127.0.0.1:41001) para otros programas: **Herramientas › Servidores para otros programas**. Es mejor que un repartidor de puertos: si NBMODES ve en su puerto CAT respuestas destinadas a otro programa, se lo indica en la tarjeta Estado («CAT: faltan respuestas»).

**Dos NBMODES en la misma radio: solo escucha** (desde la 1.11.0). Si abre un segundo NBMODES con la misma radio (mismo puerto COM, o misma dirección, puerto y receptor TCI), aparece el recuadro «Radio already in use» (radio ya en uso) y la segunda copia arranca **sin CAT, solo escucha**: recibe el audio (con el audio TCI ni siquiera eso), no controla la radio y no transmite; Activar TX, TX Tono y CQ están en gris. Sus ajustes no se cambian: para controlar la radio desde ahí, cierre el otro NBMODES y reinicie este. No se aplica a rigctld, Omni-Rig, DX Lab, HRD y FLRig, que ya comparten la radio; RX1 y RX2 de la misma radio TCI no se bloquean entre sí.

## Audio

Como en WSJT-X. Además, la tarjeta Estado tiene un indicador del nivel de entrada y avisa si falta el audio. Los volúmenes **Vol RX** y **Vol TX** están en la fila de los botones grandes; el valor en dB se puede escribir a mano. **Vol RX**, **Vol TX**, AGC y Potencia cambian con la rueda del ratón solo después de un clic en el control deslizante.

## General: secuencia automática

- **Vigilante de TX**: minutos de transmisión sin intervención tras los cuales la TX se detiene. El mismo valor está también en la ventana principal.
- **Repeticiones sin respuesta** y **luego CQ**: tras cuántas transmisiones del mismo mensaje sin respuesta la secuencia automática se rinde (4 por defecto, 0 = nunca). Con *luego CQ* apagado (por defecto) la transmisión se detiene (Activar TX apagado, el indicativo DX se queda); con *luego CQ* activado se borra el DX y el programa vuelve al CQ. Vale con *Secuencia Auto.* activada, no con Multi Answer, Fox/Hound y concursos.
- **Allow TX on the same frequency as the DX** (permitir TX en la misma frecuencia del DX; recuadro **Comportamiento**, activada por defecto): en FT8/FT4, si llama al DX en su frecuencia y él responde a otro, la TX sigue. Desactivada: la TX se detiene, como en WSJT-X y JTDX. Fox/Hound, concursos, Caza W&P+ y Multi Answer mantienen la parada.
- **MS: abandonar tras**: en los QSO aleatorios por meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), con Auto activado, tras cuántos minutos sin un ping de la estación llamada el programa vuelve al CQ (10 por defecto, 0 = nunca).
- **Filtrado del log** (bajo los datos de la estación): «Usar el indicativo actual» y «Filtrar el log a partir de fecha/hora». Garantizan que solo cuenten como «ya trabajados» los QSO correctos.

## Log y LoTW

Usuarios de LoTW: un indicativo cuenta como usuario de LoTW si subió hace menos de N días **o** después de una fecha elegida. La marca LoTW al final de la línea se activa en **Ver › Apariencia**.

# Decodificación

## FT8 y FT4 en tres tiempos

NBMODES decodifica cada periodo FT8 en tres momentos:

1. **decodificaciones tempranas** hacia 11,8 y 13,5 s, para ver enseguida las señales fuertes;
2. **decodificación final** hacia 14,7 s, la que guía la secuencia automática;
3. **fase tardía** (*Decodifica › Fase tardía FT8/FT4*): durante el periodo siguiente, en un proceso aparte, el mismo audio lo vuelven a leer el decodificador beta8 y MSHV. Las líneas halladas así llevan **(L)** en la columna de anotaciones y pasan un filtro contra falsas decodificaciones (formato, ALLCALL7/CALL3, indicativos oídos en la última hora).

La fase tardía es **automática**: se apaga si la decodificación final llega tarde o el PC está al límite, y se enciende de nuevo cuando vuelve a tiempo. Las líneas `FASE TARDIVA` del registro dicen qué hizo. En las pruebas dio cerca de un 4 % más de líneas en FT8.

Las líneas tardías se pueden cliquear como las demás. Si una línea tardía es una respuesta para usted y llega **dentro de 3 segundos** del inicio del periodo (1,8 s en FT4), Multi Answer responde enseguida en este periodo.

## PC lentos: reducción de candidatos

Si la decodificación no da abasto, NBMODES la aligera por escalones (**Decodifica › Potencia del PC**):

1. primero reduce los candidatos FT8 al 60 %, 40 % y 25 %, sin perder líneas;
2. luego baja sensibilidad y ciclos, solo si aún hace falta.

Con **Reducción de candidatos (FT8): Automática** lo hace todo solo; también puede fijarla o apagarla. Las líneas `NBM decode load level` del registro dicen en qué escalón está.

## Deriva (desde 144 MHz)

En VHF y bandas superiores, cuando el DX (o una señal cerca de su frecuencia RX) no se decodifica, NBMODES busca una **deriva lineal** de hasta ±5 Hz/s (ajustable de ±2 a ±6 en la pestaña Decodifica), la corrige y lo vuelve a intentar. Las líneas recuperadas así terminan en **d**. Método MadModem de IZ6NNH.

## Decodificaciones a priori (AP) y filtro a priori

Las decodificaciones a priori (marcadas a1…a9, q1…q3) son las más débiles pero también las más expuestas a error. El **filtro a priori** (**Ver › Banco de pruebas a priori**):

- retiene las decodificaciones AP más débiles que el umbral (por defecto −22 dB) y las escribe solo en ALL.TXT;
- las muestra con la marca **[PSK]** cuando el emisor está activo en PSK Reporter en los últimos 5 minutos, o **[BIS]** cuando el mismo mensaje vuelve en un periodo posterior;
- **muestra siempre enseguida** los mensajes para usted de la estación con la que está en QSO.

Desde 50 MHz el filtro está apagado por defecto (casilla «También desde 50 MHz»). La ventana del banco de pruebas muestra estadísticas y permite mostrar a mano las líneas retenidas (marca **[MAN]**, nunca pasada a la secuencia automática) o fiarse de un emisor durante la sesión.

### Cómo funciona, paso a paso

Un mensaje FT8 o FT4 tiene 77 bits: 29 para el primer indicativo, 29 para el segundo y 19 para el resto (reporte, locator, RR73 y tipo de mensaje). Quien transmite añade 14 bits de control y 83 de corrección: 174 en total. El decodificador trabaja así:

1. Primero lo intenta sin ninguna ayuda. Si lo consigue, la línea sale sin sigla.
2. Si no, supone una parte del mensaje, por ejemplo los dos indicativos, como si la hubiera recibido perfectamente, y busca solo el resto.
3. Comprueba el resultado: debe concordar con la señal y con los 14 bits de control. Si no, no sale nada. El control puede fallar: por azar pasa un intento de cada 16.384, y los intentos son muchos. De ahí vienen las líneas falsas.
4. Si la comprobación pasa, la línea sale con la sigla de la ayuda usada.

| AP | Bits supuestos | Bits por leer |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | ninguno: solo comprueba si ese mensaje está |

Según los autores de WSJT-X, el AP hace ganar hasta 4 dB, con alguna decodificación falsa más. **a7** y **a8** trabajan de otro modo: comparan la señal con una lista de mensajes completos y se quedan con el más parecido.

### Qué ayudas prueba en cada momento del QSO

Depende del mensaje elegido (Tx1…Tx6), porque así el decodificador sabe qué respuesta puedes esperar:

| Mensaje elegido | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 y a6 necesitan el indicativo del DX en su casilla. a7, a8 y a9 tienen reglas propias, en la tabla de las siglas.

### Cuándo el AP no puede ayudar

- **Casilla del DX vacía o equivocada.** Vacía: a3…a6 no se prueban. Equivocada: el decodificador busca la estación que no es, y una línea falsa llevaría justo ese indicativo. Limpia la casilla al acabar el QSO.
- **Lejos de tu frecuencia.** a3…a6 se buscan solo cerca de tu frecuencia RX (en FT8 también TX): si el DX se ha movido, muévete tú también.
- **Habilitar AP apagado**, o indicativos compuestos: con el decodificador de WSJT-X algunas ayudas no se prueban.

### Cómo juzgar una línea AP

Mira la parte **leída**, no la supuesta: en «IC8TEM K1ABC R-15 a3» el decodificador solo ha leído «R-15». Fíate si la estación ya estaba ahí, con frecuencia y DT parecidos, y si el mensaje es el que esperas en ese punto del QSO. Duda de un indicativo nunca oído, de un locator que no cuadra con el país o de un DT raro. En la duda espera otro periodo: un mensaje verdadero suele repetirse, uno falso casi nunca.

### Qué significa cada sigla

La sigla dice **qué ha dado por conocido el decodificador**: esa parte del mensaje no la ha leído de la señal, la ha supuesto. El resto (los «???») sí lo ha leído. Cuantas más partes da por conocidas, más señales débiles salen, pero más fácil es que la línea sea errónea.

En FT8 trabajan dos decodificadores: el **multihilo** (por defecto, viene de JTDX) y el de **WSJT-X** (con el multihilo apagado). Buscan las mismas cosas, con alguna diferencia escrita en la tabla. En los ejemplos usted es IC8TEM y en la casilla DX Call está K1ABC (locator FN42).

| Sigla | Qué da por conocido | Cuándo aparece | Cuánto fiarse, ejemplo |
|---|---|---|---|
| **a1** | «CQ ??? ???»: solo que es un CQ (en concursos «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | cuando llama CQ o no está en QSO, y después de su 73; con el multihilo también cuando llama a un DX o le envía el reporte | bastante: indicativo y locator se leen de la señal; compruebe un indicativo que nunca ha oído. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: su indicativo al principio | con el multihilo solo en los 2 minutos después de una transmisión suya; con WSJT-X cuando llama CQ, llama a un DX, envía el reporte o el 73 | bastante: alguien le llama, pero el indicativo de esa estación se lee de una señal débil: compruébelo. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: su indicativo y el del DX | durante el QSO, con un indicativo normal (sin `/` raras) en la casilla DX Call, solo cerca de su frecuencia RX o TX: dentro de 5 Hz en HF, 15 Hz en 6 y 4 m, 50 Hz desde 144 MHz (con WSJT-X siempre 50 Hz) | buena: solo queda por leer el reporte, la R o el locator. `IC8TEM K1ABC R-15 a3` |
| **a4** | todo el mensaje «IC8TEM K1ABC RRR» | después de enviar la R y reporte (Tx3) o RRR/RR73 (Tx4), a la misma distancia de la RX o TX que a3 | el decodificador solo comprueba que ese mensaje esté: suele ser correcta, pero en una señal debilísima puede ser falsa. `IC8TEM K1ABC RRR a4` |
| **a5** | todo el mensaje «IC8TEM K1ABC 73» | como a4 | como a4. `IC8TEM K1ABC 73 a5` |
| **a6** | todo el mensaje «IC8TEM K1ABC RR73» | como a4 | como a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | los dos indicativos de una línea decodificada 30 s antes (mismo periodo, par o impar), en la misma frecuencia y con el mismo DT. El decodificador prueba todas las continuaciones posibles (reporte, R y reporte, RRR, RR73, 73, locator) y se queda con la más clara; si la línea anterior era un CQ solo prueba el mismo CQ. Vale para todas las estaciones, no solo para su QSO | solo FT8. Normalmente desde la fase tardía (decodificador MSHV), como «a7 (L)», incluso con AP apagado; en el decodificador principal solo con el multihilo apagado, con AP encendido y fuera de Fox/Hound | media: si la estación ha dejado de transmitir o ha cambiado de frecuencia, puede ser un «fantasma» de la línea anterior. Para el filtro a priori una a7 no confirma otra a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | una lista de mensajes completos entre usted y el DX: «IC8TEM K1ABC» solo o con reporte (de −30 a +30), R y reporte, RRR, RR73, 73 o locator, y «CQ K1ABC FN42» | solo FT8, solo en su frecuencia RX (±5 Hz), con indicativo **y** locator del DX en las casillas, AP encendido, fuera de Fox/Hound, y solo si en ese periodo no ha salido ninguna línea a menos de 3 Hz de su frecuencia RX | el decodificador elige el mensaje de la lista más parecido a la señal. Sirve para cerrar un QSO difícil; con el «?» es poco segura. `IC8TEM K1ABC R-18 a8` |
| **a9** | las demás ayudas del multihilo: el CQ del DX que sigue, con su locator («CQ K1ABC FN42»), los RR73 y 73 de ese DX hacia cualquiera («??? K1ABC RR73»), también con un indicativo compuesto; los mensajes de su QSO esperados cerca de su frecuencia RX; las ayudas en Hound. También las líneas de la decodificación de banda ancha (MSHV) con un tipo de AP de 9 o más | FT8, decodificador multihilo | la menos segura: compruébela siempre antes de responder. `W1XYZ K1ABC RR73 a9` |
| **aN d** | como aN (por ejemplo «a3 d»): línea recuperada con la deriva y encontrada con esa ayuda a priori | FT8, recuperación de la deriva (desde 144 MHz), con AP activado | como la sigla aN; el filtro a priori la retiene como las demás líneas AP. `IC8TEM K1ABC -15 a3 d` |

En Q65 la sigla empieza por **q**:

| Sigla | Qué da por conocido | Cuánto fiarse, ejemplo |
|---|---|---|
| **q0** | nada: decodificación normal, no a priori | como una línea sin sigla. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | como a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | como a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», o una lista de mensajes completos entre usted y el DX, como a8 | como a3 o a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», después de enviar la R y reporte | como a4 (rara) |
| **q5** | la lista de q3, buscando también la deriva de la señal | como a8 (rara) |

La cifra después de la sigla Q65 cuenta los periodos sumados con el promedio («q32» = q3 en 2 periodos). El «#» final significa que la estación (en modo pile-up Q65) indica que ha copiado la última transmisión de su corresponsal. El filtro a priori trata q1…q5 como a1…a9; q0 no.

Otros signos en la misma columna:

- **?** después del mensaje, texto gris: decodificación AP de baja calidad o señal al límite en FT8 y FT4 (en FT4 el motor sensible está siempre activado desde la 1.19.0). Una a8 lo lleva cuando el parecido con el mensaje elegido es escaso. Una a7 no lo lleva nunca.
- **(L)**: la línea viene de la fase tardía; puede seguir a una sigla («a7 (L)»). Sola no es una ayuda a priori.
- **d**: línea recuperada con la deriva (véase «Deriva (desde 144 MHz)»). Si se encontró con una ayuda a priori, la sigla va antes de la «d» («a3 d», véase la tabla) y el filtro a priori la retiene como las demás líneas AP.

En los otros modos: **FT4** solo tiene a1, a2, a3 y a6 (a3 y a6 solo a menos de 50 Hz de su frecuencia RX, sin AP en Fox/Hound); **FST4** tiene a1, a2, a3 y a6; **JT65** con AP tiene «aN», con una cifra más si usa el promedio. En Hound y en los concursos el contenido de a1…a6 cambia un poco (por ejemplo a1 = «CQ TEST ???»), y en Hound el multihilo marca a9 gran parte de sus decodificaciones AP.

## Ruido e interferencias

- **NB2** (FT8, «con y sin»): una pasada con el noise blanker y otra sin él.
- **AGC −60 dB**: si la radio no permite cambiar el AGC por CAT, hay una atenuación RX por software ajustable por banda.

# Colores, notificaciones y filtros

## Colores de las líneas

Los colores siguen a JTDX: **el color siempre se aplica a toda la línea**.

- El **texto** indica el tipo de mensaje: CQ en negro, mensajes para usted en rojo y negrita, líneas de su DX con otros en gris.
- El **fondo** indica qué es nuevo: DXCC, cuadrícula, prefijo, indicativo, también «en la banda» o «en el grupo de bandas».
- **Ya trabajados**: tachados.
- Los colores se usan en todas las líneas, también en los informes, RRR y RR73.

El orden de prioridad y los colores se cambian en **Ajustes › Colores**, para todas las bandas o por grupos (HF, VHF, UHF, Up).

### Tema oscuro: líneas grises y líneas en negrita

En los temas oscuros el texto normal es casi blanco, por eso el gris y la negrita se notan más que con el tema claro. No son fallos: dicen qué es la línea.

- **Gris** (color «otros mensajes estándar», #9eb3a9 por defecto en el tema oscuro, se cambia en Ajustes › Notificaciones):
  - **tu DX** (el indicativo del campo DX) está en QSO con otra estación: sus líneas pasan a gris, así ves que está ocupado y que no hay que pulsarlas;
  - con **«colorear cada línea»** activado, todas las líneas de QSO entre otros (reportes, R-xx, RR73) que no son CQ o 73;
  - las **decodificaciones dudosas** (a priori con «?»), en el color «dudoso».
- **Negrita**:
  - los mensajes **para ti** (tu indicativo primero), en el color «mi indicativo» (verde claro en el tema oscuro, rojo oscuro en el claro), como en JTDX;
  - las líneas que traen una **novedad** (DXCC, cuadrícula, prefijo o indicativo nuevos): toda la línea toma el fondo del color de la novedad.

Las líneas CQ y 73 tienen el color de texto «CQ» (casi blanco en el tema oscuro, negro en el claro) y el fondo de la novedad, si la hay.


## Trabajado por grupo de bandas

En la tarjeta Filtros, **«Trabajado = todo el grupo de bandas»**: un indicativo trabajado en una banda del grupo (HF 1,8–28 MHz, o desde 50 MHz) cuenta como trabajado en todas. Desde 50 MHz un DXCC o cuadrícula nuevos en la banda siguen por trabajar.

## Notificaciones

**Ajustes › Notificaciones** tiene los cuatro elementos de JTDX: otros mensajes estándar, RR73/73, texto y fondo invertidos, y las **marcas** (rojo/azul, ocultar el carácter AP). Los **avisos sonoros** están apagados por decisión.

## Filtros

- **Herramientas › Filtros: DXCC, cuadrículas, continentes…**: continentes como botones, DXCC y cuadrículas que mostrar u ocultar, «solo nuevos», y el botón **ocultar mi continente** (tomado de su indicativo, como en JTDX). Las líneas filtradas se quedan en ALL.TXT; **las líneas para usted siempre pasan**.
- **Filtros de mensajes** (como en JTDX): ocultar texto libre, mensajes de concurso y de telemetría.
- **Solo estaciones LoTW** y **Ocultar estaciones que no usan LoTW**.
- **Filtros UDP** (desactivados por defecto): solo los CQ y los mensajes para usted van a JTAlert, GridTracker y similares, nunca las decodificaciones dudosas. Desde la 1.19.0 las líneas ocultas por los otros filtros se envían igualmente.
- **Bypass** (cabecera de Actividad en la banda): lo muestra todo por un momento; nunca está activo junto con Filtros y CQ/73.
- **Highlight callsigns, grids and countries** (resaltar indicativos, cuadrículas y países) como en JTDX: las líneas que busca en mayúsculas cursivas de su color, sin ocultar nada.
- Quien le llama está siempre en **rojo** (fondo rojo, texto negro) en todas las vistas.
- **☰ › Decodifica › Lines to show › Hide partially transmitted messages** (líneas que mostrar › ocultar los mensajes transmitidos a medias; desde la 1.11.0, como en JTDX): si cambia de mensaje en los 2 segundos siguientes al inicio de la transmisión, la línea del mensaje enviado a medias se sustituye por la nueva.

# Hacer un QSO

## Doble clic y primer mensaje

Un **doble clic** en una decodificación prepara el QSO. Puede elegir empezar con **Tx1** (indicativos y locator) o directamente con el **reporte** (Tx2). Con un **clic derecho** en una línea elige «Llamar con el locator (Tx1)» o «Llamar con el reporte (Tx2)» solo para ese QSO.

Con indicativos compuestos o no estándar Tx1 es obligatorio. En Fox/Hound decide el doble clic; con Multi Answer activado, el doble clic pone la estación en cola.

## Secuencia automática

- Funciona como en WSJT-X, más la regla de JTDX: si la estación llamada no responde y responde una estación llamada en los últimos 2 minutos, la secuencia automática **la sigue** (líneas `W2` en el registro). No vale bajo Multi Answer por slots.
- La TX no arranca si es demasiado tarde: en FT8 dentro de 4,5 s desde el inicio del periodo, en FT4 dentro de 1,8 s. Más allá, el mensaje truncado ya no podría decodificarse.
- El QSO se registra como en WSJT-X. Con Multi Answer el mismo indicativo no se registra dos veces en 10 minutos.
- **TX CQ**: la frecuencia del CQ de al lado solo se puede escribir con **TX CQ** activado. Con un indicativo compuesto fuera de la lista corta **TX CQ** está en gris; desde la 1.11.0 se pone gris enseguida, también al cerrar los Ajustes o al cambiar de subperfil.

## Buscados y DXpediciones

**Accesorios › FT8/FT4 › Listas de buscados (W&P) y DXpediciones…**: indicativos, prefijos (con `*`), entidades DXCC y locators. Las líneas coincidentes toman su color. Cuando registra un QSO con una estación buscada, sale sola de la lista. Fox, Hound, SuperFox y SuperHound se eligen en **☰ › Automation › DXpedition (Fox/Hound)** (también en *Decodifica › Modo*); un botón rojo muestra el estado. Al salir de FT8, Fox y Hound se apagan junto con Activar TX.

# Multi Answer

**Multi Answer** (del MSHV de LZ2HV) responde a varias estaciones: una tras otra, o juntas en **slots simultáneos** como el Fox de WSJT-X. Actívelo con **Accesorios › FT8/FT4 › Multi Answer** o **☰ › Automation › Multi Answer**; las opciones están en **Opciones de Multi Answer…**. Desde la 1.19.0 está siempre apagado al arrancar NBMODES: hay que activarlo cada vez.

## La cola

Las estaciones que le llaman entran en una cola, ordenada así:

1. las estaciones con **«Responder ahora»** (clic derecho en una línea);
2. las estaciones **a mitad de QSO** (ya le han enviado R+reporte o RRR);
3. luego según su elección: novedades (DXCC, cuadrícula), la más lejana, la más fuerte o el orden de llegada.

Las estaciones ya trabajadas se saltan. Doble clic en una línea = ponerla en cola; Ctrl+clic = quitarla. Si cliquea una estación que no le llamaba, el QSO empieza desde Tx1.

## Slots simultáneos y mensajes compuestos

- Con varios slots, las señales se suman a 60 Hz de distancia, como el Fox. Dos estaciones reciben respuesta juntas con el mensaje compuesto **SMSG** («C1 RR73; C2 <YO> reporte»), solo con indicativos estándar.
- Los indicativos compuestos o no estándar se envían entre **< >** como hace WSJT-X.
- Con menos QSO que slots, un **slot libre llama CQ** (como en MSHV).
- Las marcas de slots y cola se ven en el espectro.

## Límites y desbloqueo

Sin desbloqueo, varios slots solo se permiten en HF a más de 4 kHz de las frecuencias estándar. En VHF (≥ 50 MHz), cerca de las frecuencias estándar y con FT8 Activity hay **1 slot**. La casilla **Desbloquear** (como en MSHV-IC8TEM) quita estos límites: úsela con criterio.

## Fase tardía y Multi Answer

- Una llamada hallada por la fase tardía dentro de 3 s, con la cola vacía, recibe respuesta enseguida en el mismo periodo.
- Las decodificaciones lentas de periodos pasados **van siempre a la cola** para el periodo siguiente.
- Multi Answer solo se detiene con Detener TX, el vigilante o un error. Cada elección está en el registro (líneas `MULTI ANSWER`).

# Caza W&P+

La **Caza W&P+** (de los derivados de WSJT-Z) busca estaciones interesantes y las llama sola. Actívela con el botón **Caza W&P+** de la tarjeta QSO (también en **☰ › Automation**); el botón ⚙ abre las opciones.

- **Cola prioritaria**: Ctrl+doble clic en una línea (▶ n al final de la línea).
- **Elección de la siguiente**: DXCC, cuadrícula o banda nuevos, con SNR, LoTW, continente («fuera de mi continente») o «la más lejana»; primero las que le oyen en PSK Reporter (📶).
- **Pounce**: hasta 8 llamadas a una estación, luego pasa a otra; nunca dos veces la misma estación en la banda.
- **Auto CQ**, **Auto Answer** (quien responde a su CQ va justo después de la cola), alternancia, límite de QSO, escucha sin TX, RR73 rápido, parada por inactividad.

La Caza y Multi Answer **no funcionan juntos**: al activar uno se apaga el otro. FT8 Activity también apaga la Caza. Cada elección está en el registro (líneas `CACCIA`).

# FT8 Activity de los miércoles

Para la velada de **ft8activity.it**: **Accesorios › FT8/FT4 › FT8 Activity de los miércoles**.

- Al activarla, elija la **hora de inicio de la velada**: los QSO anteriores no cuentan como ya trabajados. El log no se modifica.
- Un solo slot, sin SMSG. El marcador cuenta QSO, multiplicadores (cuadrículas de 4 caracteres) y puntuación.
- Al activarla NBMODES comprueba **CALL3.TXT** y lanza todas las actualizaciones (LoTW, CALL3, locators que faltan desde G7VRD) con un resumen.
- **Día y hora** (*Opciones de FT8 Activity…*): siempre se recomienda **miércoles 17:00–21:00 UTC**, que es también el valor por defecto; se pueden elegir otros días y horas, siempre en UTC. Si está activada al arrancar pero hoy no es el día elegido, queda apagada ese día y vuelve sola la vez siguiente.
- **Extracto ADIF para enviar**: a la hora de fin aparece el resumen de la velada con la pregunta «¿Quieres el extracto ADIF del registro para enviar?»; la misma pregunta es una casilla en la ventana de cierre del programa. Si responde que sí, elige dónde guardarlo (`FT8Activity_<date>_<call>.adi`) y el archivo se abre. Con «Detener FT8 Activity sola a la hora de fin» se detiene también el marcador.
- **Locator del QSO**: con la actividad activada, el locator registrado sale de la comparación de las fuentes, en este orden: decodificaciones, chat ON4KST (si está conectado), PSK Reporter, cluster DM4X. Una fuente inferior solo puede afinar el locator de 6 caracteres dentro del mismo cuadrado. La comparación está en el registro detallado (líneas «FT8 Activity, locatore»).

# Meteor scatter

## MSK144

- **Periodo T/R por banda**: 30 s en 2 m, 15 s en 6 y 4 m (ajustable). Los mensajes cortos **Sh** están apagados por defecto. **F Tol** está al máximo por defecto (500 Hz).
- **Todos los pings**: cada ping con su propio SNR, como en MSHV.
- **Decodificadores MSK144** (*Decodifica › Decodificadores MSK144*): **Automático** (por defecto) usa siempre WSJT-X y MSHV juntos, también en los PC lentos; también puede elegir WSJT-X + MSHV, solo WSJT-X o solo MSHV. Con los dos, las líneas se marcan **(W)**, **(M)** o **(WM)** si ambos las encuentran. Los dB de MSHV se convierten a la escala de WSJT-X.
- **Archivos WAV**: con «Guardar decodificados», un WAV corto por cada ping decodificado (0,5 s antes y 1,5 s después), no el periodo entero.
- **ZAP y NB2**: quitan las portadoras fijas y los impulsos cortos sin tocar los pings.
- En los modos MS el **AGC debe estar apagado**: NBMODES lo pide con una ventana y lo apaga por CAT cuando puede.

## Pantalla MS

En los modos meteor scatter se abre la **pantalla MS** (en lugar del Gráfico rápido de WSJT-X):

- ampliación del ping y periodo entero con cascada y curva de potencia;
- líneas rojas en las decodificaciones y **lista de todos los pings del periodo**, también los no decodificados (línea gris con «—»): **doble clic** en un ping no decodificado = decodificarlo, clic derecho = ventana estrecha o doble;
- bajo la lista la **estadística de la sesión**: periodos con pings, pings hallados y decodificados (%), líneas, duración media y máxima, mejor señal;
- **clic izquierdo** en un ping = decodificación estrecha, **clic derecho** = decodificación más ancha, siempre a la profundidad máxima;
- casilla **Auto (red neuronal)**: una pequeña red reconoce meteoros, aviones, chispas y portadoras y elige sola las zonas que decodificar de nuevo, con una fracción de la CPU.

Desde la 1.11.0 la ventana de la pantalla MS es un tercio más pequeña, con el mismo tamaño de texto.

## FSK441, JTMS, ISCAT, JT6M, FSK315 y MSKMS

Estos modos usan los **decodificadores y generadores de MSHV** dentro de NBMODES, en recepción y en transmisión. El modo se elige en la pantalla MS. Las líneas van a la Actividad en la banda y a ALL.TXT con el nombre del modo. El decodificador de MSHV ya muestra todos los pings.

## Puntos calientes

En las líneas de los modos MS aparecen los **ángulos de los puntos calientes** A y B (acimut directo ± δ, tabla AMS), como en MSHV.

## Macros como en MSHV

Las macros Tx1–Tx7 como en MSHV (también para MSK144, FT8, FT4, Q65 y JT65) están en la pestaña **Macros de TX** de los Ajustes; **☰ › Herramientas › MS macros (as MSHV)…** (macros MS como en MSHV) la abre. Las macros por defecto dan los mismos mensajes que antes.

# EME

- **Q65 Pile-up** (*Decodifica › Q65 Pile-up (DXpedición EME)*): lista de llamantes en la tarjeta Q65, clic = llamar, # = le ha copiado, FTOL múltiple.
- **Ventana EME…** (*Accesorios › EME*): tabla de spots VHF+ con acimut y elevación de la Luna para usted y para el DX, Dgrd y la marca ✓ cuando la Luna es visible para ambos. Doble clic = indicativo DX.
- **Abrir chat EME (emechat.com)**: se abre en el navegador externo (Edge). Si Edge o WebView2 dan problemas, use **Reparar Edge / WebView2…**.
- **Temperaturas de ruido EME…**: la temperatura de ruido del receptor por banda, usada en el cálculo del Dgrd.

# VHF: tropo, aviones, chat y rotor

## Aircraft scatter

**Accesorios › Aircraft scatter**: desde 144 MHz, con el locator del DX, NBMODES lee las posiciones de los aviones (adsb.fi, OpenSky como respaldo) y le avisa cuando un avión cruza el volumen común. La ventana muestra avión, altitud (FL y metros), inicio y duración de la ventana y el Doppler. Las opciones excluyen los aviones bajo su horizonte y los de ángulo de llegada demasiado alto; puede enviar las ventanas al DX por KST. La ventana **☰ › Herramientas › Aircraft data (exchange with the services)…** (datos de aviones, intercambio con los servicios) muestra cada intercambio con adsb.fi, VHF e Superiori y OpenSky.

## Chat KST

**Accesorios › Chat & Cluster › Chat KST…**: cliente ON4KST en tres paneles (mensajes, estaciones, escritura), con distancia y acimut de cada estación, un punto de avión (morado = ahora, rojo = dentro de 3 minutos) y un cuadrado verde si la estación está confirmada en PSK Reporter. La contraseña queda solo en el almacén de credenciales de Windows. En 160/80 m usa la sala Low Band.

## DX cluster

**Accesorios › Chat & Cluster › DX cluster…**: ventana con filtros de banda y modo; clic = QSY e indicativo DX, doble clic = llamar. Desde el clic derecho en una decodificación puede enviar un spot al cluster o a DXSummit (siempre con confirmación). La ventana **Telnet cluster** muestra el texto del servidor.

**Cluster DM4X** (dm4x.ddns.net:8500, spots de PSK Reporter): se conecta solo cuando el subrayado de PSK Reporter está activado, con su indicativo y «-7». Quien le spotea queda subrayado en amarillo enseguida, durante 30 minutos; el locator de 6 caracteres declarado por quien hace el spot corrige CALL3.TXT. La conexión se espera hasta 60 s, y los nuevos intentos se hacen a partir de 60 s.

## Quién me oye y aviso tropo/Es

- **Accesorios › Ventanas › Quién me oye (PSK Reporter)…**: país, estaciones, distancia, SNR y acimut de la última media hora.
- **Aviso tropo/Es**: si sus decodificaciones muestran distancias de más de 800 km en 2 m o de más de 1500 km en 6 m, NBMODES le avisa con la dirección y las estaciones. Solo usa sus decodificaciones, sin red.

## Rotor

**Herramientas › Rotor (rotctld)…**: con el servidor rotctld de Hamlib, un doble clic en una decodificación gira la antena hacia el DX; un aviso indica cuando el DX está fuera del lóbulo. Para el aircraft scatter está también PstRotator por UDP (puerto 12040). **☰ › Herramientas › Station (rotator, power, SWR)…** (estación: rotor, potencia, ROE) reúne el rotor (girar, parar, hacia el DX, camino largo) y el medidor de potencia de la radio en una sola ventana. En los modos meteor scatter el rotor puede apuntar a los puntos calientes A/B.

# Satélites y crossband

**Herramientas › Crossband RX/TX (satélites, split)...** sirve para recibir y transmitir en bandas distintas:

- **QO-100** (FT8/FT4, no inversor);
- **RS-44** (inversor: la subida va en LSB);
- **160 m Asia** (split 1840/1908 kHz);
- un **par personalizado**.

Cómo funciona:

1. Hace falta **Operación en "Split" «Equipo» o «Fingir "Split"»**: RX y TX van a la radio por separado.
2. Los osciladores de transverters, conversores o LNB van en **Ajustes › Frecuencias**: desplazamiento RX en la banda de bajada, desplazamiento TX en la banda de subida.
3. El par solo está activo cuando el dial RX está cerca de su frecuencia. Bajo la frecuencia aparece «⇄ TX … MHz» (naranja si la TX sería rechazada).
4. **La transmisión nunca es automática** y se rechaza si la radio no está en la frecuencia TX calculada o la subida está fuera del transpondedor.
5. El QSO se registra como lo quiere LoTW: subida en FREQ/BAND, bajada en FREQ_RX/BAND_RX, PROP_MODE SAT y SAT_NAME.

La **corrección RX** compensa la deriva del LNB de QO-100: ajústela hasta que la baliza caiga donde debe.

# SDR y escucha de banda ancha

## Fuentes SDR

**Archivo › Fuente de recepción SDR…** conecta un SDR en lugar (o junto) al audio de la radio:

- **SDRplay** (RSP1 y familia) con la API de SDRplay instalada aparte;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** para HDSDR, incluida la salida I/Q del IC-7610 con la DLL de Icom; la DLL debe tener la misma arquitectura que NBMODES (DLL de 64 bits con la versión x64, de 32 bits con la versión x86);
- **KiwiSDR** (I/Q o audio) por red, solo recepción;
- **SpyServer** (Airspy, HF+, RTL-SDR) por red, solo recepción;
- **RTL-SDR por red (rtl_tcp)**: dirección y opciones en el campo «Archivo o DLL», por ejemplo `192.168.1.20:1234 gain=30 ppm=-2`; vacío = 127.0.0.1:1234;
- **SDRangel** por la API REST.

Los SDR que NBMODES no controla directamente se controlan con SDRangel.

### Escucha doble

Desde el mismo flujo I/Q NBMODES puede escuchar **dos frecuencias a la vez** (por ejemplo MSK144 en 144,360 y FSK441 en 144,370), con dos decodificadores y dos pantallas MS. Sigue habiendo una sola transmisión, desde la radio.

## Escucha de banda ancha en HF

**Herramientas › Escucha de banda ancha en HF (SDR)…** decodifica muchos canales a la vez para encontrar dónde trabajan las DXpediciones:

- escriba las frecuencias separadas por comas, también con el modo (`14.074, 14.080 FT4, 14.090 FT8+FT4`), o use **Rellenar** para un canal cada 2,8 kHz en todo el segmento digital;
- los modos pueden ser FT8, FT4, FT2 o mixtos (FT8+FT4, FT8+FT4+FT2);
- la pestaña **DX oídos** resalta los DXCC nuevos; los spots al cluster o a DXSummit siempre piden confirmación; PSK Reporter es opcional y está apagado;
- la pestaña **DX alerts** (avisos DX) tiene una fila por cada DX que llamar, con las bandas y los modos en que se oye;
- una pequeña red neuronal mira el espectro de cada canal y da prioridad a los que tienen señal.

**¿Cuántos canales?** En un PC antiguo (2 núcleos, 4 GB): como mucho unos **8 canales FT8 o FT4, o 4 FT2, o 4 FT8+FT4**. En un PC reciente: hasta 20 canales FT8 o FT4. Si el PC no da abasto, la línea de estado dice «N periodos saltados».

# Log y servicios de red

- **Log ADIF**: como en WSJT-X. «Ya trabajado» se lee directamente del log ADIF.
- **QRZ Logbook y Club Log**: *Archivo › Log › Subida del log (QRZ, Club Log)*. Al final del QSO se sube; las credenciales quedan en el almacén; si una subida falla, queda en cola.
- **Opciones de JTDX** (apagadas por defecto): distancia en el comentario del QSO, doble clic que copia el indicativo, DX Call y Grid vacíos al salir.
- **Programa de bandas FT8**: una tabla de 24 horas UTC con la banda de cada hora; el cambio nunca ocurre durante la TX o un QSO.
- **CALL3.TXT y LoTW**: *Archivo › Listas y bases de datos* actualiza CALL3.TXT y la lista LoTW, también cada día, y rellena los locators que faltan desde G7VRD. El CALL3.TXT instalado con el programa ya contiene los locators fijos de los logs de IC8TEM (bloque `// [NBMODES-FISSI]`), vhf.csv y el call3 de JTDX; en el primer arranque de una versión nueva su CALL3.TXT se reescribe una sola vez (el anterior queda en CALL3.bak). Sus entradas manuales quedan por encima de todo. Desde la 1.11.0 CALL3.TXT se lee en una fracción de segundo; los locators aprendidos se escriben como mucho una vez por hora y al cerrar, y mientras la lista se vuelve a leer la barra de estado muestra «Preparing the callsign list…» (preparando la lista de indicativos…).
- **Locators cambiados**: cuando una estación transmite un locator distinto del de CALL3 durante al menos 3 periodos en 2 minutos distintos, NBMODES lo actualiza. Una pequeña red aprende de los resultados reales y solo puede volverse más estricta.

# Herramientas de control

## Registro detallado

Cada versión de prueba escribe el registro detallado `NBMODES-verbose.log` en la carpeta de datos (`%LOCALAPPDATA%\NBMODES-IC8TEM`), con las horas en **UTC**. Contiene las características del PC, cada decodificación, cada elección de la secuencia automática, de Multi Answer, de la Caza y de la fase tardía, cada opción cambiada (antes → después) y las medidas de recursos. Es lo primero que hay que enviar cuando algo va mal.

Las líneas antiguas van a la carpeta `verbose-archive`, un archivo por día; desde la 1.11.0 los archivos más antiguos que **Conservar en el archivo histórico** (30 días por defecto) se borran solos. El archivo actual nunca se borra.

## Informar de un problema

**Ayuda › Informar de un problema…** prepara un zip con el registro detallado, ALL.TXT y capturas de pantalla, para enviar a IC8TEM.

## Cuando NBMODES no responde

Desde la 1.11.0 NBMODES vigila su propia ventana. Si se queda congelado **60 segundos** (más tiempo justo después del arranque, con una ventana de diálogo abierta o durante operaciones largas), prepara solo el paquete de soporte y lo guarda en el **Escritorio** (o en Documentos), y luego abre la ventana **«NBMODES is not responding»** (NBMODES no responde) con el sitio donde ha puesto el paquete, para enviar a IC8TEM con unas palabras sobre lo que estaba haciendo. Elija **Wait** (esperar; si NBMODES se recupera, la ventana desaparece sola) o **Cerrar** (NBMODES se cierra enseguida). NBMODES nunca se cierra solo.

## Recursos

**Ayuda › Recursos (RAM y CPU)…** muestra RAM y CPU de cada proceso en porcentaje del PC. Por encima del 30 % (media de 60 s) salta un aviso. Las mismas medidas están en el registro (líneas `RISORSE`) cada 5 minutos.

## Actualizaciones automáticas

**Ayuda › Actualizaciones automáticas…** (solo en Windows): NBMODES consulta GitHub unos 90 segundos después de **cada arranque** y luego, mientras sigue abierto, **cada 24 horas**; si GitHub no responde, lo intenta de nuevo al cabo de una hora. **Comprobar ahora** funciona siempre. Mira solo las versiones oficiales. Descarga la versión nueva por sí solo, la comprueba (SHA-256) y pregunta «**Install now?**» (¿Instalar ahora?). Con **Install now** (instalar ahora) NBMODES se cierra y se reinicia **enseguida** con la misma radio, si la estación está en reposo. Si está transmitiendo, si Activar TX está encendido o si hay otra ventana abierta, un aviso le dice qué hacer; si no hace nada, la actualización empieza sola después de 2 minutos con la estación, el ratón y el teclado quietos; con **Más tarde** vuelve a preguntar en el siguiente arranque. Antes de instalar guarda una copia de seguridad y vuelve a la versión anterior si algo sale mal. La copia de seguridad (carpeta `.nbm-old`) se borra en el primer arranque correcto de la versión nueva; si la versión nueva no arranca, reinstale la anterior desde la página de versiones. Nunca interrumpe una transmisión. No hace falta ningún token de GitHub. Desde la 1.9.0 o la 1.10.0 instale la versión actual una vez a mano (véase «Cómo pasar a la 1.11.0»). La opción se llama **Check, download and verify by itself, then ask before installing** (comprobar, descargar y verificar por sí solo, y luego preguntar antes de instalar; activada por defecto).

## Archivos guardados

«Eliminar archivos guardados después de 30 días» y «Conservar los WAV guardados» borran solo los archivos con los nombres que les da el programa, nunca otros archivos de la carpeta. Desde la 1.19.0 los WAV guardados ocupan como máximo 5 GB, o el tamaño que usted elija en *Archivo › Guardar › Espacio máximo para los WAV guardados*.

## Banco de pruebas de los decodificadores FT8

**Ver › Banco de pruebas de los decodificadores FT8…** muestra, para cada periodo FT8, de dónde viene cada decodificación:

| Columna | Significado |
|---|---|
| Fecha y hora UTC, banda, MHz, modo | el periodo |
| Decodificador | *beta8* (decodificador de un hilo) o *multihilo* |
| Total | todas las líneas del periodo |
| b8 pasada 1, 2, 3 y total b8 | las tres pasadas del decodificador FT8 de WSJT-X 3.3.0-beta8 |
| SD | el decodificador SD del decodificador multihilo |
| BP+OSD | el LDPC normal del decodificador multihilo |
| FT8S | el decodificador FT8S del decodificador multihilo |
| Otras | recuperación de deriva, NB2, a7, a8 |

Las pasadas beta8 solo existen con el decodificador de un hilo; SD, BP+OSD y FT8S solo con el multihilo. Los totales están al pie de la ventana. Los mismos datos van al archivo **NBMODES-decoder-benchmark.csv** (junto a ALL.TXT, se abre con Excel o LibreOffice) y al registro detallado (líneas `BENCHMARK DECODER`). Las decodificaciones de la fase tardía no se cuentan aquí: tienen sus propias líneas `FASE TARDIVA`.

## JTDX en paralelo

**Herramientas › Pruebas y comparaciones › JTDX en paralelo (comparación)**: abre JTDX sin CAT ni PTT sobre el mismo audio y compara las decodificaciones periodo a periodo. Al cerrar todo vuelve a como estaba.

# Problemas frecuentes

| Síntoma | Qué comprobar |
|---|---|
| Ninguna decodificación | Tarjeta Estado: ¿hay audio? ¿Reloj rojo? (diferencia NTP de más de 0,5 s) |
| Decodificaciones tardías, periodos perdidos | *Decodifica › Potencia del PC*: deje la reducción de candidatos en Automática; cierre otros programas; mire las líneas `NBM decode load level` |
| «CAT: faltan respuestas» | Otro programa usa el mismo puerto CAT: conéctelo al servidor rigctld de NBMODES |
| La TX no arranca | ¿Vigilante vencido? ¿Demasiado tarde en el periodo (más de 4,5 s en FT8)? ¿Crossband activo sin split? |
| Banda rechazada por la radio | La radio no tiene esa banda: elija otra frecuencia o un transverter |
| Líneas AP que llegan tarde | Es el filtro a priori: espere la confirmación o baje el umbral en el banco de pruebas |
| La ventana no cabe en la pantalla | *Ver › Disposición de la ventana principal › Automática* y, por debajo de 1600×900, *Pantalla pequeña*; o la vista compacta o JTDX |
| No llegan las actualizaciones (1.9.0 o 1.10.0) | Instale la 1.19.0 una vez a mano con el instalador x64 o x86 de GitHub |
| Un segundo NBMODES no puede transmitir («solo escucha») | Otro NBMODES controla la misma radio: ciérrelo y reinicie este |
| La radio no responde, recuadro rojo tras 45 s | Desconecte el cable USB de la radio unos segundos (o apague y encienda la radio): NBMODES se reconecta solo |
| El programa se cierra o se bloquea | Si se congela 60 s, la ventana «NBMODES is not responding» (NBMODES no responde) prepara un zip en el Escritorio: envíelo a IC8TEM. Si no, *Ayuda › Informar de un problema…* y envíe el zip |

# Atajos útiles

| Tecla | Acción |
|---|---|
| F1 | Guía de usuario en línea de WSJT-X |
| F2 | Ajustes |
| F3 | Atajos de teclado |
| Ctrl+Mayús+M | Menú ☰ (todas las vistas) |
| Esc | Detener TX |
| Alt+F1…F6 | Activar TX y enviar Tx1…Tx6 |
| Ctrl+Mayús+P | Vista compacta |

La lista completa está en **Ayuda › Atajos de teclado** y **Ayuda › Comandos especiales de ratón**.

# Agradecimientos

NBMODES-IC8TEM es software libre (GPL-3.0) de **IC8TEM**, basado en:

- **WSJT-X** de K1JT, K9AN, G4WJS y el equipo WSJT;
- **JTDX** (colores, filtros, secuencia automática, traducciones);
- **MSHV** de LZ2HV (Multi Answer, modos meteor scatter, decodificadores FT8/FT4);
- **WSJT-Z** y sus derivados (Caza WP+);
- **VU2CPL** (ideas para la base común);
- **MadModem** de IZ6NNH (recuperación de la deriva).

Un agradecimiento especial a los **beta testers**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

y a todos los radioaficionados que prueban las versiones de prueba y envían sus registros.
