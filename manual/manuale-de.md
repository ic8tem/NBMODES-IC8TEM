---
title: "NBMODES-IC8TEM — Benutzerhandbuch"
subtitle: "Version 1.19.0 · Januar 2027"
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
- SDR-Quellen (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) und den **Breitbandempfang** auf KW;
- den **A-priori-Filter**, der zweifelhafte AP-Dekodierungen zurückhält, bis sie bestätigt sind;
- automatische Updates mit Bestätigung, ein ausführliches Protokoll und eine Taste zum Melden von Problemen.

Dieses Handbuch öffnet sich auch im Programm: **Hilfe › NBMODES-Handbuch…** zeigt ein Fenster mit anklickbarem Inhaltsverzeichnis, Suche (Strg+F) und der Taste **PDF öffnen** zum Drucken.

> **Zu den Namen.** Befehle sind so geschrieben, wie sie auf Deutsch erscheinen: *Menü › Untermenü › Eintrag*. In einer anderen Sprache ändern sich die Namen, die Position bleibt gleich. Seit 1.11.0 gibt es in jeder Ansicht ein einziges Menü, **☰** (auch **Strg+Umschalt+M**): *Datei › …* bedeutet *☰ › Datei › …*.

# Neu in 1.19.0

## Dekodierung

- **MSK144:** Der MSHV-Decoder arbeitet jetzt auch in MSK144, neben dem von WSJT-X. Ebenfalls neu: Hilfe durch die beiden bekannten Rufzeichen (Kennzeichen «a2»), Suche nach dem schwachen Signal unter dem starken und eine tiefere Fehlerkorrektur. Alles kommt zu dem hinzu, was schon bisher dekodiert wurde.
- **FSK441:** Eine vollständige Zeile «(N)» mit den beiden richtigen Rufzeichen bringt das QSO weiter. Zeilen ohne etwas Erkennbares sind grau. **Nicht gelesen: N** behält die letzten 20 nicht gelesenen Pings: Ein Klick versucht es noch einmal.
- **FT8, mehr schwache Signale:** zusätzliche Durchläufe in der späten Phase, die aufwendigeren nur auf schnellen PCs. Signale an der Grenze sind grau mit «?»: Sie lösen keine automatische Antwort aus und gehen nicht an PSK Reporter.
- **FT8, dB wie bei WSJT-X:** Die Rapporte an starke Stationen sind höher als bisher.
- **FT4:** ein weiterer Durchlauf für schwache Signale und weniger Arbeit für den PC. Die empfindliche Engine ist immer an, und es gibt nichts auszuwählen.
- **QO-100 und Satelliten:** Mit eingeschaltetem **Drift-Ausgleich** werden ab 144 MHz FT8-Signale zurückgeholt, deren Frequenz wegläuft. Standardmäßig aus, nur für schnelle PCs.
- **Q65:** Du siehst, wie viele Perioden gemittelt sind. Bei EME kommt 10, 3 und 1 Minute vor dem Ende des gemeinsamen Mondfensters eine Warnung.
- **Wie sicher eine Zeile ist:** Lass die Maus auf einer FT8- oder FT4-Zeile stehen, und der Tooltip sagt «sicher», «gut» oder «an der Grenze».

## Sicherheit beim Senden

- **PTT-Wächter** (Windows): Ein kleines eigenes Programm gibt die PTT frei, wenn NBMODES abstürzt oder gewaltsam beendet wird.
- **TX ohne Operator:** stoppt nach so vielen Minuten, wie du wählst. Standardmäßig aus, unter Einstellungen › Allgemein.
- **Decoder, der nicht neu startet:** NBMODES bleibt offen, stoppt TX und versucht es nach 5, 15 und 60 Sekunden erneut. In MSK144 kannst du weiter senden.
- **Multi Answer** ist beim Start von NBMODES immer aus.
- **Schließen während eines QSOs:** Du kannst **Am QSO-Ende schließen** wählen.
- **Hound:** Wie viele Minuten gerufen wird, stellst du in den Einstellungen ein.

## Fenster

- **Menü immer sichtbar** (IK0NHT, Pierluigi): Das Kästchen, das es ausblendete, gibt es nicht mehr.
- **Gearbeitete Stationen in jeder Nachricht durchgestrichen** (IZ8EDJ, Oreste), nicht nur in CQ und 73.
- **Warnung «ruft dich»** (IZ0BTV, Simone): Mit «CQ: Keine» bleibt sie auf dem Bildschirm, solange dich jemand ruft. Bei mehreren Warnungen wechseln sie sich ab.
- **Zwei Designs mit hohem Kontrast**, schwarz und weiß, und besser lesbare dunkle Designs.
- **Strg und Mausrad** ändern die Größe der Dekodierungen. Die abwechselnd getönten Zeilen stehen im Menü Ansicht.
- **Doppelempfang** (IK0NHT): «[S]» markiert die Zeilen, die nur das SDR gehört hat. Der Breitbandempfang umfasst jetzt auch 160 und 80 Meter.

## Log, Netz und Dateien

- **eQSL, QRZ und Club Log:** Ohne Netz warten die QSOs und gehen später von selbst hinaus. **Nicht gesendet** im Log-Fenster sagt, welche fehlen und warum. Nach einer Korrektur fragt NBMODES, ob das QSO noch einmal gesendet werden soll.
- **eQSL-Passwort** im Schlüsselbund des Systems, nicht mehr im Klartext. Gehst du zu einer älteren Version zurück, musst du es neu eingeben.
- **US-Bundesstaaten nach Band:** eine Tabelle der gearbeiteten und bestätigten Staaten, im Menü des Log-Fensters.
- **JTAlert und GridTracker** bekommen auch die Zeilen, die von den Filtern ausgeblendet werden. Ein anderes Programm kann NBMODES nicht mehr schließen.
- **KiwiSDR:** Was er hört, geht nicht mehr an PSK Reporter oder LiveCQ.
- **Gespeicherte WAV-Dateien:** höchstens 5 GB oder so viel, wie du wählst. Beim ersten Mal kommt drei Tage vor dem Löschen eine Warnung.
- **Die letzten 10 Minuten Audio** zum erneuten Dekodieren. Standardmäßig aus.
- **Beschädigte Einstellungen:** NBMODES stellt von selbst die Kopie eines früheren Tages wieder her und sagt es dir.
- **WSJT-X-Konfigurationen** lassen sich als vollständige Profile importieren.

## Leichter

- Die MSHV-Engines belegen 71–78 MB weniger Speicher, und das Protokoll wird viel seltener auf die Festplatte geschrieben.

Diese Funktionen wurden am PC getestet, noch nicht auf Sendung. Wenn du sie benutzt, sag uns bitte, wie es gelaufen ist.

# Neu in 1.18.0

## QSOs und Dekodierung

- **Multi Answer, TX blieb aus** (IZ0BTV, Simone): NBMODES geht jetzt von selbst wieder auf CQ, auch wenn die Gegenstation dein RR73 verpasst und den Rapport wiederholt. Das Protokoll sagt, warum TX ausgegangen ist. RR73 wird sofort noch einmal gesendet, auch wenn «CQ:» aus ist.
- **Multi Answer mit mehreren Slots** (IW0QOX, Andrea): Stationen, die das QSO schon abgeschlossen haben, bekommen 73, kein weiteres RR73.
- **Zweifelhafter Locator:** In FT8 und FT4 markiert ein Zeichen «⚠» einen Locator, der weit vom Land des Rufzeichens entfernt ist. Die Zeile bleibt, zählt aber nicht als neues Feld.
- **Rufzeichen und Locator ohne CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» erscheint nicht mehr als Japan; das Land ist das des Rufzeichens.
- **Doppelklick auf das 73 eines zusammengesetzten Rufzeichens** (IZ7NLJ): Bei einer Zeile wie «IU5SEY/7 \<E21EIC\> 73» wird jetzt E21EIC gerufen. Vorher blieb der vorige DX eingetragen und bekam das 73.
- **MSK144:** Ein zusätzlicher Versuch bei Pings, bei denen sich die Phase des Signals verschiebt. Er ergänzt den bisherigen Decoder, ohne ihn zu ändern.
- **FSK441, zweiter Decoder (N):** jetzt standardmäßig an und einmalig auch für alle eingeschaltet, die aktualisieren. Schaltest du ihn aus, bleibt er aus.
- **FT8, weniger falsche Rapporte:** Die vom Decoder aus der vorherigen Periode übernommenen sind weg.
- **Hound-Warnung:** Eine Meldung sagt dir, wenn Hound oder SuperHound auf der normalen FT8-Anruffrequenz eingeschaltet ist.

## Fenster

- **Fenster passen sich besser an:** Bei gleicher Größe sehen sie immer gleich aus, und die Schaltflächen werden schmaler, statt über den Rand zu ragen.
- **Dieselben Befehle in jeder Ansicht.** Die Befehle einer einzelnen Betriebsart erscheinen nur in dieser Betriebsart.
- **QSO- und Feldzähler** für die verwendete Betriebsart.
- **Log-Fenster nach Datum und Uhrzeit sortiert** (IC8FAX).
- **Farbe in allen Zeilen** (IK3BNO, Emiliano): ab Werk eingeschaltet, einmalig auch für alle, die aktualisieren.
- **Wasserfall mit der Skala oben** (IC8AIK, Mario): wählbar über die Schaltfläche für Linien und Uhrzeit im Spektrum.
- **Dunkle Designs:** Das Grün für «schon gearbeitet» ist dunkler, der Text ist lesbar.
- **Kleinere Rufzeichen zwischen < >** (IZ7NLJ): wählbar im Menü Ansicht, standardmäßig aus. Lange Zeilen brauchen weniger Platz, und das Land ist besser zu lesen.
- **Frequenzliste** (IZ7NLJ): Unter Einstellungen › Allgemein wählst du Schriftart und Ausrichtung. Die Seite Frequenzen hat drei innere Reiter und die Filter Band und Modus und ist auch bei 1024x768 gut lesbar.
- **JTDX-Ansicht** (IZ7NLJ): Der Balken zwischen den beiden Dekodierfenstern lässt sich weiter nach rechts ziehen.

## Funkgerät und SDR

- **Klick auf die Betriebsart** (IK0NHT, Pierluigi): Bringt das Funkgerät zurück in den Datenmodus, wenn ein anderes Programm es in LSB oder CW gelassen hat.
- **IC-7610 als SDR** (IK0XBX): Ein einziger Eintrag, «IC-7610 (automatisch)», findet den richtigen Weg von selbst.
- **KiwiSDR und Netzwerk-SDRs:** Füge die Adresse der Webseite ein; die zuletzt benutzten und die Lieblingsempfänger bleiben gespeichert.
- **MAP65 und QMAP mit mehr Empfängern:** RTL-SDR, Airspy, HackRF, SoapySDR und HPSDR, auch mit zwei Antennen. Linrad funktioniert wie bisher. Sie folgen dem Funkgerät auch mit dem SDR an dessen ZF-Ausgang.
- **Breitband in Reitern** (IK0NHT): KW und 50 MHz, VHF mit Transverter, MAP65 und QMAP, jeder mit eigenen Kanälen.
- **MSKMAP, experimentell:** Ein eigenes Programm, das MSK144 über die ganze Breite des SDR dekodiert. Doppelklicke auf eine Station, und NBMODES wechselt dorthin, mit schon eingetragenem Rufzeichen; TX schaltest du selbst ein.
- **Profile** (DK5EW): Rufzeichen und Locator sind schon ausgefüllt, und eine Schaltfläche legt das Profil für ein weiteres Funkgerät an. **In ein Profil für ein Funkgerät umwandeln…** gibt einem Profil, das nur das Rufzeichen änderte, sein eigenes Funkgerät und Audio.

## Netz und Log

