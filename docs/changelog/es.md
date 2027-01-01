# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · **Español** · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Novedades de la 1.19.0

### Decodificación

- **MSK144:** el decodificador de MSHV trabaja ahora también en MSK144, junto al de WSJT-X. Además: ayuda con los dos indicativos conocidos (marca «a2»), búsqueda de la señal débil que hay debajo de la fuerte y corrección de errores más profunda. Todo se añade a lo que ya se decodificaba.
- **FSK441:** una línea «(N)» entera con los dos indicativos correctos hace avanzar el QSO. Las líneas sin nada reconocible salen en gris. **No leídos: N** guarda los últimos 20 pings que no se leyeron: con un clic se vuelve a intentar.
- **FT8, más señales débiles:** más pasadas en la fase tardía, las más pesadas solo en los PC rápidos. Las señales al límite salen en gris con «?»: no inician ninguna respuesta automática y no van a PSK Reporter.
- **FT8, dB como en WSJT-X:** los reportes enviados a las estaciones fuertes son más altos que antes.
- **FT4:** una pasada más para las señales débiles y menos trabajo para el PC. El motor sensible está siempre activado y no hay nada que elegir.
- **QO-100 y satélites:** con **Recuperación de deriva** activada se recuperan las señales FT8 que se desplazan en frecuencia, desde 144 MHz. Desactivada por defecto, solo para PC rápidos.
- **Q65:** se ve cuántos periodos se han sumado en el promedio. En EME un aviso llega 10, 3 y 1 minuto antes del final de la ventana lunar común.
- **Cuánto fiarse de una línea:** deje el ratón quieto sobre una línea FT8 o FT4 y el texto emergente dice «segura», «buena» o «al límite».

### Seguridad en transmisión

- **Guardián del PTT** (Windows): un pequeño programa aparte suelta el PTT si NBMODES falla o se cierra a la fuerza.
- **TX sin el operador:** se detiene después de los minutos que usted elija. Desactivado por defecto, en Ajustes › General.
- **Decodificador que no vuelve a arrancar:** NBMODES sigue abierto, detiene la TX y lo intenta de nuevo a los 5, 15 y 60 segundos. En MSK144 puede seguir transmitiendo.
- **Multi Answer** está siempre apagado cuando arranca NBMODES.
- **Cierre durante un QSO:** puede elegir **Cerrar al acabar el QSO**.
- **Hound:** los minutos de llamada se fijan en los Ajustes.

### Ventanas

- **Menú siempre a la vista** (IK0NHT, Pierluigi): la casilla que lo ocultaba ya no existe.
- **Estaciones ya trabajadas tachadas en todos los mensajes** (IZ8EDJ, Oreste), no solo en CQ y 73.
- **Aviso «le llama»** (IZ0BTV, Simone): con «CQ: ninguno» se queda en pantalla mientras alguien le llama. Si hay varios avisos, se muestran por turnos.
- **Dos temas de alto contraste**, negro y blanco, y temas oscuros más legibles.
- **Ctrl y la rueda del ratón** cambian el tamaño de las decodificaciones. Las líneas alternas están en el menú Ver.
- **Doble escucha** (IK0NHT): «[S]» marca las líneas que solo ha oído el SDR. La escucha de banda ancha llega también a 160 y 80 metros.

### Log, red y archivos

- **eQSL, QRZ y Club Log:** sin red los QSO esperan y salen solos. **No enviados**, en la ventana Log, dice cuáles faltan y por qué. Después de una corrección NBMODES pregunta si quiere enviar el QSO de nuevo.
- **Contraseña de eQSL** en el llavero del sistema, ya no en texto claro. Si vuelve a una versión anterior, tendrá que escribirla de nuevo.
- **Estados de EE. UU. por banda:** una tabla de los estados trabajados y confirmados, en el menú de la ventana Log.
- **JTAlert y GridTracker** reciben también las líneas ocultas por los filtros. Otro programa ya no puede cerrar NBMODES.
- **KiwiSDR:** lo que oye ya no va a PSK Reporter ni a LiveCQ.
- **Archivos WAV guardados:** como máximo 5 GB, o el tamaño que usted elija. La primera vez llega un aviso tres días antes de borrar nada.
- **Últimos 10 minutos de audio** para decodificar de nuevo. Desactivado por defecto.
- **Ajustes dañados:** NBMODES recupera por sí solo la copia de un día anterior y se lo dice.
- **Configuraciones de WSJT-X** que se pueden importar como perfiles completos.

### Más ligero

- Los motores de MSHV ocupan 71-78 MB menos de memoria, y el registro se escribe en el disco mucho menos a menudo.

Estas funciones se han probado en un PC, todavía no en el aire. Si las usa, díganos cómo le ha ido.

---

## Novedades de la 1.18.0

### QSO y decodificación

