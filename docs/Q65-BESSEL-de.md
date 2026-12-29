# Q65: Was ist die Bessel-Metrik?

[Italiano](Q65-BESSEL-it.md) · [English](Q65-BESSEL-en.md) · Deutsch

Für Nutzer von NBMODES-IC8TEM. Die Bessel-Metrik ist seit Version 1.14.0 im Programm. Die Messungen sind vom
23.12.2026, der Text ist auf dem Stand vom 25.12.2026. Fassung mit Bildern: [PDF](Q65-BESSEL-de.pdf).

## Kurz gesagt

- Sie ist eine zweite Art, die Q65-Töne auszuwerten. Sie hilft bei **schwachen, schmalen** Signalen von Stationen, **die
  nicht als DX eingetragen sind**.
- In Tests am Computer wurde mehr dekodiert: in Q65-60A bei −27 dB 188 von 200 Durchgängen statt 126.
- Ist das Signal durch Doppler verbreitert oder das DX-Rufzeichen schon eingetragen, ändert sich fast nichts.
- Sie kostet etwa **28 % mehr Rechenzeit** in Durchgängen, in denen nichts dekodiert wird.
- Sie ist **ab Werk eingeschaltet** und lässt sich mit einem Klick abschalten.
- **Sie wurde noch nicht im Funkbetrieb und noch nicht auf einem PC mit 2 Kernen getestet.**

## 1. Q65 und Signale, die breiter werden

Q65 ist eine Betriebsart für sehr schwache Signale: EME, Scatter, Troposcatter, höhere Bänder. Sie verwendet 65 Töne:
einer dient der Synchronisation, die anderen 64 tragen die Nachricht. Jede Aussendung hat 85 Symbole, 22 für die
Synchronisation und 63 für Daten. Für jedes Symbol muss der Decoder herausfinden, welcher Ton gesendet wurde.

Ein Ton wird schmal gesendet, kommt aber nicht immer schmal an. Der Mond hat eine unebene Oberfläche und bewegt sich von
uns aus gesehen: Jeder Punkt wirft das Signal mit etwas anderer Dopplerverschiebung zurück. Bei Scatter ist es ähnlich,
weil das Signal von vielen bewegten Punkten kommt. Die Energie des Tons verteilt sich so auf benachbarte Frequenzen: Das
ist die **Dopplerverbreiterung** (Doppler Spread). Meist nimmt sie mit der Frequenz zu.

In anderen Fällen bleibt das Signal fast stabil und schmal. Genau dann hilft die Bessel-Metrik.

## 2. Was sich im Decoder ändert

Der Decoder teilt das Spektrum in schmale Abschnitte, die *Bins*, und misst in jedem die Energie. Dann gibt er für jedes
Symbol jedem der 64 Töne eine Wahrscheinlichkeit. Die Regel, die aus Energien Wahrscheinlichkeiten macht, heißt
**Metrik**.

**Bisher: nur verbreiterte Signale.** Der Decoder nimmt an, dass der Ton über mehrere Bins verteilt ist. Er addiert die
Energien rund um jeden Ton, wobei die Mitte mehr zählt, und probiert nacheinander mehrere Breiten:

> Logarithmus der Wahrscheinlichkeit des Tons = Summe aus (Gewicht × Energie des Bins) / Rauschen

Das passt, wenn das Signal wirklich breit ist. Ist es schmal, enthalten die seitlichen Bins nur Rauschen, und das
Addieren verschlechtert die Auswertung. Ein Beispiel: Bei der Dekodiertiefe „Tief“ ist die kleinste probierte Breite in
60A etwa 1,7 Hz, in 60D aber etwa 26 Hz. Das kann erklären, warum der Gewinn in 60D bei stabilem Signal so groß ist.

**Jetzt: Zuerst wird der schmale Ton probiert.** Die Bessel-Metrik betrachtet nur ein Bin pro Ton, das mittlere:

> Wahrscheinlichkeit des Tons ∝ I₀(C × Amplitude des Bins)

- **I₀** ist die modifizierte Besselfunktion nullter Ordnung. Sie sagt, wie glaubwürdig die gemessene Amplitude ist, wenn
  in diesem Bin ein stabiler Ton plus Rauschen liegt, ohne die Phase des Tons zu kennen.
