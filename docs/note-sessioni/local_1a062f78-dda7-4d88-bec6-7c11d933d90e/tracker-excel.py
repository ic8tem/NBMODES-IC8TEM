# Tracker 8/12/2026: numeri nuovi in ordine, caselle Collaudo RX / Collaudo TX
import re, sys
from openpyxl import Workbook
from openpyxl.styles import Font, PatternFill, Alignment, Border, Side
from openpyxl.worksheet.datavalidation import DataValidation
from openpyxl.formatting.rule import CellIsRule, FormulaRule
from openpyxl.utils import get_column_letter

MD, OUT, HEAD = sys.argv[1], sys.argv[2], sys.argv[3]
R, T, X = "RX", "TX", "RT"   # serve collaudo RX / TX / tutti e due ; "" = solo a vista o niente

# (gruppo, n. vecchio, titolo, stato, %, collaudo in aria, altro collaudo, peso)
G1 = "1 · 1.5.1 in lavorazione"
G2 = "2 · 1.5.0 uscita, da collaudare"
G3 = "3 · 1.4.x compilate, da collaudare"
G4 = "4 · 1.3.x compilate, mai segnate provate"
G5 = "5 · Da scrivere, senza aria"
G6 = "6 · Da scrivere, con collaudo in aria"
G7 = "7 · Chiuse / escluse"
rows = []
def a(g, n, t, s, p, aria, altro="", peso="media"):
    rows.append((g, n, t, s, p, aria, altro, peso))

# --- 1.5.1 (stati scritti dopo le unioni: vedi SESS sotto) ---
SESS = eval(open(sys.argv[4], encoding="utf-8").read()) if len(sys.argv) > 4 else {}
def s(k, d): return SESS.get(k, d)
a(G1, "77", "Disposizione JTDX, fase 1", *s("77", ("Unita; provata in laytest 1600x1040 e 1366x768", 70)), "", "a vista")
a(G1, "77b", "Disposizione JTDX, fasi 2 e 3: i comandi che mancavano (restano CL, Auto TX, Tx/Rx split)", *s("77b", ("Unita (3a592b42e), provata in laytest", 65)), X, "a vista", "media")
a(G1, "10 / 78", "FSK441 blocco 1-4: auto-sequenza IARU, messaggi, rapporto dai ping, log a RRR+73", *s("10", ("Scritto nel ramo v10-fsk441, non ancora unito", 45)), X, "laytest a vista", "lunga")
a(G1, "79", "Echo con CFOM e radio a passi di 100/10 Hz (eco non piu' persa)", "Unita (4c274c53e), prove echo/astro passate", 60, R, "banco Echo", "breve")
a(G1, "80", "Own Echo con Tx Shift come MSHV-IC8TEM", "Unita (4bdf5904d), prove astro passate", 60, X, "", "breve")
a(G1, "81", "O1: a «R + locatore» Tx4 risponde sempre RR73", "Unita (55a662494, 747ac4887), QtTest", 65, X, "", "breve")
a(G1, "82", "O5: il DX in corso resta in Attivita' di banda con i Filtri", "Unita (1576f6839), QtTest", 65, R, "a vista", "breve")
a(G1, "83", "O9 punti 1-2: waterfall dentro la vista MSHV fuori dai modi MS, bordi a zero", "Unita, provata a vista (FT8, MSK144)", 80, R, "a vista")
a(G1, "84", "O9 punto 3: MSHV in parallelo (Strumenti › Prove e confronti)", "Unita, mai avviata con un MSHV vero", 55, R, "con MSHV vero")
a(G1, "O3", "Vista compatta: niente riga colorata in cima per l'istanza senza nome", "Unita (df4c3db19)", 70, "", "a vista", "breve")
a(G1, "O4", "Vol RX da -60 a +20 dB, valori modificabili (popup, rotella, cursore)", "Da scrivere", 10, "", "a vista", "breve")
a(G1, "O8", "Vista compatta: «Locatori e DXCC» accanto a Filtri, barra del livello", *s("O8", ("Barra del livello nel ramo v60; pulsante da scrivere", 40)), "", "a vista", "breve")
a(G1, "0", "Cambio della TX gia' in aria quando la fase tardiva trova la risposta del DX", *s("0", ("Scritta nel ramo v0-tx-tardiva, QtTest 10/10", 50)), X, "", "media")
a(G1, "9", "MSK144: ping in WAV, rinuncia QSO random, decoder automatici, mai medie", *s("9", ("In lavorazione nel ramo v9-msk144", 45)), X, "", "lunga")
a(G1, "23", "Riconoscitore MS a priori (righe dubbie grigie con «?»)", *s("23", ("Scritta nel ramo v23-ms-priori, banco", 50)), R, "", "lunga")
a(G1, "24", "N5 decodifiche false nei modi MS (righe sospette grigie con ⚠)", "Unita (d9229b453), banco", 60, R, "", "lunga")
a(G1, "60", "Vista compatta G19 per due istanze affiancate", *s("60", ("In lavorazione nel ramo v60-istanze", 55)), "", "a vista (due istanze, 1920x1080)")

