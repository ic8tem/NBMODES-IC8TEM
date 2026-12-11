---
title: "NBMODES-IC8TEM — User manual"
subtitle: "Version 1.5.0 · December 2026"
lang: en
toc-title: "Contents"
---

# What NBMODES is

NBMODES-IC8TEM is a program for amateur-radio digital modes. It is based on **WSJT-X 3.3.0-beta8** (K1JT and the WSJT team) and keeps all its modes and decoders. It adds functions taken from **JTDX** and **MSHV** (LZ2HV) and others written specially for VHF, meteor scatter, EME and HF DX work.

The program is designed for **old PCs too**: Windows 7, 4 GB of RAM and 2 cores are enough. Every heavy function adapts itself to the power of the PC, and RAM and CPU use can be seen in **Help › Resources (RAM and CPU)…**.

In short, compared with WSJT-X you get:

- a redesigned main window, with a command column on the right and automatic arrangements for small screens;
- the FT8/FT4 **late phase**, which reads every period again with other decoders and recovers the weakest signals;
- the MSHV **Multi Answer** (several QSOs at once, compound messages) and the **Hunt W&P+**;
- the MSHV meteor scatter modes (FSK441, JTMS, ISCAT, JT6M) and an **MS display** for pings;
- KST chat, DX cluster, aircraft scatter, EME window, rotator, tropo/Es opening alerts;
- SDR sources (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel) and **wideband listening** on HF;
- the **a-priori filter**, which holds doubtful AP decodes until they are confirmed;
- silent updates, a detailed log and a button to report problems.

This manual also opens inside the program: **Help › NBMODES manual…** shows a window with a clickable index, search (Ctrl+F) and the **Open PDF** button to print it.

> **Dedicated Wait and Pounce manual.** The W&P button, the «CQ:» choice, the call lock with the right click on Enable Tx, Wanted and Hunt W&P+ are explained step by step, with examples and FAQ, in the **[Wait and Pounce manual](manual_wp-en.html)** (in the source: `manual/manuale-wp-en.md` and `manual/NBMODES-manuale-wp-en.pdf`).

> **About names.** In this manual commands are written as they appear in English: *Menu › Submenu › Item*. If you use another language the names change but the position stays the same. The language is chosen in *Settings › General › Interface language* (or with `--language <code>`): 37 languages (Arabic, Hebrew and Urdu right to left), with Qt's standard buttons and dialogs (OK, Cancel, Yes/No) translated where Qt has them. In Arabic, Czech, Korean, Hebrew, Greek, Hindi, Indonesian, Icelandic, Lithuanian, Norwegian, Dutch, Romanian, Slovak, Thai and Urdu only the main menus and the compact view are translated for now; the rest and the manual stay in English.

# What is new in 1.7.0

- **Much lower idle CPU**: the red notice no longer repaints continuously; idle nbmodes drops from about 57-81% of a core to under 1% (FT8, FT4, MSK144, Q65). Decoder start waits up to 30 s on a busy PC.
- **Automatic Hound** with the Fox queue shown in «Queues and lists».
- **Callsign hook**: right-click «Enable Tx» with the DX Call filled: as soon as that call is decoded (even if filtered) NBMODES calls it for the Tx watchdog time, then waits again; right-click again to cancel.
- **Wanted**: automatic call on CQ from callsigns in the Wanted list.
- **More answers to my CQ** without Multi Answer: new «CQ: DXCC+Dist» choice.
- **RF Power slider via CAT** next to TX Vol, only if the rig supports it.
- **Smart noise blanker** on the SDR path (File › SDR source), off by default.
- **More robust TCI**: automatic reconnection every 5 s.
- **New DXCC / ATNO** from the local log, with a silent Windows notification (Settings › Notifications, off by default).
- **Callsign info** (View), **«Calling me» under the TX box** (View, off by default).
- **Long tooltips wrap** in every window; **Settings** restyled, no horizontal scroll at 1366×768.
- **Languages**: 8 new languages (partial), Qt standard buttons translated.
- **Compact view** for two instances at 1366×768; RX Vol from −60 dB.
- **Lighter single-thread FT8** (same decodes, 4-13% less CPU); Airscatter cache; FSK441 from file.

# What is new in 1.6.0

- **TX corrected while on air** (item 0): when the late pass finds the DX reply during your TX, the message changes at once while there is time, otherwise in the next period.
- **Clock** (item 2): warning in Band Activity when the PC clock is off, and DT correction.
- **Log on my RR73** (item 5): the QSO is logged when my RR73 starts, with no duplicates.
- **"Who is calling me"** (item 8) always visible in Band Activity, also with Filters on.
- **MSK144** (item 9): "sum frames inside the ping" switch in the Decode menu.
- **FSK441** (item 10): IARU auto-sequence like MSHV, report from pings, logging at RRR + 73.
- **Bands** (item 18): *Settings › Frequencies* shows or hides bands, as in MSHV.
- **Automatic reconnection** (item 31): CAT and sound card reconnect by themselves every 5 s, with no dialogs.
- **A few missing audio blocks** (item 55): the FT8/FT4 period is decoded anyway, as in JTDX.
- **Dummy log reset** (item 56): check, single date and tooltip in all languages.
- **Two instances side by side** (item 60): lower compact view (about 750 px) for two windows side by side at 1920×1080, with Multi Answer.
- **MSHV in parallel** (item 84, O9): audio output set to None and copy check before start; waterfall at 40% and zero margins in the MSHV layout.
- **JTDX view**: CL, AutoTX and Tx/Rx Split; phases 2 and 3 with the missing controls.
- **Filters** (item 86): right click on the compact Filters button for the general options (LoTW only, hide worked, band group, only new); **Locators and DXCC** button next to Filters; the current DX always stays visible (O5).
- **Repeats without reply** (O10): "then CQ" box; off by default, TX stops.
- **Call lock** (item 90): type the callsign in **DX Call** and right-click **Enable Tx** (in every view): the button gets an orange border and «Waiting for …» appears at the bottom. As soon as that callsign is decoded as sender, even if the Filters hide it, the call is prepared as with a double-click and Tx starts, for at most the Tx watchdog time; with no answer Tx stops and it waits again. If it answers, the QSO goes on with the normal auto-sequence. Logging the QSO, Halt Tx or another right-click turns it off; with Fox/Hound, Multi Answer or Hunt on it does not fire.
- **Wait and Pounce and Locators everywhere** (item 99): the **W&P** button (WSJT-X Wait and Pounce: arm it and, as soon as the station chosen by «CQ:» calls CQ, it is called) is in every view: in the normal view next to **Hunt W&P+**, in the top strip of the compact and MSHV views, in the button grid of the JTDX view. When on it is green; it is a single command, so it is on or off everywhere together. It shows in the modes with automatic CQ replies (FT8, FT4, FST4, Q65, MSK144 and the MSHV MS modes, JT65, JT9), not in WSPR, FST4W, Echo and JT4. It needs «CQ:» other than None and **Settings › General › Enable Wait features** on. Before, W&P was turned on only by right-clicking Enable Tx, which is now the call lock (item 90). **Locators and DXCC…** is also in every view (in JTDX as «DXCC…»). In the **☰** menu, under Operating, there are **Wait and Pounce** (with its check mark) and **Locators and DXCC…**; in the menu bar they are in **Accessories › FT8/FT4** and **Accessories › Windows**. The menu also has the check boxes that were only in the Receive options card (formerly «Decode») of the normal view: **Decode › Noise blanker NB2**, **Drift recovery**, **Largest drift searched**, **AP history**; **Tools › Filters on** and **Worked = whole band group**. The MSHV MS modes (MSKMS, FSK441, JTMS, ISCAT, JT6M) and EME are also in **Decode › Mode**, the Tune duration also in **Tools › TX power and SWR › Tune duration**. **File › Log › Log…** opens the Log window. Full list in `docs/MENU-VERIFICA-99.md`.
- **W&P and call lock check-up** (item 101): the **«CQ:»** choice (which CQ caller to answer) is also in the menu, next to Wait and Pounce: **☰ › Answer to CQ (CQ:)** and **Accessories › FT8/FT4 › Answer to CQ (CQ:)**. Before, it was only in the right-hand card of the normal view, and in the compact, MSHV and JTDX views W&P and the automatic CQ answer never fired. Pressing W&P with Enable Tx on leaves it off and tells you so (before, it said nothing). While the right-click call lock on Enable Tx is calling its DX, the **repeats without an answer** (Settings › General) do not count: the call lasts as long as the watchdog, as intended. Check-up table in `docs/COLLAUDO-WP.md`.
- **Answer everyone who replies to my CQ** (item 133): in the **Hunt W&P+** options (⚙) and in the menu (**☰** and **Accessories › FT8/FT4**) there is the **When I call CQ, answer everyone (also already in the log, on this or other bands)** check box, off at first. When on, whoever answers your CQ is served even if already in the log on this band or on other bands: the Hunt queues them like the other callers, and the «Hide/Ignore worked before» and «worked today» filters do not drop their reply. It applies only to replies to your CQ: hunting the CQs of others does not change. Off, everything as before.
- **Auto-sequence** (O1/O2): to "MYCALL DX R locator" Tx4 always answers RR73.
- **Compact view** (O3): no coloured line on top for the unnamed instance; the freeze when changing view is halved.
- **Meteor scatter**: a-priori MS recogniser (item 23); suspicious lines grey with ⚠ (item 24).
- **Updates** (item 29): "development" channel for development builds.
- **Translations and manual** (items 14 and 46): new strings and manual in 19 languages.
- **End-of-project bench** (item 48) and Airscatter/KST prefilter (item 19, off by default), in `docs/`.

