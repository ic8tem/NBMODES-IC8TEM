# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · **Deutsch** · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Neu in 1.19.0

### Dekodierung

- **MSK144:** Der MSHV-Decoder arbeitet jetzt auch in MSK144, neben dem von WSJT-X. Ebenfalls neu: Hilfe durch die beiden bekannten Rufzeichen (Kennzeichen «a2»), Suche nach dem schwachen Signal unter dem starken und eine tiefere Fehlerkorrektur. Alles kommt zu dem hinzu, was schon bisher dekodiert wurde.
- **FSK441:** Eine vollständige Zeile «(N)» mit den beiden richtigen Rufzeichen bringt das QSO weiter. Zeilen ohne etwas Erkennbares sind grau. **Nicht gelesen: N** behält die letzten 20 nicht gelesenen Pings: Ein Klick versucht es noch einmal.
- **FT8, mehr schwache Signale:** zusätzliche Durchläufe in der späten Phase, die aufwendigeren nur auf schnellen PCs. Signale an der Grenze sind grau mit «?»: Sie lösen keine automatische Antwort aus und gehen nicht an PSK Reporter.
- **FT8, dB wie bei WSJT-X:** Die Rapporte an starke Stationen sind höher als bisher.
- **FT4:** ein weiterer Durchlauf für schwache Signale und weniger Arbeit für den PC. Die empfindliche Engine ist immer an, und es gibt nichts auszuwählen.
- **QO-100 und Satelliten:** Mit eingeschaltetem **Drift-Ausgleich** werden ab 144 MHz FT8-Signale zurückgeholt, deren Frequenz wegläuft. Standardmäßig aus, nur für schnelle PCs.
- **Q65:** Du siehst, wie viele Perioden gemittelt sind. Bei EME kommt 10, 3 und 1 Minute vor dem Ende des gemeinsamen Mondfensters eine Warnung.
- **Wie sicher eine Zeile ist:** Lass die Maus auf einer FT8- oder FT4-Zeile stehen, und der Tooltip sagt «sicher», «gut» oder «an der Grenze».

### Sicherheit beim Senden

- **PTT-Wächter** (Windows): Ein kleines eigenes Programm gibt die PTT frei, wenn NBMODES abstürzt oder gewaltsam beendet wird.
- **TX ohne Operator:** stoppt nach so vielen Minuten, wie du wählst. Standardmäßig aus, unter Einstellungen › Allgemein.
- **Decoder, der nicht neu startet:** NBMODES bleibt offen, stoppt TX und versucht es nach 5, 15 und 60 Sekunden erneut. In MSK144 kannst du weiter senden.
- **Multi Answer** ist beim Start von NBMODES immer aus.
- **Schließen während eines QSOs:** Du kannst **Am QSO-Ende schließen** wählen.
- **Hound:** Wie viele Minuten gerufen wird, stellst du in den Einstellungen ein.

### Fenster

- **Menü immer sichtbar** (IK0NHT, Pierluigi): Das Kästchen, das es ausblendete, gibt es nicht mehr.
- **Gearbeitete Stationen in jeder Nachricht durchgestrichen** (IZ8EDJ, Oreste), nicht nur in CQ und 73.
- **Warnung «ruft dich»** (IZ0BTV, Simone): Mit «CQ: Keine» bleibt sie auf dem Bildschirm, solange dich jemand ruft. Bei mehreren Warnungen wechseln sie sich ab.
- **Zwei Designs mit hohem Kontrast**, schwarz und weiß, und besser lesbare dunkle Designs.
- **Strg und Mausrad** ändern die Größe der Dekodierungen. Die abwechselnd getönten Zeilen stehen im Menü Ansicht.
- **Doppelempfang** (IK0NHT): «[S]» markiert die Zeilen, die nur das SDR gehört hat. Der Breitbandempfang umfasst jetzt auch 160 und 80 Meter.

### Log, Netz und Dateien