# --- 1.5.0 ---
a(G2, "67", "Disposizione MSHV a finestra singola", "Nella 1.5.0, provata in laytest", 80, R, "a vista")
a(G2, "68", "Icom LAN (CAT, PTT, audio 48 kHz in rete)", "Nella 1.5.0, mai provata con la radio", 55, X, "con la radio vera", "lunga")
a(G2, "69", "A1-A5: TX 1st/odd, display MS senza ingrandimento e senza pannello ping, Linux solo x86_64, «Display meteor scatter»", "Nella 1.5.0", 85, "", "a vista")
a(G2, "72", "Chat KST nuova dal bozzetto approvato", "Nella 1.5.0", 70, R, "con ON4KST")
a(G2, "73", "Display MS: decodifica del clic in un thread a parte", "Nella 1.5.0", 75, X, "", "breve")
a(G2, "74", "MSK144: ogni ping subito, nessun filtro toglie righe MS", "Nella 1.5.0", 75, R)
a(G2, "75", "Log verboso a 1 giorno con archivio", "Nella 1.5.0", 85, "", "a vista", "breve")
a(G2, "65", "Finestra Filtri unica (B7)", "Nella 1.5.0", 80, "", "a vista")
for b, t in [("B1", "«FT8 Activity» tradotto in 20 lingue"), ("B2", "Compensazione AGC FT8 sotto «Riduci decodifiche false»"),
             ("B3", "Nomi dei temi tradotti"), ("B4", "Scritte italiane di Salva, Calibrazione, Log"),
             ("B5", "Benchmark in Strumenti › Prove e confronti"), ("B6", "«Ripara Edge / WebView2» nascosta su Linux")]:
    a(G2, b, t, "Nella 1.5.0", 85, "", "a vista", "breve")
a(G2, "29", "Aggiornamenti: canale «sviluppo»", "Unita, compilata", 70, "", "con una release -dev", "breve")
a(G2, "27", "Collaudo automatico Echo/CFOM e Q65-60D", "Fatto (banco)", 100, "", "banco")
a(G2, "25", "Doppler EME confrontato con MSHV-IC8TEM", "Fatto (banco)", 100, "", "banco")
a(G2, "76", "Valutazione LDPC(128,90) contro (174,91)", "Fatto (rapporto in docs/)", 100, "", "banco")
a(G2, "71", "Versione 1.5.0: numero, note, traduzioni, manuale", "Uscita", 100, "", "")

