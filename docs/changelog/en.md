# NBMODES-IC8TEM · changelog

[Italiano](it.md) · **English** · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## New in 1.19.0

### Decoding

- **MSK144:** the MSHV decoder now works in MSK144 too, next to the WSJT-X one. Also new: help from the two known callsigns («a2» mark), a search for the weak signal under the strong one, and deeper error correction. Everything adds to what was decoded before.
- **FSK441:** a complete «(N)» line with the two right callsigns moves the QSO forward. Lines with nothing recognisable are grey. **Unread: N** keeps the last 20 pings that were not read: one click tries again.
- **FT8, more weak signals:** more passes in the late phase, the heavier ones only on fast PCs. Borderline signals are grey with «?»: they start no automatic reply and do not go to PSK Reporter.
- **FT8, dB like WSJT-X:** the reports sent to strong stations are higher than before.
- **FT4:** one more pass for weak signals, and less work for the PC. The sensitive engine is always on and there is nothing to choose.
- **QO-100 and satellites:** with **Drift recovery** on, FT8 signals that slide in frequency are recovered from 144 MHz up. Off by default, fast PCs only.
- **Q65:** you can see how many periods are averaged. In EME a warning comes 10, 3 and 1 minutes before the end of the common Moon window.
- **How safe a line is:** rest the mouse on an FT8 or FT4 line and the tooltip says «sure», «good» or «borderline».

### Transmit safety

- **PTT guard** (Windows): a small separate program releases the PTT if NBMODES crashes or is closed by force.
- **TX without the operator:** it stops after the minutes you choose. Off by default, in Settings › General.
- **Decoder that does not restart:** NBMODES stays open, stops TX and tries again after 5, 15 and 60 seconds. In MSK144 you can go on transmitting.
- **Multi Answer** is always off when NBMODES starts.
- **Closing during a QSO:** you can choose **Close at end of QSO**.
- **Hound:** the minutes of calling are set in the Settings.

### Windows

- **Menu always in sight** (IK0NHT, Pierluigi): the box that hid it is gone.
- **Worked stations struck through in every message** (IZ8EDJ, Oreste), not only in CQ and 73.
- **«Is calling you» warning** (IZ0BTV, Simone): with «CQ: None» it stays on screen while somebody is calling you. If there are several warnings they take turns.
- **Two high contrast themes**, black and white, and dark themes that are easier to read.
- **Ctrl and the mouse wheel** change the size of the decodes. Alternate row shading is in the View menu.
- **Dual listening** (IK0NHT): «[S]» marks the lines heard only by the SDR. Wide band listening also covers 160 and 80 metres.

### Log, network and files

- **eQSL, QRZ and Club Log:** without a network the QSOs wait and go out by themselves. **Not sent**, in the Log window, says which ones are missing and why. After a correction NBMODES asks whether to send the QSO again.
- **eQSL password** in the system keychain, no longer in clear text. If you go back to an older version you must type it again.
- **US states by band:** a table of worked and confirmed states, in the menu of the Log window.
- **JTAlert and GridTracker** also receive the lines hidden by the filters. Another program can no longer close NBMODES.
- **KiwiSDR:** what it hears no longer goes to PSK Reporter or LiveCQ.
- **Saved WAV files:** 5 GB at most, or the size you choose. The first time a warning comes three days before anything is deleted.
- **Last 10 minutes of audio** to decode again. Off by default.
- **Damaged settings:** NBMODES puts back the copy of a previous day by itself and tells you.
- **WSJT-X configurations** can be imported as full profiles.

### Lighter

- The MSHV engines reserve 71-78 MB less memory, and the log is written to disk much less often.

These features have been tested on a PC, not yet on the air. If you use them, please tell us how it went.

---

## New in 1.18.0

### QSOs and decoding