# What is new in 1.5.0

- **MSHV view** (*View › Main window arrangement › MSHV view*): a single window like MSHV, with the MS display inside it (current and previous period, Tone/Contrast, 2D/1D, D1/D2, Speed, Start and Band, Save 1/Save 2, ZAP, NB2), Band Activity and Rx Frequency side by side. The same menu goes back to the normal or compact view.
- **Icom LAN**: new «Icom LAN» radio in *Settings › Radio*: CAT, PTT and 48 kHz audio over the network cable, with no sound card or USB cable; user and password in the system keychain, model detected automatically. *Not yet tested with a real radio.*
- **Single Filters window**: the WSJT-X Filters tab is now part of the NBMODES Filters window; keywords and callsigns to hide are in one field.
- **Meteor scatter**: «Fast Graph» is now *View › Meteor scatter display*; the display no longer magnifies the selected ping, has a «White line level» slider (±20 dB) and no «Ping decodes» panel. In MSK144/FSK441 the TX button reads «TX 1st/odd» / «TX 2nd/even». Decoding a click on the display runs separately and no longer freezes the window.
- **MSK144**: every ping goes at once to both the WSJT-X and MSHV decoders and appears at once in Band Activity; in meteor scatter modes no filter removes lines; «Automatic» always uses both decoders.
- **New KST chat**: room drop-down, filters by distance, «For me», «Only QRV in the mode», «Hide worked»; messages in a compact table and buttons for DX call, Sked?, QRV here, rotator, aircraft scatter.
- **Decodes like JTDX 2.2.160**: default colours taken from JTDX; on CQ/73 lines the background stops at the dot; on coloured lines the text is black on light backgrounds and white on dark ones, also after changing theme. When a period shows no line, its grey line does not stay: the next period's line replaces it.
- **Menus**: «FT8 Activity» without the day; «FT8 AGC compensation» right below «Reduce false decodes»; both benchmarks in *Tools › Tests and comparisons*; translated theme names.
- **Verbose log**: the file keeps only the last day, the rest goes to the archive (*File › Verbose log*).
- **EME and test bench**: Doppler compared with MSHV-IC8TEM and with an independent calculation (NBMODES is right up to 10 GHz); Q65-60D and Echo tested with simulated signals; LDPC(128,90) versus LDPC(174,91) comparison in `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: only the x86_64 package remains.

# What is new in 1.4.1 and 1.4.2

- **JTDX-style decodes**: positive and negative DT are in the same column; the character with the LoTW dot comes right after the grey period line; then the country and the a-priori tag (a1…a9, (L)). Something new (DXCC, grid, prefix, call) colours the background of the whole line, in bold.
- **Compact view**: frequency, clock and «TX 00/30» only in the top strip; the six big buttons in a 2×3 grid; narrow Tx1–Tx6 with Vol RX, AGC, Vol TX and level in a column on their right; a **Filters** button next to «TX 00/30» (click = filters on/off, green = on; right-click = filters window).
- **Normal view**: when there is no room next to the big buttons, the volumes go in a column on the right of Tx1–Tx6. Smaller big buttons (10 pt) and narrower side margins.
- **«Malva» (mauve) theme** in *View › Theme*.
- **Callsign info** (*View › Callsign info…*, like WSJT-Z «Call Info»): a separate window that follows the DX Call with DXCC, continent, CQ/ITU zones, distance and azimuth (from the locator, otherwise from the centre of the cty.dat entity) and the QSOs already made with the call, read from the log; what is new is in bold. The QRZ.com box (name, address, locator, e-mail) uses the QRZ XML login entered with the window's **QRZ.com access…** button (QRZ.com user and password; a QRZ.com XML subscription is needed; the password stays in the system keychain, never in the settings file; leaving it empty keeps the saved one, **Remove access** deletes it): without a login it says «not configured».
- **FT8 as in JTDX 2.2.160**: AGC compensation (*Decode › FT8 AGC compensation*, off by default: switch it on only with the radio's AGC on) and automatic DT center.
- **Multi Answer**: with more RR73s than slots, only the QSOs whose RR73 really goes on air are logged.
- **CALL3.TXT**: a single file with 1,324,009 callsigns (downloaded sources, fixed locators from IC8TEM's logs, vhf.csv, JTDX call3) and the **DM4X** cluster, which corrects the locators declared by the stations.
- **FT8 Activity**: day and time in UTC, ADIF extract to send at the end of the evening or when closing, locator from the comparison of several sources (see the FT8 Activity chapter).
- **Wideband listening**: the Frequencies field also accepts «7.074.000», «14074 kHz», «28.074FT4» and says what it did not understand.
- **EME**: Tx Shift up to ±999.999 MHz in 1 kHz steps, with the real TX frequency. As in MSHV, with *Own Echo* the Tx Shift is added to the TX too (RX = Sked + own echo, TX = Sked + Tx Shift): your echo still falls on the tone in Echo mode.
- **Linux**: packages for Arch Linux ARM (aarch64) and Arch/Manjaro/EndeavourOS (x86_64), installer (`sudo pacman -U …`) or archive to use without installing (`./nbmodes.sh`).

# Installation and first start

## Installing

1. Run the installer `NBMODES-IC8TEM-…-win64.exe` and follow the steps. NBMODES installs next to WSJT-X and JTDX without touching them: folders, settings and logs are separate.
2. The installer does not contain the SDRplay API or the Icom DLL for ExtIO: if you need them, download them from the manufacturers' sites.
**Linux** (Arch Linux, Manjaro, EndeavourOS x86_64 and Arch Linux ARM aarch64; *packages prepared, not yet tested*): installer `sudo pacman -U nbmodes-ic8tem-…-<arch>.pkg.tar.zst` (everything in `/opt/nbmodes-ic8tem` with its own Qt 5.15 and Hamlib 4.7; start with `nbmodes` or from the menu) or portable archive `…-<arch>-portatile.tar.gz` to extract and start with `./nbmodes.sh` (the required system libraries are listed in `LEGGIMI.txt`). For CAT on a serial port the user must be in the `uucp` group.

3. On the first start the **automatic acceptance test** runs: it checks audio, CAT, the decoder on test WAV files, folders and network, and writes the result to the detailed log (`COLLAUDO` lines). It never transmits.

## Guided first start

On the first start a window offers, step by step, to:

- **import the settings** from WSJT-X, JTDX or MSHV (**File › Import settings from WSJT-X / JTDX / MSHV…**). The other programs' files are only read: you see a preview and the settings take effect when you press OK;
- **import the log** from QLog, Log4OM, CQRLOG or from an ADIF file (**File › Log › Import QSOs**). The original log is never touched;
- check **callsign, locator and sound card**. If the sound card is missing, a warning says so at once.

To redo everything from scratch use **File › Guided reconfiguration…**, which goes through the same steps.

## Station profiles

If you use several radios or stations, each WSJT-X configuration is a **profile**. The **Profiles** menu on the menu bar lists them: the active one is ticked, the others are activated with one click (radio, audio and all the profile settings change together).

# The main window

## The areas of the window

- **Band Activity** (left): all decodes of the period.
- **Rx Frequency**: the lines on your receive frequency and of the QSO in progress.
- **Command card**: Tx1–Tx6 messages, frequency, clock, big buttons (Enable Tx, Halt Tx, Monitor, Tune), RX and TX volumes. With **View › Stations calling me under the TX box** (off by default; also with a right click on «TX 00/30») the lines of the stations calling you in the last decoded period appear under the clock, at most 3, red (blue if it is the DX of the QSO in progress): one click on a line = answer, like a double click on that line in Band Activity. They stay until the next period arrives, or at most 2 periods.
- **Right column**: the collapsible cards **Status**, **Queues and lists**, **Receive options** (filters and the **Decoders** drop-down with the decoders and their CPU load) and FT8 Activity. Drag the strip on the edge to widen or narrow it; double-click to return to the automatic width.
- **Mode and band pills**: at the top or on the right in a column (**View › Bands and modes on the right**). With **View › Mode and band buttons…** you choose which pills to show.

## Automatic arrangement and small screens

**View › Main window arrangement** offers three choices:

- **Automatic**: NBMODES chooses the arrangement from the width and height of the window;
- **Band activity full height**: decodes on the left at full height, commands on the right;
- **Classic**: the WSJT-X arrangement.

If the chosen arrangement does not fit the window, NBMODES uses the closest one that fits and writes it to the log («Disposizione finestra» line).

### Compact view (two NBMODES side by side)

**View › Compact view** (Ctrl+Shift+P) is for keeping two NBMODES next to each other on a 1920×1080 screen, for example one per radio. Instead of the menu bar and the pills there is a single row:

- **☰** opens all the menus (also with Ctrl+Shift+M);
- **W&P** (Wait and Pounce) and **Locators and DXCC…**, the same as in the other views (item 99);
- the **instance name** (the one given with `-r`, for example `nbmodes.exe -r "IC-9700"`) in its color; the color is also the top border of the row and is changed with **View › Instance color…**;
- the **Band** and **Mode** drop-downs, then frequency, UTC time, TX period, audio level and CAT status.

Band Activity takes the full height on the left; on the right stay Rx Frequency, the command card and below it **Multi Answer** (when off: a small card with **Turn on**). The Status, Queues and lists and Receive options cards, the legend and the pills disappear. In WSPR the card column stays. Press Ctrl+Shift+P again to return to the full window.

On screens smaller than 1600×900, **Settings › General › Screen** has the **Small screen** item: slimmer buttons and fields and the MS Shell Dlg 2 font at 8 points. With **Automatic** the program decides at start.

## Status card

The **Status** card shows in a grid: radio and CAT, TX, power and SWR, current activity, last transmission, Doppler, network, audio, RAM and CPU use. If the radio does not answer, if audio is missing for more than 10 seconds or if CAT loses replies, the warning appears here and not in a popup. CAT reconnects by itself and the sound card restarts by itself, one attempt every 5 seconds (never while you transmit): the Radio or Audio row shows the attempt and the time to the next one, the log keeps the first attempts and then one a minute. After a CAT failure transmission stays off until you enable it again; the «Settings» link in the red box opens the Radio tab.

## Clock and period

- The large **UTC clock** also shows the offset from the NTP server (by default `pool.ntp.org`, change it with the right button). Beyond ±0.5 s it turns red.
- The **period bar** is green in your period, grey while receiving and red while transmitting.
- The **TX 15/45** (or 00/30) box tells you in which half of the minute you transmit.

## Frequency: clicks and wheel

On the frequency (QRG) you can:

- **left-click a digit** to lower it and **right-click** to raise it, as in JTDX;
- use the mouse **wheel** without clicking: over a digit it changes that digit, elsewhere it moves by ±1 kHz. The frequency goes to the radio 150 ms after the last step. While transmitting the wheel does nothing.

# Settings

Open them with **File › Settings...** or **F2**. If you open them while receiving, the opening waits for the end of the period: you lose no decodes. On small screens the window stays inside the screen and every page scrolls.

With an NBMODES theme (*View › Theme*) the window takes the style of the rest of the program: pill-shaped tabs, boxes as cards with rounded corners and **OK** in the theme colour. The settings are the same, in the same places. With the «WSJT-X classico» theme the window stays as it was.

> **The wheel on fields.** A number box or a drop-down list changes value with the wheel **only after a click on the field**. Without a click, the wheel scrolls the page: nothing changes by mistake.

## Radio (CAT)

- Choose radio, port and speed as in WSJT-X. For SDR radios there is **TCI** (ExpertSDR, SunSDR and compatibles), with RX and TX audio over TCI without restarting.
- If the SDR program closes TCI (or the network drops), NBMODES retries by itself every 5 s, with no dialogs, and restores audio and frequency when it is back. If the link drops while you transmit, transmission stops and stays stopped until you enable it again.
- **Allow NBMODES to adjust AGC** (Settings › Radio, below the CAT box, TCI only; off by default, proposed by IZ0JNY): NBMODES slowly adjusts the radio's receiver gain (TCI command `agc_gain`) so that the input level stays around 30 dB on the level meter. It corrects only while receiving (periods with TX do not count), with hysteresis (starts beyond ±6 dB, stops within ±3 dB), at most one 3 dB step every two periods and never more than 20 dB away from the value found at start; on an overload peak it steps down anyway. If you turn the knob yourself (or change the gain in ExpertSDR), NBMODES keeps your value and stops adjusting until you turn the option off or close the radio. Turning the option off or closing the radio puts the gain back as it was.
- **CAT search**: if you do not know which settings to use, the automatic search tries port, speed, handshake and RTS. It never transmits. It also starts from the radio error popup.
- **Split**: «Rig» or «Fake It». If ExpertSDR switches split back on by itself, NBMODES switches it off again.
- **Transverter offsets**: in **Settings › Frequencies**, for each band, with separate RX and TX offsets (*Offset TX* column; empty = same as RX).
- If a band is **refused by the radio** (for example 144 MHz on an HF-only rig), a warning appears at once and the frequency stays editable.
- **Isolated CI-V errors** (IC-7300 and similar): Hamlib retries three times before closing the control. Advice: *CI-V Transceive* off and no other program on the same CI-V port.

### Several programs on the same radio

NBMODES offers a **rigctld server** (127.0.0.1:4532) and a **TCI server** (ws://127.0.0.1:41001) for other programs: **Tools › Servers for other programs**. It is better than a port splitter: if NBMODES sees replies meant for another program on its CAT port, it tells you in the Status card («CAT: missing replies»).

### Yaesu FTX-1: MAIN and SUB with two NBMODES

With the Yaesu FTX-1 you can follow two bands at once (MAIN and SUB receivers) with **two NBMODES**, one per receiver. You need the **ftx1_rigwrap** proxy by Takeshi Mishima, JK1VUZ (github.com/takeshi-mishima/ftx1_rigwrap): it is not part of NBMODES; download and start it separately, following its own instructions.

- The proxy talks to the radio through Hamlib `rigctld` (model 1051, the "Enhanced" COM port, usually on port 4534) and offers two ports: one for MAIN (usually 4535) and one for SUB (usually 4536). Check the numbers in the proxy's guide.
- Start two instances with different names: `nbmodes --rig-name=MAIN` and `nbmodes --rig-name=SUB` (each has its own settings, log and folders).
- In each, **Settings › Radio**: rig **Hamlib NET rigctl**, server `127.0.0.1:4535` (MAIN) or `127.0.0.1:4536` (SUB); PTT **CAT**; mode **Data/Pkt**; Split **None** or **Fake It** (never "Rig").
- Only the instance on the radio's operating band transmits; the other one listens. Do not turn on Enable TX in both.
- Audio: each instance uses its own channel; the proxy comes with the `ftx1_audio_swap` tool and its guide explains how to split the channels with Equalizer APO.

## Audio

As in WSJT-X. In addition, the Status card has an input level indicator and reports missing audio. The **Vol RX** and **Vol TX** volumes are in the row of big buttons; the dB value can be typed by hand.

**FlexRadio (SmartSDR DAX).** The DAX devices are ordinary Windows sound cards: you pick them from the same list as the others, with SmartSDR and DAX running. If you have chosen a Flex radio in *Settings › Radio* ("FlexRadio 6xxx" or "FlexRadio SmartSDR Slice A…H"), a **Use DAX** button appears below the list: it sets the "DAX RX" device of your slice (A = 1, B = 2 …) as input and "DAX TX" as output; nothing changes until you press it, and it is saved with **OK**. The DAX channel that SmartSDR assigns to your slice must be the one of the "DAX RX" device, and a DAX device must not be the Windows default. If the program does not find the DAX devices, start them and press **Refresh**. *Not yet tested with a real Flex.*

Next to Vol TX the **Power** slider (0–100 %) appears only if the radio, connected via CAT through Hamlib, lets NBMODES read and change the RF power. When the radio is opened NBMODES reads the power and shows it; it changes it only when you move the slider (one command when the slider stops) and then reads back the value the radio actually took. With radios that do not offer it (or with CAT «None», OmniRig, TCI) the slider stays hidden.

## General: auto-sequence

- **TX watchdog**: minutes of transmission without intervention after which TX stops. The same value is also in the main window.
- **Repeats without answer** and **then CQ**: after how many transmissions of the same message without an answer the auto-sequence gives up (4 by default, 0 = never). With *then CQ* off (default) transmitting stops (Enable TX off, the DX call stays); with *then CQ* on the DX is cleared and the program goes back to CQ. It applies with *Auto Seq* on, not with Multi Answer, Fox/Hound and contests.
- **MS: give up after**: in meteor scatter random QSOs (MSK144, FSK441, JTMS, ISCAT, JT6M), with Auto on, after how many minutes without a ping from the station you are calling the program goes back to CQ (10 by default, 0 = never).
- **Logbook filtering** (under the station data): «Use current callsign» and «Filter logbook starting from date/time». They make sure only the right QSOs count as «worked before».

## Log and LoTW

LoTW users: a callsign counts as a LoTW user if it uploaded less than N days ago **or** after a chosen date. The LoTW mark at the end of the line is switched on in **View › Appearance**.

# Decoding

## FT8 and FT4 in three steps

NBMODES decodes each FT8 period at three moments:

1. **early decodes** at about 11.8 and 13.5 s, to see strong signals at once;
2. **final decode** at about 14.7 s, the one that drives the auto-sequence;
3. **late phase** (*Decode › FT8/FT4 late phase (3rd decode: beta8, MSHV, Decodium)*): during the next period, in a separate process, the same audio is read again by the beta8 decoder, by MSHV and by Decodium. The lines found this way have **(L)** in the annotation column and go through a filter against false decodes (format, ALLCALL7/CALL3, callsigns heard in the last hour).

The late phase is **automatic**: it switches itself off if the final decode arrives late or the PC is at its limit, and switches on again when it is back in time. The `FASE TARDIVA` lines in the log tell what it did. In tests it gave about 4% more lines in FT8.

The single-thread FT8 decoder (the one used without multithreading and by the late phase) skips the third pass when the second one found nothing new: the lines are the same, and the PC works 4 to 13% less.

Late lines can be clicked like the others. If a late line is an answer to you and arrives **within 3 seconds** of the start of the period (1.8 s in FT4), Multi Answer answers at once in this period.

> On Windows 7 Decodium does not start (it needs Qt6): the late phase continues with beta8 and MSHV.

**Lost audio** (as in JTDX): if a few audio blocks of an FT8/FT4 period are missing (up to 6 of 52 in FT8, lost by the sound card, the USB link or a busy PC) the decode starts anyway, with the missing blocks filled with silence, and the status bar says so; with more blocks missing the period is not decoded and the «Audio lost» warning appears. In the log: `Decodifica con N/52 blocchi audio`.

## Slow PCs: candidate list thinning

If decoding does not keep up, NBMODES lightens it in steps (**Decode › PC power**):

1. first it reduces the FT8 candidates to 60%, 40% and 25%, without losing lines;
2. then it lowers sensitivity and cycles, only if still needed.

With **Candidate list thinning (FT8): Automatic** it does everything by itself; you can also fix it or switch it off. The `NBM decode load level` lines in the log tell you which step you are on.

## Drift (from 144 MHz)

On VHF and higher bands, when the DX (or a signal near your RX frequency) is not decoded, NBMODES looks for a **linear drift** up to ±5 Hz/s (adjustable from ±2 to ±6 in **Decode › Largest drift searched**), corrects it and tries again. Lines recovered this way end with **d**. MadModem method by IZ6NNH.

## A-priori (AP) decodes and the a-priori filter

A-priori decodes (marked a1…a9, q1…q3) are the weakest but also the most at risk of error. The **a-priori filter** (**View › A-priori benchmark**):

- holds AP decodes weaker than the threshold (by default −22 dB) and writes them only to ALL.TXT;
- shows them with the **[PSK]** mark when the sender is active on PSK Reporter in the last 5 minutes, or **[RIP]** when the same message comes back in a later period;
- **always shows at once** the messages for you from the station you are in QSO with;
- the same PSK Reporter answer (no extra request) also confirms the a-priori decodes of the **wide band** (before only the repetition) and the weak lines of the **late phase** (≤ −20 dB), always and only as a confirmation: a sender that is missing is never discarded for that. With `--test-mode` the program sends no spots to PSK Reporter.

From 50 MHz up the filter is off by default («Also from 50 MHz up» box). The benchmark window shows statistics and lets you show held lines by hand (**[MAN]** mark, never passed to the auto-sequence) or trust a sender for the session.

## Noise and interference

- **NB2** (FT8, «with and without»): one pass with the noise blanker and one without.
- **AGC −60 dB**: if the radio does not allow changing the AGC via CAT, there is a software RX attenuation adjustable per band.

# Colors, notifications and filters

## Line colors

Colors follow JTDX: **the color always applies to the whole line**.

- The **text** tells the message type: CQ black, messages for you red and bold, lines of your DX with others grey.
- The **background** tells what is new: DXCC, grid, prefix, callsign, also «on the band» or «in the band group».
- **Worked before**: struck through.
- Colors are used only for the lines to work (CQ, 73, who calls you), to avoid a «harlequin» effect.

Priority order and colors are changed in **Settings › Colors**, for all bands or by groups (HF, VHF, UHF, Up).

### Dark theme: grey lines and bold lines

In the dark themes normal text is almost white, so grey and bold stand out more than in the light theme. They are not faults: they tell you what the line is.

- **Grey** (colour «other standard messages», #9eb3a9 by default in the dark theme, changed in Settings › Notifications):
  - **your DX** (the call in the DX field) is in a QSO with another station: his lines turn grey, so you see he is busy and they are not to be clicked;
  - with **«colour every line»** on, every line of QSOs between others (reports, R-xx, RR73) that is not CQ or 73;
  - **uncertain decodes** (a priori with «?»), in the «uncertain» colour.
- **Bold**:
  - messages **for you** (your call first), in the «my call» colour (light green in the dark theme, dark red in the light theme), as in JTDX;
  - lines that bring something **new** (new DXCC, grid, prefix or call): the whole line gets the background colour of the novelty.

CQ and 73 lines have the «CQ» text colour (almost white in the dark theme, black in the light theme) and the background of the novelty, if any.


## Worked by band group

In the Filters card, **«Worked = whole band group»**: a callsign worked on one band of the group (HF 1.8–28 MHz, or from 50 MHz up) counts as worked on all of them. From 50 MHz up a new DXCC or grid on the band still remains to be worked.

## Notifications

**Settings › Notifications** has the four JTDX items: other standard messages, RR73/73, inverted text and background, and the **marks** (red/blue, hide the AP character). **Sound alerts** are off by design.

**Desktop notification for DXCC** (off by default): turn on «Desktop notification: new DXCC (ATNO)» and, if you like, «… DXCC new on the band». When a station of a country never worked in the log, or never worked on the band in use, appears in Band Activity, you get a Windows notification **without sound** and a message in the status bar, with the country status taken from the log: bands worked and whether it is confirmed on LoTW. The line has the «New DXCC» / «New DXCC on band» colour. The same country on the same band is announced once every 10 minutes. Everything comes from the log on the PC: no Club Log, no network.

## Filters

- **Tools › Filters: DXCC, grids, continents…**: continents as pills, DXCC and grids to show or hide, «only new», and the **hide my continent** pill (taken from your callsign, as in JTDX). Filtered lines stay in ALL.TXT; **lines for you always pass**.
- **Message filters** (as in JTDX): hide free text, contest and telemetry messages.
- **Only LoTW stations** and **Hide stations that do not use LoTW**.
- **UDP filters**: only CQs and messages for you go to JTAlert, GridTracker and similar, never uncertain decodes.

# Making a QSO

## Double-click and first message

A **double-click** on a decode prepares the QSO. You can choose to start with **Tx1** (callsigns and locator) or directly with the **report** (Tx2). With a **right-click** on a line you choose «Call with locator (Tx1)» or «Call with report (Tx2)» for that QSO only.

With compound or nonstandard callsigns Tx1 is required. In Fox/Hound the double-click decides; with Multi Answer on, the double-click queues the station.

## Auto-sequence

- It works as in WSJT-X, plus the JTDX rule: if the station you call does not answer and a station you called in the last 2 minutes answers, the auto-sequence **follows it** (`W2` lines in the log). It does not apply under slot-based Multi Answer.
- TX does not start if it is too late: in FT8 within 4.5 s from the start of the period, in FT4 within 1.8 s. Beyond that the truncated message could no longer be decoded.
- **When your RR73 goes out** the QSO is logged at once, without waiting for the other station's 73 and without the confirmation window (like Fox), even with «Prompt me to log QSO» and «Log automatically» off. With 73 or RRR it works as in WSJT-X. Fox, Hound and NCCC Sprint log as before.
- **No double logging**: the same callsign on the same band and mode is logged automatically only once within 10 minutes. The **Log QSO** button always logs.
- **CQ: DXCC+Dist** (CQ response drop-down): when several stations answer your CQ in the same period, the auto-sequence picks first a new DXCC, then a new DXCC on the band, then a callsign not yet worked on the band; on a tie the farthest one. With Multi Answer on it works like *CQ: First* (Multi Answer decides).
- The QSO is logged as in WSJT-X. With Multi Answer the same callsign is not logged twice within 10 minutes.

## Wanted and DXpedition

**Accessories › FT8/FT4 › Wanted (W&P) and DXpedition lists…**: callsigns, prefixes (with `*`), DXCC entities and locators. Matching lines get their color. When you log a QSO with a wanted station, it is removed from the list by itself.

With the **Call a Wanted station automatically when it calls CQ** box (off at first) NBMODES answers a wanted station's CQ by itself, like JTDX autocall: FT8/FT4 only, only with **Enable Tx** already on (it never turns it on), no QSO in progress, Hunt W&P+ and Multi Answer off. Directed CQs (CQ DX, CQ NA…) are respected; a station already worked on the band is not called. If it does not answer (or answers someone else) it is dropped, NBMODES goes back to CQ and does not call it again for 10 minutes.
**Automatic Hound** (**Mode** menu, on by default): in normal FT8, when a DXpedition Fox is decoded (compound «RR73;» messages in two periods), NBMODES switches to Hound without changing the radio frequency and puts the Rx frequency on the Fox; TX stays off (double-click the Fox to call it). While you are in Hound, the **Queues and lists** box (in the compact view, below the clock) shows the estimated **Fox queue**: who called it in the last minute, your place, QSOs per minute and the wait. When the QSO is over (RR73 from the Fox) or the Fox is not heard for 5 minutes it goes back to normal FT8 by itself, with the previous Tx/Rx frequencies. It does not switch while you are working another station or have TX enabled; if you leave Hound by hand it does not try again for 30 minutes. It does not start without your callsign in the Settings. SuperFox cannot be decoded in normal FT8: for it, turn Hound on by hand.

# Multi Answer

**Multi Answer** (from LZ2HV's MSHV) answers several stations: one after the other, or together in **simultaneous slots** like the WSJT-X Fox. Switch it on with **Accessories › FT8/FT4 › Multi Answer**; options are in **Multi Answer options…**.

## The queue

Stations calling you enter a queue, ordered like this:

1. stations with **«Answer now»** (right-click on a line);
2. stations **half-way through a QSO** (they already sent you R+report or RRR);
3. then according to your choice: novelties (DXCC, grid), the farthest, the strongest or arrival order.

Stations already worked are skipped. Double-click on a line = queue it; Ctrl+click = remove it. If you click a station that was not calling you, the QSO starts from Tx1.

## Simultaneous slots and compound messages

- With several slots, the signals are summed 60 Hz apart, like the Fox. Two stations are answered together with the compound message **SMSG** («C1 RR73; C2 <MY> report»), only with standard callsigns.
- Compound or nonstandard callsigns are sent between **< >** as WSJT-X does.
- With fewer QSOs than slots, a **free slot calls CQ** (as in MSHV).
- Slot and queue marks are visible on the spectrum.

## Limits and unlock

Without unlock, several slots are allowed only on HF more than 4 kHz away from the standard frequencies. On VHF (≥ 50 MHz), near the standard frequencies and with FT8 Activity there is **1 slot**. The **Unlock** box (as in MSHV-IC8TEM) removes these limits: use it with judgement.

## Late phase and Multi Answer

- A call found by the late phase within 3 s, with an empty queue, is answered at once in the same period.
- Slow decodes of past periods **always go to the queue** for the next period.
- Multi Answer stops only with Halt Tx, the watchdog or an error. Every choice is in the log (`MULTI ANSWER` lines).

# Hunt W&P+

> All of Wait and Pounce (W&P button, «CQ:», call lock, Wanted and Hunt W&P+) is in the **[Wait and Pounce manual](manual_wp-en.html)**.

**Hunt W&P+** (from the WSJT-Z forks) looks for interesting stations and calls them by itself. Switch it on with the **Hunt W&P+** button in the QSO card; the ⚙ button opens the options.

- **Priority queue**: Ctrl+double-click on a line (▶ n at the end of the line).
- **Choice of the next one**: new DXCC, grid or band, with SNR, LoTW, continent («outside my continent») or «the farthest»; first those who hear you on PSK Reporter (📶).
- **Pounce**: up to 8 calls to a station, then it moves on; never twice the same station on the band.
- **Auto CQ**, **Auto Answer** (who answers your CQ comes right after the queue), alternation, QSO limit, listening without TX, quick RR73, stop on inactivity.

Hunt and Multi Answer **do not work together**: switching one on switches the other off. FT8 Activity also switches the Hunt off. Every choice is in the log (`CACCIA` lines).

# Wednesday FT8 Activity

For the **ft8activity.it** evening: **Accessories › FT8/FT4 › Wednesday FT8 Activity**.

- When you switch it on, choose the **start time of the evening**: earlier QSOs do not count as worked before. The log is not changed.
- One slot only, no SMSG. The scoreboard counts QSOs, multipliers (4-character grids) and score.
- When it is switched on NBMODES checks **CALL3.TXT** and starts all updates (LoTW, CALL3, missing locators from G7VRD) with a summary.
- **Day and time** (*FT8 Activity options…*): always recommended **Wednesday 17:00–21:00 UTC**, which is also the default; other days and times can be chosen, always in UTC. If it is on at start but today is not the chosen day, it stays off that day and comes back by itself the next time.
- **ADIF extract to send**: at the end time the evening summary appears with the question «Do you want the ADIF extract of the log to send?»; the same question is a checkbox in the program's closing popup. Answering yes you choose where to save it (`FT8Activity_<date>_<call>.adi`) and the file opens. With «Stop FT8 Activity by itself at the end time» the scoreboard stops too.
- **QSO locator**: with the activity on, the logged locator comes from comparing the sources, in this order: decodes, ON4KST chat (if you are connected), PSK Reporter, DM4X cluster. A lower source can only refine the 6-character locator within the same square. The comparison is in the detailed log («FT8 Activity, locatore» lines).

# Meteor scatter

## MSK144

- **T/R period per band**: 30 s on 2 m, 15 s on 6 and 4 m (adjustable). **Sh** short messages are off by default. **F Tol** is at maximum by default (500 Hz).
- **All pings**: every ping with its own SNR, as in MSHV.
- **MSK144 decoders** (*Decode › MSK144 decoders*): **Automatic** (the default) always uses WSJT-X and MSHV together, on slow PCs too (the «Decoder MSK144» line in the log only says whether the PC is judged slow); you can also choose WSJT-X + MSHV, WSJT-X only or MSHV only. With both, lines are marked **(W)**, **(M)** or **(WM)** if both find them. MSHV dB values are converted to the WSJT-X scale.
- **WAV files**: with «Save decoded», one short WAV per decoded ping (0.5 s before and 1.5 s after), not the whole period.
- **ZAP and NB2**: they remove steady carriers and short impulses without touching pings.
- In MS modes the **AGC must be off**: NBMODES asks with a popup and switches it off via CAT when it can.
- **RX in one period only** (MSK144 and FSK441, next to «TX 1st/odd» in every view): **RX: both periods** (the default), **1st (odd) only** or **2nd (even) only**. Useful in crowded areas, against strong unwanted stations. In the excluded period nothing is decoded (real time, automatic pings, MSHV end of period) and nothing reaches Band activity; the MS display shows it greyed out with «RX excluded», and a **click** on the display decodes it anyway. With **Enable Tx** on the choice does not apply: the sequence decides and the other station's period is always received. The choice is saved per mode and, when active, the control is amber. In the log: «RX periodo escluso … saltato».

## MS display

In meteor scatter modes the **MS display** opens (instead of the WSJT-X Fast Graph):

- zoom on the ping and the whole period with waterfall and power curve;
- red lines on decodes and a **list of all the pings of the period**, also those not decoded (grey line with «—»): **double-click** on an undecoded ping = decode it, right-click = narrow or double window;
- under the list the **session statistics**: periods with pings, pings found and decoded (%), lines, average and longest duration, best signal;
- **left-click** on a ping = narrow decode, **right-click** = wider decode, always at maximum depth;
- **Auto (neural network)** box: a small network recognises meteors, aircraft, sparks and carriers and chooses by itself the zones to decode again, with a fraction of the CPU.

## FSK441, JTMS, ISCAT, JT6M, FSK315 and MSKMS

These modes use the **MSHV decoders and generators** inside NBMODES, in receive and transmit. The mode is chosen in the MS display. Lines go to Band Activity and ALL.TXT with the mode name. The MSHV decoder already shows all pings.

**Second FSK441 decoder (N)**, optional and off by default: the **2nd decoder (N)** check box in the FSK441 row of the MS display, or **Settings › General › Second FSK441 decoder (N), optional** (both boxes are the same setting). It runs after MSHV on the same audio, looks for pings on the 4 tones only and discards clicks; lines only it finds come out with **(N)** in the annotation column, lines MSHV already gave are not repeated. (N) lines are shown and logged, but they do not advance the auto-sequence and do not count as the DX heard. CPU: about 20 ms per 30 s period on a recent PC. In the verbose log: «FSK441-N periodo …: righe MSHV x, righe N y (nuove z, doppioni w)».

**No clicks** (FSK441 row of the MS display, on by default): wideband clicks shorter than about 25 ms and without the 4 FSK441 tones are discarded before decoding, in MSHV and in N. In the verbose log: «IMPULSO SCARTATO».

## Hot spots

On MS mode lines the **hot spot angles** A and B appear (direct azimuth ± δ, AMS table), as in MSHV.

# EME

> **Q65 and JT65 are off by default** (since 1.9.0): they have not been tested on the air with NBMODES yet. Their entries are visible, greyed out with a padlock; a click opens a window that explains why and offers **Enable anyway (experimental)**. The choice is saved and can be undone or redone in *Settings › General › Modes not yet tested on the air*. If the saved mode is locked at startup, NBMODES starts in FT8. On-air tests are welcome: write to ic8tem@gmail.com or support the project on [Ko-fi](https://ko-fi.com/ic8tem).

- **Q65 Pile-up** (*Decode › Q65 Pile-up (EME DXpedition)*): list of callers in the Q65 card, click = call, # = copied you, multiple FTOL.
- **EME window…** (*Accessories › EME*): table of VHF+ spots with Moon azimuth and elevation for you and the DX, Dgrd and the ✓ mark when the Moon is visible to both. Double-click = DX call.
- **Open EME chat (emechat.com)**: it opens in the external browser (Edge). If Edge or WebView2 have problems, use **Repair Edge / WebView2…**.
- **EME noise temperatures…**: the receiver noise temperature per band, used in the Dgrd calculation.

# VHF: tropo, aircraft, chat and rotator

## Aircraft scatter

**Accessories › Aircraft scatter**: from 144 MHz up, with the DX locator, NBMODES reads aircraft positions (airplanes.live, OpenSky as backup) and warns you when an aircraft crosses the common volume. The popup shows aircraft, altitude (FL and metres), start and duration of the window and the Doppler. The options exclude aircraft below your horizon and those with too high an arrival angle; you can send the windows to the DX via KST.

## KST chat

**Accessories › Chat & Cluster › KST chat…**: ON4KST client in three panes (messages, stations, typing), with distance and azimuth of each station, an aircraft dot (purple = now, red = within 3 minutes) and a green square if the station is confirmed on PSK Reporter. The password stays only in the Windows keychain. On 160/80 m it uses the Low Band room.

## DX cluster

**Accessories › Chat & Cluster › DX cluster…**: window with band and mode filters; click = QSY and DX call, double-click = call. From the right-click on a decode you can send a spot to the cluster or to DXSummit (always with confirmation).

**DM4X cluster** (dm4x.ddns.net:8500, PSK Reporter spots): it connects by itself when the PSK Reporter underline is on, with your call and «-7». Whoever spots you is underlined in yellow at once, for 30 minutes; the 6-character locator declared by the spotter corrects CALL3.TXT. Connection awaited up to 60 s, new attempts from 60 s up.

## Who hears me and tropo/Es alert

- **Accessories › Windows › Who hears me (PSK Reporter)…**: country, stations, distance, SNR and azimuth of the last half hour.
- **Tropo/Es alert**: if your decodes show distances beyond 800 km on 2 m or beyond 1500 km on 6 m, NBMODES warns you with direction and stations. It uses only your decodes, no network.

## Rotator

**Tools › Rotator (rotctld)…**: with Hamlib's rotctld server, a double-click on a decode turns the antenna towards the DX; a warning tells you when the DX is outside the lobe. For aircraft scatter there is also PstRotator via UDP (port 12040).

**Status file for rotator programs (YA-ROT and similar)**: NBMODES writes `nbmodes_status.txt` and, identical, `wsjtx_status.txt` in the instance's temporary folder: `%TEMP%\NBMODES-IC8TEM` (e.g. `C:\Users\<user>\AppData\Local\Temp\NBMODES-IC8TEM`; with several instances, started with `--rig-name=<name>`, `%TEMP%\NBMODES-IC8TEM - <name>`). It is not the folder of **File › Open log directory**; the folder is deleted when the program closes. One line, fields separated by `;`, like MSHV's `mshv_status.txt`: RX frequency in MHz with a dot; mode; DX call; report; TX mode; DX locator (`n/a` when missing), e.g. `144.174;FT8;IK0ABC;-15;FT8;JN61`. The file is updated as soon as the frequency, mode, report, DX call or DX locator change, and it is replaced in one go: a reader never finds it half written.

# Satellites and crossband

**Tools › Crossband RX/TX (satellites, split)...** is for receiving and transmitting on different bands:

- **QO-100** (FT8/FT4, non-inverting);
- **RS-44** (inverting: the uplink goes in LSB);
- **160 m Asia** (split 1840/1908 kHz);
- a **custom pair**.

How it works:

1. You need **Split Operation «Rig» or «Fake It»**: RX and TX go to the radio separately.
2. The oscillators of transverters, upconverters or LNBs go in **Settings › Frequencies**: RX offset on the downlink band, TX offset on the uplink band.
3. The pair is active only when the RX dial is near its frequency. Under the frequency «⇄ TX … MHz» appears (orange if TX would be refused).
4. **Transmission is never automatic** and is refused if the radio is not on the computed TX frequency or the uplink is outside the transponder.
5. The QSO is logged as LoTW wants it: uplink in FREQ/BAND, downlink in FREQ_RX/BAND_RX, PROP_MODE SAT and SAT_NAME.

The **RX correction** compensates the drift of the QO-100 LNB: adjust it until the beacon falls where it should.

# SDR and wideband listening

## SDR sources

**File › SDR receive source…** connects an SDR instead of (or beside) the radio audio:

- **SDRplay** (RSP1 and family) with the SDRplay API installed separately;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** for HDSDR, including the IC-7610 I/Q output with the Icom DLL;
- **RTL-SDR via network (rtl_tcp)**: address and options in the «File or DLL» field, for example `192.168.1.20:1234 gain=30 ppm=-2`; empty = 127.0.0.1:1234;
- **SDRangel** via REST API.

SDRs that NBMODES does not control directly are controlled with SDRangel.

### NB-smart (noise blanker on the I/Q)

With an SDR, NBMODES can remove **impulse noise** (engine ignition, static crashes, electric fences) before the audio is derived, in the manner of the Linrad blanker (SM5BSZ): on the wideband I/Q stream a pulse lasts only a few samples and stands far above the noise floor, while after the narrow filter it would already be smeared over the signal.

- The program estimates the **floor** (noise plus the signals inside the SDR bandwidth) and treats as a pulse only a **short** stretch (up to 1 ms) that exceeds it by at least **14 dB**.
- The hit stretch is **not zeroed** but replaced with a ramp between the good sample before and the one after, so no new «clicks» are created.
- A strong signal that switches on (a nearby FT8, a carrier, CW) lasts more than 1 ms and is **left untouched**; without pulses the audio is unchanged.
- It is **off by default**: switch it on with the **Noise blanker › NB-smart** box in **File › SDR receive source…**. The log shows the pulses removed every minute.

### Dual listening

From the same I/Q stream NBMODES can listen to **two frequencies together** (for example MSK144 on 144.360 and FSK441 on 144.370), with two decoders and two MS displays. There is still only one transmission, from the radio.

## HF wideband listening

**Tools › HF wide listening (SDR)…** decodes many channels together to find where DXpeditions are working:

- type the frequencies separated by commas, also with the mode (`14.074, 14.080 FT4, 14.090 FT8+FT4`), or use **Fill** for one channel every 2.8 kHz over the whole digital segment;
- modes can be FT8, FT4, FT2 or mixed (FT8+FT4, FT8+FT4+FT2);
- the **DX heard** tab highlights new DXCCs; spots to the cluster or DXSummit always ask for confirmation; PSK Reporter is optional and off;
- a small neural network looks at the spectrum of each channel and gives priority to those with a signal.

**How many channels?** On an old PC (2 cores, 4 GB): at most about **8 FT8 or FT4 channels, or 4 FT2, or 4 FT8+FT4**. On a recent PC: up to 20 FT8 or FT4 channels. If the PC cannot keep up, the status line says «N periods skipped».

# Log and network services

- **ADIF log**: as in WSJT-X. «Worked before» is read directly from the ADIF log.
- **QRZ Logbook and Club Log**: *File › Log › Log upload (QRZ, Club Log)*. At the end of the QSO it is uploaded; credentials stay in the keychain; if an upload fails it stays in a queue.
- **Options from JTDX** (off by default): distance in the QSO comment, double-click that copies the callsign, DX Call and Grid empty on exit.
- **FT8 band schedule**: a 24-hour UTC table with the band for each hour; the change never happens during TX or a QSO.
- **CALL3.TXT and LoTW**: *File › Lists and databases* updates CALL3.TXT and the LoTW list, also every day, and fills in missing locators from G7VRD. The CALL3.TXT installed with the program already contains the fixed locators from IC8TEM's logs (`// [NBMODES-FISSI]` block), vhf.csv and the JTDX call3; at the first start of a new version your CALL3.TXT is rewritten once (the previous one stays in CALL3.bak). Your manual entries stay above everything.
- **Changed locators**: when a station transmits a locator different from CALL3 for at least 3 periods in 2 different minutes, NBMODES updates it. A small network learns from real outcomes and can only become stricter.