# --- 1.4.x ---
for n, t, p, aria, altro, peso in [
    ("14", "Traduzioni delle stringhe nuove nelle 19 lingue", 85, "", "a vista", "media"),
    ("15", "FT8 Activity: niente doppione, auto-mercoledi'", 85, "", "a vista", "breve"),
    ("16", "Modi per regolamento + estratto ADIF del mercoledi'", 80, T, "", "media"),
    ("17", "Pillola EME nelle bande", 85, "", "a vista", "breve"),
    ("20", "Margini ai lati di Attivita' di banda", 85, "", "a vista", "breve"),
    ("21", "Locatori VHF (vhf.csv) dentro CALL3", 90, R, "", "media"),
    ("22", "T3: righe doppie fra canali vicini, campo Frequenze", 70, R, "con SDR", "breve"),
    ("26", "Tx Shift fino a ±999,999 MHz", 75, T, "EME", "breve"),
    ("28", "Impostazioni che non perdono chiavi", 85, "", "prova automatica", "breve"),
    ("30", "Errori di rete nel riquadro Stato, niente popup", 80, "", "a vista", "media"),
    ("32", "Rotella solo dopo un clic", 85, "", "a vista", "breve"),
    ("33", "Righe nuove di serie una volta sola", 85, "", "a vista", "media"),
    ("35", "Prova WAE con IH9 e cty.dat vero", 100, "", "prova automatica", "breve"),
    ("37", "Filtro «nascondi il mio continente»", 80, R, "", "breve"),
    ("38", "Verifica decoder SD e superldpc", 100, "", "prova automatica", "breve"),
    ("46", "Manuale in 20 lingue + PDF", 85, "", "a vista", "lunga"),
    ("49", "Multi Answer: RR73 a log solo se va in aria", 70, X, "", "breve"),
    ("52", "FT8 AGCc e DT center (spenti di serie)", 75, R, "", "media"),
    ("54", "Passate SWL separate in solo ascolto", 70, R, "", "breve"),
    ("55", "Avviso dei blocchi audio persi (manca: decodifica con 46/52)", 60, R, "", "media"),
    ("56", "Azzeramento fittizio del log anche per il gia' lavorato", 75, "", "a vista", "media"),
    ("57", "Finestra Log: invio a Club Log, LoTW, eQSL, QRZ", 65, "", "con le credenziali", "media"),
    ("58", "Linux Arch/Manjaro x86_64 con Qt 5.15 propria", 75, "", "su Linux", "lunga"),
    ("59", "Benchmark dei decoder FT8", 85, "", "a vista", "media"),
    ("64", "Correzioni dopo la 1.4.1 (righe, colori, vista compatta v4)", 85, "", "a vista", "media")]:
    a(G3, n, t, "Compilata nelle 1.4.x", p, aria, altro, peso)

# --- 1.3.x dal capitolo 1 di COMMIT-MANCANTI ---
md = open(MD, encoding="utf-8").read()
blk = md.split("Da provare in aria:")[1].split("## Capitolo 2")[0]
aria_blk, vista_blk = blk.split("Da provare a vista (senza aria):")
for line in aria_blk.splitlines():
    m = re.match(r"- \*\*(.+?)\*\* – (.*)", line)
    if not m: continue
    tag = re.search(r"\[(RX\+TX|RX|TX)\]", line)
    aria = {"RX+TX": X, "RX": R, "TX": T}[tag.group(1)] if tag else R
    t = re.sub(r"\s*\[(RX\+TX|RX|TX)\]\s*$", "", m.group(2)).strip()
    a(G4, m.group(1), t, "Compilata nelle 1.3.x", 75, aria, "", "breve")
for line in vista_blk.splitlines():
    m = re.match(r"- \*\*(.+?)\*\* – (.*)", line)
    if not m: continue
    a(G4, m.group(1), m.group(2).strip(), "Compilata nelle 1.3.x", 80, "", "a vista", "breve")

# --- da scrivere ---
for n, t, p, peso, altro in [
    ("66", "Info nominativo (QRZ.com / HamQTH) — manca il bozzetto", 0, "media", "a vista"),
    ("70", "Revisione dei menu: 28 proposte in attesa delle decisioni", 25, "media", "a vista"),
    ("18", "Linguetta Frequenze: mostra/nascondi bande come MSHV", 0, "media", "a vista"),
    ("19", "Airscatter + KST in un processo esterno (valutazione)", 0, "media", "misura risorse"),
    ("31", "Riconnessione ogni 5 s e controllo dell'audio della scheda", 10, "media", "a vista"),
    ("34", "Club Log: stato DXCC, avvisi ATNO, desktop e Telegram", 0, "lunga", "con le credenziali"),
    ("39", "Impostazioni nello stile dei bozzetti — manca il bozzetto", 0, "lunga", "a vista"),
    ("40", "«Mi chiama» nel riquadro TX — bozzetto da approvare", 5, "media", "a vista"),
    ("45", "Lingue: qtbase (L2a) e lingue extra fino a 37 (L2b)", 30, "lunga", "a vista"),
    ("48", "Benchmark WAV di fine progetto", 0, "media", "banco")]:
    a(G5, n, t, "Da scrivere", p, "", altro, peso)
