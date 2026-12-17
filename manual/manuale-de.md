---
title: "NBMODES-IC8TEM — Benutzerhandbuch"
subtitle: "Version 1.5.0 · Dezember 2026"
lang: de
toc-title: "Inhalt"
---

# Was NBMODES ist

NBMODES-IC8TEM ist ein Programm für die digitalen Betriebsarten des Amateurfunks. Es basiert auf **WSJT-X 3.3.0-beta8** (K1JT und das WSJT-Team) und behält alle seine Modi und Decoder. Dazu kommen Funktionen aus **JTDX** und **MSHV** (LZ2HV) und weitere, die eigens für VHF, Meteorscatter, EME und KW-DX geschrieben wurden.

Das Programm ist **auch für alte PCs** gedacht: Windows 7, 4 GB RAM und 2 Kerne genügen. Jede rechenintensive Funktion passt sich selbst an die Leistung des PCs an; RAM- und CPU-Verbrauch zeigt **Hilfe › Ressourcen (RAM und CPU)…**.

Kurz gesagt bekommst du gegenüber WSJT-X:

- ein neu gestaltetes Hauptfenster mit einer Befehlsspalte rechts und automatischen Anordnungen für kleine Bildschirme;
- die **späte Phase** für FT8/FT4, die jede Periode mit weiteren Decodern erneut liest und die schwächsten Signale zurückholt;
- das **Multi Answer** von MSHV (mehrere QSOs gleichzeitig, zusammengesetzte Nachrichten) und die **Jagd W&P+**;
- die Meteorscatter-Modi von MSHV (FSK441, JTMS, ISCAT, JT6M) und eine **MS-Anzeige** für Pings;
- KST-Chat, DX-Cluster, Aircraft Scatter, EME-Fenster, Rotor, Warnungen bei Tropo-/Es-Öffnungen;
- SDR-Quellen (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel) und den **Breitbandempfang** auf KW;
- den **A-priori-Filter**, der zweifelhafte AP-Dekodierungen zurückhält, bis sie bestätigt sind;
- stille Updates, ein ausführliches Protokoll und eine Taste zum Melden von Problemen.

Dieses Handbuch öffnet sich auch im Programm: **Hilfe › NBMODES-Handbuch…** zeigt ein Fenster mit anklickbarem Inhaltsverzeichnis, Suche (Strg+F) und der Taste **PDF öffnen** zum Drucken.

> **Zu den Namen.** Befehle sind so geschrieben, wie sie auf Deutsch erscheinen: *Menü › Untermenü › Eintrag*. In einer anderen Sprache ändern sich die Namen, die Position bleibt gleich.

# Neu in 1.5.0