- **LiveCQ von N6NU:** Du kannst deine Dekodierungen senden und die der anderen lesen. Standardmäßig aus.
- **DX-Cluster** (IC8FAX): Schriftart wählbar, Einstellungen im selben Fenster, automatischer Spot jedes QSOs (standardmäßig aus).
- **LoTW** (DD0VF, Steffen): Ein frei wählbares Enddatum, und die Optionen lassen sich auch über die Filter öffnen.
- **QRZ und Club Log** (IU8MHG, Gianni): Mit dem Schlüssel mitkopierte Leerzeichen werden entfernt, und der Schlüssel lässt sich über das Menü neu eingeben.
- **QSOs aus Log4OM und CQRLOG importieren:** Frequenz, Tag und Uhrzeit stimmen. Wer schon aus CQRLOG oder einem anderen SQLite-Log importiert hat, sollte diese QSOs vor einem neuen Import löschen, sonst sind sie doppelt.
- **Genauerer US-Bundesstaat:** Liegt ein Locatorfeld in mehreren Staaten, wird der Locator aus CALL3 benutzt, und der Staat kommt auch ins Log. **Fehlende US-Staaten ergänzen…** im Menü des Log-Fensters vervollständigt die alten QSOs: Es zeigt die Zahlen und fragt vorher.
- **Gespeicherte WAV-Dateien** auch nur für **1 Tag**: Datei › Speichern › Gespeicherte WAV-Dateien behalten.

## Leichter

- Das stündliche Speichern der CALL3.TXT dauert statt etwa 3,5 nur noch 0,3 Sekunden. Das Befehlsfeld wird nicht mehr bei jedem Beginn und Ende von TX neu vermessen. Außerhalb von FT8 und FT4 werden etwa 50 MB freigegeben.

Diese Funktionen wurden am PC getestet, noch nicht auf Sendung. Wenn du sie benutzt, sag uns bitte, wie es gelaufen ist.

# Neu in 1.11.0

Die 1.11.0 räumt die Oberfläche auf (ein einziges Menü ☰ in jeder Ansicht, dieselben Befehle in jeder Ansicht, Tooltips in den Menüs), übernimmt von JTDX die Hervorhebung und einen viel vollständigeren Import der Einstellungen, macht die automatischen Updates und das Aufräumen der gespeicherten Dateien sicher und bringt neu den Rotor auf die Hotspots, KiwiSDR und SpyServer sowie Textfenster für den Cluster und die Flugzeuge. Solange eine neue Funktion ausgeschaltet ist, bleiben Dekodierungen, Dateien und Bildschirm wie bisher.

## Umstieg auf 1.11.0 (zuerst lesen)

- **Hast du 1.9.0 oder 1.10.0, musst du 1.11.0 oder neuer einmal von Hand installieren.** Diese Versionen erkennen das neue Update-Paket (`.nbmpkg2`) nicht. Lade das Installationsprogramm von der Release-Seite von NBMODES-IC8TEM auf GitHub: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) für 64-Bit-Windows, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) für 32-Bit-Windows, also dieselbe Art wie bisher. Installiere es über die alte Version: Einstellungen und Log bleiben erhalten.
- **Danach kommen die Updates automatisch, mit Bestätigung**: NBMODES lädt die neue Version selbst herunter, prüft sie, fragt dann **Install now?** (Jetzt installieren?) und installiert erst, wenn die Station ruht (siehe «Automatische Updates» im Kapitel **Kontrollwerkzeuge**).
- Der neue Paketname schützt alle, die die 32-Bit-Version benutzen: Vorher konnten sie das 64-Bit-Paket erwischen, und NBMODES startete nicht mehr.

## Ein einziges Menü ☰ und Tooltips in den Menüs

- **Ein einziges Menü in jeder Ansicht.** In der normalen und der JTDX-Ansicht hat die blaue Leiste oben nur noch **☰ Menü** (die Wörter Datei, Ansicht, Dekodieren… stehen dort nicht mehr); in der Kompakt- und der MSHV-Ansicht gibt es die gewohnte Taste **☰**. **Strg+Umschalt+M** öffnet es in jeder Ansicht. Ganz oben steht **Automation** (Automatisierung) mit Multi Answer, Jagd W&P+, Wait and Pounce, Antwort auf CQ, DXpedition Fox/Hound, Locatoren und DXCC; darunter wie bisher Datei, Ansicht, Dekodieren, Zubehör, Werkzeuge, Profile und Hilfe. Die Einträge von Automation bleiben auch im Zubehör. In diesem Handbuch bedeutet «Datei › …» «☰ › Datei › …». Die Tastenkürzel bleiben gleich.
- **Menu tooltips** (Menü-Tooltips): Bleibt die Maus auf einem Menüeintrag stehen, siehst du, was er tut, ob er dich senden lässt und warum er grau ist. Ausschalten mit **☰ › Ansicht › Menu tooltips** (standardmäßig an).
- In den Fenstern mit Reitern werden die Reiternamen nicht mehr abgeschnitten.

## Die Ansichten: überall dieselben Befehle

- **Ein Befehl ist in jeder Ansicht derselbe**: **Auto Seq**, **Nur CQ**, **F Tol**, **Tx CQ** und **Tx-Frequenz halten** (in der JTDX-Ansicht **Tx/Rx Split** genannt) funktionieren in jeder Ansicht gleich, und die Kopien sind grau, wenn der echte Befehl grau ist. Zeigt eine Ansicht einen eingeschalteten Befehl nicht, sagt sie es: **⚠ Active, not shown here: …** (Aktiv, hier nicht angezeigt: …).
- **Profil, Modus und Band in der blauen Leiste**: Der **Profilschalter** mit dem Profilnamen (mit «+», um ein neues Profil anzulegen) steht in der blauen Leiste oben, gleich nach dem Titel und vor ☰ Menü. Ist die blaue Leiste zu schmal (Fenster unter etwa 900 Pixeln), weicht der Profilschalter einer Taste mit dem Profilnamen unten im Fenster; in der Kompakt- und der MSHV-Ansicht steht diese Taste im unteren Streifen. Die Zeilen Modus und Band lassen sich mit **Ansicht › Show the Mode and Band rows** (Zeilen Modus und Band anzeigen) ausblenden oder mit **Einstellungen › Verschiedenes › Mode and Band rows:** (Zeilen Modus und Band), mit den Werten **Automatisch**, **Always shown** (immer angezeigt) und **Always hidden** (immer ausgeblendet). Mit **Automatisch** (Standard) werden sie ausgeblendet, wenn das Fenster schmaler als 1100 Pixel ist; dann erscheinen in der blauen Leiste die Auswahllisten **Modus** und **Band**, mit denselben Modi und Bändern wie die Tasten.
- **Normale Ansicht in kleinen Fenstern**: Unter etwa 1440×900 klappt die Statusspalte in eine Taste **Status** ein; unter 1100 Pixeln werden die Dekodierfenster breiter.
- **Kompaktansicht**: Bei ausgeschaltetem Multi Answer gibt es das Feld **Commands** (Befehle) mit den Befehlen der Karte, und unter den Tasten stehen immer **Vol RX**, **Vol TX** und **Tx-Frequenz halten**.
- **JTDX-Ansicht**: Der Trenner zwischen den Dekodierungen und dem rechten Teil lässt sich verschieben und bleibt gespeichert; die Fox-Karte erscheint bei 1024×768 vollständig.
- **JTDX-Ansicht mit drei Spalten**: Auf 15"-Bildschirmen (1366×768, 1280×720) stehen Bandaktivität, Rx-Frequenz und die Befehle nebeneinander. **JTDX view, two columns** (JTDX-Ansicht, zwei Spalten) ist die zweite Wahl in **☰ › Ansicht › Anordnung des Hauptfensters**: Dekodierungen nebeneinander in voller Breite und Befehle in einem Streifen darunter. Bis 1366 Pixel ist die Karte Multi Answer kompakter.
- **Maximiertes Fenster beim ersten Start**: Beim ersten Mal öffnet sich das Hauptfenster maximiert; danach öffnet es sich wieder so, wie es beim Schließen war.
- **MSHV-Ansicht**: Wird der Platz knapp, gibt zuerst das Spektrum nach, so bleiben Dekodierungen und Befehle vollständig; beim Wechsel auf MSK144 springen die Befehle nicht mehr aus ihrer Position.
- **Schmaleres Spektrum**: Auf 4:3-Monitoren geht der Wasserfall bis auf 0–3000 Hz in 1024 Pixeln herunter, die Kopfzeile bricht um, und es gibt das Feld **Skalieren** wie in JTDX.
- **Audiospektrum standardmäßig von 0 bis 3000 Hz**: Beim ersten Öffnen zeigt das Spektrum 0–3000 Hz, und **Start** bleibt in der Kopfzeile immer sichtbar. Das **Dekodieren** reicht aber immer bis mindestens 4000 Hz: Signale über 3000 Hz werden dekodiert, auch wenn du sie im Spektrum nicht siehst.
- **MS-Anzeige in einem eigenen Fenster**, ein Drittel kleiner, mit gleich großer Schrift.
- **Mausrad erst nach einem Klick**: Vol RX, Vol TX, AGC und Pegel ändern sich mit dem Mausrad erst nach einem Klick auf den Schieberegler, damit du sie nicht aus Versehen verstellst, wenn die Maus darüberfährt.

Siehe das Kapitel **Das Hauptfenster**.

## Fox, Hound, SuperFox und SuperHound in jeder Ansicht

Das Untermenü **DXpedition (Fox/Hound)** steht in **☰ › Automation** und in **☰ › Dekodieren › Modus**, mit einer einzigen markierten Wahl (Aus, Hound, SuperHound, Fox, SuperFox), dazu «Automatisch Hound, wenn ein Fox gehört wird» und «SuperFox im normalen FT8 erkennen»; eine rote Taste zeigt den Zustand. Mit Fox oder SuperFox schaltet sich Multi Answer aus und kommt mit normalem FT8 zurück. Beim Verlassen von FT8 schalten sich Fox und Hound selbst aus, zusammen mit Tx aktivieren.

## Filter, Bypass, Hervorhebung und rote Zeilen

- **Taste Bypass** im Kopf der Bandaktivität, in jeder Ansicht: Sie zeigt kurz alles; sie ist nie zusammen mit Filter und CQ/73 eingeschaltet.
- **Derselbe Empfangsblock in jeder Ansicht**: Tiefe, NB2, ZAP, AGCc, Filter, Bypass, CQ/73 und **More…** (Mehr…); das Menü **☰ › Dekodieren** ist in dieselben Gruppen geordnet (**Signal cleaning** (Signalbereinigung), **Lines to show** (anzuzeigende Zeilen), Meteorscatter). Keine Option wurde entfernt.
- **Highlight callsigns, grids and countries** (Rufzeichen, Locator und Länder hervorheben) wie in JTDX: Die gesuchten Zeilen erscheinen in kursiven Großbuchstaben in der Farbe deiner Wahl, ohne dass etwas ausgeblendet wird. In der JTDX-Ansicht heben die drei Zeilen «Rufzeichen / Locator / Länder» jetzt hervor, statt auszublenden.
- **Wer dich ruft, ist immer rot**: roter Hintergrund und schwarzer Text in jeder Ansicht und jedem Fenster.
- **Filterfelder ohne Längenbegrenzung**, und in den DXCC-Filtern funktioniert auch der kurze Ländername («Germany»).
- «Nur CQ/73» filtert auch in der SWL-Ansicht und auf den bestätigten AP-Zeilen.

Siehe das Kapitel **Farben, Benachrichtigungen und Filter**.

## Vollständigerer Import aus JTDX

**☰ › Datei › Einstellungen aus WSJT-X / JTDX / MSHV importieren…** übernimmt aus JTDX jetzt beide Farbsätze (hell und dunkel), die Nachrichtenfilter, die Listen Gesucht, die Alarme und den Locator bis 8 Zeichen; mit TCI-Audio schaltet es auch TX-Audio über TCI ein. Außerdem übernimmt es die gesuchten Länder (auch die WAE-Gebiete), die JTDX-Filter, die Rufzeichen oder Länder ausblenden (wenn sie in JTDX eingeschaltet waren), **Hide partially transmitted messages** (teilweise gesendete Nachrichten ausblenden) und die Zahl der FT8-Durchläufe. Passwörter und Tokens werden nie übernommen. Siehe das Kapitel **Installation und erster Start**.