for n, t, p, peso, aria in [
    ("1", "FT8: piu' decodifiche deboli e piu' leggero sui PC vecchi", 10, "lunga", R),
    ("2", "Orologio/DT: popup e correzione", 0, "media", X),
    ("4", "Piu' risposte al CQ senza MA: prima nuovi DXCC, poi il piu' lontano", 0, "media", X),
    ("5", "Log quando parte il mio RR73 (+ niente doppio log)", 0, "breve", X),
    ("6", "Wanted: chiamata automatica quando fanno CQ", 0, "media", X),
    ("7", "Hound automatico con coda del Fox", 0, "lunga", X),
    ("8", "Attivita' di banda: evidenze e «chi mi chiama» sempre visibile", 10, "media", R),
    ("10b", "FSK441: periodo, soglia bassa, testo parziale, rete (proposte 5-19 della voce 78)", 0, "lunga", X),
    ("11", "Reti neurali: registrazioni vere, apprendimento locale", 10, "lunga", R),
    ("12", "PSK Reporter come conferma, allargato", 20, "media", R),
    ("13", "Banda larga + TCI sullo stesso canale con rete che corregge", 0, "lunga", R),
    ("36", "TCI robusto come JTDX-VU", 0, "lunga", X),
    ("41", "Elenco radio unificato e driver nativi", 15, "lunga", X),
    ("42", "QMAP/MAP65 con I/Q TCI", 0, "lunga", R),
    ("43", "IC-7610 Main+Sub insieme", 0, "lunga", R),
    ("44", "Altre sorgenti SDR (SoapySDR, OpenHPSDR, SpyServer, KiwiSDR)", 0, "lunga", R),
    ("47", "Slider di potenza via CAT", 0, "media", T),
    ("50", "NB-smart stile Linrad sul percorso SDR", 0, "media", R),
    ("51", "IC-7300 IF 12 kHz come sorgente I/Q", 0, "media", R),
    ("53", "Decoder FT4 di JTDX con benchmark", 0, "lunga", R),
    ("61", "Porting a Qt6", 0, "lunga", X),
    ("62", "Segnalazione DX dall'ascolto a banda larga HF multimodo", 0, "lunga", R),
    ]:
    a(G6, n, t, "Da scrivere", p, aria, "", peso)
for n, t in [("3", "Frequenza TX automatica — «No, la scelgo io»"), ("63", "X8 collaboratori — «non risponderanno»"),
             ("V13", "FlexRadio — escluso finche' IC8TEM non lo chiede"), ("T4", "VKVSkimmer — chiusa il 5/12")]:
    a(G7, n, t, "Chiusa", None, "", "", "")

# --- foglio ---
wb = Workbook(); ws = wb.active; ws.title = "Commit"
hdr = ["N.", "N. vecchio", "Gruppo", "Titolo", "Stato", "%", "Collaudo RX", "Collaudo TX", "Altro collaudo", "Dimensione", "Note di IC8TEM"]
ws.append([f"NBMODES-IC8TEM — commit rinumerati, 8/12/2026 (lavoro-locale {HEAD}). Caselle: ☐ da collaudare, ☑ collaudato, — non serve. «N. vecchio» = numero in COMMIT-MANCANTI.md"])
ws.append(hdr)
thin = Side(style="thin", color="BBBBBB"); brd = Border(left=thin, right=thin, top=thin, bottom=thin)
fill = {G1: "FFF2CC", G2: "DDEBF7", G3: "E2EFDA", G4: "EDEDED", G5: "FCE4D6", G6: "F8CBAD", G7: "D9D9D9"}
n = 0
for g, old, t, st, p, aria, altro, peso in rows:
    if g == G7: num = "—"
    else: n += 1; num = n
    rx = "☐" if aria in (R, X) else "—"
    tx = "☐" if aria in (T, X) else "—"
    if g == G7: rx = tx = "—"
    ws.append([num, old, g, t, st, (p / 100 if p is not None else None), rx, tx, altro, peso, ""])
    r = ws.max_row
    for c in range(1, len(hdr) + 1):
        cell = ws.cell(r, c); cell.border = brd
        cell.alignment = Alignment(vertical="top", wrap_text=c in (4, 5, 9, 11))
    ws.cell(r, 3).fill = PatternFill("solid", fgColor=fill[g])
    ws.cell(r, 6).number_format = "0%"
    for c in (7, 8): ws.cell(r, c).alignment = Alignment(horizontal="center", vertical="top"); ws.cell(r, c).font = Font(size=14)