- **C** hängt vom geschätzten Rauschen und von einem festen, für den Decoder gewählten Signal-Rausch-Verhältnis ab.
- **∝** bedeutet „proportional zu“: Am Ende werden die 64 Wahrscheinlichkeiten so skaliert, dass ihre Summe 1 ist.

Reicht die Bessel-Metrik nicht, macht der Decoder mit den üblichen Breiten weiter. Sie ist also ein **zusätzlicher**
Versuch, kein Ersatz. Das gesendete Signal ändert sich nicht, und die Gegenstation braucht nichts Besonderes.

**Das Zeichen (B).** So dekodierte Zeilen tragen **(B)** nach dem Kürzel, zum Beispiel `q0 (B)`. Das heißt „mit der
Bessel-Metrik gelesen“, nicht „nur dank ihr gelesen“: Weil sie zuerst probiert wird, erscheint das Zeichen auch bei
starken Signalen, die schon vorher dekodiert wurden.

**Wo sie nicht verwendet wird.** Bei der Suche mit bekannten Rufzeichen (`q3`-Zeilen) und in den schmalen Fenstern von
„Q65 Mehrfach-FTOL (schmale Fenster)“. Dort erscheint das Zeichen (B) nicht.

## 3. Was man gewinnt

Tests mit **simulierten Signalen** (Programm `q65sim`), 200 Dateien pro Zeile, **ohne bekannte Rufzeichen**. Die Zahlen
geben an, wie viele der 200 Dateien dekodiert wurden.

| Submodus und Signal | dB | Bisher | Mit Bessel |
|---|---:|---:|---:|
| 60A, stabil | −26 | 200 | 200 |
| 60A, stabil | −27 | 126 | **188** |
| 60A, stabil | −28 | 20 | **87** |
| 60A, stabil | −29 | 0 | 9 |
| 30A, stabil | −25 | 46 | **85** |
| 15A, stabil | −22 | 54 | **71** |
| 60B, stabil | −27 | 63 | **191** |
| 60D, stabil | −25 | 9 | **198** |
| 60B, Doppler 5 Hz | −25 | 167 | 169 |
| 60B, Doppler 5 Hz | −26 | 54 | 54 |
| 60D, Doppler 20 Hz | −23 | 174 | 174 |

- **Stabile, schmale Signale:** etwa 0,6 dB in 60A, etwa 0,3 dB in 30A, etwa 1 dB oder mehr in 60B und 60D.
- **Durch Doppler verbreiterte Signale:** kein nutzbarer Gewinn.
- **Mit bekannten Rufzeichen:** gleiche Ergebnisse, denn dort arbeitet schon die `q3`-Suche.
- **Verlorene Dekodierungen:** keine, an keinem Messpunkt.
- **Falsche Zeilen:** keine in drei Tests mit je 1000 Durchgängen nur mit Rauschen, weder bisher noch mit Bessel. Null von
  1000 heißt nicht „nie“, sondern weniger als etwa 3 von 1000.

Bei EME hilft sie also, wenn die Verbreiterung klein ist und die Gegenstation nicht als DX eingetragen ist.

## 4. Was sie kostet

Rechenzeit für einen Durchgang **nur mit Rauschen**: Es gibt nichts zu lesen, also probiert der Decoder alle Wege.
Mittelwert über 1000 Durchgänge auf dem Entwicklungs-PC, mit einem Thread und Dekodiertiefe „Tief“:

| Fall | Bisher | Mit Bessel | Mehr |
|---|---:|---:|---:|
| 60A, ohne Rufzeichen | 2599 ms | 3340 ms | etwa 28 % |
| 60A, mit Rufzeichen | 2964 ms | 3790 ms | etwa 28 % |
| 60B, ohne Rufzeichen | 3096 ms | 3950 ms | etwa 28 % |