## Dekodieren

- **Zusammengesetzte Rufzeichen**: Ein zusätzlicher Speicher im Multithread-FT8-Decoder, standardmäßig an, findet mehr Zeilen mit zusammengesetzten Rufzeichen oder «< >».
- **JTDX-rc9-Frontend** und **WSJT-X b8 zusätzlich**: zwei experimentelle Optionen des FT8-Decoders, standardmäßig aus.
- **MSK144**: Ein Ping wird nur einmal dekodiert, keine doppelten Zeilen mehr.
- **Locator-Suche** (Taste **Nachschlagen**, Strg+L, Doppelklick) auch jenseits von einer Million Zeilen in CALL3.TXT: Vorher wurden die Rufzeichen nach OM6KDD nicht gefunden.
- **Dekodieren mindestens bis 4000 Hz**: auch die späte Phase und der zweite SDR-Kanal, die vorher bei 3200 Hz aufhörten.
- **Tx CQ sofort grau**, wenn das Rufzeichen zusammengesetzt wird, auch beim Schließen der Einstellungen und beim Wechsel des Unterprofils; die CQ-Frequenz lässt sich nur mit eingeschaltetem **Tx CQ** eintippen.
- **Zwei NBMODES offen**: Die Dekodierungen der späten Phase vermischen sich nicht mehr zwischen den beiden Kopien.

## Funkgerät und CAT

- **TX auf derselben Frequenz wie der DX**: Das neue Kästchen **Allow TX on the same frequency as the DX** (TX auf derselben Frequenz wie der DX erlauben) im Feld **Verhalten** von *Einstellungen › Allgemein* ist **standardmäßig an**, auch für alle, die aktualisieren. In FT8 und FT4 entfällt der Anti-QRM-Stopp von WSJT-X: Rufst du den DX auf seiner eigenen Frequenz und er antwortet jemand anderem, läuft TX weiter. Der Stopp bleibt bei Fox/Hound, in Contesten, mit Jagd W&P+ und mit Multi Answer. Willst du das Verhalten von WSJT-X und JTDX, nimm den Haken heraus. Gewünscht von IK0NHT.
- **Funkgerät ein- und ausschalten** aus dem Programm, wie in JTDX: **☰ › Werkzeuge › Radio power** (Funkgerät ein/aus) und zwei Kästchen in **Einstellungen › Funkgerät**.
- **Split «Fake It»**: Ein von einer anderen Nutzung übrig gebliebenes VFO B wird nicht mehr zur Sendefrequenz; die Sendefrequenz wird vor der PTT geprüft.
- **Ohne CAT** startet das Programm wieder auf der zuletzt benutzten Frequenz.
- **ALC**: Die Grenze von Vol TX bleibt fest und sinkt nicht mehr bei Funkgeräten, die die ALC nur als 0 oder 100 % melden.
- **Doppelklick auf einen Spot bei eingeschaltetem Tx aktivieren**: Das Band wechselt und Tx aktivieren schaltet sich aus, damit die alte Nachricht nicht auf dem neuen Band gesendet wird.
- Unter Linux ist die Auswahlliste der Soundkarte eine normale Liste mit Bildlaufleiste.
- **Funkgeräte über TCI**: Antwortet das SDR-Programm (ExpertSDR, Thetis…) nicht mehr, obwohl die Verbindung offen ist, oder kommt das RX-Audio nicht mehr an, merkt NBMODES das, meldet es in der Statuszeile und verbindet sich alle 5 Sekunden selbst neu; es sendet nicht, bis die Verbindung zurück ist.
- **Ein zweites NBMODES am selben Funkgerät**: Steuert schon ein anderes NBMODES dasselbe Funkgerät (derselbe COM-Port oder dasselbe TCI), startet die zweite Kopie **ohne CAT, nur Empfang**: Sie empfängt das Audio, steuert das Funkgerät nicht und sendet nicht. Die Einstellungen ändern sich nicht.
- **CAT hängt im Treiber**: Antwortet das Funkgerät 45 Sekunden lang nicht, sagt dir eine Warnung, was zu tun ist (das USB-Kabel für einige Sekunden abziehen); NBMODES verbindet sich selbst neu. Der Link **Details** im roten Fenster zeigt die letzten Hamlib-Meldungen, und der Hamlib-Fehler steht in einem einzigen Satz.
- **Hängende Kopie beim Start**: Ist eine Kopie von NBMODES beim Schließen hängen geblieben, kannst du sie beim Start schließen und normal starten.
- **Uhr selbst korrigiert**: Geht die PC-Uhr vor oder nach, misst NBMODES das mit dem NTP-Server (oder, wenn kein Server antwortet, mit dem mittleren DT der Dekodierungen) und korrigiert bis zu 3 Sekunden für Empfang und Senden, ohne die Windows-Uhr anzutasten. Siehe «Uhr und Periode» im Kapitel **Das Hauptfenster**.

## Log

- Nach jedem geloggten QSO meldet die Statuszeile «QSO with … logged (Band Modus)» (QSO mit … geloggt).
- Die RX-Frequenz im Log wird mit dem RX-Audio berechnet, und im Fenster **QSO loggen** gibt es das Feld **TX Frequency** (TX-Frequenz): Ideen von PA1HD für QO-100.
- Das Logfenster wird nach jedem QSO aktualisiert.

## SDR, Breitbandempfang, Cluster und Flugzeuge

- **KiwiSDR** (I/Q und Audio) und **SpyServer**: Netzwerkempfänger, nur Empfang.
- Reiter **DX alerts** (DX-Alarme) im KW-Breitbandempfang: eine Zeile für jeden zu rufenden DX, mit den Bändern und Modi, auf denen er gehört wird.
- **Doppelempfang SDR + Funkgerät** mit richtigen Zählern und einer Bremse für entfernte Empfänger.
- **ExtIO mit derselben Architektur wie das Programm**: Das 64-Bit-NBMODES (x64) lädt 64-Bit-ExtIO-DLLs, das 32-Bit-NBMODES (x86) lädt 32-Bit-ExtIO-DLLs (fast alle, die für HDSDR gemacht sind). Eine DLL mit der falschen Architektur gibt eine klare Meldung: Installiere das NBMODES mit derselben Architektur wie die DLL.
- Fenster **Telnet cluster** (Telnet-Cluster) mit dem Text des Servers und Fenster **Aircraft data** (Flugzeugdaten) mit jedem Austausch mit airplanes.live, VHF e Superiori und OpenSky.
- Zweiter Kanal und breite Kanäle in einem eigenen Thread: etwa ein Viertel weniger CPU ab vier Kanälen.

## Rotor und das Fenster «Station»

- **☰ › Werkzeuge › Station (rotator, power, SWR)…** (Station: Rotor, Leistung, SWR): Rotor (Tasten Turn, Stop, To DX, Long path) und Leistungsmesser des Funkgeräts in einem Fenster.
- **Rotor auf den Hotspots A/B** in den Meteorscatter-Modi, mit der zu Beginn des Skeds gewählten Seite.

## Makros wie bei MSHV

Die Makros Tx1–Tx7 wie bei MSHV, auch für MSK144, FT8, FT4, Q65 und JT65, stehen im Reiter **Tx-Makros** der Einstellungen; **☰ › Werkzeuge › MS macros (as MSHV)…** (MS-Makros wie bei MSHV) öffnet diesen Reiter. Die Standardmakros ergeben dieselben Nachrichten wie bisher.

## Speicher auf PCs mit wenig RAM

- **Wasserfall und Grafikkarte**: Mit manchen Grafikkarten belegte der von der GPU gezeichnete Wasserfall immer mehr Speicher. Jetzt merkt NBMODES das, verlegt das Zeichnen auf den Prozessor und meldet es in der Statuszeile. Mit **☰ › Ansicht › Darstellung › Darstellung von Wasserfall und Spektrum › Automatisch (GPU, wenn geeignet)** versucht es die GPU nach 7 Tagen erneut; mit **Immer mit der GPU** bleibt es auf der GPU.
- **Verlauf der Bereiche**: Auf PCs mit 4 GB RAM oder weniger behalten die Dekodierbereiche die letzten 1000 Zeilen (bis 1.13 waren es 2000; in der 32-Bit-Version mit mehr als 4 GB sind es 2000), damit der Speicher in langen Sitzungen nicht wächst.
- **Schnellere CALL3.TXT**: Sie wird in einem Bruchteil einer Sekunde gelesen, die späte Phase hält keine zweite Kopie davon im Speicher, und die Datei wird höchstens einmal pro Stunde und beim Schließen gespeichert.

## Schließen, Hänger und Protokolle

- **Kein Hängen mehr beim Schließen**: Auf das Funkgerät wird höchstens 10 Sekunden gewartet, und CALL3.TXT wird im Hintergrund geschrieben; NBMODES schließt sich, auch wenn das Funkgerät oder eine Verbindung nicht antwortet.
- **Warnung bei Hängern**: Bleibt NBMODES 60 Sekunden lang eingefroren, sagt es ein Fenster «NBMODES is not responding» (NBMODES reagiert nicht) und legt auf dem Desktop eine Zip-Datei für den Support an, die du an IC8TEM schickst. Du kannst **Wait** (Warten) oder **Schließen** wählen.
- **«Preparing the callsign list…»** (Rufzeichenliste wird vorbereitet…): Diese Zeile erscheint in der Statuszeile, während NBMODES die Rufzeichenliste neu liest, damit es nicht eingefroren wirkt.
- **Ausführliche Protokolle**: Die letzten 30 Tage bleiben erhalten, ältere werden von selbst gelöscht.

## Sicherere Updates und gespeicherte Dateien

- **Updates mit Bestätigung**: nur offizielle Versionen, kein Token anzulegen, nie während des Sendens, eine einzige heruntergeladene Kopie, eine Sicherungskopie vor der Installation und Rückkehr zur vorigen Version, wenn etwas schiefgeht.
- **Aufräumen der gespeicherten Dateien**: «Gespeicherte Dateien nach 30 Tagen entfernen» und «Gespeicherte WAV-Dateien behalten» löschen nur die Dateien mit den Namen, die das Programm ihnen gibt; vorher löschte die erste Option alles Alte im Ordner.
- **Update-Prüfung höchstens einmal am Tag** (bis 1.12): NBMODES fragt GitHub nicht bei jedem Start; **Jetzt prüfen** prüft immer sofort.
- **Startbildschirm**: Hast du **Do not show this again** (Nicht mehr anzeigen) angehakt, erscheint er mit jeder neuen Version noch einmal; jetzt nimmt das Kästchen den Klick immer an.

## Letzte Ergänzungen der 1.11.0