- **eQSL, QRZ und Club Log:** Ohne Netz warten die QSOs und gehen später von selbst hinaus. **Nicht gesendet** im Log-Fenster sagt, welche fehlen und warum. Nach einer Korrektur fragt NBMODES, ob das QSO noch einmal gesendet werden soll.
- **eQSL-Passwort** im Schlüsselbund des Systems, nicht mehr im Klartext. Gehst du zu einer älteren Version zurück, musst du es neu eingeben.
- **US-Bundesstaaten nach Band:** eine Tabelle der gearbeiteten und bestätigten Staaten, im Menü des Log-Fensters.
- **JTAlert und GridTracker** bekommen auch die Zeilen, die von den Filtern ausgeblendet werden. Ein anderes Programm kann NBMODES nicht mehr schließen.
- **KiwiSDR:** Was er hört, geht nicht mehr an PSK Reporter oder LiveCQ.
- **Gespeicherte WAV-Dateien:** höchstens 5 GB oder so viel, wie du wählst. Beim ersten Mal kommt drei Tage vor dem Löschen eine Warnung.
- **Die letzten 10 Minuten Audio** zum erneuten Dekodieren. Standardmäßig aus.
- **Beschädigte Einstellungen:** NBMODES stellt von selbst die Kopie eines früheren Tages wieder her und sagt es dir.
- **WSJT-X-Konfigurationen** lassen sich als vollständige Profile importieren.

### Leichter

- Die MSHV-Engines belegen 71–78 MB weniger Speicher, und das Protokoll wird viel seltener auf die Festplatte geschrieben.

Diese Funktionen wurden am PC getestet, noch nicht auf Sendung. Wenn du sie benutzt, sag uns bitte, wie es gelaufen ist.

---

## Neu in 1.18.0

### QSOs und Dekodierung

- **Multi Answer, TX blieb aus** (IZ0BTV, Simone): NBMODES geht jetzt von selbst wieder auf CQ, auch wenn die Gegenstation dein RR73 verpasst und den Rapport wiederholt. Das Protokoll sagt, warum TX ausgegangen ist. RR73 wird sofort noch einmal gesendet, auch wenn «CQ:» aus ist.
- **Multi Answer mit mehreren Slots** (IW0QOX, Andrea): Stationen, die das QSO schon abgeschlossen haben, bekommen 73, kein weiteres RR73.
- **Zweifelhafter Locator:** In FT8 und FT4 markiert ein Zeichen «⚠» einen Locator, der weit vom Land des Rufzeichens entfernt ist. Die Zeile bleibt, zählt aber nicht als neues Feld.
- **Rufzeichen und Locator ohne CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» erscheint nicht mehr als Japan; das Land ist das des Rufzeichens.
- **Doppelklick auf das 73 eines zusammengesetzten Rufzeichens** (IZ7NLJ): Bei einer Zeile wie «IU5SEY/7 \<E21EIC\> 73» wird jetzt E21EIC gerufen. Vorher blieb der vorige DX eingetragen und bekam das 73.
- **MSK144:** Ein zusätzlicher Versuch bei Pings, bei denen sich die Phase des Signals verschiebt. Er ergänzt den bisherigen Decoder, ohne ihn zu ändern.
- **FSK441, zweiter Decoder (N):** jetzt standardmäßig an und einmalig auch für alle eingeschaltet, die aktualisieren. Schaltest du ihn aus, bleibt er aus.
- **FT8, weniger falsche Rapporte:** Die vom Decoder aus der vorherigen Periode übernommenen sind weg.
- **Hound-Warnung:** Eine Meldung sagt dir, wenn Hound oder SuperHound auf der normalen FT8-Anruffrequenz eingeschaltet ist.

### Fenster

- **Fenster passen sich besser an:** Bei gleicher Größe sehen sie immer gleich aus, und die Schaltflächen werden schmaler, statt über den Rand zu ragen.
- **Dieselben Befehle in jeder Ansicht.** Die Befehle einer einzelnen Betriebsart erscheinen nur in dieser Betriebsart.
- **QSO- und Feldzähler** für die verwendete Betriebsart.
- **Log-Fenster nach Datum und Uhrzeit sortiert** (IC8FAX).
- **Farbe in allen Zeilen** (IK3BNO, Emiliano): ab Werk eingeschaltet, einmalig auch für alle, die aktualisieren.
- **Wasserfall mit der Skala oben** (IC8AIK, Mario): wählbar über die Schaltfläche für Linien und Uhrzeit im Spektrum.
- **Dunkle Designs:** Das Grün für «schon gearbeitet» ist dunkler, der Text ist lesbar.
- **Kleinere Rufzeichen zwischen \< \>** (IZ7NLJ): wählbar im Menü Ansicht, standardmäßig aus. Lange Zeilen brauchen weniger Platz, und das Land ist besser zu lesen.
- **Frequenzliste** (IZ7NLJ): Unter Einstellungen › Allgemein wählst du Schriftart und Ausrichtung. Die Seite Frequenzen hat drei innere Reiter und die Filter Band und Modus und ist auch bei 1024x768 gut lesbar.
- **JTDX-Ansicht** (IZ7NLJ): Der Balken zwischen den beiden Dekodierfenstern lässt sich weiter nach rechts ziehen.

