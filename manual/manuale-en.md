---
title: "NBMODES-IC8TEM — User manual"
subtitle: "Version 1.19.0 · January 2027"
lang: en
toc-title: "Contents"
---

# What NBMODES is

NBMODES-IC8TEM is a program for the **narrow-band digital modes** used by radio amateurs: FT8, FT4, Q65, MSK144, FSK441, JT65, WSPR and the other WSJT-X modes, plus the MSHV meteor scatter modes. It is free software (GPL licence, version 3), maintained by **IC8TEM**.

NBMODES is based on **WSJT-X 3.3.0-beta8** (K1JT, G4WJS, K9AN and the WSJT Development Group) and keeps all its modes, its decoders and its way of working. If you know WSJT-X you will find the important things at once: Band Activity, Rx Frequency, the Tx1–Tx6 messages, Enable Tx, Monitor, Tune, the auto-sequence. On top of this base it adds functions taken from **JTDX** and **MSHV** (LZ2HV), ideas from other programs, and many functions written especially for HF DX, VHF, meteor scatter and EME.

> **This is not the official WSJT-X.** Report NBMODES problems to IC8TEM (with **Help › Report a problem…**), not to the WSJT-X group. WSJT-X™ is a trademark of the WSJT Development Team: this is why the program is called NBMODES-IC8TEM.

## Who it is for

NBMODES is designed above all for:

- operators who work **FT8 and FT4 on HF** and want to decode more (late phase, several decoders together) and answer more stations (Multi Answer, Hunt W&P+);
- operators on **VHF and UHF**: meteor scatter (MSK144, FSK441 and the other MSHV modes), tropo, aircraft scatter, KST chat, rotator;
- operators who do **EME and satellites** (EME window, Doppler, QO-100);
- owners of an **SDR** who want to listen to several bands at once while the radio transmits;
- owners of an **old PC**: Windows 7, 4 GB of RAM and 2 slow cores are enough. Every choice in the program is weighed on these PCs, not on modern ones.

Example. IZ7NLJ has a 2012 laptop with Windows 7, 4 GB of RAM and two cores. With NBMODES he works FT8 on HF in the evening and MSK144 early in the morning, with the same installation: the program reduces the decoder's work by itself when the PC is busy, and the meteor scatter modes do not need a second program.

## What it offers compared with WSJT-X, JTDX and MSHV

The table says what NBMODES takes from each program (code, or only the idea, rewritten) and what it adds of its own. The item names are those of the English menus.

| From | What you find in NBMODES |
|---|---|
| **WSJT-X 3.3.0-beta8** | all the modes and decoders (FT8, FT4, FST4, Q65, JT65, JT9, JT4, WSPR, MSK144, Echo), Fox/Hound and SuperFox, the usual files and folders (ALL.TXT, wsjtx.log), CAT with Hamlib |
| **JTDX** | decode colours, filters, notifications, auto-sequence rules (ideas rewritten), the **JTDX view** (*View › Main window arrangement › JTDX view*: a layout like JTDX, written for NBMODES), some translations; the multithreaded FT8 decoder had already come from JTDX inside beta8 |
| **MSHV** (LZ2HV) | the meteor scatter modes FSK441, JTMS, ISCAT, JT6M, MSKMS, the **meteor scatter display**, the **Multi Answer** (MSHV idea, rewritten), the **MS macros**, the **MSHV view** (a layout like MSHV, written for NBMODES) |
| **Written for NBMODES** (IC8TEM) | the FT8/FT4 **late phase** (every period read again with other decoders), the **Multi Answer with simultaneous slots** (the same idea as Hristo, LZ2HV, in MSHV), the **Hunt W&P+**, the **call lock** on a callsign (right click on Enable Tx), the **automatic Hound**, the **a-priori filter**, reception from an **SDR** and **wideband listening** on HF, **sub-profiles** per callsign, the **Back to CQ** button, the **compact view** for two NBMODES side by side, automatic updates with confirmation, a detailed log, an automatic acceptance test and a button to report problems |

You also get: KST chat, DX cluster, aircraft scatter, EME window, rotator, tropo and Es opening alerts, the Wednesday FT8 Activity, log upload to Club Log, QRZ, LoTW and Wavelog, and an OQRS extract for one station.

NBMODES installs **next to** WSJT-X, JTDX and MSHV without touching them: folders, settings and logs are separate. On the first start you can import the settings of those programs (**File › Import settings from WSJT-X / JTDX / MSHV…**): their files are only read, never changed.

## Self-adaptation: NBMODES adjusts itself to your PC

**Self-adaptation** means that NBMODES looks at the computer it runs on and adjusts its own work. The same program therefore suits both a 2012 laptop with 4 GB of RAM and a modern PC, and you do not need to know about threads, memory or graphics cards.

It does this at two moments.

**At start-up** it recognises the processor, memory, graphics card and monitor, and chooses:

- the decoder version that suits the processor;
- how many threads the FT8 decoder can use without filling the memory;
- whether the waterfall is drawn by the graphics card or by the processor.

The window that tells you about it appears on the first start and when you change computer or monitor. You can see it again with **Help › Adapt to this computer...**.

**While you operate** it measures how long each decode takes and how much memory is left:

| What happens | What NBMODES does by itself |
|---|---|
| Decoding does not finish in time (FT8, FT4 and Q65) | it lightens it one step at a time |
| The PC has time to spare again | it goes back, one step at a time, to your settings |
| The waterfall drawn by the graphics card keeps taking memory | it lets the processor draw it |
| Free RAM drops below 500 MB (Windows and Linux) | it lightens first the waterfall, then the FT8 decoder, and finally pauses the locator search (G7VRD) |

**You are always in charge.** The choices you make in the Settings come first and adaptation does not change them: it only lightens them for as long as needed. If you want decoding to stay exactly as you chose it, untick **Decode › PC power › Adapt the decoder to the PC's power**. On a slow PC this is not a good idea: the decodes would arrive late.

Self-adaptation does not work miracles: on a PC at its limit, with a crowded band, a few weak signals may be lost. In return the decodes arrive in time to answer. The steps and the messages you see are explained in «Slow PCs: the decoder adapts by itself».

## CPU, GPU and RAM optimizations

NBMODES-IC8TEM is designed for old PCs too: Windows 7, 4 GB of RAM, 2 cores. These are the optimizations measured from 1.9.0 to 1.14.0.

### CPU

| Version | What | Before → after |
|---|---|---|
| 1.9.0 | MSK144 idle with the MS display | 20.8 → 7.9% of one core |
| 1.9.0 | JT6M with real audio | 111 → 9.7% of one core |
| 1.10.0 | Window idle | 1.9 → 1.65% of one core |
| 1.10.0 | Window in FT8 with audio | 8.3 → 8.0% of one core |
| 1.11.0 | Start-up with a CALL3.TXT of 1.3 million lines | 18.4 → 5.2 s of CPU |
| 1.12.0 | Decoder files, rewritten only when they change | −88% of the time |
| 1.12.0 | Decoder timer | −93% per call |
| 1.13.0 | MSHV engine in FT8, same lines found | 55.0 → 38.2 s (−31%) |
| 1.13.0 | New line with a full Band Activity panel | 8.8 → 0.9 ms |
| 1.13.0 | Program start-up | 20.4 → 15.6 s of CPU |
| 1.14.0 | FT8 decoder with 2 threads, same lines found | 4.78 → 1.88 s (−61%) |

### GPU and waterfall

| Version | What | Before → after |
|---|---|---|
| 1.9.0 | Below 6 GB of RAM the processor draws the waterfall | the graphics card is no longer needed |
| 1.11.0 | Graphics card detected at start-up | 0.7-0.9 s → 12-14 ms |
| 1.11.0 | Graphics driver that leaks memory (case study) | the processor takes over the waterfall by itself |
| 1.12.0 | Mouse over a waterfall drawn by the processor | about 1.5 → 0.04 ms (−97%) |
| 1.13.0 | Full redraw of the waterfall | 440-960 → 63 ms |

### RAM

| Version | What | Before → after |
|---|---|---|
| 1.9.0 | MSK144 and JT6M | about −63 MB |
| 1.10.0 | Callsigns of the late decode pass | about −120 MB |
| 1.10.0 | Callsign information with 50,000 QSOs | 26 → less than 1 MB |
| 1.11.0 | Window in FT8 (committed) | 336 → 257 MB |
| 1.11.0 | Lines in the panels on 4 GB PCs | 5000 → 2000 lines |
| 1.13.0 | Decoder waiting (committed) | 139 → 47 MB |
| 1.13.0 | Decoder working in FT8 (committed) | 257 → 163 MB |
| 1.13.0 | Window after the first TX (committed) | 221.7 → 170.4 MB |
| 1.13.0 | CALL3.TXT update, peak | 611 → 187 MB |

**Case study.** Windows PC with a 4-core processor, 8 GB of RAM and Intel UHD Graphics, running FT8. With the waterfall drawn by the graphics card, the driver leaked about 35 MB of memory per period, up to 5.8 GB committed. The same drawing stays stable on a PC with Intel HD 630. Since 1.11.0 NBMODES measures how fast memory grows: if it grows too fast, the processor takes over the waterfall and, in Automatic, NBMODES remembers it for 7 days.

**How to read the table**

- **The rows do not add up.** Each one is a separate test, in different conditions.
- **Committed memory** is what the system reserves for the program. Where the table says "committed", the RAM actually in use stayed almost the same.
- **Test PC.** Measured on an Intel i7-7700, often limited to 2 cores and busy with other work: the ratio between before and after matters, not the number itself. They have not yet been repeated on a real Windows 7 PC with 4 GB.
- **One extra cost.** Since 1.11.0 decoding goes up to 4000 Hz, with about 11% more CPU in FT8. If the PC cannot keep up, NBMODES goes back to 3000 Hz by itself.

## Where the code comes from (who did what)

NBMODES is built on the work of many radio amateurs. IC8TEM studied and compiled the source code of the programs below; from some of them he took code, from others only ideas, rewritten from scratch. The table is a summary. For each digital mode (who designed the protocol, the error-correcting code and the decoder) and for the full list with the licences, see the **Code provenance: who did what** chapter (at the end of the manual), the **Credits** chapter, the **Help › About NBMODES-IC8TEM** window and the `docs/PROVENIENZA.md` file in the source.

| Program studied | Authors | What is in NBMODES | How |
|---|---|---|---|
| WSJT-X 3.3.0-beta8 | Joe Taylor K1JT, Bill Somerville G4WJS, Steve Franke K9AN and the WSJT Development Group | the whole starting program: interface, decoders and encoders; FT8 and FT4 protocols by K9AN, G4WJS and K1JT (QEX, July/August 2020) | code (base) |
| JTDX | UA3DJY, ES1JA and the JTDX team | multithreaded FT8 decoder (already in beta8), translations; colours, filters, notifications and auto-sequence rewritten | code and ideas |
| MSHV 2.76.7 (through MSHV-IC8TEM, by IC8TEM) | Hrisimir Hristov LZ2HV | decoders of the meteor scatter modes (also PI4 and FT2), FT8/FT4 decoders of the SDR channels, MS display; idea and limits of the Multi Answer | code (`mshv/` folder) and ideas |
| Decodium 4.0 Core Shannon | Martino Merola IU8LMC and Salvatore Raccampo 9H1SR | ideas for the interface and the way of working (up to 1.13.0 also the superldpc decoder and one source of the late phase) | ideas only |
| MadModem | Lucian-Ioan Papadopol IZ6NNH | FT8/FT4 drift recovery (from 144 MHz) | code ported to C++ |
| WSJT-Z and its forks; F5UKW | SQ9FVE and contributors; F5UKW | ideas for the Hunt W&P+ and Callsign info | ideas rewritten |
| mshv-macos-port and jtdx-vu | Manoj Kumar R VU2CPL | the TCI connection taken up again and other basic ideas | ideas rewritten; two small macOS files in the `mshv/` folder probably come from mshv-macos-port (to be confirmed) |
| JTSkimmer | Alex Shovkoplyas VE3NEA | ideas for the SDR and wideband listening in 1.10.0 (pause during TX, ppm correction, cluster/UDP outputs, I/Q output) | ideas only, no line copied |
| others | DF7CB (ic7610ftdi), SM5BSZ (Linrad), NR0V (WDSP), DL2FW (UHSDR), GW4WND (FSK441-PLUS), IK2JUB (Club Log Universal Listener), wfview and kappanhang, YL3JG (ft8_lib) | IC-7610 I/Q, noise blanker, Icom LAN, ideas for FSK441 and Club Log | code (MSK144 blanker ported from UHSDR) or ideas only, see **Code provenance: who did what** |

Everything else is IC8TEM's work, written since 26 November 2026, mostly with the help of Claude (Anthropic). In the source the new parts are marked `NBMODES-IC8TEM` or `IC8TEM`.

## System requirements

### Operating system

| System | Package | Notes |
|---|---|---|
| Windows 7 SP1, 8.1, 10, 11 (64-bit) | `…-win64.exe` installer | this is the most tested package. On Windows 7 and 8.1 the Universal C Runtime is needed (Windows Update KB2999226, or «Visual C++ Redistributable 2015-2022 x64»): if it is missing, the installer tells you before installing |
| 32-bit Windows | 32-bit installer | since 1.9.0, not yet well tested |
| macOS (Apple Silicon and Intel) | macOS package | since 1.9.0, not yet tested |
| Linux | deb, AppImage, Arch packages | since 1.9.0, not yet tested |

### Computer

- **Processor**: 2 cores are enough, even slow ones. With 4 cores or more the multithreaded FT8 decoder works better.
- **Memory**: 4 GB of RAM is enough. Heavy functions (for example the callsign database of the MS modes) are loaded only when needed and freed when no longer needed.
- **Screen**: 1024×768 or more. Below 1600×900 the program uses the small-screen layout by itself; with 1920×1080 you can keep two NBMODES side by side with the compact view.
- **Clock**: keep it accurate (within ±0.5 s), as for all digital modes. NBMODES checks it and warns you (chapter **The main window**).

### Radio and connections

- A radio with **CAT** (serial or USB port, Hamlib, native Icom/Kenwood/Yaesu CAT, TCI, Icom LAN), or without CAT, with PTT only or with VOX.
- A **sound card** (or the one inside the radio), or audio over TCI or over the Icom network.
- Alternatively, for receive only: an **SDR** (SDRplay, IC-7610 I/Q port, TCI I/Q, 32-bit or 64-bit ExtIO DLL, rtl_tcp, KiwiSDR and SpyServer over the network, I/Q WAV file). Transmission always stays on the radio.
- **Internet** is not required: it is used for the NTP clock, PSK Reporter, cluster, chat, updates and log upload.

### Tips for old PCs

If your PC is like the one in the example (Windows 7, 4 GB, 2 cores):

1. On the first start (and every time the computer or the monitor changes) a window appears where NBMODES says what it found (processor, memory, video card, monitor) and how it adjusted itself: for example how many threads the multithreaded FT8 decoder uses so as not to use too much memory. You can see it again whenever you want with **Help › Adapt to this computer...**. Your choices in the Settings always come first.
2. Leave **Decode › PC power › Adapt the decoder to the PC's power** on (on by default): it measures how long each decode takes and, if the PC does not finish in time, it lowers sensitivity, cycles or depth by itself; it raises them again when there is time to spare.
3. Leave **View › Text with FreeType (less CPU, after restart)** ticked (Windows only, on by default since 1.10.0): it draws the characters with much less CPU.
4. The FT4 **Sensitive engine** is no longer a choice: since 1.19 it is always on and costs very little.
5. Look at **Help › Resources (RAM and CPU)…** now and then: it shows how much memory and processor NBMODES uses.
6. Close other heavy programs (a browser with many tabs) while you are on the air.

Common mistake: turning on all the decoders «to decode more». On a slow PC the next period arrives before the decoder has finished, and you lose decodes instead of gaining them. The program notices and reduces the work by itself, but it is better to start from the default settings.

## The manual inside the program

This manual also opens inside NBMODES, without internet, in a window that **does not block the program**: you can keep
it open next to the main window and carry on using NBMODES (change band, watch the decodes…) while you read.

1. Press **F1**, or choose **☰ › NBMODES manual…** (at the bottom of the menu; it is also in **☰ › Help**). In JTTY and with the
   alternate F1-F6 keys F1 does something else: use the menu. The WSJT-X entries of the Help menu stay where they are.
2. The **NBMODES manual** window opens, with the cursor already in the search line. At the top there are: **Back**, the
   **Search the manual (Ctrl+F)…** line, the **▲** and **▼** arrows and **Open PDF**. Below, the document pills
   (**Manual** and **Wait and Pounce**), the contents on the left and the text on the right.
3. **Searching.** Type one or more words, in any order (for example «clock correction»). While you type, the list of
   results opens under the line: for each one, in grey where it is (document › chapter), the title of the section and a
   piece of text with the words you searched in bold.
   - **Enter** opens the first result; the **up and down arrows** choose; **Esc** closes the list (a second Esc closes the
     window). A click on a result opens it too.
   - The text opens at the right section and the words you searched stay **highlighted in yellow**.
   - Capital letters and accents do not matter; «trap» and «traps» find each other; the beginning of a word of at least
     4 letters is enough. The sections that have **all** the words come first, and words in the title count more.
   - **Phrases, keys and frequencies.** «Alt+C», «14.074» or a line copied from the PDF: the sections that have them written
     that way come first. Dots, commas, hyphens and apostrophes do not count.
   - Common synonyms: «SWR» also finds «ROS», «waterfall» also «cascata», «callsign» also «nominativo», and so on.
   - If you find nothing, try fewer words or a different word: the window says «Nothing found».
4. **Menu entries.** At the top of the results you also see the menu entries that contain the words, with their path (for
   example «☰ › View › …»). A click does **not run** the entry: under the text you read «Where it is: ☰ › …», so you
   know where to find it.
5. **▲ and ▼** look for the words typed in the line inside the open page, one occurrence at a time, even without pressing
   Enter.
6. The links in the contents take you to the chapter; **Back** returns to where you were. A click on the text closes the
   list of results.
7. **Open PDF** opens the manual you are reading (the Wait and Pounce one too) in your PDF reader, to print it.
8. **Esc** closes the list of results and, when there is none, the window.

The search runs on your computer, without a network: the index is prepared in the first moment after opening, without
stopping the window, and if you type right away «Preparing the search index…» appears for a moment.

The manual exists in 21 languages. If your language has no manual, the English one opens.

> **Dedicated Wait and Pounce manual.** The W&P button, the «CQ:» choice, the call lock with the right click on Enable Tx, Wanted and the Hunt W&P+ are explained step by step, with examples and frequently asked questions, in the **[Wait and Pounce manual](manual_wp-en.html)** (in the source: `manual/manuale-wp-en.md` and `manual/NBMODES-manuale-wp-en.pdf`). Inside the program you reach it from the link above; with the **Back** button you return to this manual. Those topics are not repeated here.

## Language and command names

In this manual commands are written as they appear in English: *Menu › Submenu › Item*. Example: **File › Log › Log…** means: open the File menu, then the Log submenu, then click the «Log…» item.

- **Since 1.11.0 there is a single menu, ☰, in every view.** In the normal and JTDX views the bar at the top has only **☰ Menu** (the words File, View, Decode… are no longer there); in the compact and MSHV views it is the **☰** button of the top strip. **Ctrl+Shift+M** opens it in every view. Inside you find, at the top, **Automation** (Multi Answer, Hunt W&P+, Wait and Pounce, answer to CQs, DXpedition Fox/Hound, Locators and DXCC) and then, as before, **File**, **View**, **Decode**, **Accessories**, **Tools**, **Profiles** and **Help**. When the manual writes **File › Log › Log…** it means **☰ › File › Log › Log…**. The keyboard shortcuts stay the same. From the version after 1.12.0 only a few Alt+letters of the menus change: if the same letter belongs to a command, the command wins, and Alt+H always halts the TX (tables in **Useful shortcuts**).
- If you stop the mouse on a menu item a **tooltip** appears: it says what the item does, whether it makes you transmit and why it is grey. You turn them off with **☰ › View › Menu tooltips** (on by default).
- The language is chosen in **Settings › General**, «Display» box, **Language (requires restart):** field, or at start-up with `--language <code>` (for example `nbmodes.exe --language it`), which takes precedence. There are 38 translation files (English has two, American and British); Arabic, Hebrew and Urdu are read from right to left. The standard buttons (OK, Cancel, Yes, No) are translated in every language (since 1.14 also in Swedish, Estonian, Norwegian, Romanian, Greek, Lithuanian, Hindi, Indonesian, Icelandic, Thai, Urdu and Slovenian).
- If you use another language the names change, but the position of the commands stays the same.
- In the 15 languages added last (Arabic, Czech, Greek, Hebrew, Hindi, Indonesian, Icelandic, Korean, Lithuanian, Norwegian, Dutch, Romanian, Slovak, Thai, Urdu) the original WSJT-X texts are also translated since 1.10.0; some new NBMODES windows stay in English, and the manual is the English one.
- Since 1.14 there is also **Slovenian**, for the whole program. It is a machine translation not yet checked by a Slovenian amateur: if you find a wrong term, write to IC8TEM. The manual is the English one.


## How to read the «What is new» chapters

The chapters that follow tell what changed version by version, from the newest to the oldest. For each new feature there is a short explanation and a reference to the chapter where the function is described in full. If you are using NBMODES for the first time you can skip them and go to **Installation and first start**. The numbers in brackets («item 350») are those of IC8TEM's work list: they are useful when you report a problem.

# New in 1.19.0

## Decoding

- **MSK144:** the MSHV decoder now works in MSK144 too, next to the WSJT-X one. Also new: help from the two known callsigns («a2» mark), a search for the weak signal under the strong one, and deeper error correction. Everything adds to what was decoded before.
- **FSK441:** a complete «(N)» line with the two right callsigns moves the QSO forward. Lines with nothing recognisable are grey. **Unread: N** keeps the last 20 pings that were not read: one click tries again.
- **FT8, more weak signals:** more passes in the late phase, the heavier ones only on fast PCs. Borderline signals are grey with «?»: they start no automatic reply and do not go to PSK Reporter.
- **FT8, dB like WSJT-X:** the reports sent to strong stations are higher than before.
- **FT4:** one more pass for weak signals, and less work for the PC. The sensitive engine is always on and there is nothing to choose.
- **QO-100 and satellites:** with **Drift recovery** on, FT8 signals that slide in frequency are recovered from 144 MHz up. Off by default, fast PCs only.
- **Q65:** you can see how many periods are averaged. In EME a warning comes 10, 3 and 1 minutes before the end of the common Moon window.
- **How safe a line is:** rest the mouse on an FT8 or FT4 line and the tooltip says «sure», «good» or «borderline».

## Transmit safety

- **PTT guard** (Windows): a small separate program releases the PTT if NBMODES crashes or is closed by force.
- **TX without the operator:** it stops after the minutes you choose. Off by default, in Settings › General.
- **Decoder that does not restart:** NBMODES stays open, stops TX and tries again after 5, 15 and 60 seconds. In MSK144 you can go on transmitting.
- **Multi Answer** is always off when NBMODES starts.
- **Closing during a QSO:** you can choose **Close at end of QSO**.
- **Hound:** the minutes of calling are set in the Settings.

## Windows

- **Menu always in sight** (IK0NHT, Pierluigi): the box that hid it is gone.
- **Worked stations struck through in every message** (IZ8EDJ, Oreste), not only in CQ and 73.
- **«Is calling you» warning** (IZ0BTV, Simone): with «CQ: None» it stays on screen while somebody is calling you. If there are several warnings they take turns.
- **Two high contrast themes**, black and white, and dark themes that are easier to read.
- **Ctrl and the mouse wheel** change the size of the decodes. Alternate row shading is in the View menu.
- **Dual listening** (IK0NHT): «[S]» marks the lines heard only by the SDR. Wide band listening also covers 160 and 80 metres.

## Log, network and files

- **eQSL, QRZ and Club Log:** without a network the QSOs wait and go out by themselves. **Not sent**, in the Log window, says which ones are missing and why. After a correction NBMODES asks whether to send the QSO again.
- **eQSL password** in the system keychain, no longer in clear text. If you go back to an older version you must type it again.
- **US states by band:** a table of worked and confirmed states, in the menu of the Log window.
- **JTAlert and GridTracker** also receive the lines hidden by the filters. Another program can no longer close NBMODES.
- **KiwiSDR:** what it hears no longer goes to PSK Reporter or LiveCQ.
- **Saved WAV files:** 5 GB at most, or the size you choose. The first time a warning comes three days before anything is deleted.
- **Last 10 minutes of audio** to decode again. Off by default.
- **Damaged settings:** NBMODES puts back the copy of a previous day by itself and tells you.
- **WSJT-X configurations** can be imported as full profiles.

## Lighter

- The MSHV engines reserve 71-78 MB less memory, and the log is written to disk much less often.

These features have been tested on a PC, not yet on the air. If you use them, please tell us how it went.

# New in 1.18.0

## QSOs and decoding

- **Multi Answer, TX that stayed off** (IZ0BTV, Simone): NBMODES now goes back to CQ by itself, also when the other station misses your RR73 and repeats the report. The log says why TX went off. RR73 is sent again at once, also with «CQ:» off.
- **Multi Answer with several slots** (IW0QOX, Andrea): stations that have already closed the QSO get 73, not another RR73.
- **Doubtful locator:** in FT8 and FT4 a «⚠» mark shows a locator far from the country of the callsign. The line stays, but it does not count as a new grid.
- **Callsign and locator without CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» is no longer shown as Japan; the country is that of the callsign.
- **Double click on the 73 of a compound call** (IZ7NLJ): on a line like «IU5SEY/7 \<E21EIC\> 73» E21EIC is now called. Before, the previous DX was kept and received the 73.
- **MSK144:** one more attempt on pings where the phase of the signal moves. It adds to the previous decoder without changing it.
- **FSK441, second decoder (N):** now on by default, and switched on once for those who update. If you turn it off, it stays off.
- **FT8, fewer wrong reports:** those the decoder carried over from the previous period are gone.
- **Hound warning:** a message tells you if Hound or SuperHound is on at the normal FT8 calling frequency.

## Windows

- **Windows that adapt better:** the same size always gives the same look, and buttons shrink instead of leaving the edge.
- **The same commands in every view.** Those of a single mode show only in that mode.
- **QSO and grid counter** for the mode in use.
- **Log window sorted by date and time** (IC8FAX).
- **Colour on every line** (IK3BNO, Emiliano): on by default, and switched on once for those who update.
- **Waterfall with the scale at the top** (IC8AIK, Mario): your choice, in the lines and time button of the Wide Graph.
- **Dark themes:** the «worked before» green is darker and the text is readable.
- **Smaller calls between < >** (IZ7NLJ): a choice in the View menu, off by default. Long lines take less room and the country is easier to read.
- **List of frequencies** (IZ7NLJ): in Settings › General you choose its font and alignment. The Frequencies page has three inner tabs and the Band and Mode filters, and is readable even at 1024x768.
- **JTDX view** (IZ7NLJ): the bar between the two decode windows can be dragged further to the right.

## Radio and SDR

- **Click on the mode** (IK0NHT, Pierluigi): takes the radio back to the data mode if another program left it in LSB or CW.
- **IC-7610 as an SDR** (IK0XBX): a single entry, «IC-7610 (automatic)», finds the right way by itself.
- **KiwiSDR and network SDRs:** paste the address of the web page; recent and favourite receivers are kept.
- **MAP65 and QMAP with more receivers:** RTL-SDR, Airspy, HackRF, SoapySDR and HPSDR, also with two antennas. Linrad works as before. They follow the radio even with the SDR on its IF output.
- **Wide band in tabs** (IK0NHT): HF and 50 MHz, VHF with a transverter, MAP65 and QMAP, each with its own channels.
- **MSKMAP, experimental:** a separate program that decodes MSK144 over the whole width of the SDR. Double-click a station and NBMODES goes there with the callsign filled in; you turn TX on.
- **Profiles** (DK5EW): callsign and locator are already filled in, and a button makes the profile for another radio. **Turn into a profile for one radio…** gives its own radio and audio to a profile that changed only the callsign.

## Network and log

- **LiveCQ by N6NU:** you can send your decodes and read those of others. Off by default.
- **DX cluster** (IC8FAX): choice of font, settings in the same window, automatic spot of every QSO (off by default).
- **LoTW** (DD0VF, Steffen): an end date of your choice, and the options also open from the Filters.
- **QRZ and Club Log** (IU8MHG, Gianni): spaces copied with the key are removed, and the key can be typed again from the menu.
- **Import QSOs from Log4OM and CQRLOG:** frequency, day and time are right. If you had already imported from CQRLOG or another SQLite log, remove those QSOs before importing again, or you will find them twice.
- **More accurate US state:** when a grid square spans several states the CALL3 locator is used, and the state goes into the log too. **Fill in the missing US states…**, in the menu of the Log window, completes the old QSOs: it shows the numbers and asks first.
- **Saved WAV files** also for **1 day** only: File › Save › Keep saved WAV files.

## Lighter

- The hourly save of CALL3.TXT goes from about 3.5 to 0.3 seconds. The command panel is no longer measured again at every start and end of TX. Outside FT8 and FT4 about 50 MB are freed.

These features have been tested on a PC, not yet on the air. If you use them, please tell us how it went.

# What is new in 1.13.0

1.13.0 lets you change station on the fly in FT8, brings back the profiles with radio, audio and all the settings, lets you choose how the Multi Answer logs its QSOs, reads the ADIF of another program for «worked before» and moves the NBMODES settings into the WSJT-X tabs. It also makes NBMODES more robust when the radio or the audio do not answer, fixes Q65, the IC-7610 and the Mac, and gives more room to the decodes. The new options are off by default; the changes you notice at once are the saved WAV files (read below), the window arrangement at 1024×768, **AP history** turned on once for everybody, the automatic choice of the late-phase engines and, with the Filters on, a few more stations shown.

## How to move to 1.13.0 (read this first)

- **If you have 1.11.0 or 1.12.0 for Windows** (64 or 32 bit) the update arrives by itself: NBMODES asks «Install now?», never while transmitting.
- **If the question does not show up** (with these two versions it may come the day after): **☰ › Help › Automatic updates…** › **Check now**.
- **Linux and Mac**: download the new package by hand from the NBMODES-IC8TEM releases page on GitHub.
- **If you skip 1.12.0**, read also «What is new in 1.12.0»: you get its changes too, for example the **Enable AP** box that is turned on once for everybody.

## Saved WAV files are now kept for 7 days

The manual already said 7 days but, because of a fault, WAV files were kept forever if you had never made a choice in the menu (item 514, IW2DNI).

- Cleaning starts **the day after the update**.
- **To keep them all**, choose now **☰ › File › Save › Keep saved WAV files › Forever**, and leave «Remove saved files after 30 days» off (it is off by default). You also find 3, 7, 14 and 30 days there.
- If you had already chosen in that menu, your choice stays.
- Only the files saved by NBMODES are deleted, recognised by their name: any other file in the folder stays where it is.
- As before, with less than 500 MB free on the disk, saved WAV files older than one day are deleted anyway.

See «Saved files and folder cleaning» in the **Checking tools** chapter.

## Settings reorganised

The NBMODES settings that lived in menus, in small windows, in the Extras tab or only in the .ini file now sit in the WSJT-X tabs, next to the settings on the same subject (item 526, IC8TEM):

- **Radio › Rig Data**: ALC and power.
- **Radio › PTT Method**: TX lock between instances.
- **Radio › CAT Control**: **AGC off via CAT in MS modes**.
- **General › Behavior**, with the new box **End of the QSO (FT8, FT4, FT2)**.
- **General › Display**: theme. If your eyesight is poor, or the sun is on the screen, use **High contrast, black**
  (active controls in yellow) or **High contrast, white** (dark blue): disabled controls have a dashed border and the
  text of the decodes is always readable, also with your own colours. Both are also in *View › Appearance › Theme*.
- **Frequencies › TX limits per band**.
- **Reporting**: extra UDP destinations and the servers for other programs.
- **Advanced**: upload to QRZ and Club Log, clock, late-phase engines.
- **Log and LoTW**: TQSL.
- **Audio**: receive level.
- **Extras › Rotator**.
- **Rotator in one place** (item 679, IC8TEM): the rotator entries in the menus and in the Station window open **Settings › Extras › Rotator**, where HOT A and HOT B are too. In **Radio › CAT Control** there is the box **AGC off via CAT in MS modes**, off by default: before, it could be turned on only from the reminder and could not be turned off again.

The **Alert sounds** tab is gone (item 597): it promised sounds that NBMODES never makes. The saved choices stay in the settings file, with no effect.

The menu entries stay where they were: the menu item and the box in the Settings are the same choice. If you press **OK** without changing anything, nothing is written.

See «The tabs at a glance» in the **Settings** chapter.

## Profiles with radio, audio and all the settings

Next to the profiles that change only callsign and locator, the ones that change **everything** are back, like the configurations of WSJT-X (item 650, asked for by Luca IZ5MMT, Maurizio IU1MJS and Carmelo IT9RWB).

- **One menu, two groups**: «Callsign and grid locator» and «Radio, audio and settings». It is the same in the profile pill, in the «▾» button, in the drop-down and in **☰ › Profiles**, in every view.
- **One click changes radio, audio and settings**: the window closes and opens again in a few seconds, with the notice «Changing profile». The decodes on the screen stay. Never during a transmission or a QSO.
- **New, rename, delete…** opens a single window. A new profile is a copy of the one in use.
- **If you already had several configurations** you find them all there, with their names.
- **A desktop shortcut for each profile**, with `--config="NAME"`, also together with `--rig-name`.
- The list of the «Callsign and grid locator» profiles is now a single one for all of them.

See «Full profiles: radio, audio and settings» in the **Installation and first start** chapter.

## Change station on the fly in FT8

- **Your click goes on air at once** (item 555, IU1DOF): double click, Tx1–Tx6 or Enable TX work at any second, without the 4.5-second limit. With TX stopped, transmission starts up to about 11 seconds from the start of the period.
- **If you are already transmitting**, in FT8 and FT4 the change of station or message is immediate. You see it in the yellow box and in a yellow line of RX Frequency.
- Up to about 5 seconds the message is usually still decoded; after that it is not, and the whole message is repeated in the next period.
- Automatic starts in FT8 stay within 4.5 seconds; in FT4 TX always starts within 1.8 seconds.
- An RR73 or a 73 that went out after the start of the period, but can still be decoded, goes into the log at the end of the transmission. If you interrupt it, the DX's confirmation counts, even if it arrives within the next 10 minutes.
- **No empty TX after the last repeat** (item 520, IW2DNI): when the repeats without an answer were over (4 by default) the radio went into transmission once more, for a moment, and ALL.TXT kept a line that was never sent. Now it stops before that. Calls made while the DX is working another station do not count.

See «When transmission starts» in the **Making a QSO** chapter.

## Multi Answer log, your choice

- **Two new choices** in **☰ › Automation › Multi Answer options…** (item 553, DK5EW):
  **Log Multi Answer QSOs automatically, without the Log QSO window**, off by default, and **Multi Answer log**: together
  with the main log (default) or in a separate ADIF file, one for each session.
- The separate file does not go to the main log, UDP, N1MM, Club Log, QRZ, Cloudlog or eQSL, but it counts as worked, also after a restart, in the FT8 Activity extract and in the «worked today» and «worked yesterday» choices.
- When you switch Multi Answer off, a window says how many QSOs there are and where the file is, with **Open folder**. If the file cannot be written, the QSO goes into the main log.
- **For all QSOs**: in *Settings › Reporting*, **Logging** box, the new box **Log the dial frequency (without audio)**, off by default, logs 144.174 MHz instead of 144.1762.

See «The options» in the **Multi Answer** chapter and «Options for the logged QSO» in the **Log and network services** chapter.

## Multi Answer: your click decides

With **Multi Answer** on, the station you click comes first (items 693, 694 and 695, IU1DOF):

- **With TX off** the first transmission goes to that station at once. Before, a CQ went out.
- **If Multi Answer is calling a station that has never answered**, it moves to the clicked station at once. A QSO
  already started is finished first.
- **Your own Repeats without answer apply** (*Settings › General*), not the 3 or 4 tries of Multi Answer. At the end TX
  stops; it goes back to CQ only if **then CQ** is on.

Nothing changes for the stations that call you. Also, if you clear the DX after its confirmation, the QSO is logged and
Multi Answer no longer turns TX back on by itself (item 697).

## No QSO lost or logged twice

- **On closing** (item 585): before closing, NBMODES logs the finished QSOs that are still waiting: those in the queue, those the other station confirmed while your last message was on the air, and the one in a **Log QSO** window left open (if you do not want it in the log, press **Cancel** in that window before closing).
- **Windows shutdown** (item 585): if you shut the PC down with NBMODES open, the «Do you want to close?» question does not appear: NBMODES logs the QSOs, saves the settings and closes.
- **After a restart** (item 512, IC8TEM): NBMODES reads the QSOs of the last 10 minutes back from the log, so the same station on the same band and mode is not logged twice, not even with Multi Answer.
- **While you import a log** (item 517, IW2DNI): the import runs in the background, the window no longer freezes and a QSO logged in the meantime stays in the log. With a QSO in progress or **Enable Tx** on, NBMODES asks first.
- **If you change station or band before your 73** (items 587 and 621): the QSO the other station already confirmed is logged anyway, with its own band and reports.

## «Worked before» from the ADIF of another program

- **NBMODES can read the log of WSJT-X, JTDX, MSHV or your station log** to know who you have already worked (item 560, IW1DQS). It is off by default, and when you turn it on it only reads the file. From 1.17.0 it can also add your new QSOs there, if you ask for it (item 805, IZ8ESX).
- You turn it on in *Settings › Log and LoTW*, **Also use the ADIF of another program**, or in **☰ › File › Log › ADIF of another program…**, which offers the WSJT-X, JTDX and MSHV logs found on the PC.
- New QSOs go into the NBMODES log, and into the other file too only with **Also add my new QSOs there**. Those of the other file never go to the network services. The same QSO in both files counts once.
- A QSO added by the other program shows up in a few seconds. Before, the whole file was read again every time (42-44 seconds with 100,000 QSOs on a busy PC).
- If you start with an empty log, NBMODES asks you once: use it, import it, or neither.

See «Log and LoTW» in the **Settings** chapter.

## Views and window

- **More room for the decodes** (item 554, IW1ACL), above all on Linux and Mac: the «Band» row disappears when the band buttons are off, font and margins are as compact as on Windows, half-empty command rows are joined, Callsign and Locator are no longer squashed.
- **Normal view on Windows** (item 554): at 1366×768 RX Frequency goes from 6 to 8 lines; at 1024×768 Band Activity goes from 11 to 36 lines and RX Frequency from 11 to 6. To go back: **☰ › View › Main window arrangement › Classic**.
- **1024 view** (item 562, IK5AEQ): the report in RX Frequency can be read in full. F Tol, T/R, Report, Tx/Rx Hz and directed CQ are changed from **More… › Mode commands**, or with a click on «⚠ Active, not shown here». In MSK144 the clock no longer covers the frequency.
- **Compact view with a low window** (item 583, IC8TEM): buttons and boxes are no longer squashed. If there is not enough room the least used things are hidden, never the TX commands.
- **Mac with a wide monitor** (item 548, IK0LYL): Band Activity stayed squeezed on the left. Now, if you push the divider against the limit, it widens. **☰ › View › Main window arrangement › Automatic** removes the width chosen this way.
- **RX Frequency title** (item 573, IK0NHT): at start-up the title could show one frequency (1665 Hz) while lines and decoder worked on another (1500 Hz). Now it is the same.
- **Alt+H halts transmission** (item 578, IK0NHT) in every language, view and window, even with a menu open or while you type in a field. Before, in English, German, Spanish and other languages it opened a menu. The only exceptions are the Windows dialogs for choosing a file or a folder, and a window that blocks the program and uses the H for itself, such as Settings › Radio. If a letter also belongs to a command, the command wins.
- **Buttons with the same letter** (item 620): in German, Greek, Polish, Danish, Swedish and Brazilian Portuguese two buttons of the main window had the same Alt letter, and neither of them worked. In Czech and Indonesian one had the H, which halts transmission. Now each has its own.
- **Texts that stayed in English** (item 672): in 22 languages 67 texts that were already translated still came out in English. Now you see them in your language.
- **A band you turn off really disappears, QO-100 included** (item 656, CE3SX): in *View › Mode and band buttons…* the pill you had just turned off stayed blue, as if it were still on, and the QO-100 button stayed on the screen even when unticked. Now QO-100 is turned on and off like any other band, in every view. With **Use QO-100** off, the QO-100 button is no longer there: to have it anyway, turn on its pill.
- **«Clear DX» button in every view** (item 655, CE3SX): it was only in the JTDX view. It is next to the DX callsign and locator and empties callsign, locator and reports; where there is little room it becomes «× DX» or «×», with the name in the tooltip. **F4** and a right-click on **DX Call** do the same. If you are transmitting, the message on the air is completed.
- **Waterfall lines and time, your choice** (item 657, CE3SX): the green (RX) and red (TX) lines can run along the whole waterfall, as before, or stay **only at the top**; the time can go **on the right**. You choose in the **Spectrum** window with the **Lines and time** button and, from every view, in **☰ › View › Waterfall lines and time**. In the same list you can move the frequency scale with the RX and TX marks **to the top** (item 848, IC8AIK).
- **A skipped Tx1 stays skipped** (item 658, CE3SX), like **SkipTx1** in JTDX: with a double-click on **Tx1** the QSO starts from the report, but Tx1 could come back by itself (with Multi Answer, when leaving Hound, when changing contest or callsign), and with the NBMODES themes you could not see that it was skipped. Now the choice stays, also after **Esc** and after a restart, until you undo it, and every view shows it: the word «Tx1» is struck out. You also find it in **☰ › Automation › Skip Tx1: QSOs start with the report**.
- **AP button in the listening block** (item 567, IK0NHT), in every view: one click switches **Enable AP** on and off. It is
  grey where the decoder decides by itself, and the tooltip says whether AP is always on or always off there. A right-click
  opens the **AP and averaging of several periods** menu, with the AP parameters. The same choice now has the same name in
  the menus, in the card and in the Settings (see «The listening block»).
- **Menu entries in a row** (item 568, IK0NHT), off by default: **☰ › View › Menu entries in a row (if there is room)** puts
  Automation, File, View, Decode and the others also next to **☰ Menu**, in the normal and JTDX views.
- **Short notices can now be seen** (item 581, from IK0NHT's logs). «QSO with … logged», the refusals of Enable Tx and the
  errors went to a bar that is hidden in every view but the JTDX one. Now they cover for a few seconds a text that is
  already there, without moving anything; refusals and errors in red, no sound. **☰ › Help › Last notices** shows the last 20.
- **Manual with F1** (item 708, IC8TEM): the manual opens in a window of NBMODES, with a line to search the text. It is as complete as the PDF.
- **1024 view at start-up** (item 714): 1.12.0 could close by itself when starting in this view. Fixed.
- **Width of Band Activity** (item 678): the one you chose stays, also when starting in the MSHV, JTDX or compact view.
- **Dark themes** (item 715): links and the meter scale can be read.
- **Night theme** (item 720): when you change mode, the lines already written in Band Activity stay readable.
- **JTDX view** (item 719): the messages of the bottom bar can be read; they were black on dark blue.
- **Log QSO window** (item 718): the **Add** button of the comments is no longer cut off in the other languages.

See «Normal view arrangement and small screens» and «Mode and band pills» in the **The main window** chapter and the **Useful shortcuts** chapter.

## Decoding and filters

- **Lighter late phase** (item 516, IW2DNI): in 1.13.0 one of its engines started only when it was useful. Since 1.14 that engine is no longer there. See «FT8 and FT4 in three steps».
- **The late phase no longer throws away directional CQs** (item 642, IK0NHT): «CQ DX», «CQ POTA» and the like were discarded as wrong messages. The same happened to the double lines of DXpeditions («SP2LQR RR73; SP9IML <EA8ABC> -06») and to contest exchanges (item 643). In his logs 43 lines were lost this way in three days. The callsigns must be known, as before. Multi Answer now reads double lines correctly: before, it could put the word «RR73;» in the queue. And if the DXpedition has a special callsign (EM35UARL, VP2V/WE9G), the sequence also follows the report for you written in a double line.
- **The received report in the log is the right one** (item 643, found during review). If the late phase read a line from your DX to another station («R6NA A33AA +12»), the other station's report went into the log; the same with a double click on such a line. In IC8TEM's logs it happened in 3 QSOs out of the 283 checked.
- **With Bypass on you also see the a-priori decodes that are being held** (item 646), in grey with the mark **[BYP]**: they are only for reading. When the confirmation arrives only the confirmed line stays, and none of them removes a good line of the same station from the list any more. In the **More…** panel the row **Hold weak unconfirmed AP decodes** can also be used in Q65, JT65 and FST4, and the threshold goes from −30 to +30 dB. See «A-priori decodes».
- **6-character grids in the Filters** (item 644): «KN05AB» in **show only** removed every line with a locator, even those from KN05. Now it counts for the whole of KN05.
- **New pill «Rx Frequency too»** (item 561, IK0NHT) in the Filters window, **Applies to** row, off by default: the lines hidden in Band Activity disappear from RX Frequency too. Lines for you, those of the DX in progress and free text during a QSO stay.
- **The «Wait and Pounce» pill now works** (item 576, IK0NHT): when it is on, W&P, Best S+P and Hunt W&P+ do not call the hidden stations. **only for W&P and CQ: First (everything is shown)** also applies to countries, grids, continents and late lines. Whoever calls you is shown even with W&P armed. If you do not touch the pills, the calls are the same as before.
- **«always pass» also wins over countries, grids, continents and «only new»** (item 599, found during review), in the cluster spots too. Before, a station written there stayed hidden by those choices.
- **With keywords, whoever calls you is always shown** (item 616, found during review). **hide** and **show only** also threw away the lines for you, those of the DX in progress and its «TNX 73 GL», for Auto Seq and Multi Answer too. Now the lines for you are always shown, usually in RX Frequency, and those of the DX in progress always reach Auto Seq. In Q65 with **Enable Averaging** on, when you call CQ, NBMODES no longer answers by itself whoever the filters hide or ignore; whoever repeats the report at the end of a QSO always gets an answer.
- **«look only at the callsign of the calling station» reads the right callsign** (item 617, found during review). In «CQ POTA» or «CQ TEST» it looked at the tag, and in the CQs in Q65 and FST4 of 60 seconds and longer at the grid.
- **With continents chosen you also see stations without a known country** (item 600, found during review): `/MM`, `/AM` and new prefixes. If you do not want them, switch on **unknown DXCC** in **Hide messages**: with **Filters on** it removes their spots from the cluster too.
- **The Filters window always fits the screen** (item 561, IK0NHT): on screens 768 or 800 points high, and at 1600×900, **Cancel** and **OK** ended up under the taskbar. Now they stay in view and the rest scrolls with the wheel. The pills are no longer cut in any language.
- **The strip of stations calling you really stays for 4 periods** (item 618, found during review). With filters hiding many lines it went away sooner, sometimes at once. With **Blank line between decoding periods** off it never went away, and **Start new period decodes at top** did not work.
- **Sensitive engine** (items 575 and 582): a doubtful 73, RR73 or RRR («?») from another station no longer closes your QSO; it closes it only if it comes from your DX and is meant for you. A double click on a line with «?» now works as on a sure line (before it did nothing, not even on a CQ); the automatic choices still discard it.
- **AP history** (item 577): the box in the Decode menu now works. Up to 1.12.0 turning it off changed nothing: this is why the update turns it on once for everybody, then it stays as you leave it. Turned off, it loses about 6% of the FT8 lines and saves no CPU.
- **Q65 and JT65** (item 558, DK5EW), still experimental and off by default: the Q65 dB were wrong (MSHV was right). Average error in the tests from 2.4 to 1.0 dB, with F Tol 1000 from 9.2 to 1.0; the decoded lines do not change. JT65 sync-only lines («#», «##») no longer count among the decodes or in the average DT.
- **EME Doppler** (item 558): without the DX grid, TX is no longer shifted with a made-up grid; Tx Shift reaches the radio; the noise temperature you typed is read. 60D and 60E stay as they are when moving from JT65 to Q65. Clear Avg is no longer lost, and changing band resets the Q65 averages. In EME your own 73 goes out once, then it goes back to CQ. With TCI and separate RX and TX, the T/R period is right just after the change of mode.
- **Q65 multiple FTOL** (item 564, IC8TEM), a new option, off by default: **☰ › Decode › Q65 multiple FTOL (narrow windows)**. The band is split into many narrow windows and the decoder searches each one: more weak callers are read together, also next to a strong one. In simulated tests at −30 dB, 8 callers in 60A: 67 messages read out of 128, usually 38. The windows have a time limit and do not delay your answer. See «Q65 multiple FTOL (narrow windows)» in the **EME** chapter.
- **PC clock** (item 580, IK0NHT): if it goes back a few milliseconds, for example because of a program that corrects the time, the current period is no longer lost (8 lost periods in his logs).
- **PC clock ahead** (item 590): when NBMODES corrects by itself a PC clock that is ahead, the late-phase lines now carry the right time. Before, TX could stop halfway and Multi Answer lost some answers.
- **Multi Answer, one round earlier** (item 611): a station that calls you and is found by the late phase before the end of its period, almost always in FT4, gets its answer at once.
- **FT2 in HF wideband listening** (item 547, IC8TEM): the **FT2** drop-down list has the calling frequencies from 1.843 to 1296.177 MHz: choose the band, **Add**, then **Apply**.
- **Territories and DXCC** (item 685): **Territories** also accept the full country name, in any letter case («united states»). The **DXCC** lists accept names of several words: before, «EU Russia» picked Belarus.
- **Keywords no longer change the W&P choice** (item 684): before, with Bypass, they cleared the scores of the stations already found.
- **JTAlert and GridTracker** (item 682): when they ask for all the decodes again, they get them even if the last line was hidden.
- **Hound** (item 683): if the Fox's RR73 is read only by the late phase, TX stops and the QSO is logged. A report read late starts Tx3. With **Enable Tx** off the line is only shown.
- **Reports of the previous QSO** (item 674): when the DX changes the reports are cleared, and in JT65 and Q65 Pile-up they no longer end up in the log of the new QSO.
- **JT65 deep search** (item 676): it loads the EME callsigns first. Before, it read only the first 10,000 of CALL3.TXT in alphabetical order. It works from the first CALL3.TXT update.
- **Multi Answer in Q65 Pile-up** (item 677): after the 73 of the DX it goes on at once, a period without decodes counts as a try and the RRR no longer repeats without limit.
- **Q65 averages and filters** (item 686): a station excluded by the filters gets no automatic answer even when the average finds it.

See «FT8 and FT4 in three steps» and «Sensitive engine (FT4)» in the **Decoding** chapter, «Filters» in the **Colors, notifications and filters** chapter, the **EME** chapter and «HF wideband listening» in the **SDR and wideband listening** chapter.

## Radio and audio

- **Test CAT** (item 556, IZ1KGY): if it takes more than one second, the line below the button shows how far it has got and, at the end, how long it took; the detailed log has the time of every step. No wait was shortened: NBMODES sends the radio the same commands as WSJT-X, and the time goes almost all into opening and closing the connection.
- **Radio off at start-up** (item 572, IK0NHT): if the radio does not answer, after a few seconds Monitor turns on by itself: waterfall and decodes work. It does not happen with «Monitor off at startup», with audio over TCI, in Echo and FreqCal, or after a click on Monitor or Stop. A refused TX says «radio not connected» in the red box.
- **Radio in USB with DATA in Settings** (item 510, IC8TEM): with **Enable Tx** on, NBMODES puts the radio back in DATA, at most twice in 10 minutes. Before, it only stopped TX.
- **Radio outside every band** (item 511, IC8TEM): after 10 seconds TX, Multi Answer and Hunt W&P+ stop. Before, NBMODES went on calling.
- **No wrong spots** (item 579, IK0NHT): nothing goes to PSK Reporter and WSPRnet, and no radio status goes to Wavelog, until the radio has given its frequency. In IK0NHT's log 169 spots had gone out with the radio never connected. The same rule applies to the listen-only copy and when TCI is down; for wideband listening with direct I/Q from the IC-7610, NBMODES waits until the radio has been answering for 30 seconds (item 596). After the connection, about one period at most may be skipped. A manual spot is still possible, with a warning.
- **TCI, radio left transmitting** (item 509, IC8TEM): if the radio transmits but NBMODES did not ask for it, the red box appears after 10 seconds and NBMODES stops the radio after 20. This also applies when another program is transmitting on the same receiver.
- **TCI, split and messages** (items 515 and 521, IW2DNI): with a SunSDR and «Rig» split, a band change no longer gives «Rig Control Error». If the TCI server closes the connection or the SDR program is stopped, the red box says what to check.
- **The sound card restarts by itself** (item 571, IK0NHT) after an error, on Windows and Linux too. Before, the automatic restart never started: in his log 140 periods lost in a row, 35 minutes. The card is searched by name; if it is not there, nothing else is opened in its place. The red box appears once for each fault.
- **Sound card inside the radio** (items 593, 608 and 610): if the radio (for example IC-7300, FT-991A or FTDX10) is off when you open NBMODES, audio starts by itself when you switch it on, without going through the Settings. If the transmit card is missing, TX stops with an error: NBMODES never uses another one.
- **Network audio and SDR** (items 606, 607, 609 and 630): a missing USB card no longer switches off reception from the network (Icom LAN), the second channel, wideband listening and the I/Q output for MAP65 and QMAP.
- **The SDR source no longer changes by itself** (item 705): with **SpyServer** or **KiwiSDR** every **OK** in the Settings, even without touching anything, changed it to **SDRplay**, and a transverter offset of 0 became 9750 MHz. Now the **QO-100** tab knows all the sources and saves only what you change. If this happened to you, choose your source again and check the offset in **File › SDR receive source…**.
- **Silent receive audio** (item 574, IK0NHT): if audio arrives but is all silent, after a whole listening period (at least 20 seconds) the red box «Receive audio is silent» appears, and the audio indicator writes «silent: radio off, wrong or muted input?». At the first sound the box goes away by itself. TX does not stop. It works with sound card, TCI and SDR.
- **One warning at a time** (item 594): if several things go wrong together, the red box starts from the most important one and, since 1.19.0 (item 874), shows them in turn, 8 seconds each, with «1 of 2» next to the time. With the mouse over the box the turn stops. A warning you closed by hand does not come back for one minute.
- **IC-9700, IC-9100 and IC-910H, band change** (item 712, IC8TEM): with **native CAT** and **Icom LAN**, if the chosen band was already on the other receiver the radio refused it and the CAT gave an error. Now NBMODES swaps Main and Sub and tries again. Example: Main on 144.174 and Sub in FM on 433.500; a click on 70 cm puts the Main on 432.174, still in USB-D, and 2 m goes to the Sub. So far tried only with simulated radios.
- **IC-7610** (item 557, IK0NHT), so far tried only with a simulated radio. With direct I/Q the second channel and wideband listening no longer move the centre, so they no longer decode a wrong frequency. With the radio off or the cable unplugged there is a warning and a new attempt every 5 seconds, even if NBMODES starts before the radio. There are different messages for radio not seen, missing driver, port held by HDSDR and old firmware.
- **IC-7610 with native CAT and Icom LAN** (item 557): the DATA mode and the filter chosen on the radio stay, and a split turned on by hand is turned off before TX. Icom radios with Main and Sub via Hamlib: the Main is always read. On Linux the rule to use the port without being root is installed with the deb and Arch packages.
- **At start-up the radio stays on the last frequency** (item 710), if you asked for it with the box **Monitor returns to last used frequency** and the mode is the one of the last time. Before, it went back to the standard one, for example from 14.0755 to 14.074 MHz.
- **SDR and radio audio** (item 707): opening or closing an SDR receiver no longer stops the audio of the radio.

See «Choosing the radio, step by step», «When CAT drops» and «Icom LAN» in the **Settings** chapter, «SDR sources» in the **SDR and wideband listening** chapter and «No audio: no decodes» in the **Common problems** chapter.

## MAP65 and QMAP from your SDR

NBMODES passes the I/Q of your SDR to **MAP65** and **QMAP**, the two WSJT-X programs for wideband EME, with no need for Linrad (item 565, IC8TEM). The receiver can be an SDRplay, one with an ExtIO DLL, an IC-7610 or a TCI radio. You turn it on in **☰ › Tools › MAP65 / QMAP / MSKMAP from the SDR…**; while it is off it uses nothing. So far it has been tried without a real radio. QMAP is now in all the installers: before, it was only in the 64-bit Windows one (item 706).

See «MAP65 / QMAP / MSKMAP from the SDR» in the **SDR and wideband listening** chapter.

## Restart after an update

- **Announced restart** (item 696, IU1DOF): after **Install now** NBMODES waits until the station, the mouse and the
  keyboard have been still for 2 minutes, and warns you one minute before it restarts. It applies from the next update.

## QO-100: a band like the others, in full duplex

One click on the **QO-100** pill is enough (item 659, IC8TEM): the frequency pair, the radio on the uplink and reception from the SDR or from the radio set themselves up. When you change band everything goes back as it was.

- **Full duplex by itself**: in FT8 and FT4 the waterfall, reception and decoding go on while you transmit. On the other bands your choice in **Decode › Full Duplex Mode** still applies and is not touched.
- **Your echo** from the satellite shows in Band Activity with «my echo +12 Hz»: how far off it comes back. It never starts replies, Multi Answer, logging or spots.
- **The other stations** received while you transmit are shown and sent to PSK Reporter. Automatic calls only look at the periods in which you listen.
- **SDR on the LNB**: when you go back to HF or VHF the radio receives again, without turning the SDR off by hand. With the SDR receiving, **Enable Tx** works with **Split Operation** on «None» too.
- **In every view** a line gives the uplink frequency: under the frequency in the normal view, above the decodes in the others. Orange = transmission would be refused; the tooltip says why.

Examples for each kind of station in «QO-100 with one click», in the **Satellites and crossband** chapter.

## RS-44: a new band in FT4, with Doppler

One click on the **RS-44** pill (item 660, IC8TEM) and you are in FT4 on the satellite: downlink 435.612 MHz in USB, uplink 145.993 MHz in LSB. The program sets split, modes and Doppler. When you change band everything goes back as it was. In the JTDX view, which has no pills, choose the **(RS-44)** line in the frequency drop-down; for QO-100 the **(QO-100)** line.

- **The right mode by itself**: on the uplink LSB-D (the name changes with the brand: DATA-L, LSB-DATA, DATA-REV) if the radio has it, otherwise LSB. IC-9700, IC-9100, IC-910H and FT-847 go into their satellite mode: they receive while you transmit.
- **Automatic Doppler** in receive and transmit, with one radio or with a radio and an SDR. The frequency you read and the one in the log stay those of the satellite. While you receive or transmit the radio gets no commands.
- **Orbital data from the Internet** (CelesTrak, AMSAT as a backup), at most once a day and only with RS-44 chosen. Without the network the last ones are used, and you read how many days old they are. You can also paste them by hand.
- **In every view** a line with elevation, azimuth, Doppler and end of the pass, or with the next pass. A click on the line opens the next six.
- **Safe transmission**: never outside 145.935-145.995 MHz. With the satellite below the horizon CQ, Multi Answer and Hunt stop; by hand you can still transmit, with a warning.
- **The log fills itself in** (asked by IV3DXW): the Log QSO window already has TX Frequency, RX Frequency, Prop Mode, Satellite and Sat Mode (VU). It works for QO-100 too (SX).

So far tried only with simulated radios. Examples for each kind of station in «RS-44 with one click», in the **Satellites and crossband** chapter.

## Mac and Linux

- **Apple Silicon** (item 545, DV6YDG, IK0LYL): NBMODES closed 39 seconds after start-up, at the first late phase: fixed. On every system, a missing or unreachable UDP server stops only the sending; before, it could close the program without asking.
- **Huge detailed log** (item 549, IK0LYL): it no longer blocks start-up, on any system. On the development PC, with a 39 MB log, from 28.2 to 2.6 seconds; with a 399 MB log, 3.6 seconds. On Mac and Linux the radio detail messages go into the log only with **Radio CAT in detail**, as on Windows. If NBMODES closes suddenly the decoder ends by itself, and a decoder left running no longer prevents start-up.
- **Mac with other programs open** (item 551, IK0LYL): after sleep, radio and sound cards reopen by themselves, and a TX that was about to start is stopped. A USB sound card that disappears no longer switches reception off and does not block closing. A decoder slow to start is tried again with longer waits before closing the program. The memory guard works.
- **First start on the Mac** (item 604, IK0LYL): NBMODES has no Apple certificate and macOS blocks the first start of every version you download. The steps to allow it change from macOS 15 on: they are in the READ ME inside the .dmg and in the **Installation and first start** chapter.
- **Decoder that does not start** (item 604), on every system: now you can read the message. Before, NBMODES closed without saying why.
- These changes have not yet been tried on a real Mac or Linux PC. On the Mac the cause of some sudden closures is not certain yet: if it happens to you, please send the macOS report.
- **MSHV decoder memory** (item 713, IK0LYL): if the Mac refuses it, NBMODES skips that period instead of closing.

## Stability and updates

- **Settings safe during updates** (item 546, IU1DOF): they are set aside before the update and, if at the first start they are missing, damaged or without a callsign, they are put back by themselves. After the update a second, empty copy never starts. If after 4 minutes the old version has not closed, nothing is copied and NBMODES starts again. This applies to updates that start from 1.13.0 onwards.
- **Closing during the late phase** (item 559, IU1DOF, IK0NHT): the program could crash and stay half open («NBMODES is already open»), also during an update. Now the decoders stop before closing.
- **NBMODES closed but still running without windows** (item 652): if the sound card or the SDR does not answer, closing now waits 5 seconds instead of forever, and the whole closing has a limit of one minute. If a Windows driver holds it, it may stay in Task Manager, but NBMODES starts again all the same. The «is already open» message says what to do if that copy has no window left.
- **Transmission stopped before fault messages** (item 651): with a missing decoder, or a sound card or radio in error, transmission could go on behind the message, which covered **Halt Tx**. And after a fault or standby only you turn it on again: before, the Wait features, Hound mode, call lock or JTAlert could do it by themselves.
- **No empty or unexpected transmissions** (item 699): opening a WAV from the File menu, or pressing **Stop**, really switches «Enable Tx» off; before, only the button went off and the TX started at its period. If the transmit sound card is missing, the PTT no longer goes on. If the card stops after the transmission has started (USB cable unplugged), NBMODES stops the TX after about 6 seconds, with Tune too. If the radio stops answering, the TX stops and does not start again until the radio is back. In all these cases you turn it on again with **Enable Tx**.
- **Fewer windows in front of Halt Tx** (item 698): if a file cannot be written (disk full, file open in another program) or the LoTW list cannot be downloaded, a red box appears instead of a window, and transmission goes on. Most of them disappear by themselves when the file can be written again. If `wsjtx.log` fails, the QSO still goes into the ADIF log and the external logs. If the ADIF log cannot be written either, the QSO line stays in the verbose log. The question about network certificates no longer stops the program: that request is not made and, after **Ignore**, the next ones go through.
- **Faster Report a problem** (item 681): reading a large log no longer freezes the window for seconds.
- **Mac and Linux, «Remove Lock File»** (item 681): the button no longer removes the lock of an NBMODES that is still open, which started a second copy on the same settings and the same radio. A message says so.
- **Update check** (item 563, IK0NHT) 90 seconds after every start and then every 24 hours; after an error it tries again after one hour. Before, only at start-up and at most once a day. With 1.11.0 and 1.12.0 use **☰ › Help › Automatic updates…** › **Check now**.
- **More stable on every system** (item 551): two MSHV decoders together no longer crash the program when you change mode, and an error of the MSHV decoder loses only that period. An error in the background jobs (log, WAV, CALL3, locators…) or a full disk no longer closes NBMODES. On closing, the MSHV decodes in progress are waited for at most 3 seconds.
- **Changing configuration** (items 569 and 570, found during review): if you answered «No» to the closing question, the next closing reopened the program with the other configuration; with the «Rename» window open, the settings saved meanwhile were lost. This no longer happens. The configurations are now the profiles with radio, audio and settings (see above).
- **Detailed log archive** (item 519, IW2DNI): it no longer loses or doubles lines (done together with item 549).
- **Lighter** (items 550 and 566, IC8TEM), measured on the development PC against 1.12.0: after the first FT8 transmission the window commits about 50 MB less memory and the decoder about 90 MB less; with Band Activity full, a new line costs a tenth of the CPU; the CALL3 update peaks at 190 MB instead of 610; the MSHV decoder of the late phase uses about 30% less CPU, with the same lines. On Windows each decoder thread commits only the memory it uses: with 4 threads the peak drops from 162 to 135 MB.
- **CALL3.TXT is safe** (item 673): if an antivirus or another program is holding it, the update no longer rewrites it and tries again later. Before, the callsigns entered by hand could disappear.
- **Shorter detailed log** (item 522, IW2DNI): the radio status is written only when something changes (from 7482 to 2073 lines in four real logs) and PSK Reporter spots in one line per upload. Without a network the spots wait and leave when it comes back.
- **Support package** (item 518, IW2DNI): it also contains the crash reports of the last 7 days.
- **Silent DX cluster** (item 506, IW2DNI): if the server accepts the connection but sends nothing, NBMODES tries again after 1, 2, 4, 8 and then every 15 minutes; after two attempts it moves to the backup server, **dxmaps.com:7300** by default. When the main one answers, it goes back there by itself.
- **F3 help** (item 687): it shows the right Alt+ letters in every language.

See «Automatic updates» in the **Checking tools** chapter.

## Still to be tried on the air

Nobody has tried these yet with a real radio: change of station on the fly in FT8, the Multi Answer log, Q65 and JT65 on EME, the IC-7610, a USB sound card unplugged and plugged back in, a radio with its own sound card switched on after NBMODES, the silent audio warning, the filters in RX Frequency and with W&P, the lines with «?», the FT2 frequencies with an SDR, a TCI radio left transmitting, MAP65 / QMAP / MSKMAP from the SDR. If you use them, please tell us how it went.

## Decodium engine: Automatic, Always or Never

> **Only in 1.13.0.** Since 1.14 Decodium is no longer used in FT8 and FT4, and this menu has been removed.

In 1.13.0 the menu **☰ › Decode › Decodium engine (SuperLDPC)** decided when to use this source of the late phase:
automatically, always or never (items 601 and 602, IC8TEM).

See «FT8 and FT4 in three steps» in the **Decoding** chapter.

## Aircraft scatter: calculation only where it is useful

The aircraft calculation stays optional and off by default. When on, it now works only from **2 metres (144 MHz) up**
and never on **QO-100** (item 603, IC8TEM). On another band it pauses by itself: no network requests, no calculation, no
alerts or dots in the KST chat. Back on 2 metres or higher it starts again by itself. Your choice does not change and the
menu entry says when it is paused and why. On **6 and 4 metres** it calculated up to 1.12.0: from 1.13 it does not.

See «Aircraft scatter» in the **VHF: tropo, aircraft, chat and rotator** chapter.

## Thanks

Thanks to the testers, especially IK0NHT, IK7FPV, IW2DNI and IZ7NLJ, and to CE3SX, DK5EW, DV6YDG, I5MZY, IK0LYL, IK5AEQ, IT9RWB, IU1DOF, IU1MJS, IV3DXW, IW1ACL, IW1DQS, IZ1KGY and IZ5MMT for the reports and tests in this version. New in the credits: DV6YDG (item 545), IZ1KGY and I5MZY (item 556). Full list in the **Credits** chapter.

# What is new in 1.12.0

1.12.0 adds the 1024 view for 1024×768 screens, the seconds bar, lower buttons and the CPU LOAD tab, directed CQs in every view and the TCI server for other programs. It brings JTTY back as an experimental mode, makes the a-priori decodes more honest and makes decoder files, decoder timer and waterfall much lighter.

## How to move to 1.12.0 (read this first)

- **If you have 1.11.0** (64 or 32 bit), the update arrives by itself: NBMODES asks «Install now?», never while transmitting.
- **If you have 1.9.0 or 1.10.0 32-bit**, install this version once by hand with the 32-bit installer (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`).
- With 1.12.0 the **Enable AP** box is turned on once for everybody, also for those who had it off: it now controls the multithreaded decoder too. If you want it off, turn it off again and it stays off.

## Views and window

- **1024 view (essential FT8)** for 1024×768 screens (item 528, IK5AEQ): 41 lines of Band Activity and 26 of RX Frequency.
- **Seconds bar** with the countdown of the period, in every view (item 527, IT9SVJ).
- **Lower buttons** in every view (item 530, IT9SVJ).
- **Normal view without gaps** (item 523, IW2DNI).
- **Dark theme, dividers and JTDX view** (items 534, 535 and 536, IK0NHT): panels no longer white with the dark theme, dividers moved only by you, a more faithful JTDX view.
- **Statistics line** (number of decodes, delivery time, average DT) visible again in every view (item 539).
- **Resizing the window** no longer slows down and no longer loses the radio (item 538, DK5EW).
- **Band Activity** scrolls back to the bottom by itself if it stops, and the log says when it happens (item 533, IK0NHT).

See «The views: which one to choose» in the **The main window** chapter.

## Settings

- **CPU LOAD tab** (item 531, IT9SVJ): it shows how much each function you turned on costs.
- **TCI server for other programs** (item 525, IK2JUG): port, audio and CAT can be changed from the menu and from the Settings.

See «The tabs at a glance» and «The TCI server for other programs» in the **Settings** chapter.

## Decoding and modes

- **Directed FT8/FT4 CQs** (CQ DX, CQ EU, CQ POTA…) in every view; no more false SuperFox (item 529, IZ8EDJ).
- **JTTY available again, experimental** (item 544, IZ5MMT, I2SVA): you unlock it with **Enable JTTY (experimental)**; it has the Run/S&P/Chat buttons and clickable callsigns above the spectrum.
- **More honest a-priori decodes** (item 541): the a2 code now shows, no more false «a9», and the late phase searches at the real RX frequency. The manual explains every code a1…a9 (item 540).
- **Waiting Tx5** no longer goes back to Tx1 when the DX sends RR73 to someone else (item 513, IW2DNI).

See the **JTTY: free keyboard typing as in RTTY (experimental)** chapter and «A-priori (AP) decodes and the a-priori filter» in the **Decoding** chapter.

## Multi Answer

The Multi Answer card can be hidden from the menu; after the 73 the Multi Answer goes back to CQ at once, without waiting for the OK of the log window (items 524 and 538, DK5EW). See the **Multi Answer** chapter.

## Radio

- **IC-7610 via USB (FTD3XX)** (item 537, IK0NHT): the driver is now in the installers and is searched in more folders, with a 32/64-bit check. See «SDR sources» in the **SDR and wideband listening** chapter.
- **IC-9700 that reads PTT late**: handled (item 538, DK5EW).

## Lighter

Decoder files rewritten only when they change (−88%), decoder timer (−93%), waterfall without GPU when the mouse moves (−97%) (item 542).

## Mac

«Report a problem» now contains the log (it was empty on all systems), the app files are found with the new name too, and there is a crash report on macOS and Linux as well (item 543, IK0LYL). See «Report a problem» in the **Checking tools** chapter.

## Still to be tried on the air

JTTY (test QSO), 1024 view, TCI server with other programs, IC-7610 via USB, Mac Catalina. If you use them, please tell us how it went.

## Thanks

Thanks to the testers, especially IK0NHT, IK7FPV, IW2DNI and IZ7NLJ, and to DK5EW, I2SVA, IK0LYL, IK2JUG, IK5AEQ, IT9SVJ, IZ5MMT and IZ8EDJ for the reports in this version. Full list in the **Credits** chapter.

# What is new in 1.11.0

1.11.0 puts the interface in order (a single ☰ menu in every view, the same commands in every view, tooltips in the menus), brings from JTDX the highlighting and a much more complete import of the settings, makes the automatic updates and the cleaning of the saved files safe, and adds the rotator on the HOT spots, KiwiSDR and SpyServer, and text windows for the cluster and the aircraft. Wherever a new function is off, decodes, files and screen stay as in 1.10.0.

## How to move to 1.11.0 (read this first)

- **If you have 1.9.0 or 1.10.0 you must install 1.11.0 or a later version once by hand.** Those versions do not see the new update package (`.nbmpkg2`). Download the installer from the NBMODES-IC8TEM releases page on GitHub: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) for 64-bit Windows, **x86** (`…-windows-x86-setup.exe`) for 32-bit Windows, the same type you had. Install it over the old version: settings and log stay.
- **After that, updates are automatic with confirmation**: NBMODES downloads and checks the new version by itself, then asks «Install now?» and installs only when the station is idle (see «Automatic updates» in the **Checking tools** chapter).
- The new package name protects those who use the 32-bit version: before, they risked taking the 64-bit package and no longer starting.

## A single ☰ menu and menu tooltips

- **A single menu in every view** (item 400). In the normal and JTDX views the bar at the top has only **☰ Menu**; in the compact and MSHV views there is the usual ☰ button. **Ctrl+Shift+M** opens it in every view. At the top there is **Automation** (Multi Answer, Hunt W&P+, Wait and Pounce, answer to CQs, DXpedition Fox/Hound, Locators and DXCC); below, File, View, Decode, Accessories, Tools, Profiles and Help as before. The Automation items also stay in Accessories. In this manual «File › …» means «☰ › File › …».
- **Menu tooltips** (item 412): if you stop the mouse on an item you see what it does, whether it makes you transmit and why it is grey. You turn them off with **☰ › View › Menu tooltips**.
- In the windows with tabs the tab names are no longer cut (item 429).

See «Language and command names» in the **What NBMODES is** chapter.

## The views: the same commands everywhere

- **A command is one and the same in every view** (items 420 and 445): Auto Seq, CQ only, F Tol, «Tx CQ», Hold Tx Freq (called Tx/Rx Split in the JTDX view) work the same way in every view, and the copies are grey when the real command is grey. If a view does not show a command that is on, it says so: «⚠ Active, not shown here: …».
- **Compact view**: with Multi Answer off there is the **Commands** box with the commands of the card (item 405), and below the buttons always **Vol RX**, **Vol TX** and **Hold Tx Freq** (item 424).
- **JTDX view**: the divider between the decodes and the right part can be moved and stays saved (item 405); the Fox card is shown whole at 1024×768 (item 402).
- **MSHV view** with rows in percent (item 406): when space is short the spectrum gives way first, so decodes and commands stay whole; switching to MSK144 the commands no longer jump out of place (item 415).
- **Normal view in small windows** (item 407): below 1440×900 the Status column folds into a button, below 1100 pixels the decodes get wider; Mode and Band become drop-down lists when the pills do not fit.
- **Sub-profiles** visible in every view (items 440 and 478): in the normal view and in the JTDX view the **profile pill** (with the profile menu and the «+») sits in the blue bar at the top, right after the title; the profile row of the normal view is gone. If the blue bar is too narrow (windows below about 900 pixels) the pill gives way to a button with the profile name at the bottom; in the compact view the button is in the bottom strip, in the MSHV view there is the drop-down in the top strip.
- **Mode and Band rows** (item 478): by default they hide when the window is less than 1100 pixels wide, and the Mode and Band drop-down lists in the blue bar take their place. You choose in **☰ › View › Show the Mode and Band rows** or in *Settings › Extras*, **Main window** box, **Mode and Band rows:**.
- **JTDX view with three columns** (item 456): on 15" screens (1366×768, 1280×720) Band Activity, RX Frequency and the commands sit side by side. **JTDX view, two columns** (item 466) is the second choice in **☰ › View › Main window arrangement**: decodes side by side at full width and commands in a strip below. The Multi Answer card is more compact in the JTDX view up to 1366 pixels (item 475).
- **Maximized window at first start** (item 456): the first time, the main window opens maximized; after that it opens again as it was when closed.
- **Narrower spectrum** (items 426 and 463): on 4:3 monitors the waterfall goes down to 0-3000 Hz in 1024 pixels, the header wraps, and there is the **Scale** box as in JTDX.
- **MS display in a separate window** one third smaller, with the same text size (item 464).
- **Audio spectrum from 0 to 3000 Hz** by default (item 483): when first opened the spectrum shows 0-3000 Hz and **Start** always stays in view in the header. **Decoding**, however, always reaches at least 4000 Hz: signals above 3000 Hz are decoded even if you do not see them in the spectrum.
- **Wheel only after a click** (item 446): Vol RX, Vol TX, AGC and Power change with the wheel only after a click on the slider, so you do not change them by mistake when the mouse passes over them.
- **JTDX view: azimuth and distance of the DX** (item 500): under **Lookup** and **Add** you read the azimuth and distance of the DX (**Az** and **km**; in the MS modes also **HOT** and **El**), as in JTDX. The **Tx1–Tx6** buttons can be read even with a narrow window, and the detached **Status and decoding** window opens next to the main one.
- **Compact view: «Who receives me»** (item 503): with Multi Answer off, its card shows **Who receives me**, the latest stations that received you according to PSK Reporter (callsign, dB, distance, minutes ago); «recent/far» changes the order and **⧉** opens the full list, which is also in **Windows › Stations receiving me (PSK Reporter)**.
- **Second MS display with its own settings** (item 491): the MS display of the second SDR channel remembers its own choices (tone, contrast, speed, palette…) without changing those of the first one any more.

Full description in the **The main window** chapter.

## Fox, Hound, SuperFox and SuperHound in every view

**DXpedition (Fox/Hound)** submenu in **☰ › Automation** and in **☰ › Decode › Mode**, with a single choice marked (Off, Hound, SuperHound, Fox, SuperFox), plus «Automatic Hound» and «Recognize SuperFox»; a red button shows the state (item 402). With Fox or SuperFox the Multi Answer switches off and comes back with normal FT8 (item 445). Leaving FT8, Fox and Hound switch off by themselves, together with Enable Tx (item 460). Since 1.17.0 the **H** and **SH** buttons are always in sight in every view (item 801). See «Automatic Hound and SuperFox» in the **Making a QSO** chapter.

## Filters, Bypass, Highlight and red lines

- **Bypass button** in the header of Band Activity, in every view (item 399): it shows everything for a moment; it is never on together with Filters and CQ/73.
- **The same listening block in every view** (item 410): Depth, NB2, ZAP, AGCc, Filters, Bypass, CQ/73 and More…, with the **☰ › Decode** menu ordered in the same groups (Signal cleaning, Lines to show, Meteor scatter). No option was removed.
- **Highlight callsigns, grids and countries** as in JTDX (item 441): the lines you are looking for in italic capitals in the colour you choose, without hiding anything. In the JTDX view the three rows «callsigns / grids / countries» now **highlight** instead of hiding.
- **Whoever calls you is always red** (item 442): red background and black text in every view and window.
- **Filter boxes without a length limit** (item 444), and the short country name also works in the DXCC filters («Germany»).
- «Only CQ/73» also filters in the SWL view and on the confirmed AP lines (item 460).
- **No red background on the DX and blue on its locator** (item 502): the **red** (DX callsign) and **blue** (DX locator) highlights inherited from WSJT-X Improved are removed in every view; the two boxes are no longer in the Settings. The highlights sent over UDP by JTAlert and GridTracker stay.

Full description in the **Colors, notifications and filters** chapter.

## More complete import from JTDX

**☰ › File › Import settings from WSJT-X / JTDX / MSHV…** now brings from JTDX the two color sets (light and dark), the message filters, the Wanted lists into Wanted, the alerts and the locator up to 8 characters; with TCI audio it also turns on TX audio via TCI (items 465 and 428). It also takes the Wanted countries (WAE entities included), the JTDX filters that hide callsigns or countries (if they were on in JTDX), **Hide partially transmitted messages** and the number of FT8 passes. It also brings the switch-on at start and the switch-off at closing of the radio (**RigPower**, item 491). Passwords and tokens are never taken. See «Importing the settings from WSJT-X, JTDX or MSHV» in the **Installation and first start** chapter.

## Decoding

- **Compound callsigns**: an extra memory in the multithreaded FT8 decoder, on by default, finds more lines with compound callsigns or «< >» (item 439).
- **JTDX rc9 front end** and **WSJT-X b8 in addition**: two experimental options of the FT8 decoder, off by default (item 439).
- **MSK144**: a ping is decoded only once, no double lines (item 473).
- **Locator lookup** (Lookup button, Ctrl+L, double click) also beyond one million lines of CALL3.TXT: before, the callsigns after OM6KDD were not found (item 419).
- **Decoding at least up to 4000 Hz** (items 483 and 461): also the late phase and the second SDR channel, which before stopped at 3200 Hz.
- **On PCs that cannot cope** (item 490): first decoding goes up to **3000 Hz instead of 4000**, then cycles and sensitivity are reduced. When the PC has room again it goes back to 4000 Hz by itself. See «Slow PCs: the decoder adapts by itself» in the **Decoding** chapter.
- **«Tx CQ» grey right away** when the callsign becomes compound, also when the Settings close and when the sub-profile changes; the CQ frequency can be typed only with «Tx CQ» on (item 460).
- **Two NBMODES open** (item 484): the late-phase decodes no longer mix between the two copies; before, one copy could show late lines that came from the other.

## Radio and CAT

- **TX on the same frequency as the DX** (item 482): the new box **Allow TX on the same frequency as the DX**
  (*Settings › General*, **Behavior** box) is **on by default**, also for those who update from 1.10.0. This means that in FT8 and
  FT4 the WSJT-X anti-QRM stop is gone: if you call the DX on their own frequency and they answer someone else, TX goes
  on. The stop stays in Fox/Hound, in contests, with W&P+ Hunt and with Multi Answer. If you want the WSJT-X and JTDX
  behaviour, untick it. Asked for by IK0NHT.
- **Switching the radio on and off** from the program, as in JTDX (item 413): **☰ › Tools › Radio power**, and two boxes in **Settings › Radio**.
- **«Fake It» split**: a VFO B left over from another use no longer becomes the transmit frequency; the transmit frequency is checked before PTT (item 455).
- **Without CAT** the program starts again from the last frequency used (item 448).
- **«23 cm» pill**: if the radio does not change band the bar says so, with a tip for the IC-9700 and similar radios (item 453).
- **ALC**: the Vol TX limit stays fixed and no longer drops with radios that send the ALC only as 0 or 100 % (items 405 and 457).
- **Double click on a spot with Enable Tx on**: the band changes and Enable Tx switches off, so the old message does not go out on the new band (item 459).
- On Linux the sound card drop-down is a normal list with a scroll bar (item 449).
- **Radios on TCI** (item 485): if the SDR program (ExpertSDR, Thetis…) stops answering with the connection still open, or the RX audio no longer arrives, NBMODES notices it, says so in the status bar and reconnects by itself every 5 seconds; until the connection is back it does not transmit and sends no spots to PSK Reporter.
- **A second NBMODES on the same radio** (item 485): if another NBMODES already controls the same radio (same COM port or same TCI), the second copy starts **without CAT, listen only**: it receives the audio, does not control the radio and does not transmit. It does not know the frequency of the radio, so it sends no spots to PSK Reporter. The settings do not change.
- **CAT stuck in the driver** (item 479): if the radio does not answer for 45 seconds a warning appears with what to do (unplug the USB cable for a few seconds); NBMODES reconnects by itself, every 5 seconds and after the first minute every 30. The **Details** link in the red box shows the last Hamlib messages, and the Hamlib error is written in a single sentence.
- **Copy stuck at start** (item 479): if a copy of NBMODES stayed stuck while closing, at start you can close it and start normally.
- **Clock corrected by itself** (item 476): if the PC clock is ahead or behind, NBMODES measures it with the NTP server (or, if no server answers, with the average DT of the decodes) and corrects up to 3 seconds for receiving and transmitting, without touching the Windows clock. See «Automatic clock correction».
- **FT-847: power in transmission** (item 504): tick **Read and display PWR and SWR** (*Settings › Radio*) and set the METER key of the radio to PO: in TX NBMODES shows the power as JTDX does (indicative watts). The FT-847 power cannot be set via CAT: in place of the **Power** slider there is the text «Power: set on the radio».
- **CAT COM port gone** (item 499): if the radio's port disappears (cable pulled out) and then comes back, NBMODES reconnects by itself; TX stays off until you turn it on again.
- **Band changed with the radio's knob** (item 499): with Multi Answer or Hunt W&P+ on, both stop.
- **Wrong radio mode** (item 497): if the radio is on a wrong mode, NBMODES puts it right by itself.
- **Test CAT in a listen-only copy** (item 491): it stays red and the message says «Radio already in use», because the test cannot be done from that copy.

## Log

- After every logged QSO the status bar says «QSO with … logged (band mode)» (item 452).
- RX frequency of the log computed with the RX audio, and **TX Frequency** field in the Log QSO window: ideas by PA1HD for QO-100 (item 443).
- The log window is updated after every QSO and the Log QSO button no longer stays silent (item 405).
- **Duplicate QSO** (item 497): a QSO that is already in the log is logged anyway, with a warning.
- **ADIF log locked** (item 496): if the log file is locked and cannot be written, NBMODES writes to a spare file and tries again later.

## SDR, wide listening, cluster and aircraft

- **KiwiSDR** (I/Q and audio) and **SpyServer**: network receivers, receive only (item 44b). See «SDR sources».
- **DX alerts** tab in HF wideband listening: one row for each DX to call, with the bands and modes where it is heard (item 62).
- **Dual listening SDR + radio** that can be measured: correct «S+R / S only / R only» counters and a brake for distant receivers (items 450 and 457).
- **32-bit SDR**: in the 32-bit version the 32-bit ExtIO DLLs are loaded (item 461).
- **Telnet cluster** window with the server text, and **Aircraft data** window with every exchange with airplanes.live, VHF e Superiori and OpenSky, plus the VHF e Superiori backup source (item 409).
- Second channel and wide channels in a separate thread: about a quarter less CPU with four channels or more (item 380).

## Rotator and the «Station» window

- **☰ › Tools › Station (rotator, power, SWR)…**: rotator (Turn, Stop, To DX, Long path) and power meter from the radio in one window (item 428).
- **Rotator on the HOT A/B spots** in the meteor scatter modes, with the side chosen at the start of the sked; the HOT spots also in the status file for YA-ROT (item 403).

Full description in the **VHF: tropo, aircraft, chat and rotator** chapter.

## Macros like MSHV

The Tx1–Tx7 macros as in MSHV, also for MSK144, FT8, FT4, Q65 and JT65, are in the **Tx Macros** tab of the Settings; **☰ › Tools › MS macros (as MSHV)…** opens that tab. The default macros give the same messages as before (item 427). See «Macros as in MSHV» in the **Meteor scatter** chapter.

## Multi Answer: who never answers

**A station taken from the queue that never answers is left after 3 calls** (item 499); one that has already answered follows «Tries per slot before leaving it». If it calls again, it goes back into the queue. See «Commands on the queue and on the slots» in the **Multi Answer** chapter.

## Memory on PCs with little RAM

- **Waterfall and graphics card** (item 481): with some graphics cards the waterfall drawn by the GPU kept taking memory. Now NBMODES notices it, moves the drawing to the processor and says so in the status bar. With **☰ › View › Appearance › Waterfall and spectrum drawing › Automatic (GPU if suitable)** it tries the GPU again after 7 days (a new driver may have fixed the fault); with **Always with the GPU** it stays on the GPU.
- **Panel history** (item 481): on PCs with 4 GB of RAM or less the decode panels keep the last 1000 lines (2000 up to 1.13), so memory does not grow in long sessions; in the 32-bit version with more than 4 GB they are 2000. On the other PCs the history stays as it was. ALL.TXT always has every line.
- **Faster CALL3.TXT** (item 486): it is read in a fraction of a second, the late phase does not keep a second copy of it in memory, and the file is saved at most once an hour and on closing.

## Closing, hangs and logs

- **No more hang on closing** (items 479 and 487): the radio is waited for at most 10 seconds and CALL3.TXT is written in the background; NBMODES closes even if the radio or a connection does not answer.
- **Hang warning** (item 487): if NBMODES stays frozen for 60 seconds, a «NBMODES is not responding» window says so and prepares on the Desktop a support zip file to send to IC8TEM. You can choose **Wait** or **Close**.
- **«Preparing the callsign list…»** (item 487): this line appears in the status bar while NBMODES reads the callsign list again, so it does not look frozen.
- **Verbose logs** (item 487): the last 30 days are kept, then they are deleted by themselves. Since item 494 they do not exceed **200 MB in all**.
- **Stuck transmission** (item 494): if NBMODES stays stuck for more than 15 seconds while transmitting, it releases PTT and audio by itself and turns **Enable TX** off: transmission does not start again until you turn it on again.
- **Stopped audio and standby** (item 495): if the audio stops, a warning after 5 s and a new attempt; after the PC's standby **Enable TX** is turned off and radio and audio are reconnected. If the UDP port is already taken, a window offers new ports or looks for others.
- **Decoder, log, windows and antivirus** (item 496): a decoder that closes restarts by itself; windows that are off screen come back onto the screen; if the antivirus quarantines the decoder or one of its DLLs, NBMODES does not close: a warning says which file is missing and how to restore it, and there is **Retry**.
- **32-bit memory and ALL.TXT** (item 497): with little memory the 32-bit version frees some and warns once; ALL.TXT becomes one file per month.
- **Safety copy of the .ini** (item 499): if the settings file is damaged, NBMODES puts the safety copy back by itself.
- **Tests with `--test-mode`** (item 492): they download nothing from the internet; the learned locators go to `CALL3-in-attesa.txt`.

The details are in «What NBMODES does by itself when something stops» in the **Checking tools** chapter.

## Safer updates and saved files

- **Updates with confirmation** (item 454): only official versions, no token to create, never during transmission, a single downloaded copy, a backup copy before installing and a return to the previous version if something goes wrong.
- **Cleaning of the saved files** (items 458 and 474): «Remove saved files after 30 days» and «Keep saved WAV files» delete only the files with the names the program gives them; before, the first one deleted everything old in the folder. See «Saved files and folder cleaning» in the **Checking tools** chapter.
- **Update check at every start and every 24 hours** (item 563; in 1.11.0 and 1.12.0 only at start-up and at most once a day); **Check now** always checks right away.
- **Start screen** (item 489): if you ticked **Do not show this again**, it shows up again once with every new version; now the box always takes the click.
- **Help › Show the start screen again** (item 491): the screen comes back at the next start.
- **News at first start** (item 491): at the first start of a new version a small window with the news appears, with the **Open the manual** button. It is shown only once.
- **Support zip** (item 491): it is always called `NBMODES-support-…zip`.
- **Saved files** (item 494): with less than 500 MB free on the disk NBMODES deletes the saved WAV files older than one day (never those of the last day).

## Thanks

The credits include the authors of the ideas of the **NB2** filters (NR0V, LZ2HV, DL2FW) and **ZAP** (K1JT and the WSJT Development Group) (item 467), PA1HD for the QO-100 ideas, and the testers who tried this version: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY and the others. Full list in the **Credits** chapter.

# What is new in 1.10.0

1.10.0 comes after 1.9.0, the first official release. It contains sub-profiles per callsign, the Back to CQ button, views better suited to small screens, a third experimental decoding engine, many new SDR functions, and a large piece of work to use less CPU and RAM on old PCs. Decodes, files and screen stay identical to before wherever the new function is off.

## Sub-profiles per callsign

**What they are for.** If you use several callsigns with the same station (for example IZ7NLJ from home and IZ7NLJ/P portable, or your own callsign and a club's), you can now switch from one to the other with one click, without changing configuration and **without losing the decodes** already in Band Activity. Each sub-profile has only three items: **name**, **callsign** and **grid locator**. Radio, audio and all the other settings stay the same.

**Where they are.**

- **Normal view**: a **«Profiles»** row with tabs, below the Mode and Band strips. The active tab is filled. The **«+»** button creates a new profile; the **right click** on a tab offers **Edit…** and **Delete…**. With the mouse over a tab you see «callsign · locator».
- **Compact and MSHV views**: a drop-down list in the top strip, right after the «Locators and DXCC…» button, with the name only. It is the first piece to disappear if the strip does not fit the width.
- **JTDX view** (and normal view with the strips in a column on the right): a small **▾** button in the menu bar, to the left of «Open spectrum». Its menu lists the profiles as «name · callsign», with a tick on the one in use; the tooltip says «Profile: …».
- At the bottom of the drop-down list and of the ▾ button menu there are **New profile…**, **Edit this profile…** and **Delete this profile…** (the last remaining profile cannot be deleted). Before deleting, the program asks for confirmation («Delete profile …?»).

**How to use them.**

1. Click **«+»** (or **New profile…** in the drop-down list).
2. In the «New profile» window type **Name** (for example «Portable»), **Callsign** (IZ7NLJ/P, at most 12 characters) and **Grid locator** (for example JN70, at most 10 characters).
3. Press OK. The new tab appears.
4. To change profile click the tab (or choose the name in the drop-down list). The Tx1–Tx6 messages, including the CQ in Tx6, are rebuilt with the new callsign.

**When the switch is refused.** So as not to mix two QSOs, the switch does not happen if you are transmitting, if Enable Tx or Tune is on, if a QSO is in progress, if the Log QSO window is open or if there is a finished QSO not yet logged. A «Profiles» window tells you what to do, for example «Stop transmitting before changing profile». The profile in use cannot be edited in these situations either: if one of them starts while the edit window is open, on confirmation you also see «Your changes were not saved.».

**What happens on the switch.** The Multi Answer queue and slots are cleared (so you do not answer, with the new callsign, a station that was calling the old one). PSK Reporter spots still in the queue are sent first with the old callsign. A second QSO with the same station using the new callsign goes into the log normally. To Club Log each QSO is sent with its own station callsign. If you change callsign or locator in the Settings, the active profile follows them.

**Common mistakes.**

- Confusing the sub-profiles with the old **Profiles** menu in the menu bar: that one, based on the WSJT-X Configurations, is still there and is something else (it also changes radio and audio).
- Expecting a separate ADIF file for each profile: in 1.10.0 the sub-profile changes only callsign and locator; the log stays a single one and each QSO carries its own station callsign.
- Typing the locator wrongly: the program accepts forms like «JN35» or «JN35ab».

Full description in the **Installation and first start** chapter.

## «Back to CQ» button

**What it is for.** In meteor scatter this happens often: you call CQ on your frequency, then from the KST chat or the cluster a station asks you for a sked on another frequency. After the QSO you have to go back by hand to the CQ dial and to the audio frequencies you had before. The **Back to CQ** button does it with one click.

**Where it is.** In the «Tx CQ nnn» row, right after the box; in the JTDX view next to «Tx CQ». It shows only in the modes that have the «Tx CQ» box (for example MSK144).

**How to use it.**

1. Call CQ as usual, for example in MSK144 on 144.150 MHz. When the CQ transmission starts, NBMODES stores dial and TX and RX audio frequencies by itself (only if the CQ is the first transmission on that dial).
2. IK0NHT asks you for a sked on 144.325 from the KST chat. You go there and make the QSO.
3. When the QSO is over, with TX stopped, click **Back to CQ**: the dial goes back to 144.150 and the audio frequencies go back to those of the CQ. In the status bar (in the views where it is visible) you read «Back to the CQ frequency … MHz» with the frequency.

The button **never transmits**. It is off if you have not called CQ yet, if you are transmitting or tuning, if Enable Tx is on, if you are already on the CQ frequency, or if the CQ was on another band or in another mode (change band or mode yourself first). The tooltip gives frequency, mode and audio of the stored CQ.

In the JTDX view the **«Tx CQ nnn»** box with the frequency is now visible too: before, the CQ could go out on MHz+nnn without the frequency being shown.

Full description in the **Meteor scatter** and **The main window** chapters.

## The controls of each mode, in every view (since 1.18.0)

Every control is in all the views, and those of a single mode (Q65, JT65, MSK144, FSK441, JTTY, FT8) show only in that mode. Where they are:

- **Normal and MSHV**: next to **Stop**, in the free space; those that do not fit are in the **Commands »** button.
- **Compact and 1024**: at the bottom of the **Commands** box, which scrolls. With Multi Answer, Fox or Pile-up the box is hidden: the **Commands** button next to the TX frequency lock opens it again.
- **JTDX**: next to **F Tol**, plus a row that appears only in the modes that use it.

**Multi Answer** has a button in every view, in FT8 and FT4.

## Views better suited to small screens

- **Narrower normal view** (item 320): when the window is narrow, the command card goes from about 858 to about 600 pixels. Volumes, W&P, Hunt and Watchdog go below Tx1–Tx6; Macro, Log QSO, Erase and Ignore on a second row. It happens only when the previous layout does not fit: on wide windows everything stays as in 1.9.0. At 1024×768 with the Status column next to it nothing is cut, even in German. In MSK144 the «Tx CQ / Back to CQ» row goes on a row of its own, so the card does not scroll sideways.
- **MSHV view redesigned** (item 335, on a design by IC8TEM that started from a screenshot by IZ7NLJ): «Real time» can be read in full, no empty spaces, no more rows of Mode and Band pills (duplicates of the drop-down lists in the strip), in the MS panels waterfall at 75% and curve at 25%, Band Activity at 65% and Tx messages at 35%. It fits even at 1024×740. Frequency and clock in the strip are no longer squeezed: if the instance name is long it is shortened in the middle.
- **Large frequency with wheel and click** also in the MSHV and compact views: the wheel over a digit changes that digit, elsewhere it moves by ±1 kHz; a click on the upper half of a digit raises it by one, on the lower half lowers it (the right click raises it); a click next to the digits lets you type the frequency. Useful, for example, to go back to a QSY frequency while you listen in split.
- **Larger font on small screens**: with the small screen (**Small screen** choice in *Settings › General*, «Screen (at next start):» row, or **Automatic (small below 1600x900)** on a screen below 1600×900) the default font is MS Shell Dlg 2 at **10 points** instead of 8. It applies from the next start, and only if you have not chosen a font yourself.
- **JTDX view**: the **Hide** box next to «Wanted» removes the three rows of callsigns, locators and countries of the filters (the filters stay active; the choice stays saved); if the row does not fit, «Generate Std Msgs» is shortened to **«Std msgs»**.

Full description in the **The main window** chapter.

## Decoding: what is added in 1.10.0

### New: the Sensitive engine

In FT4 it tries again the most promising signals that the other decoders did not read. Its lines come out with a grey **«?»**: check them before answering. In 1.10.0 you switched it on yourself; since 1.19 it is **always on**, with no switch. See «Sensitive engine (FT4)».

### Noise blanker against impulse noise

- **Decode › Noise blanker NB2 (with and without)** now also works in **FT4** and **Q65** (not with Q65 averaging). The program decodes the audio twice, with and without the pulses blanked, and shows only the new messages. In tests in FT4 with impulse noise the lines went from 10 to 18-19, with no false lines.
- In **FT8** the same switch adds a pulse **repair** pass at the end: in tests with impulse noise from 57 to 112 lines, identical without pulses.
- NB2 and drift recovery now also run with the **multithreaded FT8 decoder** (before, they never started).

### Compound and non-standard callsigns

- Lines like «<DL50SANTA> <7O73T> -10» are now shown; «CQ TM2024» is no longer dropped if that callsign has already been heard.
- The table of shortened callsigns (hash) is saved in `nbm_hashcalls.txt`, so after a restart a line like «IC8TEM <7O73T> -10» comes out already resolved.
- **QSO between two non-standard callsigns** (item 261, MSHV rule): for example IC8TEM/P with IK0NHT/QRP. Before, Tx1 and the report could not be encoded and the QSO stopped. It also works in Multi Answer.

### Tooltip of the ⚠ sign

With the mouse over the **⚠** sign in Band Activity, a tooltip explains why the line is doubtful: in FT8/FT4 the false-decode check judges it probably false; in the text-based meteor scatter modes a line with fewer than two callsigns is often noise. The line is only marked, never removed.

**«⚠ locator?» (from 1.18.0, item 840).** In FT8 and FT4 NBMODES checks that the locator lies in the country of the callsign, or
in the areas next to it. If it is far away, for example «IZ7NLJ DG1DBO R PB21» (a German in Antarctica), **⚠ locator?** appears
next to the country: it is almost always a false decode. The line stays where it is, but:

- it does not get the «new grid» colour;
- it is not sent to PSK Reporter;
- Multi Answer, Wait and Pounce and the automatic replies do not follow it. You can still answer with a click.

If the station is heard again in another period with the same locator, the mark goes away: this is the case of stations operating
abroad without /P. Callsigns with a slash (/P, /MM, EA8/…) and countries with few known stations are not judged. A wrong locator
inside the right country cannot be found.

Full description in the **Decoding** chapter.

## Wait and Pounce: waiting for the DX and filters

- **Separate W&P manual** (item 340): see the box in *What NBMODES is*.
- The filters **«Ignore stations worked before on band»**, **«Ignore stations worked today or yesterday»** and **«Ignore stations from Ignore List»** now work in all modes, also for the automatic answer of W&P and «CQ:» in FT8 and FT4 (before, only in MSK144 and Best S+P).
- New box **«then wait for the DX and call again when decoded»** in *Settings › General*, below «Stop TX if the DX is not decoded for:» (off by default). When the DX disappears TX stops as before, but instead of giving up NBMODES keeps waiting (orange border on Enable Tx) and calls it again as soon as it is decoded again.
- The tooltip of the **«CQ:»** drop-down reminds you that its items are for the replies to **your** CQ; to call one particular station you use the right click on Enable Tx.

All the details are in the **Wait and Pounce manual**.

## SDR and wideband listening: what is added in 1.10.0

Many ideas taken from JTSkimmer (VE3NEA), all rewritten:

- **Pause the SDR channels on the radio band while transmitting** (*File › SDR receive source…*, on by default): while you transmit, the SDR channels on the same band do not receive your signal and that muted period is not sent to the decoder.
- **Frequency correction** in ppm and a **Calibrate…** button, to correct the error of the SDR's crystal; adjustable threshold of the noise blanker on the I/Q.
- In the **Tools › HF wide listening (SDR)…** window: a **Mode** column, coloured rows (red if they call you, orange for Wanted, purple for a new DXCC), a **Clear** button and an **Alerts** box.
- **Send to other programs:** (all off by default) a **DX cluster server** on port 7300 with spots of the decoded stations, **UDP** in the WSJT-X format (for GridTracker and logging programs) and the **ALL_WIDE file**.
- **I/Q output for QMAP/MAP65**: 96 kHz of I/Q to work Q65 and JT65 in EME with QMAP or MAP65 from the same SDR.
- **MSK144 on the wideband channels**, for example «50.260 MSK144».
- More precise **SDR + radio dual listening**: lines read by both sources are marked «S+R».
- **Audio at 12 kHz** for TCI (*Settings › Radio*, off by default): less CPU if the SDR allows it.
- After a stop for **high SWR**, no automatic function turns TX back on: you have to press **Enable Tx** yourself.

Full description in the **SDR and wideband listening** chapter.

## Radio and CAT in 1.10.0

- **«Fake It»** (*Settings › Radio › Split Operation*, the WSJT-X «Fake It»): at the end of a transmission, if the radio stayed on the TX frequency (for example because of RF feedback on the CAT cable), NBMODES sends the receive frequency again.
- A CAT frequency not confirmed by the radio is sent again instead of closing the connection at once.
- **IC-9700 with split «None»**: the program no longer transmits on the VFO B frequency (a defect that was already in WSJT-X 3.3.0-beta8).
- **QO-100**: 13 cm uplink and 3 cm downlink in the log, with SAT propagation mode; **Free split** in *Tools › Crossband RX/TX (satellites, split)...* for those who use the radio only for PTT.
- **Use DAX** for FlexRadio radios (*Settings › Audio*; never tried with a real Flex).
- **CAT lost**: after the first minute one attempt every 30 seconds, with a message that suggests what to check (radio on, cable, port taken by another program).

Full description in the **Settings** and **Satellites and crossband** chapters.

## Log: OQRS extract, UDP and map

- **Extract for one station (OQRS)…**: in the log window (*File › Log › Log…*, Ctrl+Shift+G, «☰ Menu» button) choose a callsign and see all its QSOs, on every band and mode, ready to copy into the station's OQRS form or to save as ADIF or CSV.
- **Identify as WSJT-X over UDP** (*Settings › Reporting*, off by default): for logging programs that accept only WSJT-X.
- **Tools › PSK Reporter map**: opens in the browser the map of who heard you in the last 15 minutes on your band and in your mode.
- Saves and exports refuse to write over the log file itself.

Full description in the **Log and network services** chapter.

## Less CPU and less RAM

A second round of optimisation designed for old PCs, with identical decodes, files and screen (apart from the letters drawn with FreeType, a little clearer and wider):

- characters drawn with **FreeType** by default (**View › Text with FreeType (less CPU, after restart)**, Windows only); removing the tick goes back to the previous drawing;
- the late-phase callsign database takes about 11 MB instead of about 130 MB;
- no useless repaints every second; ALL.TXT written in bursts instead of line by line;
- the callsign index of the MS modes (about 20 MB) is freed after 10 minutes outside the MS modes;
- less memory for CALL3, LoTW and US states (for example the CALL3 peak drops by about 107 MB).

Description in the **Checking tools** (Resources) and **Decoding** chapters.

## About, credits and testers

The **Help › About NBMODES-IC8TEM** window now says, for each digital mode, who made the protocol, the error-correcting code and the decoder (FT8/FT4, JT65, JT4/WSPR/JT9, Q65, FST4, MSK144, SuperFox, Echo, MS modes, PI4, FT2), with the sources. The credits for superldpc go to IU8LMC (with the AVX2 unit, the NEON version and the fix for CPUs without AVX2 by 9H1SR); those for the LDPC(174,91) code, the CRC-14 and the BP+OSD decoder to K9AN, G4WJS and K1JT. There are also thanks to the testers. See the **Code provenance: who did what** and **Credits** chapters.

## Command line

The `--version`, `--help`, `--view-cfg` (folders, settings file, logs, radio, ports), `--check`, `--support-bundle` and `--force-setup` options now also work with the output sent to a file: for example `nbmodes.exe --version > version.txt` writes «NBMODES-IC8TEM 1.10.0» into the file without opening the window. Useful when you help a friend remotely.

## Translations

In the 15 new languages 2388 original WSJT-X texts have been translated, with two checks per language. In all there are 37 translation files.

# What is new in 1.9.0

1.9.0 (11 December 2026) is the **first official release** on GitHub, with packages for 64-bit and 32-bit Windows, macOS and Linux.

## Q65 and JT65 off by default

**Since 1.15.0 Q65 and JT65 are always enabled**, like the other modes: no padlock and no window. From 1.9.0 to 1.14.0 they had to be unlocked. For Q65 there are also the **Q65 presets by use** (at the bottom of the Decode menu), less RAM in long periods and the serial Multi Answer in Q65 Pile-up. See the **EME** chapter.

## Ideas from Decodium

From the study of Decodium (IU8LMC), rewritten for NBMODES:

- a new **Extras** tab in the Settings, with all items off except the saturated-input warning: higher priority for NBMODES, automatic adjustment of Vol RX, «Sound card input saturated» warning, up to 3 extra UDP destinations, RR73 repeated when the other station is weak;
- **Tools › Calibrate ALC with Tune…** (it transmits a carrier for at most 25 seconds and asks for confirmation first);
- **File › Decode history (ALL.TXT)…** (at the bottom, after Exit), with export to CSV;
- the **«Search the settings (e.g. PTT, serial port, UDP)…»** box above the Settings tabs;
- the **DXpeditions active today** (NG3K calendar, DXCAL) in the Wanted window.

## Ideas from JTDX 2.2.160

- **Settings › General › Stop TX if the DX is not decoded for:** N periods (0 = never).
- **Pause while the DX works another station** (off by default).
- Directional CQs only if they are for you; three new filters (callsigns between < >, unknown DXCC, only CQ/RR73/73).
- **Decode › FT8/FT4: decode only inside the radio RX filter** (with TCI, at the bottom of the menu).
- **Tools › QSY message...**: free text like «QSY 14080 FT4» in Tx5.

See the **Making a QSO** and **Settings** chapters.

## Settings taken from MSHV

Lines for the periods without decodes in meteor scatter, maximum number of JT65 decodes, a warning if you call a station already worked, daily copy of the log (last 14 days), folders for the copies and for the crash reports, export and import of the settings, warnings on ALC and power, «Send 73 after RR73». See the **Log and network services** and **Meteor scatter** chapters.

## Meteor scatter in 1.9.0

- **Second FSK441 decoder (N)**, optional and off by default (*Settings › General*): lines found only by it are marked «(N)».
- JT6M, JTMS, ISCAT and MSKMS with reports as in FSK441; **Tools › MS macros (as MSHV)…** and a **Macro** button next to «Generate Std Msgs».
- Much lighter MS display (from 37 to 0.3 ms per drawing) and an «Also MSK144» box in FSK441, JTMS and ISCAT.

See the **Meteor scatter** chapter.

## Interface in 1.9.0

- The card in the right-hand column is called **Receive options** and its button **Decoders** (before, «Decode» and «Filters», which were confused with the big Decode button).
- In the compact view, the mouse on the DX Call shows a tooltip with DXCC, zones, distance and QSOs already made; there is also **HamQTH** access.
- The strip of the MSHV view gives up pieces like the compact one: full frequency even in German at 960 pixels.
- Wideband listening with TCI: the I/Q stream starts even with wideband listening alone and reconnects by itself.

# What is new in 1.8.0

1.8.0 (11 December 2026) gathers the work of the night between 10 and 11 December. It was given to IC8TEM as a test installer; its new features reached the public with 1.9.0.

## Views and frequency

- **Compact view**: the right-hand column can be widened by dragging the divider.
- **JTDX view** redone: W&P and DXCC… in the «Generate Std Msgs» row, buttons in pairs below Enable Tx, vertical Vol TX next to the S-meter.
- **Frequency** (idea by IK0NHT): click the upper or lower half of a digit to raise or lower it, click next to the digits to type the frequency; smaller frequency and clock (from 24 to 18 points).

## Decoding and meteor scatter

- FT8: sync search on all bins (about +1.9% true lines with +0.4% CPU).
- **FSK441**: summing of weak pings with lines marked «★» (idea from FSK441-PLUS by GW4WND); CW ID with the 73, QSY between 144.360 and 144.370, timed sked, ping duration and type, spots to PSK Reporter, sked from the KST chat.
- DXCC filters also in MSK144; correct name for MSK144 WAV files.

## Queue, Multi Answer and Hunt

- SNR trend in the Multi Answer and Hunt queue; with equal score the more open path wins.
- «only DXCC not confirmed on LoTW» choice.
- **Band rotation listening (RX only)**, in *Accessories › FT8/FT4* (with its options in **Band rotation listening (RX only)…**).

See the **Multi Answer** and **Hunt W&P+** chapters.

## New tools

- **TX in the widest free gap** (Ctrl+Shift+T, at the bottom of the Tools menu): moves the TX frequency to the middle of the widest free stretch between 250 and 2950 Hz, looking at the decodes of the last 4 periods; only in FT8 and FT4 and only when you ask for it (idea from sBITX, VU3EXH).
- **Missed CQs…** (*Accessories › Windows*): lists who called CQ and is not in your log on that band, with the last SNR and how many times you heard them; it collects only while the window is open.
- **Halt Tx when SWR stays above** a threshold for a certain number of seconds (*Settings › Radio*).
- **Hide fixed carriers (learned mask)**, in *View › Appearance › Waterfall and spectrum drawing*.
- **Lock TX between instances…** (at the bottom of the Tools menu): two or more NBMODES (started with `--rig-name`) that share antenna, amplifier or band never transmit together, if you put them in the same lock group.
- A single list of radios, with native Icom, Kenwood and Yaesu CAT (*Settings › Radio*).

## Log, support and checks

- More robust upload to Club Log and QRZ: it stops if the credentials are refused and retries by itself (ideas by IK2JUB); Wavelog queue that survives from one start to the next.
- **Club Log DXCC status and Telegram alerts…** in *File › Log › Log upload (QRZ, Club Log)*: alerts for ATNO and new band.
- **Create support package…** (Help menu) and the `--support-bundle` option.
- **Station check…** (at the bottom of the Help menu) and the `--check` option.
- **Reset what the neural networks have learned…** (at the bottom of the Help menu); the neural networks use at most 5% of the CPU.
- **POTA** button in the DX cluster window.
- `--force-setup` and `--view-cfg` options on the command line.
- Credits in the About window and the `docs/PROVENIENZA.md` file; build guide `docs/COMPILARE.md`.

# What is new in 1.7.0

- **Less CPU when idle**: the red warning box no longer repaints continuously; when idle nbmodes drops from about 57-81% of a core to under 1% (FT8, FT4, MSK144, Q65). The decoder start waits up to 30 s if the PC is busy.
- **Automatic Hound**: with a Fox on the band NBMODES switches to Hound and goes back to normal FT8 after the RR73; the Fox queue is shown in «Queues and lists».
- **Call lock on a callsign**: right click on «Enable Tx» with the DX Call filled in: as soon as that callsign is decoded (even if the filters hide it) NBMODES calls it for the Tx watchdog time, then goes back to waiting; another right click cancels.
- **Wanted**: automatic call on CQ from the callsigns in the Wanted list.
- **More answers to my CQ** without Multi Answer: new «CQ: DXCC+Dist» choice.
- **Power slider via CAT** next to Vol TX, only if the radio allows it (it writes only when you move it).
- **«Smart» noise blanker** on the SDR path (*File › SDR receive source…*), off by default.
- **More robust TCI**: if the server drops, it retries every 5 s and reconnects by itself.
- **New DXCC / ATNO** from the local log, with a Windows notification without sound (*Settings › Notifications*, off by default).
- **Callsign info** (View): country, zones, distance, QSOs already made, «new on the band».
- **«Stations calling me under the TX box»** (View, off by default) and a «who calls me» strip with nothing cut off.
- **Long tooltips** that wrap, in every window; **Settings** with no horizontal scrolling at 1366×768.
- **Languages**: 8 new languages (Czech, Greek, Korean, Lithuanian, Norwegian, Dutch, Romanian, Slovak).
- **Compact view**: two instances at 1366×768, top strip that adapts to the width, Vol RX from −60 dB.
- **Single-thread FT8** lighter (4-13% less CPU, same decodes); Airscatter with a cache per locator; FSK441 from file; clock warning on two lines.

# What is new in 1.6.0

- **TX corrected while on the air** (item 0): if the late phase finds the DX reply while you are transmitting, the message changes at once while there is still time, otherwise in the next period.
- **Clock** (item 2): warning in Band Activity when the PC clock is off, and DT correction.
- **Log on my RR73** (item 5): the QSO goes into the log when my RR73 starts, with no duplicates.
- **«Who calls me»** (item 8) always visible in Band Activity, also with the Filters.
- **MSK144** (item 9): «Sum frames within a ping» switch (*Decode › MSK144 decoders*).
- **FSK441** (item 10): IARU auto-sequence as in MSHV, report from the pings, logging at RRR + 73.
- **Bands** (item 18): in *Settings › Frequencies* bands are shown or hidden, as in MSHV.
- **Automatic reconnection** (item 31): CAT and sound card reconnect by themselves, with no windows.
- **A few missing audio blocks** (item 55): the FT8/FT4 period is decoded anyway, as in JTDX.
- **Two instances side by side** (item 60): lower compact view for two windows side by side at 1920×1080, with Multi Answer.
- **MSHV in parallel** (item 84): copy check before start; MSHV layout with the waterfall at 40%.
- **JTDX view**: CL, AutoTX and Tx/Rx Split.
- **Filters** (item 86): right click on the Filters button of the compact view for the general options; **Locators and DXCC…** button; the current DX always stays visible.
- **Repeats without answer**: «then CQ» box; when off, TX stops.
- **Call lock on a callsign** (item 90) and **W&P** button in all views (item 99), with the **«CQ:»** choice also in the menu (**☰ › Automation › Answer to CQ (CQ:)**, item 101). Many check boxes that used to be only in the Receive options card are also in the Decode and Tools menus. Everything is explained in the **Wait and Pounce manual**.
- **Answer everyone who replies to my CQ** (item 133): the **When I call CQ, answer everyone (also already in the log, on this or other bands)** check box in the Hunt W&P+ options and in the menu, off at first.
- **Auto-sequence**: to «MYCALL DX R locator» Tx4 always answers RR73.
- **Meteor scatter**: a-priori MS recogniser (item 23); suspicious lines in grey with ⚠ (item 24).
- **Updates** (item 29): «development» channel for the development builds.
- **Translations and manual** (items 14 and 46): new strings and manual in 19 languages.

# What is new in 1.5.0

- **MSHV view** (*View › Main window arrangement › MSHV view*): a single window like MSHV, with the MS display inside the window, Band Activity and Rx Frequency side by side.
- **Icom LAN**: «Icom LAN» radio in *Settings › Radio*: CAT, PTT and audio over the network cable, with no sound card and no USB cable. *Not yet tested with a real radio.*
- **Single Filters window**: the WSJT-X Filters tab becomes part of the NBMODES Filters window.
- **Meteor scatter**: «Fast Graph» becomes *View › Meteor scatter display*, with the «White line level» slider; decoding a click on the display no longer freezes the window.
- **MSK144**: every ping goes at once to both the WSJT-X and the MSHV decoders; «Automatic» always uses both.
- **New KST chat**: room drop-down, filters by distance, «For me», «Only QRV in the mode», «Hide worked».
- **Decodes like JTDX 2.2.160**: default colours taken from JTDX, readable text on coloured lines also after a change of theme.
- **Menus** reordered; benchmarks in *Tools › Tests and comparisons*.
- **Verbose log**: the file keeps only the last day, the rest goes to the archive (*File › Verbose log*).
- **EME**: Doppler compared with MSHV and with an independent calculation; Q65-60D and Echo tested with simulated signals.

# What is new in 1.4.1 and 1.4.2

- **JTDX-style decodes**: DT in a single column, LoTW dot, country and a-priori tag (a1…a9, (L)); something new (DXCC, grid, prefix, callsign) colours the whole line, in bold.
- **Compact view**: frequency, clock and «TX 00/30» in the top strip; six big buttons in a 2×3 grid; **Filters** button (click = on/off, right click = filters window).
- **«Mauve» theme** in *View › Appearance › Theme*.
- **Callsign info** (*View › Callsign info…*): DXCC, continent, zones, distance, azimuth and QSOs already made; QRZ.com box with the XML login (password in the system keychain).
- **FT8 as in JTDX 2.2.160**: *Decode › FT8 AGC compensation* (off by default: switch it on only with the radio's AGC on) and automatic DT center.
- **Multi Answer**: with more RR73s than slots only the QSOs whose RR73 really goes on the air are logged.
- **CALL3.TXT**: a single file with more than 1.3 million callsigns, and the **DM4X** cluster to correct the locators.
- **FT8 Activity**: day and time in UTC, ADIF extract to send at the end of the evening.
- **Wideband listening**: the Frequencies field also accepts «7.074.000», «14074 kHz», «28.074FT4».
- **EME**: Tx Shift up to ±999.999 MHz in 1 kHz steps.
- **Linux**: first packages for Arch Linux.

# Installation and first start

This chapter explains how to install NBMODES, what happens the first time you open it and how to set up profiles for
one or more callsigns. If you already use WSJT-X or JTDX, most of the settings can be imported: you do not need to
type them again by hand.

## Before installing: what you need

NBMODES is designed for old PCs too. It works with:

- **Windows 7 SP1, 8.1, 10 and 11, 64-bit** (main package);
- **32-bit Windows** (separate package, meant for 32-bit Windows 7; it is one of the new packages and still needs more
  testing);
- **Linux** and **macOS**: newer packages, still to be tested well (see below).

4 GB of RAM and 2 cores are enough. On slow PCs NBMODES reduces the decoder's work by itself when needed (the decoding
chapter explains this).

> **Windows 7 and 8.1, 64-bit: the Universal C Runtime is needed.** The 64-bit program needs the Windows file
> `ucrtbase.dll`. Windows 10 and 11 already have it. On Windows 7 SP1 and 8.1 it comes with the **KB2999226** update
> from Windows Update, or with Microsoft's «Visual C++ Redistributable 2015-2022 x64». If it is missing, the installer
> says so before copying the files and asks whether to continue anyway: without that file NBMODES does not start. It is
> best to answer **No**, install the update and run the installer again.
>
> The **32-bit** package does not need the Universal C Runtime: it also runs on a Windows 7 without KB2999226.

## Installing on Windows

1. Download the installer. Its name looks like `NBMODES-IC8TEM-<version>-windows-x64-setup.exe` (64-bit) or
   `NBMODES-IC8TEM-<version>-windows-x86-setup.exe` (32-bit).
2. Double-click the file and follow the steps. The installer is not signed with the WSJT-X project certificate: that
   signature is only for the official WSJT-X.
3. At the end start **NBMODES-IC8TEM** from the Start menu.

NBMODES installs **next to** WSJT-X and JTDX without touching them. The program names are different (`nbmodes`,
`nbmodes-decoder`, `nbmodes-wsprd`) and folders, settings and logs are separate: you can keep all three programs on the
same PC and use them in turn.

> **What is not in the installer.** The SDRplay API and the ExtIO DLLs are not included: if you need them to receive
> from an SDR, install them from the manufacturers' sites; NBMODES uses them only if it finds them. Since 1.12.0 there
> are instead, for the IC-7610, FTDI's FTD3XXWU.dll and, in the `drivers` folder, Icom's packages (see «IC-7610 direct»).

## Linux and macOS (packages to be tested)

These are the first packages for these systems and they still need testing: confirmations from users are needed.

| System | Package | How to install |
|---|---|---|
| Ubuntu, Debian and derivatives (x86_64) | `nbmodes-ic8tem_<version>_amd64.deb` | with the package manager; everything goes into `/opt/nbmodes-ic8tem`, start it with `nbmodes` or from the menu |
| Recent Linux (x86_64), with glibc 2.35 or newer (such as Ubuntu 22.04 and later) | `NBMODES-IC8TEM-<version>-x86_64.AppImage` | a single file with everything inside: make it executable and start it |
| Arch Linux, Manjaro, EndeavourOS (x86_64; also Arch Linux ARM aarch64) | `nbmodes-ic8tem-<version>-…-<arch>.pkg.tar.zst` | `sudo pacman -U` followed by the file name; everything in `/opt/nbmodes-ic8tem`, with its own Qt 5.15 and Hamlib 4.7 |
| Arch, portable version | `nbmodes-ic8tem-<version>-<arch>-portatile.tar.gz` | extract the archive and start `./nbmodes.sh`; the system libraries needed are listed in `LEGGIMI.txt` |
| macOS with Apple Silicon (M1 and later), macOS 11 or newer | `NBMODES-IC8TEM-<version>-macos-arm64.dmg` | open the .dmg and drag the app into the Applications folder |
| macOS with Intel, macOS 10.13 or newer | `NBMODES-IC8TEM-<version>-macos-x86_64.dmg` | as above |

> **Linux, CAT serial port.** On Arch the user must be in the `uucp` group:
> `sudo usermod -aG uucp $USER`, then log out and log in again.
>
> **macOS, first start.** NBMODES has no Apple certificate, so macOS blocks the first start of every version you
> download. Nothing is broken: you have to allow it once. Copy the app to Applications and open it from there, not from
> the .dmg.
>
> - **macOS 15 (Sequoia) and later**, 26 and 27 included: double-click the app and in the warning press **Done**, not
>   «Move to Trash». Then Apple menu › **System Settings** › **Privacy & Security**, scroll down to **Security**, press
>   **Open Anyway** and confirm with your Mac password. The button stays for about an hour: if it is not there, try to
>   open the app again.
> - **macOS 10.13 to 14 (Sonoma)**: in the Finder, in Applications, right-click the app › **Open** › **Open**. If «Open»
>   is not there, press **Open Anyway** in System Preferences › Security & Privacy › General (macOS 13 and 14: System
>   Settings › Privacy & Security).
>
> If macOS says the app is **damaged**, download the .dmg again. If it still says so, from the Terminal:
> `xattr -dr com.apple.quarantine /Applications/NBMODES-IC8TEM.app`
>
> **macOS, microphone.** For macOS the sound card of your radio is a microphone too: when it asks for permission answer
> yes, otherwise NBMODES receives nothing. You can change it later in Privacy & Security › **Microphone** (up to macOS 12:
> Security & Privacy › Privacy › **Microphone**). After an update macOS may ask again.

### Updates on Linux from the distribution update manager

On Linux NBMODES does not update itself as it does on Windows. You only need to add the NBMODES repository **once**:
after that, new versions appear in your distribution's update manager (Ubuntu and Mint Update Manager, Software
Updater, Pamac) together with the other programs. The page <https://ic8tem.github.io/NBMODES-IC8TEM/> shows the same
commands, the version in the repository and the key fingerprint.

**Ubuntu, Linux Mint, Debian and derivatives (apt).** Open a terminal and paste one line at a time:

```bash
sudo install -d -m 0755 /etc/apt/keyrings
curl -fsSL https://ic8tem.github.io/NBMODES-IC8TEM/apt/nbmodes-ic8tem.gpg | sudo tee /etc/apt/keyrings/nbmodes-ic8tem.gpg > /dev/null
printf 'Types: deb\nURIs: https://ic8tem.github.io/NBMODES-IC8TEM/apt\nSuites: stable\nComponents: main\nArchitectures: amd64\nSigned-By: /etc/apt/keyrings/nbmodes-ic8tem.gpg\n' | sudo tee /etc/apt/sources.list.d/nbmodes-ic8tem.sources
sudo apt update
sudo apt install nbmodes-ic8tem
```

If `curl` is missing: `sudo apt install curl`. If you already installed the .deb by hand, `apt install` keeps it and
updates it from then on. The `.sources` file works from Ubuntu 20.04 and Mint 20 onwards. On older systems use a line
in `/etc/apt/sources.list.d/nbmodes-ic8tem.list` instead:

```bash
echo "deb [arch=amd64 signed-by=/etc/apt/keyrings/nbmodes-ic8tem.gpg] https://ic8tem.github.io/NBMODES-IC8TEM/apt stable main" | sudo tee /etc/apt/sources.list.d/nbmodes-ic8tem.list
```

From then on updates arrive with Update Manager or with `sudo apt update && sudo apt upgrade`.

**Arch Linux, Manjaro, EndeavourOS (pacman).** The key fingerprint is on the repository page: write it in place of
`FINGERPRINT`.

```bash
curl -fsSL https://ic8tem.github.io/NBMODES-IC8TEM/apt/nbmodes-ic8tem.asc | sudo pacman-key --add -
sudo pacman-key --lsign-key FINGERPRINT
printf '\n[nbmodes-ic8tem]\nSigLevel = Required DatabaseRequired\nServer = https://ic8tem.github.io/NBMODES-IC8TEM/arch/$arch\n' | sudo tee -a /etc/pacman.conf
sudo pacman -Syu nbmodes-ic8tem
```

Then updates arrive with `sudo pacman -Syu` or with Pamac. The repository only has the x86_64 package: Arch Linux ARM
users keep installing the release file by hand.

**AppImage.** Update it with **AppImageUpdate** or **Gear Lever**, which download only the parts that changed. The
AppImages up to 1.12.0 do not carry the update information: download the next version by hand once.

In the **Help › Automatic updates…** window NBMODES recognises where you installed it from and tells you what updates
it. It downloads nothing and does not touch `/opt/nbmodes-ic8tem`, so it never clashes with apt or pacman.

## The automatic check (Acceptance tests)

The first time you open **each new version**, after about 8 seconds NBMODES runs a small check of your station by
itself. It **never transmits** and changes nothing: it only reads and tests. It checks:

- that its working folders can be written;
- that the `CALL3.TXT` file is there (if it is missing, it tells you to download it from **File › Lists and
  databases**);
- that the decoder is present next to the program;
- that the chosen sound cards (input and output) are connected and accept 48 kHz at 16 bit (with the radio's TCI audio
  this step counts as fine);
- that a radio for CAT is chosen in the Settings (it only checks the choice, it does not open the port);
- that the PC can find the services it uses on the network (LoTW, PSK Reporter, the country list): it only checks that
  their names are found, without connecting.

**What you see:** if everything is fine, nothing. If something needs fixing, a red box appears in the main window with
«Acceptance tests: N OK, M warnings» and the list of problems. Each line of the check goes into the detailed log with the
word `COLLAUDO`: that is what anyone helping you will ask you to send.

You can run the check again whenever you like from **Tools › Tests and comparisons › Acceptance tests**: this time a
window with the summary appears at the end.

**Example.** IK0NHT updates NBMODES to the new version, but has left the USB audio interface unplugged. After about 8
seconds the red box says for example «audio input: «USB Audio CODEC» is not connected». He plugs the interface back in,
checks the sound card in **File › Settings › Audio** and runs the test again from **Tools › Tests and comparisons ›
Acceptance tests**: now everything is OK.

## The start screen and the main window at first start

While NBMODES starts, the **start screen** appears. If you tick **Do not show this again** you no longer see it, but
since 1.11.0 it shows up again **once with every new version**. Now the box always takes the click: the start screen
hides by itself when a window that asks for an answer opens. To see it again whenever you want: **☰ › Help › Show the start screen again** (it appears at the next start).

**The news, only once.** At the first start of a new version a small window with the news also appears, with the **Open the manual** button. It does not appear again until another version comes out, it never appears together with the welcome window of the first start (in that case it waits for the next start) and never with `--force-setup`.

At first start (when there is no saved position yet) the main window opens **maximized** to the full screen. After
that it opens again as it was when closed.

## The welcome window (first start)

On the first start, about 2.5 seconds after the program opens, the **«Welcome to NBMODES-IC8TEM»** window appears. It
guides you through the three things to do at once: bring in your log, bring in your settings, check station and audio.

### 1. Importing the log

The NBMODES log starts **empty**. If you import the QSOs from your station log, «worked before» and the decode colors
are right from the very first minute. The window has three buttons:

- **Import from QLog**
- **Import from Log4OM**
- **Import from ADIF file** (fine for any logging program that can export to ADIF)

The other program's database is **only read**, never changed. Other sources (KLog, PyQSO, CQRLOG, another SQLite log)
are found later in **File › Log › Import QSOs**.

**CQRLOG** has two cases. From version 4.0 the log is a `.cqrlog` file: use **From another SQLite logbook…** and choose that
file. Up to 3.x the log is in MySQL: use **From CQRLOG…** with CQRLOG open or, if it does not connect, export an ADIF.

> **If you already imported with 1.17.0 or an earlier version.** From CQRLOG and from another SQLite logbook the day and time could
> be wrong: remove those QSOs from the log before importing them again, otherwise you will find them twice. From Log4OM the frequency was wrong (14074 MHz instead
> of 14.074): importing again makes no duplicates, but the QSOs already in the log keep the old frequency.

QSOs without a band take it from the frequency (since 1.19.0). If the frequency is missing too the QSO is skipped, and the final
message says how many there are.

Below there is **Use the ADIF of another program without copying it…**: NBMODES reads the log of WSJT-X, JTDX, MSHV or
of your station and counts it for «worked before», without bringing it into its own log. It is a choice: if you do not need
it, leave it alone. See **Log and LoTW** in the settings chapter.

### 2. Importing the settings from WSJT-X, JTDX or MSHV

If WSJT-X, JTDX or MSHV are on the PC, the window says so («Settings of other programs found on this computer: …») and
shows the **Import settings from WSJT-X / JTDX / MSHV** button. You can bring in callsign, locator, audio, radio (CAT)
and UDP.

1. Press **Import settings from WSJT-X / JTDX / MSHV**.
2. Choose from the drop-down at the top the program to import from (or **Other .ini file…** or **MSHV folder…**).
3. Look at the table (columns **Parameter**, **NBMODES now**, **Imported**, **Note**): for each item you see the
   current value and the one that would be imported. Only the safe items that differ are ticked; untick anything you do
   not want.
4. Press **Import selected**. Callsign, locator, audio, radio (CAT) and UDP **are not saved yet**: they end up already
   filled in in the Settings. Some items instead (for example the JTDX settings groups) are saved at once or set aside
   for the next start: the final message says which.
5. Press **Open settings** in the welcome window, check the values and press **OK** to keep them.

The other programs' files are first copied and then read from the copy: nothing is deleted or moved.

**Several WSJT-X configurations (since 1.19.0).** If you have more than one configuration in WSJT-X, press **Configurations as
profiles…**: a list shows them with callsign, radio and sound card input. The ones you tick become **full profiles** of NBMODES, each
with its own radio, audio, callsign, UDP, mode and frequency; colours, filters and the rest are copied from the profile in use, which
does not change. The first time you use one, check the radio and the PTT in the Settings.

**What is taken from JTDX (since 1.11.0).** Besides callsign, locator (also with 8 characters), audio, radio and UDP:

- **both colour sets** of JTDX, the light one and the dark one, which go into the «light theme» and «dark theme» sets of
  **Settings › Notifications**, with the **RR73/73** box;
  if in JTDX «worked before» was still the default green, the dark set gets a lighter one, because it could not be read on
  black (since 1.19.0). A colour you chose yourself stays as it is;
- the «hide messages» filters **free text**, **contest** and **telemetry** and «hide my continent» (which turns the
  Filters on only if you had not already prepared others);
- the JTDX **Wanted** lists (callsigns, prefixes with `*`, locators), which are added to **Wanted** at the next start
  without removing the ones you had, with «remove after logging»;
- the JTDX **Wanted countries**: each prefix becomes the country name from cty.dat, also the WAE entities (IS0 Sardinia,
  IT9 Sicily); the prefixes with the asterisk («*IT9», «*TA1») are now recognized;
- the JTDX filters that **hide** callsigns or countries, but only if they were on in JTDX: the callsigns go into the
  **Ignore List** (and **Hide stations from Ignore List** is turned on, but only if the list was empty: if it already had callsigns, you turn it on yourself), the countries into the **DXCC** «hide» row of the
  Filters; the entities that are only WAE are dropped and the summary says so;
- the JTDX «hide transmitted messages», which turns on **Hide partially transmitted messages**;
- the number of FT8 passes (from 1 to 3): `NFT8Passes` of JTDX counts (from rc8), or else `NFT8Cycles` in the files of
  older versions;
- from the decoder, besides the passes: mode in use (FT8, FT4…), depth, number of FT8 threads, **Decoder sensitivity** and
  **QSO RX freq sensitivity**, wideband DX Call search, hidden FT8 dupes, **SWL**, **Decode after EME delay** and decoding
  only inside the radio RX filter (**JTDX: Decoder** row of the table);
- with the JTDX TCI audio, **TCI audio RX** and **TCI audio TX** are turned on together (before, the radio did not
  modulate).

Not taken: passwords, tokens and keys; the sound alerts, because NBMODES never plays them (see «Beeps and alert sounds» in the
**Colors, notifications and filters** chapter); the «Wanted» states; the word filter; «CQ only», the timed bands, the automatic answer rules, the contest profiles and
the other JTDX decoder settings (for example `Aggressive` and `nTrials`, which have a different scale). In the detailed
log one line says how many keys were in the file, how many were imported and
how many ignored. To see which values were dropped, rest the mouse on the **JTDX values out of range for NBMODES** row of the
window; for countries it also says why. What you have to switch on yourself (the Filters, the ignore list) is written with a ⚠
in the row of its group (since the version after 1.12.0, in the language of the program).

> **Warning:** if you close the welcome window with **Later**, the imported values that were meant to go into the
> Settings are discarded.
> Importing is still available in **File › Import settings from WSJT-X / JTDX / MSHV…**.
> When you press OK in the Settings the radio reconnects: check the PTT before transmitting.

### 3. Checking callsign, locator, radio and audio

- If no input sound card has been chosen, the window shows a warning: without audio nothing is decoded. The sound card
  is chosen in **Settings › Audio** (or you use the radio's TCI audio).
- The **Open settings** button opens the Settings at once to complete callsign, locator, radio (CAT) and audio.
- **Later** closes the window: you can do everything afterwards.

At the bottom of the window there is also a reminder about **multiple instances** (see «Several radios on the same PC»
below).

> **To see the welcome window again** start the program with `--force-setup` (for example
> `nbmodes.exe --force-setup`). It deletes nothing: it only reopens this window, once.

## Guided reconfiguration

**Where:** **File › Guided reconfiguration…**

**What it is for:** going through all the important settings, in order, without forgetting one. Useful after changing
radio, audio interface or PC.

The guide has six steps. Each step is a small window «Guided reconfiguration — step N of 6»:

| Step | What to check | Tab that opens |
|---|---|---|
| 1. Callsign and locator | your callsign and Maidenhead locator | General |
| 2. Sound cards | input and output sound cards, sample rate | Audio |
| 3. Radio and CAT | radio model, CAT port, PTT method | Radio |
| 4. Bands and frequencies | working frequencies and the bands you use | Frequencies |
| 5. Advanced (optional) | special operating activities, decoding, waterfall | Advanced |
| 6. Import your log (optional) | QSOs from another log, for a correct «worked before» | ADIF import |

Up to 1.12.0 step 5 opened the **Notifications** tab by mistake.

How to use it:

1. Press **Open settings…** (at the last step **Import QSOs…**): the tab of that step opens.
2. Check, correct and close with **OK**. You come back to the same step.
3. Press **Next** to go on, **Back** to go back, **Finish** at the last step. **Cancel** leaves at any time.

## Several radios on the same PC: instances

If you have several radios or stations (for example HF, VHF/UHF and QO-100 with the SDR) you can open **several NBMODES
at once**, one per radio. Each has its own settings, its own log and its own color.

1. Create a second NBMODES shortcut on the desktop.
2. In the shortcut properties add `--rig-name=NAME` (or `-r "NAME"`) at the end of the target, for example
   `nbmodes.exe -r "IC-9700"`. The name cannot contain `\ / , : * ? " < > |`.
3. Start that shortcut: the first time it starts like a new program, with its own welcome window.

If you open NBMODES when it is already open, it asks you for the name of the second instance. From 1.18.0, if the name is
not valid or that instance is already open, the window says so and you can type it again (before, the program closed
without a word).

The instance name is shown in the top strip of the compact and MSHV views, with a dot in its color. The color is chosen
in **View › Instance color…**.

> **Instances or profiles?** An instance is a second program: you need it to use **two radios at the same time**. If you
> use them one at a time, a **full profile** (radio, audio and all the settings) is enough; if only the callsign changes
> (home, portable, club) with the same radio, use the **sub-profiles**. Both are described below: they do not open a
> second program, which matters on PCs with 4 GB of RAM.

## Checking the installation without opening the program

Some start options help you find out where NBMODES keeps its files, without opening the main window:

- `nbmodes.exe --version` prints the version;
- `nbmodes.exe --view-cfg` tells you where the settings (.ini), logs, crash reports and `CALL3.TXT` are, which radio,
  callsign and locator are set and which serial ports there are;
- `nbmodes.exe --check` checks the station (COM ports, sound cards, other radio programs, Windows clock) and only
  reads.

For another instance add `--rig-name=NAME`. If you redirect the output to a file (`nbmodes.exe --version > version.txt`)
the text goes into the file. The details are in the «Checking tools» chapter.

## Common installation mistakes

- **NBMODES does not start and Windows says a DLL is missing (Windows 7 or 8.1, 64-bit):** the Universal C Runtime is
  missing. Install KB2999226 or the Visual C++ Redistributable 2015-2022 x64, or use the 32-bit package.
- **No decodes after the first start:** almost always the input sound card is not chosen or is wrong. Look at the
  **Audio** row of the **Status** card and at the red box.
- **I pressed «Later» and the imported settings are gone:** this is intended. Run **File › Import settings from WSJT-X
  / JTDX / MSHV…** again and this time confirm with OK in the Settings.
- **Wrong «worked before»:** the NBMODES log starts empty. Import your log from **File › Log › Import QSOs**.

## Station profiles

Profiles take the station from one situation to another with one click. There are **two kinds**, in the same menu:

| | «Callsign and grid locator» (sub-profiles, since 1.10.0) | «Radio, audio and settings» (full profiles, since 1.13.0) |
|---|---|---|
| What changes | **only** callsign and locator | **everything**: radio, CAT, audio, mode, every setting, and callsign and locator too |
| The window | stays open: the change is immediate | closes and opens again in a few seconds |
| The decodes on the screen | stay | stay |
| When to use it | same radio, different callsigns (home, /P, club) | different radios or sound cards, one at a time |

The menu is the same everywhere: the profile pill in the blue bar, the button with the profile name and «▾», the
drop-down and **☰ › Profiles**. To use two radios **at the same time** you need two instances (see «Several radios on the
same PC: instances»).

## Sub-profiles per callsign (new in 1.10.0)

**What they are for.** If you use the same radio with several callsigns — your home one and your portable one (IC8TEM
and IC8TEM/P), or yours and a club's — one click switches from one to the other. Each sub-profile has three pieces of
data: **name**, **callsign** and **locator**. Everything else (radio, audio, CAT, colors, filters, decoding options)
stays as it is.

**The handiest part:** switching does not rebuild the window. The lines already in Band activity stay where they are,
reception does not stop and you do not have to wait for the end of the period.

### Where to find them

It depends on the view you use:

| View | How they look | How to switch |
|---|---|---|
| **Normal view** | since 1.11.0 a **pill with the profile name and «▾»** in the blue bar at the top, right after the title, with the **«+»** button next to it (the «Profiles» row with the tabs is gone). If the blue bar is too narrow (window below about 900 pixels) the pill gives way to a button with the profile name in the bottom strip, next to «Report a problem» | from the menu of the pill or of the button |
| **Compact view** | a **drop-down** in the top strip, if there is room, and (since 1.11.0) a **button with the profile name and «▾»** in the bottom strip; the strip is hidden only in very low windows (for example 1366×768 with Windows at 125%), and there **☰ › Profiles** remains | from the drop-down or from the button's menu |
| **JTDX view** | the **profile pill** in the blue bar at the top, as in the normal view; if there is no room, a **button with the profile name and «▾»** in the status bar at the bottom | from the menu of the pill or of the button |
| **MSHV view** | the drop-down in the top strip, if there is room; this view has no bottom strip, so no button there | from the drop-down, or from **☰ › Profiles** |
| **1024 view** | the drop-down in the top strip only if there is room (at 1024×768 there is none); the bottom strip, with the button, is not shown in this view | from **☰ › Profiles**, or from the drop-down |
| **Bands and modes on the right** | the pill in the blue bar, as in the normal view | from the pill's menu |

On the pill and on the button with the name the tooltip says «Profile: …» with the active profile; on the button, names longer than 14 characters are shortened.

In every view, at any time, the profiles can also be chosen from **☰ › Profiles**.

In the menu, under the title **«Callsign and grid locator»**, there are the sub-profiles (the tick is on the active one) and three
items: **New profile…**, **Edit this profile…** and **Delete this profile…** (the last one only if there are at least two profiles).
Further down, under **«Radio, audio and settings»**, there are the full profiles, described below. If there is more than one full
profile, the pill and the button show both names, for example «Portable · IC-9700».

### The first profile

You do not have to create it. On the first start of 1.10.0 NBMODES creates a single profile with the callsign and
locator you have in the Settings; the profile name is the callsign itself (or «Profile 1» if the callsign is still
empty).

### Creating a sub-profile

1. In the normal view and in the JTDX view press **«+»** next to the profile pill in the blue bar (tooltip: «New
   profile: name, callsign and grid locator»). Otherwise open the drop-down (or the menu of the pill or of the button
   with the profile name) and choose **New profile…**.
2. The **«New profile»** window opens with three fields:
   - **Name**: what you want to call it (for example «Portable»). It must differ from the others, even just in capital
     and small letters.
   - **Callsign**: 3 to 12 characters; letters, digits and «/» (the «/» not at the start or at the end). It must contain
     at least one letter and one digit.
   - **Grid locator**: 4, 6, 8 or 10 characters (JN35, JN35ab, …). It cannot be left empty.
   From 1.18.0 callsign and locator are already filled in: change what you need.
3. Press **OK**. The new profile appears in the pill's menu (and in the drop-down and in the menu of the button with the
   profile name) but **does not become active** by itself: to use it, choose it from the list.

The callsign is written in capitals and the locator in the right form (JN35ab) even if you type it differently.

**Do you want a profile for another radio** (for example «IC-9700» and «FTDX-10»)? This is not the one: here only the
callsign and the locator change. From 1.18.0 the **Profile for another radio…** button in the same window takes you to
the creation of a **full profile**, with the name already filled in (see «Full profiles» below).

If something is wrong, the reason appears in red under the fields and the window stays open:

| Message | What to do |
|---|---|
| «Enter a name.» | give the profile a name |
| «That name is already used.» | choose a different name |
| «Enter a valid callsign.» | check the length (3 to 12) and the characters of the callsign |
| «Enter a grid locator like JN35 or JN35ab.» | type a complete locator of 4, 6, 8 or 10 characters |
| «The profile … already has this callsign and this grid locator.» | change the callsign or the locator; for another radio press **Profile for another radio…** |

### Switching profile

1. Make sure you are not transmitting and do not have a QSO half done (see the table below).
2. Open the menu of the profile pill (or the drop-down, or the menu of the button with the profile name) and choose the profile.
3. The pill shows the new name: from now on callsign and locator are those of the profile.

The detailed log keeps a line `PROFILO: cambio a …, le decodifiche restano`.

### When switching is refused

Changing callsign in the middle of a QSO would ruin it. So, if NBMODES is busy, the switch is refused and a
**«Profiles»** window gives the reason. The active profile stays the previous one.

| Message | Why | What to do |
|---|---|---|
| «Stop transmitting before changing profile» | you are transmitting | wait for the end of the transmission or press Halt Tx |
| «Turn off Enable Tx and Tune before changing profile» | Enable Tx or Tune is on | turn them off |
| «A QSO is in progress: finish it or clear the DX call before changing profile» | the QSO has gone past the call and there is a DX call | finish the QSO or clear the DX Call field |
| «Close the Log QSO window before changing profile» | the Log QSO window is open | log or close the window |
| «Log the finished QSO before changing profile» | there is a finished QSO waiting to be logged | log it |

If there is more than one cause, the window gives the first one, in the order of the table: during a QSO with Enable
Tx on, «Turn off Enable Tx and Tune…» appears first.

The same rule applies if you edit or delete the **active** profile. If the edit window was already open and in the
meantime a transmission or a QSO has started, on confirmation the reason appears followed by «Your changes were not
saved.»: open the edit again later.

A profile that is **not active**, on the other hand, can be edited or deleted at any time: it does not touch the
callsign in use.

### Editing or deleting a profile

- In every view: from the menu of the pill, from the drop-down or from the menu of the button with the profile name, **Edit this profile…** or **Delete this profile…**
  (they act on the active profile).

**Edit** opens the **«Edit profile»** window with the same three fields and the same rules as before. If you change the
callsign or locator of the active profile, they apply at once.

**Delete** asks for confirmation («Delete profile …?»). The last remaining profile cannot be deleted (in the menus the item is not there). If you delete the active profile, the one that
takes its place in the list (or the last one) becomes active.

### What happens when you switch profile

| What | What happens |
|---|---|
| Callsign and locator | they change as if you had typed them in the Settings and pressed OK |
| Tx messages | they are rebuilt with the new callsign and locator: with the DX Call field empty the Tx6 CQ is rebuilt, with a DX call the standard Tx1-Tx6 messages are rebuilt |
| Decodes in Band activity and RX Frequency | they stay where they are |
| Spots for PSK Reporter already queued | they go out first, still with the old callsign |
| DX cluster | if connected, it logs in again with the new callsign, and spots go out with that one (from 1.17.0) |
| Multi Answer | queue and slots are **cleared**: stations calling the old callsign get no answer from the new callsign |
| Protection against duplicates in the log (automatic logging and Multi Answer) | it is kept **per callsign**: a second QSO with the same station made with the new callsign is logged normally |
| Only the locator changes, not the callsign | the locator is updated; Multi Answer and duplicate protection are not touched |
| Radio, audio, CAT, colors, filters, decoding | they do not change |

It also works the other way round: if you change callsign or locator in **File › Settings › General**, the active
profile **follows** by itself and the pill is updated.

### Log, Club Log and «worked before»

- The log file (ADIF) is **a single one** for all profiles. Each QSO however carries the callsign you made it with, in
  the ADIF field `STATION_CALLSIGN`.
- If **«Use current callsign»** is ticked in **File › Settings › General** («Logbook filtering» box), «worked before»
  counts only the QSOs made with the callsign in use: when you switch profile the colors follow the new callsign.
- **Club Log:** each QSO is sent with its own callsign. If Club Log refuses the QSOs of a callsign that is not in your
  account (error 403), uploading stops as usual and the warning says which callsign it is: «Club Log refused the QSOs of
  …: check that the callsign is in your account, or the credentials».

> **Not yet in 1.10.0:** a separate ADIF file for each profile and uploads to Club Log and LoTW with different
> credentials per profile. For now a sub-profile changes only callsign and locator.

### Example: IC8TEM and IC8TEM/P

IC8TEM uses the same radio at home and portable.

1. On the first start he already finds an **IC8TEM** profile with the home locator.
2. He presses **«+»** and creates the profile: Name «Portable», Callsign `IC8TEM/P`, Grid locator that of the place he
   is going to (for example `JN70ab`, an example locator).
3. Once portable, he chooses **Portable** from the menu of the profile pill. The Tx6 CQ is rebuilt at once with IC8TEM/P and the QSOs are logged
   with `STATION_CALLSIGN` IC8TEM/P.
4. An hour later he has just called K1ABC and the QSO is half done: he tries to go back to **IC8TEM** and NBMODES
   answers «Turn off Enable Tx and Tune before changing profile». With Enable Tx off, the message becomes «A QSO is in
   progress: finish it or clear the DX call before changing profile». He finishes the QSO, logs it, then switches.
5. The lines decoded before the switch are still in Band activity.

The same pattern works for a club: a «Home» profile with your callsign and a «Section» profile with the club station's
callsign.

### Common mistakes with sub-profiles

- **«I created the profile but the callsign did not change»:** creating a profile does not activate it. Choose it from
  the menu of the profile pill.
- **«I cannot see the drop-down in the compact view»:** the strip is too narrow and the drop-down has made room for the
  rest. Use the button with the profile name in the bottom strip (since 1.11.0), or **☰ › Profiles**, which is always there.
- **«I can no longer find the Profiles row with the tabs»:** since 1.11.0 the profile is chosen from the pill with its
  name in the blue bar at the top, right after the title.
- **«I cannot see the profile pill»:** the window is too narrow. The button with the profile name is at the bottom
  (status bar in the JTDX view, bottom strip in the normal view); in any case there is **☰ › Profiles**.
- **«Switching is refused even though I am not transmitting»:** probably Enable Tx is on, or the Log QSO window is open,
  or there is a DX call with the QSO half done. Read the reason in the «Profiles» window.
- **«I expected a different radio and audio»:** sub-profiles do not change them. Use a full profile, in the «Radio, audio
  and settings» group of the same menu.

## Full profiles: radio, audio and settings (new in 1.13.0)

**What they are for.** If you use several radios or sound cards, **one at a time**, each full profile keeps everything
about one station: radio and CAT, audio, SDR, mode and frequency, colors, filters, decoding, callsign and locator. One
click takes you from one to the other without doing the settings again. They are the configurations of WSJT-X, back in the
profiles menu (item 650, asked for by Luca IZ5MMT, Maurizio IU1MJS and Carmelo IT9RWB).

**If you already had some** (made with an old version of NBMODES, or arrived with the settings file of WSJT-X) you find
them all in the menu, under **«Radio, audio and settings»**, with their names. There is nothing to do again.

### Creating a full profile

1. Open the profiles menu (the pill, the «▾» button or **☰ › Profiles**) and choose **New, rename, delete…**.
2. Press **New…** and type the name, for example «IC-9700». The new profile is a **copy** of the one in use.
3. Leave the tick on **«Switch to it now, then choose its radio and audio in Settings»** and press **OK**.
4. When the window is open again go to **File › Settings**, choose radio, port and sound cards, then press **OK**. From
   now on what you change in the Settings applies only to this profile.

### Turning a sub-profile into a profile for one radio

A sub-profile changes **only** callsign and locator, even if you called it «IC-9700»: radio and audio stay the same. If you
made one for each radio (it happened to DK5EW, item 845):

1. Switch to the sub-profile of the radio you want.
2. Open the profiles menu, with the left or the **right button**, and choose **Turn into a profile for one radio…**.
3. The name is already there: press **OK**. The new profile is a copy of NBMODES as it is now; choose its radio and its audio
   in the Settings.
4. Do the same for the other radio.

The log, the QSOs waiting to go to QRZ, Club Log or Wavelog and the passwords stay as they are. The sub-profile leaves the
list; if it was the last one with that callsign it stays, with the callsign as its name.

**The notice in the Settings.** If you have two or more sub-profiles and a single full profile, the first time you change
radio, CAT port, PTT or sound card NBMODES reminds you that they apply to all the sub-profiles. From there **Turn into a
profile for one radio…** gives its own profile to the radio you have just chosen and gives the previous profile back the
radio and the audio it had. **Leave as it is** changes nothing. The notice shows only once, never while transmitting or
during a QSO.

### Switching from one full profile to another

Choose the name in the menu, under **«Radio, audio and settings»**: next to it there is its radio, for example «IC-9700 · Icom
IC-9700». With two or more full profiles this group comes first; those under **«Callsign and grid locator (same radio)»** do
not change the radio. The notice **«Changing profile»** appears: NBMODES
closes the radio and the audio of before, opens those of the chosen profile and in a few seconds it is listening again
(old PCs take longer). You can also do it from the window **«Profiles: radio, audio and settings»**, with the **Switch to
this profile** button or a double click on the name.

| What | What happens |
|---|---|
| Radio, audio, SDR, cluster, servers for other programs | those of before are closed, those of the chosen profile are opened |
| Decodes in Band activity and RX Frequency | they stay (the last 1000 lines of each pane); a line with the profile name marks the change |
| Double click on a line from before the change | it takes only the callsign and **does not transmit**: that station was heard by the other radio. For the same reason the right button offers neither the call nor the spot |
| Frequency | with the same radio and the same mode it stays where it is. With another radio or another mode it works as when the program starts: the radio goes to the standard frequency of the mode, on the band it is on; with **Monitor returns to last used frequency** checked it goes to the last frequency used instead, if the mode is the same as last time |
| Frequency without CAT | with the same sound card and the same mode it stays where it is; otherwise the last one used in that profile applies |
| Callsign and locator | those of the chosen profile |
| Sub-profiles («Callsign and grid locator») | there is a single list for all; the tick goes to the one with the callsign of the chosen profile (if it is missing, it is added) |
| Log file (ADIF) | the same for all, unless you chose another one in one profile |
| QSOs waiting to go to Wavelog, QRZ or Club Log | they go as usual if address and callsign are the same in the chosen profile; otherwise they wait in their own profile and go when you come back to it |
| MAP65 and QMAP | they stay open; if the chosen profile does not send them the signal, a notice says so |

The detailed log keeps a line `PROFILO COMPLETO: da … a …`.

### When a full switch is refused

The rules of the sub-profiles apply: never while transmitting, with Enable Tx or Tune on, during a QSO or with a QSO still
to be logged. You also have to wait for, or turn off:

- the **antenna tuner** of the radio, if it is working;
- the **Multi Answer** that is working some stations, the **Hunt W&P+** and the **call lock**;
- the **Fox** that still has QSOs in progress;
- an **import of QSOs** in progress.

The **«Profiles»** window gives the reason and changes nothing. The same applies if another program asks for the change via
UDP: in that case the reason is shown in the status bar.

### Renaming or deleting a full profile

**New, rename, delete…** shows the list, with callsign, radio and audio input of each profile.

- **Rename…** changes only the name. If you have a desktop shortcut with that name, correct that too: if the shortcut also
  has `--rig-name`, that instance would take the old profile from the main program again.
- **Delete…** asks for confirmation: the radio, the audio and the settings of that profile are lost and there is no way
  back. The QSOs in the log are not touched; if some of them are still waiting to go to Wavelog, QRZ or Club Log the
  question says so, because they will not be sent any more. The profile in use cannot be deleted: switch to another one
  first.

### A desktop shortcut for each profile

1. Make a copy of the NBMODES shortcut on your desktop and call it, for example, «NBMODES IC-9700».
2. Right click › **Properties**: at the end of the **Target** field (after the quotes, if there are any) leave a space and
   add `--config="IC-9700"`. The line ends like this: `nbmodes.exe --config="IC-9700"`.
3. With a double click NBMODES opens with that profile.

- Capital and small letters do not matter. If the name does not exist, NBMODES opens with the last profile used and a
  notice says so.
- The shortcut does **not** change the profile of an NBMODES that is already open: use the menu for that.
- **Together with `--rig-name`** it opens the profile in a second instance, to use two radios at the same time:
  `nbmodes.exe --rig-name="IC-9700" --config="IC-9700"`. If that instance does not have the profile, NBMODES copies it
  from the main program: radio and audio are already set. Only the Wavelog key, for safety, is not copied: enter it once
  in the Settings of that instance.

### Example: one radio for HF and one for 2 metres

1. The profile that is already there is called «Default»: with **Rename…** it becomes «HF».
2. With **New…** you create «IC-9700». NBMODES switches to it, and in the Settings you choose the radio, the CAT port and
   the sound card of the IC-9700.
3. In the evening just choose «IC-9700» from the menu: in a few seconds NBMODES listens on 2 metres. The HF decodes are
   still there, above the line `=== IC-9700 ===`.
4. If Enable Tx was still on, the «Profiles» window tells you to turn it off and changes nothing.

### Common mistakes with full profiles

- **«The callsign changed but not the radio»:** you chose a name of the first group. Those that change the radio are under
  «Radio, audio and settings».
- **«I would like to use the two radios at the same time»:** profiles are used one at a time. You need two instances
  (`--rig-name`).
- **«The import from WSJT-X brought only one configuration»:** **Import selected** takes the one
  in use in WSJT-X. For the others press **Configurations as profiles…** in the same window (since 1.19.0).
- **«After the switch the earlier decodes were gone»:** the previous radio was not answering. After 10 seconds NBMODES
  restarts by itself, already with the chosen profile, and the list starts empty. It also happens when you switch to a
  profile in **Hound** with SuperFox, which always empties the two panes.

# The main window

The main window is where you spend almost all your time: here you see the decodes, choose whom to call and control
transmission. NBMODES offers several **views** (ways of arranging the window) to suit the screen and the habits of
people coming from WSJT-X, JTDX or MSHV. Below, first the areas of the normal view, then the other views.

## The areas of the window (normal view)

### Band activity (left)

All the decodes of the period, one line per message. Some lines are highlighted:

- new DXCC or new band, new grid square (background color of the line);
- LoTW users (dot);
- **stations calling you**: line with a red background (with the default colors) and a red mark at the end of the line;
  the mark is blue if the line comes from the station of the QSO in progress (the legend at the bottom reminds you).

**The strip of stations calling you.** If the line of a station calling you leaves the view (the list scrolls, or you
are reading further up) or is hidden by the «CQ only» filter, it stays visible in a strip at the top of Band activity:

- it stays there for 4 periods, at most the last 3 stations (on short screens no more than a third of the list);
- the arrow tells you where the line is: above (↑) or below (↓); «·» if the line is not written in the list;
- **one click** on the strip brings the line back into view;
- **double-click** = answer, like a double-click on the callsign.

**Example.** You are looking at the lines from ten minutes ago to search for IZ7NLJ. Meanwhile K1ABC calls you: his red
line appears in the strip with «↓». Double-click the strip and NBMODES prepares the answer to K1ABC, without going back
to the bottom of the list.

### RX Frequency

The lines on your receive frequency and those of the QSO in progress. This is the window to watch during a QSO.

### Command card

It contains:

- the large radio **frequency** (changed with click and wheel, see further on);
- the large **UTC clock**, the **TX 00/30** (or **TX 15/45**) box and the **period bar**;
- the **DX Call** and the **Tx1–Tx6** messages;
- the big buttons (**Enable Tx**, **Halt Tx**, **Monitor**, **Tune**) and the RX and TX volumes.

**Stations calling me under the TX box.** With **View › Stations calling me under the TX box** (off by default; it can
also be turned on with a right-click on the «TX 00/30» box) the lines of the stations calling you in the last decoded
period appear under the clock: at most 3, red (blue if it is the DX of the QSO in progress). **One click** on a line =
answer, like a double-click on that line in Band activity. The lines stay until the next period, at most 2 periods. It
is handy when Band activity is full and you do not want to search for the line with your eyes.

**Narrow card.** If the window is narrow, the command card narrows by itself (from about 860 to about 600 pixels):
volumes, W&P, Hunt and Watchdog move under Tx1–Tx6, and Macro, Log QSO, Clear and Ignore go to a second row. It only
happens when the normal shape does not fit: on a 1024×768 screen, even with the right column beside it, nothing is cut.

**Small windows (since 1.11.0).** Below about 1440×900 the **Status** column folds into a **Status** button: one click
opens it. It stays open by itself when Fox, Q65 Pile-up or Multi Answer need it. Below about 1100 pixels of width the
margins get narrower and the decode windows get wider (about 350 pixels each at 1024×768). So all the commands stay
visible even on a small laptop.

**The wheel on the sliders.** Vol RX, Vol TX, AGC and the **Power** slider (the radio's power via CAT) change with the
mouse wheel **only after a click** on the slider or on its value, and for 30 seconds. Before, it was enough to pass over
them with the mouse to change volume or power without wanting to. Every volume change is written in the detailed log
with its cause.

### Right column

The collapsible cards:

- **Status** (radio, TX, network, audio: explained further on);
- **Queues and lists** (the Multi Answer queue, or Fox and Hound, or the Q65 Pile-up);
- **Receive options**, with the **listening block** (depth, signal cleaning, lines to show);
- **FT8 Activity**, which appears only when the Wednesday FT8 Activity is on.

One click on the title opens or closes a card. Drag the strip on the edge to widen or narrow the column; double-click the
strip to return to the automatic width.

**The cards in a separate window.** With **View › Main window arrangement › Status and receive options cards in a
separate window** the column becomes a window of its own («NBMODES - Status and decoding») that you can put wherever you
like, even on a second screen. It also works in the compact, MSHV and JTDX views, where the card column is not there.
When you close that window the column goes back to its place.

### Mode and band pills

The pills are the buttons of the modes (FT8, FT4, MSK144…) and of the bands (20 m, 6 m, 2 m…). They are at the top, or in
a column on the right edge with **View › Main window arrangement › Bands and modes on the right**.

- **View › Mode and band buttons…** chooses which pills to show.
- If the pills do not fit in one row, **Mode** and **Band** become two drop-down lists on one row (since 1.11.0). They
  change only when you choose from the open list: wheel, arrows and letters do nothing, so you do not change band by
  mistake.
- **Mode and Band rows hidden** (since 1.11.0, only in the normal view): by default, when the window is less than
  1100 pixels wide, the rows of pills disappear and the **Mode** and **Band** drop-down lists go into the blue bar at the
  top, together with the **Status** button; the decodes take the height freed. The drop-down lists have the same modes
  and bands as the pills (those turned off stay off). With the rows hidden the column of «Bands and modes on the right»
  disappears too. You choose in two places:
  - **☰ › View › Show the Mode and Band rows**: a click is a manual choice that applies at every width;
  - *Settings › Extras*, **Main window** box, **Mode and Band rows:** with **Automatic (hidden below 1100 px of window
    width)** (default), **Always shown** and **Always hidden**.
- Bands can also be turned off in **File › Settings › Frequencies › Bands shown** (as in MSHV): it is the same choice.
  A band that is turned off disappears from every view and from the band drop-down lists; its frequencies stay in the
  list.
- **If you turn off the band in use** only what you see changes: radio, frequency and mode stay where they are. Where the
  band is a drop-down list, its name stays written in grey until you change band.
- **QO-100** (since 1.13.0) is a band like the others, but it is off by default. You turn it on and off with its pill, with
  the **QO-100** box in **Bands shown** or with **Use QO-100** in *Settings › QO-100*. The pill and the box only show the
  button: the other QO-100 choices do not change.
- **RS-44** (since 1.13.0) is next to 70 cm and already on. If you do not work satellites, turn it off like the other bands.

In the normal view the profile is chosen from the **profile pill** in the blue bar at the top, right after the title
(see «Station profiles»). If the blue bar is narrow, first the subtitle gives way, then the «Mode» and «Band» labels in
front of the drop-down lists, then the pill, which moves to the strip at the bottom.

### The strip at the bottom

At the bottom of the window there are the color legend, the **⚑ Report a problem** button (it prepares a zip with the log
of the last 15 minutes, the recent ALL.TXT and the screenshots; it sends nothing by itself), the program version and the
clock offset from the NTP server (see «Clock and period»).

### The red error box

Important errors and warnings (radio not answering, audio not arriving, acceptance test warnings) do not open windows
that block your work: they appear in a red box in the main window, with the time and the **close** link.

Since 1.13, when there is more than one warning only one is shown at a time, the most important: first the radio that does
not answer, then audio that does not arrive, silent audio, SDR errors and finally the others. When it is solved, or you
close it, the next one appears if it still applies. Rest the mouse on the box to read the titles of the others. A warning
you closed does not come back for at least a minute. The answer to something you did (for example «Transmission not
started») goes in front of everything for 15 seconds.

## The views: which one to choose

Views are chosen in **View › Main window arrangement**, in the «View» section (Normal view, Compact view, 1024 view,
MSHV view, JTDX view). Only one is used at a time: choosing one leaves the others. The choice is kept from one start
to the next. **Bands and modes on the right** is not a view of its own: it is an item to turn on or off, further down
the same menu, that moves the pills; in the table it is listed with the views because it changes the look of the
window a lot.

| View | Who it is for | What changes |
|---|---|---|
| **Normal view** | everyday use, one screen for NBMODES | full menus, pills, decode windows and command card, card column on the right |
| **Compact view** | two NBMODES side by side on one screen, small screens | a single command row instead of menus and pills, Band activity at full height, narrow right column |
| **1024 view (essential FT8)** | 1024×768 screens | Band activity at full height; on the right RX frequency, DX call, Tx1-Tx6 and six buttons. **More…** has Tune, Decode, Erase, Hold Tx Freq and **Mode commands**, which opens Tx/Rx Hz, report, F Tol, T/R, CQ reply and selective CQ under the buttons. A click on «⚠ Active, not shown here» opens them too |
| **MSHV view** | people coming from MSHV, meteor scatter | single window: strip at the top, meteor scatter display (or spectrum) inside the window, decodes side by side, commands below |
| **JTDX view** | people coming from JTDX | Band activity on the left at full height, commands above and below RX Frequency, narrow column on the right with power, Tune, Monitor and Halt |
| **Bands and modes on the right** («column») | wide, short screens | like the normal view, but the pills are in a column on the right edge instead of at the top |

### Normal view

This is the starting view: everything described in «The areas of the window». You can come back here at any time with
**View › Main window arrangement › Normal view**.

### Compact view

**What it is for:** keeping two NBMODES next to each other on a 1920×1080 screen, for example one for HF and one for the
VHF radio, or using a small screen.

**How to turn it on:** **View › Compact view** or **Ctrl+Shift+P**. Press Ctrl+Shift+P again to go back to the full
window.

Instead of the **☰ Menu** row and the pills there is **a single row** (the «strip»). From the left:

- **☰**: opens the menu (also with **Ctrl+Shift+M**), the same as in every view: at the top **Automation** (Multi
  Answer and its options, Hunt W&P+ and its options, Wait and Pounce, answer to CQs, DXpedition Fox/Hound, Locators and
  DXCC), below File, View, Decode, Accessories, Tools, Profiles and Help;
- the **instance name** (the one given with `-r`) with the dot in its color; the color is also the top border of the
  strip and is changed with **View › Instance color…**;
- the **Band** and **Mode** drop-downs;
- the large **frequency** (wheel and click as in the normal view) and the **UTC time**;
- the **TX period** box (one click switches between the first and second period, as in JTDX) and the RX periods
  drop-down;
- the audio level bar (the **Filters** are in the listening block, in the right-hand column);
- **W&P** and **Locators and DXCC…**;
- the **sub-profiles** drop-down (with little room it gives way; since 1.11.0 the button with the profile name is also
  in the bottom strip);
- at the far right the CAT status (in the MSHV view also the audio level in dB, which there replaces the small bar).
- in a narrow JTDX view, or one enlarged by hand, where the meter does not fit, a thin vertical bar beside the Pwr slider
  (since 1.19.0): hold the mouse on it to read the dB.

Band activity takes the full height on the left. On the right there remain RX Frequency, the command card and, in FT8
and FT4, the **Multi Answer** card with its switch (on/off also from ☰), the slots and the queue.

**The «Commands» box (since 1.11.0).** With Multi Answer off, in its place there is the **Commands** box with the
commands that in the normal view are in the card: Tx/Rx with **Tx ← Rx** and **Rx ← Tx**, Report, Generate messages,
the answer to CQ, Macro, Stop, Ignore, Hunt W&P+, Bypass, CQ only, Watchdog TX, AGC, F Tol, T/R and Submode, plus the
**Tx CQ nnn** row with **Back to CQ** (grey in the FSK441, JTMS, ISCAT, JT6M and MSKMS modes, where the CQ with the
frequency is the Tx7 macro). Under the buttons there is always the row **Vol RX**, **Vol TX** and **Hold Tx Freq nnn Hz**
(the last one only in the modes that use it). If a command that is on cannot be seen in this view, the strip says so:
«⚠ Active, not shown here: F Tol · T/R…». The box is hidden with Fox and in Q65 Pile-up. The Status and Receive options cards, the legend and the pills disappear (to see the cards use
the separate window); Queues and lists comes back only for Fox and for the Q65 Pile-up. In WSPR the card column stays.

**«Who receives me» (since 1.11.0, item 503).** In FT8 and FT4, with Multi Answer **off**, its card shows **Who receives me**: the latest stations that received you according to PSK Reporter, with callsign, dB, distance (or country) and minutes ago; the rows are 3 below 820 pixels of height, 5 from 820 and 6 from 1000. The **recent/far** link changes the order and **⧉** opens the full list in a separate window, which is also in **Windows › Stations receiving me (PSK Reporter)**. It makes no new requests: it uses those NBMODES already makes every 10 minutes. With Multi Answer on, its card comes back. In test mode (`--test-mode`) it does not read PSK Reporter.

**As a table and in every view (from 1.17.0, item 808, IU1DOF and IK6BFH).** In the **Who receives me** box (compact view, and the Status column of the normal view when there is room) callsign, dB, distance, **azimuth in degrees** and minutes are lined up in columns. If the box is narrow the minutes go first, then the azimuth, then the distance; the callsign always stays whole. Stations that do not give a locator show the country in place of distance and azimuth. The box is not in the JTDX, MSHV and 1024 views, in the compact view with Multi Answer on, or in the normal view with a small window: there, and in every other view, the **Who receives me ⧉** button in the **Band activity** header (just **⧉** when room is short) opens the full list. The window never opens by itself and remembers its position and size.

**The full list as a table (item 782, IK6BFH).** The **Stations receiving me (PSK Reporter)** window has one row per station, with its latest reception in the last half hour: callsign, band, mode, level in dB, distance (km, or miles if you chose them in Settings), azimuth in degrees to point the antenna, country, locator and minutes ago.

- **Click a column header** to sort; click again to reverse the order. For dB and distance the first click puts the strongest signal and the farthest station at the top.
- Stations that do not give a locator have empty distance and azimuth and stay **at the bottom** when you sort by those columns.
- Drag the header borders to change the widths. NBMODES remembers them, together with the chosen order.
- When new data arrive, the order, the selected station and your place in the list are kept.

**Low window (since 1.13, item 583).** Buttons and boxes always keep their height. If there is not enough room these
give way, in this order: DX, Locator and azimuth, which move onto a single line; «Who receives me»; the Multi Answer
card when it is off (it stays in ☰ › Automation) or the listening block when it is on (it stays in ☰ › Decode); the
bottom strip; RX Frequency, down to 3 lines. The TX commands always stay.

The first time, the **Spectrum** places itself under the window, the same width; after that it stays where you move it.

**When the strip does not fit.** If the window is narrow, the strip gives up pieces one at a time: first the profiles
drop-down, then the gaps, then the label «Locators and DXCC…» becomes «DXCC…», then other minor pieces (such as the «no
radio» label and the level). The frequency and the clock always stay whole, at most with smaller digits.

**Font.** In the compact view the interface font is MS Shell Dlg 2 at 8 points by default; outside the view it goes
back to the one chosen in the Settings.

**Example.** IZ7NLJ has a single 1920×1080 screen and two radios. He starts `nbmodes.exe -r "HF"` and
`nbmodes.exe -r "VHF"`, puts both in the compact view and places them side by side. He gives each instance a different
color, so he can see at a glance which window controls which radio.

### MSHV view

**What it is for:** for people used to MSHV and for those who work meteor scatter. It is a single window: command strip
at the top (the same as in the compact view), then the display, then the two decode windows side by side and below them
the command card.

- In the meteor scatter modes (MSK144, FSK441…) the window contains the **meteor scatter display**; in the other modes
  (FT8, FT4…) it contains the WSJT-X waterfall.
- In 1.10.0 the view has been redesigned: no empty spaces, no rows of Mode and Band pills (the strip already had the
  drop-downs), «Real time» can be read in full, in the MS panels the waterfall takes 75% of the height and the curve
  25%, at the start Band activity takes about 45% of the width and Tx Messages about 55% (until you move the divider
  yourself).
- With a short window (below about 820 pixels, or on a short screen) the view chooses by itself, if it fits the width,
  Band activity at full height on the left with Tx Messages and the command card on the right; otherwise the classic
  arrangement stays.
- It also fits a 1024×740 window.
- **Rows in percent (since 1.11.0).** When height is short the spectrum (or the MS display) gives way first, down to its
  minimum, and it never gets taller than before: decodes and commands stay whole. At 1024×768 in MSK144 Band activity
  shows about 9 lines. Switching from another mode to MSK144 the commands no longer jump to the right of Tx1–Tx6 when
  they do not fit there.

### JTDX view

**What it is for:** for people coming from JTDX who want the commands in the same places. Band activity on the left at
full height, on the right the commands above and below the RX Frequency window: the paired buttons (Enable TX, Halt TX,
Log QSO, Tune, Monitor, Stop...) are narrow as in JTDX, as wide as their label, and the room left goes to the Tx1–Tx6
messages. Power (Vol TX) is vertical next to the S meter. The status bar at the bottom is there, as in JTDX.

Since 1.12.0 there is one JTDX view, always in this form: the three-column form and the «JTDX view, two columns» entry
are gone (they had RX Frequency as tall as the window, unlike JTDX).

Things to know:

- **Band and mode** are side by side (from 1.17.0, asked for by IK4ICZ): to the right of the band box there is the **mode**
  box, with the same modes as the *☰ › Decode › Mode* menu. It is grey when the mode cannot be changed, for example while
  transmitting; if you change mode somewhere else it follows by itself;
- above RX Frequency, next to **Wanted**, the **Hide** box removes the three filter rows (callsigns, locators,
  countries) to save space; the filters stay active and the choice is kept from one start to the next;
- in the VHF modes you also see the **Tx CQ** box with its frequency and the **Back to CQ** button next to it;
- if the row is narrow, «Generate standard messages» becomes **Std msgs** (the tooltip shows the full label);
- sub-profiles are chosen from the profile pill in the blue bar at the top; if there is no room there, from the button
  with the profile name and «▾» in the status bar at the bottom;
- with the window up to 1366 pixels wide the **Multi Answer** card is more compact (narrower margins and gaps, shorter
  list) and leaves more room to the decodes; the text stays the same size;
- **the divider** between Band activity and the right part can be dragged and its width stays saved (since 1.11.0); a
  double click on the handle goes back to the automatic width;
- **Auto Seq**, CQ only, F Tol and the «Tx CQ» box work as in the normal view; **Tx/Rx Split** is the same command as
  «Hold Tx Freq» in the other views, and the choice stays when you switch between FT8 and FT4;
- there is the **DXpedition** button for Fox and Hound (see «Automatic Hound and SuperFox») and the Fox card is shown
  whole even at 1024×768;
- the commands that are on but that this view does not show are listed in the status bar («⚠ Active, not shown here: …»);
- **azimuth and distance of the DX** (since 1.11.0, item 500): under **Lookup** and **Add**, on the left under DX Call and locator, you read **Az** and **km**, and in the MS modes also **HOT** and **El**, as in JTDX. Leaving the JTDX view they go back to their place;
- the **Tx1–Tx6** buttons can be read even with a narrow window (the narrowest one still fits «IK0ABC IC8TEM»);
- the detached **Status and decoding** window opens next to the main one, on the side with more room, and remembers its position.

### Bands and modes on the right («column»)

**View › Main window arrangement › Bands and modes on the right** is an item with a tick (not one of the five views):
when on, it moves the mode and band pills into a column on the right edge (not both positions at once); when off, the
pills go back to the top. The choice is kept from one start to the next. It is useful on wide but short screens, for
example 1366×768: the rows gained in height go to the decodes. In this arrangement too, sub-profiles are chosen from
the profile pill in the blue bar or from **☰ › Profiles**.

## The menu entries in a row

All the menus are inside **☰ Menu**. If you prefer to see them side by side, switch on **☰ › View › Menu entries in a row
(if there is room)**, or the same box in **Settings › Extras**. It is off by default.

- Next to **☰ Menu** you get Automation, File, View, Decode, Accessories, Tools, Profiles and Help. They are the same menus: they all stay
  inside **☰ Menu** too.
- It works in the **normal** and **JTDX** views. The compact, 1024 and MSHV views stay as they are.
- The entries show only if they **all** fit. When the window gets narrower the subtitle goes first, then the entries all
  together, and **☰ Menu** stays.
- **Alt** with the letter of the menu (for example **Alt+F** for File) opens the entry in the bar. **Ctrl+Shift+M** always opens **☰ Menu**.

## Short notices

NBMODES writes one-line notices: «QSO with K1ABC logged (20m FT8)», «Double click on …: Enable TX not switched on», «The
radio answers again». From 1.13.0 they can be seen in every view. The notice covers for 5-30 seconds a text that is already
there, then that text comes back:

| View | Where it appears |
|---|---|
| Normal | over the legend at the bottom; **⚑ Report a problem**, version and NTP stay |
| Compact | over the status row at the bottom; the period bar and **Profile** stay |
| MSHV | over the period bar at the top; the coloured part keeps moving |
| JTDX | in the status bar at the bottom, as before |

- **Red** = a refusal or an error (in the JTDX view the bar stays as it was).
- **A click on the notice** opens **Last notices**: the last 20, with the UTC time. The same list is in **☰ › Help › Last notices**.
- No sound. The red boxes at the top («No receive audio» and the like) do not change.

Since 1.14.0 **GitHub** and **♥ Ko-fi** are next to the title of **Band Activity**, in every view, and in the **Help** menu: they open the page of the program and the one to buy a coffee in the browser.

### More commands in the compact, 1024 and JTDX views

Since 1.14.0 (item 741) there is no need to go back to the normal view for these:

- **JTDX view**: **Ignore** next to **Stop**; vertical **RX volume** and **AGC** next to the TX volume; in MSK144 **F Tol**,
  **T/R** and **Sh** to the right of azimuth and distance, and the RX periods under the buttons; **◀▶** (TX into the free gap)
  next to ▲ ▼. At the bottom, a click on the **mode name** opens the list of modes and a click on **WD** changes the minutes of
  the watchdog. A right click on **AutoTX** chooses who gets the answer after your CQ.
- **Compact and 1024 views**, in the **Commands** box: **◀▶**, **Sh** (MSK144), **Lookup** and **Add**; in the 1024 view the RX
  volume too.
- In every view a **right click on the Hunt button** opens its options.

## Closing NBMODES during a QSO

From 1.19.0, if you close halfway through a QSO with **Enable Tx** on, the «Do you want to close?» question says who you are in QSO with and has two more buttons:

- **Close at end of QSO** (also the **Enter** key): the window goes away and the QSO goes on. NBMODES closes by itself when the QSO is in the log and your last message has been sent, without starting another one. A small window reminds you that it is about to close and by what time: after 5 minutes (longer in modes with long periods, never more than half an hour) it stops TX and closes even if the QSO is not over. **Do not close**, **Halt Tx** or switching **Enable Tx** off cancels it.
- **Halt Tx**: stops the transmission at once, without having to answer the question.

If you are only calling CQ there is just **Halt Tx** in addition, and **Enter** means **Yes**.

**Yes** closes at once, as before. When you change configuration, «Close at end of QSO» is not offered. Windows shutdown and the restart for an update ask nothing.

## Normal view arrangement and small screens

### More decodes on small screens (item 740, from 1.14)

With the small screen setting (automatic below 1600×900, so 1024×768 and 1366×768 too, or chosen by you) the controls take less
room and the decodes more. Nothing changes on large screens.

- **Normal view**: the Mode and Band rows are replaced by the two lists in the blue bar, and the strip at the bottom goes away.
  The NTP clock moves to the blue bar; if the window is narrower than 1100 pixels, clock and profile are next to the title of
  Rx Frequency. **⚑ Report a problem** stays in the **Help** menu.
- **MSHV view**: the spectrum is lower and Band Activity a little wider.
- **Compact view**: Rx Frequency is wider and taller; the box with Multi Answer and «Who hears me» opens when Multi Answer is on.

| Lines of Band Activity / Rx Frequency | 1024×768, before | after | 1366×768, before | after |
|---|---|---|---|---|
| Normal view | 10 / 10 | 37 / 6 | 30 / 6 | 37 / 11 |
| MSHV view | 26 / 5 | 28 / 7 | 24 / 6 | 28 / 9 |
| Compact view | 37 / 7 | 37 / 10 | 37 / 7 | 37 / 10 |

The numbers change a little with the font and the language. The 1024 and JTDX views stay as they were.

**Your choices stay**: dividers you moved, Mode and Band rows shown by hand and open boxes do not change, not even when updating.
The height of the spectrum in the MSHV view is always set by the program. To go back to the previous arrangement untick
**☰ › View › More decodes on the small screen**: it applies at once.

**Closer lines.** **☰ › View › Closer lines** removes space between one decode and the next: about 20% more lines, in every view and
on every screen, with the same font. It is off by default, because the lines touch each other more; it applies at once, to the
lines already written too.

**Alternate rows (since 1.19.0).** **☰ › View › Alternate row shading in Band Activity** puts one line in two on a slightly different
background. The colours of the decodes stay on top. It is off by default, applies at once and in every view.

**Larger or smaller text on the fly (since 1.19.0).** Hold **Ctrl** and turn the **wheel** over the decodes: both panels change, from 6
to 40 points, and the choice is kept at the next start. **Ctrl+0** (or **☰ › View › Text size of the decodes as in Settings**) goes back to
the font of the Settings.

**List of frequencies.** In **Settings › General**, Display box, **Font of the frequency list** changes the font of the list that opens
from the band box (the ↺ button goes back to the program's font) and **Alignment of the frequency list** puts the rows on the right
(default), on the left or in the centre. It applies right after OK.

**Smaller calls between < >.** **☰ › View › Smaller calls between < >** writes the callsigns between the brackets `< >`, such as
`<S79/OL1T>`, one point smaller than the rest of the line. Long lines take less room and the country on the right is easier to read.
It is off by default, works in every view and applies at once, to the lines already written too.

**View › Main window arrangement** offers three choices for the normal view:

- **Automatic**: NBMODES chooses the arrangement from the width and height of the window;
- **Band activity full height**: decodes on the left at full height, commands on the right;
- **Classic**: the WSJT-X arrangement.

If the chosen arrangement does not fit the window, NBMODES uses the closest one that fits and writes it to the log
(«Disposizione finestra» line). If you choose it while you are in another view (compact, MSHV, JTDX), the choice is
saved and applies when you go back to the normal view.

### Small screen

For screens smaller than 1600×900, in **File › Settings › General**, **Display** box, there is **Screen (at next
start):** with three choices:

- **Automatic (small below 1600x900)**: the program decides at start;
- **Small screen (e.g. 1440x900, 1366x768)**: slimmer buttons and fields;
- **Normal screen**.

On small screens, if you have not chosen a font yourself, the default one is **MS Shell Dlg 2 at 10 points** (in
1.10.0; before it was 8 points and hard to read). The choice applies from the next start.

### The spectrum on 4:3 monitors and narrow windows

Since 1.11.0 the **Spectrum** window (the waterfall) can be made much narrower:

- before, it did not go below about 1300-1400 pixels; now the waterfall goes down to about 243 pixels, and 0-3000 Hz fit
  in 1024 pixels (with a new settings file **Bins/Pixel** starts at 4);
- the header with the controls wraps instead of widening the window, and the sliders show their number;
- scales and the RX, TX and F Tol labels stay inside the border;
- the **Controls** box (shows or hides the spectrum controls) is always in the header, also in the compact view; it is
  the same choice as **☰ › View › Spectrum controls**;
- there is the **Scale** box as in JTDX (off by default);
- when **first opened** (when Bins/Pixel has never been saved) the spectrum starts from 0 and reaches at least
  3000 Hz with the real width of the waterfall; on a wide window you see about 0-3400 Hz. Those who already have their
  settings keep the previous start and Bins/Pixel;
- the **Start** box (the lowest audio frequency shown) always stays in view in the header, next to Palette and Speed,
  and goes down to 0 Hz.

**RX and TX lines and time (since 1.13.0).** The **Lines and time** button is in the header of the Spectrum window (it becomes
«⋯» where there is little room); the same list opens with a **right-click on the header** and, from every view, with **☰ › View ›
Waterfall lines and time**. The choice is saved at once.

**Callsigns above the signals in FT8 and FT4 (item 737, from 1.14).** It is the last entry of the same list, off by default. When
it is on, every line shown in Band Activity puts the callsign of the sending station on its signal, at the bottom of the
waterfall: green for a CQ, red for a station calling you, grey for the others. A **double-click** on the callsign is the same as
a double-click on its line; a single click chooses the frequency, as always. If two callsigns do not fit, the more important one
stays: first who calls you, then the CQs. Lines hidden by the filters and lines with «?» have no callsign. Each one goes away
shortly after the station is no longer decoded, and all of them go away if you change band, mode or radio frequency.

| Choice | What you see |
|---|---|
| **RX and TX lines: full height** (default) | the green (RX) and red (TX) lines along the whole waterfall |
| **RX and TX lines: only at the top** | a short mark beside the RX and TX labels; the marks on the frequency scale, those of Multi Answer and the F Tol windows stay |
| **RX and TX lines: none, no labels either** | a clean waterfall, without the Multi Answer marks and the F Tol windows either: it is the **Bars** box of the spectrum controls, off |
| **Frequency scale with the RX and TX marks: at the top** (off by default; item 848, asked for by Mario, IC8AIK) | the scale, with the red (TX) and green (RX) marks, sits above the waterfall, as in WSJT-X; when off it sits below the spectrum |
| **Time: on the left**, **on the right** or **none** | where the time and band of each period are written: it is the **Time stamp** drop-down of the controls. It applies from the next period, the lines already drawn do not change |

On the waterfall the right-click is still the TX frequency, as in WSJT-X.

**Decoding goes beyond the spectrum.** By default the spectrum shows 0-3000 Hz, but decoding **always reaches at least
4000 Hz** (or the right edge of the spectrum, if it is higher; the spectrum goes up to 5000 Hz at most). This also
applies to the late phase and to the second SDR channel. The lower limit of decoding instead follows **Start**. The
usual exceptions stay: the Hound (up to 1000 Hz), FST4 and the RX filter of the radio.

If you import from WSJT-X, JTDX or MSHV a file with a **Start** above 0 Hz, NBMODES tells you: «The spectrum and the
decoding will start from … Hz (WideGraph/StartFreq in the file): change it with «Start» in the Spectrum window.»

**Example.** On a 1280×1024 (4:3) monitor with the JTDX view, put the Spectrum under the main window, 1024 pixels wide:
with Bins/Pixel 4 you see the whole FT8 band from 0 to 3000 Hz.

### Tips for old PCs

- **View › Text with FreeType (less CPU, after restart)** (Windows only) is on by default: the characters are drawn
  with FreeType, which on old PCs uses much less CPU (the letters are a little lighter and wider). If you turn it off,
  Windows drawing (GDI) comes back from the next start. Leave it on on slow PCs.
- On a 1024×768 or 1366×768 screen try **Small screen** and, if needed, **Bands and modes on the right** or the **JTDX**
  view.
- The cards of the right column can be closed with a click on the title: when closed they take up less space and leave
  more rows to the others.
- Since 1.14, on PCs with 4 GB of RAM or less the decode panels keep the last **1000 lines** instead of 5000 (2000 in the
  32-bit version with more memory), so memory does not grow in long sessions. The detailed log writes at start how many
  lines it keeps.
- With the window minimized NBMODES does not update the commands that cannot be seen; when you open it again it catches
  up within half a second.

## Status card

The **Status** card, at the top of the right column, sums up the state of the station. One row per item, always in the
same order; rows without data are hidden.

| Row | What it shows |
|---|---|
| **Radio** | the radio and the CAT state; while reconnecting «reconnecting: attempt N, next in S s» |
| **TX** | the PTT delay («delay … ms») and the ALC, if the radio sends it |
| **Power** | power in watts and SWR (only if the radio sends them via CAT); the SWR turns orange above 1.5 and red above 2.0 |
| **Activity** | what the program is doing (in red while transmitting) and the watchdog, if any |
| **Last TX** | the last message transmitted |
| **Doppler** | the Doppler correction, when it is in use |
| **Network** | PSK Reporter on or off, how many LoTW users are loaded; network errors with the time and the **Reconnect** link |
| **Audio** | input audio level: ideally between about 20 and 45 dB on a quiet band; red if too low or too high |

**Automatic reconnection.** If CAT drops (the radio stops answering), or if audio does not arrive for more than 5
seconds, the warning appears in the red box and in the Radio or Audio row, not in a window that blocks you. NBMODES tries
again by itself:

- the sound card every 5 seconds (only a real sound card: not the SDR);
- with TCI (since 1.11.0) it asks again for the RX audio if it has not arrived for 10 seconds, and if the SDR program
  shows no sign of life for 20 seconds it closes the connection and reconnects every 5 seconds (see «When the TCI
  connection stops»);
- CAT every 5 seconds for the first minute, then every 30 seconds (in 1.10.0, so as not to fill the log when the radio
  stays off for a long time);
- never while you transmit.

The detailed log keeps the first attempts and then one line a minute. After a CAT failure transmission stays off until
you enable it again; the «Settings» link in the red box opens the Radio tab, and the **Details** link (since 1.11.0)
opens the «Rig Control Error» window with the last Hamlib messages (the same ones that end up in the detailed log).

**Common mistake:** the radio's COM port taken by another program (for example a logging or radio control program).
NBMODES keeps trying but cannot succeed: close the other program or use a shared CAT server (see the «Settings» chapter,
«Several programs on the same radio»).

## Clock and period

Digital modes such as FT8 need the PC clock right to within ±0.5 seconds.

- **Large UTC clock** (command card): the PC's UTC time.
- **NTP offset** (strip at the bottom right, for example «NTP +0.03 s»): how far the PC clock is ahead (+) or behind (−)
  compared with the NTP server (by default `pool.ntp.org`; right-click to choose another server). It turns red beyond
  ±0.5 s (if you use the correction described below, what counts is what is left after the correction).
- **Period bar**: «UTC time · period · seconds left»; **green** in your transmit period, **grey** while receiving,
  **red** while you transmit. With **Enable Tx** on it stays green while you receive the other station too.
- **TX 00/30** (or **TX 15/45**) box: in which part of the minute you transmit. **One click** changes it (first or second
  period), as in JTDX.

### Automatic clock correction

Since 1.11.0 NBMODES checks the clock by itself and **corrects it by itself** (item 476):

- **How it measures:** with the NTP server (by default `pool.ntp.org`, with other backup servers). If no server has
  answered for more than 30 minutes, it uses the **average DT** of the FT8/FT4 decodes: the median of the last 8
  periods with at least 3 stations (at least 3 such periods are needed before it counts).
- **When it warns:** beyond ±0.5 s; with the NTP offset beyond ±1 s it always warns, even if the DT looks good. If the
  NTP is good but the DT is off, it only warns: the delay is probably in the audio.
- **How it corrects:** it shifts its **own** periods (receive, transmit, UTC time of the decodes, large clock), by at
  most ±3 s. It does so one step per period, at the start of the period, never while you transmit or tune. The Windows
  clock is not touched.

The warning is a small window at the top right of the main window. It blocks nothing, does not take the keyboard and
makes no sound. For example:

- «⚠ Clock ahead 0.72 s (NTP)» (the numbers are written with a dot), with the **Correct … s** button, the **Remove
  correction** button, the **✕** and the **Correct automatically** box;
- after a correction: «PC clock ahead … s: corrected … s». The small window closes by itself after 30 seconds;
- if the clock is off by more than 3 s: «⚠ PC clock ahead … s: NBMODES corrects 3 s, the most it can», with the hint
  for fixing the Windows time (*Settings › Date & time › Sync now*; on Windows 7 *Date and Time › Internet Time ›
  Update now*).

With a **right-click on the NTP offset** in the strip at the bottom you find:

- **Correct automatically**: on by default; when off, NBMODES only warns, and corrects only if you press **Correct**;
- **Remove correction (… s)**: goes back to the PC clock as it is;
- **NTP server...**: to choose another server.

The correction **is not saved**: at every start you begin again from the PC clock.

> **Tip:** the correction is a help, not a cure. It is better to keep Windows synchronised with a program such as
> Meinberg NTP.

If an NTP program sets the PC clock back while you are receiving, the current period **is not lost** (item 580): it starts
again only if the time goes back by more than half a period. The log keeps one line «OROLOGIO: ora del PC tornata
indietro…», at most one per minute.

## Frequency: click and wheel

The large frequency is changed with the mouse, without opening menus. This works in the command card of the normal view
and, from 1.10.0, also in the large frequency of the strip in the compact and MSHV views.

- **Wheel**, without clicking, with the mouse over the frequency: over a digit it changes that digit; on the frequency
  but outside the digits it moves by ±1 kHz per step. The new frequency is shown at once and goes to the radio 150 ms
  after the last step, only once. While transmitting the wheel does nothing.
  Since 1.17.0, if the radio is slow to answer, no steps are lost and the digit no longer jumps back.
- **Click on the upper half** of a digit: raises it by one. **Click on the lower half**: lowers it by one. A
  **right-click** raises it. It also works with a finger on a touch screen. Fast clicks all count: four quick clicks on
  the kHz digit = 4 kHz.
- **Click beside the digits** (outside the numbers): the **«Dial frequency»** window opens, where you type the frequency
  in MHz (for example 14.074 or 14,074). If you type the kHz by mistake (14074) and that value falls in a band, it is
  understood as kHz. If the number cannot be understood the frequency does not change; the message «Frequency not
  understood: …» appears in the status bar, which is visible only in the JTDX view.

**With Doppler tracking on (EME)**, from 1.17.0, the number you type is the **sked**: type the agreed frequency, for example `144.125`, and NBMODES adds the Doppler. Before, you had to type the frequency already corrected.

**Example.** You are on 144.174 MHz in MSK144 in the MSHV view and the other station asks you to QSY to 144.360. Click
beside the digits, type `144.360`, OK. To go back down by 10 kHz, just turn the wheel over the tens-of-kHz digit.

## Common mistakes in the main window

- **«I can no longer see File, View, Decode…»:** since 1.11.0 they are all inside **☰ Menu** (or Ctrl+Shift+M), in
  every view.
- **«☰ Menu has gone»** (versions up to 1.18.0, normal and JTDX views): the **«Menus»** box in the command card is off, tick it
  again. Since 1.19.0 that box is gone and the menu is always in sight.
- **«I cannot see the pills»:** you are in the compact or MSHV view. Ctrl+Shift+P leaves the compact view, or use **☰ ›
  View › Main window arrangement › Normal view**.
- **«The volume changes by itself»:** since 1.11.0 the wheel on the volume and power sliders works only after a click;
  if the volume still drops, look in the detailed log for the line with the cause of the change.
- **«I cannot see the Status card»:** in the compact, MSHV and JTDX views the card column is not there. Turn on **Status
  and receive options cards in a separate window**.
- **«I chose an arrangement but the window does not change»:** it does not fit the window and NBMODES has chosen the
  closest one (the log says so), or you are in another view and the choice applies when you go back to the normal view.
- **«The font changed, but not at once»:** small screen and FreeType apply from the next start.
- **«The clock is red»:** the offset from the NTP server is beyond ±0.5 s. Synchronise Windows or use **Correct** in the
  warning.

# Settings

In the Settings you tell NBMODES who you are (callsign and grid), which radio you use, which sound card, how the auto-sequence should behave and where your log is. You usually set them once, at the first start, and then change them only when you change radio or cables.

**How to open them**

1. Menu **File › Settings...**, or the **F2** key.
2. A window opens with the tabs at the top (General, Radio, Audio…).
3. Change what you need and press **OK** to save. **Cancel** closes without saving anything.

If you open the Settings in the last seconds of a receive period, the window appears at the start of the next period: this way the final decode of the current period still runs and you lose no lines. While the window is open, decodes keep appearing in Band Activity.

**Search the settings.** Above the tabs there is the box **«Search the settings (e.g. PTT, serial port, UDP)…»**. Type one or more words (for example `PTT` or `watchdog`): the list shows the settings found; pick one and NBMODES opens the right tab and makes the box flash. It is the fastest way when you do not remember which tab holds an option. The idea comes from Decodium 4.0 Core Shannon (see «Extras»).

> **The wheel on fields.** A number box or a drop-down list changes value with the wheel **only after a click on the field**. Without a click, the wheel scrolls the page: this way you change nothing by mistake while scrolling.

**Look.** With an NBMODES theme (*View › Appearance › Theme*) the window takes the style of the rest of the program: pill-shaped tabs, boxes with rounded corners and **OK** in the theme color. The settings are the same and in the same places. With the «WSJT-X classico» theme the window stays as in WSJT-X. On small screens the window stays inside the screen and every tab scrolls.

**Other ways to fill in the settings**

- **File › Import settings from WSJT-X / JTDX / MSHV…**: copies radio, audio and station data from a program you already use.
- **File › Guided reconfiguration…**: repeats the steps of the first start (see «Installation and first start»).
- **File › Export NBMODES settings to a file…** and **File › Import NBMODES settings from a file…**: save all NBMODES settings to a file and load them back, useful before an update or to move them to another PC.

## The tabs at a glance

| Tab | What it holds | Where it is explained |
|---|---|---|
| **General** | callsign, grid, logbook filtering, display (language, screen, theme), auto-sequence behavior, end of the QSO (73 after RR73, RR73 to weak stations), modes not yet tested | below, «General: auto-sequence» |
| **Radio** | radio and CAT, split, mode, footswitch, PTT and TX lock between instances, Hamlib update, power, SWR, ALC and ALC calibration, TCI, Icom LAN | below, «Radio (CAT)» |
| **Audio** | sound cards, audio over TCI, Flex DAX, receive level, folders, power by band | below, «Audio» |
| **Tx Macros** | the ready-made free messages and the macros as in MSHV | — |
| **Reporting** | logging, PSK Reporter, UDP to other programs and extra UDP destinations, TCI, rigctld and DX cluster servers, ADIF output | below and in «Log and network services» |
| **Frequencies** | calibration, working frequencies, bands shown, transverter offsets, TX limits per band | below («Transverter offsets») |
| **QO-100** | settings for the QO-100 satellite | «Satellites and crossband» |
| **Notifications** | line colors and marks | «Colors, notifications and filters» |
| **Log and LoTW** | worked before, log sources, LoTW users, TQSL and daily downloads, CTY and CALL3 | below |
| **Advanced** | Best S+P, Cloudlog/Wavelog, log upload to QRZ and Club Log, Miscellaneous (tone spacing, clock, waterfall, decoders), JT65 parameters, eQSL, special activities (contest, Fox/Hound) | below, «Advanced», and «Log and network services» |
| **Extras** | Mode and Band rows, priority on slow PCs, rotator | below, «Extras» |
| **CPU LOAD** | the estimated and measured load of the functions | — |

> **Menu items and Settings.** Some choices are also in the menus: *Tools › TX power and SWR*, *Tools › Lock TX between instances…*, *Tools › Servers for other programs*, *Accessories › FT8/FT4 › Send 73 after RR73*, *View › Appearance › Theme*. The menu items stay, and they are the same choice as the box in the Settings: change one and the other follows. The rotator items (*Tools › Rotator (rotctld)…* and *Tools › Meteor scatter HOT A/B for the rotator…*) open the Settings directly on the **Rotator** box of **Extras**. If you press **OK** without changing anything, NBMODES writes nothing.

> **Sub-profiles.** If you use more than one callsign (for example IC8TEM and IC8TEM/P) you do not need to change the Settings every time: use the **sub-profiles** (profile pill in the blue bar, drop-down list or button, depending on the view), described in «Sub-profiles per callsign» in the chapter «Installation and first start». If you change callsign or grid here in the Settings, the active sub-profile follows them. If instead you change radio or sound card depending on the use, make a **full profile** for each: see «Full profiles: radio, audio and settings» in the same chapter.

## Radio (CAT)

**CAT** is the link NBMODES uses to read and change the radio's frequency and to put it into transmit. Without CAT you can still operate (radio «None»), but you change the frequency by hand and PTT must come some other way (VOX, or DTR/RTS on a serial port).

### Choosing the radio, step by step

1. Open **Settings › Radio**.
2. In the **Rig:** drop-down list choose your radio. Next to each name there is the **engine** that controls it: «Hamlib», «native CAT» (NBMODES's own commands for Icom, Kenwood and Yaesu), «Icom LAN», «TCI», «OmniRig», «DX Lab», «HRD». The same shows in the tooltip, as «Engine: Hamlib». The list joins the names used by WSJT-X, JTDX and MSHV: if you import the settings from one of those programs the radio is found again with no duplicates.
3. In **CAT Control** choose the **Serial Port:** (for example COM5). With a network radio the field is called **Network Server:**, with TCI **TCI Server:**.
4. In **Serial Port Parameters** set the **Baud Rate:** to the same value set in the radio's menu. Data Bits, Stop Bits and Handshake usually stay on «Default».
5. In **PTT Method** choose how the radio goes into transmit: **CAT** (the most common with modern radios over USB), **DTR** or **RTS** (on a serial port) or **VOX**.
6. In **Mode** choose **Data/Pkt** if the radio has a data mode (recommended), **USB** otherwise, **None** if you do not want NBMODES to touch the mode.
7. In **Split Operation** choose **None**, **Rig** or **Fake It** (see below).
8. Press **Test CAT**: if the button turns green the radio answers. If it takes more than one second, the line below the button shows how far the connection has got and, at the end, how long it took. Then **Test PTT**: the radio goes into transmit until you press it again.
9. Press **OK**.

> **Before Test PTT** put the radio on a dummy load or a tuned antenna, at low power: the radio really transmits.

At the bottom of the **PTT Method** box there are also **Block TX if another instance is transmitting** and **Lock group:**, for two or more NBMODES on the same antenna (see «Lock TX between instances», below).

**Example.** IK0NHT has an Icom radio connected with the USB cable, which shows up in Windows as COM5. He chooses the radio in the list, Serial Port COM5, the same speed as the radio's CI-V menu, PTT **CAT**, Mode **Data/Pkt**, Split **Fake It**. Test CAT green, Test PTT goes into transmit: OK.

> **Hamlib 5: do not use it with NBMODES.** Libraries called `libhamlib-5.dll` can be found on the net and inside some programs. They are development versions built by third parties: the Hamlib group, which is the official source, has not released version 5 yet (as of 14 December 2026). NBMODES uses **Hamlib 4.7.2**, the latest official one, already included in the installation: you do not have to download anything. Do not copy a `libhamlib-5.dll` into the NBMODES folder and do not rename it `libhamlib-4.dll`: the two versions are not compatible, and radio control may go wrong or stop. We will move to version 5 when the official one is out and after testing it.

> **«Update Hamlib» and CPU use (since 1.13).** On Windows, with the radio on a COM port, the Hamlib supplied with NBMODES waits for the radio's answer without keeping the processor busy. **Update Hamlib** replaces it with the official one, which does not have this fix: the radio works just the same, but NBMODES uses more CPU. To go back to the NBMODES one, just install NBMODES again.

### Find CAT settings

If you do not know which port or speed to use, the **Find CAT settings** button (next to **Test CAT**) tries them for you.

1. Switch on the radio and connect the cable. Close the other programs that use the same port.
2. Choose the radio in the **Rig:** drop-down list and, if you know it, the port.
3. Press **Find CAT settings**. A question tells you how many combinations of speed, handshake and RTS it will try on that port: answer **Yes**.
4. A bar shows the test in progress («Try 3 of 24:» followed by the settings it is trying). You can stop at any time with **Stop**.
5. When the radio answers, «The radio answered.» appears with the settings found and the frequency read: press **Yes** to use them.

The search never transmits and closes the radio control while it works. If the radio does not answer on the chosen port, it asks whether to try the **other serial ports**: say yes only if you are sure, because opening a port can move its RTS and DTR lines for an instant, and if one of those ports drives the PTT of a radio, that radio could transmit for a moment. When in doubt, lower the power or use the dummy load. A port already chosen for PTT is never tried.

The search works only with radios controlled by **Hamlib on a serial port (COM)**. It can also be started from the red radio error box in the main window (link **Find CAT settings...**).

### Split Operation: None, Rig or Fake It

In the digital modes it is best to transmit with the audio tone between about 1500 and 2000 Hz, where the radio's filter is cleanest. «Split» is for this: NBMODES moves the radio's frequency in transmit instead of sending a very high or very low tone.

| Choice | What it does | When to use it |
|---|---|---|
| **None** | no split: the radio stays on the same frequency in receive and in transmit | radio without CAT, or when you do not want NBMODES to touch the second VFO |
| **Rig** | uses the radio's split (VFO A to receive, VFO B to transmit) | radios that handle split well over CAT |
| **Fake It** (in Italian *Simula*) | NBMODES moves the radio's VFO at the start of the transmission and puts it back at the end | the safest choice with almost all radios; required with «native CAT» |

Things to know in 1.10.0:

- **Fake It puts the frequency back.** If at the end of the transmission the radio stays on the TX frequency (for example because a CAT command was lost to RF feedback), NBMODES sends the receive frequency again, up to 3 times. It never sends commands to a radio that is still transmitting, and it touches nothing if the radio has already gone back or if you moved it yourself. In the detailed log you find the lines `FAKE IT: …`.
- **Frequency not confirmed.** In receive, if the radio does not confirm a frequency after 3 readings, NBMODES sends the same command again (up to 2 times) before giving an error. In transmit it does not send it again: with radios that read the frequency back during TX too (Hamlib) the error stays, the radio control closes and PTT goes off.
- **None with the IC-9700 (and similar radios).** With «None», VFO B read at opening no longer becomes the transmit frequency, and if the radio has split left on, NBMODES switches it off before PTT. Before, you could call on 144.360 and transmit on 144.277.
- **Native CAT:** the radio's split is not available; if you choose «Rig» the warning «choose Split Operation "Fake It"» appears.
- **ExpertSDR** (TCI) sometimes switches split back on by itself when changing band: if NBMODES did not ask for it, it switches it off again at once.
- **ExpertSDR with «Rig» split** (since 1.13): when changing band ExpertSDR switches split off by itself. NBMODES switches it back on and waits up to half a second for the confirmation, with a second attempt; before, it closed the radio with «Rig Control Error». If the radio closes because of a fault just while NBMODES was setting its mode, the mode is set again by itself when the radio reopens (before, it could stay in LSB, with no decodes).

New things in 1.11.0:

- **Fake It and VFO B.** With «Fake It» a VFO B left over from another use (for example CW) no longer becomes the transmit frequency. Before PTT NBMODES checks the radio's transmit frequency: if it is more than 3 kHz off it corrects it; if it cannot, it **does not transmit** and writes «Tx not started: the Tx dial …», asking you to check Split Operation and the radio's VFO B.
- **Without CAT** (radio «None») frequency, mode and band are remembered on closing, and the next start begins from there. Before, it started again from 144.174.
- **«23 cm» pill.** In FT8 it goes to 1296.174, in FT4 to 1296.170. If after a few seconds the radio is still on the previous band, the status bar says so; with the IC-9700, IC-9100 and IC-910 it suggests swapping MAIN and SUB, because the two cannot be on the same band.

**PTT guard (since 1.19.0, Windows only).** If NBMODES crashes or is force-closed while transmitting, a small separate program (`nbm-ptt-guard.exe`) releases the radio's PTT. It starts by itself with **CAT** PTT and Hamlib, native CAT, TCI, Ham Radio Deluxe and DX Lab Commander radios; it does not start with **DTR**, **RTS** or **VOX** PTT, with OmniRig or with Icom LAN. Keep the radio's own transmit time limit (TOT or Time-Out Timer menu) on anyway, if it has one.

> **Common mistake:** Split «Rig» on a radio that does not handle VFO B well over CAT. Symptom: you transmit on a frequency different from the one you see. Try **Fake It**.

### SDR radios with TCI

With SDR radios that speak **TCI** (ExpertSDR and SunSDR, Thetis and compatibles) both CAT and audio go over the network, with no audio cables.

1. In **Rig:** choose **TCI-client1** (or **TCI-client2** if you need a second TCI setup: each one remembers its own address).
2. In **TCI Server:** type address and port. Empty means `localhost:40001`. ExpertSDR3 and SunSDR use port 40001, Thetis 50001. Add `#2` for the second receiver (for example `localhost:40001#2`).
3. In **Settings › Audio** tick **TCI audio RX** and **TCI audio TX**: there is no need to choose a sound card.
4. Press **OK**.

The **CAT Control** box also has **AGC off via CAT in MS modes** (off by default, since 1.13): entering MSK144, FSK441, JT6M, JTMS or ISCAT, NBMODES sends the radio the command to turn the AGC off. It is the same choice as the button of the reminder (see «The radio's AGC must be off»); before, once on, it could be turned off only in the `.ini` file.

With TCI, more options appear in the **CAT Control** box:

- **Allow NBMODES to adjust AGC** (off by default, proposed by IZ0JNY). NBMODES slowly adjusts the radio's receive gain so that the input level stays around 30 dB on the level meter. It works only in receive (periods with even one instant of TX do not count), starts correcting beyond ±6 dB and stops within ±3 dB, makes at most one 3 dB step every two periods and never goes more than 20 dB away from the value found at start. If a peak overloads, it steps down anyway. For the whole session it remembers the gain of each band: going back to a band already used, it starts from there. If you change the gain yourself (knob or ExpertSDR), NBMODES keeps your value and stops adjusting until you turn the option off or close the radio. Turning the option off or closing the radio puts the gain back as it was.
- **TX audio buffer:** the transmit audio buffer time asked of the SDR program (from 0 to 500 ms). By default «SDR default»: NBMODES sends nothing and the SDR program's value applies. Do not use it to correct the receive delay: you would get the DT of your signal wrong.
- **Audio at 12 kHz** (off by default): asks the SDR program for audio at 12000 Hz instead of 48000. Four times less data arrives and NBMODES does not have to resample: **recommended on old PCs**. If the SDR does not accept it, it keeps working at 48000 as before. It applies from the next time TCI audio starts; on closing, the SDR goes back to 48000.

**If the TCI link drops** (the SDR program closes or the network drops) NBMODES retries by itself every 5 s, with no dialogs, and when it is back it restores audio and frequency. If the link drops while you transmit, transmission stops and stays stopped until you enable TX again yourself.

**If the TCI server closes the connection at once** (since 1.13). At the third attempt in a row the red box gives the address and says what to check: «The TCI server at localhost:40001 accepts the connection and closes it at once: check the TCI port in ExpertSDR/Thetis, or whether another program is using it». If the SDR program is open but stopped, you read «TCI: the SDR program is not started (press Start/Power in ExpertSDR/Thetis)». With the audio from TCI, while the link is down a second «No receive audio» box no longer appears: the fault box adds «The audio also comes from TCI: it will be back by itself.».

**When the TCI connection stops** (since 1.11.0). Sometimes the SDR program stays stuck with the connection still open (program frozen, SunSDR losing the network, PC waking up from sleep). Now NBMODES notices it:

- after 5 seconds without messages it sends a test to the SDR program;
- if the RX audio has not arrived for 10 seconds but the connection answers, it asks for the audio again (at most every 30 seconds);
- after 20 seconds without signs of life it closes the connection and reconnects by itself every 5 seconds, never while you transmit.

The **«TCI connection lost»** box appears with «The SDR program (ExpertSDR, Thetis...) stopped answering with the TCI connection still open.» (or «…closed the TCI connection.») and «NBMODES reconnects by itself every 5 s; nothing is transmitted until the connection is back.». In the status bar you read «TCI: no connection with the SDR program for … s» and, when it is back, «TCI: connected again to the SDR program after … s.»

> **Where they come from.** The TCI link recovery takes the idea from JTDX-VU by Manoj Kumar R, VU2CPL (GPLv3). **TX audio buffer:**, **Audio at 12 kHz** and the gain remembered per band in the AGC come from ideas in JTDX 2.2.160 (JTDX team of UA3DJY and ES1JA, GPLv3).

**Radio transmitting without NBMODES** (since 1.13, TCI only). If the radio transmits but NBMODES did not ask for it (MOX left pressed, another program, a lost command), after **10 seconds** the red box **«The radio is transmitting but NBMODES is not»** appears. After **20 seconds** NBMODES sends the stop to the radio and writes it in the log. If the radio does not obey, it repeats the stop twice more, then tells you to put it back to receive by hand. A short manual MOX is left alone, and NBMODES's own transmissions (messages, Multi Answer, Tune, CW, JTTY) are never stopped by this check. **Warning:** if you transmit with another program on the same SDR receiver for more than 20 seconds in a row (for example WSPR or phone), NBMODES stops it: in that case close NBMODES or use the other receiver.

**Frequency refused.** If the SDR does not accept a frequency, this appears: «The SDR did not accept the frequency via TCI. The TCI connection stays open: choose another frequency or band.» The window goes back by itself to the SDR's real frequency, so you do not decode on the wrong band.

### Icom LAN

With Icom radios that have a network socket (IC-7300MK2, IC-705, IC-9700, IC-7610, IC-905) you can choose the radio **Icom LAN**: CAT, PTT and 48 kHz audio go over the network cable, with no USB cable and no sound card.

1. On the radio switch on **Network Control** and set the network user and password. Set the modulation input of the
   DATA mode you use to **LAN**: on the IC-7610 it is *SET › Connectors › MOD Input › DATA1 MOD*, ACC from the factory. If
   it stays that way the radio transmits, but without audio.
2. In **Rig:** choose «Icom LAN». In **Network Server:** type the radio's address (for example `192.168.1.50`).
3. In the **Icom LAN** box that appears type **User:** and **Password:** (the password stays in the system keychain, never in the settings file). **CI-V port:** and **Audio port:** usually stay at 50002 and 50003.
4. The box **RX and TX audio over the network (48 kHz)** is ticked by default: audio goes over the network cable and PTT goes via CAT. Untick it if you prefer audio from the sound card.

On the IC-7610, in *SET › Connectors › LAN AF/IF Output*, leave **Output Select** on AF and set **AF SQL** to OFF (Open),
otherwise the audio may stop when the squelch is closed. Keep **Dualwatch** off and the **Main** band selected.

If you switch split on at the radio, NBMODES switches it off before transmitting. The DATA number (D1, D2, D3) and the
filter you chose on the radio stay yours.

The model is recognized by itself on connection. *Still to be tested with all radios.*

The link follows the Icom protocol as documented by wfview (Elliott Liggett W6EL, Phil Taylor M0VSE and contributors, GPLv3) and kappanhang (Norbert Varga HA2NON, MIT); the core comes from MSHV-IC8TEM by IC8TEM.

### Rig Data: power and SWR

- **Read and display PWR and SWR**: with Hamlib radios that allow it, NBMODES reads power and SWR during transmission and shows them.
- **Yaesu FT-847** (since 1.11.0, item 504): tick this box and set the **METER** key of the radio to **PO**: in transmission NBMODES shows the power as JTDX does (indicative watts, from the radio's meter). The FT-847 power **cannot be set via CAT**: in place of the **Power** slider there is the text «Power: set on the radio».
- **Halt Tx when SWR stays above** [threshold] **for** [seconds]: off by default. It needs the box above (Hamlib) or a TCI radio. If during transmission the SWR stays above the threshold (2.5 by default) for the chosen seconds (2 by default, from 0 to 10; with 0 the box shows «2 readings»: two high readings in a row are enough), NBMODES stops TX, shows a warning and writes the reason in the detailed log. It does not act on bands with a transverter. The threshold (from 1.2 to 5.0) is the same as in *Tools › TX power and SWR › Stop TX above SWR*. The idea (SWR above threshold for 2 s in a row, then TX stops) is by VU3EXH, from the sBITX firmware.

> **Tip:** if the check trips «for nothing» while the tuner works in the first instants, raise the seconds instead of raising the threshold.

**Switching the radio on and off (since 1.11.0, as in JTDX).** The same tab has two boxes, off by default: **Switch on
the radio at startup** and **Switch off the radio when closing**. By hand: **☰ › Tools › Radio power › Switch on the
radio** and **Switch off the radio…**. Switching off always asks for confirmation and never happens while transmitting
or with Enable Tx on; after switching off by hand the CAT does not reopen by itself. It works with the Hamlib radios that
allow it and with the native Kenwood and Yaesu CAT; with Icom radios only switching off, with TCI only switching on.

**ALC and Vol TX.** With **Lower Vol TX when the radio's ALC works** (on by default; in **Settings › Radio › Rig Data**,
below the SWR, and in **☰ › Tools › TX power and SWR**: same choice)
NBMODES lowers Vol TX when the radio's ALC works too hard, at most 6 dB below the value you chose, and says so in the
status bar. Since 1.11.0 that limit stays fixed (before, it dropped a little at every restart, Tune or band change) and
Vol TX no longer drops with radios that send the ALC only as 0 or 100 % (for example the Elecraft K4). The limit is
reset when you move Vol TX yourself or do the ALC calibration.

On the row below there are two warnings, off by default. Both need power and SWR read over CAT:

- **Warn if ALC stays over half scale**: if in transmission the ALC stays above 50 % for 3 seconds, the status bar warns
  once per transmission. Lower Vol TX: digital modes should not use the ALC.
- **Warn if power drops under half**: if in transmission the power stays below half of the previous transmission on the
  same band for 3 seconds, the status bar warns once. Check antenna, amplifier and cables.

**ALC calibration with Tune › ALC target:** (box at the bottom of **Rig Data**) the ALC reading you want at the end of
the calibration (from 5 to 25 %, 20 % by default). The calibration starts from **Tools › Calibrate ALC with Tune…**: it
asks for confirmation, **transmits a carrier** (Tune) for at most 25 s and moves Vol TX until the radio's ALC reaches
the wanted value. You need a radio that sends the ALC over CAT. Stay below 30 %: above that, NBMODES lowers Vol TX by
itself during transmission. Use the dummy load or a tuned antenna.

### When CAT drops

It happens: the radio switches off, the USB cable comes loose, another program takes the port. NBMODES behaves like this:

- **It reconnects by itself**, with no dialogs: one attempt every 5 s for the first minute, then one every 30 s. Never during transmission, and not while the Settings are open.
- **Radio off at start** (since 1.13): if the radio does not answer, after a few seconds **Monitor** turns on anyway: waterfall and decodes work. Until the radio answers NBMODES sends it no commands, reports no spots and **does not transmit** (not even Tune and JTTY): a box says that the radio is not connected. If you choose a frequency, the radio goes there as soon as it answers; once it connects everything is back to normal. Monitor stays off if you chose «Monitor off at startup» in the Settings, if the audio comes from TCI, in Echo and in FreqCal, or if you have already pressed **Monitor** or **Stop**. If you try to transmit, the red box says «Transmission not started: the radio is not connected».
- In the main window the red box «Rig Control Error» appears with the reason and the sentence «NBMODES reconnects by itself every 5 s; transmission stays off until you enable it again. After the first minute it tries every 30 s.» The box has the links **Settings**, **Find CAT settings...** and (since 1.11.0) **Details**, which opens the last Hamlib messages (also in the detailed log) or says «Hamlib gave no further details.».
- Since 1.11.0 the box shows only the last sentence of the Hamlib error, the one that matters. If the port is busy («Access denied» or port already open) it adds: «The radio's port is held by another program, or by a copy of NBMODES that did not close: unplug the radio's USB cable for a few seconds (or restart Windows).»
- **Radio stuck inside the driver** (since 1.11.0): sometimes the connection stays stuck inside the driver of the port and the radio no longer receives the commands. NBMODES checks every 5 seconds; if after 45 seconds the radio has still not answered, the box and a message in the status bar appear: «The radio does not answer: the connection has been blocked inside the driver of its port for … s, so band and frequency changes cannot reach it. Unplug the radio's USB cable for a few seconds (or switch the radio off and on): NBMODES reconnects by itself.» When it is back: «The radio answers again.»
- If you choose a band while the radio is stuck, the band is chosen anyway and the radio goes there as soon as it answers (tooltip «The radio is not connected (NBMODES is reconnecting): … is selected and the radio will be moved there as soon as it answers.»). Transmission instead does not start: «TX not started: the band you chose has not reached the radio yet.»
- If the radio does not answer at all, the box adds: «The radio does not answer: is it switched on? Are the cable and the port right? Is another program (Ham Radio Deluxe, Log4OM, N1MM...) using the radio's port?»
- **Transmission stays off** until you press **Enable TX** yourself.
- If a band is **refused by the radio** (for example 144 MHz on an HF-only radio), a warning appears at once that does not block anything: you can change band and the frequency stays editable.

**Isolated CI-V errors** (IC-7300 and similar): Hamlib retries the reading three times before closing the control. Tip: keep *CI-V Transceive* off in the radio's menu and do not put other programs on the same CI-V port.

To find out what is wrong:

- **Help › Station check…** runs a check that changes nothing: COM ports, sound cards, other radio programs open, Windows clock, UDP to the log, and what changed compared with a session that worked.
- **File › Verbose log › Radio CAT in detail (larger log)** writes every exchange with the radio in the detailed log. Turn it on only to look for a problem and then turn it off: the file grows fast.

**Closing and stuck copy** (since 1.11.0). On closing NBMODES waits for the radio at most 10 seconds, then saves and exits even if the driver of the port is stuck. After 1.12.0 (item 652) the same holds for the sound card and the SDR (at most 5 seconds) and for the whole closing (at most one minute); QSOs, log and settings are saved before these waits. Only a QSO import still running is always waited for, before that minute, so that the log is not left half written. On Windows a copy stuck inside the driver of a port may stay in Task Manager even after that: NBMODES starts again all the same. If at the next start it finds a copy of NBMODES still open:

- if that copy is still closing, it says «The previous … is still closing: waiting for it to finish...» (usually a few seconds, at most a little over a minute, with the **Don't wait** button);
- if it is still closing after that wait, it says that it may be saving its files or finishing a QSO import: leave **Cancel** and try again after a minute, because closing it by force can leave the log half written;
- if that copy does not respond, it says «… is already running, but that copy does not respond (it may have got stuck while closing).» with the **Close the stuck copy and start normally** button;
- if not even Windows manages to close it, the copy is stuck inside the driver of the radio's port: unplug the radio's USB cable for a few seconds;
- a lock left by a copy that no longer exists is removed by itself, without questions;
- if it says «… is already open», first look for that copy in the taskbar (in the Dock on the Mac): it may only be minimized. If it has no window at all, the message explains how to close it: from Task Manager on Windows, with Option-Command-Esc and **Force Quit** on the Mac.

On the Mac, a double click on an NBMODES left running without windows shows nothing, not even a message: press **Option-Command-Esc**, choose NBMODES, click **Force Quit** and open it again.

### Transverter offsets

With a transverter (for example a 144 MHz radio to operate on 10368 MHz) NBMODES must know how much to shift the frequency.

1. Open **Settings › Frequencies**, tab **Transverters and calibration**, box **Station Information**.
2. Add a row for the band and type the **Offset** = radio frequency − frequency shown. Example: radio on 144 MHz to show 10368 MHz → offset −10224 MHz.
3. If the offset is different in transmit (transverter with separate oscillators), type it in the **TX offset** column; «= RX» means the same as receive. The TX offset is used with Split **Rig** or **Fake It**.
4. Select the row: below the table you read where the radio will go, for example «3cm: to display 10368.200 MHz the rig will go to 144.200 MHz.». If the sign is wrong and the radio would go below 0 Hz, it tells you.

**The three tabs of the Frequencies page.** **Working Frequencies** has the table at full height, readable even at 1024x768; above it are the **Band:** and **Mode:** filters and the buttons to insert and delete rows. The filters only hide: the other rows stay in the list, and *Delete* removes only the ones you see. **Bands and TX limits** has **Bands shown** and **TX limits per band**. **Transverters and calibration** has **Station Information** and the frequency calibration.

In the **Bands and TX limits** tab, the **Bands shown** box lets you switch off the bands you do not use, as in MSHV: they disappear from the pills and the band lists, but their frequencies stay in the list.

**TX limits per band.** Below **Bands shown** there is the **TX limits per band** box: **Band:**, **from**, **to** (in MHz) and the **Band default** button. By default each band is the whole band (ADIF). Narrow it to what your licence allows: NBMODES warns you before transmitting outside these limits. **Band default** goes back to the whole band.

### Footswitch T/R

The **Footswitch T/R** box (box **Use footswitch**, **Port:** and **Input:**) lets you go into transmit with a pedal connected to a status line of a serial port, like Tune but with no tone. It is meant for EME in manual CW with Doppler correction. Use a port that serves neither CAT nor PTT; transmissions with the pedal stop after 3 minutes.

### Several programs on the same radio

Often the log program (Log4OM, N1MM, a rotator program…) wants to read the radio's frequency while NBMODES uses it. A serial port, though, can be opened by only one program. Instead of a port splitter (com0com and similar) use the NBMODES servers:

- **Tools › Servers for other programs › rigctld server for other programs (127.0.0.1:4532)**: the other programs choose the Hamlib radio «NET rigctl» (model 2) with address `127.0.0.1:4532`. They read and set the NBMODES frequency without opening the radio's CAT port. PTT stays with NBMODES.
- **Tools › Servers for other programs › TCI server for other programs (ws://127.0.0.1:41001)**: for programs that speak TCI (loggers, panels, skimmers). They receive the RX audio and the CAT state; transmission stays with NBMODES. The details are in «The TCI server for other programs», below.

The same switches are in **Settings › Reporting**: **TCI server on** in the **TCI server for other programs** box, and **rigctld server (Hamlib NET rigctl), port** in the **Other servers for other programs** box (see «Reporting: UDP and logging programs»).

Both items are off by default; a tick turns them on and the choice stays at the next start. If the port is already in use the item turns off and a warning appears: for the rigctld server «Port 4532 is already in use (is another rigctld running?)», for the TCI server «Port 41001 is already in use».

**Example.** IZ7NLJ uses NBMODES and a log program on the same PC. In NBMODES he turns on the rigctld server. In the log program he chooses the Hamlib radio «NET rigctl», address `127.0.0.1:4532`. Now the log follows the NBMODES frequency and the two do not fight over the COM port.

**Why it is better than a splitter.** With a splitter on the CAT port, the replies meant for the other program arrive too. NBMODES throws them away, but if 8 times in a row it gets no reply to its power and SWR reading, it shows the **«CAT: missing replies»** box: frequency and PTT keep working, and the warning tells you to connect the other programs to the rigctld server.

#### The TCI server for other programs

The TCI server passes NBMODES' audio and CAT to programs that speak TCI, for example a skimmer, a panel or a logger on this PC or on another PC at home.

**How to turn it on.** Tick **Tools › Servers for other programs › TCI server for other programs**. The item's text shows the real address to connect to, for example `ws://127.0.0.1:41001`, or `ws://192.168.1.10:41001` with the local network. In the other program choose a TCI radio at that address.

**The parameters.** You change them from **Tools › Servers for other programs › TCI server parameters…**. The same fields are also in **Settings › Reporting**, in the **TCI server for other programs** box, together with the **TCI server on** box. The two places always stay aligned, and the choice is saved in the configuration file.

- **Port**: 41001 by default. It cannot be the port of the radio's TCI server (ExpertSDR 40001, Thetis 50001), nor the one of the rigctld server, nor one already in use. At OK the reason appears in red.
- **Listen on**: **Only this PC (127.0.0.1)**, the default and the safest choice, or **Local network**. With the local network every PC at home can connect, without a password. NBMODES refuses public addresses and web pages opened in a browser, but never open this port on the router. Windows may ask to let NBMODES through the firewall: allow it only for private networks.
- **RX audio**: when ticked, the programs that ask for it receive the audio NBMODES is receiving, from the sound card or from the radio's TCI. **Default audio** is the format for programs that do not ask for one: sample rate (12000, 24000 or 48000 Hz), sample type and mono or stereo. Almost all TCI programs choose their own format.
- **CAT**: **Read only** or **Read and change the frequency**. In read only the programs see frequency, mode, split and transmit state, but change nothing.

**It restarts by itself.** If the server is on, at OK it restarts by itself with the new parameters. With a new port, address or default format the connected programs disconnect and reconnect. Audio on/off and CAT apply at once, without disconnecting anyone.

**What passes:**

- the RX audio, in the format the program asks for;
- the frequency, the radio's real mode, the TX VFO, split and transmit state, updated as soon as they change;
- if chosen in the parameters, frequency changes from the other program (not while transmitting).

**What stays blocked:** transmission, TX audio, split and mode. PTT stays with NBMODES, with its TX protections. Another program cannot put NBMODES on the air. NBMODES keeps mode and split because they go with the digital mode in use. If a logger changed the mode, NBMODES would stop TX and refuse frequency changes. With the mode not under control, an FT8 signal could go out in CW or AM.
#### Lock TX between instances

If you open two or more NBMODES (started with `--rig-name`) that share an antenna, an amplifier or a band, you can stop them from transmitting together.

1. In each instance open **Tools › Lock TX between instances…**, or **Settings › Radio**, at the bottom of the **PTT Method** box (same choice).
2. Tick **Block TX if another instance is transmitting**.
3. In **Lock group:** type the same name in all the instances that must block each other (for example `antenna 1`; capitals and spaces at the ends do not matter).
4. Press **OK**.

When an instance of the group transmits, the others do not start: in the status bar you read «Tx blocked: the instance "…" of the lock group "…" is transmitting. Tx starts when it ends, if still in time, otherwise in the next Tx period.» It works only on the same PC, with no network. If an instance closes badly the lock is released at once; if instead it stays open but stuck, the lock is released after 20 s. It is off by default. The idea comes from the «transmit interlock» of WS-Hub by WA1HCO; the NBMODES code is written from scratch.

#### Two NBMODES on the same radio: listen only

Since 1.11.0, if you open a second NBMODES with the **same radio** as one already open, the second does not hang while it fights for the port: it starts **without CAT, listen only**. The **«Radio already in use»** box appears: «Another NBMODES is already controlling the radio «…» (…). This copy starts without CAT for this session: it only receives the audio, does not control the radio and does not transmit. Your settings are not changed: to control the radio from here, close the other NBMODES and restart this one.»

- Enable Tx, Tune and CQ are grey; the TX row says «Listen only: the radio is controlled by another NBMODES, no transmission.».
- **Test CAT** (*Settings › Radio*) in this copy stays **red** and Test PTT stays off: the «Radio already in use» message says that the test cannot be done from this copy.
- With audio via TCI the second copy does not even receive the audio.
- It applies to the same COM port or the same TCI (same address, port and receiver: RX1 and RX2 of the same radio do not block each other). It does not apply to None, rigctld, Omni-Rig, DX Lab, HRD and FLRig, which already know how to share the radio.
- When the radio is free again, «This NBMODES controls the radio again.» appears.

### Yaesu FTX-1: MAIN and SUB with two NBMODES

With the Yaesu FTX-1 you can follow two bands at once (MAIN and SUB receivers) with **two NBMODES**, one per receiver. You need the **ftx1_rigwrap** proxy by Takeshi Mishima, JK1VUZ (github.com/takeshi-mishima/ftx1_rigwrap): it is not part of NBMODES; download and start it separately, following its own instructions.

1. Start the proxy. It talks to the radio through Hamlib `rigctld` (model 1051, the «Enhanced» COM port, usually on port 4534) and offers two ports: one for MAIN (usually 4535) and one for SUB (usually 4536). Check the numbers in the proxy's guide.
2. Start two instances with different names: `nbmodes --rig-name=MAIN` and `nbmodes --rig-name=SUB`. Each has its own settings, log and folders. With **View › Instance color…** you can give each one a different color, so you do not mix them up.
3. In each, **Settings › Radio**: radio **Hamlib NET rigctl**, server `127.0.0.1:4535` (MAIN) or `127.0.0.1:4536` (SUB); PTT **CAT**; Mode **Data/Pkt**; Split **None** or **Fake It** (never «Rig»).
4. Audio: each instance uses its own channel. The proxy comes with the `ftx1_audio_swap` tool and its guide explains how to split the channels with Equalizer APO.

Only the instance on the radio's operating band transmits; the other one listens. Do not turn on **Enable TX** in both. For more safety turn on **Lock TX between instances** in both, with the same group.

> **Old PCs:** two instances of NBMODES need twice the RAM and CPU. On a PC with 4 GB and 2 cores use the compact view and check in *Help › Resources (RAM and CPU)…* how much RAM and CPU NBMODES and its decoders use.

## Audio

In the **Audio** tab you choose where the radio's sound comes from and where the sound to transmit goes.

1. Open **Settings › Audio**, box **Soundcard**.
2. In **Input:** choose the card that receives the radio's audio (for radios with USB it is usually called «USB Audio CODEC» or similar). Next to it choose the channel: **Mono**, **Left** or **Right**.
3. In **Output:** choose the card that takes the audio to the radio, with its channel.
4. If you have just connected the radio and do not see it in the list, press **Refresh**. **Sort alphabetically** puts the cards in name order.
5. Press **OK** and look at the level meter in the main window: with the radio on an empty band it should stay around 30 dB.

Other boxes in the tab:

- **TCI audio RX** and **TCI audio TX**: with a TCI radio the audio comes in and goes out over the network (see «SDR radios with TCI»).
- **Receive level** (box below **Soundcard**):
  - **Adjust Vol RX automatically (level meter near 30 dB)** (off by default): only in receive, at most one 3 dB step of the Vol RX slider every two periods, when the average stays outside 24-36 dB. Periods with transmission do not count. It is not used together with the TCI AGC.
  - **Warn when the sound card input is saturated** (on by default): a message in the status bar (at most every 5 minutes) when many samples reach full scale before Vol RX. Vol RX cannot fix this: lower the radio's USB/AF output or the Windows recording level.
- **Remember power settings by band** › **Transmit** and **Tune**: NBMODES remembers the Vol TX level for each band, separately for transmitting and for Tune.
- **Save Directory** and **AzEl Directory**: where the WAV files and the azel.dat file go.

**Vol RX and Vol TX.** The two volume sliders are in the controls card of the main window (where exactly depends on the view and on the window width). The dB value can also be typed by hand. Vol RX sets the level that reaches the decoder; Vol TX the level sent to the radio. Set Vol TX so that the radio's ALC barely moves, or not at all.

**The audio indicator.** In the Status card an indicator shows the input level. If in receive no audio arrives for more than 5 s, the red box **«No receive audio»** appears, which says where it should have come from (the sound card, the radio's TCI audio or the SDR) and sends you to check *Settings › Audio*. TX stops and **Enable TX** goes off: when the audio is back, you switch it on again. With a normal sound card NBMODES restarts it by itself every 5 s until audio comes back. It looks for the card by name and does not open a different one. This also covers the sound card inside the radio, if the radio was off when you opened NBMODES: when you switch it on, audio starts by itself within half a minute, on receive and transmit, without going through Settings. If the transmit card is missing, TX stops with an error instead of going out from another one. If instead the audio arrives but is completely silent, the indicator says «silent: radio off, wrong or muted input?» and, after a whole period of listening (at least 20 s), the box **«Receive audio is silent»** appears.

**Power.** Next to Vol TX the **Power** slider (0–100 %) appears only if the radio, connected via CAT through Hamlib, lets NBMODES read and change the RF power. When the radio is opened NBMODES reads the power and shows it; it changes it only when you move the slider (one single command when the slider stops) and then reads back the value the radio actually took. With radios that do not offer it (or with CAT «None», OmniRig, TCI) the slider stays hidden.

### FlexRadio: the SmartSDR DAX devices

With a FlexRadio the audio goes through the virtual **DAX** devices of SmartSDR. For Windows they are ordinary sound cards: you pick them from the same list as the others. NBMODES helps you choose them.

1. Start SmartSDR and DAX.
2. In **Settings › Radio** choose a Flex radio: «FlexRadio 6xxx» or «FlexRadio SmartSDR Slice A…H».
3. Open **Settings › Audio**. Below the list of cards the line «SmartSDR DAX sound cards found: …» appears, with the **Use DAX** button.
4. Press **Use DAX**: **Input:** gets the «DAX RX» of your slice (slice A = channel 1, B = 2, and so on) and **Output:** gets «DAX TX», both in Mono. Until you press the button nothing changes.
5. Press **OK** to save (Cancel throws the choice away).

Two rules: the DAX channel that SmartSDR assigns to the slice must be the one of the «DAX RX» device chosen, and the DAX devices must not be the Windows default sound card. If «FlexRadio: DAX sound cards not found. Start SmartSDR and DAX, then press Refresh.» appears, do just that. The list of cards is read only with a Flex radio chosen, so whoever has no Flex does not lose time at opening (useful on slow PCs). *Not yet tested with a real Flex.*

## General: auto-sequence

The **General** tab holds the station data and the behavior of the auto-sequence, that is, of NBMODES when it carries the QSO forward by itself.

**Station Details.** Type **My Call:** and **My Grid:** (4 or 6 characters, for example JN70). **AutoGrid** lets an external program change the grid; **IARU Region:** is used for the frequencies of your region. These data go into the messages you transmit and into the log: check them carefully.

**Display.** Besides language (needs a restart), fonts and blank lines, there is **Screen (at next start):**

- **Automatic (small below 1600x900)**: the program decides at start (default choice);
- **Small screen (e.g. 1440x900, 1366x768)**: thinner buttons and fields, default font MS Shell Dlg 2 at 10 points;
- **Normal screen**.

At the bottom of the **Display** box there are also:

- **Theme:**: the colors of the whole program. It changes at once, without a restart. Same choice as *View › Appearance › Theme*.
- **Country prefix beside the name** (off by default): the decoded lines show the country prefix before the country name (for example «IT9 Sicily»).
- **Menu tooltips** (on by default): the explanations that appear when the pointer rests on a menu item.

**Modes not yet tested on the air.** The box **Enable JTTY (experimental)** (since 1.12.0) is off by default: JTTY has not yet been tried on the air with NBMODES. Ticking it lets you choose the mode; unticking it brings the block back (and if you were using that mode, it goes back to FT8 after OK). Q65 and JT65 are always enabled since 1.15.0.

### Behavior: when NBMODES stops calling

In the **Behavior** box, on the watchdog row, there are the rules that stop or change automatic transmission:

| Box | What it does | Default |
|---|---|---|
| **Tx watchdog:** | minutes of transmission without you touching anything, after which TX stops. The same value is also in the main window | as WSJT-X |
| **Repeats without answer:** | after how many transmissions of the same message without an answer the auto-sequence gives up («never» = 0) | 4 |
| **then CQ** | off: when the repeats are over, TX stops (Enable TX off, the DX call stays). On: the DX is cleared and it goes back to CQ | off |
| **MS: give up after:** | in meteor scatter random QSOs (MSK144, FSK441, JTMS, ISCAT, JT6M), with Auto on, after how many minutes without a ping from the station called it goes back to CQ | 10 min |
| **Stop Tx without the operator after:** | after that many minutes without mouse or keyboard on NBMODES the QSO in progress is finished, then TX stops and only you can enable it again (since 1.19.0, see below) | never |
| **Stop TX if the DX is not decoded for:** | stops TX (the DX call stays) when the station you are calling is not decoded at all, not even while it works others, for that many periods in a row. Values: «never», then from 2 up | never |
| **then wait for the DX and call again when decoded** | when the stop above trips, NBMODES waits for that DX (orange frame, as with a right click on Enable TX) and calls it again as soon as it is back. The same rule applies to every new call: if he disappears again for that many periods, TX stops and the wait goes on (since 1.14; before, the new call lasted as long as the Tx watchdog). At most 3 calls as long as the watchdog, or the same number of transmissions | off |
| **Pause while the DX works another station** | while you call the DX (Tx1/Tx2) and it works someone else, NBMODES does not transmit (Enable TX stays on) and resumes when that QSO ends, or after 4 periods without hearing it | off |
| **Allow TX on the same frequency as the DX** | FT8/FT4: if you call the DX on their own frequency and they answer someone else, TX goes on. Off: TX stops, as in WSJT-X and JTDX, so as not to cover the station the DX has chosen (it usually transmits right there, in your same period). Fox/Hound, contests, W&P+ Hunt and Multi Answer keep the stop. Asked for by IK0NHT | on |
| **Directed CQ only if for me** | automatic replies to CQs (Wait and Pounce, «CQ:») skip directed CQs not meant for you: another continent (CQ NA from Europe), CQ DX from your own continent, CQ with a frequency (CQ 145). Double-click always stays free | on |

The repeats and the stop for an undecoded DX apply in FT8, FT4 and FT2 with *Auto Seq* on; not with Multi Answer, Fox/Hound and contests. Exception: with Multi Answer the repeats apply to the stations you click. The stop for an undecoded DX comes from an idea in JTDX 2.2.160; «then wait for the DX…» was born from a request by IK0NHT.

**Example.** You call K1ABC with Repeats without answer 4 and **then CQ** off. After 4 full calls without an answer TX stops, without keying the radio for the fifth, and K1ABC stays in the DX Call: if you hear him again, press Enable TX. If instead K1ABC disappears completely from the waterfall (QSB, QRT), with **Stop TX if the DX is not decoded for: 3** TX already stops after 3 periods in which you do not decode him; with **then wait for the DX…** ticked NBMODES calls him again by itself as soon as he reappears.

> **Repeats or undecoded DX?** «Repeats without answer» counts your calls without an answer, even if the DX is heard very well. Calls (Tx1 and Tx2) made while the DX is working another station are not counted: the count goes on when he is free, and the watchdog remains the limit. They do count if the watchdog is off or if the DX works several stations at once (Multi Answer, Fox). «Stop TX if the DX is not decoded» instead notices a DX that is no longer heard.

**Stop Tx without the operator (since 1.19.0).** The Tx watchdog starts again with every new station: with Multi Answer, W&P+ Hunt, Wait and Pounce or automatic CQ the radio can transmit for hours with nobody there. This box counts the minutes since you last touched mouse or keyboard on NBMODES. When the time is over:

1. no new QSO starts and the one in progress is finished: at most 8 periods, never less than 3 minutes nor more than 15, even if the other station keeps repeating;
2. TX stops and a red box says why;
3. only you can start it again, with **Enable Tx**.

Only the NBMODES windows count: using other programs on the same PC, or commands from JTAlert and GridTracker, does not. The Tx watchdog keeps working as before. The limit is not used in WSPR and FST4W.

Other useful boxes in the **Behavior** box:

- **Enable Wait features** (this one is in the box below, **Additional features**): it must be on to use Wait and Pounce (see the W&P manual, *Help › NBMODES manual…*).
- **Disable Tx after sending 73**, **Calling CQ forces Call 1st**, **Tune watchdog**: as in WSJT-X.

At the bottom of the **Behavior** box there are three rules, all on by default:

- **FSK441 and JT6M: CW ID with the 73, even with «CW ID after 73» off**: in FSK441 and JT6M the 73 message carries your callsign in CW in the last seconds of the period. Off: the CW ID goes out only if **CW ID after 73** is ticked.
- **RX frequency follows the DX if it moves (FT8, FT4, Q65)**: if the station in DX Call transmits far from your RX frequency, the RX frequency moves to it and its line goes to the right window. The TX frequency does not change.
- **FSK441 random: QSY between 144.360 and 144.370**: when you go from MSK144 on 144.360 to FSK441, the radio moves to 144.370, and back to 144.360 when you return to MSK144. A different frequency (a sked) is never touched.

The **FSK441: 2nd decoder (N)** box is now in **Settings › Advanced › Miscellaneous** (see «Advanced», below).

**End of the QSO (FT8, FT4, FT2).** Below **Behavior** there is the **End of the QSO (FT8, FT4, FT2)** box.

**Send 73 after RR73** (on by default): after your RR73 the auto-sequence also sends a 73, as WSJT-X does. Off: the QSO ends with the RR73. Same choice as *Accessories › FT8/FT4 › Send 73 after RR73*.

**Repeat my RR73 when the other station is weak** (off by default). After the first RR73 (or RRR) to a station you sent a report at or below the threshold (**Report sent at or below**, −17 dB by default), Enable TX stays on and the RR73 is repeated (**extra RR73:** from 1 to 3). This way a lost RR73 does not leave the QSO half done. It stops at once if the station sends 73 or RR73, calls someone else or calls CQ. The QSO goes into the log only once, at the first RR73. Not with Multi Answer, Fox and Hound. The idea comes from Decodium 4.0 Core Shannon.

**Example.** You work IZ7NLJ, who arrives at −20 dB, and you send him −20. With the box on and the threshold at −17, after your RR73 NBMODES repeats it once in your next transmit turn, unless in the meantime IZ7NLJ has already sent his 73.

### Logbook filtering

Below the station data there is the **Logbook filtering** box, taken from JTDX. It makes only the right QSOs count as «worked before».

- **Use current callsign**: only QSOs made with your current callsign count (ADIF fields STATION_CALLSIGN or OPERATOR). QSOs without these fields count anyway. Useful if in the same log you have QSOs made as IC8TEM/P or with a special callsign.
- **Filter logbook starting from date/time (YYYYMMDDHHMMSS)**: only QSOs from that UTC date and time on count; empty = the whole log. Example: `20260101000000` to count only the 2026 QSOs, for a yearly award.

## Reporting: UDP and logging programs

The **Reporting** tab tells NBMODES what to do after a QSO and which other programs to talk to. Automatic logging, PSK Reporter, Club Log and QRZ are explained in «Log and network services»; here are the options of the **UDP** link (box **Application connections (WSJT-X UDP)**), the one used by JTAlert, GridTracker and many logs.

1. In **Application address:** and **Port:** type where the other program listens (usually `127.0.0.1` and 2237).
2. Tick **Accept UDP requests** if you want the other program to be able, for example, to pick a station with a click.
   From 1.19.0 another program can no longer close NBMODES: the closing request («Close») is always ignored.
3. Press **OK**.

NBMODES options:

- **Identify as WSJT-X over UDP** (off by default, asked for by IW1DQS): UDP messages go out with the name «WSJT-X» instead of «NBMODES-IC8TEM» (with the same `--rig-name` suffix). It is needed with log programs that accept only WSJT-X: try it if the log receives nothing from NBMODES. Do not use it if WSJT-X also sends to the same program: the two would look like one.
- **Do not send low-confidence (?) decodes over UDP** (an idea from JTDX): lines with «?» stay only in the window.
- **Send over UDP only CQ and messages to me**: less traffic to the other program.
- **ADIF output (UDP)**: it is a separate box, with the **Enable ADIF output** box and its own address. At every logged QSO it sends a simple ADIF record to the program waiting for it; it sends neither decodes nor status.

**Extra UDP destinations** (box below **Application connections (WSJT-X UDP)**). Up to 3 more programs that receive the same UDP messages as the main server (for example JTAlert, GridTracker and a log together), without multicast. Type a numeric address (or `localhost`), a colon and the port, separated by commas: `127.0.0.1:2238, 192.168.1.20:2237`. Below the box you read which ones will be used and which are discarded. They work only if the main UDP server is set. The idea comes from Decodium 4.0 Core Shannon.

**Logging the QSOs of other programs** (same box, from 1.17.0, off by default). If you also make QSOs with another program, it can send them to NBMODES over UDP:

- switch on **Log the QSOs that other programs send here, port** and leave **2334**; in the other program enter address 127.0.0.1 and the same port. Plain ADIF or the WSJT-X «logged ADIF» message will do;
- the received QSOs go into the NBMODES log and count as worked before. A QSO already in the log (same callsign, band and mode within 10 minutes) is not written twice;
- **Also from the other PCs on the network**: only if the other program runs on another computer;
- **Send them to the ADIF output (UDP) too, together with my QSOs** (on by default): if the **ADIF output (UDP)** is enabled, usually on port 2333, the logger receives the sum of the two logs.

Do not use the port of the ADIF output for the input. Received QSOs do not go to QRZ, Club Log, Cloudlog or eQSL, because usually the program that made them already sends them. If it does not, switch on **Upload them to QRZ, Club Log, Cloudlog and eQSL too** (off by default): they go only to the services you have switched on for your own QSOs.

**Servers for other programs.** Two more boxes in the same tab:

- **TCI server for other programs**: the **TCI server on** box and the server parameters (see «The TCI server for other programs»).
- **Other servers for other programs**: **rigctld server (Hamlib NET rigctl), port** (4532 by default; a new port applies at the next start of NBMODES, see «Several programs on the same radio») and **DX cluster server (telnet), port** (7300 by default) with **also from the network**. The DX cluster server sends «DX de» spots of the decoded stations to N1MM+, DXLog, Log4OM…: it is the same choice as in the wideband listening window (see «Send to other programs» in «SDR and wideband listening»). All off by default.

**In the Logging box**, at the bottom, two boxes on by default (the same as in *File › Log*, see «Log copies and checks»):

- **Warn when calling a station already worked (band and mode)**: after a double-click on a decode, the status bar says if the callsign is already in the log on this band and mode. It is only a warning.
- **Daily copy of the log (last 14 days)**: every day, and then every hour, the ADIF log and wsjtx.log are copied to the `log-copies` folder, one folder per day.

### Using JTAlert with NBMODES-IC8TEM

JTAlert does not know NBMODES-IC8TEM by name yet. At start-up it looks for the WSJT-X program (`wsjtx.exe`) and reads the UDP port from its settings. Once it is attached, the UDP messages are all it needs. So you only need to start WSJT-X once, before NBMODES. Procedure tested by IC8TEM with JTAlert 2.100 or later.

1. In WSJT-X, **Settings › Reporting**, note the «UDP Server» address and port (usually `127.0.0.1` and `2237`). Leave «Accept UDP requests» on.
2. In NBMODES, same tab, set **the same address and port**, turn on «Accept UDP requests» and turn on «Identify as WSJT-X over UDP». Close NBMODES.
3. Start WSJT-X. Start JTAlert and wait until it attaches (WSJT-X band and mode appear at the top).
4. Close WSJT-X. **Leave JTAlert running.**
5. Open NBMODES. After a few seconds JTAlert receives the decodes, alerts and logged QSOs. Double-clicking a callsign in JTAlert answers it in NBMODES.

Notes:

- **Never run WSJT-X and NBMODES at the same time** on the same UDP port or the same radio (CAT and audio).
- The port must be the same in both programs. JTAlert reads it only at start-up: if you change it, close everything and start again.
- If you restart JTAlert, repeat steps 3, 4 and 5.
- «Identify as WSJT-X over UDP»: keep it on. NBMODES then uses the same UDP name as WSJT-X («WSJT-X»), so JTAlert does not see a different program from the one it attached to. Change it only while JTAlert is closed: when it changes, NBMODES sends «closed» under the old name.
- If you use `--rig-name`, start WSJT-X and NBMODES with **the same** `--rig-name`. The UDP name becomes «WSJT-X - <name>» in both.
- For JTAlert, GridTracker and a logger together, use multicast, set the same way in both programs, or the NBMODES «extra UDP» list.
- Modes that JTAlert does not know (for example some NBMODES meteor scatter modes) may show as an unknown mode.
- JTAlert 2.100 and later do not run on Windows 7 or 8 (they need .NET 10). On Windows 7 use an earlier JTAlert with the same procedure (not tested by us yet).

## Log and LoTW

The **Log and LoTW** tab tells NBMODES where your QSOs are (to mark the «worked before») and who uses LoTW.

**Worked before.**

- **History sources...** opens the window «Worked-before history sources». At the top there is the **WSJT-X log (new QSOs are saved here):**, with **Change log...** and **Default log**. Below you can add other ADIF files as **read-only** with **Add files...** or **Add folder...** (with **Include subfolders**): they are used only to know who you have already worked; their QSOs are not copied into the log. **Remove** removes a source without deleting the files. The changes apply after **OK** in the Settings.
- **Rescan the ADIF log** reads the log again at once; below it you read the result of the last reading.
- **Also use the ADIF of another program**, off by default: tick it and choose the file with **Choose file…**. It is the short way to add a history source, and you also find it in **File › Log › ADIF of another program…**, where NBMODES itself offers the WSJT-X, JTDX and MSHV logs it finds on the computer.
  - The QSOs of that file count for «worked before», the colors, new DXCC and grids, the filters, Multi Answer and the hunt.
  - The file is **only read**, until you turn on **Also add my new QSOs there** (below). The QSOs of the other file are never sent to Club Log, eQSL, LoTW or other services.
  - All the QSOs are read, not only the FT8 ones: band and mode count the way you have chosen (**per band** and **per mode** in **'New one' and 'worked B4' status notifications**). So a country worked in CW does not show as new, if you do not want to tell the modes apart.
  - If the other program adds a QSO, NBMODES sees it within a few seconds. A QSO written in both logs counts only once.
  - If the file is missing (for example the USB stick is unplugged) a notice appears and NBMODES goes on. The QSOs already read stay valid while NBMODES is open, and the file is read again when it comes back.
  - If NBMODES starts with an empty log, the question appears by itself **once**: use it, import it or no.
- **Also add my new QSOs there** (from 1.17.0, off by default): every QSO you make with NBMODES goes, after the NBMODES log, also to the end of the file chosen above. So you find it in JTDX, WSJT-X or MSHV, which use the same ADIF format.
  - **When the other program shows them:** when you restart it. If it is already open, do not count on seeing them at once: the log is usually read at start-up. You can keep it open while NBMODES writes.
  - **Which QSOs:** only those made with NBMODES since the box was turned on. Not the earlier ones, not those imported or typed by hand in the **Log** window, not those of the Multi Answer with the separate log. Not those received over UDP from other programs either: they could come from the very program that keeps that file, which would then have them twice.
  - **The other program's file is safe:** NBMODES only adds at the end and never changes what is there. Before the first write, and then once a day when it writes, it makes a copy in `log-copies/altro-programma` (**File › Log › Open the log copies folder**) and keeps the last 5. A QSO that is already there is not repeated.
  - **If the file is busy, read-only or on an unplugged disk**, the QSO is already in the NBMODES log and waits in a queue: NBMODES tries again by itself, even after a restart. If the file ends with half a QSO, is not an ADIF file or the copy fails, NBMODES writes nothing and tells you.
  - **One callsign, one file:** the choice applies to the callsign and the file you turned it on with. If you change file, profile or callsign, writing is off until you turn it on there too. `/P` and the like count as the same callsign.
  - **Corrections:** if you correct or delete a QSO in NBMODES, the other file does not change. Do it in the other program too.
- **Only grid Fields sought**, **Include extra WAE entities**, **Highlight also messages with 73 or RR73**, **Highlight orange:** / **Highlight blue:** (with a list of callsigns, grids, prefixes or directed CQs): they set how stations are counted and colored.

**Example.** Until last year you used another log program and exported everything to `old-log.adi`. Add it with **Add files...**: the stations worked back then show as «worked before», but the new QSOs keep going only into the NBMODES log.

**LoTW users** (box **Logbook of the World User Validation**).

- The list of users is downloaded from the address in **Users CSV file URL:** with **Download now**. To keep it always up to date leave on **Update CALL3.TXT and LoTW every day** (box **TQSL and daily downloads**, below; also in **File › Lists and databases**).
- **LoTW user if uploaded within:** [365 days]: a callsign counts as a LoTW user if it uploaded its log to LoTW less than that many days ago.
- **or since** [date] (as in MSHV-IC8TEM): if you tick it, the date counts instead of the days. Whoever has the last upload before that date does not count as a LoTW user, and the days field is greyed out. A future date here leaves only those who upload today, that is almost nobody: for a future date use **until**.
- **until** [date] (from the version after 1.17.0, item 827, DD0VF; off by default): whoever has the last upload not later than that date counts as a LoTW user, and the days field is greyed out. With a **future date**, for example 01/01/2030, every callsign in the LoTW list counts, even if it has not uploaded for years, and the choice does not expire until that day. Together with **or since**: only those whose last upload is between the two dates, inclusive. If **or since** is in the future too, only **until** counts. Example: since 01/12/2025 until 01/01/2030.
- The **LoTW options…** link brings you here from every view: see «Filters».
- The **● mark at the end of the line** for LoTW users is turned on or off in **View › Appearance › Worked before › LoTW mark at the end of the line** (on by default).

**TQSL and daily downloads** (box below the LoTW users).

- **TQSL program:** the `tqsl.exe` used to send the log to LoTW, with the **…** button to choose it. Empty: NBMODES looks for it by itself.
- **TQSL station location:** the name of the Station Location in TQSL used to sign the QSOs sent to LoTW. Empty: NBMODES asks for it at the first upload.
- **Update CALL3.TXT and LoTW every day** (on by default): once a day NBMODES downloads the locators and the list of LoTW users by itself.
- **Fill in missing locators from G7VRD** (on by default): for decoded callsigns missing from CALL3.TXT, or with only a 4-character locator, NBMODES asks the public G7VRD service for the 6-character locator (at most 40 per minute, once a day per callsign) and writes it to CALL3.TXT.

Sending to LoTW is explained in «Sending many QSOs together (also LoTW and eQSL)», in the chapter «Log and network services».

**CTY and CALL3.** At the bottom of the tab there are **Download Latest CTY.dat** (the list of DXCC countries) and **Download CALL3.TXT for terrestrial use** / **Download CALL3.TXT for EME** (the list of active callsigns, which some decoders use to recognize real callsigns; the EME version is good for the JT65 Deep Search).

## Advanced

The **Advanced** tab holds the WSJT-X options for experts and some NBMODES options for the log, the clock and the decoders.

- **Cloudlog or Wavelog** and **eQSL.cc**: see «Log and network services». In **eQSL.cc** the **QTH:** field (your QTH nickname, if you have more than one QTH) can be filled in even with the upload of each QSO off: it is also used when you send a group of QSOs from the log window.
- **Log upload (QRZ, Club Log)**: **Upload each QSO to QRZ Logbook** and **Upload each QSO to Club Log**, off by default. The same choices are in *File › Log › Log upload (QRZ, Club Log)*: see «Automatic upload to QRZ Logbook and Club Log».

**Miscellaneous.** Besides **Tone spacing** and **Waterfall spectra** (as in WSJT-X) there are:

- **NTP server:** the server used to check the PC clock (`pool.ntp.org` by default). A right click on the clock offers the same choice.
- **Correct the clock used by NBMODES automatically** (on by default): NBMODES corrects its own time from the NTP server, or from the DT of the decodes when no server answers. The Windows clock does not change. See «Automatic clock correction».
- **Waterfall drawing:** **Automatic (GPU if suitable)**, **Always with the GPU** or **Always with the CPU**. Change it only if the waterfall stutters.
- **FSK441: 2nd decoder (N)** (on by default since 1.18.0): the same setting as the «2nd decoder (N)» box of the MS display (see «Meteor scatter»).
- **Late phase: MSHV engine** (on by default): it is used only with the late phase on (*Decode* menu). Turning it off saves CPU on old PCs.

**JT65 VHF/UHF/Microwave decoding parameters.** **JT65: maximum decodes per period:** **All** (default), 4, 8, 16 or 32. JT65 stops after that many decodes in one period, as «Max decoded signals» in MSHV: on slow PCs the decoder finishes in time.

**Special operating activity.** At the bottom of the box:

- **Automatic Hound when a Fox is heard** (on by default), **Warn when Hound is on the FT8 calling frequency** (on by default, since 1.18.0) and **Recognize SuperFox in normal FT8** (on by default when the PC has at least 4 processor threads): the same choices as in *☰ › Automation › DXpedition (Fox/Hound)*. See «Automatic Hound and SuperFox» in the chapter «Making a QSO».
  There is also **Hound: stop calling the Fox after** (since 1.19.0; from 1 to 30 minutes, 5 by default, as before): if the Fox does not answer you, transmission stops after that time. The time starts from **Enable Tx**: press it again to go on calling. In the last two minutes **HWD:2m** and **HWD:1m** appear, then **HWD:0m** when transmission has been stopped (for one minute at most): in the **Status** card, **Activity** row; in the JTDX view at the bottom, in yellow and then in red. The **Tx watchdog** still applies: if it is shorter, it stops first.

> **Old PCs:** on a PC with 2 cores and 4 GB you can turn off **Decode › FT8/FT4 late phase** and choose a limit in **JT65: maximum decodes per period:**.

## Extras

The **Extras** tab holds a few NBMODES options that have no place in the WSJT-X tabs. At the bottom of the tab the line «Ideas from Decodium 4.0 Core Shannon by IU8LMC (GPLv3).» reminds you that some NBMODES ideas come from Decodium 4.0 Core Shannon, the program by Martino Merola IU8LMC (maintained with Salvatore Raccampo 9H1SR, GPLv3 license).

**Main window › Mode and Band rows:** the Mode and Band rows under the blue bar at the top (normal view). **Automatic (hidden below 1100 px of window width)** is the default; the other choices are **Always shown** and **Always hidden**.

**Slow PC › Higher priority for NBMODES and its decoders** (off by default). NBMODES and the decoder run at «above normal» priority, the late phase at «below normal». This way, on an old PC, an antivirus scan or the browser do not make the decodes arrive late. On a PC with 2 cores or fewer only NBMODES goes up and the decoders stay at normal priority, so that the CAT programs are not left without CPU.

> **Old PCs (Windows 7, 4 GB, 2 cores):** this is the first box to try if the decodes arrive late. If the log program or CAT become slow, turn it off again.

**Rotator.** This is the only place for the rotator. Since 1.13 *Tools › Rotator (rotctld)…*, *Tools › Meteor scatter HOT A/B for the rotator…*, the **Rotator settings…** button of the *Station* window and the one in the **Rotator** tab of the aircraft scatter options open the Settings on this box; before, they had small windows of their own with the same choices:

- **Turn the antenna on a double click on a decode** (off by default): on a double-click the rotator turns the antenna to the azimuth of the station.
- **Protocol:** **PstRotator (UDP)** or **Hamlib rotctld (TCP)**; **Host:** (`127.0.0.1` by default) and **Port:** (12040 for PstRotator, 4533 for rotctld: it follows the protocol).
- **Antenna lobe (half width):** after turning, the status bar warns if the station is outside the lobe.
- **Meteor scatter: send the rotator to HOT A or HOT B instead of the direct bearing** (off by default): in MSK144, FSK441, JT6M, JTMS and ISCAT. With **Hot spot:** (**Automatic (best side for sporadic meteors now)**, **HOT A (left of the path)**, **HOT B (right of the path)**), **Method:** (**AMS Bulletin 203 table (as WSJT-X)** or **Geometric: distance from the path line**), **Distance from the path:** (150 km by default, only with the geometric method) and **Trail height:** (90 km by default; it changes only the elevation shown, not the azimuth).

How the rotator works is explained in «Rotator», in the chapter «VHF: tropo, aircraft, chat and rotator».

# Decoding

This chapter explains how NBMODES finds the signals in the audio: when it decodes, what it does so as not to lose weak stations, how it adapts to a slow PC and how it defends itself from noise. Almost everything works by itself with the default settings. The items are in two places:

- the **☰ › Decode** menu (the same in every view);
- the **listening block**, the same in every view, with its **More…** panel.

## The listening block

Nine controls, always in the same order and in every view:

**Signal:** [Depth ▾] [AP] [NB2] [ZAP] [AGCc]  **Lines:** [Filters] [Bypass] [CQ/73] [More…]

Where: in the normal and classic views in the **Receive options** card; in the compact view below the buttons of the right-hand column; in the MSHV view above **Enable Tx** (also in the normal view when the cards are in a separate window); in the JTDX view below Rx Frequency.

- **Green** = on (Bypass on is orange).
- **Dashed grey** = does nothing in this mode; the tooltip says where it works. It can still be clicked.
- **Grey with ✓** = on, but with no effect in this mode.
- **AP** ("a priori": the decoder uses what it already knows, see "A-priori (AP) decodes") switches **Enable AP** on and off (from 1.13.0). In FT8 and JT65 it is a switch. In FT4 AP is always on, except
  with the Fast depth (also when **Adapt the decoder to the PC's power** lowers it by itself) and in Fox or Hound; in FT8 as Hound it is always on too: there the button is grey and the tooltip says what the
  decoder does. In JT65 one of these is needed: VHF features, submode B or C, «Sh». **Right-click on AP**: the **AP and
  averaging of several periods** menu, with **AP parameters…**.
- **NB2** is a single button: in FT8, FT4 and Q65 it is "NB2 with and without", in MSK144 "NB2 that spares the pings".
- **Bypass** lets every line through: switching it on switches off Filters and CQ/73, and the other way round. Since
  1.11.0 there is also a **Bypass** button in the header of **Band activity**, in every view and always visible (see
  «Filters»). From the version after 1.12.0 it also shows at once the a-priori decodes that are being held, in grey with the mark
  **[BYP]** (see «A-priori decodes»).
- The depth button shows the choice in use: **Fast ▾**, **Normal ▾** or **Deep ▾**.
- **Right-click on Filters**: Filters window…, Only LoTW stations, Hide worked before, Worked = whole band group (HF / VHF-up), Only new DXCC or grids on the band.
- **More (n)**: opens the panel; **n** says how many of its choices differ from the default.

**Names changed in 1.13.0.** The same choice had different names from one place to another. Now there is one name:

| Name now | Before, in some places, it was |
|---|---|
| AP and averaging of several periods | AP and averaging |
| Hold only AP decodes weaker than | Hold only a-priori decodes weaker than |
| FT8/FT4 late phase | Late phase (3rd decode) |
| FT8 candidate thinning (CL) | FT8 candidate thinning (slow PCs) |
| NB2 with and without (FT8, FT4, Q65) | Noise blanker NB2 (with and without) |
| AGCc, AGC compensation (FT8) | FT8 AGC compensation |
| Filters window… | Filters: DXCC, grids, continents… |
| FSK441: 2nd decoder (N) | Second FSK441 decoder (N), optional |
| Only new DXCC or grids on the band | Only new; only new (band) |

The panel (**Receive options**) has three columns: **Decoding** (depth, **JTDX rc9 front end (experimental)**, **WSJT-X b8 in addition (experimental)**, late phase, AP history, a-priori filter, false decodes, drift recovery, adaptation to the PC, candidate reduction, 2nd FSK441 decoder, MSK144 decoder, SWL, SDR dual listening, radio RX filter), **Signal cleaning** (NB2 with and without, AGCc, NB2 that spares the pings, ZAP carriers, No impulses, FST4 noise blanker) and **Lines to show** (filters, only new, Bypass, CQ/73, worked before, LoTW, band groups, FT8 duplicates). The same entries are in **☰ › Decode**, in the submenus **Signal cleaning**, **Lines to show** and **Meteor scatter**.


> **Old PC (Windows 7, 4 GB, 2 cores)**: keep on only the rows with one or two bars. Switch on the rows with three or four bars (double noise blanker, drift recovery, dual listening) only when you really need them: impulse noise, VHF with drift, signals at the limit.

## FT8 and FT4 in three steps

### What it is for

In FT8 a period lasts 15 seconds. If NBMODES waited for the end of the period to decode everything, you would see the lines late and have little time to answer. This is why the same period is decoded in three steps.

### How it works

1. **Early decodes** (FT8): at about **11.8** and **13.5** seconds from the start of the period the decoder looks at the audio received so far. Strong signals appear at once in Band Activity. With the multithreaded FT8 decoder, which of these early decodes run depends on the choice in **Decode › Parameters › Decoder start**.
2. **Final decode**: at about **14 seconds** (between 13.8 and 14.4 s, according to **Decode › Parameters › Decoder start**) the decoder works on the whole period. This is the decode that drives the auto-sequence.
3. **Late phase**: during the next period, while you transmit or listen, the same audio is read again by two other decoders: **beta8** (the WSJT-X 3.3.0-beta8 decoder, single pass) and **MSHV** (already inside NBMODES). The new lines found this way arrive a few seconds later, with **(L)** in the AP marks column (L = late). From 1.19.0, in multithreaded FT8 and with at least 4 threads, beta8 also searches the cleaned audio at the end, that is without the signals already read, for the follow-up of the QSOs heard 30 seconds earlier: they come out as «a7 (L)». It is automatic; it needs **AP history** on and the radio on the same frequency.

In FT4 (7.5 s period) the chain is the same: normal decode and then late phase on the same audio.

**Weak FT4 signals** (from 1.19.0): at the end of the normal decode NBMODES cleans the audio of the lines already read and tries again
on what is left, following the signal step by step. In simulated tests at −18 dB it reads 87 signals out of 100 instead of 34. All the
previous lines stay. It works by itself with **Deep** decoding and stops after 0.4 seconds (0.2 on PCs with fewer than 4 threads).

### Where to switch it on

**Decode › FT8/FT4 late phase**. It is **on by default**. It does not run on WAV files opened with **File › Open**.

### The filter against false decodes

Before showing a late line NBMODES checks that it is believable:

- the message must have a normal format: callsigns, locator, report, RR73/RRR/73, but also directional CQs («CQ DX», «CQ POTA»), double lines of DXpeditions («SP2LQR RR73; SP9IML <EA8ABC> -06») and contest exchanges. A CQ with a number («CQ 253») is discarded;
- **every callsign** must be known: present in ALLCALL7.TXT or CALL3.TXT, or heard in the last hour, or your own, or the one written in the **DX Call** box (also in its base form: if the box holds IK0NHT/P, IK0NHT is accepted too, and the other way round);
- a line with an unresolved callsign («<...>») is discarded. In a double line only the sender can stay unresolved;
- a double line with a part **for you** always passes: the other station is heard by the DXpedition and not by you, so it may be missing from the lists.

Late lines then go through the same filters as normal lines (see «Filters» further on). A late line **for you** hidden by a visibility filter (for example worked before or LoTW) stays hidden only in Band Activity: it still reaches the Rx Frequency window and Multi Answer.

### What you see

Late lines can be clicked like the others: double-click to call, right-click for the menu. They never start a new QSO by themselves. There is only one exception: if the late line is **for you** and comes from the DX of the QSO in progress (for example his RR73 found only by the late phase, also inside the double line of a DXpedition), it drives the auto-sequence like a normal line, so you do not keep sending the report (in the log: «FASE TARDIVA: riga per il QSO in corso, guida la sequenza», that is, line for the QSO in progress, drives the sequence). In **Hound** mode (since 1.13.0) a late line from the Fox you chose counts like a normal one: RR73 stops Tx and logs the QSO, a report starts Tx3. If the report arrives while you are already transmitting, Tx3 starts in the next period; if Enable Tx is off, the line is only shown. In **Fox** mode a late line is only shown. With **Multi Answer** on and the queue empty, a call for you found by the late phase in the first seconds of the period can be answered at once, in the same period (details in the chapter «Multi Answer»).

In weak lines (−20 dB or less) the sender is checked against PSK Reporter: if it is active, **✓PSK** appears at the end of the line. It is only a confirmation: a sender that is not on PSK Reporter is never discarded for that.

**Example.** You are IZ7NLJ and call CQ in FT8 on 20 m. K1ABC answers you very weak. The final decode does not find him; in the next period, while you are calling CQ again, the line «IZ7NLJ K1ABC FN42» appears in Band Activity with **(L)**. Double-click it and answer.

### When it skips by itself

The late phase must never steal time from the main decode. It skips by itself, one period or more, when:

| Situation | What it does |
|---|---|
| the final decode took more than 3.5 s | skips that period |
| the late phase of the previous period has not finished yet | skips and pauses for 2 periods |
| the late phase took more than 10 s | pause of 4 periods |
| the processor has only one thread | the late phase never starts |

As soon as the PC is back in time it starts again by itself. In the detailed log the **FASE TARDIVA** lines tell each time what happened: «avviata» (started), «saltata (…)» (skipped), «nuova …» (new), «scartata dal filtro anti-falsi (…)» (discarded by the false-decode filter), «nascosta dai filtri» (hidden by the filters), and a summary with the new lines of the session. Since 1.13 a period with nothing new takes a single line, the «avviata» one, which also says how the previous period ended: which decoders found nothing new and how long they took.

### An extra help for slow PCs

The single-thread FT8 decoder (the one you use when **Decode › Parameters › Use multithreaded FT8 decoder** is off, and the one of the late phase) skips the third pass when the second one did not remove any signal: the third would give the same lines. The lines are identical, the PC works less.

### Common mistakes

- «I never see (L) lines»: check that the menu item is ticked and look in the log for «saltata (la decodifica finale ha impiegato …)» (skipped, the final decode took …). In that case the PC is at its limit: see «Slow PCs: the decoder adapts by itself» below.
- «An (L) line from a new station did not start my answer»: this is intended, late lines do not start a new QSO. Double-click it yourself.

## Lost audio

Sometimes a piece of audio does not arrive: the sound card or the USB link lose samples, or the PC is too busy. NBMODES does as JTDX does:

- if the FT8 period is missing **a few blocks** (up to 6 of 52; in FT4 proportionally, 3) the decode starts anyway, with the missing blocks filled with silence. The status bar shows «Audio lost: period decoded anyway with 47 of 52 audio blocks (missing blocks filled with silence)»; the log shows «Decodifica con 47/52 blocchi audio»;
- if more are missing the period is not decoded and the status bar says «Audio lost: the last period arrived late and was not decoded (…% received)», with the possible causes.

If the warning comes back often: try another USB port, close heavy programs (a browser with many tabs, an antivirus scan) and read the paragraph on slow PCs.

## Slow PCs: the decoder adapts by itself

### What it is for

On an old PC the final decode may not finish in time. If it arrives late, you miss the right moment to answer. NBMODES measures how long each decode takes and, if needed, makes it lighter. Your settings are not touched: when the PC has headroom again, the decoder goes back by itself to what you chose.

### Where it is

**Decode › PC power**:

- **Light or full FT8 decoder…** (since 1.14): the light one uses 1 cycle and the «Use low thresholds» sensitivity, about a quarter of the work, with about 5% fewer decodes on a crowded band (measured on recordings). The full one is the default. At the first installation, on PCs with 2 cores and 4 GB, NBMODES asks this by itself, once: if you close the notice the full one stays. Those who update do not see the question, but find the item here.
- **Adapt the decoder to the PC's power**: on by default. Leave it on.
- **FT8 candidate thinning (CL)** ▸ **Automatic (only when the PC is at its limit)** (default), **Off: all candidates**, **60%**, **40%**, **25%**.

In the JTDX view the same thinning is in the **CL** box (CL Auto = automatic, or a fixed percentage).

### How it works

**The first step is the band** (since 1.11.0, item 490). On PCs that cannot cope, first decoding goes up to **3000 Hz instead of 4000**; only if at 3000 Hz the decoder is still late do the steps below follow (cycles and sensitivity and, in multithreaded FT8, the candidates). When the PC has room again for a while, decoding goes back to 4000 Hz by itself. No window: in the detailed log the line «DECODIFICA: banda ridotta, limite alto 3000 Hz invece di 4000 Hz» says when it happens. It does not apply to the Hound (stays at 1000 Hz), to Q65 in EME and if you chose a spectrum wider than 4000 Hz.

With the multithreaded FT8 decoder the regulator goes down in steps:

1. first it **reduces the FT8 candidates** to 60%, then to 40%, then to 25%. It keeps the candidates with the strongest sync and the DT closest to 0. In tests 40% saved 13% of the time and lost 0.2% of the lines; 25% saved 26% of the time and lost 0.9%;
2. only if that is not enough does it lower decoding **sensitivity** and **cycles**.

In FT4 and with the single-thread FT8 decoder it lowers the depth instead (Deep → Normal → Fast). The adaptation works in FT8, FT4 and Q65; in the other modes it does nothing. In Q65 it removes only depth and, if the PC stays at its limit, it suggests you look at F Tol and Max Drift; in EME (with decoding after the EME delay) it reduces nothing, because there sensitivity matters more. The narrow windows of «Q65 multiple FTOL» have a time limit of their own and stop by themselves: the regulator does not count their time and removes nothing because of them.

If you choose a fixed percentage, the regulator skips the candidate steps and always uses that percentage.

### What you see

In the status bar:

- «PC at its limit (decode 4.2 s of 4.0 s available): decoder reduced to cycles …, sensitivity …, candidates 60%» (in FT8 the available seconds are 4; at the first step cycles and sensitivity stay as you chose them);
- «Headroom available (decode 1.8 s): decoder raised to …»;
- «Decoder back to your settings (last decode … s)».

From 1.19.0, if in FT8 or FT4 the decoder is already at its minimum and is still late (4 times in the last 6), the red box **PC at its limit** says so once per session. In FT8 you can open **Light or full FT8 decoder…** from there; in any case close the programs you do not need.

In the log the **NBM decode load level** lines tell the step (0 = your settings).

**Example.** IK0NHT uses a laptop with Windows 7, 4 GB and two cores. On 40 m in the evening, with the band full, the status bar shows «PC at its limit… candidates 60%». He does not have to do anything: after a few quieter periods «Decoder back to your settings» appears.

### Tips for old PCs

- Keep **Adapt the decoder to the PC's power** on and candidate thinning on **Automatic**.
- Keep the double noise blanker and drift recovery off when you do not need them.
- In **Settings › Extras** the box **Higher priority for NBMODES and its decoders** (off by default) puts NBMODES and the decoder above normal and the late phase below normal: an antivirus scan no longer makes the decodes arrive late. On a PC with 2 cores or fewer only NBMODES is raised, so the CAT programs are not left without CPU.
- With a TCI radio (SunSDR, ExpertSDR…) **Decode › FT8/FT4: decode only inside the radio RX filter** (off by default) looks for signals only where the radio filter lets something through: less CPU. Careful: with a narrow filter the stations outside it are not decoded. Without a filter reported by the radio it decodes as before.
- **View › Text with FreeType (less CPU, after restart)** (on by default, Windows only) also makes drawing the window lighter.

### Common mistakes

- Switching off the adaptation «because it removes lines»: without adaptation, on a slow PC the decode arrives late and you lose more QSOs than the lines you gain.
- Fixing 25% on a fast PC: you lose a few lines for no reason. On a fast PC leave **Automatic**.

## Sensitive engine (FT4)

### What it is for

It tries again the FT4 signals the other decoders could not read, with a deeper error correction. No line you had before is lost.

### Where it is

Since 1.19 there is nothing to switch on: it runs by itself when the depth is **Deep**, on old PCs too. The items **Sensitive engine (experimental)** and **FT4 sensitive engine: automatic** are gone, and a choice made earlier no longer counts.

### How it works

- At the end of the normal decoding it takes the **4 strongest signals left unread** and retries only those. Before, it searched the whole band again and cost much more.
- Near the RX frequency that deep correction is already part of the normal decoding.
- Its lines come out with **«?»** and in grey: they are less certain decodes, to be checked before answering.
- In FT8 it does nothing: there you have the late phase and the phase-tracking pass.

**Example.** IZ7NLJ works FT4 on 6 m during a weak opening. Now and then a grey line with «?» appears. Before answering, IZ7NLJ checks whether the same station shows up again in the following periods.

## Two experimental options: JTDX rc9 front end and WSJT-X b8 in addition

In 1.11.0 the multithreaded FT8 decoder has two more choices, **off by default** and meant for tests:

- **JTDX rc9 front end (experimental)**: the spectrum floor and the carrier subtraction of JTDX 2.2.160-rc9. It is off
  because in the tests it lost some real lines and added false ones.
- **WSJT-X b8 in addition (experimental)**: it also runs the WSJT-X 3.3.0-beta8 decoder together with the multithreaded
  one. It applies only to WAV files opened from disk: on the air the beta8 decoder already works in the late phase.

Where: **☰ › Decode** or the **More…** panel, **Decoding** column. FT8 only, only with the multithreaded decoder.

> **Old PC:** leave them off. They bring no extra lines on the air and they cost CPU.

## Drift (from 144 MHz)

### What it is for

On VHF and higher some FT8 signals slide in frequency during the period (cold transverters, unstabilised oscillators, aircraft scatter). The normal decoder loses them. Drift recovery (MadModem method by IZ6NNH) looks for them and corrects them.

### Where it is

- **Decode › Drift recovery (from 144 MHz)** (off by default);
- **Decode › Largest drift searched** ▸ from ±2 to ±6 Hz/s (default **±5 Hz/s**; the items are greyed out if recovery is off);
- the same choices are in the **More…** panel of the listening block (row **Drift recovery**).

### How it works

Only in FT8 and only with the radio frequency at 144 MHz or higher. After the final decode, if the DX written in the **DX Call** box has not been decoded (or, with no DX, if there is no signal within 10 Hz of your RX frequency), NBMODES looks around your RX frequency for a linear drift up to the chosen maximum, corrects it and decodes again. The lines recovered this way end with **d**.

A wider maximum drift recovers faster drifts and costs a little more time after each period. ±2 was the limit of the old versions.

**Example.** On 2 m during tropo IZ7NLJ calls IK0NHT on 144.174 MHz, but IK0NHT has a transverter that slides while he transmits and his answer is not decoded. With **Drift recovery (from 144 MHz)** on and IK0NHT in the **DX Call** box, the answer appears in Band Activity with **d** at the end of the line and the QSO goes on.

### Common mistakes

- Switching it on in HF: it does nothing (it works only from 144 MHz up).
- Expecting «d» lines far from the RX frequency: recovery searches only around your RX frequency, with or without a DX in the box. Put the RX frequency on the signal you are interested in.

## A-priori (AP) decodes and the a-priori filter

### What a-priori decodes are

**AP** stands for "a priori", that is "known beforehand". Example: you called K1ABC and are waiting for the answer. The decoder already knows that the message will contain your callsign and K1ABC: only the report is left to work out, and it can do that even with a weaker signal.

An a-priori (AP) decode uses what the decoder expects to receive (your callsign, the DX callsign, a CQ) to pull out very weak signals. They are marked at the end of the line with a code: **a1…a9** in FT8/FT4, **q1…q3** in Q65. They are the most sensitive decodes, but also the ones that are wrong most often.

In **Q65** and **JT65**, with **Decode after EME delay** on, lines with the delay of the Moon (DT about 2.5 s) are marked **EME**. With any other DT there is no warning: on tropo a DT close to zero is right.

**How many periods are summed (since 1.19.0).** In Q65 the menu, beside **Enable averaging**, shows how many periods are already summed,
even and odd apart («even 3 · odd 0»). The same count is in the status bar. **Clear Avg** starts again from zero.

The basic items are in **Decode › AP and averaging of several periods**: **Enable AP**, **Enable AP for DX Call**, **Hide AP information**. In **Settings › Notifications › Markers** the box **Hide hint char** removes the a1…a9 code from the line (the «?» stays). **Enable AP** applies to both FT8 decoders, the multithread one included (from 1.12.0; before, the multithread decoder always used AP), and it is on by default: if you upgrade to 1.12.0 you find it on once, then it stays as you leave it. If you turn it off the main decoders make no a1…a9 lines; lines of the late phase («a7 (L)») can still appear. In Fox and Hound the box is hidden and AP always stays on.

**AP history** (same menu, on by default) is for FT8: the decoder tries again the messages heard in the previous even or odd period, close to the same frequency and the same DT. If you turn it off it skips this step and you lose some weak lines. Up to 1.12.0 the box had no effect and the step was always done: so whoever updates to 1.13 finds it on once, even if it had been turned off, then it stays as you leave it. Turning it off usually does not lighten the load on the PC. The help for the DX of the QSO in progress stays under **Enable AP**, and the late phase lines («a7 (L)») from MSHV do not depend on this box; those of beta8 on the cleaned audio (from 1.19.0) do.

### How it works, step by step

An FT8 or FT4 message is made of 77 bits: 29 for the first callsign, 29 for the second, 19 for the rest (report, locator, RR73 and message type). The transmitter adds 14 check bits and 83 correction bits: 174 in all. The decoder works like this:

1. It first tries with no help. If that works, the line comes out with no code.
2. If it does not, it assumes a part of the message, for example the two callsigns, as if it had been received perfectly, and looks only for the rest.
3. It checks the result: it must agree with the signal and with the 14 check bits. If it does not, nothing comes out. The check can be fooled, though: by chance one attempt in 16,384 passes, and there are many attempts. That is where false lines come from.
4. If the check passes, the line comes out with the code of the help used.

| AP | Bits assumed | Bits to read |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | none: it only checks whether that message is there |

According to the authors of WSJT-X, AP gains up to 4 dB, with slightly more false decodes. **a7** and **a8** work in another way: they compare the signal with a list of complete messages and keep the most similar one.

### Which helps it tries at each moment of the QSO

It depends on the message you have selected (Tx1…Tx6), because that tells the decoder which reply to expect:

| Selected message | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 and a6 need the DX callsign in its box. a7, a8 and a9 have their own rules, given in the table of codes.

### When AP cannot help

- **DX Call box empty or wrong.** Empty: a3…a6 are not tried. Wrong: the decoder looks for the wrong station, and a false line would carry exactly that callsign. Clear the box when the QSO is over.
- **Away from your frequency.** a3…a6 are searched only near your RX frequency (in FT8 also TX): if the DX has moved, move too.
- **Enable AP switched off**, or compound callsigns: with the WSJT-X decoder some helps are not tried.

### How to judge an AP line

Look at the part that was **read**, not the part that was assumed: in «IC8TEM K1ABC R-15 a3» the decoder read only «R-15». Trust it if the station was already there, with a frequency and DT similar to before, and if the message is the one you expect at that point of the QSO. Doubt a callsign never heard before, a locator that does not fit the country or an odd DT. If in doubt wait for another period: a true message usually repeats, a false one hardly ever.

### What each code means

The code tells you **what the decoder took for granted**: it did not read that part of the message from the signal, it assumed it. The rest (the «???») it really read. The more parts are taken for granted, the more weak signals come out, but the easier it is for the line to be wrong.

In FT8 there are two decoders: the **multithread** one (the default, it comes from JTDX) and the **WSJT-X** one (with multithread off). They look for the same things, with a few differences written in the table. In the examples you are IC8TEM and the DX Call box holds K1ABC (grid FN42).

| Code | What it takes for granted | When it appears | How far to trust it, example |
|---|---|---|---|
| **a1** | «CQ ??? ???»: only that it is a CQ (in contests «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | when you call CQ or are not in a QSO, and after your 73; with multithread also when you call a DX or send them the report | fairly: callsign and grid are read from the signal; check a callsign you have never heard. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: your callsign first | with multithread only in the 2 minutes after one of your transmissions; with WSJT-X when you call CQ, call a DX, send the report or the 73 | fairly: someone is calling you, but their callsign is read from a weak signal: check it. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: your callsign and the DX callsign | during the QSO, with a normal callsign (no odd `/`) in the DX Call box, only close to your RX or TX frequency: within 5 Hz on HF, 15 Hz on 6 and 4 m, 50 Hz from 144 MHz up (with WSJT-X always 50 Hz) | good: only the report, the R or the grid are left to read. `IC8TEM K1ABC R-15 a3` |
| **a4** | the whole message «IC8TEM K1ABC RRR» | after you sent the R and report (Tx3) or RRR/RR73 (Tx4), at the same distance from RX or TX as a3 | the decoder only checks that this message is there: usually right, but on a very weak signal it can be false. `IC8TEM K1ABC RRR a4` |
| **a5** | the whole message «IC8TEM K1ABC 73» | as a4 | as a4. `IC8TEM K1ABC 73 a5` |
| **a6** | the whole message «IC8TEM K1ABC RR73» | as a4 | as a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | the two callsigns of a line decoded 30 s earlier (same period, even or odd), at the same frequency and the same DT. The decoder tries every possible follow-up (report, R and report, RRR, RR73, 73, grid) and keeps the clearest; if the earlier line was a CQ it only tries the same CQ. It works for every station, not only for your QSO | FT8 only. Usually from the late phase (MSHV decoder), as «a7 (L)», even with AP off; in the main decoder only with multithread off, with AP on and not in Fox/Hound | medium: if the station stopped or changed frequency it can be a «ghost» of the earlier line. For the a-priori filter an a7 does not confirm another a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | a list of complete messages between you and the DX: «IC8TEM K1ABC» alone or with a report (−30 to +30), R and report, RRR, RR73, 73 or grid, and «CQ K1ABC FN42» | FT8 only, only on your RX frequency (±5 Hz), with DX callsign **and** grid in the boxes, AP on, not in Fox/Hound, and only if in that period no line came out within 3 Hz of your RX frequency | the decoder picks the message of the list that best matches the signal. It helps to finish a hard QSO; with the «?» it is not very safe. `IC8TEM K1ABC R-18 a8` |
| **a9** | the other aids of the multithread decoder: the CQ of the DX you follow with their grid («CQ K1ABC FN42»), their RR73 and 73 to anybody («??? K1ABC RR73»), also with a compound callsign; the messages of your QSO expected close to your RX frequency; the Hound aids. Also the wideband (MSHV) lines with an AP type of 9 or more | FT8, multithread decoder | the least safe: always check it before answering. Up to 1.11.0 the multithread decoder also marked some normal decodes a9 by mistake. `W1XYZ K1ABC RR73 a9` |
| **aN d** | as aN (for example «a3 d»): line recovered with the drift and found with that a-priori aid | FT8, drift recovery (from 144 MHz), AP on | as the aN code; the a-priori filter holds it back like the other AP lines. `IC8TEM K1ABC -15 a3 d` |

In Q65 the code starts with **q**:

| Code | What it takes for granted | How far to trust it, example |
|---|---|---|
| **q0** | nothing: normal decode, not a priori | like a line with no code. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | as a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | as a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», or a list of complete messages between you and the DX, as a8 | as a3 or a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», after you sent the R and report | as a4 (rare) |
| **q5** | the q3 list, also searching for the signal drift | as a8 (rare) |

The digit after the Q65 code counts the periods summed by averaging («q32» = q3 over 2 periods). The «#» at the end means that the station (in Q65 pile-up mode) says it copied the last transmission of its partner. The a-priori filter treats q1…q5 like a1…a9; q0 not.

Other marks in the same column:

- **?** after the message, grey text: AP decode of low quality (or found by the sensitive engine). An a8 gets it when the match with the chosen message is poor. An a7 never has it.
- **(L)**: the line comes from the late phase; it can follow a code («a7 (L)»). On its own it is not an a-priori aid.
- **d**: line recovered with the drift (see «Drift (from 144 MHz)»). If it was found with an a-priori aid, the code comes before the «d» («a3 d», see the table) and the a-priori filter holds it back like the other AP lines.

In the other modes: **FT4** has only a1, a2, a3 and a6 (a3 and a6 only within 50 Hz of your RX frequency, no AP in Fox/Hound); **FST4** has a1, a2, a3 and a6; **JT65** with AP has «aN», with one more digit when it uses averaging. In Hound and in contests the content of a1…a6 changes a little (for example a1 = «CQ TEST ???»), and in Hound the multithread decoder marks most of its AP decodes a9.

In JT65 with the VHF features on, a line with only «#» or «##» and no text is not a decode: it says that a JT65 sync signal is there, but the message cannot be read. WSJT-X and MSHV do the same. NBMODES does not count these lines as decodes.

### The a-priori filter

The filter holds back the weakest AP decodes until they are confirmed. It is set in the window **Tools › Tests and comparisons › A-priori benchmark**:

- **Hold weak unconfirmed AP decodes**: on by default. The confirmation is PSKReporter in the last 5 minutes, or the same message in a later period;
- **Hold only AP decodes weaker than** [−22 dB by default]: stronger ones are shown at once; from 1.19.0, with the default value, all FT8 lines of the multithreaded decoder are shown at once, because their dB are now those of WSJT-X, lower on weak signals (with another value, your choice applies); 30 dB = hold them all;
- **Also from 50 MHz up (6 m, 4 m, 2 m and above)**: off by default, so from 50 MHz up AP decodes are shown at once as without the filter.

The first two choices are also in the **More…** panel of the listening block: the row **Hold weak unconfirmed AP decodes** and the threshold next to it, from −30 to +30 dB. In the modes without AP, and from 50 MHz up if the third choice is off, the row is grey because the filter does nothing there: the tooltip says why.

### What happens to a held decode

1. It goes only to ALL.TXT: it does not reach Band Activity, Rx Frequency, the auto-sequence, Multi Answer, spots.
2. It is shown, with a mark after the message, as soon as it is confirmed:
   - **[PSK]**: the sender is active on PSK Reporter on the band in the last 5 minutes;
   - **[BIS]**: the same message comes back in a later period.
3. Messages **for you** from the station you are in QSO with (and, with Multi Answer or in **Fox**, from the stations in the slots) are **always shown at once**.
4. With **Bypass** on it is shown **at once**, in grey with the mark **[BYP]** (from the version after 1.12.0); if it calls you it stays red, but with **[BYP]**. This is only for reading it: it stays held, so no auto-sequence, Multi Answer or spots. When the confirmation arrives, the held line goes away and only the confirmed one stays, with **[PSK]** or **[BIS]**. Exception: the a-priori lines of the second SDR channel, the SDR wide band and the QO-100 comparison: if they are not confirmed they are not shown even with Bypass, and they do not go to ALL.TXT either, only to the detailed log. In **Fox** there is no [BYP] mark: whoever calls you is in the list on the left anyway, and the report (R-12) of a station already in QSO with you always passes at once (from the version after 1.13.0). Lines confirmed later and late lines no longer enter the list on the left.
5. If there is no recent PSK Reporter list (no network, site not answering, first query still in progress, band just changed), a held line that calls **you** is shown **at once**, in grey with the mark **[?]** (since 1.19.0). It is only for reading: no automatic reply, Multi Answer, log, sound alerts or strip of who calls you. If the confirmation then arrives, the red line with **[PSK]** or **[BIS]** takes its place; if it does not, the line stays grey. This does not happen in **Fox**.
6. A line shown later, with any mark, is added: it does not remove from the list the line that the same station already has in that period.

The same PSK Reporter answer, with no extra requests, also confirms the AP decodes of the SDR wide band and the weak lines (−20 dB or less) of the late phase. It is always and only a confirmation: a missing sender is never discarded for that. With `--test-mode` the program sends no spots to PSK Reporter.

### The A-priori benchmark window

- **Statistics since start**: by mode and code, how many AP decodes were confirmed at once or later by PSK Reporter, by repetition, how many are waiting or doubtful; **Clear statistics**.
- **Held and doubtful decodes** (with **Only waiting and doubtful**): select one or more rows and
  - **Show selected in Band Activity**: they come out with the **[MAN]** mark and never go to the auto-sequence, Auto CQ or Multi Answer;
  - **Always trust the sender (this session)**: the selected lines come out with **[MAN]**, the other lines of the same sender still waiting with **[FID]**; until the program is closed, the AP decodes of that sender are no longer held.
- When you switch the filter off, the lines still held come out with the **[OFF]** mark.

**Example.** In FT8 on 20 m «CQ K1ABC FN42 a1» arrives at −24 dB. You do not see it at once: it is in ALL.TXT. Two minutes later K1ABC is active on PSK Reporter and the line appears in Band Activity with **[PSK]**. With **Bypass** on you see it at once, in grey, with **[BYP]**.

### Common mistakes

- «AP lines arrive late»: it is the filter. If it bothers you, lower the threshold (for example −24 dB: it holds fewer lines) instead of switching it off.
- Answering a **[PSK]**, **[MAN]**, **[FID]**, **[OFF]**, **[BYP]** or **[?]** line and expecting the auto-sequence: these lines are only for reading, call yourself.

## Compound callsigns and hashes

Some long or special callsigns (DL50SANTA, 7O73T, 6W/IK2HKT) travel as a «hash»: if the decoder has not yet heard them in full they appear as «<...>». In 1.10.0:

- a line with two callsigns between «< >», both resolved (for example «<DL50SANTA> <7O73T> -10»), is now shown also below −12 dB;
- a «CQ» from a special callsign with a digit at the end (for example «CQ TM2024») is no longer discarded, if that callsign has already been heard;
- the hash table is saved in the file `nbm_hashcalls.txt` (at most 1000 lines) and is also passed to the late phase: after a restart a line like «IZ7NLJ <7O73T> -10» comes out already resolved;
- the late phase considers the callsign written in the **DX Call** box as known.

In 1.11.0 the multithreaded FT8 decoder has an extra memory for **compound callsigns** and the lines with «< >» (on by
default, with no menu item): on 15 minutes of real audio it gave 76 more lines and 6 fewer than 1.10.0, with the same
CPU.

Resting the mouse on **<...>** (item 799, from 1.17, FT8 and FT4) a tooltip says who it may be: the long callsign heard in full on the
same frequency (within 3 Hz) in the last 5 minutes. With two candidates it says that it is not possible to know who it is. It is only a hint: it does not
change the line and is never used to call or to log.

The **<...> calls** filter (Filters window, see below) hides lines with unresolved callsigns, which you could not answer anyway.

## Noise and interference

### Noise blanker NB2 «with and without»

**What it is for.** Sparks, electric fences, power lines and car ignitions make short, strong pulses that cover the weak signals.

**Where.** The **NB2** button of the listening block, or **☰ › Decode › Signal cleaning › NB2 with and without (FT8, FT4, Q65)**. Off by default.

**How it works.** The normal decode stays as it is. Afterwards, if there are pulses in the audio, NBMODES zeroes them in a **copy** of the audio and decodes the copy again; only the new messages are added. If there are no pulses nothing happens and it costs nothing.

- **FT8**: two passes. The first with the pulses zeroed; the last one, the **repair** pass, runs after all the other engines (main, multithread, NB2 and drift) and replaces the pulse with a straight line. In tests on 12 cases with pulses the lines went from 57 to 112; without pulses the lines are identical.
- **FT4 and Q65** (new in 1.10.0): a second pass on the copy without pulses. In FT4 with pulses the lines went from 10 to 18-19, with no false ones. It does not apply with Q65 averaging or with manual repetition.
- On the air the NB2 passes stop shortly after the end of the period, so as not to delay the answer. From WAV files there is no time limit.

**Where it comes from.** The name and the way of finding the pulses come from the **NB2 of WDSP** noise blanker by Warren Pratt, **NR0V** (idea only, GPLv2 or later); the «with and without» second pass is an idea of MSHV-IC8TEM (IC8TEM, on MSHV by LZ2HV); the optional linear prediction repair follows the UHSDR blanker by **Michael Wild, DL2FW**. The code was written for NBMODES (item 467).

**Example.** IK0NHT has a neighbour's electric fence that makes a «tick» on the waterfall every second. He switches on NB2: weak stations that were missing before appear.

> **Old PC**: with many pulses the NB2 passes cost 1-2 seconds on a 2-core PC. Switch it on only when you really have impulse noise.

### FT8 AGC compensation

**Decode › Signal cleaning › AGCc, AGC compensation (FT8)** (like «AGCc» in JTDX; in the JTDX view it is the **AGCc** button). Off by default. It rebalances the start and the end of the FT8 period when the radio AGC has lowered them: a very strong signal nearby, or the end of your own transmission. Leave it off if the radio AGC is off.

### AGC: software RX attenuation

If the radio does not let you lower the AGC via CAT, in the volume row of the normal view, next to **Vol RX**, there is the **AGC** slider: an attenuation of the received audio from 0 to −80 dB, **saved per band**. When you change band the slider goes back to the value of that band. You can also type the value in the box next to it.

**Common mistake**: leaving the slider at −30 dB on one band and then not understanding why the signals are low there. Check the AGC slider when you change band.

# Colors, notifications and filters

This chapter explains how to read the line colors in Band Activity, how to change them, which alerts NBMODES can give you and how to hide the lines you are not interested in.

## How to read the colors

Colors follow JTDX: **the color always applies to the whole line**.

- The **text** tells the message type: CQ and 73 in the «CQ» color, lines of your DX with other stations in grey.
- **Whoever calls you is always red** (since 1.11.0): every line addressed to your callsign (also with /P or with a prefix) has a **red background and black bold text**, before any other color (new, worked before, highlighting). It applies in every view and in every decode window: Band Activity, RX Frequency, wideband listening, the MS ping list, SuperFox lines. It cannot be adjusted.
- The **background** tells what is new: DXCC, grid, prefix, callsign (also CQ zone, ITU zone, state), both «overall» and «on the band/mode». A line with something new is also in **bold**.
- **Worked before**: by default the line has a **green background** («Worked before» color); in **View › Appearance › Worked before** you can choose **Strikethrough** or **Underline** instead.
  Since 1.19.0 the strikethrough (or underline) is on **every message** from a station already in the log on the current band, not only on CQ and 73: also on locators, reports and RRR, also when the line has something new (its color stays) and also when that station calls you (the line stays red). It applies with **Colour every line** switched off too.
- By default the colors apply to every line, reports, R-xx, RRR and RR73 included. To color only the lines to work (CQ, 73 and who calls you), switch off **View › Appearance › Worked before › Colour every line (CQ, reports, RRR, 73)**: it is the same choice as **Highlight other standard messages** in **Settings › Notifications**.

**No red on the DX and no blue on the locator** (since 1.11.0, item 502). The **red** (on the DX callsign) and **blue** (on its locator) highlights that NBMODES inherited from WSJT-X Improved are gone, in every view: the two boxes have disappeared from the Settings, so no colour covers those of NBMODES. The highlights that JTAlert or GridTracker send over UDP stay.

Other marks you may find on the line:

| Mark | Meaning |
|---|---|
| red ▮ at the end of the line | the message is for you |
| blue ▮ at the end of the line | it comes from the station of the QSO in progress (only with **blue / my call at QSO** on in Settings › Notifications › Markers; off by default) |
| ● | LoTW user (**View › Appearance › Worked before › LoTW mark at the end of the line**, on by default) |
| yellow underline | that station has copied you (PSK Reporter) |
| grey text with **?** | uncertain decode (AP with «?» or sensitive engine) |
| grey text with **⚠** | doubtful decode; hover the mouse over the ⚠ for the tooltip |
| **⚠ locator?** | FT8/FT4: the locator is far from the country of the callsign (from 1.18.0) |
| **(L)** | late phase line |
| **d** at the end of the line | recovered with drift recovery |
| **[PSK] [BIS] [MAN] [FID] [OFF]** | a-priori decode confirmed or shown by hand (see «A-priori decodes») |
| **[?]**, grey line | a-priori decode still held that calls you, without a recent PSK Reporter list to check it |
| **[BYP]**, grey line (red if it calls you) | a-priori decode still held: you see it only because Bypass is on |
| **✓PSK** | sender confirmed active on PSK Reporter |

The **⚠** comes from a small network that estimates false decodes. The tooltip says: «⚠ Doubtful decode: the false-decode check (N2) thinks this line is probably false…». In the text meteor scatter modes the ⚠ marks a line with fewer than two callsigns, which is often noise. The line is only marked, never removed: check it before answering.

### Dark theme: grey lines and bold lines

In the dark themes normal text is almost white, so grey and bold stand out more than in the light theme. They are not faults: they tell you what the line is.

- **Grey** («Other standard message» color, changed in Settings › Notifications):
  - **your DX** (the callsign in the DX box) is in a QSO with another station: his lines turn grey, so you see he is busy and they are not to be clicked;
  - with **Colour every line** on, the lines of QSOs between others (reports, R-xx, RR73) that are not CQ or 73;
  - **uncertain decodes**, doubtful ones with the ⚠ and a-priori decodes still held, with **[BYP]** (these have a grey of their own, not the «Other standard message» one).
- **Bold**:
  - messages **for you**, always on a red background with black text (since 1.11.0, in every theme);
  - lines with something **new** (new DXCC, grid, prefix or callsign): the whole line has the novelty background.

**Example.** You have K1ABC in the DX box. K1ABC is finishing a QSO with another station: his lines are grey. When he calls CQ again the line goes back to the CQ color and you can call him.

## Where to change the colors

### Settings › Notifications

The line colors are here (the old WSJT-X Colors tab is now called **Log and LoTW** and contains only the log options).

1. Open **File › Settings...** (F2 key) and the **Notifications** tab.
2. In **Colour set to edit:** choose **light theme** or **dark theme**. NBMODES uses by itself the set of the theme in use; the other one stays ready for when you change theme.
3. Click a button of the table (**Transmitted message**, **CQ/73 in message**, **My Call in message**, **Other standard message**, the novelty rows, **Worked before**) and choose the color. Next to it you see the preview on a «K1ABC» line.
4. **Default colours** brings the chosen set back to the colours of a first installation (**Cancel** discards everything).
5. Press **OK**.

Since 1.11.0 the lines addressed to you are always red with black text, whatever the «My Call in message» color.

The **RR73/73** box next to the table decides whether lines with RR73 or 73 also get the CQ color (the button becomes «CQ/73 in message» or «CQ in message»).

### View › Appearance

- **Worked before** ▸ how to mark worked stations: **Green background** (default), **Strikethrough** or **Underline**; **Yellow underline: has copied me (PSKReporter)** (on by default) as a thin yellow line, a thick one or a yellow diamond; **LoTW mark at the end of the line**; **Colour every line (CQ, reports, RRR, 73)**.
- **Color highlighting scheme** opens a small window with the legend of the colors in use.
- **Theme** ▸ and **Use Dark Style** change the window theme.
- **Waterfall and spectrum drawing** ▸ **Automatic (GPU if suitable)** (default), **Always with the GPU**, **Always with
  the CPU**: who draws the waterfall. In Automatic, below 6 GB of RAM the processor always draws. Since 1.11.0, if with
  the GPU the memory keeps growing (it happens with some drivers), the waterfall moves to the processor until closing
  and the status bar says so («With the GPU the waterfall kept taking memory (… MB more): now drawn by the CPU»); in
  Automatic that graphics card stays with the processor for 7 days, then it is tried again. Choosing **Always with the
  GPU** clears this memory.
- **Country prefix beside the name** (since 1.11.0): next to the country name there is its prefix, for example «IT9
  Sicily». For Canadian stations the province taken from the callsign is also shown (VE3 → ON, VO1/VO2 → NL, VY2 →
  PE…), under the same conditions as the state for US stations.

## Worked by band group

**What it is for.** Those who work a lot on HF often want to see as «new» only the stations they have never worked on any HF band.

**Where.** The choice **Worked = whole band group (HF / VHF-up)**: in the **More…** panel, in **☰ › Decode › Lines to show** and in the **Worked:** row of the Filters window. Off by default.

**How it works.** A callsign worked on one band of the group counts as worked on all the bands of the group. The groups are **HF** (1.8–28 MHz) and **VHF-up** (from 50 MHz up). 8 m (40 MHz) stays band by band. From 50 MHz up a station that is a new DXCC or a new locator **on the band** still remains to be worked. It applies to «Hide/Ignore worked before» and to the colors of new callsigns.

**Example.** You have worked K1ABC on 20 m. With the box on, when you hear him on 17 m the line is marked as worked before (by default with the green background).

## Notifications

### The items of the Notifications tab

**Settings › Notifications** has the JTDX items:

- **'New one' and 'worked B4' status notifications**: one row for each category (**Check and highlight new DXCC**, CQ zone, ITU zone, state, grids, prefixes, callsigns), with **per band** and **per mode**;
- **Highlight worked ones**: **strike it**, **underline it** or **don't show it**;
- **Show DX**: writes the country or prefix of the DX in the message, in the «My Call in message» color;
- **Highlight other standard messages** (checks for novelties also on reports, RRR and 73) and **Inverse text/background color**;
- **Markers**: **red / my call in message**, **blue / my call at QSO**, **Hide hint char**, **Other standard messages** (a mark at the end of the line instead of the background color). By default only **red / my call in message** is on (and the mark for the other standard messages); **blue / my call at QSO** is off.

> **Beeps and alert sounds: NBMODES never plays them.**
>
> - The boxes **Beep as well**, **Beep on my call** and **Beep on 1st decoded message** of this tab **are gone** (from the version after 1.13.0): they never sounded. The import from JTDX no longer brings them either.
> - The **Alert sounds** tab of the Settings **is gone** (from the version after 1.12.0): it promised sounds that NBMODES never makes. The choices saved in the past stay in the settings file, with no effect, and the import from JTDX no longer brings the sound alerts. New ones are shown with the colors of the lines; for new DXCCs there is also the desktop notification, without sound (below). For the same reason the **Filters** window no longer has the «sound alerts» pill.

### Desktop notification for DXCC

**What it is for.** It warns you when a country you are missing appears, even if you are looking at another window.

**Where.** **Settings › Notifications**, boxes **Desktop notification: new DXCC (ATNO)** and **Desktop notification: DXCC new on the band**. Both off by default.

**How it works.**

1. Switch on one or both boxes and press **OK**.
2. When a station of a country never worked in the log (ATNO), or never worked on the band in use, appears in Band Activity, a Windows notification arrives **without sound** (for 10 seconds) together with a message in the status bar, for example «ATNO K1ABC — …» with the status of the country: bands worked and whether it is confirmed on LoTW.
3. The line has the «New DXCC» or «New DXCC on Band/Mode» color.
4. The same country on the same band is announced at most once every 10 minutes.

The status comes from the log on the PC. If you have downloaded the Club Log status (**File › Log › Log upload (QRZ, Club Log) › Club Log DXCC status and Telegram alerts…**) it is merged with the log status, and there you can also ask for alerts on Telegram (see the chapter on the log).

## Filters

### What they are for

With the band full, Band Activity scrolls too fast. Filters hide the lines you are not interested in (a continent, stations worked before, contest messages…). Filtered lines **stay in ALL.TXT**: you lose nothing, you simply do not see them.

### Switching the filters on and off

- In every view: the **Bypass** button in the header of **Band Activity** (since 1.11.0, always visible, orange when on). Bypass shows everything for a moment without losing the filter choices: switching it on switches off **Filters** and **CQ/73**; switching on one of the two switches off Bypass. When you switch Bypass off, Filters and CQ/73 do **not** come back on by themselves. If the header is narrow, the «Clear» button next to it becomes «✕».
- In every view: the **Filters** button of the listening block (green = on). Click: switches on or off. **Right-click**: **Filters window…**, **Only LoTW stations**, **Hide worked before**, **Worked = whole band group (HF / VHF-up)**, **Only new DXCC or grids on the band**.
- **LoTW options…** (from the version after 1.17.0, item 827) opens **Settings › Log and LoTW** on the LoTW users box, where you choose days, **or since** and **until**. In every view: right-click on **Filters**, the **More…** panel, the bottom of the **Filters window** and **☰ › Decode › Lines to show**. In the **More…** panel and in the **Receive options** card it is the short **LoTW…** button.
- Menu: **☰ › Decode › Lines to show**.
- **☰ › Decode › Lines to show › Hide partially transmitted messages** (since 1.11.0, as in JTDX): if you change
  message within 2 seconds of the start of the transmission, the line of the message left half done is replaced by the
  new one. Never with Fox nor with Tune.

The **More…** panel also has **Only LoTW stations** and **Hide worked before** (stations already worked on this band).

### The «Filters: DXCC, grids, continents» window

At the top the **Filters on** pill. Then:

1. **Applies to**: **decodes**, **cluster**, **Wait and Pounce** (off by default; from the version after 1.12.0, when it is on W&P, Best S+P and Hunt W&P+ do not call the stations hidden by these filters; when it is off they can also call a station you do not see in Band Activity; whoever calls you, the current DX, the hunt queue, the Wanted, the call lock and the **always pass** words do not change); **only new (band)**; the pill **only for W&P and CQ: First (everything is shown)** uses the filters only to choose whom to call, while Band Activity still shows everything (from the version after 1.12.0 also for countries, grids and continents, and also for the late lines and the AP lines confirmed later); the pill **Rx Frequency too** (after 1.12.0, off by default) removes the hidden lines from that window as well. In the **Worked:** row there is the band group pill.
2. **Continents**: one pill per continent (on = shown) and the pill **hide my continent** (taken from your callsign, as in JTDX). A station whose country NBMODES does not know (maritime mobile `/MM`, aircraft `/AM`, a new prefix) belongs to no continent: these pills do not hide it (from the version after 1.12.0). If you do not want it, switch on **unknown DXCC** in **Hide messages**: with **Filters on** and the **cluster** pill on it applies to the cluster spots too.
3. **DXCC** and **Grids**: for each a **show only** row and a **hide** row. DXCC by name, by prefix or with the short name you see on the right of the line (since 1.11.0 «Germany» works for «Fed. Rep. of Germany»; e.g. «Italy, OH, SP»). Since 1.13.0 names of several words («San Marino», «EU Russia») work too, written in full. The prefix always works (T7; K for the United States). Grids with 4 or 6 characters with `*` as a wildcard (e.g. «JN*, KN05, JO6*»; NBMODES looks at 4: a 6-character entry in **show only** works for its whole square, in **hide** it removes nothing). Since 1.11.0 all the text boxes of the filters (DXCC, grids, keywords, territories) **have no length limit**: before, they stopped at 32767 characters without warning.
4. **Keywords (callsign or words of the message)**: **hide**, **show only**, **always pass**, words separated by commas (e.g. «TEST, /QRP»); **look only at the callsign of the calling station** looks only at the beginning of the callsign of whoever transmits, for all three lists. Even when **hide** or **show only** removes them from Band Activity, the lines for you are always shown and those of the DX in progress always reach Auto Seq: see «What always passes». **always pass** wins over the other two lists, over the territories, over **worked before**, **<...> calls**, **unknown DXCC** and **only CQ/RR73/73**; from the version after 1.12.0 it also wins over countries, grids, continents and «only new», for the cluster spots too (there the callsign counts). It does not win over the ignore list, **worked today**, **not on LoTW**, the free text, contest and telemetry messages, nor over **CQ/73**. It does not apply in contests and in Fox/Hound. In **always pass** write whole callsigns. For a prefix such as 9A also switch on **look only at the callsign of the calling station**: without it DL9ABC passes too. Do not write words like «CQ» there: every line that contains them would pass, even those hidden by countries and continents.
5. **Worked and ignored stations**: a table with three rows and three columns (**worked before**, **worked today**, **ignore list**):
   - **Hide**: the line is not shown; in addition the **not on LoTW** pill;
   - **Ignore**: the line is shown, but the automatic answer (W&P, «CQ:») does not pick it. It applies in all modes; details in the **[Wait and Pounce manual](manual_wp-en.html)**;
   - **Highlight**: the line is shown highlighted; in addition the **whitelist** pill.
   In the **ignore list** an asterisk works (item 800, from 1.17): `K1*` leaves out every callsign that starts with K1, `*XYZ`
   those that end with XYZ. At least two letters or digits are needed: a wider line is reported and leaves nobody out.
6. **Hide messages** (as in JTDX): **free text**, **contest** (CQ FD/RU/TEST and contest exchanges), **telemetry**; and in the row below **<...> calls** (unresolved callsign, you cannot answer), **unknown DXCC** (often false decodes), **only CQ/RR73/73** (who is free now or soon).
7. **worked today also counts for yesterday (UTC)**.
8. **Territories**: up to four territories to hide or highlight. Write the name as you read it at the right of the line in Band Activity («U.S.A.», «EU Russia», «Germany») or one of its words. Since 1.13.0 capital letters do not matter and the full name works too («United States», «European Russia»).

At the bottom: **Reset** (all continents visible; DXCC, grid and keyword boxes emptied; keywords, «only new», «hide my continent» and «Rx Frequency too» off), **Cancel** (discards the changes, except the pills of points 5, 6 and 8 and the one in the **Worked:** row, which act at once when you click them), **OK**. The ignore list is edited in **File › Lists and databases › Edit ignore list...**. From the version after 1.12.0, on short screens the content scrolls with the wheel and these buttons always stay in view.

**Example.** You are IZ7NLJ, in FT8 on 20 m in the evening, and you are looking only for North America. In the Filters window you leave on only the NA pill, switch on **Filters on** at the top right and press **OK**. European stations disappear from Band Activity but stay in ALL.TXT. If a European station calls you, its line is shown anyway.

> **Why do I still see Europeans in Rx Frequency?** By default that window shows whoever transmits on your Rx frequency (within 10 Hz), even if the filters hide them in Band Activity, as in JTDX. It is useful to see who is calling on top of the DX. If you do not want these lines, switch on **Rx Frequency too** in the Filters window: the lines hidden by the filters, by **CQ/73** and by the **Hide** choices disappear there too. The lines for you, those of the DX (and, during the QSO, of whoever calls it) and, while you have a DX in progress, free text (for example «TNX 73 GL», which contains no callsign) stay. **Keywords** work in both windows even with the pill off, with the same exceptions. For the lines that arrive late (L) this is also true for the other filters, except **CQ/73**.

### What always passes

- Lines with an **always pass** word: see point 4 above.
- Lines **for you** (also with the base callsign: «IZ7NLJ» if you use «IZ7NLJ/P») and those transmitted by the **DX** in the DX Call box always pass the filters of the window.
- The lines of **whoever calls the DX** pass only **during the QSO** (Enable Tx on, QSO not logged yet), so you see who is calling on top of it. From 1.17.0, once the QSO is over, a station from a hidden country calling the DX you have just worked stays hidden (item 803, DD0VF). The same goes for **<...> calls**, **unknown DXCC** and **only CQ/RR73/73**, and for the lines that arrive late (L).
- If a **Hide** choice or a **keyword** removes from Band Activity a station that calls you (for example because already worked), you see it in Rx Frequency, and Auto Seq and Multi Answer receive it too. W&P and «CQ: First» do not pick it. While W&P is armed that window stands still: then the line stays in Band Activity (from the version after 1.12.0; before, the keywords threw it away completely).
- A line of the **DX in progress** that is not for you (for example when it answers someone else), removed in the same way, is shown in Rx Frequency in FT8, FT4 and FST4, because the Rx frequency follows the DX (if you switch off **RX frequency follows the DX if it moves**, only while the DX is within 10 Hz of your Rx frequency). In JT65, JT4 and JT9 it is shown only within 10 Hz and without the VHF features. In Q65, as a Hound and while W&P is armed it is not shown. Auto Seq always receives it.
- Message type filters never hide messages with your callsign.
- The **Bypass** button overrides all of them: with Bypass on, not even Only LoTW, Hide worked before, continents, territories, keywords and ignored stations hide anything, even if they stay ticked. The a-priori decodes that are being held are shown too, in grey with **[BYP]** (see «A-priori decodes»).
- In the meteor scatter modes only countries apply (DXCC show only/hide); continents, grids, «only new» and «hide worked before» do not remove lines.

### Only LoTW stations

**Only LoTW stations** (More… panel) and the **not on LoTW** pill (Hide row of the Filters window) are the same choice, «Hide stations that do not use LoTW». It hides the callsigns that have not uploaded to LoTW within the days or dates set in **Settings › Log and LoTW** (**LoTW options…** takes you there). Stations calling you always stay visible.

### Highlight callsigns, grids and countries (as in JTDX)

**What it is for.** To make the stations you are looking for jump out at you, without hiding anything. The lines that
match your lists are written in **ITALIC CAPITALS** in the colour you choose (purple by default), in every view and also
in the SuperFox lines. It is the function of the «callsign / grid / country» rows of JTDX, new in 1.11.0.

**Where.** **☰ › Decode › Lines to show › Highlight callsigns, grids, countries…**. The «Highlight callsigns, grids and
countries» window opens with three boxes (**Callsigns**, **Grids**, **Countries**: each one switches on its list), the
multi-line fields (with no length limit) and the **Colour…** button with the sample. In the JTDX view the same lists are
also in the three rows above Rx Frequency (see below).

**What to write.**

- **Callsigns**: exact, or the base callsign, which also works for the forms with a prefix or suffix («IC8TEM» also
  works for IC8TEM/P and EA8/IC8TEM), or with `*` (for example «3Y*», which also works for LA/3Y0J).
- **Grids**: the one written in the message; a 6-character locator also works for its 4-character square.
- **Countries**: name, prefix or the short name you see on the right of the line («Germany» works for «Fed. Rep. of
  Germany»).

**Example.** Write «3Y*» in Callsigns and «Bouvet» in Countries, tick the two boxes and press OK. When 3Y0J calls CQ his
line comes out in purple italic capitals: you see it at once even with the band full.

The lines calling you stay red (red wins). On the grey lines (doubtful ones, or those of your DX working someone else)
only the italic capitals remain.

### JTDX view: highlight rows and the «Hide» box

In the JTDX view, above **Rx Frequency**, there are three rows as in JTDX: **callsigns:**, **grids:** and **countries:**.
**Since 1.11.0 they highlight** the lines (before, they hid them): they are a copy of the lists of the «Highlight
callsigns, grids and countries» window, and what you write here you also find there. Each row has its **List switched
on** box and the **Clr** button that empties it; next to **Wanted** there is the **Colour** button.

Next to **Wanted** there is also the **Hide** box:

1. Tick **Hide**: the three rows disappear and the decodes get more room.
2. The highlighting **stays active**: only the row for typing it is hidden.
3. To edit it again, untick it.

The choice is kept from one start to the next; by default it is off.

In the same view: **Ans. B4** on = answer also stations already worked on the band (off = «Ignore stations worked before on band»); it applies only with W&P armed or TX on, and with **Bypass** off. The **ignore list** pill in the **Ignore** row (Filters window), if it is on, always wins over **Ans. B4**. The one in the **Hide** row wins only with **Bypass** off and outside the meteor scatter modes. Both are off by default.

### Filters towards other programs (UDP)

JTAlert, GridTracker and the other programs connected via UDP receive the NBMODES decodes. If you want to send them fewer lines, in **Settings › Reporting** there are two boxes, off by default:

- **Do not send low-confidence (?) decodes over UDP**: lines with «?» are shown in NBMODES but are not sent via UDP;
- **Send over UDP only CQ and messages to me**: only CQs (and QRZ) and the messages with your callsign are sent; the other decodes stay in NBMODES.

The lines that a **Hide** choice or a **keyword** removes from Band Activity are sent via UDP all the same (since 1.19.0): the filters only change what you see in NBMODES. The lines removed by **Reduce false decodes** are not sent.

### Common mistakes

- «I no longer see anyone»: often **Only new DXCC or grids on the band** is on; with many countries worked it hides almost everything. Switch it off from the right-click on the **Filters** button of the listening block or with the **Only new DXCC or grids on the band** pill of the Filters window.
- «W&P calls stations I have already worked»: switch on **Ignore › worked before** in the Filters window (or switch off **Ans. B4** in the JTDX view).
- «I hid the highlight rows in the JTDX view and cannot find them»: untick **Hide** next to Wanted, or use **☰ › Decode › Lines to show › Highlight callsigns, grids, countries…**.
- «I wrote some countries in the rows of the JTDX view to hide them, and now the lines get coloured»: since 1.11.0 those rows highlight. To hide a country use the **DXCC › hide** row of the Filters window.
- Looking for a hidden line: it is in ALL.TXT (**File › Decode history (ALL.TXT)…**).

# Making a QSO

This chapter explains a complete QSO in FT8 or FT4, from the first click to the entry in the log. The basics are the same as in WSJT-X: if you know WSJT-X you will feel at home. It also describes the rules that NBMODES adds (when TX starts, whom the auto-sequence follows, when the QSO goes into the log).

> The **W&P** button, the **«CQ:»** drop-down, the call lock (right-click on **Enable Tx**) and the Wanted list are explained in full in the **[Wait and Pounce manual](manual_wp-en.html)**. Here they are mentioned only where they help to understand the QSO.

## Before you start

Check these things once:

1. In **File › Settings... › General** you have entered your **callsign** and your **locator**. Without a callsign the messages cannot be composed.
2. **Monitor** is on and decodes appear in **Band Activity**.
3. The **Auto Seq** box is ticked: this way the messages move forward by themselves (Tx1, Tx2, Tx3...).
4. In **Settings › General** you have **Double-click on call sets Tx enable**. If it is off, after the double-click you must press **Enable Tx** yourself.
5. The **Tx watchdog** (6 minutes by default) stops transmitting if you do not touch anything for that time. Leave it on.

## Answering a CQ, step by step

Example: you are **IK0NHT** (JN61) and on 20 m FT8 you hear `CQ K1ABC FN42`.

1. **Double-click** the line `CQ K1ABC FN42` in Band Activity.
2. NBMODES writes `K1ABC` in **DX Call** and `FN42` in **DX Grid**, prepares the messages Tx1...Tx6 and chooses the first one to send. With the default settings it is **Tx1**: `K1ABC IK0NHT JN61`.
3. **Enable Tx** turns on (if the box in point 4 above is ticked). TX starts at the beginning of the next correct period.
4. K1ABC answers with the report: `IK0NHT K1ABC -12`. The auto-sequence moves by itself to **Tx3**: `K1ABC IK0NHT R-09`.
5. K1ABC closes with `IK0NHT K1ABC RR73`. The auto-sequence sends **Tx5**: `K1ABC IK0NHT 73`.
6. The QSO goes into the log as in WSJT-X (see «Logging the QSO» below).

| Period | Who transmits | Message | What it is |
|---|---|---|---|
| 1 | K1ABC | `CQ K1ABC FN42` | general call |
| 2 | you | `K1ABC IK0NHT JN61` | Tx1: callsigns and locator |
| 3 | K1ABC | `IK0NHT K1ABC -12` | his report for you |
| 4 | you | `K1ABC IK0NHT R-09` | Tx3: «R» = received, plus your report |
| 5 | K1ABC | `IK0NHT K1ABC RR73` | received, best regards |
| 6 | you | `K1ABC IK0NHT 73` | Tx5: final regards |

**Send 73 after RR73** (*Accessories › FT8/FT4*, on by default). When it is on, a 73 goes out after the DX's RR73, as usual. When it is off (as in MSHV) the QSO is logged at the RR73 and transmission stops without the 73. It applies to FT8, FT4, FT2 and Q65, not to the special activities and not with Multi Answer.

## Who answers your CQ: automatic or by hand

**Auto Seq** carries on a QSO that has already started; who gets the answer to your CQ is decided by the **«CQ:»** list, in every mode, Q65 included. With **«CQ: None»** (the default) you choose with a double click. With **«CQ: First»**, or one of the other choices, NBMODES answers by itself. If somebody calls you while you are calling CQ with «CQ: None», since 1.19.0 the red box tells you and stays as long as they call: it goes away when you answer, change the choice, stop the TX or nobody calls any more. NBMODES does not answer by itself.

## Q65: the boxes are cleared after the QSO

Since 1.14.0, in Q65, when the QSO is **in the log** and closed, callsign, locator and messages Tx1-Tx5 are cleared by themselves: at once if you receive 73 (from 1.16.0 also when your CQ is already on air), otherwise after one receive period with no further requests. If the station repeats **R+report** it has not received your final message: everything stays and you can repeat it. While the Log QSO window is still open, your OK is awaited. To turn it off: **☰ › Automation › Clear the DX call and Tx1-Tx5 after the QSO (Q65)**.

## Q65: staying in CQ after a QSO

After a QSO Enable Tx goes off. With **☰ › Automation › After a QSO go back to CQ by itself (Q65)** (since 1.14.0, off by default), if you were calling CQ it comes back on with CQ: at once if you receive 73, otherwise after one receive period. **It transmits by itself: stay at the radio.** Halt Tx, the watchdog, a fault or a change of frequency stop it. If the DX repeats R+report it does not start again: you decide.

## Removing the DX: «Clear DX»

**Clear DX** is the **«×»** inside the DX callsign box, on the right, the same in every view (since 1.14.0; in 1.13.0 it was a button above the locator). In the JTDX view it is among the commands too. It empties **callsign**, **locator**, **reports** and the messages **Tx1-Tx5** and goes back to the CQ (Tx6; in Hound to Tx1). It never starts a transmission. A Tx5 you chose to keep stays, unless it names the station you removed. The **F4** key and a **right-click on DX Call** do the same.

- **If a QSO was in progress**, Enable Tx is turned off. A message already on the air is completed, not cut in the middle. To stop transmitting at once there is **Esc**, which clears the DX too.
- **With Multi Answer and one slot** the station is dropped and the next one in the queue is served; if it calls you again it comes back like any other. **With several slots** the QSOs in the slots go on: the button only empties the box.
- **It is not «Erase»**, which clears the Rx Frequency window.

## Calling CQ, step by step

1. Click the **Tx6** button (the message `CQ IK0NHT JN61`).
2. Press **Enable Tx**. The CQ goes out in the next period.
3. K1ABC answers: `IK0NHT K1ABC FN42`. The auto-sequence sends **Tx2** with the report: `K1ABC IK0NHT -10`.
4. K1ABC confirms: `IK0NHT K1ABC R-15`. **Tx4** goes out: `K1ABC IK0NHT RR73`.
5. **When your RR73 goes out the QSO goes into the log at once**, without a confirmation window (see «Logging the QSO»).
6. If K1ABC then sends `73`, the QSO is not logged a second time.

If several stations answer your CQ in the same period, the choice is made by the **«CQ:»** drop-down (see «Auto-sequence: the extra rules»).

## Double-click: start from Tx1 or from the report?

A double-click on a decode prepares the QSO. You can choose how to start:

- **from Tx1** (callsigns and locator): this is the default;
- **directly from the report** (Tx2): you save one period.

The fixed choice is changed with a **double-click on the Tx1 button** (or on its round button), as in WSJT-X, or with **☰ › Automation › Skip Tx1: QSOs start with the report**, which is there in every view. In the JTDX view the same command is the **SkipTx1** box. You can see when Tx1 is skipped: the word «Tx1» on the button is struck out, the message has a dashed border and, when it is empty, it says «skipped». The button's tooltip says how it is set now: «Now: QSOs start with Tx1 (locator).» or «Now: QSOs start with the report (Tx2).».

**A skipped Tx1 stays skipped** (since 1.13.0, as in JTDX): after **Esc**, after **F4** which clears the DX, with a new DX, at the end of the QSO, when you change band or mode and after a restart, until you turn it on again. It also applies to Multi Answer. Where Tx1 is really needed (Hound, compound or nonstandard callsign, EU VHF contest) it is used all the same; when the exception ends your choice comes back.

**For one QSO only.** **Right-click** a line in Band Activity or Rx Frequency and choose:

- **Call with locator (Tx1)**;
- **Call with report (Tx2)**.

The choice applies only to that station; the saved preference does not change. The two items do not appear on lines addressed to you (there you answer with Tx3 or Tx4 anyway). They are grey, with the reason in the tooltip, in these cases:

- with **your** compound or nonstandard callsign Tx1 is required («Tx1 is required with your callsign (compound or nonstandard): it cannot be skipped.»);
- in **Fox/Hound** the double-click decides the messages;
- in **contests** (NA VHF, Field Day, RTTY, WW Digi, ARRL Digi, Q65 Pile-up) you start from the report; in the EU VHF contest you start from Tx1;
- with **Multi Answer** on, the double-click calls the station at once, or puts it in the queue if a QSO has already started (see the Multi Answer chapter).

**Nonstandard callsigns.** A compound callsign (for example `PJ4/K1ABC`) or a nonstandard one is sent between `< >`, as WSJT-X does. A QSO between **two** nonstandard callsigns now also goes through to the end, with the MSHV rule (for example `IZ7NLJ/P` with `IK0NHT/QRP`): before, Tx1 and the report could not be composed and the QSO stopped. This applies outside contests. Two limits of the protocol remain, the same in WSJT-X, MSHV and JTDX: a callsign longer than 11 characters, and two callsigns that are both nonstandard already in their basic form when one of them also has a slash (for example `/P`). In these cases the QSO stops at the report.

## When transmission starts

**In FT8 your click starts TX at once**, at any second, if it is your transmit period: a double click on a station, a message (Tx1–Tx6) or **Enable Tx**. Past 4.5 s the status bar says «Tx started late, … s into the period»: up to about 5 s it is usually still decoded, after that it is not. That round **does not count as sent**: the whole message is repeated in the next period, and an RR73 or 73 started that late does not put the QSO in the log. TX always ends at the end of the period. If there is no time left (past about 11 s) the status bar says it starts in the next Tx period.

**Automatic** starts (sequence, Multi Answer, Hunt) and FT4 **do not start if it is too late**: a message cut at the beginning can no longer be decoded. The limits are:

| Mode | TX starts only within |
|---|---|
| FT8, automatic start | 4.5 s from the start of the period |
| FT4, always | 1.8 s from the start of the period |

Past these limits the status bar shows «Tx not started: … s into the period would cut the start of the message; it starts in the next Tx period». You do not need to do anything: the message goes out on the next round.

**Changing station or message while you are already transmitting.** In FT8 and FT4 your choice goes on air **at once**, at any second of the period: a double click on another station, or another message (Tx1–Tx6). You see it in three places: the status bar says «Tx changed on air: now sending "…"», the yellow box shows the new message and a yellow line appears in Rx Frequency.

There is a limit no program can remove: the symbols already sent carried the old message. If you change in the first 5 seconds or so, the station you chose usually decodes the new message; if you change late (in FT8, roughly from the middle of the period) the listener decodes neither the old nor the new one in that round. In that case the status bar adds «Too late in this period to be decoded: the whole message goes out in the next Tx period»: you do not need to do anything.

- An **RR73** or **73** put on air after the period has started goes into the log at the **end of the TX period**.
- If the message is interrupted (you press **Halt Tx** or move to another station), what counts is the other station's confirmation. If it has already sent you RR73, RRR or 73, the QSO is complete and is logged anyway, with its own data. If it has not confirmed yet, your interrupted RR73 is not logged; if the confirmation arrives within the next 10 minutes, it is logged at that moment.
- If you put it on air too late to be decoded, the whole message goes out in the next period and the QSO is logged then.
- If the other station has already closed with RR73 and your 73 still has to go out, the QSO is not lost: if you pick another station in the meantime it is logged anyway, with the band and mode of the QSO even if you have already changed them. The same happens if you close NBMODES, choose CQ, clear the DX call, or two minutes go by without the 73 going out; the end time is that of the other station's confirmation. If you then press **Log QSO** for the same QSO, NBMODES tells you it is already in the log; press again to log it anyway. **Multi Answer** with one slot sends your 73 first and then moves on to the next in the queue.
- Picking a station in JTAlert or GridTracker counts as a double click in NBMODES: in your TX period it starts at once.
- An RR73 that went out at the **start** of the period is already in the log (see «Logging the QSO»): if you move to another station before it ends, check whether the other operator received it.
- With split («Rig» or «Fake It») the radio does not change its dial in the middle of a transmission. If the new station is too far away in frequency, you stay on the previous frequency for that period and are on the right one from the next.
- With **Multi Answer**, if the CQ is on air and you have no QSO in progress, the double click answers already in that TX. If you are calling a station that has never answered, it moves to the clicked one at once. With a QSO already started the station goes into the queue.

**Message changed by the program.** The late phase (*Decode › FT8/FT4 late phase*, on by default) decodes the audio again during the following period. Sometimes it finds the DX's answer when your TX has already started. NBMODES changes the message on air by itself (for example from the report to RR73) only if it can still be decoded. If it is too late, the status bar shows «Tx message not changed: … it goes out in the next Tx period» and the new message goes out on the next round.

## Auto-sequence: the extra rules

The auto-sequence works as in WSJT-X. NBMODES adds these rules.

**It follows who answers (W2, like JTDX).** You are calling K1ABC, who does not answer. Meanwhile **W9XYZ** answers, a station you had called shortly before (at most 8 periods ago: 2 minutes in FT8). The auto-sequence **leaves K1ABC and follows W9XYZ**, so the QSO with him is not lost. The detailed log shows a line `W2 auto-sequenza: K1ABC non risponde, risponde W9XYZ che avevo chiamato prima: lo seguo` (in Italian: K1ABC does not answer, W9XYZ, whom I called before, answers: I follow him).

- **Enable Tx** must be on, and it works only while you are waiting for the answer to Tx1 or to the report.
- The switch is in **Multi Answer options…**: **Auto-sequence follows who answers after I changed call (like JTDX)**, on by default. It also applies with Multi Answer off.
- It does not apply in Q65 and not with Multi Answer with several slots.

**Repeats without an answer.** In *Settings › General*, **Repeats without answer:** (4 by default, 0 = never): after that many transmissions of the same message without an answer the auto-sequence stops; with **then CQ** ticked it goes back to CQ. With Multi Answer it applies only to the stations you click; it does not apply with Fox/Hound and contests. Details in the Settings chapter.

**Several answers to your CQ: «CQ: DXCC+Dist».** In the **«CQ:»** drop-down the item **CQ: DXCC+Dist** chooses, among the stations answering your CQ in the same period:

1. first a **new DXCC**;
2. then a **new DXCC on this band**;
3. then a **callsign not yet worked on this band**;
4. on a tie, the **farthest** station.

Example: your CQ is answered by G4ABC (already worked on 20 m, about 1400 km) and W9XYZ (new DXCC on the band). With «CQ: DXCC+Dist» you answer W9XYZ. With Multi Answer on, this item works like **CQ: First** (Multi Answer decides). The other items of the drop-down («CQ: None», «CQ: First», «CQ: Max Dist», «CQ: Max dB», «CQ: Min dB») are explained in the W&P manual.

## Logging the QSO

**Your RR73 logs at once.** When your **RR73** goes out (usually when you are the one calling CQ), the QSO goes into the log **at once**, without waiting for the other station's 73 and **without the confirmation window**, as the Fox does. This happens even with **Prompt me to log QSO** and **Log automatically** off (*Settings › Reporting*). In the detailed log: `Parte il mio RR73 a K1ABC: QSO nel log senza finestra di conferma` (my RR73 to K1ABC goes out: QSO logged without confirmation window).

**When you send 73 or RRR** (usually when you are the one answering a CQ) everything stays as in WSJT-X: with **Prompt me to log QSO** the **Log QSO** window opens for you to confirm; with **Log automatically** (and **Contesting only** off) it is logged by itself. **With both off the QSO does not go into the log**: press **Log QSO** yourself.

Fox, Hound and NCCC Sprint log as before.

**The message in the bar (1.11.0).** After every logging, also with automatic logging and with the Log QSO button, the
status bar writes «QSO with K1ABC logged (20m FT8)». So you know the QSO is in the log and you do not press Log QSO a
second time. If a Log QSO window is already open and waiting, the **Log QSO** button brings it to the front instead of
staying silent, and the log window, if it is open, is updated after every QSO.

**RX and TX frequency (1.11.0, ideas by PA1HD for QO-100).** The receive frequency of the log (FREQ_RX) is computed with
the audio of the RX cursor: correct also with QO-100, with satellites and with split. In the **Log QSO** window, under
«RX Frequency», there is the read-only **TX Frequency** field (in MHz with 6 decimals): it is the transmit frequency that
goes into the log (the uplink, for satellites).

**No duplicates.** The same callsign, on the same band and in the same mode, is logged automatically **only once within 10 minutes**. In the detailed log: `LOG QSO K1ABC 20m FT8 gia' registrato da meno di 10 minuti: niente seconda registrazione automatica` (already logged less than 10 minutes ago: no second automatic logging). The **Log QSO** button always logs: if you really want a second QSO, press it yourself.

## Wanted and DXpedition

**Accessories › FT8/FT4 › Wanted (W&P) and DXpedition lists…** opens the «Wanted and DXpedition» window. One entry per line:

- a callsign (`K1ABC`);
- a prefix with an asterisk (`3Y*`);
- a DXCC entity in quotes (`"Bouvet"`);
- a 4-character locator (`JN70`).

Matching lines get the **Wanted (W&P)** or **DXpedition** color (*Settings › Notifications*). From 1.17.0 the lines of **Wanted** stations are also in **bold**, whatever the message (asked for by IK4ICZ); they stay normal if you turn the «Wanted» color off or if the decode is doubtful. In the same window:

- **Remove an entry from the Wanted list when its QSO is logged** (on by default): a wanted station that you have worked is removed by itself; prefixes with `*` stay. The status bar says «Removed from the Wanted list: …».
- **Call a Wanted station automatically when it calls CQ** (off by default): NBMODES answers a wanted station's CQ by itself, like JTDX autocall. Only in FT8/FT4, only with **Enable Tx** already on (it never turns it on), with no QSO in progress, with Hunt W&P+ and Multi Answer off. If the station does not answer, NBMODES leaves it and does not call it again for 10 minutes. The full rules are in the W&P manual.
- **Also show Wanted stations in the Rx Frequency window (display only)** (from 1.17.0, off by default): the line of a wanted station stays in Band Activity and also appears in RX Frequency, whatever its frequency, including the late «(L)» lines. If it was going there anyway it is not repeated. It does not change DX call, frequencies, auto sequence, Multi Answer, log and spots. Lines hidden by the filters and doubtful grey lines are not copied; with W&P armed or in Fox none are.
- **DXpeditions active today (NG3K calendar, DXCAL)**: **Add them to the DXpedition list**, **Download the calendar once a day (about 12 KB)** and **Update now**. Off by default.

## Automatic Hound and SuperFox

**☰ › Automation › DXpedition (Fox/Hound) › Automatic Hound when a Fox is heard** (on by default).

**The DXpedition menu (since 1.11.0).** In every view there is the **DXpedition (Fox/Hound)** submenu, in **☰ ›
Automation** and in **☰ › Decode › Mode**, with a single choice marked: **Off (normal FT8)**, **Hound**,
**SuperHound**, **Fox**, **SuperFox**. Below there are **Automatic Hound when a Fox is heard** and **Recognize SuperFox
in normal FT8**. A button at the top shows the state and is red when Fox or Hound is on: in the normal and JTDX views it
is always visible, in the compact and MSHV views only when they are on.

**The H and SH buttons (since 1.17.0).** **H** is Hound, **SH** is SuperHound: they are always in sight, without opening a
menu. One click turns it on (the button is coloured), another click turns it off. They are the same choice as the
DXpedition menu: the same rules apply and the state stays when you change view. Right-click turns SuperFox on or off (from
H to SH and back). Outside FT8 they stay in sight, off: a click switches to FT8. During transmission they are greyed out.
Where they are:

- normal view: in the blue bar, next to the **Fox/Hound** button, which in narrow windows is shortened to **Fox**;
- compact, 1024 and MSHV views: to the right of the seconds bar, below the strip at the top;
- JTDX view: among the controls, where there used to be only **H**.

- Every change switches off **Enable Tx**; during transmission it cannot be changed.
- If a QSO is in progress, and before turning on Fox or SuperFox, the program asks for confirmation.
- **Off (normal FT8)** goes back to normal FT8.
- **Leaving FT8** (for example switching to FT4 or MSK144) Fox, SuperFox, Hound and SuperHound switch off by themselves,
  the Fox queue is emptied and Enable Tx switches off. The status bar says so.
- With Fox or SuperFox the Multi Answer switches off (see the «Multi Answer» chapter).

**The warning on the calling frequency (since 1.18.0).** In FT8, turning on Hound or SuperHound does not move the radio. If it stays on
the normal FT8 calling frequency of the band (for example 14.074 MHz, within 3 kHz), a message appears: DXpeditions in
Fox/Hound mode usually work on other frequencies. It also appears when you get there with Hound already on, once the radio has
stopped. It changes nothing by itself. The buttons:

- **OK**: closes it and everything stays as it is;
- **Turn Hound off** (or **Turn SuperHound off**): like the **Off** entry of the menu;
- **Go to … MHz**: moves the radio to the DXpedition frequency of the band (3.567, 7.056, 10.131, 14.090, 18.095, 21.091,
  24.911 or 28.091 MHz). On the other bands the button is not there. If the DXpedition announced another one, use that;
- **Do not warn again**: the warning does not come back. Turn it on again with **Warn when Hound is on the FT8 calling
  frequency**, in the **DXpedition (Fox/Hound)** menu or in **Settings › Advanced › Special operating activity**.

It appears only once, until you turn Hound off or change frequency; if you do, it closes by itself. During a transmission it
waits for the end, and it does not open over **Halt TX**. It does not appear when Hound turns on because a Fox is heard right
there: with the automatic Hound, or by double-clicking a «SuperFox» line.

**What it is for.** In normal FT8, when the **Fox** of a DXpedition is decoded (compound messages with «RR73;» in two different periods), NBMODES switches to **Hound** by itself:

1. the radio frequency **does not change**;
2. the Rx frequency goes to the Fox;
3. TX **stays off**: to call the Fox, **double-click** its line. The status bar says «Fox … heard: automatic Hound mode. TX stays off: double-click the Fox to call it.»

**The Fox queue.** While you are in Hound an estimate of the **Fox queue** appears: who called it in the last minute, your place (since you started calling), the QSOs per minute in the last 5 minutes and the wait. The Fox does not send its real queue: this is only an estimate from the decodes. The text is in the **Queues and lists** box; in the compact view in a line below the clock; in the JTDX view in the status bar.

**Going back.** NBMODES goes back to normal FT8 by itself, with the previous Tx/Rx frequencies, when:

- the Fox sends you RR73 («QSO with Fox … complete: back to normal FT8.»);
- the Fox is not heard for 5 minutes («Fox … no longer heard: back to normal FT8.»).

**When it does not start.** It does not switch to Hound if you are working another station or have TX on. If you leave Hound by hand, it does not try again for 30 minutes. Without your callsign in the Settings it does not start.

**SuperFox.** **☰ › Automation › DXpedition (Fox/Hound) › Recognize SuperFox in normal FT8**: in the even periods it also tries the SuperFox decoder. The lines appear in Band Activity marked «SuperFox» and are never answered in FT8. A double-click on one of these lines switches to SuperFox Hound; or Automatic Hound does it.

> **Old PCs.** The SuperFox check costs one extra decode every 30 seconds. For this reason it is on by default only on PCs with at least 4 logical processors (for example 4 cores, or 2 cores with Hyper-Threading); with fewer it is off. On a PC with 2 cores switch it on only if you are expecting a SuperFox.

## Common mistakes in QSOs

- **TX does not start after the double-click.** Look at the status bar: if it says «Tx not started», you were past about 11 s (FT8) or 1.8 s (FT4); it starts in the next period. Since 1.13, after a double-click that came too late, **Enable Tx** shows «TX in … s»: the call is already booked, and a second double-click on the same line changes nothing. If it says nothing, check **Double-click on call sets Tx enable**.
- **The Tx1/Tx2 items of the right-click menu are grey.** Read the tooltip: nonstandard callsign, Fox/Hound, contest or Multi Answer on.
- **The QSO is not in the log.** If you sent 73 (not RR73) with **Prompt me to log QSO** and **Log automatically** off, the QSO is not logged: press **Log QSO**.
- **A second QSO with the same station is not logged.** This is the 10-minute protection: use **Log QSO**.
- **The auto-sequence switched to another station.** This is the W2 rule: look at the `W2` lines in the detailed log. If you do not want it, switch it off in the Multi Answer options.

## Tips for old PCs

- On slow PCs decoding finishes later. Double-click as soon as the line appears: in FT8 TX starts at once, but past about 5 s that round will hardly be decoded and the next one counts.
- The late phase is skipped by itself when the PC has no free time: you do not need to switch it off by hand.
- Keep the **Tx watchdog** on: with a PC that freezes it is your safety net.

# Multi Answer

## What it is for and when to use it

**Multi Answer** (the «Multi Answer Auto Seq» protocol of MSHV, by LZ2HV) is for when **many stations answer your CQ**: for example when you activate a rare locator or run a small pile-up. Instead of answering one and losing the others, NBMODES puts them **in a queue** and works them one after the other, **without CQ in between**.

There are two ways of working:

- **one slot (in line)**: one QSO at a time; when one is over, it answers the first in the queue. It works in FT8, in FT4 and in Q65 Pile-up;
- **several simultaneous slots** (**FT8** and, from 1.19.0, **FT4** with its own option): up to 5 QSOs in the same period, each on its own audio frequency, like the WSJT-X Fox. The idea is the same as **Hristo, LZ2HV**'s in MSHV.
  If you bring the slots down to one with QSOs still open (from 1.19.0), whoever has already confirmed gets the RR73 first, one per transmission; the others go back to the queue.

Use it when you call CQ. To call stations yourself (W&P) use **Hunt W&P+** instead: the two functions cannot be on together.

## Where to find it

- **☰ › Automation › Multi Answer**: switches it on and off. From 1.19.0 NBMODES **always starts with Multi Answer off**, also after an update or a change of configuration: you switch it on. Its options are still saved, and changing the view leaves it as it is.
- **☰ › Automation › Multi Answer options…**: the options.
- The same items are also in **☰ › Accessories › FT8/FT4**. In the compact view there is also a **Multi Answer** tab with its own switch.
- **With Fox or SuperFox the Multi Answer switches off by itself** (since 1.11.0) and cannot be switched on again: the message says «Multi Answer does not work with Fox or SuperFox: it comes back on with normal FT8.». Going back to normal FT8 or to Hound it comes back on, with Enable Tx off.
- In the normal view, with Multi Answer on, the **Queues and lists** box shows the status, the slots and the queue, with the **⚙** button (Multi Answer options).

## Switching it on and starting, step by step

Example: you are **IK0NHT** on 20 m FT8 and you want to work whoever answers you.

1. Open **☰ › Automation › Multi Answer options…** and check **TX slots at most** (1 by default). To begin with, leave it at 1.
2. Switch on **☰ › Automation › Multi Answer**. If Hunt W&P+ was on, it switches off.
3. Select **Tx6** (CQ) and press **Enable Tx**.
4. Stations that answer you enter the queue. At the end of every decode, Multi Answer answers the first in the queue.
5. When a QSO is over (RR73 on air), it moves to the next one. If the queue is empty it goes back to CQ **with TX on**: the box says so («Queue empty: CQ follows after the RR73 (Halt to stop)»).
6. To stop, press **Halt Tx** or switch Multi Answer off from the menu.

## What you see on the screen

**The status line** (Queues and lists box), for example:

- with one slot: «**Multi Answer active** · in queue **3** · QSOs in this session 12 · 1 slot (LZ2HV limits, FT8 Activity or 1 chosen)»;
- with several slots: «**Multi Answer active** · 2 slots of 3 in use · in queue **4** · QSOs in this session 27 · power per slot -6.0 dB».

**The list**: at the top the station in QSO (▶), below it the queue. Each queue row has position, callsign, dB, Hz, km and the novelty (`new DXCC`, `new DXCC on the band`, `new grid`, `not confirmed on LoTW`). Example with one slot:

```
▶ IZ7NLJ  slot 1 · try 2/4
 1 K1ABC      -11 1210  7000 km
 2 W9XYZ      -15  640  7900 km new DXCC on the band
 3 G4ABC       -3 1830  1400 km
```

(the km are only indicative). With several slots each slot has its own row: `▶ slot 1 K1ABC      report · try 1/4`, `▶ slot 2 W9XYZ      RR73 · try 1/4`.

**The marks on the waterfall**: each slot has a mark with the color of the QSO step:

| Color | Meaning |
|---|---|
| blue | sending the report |
| green | sending RR73/73 |
| orange | no answer, second try or later |
| grey | waiting one period |
| dashed grey | station in the queue (the first 6) |

Hovering the mouse over a mark shows the step, the tries and the last message sent.

## The queue: who enters and in what order

**Who enters.** Stations that call you with a locator or a report enter the queue. These do **not** enter:

- stations already worked with you on the band, if **Skip who is already worked on the band** is on (on by default);
- stations sending RR73, 73 or RRR (they are closing a QSO);
- a callsign still unknown `<...>`; it enters when the real callsign arrives;
- stations you removed yourself (Ctrl+click, «Remove from the queue», «Close the slot of …»): while Multi Answer stays on they do not come back in, even if they call you again. A double-click of yours on them lets them in again.

With Multi Answer on, uncertain decodes are also accepted, if they are addressed exactly to your callsign.

A station that has not called you for **16 periods** (4 minutes in FT8, at most 30 minutes) leaves the queue.

**In what order.** The queue is divided into four groups, always in this order:

1. stations you promoted with **«Answer now»**;
2. stations **half-way through a QSO** (they have already sent you R+report or RRR: they only need your RR73);
3. the stations **you clicked**;
4. all the others, according to **Queue order** in the options.

The three choices of **Queue order**:

| Choice | Who goes first |
|---|---|
| **new ones, then the farthest** (default) | new DXCC, then new DXCC on the band, then new grid; on a tie the farthest |
| **the strongest** | the highest signal (novelties do not count) |
| **order of arrival** | the station that has been calling longest |

Other pushes, all inside the same group:

- **DXCC not confirmed on LoTW first** (off by default): a DXCC never confirmed moves ahead. Confirmations are read from the log or from the LoTW report; if the log has none, nothing changes.
- **Same score: first the path most open now** (on): only a tie-breaker, from UTC time, band, distance and day/night at both ends. Not with «order of arrival».
- **In the queue, a small bonus to who is getting stronger and a malus to who is fading** (on): from the last 4 passes, +3 dB or more is rising, −3 dB or less is fading. Not with «order of arrival».

### Queue example

You call CQ with one slot. In this period you are called by:

| Station | Message received | Novelty |
|---|---|---|
| G4ABC | `IK0NHT G4ABC IO91` | none |
| W9XYZ | `IK0NHT W9XYZ EN37` | new DXCC on the band |
| K1ABC | `IK0NHT K1ABC R-11` | QSO half done (you had already started it) |
| IZ7NLJ | `IK0NHT IZ7NLJ JN81` | none, but you use «Answer now» |

With «new ones, then the farthest» the order is:

1. **IZ7NLJ** (answer now);
2. **K1ABC** (half-way through the QSO: gets his RR73 at once);
3. **W9XYZ** (new DXCC on the band);
4. **G4ABC**.

## Commands on the queue and on the slots

| Where | Action | Effect |
|---|---|---|
| Band Activity | double-click on a line | the station is called at once, or goes into the queue if a QSO has already started; if it was not calling you (for example a CQ), the QSO starts from **Tx1**, or from the report if Tx1 is skipped |
| Band Activity, with TX stopped | double-click | works as **Enable Tx** and resets the watchdog |
| Multi Answer list / queue of the compact view | double-click on a queue row | **answer now** |
| list / queue | **Ctrl+click** | removes it from the queue |
| mark or queue row | right-click | **Answer … now**, **Remove from the queue** |
| mark or slot row | right-click | **Close the slot of …**, **Repeat (tries start again)**, **Back to the queue** |

With one slot, «Answer now» answers that station at once. With several slots the station goes **to the top of the queue** and takes the first free slot.

**When you click** (since 1.13). With TX off the first transmission goes to the clicked station, never to a CQ. If Multi Answer is calling a station that has never answered, it moves to the clicked one at once; the other goes back into the queue if it was calling you. With several slots, all busy, the slot of a station that has never answered is freed. A QSO already started is finished first. The clicked station follows **Repeats without answer** in *Settings › General* (0 = never): after those TX stops, or goes back to CQ with **then CQ** on. If another clicked station or a half-finished QSO is waiting, it is served first; stations that are just calling stay in the queue. In Q65, in contests and with *Auto Seq* off the tries of Multi Answer still apply.

**Who never answers** (since 1.11.0). A station taken from the queue that never answers is left after **3 calls**; one that has already answered follows **Tries per slot before leaving it**. If it calls again, it goes back into the queue.

With Multi Answer the double-click also queues stations you have already worked: the «Skip who is already worked» rule applies only to stations that call you by themselves.

**Tries.** **Tries per slot before leaving it** (4 by default, from 1 to 20): after that many transmissions without an answer the station is left and not taken up again for 10 minutes. If it answers again, though, it is taken up again.

**QSOs started by hand.** If a QSO was started by the normal auto-sequence and the DX has already answered you, Multi Answer takes it over and counts it.

## One slot or several slots

**One slot (in line).** This is the safest way: all the power goes to one station. After the RR73 Multi Answer waits for the end of the period, then answers the next one.

**Several simultaneous slots**. In FT4 (from 1.19.0) the option **Several TX slots in FT4 too** is needed as well, off by default: same limits, signals **100 Hz** apart and no SMSG. With **TX slots at most** from 2 to 5:

- each message goes on its own audio frequency, **60 Hz** above the previous one (the first on your Tx frequency, the second at +60 Hz and so on); with SMSG two slots fit in a single message;
- the signals are summed into a single waveform, like the Fox: **the power is shared** among the slots. The status line shows it: 2 slots −6.0 dB per slot, 3 slots −9.5 dB, 4 slots −12.0 dB, 5 slots −14.0 dB;
- with **Compound message SMSG (RR73 + report, like the Fox)** (on by default) two stations are answered in a single message: `K1ABC RR73; W9XYZ <IK0NHT> -10`. SMSG carries only standard callsigns and even reports; a nonstandard callsign goes on its own;
- with **CQ in a free slot (like MSHV)** (off by default), if there are fewer QSOs than slots, a free slot calls CQ;
- **the last message** is `RR73` (Tx4) to a station that sends you `R-12` and waits for your confirmation, and `73` (Tx5) to one that has already closed with `RR73` or `73` (since 1.18). The 73 goes on its own, never inside an SMSG, which can only carry the RR73;
- **the QSO is logged when its RR73 (or the 73) goes out**, as with the Fox. The **Log QSO** window opens, unless **Log automatically** is on with **Contesting only** off (*Settings › Reporting*).

### Example with three slots

You are in FT8, away from the standard frequencies (or with the unlock), with 3 slots and SMSG on, Tx frequency 1200 Hz. The three slots are taken by K1ABC, W9XYZ and G4ABC; thanks to SMSG two messages are enough, and you transmit them together in the same period (each message goes 60 Hz above the previous one):

| Message | Audio | Text |
|---|---|---|
| 1 | 1200 Hz | `K1ABC RR73; W9XYZ <IK0NHT> -10` (closes K1ABC and gives the report to W9XYZ) |
| 2 | 1260 Hz | `G4ABC IK0NHT -07` |

K1ABC is already in the log. In the next period, if W9XYZ sends `R-12`, he gets his RR73 and the first in the queue takes the free slot.

## The options

**Accessories › FT8/FT4 › Multi Answer options…** (or ⚙ in the Queues and lists box):

| Option | Default | What it does |
|---|---|---|
| **TX slots at most** (1-5) | 1 | how many QSOs at once; more than 1 only in FT8 and within the limits below |
| **Compound message SMSG (RR73 + report, like the Fox)** | on | RR73 to one station and report to another in the same message |
| **CQ in a free slot (like MSHV)** | off | a free slot calls CQ |
| **Protocol** (standard / non-standard) | standard | in 1.10.0 this choice does not change the behavior |
| **Queue order** | new ones, then the farthest | see above |
| **Same score: first the path most open now** | on | tie-breaker |
| **In the queue, a small bonus to who is getting stronger…** | on | SNR trend |
| **Tries per slot before leaving it** (1-20) | 4 | transmissions without an answer before moving on |
| **Skip who is already worked on the band** | on | stations already worked do not enter the queue by themselves |
| **DXCC not confirmed on LoTW first** | off | push in the queue, never an extra TX |
| **Unlock the TX slots (MSHV-IC8TEM)** | off | removes the LZ2HV limits |
| **Auto-sequence follows who answers after I changed call (like JTDX)** | on | the W2 rule |
| **Log Multi Answer QSOs automatically, without the Log QSO window** | off | each QSO goes into the log when it ends (RR73/73), even with «Prompt me to log QSO» on; the Log QSO button pressed by you still opens the window |
| **Multi Answer log** (together with the main log / separate ADIF file) | together | see below |

**Log together or separate.** *Together*: Multi Answer QSOs go into the main log, UDP and the online logs like the
others. *Separate*: they go only into an ADIF file of their own, one per Multi Answer session (from switching it on to
switching it off), in the **MultiAnswer** folder next to the log (for example `multianswer_20261222_192715Z.adi`, UTC time
of the first QSO). This applies to FT8, FT4 and Q65 Pile-up, where Multi Answer works: in the other modes, even if it stays
on, QSOs go into the main log. The separate ones do not go into the main log, nor to UDP, N1MM, Club Log, QRZ, Cloudlog or eQSL; they still count
as worked, also after a restart and for the «worked today» choices. The FT8 Activity ADIF extract includes them. When you
switch Multi Answer off (or close the program with Multi Answer on) a window
tells how many QSOs there are and where the file is, with an **Open folder** button: import it into your logging
program when you want. If the file cannot be written, the QSO goes into the main log (it is not lost). When you close
NBMODES the window comes last, with transmission and radio already stopped. If NBMODES is closed by another program, an
update, a configuration change or Windows shutting down, no window holds it back: it tells you at the next start.

## Limits and unlock

Without the unlock the LZ2HV limits apply and there is **1 slot** only:

- from **50 MHz up** (VHF and above);
- **within 4 kHz of a frequency in the list** (*Settings › Frequencies*), that is in the commonly used HF sub-bands;
- in **FT4** with its option off, and always in **Q65 Pile-up**;
- with **FT8 Activity** on (no SMSG either).

The **Unlock the TX slots (MSHV-IC8TEM)** box removes the first two limits. It does **not** remove those of FT4, Q65 and FT8 Activity. Use it with judgement: in crowded sub-bands several signals at once disturb other stations.

## Late phase and Multi Answer

- If the late phase finds a station calling you **within 3 s** from the start of the period (3.5 s if the CQ is already on air; FT4: about 1.5 s), and the queue is empty, you answer it **in the same period**. In the log: `MULTI ANSWER K1ABC trovato a 2.2 s dall'inizio del periodo, coda vuota: gli rispondo in questo periodo` (found 2.2 s into the period, queue empty: I answer him in this period).
- An answer for a slot found late (for example an R-04) moves the slot to RR73 in the next period; with several slots, if there is still time, the RR73 goes at once into the waveform on air (as long as it can still be decoded: in FT8 about 4-5 s from the start of the period, never with an SMSG for that station).
- Slow decodes of periods already past **always go to the queue** for the next period, without changing the slots.

## When Multi Answer stops

Multi Answer never turns TX on again after **Halt Tx**, the **watchdog** or an **error**. The box writes it in red: «TX stopped (Halt, watchdog or error): press Enable TX to restart from CQ». With several slots, the slots in progress are left and it starts again from CQ.

**Since 1.18.0 (item 843, IZ0BTV)** Multi Answer goes back to CQ by itself in three cases where TX stayed off for no reason:

- the other station starts a QSO with someone else on your frequency;
- you send two RR73 in a row to different stations (the second QSO did not even reach the log);
- the other station repeats the report after your RR73, with **Skip who is already worked on the band** off.

If TX goes off anyway, the detailed log says why, in the line `MULTI ANSWER TX SPENTA, causa: …`: Halt Tx, maximum time, receive audio stopped, error.

To start again press **Enable Tx**, or double-click a station: this counts as presence at the radio and resets the watchdog.

If you change band or frequency (more than 10 kHz) after a QSO, TX does not restart by itself with CQ on the new frequency.

If you change the band with the **radio's knob** (the radio stays more than a second and a half on another band), Multi Answer and Hunt W&P+ stop by themselves and the queues of the old band are emptied; the status bar says so. A different frequency in the same band stops nothing.

If you change **sub-profile** (callsign), queue and slots are cleared: this way you do not answer with the new callsign stations that were calling the old one.

Every choice is in the detailed log, in the `MULTI ANSWER` lines (queued, answering, leaving, logging, back to CQ).

## Common mistakes

- **I set 3 slots but it uses 1.** Check the status line: «1 slot (LZ2HV limits, FT8 Activity or 1 chosen)». You are in FT4, above 50 MHz, near a frequency in the list or with FT8 Activity on.
- **A station does not enter the queue.** It is already worked on the band, or you removed it earlier. Double-click its line to queue it by hand.
- **The double-click does not start the QSO.** A QSO with another station has already started: the clicked one waits until it ends. To avoid waiting use «Answer now».
- **After Halt Tx it does not start again.** This is intended: press **Enable Tx**.
- **With several slots a Log QSO window opens for every QSO.** Switch on **Log automatically** and switch off **Contesting only**.
- **With several slots weak stations do not hear you.** The power is shared: go back to 1 or 2 slots.

## Tips for old PCs

- On slow PCs the decode of the period finishes late. Multi Answer counts a try only when the period of the answer has really been decoded, and leaves a slot only at the last pass: you do not lose stations because of the PC.
- With 2 cores start with **1 slot**: it is the easiest way to follow and it sends all the power to one station.
- The late phase is skipped by itself if the PC has no time: in that case there is no answer «in the same period», but the queue works just the same.

# Hunt W&P+

> All of Wait and Pounce (W&P button, «CQ:», call lock, Wanted and Hunt W&P+, with the full table of options) is in the **[Wait and Pounce manual](manual_wp-en.html)**. Here is a summary to get started.

## What it is for

**Hunt W&P+** (ideas from WSJT-Z and its forks, by SQ9FVE and contributors, and from F5UKW, rewritten for NBMODES) is W&P «always on». By itself it:

- chooses whom to call among the stations calling CQ;
- calls it and carries the QSO forward;
- answers stations calling you;
- calls CQ when there is nobody to call;
- counts the QSOs and stops at the limits you have chosen.

It works only in **FT8 and FT4**. It is useful for hunting new DXCCs, grids or bands while you are at the radio.

## Switching it on, step by step

1. Press **⚙** next to the **Hunt W&P+** button (or *☰ › Automation › Hunt W&P+ options…*) and choose the criteria. By default it calls **new DXCCs** and **new grids or bands**, with a minimum SNR of −18 dB. From 1.17.0 (asked for by Davide, IZ8ESX) you can also choose **US states** and **grids**, never worked or new on the band, and write a list (`WY, ND` or `JN63, KM71`) to hunt only those; the details are in the W&P manual.
2. Switch on **Hunt W&P+**: button in the normal view next to **W&P** (green dot = on), *☰ › Automation › Hunt W&P+* in every view, **Wanted** box in the JTDX view. If Multi Answer was on, it switches off.
3. A status line shows the target, the criterion, the QSOs of the session, Auto CQ and listening.
4. To put a station ahead of all the others: **Ctrl+double-click** its line (priority queue, «▶ n» at the end of the line). In the ⚙ window a click on the callsign removes it.

## An example

You are IK0NHT on 15 m FT8 and you have left the default criteria. In the same period W9XYZ (new DXCC, −14 dB) and G4ABC (already worked on 15 m, −2 dB) call CQ:

1. the Hunt chooses **W9XYZ** (new DXCC), calls him and makes the QSO;
2. G4ABC is not called: he brings nothing new;
3. if nobody calls CQ, with **Auto CQ** it calls CQ by itself (10 times by default, then it turns TX off);
4. if K1ABC answers your CQ, he comes right after the priority queue.

## The fixed rules

- Never the same station twice on the band (except «answer everyone» for stations calling you).
- **Pounce**: it stays on the target for up to 8 calls without an answer (3 if switched off), then moves on and does not call it again for 10 minutes.
- First the stations that receive you on PSK Reporter (📶), if the option is on.
- It never turns on again a TX stopped by Halt Tx, the watchdog or an error.
- If you are calling a station you chose yourself, it does not step in.
- It skips directed CQs that are not for you.
- **Hunt and Multi Answer cannot be on together**: switching one on switches the other off. **FT8 Activity** also switches the Hunt off.
- Every choice is in the detailed log (`CACCIA` lines).

## Common mistakes and old PCs

- **It does not call anybody.** With the default criteria it calls only stations that bring something new. To call the others too, switch on **Farthest first**.
- **It switched off by itself.** You reached **QSOs per session** (20 by default) or you did not touch anything for 10 minutes (**Stop if the operator touches nothing for**).
- **On slow PCs** the Hunt works at the end of the decode: if the decode arrives later than 4.5 s into the period (FT8), the call goes out in the next period. Keep the **Tx watchdog** and the inactivity stop on: if the PC freezes, TX does not stay on.

# Wednesday FT8 Activity

## What it is for

**FT8 Activity** is the Wednesday VHF/UHF activity evening of **ft8activity.it** (FT8/FT4 on 144 and 432 MHz, free mode on 1296 MHz). With a single command NBMODES gets ready for the evening:

- it counts as «worked before» **only the QSOs since the start of the evening**: stations you worked last week are «new» again. **The log is not changed**;
- Multi Answer stays at **1 slot and without SMSG**;
- Hunt W&P+ switches off;
- it shows a **scoreboard** with QSOs, multipliers and score;
- at the end of the evening it offers you the **ADIF extract** to send.

## Where to find it

- **Accessories › FT8/FT4 › FT8 Activity**: switches it on and off.
- **Accessories › FT8/FT4 › FT8 Activity options…**: day, time and automatic end.

## First time: day and time

1. Open **FT8 Activity options…**.
2. At the top there is the advice: «Recommended: Wednesday, 17:00–21:00 UTC (the FT8 Activity evening). Other days and times are allowed.»
3. Choose **Day**, **Start (UTC)** and **End (UTC)**. The defaults are Wednesday, 17:00 and 21:00. The **Recommended: Wednesday 17:00–21:00 UTC** button puts these values back. Times are **always in UTC**, not in your local time.
4. If you want it to switch off by itself at the end of the evening, tick **Stop FT8 Activity by itself at the end time** (off by default).
5. Press **OK**.

## The evening, step by step

1. A few minutes before the start switch on **Accessories › FT8/FT4 › FT8 Activity**.
2. The window «Start of the evening (UTC): earlier QSOs do not count as worked before. The log is not changed.» opens. Check date and time (for example `17:00 UTC`) and press **OK**. With **Cancel** FT8 Activity stays off.
3. NBMODES checks **CALL3.TXT** and starts the updates: LoTW user list, CALL3.TXT (with its own summary when it finishes) and the missing locators from G7VRD. A summary says what was started, beginning with «Worked before since … UTC».
4. In the normal view, in the right-hand column, the **FT8 Activity** tab (scoreboard) appears.
5. Work as usual: CQ, W&P or Multi Answer with one slot.
6. At the end time the summary arrives (see «End of the evening»).

> **Old PCs.** The updates at switch-on (LoTW, CALL3.TXT, G7VRD) download data and use CPU and disk. Switch FT8 Activity on **10-15 minutes before** 17:00 UTC, so that they finish before the first QSOs. The updates start only when you switch it on yourself from the menu, not when it switches on again by itself.

## The scoreboard

The **FT8 Activity** tab shows:

- **QSO n · Mult n · Score n**: one point per QSO; the score is QSOs × multipliers;
- **Multipliers: …**: the 4-character grids worked (for example `JN61 JN81 JN70`). A QSO without a valid locator counts as a QSO but not as a multiplier;
- **Reset**: clears QSOs and multipliers;
- **Show all stations**: turns off the «Only LoTW stations», «Filters» and «Hide worked before» filters, so every station shows and counts.

Example: 18 QSOs in 7 different grids give «QSO 18 · Mult 7 · Score 126».

## The QSO locator

With FT8 Activity on, the locator that goes into the log comes from **comparing the sources**, in this order:

1. the decodes;
2. the ON4KST chat (if you are connected);
3. PSK Reporter;
4. the DM4X cluster.

The highest source that knows the locator wins. A lower source can only refine it to 6 characters within the same grid square (for example from `JN81` to `JN81AB`). The comparison is in the detailed log, `FT8 Activity, locatore` lines.

## End of the evening and ADIF extract

At the end time (within 6 hours of the end, once per evening) «FT8 Activity ended» appears with the summary, for example «FT8 Activity ended (17:00–21:00 UTC). Session: QSO 18 · Mult 7 · Score 126.», and the question **«Do you want the ADIF extract of the log to send?»**.

1. Answer **Yes**.
2. Choose where to save it. The proposed name is `FT8Activity_<date>_<callsign>.adi`, for example `FT8Activity_2026-12-16_IK0NHT.adi`, in the Documents folder (the next time it proposes the last folder used).
3. The file opens by itself: check it and send it.

The extract contains the QSOs of the ADIF log made during the time of the evening, including those of Multi Answer with the separate log (**MultiAnswer** folder); a QSO present in both appears only once. If there are none, «There are no QSOs of the FT8 Activity evening in the log.» appears.

If you close the program with FT8 Activity on, the same question is a checkbox in the closing window («Do you want the ADIF extract of the log to send (FT8 Activity)?»).

With **Stop FT8 Activity by itself at the end time** FT8 Activity switches off for that evening: the usual «worked before» comes back and Multi Answer gets all its slots back.

## Automatic switch-on

If you leave FT8 Activity on, NBMODES manages it by itself:

- on the chosen day it switches on again by itself; «worked before» starts from the start of the evening set in the Options, without asking;
- if at start-up it is on but it is **not** the chosen day, it switches off for that day with the notice «FT8 Activity is a Wednesday event» and comes back by itself the next time. The text names Wednesday even if you chose another day.

If you switch it off yourself from the menu, it stays off.

## Common mistakes

- **Stations I worked last week show as worked before.** FT8 Activity is not on, or the start time is wrong: switch it off and on again from the menu and correct the time (in UTC).
- **Multi Answer uses only one slot.** With FT8 Activity on this is intended.
- **The scoreboard does not count all the QSOs.** It counts only QSOs logged with FT8 Activity on; **Reset** clears it.
- **I cannot see some stations.** Press **Show all stations** on the scoreboard.
- **The extract is empty.** Check day and time in the Options: the extract takes only the QSOs in that UTC time span.

# Meteor scatter

Meteor scatter (MS) uses meteor trails as mirrors: the signal arrives in short bursts, the **pings**, from a few milliseconds to a few seconds long. In NBMODES the radio always stays in **MSK144**; the other MS modes (FSK441, JTMS, ISCAT, JT6M, MSKMS) are «MS display modes» and use the MSHV decoders and generators inside NBMODES.

## MSK144

### What it is for and when to use it

MSK144 is the most used MS mode on 6 m and 2 m. Use it for skeds and random QSOs on the MS frequencies (for example 144.360 on 2 m) and for the KST chat.

### Where it is and how to start

1. Choose **MSK144** from the mode pills or from **Decode › Mode ▸ MSK144**.
2. The **MS display** opens by itself (instead of the WSJT-X Fast Graph). If you closed it: **View › Meteor scatter display**.
3. The **T/R** box sets itself according to the band: **30 s on 2 m**, **15 s on 6 m and 4 m**, 30 s on the other bands. If you change it, NBMODES remembers your value for that band.
4. **F Tol** always starts again from **500 Hz** (the maximum) every time you enter MSK144. If the PC cannot keep up, since 1.19.0 a notice suggests going down to 100 Hz: the decoder works much less, but misses the stations further off frequency. NBMODES never changes F Tol by itself.
5. The **Sh** box (short messages) is off by default.
6. Every time you move to an MS mode from a non-MS mode the warning **«Meteor scatter modes: AGC off»** appears (see below), until you tick «Don't show again» or choose to turn it off via CAT.

### The radio's AGC must be off

The AGC compresses the pings and raises the noise. The warning offers three ways:

- turn it off on the radio (Icom: hold AGC and choose OFF);
- press **«Turn AGC off via CAT (also next times)»**: NBMODES sends the command via Hamlib (IC-7300, IC-9700, IC-7610 and the other radios that accept it) and does it again by itself every time you enter an MS mode. It is the **AGC off via CAT in MS modes** box in *Settings › Radio*, **CAT Control** box: untick it to stop. The IC-7610 switches it off by setting the time constant to zero: AGC stays off afterwards too, until you hold **AGC** on the radio and set it again. With «native CAT» and «Icom LAN» the command does not exist: switch it off on the radio;
- tick **«Don't show again»** if you handle it yourself.

Then adjust **Vol RX** (or the radio volume) until the noise sits on the **0 dB of the level bar**.

### Which decoder: Decode › MSK144 decoders menu

| Entry | What it does |
|---|---|
| **Automatic (WSJT-X + MSHV)** | the default: always runs both decoders, on slow PCs too |
| **WSJT-X + MSHV (double decode)** | the same, chosen by hand |
| **WSJT-X only** | only the WSJT-X decoder |
| **MSHV only** | only the MSHV decoder (the WSJT-X real-time decoder does not run) |
| **Sum frames within a ping** | on by default: the decoders also try the sum of 2-7 repeated frames of the same ping; it never averages across different pings or periods |

With two decoders every line in Band Activity carries a mark next to the LoTW dot: **(W)** = found by WSJT-X, **(M)** = by MSHV, **(WM)** = by both (one line only, not two). MSHV dB values are converted to the WSJT-X scale, so the numbers can be compared.

**Moving phase** (since 1.18.0): within a ping the phase of the signal can drift while the frame arrives, for example when the
frequency shifts, and then the WSJT-X decoder cannot read it. When it has found nothing in a stretch, NBMODES tries the same
frames again, letting the phase move slowly. It is always on and only adds: the lines you had before stay the same, and the
extra ones carry the same **(W)** mark and appear a second and a half later, only if no other decoder has read that ping. It helps with pings close to the threshold; nothing changes on strong ones. In real
time it does not run with the **Fast** depth or with **MSHV only**, and it stops by itself if the PC cannot keep up: in these
cases it remains in the reading of the ping, automatic or by click.

**Help from the two known callsigns** (since 1.19): once you have chosen a DX station, NBMODES knows which messages it can send
you: the call, the reports, RRR, RR73 and 73. If a stretch of ping cannot be read, it is compared with those messages and shown
only if one is very similar and clearly ahead of the others. The line carries the **a2** tag, as in the other modes. It does not
work with compound callsigns.

**Signal under another one** (since 1.19): when two stations arrive in the same ping, the decoder reads the stronger one.
NBMODES now removes it from the audio and looks for the one left underneath. It is always on and only adds: the line you had
before stays the same, and the extra one appears a second and a half later.

> **Old PCs**: if the decodes arrive late, try **MSHV only** or **WSJT-X only**: one decoder alone does less work.

### Receiving in one period only

In crowded areas a strong nearby station can cover everything. Next to the **«Tx even/1st»** box (in the bar of the other views, next to the TX seconds button) there is a drop-down, visible only in MSK144 and FSK441:

- **RX: both periods** (the default);
- **RX: 1st (odd) only**;
- **RX: 2nd (even) only**.

It applies to MSK144 and FSK441 and is saved for each mode. When it is active the control turns amber. In the excluded period nothing is decoded (real time, automatic pings, MSHV end of period) and nothing goes to Band Activity, ALL.TXT or PSK Reporter. The MS display shows that period veiled in grey with **«RX excluded»**: a **click** on the display decodes it anyway. With **Enable Tx** on the choice does not apply: the sequence decides, and the other station's period is always received. In the verbose log you find «RX periodo escluso … saltato».

**Example**: IK0NHT lives near a station that always transmits in the 2nd period. He chooses «RX: 1st (odd) only» and keeps listening cleanly; when he calls someone with Enable Tx the sequence takes control again.

### Saving the audio of the pings

With **File › Save ▸ Save decoded**, in MSK144 NBMODES does not save the whole period but a **short WAV for each decoded ping**: 1 s before and 4 s after the decode (5 s in all; near the edge of the period the window shifts to stay 5 s long). Two lines from the same ping end up in one file. **Save all** still saves the whole period. The file names use the corrected NBMODES clock.

### Cleaning the signal: ZAP and NB2

In the MS display there are two boxes, off by default, that work before the MSK144 decoder:

- **ZAP carriers**: finds the steady carriers (birdies, spurs) from the average spectrum and removes them with narrow notches;
- **NB2 (spares the pings)**: blanks only short impulses (up to about 8 ms) well above the noise; a rise as long as a ping is not touched.

Turn them on if you see steady vertical lines on the waterfall (ZAP) or crackles from motors and thermostats (NB2).

Since 1.19.0 **ZAP and NB2 also in FSK441** (receive options, *Signal cleaning*; off by default) uses the same two filters also before the FSK441 decoders, at the end of the period and when you click a ping. It does nothing by itself: at least one of the two must be on.

**Where they come from.** ZAP follows the ZAP of the old **WSJT** by **Joe Taylor, K1JT**, and the WSJT Development Group (idea only); NB2 follows the NB2 noise blanker of WDSP by **Warren Pratt, NR0V**. The code is written for NBMODES. See «Code provenance: who did what».

### Strong pings in another mode

**Decode › Meteor scatter: try strong unread pings in the other modes** (since 1.19.0, off by default): a strong ping that no decoder has read may come from a station using another mode. NBMODES tries it again in MSK144, FSK441, JTMS, ISCAT and JT6M, at most three pings per period, when the main decoder is idle. The line appears with the name of its mode, one period later, only if it has two callsigns (or CQ and one). It does not change your mode and does not move the sequence.

### Line for empty periods

**Decode › Meteor scatter: line for periods without decodes**: on by default, it puts a dashed «no decodes» line in Band Activity for every receive period without lines, as MSHV does. It does not apply in TX periods or in excluded periods.

### Suspicious lines

In the text MS modes (FSK441, JTMS, ISCAT, JT6M) a line with fewer than two callsigns is often noise: it comes out grey with the **⚠** mark. Hover the mouse over the mark to read why. The line is not removed: check it before answering.

In **FSK441**, since 1.19.0, a line with **nothing recognisable** (no callsign, report, locator, CQ, RRR or 73, and no piece of your callsign or of the DX callsign) is always grey with the **?** mark, also in the ★ lines. It is never removed: a weak ping can carry a piece that only you can read.

### Back to the CQ frequency

**The «Tx CQ nnn» box.** The CQ frequency next to it can be typed only with «Tx CQ» on (since 1.11.0; before, it became
active again at every mode change). With a **compound callsign** outside the short list «Tx CQ» is grey, and since
1.11.0 it becomes so at once: also when you close the Settings or change sub-profile, not only on a mode change.

Next to the **«Tx CQ nnn»** box (visible in MSK144 and in the VHF modes) there is the **«Back to CQ»** button. When the TX of a CQ starts (the first TX on that dial), NBMODES notes dial, audio frequencies, mode and band. After a sked or a QSY, one click on the button takes you back there. It never transmits and changes neither band nor mode. It is off if no CQ is stored, during TX/Tune/PTT, with Enable Tx on, if you are on another band or in another mode than the CQ (change them first), or if you are already on the CQ spot. The tooltip shows frequency, mode and audio of the CQ.

**Example**: you call CQ on 144.360; in the KST chat IZ7NLJ proposes a sked on 144.325. You make the QSO, then one click on «Back to CQ» and you are back on 144.360 with the same audio.

### Common mistakes

- **AGC on**: the pings get squashed and you decode less. Turn it off.
- **Noise too high on the level bar**: with the noise above 0 dB the decoder works worse. Lower Vol RX.
- **«It no longer decodes anything in one period»**: check the RX drop-down: maybe it is on «1st only» or «2nd only».

## The MS display

### What it is for

It shows the whole period as a waterfall with the **white power curve**: you see the pings at a glance and can have them decoded with a click. It is the same for all MS modes, as in MSHV. The drawing comes from MSHV (LZ2HV).

### What it looks like

There are two ways to see it:

- **window of its own** (**☰ › View › Meteor scatter display**, or the **Open MS display** button): since 1.11.0 it opens small (about 820×570) and can be narrowed down to about 560×450 with text of the same size; the row of controls wraps, «Previous period» and «Main window» stay on the right; size and position are saved by themselves. At the top the title, the MS mode pills, **ZAP carriers**, **NB2 (spares the pings)**, **Auto (neural network)**, the **«Previous period»** button and the **«Main window»** button (it brings the main window back to the front). Below them the **«White line level»**, the two panels **«Whole period»** and **«Previous period»**, and at the bottom the session statistics;
- **inside the MSHV view** (View › Main window arrangement › MSHV view): the display is part of the window, with more controls (see the table below). Here the statistics are not shown.

The **second MS display** (the one of the second SDR channel) has **its own settings** (tone, contrast, white-line level, speed, start, width, 2D/1D, D1/D2, palette, Rx row, Real time, «Also MSK144»): the first time it copies those of the first one, then its choices no longer change the first one (since 1.11.0).

Above each panel there is the reminder: **left click: narrow window**, **right click: double window**. Red lines mark the decodes.

### Decoding a ping by hand

1. Look at the waterfall: a ping is a short blot with a peak in the white curve.
2. **Left-click** on the ping: narrow decode around that point.
3. If nothing comes out, **right-click**: wider decode.
4. You can also click on the **«Previous period»** panel: that period is decoded.

The click decode always uses maximum depth and runs in a thread of its own: the window does not freeze. If you click many times in a row only the last 3 clicks count, and no decode starts in the second before and after the period change. In MSK144 the clicked stretch also goes to MSHV, so the line can come out (M) or become (WM). If the click is still being worked on when the period ends, MSHV decodes the period first and then resumes the click.

### Automatic decoding

- **Real time** (MSHV view, on by default): in MSK144 every ping above the noise is decoded as soon as it ends, without waiting for the end of the period.
- **Auto (neural network)** in the window of its own, or **Decode all** in the MSHV view (they are the same switch, off by default): at the end of every period a small neural network (N1) finds the meteor and aircraft pings (not sparks or carriers) and decodes them by itself, as with a left click. All the neural networks together have a CPU cap of 5%.
- **One ping, one decode** (1.11.0): in MSK144 the ping that has just ended is not decoded a second time if the real-time decoding already has its line: no more double lines. Your click on the ping always decodes.

### Session statistics

Under the panels (window of its own) a line says for example: «Session: 12 periods with pings · 40 pings, 25 decoded (62%) · 30 lines · average 180 ms, longest 1400 ms · best +12 dB». It helps you understand whether the night is productive and whether your station hears well.

### MSHV view controls

| Control | Where | What it does |
|---|---|---|
| **Tone · Contrast** | right column | lighter or darker waterfall; how quickly weak signals turn yellow (drawing only) |
| **2D / 1D** and **D1 / D2** | right column | two panels one under the other, or a single one twice as tall (D1 = current period, D2 = previous) |
| Palette **Blue / Grey / Classic** | right column | display colours (drawing only) |
| **Rx** | right column | green line of the Rx audio frequency (centre of the F Tol window) |
| **Speed** (1-9) | row below | how often the display is redrawn; 1 = the slowest, less CPU |
| **Start** and **Width** | row below | lowest audio frequency and width shown |
| **Unread: N** | row below | the last 20 pings that no decoder has read, with their audio: choose one to read it again with the mode and the settings of now. The line appears in **Band Activity** and next to the ping in the menu; it never moves the sequence |
| **Save 1** / **Save 2** | row below | saves the current or the previous period as WAV in the Save folder |
| **White line level** and **0 dB** | row below | raises or lowers only the drawing of the white curve; the button brings it back to zero |
| **ZAP carriers**, **NB2 (spares the pings)** | row below | as above |
| mode box, **Decode all**, **Real time**, **TX:** | mode row | receive mode, automatic decodes, message being transmitted |

> **Old PCs**: lower **Speed** (for example to 3): the display is updated less often and the CPU gets a break. Keep **Auto (neural network)** off if the PC is already at its limit.

## FSK441, JTMS, ISCAT, JT6M and MSKMS

### What they are and where they come from

- **FSK441** (2001), **JT6M** (2003), **JTMS** and **ISCAT** (2010) are modes by K1JT, born in WSJT, without error correction: the text arrives letter by letter in the pings.
- **MSKMS** comes from MSHV: it is the first version of MSK144 with meteor scatter dB reports.
- In NBMODES receive and transmit use the **MSHV decoders and generators**, rewritten in C++ by Hrisimir Hristov LZ2HV.
- **FSK315** (FSK441 at 315 baud for 10 m) is inside the MSHV engine but has no pill: it cannot be chosen in the main window.

### How to choose the mode

1. Click the **MSKMS**, **FSK441**, **JTMS**, **ISCAT** or **JT6M** pill in the mode strip (or in the top row of the MS display, or in **Decode › Mode ▸**).
2. The radio stays in MSK144 (same frequencies and same settings); the mode box in the MS display shows the chosen mode. ISCAT is ISCAT-B.
3. The lines go to Band Activity and ALL.TXT with the name of the real mode; the period header carries it too.

### T/R period and frequency in FSK441

- FSK441 has its own period, separate from MSK144: **30 s on 2 m, 15 s on 6 m and 4 m**. You can choose 15 or 30 s; NBMODES remembers it per band.
- Moving from MSK144 to FSK441 with the radio near **144.360**, the dial goes by itself to **144.370** (FSK441 random frequency); going back to MSK144 it returns to 144.360. This does not happen during a sked or if you chose another frequency yourself.
- A CQ with a number, for example **«CQ 375 K1ABC»**, means that K1ABC listens for answers on 144.375: with a double-click on that line the radio goes there to answer; going back to the CQ (Tx6) you return to the previous frequency.

### FSK441 row controls (MS display, FSK441 only)

| Control | Default | What it does |
|---|---|---|
| **Threshold** (from -2 to +6 dB, or **Auto**) | -1 dB | minimum ping strength for decoding (MSHV uses +1 dB). Lower = more weak pings, but also more false lines. **Auto** (below -2 dB, since 1.19.0): stays at -1 dB with steady noise and goes up by itself, period by period, when the noise goes up and down and would fill the window with false lines |
| **Partial** | on | short pings too (up to 120 ms) show the piece of message they carry |
| **2nd decoder (N)** | on | second FSK441 decoder (see below) |
| **Sked** and minutes (5-240) | 60 min | during the sked the TX period (1st/2nd) stays the one chosen; when the minutes are over TX is disabled by itself |
| **No clicks** | on | discards wideband clicks shorter than about 25 ms without the 4 FSK441 tones |

For **JTMS, ISCAT and JT6M**, instead of the FSK441 row there is **S Limit** (in ISCAT it is called **Sync**): the minimum ping strength, saved separately for each mode.

The **Also MSK144** box (in FSK441, JTMS and ISCAT) also runs the WSJT-X MSK144 decoder on the same audio. Off = less CPU, only the chosen mode is decoded. In JT6M it never runs.

> **Old PCs**: leave **Also MSK144** off in FSK441, JTMS and ISCAT. On an old PC the background MSK144 decoder is the heaviest part.

### Second FSK441 decoder (N)

On by default since 1.18.0 (switched on once for those who update; if you turn it off, it stays off). You turn it on and off with the **2nd decoder (N)** box in the FSK441 row of the MS display, or in **Settings › Advanced › Miscellaneous › FSK441: 2nd decoder (N)** (they are the same setting).

- It works after MSHV on the same audio, looks for pings on the 4 tones only and discards wideband clicks.
- Lines that only it finds come out with **(N)** in the annotation column; lines MSHV already gave are not repeated.
- (N) lines are shown and go to the log. **They advance the auto-sequence only when they are whole**: the full message, from
  the DX of the QSO to you, with both callsigns right (for example `IC8TEM K1ABC 26 26`). A line that is cut, has a wrong
  callsign, has two different reports or comes too late is only shown. `RRR` and `73` alone carry no callsigns: from the (N)
  decoder they are not enough.
- CPU: about 20 ms per 30 s period on a recent PC, sometimes more on an old one.
- In the verbose log: «FSK441-N periodo …: righe MSHV x, righe N y (nuove z, doppioni w)».
- Ideas taken from wstools (G4KLX), FSK441-PLUS and M1GEO.

### Other special FSK441 lines

- **★ (sum of weak pings)**: when no single ping is enough, NBMODES adds up several weak pings, constrained by the QSO in progress. The line with the ★ mark is an estimate: it is shown and you can use it with a double-click, but it does not drive the auto-sequence. In ALL.TXT «[somma]» is written instead of the star. Idea from FSK441-PLUS by GW4WND.
- **Automatic report**: the FSK441 report (for example «26») is computed from the other station's pings (the longest and the strongest) and stays fixed for the whole QSO.
- **CW ID**: in FSK441 and JT6M the 73 message carries your callsign in CW in the last 5 s of the period.
- **PSK Reporter** (if sending to PSK Reporter is on): clean FSK441 lines (repeated callsign or whole message) go to PSK Reporter, at most one spot per callsign every 2 minutes. Your own callsign is never spotted. No spots in ISCAT.
- **Ping duration and type**: in FSK441 and JTMS the line in Band Activity also carries the duration and type of the ping, for example «240 ms short» or «1400 ms long» (long = 1 s or more).

### Macros as in MSHV

Since 1.11.0 the Tx1–Tx7 macros as in MSHV are in the **Tx Macros** tab of the Settings, above the usual free-text
phrases. **☰ › Tools › MS macros (as MSHV)…** and the **Macro** button of the MS display open that tab.

- **Distance unit** and **Macros by region** (Region 1, 2, 3 IARU): the same choices as in the General tab.
- **Macros option for JTMS, FSK441, ISCAT, JT6M**: **Report**, **Locator** or **RSQ and serial number** (a separate group
  for MSKMS).
- **Macros option for MSK144, FT8, FT4, Q65, JT65**, with **Activity type** (Standard, VHF contests, Field Day, Roundup,
  WW Digi, EME…): the same choice as in the Advanced tab.
- **Placeholders**: %M (my callsign), %T (his), %R (report), %G4 / %G6 (locator), %QRG (the 3 kHz digits where you
  listen, for example 370), %N (serial number), plus %O, %H, %SO, %SH as in MSHV.
- **Generate the messages** rebuilds the Tx lines at once; next to each line a mark says whether the message can be
  encoded.
- A line out of format has a **red border** and, when you turn on TX, NBMODES asks for confirmation.

The default macros give exactly the same messages as before: if you touch nothing, nothing changes. The special cases
stay with the program (nonstandard callsigns, MSK144 short messages, EME, Fox/Hound, Multi Answer). In the FSK441, JTMS,
ISCAT, JT6M and MSKMS modes the CQ with the frequency («CQ 370 …») is the **Tx7** macro, and the «Tx CQ» box is grey.

The auto-sequence follows the messages of these macros.

**Example**: IZ7NLJ works FSK441 in Region 1 with the «Report» type. He calls «CQ 370 IZ7NLJ»; K1ABC answers, NBMODES computes the report from his pings and prepares «K1ABC IZ7NLJ 26».

### Common mistakes

- **Lines full of random letters**: that is noise. Raise the **Threshold** (FSK441) or **S Limit**, or turn on **No clicks**.
- **«I don't hear MSK144 stations while I am in FSK441»**: turn on **Also MSK144**.
- **Wrong period after a band change**: check the T/R box; FSK441 keeps its own period per band.

## Hot spots

In MS modes, on lines with a locator, NBMODES adds the hot spot angles after distance and azimuth, for example **«HOT A 47° B 73°»**. They are the two points on either side of the path where the trails work best: point the antenna to the direct azimuth minus δ (A) or plus δ (B). δ comes from the AMS table: 13° up to 1000 km, 11° at 1250 km, 10° from 1500 km up (method by J. Richardson reported by DJ5HG, as in YA-MS and MSHV).

To see them, turn on at least one of **«Show distance in messages with grid»** and **«Show azimuth in messages with grid»** in **Settings › General**.

**Example**: from JN70 towards a station 1200 km away with a direct azimuth of 60°, the line shows about «HOT A 49° B 71°». Try one of the two sides first and watch the ping statistics. Since 1.11.0 the rotator can go to the HOT spot by itself:
see «Rotator on the HOT A/B spots (meteor scatter)» in the **VHF: tropo, aircraft, chat and rotator** chapter.

# JTTY: free keyboard typing as in RTTY (experimental)

> **JTTY is off by default** (since 1.12.0, like Q65 and JT65): it has not been tested on the air with NBMODES yet.
> The **JTTY** button (mode row, pills of the blue bar, Mode drop-down, Mode menu) is shown in grey with a padlock; a
> click opens a window that offers **Enable anyway (experimental)**. The unlock stays saved and can be removed or set
> again in **Settings › General › Modes not yet tested on the air**. On-air tests are welcome: write to
> ic8tem@gmail.com.

JTTY is a new mode by the WSJT Development Team (K1JT and others), released with WSJT-X 3.2.0-rc1 on 23 September
2026. It was in NBMODES from the first version, hidden; since 1.12.0 it is back at the request of IZ5MMT and I2SVA. It
works like RTTY: **there are no timed periods**, you transmit whenever you want and type from the keyboard. Each
transmission is made of «frames» of 1.9 seconds; when you are not transmitting NBMODES keeps listening.

**The signal.** Four smoothed tones (4-GFSK) at 31.25 baud, about 127 Hz wide, with error correction and a check (CRC):
it copies signals much weaker than 45.45 baud RTTY. One frame carries 5 characters of free text (about 30 words per
minute); CQ, callsigns and contest exchanges have compact forms (one frame for «CQ IC8TEM CQ», about 60 words per
minute).

**Frequencies.** The main meeting point is **14.090 MHz USB** (dial). The others, preliminary as in WSJT-X:
1.839 · 3.572 · 7.078 · 10.140 · 18.104 · 21.090 · 24.920 · 28.090 · 50.160 · 144.160 MHz. At the first start of 1.12.0
NBMODES also adds them once to the frequency list you have already saved. Rx and Tx audio around 1500 Hz.

**Receiving.** Each message goes on a new line with the UTC time and grows one frame at a time as it arrives. On the
left are all the signals of the band, on the right those within **F Tol** of the Rx frequency and your own
transmissions. A click on the waterfall moves the Rx frequency; **F11** and **F12** move it by 1 Hz. Above the spectrum
the **callsigns** of the stations heard appear: a click on a callsign puts it in DX Call (with the **Tx on call** box,
among the spectrum controls (**Controls** box in the spectrum header, or **☰ › View › Spectrum controls**), also the
Tx frequency). Red label: a station calling you; yellow: your own signal; green: a CQ.

**Transmitting.** What you type goes into the Tx message box at the bottom right, even without clicking on it.
- **F9** turns PTT on: the text goes out at once, one frame at a time, and you can keep typing; if the box runs empty,
  filler frames («diddle») keep the transmission going. **F9** again: the text is finished, then PTT drops.
- **Send message** sends what is there and returns to receive. **Esc** stops the transmission at once.
- The large indicator above **Send message** shows the state: **Tx** (red), **Diddle** (orange), **Tx -> Rx** (pink),
  **Rx** (green).
- **F1-F8** and **Shift+F1-F8** send the macros, the same as the 4x4 grid of buttons. Three sets: **Run** and **S&P**
  for contests, **Chat** for conversational QSOs; choose them with the Run / S&P / Chat buttons, and **Edit macros...**
  changes them. With **Chat** and the **MyCall: prefix** box ticked, NBMODES puts «YOURCALL: » in front of a message
  that does not contain your callsign, once per over, so the reader knows who is sending. In the macros: %M my call, %H his call, %E the exchange, %N the serial number, %G the grid, %R the
  report, %[ turns PTT on, %] sends everything and turns it off, %L logs the QSO.

**N1MM Logger+.** JTTY talks to N1MM Logger+ 1.0.11449 or later through an MMTTY-like interface: typing JTTY in N1MM's
callsign field opens NBMODES in JTTY (if JTTY is unlocked).

**What JTTY does not have.** Multi Answer, Hunt and Auto Seq work by periods and are not used in JTTY. ALL.TXT gets one
line for each message received or sent.

**Old PCs.** In JTTY the decoder works all the time, not at the end of a period. Measured on 20/12: 48 seconds of
audio take about 7 seconds of CPU, even on a single core, and every message comes through. On a PC with 2 slow cores
keep the waterfall width narrow (fewer Hz to search). If the window stutters or «JTTY receive audio was lost» appears,
send the verbose log to ic8tem@gmail.com.

# EME

> **Q65 and JT65 are always enabled** (since 1.15.0): choose them like any other mode. Up to 1.14.0 they had to be unlocked first. Reports from the air are welcome: write to ic8tem@gmail.com or support the project on [Ko-fi](https://ko-fi.com/ic8tem).

Q65 is by K1JT, G4WJS, K9AN and Nico Palermo IV3NWV (QRA codes); JT65 is by K1JT (2003).

## The EME pill

In the mode strip there is the **EME** pill. One click leaves only the **Q65** and **JT65** buttons and turns aircraft scatter off; another click goes back as before. If Q65 and JT65 are still locked, the EME view stays off and the status bar says how to unlock them.

## Q65 presets by use

**Decode › Q65 presets by use ▸** (at the bottom of the menu) sets the right period and submode in one click, for example **EME 6 m and 2 m (60A)**, **EME 70 cm (60B)**, **EME 23 cm (60C)**, **EME 3 cm (60D)**, **EME 1.25 cm (60E)**, as well as ionoscatter, TEP, rain scatter and **Aircraft scatter (15B, Max Drift 50)**. NBMODES warns you if something does not fit, for example «15 s periods are not recommended on EME: use 60 s».

> **Old PCs**: a wide **F Tol** makes Q65 decoding longer. NBMODES says so: «100-200 Hz is usually enough». To listen to the whole band in narrow windows see «Q65 multiple FTOL» further down.

Q65 also reads signals **above 3000 Hz** audio, and wide submodes whose high tones reach there (item 780): the **radio RX filter** only has to let them through. Beyond 4000 Hz widen the **spectrum** too, up to 5000 Hz.

## Q65 Pile-up (EME DXpedition)

It is for whoever runs an EME DXpedition and receives many callers.

1. **Decode › Q65 Pile-up (EME DXpedition)** (in WSJT-X it was Ctrl+right-click on the Q65 button).
2. The **«Queues and lists»** card takes the title **«Q65 Pile-up»** and shows the callers.
3. **Click** on a caller = answer with Tx3 (R + locator); **Ctrl+click** = remove from the list; **#** = has copied you.

To hear more weak callers together turn on «Q65 multiple FTOL» as well, here below.

## Q65 multiple FTOL (narrow windows)

It is an idea of IC8TEM (item 564), useful above all in the **Q65 Pile-up**. Normally Q65 first looks for the strongest signal within **F Tol** of the RX frequency, then tries the strongest peaks of the rest of the band: a weak signal, or one covered by a neighbour, can be left out. For this reason W7GJ advises a narrow F Tol in his EME guides.

With this choice NBMODES cuts the band into many narrow windows, side by side, and searches each one on its own. It starts from the stations you are waiting for: the DX you are working and the callers already in the list, around their last frequency. A signal already read is taken away, so whoever is under it or next to it can be seen too.

**How to turn it on.** **Decode › Q65 multiple FTOL (narrow windows)**, at the bottom of the menu. It is off by default, and when off Q65 works as always. You can also turn it on from another mode: it works only in Q65.

**What you see.**
- On the waterfall, light blue dashed windows on the RX frequency and, in the Pile-up, on the callers of the list (24 at most, the most recent ones). The decoder still searches the whole band of the waterfall, between 100 and 4900 Hz: only the windows that matter are drawn.
- In the **«Queues and lists»** card the text **«multiple FTOL ±N Hz»**: N is half the width of the windows and depends on period and submode. With the choice off it says «FTOL ±N Hz», with your F Tol.

**What you gain.** Tests with simulated signals: 60A, 8 callers together (4 already in the list), 128 messages sent.

| Level | Messages read normally | With narrow windows |
|---|---|---|
| −24 dB | 114 | 127 |
| −27 dB | 84 | 113 |
| −30 dB | 38 | 67 |

The other periods and submodes gain too, and so does a normal QSO: a single station at −30 dB is read in 88 periods out of 120, normally in 17. A weak signal 20-90 Hz away from a strong one is normally never read: with narrow windows it is. False messages: none in more than 2000 periods of noise only. On the air the numbers may differ.

**What it costs.** At the end of the period decoding can last longer, but the windows have a time limit. If you may have to transmit next (**Enable Tx** on, or Multi Answer, the call lock or the W&R and W&P waits, which turn it on by themselves) they stop in time: 1-3 seconds, depending on the period. When only listening they have more time (4-12 seconds). On a slow PC the last ones are skipped: the windows never delay your answer. In the detailed log every period has its line (in Italian): «Q65 finestre strette: provate N, saltate M per il tempo, T ms» = windows tried, skipped because time was over, milliseconds. RAM does not grow. With many weak signals the work is shorter than before (in the tests at −27 dB from 11 to 4 seconds of CPU per period), with strong signals or a single station it lasts 1-3 seconds more.

**If the PC cannot keep up** (from 1.17.0): if in 3 of the last 5 periods decoding ends after the next period has started, a notice tells you, once only. NBMODES reduces nothing: you decide whether to turn the choice off.

**How wide they are.** Half width of the windows in Hz, by period and submode:

| Period | A | B | C | D | E |
|---|---|---|---|---|---|
| 15 s | 20 | 20 | 50 | 100 | 200 |
| 30 s | 10 | 10 | 20 | 50 | 100 |
| 60 s | 5 | 5 | 10 | 20 | 50 |
| 120 s | 5 | 5 | 5 | 10 | 20 |
| 300 s | 5 | 5 | 5 | 5 | 10 |

They are the smallest that hold the signal: at least 5 Hz, three times the symbol rate and one and a half times the tone spacing. Neighbouring windows overlap a little, so no signal falls on the edge.

**Limits.**
- It does not work with **Single decode** (Settings › General) nor when you ask for the decode yourself with the **Decode** button. A WAV file opened by hand does use the windows, with no time limit.
- If the average is cleared automatically after a decode, only the one of the decoded signal is cleared: the other callers keep theirs.
- Like all of Q65 in NBMODES, it has to be tried on the air: write to ic8tem@gmail.com how it went.

## Q65 Bessel metric (narrow signals)

It is a second way of reading the Q65 tones (item 716), on by default. The decoder normally assumes that the signal is somewhat widened by the Doppler effect. The Bessel metric assumes a narrow, steady tone instead: it is tried first, and if it is not enough decoding goes on as always.

**How to turn it off.** Untick **Decode › Q65 Bessel metric (narrow signals)**, at the bottom of the menu. It applies from the next decode, only in Q65, and the choice is saved.

**What you see.** The lines read this way carry **(B)** after the mark, for example `q0 (B)`. It means «read with the Bessel metric»: the normal method would have read a strong signal too.

**When it helps.** Weak, narrow signals from stations you have not entered as DX. Tests with simulated signals, 200 periods per row, without calls:

| Signal | Read normally | With the Bessel metric |
|---|---|---|
| 60A, −27 dB | 126 | 188 |
| 60A, −28 dB | 20 | 87 |
| 30A, −25 dB | 46 | 85 |
| 60B with 5 Hz Doppler spread, −25 dB | 167 | 169 |

With the DX already set almost nothing changes: there the search with the calls (q3) does the work, and it is the same as before. The narrow windows of «Q65 multiple FTOL» do not use this metric.

**What it costs.** About one more second of computing per period when nothing is decoded, more on a slow PC: if decodes come late there, turn it off.

## Echo: better SNR for strong echoes

In **Echo** mode the SNR of strong echoes is now much closer to the true value. It used to read too low: for narrow echoes
about 1 dB low at 0 dB and about 6 dB low at +10 dB. If the reading is below −12 dB nothing changes. With strong echoes it
is therefore normal to read a higher value than before. Use a wide radio filter: if it is as narrow as the spread of the
echo (Width column), the SNR reads too high, even more than before.

## EME window

**Accessories › EME › EME window…** (from 50 MHz up; on HF it says «EME is for 50 MHz and up.»). The title is «EME – common Moon window».

- It is a table of the stations spotted by the **DX cluster** in the last 30 minutes on 6 m, 2 m, 70 cm and 23 cm, with the locator.
- Columns: **Callsign**, **Loc**, **Az°** and **El°** of the Moon from your home, **DX El°** (Moon elevation at the DX), **Moon** with the green **✓** mark when the Moon is visible from both stations.
- **Double-click** on a row = the callsign goes into DX call.
- Buttons **Open EME chat (Edge)** and **Refresh**; the table updates by itself every minute.
- **Dgrd** is not in this table: it stays in the **Accessories › EME › Astronomical Data** window.

The spots come from the DX cluster: connect it first (see «DX cluster» further on), otherwise the table stays empty.

**Warnings at the end of the window (since 1.19.0).** In Q65 EME, with the callsign and locator of the DX in their boxes, a notice says
when **10, 3 and 1 minute** are left before the end of the common Moon window. The new one replaces the previous one; when the window
is over, or the DX changes, it goes away by itself. No sounds.

## EME chat

**Accessories › EME › Open EME chat (emechat.com)** opens in the Edge browser the emechat.com page for the band you are on (for example 144, 432 or 1296 MHz). emechat.com gathers the text EME chats. If Edge is missing, the default browser opens.

If Windows says it cannot find msedge, use **Accessories › EME › Repair Edge / WebView2…**: it reinstalls the WebView2 runtime and checks Edge. It asks for administrator rights and runs in a separate window.

## Noise temperatures

**Accessories › EME › EME noise temperatures…**: the system noise temperature (Trx, in kelvin) per band. Default 80 K, as in WSJT-X and MSHV (60 K on 70 cm, 40 K on 23 cm). Raise it on the higher bands for a more accurate Dgrd in the Astronomical Data window.

## Log for the ARRL EME contest

**File › Log ▸ Export ARRL EME Cabrillo log ...** prepares the contest Cabrillo: it merges several ADIF logs (a QSO present twice counts once), picks the contest days, asks for the missing locators and the entry data. The ADIF logs are only read, never changed.

# VHF: tropo, aircraft, chat and rotator

## Aircraft scatter

### What it is for

An aircraft passing through the «common volume» between you and the DX reflects the signal for a few tens of seconds. NBMODES reads the aircraft positions and warns you a little before the window opens.

### How to use it

1. Put the DX **callsign** and **locator** in the DX boxes.
2. Be on **2 metres (144 MHz) or higher**. Below that and on **QO-100** the calculation is paused.
3. Turn on **Accessories › Aircraft scatter ▸ Aircraft scatter (ADS-B windows to the DX)**.
4. Every 30 seconds NBMODES reads the aircraft from **adsb.fi**; if it does not answer for 2 minutes it moves to **OpenSky** (anonymous, with reduced limits; with **«Enter OpenSky credentials»** you enter client ID and secret, saved only in the system keychain).
5. When an aircraft is about to enter the common volume, **«Aircraft scatter: window coming»** opens.

### When it pauses by itself (1.13)

The aircraft calculation is optional and off by default. If you turn it on, it works only from 2 metres up, except on QO-100. When you move to another band it stops by itself: no network requests, no calculation, no warnings and no dots in the KST chat. When you go back to 2 metres or higher it starts again by itself and reads the aircraft after one second. Your choice does not change: if you turned it off it stays off. The menu item says when it is paused and why. On **6 and 4 metres** it did calculate up to 1.12.0: from 1.13 it does not.

### What the warning shows

- «In 45 s · AZA123 (A320, medium) · FL350 (~10668 m)»: time, flight, type, size and altitude;
- «Crosses the common volume IK0NHT – K1ABC (FN42)»;
- «Start 21:14:30 duration ~25 s»;
- Doppler at 144 and 432 MHz;
- drift at 144 and 432 MHz, that is how many Hz per second the signal moves (from 1.15.0). In Q65 also the shift in one transmission and the **suggested Max Drift**, with a button to set it;
- azimuth and elevation for the rotator.

Buttons: **Point the rotator** (azimuth and elevation towards the aircraft), **Ignore**, **Quiet 10 min**.

### Options (Accessories › Aircraft scatter ▸ Aircraft scatter options…)

| Option | Default | What it does |
|---|---|---|
| **Optimal arrival angle (best scatter)** | 3° | angle where the scatter works best |
| **Discard if arrival angle >** | 8° | discards aircraft too high above the path (0 = no limit) |
| **Horizon mask** | on | discards aircraft below your horizon |
| **Maximum aircraft altitude** | no limit | discards aircraft above a flight level |
| **Fresnel corridor** | 25 km | width of the strip around the axis between you and the DX |
| **Window lead time** | 60 s | how early the warning arrives |

The second tab, **Rotator**, says where the rotator is set: the **Rotator settings…** button saves the aircraft scatter options and opens *Settings › Extras*, **Rotator** box (see «Rotator»).

If you have LIVETROPOVHF, NBMODES asks whether it may read its data (read only) to use terrain and refraction instead of the smooth 4/3 earth.

### Where the aircraft come from and the «Aircraft data» window (1.11.0)

The aircraft positions are asked, in this order, of **adsb.fi**, of the backup source **VHF e Superiori** and of
**OpenSky**; each request waits at most 20 seconds. Requests go out only with aircraft scatter on, from 144 MHz up (except on QO-100) and
with both locators (yours and the DX's).

- **☰ › Accessories › Aircraft scatter › Aircraft data (exchange with the services)…** shows every exchange with the
  services: columns Service, Request, HTTP, Time, Bytes, Limit left and Error, and the tabs **Control table** (for each
  aircraft: used or discarded, and why), **Received text** and **Request**. The **Only used** and **Stop** boxes help
  reading. If the window is empty it says why. Tokens and passwords are never shown.
- **☰ › Accessories › Aircraft scatter › VHF e Superiori source (.feed file)…** (or the button in the Aircraft data
  window) sets the backup source, a .feed file of Virtual Radar Server; the credentials go into the system keychain.

It is useful when no warnings arrive and you want to understand whether the problem is the service, the network or the
aircraft filters.

### Sending the windows to the DX

**Accessories › Aircraft scatter ▸ Aircraft scatter: send the windows to the DX (KST)…** prepares a message for the 144 MHz ON4KST chat with the next windows (with the **«include the frequency and the period»** box). **Send** copies the text: paste it yourself into the KST chat with Ctrl+V. **Edit** makes it writable. If there are no windows in the next 15 minutes NBMODES says so.

### Q65 for aircraft scatter

**Accessories › Aircraft scatter ▸ Q65 for aircraft scatter (15B, Max Drift 50)** sets up Q65 in one click.

**Accessories › Aircraft scatter ▸ Aircraft scatter: drift of the passes (Q65)…** (from 1.15.0) lists the passes of the next 15 minutes: flight, start, duration, Doppler, drift in Hz/s on your band, shift in one transmission and Max Drift. Choose a row and press **Set Max Drift**: NBMODES never changes it by itself.

Max Drift is not in Hz/s, so the program does the sum for you. The rule comes from simulator tests, not from the air:

| Drift in Q65-15B | Where it happens | Max Drift |
|---|---|---|
| up to about 1 Hz/s | almost always on 144 MHz, often on 432 | **0**: it decodes better and you also see the other stations in the band |
| above 1 Hz/s | 432 MHz with the aircraft close to one station, 1296 MHz and up | **50**: it searches for the drift, but only around your RX frequency (F Tol), and uses more CPU |

On 144 MHz, after «Q65 for aircraft scatter», it is therefore better to put Max Drift back to 0.

> **Old PCs**: the aircraft calculation for the KST chat users runs in a separate thread, at low priority, one batch at a time. Turn aircraft scatter off when you do not need it: the network reading and that calculation stop.

## KST chat

### What it is for

The ON4KST chat is the VHF meeting point for skeds and MS, tropo and EME QSOs. NBMODES has its own client.

### First connection

1. **Accessories › Chat & Cluster ▸ KST chat settings…**: **Server** (default www.on4kst.info:23000), **Chat group**, **Users command**, **Name**, **Password**.
2. The password stays only in the system keychain (if there is none, it is valid only for this session).
3. Open **Accessories › Chat & Cluster ▸ KST chat…**.

The chosen room applies from 50 MHz up; on **160 and 80 m** the chat goes by itself to the **Low Band** room. On the other HF bands the chat stays off to save resources.

### How the window is made

- **Messages**: columns UTC, From, To, Loc, km, Message. Messages for you have an orange background, those of the QSO station a yellow background. Filters: **All**, **For me**, **Only QRV in this mode**, **Hide worked**, and the distance («any distance» or «within … km»).
- **Users**: green dot (present) or red dot (away), Callsign, Name, Loc, km, Az°, **✈** (aircraft), **PSK**, **Worked** (bands already worked), Last. There is also the «search callsign or locator» box.
- **Typing**: «Message, or a command starting with /». **Send** (or Enter) sends it; **To all** removes the recipient.

Marks in the **✈** column: **purple** = aircraft in the common volume now, **red** = within 3 minutes, **orange** = aircraft aligned with the path but not high enough. The **green square** in the PSK column = that station hears you on PSK Reporter.

### Actions on a station

**Click** on a callsign = opens the conversation. **Double-click** = callsign and locator go into DX call. Under the conversation there are the buttons: **Put in DX call**, **Sked?** (prepares a sked request on your frequency and mode), **QRV here**, **Point the rotator**, **Aircraft scatter** (windows towards that station), **Worked**, **Skip** (greys it out for this session).

If the last message of the chosen station contains a sked request (for example «sked 144.370 FSK441 1st»), the orange **«Sked: …»** button appears next to the buttons: one click puts DX call, frequency, mode and TX period into NBMODES and starts the sked. Nothing is sent in the chat: the prepared messages go out only when you press Send.

**Example**: K1ABC writes «pse sked 370 fsk u 2nd». You click the «Sked: …» button: NBMODES goes to 144.370 in FSK441, puts you in the 2nd period and turns on the MS display sked.

## DX cluster

### Connecting

1. **Accessories › Chat & Cluster ▸ DX cluster settings…**: **Server** (host:port, with **Add server…**), **SSID** (from 1.17.0, see below), **Password** (only in the system keychain), **Startup commands**, **automatic reconnection**, **backup server if the first does not answer**, **Enable DXSummit spotting**. **Test connection** tells you whether the server answers. Since 1.18.0 these settings are a panel of the **Telnet cluster** window.
2. Open **Accessories › Chat & Cluster ▸ DX cluster…** (separate window).

**Which callsign is used** (from 1.17.0). You always log in to the cluster with the callsign of the **profile in use**: the settings window only shows it. If you load another light profile (name, callsign and locator), or change callsign in the Settings, NBMODES closes the connection and after about 3 seconds logs in again with the new callsign: spots go out in the name of the operator who loaded the profile. If the cluster was off, it stays off.

- A spot still waiting for the connection goes out after the new login, with the new callsign.
- **SSID**: the number after the callsign, for example 2 for IC8TEM-2. Needed only if another program uses the same callsign on the same cluster. It applies to all light profiles; the one you had already typed is kept.
- The **password** belongs to the callsign (with its SSID) it was saved with: it is not sent for another callsign. If needed, load the profile and type it once for each.
- The **Startup commands** apply to everybody, except password, name, QTH, locator and e-mail (`set/password`, `set/name`, `set/qra`…): those are sent only with the callsign of whoever typed them.

**If the server does not answer** (since 1.13). A server that accepts the connection and then stays silent counts as one that does not answer. NBMODES tries again after 1, 2, 4, 8 and then every 15 minutes, never while transmitting; as soon as the server answers the count starts over.

- With a **backup server**, after two failed attempts that one is used. The main server is tried again every 15 minutes and, when it answers, NBMODES goes back to it by itself. If the main server blocks logins for a while, the backup one is used at once.
- The factory backup server is **dxmaps.com:7300** (DXMAPS): change or remove it in DX cluster settings. The saved password is not sent to it.
- After 10 minutes without data NBMODES sends an empty line; if nothing arrives within 2 minutes it closes and connects again.
- The **Network** row of the Status box gives the cause: **red** for the main cluster, PSK Reporter, UDP, TCI and rigctld; **orange** for the other services (for example DM4X) and while the backup server is in use. **Reconnect** tries again at once, DM4X included.

### The window

- **Bands** filters (HF, 6 m, 4 m, 2 m, 70 cm, 23 cm) and **Modes** filters (FT8, MSK144, Q65, CW/SSB); **only new grids/DXCC** box.
- **POTA** button (off by default): reads the Parks on the Air activators every 90 s, only while the window is open; POTA rows have a green background.
- **Click** on a spot = QSY and DX call; **double-click** = QSY and call. With a CW or SSB spot the double-click only does QSY and callsign, never automatic TX.
- Buttons **Manual spot…**, **Cluster command…**, **Settings**, **Connect/Disconnect** and (since 1.11.0)
  **Telnet / commands…**.

### The cluster Telnet window (1.11.0)

**☰ › Accessories › Chat & Cluster › Telnet cluster…** (or the **Telnet / commands…** button) shows the server text
just as it arrives, on the same connection as the table: useful to give commands such as `sh/dx 20` and read their
answer.

- **Settings** (since 1.18.0) opens the cluster settings next to the text; **Save** and **Cancel** close them. There is no longer a
  separate window: the menu and the **Settings** button of the table lead here too.
- **Font…** (since 1.18.0): Courier New by default, fixed width, so the columns are aligned. You can change it and it is
  remembered.
- **Command:** box with the history of the commands given, **Send** button.
- **Stop scrolling**, **Copy**, **Clear**, **Connect**/**Disconnect**; the last 1000 lines are kept.
- Double click on a «DX de» line: QSY and callsign, never transmission.
- Since 1.14.0 a spot changes **mode and frequency together** between FT8 and FT4, in the table, in the POTA lines and here. If
  the mode changes, transmission stays off: to call, choose Tx1 and turn on Enable Tx. In FT8 and FT4 the radio goes to the
  working frequency and the RX tone to the DX: for a spot at 14,075.3 kHz, dial 14,074 and tone 1300. The TX tone does not change.
  With a double click Enable Tx comes on only when the radio has confirmed the frequency; Halt Tx or another click cancel the call.
- The password never appears. The saved password is sent only when the server really asks for it; a secret line typed
  without a connection is not sent, and it says so («(not sent: not connected)»).

### Sending a spot

Right-click on a decode: **Spot to DX cluster…** (and **Spot to DXSummit…** if you enabled it). A confirmation window always opens with editable frequency, callsign and comment (for DXSummit also the text preview) and the **«add the signal (… dB)»** box; the spot goes out only with **Send spot**. It also works with FSK441 and JT6M lines.

**Automatic spot** (since 1.18.0, off by default). In the cluster settings turn on **spot every logged QSO automatically**: when a
QSO is logged, the station you worked is spotted with your callsign, with frequency, locator, mode and signal. **Everybody sees
it**, and there is no confirmation.

- It goes out only if the cluster is already connected: if not, the spot is lost and does not wait.
- The same station on the same band goes out only once while the program is open, counting the spots you send by hand too.
- It does not go out for satellite and QO-100 QSOs, for those that ended more than 10 minutes ago, if the radio does not answer or
  has already changed frequency, with decodes from a WAV file, and for QSOs imported or added by hand in the log window.
- With the **Multi Answer** one spot goes out for every logged station (none with the split log): with many callers keep it off.

> **Old PCs**: the table is redrawn at most every 1.5 s even when many spots arrive. Keep on only the bands you need.

### DM4X cluster

The **DM4X** cluster (dm4x.ddns.net:8500) forwards the PSK Reporter spots. NBMODES connects by itself when **View › Appearance › Worked before ▸ Yellow underline: has copied me (PSKReporter)** is on (on by default), with your callsign and «-7».

- Whoever spots you is **underlined in yellow at once**, for 30 minutes.
- The 6-character locator that the spotter declares for himself corrects CALL3.TXT.
- Connection awaited up to 60 s; new attempts after 1, 2, 4, 8 and then every 15 minutes (since 1.13). If DM4X is silent, the yellow underlines come only from PSK Reporter.
- **«DM4X (who hears you, from PSK Reporter): not connected» notice** (since 1.17.0): it is not a fault and there is nothing to do. DM4X only tells you at once who hears you; without it you learn it from PSK Reporter, every 10 minutes. NBMODES tries again by itself and the row goes away when the connection is back. The notice is **red** only if another program uses the same callsign on DM4X.

## Who hears me and tropo/Es alert

### Who hears me

**Accessories › Windows ▸ Who hears me (PSK Reporter)…**: the countries that received you in the last 30 minutes, per band (drop-down with «all bands»). Columns: **Country**, **Stations**, **Max distance**, **Mean SNR**, **Azimuth**. It updates every 5 minutes («Updated … UTC»).

**Tools › PSK Reporter map** (at the bottom of the menu) instead opens in the browser the map of who heard your callsign in the last 15 minutes, on the current band and mode.

### Tropo/Es alert

It works by itself, without the network: it uses only your FT8 and FT4 decodes with a locator.

- Thresholds: beyond **800 km** on 2 m, 1.25 m, 70 cm, 23 cm (tropo); beyond **1500 km** on 6 m and 4 m (Es).
- At least **two different stations** in the last half hour in the same direction (30° sectors) are needed.
- The status bar writes, for example, «TROPO opening to 300° on 2M: …» with the stations, the distance and the dB.
- The same opening is not repeated for half an hour.

## Rotator

### Automatic rotator on the DX

1. Start the rotator server: Hamlib's **rotctld** (usually port 4533) or **PstRotator** with UDP control (port 12040).
2. Open **☰ › Tools › Rotator (rotctld)…**: since 1.13 it opens *Settings › Extras*, **Rotator** box. Choose the **Protocol:** (**PstRotator (UDP)**, the default, or **Hamlib rotctld (TCP)**), **Host:** and **Port:**.
3. Tick **Turn the antenna on a double click on a decode** and press **OK**. Untick it to turn the rotator off.
4. From then on, when you choose a DX with a double-click and its locator is known, the antenna turns towards it. If the DX is outside the lobe (25°) the status bar writes «K1ABC is outside the antenna lobe (antenna 40°, DX 75°)».

**Point the rotator** is also in the aircraft scatter warning (azimuth and elevation) and in the KST chat menu.

> **Attention**: if the antenna does not turn, check that the protocol is the one of your server (PstRotator or rotctld).

### The «Station» window: rotator and power meter

**☰ › Tools › Station (rotator, power, SWR)…** (new in 1.11.0) opens a window that you can keep open next to the main
one:

- **Rotator** box (if the rotator is on): the **Now** position, the **Azimuth** box with the **Turn** button, **Stop**,
  **To DX** and **Long path** (with the degrees). With the rotator off it says «Rotator off.» and offers **Rotator
  settings…**, which opens the **Rotator** box of the Settings;
- **Power meter (from the radio)** box: **Power**, **SWR** and **ALC** read from the radio, only in transmission, with
  the same colour thresholds as the status bar.

With the window closed it asks nothing of the rotator and the radio: it does not weigh on the PC. Amplifier and antenna
switch will come in a later phase.

### Rotator on the HOT A/B spots (meteor scatter)

**What it is for.** In meteor scatter the trails work better if you point a little to the side of the path (see «Hot
spots» in the «Meteor scatter» chapter). Since 1.11.0 the rotator can go to those points by itself instead of the
direct bearing.

**Where.** **☰ › Tools › Meteor scatter HOT A/B for the rotator…** opens *Settings › Extras*, **Rotator** box (since 1.13;
before it was a window of its own). The HOT choices:

- **Meteor scatter: send the rotator to HOT A or HOT B instead of the direct bearing** (off by default);
- **Hot spot**: **Automatic** (the best side now for sporadic meteors), **HOT A** (left of the path) or **HOT B** (right
  of the path);
- **Method**: the AMS table (as WSJT-X) or the geometric calculation, with **Distance from the path** and **Trail
  height** (the height changes only the elevation).

**How it works.** It applies in MSK144, FSK441, JT6M, JTMS and ISCAT (aircraft scatter always uses the direct bearing).
With the box on, the rotator (double click on the DX, KST chat) and the azimuth label use the HOT azimuth. With
**Automatic** the side is chosen **at the start of the sked** and stays the same until you change DX: halfway through the
sked the antenna does not move, even if with time the best side changes.

**Example.** You make an MSK144 sked with IK0ABC at 900 km. With the box on and «Automatic», at the double click on his
callsign the rotator goes to the best side at that moment (for example HOT A) and stays there for the whole sked.

### Status file for rotator programs (YA-ROT and similar)

NBMODES writes `nbmodes_status.txt` and `wsjtx_status.txt` in the instance's temporary folder: `%TEMP%\NBMODES-IC8TEM` (with several instances, started with `--rig-name=<name>`, `%TEMP%\NBMODES-IC8TEM - <name>`). It is not the folder of **File › Log ▸ Open log directory**, and it is deleted when the program closes.

- One line, fields separated by `;`, like MSHV's `mshv_status.txt`: RX frequency in MHz with a dot; mode; DX callsign; report; TX mode; DX locator (`n/a` when missing).
- Example: `144.174;FT8;K1ABC;-15;FT8;FN42`.
- The file is updated as soon as frequency, mode, report, DX callsign or DX locator change, and it is replaced in one go: a reader never finds it half written.
- **HOT spots (since 1.11.0).** With the HOT box on and a meteor scatter mode, only `nbmodes_status.txt` has three more fields at the end: the HOT azimuth in whole degrees, the letter A or B and the side on the ground (N, E, S or W). Example: `144.36;MSK144;IK0ABC;26;MSK144;JN61;262;A;S`. `wsjtx_status.txt` always stays with six fields, the same as WSJT-X, so the programs that read the WSJT-X file do not find unknown fields. YA-ROT reads the HOT spots from version 1.0.4.

# Satellites and crossband

## What it is for

**Tools › Crossband RX/TX (satellites, split)...** is for when you receive on one frequency and transmit on another band or very far away:

- **QO-100 FT8** (TX 2400.040 / RX 10489.540) and **QO-100 FT4** (TX 2400.044 / RX 10489.544), non-inverting transponder;
- **RS-44** (TX 145.935-145.995 / RX 435.610-435.670), inverting;
- **160 m Asia** (TX 1840 / RX 1908 kHz);
- **Custom pair**.

## Before you start

1. **Settings › Radio › Split Operation**: **«Rig»** or **«Fake It»**. RX and TX go to the radio separately. On QO-100 and RS-44 the program turns split on, even with «None» here.
2. With a transverter, upconverter or LNB: the local oscillators go in **Settings › Frequencies › Station Information**: the RX offset on the downlink band, the TX offset on the uplink band. For RS-44 the rows are 70cm and 2m.
3. With an inverting transponder you transmit in LSB, otherwise the tones arrive upside down. On **RS-44** the program does it. With an inverting custom pair: **Settings › Radio › Mode** on «None» and the TX VFO in LSB/LSB-D on the radio, otherwise TX is refused.

## Steps

1. Open **Tools › Crossband RX/TX (satellites, split)...**.
2. Choose the **RX/TX pair:** from the drop-down (or **Off** to go back to normal).
3. For a **Custom pair**: **Transponder:** non-inverting (TX = RX + offset) or inverting (TX = sum − RX); **RX dial:**; **TX offset from RX:** or **Sum uplink + downlink:**; **Uplink from:** / **Uplink to:** (outside this range TX is refused; 0 = do not check); **Satellite (log SAT_NAME):**, for example AO-7 (empty = not a satellite).
4. **RX correction (LNB drift):** it is added to the receive frequency sent to the radio (the one shown does not change). Adjust it until the beacon or your signal falls where it should.
5. Read the test line: «RX dial 10489.540 MHz → TX on 2400.040 MHz for a 1500 Hz audio offset (non-inverting).» If the TX is not valid a warning appears.
6. Press **OK and go to RX frequency**.

## What you see and how it transmits

- The pair is active only when the RX dial is near its frequency; elsewhere everything works as usual.
- Under the frequency **«⇄ TX … MHz»** appears with the name of the pair, **orange** if TX would be refused. The tooltip shows RX, TX and the dial sent to the radio.
- **Transmission is never automatic** and is refused if the radio is not on the computed TX frequency, if the uplink is outside the transponder or if Split Operation is off. The reason comes out in a «Crossband: transmission refused» window.

## Free split (radio only for PTT)

Box **«Free split: the rig is used only for PTT»**: for those who have no CAT on the uplink radio.

- **Settings › Radio › Rig** on **«None»** with PTT **DTR** or **RTS** on the radio's COM port (or VOX), and **Split Operation** on **«None»**.
- NBMODES sends no TX frequency: you set the radio yourself. QO-100 example: radio on 432.040 MHz with a 1968 MHz up-converter = uplink 2400.040 MHz.
- With a radio via CAT, TX is refused with a warning that explains what to change.

## The log

The QSO goes into the log as LoTW wants it: uplink in FREQ/BAND, downlink in FREQ_RX/BAND_RX, **PROP_MODE SAT** and **SAT_NAME** (for QO-100: uplink 13cm, downlink 3cm, SAT_NAME QO-100). Worked before and new band alerts use the uplink band. Since 1.13.0 there is also the satellite mode, **SAT_MODE**: VU for RS-44, SX for QO-100, the eQSL codes. With QO-100 the satellite fields are written even with the pair off, if the dial is in the downlink range (10489.500-10490.000) or the uplink range (2400.000-2400.500).

In the **Log QSO** window these fields are already filled in; all but **TX Frequency** can be changed before OK. After the QSO your own choices come back: an HF QSO is not left marked SAT. With a custom pair between two bands that have no code, **Sat Mode** stays empty.

For **RS-44**: uplink 2m, downlink 70cm, SAT_NAME RS-44, with the satellite frequencies without Doppler. LoTW confirms a satellite QSO when callsigns, band, mode, satellite, PROP_MODE and time (within 30 minutes) match: the exact frequency does not count.

**Example**: IT9FTP receives QO-100 with an LNB and transmits with a 432 MHz radio and an up-converter. He chooses «QO-100 FT8» and Free split; the QSO with IK0NHT goes into the log as 13cm/3cm SAT, not as 70 cm.

## QO-100 with one click (1.13.0)

The **QO-100** pill in the Band row does everything: it sets the frequency pair, sends the radio to the uplink, receives from the SDR or from the radio and, in FT8 and FT4, turns on **full duplex**. The pair chosen in *Tools › Crossband* for another band is not touched. Just once, check the oscillators of your converters. In the **JTDX view**, which has no pills, choose the line with **(QO-100)** in the frequency drop-down: it does the same things.

**Examples for each kind of station**

- **SDR on the LNB and a 432 MHz radio with an up-converter** (the most common one): the SDR receives, the radio always stays on the uplink. In **Settings › Frequencies › Station Information** enter the TX offset of the converter on the **13cm** row (for 432 → 2400 MHz: −1968 MHz) and in **Settings › QO-100** the LNB oscillator (usually 9750 MHz). Split may stay off. Transmit and you see your own signal come back on the waterfall: that is the proof that everything works.
- **One radio only, with LNB and up-converter**: you need both offsets, RX on the **QO-100** (or 3cm) row and TX on the **13cm** row, and **Split Operation** on «Rig» or «Fake It». If the radio does not receive while transmitting, the waterfall stays empty during TX: that is normal, the rest works as always. With IC-9700, IC-9100 and IC-910H, split on «Rig» and the two converters on different bands (for example 144 and 432 MHz), the radio goes into satellite mode by itself and receives during TX too.
- **Radio without CAT** (PTT only): use the **Free split** described above. Full duplex works all the same, with the SDR.
- **Station already set by hand** (your own TX offset in the station line, QO-100 tab off): NBMODES changes nothing, it only turns on full duplex.

**What you see in full duplex**

- Your transmission coming back from the satellite is the line with **«my echo»**. The Hz next to it are the error of the whole chain: if they grow, it is the LNB drift (beacon lock or **RX correction**).
- Lines from the other stations also arrive in your transmit periods. Automatic replies, Multi Answer and hunting only look at the periods in which you listen.
- The «receive audio is silent» warning and the sound card restart wait for the end of the transmission: many radios are mute in TX by design.
- On QO-100 the DT of the lines does not correct the clock: the signal always arrives a quarter of a second later (about 76,000 km up and down).

> **Old PCs**: in full duplex every period is decoded, even while you transmit. On a 2-core PC choose **FT8 only** (or FT4 only) in **Settings › QO-100**.

## RS-44 with one click (1.13.0)

The **RS-44** pill in the Band row sets FT4 on 435.612 MHz in USB (downlink) and 145.993 MHz in LSB (uplink). The transponder is inverting: if you raise the receive dial, the uplink goes down (uplink = 581.605 MHz − downlink). In the **JTDX view**, which has no pills, choose the line with **(RS-44)** in the frequency drop-down: it does the same things.

**Just once**: write your **6-character** locator in **Settings › General** and check that the PC clock is right: the position of the satellite depends on both. The orbital data arrive by themselves at the first click.

**Examples for each kind of station**

- **One radio only, that receives while transmitting** (IC-9700, IC-9100, IC-910H, FT-847): **Split Operation** on «Rig». The radio goes into satellite mode by itself; on the Icoms Main receives on 435 MHz and Sub transmits on 145 MHz. On the waterfall you see your own signal come back. When you leave RS-44 (or QO-100) NBMODES turns it off, even if you had turned it on yourself: on the other bands the radio would transmit from Sub, that is on a frequency different from the one you read.
- **One radio only, that does not receive while transmitting** (TS-2000, IC-7100, FT-991, FT-857, FT-818): **Split Operation** on «Fake It». At each transmission the radio goes to 145 MHz in LSB, then back to 435 MHz in USB. During TX the waterfall stays empty: that is normal. On the TS-2000 keep **SAT** off: NBMODES does not use its satellite mode.
- **Radio on the uplink and SDR in receive**: the SDR listens on 435 MHz and the radio always stays on the uplink in LSB, so even a 2-metre-only radio is enough. If that SDR is normally on the QO-100 LNB, choose «The SDR, with the 70 cm antenna straight on it (no converter)» in the satellite window.
- **Radio without CAT** (Rig «None», PTT on DTR, RTS or VOX): the satellite line tells you which frequencies to set by hand, with the Doppler already counted: «set RX 435.618 000 · set TX 145.991 000». They change about once a minute. Set receive to USB and transmit to LSB yourself.

**What you see**

- The satellite line, in every view: «RS-44 · el 34° az 212° · Doppler RX +5.9 TX -2.0 kHz · until 18:42 UTC · up to 56°». With the satellite below the horizon it gives the time of the next pass and the azimuth where it rises. It is orange when the satellite is below the horizon, when the orbital data are more than 14 days old or when transmission would be refused.
- A click on the line (or **Tools › RS-44 satellite…**) opens the next six passes, the orbital data with **Update now** and **Paste…**, the choice **RS-44 is received by** and **Leave RS-44**.
- The dial on screen does not move: it is the frequency at the satellite. The radio moves between one period and the next; during the period the program corrects the audio, in receive and in transmit.

**When you transmit**

- Never outside 145.935-145.995 MHz, Doppler included. With a TX audio frequency above 1100 Hz it does not happen; if it does, the window tells you which values to use.
- Satellite below the horizon: CQ, Multi Answer and Hunt stop, and do not start again by themselves at the next pass.
- Without the locator or the orbital data you transmit without Doppler: the line says so in orange.

**Example**: at 17:05 UTC you click **RS-44**. The line says «RS-44 below the horizon · next pass 17:20-17:38 UTC, up to 41°, from azimuth 190°»: you point the antenna south. At 17:21 the first CQs appear: double-click and answer, as on any other band. At 17:38 the satellite sets and, if you were calling CQ, the CQ stops.

## QO-100 with the SDR (QO-100 tab)

If you receive QO-100 with an SDR on the feed, there is the **Settings › QO-100** tab (after Frequencies).

1. Tick **«Use QO-100 (narrowband transponder)»**: NBMODES chooses the QO-100 crossband pair by itself and shows the **QO-100** band button. If you untick it, the button disappears.
2. In the **Starting dial:** drop-down choose what to use: «FT8 and FT4», «FT8 only» or «FT4 only».
3. **LNB LO:** (usually 9750 MHz; it is the same transverter offset as in **File › SDR receive source…**). The uplink is always the downlink − 8089.500 MHz.
4. **Beacon alignment**: **«Continuous automatic lock to the PSK beacon»**, with **Search within:**, **Current correction:**, **Without beacon:** «keep the last correction» or «go back to zero», and the **Reset the correction** button.
5. **Receive from the SDR:** on, with the same options and the same sources as **File › SDR receive source…**. What you do not touch here stays as you chose it there.

In the main window, with «FT8 and FT4», there are **two lists** on the same frequency: FT8 always on the left, FT4 on the right. The list of the TX mode carries the label **«TX here»**; the other one decodes in parallel with the MSHV decoder and says «listen only · double-click to transmit in …». A double-click on a line of the other list switches to that mode (when the TX is over) and answers. Under the frequency the line shows TX, radio and beacon.

**Open the wide view…** opens **«QO-100 wide view (from the SDR)»**: the whole transponder, the digital segment or the area around the beacon. Click in the spectrum = move the RX dial there (only in the digital segment); wheel = zoom; drag = scroll. At the top the beacon status («Beacon locked», «Searching for the beacon»), the LNB offset and the S/N.

> **Old PCs**: the second list runs one more decoder. On a 2-core PC choose **FT8 only** (or FT4 only).

## Common mistakes

- **«TX is refused»**: the radio is not on the TX frequency of the pair, or Split Operation is on «None» without Free split. Read the reason in the window.
- **QSO logged on 70 cm instead of via satellite**: the pair was off and the dial was outside the QO-100 range. Turn on the right pair.
- **«RS-44 · no Doppler»**: the locator is missing, or the orbital data did not arrive. Click on the line and press **Update now**; without the Internet paste the two lines of RS-44 taken from celestrak.org with another computer.
- **RS-44: a station slides in frequency**: it does not correct its own Doppler, and in the middle of the pass it may not decode. If they all slide, check the PC clock and the locator.
- **RS-44: «The radio did not accept…» during the pass**: a CAT command was lost. NBMODES tries again by itself once, after 2 seconds; if you see the warning press **Retry**. Then turn **Enable Tx** on again: it stays off.
- **Signals slide**: it is the LNB drift. Use the beacon lock or the **RX correction**.

# SDR and wideband listening

An SDR (software defined receiver) receives a whole piece of the band, not just one channel. NBMODES can use it in four ways:

| Use | What it is for | Where you switch it on |
|---|---|---|
| **Reception from the SDR** | the SDR takes the place of the sound card; TX always stays on the radio | File › SDR receive source… |
| **Dual listening** | radio and SDR listen together, on the same frequency or on two different frequencies | File › SDR receive source… and the «Decoders» button |
| **HF wideband listening** | decodes many FT8/FT4/FT2 channels together to find where the DX stations are working | Tools › HF wide listening (SDR)… |
| **MAP65 and QMAP** | sends the I/Q to the two programs for wideband EME and opens them already set | Tools › MAP65 / QMAP / MSKMAP from the SDR… |

None of these functions transmits: with the SDR you only receive.

## SDR sources

### Where it is

**File › SDR receive source…** opens the **«SDR receive source»** window. Here you choose the SDR, the center frequency
and all the options of this chapter. Your choices take effect after **OK**.

### The sources

In the **Source** drop-down list you find:

| Source (start of the name on screen) | What to type in «File or DLL» | Notes |
|---|---|---|
| **I/Q WAV file (I left, Q right)** | the WAV file (**Browse…** button) | to test without an SDR, with a recording |
| **ExtIO DLL** | the ExtIO DLL | Windows only; 32 or 64 bit (see below) |
| **SDRplay RSP (SDRplay API 3.x)** | nothing | needs the SDRplay API, installed separately; below it there are **LNA state**, **gain reduction** and **AGC** |
| **TCI I/Q (ExpertSDR, SunSDR…)** | the address, for example `localhost:40001` | empty = the same TCI server as the radio |
| **IC-7610 (automatic)** (1.18.0) | nothing; or the `ExtIO_IC7610.dll` or the FTD3XX.dll | Windows only; NBMODES chooses by itself between Icom's DLL and the FTD3XX.dll (see [NBMODES with the IC-7610 as an SDR, step by step](#nbmodes-with-the-ic-7610-as-an-sdr-step-by-step)) |
| **IC-7610 direct, [USB 2] I/Q port** (Linux and macOS; on Windows if you had already saved it) | nothing (automatic search), or the FTD3XX.dll or its folder | needs the FTDI D3XX driver and an **FTD3XX.dll with the same bits as NBMODES** (64 or 32 bit, see below) |
| **I/Q from a stereo sound card (FUNcube, Softrock, FiFi-SDR)** | the name of the sound card | |
| **SDRangel (all other SDRs)** | the SDRangel program or its start script | API on 127.0.0.1:8091, I/Q on UDP 9998 |
| **RTL-SDR via network (rtl_tcp)** | address and options, for example `192.168.1.20:1234 gain=30` | empty = 127.0.0.1:1234 |
| **SpyServer (Airspy, HF+, RTL-SDR via network, receive only…)** (1.11.0) | address and options, for example `192.168.1.20:5555 rate=48000 gain=10` | empty = 127.0.0.1:5555; the sample rate is set by `rate=` (48000 by default), not by the drop-down; `gain=` applies only if the server allows control |
| **KiwiSDR I/Q (HF receiver via network…)** (1.11.0) | address and options, for example `kiwi.example.org:8073 pwd=secret ritardo=0.8` | 0-30 MHz; follows the radio's frequency; DT is corrected with the KiwiSDR's GPS time |
| **KiwiSDR audio (USB demodulated by the receiver…)** (1.11.0) | as above, for example `kiwi.example.org:8073 ritardo=1 comp=0` | the lightest on the network; the second channel only on the radio's frequency, no wideband |
| **RTL-SDR, Airspy R2 and Mini, Airspy HF+, HackRF on USB** | the serial number | empty = the first one found; needs the library of the receiver, 64-bit or 32-bit like NBMODES |
| **SoapySDR (Lime, Pluto, USRP, bladeRF…)** | for example `driver=lime` | empty = the first one found; needs SoapySDR with the module of the receiver |
| **HPSDR protocol 1 (Hermes-Lite 2, ANAN, Red Pitaya)** | the IP address | empty = automatic search; NBMODES only receives |

NBMODES controls the SDRs in this list directly. **All other SDRs are controlled through SDRangel**, which is a separate
program and is not included. The SDRplay API and the ExtIO DLLs are not included either: you install them from the makers'
websites. For the IC-7610 see below what is in the installer (1.12.0).

**Who made what.** Direct reading of the IC-7610 from the [USB 2] port comes from **ic7610ftdi** by Christoph Berg
DF7CB (MIT licence). **SDRangel** is by Edouard Griffiths F4EXB (GPLv3): it is a separate program, and NBMODES controls it
from outside.

**Network receivers (1.11.0): KiwiSDR and SpyServer.** They are for receiving only: transmission always stays on the
radio and the frequency follows the radio's. `ritardo=` (in seconds; the word is Italian for «delay») compensates the
network delay; above 2 seconds a warning appears. Errors (for example «KiwiSDR: too many users, all channels are
busy») appear in red in the status bar, without windows. If the KiwiSDR owner closes the connection (all channels busy, password,
daily minutes used up, inactivity, excluded address) NBMODES stops, says so in a box and does not try again by itself, not even if you
close and reopen it with the daily minutes used up: press **OK** in **File › SDR
receive source** when you want to try again. If the network drops it tries again by itself, less and less often and at most four
times, then it stops and says so. In dual
listening these sources always count as a **remote receiver** (see «Dual listening»). With the KiwiSDR the
**Calibrate…** button does not use the ppm correction. None of the three has been tested with a real server yet: tell
IC8TEM how it goes.

**Listening to an online KiwiSDR and decoding FT8, step by step (1.18.0).**

1. Mode **FT8**, and choose the band, for example 20 m. **The frequency of the KiwiSDR is the one of NBMODES**: with the radio connected it
   follows the radio; without a radio set **None** as the rig in **File › Settings › Radio** and choose the band in the main window.
2. **File › SDR receive source…**, tick **Receive from the SDR instead of the sound card** and choose the source **KiwiSDR I/Q**. It
   corrects the network delay by itself, if the receiver has GPS time.
3. **Public list…** opens the list of KiwiSDR receivers in your browser. Choose one with a free place, copy the address of its page and
   **close the page**, because it takes up a place.
4. Paste the address as it is, even with `http://`, frequency and mode: NBMODES keeps only what it needs and shows next to ✓ the address
   it has read. The frequency in the address does not count. After a space you can add `pwd=secret` or `ritardo=1`.
5. The **Transverter offset** must be 0. Press **OK**. If you have the radio, when asked about dual listening **One source only** decodes
   only the KiwiSDR.
6. **Monitor** on and **Enable Tx** off: the decodes arrive at the end of the period.

While the KiwiSDR is receiving the decodes **do not go to PSK Reporter or LiveCQ** (since 1.19.0): its antenna heard them, not yours.
This also holds for the wide band and for the last period after switching it off.

The receivers you have used stay in the **Receivers used and favorites** list: ★ keeps a receiver at the top, ✕ removes it. The password of a
receiver is stored in clear in the settings, like the address. When you have finished, remove the tick of step 2: many receivers have few
places and a limit of minutes per day. You are listening with someone else's antenna: if you do not want the stations to appear as received
at your locator, turn off PSK Reporter in **File › Settings › Reporting**.

**Other online receivers (WebSDR, OpenWebRX).** NBMODES does not connect to them: you need your browser and a virtual audio cable, for
example VB-CABLE. Send the sound of the browser to **CABLE Input**, and in NBMODES choose **CABLE Output** as the input in **File ›
Settings › Audio**. In the page choose USB and a wide filter, and in NBMODES the same band. If the **DT** is high for all the stations, it is the
delay of the page: above one and a half seconds decodes are lost. Turn off the waterfall of the page, which loads the processor.

**32-bit and 64-bit ExtIO DLLs (1.13.0).** Almost all the ExtIO DLLs made for HDSDR are 32-bit. The 64-bit NBMODES opens them with
a small program of its own, `extio32\nbm-extio32.exe`, which starts and closes by itself; it opens the 64-bit ones with `nbm-extio64.exe`. You
do not have to choose anything: type the DLL in **File or DLL** and NBMODES looks at its type. The 32-bit NBMODES opens only 32-bit
DLLs. Leave the DLL in its folder: it often needs the files next to it. If the DLL hangs or crashes, NBMODES stays open and says so
in the status bar; if it does not answer, after 30 seconds. It works with
Icom's 32-bit DLL and a real IC-7610 (see [NBMODES with the IC-7610 as an SDR, step by step](#nbmodes-with-the-ic-7610-as-an-sdr-step-by-step)); it has
not yet been tested with other DLLs: tell IC8TEM how it goes.

**IC-7610 direct: the FTD3XX.dll must have the same bits as NBMODES (1.12.0).** Icom's USB I/Q package is made for
HDSDR, which is 32-bit: it puts a **32-bit** FTD3XX.dll in the HDSDR folder. 64-bit NBMODES cannot use it. What to do
with 64-bit NBMODES:

1. check that the radio has **firmware 1.20 or later**. Switch it off and leave the cable of the [USB 2] port
   **unplugged**: Icom asks not to connect it before the driver is installed. Then run Icom's package, in the
   `drivers\icom-ic7610-usb-iq` folder of NBMODES: `setup64.exe` on 64-bit Windows, `setup32.exe` on 32-bit Windows. At
   the end connect [USB 2] to a USB 3 port of the PC, with a short USB 3 cable and no hub, and switch the radio on. In
   *Device Manager*, under the USB controllers, **IC-7610 I/Q OUT Port** must appear. NBMODES does not need HDSDR;
2. from the FTDI site, **D3XX Drivers** page, download the Windows package and take the **64-bit FTD3XX.dll** (x64 or
   amd64 folder of the package);
3. copy it into the NBMODES `bin` folder, the one with `nbmodes.exe` (the NBMODES message gives it in full); or leave
   it where you like and type in **File or DLL** of the **SDR receive source** its path (**Browse…** button) or its
   folder. A DLL with another name (for example an ExtIO left from before) is ignored; since 1.18.0, if it is Icom's
   `ExtIO_IC7610.dll`, NBMODES moves by itself to the automatic choice.

With 32-bit NBMODES the 32-bit FTD3XX.dll of HDSDR is fine: it finds it by itself. NBMODES looks for the DLL in this
order: the path typed in **File or DLL**, the folder of `nbmodes.exe`, `System32`, the HDSDR and FTDI folders in
Program Files (64 and 32 bit), the Icom and FTDI folders, the D3XX driver folder in Windows (DriverStore), and last the
Windows search (PATH). Before loading a DLL it checks whether it is 32 or 64 bit. If it finds only one of the other
width it says so, with the path: for example «Found FTD3XX.dll (32-bit) in C:\Program Files (x86)\HDSDR\FTD3XX.dll:
this NBMODES is 64-bit and needs the 64-bit FTD3XX.dll…». The verbose log (`NBMODES-verbose.log`) has one line for each
path tried, with the result (in Italian): not found, 32 bit, 64 bit, loaded, not loaded (with the Windows error),
functions missing.

**Using the IC-7610 direct.** The I/Q is the one of the **Main** band, about ±830 kHz wide around its frequency: the
second channel and the wideband reception work only inside it. Keep the Main band selected on the radio. HDSDR must be
closed: only one program at a time can use the port. If the radio is off or you unplug the cable, NBMODES warns you and
tries again by itself every 5 seconds. If the message says that Windows does not see the radio, check cable and port; if
it says that the driver is missing, install Icom's package as above. Once a minute the verbose log has how much of the I/Q
arrived: it must be close to 100 %. *This source has not yet been tested with a real radio; the way
already tested, with Icom's ExtIO DLL, is in [NBMODES with the IC-7610 as an SDR, step by step](#nbmodes-with-the-ic-7610-as-an-sdr-step-by-step).*

**What is in the installer (1.12.0).** Next to `nbmodes.exe` there is FTDI's **FTD3XXWU.dll** (D3XX 1.4.0.6 for the
Windows **WinUSB** driver) with the same bits as NBMODES; in the NBMODES `drivers` folder there are Icom's **USB I/Q
package** for the IC-7610 (`icom-ic7610-usb-iq\setup64.exe` and `setup32.exe`), the **CP210x** driver for the serial
(CAT) port of Icom radios (`icom-cp210x\Win7_81_10` for Windows 7 and 8.1, `icom-cp210x\Win10` for Windows 10 and 11)
and the licences. Since 1.13.0 the 64-bit installer has only the 64-bit drivers; the 32-bit one has both. NBMODES does
not install them by itself: run the installer you need. Note:

- with the driver of the Icom package (the normal case) the classic FTD3XX.dll is needed, as explained above: the
  FTD3XXWU.dll is made for FTDI's WinUSB driver, which by default does not recognise the IC-7610; it has not been tested
  with the IC-7610. NBMODES tries the FTD3XX.dll first, then the FTD3XXWU.dll;
- the FTD3XXWU.dll does not work on Windows 7 (it needs Windows 8.1 or later).

On **Linux** the .deb package, the Arch package, the AppImage and the tar.gz archive have FTDI's **libftd3xx.so** (1.1.8)
in the `lib` folder; NBMODES uses a libftd3xx already installed in the system first, then this one. For Arch this applies
only to the x86_64 package. To use the radio without being root a udev rule is needed: the .deb and Arch packages install
it by themselves, just plug the cable in again. With the AppImage and the tar.gz archive create the file
`/etc/udev/rules.d/99-icom-ic7610-d3xx.rules` by hand with this line:

```
SUBSYSTEM=="usb", ATTRS{idVendor}=="0c26", ATTRS{idProduct}=="0029", MODE="0666"
```

then `sudo udevadm control --reload-rules` and plug the cable in again. Without the rule NBMODES says «no D3XX device»
and reminds you of the udev rule.

On **macOS** the FTDI library is not included: download it from the FTDI site, **D3XX Drivers** page, and copy
`libftd3xx.dylib` into `/usr/local/lib`, or type its path in **File or DLL**.

The FTDI and Silicon Labs licences reserve redistribution to whoever sells the device: IC8TEM chose to include them
anyway for the convenience of IC-7610 users (`contrib/drivers/LEGGIMI.md` in the source code).

For **rtl_tcp** the «File or DLL» field accepts, besides the address, these words: `gain=` (from 0 to 60 dB, or `auto`),
`ppm=` (crystal correction), `agc=0` or `agc=1`, `direct=0`, `1` or `2` (direct sampling, for HF with the dongles that
support it). If you type a wrong word, the error message shows a correct example.

### The other fields

- **Receive from the SDR instead of the sound card (TX stays on the radio)**: the main box.
- **Center frequency (IF)**: the center of the band received by the SDR.
- **Sample rate (S/s)**: from 48000 to 2048000 samples per second (default 192000). The higher it is, the more band you
  see, but the more CPU it needs. With the **TCI I/Q** source only 48000, 96000, 192000 and 384000 are valid: a higher
  value becomes 384000, and a note under the field says so. With TCI the center is the radio's DDS, which NBMODES does not
  move.
- **Transverter offset (RF − IF)**: with a transverter or an upconverter in front of the SDR.
- **Audio gain**: from −40 to +40 dB.

### Steps: receiving from the SDR

1. Open **File › SDR receive source…**.
2. Choose the **Source** and, if needed, fill in the **File or DLL** field.
3. Type the **Center frequency (IF)** and the **Sample rate**.
4. Tick **Receive from the SDR instead of the sound card**.
5. Press **OK**.
6. If you also have a radio connected via CAT, the **«Dual listening available»** window appears (see further on): choose
   **One source only** if you want to receive from the SDR alone.

**Example.** You receive 144 MHz with an SDR behind a 28 MHz transverter: **Center frequency (IF)** 28.350 MHz,
**Transverter offset** 116 MHz. It is the same example written at the bottom of the window.

> **Old PCs.** Keep the sample rate low (192000 is enough for the FT8 segment of one band). Values like 2048000 are for
> wideband listening or for the I/Q output, and they cost much more CPU.

### The SDR row in the Status card

When the SDR is open (or could not be opened), the **SDR** row appears in the **Status** card. It is updated every
2 seconds and has a colored dot:

- **green**: the samples arrive at the right rate and from the right center;
- **yellow**: the SDR is starting, it is waiting for the center (dds) from the server, or the stream arrives in fits and
  starts;
- **red**: the SDR is not being received (for example «not open: …» with the reason).

The row also says what the SDR is used for at that moment (receive audio, dual listening, second channel, wide listening
or I/Q output), the sample rate and the center, and how many kS/s really arrive. During your own transmission the stream
is not checked, so no false reds appear.

### Common mistakes

- **«Receive from the SDR» has no effect with TCI audio.** If **TCI audio RX** is ticked in *Settings › Audio*, the
  audio comes from the radio, not from the SDR. A red box says so and offers three ways: **Enable dual listening**,
  *Tools › HF wide listening (SDR)*, or untick «TCI audio RX».
- **64-bit ExtIO with the 32-bit NBMODES**: it cannot be opened. Install the 64-bit NBMODES, or use the 32-bit DLL.
- **«SDR source error»**: the SDR did not open. The red box gives the reason and adds «Check File › SDR receive source.
  The sound card is not involved.»
- **No audio**: after 5 seconds without data the **«No receive audio»** box appears, saying which source is missing (for
  example «the SDR»).

<!-- scheda ic7610: inizio -->

## NBMODES with the IC-7610 as an SDR, step by step

Suggested by Francesco, IK0XBX.
<!-- solo nel manuale -->It is also available as a separate sheet to print:
**[IC-7610 as an SDR](manual_ic7610-en.html)** (**Open PDF** button).<!-- fine -->

With this connection **NBMODES receives directly from the IC-7610 a whole piece of band**, about 830 kHz below and above the
frequency of the **Main** band, instead of the single audio channel. It does so from the **[USB 2]** port, by itself, without other
SDR programs. Transmission stays on the radio, as always.

### What you can do in NBMODES

| You want… | In NBMODES open | What you get |
|---|---|---|
| to hear many frequencies together | *Tools › HF wide listening (SDR)…* | FT8, FT4 and FT2 decodes from several channels, while you work on yours |
| a second channel | *File › SDR receive source…*, then the listening options | another frequency decoded next to the radio's |
| to use the EME programs | *Tools › MAP65 / QMAP / MSKMAP from the SDR…* | NBMODES passes them the I/Q (above 50 MHz a transverter is needed) |

For normal FT8 on **one** frequency it is not needed: the audio of [USB 1] is enough. The same antenna hears the same stations: in a
tester's log, on 40 and 80 metres, the lines read only from the I/Q were 1&nbsp;% at most. On **old PCs** (2 cores, 4 GB) use few
channels: dual listening roughly doubles the work of the CPU.

### The two cables

| Port of the radio | What goes through it | What the PC needs |
|---|---|---|
| **[USB 1]** | commands (CAT), PTT and audio | Icom's CP210x driver |
| **[USB 2]** | only the I/Q | Icom's USB I/Q package, a USB 3 port, a short USB 3 cable, no hub |

You need both: [USB 2] does not transmit and does not replace the CAT. Instead of [USB 1] you can also use the network
(**Icom LAN**).

### 32 or 64 bit: what to choose

There are two things to look at, and they must not be confused:

- the **driver** follows **Windows**: `setup64.exe` on 64-bit Windows, `setup32.exe` on 32-bit Windows;
- Icom's **DLL**, `ExtIO_IC7610.dll`, is **32-bit** even on 64-bit Windows. **That is fine**: 64-bit NBMODES opens it by itself
  with its own program `nbm-extio32.exe`. You do not have to look for a 64-bit DLL.

| Your Windows | NBMODES to install | Icom's USB I/Q package |
|---|---|---|
| **64-bit** (the usual case) | `…-windows-x64-setup.exe` | `setup64.exe` |
| 64-bit, but you want 32-bit NBMODES | `…-windows-x86-setup.exe` | `setup64.exe` |
| **32-bit** | `…-windows-x86-setup.exe` | `setup32.exe` |

In all three cases choose **IC-7610 (automatic)** in **Source** and leave **File or DLL** empty: NBMODES finds the DLL by itself.

To find out whether Windows is 64-bit: *Windows Settings › System › About*, **System type** line; in Windows 7 right-click
*Computer › Properties*.

> **What has been tested.** The first row works with a real IC-7610 (Windows 11, 64-bit NBMODES, 32-bit DLL): complete I/Q for
> hours. The other two have been tested only with a fake DLL, and Icom's package has not been tested on Windows 7: write to
> IC8TEM how it went.

### Before you start

1. Use **NBMODES 1.18.0 or later**, which has the **IC-7610 (automatic)** entry. Versions before 1.13.0 do not open the 32-bit DLL; from 1.13.0 to 1.16.0, when changing band, NBMODES could move
   the radio by 30 kHz.
2. The radio must have **firmware 1.20 or later**.
3. CAT and audio from [USB 1] must already work: in *Settings › Radio* choose the IC-7610 and its COM port. If the COM port does
   not appear, the driver is in the `drivers\icom-cp210x` folder of NBMODES: `Win10` for Windows 10 and 11, `Win7_81_10` for Windows 7
   and 8.1; the file ends in `x64` for 64-bit Windows, in `x86` for 32-bit Windows. With the audio of [USB 1], on the radio
   *SET › Connectors › MOD Input › DATA1 MOD* must be on **USB**.

### Installing Icom's package (once only)

1. Switch the radio off and **unplug the [USB 2] cable**: it is connected only afterwards.
2. Open the `drivers\icom-ic7610-usb-iq` folder inside the NBMODES folder and run `setup64.exe` or `setup32.exe`, according to
   **Windows** (with 64-bit NBMODES you find only `setup64.exe`: it is the right one).
3. Connect [USB 2] to a USB 3 port of the PC and switch the radio on.
4. In *Device Manager*, under the USB controllers, **IC-7610 I/Q OUT Port** must appear.
5. The package puts Icom's DLL, `ExtIO_IC7610.dll`, usually in the `C:\Program Files (x86)\HDSDR` folder
   (`C:\Program Files\HDSDR` on 32-bit Windows). It is only the name of the folder: **NBMODES does not use HDSDR**, neither
   before nor after. Leave the DLL where it is: it needs the files next to it.

### The steps in NBMODES

On the radio select the **Main** band and close the other programs that use the I/Q: [USB 2] serves one at a time. Then open
*File › SDR receive source…* and fill in the window like this:

| In the NBMODES window | Put |
|---|---|
| **Source** | **IC-7610 (automatic)** |
| **File or DLL** | leave it empty. If the DLL is in an unusual folder, press **Browse…** and choose `ExtIO_IC7610.dll` |
| **Transverter offset (RF − IF)** | 0 on HF and 50 MHz |
| **Receive from the SDR instead of the sound card** | **unticked** for wide listening; **ticked** to receive from the I/Q |

Center frequency, sample rate and gain are not shown: the radio decides them. Press **OK**, keep **Monitor** on, and then:

- **wide listening** (unticked): open *Tools › HF wide listening (SDR)…* and keep that window open. The channels must be within about
  830 kHz of the radio's frequency: beyond that, signals may be missing without a warning;
- **receiving from the I/Q** (ticked): NBMODES asks «Dual listening available». Choose **One source only** (advised on old PCs) or
  **Enable dual listening** to hear radio and I/Q together in FT8, FT4 and MSK144.

### What «IC-7610 (automatic)» does

There are two ways to get the I/Q: Icom's DLL (`ExtIO_IC7610.dll`) and FTDI's `FTD3XX.dll`. NBMODES first tries the file you chose,
then Icom's DLL in the folders where it usually is, then the `FTD3XX.dll` with the right bits. If one way does not open it moves to
the other by itself, **one at a time**; if neither works it stops and tells you the first thing to do. The **SDR** line of the
**Status** box says which one is in use: «IC-7610 (ExtIO)» or «IC-7610 (FTD3XX)».

- NBMODES **does not move the radio**: Icom's DLL is opened where the Main band is already tuned. This is why the CAT is needed: if
  the radio does not answer, that DLL is not opened.
- Nothing is opened while transmitting; if you switch the radio on after NBMODES, reception starts by itself.
- If you had already saved **ExtIO DLL** or **IC-7610 direct** and it works, you do not have to change anything.

### Checking that it works

- While receiving, after a few seconds, the **SDR** line of the **Status** box has a **green** dot and says «receiving 1920 kS/s».
- Turn the knob: the centre must follow the radio.
- If the kS/s are far fewer than 1920, check the cable and the USB 3 port.
- For those who want the detail: with wide listening or dual listening the `NBMODES-verbose.log` file writes the samples received
  every 10 minutes; they must be about 115 million in 60 seconds.

### If something is wrong

| What you see | What to do |
|---|---|
| «this ExtIO DLL is 32-bit and NBMODES is 64-bit» | NBMODES is older than 1.13.0: update it |
| «the 32-bit bridge for ExtIO DLLs is missing» or did not start | check whether the antivirus blocked `nbm-extio32.exe`; install NBMODES again |
| «the ExtIO DLL does not answer» | check that the radio is on, the cable connected and no other program is using the I/Q |
| «Found FTD3XX.dll (32-bit)…» with **IC-7610 direct** and the file `ExtIO_IC7610.dll` | two ways mixed together. Since 1.18.0 NBMODES uses the right one by itself; with an older version update, or choose **ExtIO DLL** |
| «the driver of the IC-7610 is missing» | switch the radio off, unplug the [USB 2] cable, run the `setup` named in the message from the `drivers\icom-ic7610-usb-iq` folder, plug it in again |
| «the IC-7610 is connected but does not give its I/Q» | another program is using it: close it, then switch the radio off and on |
| «the radio does not answer (CAT)…» | check *Settings › Radio* and the [USB 1] cable, then open the SDR source again |
| «InitHW: device not found» or «OpenHW: opening failed» | radio on? cable in [USB 2] and in a USB 3 port? is another program using the I/Q? |
| «ExtIO DLL not loaded» | the DLL was moved, or a file next to it is missing: run Icom's package again |
| you do not find `ExtIO_IC7610.dll` | run Icom's package again |
| **IC-7610 I/Q OUT Port** does not appear | unplug the cable, run the right package for Windows again, plug it in |
| it receives but the frequency is wrong | **Main** band selected on the radio, transverter offset at 0, CAT connected |
| the radio moves by itself | update to 1.17.0 or later: it stops the transmission, warns you and, if the SDR moves the radio, puts it back |

### The other way: the FTD3XX.dll

The second way does not use Icom's DLL but FTDI's `FTD3XX.dll`, which must have **the same bits as NBMODES**: with 64-bit NBMODES
the 32-bit one installed by Icom is not enough. On **Linux** and **macOS** it is the only one, and in **Source** it is called **IC-7610
direct, [USB 2] I/Q port**. So far this way, and the automatic move from one to the other, have been tested only with a fake radio. The
details are in the NBMODES manual, **SDR and wideband listening** chapter, **SDR sources** section; for **MAP65 and QMAP** see
**MAP65 / QMAP / MSKMAP from the SDR**.

<!-- scheda ic7610: fine -->

## Frequency correction (ppm)

### What it is for

The crystal of many SDRs is off by a few parts per million (ppm). On 144 MHz a few ppm are enough to move the signals by
hundreds of Hz. **Frequency correction** puts the error right. The idea comes from **JTSkimmer** by VE3NEA (GPLv3),
rewritten without copying its code.

### Where it is

«SDR receive source» window, **Frequency correction** row: a box in ppm (from −500 to +500) and the **Calibrate…**
button.

### Steps: calibrating with a known signal

1. Tune to a signal whose true frequency you know: a beacon, a carrier, or a station you hear at the same moment with the
   radio.
2. Press **Calibrate…**. The **«SDR frequency calibration»** window opens.
3. In **Dial frequency** check the frequency (by default the radio's one).
4. In **Audio frequency shown by the SDR** type at how many audio Hz the SDR shows the signal.
5. In **True audio frequency** type at how many audio Hz it should be (for example the one you see with the radio).
6. Press **OK**: the ppm box fills in with the computed value. Press **OK** in the source window too.

**Example.** You hear a beacon at 1500 Hz with the radio; the SDR shows it at 1620 Hz. Type 1620 in «Audio frequency
shown» and 1500 in «True audio frequency»: NBMODES computes the ppm.

### When it is not used

- With **QO-100**: the beacon corrects it.
- With **IC-7610** and **TCI**: you calibrate the radio.
- With **rtl_tcp** if the address already has `ppm=`.

With IC-7610, TCI and rtl_tcp with `ppm=`, the **Calibrate…** button answers «With this source the correction is not
used».

### Common mistakes

If the result is above 50 ppm, NBMODES asks whether you have **swapped «shown» and «true»**. Usually you have: answer no
and try again.

## Pausing the SDR channels while transmitting

### What it is for

If the SDR and the radio use the same antenna (or two antennas close together), during your TX the SDR hears only your
own, very strong signal. Decoding those periods costs CPU and produces false lines. With the pause those periods are
skipped. The idea comes from **JTSkimmer** by VE3NEA; there the pause is off by default and stops everything, here it is
on and stops only the radio's band.

### Where it is

«SDR receive source» window, **Pause the SDR channels on the radio band while transmitting** box. It is **on by
default**.

### How it works

- During your TX, and for half a second after it, the SDR channels **on the radio's band** receive silence.
- A period that is more than half covered by silence does not go to the decoder and does not count among the «periods
  skipped».
- Only the wideband channels, the second channel (also the dual listening one) and the I/Q output for QMAP/MAP65 are
  paused, when they are on the radio's band. Those on other bands go on.
- With QO-100 the pause never starts.

**Example.** You transmit FT8 on 14.074 while wideband listening covers 14.074, 14.090 and 21.074. During your TX the two
20 m channels stop; the 15 m one goes on decoding.

## NB-smart (noise blanker on the I/Q)

### What it is for

It removes **impulse noise** (engine ignition, static crashes, electric fences) before the audio is derived. It works in
the manner of the **Linrad** blanker (SM5BSZ): on the wideband I/Q stream a pulse lasts only a few samples and is far
above the noise; after the narrow filter it would already be «smeared» over the signal.

### Where it is

«SDR receive source» window, **Noise blanker** row: the **NB-smart: remove short impulse noise from the I/Q (Linrad
style)** box and, next to it, the **threshold** in dB. It is **off by default**; the default threshold is **14 dB**.
The threshold box in this window (before, it could only be changed in the settings file) is an idea taken from
**JTSkimmer** by VE3NEA.

### How it works

- The program estimates the **floor** (noise plus the signals present in the SDR bandwidth).
- Only a **short** stretch (up to 1 ms) that exceeds the floor by at least the **threshold** counts as a pulse.
- The hit stretch is **not zeroed**: it is replaced with a ramp between the good sample before and the one after, so no
  new «clicks» are created.
- A strong signal that switches on (a nearby FT8, a carrier, CW) lasts more than 1 ms and is **left untouched**. Without
  pulses the audio stays identical.

### Steps

1. Tick **NB-smart** and leave the threshold at 14 dB.
2. Press **OK** and look at the waterfall: the short stripes of the pulses, which cross the whole width, should get
   fewer.
3. If many pulses remain, lower the threshold by 1-2 dB at a time (from 6 to 30 dB).

> **Caution.** A threshold that is too low also removes the peaks of strong signals. Go lower only if you need to.

The detailed log shows the pulses removed, every minute.

## Dual listening

From the same SDR NBMODES can listen to **two things together**. There is still only one transmission, from the radio.
Dual listening comes in two forms.

### Same frequency: SDR + radio

**What it is for.** Radio and SDR listen to the **same frequency** with two different antennas or two different
receivers. A weak station heard by only one of the two is not lost. It works in **FT8, FT4 and MSK144**.

**Where it is.**

- When you tick «Receive from the SDR» with a radio connected, the **«Dual listening available»** window asks: «Do you
  want to decode both sources together?». Answer **Enable dual listening** or **One source only**.
- You can also switch it on and off from the **«More…»** panel of the listening block, item **Dual
  listening SDR + radio**. If you have not chosen the SDR yet, the source window opens first.

**What you see.**

- The radio's lines stay as always.
- The lines that **only the SDR** decoded have the mark **«[S]»** in Band Activity, next to the country. If
  the radio finds the same line later, the mark becomes «[S+R]».
- A line that both have read (in the same period or in the next one, also in FT4) appears only once, as a radio line: it
  is an «S+R».
- The **SDR** row of the **Status** card counts the lines of the current 15-minute block (00, 15, 30, 45) on the radio's
  band: for example «S+R 120 · S only 14 · R only 30 (40m, from 10:30 UTC)». «R only» are the lines that only the radio
  has. Periods are counted when they are over. An «R only» counts only in periods that the SDR received almost whole, so
  not while you transmit or while the SDR is stopped. Several MSK144 pings of the same message count once. The tooltip
  shows the previous block, the totals since start and the mean dB difference between SDR and radio on the S+R lines.
  The detailed log has one line per period («DIVERSITA' periodo …») and one line every 15 minutes («DIVERSITA' 15
  minuti 10:30-10:45 UTC 40m: …»). They are for comparing two antennas: one on the radio and one on the SDR, swapped in
  blocks of 15 minutes.
- The **«Dual listening available»** window has two boxes, off by default. The first puts a mark at the end of the radio
  lines: «[S+R]» if the SDR heard it too, «[S+R, S +3 dB]» if the SDR heard it 3 dB better, «[R]» if only the radio heard
  it. Double click, answer and log do not change. **A line without a mark** is a radio line: either the box is off, or the
  period is not counted yet («[R]» comes after about three periods), or the SDR did not receive at least 80% of that
  period, or the period was skipped because you were transmitting. The second saves the SDR audio of each period next to the radio WAV,
  as «yymmdd_hhmmss_S.wav». It works only with File › Save › «Save all».
- **Remote receiver.** If the second channel comes from a distant receiver, the «S only» lines start **nothing
  automatic**: Wait features, W&P and answer to CQ. The same goes for answers that come from other programs via UDP: a
  Reply on one of those lines (remembered for 15 minutes), or a Free Text or a DX call (Configure) towards a station
  heard in the last 3 minutes only on those lines and not heard by the radio in the last 15. That station may not be
  heard from home. The lines still go to the other programs (spots and maps). Your double click stays
  free. The detailed log reports every answer stopped, and the status bar reports the UDP ones. Remote means:
  **KiwiSDR** (I/Q and audio) and **SpyServer**, always. **rtl_tcp**, **TCI** and **SDRangel** are remote if the address
  is neither this PC nor the home network. Home network means 127.x.x.x, 10.x.x.x, 172.16-31.x.x, 192.168.x.x,
  169.254.x.x, local IPv6 addresses, or a name without a domain («raspberrypi») or ending in .local, .lan, .home,
  .internal. A short Tailscale name also counts as home. With a home SDR nothing changes.
- In a mode other than FT8, FT4 and MSK144 the SDR row says «dual listening paused: the second channel is decoded only in
  MSK144, FT8 and FT4».
- If the radio is still decoding (on slow PCs the final pass arrives late), the SDR line waits until the end of decoding
  before deciding.
- Your own transmission heard by the SDR is thrown away. A period in which you transmitted for more than half does not go
  to the second decoder.

**Example.** Your callsign is IK0NHT and you use a SunSDR via TCI next to the radio. With dual listening, «K1ABC IK0NHT
-18» appears in Band Activity with the mark «[S]»: only the SDR decoded that answer.

> **Old PCs.** The CPU load is **about double**. On a PC with 2 cores and 4 GB try it first in FT8 and look at
> *Help › Resources (RAM and CPU)…*.

### Two frequencies: second channel

**What it is for.** In meteor scatter you listen to two frequencies together, for example **MSK144 on 144.360** with the
radio and **FSK441 on 144.370** with the SDR, with two decoders and two MS displays.

**Where it is.** «SDR receive source» window, **Dual listening** row: the **Second channel (dual listening; also with the
radio as main receiver)** box, the frequency (default 144.370 MHz) and the mode (FSK441, MSK144, JTMS, FSK315, ISCAT-A,
ISCAT-B, JT6M).

**What you see.** A second display opens, **«MS display, second channel: 144.370 MHz FSK441»**, with clickable pings.
The decodes go into Band Activity and into ALL.TXT with their own mode and frequency, but they do not control TX. The
mode of the second channel can only be changed in the source window. If you close the display, reopen it with **View ›
MS display, second channel**.

## HF wideband listening

### What it is for

It decodes **many channels together** on one or more HF bands, to find where DXpeditions are working, even away from the
usual frequencies. The ideas of this version (colors, alerts, outputs for other programs) come from **JTSkimmer** by
VE3NEA, rewritten from scratch. The channel decoder is the one from **MSHV** (LZ2HV).

### Where it is

**Tools › HF wide listening (SDR)…** opens the **«HF wide listening (FT8/FT4 from the SDR)»** window. If you have never
chosen an SDR, a warning says: «Choose the SDR first: File › SDR receive source.»

The window uses the SDR chosen in *File › SDR receive source…*. It also works with a TCI radio: in that case the I/Q uses
the same server and the same receiver as the control, if the «File or DLL» field is empty.

### The tabs: HF and 50 MHz, VHF with transverter, MAP65 and QMAP

*Since 1.18.0 (item 829, requested by IK0NHT).* There are three tabs at the top. **Only the open tab listens**, and only
while the window is open (minimized it goes on; closed it stops). Each tab has its own channels and modes.

| Tab | What it is for | Transverter |
|---|---|---|
| **HF and 50 MHz** | FT8, FT4 and FT2 up to 60 MHz | never: one entered elsewhere does not count here (an upconverter does, that is a negative offset in the SDR source) |
| **VHF and up, with transverter** | the same modes from 70 MHz up, with the true frequencies (144.174); 50 MHz too, if it has a transverter (offset 22 MHz, from 50 to 28) | its own: **Transverter offset (RF − IF)**, for example 116 MHz from 144 to 28 MHz; 0 = the SDR reaches those frequencies by itself |
| **MAP65 / QMAP** | tells whether they are receiving and from which receiver, and opens their window | it is entered in their window |

The frequencies you already had are split between the first two tabs by themselves. If you type in one tab a frequency
that belongs to the other, it is not added and the status line says so: «for the other tab: 144.174».

There is only one receiver. When something else is using it, the tab **receives nothing** and a red box tells you why and
what to do. NBMODES never moves anything behind your back.

| The box says | What to do |
|---|---|
| The receiver is busy with MAP65 or QMAP | close them: they always come first. If they use the same receiver and the same offset both work together, but the centre stays theirs |
| The receiver is behind a converter | there is an offset in *File › SDR receive source…*: if the SDR is now on the HF antenna, set it to 0 (and turn off QO-100) |
| The radio is behind a transverter | with the ExtIO DLL of the IC-7610 enter its offset here and press **Apply** |
| The same receiver is used for reception with another offset | enter the same offset in both places, or untick *Receive from the SDR* |
| The I/Q follows the radio, which is on … | with the **IC-7610** the centre is always the Main band and NBMODES does not move the radio: tune it yourself to the band of the tab |

**IC-7610 with a transverter:** enter the transverter in *Settings › Frequencies*. The radio on 28.174 then reads 144.174,
and NBMODES knows it is no longer on HF.

Only the lines of the HF tab, from 1.8 to 30 MHz, go to PSK Reporter: in VHF the box is greyed out.

### Steps

1. In the **Frequencies (MHz)** field type the frequencies separated by commas. After a frequency you can type its modes:
   `14.074, 14.080 FT4, 14.090 FT8+FT4, 50.260 MSK144`.
2. In the drop-down list on the right choose the mode of the channels that have no mode of their own: **FT8**, **FT4**,
   **FT2**, **FT8+FT4** or **FT8+FT4+FT2**.
3. Press **Apply**.
4. Or, for a whole segment: in **Whole segment** choose the band (from 160 m to 10 m; 160 and 80 m from 1.19.0), press **Fill** (one channel every
   2.8 kHz) and then **Apply**.
5. For FT2: in the **FT2** drop-down next to it choose the band and press **Add**; the frequency goes into the field with
   the FT2 mode (e.g. «14.084 FT2»), then **Apply**. FT2 calling frequencies (dial USB, the defaults of Decodium and
   MSHV; no IARU band plan lists them yet): 1.843 · 3.578 · 5.360 · 7.052 or 7.062 (both are in use on 40 m) · 10.144 ·
   14.084 · 18.108 · 21.144 · 24.923 · 28.184 · 50.316 · 70.157 · 144.177 · 222.177 · 432.177 · 1296.177 MHz.

All frequencies must fall inside the SDR bandwidth. Those outside are flagged by a red box with «⚠». If you type something
in the field that is neither a frequency nor a mode, the status line says «not understood: …».

### What you see

- **All decodes** tab: columns UTC, MHz, dB, Audio Hz, Message, DXCC, Mode. CQs are in bold. Colors: **red** = a call to
  you, **orange** = a Wanted station, **purple** = a new DXCC.
- **DX heard** tab: one row per callsign and band, the latest on top, with the number of times (**Count**) and, in
  **New**, «DXCC» (new country) or «band» (country already worked, but not on this band).
- **DX alerts** tab (new in 1.11.0): one row for each DX worth calling, with all the bands and modes where you hear it
  (for example «20m FT8, 17m FT4»). Columns **Why**, **Callsign**, **DXCC**, **Heard on**, **dB**, **UTC**, **CQ**. At
  the top go the new DXCCs, then the new bands, the new modes (FT8/FT4 only), the expeditions and the Wanted stations. A
  row disappears after 15 minutes without being heard or as soon as the QSO is logged (at most 300 rows). Double click:
  the radio goes to the DX in its mode (FT8 or FT4), never transmitting; with Enable Tx on or in Fox/Hound it does not
  move and says so. Right click: spot, always with the confirmation window. No sounds and no automatic spots. In the
  **New** column of DX heard «mode» can now appear too.
- **Double click** on a row: the radio goes to that frequency and the callsign goes into **DX Call**. If **Enable Tx**
  is on, since 1.11.0 the band change switches it off («Spot …: Enable Tx turned off before the QSY»): so the old message
  does not go out on the new band. If a message is already on the air it finishes its period, then the band changes. It
  also applies to the spots of the DX cluster and of the Telnet window.
- **Right click**: **Spot K1ABC to the DX cluster…**, **Spot K1ABC to DXSummit…** (if DXSummit is on), **Tune the radio
  there**. The spot **always** asks for confirmation.
- At the bottom: the status line («14 channels, FT8 · 120 decodes · last K1ABC on 14.090 MHz»), the **Alerts** and
  **Report these decodes to PSK Reporter** boxes, and the **Clear** button (empties the two lists).
- If the I/Q stream has problems, a yellow box (red if the stream has stopped) says what is happening («I/Q stream: not
  connected, reconnecting by itself…», «all samples are zero (is the SDR receiver on?)»). NBMODES tries to reconnect by
  itself; if it does not manage after several attempts, close and reopen the window.

A small neural network looks at the spectrum of each channel and decodes first those with a signal. If the PC falls
behind, it skips the channels that are almost certainly empty.

**Example.** You fill the 20 m segment (14.070-14.100). After two periods, «K1ABC 20m FT8 14.0905» appears in **DX
heard** with «DXCC» on a purple background: it is a new country. Double click, and the radio is already on the right
frequency.

### Alerts

The **Alerts** box (on by default) keeps watch on these channels too:

- **New DXCC**: desktop and Telegram notification, with the same rules as *Settings › Notifications* (at most once every
  10 minutes per country and band, together with Band Activity);
- **Wanted**: a message in the status bar, for example «Wanted K1ABC heard on 14.090 MHz FT8 (HF wide listening)», at
  most once every 10 minutes per station and band.

Alerts never transmit. If the DXCC rules are off and the Wanted list is empty, there is nothing to alert about.

### PSK Reporter

**Report these decodes to PSK Reporter** (off by default) sends the decodes that have a locator or a CQ, on their real
frequency, only from 1.8 to 30 MHz. It also needs **Enable PSK Reporter Spotting** in *Settings › Reporting*.
Uncertain lines («?» or a-priori) are not sent.

> **Caution.** Switch it on only if the SDR frequency is exact (see «Frequency correction»): spots are public and would be
> wrong.

### Send to other programs

The **Send to other programs:** row has three outputs, all **off by default**:

| Box | What it does | For whom |
|---|---|---|
| **DX cluster server, port** (default 7300) | a small telnet cluster: «DX de» spots of the stations decoded here **and by the radio**; the same station on the same band at most every 5 minutes | N1MM+, DXLog, Log4OM…: connect them to 127.0.0.1 and that port |
| **also from the network** | also allows connections from the other PCs on your home network (Windows may ask for firewall permission) | a second PC |
| **UDP** | sends the decodes to the UDP server of *Settings › Reporting*, in WSJT-X format, as a separate client «… - WIDE» with the channel frequency | GridTracker and log programs |
| **ALL_WIDE file** | writes the decodes to `ALL_WIDE_yyyymmdd.TXT` (one file per day) next to ALL.TXT; files older than 30 days are deleted | archive and statistics |

The cluster server stays on even with the window closed (spots of the radio's decodes) and does not announce uncertain
lines. UDP and ALL_WIDE only concern the wideband lines. The **Extra UDP destinations** of *Settings › Reporting* do not
receive these lines.

**Example.** You use Log4OM: tick **DX cluster server, port** 7300 and in Log4OM add a cluster on 127.0.0.1 port 7300.
The NBMODES spots arrive in the Log4OM cluster window.

**Common mistakes.**

- «DX cluster server not started on port 7300»: the port is already used by another program. Choose another one.
- «Wide listening to UDP: set the UDP server in Settings › Reporting»: the UDP box does nothing until the server is
  filled in.
- With many channels the ALL_WIDE file reaches 100 MB a day: switch it on only if you need it.

### How many channels?

| PC | FT8 or FT4 | FT2 | FT8+FT4 |
|---|---|---|---|
| old (2 cores, 4 GB) | about 8 | about 4 | about 4 |
| recent (i5/i7 from 2017) | up to 20 | about 8 | — |

With two or three modes every channel is decoded in each of them: the load adds up, and FT2 costs about twice as much as
FT8. If the PC cannot keep up, the status line says «… N periods skipped: too many channels for this PC». Remove a few
channels, or go from FT8+FT4 to a single mode.

## MAP65 / QMAP / MSKMAP from the SDR

### What it is for

**MAP65** and **QMAP** are the two WSJT-X programs for wideband EME: they decode all the stations in 90 kHz at once. MAP65
reads JT65 and Q65, QMAP reads Q65. NBMODES receives the I/Q from your SDR and passes it to them, without Linrad. The
receivers are in the table below. **Linrad** keeps working as before. The idea comes from **JTSkimmer** by VE3NEA, the network format is
the one of **Linrad** (SM5BSZ).

MAP65 and QMAP are in all the NBMODES installers: 64-bit and 32-bit Windows, Linux and Mac. On 32-bit Windows, Linux and Mac
QMAP is new in this version: if you use it, let us know how it went.

### Which receivers

| Receiver | What it needs | Two antennas |
|---|---|---|
| **SDRplay** (all the RSPs) | SDRplay API 3.x | yes, with the RSPduo |
| **RTL-SDR** on USB | rtlsdr library and WinUSB driver (Zadig) | no |
| **Airspy R2, Mini, HF+** | airspy or airspyhf library | no |
| **HackRF** (receive only) | hackrf library | no |
| **SoapySDR**: Lime, Pluto, USRP, bladeRF and others | SoapySDR with the module of the receiver | yes, if it has two inputs |
| **Hermes-Lite 2, ANAN, Red Pitaya** (HPSDR protocol 1) | only the network | yes, with the models that have two inputs |
| **ExtIO DLL** (Windows only) | the DLL of the maker, 32-bit or 64-bit | no |
| **IC-7610** ([USB 2]) | Icom USB I/Q package | no |
| **TCI** (SunSDR), **rtl_tcp**, **SpyServer** | only the network | no |
| **Sound card** of at least 96 kS/s | nothing | yes, with 4 inputs |
| **Linrad** or another program | the network, as before | yes |

The libraries are installed with the software of the receiver: NBMODES does not include or download them. They must be 64-bit with the
64-bit NBMODES, 32-bit with the 32-bit one. The new receivers have been tested only with simulated ones: if you use them, let us know how
it went.

### Source and polarization at the start

When they open, MAP65 and QMAP show a small window with two choices.

- **Source**: Linrad (the default), the sound card (MAP65 only) or one of the receivers of the table. If you opened the program from
  NBMODES the source is already written and cannot be changed.
- **Polarization**. In MAP65: one antenna, two antennas horizontal and vertical (+), two at 45° and 135° (×), and which one is on the first
  channel. In QMAP, when two channels arrive: the first, the second, or their sum or difference, that is 45° and 135°. For sum and
  difference the two cables must have the same length.

If you press **Start** and touch nothing, everything stays as last time; the first time it is Linrad, with the usual ports. To stop showing
it clear **Show at every start**: it opens again from *File › Source and polarization…*, where you also see the state and the gains of the
receiver. After changing the source or the number of antennas, close and open the program again.

This way MAP65 and QMAP work with your SDR also when NBMODES is closed. Both can use the receiver chosen there at the same time. Not the
IC-7610: only NBMODES knows its frequency, so open it from here.

### Two antennas

If the receiver has two inputs, the NBMODES window shows **Two antennas, one for each polarization**. MAP65 decodes both together and finds
the polarization of every station by itself; QMAP uses the one chosen at the start. If in MAP65 the two cables are different, *Tools › Find
Delta Phi* finds the phase.

### Where it is

**Tools › MAP65 / QMAP / MSKMAP from the SDR…** It also opens from the **MAP65 / QMAP…** button of *File › SDR receive source…*.
Everything is in one window: receiver, band and the two buttons that open the programs already set.

What you choose here is only for MAP65 and QMAP: the normal reception of NBMODES stays as it is. But NBMODES opens one receiver
at a time: if you already receive from an SDR, the one chosen here is used as long as MAP65 or QMAP is open.

### Steps

1. In **Receiver** choose yours. The line below says if something is missing (the SDRplay API, the DLL, the driver) and
   where to get it: NBMODES downloads and installs nothing by itself.
2. Leave the proposed **Sample rate**: it is the lowest that is enough.
3. In **Band** choose the band and check the **Centre**: MAP65 and QMAP receive about 43 kHz below and above. With a
   transverter type its oscillator (for example 116 MHz for a 144/28 one): every band remembers its own.
4. Press **Open MAP65** or **Open QMAP**. The receiver opens together with the program and the bottom line says «Running». If
   NBMODES is transmitting, it opens as soon as the transmission ends.
5. The first time, type your call and grid in MAP65 (*Setup › Options*) or QMAP (*File › Settings*).
6. If you already used MAP65 and QMAP, set **Span** to **90** in their waterfall: they decode only the band they show.

MAP65 and QMAP show the real frequency, also with a transverter: leave their offset at 0. The receiver stays on as long as one of
the two programs is open, also with this window closed or with *Monitor* off, and turns itself off about 10 seconds later. To
send nothing at all, clear the **Send the I/Q** box.

### SDRplay

1. Install the **SDRplay API 3.x** from the sdrplay.com site. Close SDRuno and the other programs that use the receiver.
2. Choose **SDRplay RSP**, 192 kS/s. The SDRplay reaches 144, 432 and 1296 MHz by itself: leave the transverter at 0.
3. If the bottom line says «Noise too low» or «Noise too high», change LNA and gain reduction in *File › SDR receive
   source…*: they take effect as soon as you press OK.

### Receivers with an ExtIO DLL (Windows only)

1. Choose **ExtIO DLL** and with **Browse…** point to the DLL of the maker (for example `ExtIO_….dll` of HDSDR). Leave it in
   its folder: it often needs the files next to it.
2. **Both 32-bit and 64-bit DLLs** work. Almost all are 32-bit: the 64-bit NBMODES opens them with a small program of its
   own, `nbm-extio32.exe`, and you do not have to do anything.
3. **DLL window** opens the window of the DLL, where you set the gain and the antenna. If the DLL allows it, attenuator and AGC can also be
   set in the NBMODES window.
4. NBMODES keeps the settings of the DLL and gives them back the next time it opens.

### SDR connected to the IF output of the radio

If your SDR is not on the antenna but on the IF output of the radio (as a panadapter), say so once: from 1.18.0 there is the choice **The
receiver is connected to**, in the NBMODES window and in the one MAP65 and QMAP show when they start.

1. Choose **IF output of the radio** and write the **IF** in MHz: it is in the manual of the radio.
2. If a station that goes up in frequency is seen going down, tick **Inverted spectrum**.

NBMODES remembers the answer for that DLL or that receiver. The SDR stays on the IF, and MAP65 and QMAP follow the radio when you turn the
knob or change band: there is nothing to stop or confirm. If you move it a lot in the middle of a period, what was received before is
discarded, because its frequency would be wrong.

Under the choice a line says what NBMODES has read: where the receiver is, whether it covers the IF and whether the radio answers. Where the
cable goes, and whether the spectrum is inverted, cannot be read: check with a station whose frequency you know. Also:

- **CAT** must be connected. If the radio does not answer the last frequency is used, and the line says so: in that case the frequencies,
  and the spots MAP65 sends to PSK Reporter, may be wrong;
- if you open MAP65 or QMAP **without NBMODES** you write the frequency of the radio, and must change it when you tune;
- you receive only what passes the filters of the radio, often less than 90 kHz;
- while MAP65 or QMAP is open, NBMODES does not receive from the same SDR: it uses the audio of the radio.

It has not been tried with a real radio yet: if you use it, write to us how it went.

### IC-7610

1. Install the Icom USB I/Q package and the right FTD3XX.dll, as explained in **SDR sources**. HDSDR must be closed.
2. Choose **IC-7610 ([USB 2] port)**. The sample rate is fixed.
3. The IC-7610 receives only HF and 50 MHz. For 50 MHz nothing else is needed. **144 MHz and above need a transverter**:
   type its oscillator (if it is already in the *Settings* of NBMODES you find it filled in). NBMODES can stay on the frequency of
   the radio (28 MHz) or on the real one (144 MHz): MAP65 and QMAP always show the real one.
4. Keep the **Main** band of the radio near the centre: the window tells the frequency and how far you can go (about
   900 kHz below and above). If you go outside, the window says it in red. The Doppler correction that NBMODES gives to the radio is
   already taken into account.
5. **CAT** must be connected: only from there NBMODES knows where the radio is. Until the radio answers MAP65 and QMAP receive
   nothing, and the window says so in red: the frequencies would be wrong, and so would the spots MAP65 sends to PSK Reporter by
   itself. Without CAT (radio **None**) the frequency written in NBMODES counts: the radio must be there.

### TCI radio

The centre is the one of the radio (DDS) and NBMODES does not move it. At 192 kS/s the DDS can be up to 50 kHz away from the
centre, at 384 kS/s up to 146 kHz. At 96 kS/s it must be on the centre.

### MSKMAP: MSK144 across the whole band

**MSKMAP** is a separate program, like MAP65 and QMAP, but for **MSK144**. It decodes all the stations within about 88 kHz at once, also those away from the calling frequency or from the one your radio is on. It needs an SDR: the audio of the radio only carries one frequency.

1. In this same window choose the receiver and the band and press **Open MSKMAP**. If MAP65 and QMAP are closed, the receiver goes by itself where MSK144 is used: centre 144.350 on 2 m and 50.270 on 6 m. You can change it, and it is remembered separately. MSKMAP always starts again on **2 m**: for another band choose it here before pressing.
2. The band scrolls at the top, with the callsigns on their frequencies. Below are the pings, on the left, and the stations, on the right.
3. **Double-click** a station, a ping or the band: NBMODES moves to that frequency in MSK144, writes callsign and locator and gets Tx1 ready. You turn *Enable Tx* on: it **never transmits by itself**, and if you are transmitting, *Enable Tx* is on or an automatic call is armed (for example W&P) it does not move: MSKMAP says so in red.
4. **Decode from … to** narrows the range to decode: on a slow PC it uses less CPU. **All** goes back to the whole range. **Only CQ** shows only the CQs.

When MSKMAP hears a station away from your frequency, NBMODES shows it among the short notices, for example «MSKMAP: I1ABC JN45 144.362 MHz, DF +300, 5 dB». One notice per station, and a new one if it changes frequency or comes back after ten minutes. They stay in *Help › Last notices*.

**Radio MHz** is the frequency to set on the radio, on the whole kHz. **DF** is how many Hz the signal is away from 1500 Hz audio: the Doppler, plus the frequency error of the two radios. For example, a signal centred on 144.3487 is radio on 144.347 with DF +200. Double-clicking goes to the whole kHz and does not chase the Doppler. MSKMAP searches up to 500 Hz each way, like *F Tol* at its maximum: if you have narrowed it in NBMODES, a signal with a larger DF is not decoded there.

The pings also go to a file, *File › Open the log folder*. While NBMODES transmits MSKMAP does not receive. It can also be opened on its own, with NBMODES closed, choosing the receiver in the startup window; with Linrad it listens on port 50006.

### What comes back to NBMODES

- **QMAP**: with NBMODES in **Q65**, the stations appear in *Accessories › Windows › Active Stations*; a click takes the
  radio to the station, even if you typed the transverter only here. The spots to PSK Reporter have the frequency of the I/Q, even if the radio is on another band. Q65 is
  off by default: enable it in *Settings › General › Modes not yet tested on the air*.
- **QMAP, narrow signals (from 1.18).** When a Q65-60C, D, E or Q65-30C, D signal is not decoded, QMAP tries it again by itself
  looking for a narrow, almost steady tone. In simulation about 980 signals are decoded instead of 768, with none lost. It has not
  been tested on the air yet. There is nothing to switch on.
- **MAP65** sends nothing back to NBMODES: read its lines in its own windows.

### Level

NBMODES keeps the noise always at the same level, the one MAP65 and QMAP work best with. To measure the noise of Sun and
Moon tick **Fixed level**: the gain stays as it is and the meters of the two programs follow the real noise.

### Another PC

In **Computer** choose **Another one, IP address:** and type the address (for example 192.168.1.20, not the name of the PC).
On that PC open the programs yourself and choose the input from the network at 96000 Hz: port **50004** for QMAP, **50005**
for MAP65. Here NBMODES cannot know if they are open over there and always sends: when you have finished, clear the **Send the
I/Q** box.

> **Old PCs.** NBMODES needs little CPU for the I/Q output (on an i7 about 2 % of one core at 192 kS/s, 6 % with the
> IC-7610). MAP65 and QMAP are the heavy ones: MAP65 takes about 1.3 GB of RAM, QMAP 0.85 GB, and each uses a whole core
> while decoding. With 4 GB of RAM or only two cores open **one at a time**.

### Common mistakes

- **«Out of band»**: the receiver is far from the chosen band. With the IC-7610 and TCI tune the radio; with the others it
  means that NBMODES is using it for the main reception or for the wideband listening.
- **«Ready: the receiver opens together with MAP65 or QMAP»**: it is not an error, only the program is missing.
- **A receiver error in red**: fix the cable, the DLL or the driver and press **Open MAP65** or **Open QMAP** again, even if the
  program is already open: NBMODES tries again. The same goes for a receiver that stops while working, for example if its cable is
  unplugged.
- **«MAP65 is already open, but not from here»**: you have already opened one by hand. Two of them spoil each other's decodes: close
  it and press the button again.
- **The Open MAP65 or Open QMAP button is off**: the oscillator you typed is too high for the band, or the program is missing from
  the NBMODES folder and the line next to it says so: install NBMODES again.
- **MAP65 or QMAP open but the waterfall does not move**: check the bottom line of the window and, if you opened them by
  hand, that the input is the network and the port is the right one: **50004** for QMAP, **50005** for MAP65. With another port
  NBMODES does not open the receiver.
- **You also use Linrad**: clear the **Send the I/Q** box, otherwise as soon as you open QMAP it is NBMODES that takes the receiver.

The QMAP and MAP65 guides are in *Help › Quick start guides*.

# Log and network services

## The NBMODES log

The log is an **ADIF** file, as in WSJT-X. «Worked before» is read directly from it. The log window comes from the
**MSHV** log (LZ2HV), adapted.

### The log window

**File › Log › Log…** (or **Ctrl+Shift+G**) opens **«NBMODES-IC8TEM log»**.

- At the top: the **☰ Menu** button, the **Find:** box (callsign, locator, comment…) and **Fictitious log reset (UTC):**
  with a date `YYYYMMDDhhmmss`. With the fictitious reset only the QSOs from that date count as «worked»; the log does not
  change. If the date is not valid it turns red and filters nothing.
- The table: Date, Start, End, Callsign, Locator, Sent, Rcvd, Mode, Band, Freq kHz, Prop, Distance, Comment. Click on a
  heading to sort; **double click** on a row to edit it.
- At the bottom: **Edit QSO**, **Add QSO manually**, **Delete selected**, **Default sort**, **Not sent** (since 1.19), **Close**.
- Since 1.18.0 the table is sorted by **date and time together**, with the latest QSO at the top. A click on **Date**, **Start** or
  **End** sorts by date and time and does not mix the days. Only the view changes: the ADIF file stays as it is.

The **☰ Menu** contains: **Create new log (with a copy of the old one)**, **Create a copy of the log**, **Add ADIF to the
log (without duplicates)…**, **Add from QLog / Log4OM / CQRLOG / KLog…**, the exports (**Export selected in ADIF…**,
**Export all in ADIF…**, **Export in Cabrillo…**, **Export in EDI (VHF/UHF contests)…**), **Extract for one station
(OQRS)…**, **Send selected QSOs to**, **Find and delete duplicate QSOs…**, **Fill in the missing US states…**, **Log statistics by band and mode**.

**US states by band… (since 1.19.0).** The table of the 50 states, one column per band: **W** = worked, **C** = confirmed (LoTW or card).
At the top how many of the 50 you have, at the bottom how many QSOs have no sure state: for those there is the command below.

**Fill in the missing US states… (since 1.18.0, item 858).** Writes the STATE field in the QSOs with US stations that have none.
The state comes from the locator of the QSO; if the square spans several states (EN91: Ohio or Pennsylvania), the CALL3 locator
decides, only when it is in the same square. If that is not enough the field stays empty. You first see how many QSOs change and
some examples, then confirm. A state already written never changes, and a copy of the log is kept. CALL3 is right about 98 times
out of 100.

> **Protection.** If in an export you choose the log file name by mistake, NBMODES refuses: «This is the log file itself:
> choose another file name.»

### How many QSOs and grids in the mode in use

From 1.18.0 a small text says how many QSOs and how many different grids you have made in the mode in use, for example
**«FT8: 36 QSO · 21 grids»** (an idea by PA1HD). It follows the mode by itself, and is updated when you log, correct, import or
delete a QSO.

- **Where it is.** In space that was already empty: the bottom row in the compact view, the status bar in the JTDX view, the
  colour legend or the menu bar in the normal view, the top strip in the MSHV and 1024 views. It covers no button and does not
  widen the window. If there is little room it becomes **«36 · 21»**, and if that does not fit it disappears. At 1024x768 the
  compact view shows it in full, the normal and 1024 views usually in the short form, the JTDX view in full but not always, the
  MSHV view hardly ever. The numbers can always be read in the counter window.
- **With the mouse over it** you see the total of all modes and the starting date. **A click** opens the window with the choices.
- **File › Log › QSO and grid counter…** opens the same window: on or off (on by default), **Whole log** or **Since (UTC)** with
  date and time. **From now** starts counting from this minute, for example at the start of a contest. The choices are kept at
  the next start.
- **Grids** are counted by the first 4 characters of the locator: JO32cg and JO32 are the same grid. A QSO without a locator
  counts as a QSO and not as a grid.

It counts only the NBMODES log (including the Multi Answer one, if you keep it apart), not the log of another program used for
«worked before». The fictitious log reset does not change it: the counter has its own date. QSOs without a date count only with
**Whole log**. In WSPR, FST4W, Echo and FreqCal the text is not shown.

### Log copies and checks

The **File › Log** menu also has a few items taken from MSHV:

| Item | Italian name | What it does |
|---|---|---|
| Warn when calling a station already worked (band and mode) | Avvisa se chiami una stazione già collegata (banda e modo) | after a double click the status bar says whether the callsign is already in the log on that band and mode; only a warning, the call goes out anyway. On by default |
| Daily copy of the log (last 14 days) | Copia giornaliera del log (ultimi 14 giorni) | every day, and then every hour, copies the ADIF log and wsjtx.log into the `log-copies` folder (one folder per day, the last 14 are kept). On by default |
| Open the log copies folder | Apri la cartella delle copie del log | opens `log-copies` |
| Open the crash reports folder | Apri la cartella dei rapporti di crash | opens `CrashReports` |

To import a whole log from another program use **File › Log › Import QSOs**. The import works in the background: decoding and TX go on, the menu stays disabled and the status bar shows where the QSOs come from until the summary appears. With a QSO in progress or **Enable TX** on, NBMODES asks first. A QSO logged meanwhile stays in the log; if you close the program (or change configuration) halfway, the import stops without writing anything and NBMODES tells you at the next start: run it again.

The double-QSO protection (same callsign, band and mode logged automatically only once in 10 minutes) also works after a restart: at start-up NBMODES reads only the end of the log (also of the Multi Answer file with the separate log) and finds the QSOs of the last 10 minutes again.

### Options for the logged QSO

In *Settings › Reporting*, **Logging** box:

- **Log automatically**: the QSO goes into the log without the Log QSO window;
- **Distance to comments** (taken from JTDX): adds to the comment the distance between your locator and the DX's; if a
  locator is missing it adds nothing;
- **Log the dial frequency (without audio)** (off by default, idea of DK5EW): the log gets the receive dial frequency
  (for example 144.174 MHz) instead of dial + TX audio (144.1762 MHz). The same value goes to the ADIF log, UDP and the
  online logs. Satellite and crossband QSOs keep their uplink and downlink frequencies.

## Extract for one station (OQRS)

### What it is for

Many DXpeditions ask for QSL requests through a web form (**OQRS**) where you type the date, time, band and mode of each
QSO. This extract prepares them all in one go, so you make no copying mistakes.

### Where it is

Log window (*File › Log › Log…*), **☰ Menu › Extract for one station (OQRS)…**.

### Steps

1. If you like, first select a row of the station: the callsign is suggested automatically.
2. Choose **Extract for one station (OQRS)…** and confirm or type the callsign.
3. **«QSOs with K1ABC (for OQRS)»** opens with all the QSOs with that station, oldest first: date, UTC time, callsign,
   band, MHz, mode, reports.
4. Press **Copy** and paste the rows into the OQRS form, or **Save ADIF…** or **Save CSV…** if the form accepts a file.

**/P**, **/M** and **/QRP** are included too. With another prefix or suffix (for example EA8/K1ABC) the extract takes
only that exact callsign.

**Example.** You worked K1ABC three times, in FT8 on 20 and 15 m and in FT4 on 17 m. In the extract you see three rows,
press **Copy** and paste them into the QSL manager's OQRS form.

## Automatic upload to QRZ Logbook, Club Log and eQSL

### What it is for

Every time a QSO is logged, NBMODES sends it by itself to **QRZ Logbook** and/or **Club Log**, without opening other
programs.

### Where it is

**File › Log › Log upload (QRZ, Club Log)**:

- **Upload each QSO to QRZ Logbook**;
- **Upload each QSO to Club Log**;
- **QRZ Logbook API key…** (item 835, from 1.18): to enter or change the key whenever you like;
- **Club Log token…** (item 796, from 1.17);
- **Send the QSOs to LoTW by itself (TQSL)** (item 797, from 1.17);
- **Club Log DXCC status and Telegram alerts…** (see further on).

### Steps

1. Tick **Upload each QSO to Club Log**.
2. NBMODES asks for **Club Log e-mail**, **Club Log password** and **Club Log application API key**. For QRZ it asks
   only for the **QRZ Logbook API key**.
3. The credentials stay in the **system keychain** (on Windows, Credential Manager), never in the settings file. Without a
   keychain they are valid only for the session.
4. From then on every logged QSO is sent by itself. The status bar shows the result («Log upload Club Log: ok»).

### The QRZ.com key

- The API key **is not your QRZ password**. On qrz.com open *My Logbook*, choose the logbook of your callsign, then *Settings*: the
  key is there. Each logbook has its own.
- To receive QSOs from a program QRZ asks for the paid **XML subscription** (or higher). Without it, even a correct key is refused.
- From 1.18 any spaces copied along with the key are removed. With earlier versions copy it with no spaces before or after.

### Club Log with the token

Club Log shows the token **only once**, when you create it. If you lost it there is no need to find it: create a new one.

Instead of e-mail, password and API key you can use a **token** (item 796). On clublog.org open *Settings › API* and create it
(it starts with `cl_`), then paste it in **Club Log token…**. It is kept in the system keychain. To remove it open the item
again, leave the box empty and press OK: e-mail, password and API key are used again. A «Test mode» token logs nothing:
NBMODES notices, stops and tells you.

It is the same token of the **Club Log DXCC status**: if you already entered it there, the QSOs already go with the token. If
that token cannot send QSOs but e-mail, password and API key are there, NBMODES uses those. If Club Log asks to wait, the
queue waits for the whole time it says.

### eQSL

**eQSL** is turned on in *Settings › Advanced*, box **eQSL.cc**, with user, password and, if you have more than one location, the
**QTH**. From 1.19 (item 939) it uses the same queue as QRZ and Club Log: without network the QSOs wait and go by themselves, even
after a restart. NBMODES reads the answer of eQSL:

- a QSO already there counts as sent;
- if eQSL refuses user, password or location, uploading stops and **only one** warning appears. The QSOs stay in the queue and go as
  soon as you correct the box and press OK;
- every QSO goes with the location (QTH) you had when you made it.

From 1.19 (item 942) the **eQSL password** is kept in the **system keychain** (on Windows, Credential Manager) and no longer in clear in the
settings file. It is the same one for automatic upload and for **Send selected QSOs to › eQSL**; every full profile has its own.

- It is moved by itself at the first start, for all the profiles. NBMODES removes the password from the file only after reading it back from
  the keychain. If the keychain does not work it stays in the file, as before, and NBMODES tries again the next day.
- The same password is removed from the safety copies of the settings too: if you restore one, NBMODES finds it in the keychain. A
  **different**, earlier password stays in the copies of the past days, which are deleted by themselves after 7 days of use.
- To remove it completely empty the box in *Settings › Advanced* and press OK.
- A full profile deleted and then taken back from a copy of the past days comes back without the password: type it again.
- If you go back to a version before 1.19, or move the settings to another PC, you must type it again.

### LoTW by itself

With **Send the QSOs to LoTW by itself (TQSL)** (item 797, off by default; also in *Settings › Log and LoTW*) new QSOs go to
LoTW by themselves:

- TQSL must already be installed, with the certificate. When you turn the item on NBMODES asks for the TQSL station location;
- they are sent together, at most once every 30 minutes, and an upload never starts during TX or decoding; the waiting ones are in `lotw-in-coda.adi` and are not lost if you
  close the program;
- if it fails a warning appears that does not block the window. Without network NBMODES retries by itself; if TQSL refuses,
  the queue stays still until you turn the item off and on, or until the next start;
- the location is for one callsign only: QSOs made with another one (for example /P) are not sent, and the status bar says so;
- if the certificate has a password TQSL asks for it every time: after 5 minutes without an answer NBMODES gives up and warns;
- the QSOs that TQSL skips (already sent, or outside the dates of the certificate) are kept in `lotw-saltati.adi` and are listed in **Not sent**.

### How the queue works

The rules come from **Club Log Universal Listener** by IK2JUB, rewritten:

- every QSO first goes into a queue on disk (`uploads-in-coda.adi` in the data folder), so it is not lost if the network
  is down or you close the program;
- at least 5 seconds pass between two uploads; with 20 or more QSOs in the queue, Club Log receives them in batches, at
  most one every 5 minutes;
- without network, or with the service busy, the queue retries by itself with growing waits (10, 20, 40… seconds, then
  every 5 minutes);
- a QSO that the service refuses for good goes into `uploads-rifiutati.adi`, next to the queue, and is listed in **Not sent**;
- at start-up the remaining queue starts again after 30 seconds, not while the program is opening.

With **sub-profiles** every QSO is sent with its own callsign (STATION_CALLSIGN); see «Sub-profiles per callsign».

### QSOs not sent

In the log window the **Not sent** button (with the number), or **☰ Menu › QSOs not sent…**, opens the list of the QSOs refused by QRZ,
Club Log or eQSL and of those skipped by TQSL, with the reason (item 941, from 1.19). Those set aside by earlier versions are there too.

- **Send again** puts the chosen QSOs back in the queue. Nothing goes out by itself. The service must be on, otherwise NBMODES says so.
- A QSO leaves the list when the service accepts it; if it is refused again it stays, with the new reason. TQSL skips in the same way the QSOs
  already sent to LoTW and those outside the dates of the certificate: remove from the list those you know are on LoTW.
- The list is the same for all the full profiles. If a QSO was made with another callsign NBMODES asks before sending it again.
- **Remove from the list** removes it only from here: it stays in the log.
- If the QSO is wrong, correct it in the log first: it is corrected in the list too.

### QSO corrected in the log

When you correct a QSO in the log window (item 940, from 1.19):

- if it is still in an upload queue it is corrected there too, and the wrong version is not sent;
- for the other services you have on, NBMODES asks once whether to send it again. The question does not block the program;
- NBMODES deletes nothing online: remove the wrong version **by hand** on the site **before** answering Yes. On LoTW QSOs cannot be
  removed: the wrong one simply stays unconfirmed.

With **Fill in the missing US states…** there is one question for all the QSOs, and the suggested answer is No.

### Common mistakes

- **Credentials refused**: uploading stops and **only one** warning appears, which does not block the window (you may be
  on the air). The QSOs stay in the queue. To type the new credentials, **switch the menu item off and on again**.
- **«Club Log refused the QSOs of K1ABC/P»**: that callsign is not in your Club Log account. Add it on Club Log or check
  the credentials.
- **«3 QSOs refused in a row»**: usually a wrong callsign or wrong settings; uploading stops so as not to empty the queue.

### Club Log DXCC status and Telegram alerts

**File › Log › Log upload (QRZ, Club Log) › Club Log DXCC status and Telegram alerts…** opens a window with two boxes:

- **DXCC status from Club Log**: **Download the DXCC status from Club Log (at start-up and every 6 hours)**. It brings into
  NBMODES the DXCCs worked and confirmed per band, including paper QSLs and QSOs made with other programs, merged with the
  PC log for the ATNO and new-band alerts. It uses the log upload credentials (**Club Log credentials…**) or an API token.
  **Download now** button.
- **Telegram alerts**: **Send the DXCC alerts to Telegram**, with **New DXCC (ATNO)** and **new DXCC on the band**.
  Create a bot with @BotFather, send it a message once and fill in **Bot token:** and **Chat ID:** (your Telegram user
  number). Press **Test** to receive a test message. The token stays only in the keychain; **Forget token** deletes it.

How the alerts look is explained in «Colors, notifications and filters».

## Sending many QSOs together (also LoTW and eQSL)

### What it is for

To send old QSOs, or a chosen group, in one go to **Club Log**, **QRZ Logbook**, **eQSL** or **LoTW**.

### Steps

1. Open the log (*File › Log › Log…*) and select the QSOs (Ctrl+click or Shift+click). Without a selection NBMODES asks
   whether to send the whole log.
2. **☰ Menu › Send selected QSOs to** and choose **Club Log**, **QRZ Logbook**, **eQSL** or **LoTW (TQSL)**.
3. Answer the credential requests (the first time).

For **LoTW** you need **TQSL** (ARRL's TrustedQSL) installed: NBMODES looks for it by itself and, if it does not find it,
asks «Where is TQSL (TrustedQSL)?». The first time it also asks for the **TQSL station location name**, which must be
written exactly as in TQSL. TQSL signs and sends the QSOs without windows; those already on LoTW are skipped («all QSOs
were already on LoTW»).

**Example.** You made 40 QSOs at a field day. You select those rows and choose **LoTW (TQSL)**: at the end the status bar
says «signed and sent».

## Wavelog and Cloudlog

### Where it is

*Settings › Advanced*, **Cloudlog or Wavelog** box:

1. Tick **Upload QSOs to Cloudlog or Wavelog**.
2. Fill in **API URL:**, **API Key:** and choose the **Station profile:**.
3. Press **Check Connection**: green = it can upload, orange = the key is valid but read-only, red = something is wrong.
4. If you like, tick **Report live radio status** and type a **Radio name:** that is different for each instance.

### What NBMODES adds

The upload is the WSJT-X one; NBMODES adds a **queue on disk** (`wavelog-in-coda.adi`): one QSO at a time, timed retries,
no window at every error. The status bar says «Wavelog: QSO sent, 2 still queued» or «Wavelog: upload failed, 1 QSO
queued — …». The QSOs left over from last time start again 20 seconds after start-up. The key never appears in the
messages.

> **Caution.** If you already use **WaveLogGate** to upload QSOs or the radio status, leave these boxes off: otherwise the
> QSOs arrive twice.

## PSK Reporter

- **Reporting who you hear**: *Settings › Reporting*, **Enable PSK Reporter Spotting**. With `--test-mode` no spot is
  sent. With CAT control, spots are sent only once the radio has answered and given its frequency: with the radio off
  or disconnected NBMODES reports nothing, so that it does not send the frequency used last time. Right after the
  radio connects it may skip about one period. The same applies to WSPRnet. Without CAT (rig **None**) the band you
  choose counts. With direct I/Q from the IC-7610, wideband listening waits until the radio has been answering for at
  least **30 seconds** (since 1.13). If the PC has no network, since 1.13 the spots wait (the last 2048) and leave
  when it comes back: NBMODES tries again every 30-60 seconds, or at once with **Reconnect** in the **Network** row of
  the **Status** card. If you change callsign or locator in the meantime, the waiting ones are dropped: the previous
  station had heard them. With the router on but no Internet NBMODES does not notice it and those spots are lost; with
  **Use TCP/IP connection** (from the next start) it does, in a few minutes.
- **PSK Reporter map** (at the bottom of the **Tools** menu): opens in the browser the map of who has heard your callsign
  in the last 15 minutes, on the current band and mode. You need your callsign in the Settings.
- **Accessories › Windows › Who hears me (PSK Reporter)…**: the table of the countries that received you in the last half
  hour; it is explained in «Who hears me and tropo/Es alert».
- Wideband listening can also report its own decodes (see «HF wideband listening»).

### N6NU LiveCQ: EME decodes on the web

[N6NU LiveCQ](https://livecq.n6nu.org) is a public page that shows live who is being heard on EME. Turn on *Settings ›
Reporting*, **Send Q65 and JT65 decodes to LiveCQ (N6NU)** (off by default; no registration needed).

- **What is sent**: decodes in **Q65** on every band and in **JT65** from 50 MHz up. FT8, FT4 and the other modes are not
  sent: the site is not made for them. At most one line per station in each period, plus the end of the QSO.
- **Which data**: your callsign and locator, the callsign and locator received, the station it was calling, frequency,
  mode, time, dB and DT. **Anyone can see them on the site.**
- **When not**: never from recordings, never doubtful lines (with «?»), never with `--test-mode`, and with CAT control only
  after the radio has given its frequency.
- **Without getting in the way**: uploads wait for the end of decoding and of transmission. With no network there is no
  warning: NBMODES tries again by itself, less and less often (from 30 seconds to 5 minutes), and drops spots older than 15
  minutes. The first error is written in the log.
- **MAP65 and QMAP** send their own decodes by themselves, with their own settings: this box does not change them.

**Reading who is being heard.** **☰ › Accessories › Chat & Cluster › LiveCQ (N6NU)…** opens a window with the decodes of
the last hour from all stations that send them to the site, on the band in use (the latest 100 at most): time, callsign,
locator, mode, message, dB, DT, frequency, who heard it and with which program.

- Reading is **off by default**: turn on **Read from the site once a minute** at the top of the window.
- It reads only while the window is open, at most once a minute, never during decoding or transmission. Your callsign is
  not sent.
- **Double click** on a row: DX call, locator and frequency. Mode and period stay yours: look at the *Mode* column and
  change them if needed. **TX never starts**; if *Enable Tx* was on it is turned off, as with the cluster.
- If the site does not answer, the line at the top says so and NBMODES tries again less and less often (up to 15 minutes).
- Sending and reading are two separate choices: you can turn on only one of them.

## CALL3.TXT, locators and LoTW users

**File › Lists and databases** contains:

- **Update CALL3.TXT now** and **Update CALL3.TXT and LoTW every day** (on by default): downloads CALL3.TXT and the list
  of LoTW users. CALL3.TXT is built by merging, in this order, the CALL3 of **WSJT-X Improved** (DG2YCB), the EME one of
  **W7GJ** and the **JTDX** data. The previous file stays in `CALL3.bak`.
- **Fill in missing locators from G7VRD** (on by default): for decoded callsigns that are missing from CALL3.TXT, or have
  only 4 characters, it asks the public **G7VRD** service for the 6-character locator (at most 40 per minute, once a day
  per callsign) and writes it into CALL3.TXT.

The CALL3.TXT installed with the program already contains the fixed locators from IC8TEM's logs (`// [NBMODES-FISSI]`
block), vhf.csv and the JTDX call3. When a new version brings updated fixed locators, your CALL3.TXT is rewritten once by
itself, even with the daily update off; your manual entries stay above everything.

**Changed locators.** When a station transmits a locator different from CALL3 for at least 3 periods in 2 different
minutes, NBMODES updates it (station moved or portable). A small network learns from real outcomes and can only become
stricter.

**Saving and speed** (since 1.11.0). CALL3.TXT is read in a fraction of a second (before, it took a few seconds on
slow PCs) and the late phase uses the same list, without keeping a second copy of it in memory. The learned locators are
written to the file **at most once an hour** and always on closing, in the background: with a sudden power-off at most
one hour of learned locators is lost. If you close NBMODES while it is downloading the daily update, the download stops
and is done again at the next start. While NBMODES reads the callsign list again (if it takes more than one second)
the status bar shows **«Preparing the callsign list…»**.

The LoTW user options (days, date, end-of-line marker) are in «Log and LoTW» in the Settings chapter.

## FT8 band schedule

**Accessories › FT8/FT4 › FT8 band schedule** switches on the timed band change; **FT8 band schedule…** opens the
24-hour UTC table, with a band (or **No change**) for each hour. At the start of every hour NBMODES moves to the chosen
band, but **never** while you transmit, with **Enable Tx** on, during a QSO, with Multi Answer or Hunt active, or with
Monitor off: in that case it retries every minute and the status bar says «Band schedule: change to … postponed (TX or
QSO in progress)». The idea comes from the «Band scheduler» of JTDX.

**Example.** 40 m at night, 20 m from 07 to 12 UTC, 15 m from 12 to 16 UTC: you leave NBMODES listening and find the open
bands in Band Activity.

# Checking tools

These tools are for when something goes wrong, or to check that everything is in order. **None of them transmits by
itself.**

## Detailed log

### What it is for

`NBMODES-verbose.log` tells everything the program does, with times in **UTC**: the PC characteristics, every decode,
every auto-sequence, Multi Answer, Hunt and late-phase choice, every option changed (before → after), the resource
measurements. It is **the first thing to send** when something goes wrong: without the log it is hard to understand what
happened on the air.

### Where it is

In the data folder (`%LOCALAPPDATA%\NBMODES-IC8TEM`; with `--rig-name` the folder name also has that name). The easiest
way: **File › Verbose log › Open the verbose log folder**.

### The options (File › Verbose log)

| Item | Choices | Default |
|---|---|---|
| **Keep in the current file** | 1 day (older lines go to the archive), 3 days, 7 days | 1 day |
| **Keep in the archive** | 30 days, 90 days, Forever | 30 days |
| **Radio CAT in detail (larger log)** | on / off | off |
| **Open the verbose log folder**, **Open the archive folder** | — | — |

Old lines go to the `verbose-archive` folder, one file per day (`NBMODES-verbose-YYYY-MM-DD.log`). The choices take
effect **from the next start**. Since 1.11.0 the archive files older than **Keep in the archive** are really deleted,
at start and at most once a day; the current file `NBMODES-verbose.log` is never deleted. Since 1.11.0 the verbose logs (current file and archive together) **do not exceed 200 MB in all**.

After 1.12.0 (item 549) a very large log no longer slows down the start: the oldest part goes to the archive as a single
file. An archive file too large for the 200 MB limit is shortened, keeping its end, instead of being deleted whole. On
**macOS and Linux**, up to 1.12.0 the log behaved as if «Radio CAT in detail» were always on: now the choice works as on
Windows. CAT errors are always written.

Since 1.13 the log is lighter. The radio state is written only when something changes (frequency, mode, split, PTT…);
power, SWR and ALC are in a single line at the end of the transmission. The spots for PSK Reporter are in one line for each
sending. On Windows and Mac, if the memory grows by more than 50 MB while a QSO is logged, the Log window is read again or
CALL3.TXT is updated, a `MEMORIA` line says so.

> **Old PCs.** Leave «Radio CAT in detail» off: it writes every question to the radio and the file grows quickly. Switch
> it on only to study a radio problem, then switch it off.

**How to use it.** If a problem happens on the air at 13:11 Italian winter time, look for 12:11 (UTC) in the log. Useful
lines: `MULTI ANSWER`, `LOG QSO`, `FASE TARDIVA`, `TX:`, `RISORSE`, `COLLAUDO`.

## Report a problem

### What it is for

It prepares, in one click, a zip with everything IC8TEM needs to understand a problem.

### Where it is

**Help › Report a problem…**, or the **⚑ Report a problem** button in the strip at the bottom of the window (next to the
color legend).

### Steps

1. As soon as the problem happens, press **Report a problem**: a small window opens.
2. Write briefly what happened (optional) and press **OK**. Right after that NBMODES takes a screenshot of every open
   window, as it is at that moment, and then prepares the zip. With **Cancel** nothing is done.
3. The final message says where the zip is; **Open folder** shows it.
4. Send the zip to IC8TEM. **Nothing is sent by itself.**

### What it contains

- the detailed log of the **last 15 minutes**;
- the end of the **previous session** (last 300 lines): the sheet says whether NBMODES had closed properly or
  suddenly;
- the **crash reports** of the last 3 days; on the Mac also those written by macOS, in the
  `~/Library/Logs/DiagnosticReports` folder;
- the last lines of ALL.TXT;
- a screenshot of every open window;
- a sheet with version, system, callsign, radio, mode, frequency and the state of Enable Tx, Hunt and Multi Answer.

The zip goes into the **Documents › NBMODES-segnalazioni** folder, with date and time in the name.

## Create support package

**Help › Create support package…** (also `nbmodes --support-bundle`). It prepares a .zip for IC8TEM with the detailed
log, the settings **without passwords, API keys, tokens and e-mail addresses**, the log options and a description of the
PC (version, Windows, RAM, CPU, screens, sound cards, radio and ports). Since 1.11.0 the file is always called `NBMODES-support-YYYYMMDD-hhmmssZ.zip`.

Since 1.13 it also contains the **crash reports** of the last 7 days, at most 5 (on the Mac those of macOS too), and on
Windows the most recent memory snapshot under 4 MB (usually that of the last crash): it shows where the program closed. It
is the only file that cannot be filtered: NBMODES only covers the name of your user folder in it, and it may contain pieces
of what was in memory, passwords included. If you do not want to send it, clear **Include the memory snapshot of the crash
(it may contain passwords)**, under the list. It is never in the package that NBMODES prepares by itself when it does not
respond.

Since 1.19.0 the command is also **at the bottom of the ☰ menu**, in every view, and the package holds a **picture of the NBMODES window**,
as it was before opening this one. If you do not want to send it, clear **Include the picture of the window**.

1. The **«Support package»** window lists what will go into the zip.
2. With **Change folder…** choose where to save it.
3. Press **Create package**.

**Not** included: ADIF logs, WAV recordings, ALL.TXT, databases, passwords and keys. Your user folder is written as
`%USERPROFILE%`. Here too nothing is sent: you send the file yourself.

**Which one to choose?** «Report a problem» for something that has just happened (the last 15 minutes and the screenshots
matter); «Create support package» for a configuration or start-up problem.

## When NBMODES is not responding

Since 1.11.0 NBMODES watches its own window. If it stays frozen for **60 seconds** (3 minutes in the first 3 minutes
after start or with a dialog window open, 10 minutes during long operations such as the Settings or the import of an
ADIF):

1. it prepares the support package by itself and saves it on the **Desktop** (or in Documents) with a name such as
   `NBMODES-support-YYYYMMDD-hhmmssZ.zip`;
2. it opens a Windows window **«NBMODES is not responding»**: «NBMODES has not responded for … s.» and where it put the
   package, to send to IC8TEM «with a few words on what you were doing». If the radio had been asked to transmit, the
   window says so with a **WARNING**;
3. choose **Wait** (default: you give it more time, and if NBMODES recovers the window goes away by itself) or
   **Close** (NBMODES closes at once).

NBMODES never closes by itself. If the package cannot be prepared, the window says so: create it from **☰ › Help ›
Create support package…** when NBMODES works again.

## What NBMODES does by itself when something stops

Since 1.11.0 NBMODES notices many faults and puts them right by itself, without windows that block. Below is the list, with the item numbers in brackets.

### Transmission and audio

- **Program stuck while transmitting** (item 494). If NBMODES stays stuck for more than **15 seconds** while transmitting, it releases PTT and audio by itself and turns **Enable TX** off: transmission does not start again until you turn it on again.
- **Stopped audio** (item 495). If the audio stops, a warning appears after 5 seconds and NBMODES tries to open it again.
- **PC awake while Monitor is on** (from 1.19.0, Windows). While **Monitor** is on, or you transmit, the PC does not go to standby by itself; the screen can still switch off. With Monitor off the Windows settings apply again. Standby that you ask for (Start menu, lid, button) always works. On Linux and Mac the system decides.
- **After standby** (item 495). When the PC wakes up from standby NBMODES turns **Enable TX** off and reconnects radio and audio. A correction of the PC clock is not a standby and does none of this.
- **UDP port already taken** (item 495). If another program holds the UDP port, a window offers new ports or looks for other free ones.
- **CAT COM port gone** (item 499). If the radio's port disappears (for example the USB cable pulled out), NBMODES closes the CAT and stops TX; when the port comes back it reconnects by itself. TX stays off until you turn it on again.
- **Band changed with the knob** (item 499). If the radio stays on another band, Multi Answer and Hunt W&P+ stop.
- **Radio outside every band** (item 511). If the radio stays for 10 seconds on a frequency outside the amateur bands,
  for example 14.400 MHz, transmission, Multi Answer and Hunt W&P+ stop, with a message. A quick pass over the band edge
  does not count. Go back to a band and turn them on again. In FreqCal mode, which works outside the bands on purpose,
  only transmission stops: Multi Answer and Hunt W&P+ stay on. When the calibration is done, choose a band in NBMODES and
  press **Enable Tx**.

### Decoder, files and windows

- **The decoder closes** (item 496): it restarts by itself.
- **The decoder does not restart** (item 929, from 1.19.0): NBMODES tries again after 5, 15 and 60 seconds, on Windows too, and stops TX at the first failed attempt. If that is not enough it stays open: log and radio work, but it does not decode and does not transmit. Only MSK144 keeps receiving and transmitting, because it decodes without that program; if you change to another mode, TX stops. Press **Retry** in the window or in the red box. Once the decoder is running again a box tells you so, and you turn **Enable Tx** on yourself.
- **Decoder left running** (item 549, after 1.12.0): if NBMODES closes suddenly, on macOS and Linux too the decoder ends by itself within a few seconds. If one is still there at the next start, NBMODES starts anyway and does not close anyone else's programs (WSJT-X, JTDX, another NBMODES).
- **ADIF log locked** (item 496): NBMODES writes to a spare file and tries again.
- **Windows off screen** (item 496): they come back onto the screen.
- **Antivirus** (item 496). If the antivirus quarantines the decoder or one of its DLLs, NBMODES does not close: a warning says which file is missing, how to restore it (or reinstall) and there is **Retry**. While the file is missing, a fixed red text reminds you and clicking it opens the warning again. On Mac and Linux the warning tells you to install NBMODES again.
- **WSPR decoder faulty or missing** (item 928, since 1.19.0). NBMODES stays open: it stops TX and beacon, says so only once in a red box (if a file is missing it explains how to put it back) and tries again at every period. When the decoder works again the red box says so; you start TX again with **Enable Tx**. The other modes go on.
- **Fault messages and transmission** (item 651, after 1.12.0). If the decoder is missing or cannot start, if the transmit sound card fails, or if the radio fails while Settings is open, NBMODES stops transmission, Tune, Multi Answer, Hunt and call lock before opening the message. While the message is open nothing turns them on again, not even JTAlert or the footswitch. If the message ends with «NBMODES will now close.», NBMODES closes after OK. If the radio fails while Settings is closed no message opens: there is the red box and NBMODES reconnects by itself.
- **Who turns transmission on again after a fault** (item 651, after 1.12.0). If transmission was on and a fault (sound card, radio, no receive audio, window not responding) or standby turned it off, you turn **Enable Tx** on again yourself. Until then the Wait features, Hound mode and call lock do not answer by themselves, and a reply from JTAlert or GridTracker selects the callsign without transmitting. The red **Transmission stopped** box says so: «TX stays off until you press Enable Tx: a fault or standby had stopped it». If you arm call lock or **DX Call** (Wait & Call) after the fault, NBMODES answers by itself again as always.
- **Safety copy of the .ini** (item 499): NBMODES keeps a copy of the last healthy settings file (`.ini.lastgood`). If at start the file is empty, cut or damaged, it puts the copy back, keeps the damaged one with a name ending in `.rovinato-<date>` and warns you. From 1.19.0, if the copy is damaged too, it puts back the settings of the latest day with a good copy (item 930) and tells you which day they are from. Check radio and audio: what you changed later is missing.
- **Last 10 minutes of audio** (from 1.19.0, off by default): with **☰ › File › Keep the last 10 minutes of audio** NBMODES keeps the audio just received on disk, about 15 MB. **Decode the last 10 minutes again** reads it again in the waterfall and the decoder, for example after changing the decoding options: it turns TX off and goes back to listening at the end. Nothing is received while it reads. **Folder of the last 10 minutes** is for listening to them again. Changing band or mode starts afresh.
- **Settings of the past days** (item 739, from 1.14): NBMODES keeps a copy of the settings for each of the last 7 days you used it. With **☰ › File › Settings of the past days…** choose the day and press **Go back to this day…**: NBMODES closes, and when you open it again you find the radio, audio, profiles and options of that day. The log and ALL.TXT are not touched. The settings you had before stay in the same list, so you can go back to those too.
- **Full copy in one file** (item 798, from 1.17), to change PC: **☰ › File › Full copy in one file…** puts settings, log and lists in a `.zip` file. On the other PC install NBMODES and choose **Put back a full copy…**: the program closes, and when you open it again you find everything. The QSOs that were only on that PC stay in the log, and the files of before go into a folder `prima-della-copia-<date>`. Before transmitting check radio, ports and sound card. Passwords, keys and tokens are not in the copy: enter them again. The file holds personal data (callsign, locator, contacts, log): do not share it. ALL.TXT and the WAV files are not there.

### Memory, radio and log

- **32-bit version with little memory** (item 497): it frees memory and warns only once.
- **Wrong radio mode** (item 497): NBMODES puts it right by itself.
- **Radio in USB with DATA in Settings** (item 510): with Enable Tx on, NBMODES puts the radio back in DATA, at most
  twice in 10 minutes; then it stops transmitting and tells you. If your radio has no DATA mode, choose USB in
  **Settings, Radio**. To go on phone, turn Enable Tx off first.
- **ALL.TXT** (item 497): one file per month.
- **Duplicate QSO** (item 497): it is logged anyway, with a warning.
- **Disk almost full** (item 494): with less than 500 MB free NBMODES deletes the saved WAV files older than one day (never those of the last day); the verbose logs do not exceed 200 MB in all.

### Tests with --test-mode

In tests (`--test-mode`) NBMODES **downloads nothing from the internet**: not CALL3, LoTW, cty.dat, Hamlib, the samples or the DXpedition calendar. The learned locators go to `CALL3-in-attesa.txt` and to `CALL3.TXT` at closing. A `CALL3.TXT` with duplicate blocks at the end cleans itself up without losing entries; the manual, fixed and cluster entries no longer change with the spots.

## Resources (RAM and CPU)

### What it is for

It shows how much RAM and how much CPU NBMODES uses, process by process. It is useful above all on old PCs.

### Where it is

**Help › Resources (RAM and CPU)…**. The table is updated every 2 seconds.

### What you see

| Column | Meaning |
|---|---|
| Process | NBMODES and its decoders |
| RAM in use, Committed | memory in MB |
| RAM % of PC | share of the PC's total RAM |
| CPU now (1 core) | percentage of **one** core in the last 2 s |
| CPU % of PC | share of **all** cores together |
| CPU total, Threads | seconds of CPU used and number of threads |

The last row, **Total**, adds everything up. From **30 %** the value turns **red**: in the table a short peak of the
decoders is enough. The real warning instead uses the **average of the last 60 seconds**: it appears in the status bar
and in the log (`RISORSE ALLARME` line) only if the load lasts, and it clears below 25 %. Every 5 minutes the same
measurements go into the log as `RISORSE` lines, useful to compare before and after a change.

**Example.** On a PC with 2 cores you switch on dual listening and see «CPU % of PC» steadily above 30 % in red: go back
to one source only.

## Automatic updates

### Where it is

**☰ › Help › Automatic updates…** (Windows only; on Linux the window only tells you what updates NBMODES, see «Updates on Linux from the distribution update manager»).

### How it works

- NBMODES checks GitHub about 90 seconds after **every start-up** and then, while it stays open, **every 24 hours** (up
  to 1.12.0 only at start-up and at most once a day: the notice could come the day after). If GitHub does
  not answer it shows no windows and retries after **one hour**. "Check now" can always be used.
- It looks only at the **official versions** published on GitHub, never at test versions.
- The new version is downloaded by itself and checked with its **SHA-256** fingerprint: if it does not match, the file
  is discarded. While transmitting, download and check stop and resume when TX is over. The package is unpacked **only
  once** in the temporary files folder (`%TEMP%\NBMODES-IC8TEM-update`, about 250 MB); old copies are deleted by
  themselves. If the network or the disk give an error, NBMODES tries again later.
- Then NBMODES asks **"Install now?"** («NBMODES update» window). The question never appears while transmitting or on
  top of another dialog window, and it does not take the keyboard: an Enter typed during a QSO installs nothing.
  - **Install now**: when the station is idle NBMODES closes and restarts **at once** (it used to wait two minutes with
    mouse and keyboard still). If you are transmitting, **Enable Tx** is on or another window is open, a notice tells
    you what to do: turn **Enable Tx** off, close the windows and press **Install now** in **Help › Automatic updates…**
    If you do nothing, the update starts by itself after 2 minutes with station, mouse and keyboard still, with a
    notice one minute before. If **MAP65** or **QMAP** are open from the NBMODES folder, the update waits until you close them.
    Then NBMODES restarts with the same radio and the same parameters.
    Before copying, the files being replaced are set aside in the `.nbm-old` folder inside the installation: if the
    copy stops halfway (for example an antivirus locks a file), the previous version is put back and NBMODES starts as
    before. If the disk does not have enough space, the update does not start and the status bar says how many MB are
    needed.
  - The `.nbm-old` folder stays **until the first successful start** of the new version: when NBMODES has been open
    for at least a minute with its main window and no error message, it deletes the folder by itself. If the new version
    does not start, the safest way back is to reinstall the previous version from the releases page. In an emergency you
    can also close NBMODES and copy the whole content of `.nbm-old` into the installation folder, overwriting: the files
    that exist only in the new version stay there, but the previous version does not use them. Either way, when NBMODES
    asks "Install now?" again for the same version, answer **Later** and report the problem.
  - **Later**: NBMODES asks again at the next start, without downloading it again.
  - If after 4 minutes the old NBMODES is still open (for example closing is blocked by the CAT), the installation gives
    up: it copies nothing and does not start a second copy. It tries again the next time.
  - **Your settings are safe** (since 1.13, so from the next update): NBMODES sets them aside before updating. If at the
    first start they are missing, damaged or without a callsign, it puts them back by itself.

### The options

- **Check, download and verify by itself, then ask before installing**: on by default; when off, NBMODES no longer
  checks by itself.
- **Check now** checks right away; if you had answered "Later", it asks again. At the bottom you can read the installed
  version and the state.
- The window no longer has **GitHub token** and **Versions**: no user has to create or type a token, NBMODES reads
  only the official releases, without authentication. A token typed in the past is
  removed from the keychain at the first start of this version (`AGGIORNAMENTO` line in the verbose log); if you had
  created one on github.com, revoke it there (Settings › Developer settings).

> **From 1.9.0 or 1.10.0.** These versions do not see the new update package (`.nbmpkg2`): to move to the next version
> download and install the installer from the releases page **once by hand** (64-bit or 32-bit, like the one you had).
> After that, updates are automatic again. The new name protects 32-bit users, who would otherwise have taken the
> 64-bit package and NBMODES would no longer start.

> **On the air.** If you make a long QSO with Enable Tx on, the update waits: it never interrupts a transmission.

## Saved files and folder cleaning

NBMODES can save the audio of the periods (**☰ › File › Save**) and, so as not to fill the disk, delete the old files.
The cleanings are:

- **☰ › File › Save › Keep saved WAV files** › 1, 3, 7, 14, 30 days or Forever (**7 days** by default, chosen at the first
  start together with «Save all»);
- **☰ › File › Save › Maximum space for saved WAV files** › No limit, 1, 2, 5, 10, 20, 50 or 100 GB (from 1.19.0, **5 GB** by
  default): beyond that space the oldest ones are deleted, even if you chose «Forever»;
- **☰ › File › Save › Remove saved files after 30 days** (off by default).

**If you already have more than 5 GB**, the first time NBMODES deletes nothing: the red box **Saved WAV files** says how much
they take and from which day it starts, three days later. To keep them all choose **No limit**. If you change the limit or
the folder of the saved files, the warning and the three days start again. The WAV files of the last hour and the read-only ones are not touched.

**Since 1.11.0 they delete only the files that the program itself saved**, recognised by their name: `yymmdd_hhmmss.wav`,
`yymmdd_hhmm.wav` and `yymmdd_hhmm.c2`, `yymmdd_hhmmss_S.wav` (dual listening) and, for the days and for the maximum space, the pieces of
the MSK144 pings (`yymmdd_hhmmss_ss.ss.wav`). Every other file in the folder stays where it is. Before, «Remove saved
files after 30 days» deleted **all** the old files in the folder, even the ones you had put there.

The check starts one minute after start-up and then every hour (every 6 hours before 1.19.0); the detailed log says how many files it deleted and
how many it left.

> **Tip:** do not keep your own recordings in the folder of the saved files. They are safe now, but a separate folder is
> easier to find.

## Acceptance tests and station check

### Acceptance tests

**Tools › Tests and comparisons › Acceptance tests** checks writable folders, CALL3.TXT, decoders, sound cards (48 kHz
16 bit), the chosen radio and the network (LoTW, PSK Reporter, country list). It also starts by itself at the first start
of every new version. The result says «Acceptance tests: N OK, N warnings»; the details are in the log (`COLLAUDO`
lines). It changes nothing: it only reads and tests.

### Station check

**Help › Station check…** (also `nbmodes --check`) only reads, without changing settings, opening ports or closing
programs. It gives green, yellow and red lines with a short remedy, divided into **Radio and ports**, **Sound cards**,
**Other radio programs**, **Clock**, **UDP to the log programs** and **What changed?**.

1. When the station works well, press **Use the current settings as reference** (radio, ports, audio and UDP are saved,
   never passwords).
2. On the day something goes wrong, open the check: **What changed?** shows the differences from the reference.
3. **Check again** runs the tests again; **Copy the report** copies the text to send.

If you have never pressed the button, at the first normal close NBMODES saves a reference by itself. During a
transmission the check does not start (it reads ports and sound cards, and on old PCs it can freeze the window for a few
seconds): when TX is over press **Check again**. The idea comes from **Shack-Doctor** by KF0OZX; the code is written from
scratch.

### Guided test of the IC-7300 (HF)

**Tools › Guided test of the IC-7300 (HF)…** (at the bottom of the menu) is an **on-the-air** test, step by step, for
those who use an IC-7300 on HF.

- The steps: CAT via USB, reading and writing the frequency, USB-D mode, PTT via CAT, RF power, RX audio level, Tune at
  low power into the dummy load, ALC at zero, FT8 decodes on 14.074, DT of the decodes, a complete FT8 QSO with Auto Seq,
  TX watchdog, right click on Enable Tx (call lock), Split / Fake It, frequency after a band change.
- For each step the window says **What to do** and **Expected result**; you press **Passed**, **Failed** or **Skip** and
  can write a note.
- The test **never controls the radio and never transmits**: when a step needs TX, it tells you which button to press in
  the main window. Use a dummy load or a tuned antenna and low power.
- At the end the report is saved by itself; **Save report** saves it whenever you want.

There is also a separate version, **NBMODES-COLLAUDO-ARIA**, for the guided RX/TX on-the-air test with IC-7300 and
microHAM: it installs next to the normal one. The normal version does not have it.

### Complete automatic test

**Tools › Tests and comparisons › Complete automatic test…** runs by itself for a few minutes, **without a radio and
without ever transmitting** (Enable Tx is switched off): decoders (also against JTDX), LIVETROPOVHF data, updates,
windows with screenshots. At the end it prepares a report and a zip.

## FT8 decoder benchmark

### What it is for

It shows, for each FT8 period, **which decoder** found each line. It helps you understand how well each engine performs
at your station.

### Where it is

**Tools › Tests and comparisons › FT8 decoder benchmark…**

### What you see

| Column | Meaning |
|---|---|
| Date UTC, Time UTC, Band, MHz, Mode | the period |
| Decoder | *beta8* (single-thread decoder) or *multithread* |
| Total | all lines of the period |
| b8 pass 1, 2, 3 and b8 total | the three passes of the WSJT-X 3.3.0-beta8 FT8 decoder |
| SD | the SD decoder (from MSHV) |
| BP+OSD | the normal LDPC of the multithread decoder (from JTDX) |
| FT8S | the FT8S decoder (from JTDX), only during a QSO |
| Other | drift recovery, NB2, a7, a8 |

The columns follow the order in which the decoders step in. Those of the decoder not in use are on the right with «—». At
the bottom of the window there are the totals («N periods · …»). The buttons: **Refresh**, **Open CSV**, **Close**.

The same data go to the file **NBMODES-decoder-benchmark.csv** (next to ALL.TXT, it opens with Excel or LibreOffice) and
to the detailed log (`BENCHMARK DECODER` lines). Late-phase decodes are not counted here: they have their own
`FASE TARDIVA` lines.

The same submenu also has **A-priori benchmark**, for the AP decode filter (see «A-priori (AP) decodes and the a-priori
filter»).

## JTDX and MSHV in parallel

### What it is for

To compare NBMODES with JTDX or MSHV **on the same signal**, period by period, without touching their settings.

### Where it is

**Tools › Tests and comparisons › JTDX in parallel (comparison)** and **MSHV in parallel (comparison)**. They are items
with a tick.

### How it works

- **JTDX**: NBMODES starts JTDX with an instance name of its own and a **copy** of the configuration, with CAT off, VOX
  PTT (no port opened), UDP and PSK Reporter off. Your JTDX.ini is never touched. The first time, if it does not find
  JTDX, it asks «Where is jtdx.exe?».
- **MSHV**: NBMODES starts a copy of the installed MSHV, with CAT and PTT set to None; with several MSHVs on the PC it
  asks which one.
- The lines of the other program go into the detailed log, compared with those of NBMODES.
- When you remove the tick, or close the other program, everything goes back as before and the copy is deleted. If you
  leave the tick, the comparison starts again at the next start-up.

> **Old PCs.** Two programs decoding together need twice the CPU. Do the comparison for a short time, not during an
> important QSO.

# Common problems

This chapter collects the problems that happen most often, taken from the logs sent by the testers. For each one you find what you see on the screen, what to check and how to fix it. If your case is not here, go to the end: «The program closes or freezes» explains how to prepare the material to send to IC8TEM.

## First of all: where to look

NBMODES almost never opens windows that block your work. When something is wrong, it tells you in three places:

1. **The red box** above Band Activity: the time, a title in bold (for example «No receive audio» or «Rig control error») and one or two sentences on what to check. Sometimes it has links, such as «Settings» or «Find CAT settings...». It stays until you press «close»; the audio and CAT boxes disappear by themselves when the problem is solved.
2. **The Status card** in the right-hand column: rows Radio, TX, Activity, Network and Audio (plus Power, Last TX and Doppler when there is data). The Radio row also shows the automatic reconnection attempts and how long until the next one.
3. **The detailed log** (`NBMODES-verbose.log`, times in UTC): open it with **File › Verbose log › Open the verbose log folder**. It is the first thing to send when you ask for help.

> **The status bar.** The WSJT-X status bar, at the bottom of the window, is shown only in the **JTDX view**: in the other views it is hidden. The short messages that end up there (for example «Audio lost…») cannot be seen in those views: look at the red box, the Status card and the detailed log.

There is also a check that does everything by itself: **Help › Station check…** (at the bottom of the menu).

1. Open **Help › Station check…**.
2. The window shows five groups: **Radio and ports**, **Sound cards**, **Other radio programs**, **Clock**, **UDP to the log programs**, plus **What changed?**.
3. Each row is green, yellow or red; the yellow and red ones have the remedy next to them in a few words. At the bottom there is the summary, for example «12 green, 1 yellow, 0 red».
4. **Check again** repeats the test (for example after closing another program); **Copy the report** copies all the text so you can paste it into a message.

The check only reads: it does not change settings, does not open ports and does not close programs. **What changed?** compares the radio, ports, audio and UDP of now with those of a session that went well (saved at the first normal closing, or with the **Use the current settings as reference** button). It is useful when «it worked yesterday and not today»: for example it tells you that the CAT port moved from COM3 to COM5 after you changed USB socket. Passwords are never read or saved.

> The same check starts without opening the program: `nbmodes.exe --check` (with `--rig-name=name` for another instance). With `nbmodes.exe --view-cfg` you see instead where the settings, logs, crash reports and CALL3.TXT are.

## Quick table

| What happens | Where to look | Section |
|---|---|---|
| No decodes, waterfall empty or black | Status card, Audio row; «No receive audio» or «Receive audio is silent» box | No audio |
| Receive level that drops by itself, also with other programs | Status card, Audio row | Receive level that drops by itself |
| Few decodes, all DTs shifted | red «NTP» text at the bottom right; «⚠ Clock ahead/behind…» warning | Clock out of time |
| «Rig control error», frequency that does not change | red box, Status card, Radio row | The radio does not answer (CAT) |
| «CAT: missing replies» while transmitting | red box | Several programs on the same radio |
| «Band not accepted by the radio» | small warning window | Band not accepted |
| TX goes out on the wrong frequency in split | detailed log, `FAKE IT` lines | Split and TX frequency |
| Late decodes, lost periods, «Audio lost» | detailed log, Help › Resources | Slow PC |
| Enable Tx on but nothing is transmitted | red box, detailed log, «Watchdog TX» box | TX does not start or stops by itself |
| Lines with «?», «⚠», «(L)» or arriving later | annotation column | Strange or late lines |
| Buttons cut off, window bigger than the screen | View › Main window arrangement | Window that does not fit the screen |
| Club Log stopped, external log not receiving | «Log upload» small window, detailed log | Log and network services |
| The program closes or stays frozen | Help › Report a problem… | The program closes or freezes |

## No audio: no decodes

**What you see.** After 5 seconds of reception without audio the red box **«No receive audio»** appears, for example: «No audio has arrived from sound card «USB Audio CODEC» for 6 s. Check the input in Settings › Audio and that the radio or the virtual cable is sending audio.» If the source is a normal sound card, below it there is also «NBMODES restarts the sound card by itself every 5 s.» (never while you transmit). TX stops and **Enable TX** goes off: when the audio is back, you switch it on again.

**Silent audio.** Sometimes the card works and sends data, but there is no sound in it: the radio is off or its squelch is closed, the cable is unplugged, the virtual channel is the wrong one or empty, the input is muted in Windows, or Vol RX or AGC is at minimum. It also happens if Windows 10 or 11 does not let programs use the microphone (Windows Settings, *Privacy › Microphone*: desktop apps must be allowed to use it). In this case the box **«Receive audio is silent»** appears, with the source and for how many seconds it has lasted. It comes after a whole period of listening without sound, never before 20 s (65 s with one-minute periods); the time you spend transmitting, or the radio spends transmitting for another program, does not count. TX is not stopped. If the box already shows a more important error, for example the CAT one, the warning waits: it appears when that one is solved or you close it, if the audio is still silent. Meanwhile you can read its title by resting the mouse on the box. When the sound comes back the warning disappears by itself; if you close it, it does not return until the next silence. The case came from IK0NHT's log.

**What to check, in order:**

1. **Monitor** must be on (green button). Without Monitor nothing is received.
2. **Settings › Audio**: the right input. With the radio's USB cable the name is often «USB Audio CODEC»; after you change USB socket Windows may give it another number.
3. **The level indicator** in the Status card, Audio row. It shows a coloured dot, the dB and a hint:

   | Average level | Hint on screen |
   |---|---|
   | 0 dB, no sound at all | «silent: radio off, wrong or muted input?» |
   | below 10 dB | «too low: raise the receiver or sound card level» |
   | 10-20 dB | «low: a little more level would help» |
   | 20-45 dB | «OK» |
   | 45-65 dB | «high: lower it a little» |
   | above 65 dB (or peaks at full scale) | «too high: overload, lower the level» |

   If the input reaches full scale the warning «Sound card input saturated (… samples at full scale): lower the USB/AF level of the radio or the Windows recording level» also appears.
4. **Windows**: in the Windows sound settings the radio's microphone must not be disabled nor «in exclusive use» by another program.

**With an SDR or with TCI.** If you use the radio's TCI audio (Settings › Audio, «TCI audio RX») and also turn on «Receive from the SDR instead of the sound card» in **File › SDR receive source…**, the second choice has no effect. The red box «SDR receive source» says so and offers three ways: «Enable dual listening», **Tools › HF wide listening (SDR)…**, or untick «TCI audio RX». The case came from a tester with a SunSDR via TCI, who could not understand which source he was really receiving from.

**Audio lost.** If a few audio blocks are missing from an FT8/FT4 period (lost by the sound card, by USB or because the PC was busy) decoding starts anyway: in the detailed log you find the line «Decodifica con … blocchi audio (… mancanti riempiti di silenzio…)» (the log lines are in Italian: «decode with … audio blocks, … missing ones filled with silence») and, in the JTDX view, the status bar says «Audio lost: period decoded anyway with … of … audio blocks». If the period's audio arrives too late the period is skipped: in the log there is the line «Periodo perso: …» («period lost») and the message on screen gives the causes: «sound card or USB, PC too busy, or a mode/period change». If it happens often, read «Slow PC» below.

> **Common mistake.** Turning down the radio's headphone volume instead of the USB level: on many radios they are two different controls. The level that matters for NBMODES is the one of the USB/DATA (or ACC) output.

## Receive level that drops by itself

**What you see.** The level in the Status card, Audio row, goes down after a few minutes or hours (for example from «OK» to «low») without you touching anything. If it also happens with another program (MSHV, JTDX, WSJT-X) on the same PC, the cause is Windows or the sound card, not NBMODES. The case came from IK5AEQ, who saw it with both NBMODES and MSHV.

**What to check, in order:**

1. **Fixed recording level.** Control Panel › Sound › **Recording** tab › the radio's sound card (often «USB Audio CODEC») › **Properties** › **Levels**: a fixed value (for example 50) and «Microphone Boost», if present, at 0 dB.
2. **Enhancements off.** In the same window, **Enhancements** (or **Advanced**) tab: turn off all effects (noise suppression, automatic gain control) and untick «Allow applications to take exclusive control of this device». Another program (Teams, Skype, Zoom, the browser) must not be able to change the level by itself.
3. **USB power saving off.** Device Manager › **Universal Serial Bus controllers** › every «USB Root Hub» › **Power Management**: untick «Allow the computer to turn off this device to save power». Then Power Options › Change plan settings › Change advanced power settings › **USB settings** › «USB selective suspend setting»: **Disabled**.

On two different PCs (for example a laptop and a mini PC) the same settings may give different results: set them on each one. After the changes, unplug and plug back the radio's USB cable, or restart the PC.

## Clock out of time

FT8 and FT4 need the PC clock to be right within half a second. With the wrong clock decodes drop, the DTs are all shifted to the same side and the other stations do not answer you.

**What you see:**

- in the normal view, at the bottom right, the text **«NTP +0.12 s»** shows the offset from the NTP server (by default `pool.ntp.org`, change it with a right click on the text) and turns red when the offset, after removing the correction in use, is above 0.5 s; the big UTC clock of the QSO card shows only the time;
- under the header of Band Activity the red warning **«⚠ Clock ahead 1.20 s (NTP)»** or **«⚠ Clock behind … s (avg DT)»** appears. In brackets is the source of the measurement: the NTP server or the average DT of your FT8/FT4 decodes.

**How to fix it, step by step:**

1. Press **Correct … s** in the warning. NBMODES shifts its own periods (receive, transmit, time of the decodes) by the proposed correction, up to ±3 s. The Windows clock is not touched.
2. In place of the warning the text «⏱ corrected … s» stays, with the **Remove** button, which puts back the PC clock as it is.
3. If you do not want to see the warning now, press **✕**: it hides until the measurement changes.
4. With a right click on the warning choose **Correct automatically**: the correction is applied as soon as the clock is wrong by more than 0.5 s.

The correction is not saved: at each start you begin again from the PC clock. The real cure is to keep Windows synchronized, for example with Meinberg NTP or a similar program.

**Example.** IZ7NLJ switches on his portable station without internet: the PC clock is 2 s behind, NTP does not answer, but after three periods with decodes the warning says «⚠ Clock behind 2.00 s (avg DT)». One click on Correct and the QSOs start again.

> **Old PCs.** On Windows 7 the built-in time service synchronizes rarely, and between one synchronization and the next the clock can drift out of the half second. An NTP program that synchronizes often is the simplest solution.

## The radio does not answer (CAT)

**What you see.** The red box **«Rig control error»** with the cause. If the radio does not answer at all (timeout) there is also the question: «The radio does not answer: is it switched on? Are the cable and the port right? Is another program (Ham Radio Deluxe, Log4OM, N1MM...) using the radio's port?». Below it: «NBMODES reconnects by itself every 5 s; transmission stays off until you enable it again. After the first minute it tries every 30 s.» In the box there are the links **Settings** (opens the Radio tab) and **Find CAT settings...**.

**What to do:**

1. Check that the radio is on and that the cable is in the right socket.
2. Close the other programs that use the same COM port (logging programs, Ham Radio Deluxe, another WSJT-X or JTDX). A serial port can be opened by one program only.
3. If you do not know the port and the speed, use **Find CAT settings...** (also in Settings › Radio): it tries port, speed, handshake and RTS by itself, and it never transmits.
4. When the radio comes back, NBMODES reconnects by itself and the box disappears. **Enable Tx** stays off: turn it on yourself, so that no transmission starts by surprise.

### Several programs on the same radio

If the logging program must read the frequency while NBMODES controls the radio, do not use a port splitter: turn on **Tools › Servers for other programs › rigctld server for other programs (127.0.0.1:4532)** and in the logging program choose the Hamlib radio «NET rigctl» (model 2) at that address. The log reads and changes the NBMODES frequency without opening the CAT port; PTT stays with NBMODES.

With a splitter, **«CAT: missing replies»** may appear while transmitting: the radio does not answer the power and SWR readings, and the text says how many replies meant for another program arrived on the same port. Frequency and PTT keep working, but the solution is the rigctld server. If the warning does not mention another program, check the CAT cable and the radio's CAT settings.

### The radio moves by itself (since 1.17.0)

NBMODES checks that the radio stays on the frequency it asked for. If the radio moves although neither you nor NBMODES asked for it, the window **«The radio moved by itself»** appears, with the frequency before and after. The tuning knob is yours: turning it does not trigger the warning.

**When it triggers:**

- the SDR driver took the radio to the SDR frequency: once is enough;
- the radio runs away three times, with the same jump, right after a command from NBMODES;
- the radio bounces several times between two bands within a few seconds.

**What NBMODES does:** it stops the transmission, the Hunt and the other automatic functions. If the SDR driver is to blame, it stops moving the SDR (also at the next starts, with that driver) and, when it can, brings the radio back to the right frequency. Then it saves the support package and writes where it is.

**The buttons:**

- **Report…** opens an e-mail to IC8TEM, already written: attach the package and send it yourself. NBMODES sends nothing on its own.
- **Back to … MHz** takes the radio back to where it was.
- **Do not stop me again** switches this check off until NBMODES is closed. Use it if another program of yours moves the radio. It is not there when the SDR driver is to blame.

**What to check:** if another program controls the radio, close it or connect it to the rigctld server. If the SDR driver moves it, switch off **Dual listening SDR + radio**.

> If the driver has already moved the radio before NBMODES reads its frequency for the first time, the warning comes only at the next move.

### The radio was left in the wrong mode (since 1.18.0)

If another program left the radio in LSB, USB or CW, click the mode in use, for example **FT8**: NBMODES takes it back once to the mode chosen in *Settings › Radio › Mode* (item 842, IK0NHT). It does not force it all the time: if you then go to SSB or CW for a while, it stays there. It never does it while transmitting, nor with **Mode** set to **None**. It works for the digital modes and WSPR.

### Band not accepted by the radio

If you choose a band that the radio does not have (for example 144 MHz on an HF-only rig) the small window **«Band not accepted by the radio»** appears; it does not block the rest. It says which frequency was refused and offers: **Back to … MHz** (the last accepted frequency), **Retry … MHz**, **Radio settings** and **Close**. You can also change band straight away: radio control starts again by itself with the new frequency. If you use a transverter, put the offset in **Settings › Frequencies** (see «Settings»).

### Split and TX frequency

Two real cases, fixed in 1.10.0:

- **«Fake It» and radio left on the TX frequency.** With Settings › Radio › Split Operation › **«Fake It»**, sometimes (RF feedback, lost CAT packets) the radio stayed on the transmit frequency after TX. Now NBMODES notices it and sends the receive frequency again, never to a radio that is still transmitting. In the log you find the `FAKE IT: …` lines.
- **IC-9700 with Split «None».** The VFO B read at opening became the TX frequency: the CQ went out on 144.277 instead of 144.360. The defect was already in WSJT-X 3.3.0-beta8. Now the VFO B frequency is not used without split and, at PTT, a split left on in the radio is switched off.

If the radio does not confirm a frequency sent via CAT (this happened with split «Rig», because of a lost packet or RF feedback), while receiving NBMODES sends the same command again before giving an error; while transmitting it gives an error as before and switches PTT off.

## Slow PC: late decodes, lost periods

On old PCs (Windows 7, 4 GB of RAM, 2 cores) the typical symptoms are: decodes that arrive when the period has already started, answers that go out one period later, «Audio lost» warnings and a waterfall that jerks.

**What NBMODES does by itself.** With **Decode › PC power › Adapt the decoder to the PC's power** on, if decoding does not fit in time the program makes it lighter in steps: first it reduces the FT8 candidates (60 %, 40 %, 25 %) losing very few lines, then, only if still needed, it lowers sensitivity and cycles. In the log the `NBM decode load level` lines tell you which step you are on. The late phase also switches off by itself when the PC is at its limit and comes back when there is time.

**What you can do:**

1. Leave **Decode › PC power › FT8 candidate thinning (CL) › Automatic (only when the PC is at its limit)**. On a very slow PC you can fix it at 40 % (in the tests: 13 % less time for 0.2 % fewer lines).
2. The FT4 **Sensitive engine** needs no switching on or off: since 1.19 it retries only the 4 best signals left unread and costs very little.
3. Leave **View › Text with FreeType (less CPU, after restart)** on (Windows only, on by default): it draws the characters with much less CPU.
4. Close the windows you do not use (cluster, chat, maps, wide listening) and the other heavy programs, such as a browser with many tabs.
5. With a TCI radio try **Settings › Radio › «Audio at 12 kHz»**: the SDR sends a quarter of the data.
6. Open **Help › Adapt to this computer...**: it shows the processor, memory and graphics card found and what NBMODES chose as a result (decoder version, number of threads, waterfall with GPU or CPU). If free RAM drops below 500 MB the program takes a step back by itself: first the waterfall goes back to the CPU, then the FT8 decoder moves to a single thread, finally G7VRD is paused.
7. Look at **Help › Resources (RAM and CPU)…**: RAM and CPU of each process as a percentage of the PC. If NBMODES and its decoders go above 30 % of the PC's RAM or CPU on average for one minute, the line `RISORSE ALLARME` appears in the log (in the JTDX view also a warning in the status bar).

## TX does not start or stops by itself

Check these causes, from the most frequent:

| Cause | What you see | Remedy |
|---|---|---|
| **Too late in the period** | Enable Tx on, but it transmits only in the next period | normal: an automatic start after 4.5 s in FT8 (in FT4 always after 1.8 s) could no longer be decoded, so it waits for the next TX period. In FT8 your own click starts at once |
| **Watchdog expired** | TX stopped, line `WATCHDOG: TX fermata dopo …` in the log (in the JTDX view also «Runaway Tx watchdog» in the status bar) | after the set minutes without any action from you TX stops: the minutes are in the **«Watchdog TX»** box of the main window (the same value as Settings › General, «Tx watchdog:»); turn Enable Tx on again |
| **The DX is no longer heard** | TX stopped after a few calls | it is **«Stop TX if the DX is not decoded for:»** (Settings › General). With **«then wait for the DX and call again when decoded»** TX instead stays waiting and starts again by itself |
| **High SWR** | TX stopped, SWR warning | after a stop for SWR (Tools › TX power and SWR › Stop TX above SWR) nothing turns it back on by itself, not even a click in an external program connected via UDP: you must press **Enable Tx** yourself |
| **After a CAT error** | radio reconnected, TX off | turn Enable Tx on again (see above) |
| **Crossband or QO-100** | «Crossband: transmission refused» box | the text says what is missing: for example «Split Operation» off with a crossband pair, or «Free split» with a radio via CAT instead of Rig «None» |
| **Lock between instances** | line `TX BLOCCATA DA ISTANZA` in the log (in the JTDX view also the status bar) | with **Tools › Lock TX between instances…** on, another NBMODES of the same group is transmitting: TX starts as soon as the other one finishes |
| **JTTY** | grey button with a padlock | mode not yet tested on the air, off by default: on the click choose «Enable anyway (experimental)», or Settings › General › «Modes not yet tested on the air» |

> **Common mistake.** Thinking that TX is «stuck» when it is only waiting for the call lock: with a right click on **Enable Tx** (orange frame) NBMODES waits until the DX is decoded and only then calls. The **[Wait and Pounce manual](manual_wp-en.html)** explains the difference well.

**Profiles.** Changing sub-profile can also be refused, with a small «Profiles» window that says why: «Stop transmitting before changing profile», «Turn off Enable Tx and Tune before changing profile», «A QSO is in progress: finish it or clear the DX call before changing profile», «Close the Log QSO window before changing profile», «Log the finished QSO before changing profile». A full profile (radio, audio and settings) also waits for the antenna tuner, the Multi Answer, the Hunt W&P+, the call lock and an import of QSOs.

## Strange or late lines

- **AP lines that appear later.** It is the a-priori filter: AP decodes weaker than the threshold (by default −22 dB) stay in ALL.TXT until a confirmation (PSK Reporter or the same message repeated) shows them with **[PSK]** or **[BIS]**. To see the new ones at once, switch on **Bypass**: they come out in grey with **[BYP]**. Those already held can be shown from the A-priori benchmark window. Lines for you from the station of the QSO in progress always come out at once. Threshold and statistics are in **Tools › Tests and comparisons › A-priori benchmark**.
- **Lines with «(L)».** They come from the late phase, which reads the audio again during the next period. You can click them like the others.
- **Lines with «?» in grey.** In FT8/FT4 they come from the Sensitive engine (FT4) and from the late phase: they are signals that the other decoders did not read. An RR73, RRR or 73 with only «?» ends the QSO only if it comes from the station you are working and is addressed to you. If you double-click a line with «?», NBMODES treats it as a sure line; the automatic choices ignore it. In meteor scatter modes such as FSK441 uncertain lines come out grey with «?» or «⚠» and do not drive the auto-sequence. Check them before answering.
- **Lines with «(L)» and «?» (since 1.19.0).** The late phase has read a callsign that is not in the lists and that you have not heard in the last hour. Such a line used to be thrown away; now it is shown in grey if the message is of the everyday kind, the country exists and the locator lies in that country. It may be a new station or a false decode: wait to see it again before calling. It starts no automatic reply and is not sent to PSK Reporter.
- **How sure a line is (since 1.19.0).** Rest the mouse on an FT8 or FT4 line: the tooltip says **sure** (read in full by the main decoder), **good** (read by the late phase, «(L)», or with the help of what was already known, «a1», «a2»…) or **at the limit** («?» or «⚠»: check before answering).
- **FT8 dB (since 1.19.0).** The multithreaded decoder shows the same dB as WSJT-X, within about 1 dB up to +15 and 2 dB above. Before, strong signals came out much too low (a +20 read around zero) and weak ones too high: the reports you send change accordingly.
- **Lines with «⚠».** With the mouse over them, the tooltip explains: in FT8/FT4 the false decode check judges the line probably false; in the text meteor scatter modes a line with fewer than two callsigns is often noise. The line is only marked, never removed.

## Window that does not fit the screen

1. Choose **View › Main window arrangement › Automatic**: NBMODES chooses the arrangement based on the width and height of the window. If instead you choose one by hand and it does not fit, NBMODES uses the closest one that fits.
2. Below 1600×900, in **Settings › General**, Display box, set **«Screen (at next start):»** to **«Small screen (e.g. 1440x900, 1366x768)»**: slimmer buttons and fields, MS Shell Dlg 2 font at 10 points. With «Automatic (small below 1600x900)» the program decides. It takes effect at the next start.
3. To gain space try the **Compact view** (Ctrl+Shift+P) or **View › Main window arrangement › Status and receive options cards in a separate window**.

In 1.10.0 the normal view shrinks by itself down to about 600 px of control card, and at 1024×768 nothing is cut off, even in German.

## Log and network services

- **Club Log stops.** If Club Log refuses the QSOs (HTTP error 403) uploading stops and does not retry by itself, so as not to get blocked. The small **«Log upload»** window opens (it does not block the rest): «Automatic upload to Club Log stopped: Club Log refused the QSOs of …: check that the callsign is in your account, or the credentials…». It often happens with a /P or club callsign that is not in your Club Log account. Fix the account or the credentials, then turn **File › Log › Log upload (QRZ, Club Log) › Upload each QSO to Club Log** off and on again: the queue starts again (it also starts again at the next start). The QSOs stay in the queue, they are not lost.
- **QSO refused one by one.** It is set aside in the `uploads-rifiutati.adi` file and the queue goes on. If there are too many refusals in a row, uploading stops and asks you to check the callsign and the settings.
- **The logging program does not receive the QSOs via UDP.** Some logs (for example EasyLog) accept only the name «WSJT-X»: turn on **Settings › Reporting › «Identify as WSJT-X over UDP»**.

## Windows 7 and old PCs

- **The installer warns that the Universal C Runtime is missing.** On Windows 7 SP1 or 8.1 install update KB2999226 from Windows Update, or Microsoft's «Visual C++ Redistributable 2015-2022 x64», then run the installation again. Without it, NBMODES does not start. On 32-bit Windows use the 32-bit installer.
- **The «Report a problem» zip is not created.** The zip is made with PowerShell, which on Windows 7 is often too old: the final message then shows the folder with the files. Send the folder compressed by hand, or use **Create support package…**, which makes the zip by itself even on Windows 7.

## Menu items in English

The new menu items and windows of 1.11.0 (for example **Automation**, **DXpedition (Fox/Hound)**, the menu tooltips)
are in English and Italian; in the other languages they come out in English until the next round of translations. Their
place in the ☰ menu is the same: look for them with the help of this manual, or switch to English for a moment with
`nbmodes.exe --language en`.

## The program closes or freezes

1. **Decoder stuck** (the «Decode» button stays lit and no more lines arrive): press **Alt+Z**, which restarts the stuck decoder.
2. **The program closes or freezes**: when you open it again use **Help › Report a problem…** (or, in the normal view, the **⚑ Report a problem** button in the bottom strip). Write two lines on what happened; the zip contains the detailed log of the last 15 minutes, the last lines of ALL.TXT, a screenshot of each open window and a sheet with version, Windows, radio and mode. It is saved in Documents, folder `NBMODES-segnalazioni`. Nothing is sent by itself: you send it.
3. **For a problem that has lasted for days** use **Help › Create support package…**. First it shows you what it will contain: detailed log (the current one and those of the last two days), settings without passwords, keys, tokens and e-mail addresses, the crash reports of the last 7 days and a description of the PC. It does not contain ADIF logs, WAV files or ALL.TXT. The zip goes on the Desktop (you can change folder). It can also be created without opening the program: `nbmodes.exe --support-bundle`.
4. The crash reports are found with **File › Log › Open the crash reports folder**.
5. **«The decoder of the previous session is still running»** at start: NBMODES closed suddenly more than once and the old decoders have not ended yet. Wait a minute and open it again; if it still happens, restart the computer.

> **When you write to IC8TEM**, give the UTC time when the problem happened: the detailed log is in UTC and so the right spot is found at once.

# Useful shortcuts

Shortcuts save time, above all during a pile-up. The full WSJT-X list is in **Help › Keyboard shortcuts** (key **F3**); the mouse commands are in **Help › Special mouse commands** (key **F5**).

## Function keys

| Key | What it does |
|---|---|
| F1 | This manual, in the window with the search. The WSJT-X guide is in **☰ › Help** |
| Shift+F1 | Copyright notice |
| F2 | Settings (if you are at the end of the period, they open at the start of the next period) |
| F3 | Keyboard shortcuts |
| F4 | Clear DX: empties DX Call, DX Grid, the reports and the Tx1-Tx4 messages |
| F5 | Special mouse commands |
| F6 / Shift+F6 | Opens the next WAV file / decodes all the remaining files in the folder |

**Alternate F1-F6 keys.** With **Settings › General › «Alternate F1-F6 bindings»** the keys change function: F1 turns on Enable Tx and transmits Tx6 (the CQ), F2…F5 transmit Tx2…Tx5, F6 changes the choice of the «CQ:» drop-down. It is handy for those who come from other programs and work only from the keyboard.

## Transmission and QSO

| Key | What it does |
|---|---|
| Esc | Stops TX, aborts the QSO and clears the next call |
| Alt+H | Halt Tx. From the version after 1.12.0 it always works: in every language, view and window of NBMODES, even while you type in a field (before, in English, German, Spanish and other languages it opened a menu, and with the cursor in a field it typed an «h»). The exceptions are the Windows dialogs for choosing a file or a folder, and a window that blocks the program and uses the H for itself, such as Settings › Radio (the «Hardware» choice) |
| Alt+1 … Alt+6 | Switches at once to message Tx1…Tx6 |
| Ctrl+1 … Ctrl+6 | Chooses message Tx1…Tx6 for the next transmission |
| Alt+G | Generates the standard messages |
| Alt+R / Ctrl+R | Tx4 with RR73 / with RRR (RRR not in FT4) |
| Ctrl+E / Shift+E | Turns on / off «Tx even/1st» (not in Fox and Hound) |
| Alt+C | Changes the choice of the «CQ:» drop-down |
| Alt+B | Turns Best S+P on or off (FT4 only) |
| Ctrl+F | Goes to the free text message (Tx5) and clears it, in the standard messages tab |
| Ctrl+L | Looks up the callsign in the database and generates the messages (since 1.11.0 it finds the locator even beyond one million lines of CALL3.TXT) |
| Ctrl+I | Adds the DX Call to the ignore list |
| Alt+O | Changes operator |

**Example.** You call CQ, K1ABC answers and sends you R+report, but the QSO gets stuck: K1ABC repeats R+report because he did not receive your RRR. Press Alt+R to get RR73 in Tx4 instead of RRR, then Alt+4 to transmit it at once.

## Frequencies

| Key | What it does |
|---|---|
| F11 / F12 | RX frequency down / up by 1 Hz |
| Ctrl+F11 / Ctrl+F12 | RX and TX together down / up by 1 Hz (if they are the same) |
| Shift+F11 / Shift+F12 | TX frequency down / up by 60 Hz in FT8, 90 Hz in FT4 |
| Ctrl+Shift+F11 / Ctrl+Shift+F12 | Radio frequency down / up by 1 kHz |
| Ctrl+Shift+T | TX in the widest free gap: moves the TX frequency to the centre of the widest free stretch between 250 and 2950 Hz, looking at the decodes of the last 4 periods (FT8, FT4) |

## Windows, views and files

| Key | What it does |
|---|---|
| Ctrl+Shift+P | Compact view (on and off) |
| Ctrl+Shift+M | Opens the ☰ menu (in every view since 1.11.0) |
| Ctrl+Shift+G | Log window (File › Log › Log…) |
| Shift+D | Decodes the whole period again |
| Alt+Z | Restarts the stuck decoder |
| Ctrl+O | Opens a WAV file |
| Ctrl+X / Alt+X | Next file in the folder / decodes the remaining files |
| Alt+F, Alt+V, Alt+D, Alt+A, Alt+T, Alt+P | With the bar at the top (normal and JTDX views) they open File, View, Decode, Accessories, Tools, Profiles |

**If the letter of a menu also belongs to a command or to a button, the menu leaves it to them** (from the version after 1.12.0, in every language). Between two menus with the same letter, the first one has it. Alt+H halts the TX: Help opens from ☰. In Q65 Alt+A clears the list of active stations.

In the manual window (**Help › NBMODES manual…**): **Ctrl+F** goes to the search line, **Esc** closes the list of results and then the window.

## Mouse

The most used commands (the full list is in **Help › Special mouse commands**):

- **waterfall**: click = RX frequency; right click = TX frequency; right double click = both; right click on the header of the Spectrum window = lines and time;
- **decoded line**: double click = answers the station; with **Alt** held down the double click does not turn TX on;
- **Enable Tx**: right click = call lock (W&P), the station in DX Call is called as soon as it is decoded;
- **DX Call** (the button): right click = Clear DX, like the F4 key.


# Code provenance: who did what

NBMODES-IC8TEM does not come from nothing. It is a modified version of WSJT-X and contains parts, or ideas, from many
other amateur-radio programs. IC8TEM asked to put in the manual "the research on who made what", for all the code he
gave to study and to build. This chapter does that, program by program.

It has three purposes:

- **to give proper credit** to the people who wrote the code or had the idea;
- **to respect the licences**: almost everything is GNU GPL version 3, like NBMODES;
- **to help the operator understand** where a function comes from and whom to report a problem to.

> **Important.** NBMODES-IC8TEM **is not the official WSJT-X** and is not approved or supported by the WSJT Development
> Team. Report NBMODES problems to IC8TEM, **never** to the authors of WSJT-X, JTDX, MSHV or the other programs listed
> here.

## How to read this chapter

For each program you will find: the authors (with their callsign, if there is one), the licence, the project address
(only if it is written in the NBMODES documents), what was taken and where it is in NBMODES, and what was studied but
**not** taken, with the reason.

The words used to say "how much" was taken:

| Word | What it means |
|---|---|
| **Code copied** | the files of the other program are inside NBMODES, unchanged or with small fixes to build them |
| **Code ported** | the algorithm was translated from another language or adapted to NBMODES line by line, with the same numbers |
| **Idea only** | we looked at what the other program does and rewrote it from scratch for NBMODES: not one line copied |
| **Already in beta8** | the part was already inside WSJT-X 3.3.0-beta8, the base of NBMODES; IC8TEM did not add it |
| **Studied, not taken** | read and evaluated, but left out (usually because of old PCs, Windows 7 or the FT8/FT4 mode rules) |

## Where to see the credits in the program

1. Open **Help › About NBMODES-IC8TEM**.
2. Scroll the window with the mouse wheel (the text is long; the window is at most 85% of the screen height).
3. You will find, in this order:
   - **"Based on WSJT-X 3.3.0-beta8"**, with the authors of WSJT-X;
   - for each digital mode, who made the protocol, the error-correcting code and the decoder;
   - **"Code and ideas from other programs, with their authors and licences"**;
   - **"Libraries, data and services"**;
   - **"Work of IC8TEM"**;
   - **"Thanks to the beta testers"**.

The full list, file by file, is in the document `docs/PROVENIENZA.md` in the source, which is also installed in the
program's documentation folder.

### How to see on screen who decoded a line

Some lines in **Band Activity** carry a mark that tells which part found them:

| Mark | Where the line comes from |
|---|---|
| **"d"** at the end (AP annotation column) | drift recovery, FT8 only, method of MadModem (IZ6NNH); the tooltip of **Decode › Drift recovery (from 144 MHz)** ends with "Method of MadModem by IZ6NNH" |
| **"(L)"** in the AP annotation column | FT8/FT4 late phase (two sources: beta8 and MSHV) |
| **"?"** in grey | Sensitive engine, FT4 only: the best unread signals retried with OSD |
| **★** | FSK441: sum of weak pings, idea from FSK441-PLUS (GW4WND) |
| **(W)**, **(M)**, **(WM)** | MSK144 (the mark is always there, whatever the choice in **Decode › MSK144 decoders**): line found by the WSJT-X decoder, by the MSHV decoder or by both |

**Example.** You are on 144.174 MHz in FT8, you have switched on **Decode › Drift recovery (from 144 MHz)** (it is off by
default) and you are calling K1ABC, who is in the DX Call box. K1ABC arrives with strong drift and the line ends with a
"d", for example `IC8TEM K1ABC FN42 d`. The "d" tells you that the line was not found by the normal WSJT-X decoder, but
by the drift recovery ported from MadModem.

### How to recognise the parts in the source

For those who read the code:

- IC8TEM's parts are marked `NBMODES-IC8TEM`, `NBMODES` or `IC8TEM` (often `IC8TEM-Claude (date, …)`);
- files taken from others have a "Provenienza: …" (provenance) line at the top, or there is an `ORIGINE.txt` or
  `LEGGIMI.md` file in their folder (`lib/ft8var/ORIGINE.txt`, `mshv/LEGGIMI.md`);
- whatever is not marked comes from WSJT-X 3.3.0-beta8 as it was.

## The starting program: WSJT-X 3.3.0-beta8

**Authors:** Joe Taylor K1JT, Bill Somerville G4WJS, Steve Franke K9AN and the WSJT Development Group. The About window
also lists Nico Palermo IV3NWV, Uwe Risse DG2YCB, Brian Moran N9ADG, Roger Rehr W3SZ, John Nelson G4KLA, Charlie
Suckling DL3WDG, Terrell Deppe KJ5HST, David Christle KD0BTO and a long list of contributors.
**Licence:** GPLv3. **Address:** <https://github.com/WSJTX/wsjtx>.

**What was taken:** the whole starting program (**code copied**): interface, decoders and encoders of all modes,
Fox/Hound, SuperFox, MAP65 and QMAP. IC8TEM has worked on this base since 26 November 2026.

**What IC8TEM changed:** the name, its own settings and log, and all the new functions described in this manual.

Two practical consequences:

- **WSJT-X™, MAP65™ and QMAP™ are trademarks** of the WSJT Development Team. That is why the program, the executables
  (`nbmodes`, `nbmodes-decoder`, `nbmodes-wsprd`) and the installer are called NBMODES-IC8TEM. The rules are in
  **Help › Trademark policy**.
- NBMODES installers are **not** signed with the WSJT-X project certificate (SignPath): that signature is only for the
  official WSJT-X releases.

> **The rules on using the names "FT8" and "FT4".** The authors (K9AN, G4WJS, K1JT, QEX July/August 2020) ask anyone who
> uses these names to respect the protocol, not to make QSOs without an operator, to transmit several signals at once
> only within the rules of DXpedition mode, and not to use the unassigned message types. In NBMODES the on-air encoder
> is the WSJT-X one and there are no new message types. The comparison, function by function (slot Multi Answer, Hunt
> W&P+, call lock), is in `docs/PROVENIENZA.md`, point 9: some functions are marked as "doubtful" and the decision is
> left to IC8TEM.

### Who made the digital modes

Research of 12/12/2026, based on written sources (QEX and QST articles, quick-start guides, file headers). The same
lines, in short, are in the About window.

| Mode | Protocol | Error-correcting code | Decoder |
|---|---|---|---|
| FT8 (2017), FT4 (2019) | K9AN, G4WJS, K1JT | LDPC(174,91) with CRC-14, designed for FT8/FT4 | WSJT-X BP + OSD (with the preprocessing of Wu and Hadjicostis) |
| JT65 (2003) | K1JT | Reed-Solomon (63,12); encoder and Berlekamp-Massey decoder by Phil Karn KA9Q | Franke-Taylor (K9AN and K1JT), open source, replacing the old closed `kvasd` |
| JT4 (2007), WSPR (2008), JT9 (2012) | K1JT | convolutional K=32, r=1/2, brought into amateur radio by KA9Q | Fano by KA9Q; `wsprd` largely by K9AN |
| QRA64 (2016), Q65 (2021) | K1JT, G4WJS, K9AN, Nico Palermo IV3NWV | QRA codes by IV3NWV | decoder by IV3NWV (`lib/qra/`), synchronisation and averaging by K1JT |
| FST4, FST4W (2020) | K9AN, G4WJS, K1JT | LDPC (240,101) and (240,74) with CRC-24 | BP + OSD |
| MSK144 (2016) | K9AN and K1JT | LDPC (128,90) with CRC-13 by K9AN; LDPC (32,16) for short messages | belief propagation by K9AN |
| SuperFox (2024) | K1JT and K9AN | polar code (127,50) by IV3NWV | encoding and decoding by IV3NWV (`lib/superfox/qpc/`) |
| Echo | K1JT | — | extended in WSJT-X 2.6 by KA1GT, DL3WDG and K1JT |
| FSK441 (2001), JT6M (2003), JTMS and ISCAT (2010) | K1JT (WSJT) | none | in NBMODES: MSHV decoders, rewritten in C++ by LZ2HV |
| FSK315 (2015) | ND0B: FSK441 at 315 baud for 10 m | none | MSHV FSK441 decoder |
| MSKMS | first version of MSK144, with meteor scatter reports in dB, from MSHV | LDPC (128,80) by K9AN and K1JT | MSHV `decodermsk144.cpp` |
| PI4 (beacons) | Bo Hansen OZ2M (Next Generation Beacons); sync vector by Klaus DJ5HG | JT4 convolutional | Fano by KA9Q; MSHV decoder |
| FT2 (2026) | Martino Merola IU8LMC, ARI Caserta | FT8/FT4 LDPC(174,91) | in NBMODES MSHV `decoderft2.cpp` (LZ2HV) |

### What was already in beta8, coming from others

IC8TEM did **not** add these parts: they were already inside WSJT-X 3.3.0-beta8.

- the multithreaded FT8 decoder `lib/ft8var`, from JTDX (see below);
- QCustomPlot (graphs) and QDarkStyleSheet (basic dark theme), see "Libraries";
- `ALLCALL7.TXT` (callsign list, from JTDX) and `Network/eqsl.cpp` (upload to eQSL, from JTDX);
- the TCI connection (`Transceiver/TCITransceiver.*`);
- the `contrib/` folder: JPL ephemerides, LDPC code, OpenSSL licence.

### Studied, not taken

The **WSJT-X user guide** (`doc/user_guide/`) has the CC BY-ND 4.0 licence, which does not allow modified versions.
That is why NBMODES functions are described in this manual and not in the WSJT-X guide. Two files of the guide had
been touched up: this is an open question (see "Open questions").

## Decoders and LDPC

This is the most delicate part: here code from WSJT-X, JTDX, MSHV and MadModem works together.

### The FT8 and FT4 LDPC(174,91) code

**Authors:** Steve Franke K9AN, Bill Somerville G4WJS, Joe Taylor K1JT ("The FT4 and FT8 Communication Protocols", QEX
July/August 2020). **Licence:** GPLv3 (WSJT-X code).

They made the LDPC(174,91) code designed specially for FT8 and FT4, the CRC-14 check and the "hybrid" BP+OSD decoder:
first belief propagation (BP), then, if that is not enough, the OSD search. Their OSD includes the preprocessing rules
of Yingquan Wu and Christoforos N. Hadjicostis (IEEE, 2007). The underlying methods come from the literature: Robert
Gallager's LDPC codes (1962), the normalised min-sum of Chen and Fossorier, the OSD of Fossorier and Lin.

**In NBMODES:** **code copied**, already in beta8. The code and decoder files (`bpdecode174_91`, `osd174_91` and the
`ldpc_174_91_*` tables in `lib/ft8/`, with their copies in `lib/ft8var/`) are **unchanged**: IC8TEM added steps around
them, he did not touch the code. The waveforms that go on air are always the WSJT-X ones.

### The JTDX multithreaded FT8 decoder (ft8var)

**Authors:** Igor Chernikov UA3DJY, Arvo Jarve ES1JA and the JTDX team. **Licence:** GPLv3.
**Address:** <https://sourceforge.net/projects/jtdx/>.

**In NBMODES:** **already in beta8** (`lib/ft8var`). It is the FT8 decoder that NBMODES uses by default (**Decode ›
Parameters › Use multithreaded FT8 decoder**, on by default). It also contains the "SD" decoder (JTDX ft8s/ft8sd, the
same one that MSHV ported to C++): in the **"More…"** panel of the listening block it is called **"SD
decoder (MSHV)"** and it runs by itself in the QSO with the DX, always on. The **"False decode filter"** item of the
same button also uses the JTDX rules.

**IC8TEM's additions:** `nbm_apchk.f90` (consistency check of AP decodes).

### Decodium: removed from FT8 and FT4 since 1.14

Up to 1.13.0 NBMODES used two parts of Decodium 4.0 Core Shannon (Martino Merola IU8LMC and Salvatore Raccampo 9H1SR,
GPL-3.0): the superldpc decoder inside the multithreaded FT8 decoder, and the `jt9` program as third source of the late
phase. Since 1.14 they are gone, by IC8TEM's choice. Only some ideas from Decodium remain, see "Decodium (interface
ideas)".

### Drift recovery (MadModem)

**Author:** Lucian-Ioan Papadopol IZ6NNH. **Licence:** GPL-3.0 (checked on 10/12).
**Address:** <https://github.com/l-papadopol/MM>.

**What was taken:** **code ported**. The algorithm, the parameters and the DSP routines of `Ft8RxDecoder.cpp` and
`FtSyncCompute.cpp` were rewritten in C++ for the CPU only, going first through MSHV-IC8TEM (`lib/nbm_ftdrift.hpp`,
`lib/nbm_ft8drift.cpp`). Thanks to IZ6NNH also for the exchange of ideas.

**Where you see it:** **Decode › Drift recovery (from 144 MHz)** and **Largest drift searched**; in the "Decoders"
button the line **"Drift recovery (MadModem)"**. It is off by default and works only in FT8, from 144 MHz up, when the
DX (or, without a DX callsign, a signal near the RX frequency) has not been decoded. It looks for a linear drift up to
the value of **Largest drift searched** (from ±2 to ±6 Hz/s, default ±5) and marks the recovered lines with "d".

> **Old PCs.** A larger maximum drift recovers faster drifts but needs a little more time after each period. If the PC
> is slow, choose ±2 Hz/s (the previous limit).

### ft8_lib

**Author:** Karlis Goba YL3JG. **Licence:** MIT.

**What was taken:** no code. Up to 1.13.0 ft8_lib's `constants.c` was used to check the superldpc LDPC tables.

### Studies on the LDPC code made for NBMODES

Two studies, both on the bench, without secretly changing anything on air:

1. **MSK144 LDPC(128,90) against FT8/FT4 LDPC(174,91)** (8/12, `docs/LDPC-128-90-vs-174-91.md`). The real WSJT-X
   decoders were run on test words (message `K1ABC RR73; W9XYZ <KH1/KH7Z> -12`). Result: the (174,91) is 0.3-0.5 dB
   better at equal energy per bit and about 1.7 dB better at equal power (the frame lasts longer); the (128,90) with OSD
   gives more false decodes. **Not taken:** no new code for MSK144. The (128,90) stays the one of WSJT-X, MSHV and JTDX,
   so NBMODES stays compatible (IC8TEM's decision, 8/12).
2. **LDPC and superldpc parameters** (item 391, 12/12). Different numbers were tried for FT8, FT4 and MSK144 on
   synthetic and real WAV files. Result: by default **nothing changes**. From this came the **Sensitive engine
   (experimental)**, in the **"More…"** panel of the listening block. It retries only what
   the other decoders did not find: in FT4 with one more OSD pass (up to 1.13.0 also in FT8, with superldpc). Its lines
   come out with "?". Since 1.19 it retries only the 4 best unread
   signals and is always on, with no switch. The engine code is IC8TEM's.
   **Not taken:** OSD on MSK144 (it gave false lines on real pings), more BP
   iterations (no gain), different LLR scaling (more true lines, but also new false lines).

### Compound callsigns: study of JTDX and MSHV

IC8TEM asked why MSHV decodes callsigns such as 6W/IK2HKT, 7O73T or DL50SANTA and JTDX does not. The source of JTDX
2.2.159 was read (the rc9 one is not public), and the MSHV source already inside NBMODES.

- **Result of the study:** it is not the "sound" of the signal. JTDX discards more after decoding (anti-false filters),
  learns the hashes later, and in NBMODES some AP passes were off.
- **What went in (item 395, IC8TEM's code):** reports with two resolved hashes no longer hidden, "CQ" with a callsign
  ending in a digit not discarded if already heard, hash table saved to disk, AP search for the non-standard DX.
- **From MSHV, as a rule (item 261):** the QSO between two non-standard callsigns follows the rule of MSHV 2.76
  (`widgets/NbmTwoNonStd.hpp`): **idea only**, IC8TEM's code.

## Meteor scatter

### MSHV and MSHV-IC8TEM

**Authors:** MSHV is by **Hrisimir Hristov LZ2HV**. MSHV-IC8TEM is the version of MSHV maintained by IC8TEM.
**Licence:** GPLv3 (`mshv/COPYING-MSHV.txt`, `mshv/LEGGIMI.md`).
**Addresses:** <https://sourceforge.net/projects/mshv/> and <https://github.com/ic8tem/MSHV-IC8TEM>.

**What was taken (code copied):** the `mshv/` folder, from the sources of MSHV-IC8TEM 34 (that is MSHV 2.76.7 by LZ2HV
with IC8TEM's changes):

- decoders and generators of the meteor scatter modes JTMS, FSK441, FSK315, ISCAT and JT6M;
- the MSHV MSK144 decoder (also MSKMS), Q65, and FT8/FT4/FT2 for the SDR channels;
- message packing and the meteor scatter display.

They are built into a separate library, `mshvms`. IC8TEM fixed what was needed to build them (clang, ARM64) and
extracted from MSHV, without the windows, the astronomical calculation (`nbm_mshv_astro.cpp`) and the TX generator
(`nbm_ms_txgen.*`). Inside `mshv/` there is also lookup3 by Bob Jenkins (`nhash.cpp`, public domain) and a piece of
Boost that came with MSHV.

**Ideas only, rewritten for NBMODES:** the ping display, the FSK441 and JT6M sequences, the log (from the HvLogW window
of MSHV-IC8TEM), the echo Tx Shift, the import of MSHV settings, and above all the idea and the limits of **Multi
Answer** (the NBMODES Multi Answer code is IC8TEM's).

**Where you see it:**

- **Decode › Mode**: FSK441, JTMS, ISCAT, JT6M, MSKMS;
- **View › Meteor scatter display** and **View › Main window arrangement › MSHV view**;
- **Decode › MSK144 decoders** (Automatic (WSJT-X + MSHV), WSJT-X + MSHV (double decode), WSJT-X only, MSHV only);
- **Tools › MS macros (as MSHV)…**;
- **File › Import settings from WSJT-X / JTDX / MSHV…**;
- **Tools › Tests and comparisons › MSHV in parallel (comparison)**: it runs the MSHV already installed on the PC
  alongside (it is not included in NBMODES).

**MSHV settings taken as ideas (study of 11/12):** ping thresholds per mode ("S Limit" for JTMS, ISCAT and JT6M, item
220), a line for periods with no decodes (222), daily copy of the log and export of the settings (223), ALC and power
warnings (224), optional "Send 73 after RR73" (225), "QSO already made" warning (229).

**Studied, not taken:**

- "switch TX back on when the callsign returns": it switches TX on without the operator (FT8/FT4 rules);
- MSK144 RX equalisation (item 221): removed after the review, because MSHV uses it only in real-time decoding;
- sound card latency and buffer, software correction of the input level: NBMODES uses Qt audio, no advantage;
- **native FlexRadio audio** (VITA-49, written for MSHV by VU2CPL): we chose to use the SmartSDR DAX as normal sound
  cards (see "SDR and radios"); the direct connection will be done only if a tester with a Flex tries it.

**Example.** In an FSK441 QSO on 144 MHz between IZ7NLJ and IK0NHT, the pings are decoded by LZ2HV's FSK441 decoder
(code copied); the ping display is IC8TEM's on an MSHV idea; the line with ★ comes from the sum of weak pings, an idea
from FSK441-PLUS.

### Tools against MSK144 noise (UHSDR and WDSP)

They are in `mshv/HvDecoderMs/hvmsknoise.h`, written for MSHV-IC8TEM and arrived with the `mshv/` folder.

- **Linear-prediction blanker:** **code ported** from `alt_noise_blanking()` of the UHSDR (mcHF) firmware by **Michael
  Wild DL2FW**, GPLv3 licence. IC8TEM rewrote it in double precision, in plain C++ and with a robust threshold.
- **Impulse blanker:** **idea only**, from the NB2 of WDSP by **Warren Pratt NR0V**, GPLv2 or later licence.

### ZAP and NB2 filters of the «Signal» row

They are the **ZAP** and **NB2** buttons of the listening block (item 467). The code is written for NBMODES (`lib/nbm_blank.f90`, `lib/ft8_decode.f90`, `lib/nbm_mscleaner.cpp`); only names and ideas are taken from other programs:

- **NB2** (blanks the pulses, in FT8, FT4, Q65 and MSK144): **idea only**, from the NB2 noise blanker of WDSP by **Warren Pratt NR0V**, GPLv2 or later licence. The «with and without» second pass in FT8, FT4 and Q65 is an idea of MSHV-IC8TEM (by IC8TEM, on MSHV by **Hrisimir Hristov LZ2HV**). The optional linear prediction repair follows the UHSDR blanker by **Michael Wild DL2FW**, GPLv3 (the MSK144 blanker above has his ported code).
- **ZAP** (removes steady carriers, in MSK144): **idea only**, from the ZAP of the old WSJT by **Joe Taylor K1JT** and the WSJT Development Group, GPLv3 licence.

### FSK441-PLUS

**Author:** Nythbran23 / GW4WND. **Licence:** MIT. **Address:** <https://github.com/Nythbran23/FSK441-PLUS>.

**What was taken:** **ideas only** (item 150, from `accumulator.rs` and `demod.rs`), rewritten in C++ in
`widgets/NbmFsk441Accum.hpp`, with alignment and thresholds redone for the MSHV FSK441 decoder:

1. **sum of weak pings**: several short pings from the same station in the same period are added together; the line
   comes out with ★;
2. **QSO constraint**: if my callsign and the DX callsign are known, the characters of the QSO messages are favoured
   (the weights 2.5 and 0.15 are those of FSK441-PLUS).

The sum is on by default.

## SDR and radios

### VU2CPL: JTDX-VU and mshv-macos-port

**Author:** Manoj Kumar R VU2CPL. **Licence:** GPLv3.

**What was taken:** **ideas only**. The NBMODES TCI connection reconnects by itself as in JTDX-VU ("robust TCI",
`Transceiver/TCITransceiver.cpp`, `Transceiver/NbmTciLink.hpp`), plus other basic functions. Two MSHV files for macOS
(`mshv/mac_complex_shim.h`, `mshv/mshv_thread_helper.h`) probably come from his macOS port: they have no author and no
licence written in them (this is an open question).

### Icom IC-7610: I/Q from the [USB 2] port (ic7610ftdi)

**Author:** Christoph Berg DF7CB. **Licence:** MIT. **Address:** <https://github.com/df7cb/ic7610ftdi>.

**What was taken:** **the protocol** (CI-V commands on the USB pipe), rewritten in `Audio/NbmSdrIcomD3xx.cpp`. Since
1.12.0 the installer contains FTDI's FTD3XXWU.dll, Icom's USB I/Q package and, on Linux, libftd3xx.so; with Icom's
driver and 64-bit NBMODES the 64-bit FTD3XX.dll is still needed (see «IC-7610 direct: the FTD3XX.dll must have the same
bits as NBMODES»).

**Study of the IC-7610 on 6 m (12/12):** double listening (50.313 and 50.323 FT8) and triple listening (also 50.280
MSK144) from a single I/Q stream. It can already be done with wideband listening and the second channel; it still has to
be tried with the real radio and the CPU load still has to be lightened for old PCs. No code taken from other programs.

### Icom LAN (wfview and kappanhang)

**Authors of the material consulted:** wfview by Elliott Liggett W6EL, Phil Taylor M0VSE and contributors (GPLv3);
kappanhang by Norbert Varga HA2NON (MIT).

**What was taken:** **no code**. The network packet format of Icom radios is not documented by Icom: it was used as
these two free projects describe it. The header of `Audio/NbmIcomLan.hpp` also thanks AetherSDR (its IcomProtocol part,
GPLv3) and, for the IC-7300MK2 notes, PiRO / IC7300MK2_Lan_Splitter by Simon S53ZO and contributors. The core of
`Audio/NbmIcomLan.*` comes from MSHV-IC8TEM, written by IC8TEM.

### Linrad

**Author:** Leif Åsbrink SM5BSZ.

**What was taken:** **only the idea** of the noise blanker: work on the wide I/Q, before the channel filter, where a
pulse is still short and much higher than the noise floor. The code (`Audio/NbmSmartBlanker.hpp`) is IC8TEM's.

**Where you see it:** **File › SDR receive source…**, check box **"NB-smart: remove short impulse noise from the I/Q
(Linrad style)"**.

The **I/Q output for QMAP/MAP65** also uses the Linrad UDP packet format, the same one that WSJT-X QMAP and MAP65
already know how to receive (`Network/LinradPacket.hpp`).

### JTSkimmer

**Author:** Alex Shovkoplyas VE3NEA. **Licence:** GPL-3.0. **Address:** <https://github.com/VE3NEA/JTSkimmer>.

**What was taken:** **ideas only**, rewritten in C++ without copying lines (items 392-394, chosen by IC8TEM on 12/12).
JTSkimmer is written in C# for .NET 7 and runs only on Windows 10/11 with OpenGL 3.3: that is why the code could not be
taken as it is.

| JTSkimmer idea | Where it is in NBMODES |
|---|---|
| pause SDR decoding during your own TX | **File › SDR receive source…**, "Pause the SDR channels on the radio band while transmitting" (on by default) |
| ppm correction, calculated from the shown tone and the true tone of a signal | same window, **"Frequency correction"** and **"Calibrate…"** (`Audio/NbmSdrCal.hpp`) |
| noise blanker threshold | same window, "Noise blanker" … "threshold" |
| mode column, colours and alerts of wideband listening | **Tools › HF wide listening (SDR)…** |
| DX cluster server, UDP and decode file | same window, **"Send to other programs:"** (`widgets/NbmSpotFormat.hpp`, `widgets/NbmWideFeeds.hpp`) |
| MAP65 / QMAP / MSKMAP from the SDR | **Tools › MAP65 / QMAP / MSKMAP from the SDR…** (`widgets/NbmMap65Window.cpp`, `Audio/NbmIqOut.hpp`) |
| MSK144 on the wideband channels | wideband frequencies, for example "50.260 MSK144" (MSHV decoder) |

**Item 380** (13/12, TCI I/Q at 96 kHz) also took JTSkimmer as inspiration: the second channel and the wideband channels
already come out at 12 kHz, filtered, and the period time is taken from the arrival of the I/Q blocks. Ideas only,
IC8TEM's code (`Audio/NbmSdrInput.cpp`, `Audio/NbmTciIq.cpp`).

**Studied, not taken**, with the reason:

- Airspy and RTL-SDR over USB: they need new DLLs and drivers and a lot of CPU (RTL-SDR can already be used with
  rtl_tcp);
- dockable panels: they would mean redoing all the views;
- OpenGL 3.3 waterfall: the graphics cards of old PCs often do not have it;
- one `jt9.exe` process per channel: too much RAM on 4 GB (NBMODES uses the MSHV decoders already inside the program).

### FlexRadio: the DAX (MSHV study)

The study (item 280) looked at how MSHV handles FlexRadio sound cards. **Choice:** no fake entries in the sound card
list. In **Settings › Audio**, with a SmartSDR FlexRadio rig selected, the **"Use DAX"** button appears: if you press it,
it selects the slice's DAX RX and the DAX TX. By itself the program changes nothing (IC8TEM's code,
`widgets/NbmFlexDaxLogic.hpp`). It has never been tried with a real Flex.

### Other SDR programs used by NBMODES (not included)

| Program | Author | Licence | How NBMODES uses it |
|---|---|---|---|
| SDRangel | Edouard Griffiths F4EXB (<https://github.com/f4exb/sdrangel>) | GPLv3 | separate program, controlled through its API |
| rtl_tcp | osmocom (rtl-sdr) | GPLv2 | separate program, NBMODES receives the stream over the network |
| SDRplay API, ExtIO DLLs | the manufacturers | their own | not included, loaded only if installed |
| FTD3XXWU.dll and libftd3xx.so (FTDI D3XX), Icom USB I/Q and CP210x packages | FTDI, Icom, Silicon Labs | their own (proprietary) | included since 1.12.0 next to the program, see «IC-7610 direct» |

## Log and network

### Club Log Universal Listener

**Author:** IK2JUB. **Licence:** MIT.
**Address:** <https://github.com/ik2jub/Club-Log-Universal-Listener>.

**What was taken:** **ideas only** (item 152, from the Uploader class of `clublog_listener.pyw`), rewritten in C++/Qt in
`widgets/NbmLogUpload.*` and `widgets/NbmLogUploadPolicy.hpp`:

- if Club Log rejects the credentials, uploading stops with a single warning and the queue stays on disk;
- at least 5 seconds between two uploads;
- with 20 or more QSOs in the queue they are sent in batches, with at least 5 minutes between two batches (IK2JUB goes up
  to 5000 QSOs per batch, NBMODES stops at 1000 for slow lines);
- after a server error it retries with a growing wait.

**Where you see it:** **File › Log › Log upload (QRZ, Club Log) › Upload each QSO to Club Log**.

### WaveLogGate (Wavelog)

**What was taken:** **only the idea** (item 203, 10/12): QSOs for Wavelog/Cloudlog stay queued on disk (file
`wavelog-in-coda.adi`) and are retried by themselves when the network or the server comes back. IC8TEM's code
(`widgets/NbmWavelogQueue.hpp`); the actual upload is the one in `Network/Cloudlog.cpp`.

### AetherSDR (two ideas)

**Author:** KK7GWY. **Licence:** GPLv3.

**What was taken:** **ideas only** (items 153 and 154, 10/12), IC8TEM's code:

- **support package** (`widgets/NbmSupportBundle.*`): **Help › Create support package…** prepares a .zip file with the
  verbose log, the .ini file without passwords, keys and e-mail addresses, and information about the PC, to send to
  IC8TEM when there is a problem. Before creating the zip it shows the list of what it contains;
- **POTA spots** (`widgets/NbmPota.*`): in the **DX cluster** window the **"POTA"** button (off by default) adds the park
  activators, on a green background.

### NBMODES log

The log (**File › Log › Log…**) is IC8TEM's, based on the idea of the MSHV-IC8TEM log window (HvLogW).

### Network services used (not included)

PSKReporter (Philip Gladstone N1DQ), Club Log, QRZ.com (XML and Logbook), HamQTH, DX Summit, DM4X cluster and other DX
clusters (DXSpider, AR-Cluster, CC Cluster), ON4KST chat, LoTW (ARRL), eQSL, G7VRD locators, aircraft data from
adsb.fi (with OpenSky as backup), DXpedition calendar (DXCAL by KK7DS, from the NG3K announcements). Each one has
its own terms of use; the operator enters the credentials.

## Interface and way of working

### JTDX (behaviours and translations)

**Authors:** UA3DJY, ES1JA and the JTDX team. **Licence:** GPLv3. **Address:** <https://sourceforge.net/projects/jtdx/>.

**What was taken:**

- **ideas only, rewritten** (no files copied): decode colours and filters, notifications, auto-sequence rules, locator
  window, band schedule, DX Summit spots, import of settings and colours (`widgets/NbmNotify*`, `NbmJtdx*`,
  `NbmGridWindow`, `NbmBandSchedule`, `NbmDxSummit`, `NbmWantedCall`, `logbook/NbmLists.hpp`, `logbook/NbmFilters.hpp`,
  `models/DecodeHighlightingModel.cpp`);
- **translations copied**: the entries of the `translations/wsjtx_*.ts` files with the comment "JTDX 2.2.160-rc9" come
  from the JTDX translators (French, Portuguese, Brazilian Portuguese, Swedish, Turkish, Estonian, Croatian, Latvian and
  part of the other languages), imported with `tools/import-jtdx-translations.py`.

**Where you see it:** **View › Main window arrangement › JTDX view**; **File › Import settings from WSJT-X / JTDX /
MSHV…**; **Tools › Tests and comparisons › JTDX in parallel (comparison)**, which runs the JTDX already installed on
the PC alongside.

**JTDX 2.2.160 settings taken as ideas (study of 11/12).** The 2.2.160 sources are not public (GitHub stops at 2.2.159).
The setting names and texts of the rc9 program were compared with the 159 source. What went into NBMODES, rewritten:

- **"Stop TX if the DX is not decoded for:"** (Settings › General, item 250);
- sequencer limits, waiting if the DX answers someone else, directional CQs (251);
- filters: "<...>" callsigns, unknown DXCC, only CQ and RR73 (252);
- **Decode › FT8/FT4: decode only inside the radio RX filter** (253);
- TCI: TX audio delay (254) and **"Audio at 12 kHz"** (from rc8);
- US state in the log (255), AGC saved per band with TCI (256);
- **Tools › QSY message...** (260), QSO between two non-standard callsigns (261), **Tools › PSK Reporter map** (262).

**Studied, not taken:**

- automatic calling of CQs by priority: it would make QSOs without an operator (FT8/FT4 rules);
- JTDX JT65 decoder: rare mode, already excluded;
- S-meter in S units: NBMODES does not read the S-meter;
- JTDX FT4 decoder: tried and rejected (item 53).

### WSJT-Z

**Authors:** SQ9FVE and contributors (SpudGunMan, sblanchard, alanmimms). **Licence:** GPL-3.0 (checked on 10/12).
**Address:** <https://github.com/sq9fve/wsjt-z>.

**What was taken:** **ideas only**, rewritten in `widgets/NbmHunt.*`: Pounce, priority queue, Auto CQ, Auto Answer, Auto
Call Next, PSKReporter priority, alternation, session limits, quick RR73; Callsign info; the "Mauve" colour of the theme.

**Where you see it:** **"Hunt W&P+"** button and **View › Appearance › Theme › Mauve**. The rules are explained in the
"Hunt W&P+" chapter and in the separate **[Wait and Pounce manual](manual_wp-en.html)** (**Help › NBMODES manual…**).

> **Warning.** For Auto Call Next and Auto CQ of the Hunt there is a "strong doubt" with respect to the FT8/FT4 rules:
> the QSO can start without the operator starting it. NBMODES has protections (stop for inactivity, QSO limit,
> watchdog), but the final decision is IC8TEM's.

### Decodium (interface ideas)

Some **ideas** came in from the **Decodium study** (11/12), rewritten by IC8TEM for Qt 5 and Windows
7 (`widgets/mainwindow_decodium.cpp`, `widgets/NbmDecodiumIdeas.hpp`):

- **Tools › Calibrate ALC with Tune…** (item 230);
- automatic RX volume and saturated input warning (231);
- **"Higher priority for NBMODES and its decoders"** in **Settings › Extras** (232);
- **"Search the settings (e.g. PTT, serial port, UDP)…"**, a box in the **Settings** window (233);
- **File › Decode history (ALL.TXT)…** (234);
- today's DXpedition calendar (235), extra UDP destinations (236), RR73 repeated to the weak station (237).

**Studied, not taken:** the QML interface with Qt 6.11 (it does not run on Windows 7), the GPU animated map, SSTV and
HamDRM, the panels for FlexRadio, amplifiers and tuners, Auto CQ (QSOs without an operator), "Neural Sync / Turbo
Feedback" (they are OSD and more LDPC iterations: NBMODES already has OSD), weather telemetry, remote TX
commands.

> **Old PCs.** Decodium needs Qt 6.11 and therefore at least Windows 10. That is why only the ideas were taken from
> Decodium, rewritten for Qt 5.15: this way it also works on Windows 7 with 4 GB.

### sBITX by VU3EXH (five ideas)

**Author:** VU3EXH (sBITX firmware, functions page of his repository). **Licence:** not clear: that is why **only the
ideas** were taken and the code was written from scratch by IC8TEM (items 181-185, 10/12,
`widgets/mainwindow_sbitx.cpp`).

- **Tools › TX in the widest free gap** (also Ctrl+Shift+T and the ◀▶ button next to ▲▼): moves the Tx frequency to the
  centre of the widest free stretch between 250 and 2950 Hz, looking at the decodes of the last 4 periods (FT8 and FT4).
  Only when you ask for it, never by itself;
- SNR trend in the Multi Answer and Hunt W&P+ queue;
- **Accessories › Windows › Missed CQs…** window: who called CQ and is not in the log on that band;
- SWR protection: in **Settings › Radio**, check box **"Halt Tx when SWR stays above"** with the threshold and the
  seconds (off by default);
- **View › Appearance › Waterfall and spectrum drawing › Hide fixed carriers (learned mask)**: drawing only, off by
  default.


**Studied, not taken:** the ROBO/HUNT mode, which makes QSOs without an operator (FT8/FT4 rules).

## Libraries

| Library | Authors | Licence | How it is used |
|---|---|---|---|
| Qt 5.15 | The Qt Company | LGPLv3 | dynamic libraries installed next to the program |
| Qt translations (`translations/qtbase/`) | The Qt Company and translators | LGPLv3 / GPLv2+ | files copied |
| Hamlib 4.7.2 | The Hamlib Group (<https://hamlib.github.io>) | LGPL 2.1 or later | dynamic library for rig CAT |
| FFTW 3 | Matteo Frigo and Steven G. Johnson | GPLv2 or later | FFT calculation |
| Boost | various authors | Boost Software License 1.0 | static library |
| QCustomPlot | Emanuel Eichhammer | GPLv3 | graphs, already in beta8 |
| QDarkStyleSheet | Colin Duquesnoy and contributors | MIT; images CC BY 4.0 | basic dark theme, already in beta8 |
| Inter fonts | The Inter Project Authors (Rasmus Andersson) | SIL Open Font License 1.1 | fonts inside the program; the licence text (`fonts/LICENSE-Inter.txt`) is installed in the documentation folder |

## Data

| Data | From whom | Notes |
|---|---|---|
| `CALL3.TXT` | NBMODES version by IC8TEM, merging CALL3 from WSJT-X Improved (DG2YCB), W7GJ (EME) and JTDX, with G7VRD locators | **File › Lists and databases › Update CALL3.TXT now** |
| `ALLCALL7.TXT` | JTDX | already in beta8 |
| `cty.dat` | Country Files by Jim Reisert AD1C | conditions in `cty.dat_copyright.txt` |
| `state_data.bin` | JTDX team | US states by locator, GPLv3 |
| LoTW user list | ARRL | **File › Lists and databases › Update CALL3.TXT and LoTW every day** |
| G7VRD locators | G7VRD | **File › Lists and databases › Fill in missing locators from G7VRD** |
| PSKReporter reports | Philip Gladstone N1DQ | network service |

These data remain the property of their respective authors.

## Open questions

These are points written in `docs/PROVENIENZA.md`, point 8, that IC8TEM still has to decide. No code has been changed
for these reasons.

1. **WSJT-X user guide** (CC BY-ND 4.0): two files touched up for NBMODES; they can be put back as in beta8.
2. **`mshv/Hv_Lib_DirectX90c/dsound.h`**: a Microsoft header that came with MSHV, not used: it is better to remove it.
3. **macOS files** in `mshv/`: no author or licence, probably by VU2CPL.
4. **"YA-NEC" style** (`style/*.png`) and **YA-GT** (where the files of the other programs are, `NbmSettingsImport`):
   origin not written.
5. **ft8_lib**: if the LDPC tables had also been copied (and not only checked), YL3JG's MIT notice would be needed.
6. **Club Log**: it would be better for NBMODES to have its own API key.
7. **SuperFox**: IV3NWV's polar code tables say they are granted only for WSJT-X. NBMODES uses them as MSHV does
   (IC8TEM's decision of 12/12); if IV3NWV asks, they will be removed.

## Summary table

| Program or code | Authors | Licence | What | Where in NBMODES |
|---|---|---|---|---|
| WSJT-X 3.3.0-beta8 | K1JT, G4WJS, K9AN and WSJT Development Group | GPLv3 | code copied: the whole starting program | everywhere |
| LDPC(174,91) code, CRC-14, BP+OSD | K9AN, G4WJS, K1JT | GPLv3 | code copied, unchanged | `lib/ft8/`, `lib/ft8var/` |
| JTDX (ft8var, ALLCALL7, eQSL, state_data.bin) | UA3DJY, ES1JA, JTDX team | GPLv3 | already in beta8 (ft8var, ALLCALL7, eQSL); state_data.bin: data copied | multithreaded FT8 decoder, US states |
| JTDX (behaviours, rc9) | UA3DJY, ES1JA, JTDX team | GPLv3 | ideas only | colours, filters, auto-sequence, JTDX view, items 250-262 |
| JTDX 2.2.160-rc9 translations | JTDX translators | GPLv3 | code copied (texts) | `translations/` |
| JTDX-VU, mshv-macos-port | VU2CPL | GPLv3 | ideas only | robust TCI |
| MSHV / MSHV-IC8TEM | LZ2HV / IC8TEM | GPLv3 | code copied | `mshv/`: MS modes, MSHV MSK144, SDR channel decoders |
| MSHV (behaviours) | LZ2HV | GPLv3 | ideas only | Multi Answer, ping display, log, items 220-229 |
| Decodium (ideas) | IU8LMC | GPL-3.0 | ideas only | items 230-237 |
| MadModem | IZ6NNH | GPL-3.0 | code ported | drift recovery |
| ft8_lib | YL3JG | MIT | table check only | — |
| UHSDR | DL2FW | GPLv3 | code ported | MSK144 blanker |
| WDSP | NR0V | GPLv2+ | idea only | MSK144 blanker and NB2 button |
| WSJT (ZAP) | K1JT and WSJT Development Group | GPLv3 | idea only | ZAP button |
| WSJT-Z | SQ9FVE and contributors | GPL-3.0 | ideas only | Hunt W&P+, Mauve theme |
| F5UKW | F5UKW | — | ideas only | Hunt W&P+ |
| JTSkimmer | VE3NEA | GPL-3.0 | ideas only | items 380 and 392-394, wideband and SDR |
| AetherSDR | KK7GWY | GPLv3 | ideas only | support package, POTA spots |
| sBITX (firmware) | VU3EXH | not clear | ideas only | items 181-185: TX in the free gap, missed CQs, SWR, carrier mask |
| Linrad | SM5BSZ | — | idea only (and UDP format) | NB-smart, I/Q output |
| ic7610ftdi | DF7CB | MIT | protocol | IC-7610 I/Q |
| wfview, kappanhang (also AetherSDR, S53ZO) | W6EL, M0VSE and contrib.; HA2NON | GPLv3; MIT | protocol as documented | Icom LAN |
| FSK441-PLUS | GW4WND | MIT | ideas only | FSK441 ping sum (★) |
| Club Log Universal Listener | IK2JUB | MIT | ideas only | Club Log upload |
| WaveLogGate | Wavelog project | — | idea only | QSO queue for Wavelog/Cloudlog |
| SDRangel, rtl_tcp | F4EXB; osmocom | GPLv3; GPLv2 | separate programs, not included | SDR sources |
| Hamlib, Qt, FFTW, Boost | see "Libraries" | LGPL / GPLv2+ / BSL | libraries | — |
| QCustomPlot, QDarkStyleSheet | Eichhammer; Duquesnoy | GPLv3; MIT | already in beta8 | graphs, dark theme |
| Inter fonts | Rasmus Andersson and the Inter authors | SIL OFL 1.1 | fonts included | interface |
| CALL3, cty.dat, LoTW, G7VRD, PSKReporter | DG2YCB, W7GJ, JTDX, AD1C, ARRL, G7VRD, N1DQ | data | data and services | lists and databases |

## Everything else is IC8TEM's work

Everything that is not in this chapter is the work of **IC8TEM** (GPLv3 licence), written since 26 November 2026 with
the help of Claude (Anthropic). Among the main parts: Multi Answer with simultaneous slots, the late phase, Hunt W&P+
(his own code on WSJT-Z ideas), the call lock, the automatic Hound, the views and arrangements, the themes, the
filters, TCI, SDR reception and wideband listening, FT8 Activity, the Sensitive engine, the sub-profiles, the adaptation
to old PCs and the translations.

The full list, file by file, with the licences, the open questions and the comparison with the rules on the FT8 and FT4
names, is in the document **`docs/PROVENIENZA.md`** in the source.

> **If you find your own work in NBMODES without proper credit**, write to IC8TEM: it will be corrected.

# Credits

NBMODES-IC8TEM is free software (GPL-3.0) by **IC8TEM**, based on **WSJT-X 3.3.0-beta8** by K1JT, K9AN, G4WJS and the WSJT Development Group. It contains code and ideas from other free programs, among them JTDX, MSHV, Decodium, MadModem, WSJT-Z and JTSkimmer, as well as libraries and data such as Qt, Hamlib, FFTW, cty.dat (AD1C) and CALL3.TXT.

Who made what, for each digital mode and for each piece taken from other programs, with authors and licences, is explained in the «Code provenance: who did what» chapter. The same list is in **Help › About NBMODES-IC8TEM** and, file by file, in `docs/PROVENIENZA.md` of the source.

Everything else is the work of **IC8TEM**, written with the help of Claude (Anthropic): among other things Multi Answer with simultaneous slots (the same idea as Hristo, LZ2HV), late phase, Hunt W&P+, views, filters, TCI, themes, SDR reception, FT8 Activity, automatic Hound and call lock.

**Authors of the «Signal» row filters** (item 467): for **NB2**, Warren Pratt, NR0V (WDSP), Hrisimir Hristov, LZ2HV (MSHV), Michael Wild, DL2FW (UHSDR); for **ZAP**, Joe Taylor, K1JT, and the WSJT Development Group (WSJT). Ideas only: the code is written for NBMODES.

**Special thanks** to Pierluigi, IK0NHT (ex IU0DHV); Giuseppe, IK7FPV; Johan, IW2DNI; Fabio, IZ7NLJ.

**Thanks to the testers**: Davide, IU2SLB; Erwin, DK5EW; Davide, IW1DQS; Tamara, IU1TKT; Ivan, IZ0JNY; Cristian, IU6PPX; Giuseppe, IT9FTP; Luigi, IZ8DSX; Simona, IU5HIU (tests and programs on Linux); Giacobbe, IC8FAX; Claudio, IU8RYQ; Mario, IU1DOF; Mauro, IK0CHU; Emiliano, IK3BNO; Luca, IK5AEQ; Simone, IZ0BTV; Angelo, IK3JLT; Francesco, IZ7AUH; Carmelo, IT9RWB; Maurizio, IU1MJS; Claudio, IV3DXW; Paolo, IW1ACL; Fabrizio, IZ1DNQ; Gaetano, IK0LYL; Gianni, IU8MHG; Stefano, IK2JUG; Salvo, IT9SVJ; Oreste, IZ8EDJ; Luca, IZ5MMT; I2SVA; Rick, DV6YDG; Carlo, IZ1KGY; Massimo, I5MZY; Felipe, CE3SX; Paolino, IK6BFH; IK4ICZ; Steffen, DD0VF; Davide, IZ8ESX; Francesco, IK0XBX; Andrea, IW0QOX; Mario, IC8AIK.

**Ideas for QO-100**: PA1HD (RX frequency in the log computed with the RX audio, TX frequency in the Log QSO window, QSO and grid counter by mode; ideas rewritten for NBMODES).

And to all the radio amateurs who try the test versions and send their logs.