- **Auf PCs, die nicht mithalten** (Eintrag 490): Die erste Dekodierung geht bis 3000 Hz statt bis 4000, danach werden Durchläufe und Empfindlichkeit verringert; sobald der PC wieder Luft hat, geht sie von selbst auf 4000 Hz zurück. Siehe den Abschnitt **Langsame PCs: Ausdünnen der Kandidaten**.
- **JTDX-Ansicht** (Eintrag 500): Unter **Nachschlagen** und **Hinzufügen** liest du Azimut und Entfernung des DX (**Az** und **km**; in den MS-Modi auch **HOT** und **El**), wie in JTDX. Die Tasten Tx1–Tx6 lassen sich auch mit einem schmalen Fenster lesen, und das abgetrennte Fenster **Status and decoding** (Status und Dekodierung) öffnet sich neben dem Hauptfenster.
- **Kompaktansicht: «Wer empfängt mich»** (Eintrag 503): Bei ausgeschaltetem Multi Answer zeigt die Karte **Wer empfängt mich**, die letzten Stationen, die dich laut PSK Reporter empfangen haben (Rufzeichen, dB, Entfernung, vor wie vielen Minuten); «neueste/weiteste» ändert die Reihenfolge, und ⧉ öffnet die vollständige Liste, die es auch unter **Fenster › Stationen, die mich empfangen (PSK Reporter)** gibt.
- **Keine roten und blauen Hervorhebungen mehr** (Eintrag 502): Die roten (Rufzeichen des DX) und blauen (Locator des DX) Hervorhebungen, die von WSJT-X Improved stammten, sind in jeder Ansicht entfernt; die beiden Kästchen sind aus den Einstellungen verschwunden.
- **Multi Answer** (Eintrag 499): Eine Station aus der Warteschlange, die nie antwortet, wird nach 3 Rufen verlassen; eine, die schon geantwortet hat, folgt der Einstellung «Versuche pro Slot, bevor er verlassen wird». Ruft sie wieder, kommt sie zurück in die Warteschlange. Wechselst du das Band am Knopf des Funkgeräts, halten Multi Answer und Jagd W&P+ an.
- **FT-847** (Eintrag 504): Hake **PWR und SWR lesen und anzeigen** an (Einstellungen › Funkgerät) und stelle die METER-Taste des Funkgeräts auf PO: Im TX zeigt NBMODES die Leistung wie JTDX (Watt als Richtwert). Die Leistung des FT-847 lässt sich nicht über CAT einstellen: Statt des Schiebereglers **Leistung** steht dort der Text «Leistung: am Gerät».
- **CAT-Port** (Eintrag 499): Verschwindet der COM-Port für CAT, verbindet sich NBMODES von selbst neu, sobald er zurückkommt (TX bleibt aus). Ein falscher Modus des Funkgeräts wird von NBMODES korrigiert (Eintrag 497). **CAT testen** in einer Kopie nur zum Hören bleibt rot («Funkgerät bereits belegt») (Eintrag 491).
- **Hilfe und erster Start** (Eintrag 491): **Hilfe › Startbildschirm wieder anzeigen**; beim ersten Start einer neuen Version erscheint, nur einmal, ein kleines Fenster mit den Neuigkeiten und der Taste **Handbuch öffnen**; die zweite MS-Anzeige hat eigene Einstellungen; der JTDX-Import übernimmt auch das Ein- und Ausschalten des Funkgeräts (RigPower); die Support-Zip-Datei heißt `NBMODES-support-…zip`.
- **Beim Senden hängen geblieben** (Eintrag 494): Bleibt NBMODES beim Senden länger als 15 Sekunden hängen, gibt es PTT und Audio von selbst frei und schaltet **Tx aktivieren** aus: Das Senden beginnt erst wieder, wenn du es wieder einschaltest.
- **Festplatte** (Eintrag 494): Die ausführlichen Protokolle überschreiten zusammen nicht 200 MB; bei weniger als 500 MB freiem Platz auf der Festplatte löscht NBMODES die gespeicherten WAV-Dateien, die älter als einen Tag sind (nie die des letzten Tages).
- **Audio und Standby** (Eintrag 495): Bleibt das Audio stehen, kommt nach 5 Sekunden eine Warnung und ein neuer Versuch; nach dem Standby schaltet NBMODES **Tx aktivieren** aus und verbindet Funkgerät und Audio neu (eine Korrektur der Uhr ist kein Standby); ist der UDP-Port schon belegt, bietet ein Fenster neue Ports an oder sucht andere.
- **Selbstreparatur** (Eintrag 496): Ein Decoder, der sich schließt, startet von selbst neu; ein gesperrtes ADIF-Log: Ersatzdatei und neuer Versuch; Fenster außerhalb des Bildschirms kommen auf den Bildschirm zurück. Stellt das Antivirenprogramm den Decoder oder eine seiner DLLs unter Quarantäne, schließt sich NBMODES nicht: Eine Warnung sagt, welche Datei fehlt und wie du sie wiederherstellst (oder neu installierst), mit der Taste **Erneut versuchen**; solange sie fehlt, erinnert ein fester roter Text daran, und ein Klick darauf öffnet die Warnung wieder.
- **Speicher, ALL.TXT, Duplikate, .ini** (Einträge 497 und 499): Die 32-Bit-Version mit wenig Speicher gibt etwas frei und warnt einmal; ALL.TXT ist eine Datei pro Monat; ein doppeltes QSO wird trotzdem geloggt, mit einer Warnung; eine beschädigte .ini mit den Einstellungen wird von selbst durch die Sicherungskopie ersetzt.
- **Tests (`--test-mode`)** (Eintrag 492): NBMODES lädt nichts aus dem Internet (CALL3, LoTW, cty.dat, Hamlib, Beispiele, DXpedition-Kalender). Gelernte Locatoren gehen in `CALL3-in-attesa.txt` und beim Schließen in CALL3.TXT; eine CALL3.TXT mit doppelten Blöcken am Ende räumt sich selbst auf, ohne Einträge zu verlieren; manuelle, feste und Cluster-Einträge ändern sich nicht mehr mit den Spots.

### JTAlert mit NBMODES-IC8TEM benutzen

JTAlert kennt NBMODES-IC8TEM noch nicht beim Namen: Beim Start sucht es WSJT-X (`wsjtx.exe`) und übernimmt den UDP-Port aus dessen Einstellungen. Starte also WSJT-X einmal, vor NBMODES.

1. Notiere in WSJT-X unter Einstellungen › Berichte (Reporting) die Adresse und den Port des «UDP Server» (meist `127.0.0.1` und `2237`); lass «Accept UDP requests» eingeschaltet.
2. Trage in NBMODES, im selben Reiter, **dieselbe Adresse und denselben Port** ein, mit «Accept UDP requests» und «Identify as WSJT-X over UDP» eingeschaltet. Schließe NBMODES.
3. Starte WSJT-X und dann JTAlert; warte, bis es sich verbunden hat.
4. Schließe WSJT-X; **lass JTAlert laufen**.
5. Öffne NBMODES: Nach wenigen Sekunden erhält JTAlert Dekodierungen, Alarme und geloggte QSOs, und ein Doppelklick auf ein Rufzeichen in JTAlert beantwortet es in NBMODES.

Lass WSJT-X und NBMODES nie zusammen auf demselben UDP-Port oder demselben Funkgerät laufen. Der Port muss in beiden gleich sein, und JTAlert liest ihn nur beim Start: Änderst du ihn, schließe alles und starte neu. Startest du JTAlert neu, wiederhole die Schritte 3–5. Lass «Identify as WSJT-X over UDP» eingeschaltet. Mit `--rig-name` benutze für beide denselben Namen. JTAlert 2.100 und neuer läuft nicht unter Windows 7 oder 8.

## Dank

Dank an die Urheber der Ideen für die Filter **NB2** (NR0V, LZ2HV, DL2FW) und **ZAP** (K1JT und die WSJT Development Group), an PA1HD für die QO-100-Ideen und an die Tester dieser Version: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY und die anderen. Die Tester stehen auch im Kapitel **Danksagung**.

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