- Liest die Bessel-Metrik das Signal sofort, ist der Decoder **früher** fertig: in 60A bei −27 dB 656 statt 1851 ms.
- Am längsten dauerte ein Durchgang in 60A bei −28 dB: Das Maximum steigt von 8,3 auf 10,4 Sekunden.
- Der RAM-Bedarf bleibt nach Schätzung gleich.
- Auf einem langsamen PC dauert es länger. Das Programm nennt etwa 3 Sekunden mehr pro Durchgang: Das ist eine
  **Schätzung**, keine Messung.

## 5. Ein- und Ausschalten

**☰ › Dekodieren › Q65 Bessel metric (narrow signals)**, ganz unten im Menü. Mit Häkchen ist sie eingeschaltet. Der
Menüpunkt ist noch nicht ins Deutsche übersetzt und erscheint deshalb auf Englisch.

- Nach Entscheidung von IC8TEM ist sie **ab Werk eingeschaltet**.
- Die Wahl gilt ab der nächsten Dekodierung, nur in Q65, und bleibt gespeichert.

| Situation | Empfehlung |
|---|---|
| Normaler PC | Eingeschaltet lassen. |
| Langsamer PC, Dekodierungen kommen rechtzeitig | Eingeschaltet lassen. |
| Langsamer PC, Dekodierungen kommen zu spät | Ausschalten, vor allem bei Durchgängen von 15 Sekunden. |
| Nur Stationen, die schon als DX eingetragen sind | Kann aus bleiben: Der Gewinn ist fast null. |

## 6. Was noch nicht getestet wurde

- **Im Funkbetrieb: nichts.** Alle Zahlen stammen von simulierten Signalen. Seit 1.15.0 ist Q65 immer
  eingeschaltet, wie die anderen Betriebsarten: Rückmeldungen aus dem Funkbetrieb sind willkommen.
- **Auf einem PC mit 2 Kernen:** keine Messung. Die 28 % stammen nur vom Entwicklungs-PC.
- **Mit eingeschalteter Mittelung mehrerer Perioden:** keine Messung.
- **Durchgänge von 120 und 300 Sekunden, Submodi C und E:** Dazu gibt es in den Notizen keine Messungen.

Wer es im Funkbetrieb ausprobiert, schreibt bitte an ic8tem@gmail.com, wie es gelaufen ist: mit Submodus, Band, Art der
Verbindung, verwendetem PC und einigen Zeilen mit und ohne (B).

## 7. Quellen und Dank

- **Q65:** K1JT, G4WJS, K9AN und Nico Palermo IV3NWV, aus dem Projekt WSJT-X. QRA-Code und -Decoder stammen von IV3NWV
  (GPLv3).
- **Die Bessel-Funktion** war schon im Q65-Code von IV3NWV enthalten, der mit WSJT-X kam, aber unser Decoder nutzte sie
  nicht.
- **Die Idee, sie zuerst zu probieren,** wurde im Programm Aurora von IU3WJQ gesehen (GPLv3).
- **Die Anbindung an den Decoder, der Menüpunkt und das Zeichen (B)** stammen von NBMODES. Aus Aurora oder mfsk-core wurde
  kein Code kopiert.

| Information | Fundstelle |
|---|---|
| Bessel-Metrik | `lib/qra/q65/qracodes.c` (`qra_mfskbesselmetric`), `lib/qra/q65/q65_subs.c` (`q65_codec_intrinsics_narrow`) |
| Metrik für verbreiterte Signale | `lib/qra/q65/q65.c` (`q65_intrinsics_fastfading`) |
| Reihenfolge der Versuche und Breiten | `lib/qra/q65/q65.f90`, `lib/qra/q65/q65_loops.f90`, `lib/q65_decode.f90` |
| Töne und Symbole | `docs/DECODIFICA-MODI.md`, Kapitel 5 (auf Italienisch) |
| Wichtigste Messungen und Entscheidung | `docs/REQUISITI-IC8TEM.md`, Punkt 716 (auf Italienisch) |
| Vollständige Tabellen und Zeiten | Übergabenotiz zu Punkt 716, 23.12.2026 (nicht im Repository) |
| Schätzung für den langsamen PC | `widgets/NbmCpuLoadCatalog.cpp`, Eintrag `q65_bessel` |
| Commits | `4d9d0c3b0`, `9323abfb8`, `0068eafdd` |