# Checking tools

## Detailed log

Every test version writes the detailed log `NBMODES-verbose.log` in the data folder (`%LOCALAPPDATA%\NBMODES-IC8TEM`), with times in **UTC**. It contains the PC characteristics, every decode, every auto-sequence, Multi Answer, Hunt and late-phase choice, every option changed (before → after) and resource measurements. It is the first thing to send when something goes wrong.

## Report a problem

**Help › Report a problem…** prepares a zip with the detailed log, ALL.TXT and screenshots, to send to IC8TEM.

## Resources

**Help › Resources (RAM and CPU)…** shows RAM and CPU of each process as a percentage of the PC. Above 30% (60 s average) a warning starts. The same measurements are in the log (`RISORSE` lines) every 5 minutes.

## Automatic updates

**Help › Automatic updates…**: NBMODES checks GitHub every 30 minutes (after a network error it retries after one hour) and downloads the new version silently. It installs itself only when the station is idle: no TX, Enable Tx off and no window open for at least 2 minutes. Then NBMODES restarts with the same radio.

## FT8 decoder benchmark

**View › FT8 decoder benchmark…** shows, for each FT8 period, where each decode came from:

| Column | Meaning |
|---|---|
| UTC date and time, band, MHz, mode | the period |
| Decoder | *beta8* (single-thread decoder) or *multithread* |
| Total | all lines of the period |
| b8 pass 1, 2, 3 and b8 total | the three passes of the WSJT-X 3.3.0-beta8 FT8 decoder |
| SD | the SD decoder of the multithread decoder |
| superldpc | Decodium's LDPC, when BP and OSD are not enough |
| BP+OSD | the normal LDPC of the multithread decoder |
| FT8S | the FT8S decoder of the multithread decoder |
| Other | drift recovery, NB2, a7, a8 |