1. Starte das Installationsprogramm `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (64-Bit-Windows) oder `…-windows-x86-setup.exe` (32-Bit-Windows) und folge den Schritten. NBMODES wird neben WSJT-X und JTDX installiert, ohne sie zu berühren: Ordner, Einstellungen und Logs sind getrennt. Hast du 1.9.0 oder 1.10.0, lies «Umstieg auf 1.11.0».
2. Die SDRplay-API und die Icom-DLL für ExtIO sind nicht enthalten: Wenn du sie brauchst, lade sie von den Seiten der Hersteller.
3. Beim ersten Start läuft der **automatische Abnahmetest**: Er prüft Audio, CAT, den Decoder mit Test-WAV-Dateien, Ordner und Netzwerk und schreibt das Ergebnis ins ausführliche Protokoll (Zeilen `COLLAUDO`). Er sendet nie.

## Startbildschirm und Hauptfenster beim ersten Start

Während NBMODES startet, erscheint der **Startbildschirm**. Hakst du **Do not show this again** (Nicht mehr anzeigen) an, siehst du ihn nicht mehr, aber seit 1.11.0 erscheint er **mit jeder neuen Version einmal** wieder. Beim ersten Start öffnet sich das Hauptfenster **maximiert**; danach öffnet es sich wieder so, wie es beim Schließen war.

## Geführter erster Start

Beim ersten Start bietet ein Fenster Schritt für Schritt an:

- die **Einstellungen zu importieren** aus WSJT-X, JTDX oder MSHV (**Datei › Einstellungen aus WSJT-X / JTDX / MSHV importieren…**). Die Dateien der anderen Programme werden nur gelesen: Du siehst eine Vorschau, und die Einstellungen gelten, wenn du OK drückst. Aus JTDX kommen auch die Farben (hell und dunkel), die Nachrichtenfilter, die Listen Gesucht, die Alarme und der Locator bis 8 Zeichen, die gesuchten Länder (auch die WAE-Gebiete wie IT9 Sizilien), die JTDX-Filter, die Rufzeichen oder Länder ausblenden (nur wenn sie in JTDX eingeschaltet waren: Rufzeichen kommen in die Ignorierliste, Länder in die DXCC-Filter), **Hide partially transmitted messages** (teilweise gesendete Nachrichten ausblenden) und die Zahl der FT8-Durchläufe; Passwörter und Tokens werden nie übernommen;
- **das Log zu importieren** aus QLog, Log4OM, CQRLOG oder einer ADIF-Datei (**Datei › Log › QSOs importieren**). Das Original-Log wird nie verändert;
- **Rufzeichen, Locator und Soundkarte** zu prüfen. Fehlt die Soundkarte, sagt es sofort eine Warnung.

Um alles neu zu machen, gibt es **Datei › Geführte Neukonfiguration…** mit denselben Schritten.

## Stationsprofile

Wenn du mehrere Funkgeräte oder Stationen benutzt, ist jede WSJT-X-Konfiguration ein **Profil**. Das Menü **☰ › Profile** listet sie auf: Das aktive ist abgehakt, die anderen werden mit einem Klick aktiviert (Funkgerät, Audio und alle Profileinstellungen wechseln zusammen).

**Unterprofile pro Rufzeichen** sind etwas anderes: Sie ändern nur Rufzeichen und Locator (zum Beispiel IC8TEM zu Hause und IC8TEM/P portabel), und die Dekodierungen bleiben. In der normalen und der JTDX-Ansicht wählst du sie mit dem **Profilschalter** in der blauen Leiste oben, gleich nach dem Titel: Sein Menü listet die Profile auf (das aktive ist abgehakt), mit **New profile…** (Neues Profil…), **Edit this profile…** (Dieses Profil bearbeiten…) und **Delete this profile…** (Dieses Profil löschen…), und das **«+»** daneben legt ein neues an. Ist die blaue Leiste zu schmal (Fenster unter etwa 900 Pixeln), weicht der Profilschalter einer Taste mit dem Profilnamen unten im Fenster; in der Kompakt- und der MSHV-Ansicht steht die Taste im unteren Streifen. Während du sendest oder ein QSO halb fertig ist, wird der Wechsel abgelehnt.

# Das Hauptfenster

## Die Bereiche des Fensters

- **Bandaktivität** (links): alle Dekodierungen der Periode.
- **Rx-Frequenz**: die Zeilen deiner Empfangsfrequenz und des laufenden QSOs.
- **Befehlskarte**: Nachrichten Tx1–Tx6, Frequenz, Uhr, große Tasten (Tx aktivieren, TX stoppen, Monitor, Abstimmen), RX- und TX-Lautstärke.
- **Rechte Spalte**: die einklappbaren Karten **Status**, **Warteschlangen und Listen**, **Dekodieren**, FT8 Activity und Filter. Ziehe den Streifen am Rand, um sie breiter oder schmaler zu machen; Doppelklick stellt die automatische Breite wieder her.
- **Modus- und Bandtasten**: oben oder rechts in einer Spalte (**Ansicht › Bänder und Modes rechts**). Mit **Ansicht › Modus- und Bandtasten…** wählst du, welche Tasten erscheinen. Passen die Zeilen nicht hin, oder ist **Ansicht › Show the Mode and Band rows** (Zeilen Modus und Band anzeigen) aus, werden **Modus** und **Band** zu Auswahllisten in der blauen Leiste oben (*Einstellungen › Verschiedenes › Mode and Band rows:* Automatisch / Always shown / Always hidden; Automatisch blendet die Zeilen unter 1100 Pixeln Fensterbreite aus).
- **Spektrum**: Standardmäßig zeigt es 0–3000 Hz; das Dekodieren reicht trotzdem bis mindestens 4000 Hz (auch die späte Phase und der zweite SDR-Kanal; die untere Grenze folgt **Start**).

## Automatische Anordnung und kleine Bildschirme

**Ansicht › Anordnung des Hauptfensters** bietet drei Möglichkeiten:

- **Automatisch**: NBMODES wählt die Anordnung nach Breite und Höhe des Fensters;
- **Bandaktivität in voller Höhe**: Dekodierungen links in voller Höhe, Befehle rechts;
- **Klassisch**: die Anordnung von WSJT-X.

Im selben Menü wählst du im Abschnitt «Ansicht» die Ansicht: **Normale Ansicht**, **Kompaktansicht**, **MSHV-Ansicht** oder **JTDX-Ansicht**. Seit 1.11.0 sind die Befehle in jeder Ansicht dieselben; ein eingeschalteter Befehl, den die Ansicht nicht zeigt, wird als **⚠ Active, not shown here: …** (Aktiv, hier nicht angezeigt: …) aufgeführt.

Die **JTDX-Ansicht** ist wie in JTDX: Bandaktivität links in voller Höhe, die Befehle über und unter der Rx-Frequenz, mit schmalen Schaltflächen. Seit 1.12.0 gibt es die Formen mit drei und mit zwei Spalten nicht mehr.

Passt die gewählte Anordnung nicht ins Fenster, nimmt NBMODES die nächstliegende, die passt, und schreibt das ins Protokoll (Zeile «Disposizione finestra»).

### Kompaktansicht (zwei NBMODES nebeneinander)

**Ansicht › Kompaktansicht** (Strg+Umschalt+P) dient dazu, zwei NBMODES nebeneinander auf einem 1920×1080-Bildschirm zu haben, zum Beispiel eines pro Funkgerät. Statt der Menüleiste und der Schaltflächen gibt es eine einzige Zeile:

- **☰** öffnet das Menü, dasselbe wie in jeder Ansicht (auch mit Strg+Umschalt+M), mit **Automation** ganz oben;
- der **Name der Instanz** (der mit `-r` angegebene, zum Beispiel `nbmodes.exe -r "IC-9700"`) in ihrer Farbe; die Farbe ist auch der obere Rand der Zeile und wird mit **Ansicht › Farbe der Instanz…** geändert;
- die Auswahllisten **Band** und **Betriebsart**, dann Frequenz, UTC-Zeit, TX-Periode, Audiopegel und CAT-Status.

Die Bandaktivität nimmt links die volle Höhe ein; rechts bleiben Rx-Frequenz, die Befehlskarte und darunter **Multi Answer** (ausgeschaltet: eine kleine Karte mit **Einschalten**); bei ausgeschaltetem Multi Answer gibt es das Feld **Commands** (Befehle) mit den Befehlen der Karte, und unter den Tasten stehen immer **Vol RX**, **Vol TX** und **Tx-Frequenz halten**. Die Karten Status, Warteschlangen und Listen und Dekodieren, die Legende und die Schaltflächen verschwinden. In WSPR bleibt die Kartenspalte. Erneut Strg+Umschalt+P drücken, um zum vollständigen Fenster zurückzukehren.

Auf Bildschirmen unter 1600×900 gibt es in **Einstellungen › Allgemein › Bildschirm** den Eintrag **Kleiner Bildschirm**: schmalere Tasten und Felder und die Schrift MS Shell Dlg 2 mit 8 Punkt. Mit **Automatisch** entscheidet das Programm beim Start.

## Statuskarte

Die Karte **Status** zeigt in einem Raster: Funkgerät und CAT, TX, Leistung und SWR, laufende Aktivität, letzte Aussendung, Doppler, Netzwerk, Audio, RAM- und CPU-Verbrauch. Antwortet das Funkgerät nicht, fehlt das Audio länger als 10 Sekunden oder verliert das CAT Antworten, erscheint die Warnung hier und nicht in einem Popup.

## Uhr und Periode

- Die große **UTC-Uhr** zeigt die Zeit des PCs. Die Abweichung vom NTP-Server («NTP +0.03 s», standardmäßig `pool.ntp.org`, mit der rechten Maustaste änderbar) steht im Streifen unten rechts und wird über ±0,5 s rot.
- **Automatische Uhrkorrektur** (seit 1.11.0): NBMODES misst die Uhr mit dem NTP-Server (oder, wenn seit mehr als 30 Minuten kein Server geantwortet hat, mit dem mittleren DT der FT8/FT4-Dekodierungen) und **korrigiert sie selbst** bis ±3 s, einen Schritt pro Periode, nie während du sendest oder abstimmst. Es verschiebt nur seine eigenen Perioden (Empfang, Senden, UTC-Zeit der Dekodierungen); die Windows-Uhr wird nicht angetastet. Die Korrektur wird nicht gespeichert. Ein kleines Fenster oben rechts im Hauptfenster warnt, ohne etwas zu blockieren, zum Beispiel «⚠ Uhr geht 0.72 s vor (NTP)», mit den Tasten **Correct … s** (Korrigieren) und **Remove correction** (Korrektur entfernen) und dem Kästchen **Automatisch korrigieren**. Weicht die Uhr um mehr als 3 s ab, sagt es dir, die Windows-Zeit zu korrigieren (*Einstellungen › Datum und Uhrzeit › Jetzt synchronisieren*).
- **Rechtsklick auf die NTP-Abweichung** im unteren Streifen: **Automatisch korrigieren** (standardmäßig an; ist es aus, warnt NBMODES nur), **Remove correction (… s)** (Korrektur entfernen) und **NTP-Server...**, um einen anderen Server zu wählen.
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
- **Radio power** (Funkgerät ein/aus): **☰ › Werkzeuge › Radio power** schaltet das Funkgerät ein und aus, wie in JTDX (zwei Kästchen in *Einstellungen › Funkgerät*).
- Mit Split **Fake It** wird ein von einer anderen Nutzung übrig gebliebenes VFO B nicht mehr als Sendefrequenz genommen.
- **Funkgerät antwortet nicht** (seit 1.11.0): Das rote Fenster «Fehler der Funkgerätesteuerung» hat die Links **Einstellungen**, **CAT-Einstellungen suchen…** und **Details** (die letzten Hamlib-Meldungen). Hat das Funkgerät 45 Sekunden lang nicht geantwortet (die Verbindung hängt im Treiber seines Ports), sagt dir eine Warnung, das USB-Kabel des Funkgeräts für einige Sekunden abzuziehen (oder das Funkgerät aus- und wieder einzuschalten); NBMODES verbindet sich selbst neu, alle 5 s, nach der ersten Minute alle 30 s, und das Senden bleibt aus, bis du es wieder einschaltest.
- **TCI** (seit 1.11.0): Antwortet das SDR-Programm nicht mehr, obwohl die Verbindung offen ist, fordert NBMODES nach 10 Sekunden das RX-Audio neu an und schließt nach 20 Sekunden ohne Lebenszeichen die Verbindung und verbindet sich alle 5 Sekunden selbst neu, nie während du sendest. Das Fenster «TCI connection lost» (TCI-Verbindung verloren) meldet es; gesendet wird nichts, bis die Verbindung zurück ist.
- **Schließen und hängende Kopie**: Beim Schließen wartet NBMODES höchstens 10 Sekunden auf das Funkgerät. Hängt beim nächsten Start noch eine vorige Kopie, schließt die Taste **Close the stuck copy and start normally** (hängende Kopie schließen und normal starten) sie.

### Mehrere Programme am selben Funkgerät

NBMODES bietet einen **rigctld-Server** (127.0.0.1:4532) und einen **TCI-Server** (ws://127.0.0.1:41001) für andere Programme: **Werkzeuge › Server für andere Programme**. Das ist besser als ein Port-Splitter: Sieht NBMODES an seinem CAT-Port Antworten für ein anderes Programm, meldet es das in der Statuskarte («CAT: fehlende Antworten»).

**Zwei NBMODES am selben Funkgerät: nur Empfang** (seit 1.11.0). Öffnest du ein zweites NBMODES mit demselben Funkgerät (derselbe COM-Port oder dieselbe TCI-Adresse, derselbe Port und Empfänger), erscheint das Fenster «Radio already in use» (Funkgerät schon in Benutzung), und die zweite Kopie startet **ohne CAT, nur Empfang**: Sie empfängt das Audio (mit TCI-Audio nicht einmal das), steuert das Funkgerät nicht und sendet nicht; Tx aktivieren, Abstimmen und CQ sind grau. Deine Einstellungen werden nicht geändert: Um das Funkgerät von dort zu steuern, schließe das andere NBMODES und starte dieses neu. Das gilt nicht für rigctld, Omni-Rig, DX Lab, HRD und FLRig, die das Funkgerät schon teilen; RX1 und RX2 desselben TCI-Funkgeräts blockieren sich nicht gegenseitig.

## Audio

Wie in WSJT-X. Zusätzlich zeigt die Statuskarte den Eingangspegel und meldet fehlendes Audio. Die Lautstärken **Vol RX** und **Vol TX** sind in der Reihe der großen Tasten; der dB-Wert lässt sich von Hand eintippen. **Vol RX**, **Vol TX**, AGC und Pegel ändern sich mit dem Mausrad erst nach einem Klick auf den Schieberegler.

## Allgemein: Auto-Sequenz

- **TX-Watchdog**: Minuten Sendung ohne Eingriff, nach denen TX stoppt. Derselbe Wert steht auch im Hauptfenster.
- **Wiederholungen ohne Antwort** und **dann CQ**: nach wie vielen Aussendungen derselben Nachricht ohne Antwort die Auto-Sequenz aufgibt (standardmäßig 4, 0 = nie). Mit ausgeschaltetem *dann CQ* (Standard) stoppt das Senden (Tx aktivieren aus, das DX-Rufzeichen bleibt); mit eingeschaltetem *dann CQ* wird das DX gelöscht und das Programm kehrt zu CQ zurück. Gilt mit eingeschaltetem *Auto Seq*, nicht mit Multi Answer, Fox/Hound und Contesten.
- **Allow TX on the same frequency as the DX** (TX auf derselben Frequenz wie der DX erlauben; Feld **Verhalten**, standardmäßig an): Rufst du in FT8/FT4 den DX auf seiner Frequenz und er antwortet jemand anderem, läuft TX weiter. Aus: TX stoppt, wie in WSJT-X und JTDX. Fox/Hound, Conteste, Jagd W&P+ und Multi Answer behalten den Stopp.
- **MS: aufgeben nach**: bei Zufalls-QSOs im Meteor Scatter (MSK144, FSK441, JTMS, ISCAT, JT6M) mit eingeschaltetem Auto, nach wie vielen Minuten ohne Ping der gerufenen Station das Programm zu CQ zurückkehrt (standardmäßig 10, 0 = nie).
- **Log-Filter** (unter den Stationsdaten): «Aktuelles Rufzeichen verwenden» und «Log ab Datum/Uhrzeit filtern». So zählen nur die richtigen QSOs als «bereits gearbeitet».

## Log und LoTW

LoTW-Nutzer: Ein Rufzeichen zählt als LoTW-Nutzer, wenn es vor weniger als N Tagen **oder** nach einem gewählten Datum hochgeladen hat. Das LoTW-Zeichen am Zeilenende wird in **Ansicht › Darstellung** eingeschaltet.

# Dekodieren

## FT8 und FT4 in drei Schritten

NBMODES dekodiert jede FT8-Periode zu drei Zeitpunkten:

1. **frühe Dekodierungen** bei etwa 11,8 und 13,5 s, um starke Signale sofort zu sehen;
2. **Enddekodierung** bei etwa 14,7 s, die die Auto-Sequenz steuert;
3. **späte Phase** (*Dekodieren › Späte Phase FT8/FT4*): Während der nächsten Periode liest ein getrennter Prozess dasselbe Audio erneut mit dem beta8-Decoder und mit MSHV. So gefundene Zeilen haben **(L)** in der Anmerkungsspalte und laufen durch einen Filter gegen Falschdekodierungen (Format, ALLCALL7/CALL3, in der letzten Stunde gehörte Rufzeichen).

Die späte Phase ist **automatisch**: Sie schaltet sich ab, wenn die Enddekodierung spät kommt oder der PC am Limit ist, und wieder ein, wenn alles rechtzeitig ist. Die Zeilen `FASE TARDIVA` im Protokoll zeigen, was sie getan hat. In Tests brachte sie in FT8 etwa 4 % mehr Zeilen.

Späte Zeilen lassen sich wie die anderen anklicken. Ist eine späte Zeile eine Antwort an dich und kommt sie **innerhalb von 3 Sekunden** nach Periodenbeginn (1,8 s in FT4), antwortet Multi Answer sofort in dieser Periode.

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

### So funktioniert es, Schritt für Schritt

Eine FT8- oder FT4-Nachricht besteht aus 77 Bit: 29 für das erste Rufzeichen, 29 für das zweite, 19 für den Rest (Rapport, Locator, RR73 und Nachrichtentyp). Der Sender fügt 14 Prüfbits und 83 Korrekturbits hinzu: insgesamt 174. Der Decoder arbeitet so:

1. Zuerst versucht er es ohne Hilfe. Gelingt es, kommt die Zeile ohne Kennzeichen.
2. Gelingt es nicht, setzt er einen Teil der Nachricht voraus, zum Beispiel die beiden Rufzeichen, als wäre er perfekt empfangen worden, und sucht nur den Rest.
3. Er prüft das Ergebnis: Es muss zum Signal und zu den 14 Prüfbits passen. Sonst kommt nichts heraus. Die Prüfung kann sich aber irren: Zufällig besteht sie einer von 16.384 Versuchen, und es sind viele Versuche. Daher kommen falsche Zeilen.
4. Ist die Prüfung bestanden, kommt die Zeile mit dem Kennzeichen der benutzten Hilfe.

| AP | Vorausgesetzte Bits | Zu lesende Bits |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | keine: Er prüft nur, ob diese Nachricht da ist |

Laut den Autoren von WSJT-X bringt AP bis zu 4 dB, bei etwas mehr Falschdekodierungen. **a7** und **a8** arbeiten anders: Sie vergleichen das Signal mit einer Liste vollständiger Nachrichten und behalten die ähnlichste.

### Welche Hilfen er in welchem Moment des QSO versucht

Das hängt von der gewählten Nachricht ab (Tx1…Tx6), denn daran erkennt der Decoder, welche Antwort zu erwarten ist:

| Gewählte Nachricht | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 und a6 brauchen das DX-Rufzeichen in seinem Feld. a7, a8 und a9 haben eigene Regeln, sie stehen in der Tabelle der Kennzeichen.

### Wann AP nicht helfen kann

- **DX-Feld leer oder falsch.** Leer: a3…a6 werden nicht versucht. Falsch: Der Decoder sucht die falsche Station, und eine falsche Zeile trüge genau dieses Rufzeichen. Leere das Feld nach dem QSO.
- **Weit weg von deiner Frequenz.** a3…a6 werden nur nahe deiner RX-Frequenz gesucht (in FT8 auch TX): Hat sich der DX bewegt, geh mit.
- **AP aktivieren ausgeschaltet** oder zusammengesetzte Rufzeichen: Mit dem WSJT-X-Decoder werden manche Hilfen nicht versucht.

### Wie man eine AP-Zeile beurteilt

Sieh dir den **gelesenen** Teil an, nicht den vorausgesetzten: In «IC8TEM K1ABC R-15 a3» hat der Decoder nur «R-15» gelesen. Vertraue ihr, wenn die Station schon da war, mit ähnlicher Frequenz und ähnlichem DT, und wenn die Nachricht an dieser Stelle des QSO zu erwarten ist. Zweifle bei einem nie gehörten Rufzeichen, einem Locator, der nicht zum Land passt, oder einem seltsamen DT. Im Zweifel warte eine weitere Periode ab: Eine echte Nachricht wiederholt sich meist, eine falsche fast nie.

### Was jedes Kennzeichen bedeutet

Das Kennzeichen sagt, **was der Decoder als bekannt vorausgesetzt hat**: Diesen Teil der Nachricht hat er nicht aus dem Signal gelesen, sondern angenommen. Den Rest (die «???») hat er wirklich gelesen. Je mehr Teile vorausgesetzt werden, desto mehr schwache Signale kommen heraus, aber desto leichter ist die Zeile falsch.

In FT8 arbeiten zwei Decoder: der **Multithread-Decoder** (Standard, stammt aus JTDX) und der von **WSJT-X** (bei ausgeschaltetem Multithread). Sie suchen dasselbe, mit einigen Unterschieden, die in der Tabelle stehen. In den Beispielen bist du IC8TEM, und im Feld DX Call steht K1ABC (Locator FN42).

| Kennzeichen | Was es voraussetzt | Wann es erscheint | Wie verlässlich, Beispiel |
|---|---|---|---|
| **a1** | «CQ ??? ???»: nur dass es ein CQ ist (in Contesten «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | wenn du CQ rufst oder nicht im QSO bist, und nach deinem 73; mit Multithread auch, wenn du einen DX rufst oder den Rapport an den DX schickst | ziemlich: Rufzeichen und Locator sind aus dem Signal gelesen; ein nie gehörtes Rufzeichen prüfen. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: dein Rufzeichen am Anfang | mit Multithread nur in den 2 Minuten nach einer deiner Sendungen; mit WSJT-X, wenn du CQ rufst, einen DX rufst, den Rapport oder das 73 schickst | ziemlich: Jemand ruft dich, aber das Rufzeichen der rufenden Station ist aus einem schwachen Signal gelesen: prüfe es. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: dein Rufzeichen und das des DX | während des QSO, mit einem normalen Rufzeichen (ohne seltsame `/`) im Feld DX Call, nur nahe deiner RX- oder TX-Frequenz: innerhalb 5 Hz auf KW, 15 Hz auf 6 und 4 m, 50 Hz ab 144 MHz (mit WSJT-X immer 50 Hz) | gut: Nur der Rapport, das R oder der Locator bleiben zu lesen. `IC8TEM K1ABC R-15 a3` |
| **a4** | die ganze Nachricht «IC8TEM K1ABC RRR» | nachdem du R und Rapport (Tx3) oder RRR/RR73 (Tx4) geschickt hast, im selben Abstand von RX oder TX wie a3 | Der Decoder prüft nur, ob diese Nachricht da ist: meist richtig, aber bei einem sehr schwachen Signal kann sie falsch sein. `IC8TEM K1ABC RRR a4` |
| **a5** | die ganze Nachricht «IC8TEM K1ABC 73» | wie a4 | wie a4. `IC8TEM K1ABC 73 a5` |
| **a6** | die ganze Nachricht «IC8TEM K1ABC RR73» | wie a4 | wie a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | die beiden Rufzeichen einer Zeile, die 30 s vorher dekodiert wurde (gleiche Periode, gerade oder ungerade), auf derselben Frequenz und mit demselben DT. Der Decoder probiert alle möglichen Folgen (Rapport, R und Rapport, RRR, RR73, 73, Locator) und behält die deutlichste; war die frühere Zeile ein CQ, probiert er nur dasselbe CQ. Gilt für alle Stationen, nicht nur für dein QSO | nur FT8. Meist aus der späten Phase (MSHV-Decoder), als «a7 (L)», auch bei ausgeschaltetem AP; im Hauptdecoder nur bei ausgeschaltetem Multithread, mit eingeschaltetem AP und nicht in Fox/Hound | mittel: Hat die Station aufgehört oder die Frequenz gewechselt, kann es ein «Geist» der früheren Zeile sein. Für den A-priori-Filter bestätigt ein a7 kein anderes a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | eine Liste vollständiger Nachrichten zwischen dir und dem DX: «IC8TEM K1ABC» allein oder mit Rapport (von −30 bis +30), R und Rapport, RRR, RR73, 73 oder Locator, und «CQ K1ABC FN42» | nur FT8, nur auf deiner RX-Frequenz (±5 Hz), mit Rufzeichen **und** Locator des DX in den Feldern, AP an, nicht in Fox/Hound, und nur wenn in dieser Periode keine Zeile innerhalb 3 Hz von deiner RX-Frequenz herausgekommen ist | Der Decoder wählt die Nachricht der Liste, die dem Signal am ähnlichsten ist. Hilft, ein schwieriges QSO abzuschließen; mit dem «?» wenig sicher. `IC8TEM K1ABC R-18 a8` |
| **a9** | die anderen Hilfen des Multithread-Decoders: das CQ des DX, dem du folgst, mit Locator («CQ K1ABC FN42»), die RR73 und 73 dieses DX an beliebige Stationen («??? K1ABC RR73»), auch mit zusammengesetztem Rufzeichen; die erwarteten Nachrichten deines QSO nahe deiner RX-Frequenz; die Hilfen in Hound. Auch die Zeilen des Breitbandempfangs (MSHV) mit einem AP-Typ ab 9 | FT8, Multithread-Decoder | am wenigsten sicher: immer prüfen, bevor du antwortest. `W1XYZ K1ABC RR73 a9` |
| **aN d** | wie aN (zum Beispiel «a3 d»): mit der Drift zurückgeholte Zeile, gefunden mit dieser A-priori-Hilfe | FT8, Drift-Rückholung (ab 144 MHz), mit AP an | wie das Kürzel aN; der A-priori-Filter hält sie wie die anderen AP-Zeilen zurück. `IC8TEM K1ABC -15 a3 d` |

In Q65 beginnt das Kennzeichen mit **q**:

| Kennzeichen | Was es voraussetzt | Wie verlässlich, Beispiel |
|---|---|---|
| **q0** | nichts: normale Dekodierung, nicht a priori | wie eine Zeile ohne Kennzeichen. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | wie a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | wie a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???» oder eine Liste vollständiger Nachrichten zwischen dir und dem DX, wie a8 | wie a3 oder a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», nachdem du R und Rapport geschickt hast | wie a4 (selten) |
| **q5** | die Liste von q3, wobei auch die Drift des Signals gesucht wird | wie a8 (selten) |

Die Ziffer nach dem Q65-Kennzeichen zählt die Perioden, die durch Mittelung summiert wurden («q32» = q3 über 2 Perioden). Das «#» am Ende bedeutet, dass die Station (im Q65-Pile-up-Modus) meldet, die letzte Sendung ihrer Gegenstation aufgenommen zu haben. Der A-priori-Filter behandelt q1…q5 wie a1…a9; q0 nicht.

Weitere Zeichen in derselben Spalte:

- **?** nach der Nachricht, graue Schrift: AP-Dekodierung von geringer Qualität (oder in FT4 von der empfindlichen Engine gefunden, die seit 1.19.0 immer an ist). Ein a8 bekommt es, wenn die Ähnlichkeit mit der gewählten Nachricht gering ist. Ein a7 hat es nie.
- **(L)**: Die Zeile stammt aus der späten Phase; es kann einem Kennzeichen folgen («a7 (L)»). Allein ist es keine A-priori-Hilfe.
- **d**: mit der Drift zurückgeholte Zeile (siehe «Drift (ab 144 MHz)»). Wurde sie mit einer A-priori-Hilfe gefunden, steht das Kürzel vor dem «d» («a3 d», siehe Tabelle), und der A-priori-Filter hält sie wie die anderen AP-Zeilen zurück.

In den anderen Modi: **FT4** hat nur a1, a2, a3 und a6 (a3 und a6 nur innerhalb 50 Hz von deiner RX-Frequenz, kein AP in Fox/Hound); **FST4** hat a1, a2, a3 und a6; **JT65** mit AP hat «aN», mit einer Ziffer mehr, wenn es die Mittelung nutzt. In Hound und in Contesten ändert sich der Inhalt von a1…a6 etwas (zum Beispiel a1 = «CQ TEST ???»), und der Multithread-Decoder markiert in Hound die meisten seiner AP-Dekodierungen mit a9.

## Rauschen und Störungen

- **NB2** (FT8, «mit und ohne»): ein Durchlauf mit Störaustaster und einer ohne.
- **AGC −60 dB**: Lässt das Funkgerät die AGC nicht über CAT ändern, gibt es eine Software-Empfangsdämpfung pro Band.

# Farben, Benachrichtigungen und Filter

## Zeilenfarben

Die Farben folgen JTDX: **Die Farbe gilt immer für die ganze Zeile**.

- Der **Text** zeigt die Nachrichtenart: CQ schwarz, Nachrichten an dich rot und fett, Zeilen deines DX mit anderen grau.
- Der **Hintergrund** zeigt, was neu ist: DXCC, Feld, Präfix, Rufzeichen, auch «auf dem Band» oder «in der Bandgruppe».
- **Bereits gearbeitet**: durchgestrichen.
- Farben gibt es für alle Zeilen, auch für Rapporte, RRR und RR73.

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
- **UDP** (Einstellungen › Berichte): Zwei Kästchen, standardmäßig aus, senden an JTAlert, GridTracker und ähnliche nur CQs und Nachrichten an dich oder keine unsicheren Dekodierungen («?»). Von den Filtern ausgeblendete Zeilen werden trotzdem gesendet (seit 1.19.0). Die Aufforderung eines anderen Programms, NBMODES zu schließen («Close»), wird immer ignoriert.
- **Bypass** (Kopf der Bandaktivität): zeigt kurz alles; nie zusammen mit Filter und CQ/73 eingeschaltet.
- **Highlight callsigns, grids and countries** (Rufzeichen, Locator und Länder hervorheben) wie in JTDX: die gesuchten Zeilen in kursiven Großbuchstaben in deiner Farbe, ohne etwas auszublenden.
- Wer dich ruft, ist in jeder Ansicht immer **rot** (roter Hintergrund, schwarzer Text).
- **☰ › Dekodieren › Lines to show › Hide partially transmitted messages** (anzuzeigende Zeilen › teilweise gesendete Nachrichten ausblenden; seit 1.11.0, wie in JTDX): Wechselst du die Nachricht innerhalb von 2 Sekunden nach Beginn der Sendung, wird die Zeile der halb gesendeten Nachricht durch die neue ersetzt.

# Ein QSO fahren

## Doppelklick und erste Nachricht

Ein **Doppelklick** auf eine Dekodierung bereitet das QSO vor. Du kannst wählen, ob du mit **Tx1** (Rufzeichen und Locator) oder direkt mit dem **Rapport** (Tx2) beginnst. Mit **Rechtsklick** auf eine Zeile wählst du «Mit Locator anrufen (Tx1)» oder «Mit Rapport anrufen (Tx2)» nur für dieses QSO.

Bei zusammengesetzten oder nicht standardmäßigen Rufzeichen ist Tx1 Pflicht. In Fox/Hound entscheidet der Doppelklick; mit eingeschaltetem Multi Answer reiht der Doppelklick die Station ein.

## Auto-Sequenz

- Sie arbeitet wie in WSJT-X, dazu die Regel von JTDX: Antwortet die gerufene Station nicht, aber eine in den letzten 2 Minuten gerufene, **folgt ihr** die Auto-Sequenz (Zeilen `W2` im Protokoll). Gilt nicht unter Multi Answer mit Slots.
- TX startet nicht, wenn es zu spät ist: in FT8 bis 4,5 s nach Periodenbeginn, in FT4 bis 1,8 s. Danach wäre die abgeschnittene Nachricht nicht mehr dekodierbar.
- Das QSO wird wie in WSJT-X geloggt. Mit Multi Answer wird dasselbe Rufzeichen innerhalb von 10 Minuten nicht zweimal geloggt.
- **Tx CQ**: Die CQ-Frequenz daneben lässt sich nur mit eingeschaltetem **Tx CQ** eintippen. Mit einem zusammengesetzten Rufzeichen außerhalb der kurzen Liste ist **Tx CQ** grau; seit 1.11.0 wird es sofort grau, auch wenn du die Einstellungen schließt oder das Unterprofil wechselst.

## Gesucht und DXpedition

**Zubehör › FT8/FT4 › Listen Gesucht (W&P) und DXpedition…**: Rufzeichen, Präfixe (mit `*`), DXCC-Gebiete und Locator. Passende Zeilen bekommen ihre Farbe. Loggst du ein QSO mit einer gesuchten Station, verschwindet sie von selbst aus der Liste.

Fox, Hound, SuperFox und SuperHound wählst du in **☰ › Automation › DXpedition (Fox/Hound)** (auch in *Dekodieren › Modus*); eine rote Taste zeigt den Zustand. Beim Verlassen von FT8 schalten sich Fox und Hound zusammen mit Tx aktivieren aus.

# Multi Answer

**Multi Answer** (aus MSHV von LZ2HV) antwortet mehreren Stationen: nacheinander oder gleichzeitig in **simultanen Slots** wie der Fox von WSJT-X. Einschalten mit **Zubehör › FT8/FT4 › Multi Answer** oder **☰ › Automation › Multi Answer**; die Optionen stehen in **Optionen Multi Answer…**. Beim Start von NBMODES ist es immer aus (seit 1.19.0).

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

**Jagd W&P+** (aus den Forks von WSJT-Z) sucht interessante Stationen und ruft sie selbst. Einschalten mit der Taste **Jagd W&P+** in der QSO-Karte (auch in **☰ › Automation**); die Taste ⚙ öffnet die Optionen.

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
- **MSK144-Decoder** (*Dekodieren › MSK144-Decoder*): **Automatisch** (Standard) nutzt immer WSJT-X und MSHV zusammen, auch auf langsamen PCs; wählbar sind auch WSJT-X + MSHV, nur WSJT-X oder nur MSHV. Mit beiden sind die Zeilen mit **(W)**, **(M)** oder **(WM)** markiert, wenn beide sie finden. Die dB-Werte von MSHV werden auf die Skala von WSJT-X umgerechnet.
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

Seit 1.11.0 ist das Fenster der MS-Anzeige ein Drittel kleiner, mit gleich großer Schrift.

## FSK441, JTMS, ISCAT, JT6M, FSK315 und MSKMS

Diese Modi benutzen die **Decoder und Generatoren von MSHV** innerhalb von NBMODES, beim Empfang und beim Senden. Der Modus wird in der MS-Anzeige gewählt. Die Zeilen gehen mit dem Modusnamen in die Bandaktivität und in ALL.TXT. Der MSHV-Decoder zeigt bereits alle Pings.

## Hotspots

Auf den Zeilen der MS-Modi erscheinen die **Hotspot-Winkel** A und B (direkter Azimut ± δ, AMS-Tabelle), wie in MSHV.

## Makros wie bei MSHV

Die Makros Tx1–Tx7 wie bei MSHV (auch für MSK144, FT8, FT4, Q65 und JT65) stehen im Reiter **Tx-Makros** der Einstellungen; **☰ › Werkzeuge › MS macros (as MSHV)…** (MS-Makros wie bei MSHV) öffnet ihn. Die Standardmakros ergeben dieselben Nachrichten wie bisher.

# EME

- **Q65 Pile-up** (*Dekodieren › Q65 Pile-up (EME-DXpedition)*): Liste der Rufenden in der Q65-Karte, Klick = rufen, # = hat dich aufgenommen, mehrfaches FTOL.
- **EME-Fenster…** (*Zubehör › EME*): Tabelle der VHF+-Spots mit Azimut und Elevation des Mondes für dich und den DX, Dgrd und dem Zeichen ✓, wenn der Mond für beide sichtbar ist. Doppelklick = DX-Rufzeichen.
- **EME-Chat öffnen (emechat.com)**: öffnet sich im externen Browser (Edge). Haben Edge oder WebView2 Probleme, gibt es **Edge / WebView2 reparieren…**.
- **EME-Rauschtemperaturen…**: die Rauschtemperatur des Empfängers pro Band, für die Dgrd-Berechnung.

# VHF: Tropo, Flugzeuge, Chat und Rotor

## Aircraft Scatter

**Zubehör › Aircraft Scatter**: Ab 144 MHz liest NBMODES mit dem Locator des DX die Flugzeugpositionen (adsb.fi, OpenSky als Reserve) und warnt, wenn ein Flugzeug das gemeinsame Volumen durchquert. Das Popup zeigt Flugzeug, Höhe (FL und Meter), Beginn und Dauer des Fensters und den Doppler. Die Optionen schließen Flugzeuge unter deinem Horizont und solche mit zu hohem Ankunftswinkel aus; du kannst die Fenster per KST an den DX schicken. Das Fenster **☰ › Werkzeuge › Aircraft data (exchange with the services)…** (Flugzeugdaten, Austausch mit den Diensten) zeigt jeden Austausch mit adsb.fi, VHF e Superiori und OpenSky.

## KST-Chat

**Zubehör › Chat & Cluster › KST-Chat…**: ON4KST-Client mit drei Bereichen (Nachrichten, Stationen, Eingabe), mit Entfernung und Azimut jeder Station, Flugzeugpunkt (violett = jetzt, rot = innerhalb von 3 Minuten) und grünem Quadrat, wenn die Station auf PSK Reporter bestätigt ist. Das Passwort bleibt nur im Windows-Schlüsselbund. Auf 160/80 m wird der Low-Band-Raum benutzt.

## DX-Cluster

**Zubehör › Chat & Cluster › DX-Cluster…**: Fenster mit Band- und Modusfiltern; Klick = QSY und DX-Rufzeichen, Doppelklick = Anruf. Mit Rechtsklick auf eine Dekodierung kannst du einen Spot an den Cluster oder an DXSummit schicken (immer mit Bestätigung). Das Fenster **Telnet cluster** (Telnet-Cluster) zeigt den Text des Servers.

**DM4X-Cluster** (dm4x.ddns.net:8500, Spots von PSK Reporter): Er verbindet sich von selbst, wenn die PSK-Reporter-Unterstreichung eingeschaltet ist, mit deinem Rufzeichen und «-7». Wer dich spottet, wird sofort gelb unterstrichen, für 30 Minuten; der vom Spotter angegebene 6-stellige Locator korrigiert CALL3.TXT. Auf die Verbindung wird bis zu 60 s gewartet, neue Versuche ab 60 s.

## Wer hört mich und Tropo/Es-Warnung

- **Zubehör › Fenster › Wer hört mich (PSK Reporter)…**: Land, Stationen, Entfernung, SNR und Azimut der letzten halben Stunde.
- **Tropo/Es-Warnung**: Zeigen deine Dekodierungen Entfernungen über 800 km auf 2 m oder über 1500 km auf 6 m, warnt NBMODES mit Richtung und Stationen. Nur deine Dekodierungen, kein Netzwerk.

## Rotor

**Werkzeuge › Rotor (rotctld)…**: Mit dem rotctld-Server von Hamlib dreht ein Doppelklick auf eine Dekodierung die Antenne zum DX; eine Warnung zeigt, wenn der DX außerhalb der Keule ist. Für Aircraft Scatter gibt es auch PstRotator über UDP (Port 12040).

**☰ › Werkzeuge › Station (rotator, power, SWR)…** (Station: Rotor, Leistung, SWR) bringt Rotor (Tasten Turn, Stop, To DX, Long path) und den Leistungsmesser des Funkgeräts in ein Fenster. In den Meteorscatter-Modi kann der Rotor auf die Hotspots A/B zeigen.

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
- **ExtIO** für HDSDR, einschließlich des I/Q-Ausgangs des IC-7610 mit der Icom-DLL; die DLL muss dieselbe Architektur wie NBMODES haben (64-Bit-DLL mit der x64-Version, 32-Bit mit der x86-Version);
- **RTL-SDR über Netzwerk (rtl_tcp)**: Adresse und Optionen im Feld «Datei oder DLL», zum Beispiel `192.168.1.20:1234 gain=30 ppm=-2`; leer = 127.0.0.1:1234;
- **KiwiSDR** (I/Q oder Audio) über das Netzwerk, nur Empfang;
- **SpyServer** (Airspy, HF+, RTL-SDR) über das Netzwerk, nur Empfang;
- **SDRangel** über REST-API.

SDRs, die NBMODES nicht direkt steuert, werden mit SDRangel gesteuert.

### Doppelempfang

Aus demselben I/Q-Strom kann NBMODES **zwei Frequenzen gleichzeitig** hören (zum Beispiel MSK144 auf 144,360 und FSK441 auf 144,370), mit zwei Decodern und zwei MS-Anzeigen. Gesendet wird weiterhin nur einmal, vom Funkgerät.

## KW-Breitbandempfang

**Werkzeuge › KW-Breitbandempfang (SDR)…** dekodiert viele Kanäle gleichzeitig, um zu finden, wo DXpeditionen arbeiten:

- gib die Frequenzen durch Kommas getrennt ein, auch mit Modus (`14.074, 14.080 FT4, 14.090 FT8+FT4`), oder benutze **Füllen** für einen Kanal alle 2,8 kHz im ganzen Digitalsegment;
- die Modi können FT8, FT4, FT2 oder gemischt sein (FT8+FT4, FT8+FT4+FT2);
- der Reiter **Gehörte DX** hebt neue DXCCs hervor; Spots an Cluster oder DXSummit fragen immer nach Bestätigung; PSK Reporter ist optional und aus;
- der Reiter **DX alerts** (DX-Alarme) hat eine Zeile für jeden zu rufenden DX, mit den Bändern und Modi, auf denen er gehört wird;
- ein kleines neuronales Netz betrachtet das Spektrum jedes Kanals und bevorzugt die mit Signal.

**Wie viele Kanäle?** Auf einem alten PC (2 Kerne, 4 GB): höchstens etwa **8 Kanäle FT8 oder FT4, oder 4 FT2, oder 4 FT8+FT4**. Auf einem neueren PC: bis 20 Kanäle FT8 oder FT4. Kommt der PC nicht hinterher, zeigt die Statuszeile «N Perioden übersprungen».

# Log und Netzdienste

- **ADIF-Log**: wie in WSJT-X. «Bereits gearbeitet» wird direkt aus dem ADIF-Log gelesen.
- **QRZ Logbook und Club Log**: *Datei › Log › Log-Upload (QRZ, Club Log)*. Am Ende des QSO wird es hochgeladen; die Zugangsdaten bleiben im Schlüsselbund; schlägt ein Upload fehl, bleibt er in einer Warteschlange.
- **Optionen aus JTDX** (standardmäßig aus): Entfernung im QSO-Kommentar, Doppelklick kopiert das Rufzeichen, DX Call und Grid beim Beenden leer.
- **FT8-Bandplan nach Uhrzeit**: eine 24-Stunden-Tabelle in UTC mit dem Band für jede Stunde; der Wechsel geschieht nie während TX oder eines QSOs.
- **CALL3.TXT und LoTW**: *Datei › Listen und Datenbanken* aktualisiert CALL3.TXT und die LoTW-Liste, auch täglich, und ergänzt fehlende Locator von G7VRD. Die mit dem Programm installierte CALL3.TXT enthält bereits die festen Locator aus den Logs von IC8TEM (Block `// [NBMODES-FISSI]`), vhf.csv und die call3 von JTDX; beim ersten Start einer neuen Version wird deine CALL3.TXT einmal neu geschrieben (die vorherige bleibt in CALL3.bak). Deine eigenen Einträge von Hand haben Vorrang vor allem anderen. Seit 1.11.0 wird CALL3.TXT in einem Bruchteil einer Sekunde gelesen; die gelernten Locator werden höchstens einmal pro Stunde und beim Schließen geschrieben, und während die Liste neu gelesen wird, zeigt die Statuszeile «Preparing the callsign list…» (Rufzeichenliste wird vorbereitet…).
- **Geänderte Locator**: Sendet eine Station mindestens 3 Perioden in 2 verschiedenen Minuten einen anderen Locator als in CALL3, aktualisiert NBMODES ihn. Ein kleines Netz lernt aus den echten Ergebnissen und kann nur strenger werden.