last = ws.max_row
ws.merge_cells(start_row=1, start_column=1, end_row=1, end_column=len(hdr))
ws.cell(1, 1).font = Font(bold=True, size=12)
for c in range(1, len(hdr) + 1):
    h = ws.cell(2, c); h.font = Font(bold=True, color="FFFFFF"); h.fill = PatternFill("solid", fgColor="305496")
    h.alignment = Alignment(horizontal="center", vertical="center", wrap_text=True); h.border = brd
for c, w in zip(range(1, 12), [6, 14, 30, 70, 42, 7, 12, 12, 26, 11, 30]):
    ws.column_dimensions[get_column_letter(c)].width = w
ws.freeze_panes = "E3"; ws.auto_filter.ref = f"A2:K{last}"
dv = DataValidation(type="list", formula1='"☐,☑,—"', allow_blank=True); ws.add_data_validation(dv); dv.add(f"G3:H{last}")
green = PatternFill("solid", fgColor="C6EFCE"); yellow = PatternFill("solid", fgColor="FFEB9C")
for col in "GH":
    ws.conditional_formatting.add(f"{col}3:{col}{last}", CellIsRule(operator="equal", formula=['"☑"'], fill=green))
    ws.conditional_formatting.add(f"{col}3:{col}{last}", CellIsRule(operator="equal", formula=['"☐"'], fill=yellow))
ws.conditional_formatting.add(f"F3:F{last}", CellIsRule(operator="equal", formula=["1"], fill=green))

# --- riepilogo ---
rs = wb.create_sheet("Riepilogo")
rs.append(["Gruppo", "Voci", "% media pesata", "Collaudi RX da fare", "Collaudi TX da fare"])
for g in [G1, G2, G3, G4, G5, G6]:
    rs.append([g, f'=COUNTIF(Commit!C:C,"{g}")',
               f'=IFERROR(SUMPRODUCT((Commit!C3:C{last}="{g}")*Commit!F3:F{last}*((Commit!J3:J{last}="breve")+2*(Commit!J3:J{last}="media")+4*(Commit!J3:J{last}="lunga")))/SUMPRODUCT((Commit!C3:C{last}="{g}")*((Commit!J3:J{last}="breve")+2*(Commit!J3:J{last}="media")+4*(Commit!J3:J{last}="lunga"))),0)',
               f'=COUNTIFS(Commit!C:C,"{g}",Commit!G:G,"☐")', f'=COUNTIFS(Commit!C:C,"{g}",Commit!H:H,"☐")'])
rs.append(["Programma intero", f"=SUM(B2:B7)",
           f'=SUMPRODUCT((Commit!J3:J{last}<>"")*Commit!F3:F{last}*((Commit!J3:J{last}="breve")+2*(Commit!J3:J{last}="media")+4*(Commit!J3:J{last}="lunga")))/SUMPRODUCT(((Commit!J3:J{last}="breve")+2*(Commit!J3:J{last}="media")+4*(Commit!J3:J{last}="lunga")))',
           "=SUM(D2:D7)", "=SUM(E2:E7)"])
for r in range(2, 9): rs.cell(r, 3).number_format = "0%"
for c in range(1, 6): rs.cell(1, c).font = Font(bold=True)
rs.cell(8, 1).font = Font(bold=True)
rs.column_dimensions["A"].width = 40
for c in "BCDE": rs.column_dimensions[c].width = 18
rs.append([]); rs.append(["Peso: breve 1, media 2, lunga 4. Il % sale a 100 solo col collaudo in aria (o per le voci di solo banco)."])
wb.save(OUT)
print("righe", n, "ultima", last)