The beta8 passes exist only with the single-thread decoder; SD, superldpc, BP+OSD and FT8S only with the multithread one. Totals are at the bottom of the window. The same data go to the file **NBMODES-decoder-benchmark.csv** (next to ALL.TXT, it opens with Excel or LibreOffice) and to the detailed log (`BENCHMARK DECODER` lines). Late-phase decodes are not counted here: they have their own `FASE TARDIVA` lines.

## JTDX in parallel

**Tools › Tests and comparisons › JTDX in parallel (comparison)**: opens JTDX without CAT or PTT on the same audio and compares decodes period by period. On closing everything goes back as before.

# Common problems

| Symptom | What to check |
|---|---|
| No decodes | Status card: is there audio? Red clock? (NTP offset above 0.5 s) |
| Late decodes, lost periods | *Decode › PC power*: leave candidate thinning on Automatic; close other programs; look at the `NBM decode load level` lines |
| «CAT: missing replies» | Another program uses the same CAT port: connect it to the NBMODES rigctld server |
| TX does not start | Watchdog expired? Too late in the period (beyond 4.5 s in FT8)? Crossband active without split? |
| Band refused by the radio | The radio does not have that band: choose another frequency or a transverter |
| AP lines appearing late | It is the a-priori filter: wait for confirmation or lower the threshold in the benchmark |
| Window does not fit the screen | *View › Main window arrangement › Automatic* and, below 1600×900, *Small screen* |
| The program closes or freezes | *Help › Report a problem…* and send the zip |