# Kontrollwerkzeuge

## Ausführliches Protokoll

Jede Testversion schreibt das ausführliche Protokoll `NBMODES-verbose.log` in den Datenordner (`%LOCALAPPDATA%\NBMODES-IC8TEM`), mit Zeiten in **UTC**. Es enthält die Merkmale des PCs, jede Dekodierung, jede Entscheidung von Auto-Sequenz, Multi Answer, Jagd und später Phase, jede geänderte Option (vorher → nachher) und die Ressourcenmessungen. Es ist das Erste, was du schickst, wenn etwas nicht stimmt.

Alte Zeilen kommen in den Ordner `verbose-archive`, eine Datei pro Tag; seit 1.11.0 werden die Dateien, die älter als **Im Archiv behalten** sind (standardmäßig 30 Tage), von selbst gelöscht. Die aktuelle Datei wird nie gelöscht.

## Problem melden

**Hilfe › Problem melden…** erstellt ein Zip mit ausführlichem Protokoll, ALL.TXT und Bildschirmfotos, das du an IC8TEM schickst.

## Wenn NBMODES nicht reagiert

Seit 1.11.0 überwacht NBMODES sein eigenes Fenster. Bleibt es **60 Sekunden** lang eingefroren (länger gleich nach dem Start, bei offenem Dialogfenster oder bei langen Vorgängen), erstellt es selbst das Support-Paket und speichert es auf dem **Desktop** (oder in Dokumente), dann öffnet es das Fenster **«NBMODES is not responding»** (NBMODES reagiert nicht) mit dem Ort des Pakets, das du mit ein paar Worten dazu, was du gerade getan hast, an IC8TEM schickst. Wähle **Wait** (Warten; erholt sich NBMODES, verschwindet das Fenster von selbst) oder **Schließen** (NBMODES schließt sich sofort). NBMODES schließt sich nie von selbst.