- **Multi Answer, TX that stayed off** (IZ0BTV, Simone): NBMODES now goes back to CQ by itself, also when the other station misses your RR73 and repeats the report. The log says why TX went off. RR73 is sent again at once, also with «CQ:» off.
- **Multi Answer with several slots** (IW0QOX, Andrea): stations that have already closed the QSO get 73, not another RR73.
- **Doubtful locator:** in FT8 and FT4 a «⚠» mark shows a locator far from the country of the callsign. The line stays, but it does not count as a new grid.
- **Callsign and locator without CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» is no longer shown as Japan; the country is that of the callsign.
- **Double click on the 73 of a compound call** (IZ7NLJ): on a line like «IU5SEY/7 \<E21EIC\> 73» E21EIC is now called. Before, the previous DX was kept and received the 73.
- **MSK144:** one more attempt on pings where the phase of the signal moves. It adds to the previous decoder without changing it.
- **FSK441, second decoder (N):** now on by default, and switched on once for those who update. If you turn it off, it stays off.
- **FT8, fewer wrong reports:** those the decoder carried over from the previous period are gone.
- **Hound warning:** a message tells you if Hound or SuperHound is on at the normal FT8 calling frequency.

### Windows

- **Windows that adapt better:** the same size always gives the same look, and buttons shrink instead of leaving the edge.
- **The same commands in every view.** Those of a single mode show only in that mode.
- **QSO and grid counter** for the mode in use.
- **Log window sorted by date and time** (IC8FAX).
- **Colour on every line** (IK3BNO, Emiliano): on by default, and switched on once for those who update.
- **Waterfall with the scale at the top** (IC8AIK, Mario): your choice, in the lines and time button of the Wide Graph.
- **Dark themes:** the «worked before» green is darker and the text is readable.
- **Smaller calls between \< \>** (IZ7NLJ): a choice in the View menu, off by default. Long lines take less room and the country is easier to read.
- **List of frequencies** (IZ7NLJ): in Settings › General you choose its font and alignment. The Frequencies page has three inner tabs and the Band and Mode filters, and is readable even at 1024x768.
- **JTDX view** (IZ7NLJ): the bar between the two decode windows can be dragged further to the right.

### Radio and SDR

- **Click on the mode** (IK0NHT, Pierluigi): takes the radio back to the data mode if another program left it in LSB or CW.
- **IC-7610 as an SDR** (IK0XBX): a single entry, «IC-7610 (automatic)», finds the right way by itself.
- **KiwiSDR and network SDRs:** paste the address of the web page; recent and favourite receivers are kept.
- **MAP65 and QMAP with more receivers:** RTL-SDR, Airspy, HackRF, SoapySDR and HPSDR, also with two antennas. Linrad works as before. They follow the radio even with the SDR on its IF output.
- **Wide band in tabs** (IK0NHT): HF and 50 MHz, VHF with a transverter, MAP65 and QMAP, each with its own channels.
- **MSKMAP, experimental:** a separate program that decodes MSK144 over the whole width of the SDR. Double-click a station and NBMODES goes there with the callsign filled in; you turn TX on.
- **Profiles** (DK5EW): callsign and locator are already filled in, and a button makes the profile for another radio. **Turn into a profile for one radio…** gives its own radio and audio to a profile that changed only the callsign.

### Network and log

- **LiveCQ by N6NU:** you can send your decodes and read those of others. Off by default.
- **DX cluster** (IC8FAX): choice of font, settings in the same window, automatic spot of every QSO (off by default).
- **LoTW** (DD0VF, Steffen): an end date of your choice, and the options also open from the Filters.
- **QRZ and Club Log** (IU8MHG, Gianni): spaces copied with the key are removed, and the key can be typed again from the menu.
- **Import QSOs from Log4OM and CQRLOG:** frequency, day and time are right. If you had already imported from CQRLOG or another SQLite log, remove those QSOs before importing again, or you will find them twice.
- **More accurate US state:** when a grid square spans several states the CALL3 locator is used, and the state goes into the log too. **Fill in the missing US states…**, in the menu of the Log window, completes the old QSOs: it shows the numbers and asks first.
- **Saved WAV files** also for **1 day** only: File › Save › Keep saved WAV files.

### Lighter

- The hourly save of CALL3.TXT goes from about 3.5 to 0.3 seconds. The command panel is no longer measured again at every start and end of TX. Outside FT8 and FT4 about 50 MB are freed.

These features have been tested on a PC, not yet on the air. If you use them, please tell us how it went.