### Funkgerät und SDR

- **Klick auf die Betriebsart** (IK0NHT, Pierluigi): Bringt das Funkgerät zurück in den Datenmodus, wenn ein anderes Programm es in LSB oder CW gelassen hat.
- **IC-7610 als SDR** (IK0XBX): Ein einziger Eintrag, «IC-7610 (automatisch)», findet den richtigen Weg von selbst.
- **KiwiSDR und Netzwerk-SDRs:** Füge die Adresse der Webseite ein; die zuletzt benutzten und die Lieblingsempfänger bleiben gespeichert.
- **MAP65 und QMAP mit mehr Empfängern:** RTL-SDR, Airspy, HackRF, SoapySDR und HPSDR, auch mit zwei Antennen. Linrad funktioniert wie bisher. Sie folgen dem Funkgerät auch mit dem SDR an dessen ZF-Ausgang.
- **Breitband in Reitern** (IK0NHT): KW und 50 MHz, VHF mit Transverter, MAP65 und QMAP, jeder mit eigenen Kanälen.
- **MSKMAP, experimentell:** Ein eigenes Programm, das MSK144 über die ganze Breite des SDR dekodiert. Doppelklicke auf eine Station, und NBMODES wechselt dorthin, mit schon eingetragenem Rufzeichen; TX schaltest du selbst ein.
- **Profile** (DK5EW): Rufzeichen und Locator sind schon ausgefüllt, und eine Schaltfläche legt das Profil für ein weiteres Funkgerät an. **In ein Profil für ein Funkgerät umwandeln…** gibt einem Profil, das nur das Rufzeichen änderte, sein eigenes Funkgerät und Audio.

### Netz und Log

- **LiveCQ von N6NU:** Du kannst deine Dekodierungen senden und die der anderen lesen. Standardmäßig aus.
- **DX-Cluster** (IC8FAX): Schriftart wählbar, Einstellungen im selben Fenster, automatischer Spot jedes QSOs (standardmäßig aus).
- **LoTW** (DD0VF, Steffen): Ein frei wählbares Enddatum, und die Optionen lassen sich auch über die Filter öffnen.
- **QRZ und Club Log** (IU8MHG, Gianni): Mit dem Schlüssel mitkopierte Leerzeichen werden entfernt, und der Schlüssel lässt sich über das Menü neu eingeben.
- **QSOs aus Log4OM und CQRLOG importieren:** Frequenz, Tag und Uhrzeit stimmen. Wer schon aus CQRLOG oder einem anderen SQLite-Log importiert hat, sollte diese QSOs vor einem neuen Import löschen, sonst sind sie doppelt.
- **Genauerer US-Bundesstaat:** Liegt ein Locatorfeld in mehreren Staaten, wird der Locator aus CALL3 benutzt, und der Staat kommt auch ins Log. **Fehlende US-Staaten ergänzen…** im Menü des Log-Fensters vervollständigt die alten QSOs: Es zeigt die Zahlen und fragt vorher.
- **Gespeicherte WAV-Dateien** auch nur für **1 Tag**: Datei › Speichern › Gespeicherte WAV-Dateien behalten.

### Leichter

- Das stündliche Speichern der CALL3.TXT dauert statt etwa 3,5 nur noch 0,3 Sekunden. Das Befehlsfeld wird nicht mehr bei jedem Beginn und Ende von TX neu vermessen. Außerhalb von FT8 und FT4 werden etwa 50 MB freigegeben.

Diese Funktionen wurden am PC getestet, noch nicht auf Sendung. Wenn du sie benutzt, sag uns bitte, wie es gelaufen ist.