## Ressourcen

**Hilfe › Ressourcen (RAM und CPU)…** zeigt RAM und CPU jedes Prozesses in Prozent des PCs. Über 30 % (Mittel über 60 s) startet eine Warnung. Dieselben Messungen stehen alle 5 Minuten im Protokoll (Zeilen `RISORSE`).

## Automatische Updates

**Hilfe › Automatische Updates…**: NBMODES prüft GitHub etwa 90 Sekunden nach **jedem Start** und danach **alle 24 Stunden**; antwortet GitHub nicht, versucht es NBMODES nach einer Stunde erneut (**Jetzt prüfen** funktioniert immer). Nur unter Windows. Es berücksichtigt nur die offiziellen Versionen. Es lädt die neue Version selbst herunter, prüft sie (SHA-256) und fragt **Install now?** (Jetzt installieren?). Mit **Install now** (Jetzt installieren) schließt sich NBMODES **sofort**, wenn die Station ruht, und startet mit demselben Funkgerät neu. Wird gerade gesendet, ist **Tx aktivieren** an oder ein anderes Fenster offen, sagt dir ein Hinweis, was zu tun ist; tust du nichts, startet das Update von selbst, sobald Station, Maus und Tastatur 2 Minuten ruhen. Mit **Später** fragt es beim nächsten Start wieder. Vor der Installation legt es eine Sicherungskopie an und kehrt zur vorigen Version zurück, wenn etwas schiefgeht. Die Sicherungskopie (Ordner `.nbm-old`) wird beim ersten erfolgreichen Start der neuen Version gelöscht; startet die neue Version nicht, installiere die vorige von der Release-Seite neu. Eine Sendung unterbricht es nie. Ein GitHub-Token ist nicht nötig. Von 1.9.0 oder 1.10.0 aus installierst du 1.19.0 einmal von Hand (siehe «Umstieg auf 1.11.0»). Die Option heißt **Check, download and verify by itself, then ask before installing** (selbst prüfen, herunterladen und verifizieren, dann vor der Installation fragen; standardmäßig an).