- **MSHV-Ansicht** (*Ansicht › Anordnung des Hauptfensters › MSHV-Ansicht*): ein einziges Fenster wie bei MSHV, mit der MS-Anzeige im Fenster (aktuelle und vorige Periode, Ton/Kontrast, 2D/1D, D1/D2, Geschwindigkeit, Start und Band, Speichern 1/Speichern 2, ZAP, NB2), Bandaktivität und Rx-Frequenz nebeneinander. Über denselben Menüpunkt geht es zurück zur normalen oder kompakten Ansicht.
- **Icom LAN**: neues Funkgerät «Icom LAN» in *Einstellungen › Funkgerät*: CAT, PTT und Audio mit 48 kHz über das Netzwerkkabel, ohne Soundkarte und ohne USB-Kabel; Benutzer und Passwort im Schlüsselbund des Systems, Modell wird selbst erkannt. *Noch nicht mit einem echten Funkgerät getestet.*
- **Ein einziges Filterfenster**: Die Registerkarte Filter von WSJT-X ist jetzt Teil des Filterfensters von NBMODES; Schlüsselwörter und auszublendende Rufzeichen stehen in einem einzigen Feld.
- **Meteorscatter**: Das «Schnelle Diagramm» heißt jetzt *Ansicht › Meteorscatter-Anzeige*; die Anzeige vergrößert den ausgewählten Ping nicht mehr, hat einen Schieberegler «Pegel der weißen Linie» (±20 dB) und keinen Bereich «Ping-Dekodierungen» mehr. In MSK144/FSK441 zeigt die TX-Taste «TX 1st/odd» / «TX 2nd/even». Das Dekodieren eines Klicks in der Anzeige läuft getrennt und blockiert das Fenster nicht mehr.
- **MSK144**: Jeder Ping geht sofort an beide Decoder, den von WSJT-X und den von MSHV, und erscheint sofort in der Bandaktivität; in den Meteorscatter-Modi entfernt kein Filter Zeilen; «Automatisch» verwendet immer beide Decoder.
- **Neuer KST-Chat**: Raum als Auswahlliste, Filter nach Entfernung, «Für mich», «Nur QRV in dieser Betriebsart», «Gearbeitete ausblenden»; Nachrichten in einer kompakten Tabelle und Tasten für DX-Rufzeichen, Sked?, QRV hier, Rotor, Aircraft Scatter.
- **Dekodierungen wie bei JTDX 2.2.160**: Standardfarben von JTDX übernommen; in CQ/73-Zeilen endet der Hintergrund am Punkt; auf farbigen Zeilen ist der Text auf hellen Hintergründen schwarz und auf dunklen weiß, auch nach einem Designwechsel. Zeigt eine Periode keine Zeile, bleibt ihre graue Linie nicht stehen: Die Linie der nächsten Periode ersetzt sie.
- **Menüs**: «FT8 Activity» ohne den Tag; «FT8-AGC-Kompensation» direkt unter «Falschdekodierungen reduzieren»; beide Benchmarks unter *Werkzeuge › Tests und Vergleiche*; übersetzte Designnamen.
- **Ausführliches Protokoll**: Die Datei behält nur den letzten Tag, der Rest kommt ins Archiv (*Datei › Ausführliches Protokoll*).
- **EME und Prüfstand**: Doppler verglichen mit MSHV-IC8TEM und mit einer unabhängigen Berechnung (NBMODES stimmt bis 10 GHz); Q65-60D und Echo mit simulierten Signalen getestet; Vergleich LDPC(128,90) und LDPC(174,91) in `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: Es bleibt nur das x86_64-Paket.

# Neu in 1.4.1 und 1.4.2

- **Dekodierungen im JTDX-Stil**: Positiver und negativer DT stehen in derselben Spalte; das Zeichen mit dem LoTW-Punkt kommt direkt nach der grauen Periodenlinie; dann das Land und das A-priori-Kennzeichen (a1…a9, (L)). Etwas Neues (DXCC, Locator, Präfix, Rufzeichen) färbt den Hintergrund der ganzen Zeile, in Fettschrift.
- **Kompaktansicht**: Frequenz, Uhr und «TX 00/30» nur im oberen Streifen; die sechs großen Tasten in einem 2×3-Raster; schmale Tx1–Tx6 mit Vol RX, AGC, Vol TX und Pegel in einer Spalte rechts davon; eine Taste **Filter** neben «TX 00/30» (Klick = Filter ein/aus, grün = ein; Rechtsklick = Filterfenster).
- **Normale Ansicht**: Ist neben den großen Tasten kein Platz, kommen die Lautstärken in eine Spalte rechts von Tx1–Tx6. Kleinere große Tasten (10 pt) und schmalere Seitenränder.
- **Design «Malve»** unter *Ansicht › Design*.
- **FT8 wie bei JTDX 2.2.160**: AGC-Kompensation (*Dekodieren › FT8-AGC-Kompensation*, standardmäßig aus: nur einschalten, wenn die AGC des Funkgeräts an ist) und automatisches DT-Center.
- **Multi Answer**: Bei mehr RR73 als Slots werden nur die QSOs geloggt, deren RR73 wirklich gesendet wird.
- **CALL3.TXT**: eine einzige Datei mit 1.324.009 Rufzeichen (heruntergeladene Quellen, feste Locator aus den Logs von IC8TEM, vhf.csv, call3 von JTDX) und der Cluster **DM4X**, der die von den Stationen angegebenen Locator korrigiert.
- **FT8 Activity**: Tag und Uhrzeit in UTC, ADIF-Auszug zum Einsenden am Ende des Abends oder beim Schließen, Locator aus dem Vergleich mehrerer Quellen (siehe das Kapitel FT8 Activity).
- **Breitbandempfang**: Das Feld Frequenzen akzeptiert auch «7.074.000», «14074 kHz», «28.074FT4» und sagt, was es nicht verstanden hat.
- **EME**: Tx Shift bis ±999,999 MHz in Schritten von 1 kHz, mit der echten TX-Frequenz.
- **Linux**: Pakete für Arch Linux ARM (aarch64) und Arch/Manjaro/EndeavourOS (x86_64), Installationsprogramm (`sudo pacman -U …`) oder Archiv zur Nutzung ohne Installation (`./nbmodes.sh`).

# Installation und erster Start

## Installieren

1. Starte das Installationsprogramm `NBMODES-IC8TEM-…-win64.exe` und folge den Schritten. NBMODES wird neben WSJT-X und JTDX installiert, ohne sie zu berühren: Ordner, Einstellungen und Logs sind getrennt.
2. Die SDRplay-API und die Icom-DLL für ExtIO sind nicht enthalten: Wenn du sie brauchst, lade sie von den Seiten der Hersteller.
3. Beim ersten Start läuft der **automatische Abnahmetest**: Er prüft Audio, CAT, den Decoder mit Test-WAV-Dateien, Ordner und Netzwerk und schreibt das Ergebnis ins ausführliche Protokoll (Zeilen `COLLAUDO`). Er sendet nie.

## Geführter erster Start

Beim ersten Start bietet ein Fenster Schritt für Schritt an:

- die **Einstellungen zu importieren** aus WSJT-X, JTDX oder MSHV (**Datei › Einstellungen aus WSJT-X / JTDX / MSHV importieren…**). Die Dateien der anderen Programme werden nur gelesen: Du siehst eine Vorschau, und die Einstellungen gelten, wenn du OK drückst;
- **das Log zu importieren** aus QLog, Log4OM, CQRLOG oder einer ADIF-Datei (**Datei › Log › QSOs importieren**). Das Original-Log wird nie verändert;
- **Rufzeichen, Locator und Soundkarte** zu prüfen. Fehlt die Soundkarte, sagt es sofort eine Warnung.

Um alles neu zu machen, gibt es **Datei › Geführte Neukonfiguration…** mit denselben Schritten.

## Stationsprofile

Wenn du mehrere Funkgeräte oder Stationen benutzt, ist jede WSJT-X-Konfiguration ein **Profil**. Das Menü **Profile** in der Menüleiste listet sie auf: Das aktive ist abgehakt, die anderen werden mit einem Klick aktiviert (Funkgerät, Audio und alle Profileinstellungen wechseln zusammen).

# Das Hauptfenster

## Die Bereiche des Fensters

- **Bandaktivität** (links): alle Dekodierungen der Periode.
- **Rx-Frequenz**: die Zeilen deiner Empfangsfrequenz und des laufenden QSOs.
- **Befehlskarte**: Nachrichten Tx1–Tx6, Frequenz, Uhr, große Tasten (Tx aktivieren, TX stoppen, Monitor, Abstimmen), RX- und TX-Lautstärke.
- **Rechte Spalte**: die einklappbaren Karten **Status**, **Warteschlangen und Listen**, **Dekodieren**, FT8 Activity und Filter. Ziehe den Streifen am Rand, um sie breiter oder schmaler zu machen; Doppelklick stellt die automatische Breite wieder her.
- **Modus- und Bandtasten**: oben oder rechts in einer Spalte (**Ansicht › Bänder und Modes rechts**). Mit **Ansicht › Modus- und Bandtasten…** wählst du, welche Tasten erscheinen.

## Automatische Anordnung und kleine Bildschirme

**Ansicht › Anordnung des Hauptfensters** bietet drei Möglichkeiten:

- **Automatisch**: NBMODES wählt die Anordnung nach Breite und Höhe des Fensters;
- **Bandaktivität in voller Höhe**: Dekodierungen links in voller Höhe, Befehle rechts;
- **Klassisch**: die Anordnung von WSJT-X.

Passt die gewählte Anordnung nicht ins Fenster, nimmt NBMODES die nächstliegende, die passt, und schreibt das ins Protokoll (Zeile «Disposizione finestra»).

### Kompaktansicht (zwei NBMODES nebeneinander)

**Ansicht › Kompaktansicht** (Strg+Umschalt+P) dient dazu, zwei NBMODES nebeneinander auf einem 1920×1080-Bildschirm zu haben, zum Beispiel eines pro Funkgerät. Statt der Menüleiste und der Schaltflächen gibt es eine einzige Zeile:

- **☰** öffnet alle Menüs (auch mit Strg+Umschalt+M);
- der **Name der Instanz** (der mit `-r` angegebene, zum Beispiel `nbmodes.exe -r "IC-9700"`) in ihrer Farbe; die Farbe ist auch der obere Rand der Zeile und wird mit **Ansicht › Farbe der Instanz…** geändert;
- die Auswahllisten **Band** und **Betriebsart**, dann Frequenz, UTC-Zeit, TX-Periode, Audiopegel und CAT-Status.

Die Bandaktivität nimmt links die volle Höhe ein; rechts bleiben Rx-Frequenz, die Befehlskarte und darunter **Multi Answer** (ausgeschaltet: eine kleine Karte mit **Einschalten**). Die Karten Status, Warteschlangen und Listen und Dekodieren, die Legende und die Schaltflächen verschwinden. In WSPR bleibt die Kartenspalte. Erneut Strg+Umschalt+P drücken, um zum vollständigen Fenster zurückzukehren.

Auf Bildschirmen unter 1600×900 gibt es in **Einstellungen › Allgemein › Bildschirm** den Eintrag **Kleiner Bildschirm**: schmalere Tasten und Felder und die Schrift MS Shell Dlg 2 mit 8 Punkt. Mit **Automatisch** entscheidet das Programm beim Start.

## Statuskarte

Die Karte **Status** zeigt in einem Raster: Funkgerät und CAT, TX, Leistung und SWR, laufende Aktivität, letzte Aussendung, Doppler, Netzwerk, Audio, RAM- und CPU-Verbrauch. Antwortet das Funkgerät nicht, fehlt das Audio länger als 10 Sekunden oder verliert das CAT Antworten, erscheint die Warnung hier und nicht in einem Popup.

## Uhr und Periode

- Die große **UTC-Uhr** zeigt auch die Abweichung vom NTP-Server (standardmäßig `pool.ntp.org`, mit der rechten Maustaste änderbar). Über ±0,5 s wird sie rot.
- Der **Periodenbalken** ist grün in deiner Periode, grau beim Empfang und rot beim Senden.
- Das Feld **TX 15/45** (oder 00/30) zeigt, in welcher Minutenhälfte du sendest.

## Frequenz: Klicks und Mausrad

Auf der Frequenz (QRG) kannst du:

- mit **Linksklick auf eine Ziffer** sie verringern und mit **Rechtsklick** erhöhen, wie in JTDX;
- das **Mausrad** ohne vorherigen Klick benutzen: über einer Ziffer ändert es diese Ziffer, sonst um ±1 kHz. Die Frequenz geht 150 ms nach dem letzten Schritt ans Funkgerät. Beim Senden tut das Rad nichts.

# Einstellungen

Öffne sie mit **Datei › Einstellungen...** oder **F2**. Öffnest du sie während des Empfangs, wartet das Öffnen bis zum Ende der Periode: Es gehen keine Dekodierungen verloren. Auf kleinen Bildschirmen bleibt das Fenster im Bildschirm, und jede Seite lässt sich scrollen.

> **Das Mausrad auf Feldern.** Ein Zahlenfeld oder eine Auswahlliste ändert den Wert mit dem Mausrad **erst nach einem Klick auf das Feld**. Ohne Klick scrollt das Rad die Seite: Nichts ändert sich aus Versehen.

## Funkgerät (CAT)

- Wähle Funkgerät, Port und Geschwindigkeit wie in WSJT-X. Für SDR-Geräte gibt es **TCI** (ExpertSDR, SunSDR und kompatible) mit RX- und TX-Audio über TCI ohne Neustart.
- **CAT-Suche**: Wenn du die Einstellungen nicht kennst, probiert die automatische Suche Port, Geschwindigkeit, Handshake und RTS. Sie sendet nie. Sie startet auch aus dem Fehler-Popup des Funkgeräts.
- **Split**: «Funkgerät» oder «Fake It». Schaltet ExpertSDR den Split von selbst wieder ein, schaltet NBMODES ihn wieder aus.
- **Transverter-Offsets**: in **Einstellungen › Frequenzen**, für jedes Band, mit getrennten RX- und TX-Offsets (Spalte *Offset TX*; leer = wie RX).
- Wird ein Band **vom Funkgerät abgelehnt** (zum Beispiel 144 MHz an einem reinen KW-Gerät), erscheint sofort eine Warnung, und die Frequenz bleibt änderbar.
- **Einzelne CI-V-Fehler** (IC-7300 und ähnliche): Hamlib versucht es dreimal, bevor die Steuerung geschlossen wird. Rat: *CI-V Transceive* aus und kein anderes Programm am selben CI-V-Port.

### Mehrere Programme am selben Funkgerät

NBMODES bietet einen **rigctld-Server** (127.0.0.1:4532) und einen **TCI-Server** (ws://127.0.0.1:41001) für andere Programme: **Werkzeuge › Server für andere Programme**. Das ist besser als ein Port-Splitter: Sieht NBMODES an seinem CAT-Port Antworten für ein anderes Programm, meldet es das in der Statuskarte («CAT: fehlende Antworten»).

## Audio

Wie in WSJT-X. Zusätzlich zeigt die Statuskarte den Eingangspegel und meldet fehlendes Audio. Die Lautstärken **Vol RX** und **Vol TX** sind in der Reihe der großen Tasten; der dB-Wert lässt sich von Hand eintippen.

## Allgemein: Auto-Sequenz

- **TX-Watchdog**: Minuten Sendung ohne Eingriff, nach denen TX stoppt. Derselbe Wert steht auch im Hauptfenster.
- **Wiederholungen ohne Antwort** und **dann CQ**: nach wie vielen Aussendungen derselben Nachricht ohne Antwort die Auto-Sequenz aufgibt (standardmäßig 4, 0 = nie). Mit ausgeschaltetem *dann CQ* (Standard) stoppt das Senden (Tx aktivieren aus, das DX-Rufzeichen bleibt); mit eingeschaltetem *dann CQ* wird das DX gelöscht und das Programm kehrt zu CQ zurück. Gilt mit eingeschaltetem *Auto Seq*, nicht mit Multi Answer, Fox/Hound und Contesten.
- **MS: aufgeben nach**: bei Zufalls-QSOs im Meteor Scatter (MSK144, FSK441, JTMS, ISCAT, JT6M) mit eingeschaltetem Auto, nach wie vielen Minuten ohne Ping der gerufenen Station das Programm zu CQ zurückkehrt (standardmäßig 10, 0 = nie).
- **Log-Filter** (unter den Stationsdaten): «Aktuelles Rufzeichen verwenden» und «Log ab Datum/Uhrzeit filtern». So zählen nur die richtigen QSOs als «bereits gearbeitet».

## Log und LoTW

LoTW-Nutzer: Ein Rufzeichen zählt als LoTW-Nutzer, wenn es vor weniger als N Tagen **oder** nach einem gewählten Datum hochgeladen hat. Das LoTW-Zeichen am Zeilenende wird in **Ansicht › Darstellung** eingeschaltet.

# Dekodieren

## FT8 und FT4 in drei Schritten

NBMODES dekodiert jede FT8-Periode zu drei Zeitpunkten:

1. **frühe Dekodierungen** bei etwa 11,8 und 13,5 s, um starke Signale sofort zu sehen;
2. **Enddekodierung** bei etwa 14,7 s, die die Auto-Sequenz steuert;
3. **späte Phase** (*Dekodieren › Späte Phase FT8/FT4 (3. Dekodierung: beta8, MSHV, Decodium)*): Während der nächsten Periode liest ein getrennter Prozess dasselbe Audio erneut mit dem beta8-Decoder, mit MSHV und mit Decodium. So gefundene Zeilen haben **(L)** in der Anmerkungsspalte und laufen durch einen Filter gegen Falschdekodierungen (Format, ALLCALL7/CALL3, in der letzten Stunde gehörte Rufzeichen).

Die späte Phase ist **automatisch**: Sie schaltet sich ab, wenn die Enddekodierung spät kommt oder der PC am Limit ist, und wieder ein, wenn alles rechtzeitig ist. Die Zeilen `FASE TARDIVA` im Protokoll zeigen, was sie getan hat. In Tests brachte sie in FT8 etwa 4 % mehr Zeilen.

Späte Zeilen lassen sich wie die anderen anklicken. Ist eine späte Zeile eine Antwort an dich und kommt sie **innerhalb von 3 Sekunden** nach Periodenbeginn (1,8 s in FT4), antwortet Multi Answer sofort in dieser Periode.

> Unter Windows 7 startet Decodium nicht (es braucht Qt6): Die späte Phase läuft mit beta8 und MSHV weiter.

## Langsame PCs: Ausdünnen der Kandidaten

Kommt die Dekodierung nicht hinterher, entlastet NBMODES sie stufenweise (**Dekodieren › PC-Leistung**):

1. zuerst reduziert es die FT8-Kandidaten auf 60 %, 40 % und 25 %, ohne Zeilen zu verlieren;
2. dann senkt es Empfindlichkeit und Zyklen, nur wenn es noch nötig ist.

Mit **Ausdünnen der FT8-Kandidaten: Automatisch** macht es alles selbst; du kannst es auch festlegen oder ausschalten. Die Zeilen `NBM decode load level` im Protokoll zeigen die aktuelle Stufe.

## Drift (ab 144 MHz)

Auf VHF und höher sucht NBMODES, wenn der DX (oder ein Signal nahe deiner RX-Frequenz) nicht dekodiert wird, eine **lineare Drift** bis ±5 Hz/s (einstellbar von ±2 bis ±6 im Reiter Dekodieren), korrigiert sie und versucht es erneut. So zurückgeholte Zeilen enden mit **d**. Methode MadModem von IZ6NNH.

## A-priori-Dekodierungen (AP) und der A-priori-Filter

A-priori-Dekodierungen (gekennzeichnet a1…a9, q1…q3) sind die schwächsten, aber auch die fehleranfälligsten. Der **A-priori-Filter** (**Ansicht › A-priori-Benchmark**):

- hält AP-Dekodierungen zurück, die schwächer als die Schwelle sind (standardmäßig −22 dB), und schreibt sie nur in ALL.TXT;
- zeigt sie mit der Marke **[PSK]**, wenn der Absender in den letzten 5 Minuten auf PSK Reporter aktiv ist, oder **[BIS]**, wenn dieselbe Nachricht in einer späteren Periode wiederkommt;
- zeigt die Nachrichten der Station, mit der du im QSO bist, an dich **immer sofort**.

Ab 50 MHz ist der Filter standardmäßig aus (Kästchen «Auch ab 50 MHz»). Das Benchmark-Fenster zeigt Statistiken und erlaubt, zurückgehaltene Zeilen von Hand anzuzeigen (Marke **[MAN]**, nie an die Auto-Sequenz weitergegeben) oder einem Absender für die Sitzung zu vertrauen.

## Rauschen und Störungen

- **NB2** (FT8, «mit und ohne»): ein Durchlauf mit Störaustaster und einer ohne.
- **AGC −60 dB**: Lässt das Funkgerät die AGC nicht über CAT ändern, gibt es eine Software-Empfangsdämpfung pro Band.

# Farben, Benachrichtigungen und Filter

## Zeilenfarben

Die Farben folgen JTDX: **Die Farbe gilt immer für die ganze Zeile**.

- Der **Text** zeigt die Nachrichtenart: CQ schwarz, Nachrichten an dich rot und fett, Zeilen deines DX mit anderen grau.
- Der **Hintergrund** zeigt, was neu ist: DXCC, Feld, Präfix, Rufzeichen, auch «auf dem Band» oder «in der Bandgruppe».
- **Bereits gearbeitet**: durchgestrichen.
- Farben gibt es nur für die zu arbeitenden Zeilen (CQ, 73, wer dich ruft), um einen «Harlekin»-Effekt zu vermeiden.

Reihenfolge und Farben änderst du in **Einstellungen › Farben**, für alle Bänder oder nach Gruppen (KW, VHF, UHF, Up).

### Dunkles Design: graue und fette Zeilen

In den dunklen Designs ist normaler Text fast weiß, deshalb fallen Grau und Fett stärker auf als im hellen Design. Das sind keine Fehler: sie sagen, was die Zeile ist.

- **Grau** (Farbe «andere Standardnachrichten», im dunklen Design standardmäßig #9eb3a9, änderbar unter Einstellungen › Benachrichtigungen):
  - **dein DX** (das Rufzeichen im DX-Feld) ist in einem QSO mit einer anderen Station: seine Zeilen werden grau, so siehst du, dass er beschäftigt ist und sie nicht anzuklicken sind;
  - mit eingeschaltetem **«jede Zeile färben»** alle Zeilen von QSOs zwischen anderen (Rapporte, R-xx, RR73), die nicht CQ oder 73 sind;
  - **unsichere Dekodierungen** (a priori mit «?»), in der Farbe «unsicher».
- **Fett**:
  - Nachrichten **an dich** (dein Rufzeichen zuerst), in der Farbe «mein Rufzeichen» (hellgrün im dunklen, dunkelrot im hellen Design), wie bei JTDX;
  - Zeilen mit etwas **Neuem** (neues DXCC, Locator, Präfix oder Rufzeichen): die ganze Zeile bekommt den Hintergrund in der Farbe der Neuheit.

CQ- und 73-Zeilen haben die Textfarbe «CQ» (im dunklen Design fast weiß, im hellen schwarz) und gegebenenfalls den Hintergrund der Neuheit.


## Gearbeitet nach Bandgruppe

In der Filterkarte: **«Gearbeitet = ganze Bandgruppe»**: Ein auf einem Band der Gruppe gearbeitetes Rufzeichen (KW 1,8–28 MHz oder ab 50 MHz) zählt als gearbeitet auf allen. Ab 50 MHz bleibt ein neues DXCC oder Feld auf dem Band trotzdem zu arbeiten.

## Benachrichtigungen

**Einstellungen › Benachrichtigungen** hat die vier Einträge von JTDX: andere Standardnachrichten, RR73/73, invertierter Text und Hintergrund sowie die **Zeichen** (rot/blau, AP-Zeichen ausblenden). **Tonsignale** sind bewusst aus.

## Filter

- **Werkzeuge › Filter: DXCC, Locatorfelder, Kontinente…**: Kontinente als Tasten, DXCC und Felder zum Zeigen oder Ausblenden, «nur neue» und die Taste **meinen Kontinent ausblenden** (aus deinem Rufzeichen, wie in JTDX). Gefilterte Zeilen bleiben in ALL.TXT; **Zeilen an dich kommen immer durch**.
- **Nachrichtenfilter** (wie in JTDX): freie Texte, Contest- und Telemetrienachrichten ausblenden.
- **Nur LoTW-Stationen** und **Stationen ohne LoTW ausblenden**.
- **UDP-Filter**: An JTAlert, GridTracker und ähnliche gehen nur CQs und Nachrichten an dich, nie unsichere Dekodierungen.

# Ein QSO fahren

## Doppelklick und erste Nachricht

Ein **Doppelklick** auf eine Dekodierung bereitet das QSO vor. Du kannst wählen, ob du mit **Tx1** (Rufzeichen und Locator) oder direkt mit dem **Rapport** (Tx2) beginnst. Mit **Rechtsklick** auf eine Zeile wählst du «Mit Locator anrufen (Tx1)» oder «Mit Rapport anrufen (Tx2)» nur für dieses QSO.

Bei zusammengesetzten oder nicht standardmäßigen Rufzeichen ist Tx1 Pflicht. In Fox/Hound entscheidet der Doppelklick; mit eingeschaltetem Multi Answer reiht der Doppelklick die Station ein.

## Auto-Sequenz

- Sie arbeitet wie in WSJT-X, dazu die Regel von JTDX: Antwortet die gerufene Station nicht, aber eine in den letzten 2 Minuten gerufene, **folgt ihr** die Auto-Sequenz (Zeilen `W2` im Protokoll). Gilt nicht unter Multi Answer mit Slots.
- TX startet nicht, wenn es zu spät ist: in FT8 bis 4,5 s nach Periodenbeginn, in FT4 bis 1,8 s. Danach wäre die abgeschnittene Nachricht nicht mehr dekodierbar.
- Das QSO wird wie in WSJT-X geloggt. Mit Multi Answer wird dasselbe Rufzeichen innerhalb von 10 Minuten nicht zweimal geloggt.

## Gesucht und DXpedition

**Zubehör › FT8/FT4 › Listen Gesucht (W&P) und DXpedition…**: Rufzeichen, Präfixe (mit `*`), DXCC-Gebiete und Locator. Passende Zeilen bekommen ihre Farbe. Loggst du ein QSO mit einer gesuchten Station, verschwindet sie von selbst aus der Liste.

# Multi Answer

**Multi Answer** (aus MSHV von LZ2HV) antwortet mehreren Stationen: nacheinander oder gleichzeitig in **simultanen Slots** wie der Fox von WSJT-X. Einschalten mit **Zubehör › FT8/FT4 › Multi Answer**; die Optionen stehen in **Optionen Multi Answer…**.

## Die Warteschlange

Wer dich ruft, kommt in eine Warteschlange in dieser Reihenfolge:

1. Stationen mit **«Sofort antworten»** (Rechtsklick auf eine Zeile);
2. Stationen **mitten im QSO** (sie haben dir schon R+Rapport oder RRR geschickt);
3. dann nach deiner Wahl: Neuheiten (DXCC, Feld), die entfernteste, die stärkste oder Eingangsreihenfolge.

Bereits gearbeitete werden übersprungen. Doppelklick auf eine Zeile = einreihen; Strg+Klick = entfernen. Klickst du eine Station an, die dich nicht gerufen hat, beginnt das QSO mit Tx1.

## Simultane Slots und zusammengesetzte Nachrichten

- Bei mehreren Slots werden die Signale im Abstand von 60 Hz addiert, wie beim Fox. Zwei Stationen bekommen gemeinsam die zusammengesetzte Nachricht **SMSG** («C1 RR73; C2 <MEIN> Rapport»), nur mit Standardrufzeichen.
- Zusammengesetzte oder nicht standardmäßige Rufzeichen werden zwischen **< >** gesendet, wie WSJT-X es tut.
- Mit weniger QSOs als Slots **ruft ein freier Slot CQ** (wie MSHV).
- Markierungen von Slots und Warteschlange sind im Spektrum zu sehen.

## Grenzen und Entsperren

Ohne Entsperren sind mehrere Slots nur auf KW mehr als 4 kHz von den Standardfrequenzen erlaubt. Auf VHF (≥ 50 MHz), nahe den Standardfrequenzen und mit FT8 Activity gibt es **1 Slot**. Das Kästchen **Entsperren** (wie in MSHV-IC8TEM) hebt diese Grenzen auf: mit Bedacht benutzen.

## Späte Phase und Multi Answer

- Ein Anruf, den die späte Phase innerhalb von 3 s findet, wird bei leerer Warteschlange sofort in derselben Periode beantwortet.
- Langsame Dekodierungen vergangener Perioden kommen **immer in die Warteschlange** für die nächste Periode.
- Multi Answer stoppt nur mit TX stoppen, dem Watchdog oder einem Fehler. Jede Entscheidung steht im Protokoll (Zeilen `MULTI ANSWER`).

# Jagd W&P+

**Jagd W&P+** (aus den Forks von WSJT-Z) sucht interessante Stationen und ruft sie selbst. Einschalten mit der Taste **Jagd W&P+** in der QSO-Karte; die Taste ⚙ öffnet die Optionen.

- **Prioritätswarteschlange**: Strg+Doppelklick auf eine Zeile (▶ n am Zeilenende).
- **Wahl der nächsten**: neues DXCC, Feld oder Band, mit SNR, LoTW, Kontinent («außerhalb meines Kontinents») oder «die entfernteste»; zuerst die, die dich auf PSK Reporter hören (📶).
- **Pounce**: bis zu 8 Anrufe an eine Station, dann weiter; nie zweimal dieselbe auf dem Band.
- **Auto CQ**, **Auto Answer** (wer auf dein CQ antwortet, kommt gleich nach der Warteschlange), Wechsel, QSO-Grenze, Hören ohne TX, schnelles RR73, Stopp bei Inaktivität.

Jagd und Multi Answer **laufen nicht zusammen**: Das Einschalten des einen schaltet das andere aus. Auch FT8 Activity schaltet die Jagd aus. Jede Entscheidung steht im Protokoll (Zeilen `CACCIA`).

# FT8 Activity am Mittwoch

Für den Abend von **ft8activity.it**: **Zubehör › FT8/FT4 › Wednesday FT8 Activity**.

- Beim Einschalten wählst du die **Anfangszeit des Abends**: frühere QSOs zählen nicht als gearbeitet. Das Log wird nicht verändert.
- Nur ein Slot, kein SMSG. Die Anzeigetafel zählt QSOs, Multiplikatoren (Felder mit 4 Zeichen) und Punkte.
- Beim Einschalten prüft NBMODES **CALL3.TXT** und startet alle Aktualisierungen (LoTW, CALL3, fehlende Locator von G7VRD) mit einer Zusammenfassung.
- **Tag und Uhrzeit** (*FT8-Activity-Optionen…*): immer empfohlen **Mittwoch 17:00–21:00 UTC**, das ist auch die Standardeinstellung; andere Tage und Uhrzeiten sind wählbar, immer in UTC. Ist es beim Start eingeschaltet, aber nicht der gewählte Tag, bleibt es an diesem Tag aus und kommt beim nächsten Mal von selbst wieder.
- **ADIF-Auszug zum Einsenden**: Zur Endzeit erscheint die Zusammenfassung des Abends mit der Frage «Möchtest du den ADIF-Auszug des Logs zum Einsenden?»; dieselbe Frage ist ein Kästchen im Popup beim Schließen des Programms. Antwortest du mit Ja, wählst du, wo er gespeichert wird (`FT8Activity_<date>_<call>.adi`), und die Datei öffnet sich. Mit «FT8 Activity zum Endzeitpunkt selbst beenden» stoppt auch die Anzeigetafel.
- **Locator des QSOs**: Bei eingeschalteter Aktivität stammt der geloggte Locator aus dem Vergleich der Quellen, in dieser Reihenfolge: Dekodierungen, ON4KST-Chat (wenn du verbunden bist), PSK Reporter, DM4X-Cluster. Eine niedrigere Quelle kann den 6-stelligen Locator nur innerhalb desselben Feldes verfeinern. Der Vergleich steht im ausführlichen Protokoll (Zeilen «FT8 Activity, locatore»).

# Meteorscatter

## MSK144

- **T/R-Periode pro Band**: 30 s auf 2 m, 15 s auf 6 und 4 m (einstellbar). Kurznachrichten **Sh** sind standardmäßig aus. **F Tol** steht standardmäßig auf dem Maximum (500 Hz).
- **Alle Pings**: jeder Ping mit eigenem SNR, wie in MSHV.
- **MSK144-Decoder** (*Dekodieren › MSK144-Decoder*): **Automatisch** (Standard) nutzt WSJT-X und MSHV zusammen auf schnellen PCs und nur MSHV auf langsamen (2 Kerne oder weniger, oder der WSJT-X-Decoder über 35 % der Zeit: Zeile «Decoder MSK144» im Log); wählbar sind auch WSJT-X + MSHV, nur WSJT-X oder nur MSHV. Mit beiden sind die Zeilen mit **(W)**, **(M)** oder **(WM)** markiert, wenn beide sie finden. Die dB-Werte von MSHV werden auf die Skala von WSJT-X umgerechnet.
- **WAV-Dateien**: mit «Dekodierte speichern» eine kurze WAV-Datei pro dekodiertem Ping (0,5 s davor und 1,5 s danach), nicht die ganze Periode.
- **ZAP und NB2**: entfernen feste Träger und kurze Impulse, ohne die Pings anzutasten.
- In MS-Modi muss die **AGC aus** sein: NBMODES fragt mit einem Popup und schaltet sie über CAT aus, wenn es kann.

## MS-Anzeige

In den Meteorscatter-Modi öffnet sich die **MS-Anzeige** (statt des Fast Graph von WSJT-X):

- Vergrößerung des Pings und die ganze Periode mit Wasserfall und Leistungskurve;
- rote Linien auf den Dekodierungen und eine **Liste aller Pings der Periode**, auch der nicht dekodierten (graue Zeile mit «—»): **Doppelklick** auf einen nicht dekodierten Ping = ihn dekodieren, Rechtsklick = schmales oder doppeltes Fenster;
- unter der Liste die **Statistik der Sitzung**: Perioden mit Pings, gefundene und dekodierte Pings (%), Zeilen, mittlere und längste Dauer, bestes Signal;
- **Linksklick** auf einen Ping = enge Dekodierung, **Rechtsklick** = breitere Dekodierung, immer mit maximaler Tiefe;
- Kästchen **Auto (neuronales Netz)**: Ein kleines Netz erkennt Meteore, Flugzeuge, Funken und Träger und wählt selbst die erneut zu dekodierenden Bereiche, mit einem Bruchteil der CPU.

## FSK441, JTMS, ISCAT, JT6M, FSK315 und MSKMS

Diese Modi benutzen die **Decoder und Generatoren von MSHV** innerhalb von NBMODES, beim Empfang und beim Senden. Der Modus wird in der MS-Anzeige gewählt. Die Zeilen gehen mit dem Modusnamen in die Bandaktivität und in ALL.TXT. Der MSHV-Decoder zeigt bereits alle Pings.

## Hotspots

Auf den Zeilen der MS-Modi erscheinen die **Hotspot-Winkel** A und B (direkter Azimut ± δ, AMS-Tabelle), wie in MSHV.

# EME

- **Q65 Pile-up** (*Dekodieren › Q65 Pile-up (EME-DXpedition)*): Liste der Rufenden in der Q65-Karte, Klick = rufen, # = hat dich aufgenommen, mehrfaches FTOL.
- **EME-Fenster…** (*Zubehör › EME*): Tabelle der VHF+-Spots mit Azimut und Elevation des Mondes für dich und den DX, Dgrd und dem Zeichen ✓, wenn der Mond für beide sichtbar ist. Doppelklick = DX-Rufzeichen.
- **EME-Chat öffnen (emechat.com)**: öffnet sich im externen Browser (Edge). Haben Edge oder WebView2 Probleme, gibt es **Edge / WebView2 reparieren…**.
- **EME-Rauschtemperaturen…**: die Rauschtemperatur des Empfängers pro Band, für die Dgrd-Berechnung.

# VHF: Tropo, Flugzeuge, Chat und Rotor

## Aircraft Scatter

**Zubehör › Aircraft Scatter**: Ab 144 MHz liest NBMODES mit dem Locator des DX die Flugzeugpositionen (airplanes.live, OpenSky als Reserve) und warnt, wenn ein Flugzeug das gemeinsame Volumen durchquert. Das Popup zeigt Flugzeug, Höhe (FL und Meter), Beginn und Dauer des Fensters und den Doppler. Die Optionen schließen Flugzeuge unter deinem Horizont und solche mit zu hohem Ankunftswinkel aus; du kannst die Fenster per KST an den DX schicken.

## KST-Chat

**Zubehör › Chat & Cluster › KST-Chat…**: ON4KST-Client mit drei Bereichen (Nachrichten, Stationen, Eingabe), mit Entfernung und Azimut jeder Station, Flugzeugpunkt (violett = jetzt, rot = innerhalb von 3 Minuten) und grünem Quadrat, wenn die Station auf PSK Reporter bestätigt ist. Das Passwort bleibt nur im Windows-Schlüsselbund. Auf 160/80 m wird der Low-Band-Raum benutzt.

## DX-Cluster

**Zubehör › Chat & Cluster › DX-Cluster…**: Fenster mit Band- und Modusfiltern; Klick = QSY und DX-Rufzeichen, Doppelklick = Anruf. Mit Rechtsklick auf eine Dekodierung kannst du einen Spot an den Cluster oder an DXSummit schicken (immer mit Bestätigung).

**DM4X-Cluster** (dm4x.ddns.net:8500, Spots von PSK Reporter): Er verbindet sich von selbst, wenn die PSK-Reporter-Unterstreichung eingeschaltet ist, mit deinem Rufzeichen und «-7». Wer dich spottet, wird sofort gelb unterstrichen, für 30 Minuten; der vom Spotter angegebene 6-stellige Locator korrigiert CALL3.TXT. Auf die Verbindung wird bis zu 60 s gewartet, neue Versuche ab 60 s.

## Wer hört mich und Tropo/Es-Warnung

- **Zubehör › Fenster › Wer hört mich (PSK Reporter)…**: Land, Stationen, Entfernung, SNR und Azimut der letzten halben Stunde.
- **Tropo/Es-Warnung**: Zeigen deine Dekodierungen Entfernungen über 800 km auf 2 m oder über 1500 km auf 6 m, warnt NBMODES mit Richtung und Stationen. Nur deine Dekodierungen, kein Netzwerk.

## Rotor

**Werkzeuge › Rotor (rotctld)…**: Mit dem rotctld-Server von Hamlib dreht ein Doppelklick auf eine Dekodierung die Antenne zum DX; eine Warnung zeigt, wenn der DX außerhalb der Keule ist. Für Aircraft Scatter gibt es auch PstRotator über UDP (Port 12040).

# Satelliten und Crossband

**Werkzeuge › Crossband RX/TX (Satelliten, Split)...** dient zum Empfangen und Senden auf verschiedenen Bändern:

- **QO-100** (FT8/FT4, nicht invertierend);
- **RS-44** (invertierend: der Uplink geht in LSB);
- **160 m Asien** (Split 1840/1908 kHz);
- ein **eigenes Paar**.

So funktioniert es:

1. Nötig ist **Split-Betrieb «Funkgerät» oder «Fake It»**: RX und TX gehen getrennt ans Funkgerät.
2. Die Oszillatoren von Transvertern, Upconvertern oder LNBs gehören in **Einstellungen › Frequenzen**: RX-Offset auf dem Downlink-Band, TX-Offset auf dem Uplink-Band.
3. Das Paar ist nur aktiv, wenn die RX-Frequenz nahe seiner Frequenz liegt. Unter der Frequenz erscheint «⇄ TX … MHz» (orange, wenn TX abgelehnt würde).
4. **Senden ist nie automatisch** und wird abgelehnt, wenn das Funkgerät nicht auf der berechneten TX-Frequenz steht oder der Uplink außerhalb des Transponders liegt.
5. Das QSO wird so geloggt, wie LoTW es will: Uplink in FREQ/BAND, Downlink in FREQ_RX/BAND_RX, PROP_MODE SAT und SAT_NAME.

Die **RX-Korrektur** gleicht die Drift des QO-100-LNB aus: Stelle sie ein, bis die Bake an der richtigen Stelle liegt.

# SDR und Breitbandempfang

## SDR-Quellen

**Datei › SDR-Empfangsquelle…** verbindet ein SDR statt (oder neben) dem Audio des Funkgeräts:

- **SDRplay** (RSP1 und Familie) mit der separat installierten SDRplay-API;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** für HDSDR, einschließlich des I/Q-Ausgangs des IC-7610 mit der Icom-DLL;
- **RTL-SDR über Netzwerk (rtl_tcp)**: Adresse und Optionen im Feld «Datei oder DLL», zum Beispiel `192.168.1.20:1234 gain=30 ppm=-2`; leer = 127.0.0.1:1234;
- **SDRangel** über REST-API.

SDRs, die NBMODES nicht direkt steuert, werden mit SDRangel gesteuert.

### Doppelempfang

Aus demselben I/Q-Strom kann NBMODES **zwei Frequenzen gleichzeitig** hören (zum Beispiel MSK144 auf 144,360 und FSK441 auf 144,370), mit zwei Decodern und zwei MS-Anzeigen. Gesendet wird weiterhin nur einmal, vom Funkgerät.

## KW-Breitbandempfang

**Werkzeuge › KW-Breitbandempfang (SDR)…** dekodiert viele Kanäle gleichzeitig, um zu finden, wo DXpeditionen arbeiten:

- gib die Frequenzen durch Kommas getrennt ein, auch mit Modus (`14.074, 14.080 FT4, 14.090 FT8+FT4`), oder benutze **Füllen** für einen Kanal alle 2,8 kHz im ganzen Digitalsegment;
- die Modi können FT8, FT4, FT2 oder gemischt sein (FT8+FT4, FT8+FT4+FT2);
- der Reiter **Gehörte DX** hebt neue DXCCs hervor; Spots an Cluster oder DXSummit fragen immer nach Bestätigung; PSK Reporter ist optional und aus;
- ein kleines neuronales Netz betrachtet das Spektrum jedes Kanals und bevorzugt die mit Signal.

**Wie viele Kanäle?** Auf einem alten PC (2 Kerne, 4 GB): höchstens etwa **8 Kanäle FT8 oder FT4, oder 4 FT2, oder 4 FT8+FT4**. Auf einem neueren PC: bis 20 Kanäle FT8 oder FT4. Kommt der PC nicht hinterher, zeigt die Statuszeile «N Perioden übersprungen».

# Log und Netzdienste

- **ADIF-Log**: wie in WSJT-X. «Bereits gearbeitet» wird direkt aus dem ADIF-Log gelesen.
- **QRZ Logbook und Club Log**: *Datei › Log › Log-Upload (QRZ, Club Log)*. Am Ende des QSO wird es hochgeladen; die Zugangsdaten bleiben im Schlüsselbund; schlägt ein Upload fehl, bleibt er in einer Warteschlange.
- **Optionen aus JTDX** (standardmäßig aus): Entfernung im QSO-Kommentar, Doppelklick kopiert das Rufzeichen, DX Call und Grid beim Beenden leer.
- **FT8-Bandplan nach Uhrzeit**: eine 24-Stunden-Tabelle in UTC mit dem Band für jede Stunde; der Wechsel geschieht nie während TX oder eines QSOs.
- **CALL3.TXT und LoTW**: *Datei › Listen und Datenbanken* aktualisiert CALL3.TXT und die LoTW-Liste, auch täglich, und ergänzt fehlende Locator von G7VRD. Die mit dem Programm installierte CALL3.TXT enthält bereits die festen Locator aus den Logs von IC8TEM (Block `// [NBMODES-FISSI]`), vhf.csv und die call3 von JTDX; beim ersten Start einer neuen Version wird deine CALL3.TXT einmal neu geschrieben (die vorherige bleibt in CALL3.bak). Deine eigenen Einträge von Hand haben Vorrang vor allem anderen.
- **Geänderte Locator**: Sendet eine Station mindestens 3 Perioden in 2 verschiedenen Minuten einen anderen Locator als in CALL3, aktualisiert NBMODES ihn. Ein kleines Netz lernt aus den echten Ergebnissen und kann nur strenger werden.