# Useful shortcuts

| Key | Action |
|---|---|
| F1 | WSJT-X online user guide |
| F2 | Settings |
| F3 | Keyboard shortcuts |
| Esc | Halt TX |
| Alt+F1…F6 | Enable TX and send Tx1…Tx6 |
| Ctrl+Shift+P | Compact view |

The full list is in **Help › Keyboard shortcuts** and **Help › Special mouse commands**.

# Credits

NBMODES-IC8TEM is free software (GPL-3.0) by **IC8TEM**, based on:

- **WSJT-X 3.3.0-beta8** by K1JT, K9AN, G4WJS and the WSJT Development Group (GPLv3); FT8 and FT4 protocols by K9AN, G4WJS and K1JT (QEX, July/August 2020);
- **JTDX** by UA3DJY, ES1JA and the JTDX team (GPLv3): multithreaded FT8 decoder, colors, filters, auto-sequence, translations;
- **MSHV** by LZ2HV (GPLv3, folder `mshv/`): meteor scatter modes, FT8/FT4 decoder of the SDR channels, Multi Answer idea and limits;
- **Decodium 4.0** by IU8LMC (GPLv3): superldpc and third decoder of the late phase;
- **MadModem** by IZ6NNH (GPLv3): drift recovery;
- **WSJT-Z** by SQ9FVE and its forks (GPLv3): ideas of the Hunt W&P+, rewritten;
- **VU2CPL** (mshv-macos-port and jtdx-vu, GPLv3): ideas for the common base;
- **ic7610ftdi** by DF7CB (MIT): IC-7610 I/Q;
- **FSK441-PLUS** by GW4WND and **Club Log Universal Listener** by IK2JUB (MIT): ideas rewritten (items 150 and 152);
- libraries and data: Qt, Hamlib, FFTW, Boost, QCustomPlot, QDarkStyleSheet, Inter fonts, cty.dat (AD1C), CALL3.TXT, G7VRD locators.

Everything else is the work of **IC8TEM** (written with the help of Claude, Anthropic): Multi Answer with simultaneous slots, late phase, Hunt W&P+, views, filters, TCI, themes, SDR reception, FT8 Activity, automatic Hound, call arming and much more. The full file-by-file list, with licences, is in `docs/PROVENIENZA.md` of the source.

Special thanks to the **beta testers**:

- **Pierluigi, IK0NHT**
- **Fabio, IZ7NLJ**
- **Davide, IU2SLB**

and to all the radio amateurs who try the test versions and send their logs.