- **Multi Answer, TX que se quedaba apagada** (IZ0BTV, Simone): NBMODES vuelve ahora solo al CQ, también cuando la otra estación no recibe su RR73 y repite el reporte. El registro indica por qué se apagó la TX. El RR73 se envía de nuevo enseguida, también con «CQ:» desactivado.
- **Multi Answer con varios slots** (IW0QOX, Andrea): las estaciones que ya cerraron el QSO reciben 73, no otro RR73.
- **Locator dudoso:** en FT8 y FT4 una marca «⚠» señala un locator lejos del país del indicativo. La línea se mantiene, pero no cuenta como cuadrícula nueva.
- **Indicativo y locator sin CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» ya no sale como Japón; el país es el del indicativo.
- **Doble clic en el 73 de un indicativo compuesto** (IZ7NLJ): en una línea como «IU5SEY/7 \<E21EIC\> 73» ahora se llama a E21EIC. Antes se mantenía el DX anterior, que recibía el 73.
- **MSK144:** un intento más en los pings en los que la fase de la señal se desplaza. Se añade al decodificador anterior sin cambiarlo.
- **FSK441, segundo decodificador (N):** ahora está activado por defecto, y se activa una vez también para quien actualiza. Si lo desactiva, queda desactivado.
- **FT8, menos reportes erróneos:** han desaparecido los que el decodificador arrastraba del periodo anterior.
- **Aviso Hound:** un mensaje le avisa si Hound o SuperHound está activado en la frecuencia de llamada normal de FT8.

### Ventanas

- **Ventanas que se adaptan mejor:** con el mismo tamaño el aspecto es siempre el mismo, y los botones se estrechan en lugar de salirse del borde.
- **Los mismos mandos en todas las vistas.** Los de un solo modo se muestran únicamente en ese modo.
- **Contador de QSO y cuadrículas** para el modo en uso.
- **Ventana Log ordenada por fecha y hora** (IC8FAX).
- **Color en todas las líneas** (IK3BNO, Emiliano): activado de serie, y una vez también para quien actualiza.
- **Cascada con la escala arriba** (IC8AIK, Mario): opcional, en el botón de líneas y hora del espectro.
- **Temas oscuros:** el verde de «ya trabajado» es más oscuro y el texto se lee.
- **Indicativos entre \< \> más pequeños** (IZ7NLJ): una opción del menú Ver, desactivada por defecto. Las líneas largas ocupan menos sitio y el país se lee mejor.
- **Lista de frecuencias** (IZ7NLJ): en Ajustes › General se eligen la letra y la alineación. La página Frecuencias tiene tres pestañas internas y los filtros Banda y Modo, y se lee incluso a 1024x768.
- **Vista JTDX** (IZ7NLJ): la barra entre las dos ventanas de decodificaciones se puede arrastrar más a la derecha.

### Radio y SDR

- **Clic en el modo** (IK0NHT, Pierluigi): devuelve la radio al modo de datos si otro programa la dejó en LSB o CW.
- **IC-7610 como SDR** (IK0XBX): una sola entrada, «IC-7610 (automático)», encuentra sola el camino correcto.
- **KiwiSDR y SDR en red:** pegue la dirección de la página web; se conservan los últimos receptores usados y los favoritos.
- **MAP65 y QMAP con más receptores:** RTL-SDR, Airspy, HackRF, SoapySDR y HPSDR, también con dos antenas. Linrad funciona como antes. Siguen a la radio incluso con el SDR en su salida de FI.
- **Banda ancha en pestañas** (IK0NHT): HF y 50 MHz, VHF con transverter, MAP65 y QMAP, cada uno con sus propios canales.
- **MSKMAP, experimental:** un programa aparte que decodifica MSK144 en toda la anchura del SDR. Con un doble clic en una estación NBMODES va allí con el indicativo ya puesto; la TX la activa usted.
- **Perfiles** (DK5EW): el indicativo y el locator ya vienen rellenados, y un botón crea el perfil para otra radio. **Convertir en perfil para una radio…** da radio y audio propios a un perfil que solo cambiaba el indicativo.

### Red y log

- **LiveCQ de N6NU:** puede enviar sus decodificaciones y leer las de los demás. Desactivado por defecto.
- **DX cluster** (IC8FAX): tipo de letra a elegir, ajustes en la misma ventana, spot automático de cada QSO (desactivado por defecto).
- **LoTW** (DD0VF, Steffen): una fecha final a elegir, y las opciones también se abren desde los Filtros.
- **QRZ y Club Log** (IU8MHG, Gianni): se eliminan los espacios copiados con la clave, y la clave se puede volver a escribir desde el menú.
- **Importar QSO de Log4OM y CQRLOG:** frecuencia, día y hora correctos. Si ya había importado de CQRLOG o de otro registro SQLite, borre esos QSO antes de volver a importar; si no, saldrán duplicados.
- **Estado de EE. UU. más exacto:** cuando una cuadrícula abarca varios estados se usa el locator de CALL3, y el estado va también al log. **Completar los estados de EE. UU. que faltan…**, en el menú de la ventana Log, completa los QSO antiguos: antes muestra las cifras y pregunta.
- **Archivos WAV guardados** también durante **1 día** solo: Archivo › Guardar › Conservar los WAV guardados.

### Más ligero

- El guardado de CALL3.TXT cada hora pasa de unos 3,5 a 0,3 segundos. El panel de mandos ya no se vuelve a medir en cada inicio y fin de TX. Fuera de FT8 y FT4 se liberan unos 50 MB.

Estas funciones se han probado en un PC, todavía no en el aire. Si las usa, díganos cómo le ha ido.