# Kontrollwerkzeuge

## Ausführliches Protokoll

Jede Testversion schreibt das ausführliche Protokoll `NBMODES-verbose.log` in den Datenordner (`%LOCALAPPDATA%\NBMODES-IC8TEM`), mit Zeiten in **UTC**. Es enthält die Merkmale des PCs, jede Dekodierung, jede Entscheidung von Auto-Sequenz, Multi Answer, Jagd und später Phase, jede geänderte Option (vorher → nachher) und die Ressourcenmessungen. Es ist das Erste, was du schickst, wenn etwas nicht stimmt.

## Problem melden

**Hilfe › Problem melden…** erstellt ein Zip mit ausführlichem Protokoll, ALL.TXT und Bildschirmfotos, das du an IC8TEM schickst.

## Ressourcen

**Hilfe › Ressourcen (RAM und CPU)…** zeigt RAM und CPU jedes Prozesses in Prozent des PCs. Über 30 % (Mittel über 60 s) startet eine Warnung. Dieselben Messungen stehen alle 5 Minuten im Protokoll (Zeilen `RISORSE`).

## Automatische Updates

**Hilfe › Automatische Updates…**: NBMODES prüft GitHub alle 30 Minuten (nach einem Netzwerkfehler erst nach einer Stunde) und lädt die neue Version still herunter. Installiert wird nur, wenn die Station ruht: kein TX, Tx aktivieren aus und kein offenes Fenster für mindestens 2 Minuten. Dann startet NBMODES mit demselben Funkgerät neu.