## Gespeicherte Dateien

«Gespeicherte Dateien nach 30 Tagen entfernen» und «Gespeicherte WAV-Dateien behalten» löschen nur die Dateien mit den Namen, die das Programm ihnen gibt, nie andere Dateien im Ordner. Seit 1.19.0 belegen die gespeicherten WAV-Dateien höchstens 5 GB oder so viel, wie du wählst (**Maximaler Platz für gespeicherte WAV-Dateien**).

## FT8-Decoder-Benchmark

**Ansicht › FT8-Decoder-Benchmark…** zeigt für jede FT8-Periode, woher jede Dekodierung kam:

| Spalte | Bedeutung |
|---|---|
| Datum und Zeit UTC, Band, MHz, Modus | die Periode |
| Decoder | *beta8* (Decoder mit einem Thread) oder *multithread* |
| Gesamt | alle Zeilen der Periode |
| b8 Durchlauf 1, 2, 3 und b8 gesamt | die drei Durchläufe des FT8-Decoders von WSJT-X 3.3.0-beta8 |
| SD | der SD-Decoder des Multithread-Decoders |
| BP+OSD | das normale LDPC des Multithread-Decoders |
| FT8S | der FT8S-Decoder des Multithread-Decoders |
| Andere | Drift-Korrektur, NB2, a7, a8 |

Die beta8-Durchläufe gibt es nur mit dem Decoder mit einem Thread; SD, BP+OSD und FT8S nur mit dem Multithread-Decoder. Unten im Fenster stehen die Summen. Dieselben Daten gehen in die Datei **NBMODES-decoder-benchmark.csv** (neben ALL.TXT, mit Excel oder LibreOffice zu öffnen) und ins ausführliche Protokoll (Zeilen `BENCHMARK DECODER`). Dekodierungen der späten Phase werden hier nicht gezählt: Sie haben eigene Zeilen `FASE TARDIVA`.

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
| Fenster passt nicht auf den Bildschirm | *Ansicht › Anordnung des Hauptfensters › Automatisch* und unter 1600×900 *Kleiner Bildschirm*; oder die Kompakt- oder JTDX-Ansicht |
| Updates kommen nicht an (1.9.0 oder 1.10.0) | 1.19.0 einmal von Hand mit dem x64- oder x86-Installationsprogramm von GitHub installieren |
| Ein zweites NBMODES kann nicht senden («nur Empfang») | Ein anderes NBMODES steuert dasselbe Funkgerät: das andere schließen und dieses neu starten |
| Das Funkgerät antwortet nicht, rotes Fenster nach 45 s | Das USB-Kabel des Funkgeräts für einige Sekunden abziehen (oder das Funkgerät aus- und wieder einschalten): NBMODES verbindet sich selbst neu |
| Das Programm schließt sich oder hängt | Friert es 60 s lang ein, legt das Fenster «NBMODES is not responding» ein Zip auf dem Desktop an: an IC8TEM schicken. Sonst *Hilfe › Problem melden…* und das Zip schicken |

# Nützliche Tasten

| Taste | Aktion |
|---|---|
| F1 | Online-Anleitung von WSJT-X |
| F2 | Einstellungen |
| F3 | Tastenkürzel |
| Strg+Umschalt+M | Menü ☰ (jede Ansicht) |
| Esc | TX stoppen |
| Alt+F1…F6 | TX aktivieren und Tx1…Tx6 senden |
| Strg+Umschalt+P | Kompaktansicht |

Die vollständige Liste steht in **Hilfe › Tastenkürzel** und **Hilfe › Spezielle Mausbefehle**.

# Danksagung

NBMODES-IC8TEM ist freie Software (GPL-3.0) von **IC8TEM**, basierend auf:

- **WSJT-X** von K1JT, K9AN, G4WJS und dem WSJT-Team;
- **JTDX** (Farben, Filter, Auto-Sequenz, Übersetzungen);
- **MSHV** von LZ2HV (Multi Answer, Meteorscatter-Modi, FT8/FT4-Decoder);
- **WSJT-Z** und seinen Forks (Jagd W&P+);
- **VU2CPL** (Ideen für die gemeinsame Basis);
- **MadModem** von IZ6NNH (Drift-Korrektur).

Besonderer Dank an die **Betatester**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

und an alle Funkamateure, die die Testversionen ausprobieren und ihre Protokolle schicken.