## FT8-Decoder-Benchmark

**Ansicht › FT8-Decoder-Benchmark…** zeigt für jede FT8-Periode, woher jede Dekodierung kam:

| Spalte | Bedeutung |
|---|---|
| Datum und Zeit UTC, Band, MHz, Modus | die Periode |
| Decoder | *beta8* (Decoder mit einem Thread) oder *multithread* |
| Gesamt | alle Zeilen der Periode |
| b8 Durchlauf 1, 2, 3 und b8 gesamt | die drei Durchläufe des FT8-Decoders von WSJT-X 3.3.0-beta8 |
| SD | der SD-Decoder des Multithread-Decoders |
| superldpc | das LDPC von Decodium, wenn BP und OSD nicht reichen |
| BP+OSD | das normale LDPC des Multithread-Decoders |
| FT8S | der FT8S-Decoder des Multithread-Decoders |
| Andere | Drift-Korrektur, NB2, a7, a8 |

Die beta8-Durchläufe gibt es nur mit dem Decoder mit einem Thread; SD, superldpc, BP+OSD und FT8S nur mit dem Multithread-Decoder. Unten im Fenster stehen die Summen. Dieselben Daten gehen in die Datei **NBMODES-decoder-benchmark.csv** (neben ALL.TXT, mit Excel oder LibreOffice zu öffnen) und ins ausführliche Protokoll (Zeilen `BENCHMARK DECODER`). Dekodierungen der späten Phase werden hier nicht gezählt: Sie haben eigene Zeilen `FASE TARDIVA`.

## JTDX parallel

**Werkzeuge › Tests und Vergleiche › JTDX parallel (Vergleich)**: öffnet JTDX ohne CAT und PTT am selben Audio und vergleicht die Dekodierungen Periode für Periode. Beim Schließen wird alles wiederhergestellt.

# Häufige Probleme

| Symptom | Was prüfen |
|---|---|
| Keine Dekodierungen | Statuskarte: Gibt es Audio? Rote Uhr? (NTP-Abweichung über 0,5 s) |
| Späte Dekodierungen, verlorene Perioden | *Dekodieren › PC-Leistung*: Ausdünnen auf Automatisch lassen; andere Programme schließen; Zeilen `NBM decode load level` ansehen |
| «CAT: fehlende Antworten» | Ein anderes Programm benutzt denselben CAT-Port: mit dem rigctld-Server von NBMODES verbinden |
| TX startet nicht | Watchdog abgelaufen? Zu spät in der Periode (über 4,5 s in FT8)? Crossband aktiv ohne Split? |
| Band vom Funkgerät abgelehnt | Das Funkgerät hat dieses Band nicht: andere Frequenz oder einen Transverter wählen |
| AP-Zeilen erscheinen spät | Das ist der A-priori-Filter: Bestätigung abwarten oder die Schwelle im Benchmark senken |
| Fenster passt nicht auf den Bildschirm | *Ansicht › Anordnung des Hauptfensters › Automatisch* und unter 1600×900 *Kleiner Bildschirm* |
| Das Programm schließt sich oder hängt | *Hilfe › Problem melden…* und das Zip schicken |

# Nützliche Tasten

| Taste | Aktion |
|---|---|
| F1 | Online-Anleitung von WSJT-X |
| F2 | Einstellungen |
| F3 | Tastenkürzel |
| Esc | TX stoppen |
| Alt+F1…F6 | TX aktivieren und Tx1…Tx6 senden |
| Strg+Umschalt+P | Kompaktansicht |

Die vollständige Liste steht in **Hilfe › Tastenkürzel** und **Hilfe › Spezielle Mausbefehle**.

# Danksagung

NBMODES-IC8TEM ist freie Software (GPL-3.0) von **IC8TEM**, basierend auf:

- **WSJT-X** von K1JT, K9AN, G4WJS und dem WSJT-Team;
- **JTDX** (Farben, Filter, Auto-Sequenz, Übersetzungen);
- **MSHV** von LZ2HV (Multi Answer, Meteorscatter-Modi, FT8/FT4-Decoder);
- **Decodium** (dritter Decoder der späten Phase);
- **WSJT-Z** und seinen Forks (Jagd W&P+);
- **VU2CPL** (Ideen für die gemeinsame Basis);
- **MadModem** von IZ6NNH (Drift-Korrektur).

Besonderer Dank an die **Betatester**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Ermanno, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG

und an alle Funkamateure, die die Testversionen ausprobieren und ihre Protokolle schicken.
