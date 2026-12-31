---
title: "NBMODES-IC8TEM — Wait and Pounce"
subtitle: "Dedicated manual · version 1.13.0 · December 2026"
lang: en
toc-title: "Contents"
---

# What Wait and Pounce is

**Wait and Pounce** (W&P) means: you listen to the band, wait for an interesting station to call **CQ** and answer it at once. It is the way of working of those who hunt DX and new countries instead of calling CQ.

NBMODES-IC8TEM has four commands that work this way. They look alike, but they are not the same thing:

| Command | What it waits for | Enable Tx | Modes | How many times |
|---|---|---|---|---|
| **W&P** (button) | the first suitable CQ, chosen by **«CQ:»** | must be **off** | FT8, FT4, FST4, Q65, MSK144 (and the MSHV MS modes), JT65, JT9 | **once**: after the choice it turns off |
| **Call lock** (right click on Enable Tx) | **one** given callsign, the one written in DX Call | turns on by itself when it fires | those where the double click works | stays armed until the QSO is logged |
| **Wanted** (automatic call) | the CQ of a station in your Wanted lists | must be **already on** | FT8, FT4 | every time a Wanted station calls CQ |
| **Hunt W&P+** | the CQs worth most (DXCC, grid, band…), plus whoever answers your CQ | it turns it on and off itself | FT8, FT4 | continuously, up to the QSO limit |

This manual explains mainly the **W&P button**, then the options that go with it, and at the end the other three commands.

> **Do not mix up W&P and Multi Answer.** **Multi Answer** is for when **you call CQ** and many answer: it queues them and works them one after the other (or together, in slots). W&P is the opposite: **the other station** calls CQ and you answer. Hunt W&P+ and Multi Answer cannot be on together: turning one on turns the other off.

> **A note on names.** Commands are written as they appear in English: *Menu › Submenu › Item*. In another language the names change but the position stays the same. Since 1.11.0 all the menus are inside **☰**: «Accessories › …» means «☰ › Accessories › …». The general manual is in **☰ › Help › NBMODES manual…**.

# Before you start

Check these settings once. The default value is in brackets.

1. Station **callsign and locator** in the Settings. Without a callsign the Tx1–Tx6 messages cannot be composed; without a locator distances («CQ: Max Dist», «DXCC+Dist») cannot be computed.
2. **Settings › General › Enable Wait features** (*on*). When off, the W&P button turns grey and cannot be turned on; if it was on, it turns off.
3. **Auto Seq** on (in the JTDX view it is called **AutoTX**). Without Auto Seq the **«CQ:»** drop-down disappears and W&P chooses nobody.
4. **«CQ:»** other than *CQ: None* (*CQ: None*). It is the rule W&P uses to choose whom to call: see the chapter «The choice: the CQ: drop-down».
5. **Tx watchdog** (*6 minutes*), in **Settings › General** and, in the normal view, in the command row at the bottom. It stops transmitting if you touch nothing for that time.
6. Optional, also in **Settings › General**, below the watchdog: **Stop TX if the DX is not decoded for** (*never*), **Pause while the DX works another station** (*off*), **Directed CQ only if for me** (*on*). They are explained in the chapter «Options that work with W&P».

**Q65 and JT65 are off by default** (not yet tested on the air): to use them, W&P included, unlock them in *Settings › General › Modes not yet tested on the air*.

# The W&P button

## Where it is

It is a single command: the button is the same in every view and the menu item has the same check mark. On in one view, it is on everywhere.

- **Normal view**: bottom right, in the command row, just before **Hunt W&P+** and its ⚙.
- **Compact view** and **MSHV view**: in the top strip; if the window is narrow the button disappears: use the menu. In the **1024 view** (since 1.12.0) there is no button: use the menu.
- **JTDX view**: to the right of **SkipTx1**, together with **DXCC…**; if the window is narrow the two buttons move below the button grid.
- **Menu**: in **☰ › Automation › Wait and Pounce**, after Multi Answer and Hunt W&P+, and in **Accessories › FT8/FT4 › Wait and Pounce**. Next to it is the **Answer to CQ (CQ:)** choice, useful where the «CQ:» drop-down is not visible, for example in the JTDX and 1024 views.

The button exists only in the modes with automatic answer to CQ: **FT8, FT4, FST4, Q65, MSK144** (also the MSHV MS modes: MSKMS, FSK441, JTMS, ISCAT, JT6M), **JT65, JT9**. In WSPR, FST4W, Echo and JT4 it is hidden.

![Normal view, right after the choice: W&P (green) next to Hunt W&P+ and its ⚙; W&P took the CQ of F5RXL from the WSJT-X sample file, Tx1 is ready and Enable Tx is red. Taken in test mode, without transmitting (Italian interface).](wp-img/wp-scelto-normale.png){width=640}

![The ☰ › Automation submenu: Multi Answer, Hunt W&P+, Wait and Pounce, Answer to CQ (CQ:), «answer everyone» and Locators and DXCC… (Italian interface).](wp-img/wp-menu.png){width=420}

![JTDX view: W&P and DXCC… to the right of SkipTx1; higher up the Wanted box (Hunt W&P+) and AutoTX; on the left 1 QSO and Ans. B4 (Italian interface).](wp-img/wp-vista-jtdx.png){width=640}

## How to use it, step by step

1. **Turn Enable Tx off.** W&P arms only with TX off.
2. Choose **«CQ:»** (for example *CQ: First*).
3. Press **W&P**. The button turns **green** and **Enable Tx** turns **orange**: W&P is armed and waiting.
4. As soon as a suitable CQ is decoded (according to «CQ:» and the filters), NBMODES does what a double click on the line would do: it puts the callsign in **DX Call**, prepares the messages, moves the Rx frequency to that station and **turns Enable Tx on** (red). It transmits in the right period, as with the double click.
5. About **3 seconds** after the choice W&P **turns itself off**. In those 3 seconds, with the «Max Dist», «Max dB», «Min dB» and «DXCC+Dist» rules, a better CQ from the same decoding round can still take the place of the first one.
6. If the DX **answers you**, the QSO goes on with the normal auto-sequence, up to the log.
7. If the DX **does not answer**, after about **6.2 periods** (in FT8 about 93 seconds, i.e. 3 or 4 calls: the wait starts when the CQ has been decoded, and a transmission already started still ends normally) Enable Tx turns itself off. The watchdog, or **Repeats without answer** if shorter, can stop it earlier.

![Compact view: W&P button green at the top right; W&P took the CQ of F5RXL and Enable Tx is red (Italian interface).](wp-img/wp-armato-compatta.png){width=520}

W&P is **single-shot**: it answers one CQ and then turns off. To wait for the next one, press **W&P** again (with Enable Tx off), or use the option below.

## Stays armed (from 1.19.0)

The option **Wait and Pounce stays armed after each station** (**☰ › Automation**) is off by default. When on, W&P does not stop at the first station:

- after a **QSO** it waits for the next CQ;
- if the station **does not answer**, it insists for the number of **Repeats without answer** (no longer for 6.2 periods, in FT8 and FT4), then waits for another CQ;
- if the station **works another one** on your TX frequency, it stops calling and calls again at the station's next CQ;
- stations **already worked on the band** are skipped, unless **Bypass** is on.

The W&P button stays green while it calls too; a click turns it off without stopping the transmission in progress. It turns itself off when the calls without a QSO fill the **watchdog** time (with 6 minutes in FT8: 12 transmissions; every QSO restarts the count), with Halt, when Enable Tx is switched off, after an error or when mode or band change. Stay at the radio: in this way the program transmits by itself several times.

## What the click does, case by case

| Situation at the click | Result |
|---|---|
| «CQ: None» | stays off; a tooltip asks you to choose another «CQ:» item. In the views where the drop-down is not visible, the warning appears on the W&P button (on Enable Tx, if the button is not visible) and, in the JTDX view, also in the status bar, with the menu path (**☰ › Automation › Answer to CQ (CQ:)**) |
| Enable Tx on | stays off; warning «Wait & Pounce: turn Enable Tx off first.» |
| Enable Wait features off, or Fox mode | button grey, it does not turn on |
| W&P already on | it turns off |
| Everything in order | it turns on (green); if **Best S+P** (FT4) was armed, it is cancelled |

## What turns W&P off

- a second click on the button or on the menu item;
- the choice of a station (3 seconds later, see above);
- **Halt Tx**, or switching Enable Tx off;
- turning **Enable Tx** on by hand (here too after 3 seconds);
- a **double click** on a line: your choice wins over W&P's;
- typing by hand in the **DX Call** box;
- a click on one of the **Tx1–Tx6** messages or on the radio buttons next to them;
- **Alt+G** (generate messages) or **Ctrl+L** (looks up the locator in `CALL3.TXT`) with a DX Call typed;
- **Stop** of the receiver (Monitor off);
- a line selected by another program through UDP (for example JTAlert);
- switching **Enable Wait features** off.

The **right click on Enable Tx**, which armed W&P in WSJT-X 3.3, is the **call lock** in NBMODES (see below). W&P turns on only with its button or from the menu.

# The choice: the «CQ:» drop-down

The **«CQ:»** drop-down (in the normal view next to Auto Seq; in every view also in **☰ › Automation › Answer to CQ (CQ:)** and **Accessories › FT8/FT4 › Answer to CQ (CQ:)**) tells W&P **which** CQ to take. **Alt+C** also changes it, moving to the next item (in a few languages, Italian among them, that key presses a button instead). Without the mouse there is also the menu (**Ctrl+Shift+M**), or **F6**, which moves to the next item if the box **Alternate F1-F6 bindings** in **Settings › General** is on (but then F1–F5 transmit).

| Item | Whom W&P chooses | Whom it skips |
|---|---|---|
| **CQ: None** | nobody: W&P does not turn on | — |
| **CQ: First** | the first decoded CQ that passes the filters | only those hidden or ignored by the filters (a station worked before is **not** skipped) |
| **CQ: Max Dist** | among the CQs with a locator, the farthest one | those already in the log; those calling CQ without a locator |
| **CQ: Max dB** | the strongest signal | those already in the log |
| **CQ: Min dB** | the weakest signal | those already in the log |
| **CQ: DXCC+Dist** | first a new DXCC, then a new DXCC on the band, then a callsign new on the band; on a tie the farthest | those already in the log |

«Already in the log» here means that the callsign appears in the program's QSO log (`wsjtx.log`, plus the Multi Answer files when its log is separate), on any band. The check is on the text of the log: a callsign contained in a longer one counts as already in the log (K1AB is skipped if K1ABC is in the log). With **Multi Answer** on, «DXCC+Dist» works like «First».

The same drop-down also applies when **you call CQ** with Auto Seq: if several stations answer in the same period, it picks whom to answer with the same rule.

## Lines W&P never takes

- lines **hidden** or **ignored** by the filters (**Filters** window, *Hide* and *Ignore* rows). The filters by **country (DXCC), grids, continents and only new** of the same window count for W&P, Best S+P and the Hunt only if the pill **Wait and Pounce** (or **only for W&P and CQ: First**) is on, and never for the **always pass** words; when both are off, as by default, W&P can also call a station that those filters hide (the pill works from the version after 1.12.0: before, it had no effect). The continents do not hide a station whose country NBMODES does not know (`/MM`, `/AM`, a new prefix), so W&P can call it: if you do not want it, switch on **unknown DXCC** in the Filters window (it has no effect in the meteor scatter modes). **Ignore stations worked before on band** applies when W&P is armed or Enable Tx is on: a station already worked on the band is not called (from 1.10.0 in every mode; in 1.9.0 only in MSK144). In the JTDX view the **Ans. B4** button is the opposite of this box (on = answer also stations worked before). The **ignore list** applies only if its pill is on in the *Ignore* row or in the *Hide* row (by default both are off). With **Bypass** on, the pills of the *Hide* row and **Ignore stations worked before on band** do not count; in the meteor scatter modes the *Hide* row never counts. The **ignore list** pill of the *Ignore* row always counts. The **worked before** and **worked today** pills of both rows do not apply to whoever answers your CQ when Hunt's «answer all» is on;
- **directed CQs not for you**, if *Directed CQ only if for me* is on (it is by default);
- lines of the **late phase** (with **(L)** in the annotation column): they arrive when the period has already begun and only drive the QSO in progress;
- doubtful meteor scatter lines (with **?** or **\***) and FSK441 free-text messages;
- in **SWL mode** (listening only) W&P stays asleep;
- in **Full Duplex**, while you are transmitting.

# Options that work with W&P

All in **Settings › General**, unless written otherwise.

## Enable Wait features

*On by default.* It is the main switch of the WSJT-X «Wait» features (Wait & Pounce, Wait & Call, Wait & Reply). Off: W&P does not turn on and, if it was on, it turns off.

## Directed CQ only if for me

*On by default* (since 1.9.0, an idea from JTDX). W&P, Hunt W&P+ and the automatic answer to CQ skip the CQs that are not for you:

- **CQ to a continent other than yours**: «CQ NA …» if you are in Europe;
- **CQ DX from your own continent**: «CQ DX …» from a European, if you are European;
- **CQ with a frequency**: «CQ 145 …» (the other station listens elsewhere).

If the continent is not known, the rule does not block. Other words after CQ (POTA, TEST, country prefixes…) do not block. The **double click** is always free: you can call whoever you want. In the verbose log: «W&P: "CQ NA …" e' un CQ direzionale non per me».

## Pause while the DX works another station

*Off by default* (since 1.9.0, an idea from JTDX). On: while you call the DX (Tx1 or Tx2, he has not answered you yet) and he sends a message to another station, you **do not transmit** in that period; **Enable Tx stays on** and you resume by yourself when he ends that QSO (RR73, 73 or a new CQ) or after 4 periods without hearing him with the other station.

- It works only in **FT8, FT4 and FT2**, with Auto Seq on, without Multi Answer and outside special operations (Fox/Hound, contests…).
- With a DX working **in multiple slots** (MSHV Multi Answer, «A RR73; B <DX> -nn» messages, or two different stations in the same period) the pause does not fire for 9 periods: otherwise you would hardly ever transmit.
- With W&P, every skipped period **extends** the wait for the answer by two periods, so the pause does not take calls away from you. Hunt W&P+ and Wanted also do not count the skipped period as a call.

## Stop TX if the DX is not decoded for

*Default «never».* In FT8/FT4/FT2 with Auto Seq: if the DX you are calling is not decoded at all (not even towards others) for that many receive periods in a row, Enable Tx turns off and the callsign stays. The smallest useful value is 2 (the arrows jump from «never» to 2). It differs from *Repeats without answer*: this one notices a DX that has vanished (QSB, QSY, QRT).

## Repeats without answer

*4 by default; «then CQ» off.* Only in FT8/FT4/FT2 with Auto Seq, without Multi Answer and outside special activities (Fox/Hound, contests). After that many repeats of the same message without an answer the TX stops (with **then CQ** on: the DX is cleared and it goes back to CQ). 0 = never.

## Tx watchdog

*6 minutes by default.* It stops transmitting if you touch nothing for that time; 0 = off. It can also be set in the command row of the normal view.

## Disable Tx after sending 73

When on, the TX turns off after the 73 (or a free text). In the JTDX view it is the **1 QSO** button.

# The other «Wait and Pounce» commands

## Call lock: right click on Enable Tx

To wait for **one** given station (for example a DXpedition you cannot hear yet):

1. write the callsign in **DX Call**;
2. **right click on Enable Tx** (in every view). The button gets an **orange border** and «Waiting for …» appears at the bottom. With the box empty a tooltip asks for the callsign first.
3. As soon as that callsign is decoded **as the sender** (even if the filters hide it), the call is prepared as with the double click and the TX starts.
4. If it does not answer, it calls at most for the **watchdog** time (with 6 minutes in FT8: 12 transmissions), then turns the TX off and **goes back to waiting**: it stays armed. While the call lock is calling, *Repeats without answer* do not count.
5. If it answers, the QSO goes on with the auto-sequence.

It turns off when the QSO with that callsign is logged, with **Halt Tx** or with another right click. With Fox/Hound, Multi Answer or Hunt W&P+ on, firing does not touch their TX: it keeps waiting.

## Wanted: automatic call

**Accessories › FT8/FT4 › Wanted (W&P) and DXpedition lists…**: lists of callsigns, prefixes (with `*`), DXCC entities and locators; matching lines get their color. The **Call a Wanted station automatically when it calls CQ (only with Enable Tx already on and no QSO in progress)** box (*off by default*) makes NBMODES answer the CQ of a wanted station, like the JTDX autocall:

- only in **FT8/FT4**, only with **Enable Tx already on** (it never turns it on: the opposite of the W&P button), with no QSO in progress, while you call CQ or call nobody;
- never with Hunt W&P+ or Multi Answer on;
- among several wanted stations calling CQ in the same period it chooses the strongest; a station already worked on the band is not called; directed CQs are respected (CQ DX only from another continent, CQ with a continent only from yours; POTA, SOTA, WWFF, IOTA and QRP are fine);
- at most 3 calls (fewer if the watchdog is shorter); if it does not answer, or answers someone else, it is dropped, it goes back to CQ (or turns the TX off) and it is not called again for 10 minutes.

With the **Remove an entry from the Wanted list when its QSO is logged** box (*on by default*) a worked wanted station is removed by itself (prefixes with `*` stay).

## Hunt W&P+

**Hunt W&P+** (ideas from the WSJT-Z forks, rewritten) is W&P «always on»: it chooses by itself whom to call among the CQs, calls it, answers who calls you, calls CQ when nobody is there, counts the QSOs. It works **only in FT8 and FT4**.

- It is turned on with the **Hunt W&P+** button (normal view, next to W&P; green dot = on), from **☰ › Automation › Hunt W&P+**, and in the JTDX view with the **Wanted** box.
- Options: the **⚙** button next to it, or **☰ › Automation › Hunt W&P+ options…**.
- While it is on, a status line shows the target, the criterion, the QSOs of the session, Auto CQ and listening.

![The Hunt W&P+ options (⚙), Italian interface.](wp-img/caccia-opzioni.png){width=420}

| Option | Default | What it does |
|---|---|---|
| **Lock on a callsign until the QSO ends (Pounce)** | on | stays on the target up to 8 calls without answer (off: 3), anyway one call before the watchdog fires; then moves on and does not call it again for 10 minutes |
| **Priority queue** | on | Ctrl+double click on a line puts it in the queue (▶ n at the end of the line); the queue comes before everything. Click the callsign in the ⚙ window to remove it |
| **New DXCC** | on | calls new DXCCs |
| **New grid / new band** | on | calls new grids on the band and callsigns new on the band |
| **US state: never worked / new on the band** (from 1.17.0) | off | calls stations in a US state you have never worked, or not yet on this band |
| **Grid: never worked / new on the band** (from 1.17.0) | off | the same for grids (JN63) |
| **only these** (states and grids, from 1.17.0) | empty | the Hunt calls only stations in the states or grids written here |
| **Farthest first** | off | orders by distance instead of signal; on its own it also calls stations that are not new |
| **Same score: first the path most open now** | on | only a tie-break (UTC time, band, distance, day/night at both ends) |
| **Answer who calls me** | on | whoever answers your CQ comes right after the queue, without the continent and novelty filters |
| **When I call CQ, answer everyone (also already in the log, on this or other bands)** | off | whoever answers your CQ is served even if already in the log; the «worked before» and «worked today» filters do not drop the answer. Hunting the CQs of others does not change. Same item in **☰ › Automation** and **Accessories › FT8/FT4** |
| **LoTW users only** | off | calls only LoTW users |
| **Only DXCC not confirmed on LoTW** | off | confirmations read from the log; if the log has none, the filter does not apply |
| **Stations hearing me first (PSKReporter) 📶** | on | whoever heard you on PSK Reporter moves forward |
| **Small bonus to who is getting stronger, malus to who is fading** | on | only between equals: +3 dB to the rising one, −5 to the fading one |
| **Minimum SNR** | −18 dB | below it there is no call (who calls you is not filtered) |
| **Continents** | all | one continent, all, or «outside my continent» |
| **Auto CQ: calls CQ by itself** | on, 10 times | with no targets it calls CQ; after 10 CQs without answer it turns the TX off |
| **Auto Answer: answers the filtered stations by itself** | on | calls the CQs of others that pass the filters |
| **Alternate CQ and answers** | off | one round of CQ, one round of answers |
| **QSOs per session** | 20 | when the limit is reached the Hunt turns off |
| **Listen without TX every … QSOs for … cycles** | 10 QSOs, 2 cycles | listening-only pauses |
| **Quick RR73 (double click on Tx2)** | on | with the Hunt on, a double click on Tx2 sends the RR73 at once (exchange without report) |
| **Stop if the operator touches nothing for** | on, 10 min | the Hunt turns off and the TX stops |

### Hunting US states, grids or one callsign (from 1.17.0)

Asked for by Davide, IZ8ESX. The state and grid boxes are off by default; **New grid / new band** works as before.

- **Every new state**: tick **US state › never worked**. To work them again on every band, also tick **new on the band**.
- **Only certain states or grids**: write them in **only these**, separated by commas (`WY, ND` or `JN63, KM71`), and press Enter. From then on the Hunt calls only stations in those states or grids, new DXCCs included. With a box of the same row ticked it calls for that reason only while the state or grid is new; with the boxes off it calls everyone who is there and whom you have not worked on the band yet. To hunt everything again, empty the fields.
- **If you want only new states or grids**, untick **New grid / new band**: it is on by default and calls every callsign that is new on the band.
- **One callsign**: with the Hunt on, **Ctrl+double click** on its line puts it in the **priority queue**, which comes before everything and ignores the lists. The Hunt calls it when it calls CQ and removes it from the queue once the QSO is logged. To be told about a callsign not heard yet, use **Wanted**.

The state comes from the locator, as in the log, and only counts for US stations; Alaska (AK) and Hawaii (HI) are states like the others. If the grid lies in more than one state (EM28 is half Kansas, half Missouri) since 1.18.0 NBMODES looks up the locator of that station in CALL3: if it is in the same grid, its state is used (right about 98 times out of 100). If CALL3 is not enough the state is not certain and the Hunt does not call for that reason. Eleven codes have no grid entirely of their own, so they are recognised only through CALL3: CT, DC, DE, IN, MA, MD, MS, NH, NJ, VT, WV. To miss none of them, write the grids (for example `FM29, FN20` for New Jersey). «New» means the same as the new state and new grid colors in Band Activity, including the «per mode» choice of the notifications.

Order: queue, who calls me, new DXCC, new state or grid, list, everything else. Minimum SNR, continents, filters, limits and «never twice on the band» apply as always.

Fixed rules of the Hunt: never the same station twice on the band (except «answer everyone» for who calls you); it never turns back on a TX stopped by Halt, watchdog or an error; if you are calling a station of your own choice it does not step in; it skips directed CQs not for you. Every choice is in the verbose log (`CACCIA` lines). Hunt and Multi Answer are never on together, and FT8 Activity turns the Hunt off.

## JTDX view: command names

| In the JTDX view | What it is |
|---|---|
| **W&P** | the W&P button |
| **DXCC…** | the **Locators and DXCC** window (grids and countries worked and confirmed on the map) |
| **Wanted** (box) | turns **Hunt W&P+** on and off |
| **AutoTX** | **Auto Seq** |
| **SkipTx1** | starts from Tx2, without Tx1 (like a double click on Tx1) |
| **1 QSO** | *Disable Tx after sending 73* |
| **Ans. B4** | the opposite of *Ignore stations worked before on band* |

# QSO examples

In the examples your station is **IZ0TST** in **JN61**; the callsigns are made up. «←» is what you receive, «→» what you transmit.

## 1. W&P with «CQ: First», in FT8

Enable Tx off, «CQ: First», press **W&P** (green; Enable Tx orange).

```
150000 ← CQ DL1ABC JO62          W&P chooses DL1ABC, Enable Tx turns on
150015 → DL1ABC IZ0TST JN61      Tx1; 3 s after the choice W&P turns off
150030 ← IZ0TST DL1ABC -12       answers: the wait for the answer is cancelled
150045 → DL1ABC IZ0TST R-08      Tx3
150100 ← IZ0TST DL1ABC RR73
150115 → DL1ABC IZ0TST 73        Tx5, the QSO is logged as usual
```

With **SkipTx1** (or the double click on Tx1) the first transmission is already the report (Tx2: «DL1ABC IZ0TST -10»).

## 2. «CQ: Max Dist» with several CQs in the same period

```
150000 ← CQ EA1XYZ IN73          about 1500 km
150000 ← CQ JA1ABC PM95          about 9600 km
150000 ← CQ W1AW                 no locator: skipped
150000 ← CQ LZ1ABC KN22          already in the log: skipped
```

W&P first takes EA1XYZ, then in the same decoding round JA1ABC replaces it because it is farther: **JA1ABC** is called. The replacement only happens if both lines arrive in the same decoder pass, within 3 seconds of the first choice.

## 3. Directed CQs

You are in Europe, *Directed CQ only if for me* on:

```
150000 ← CQ NA K1ABC FN42        CQ for North America: skipped
150000 ← CQ DX F1ABC JN18        CQ DX from a European: skipped
150000 ← CQ DX JA1ABC PM95       CQ DX from another continent: called
```

## 4. The DX works another station (pause on)

```
150015 → JA1ABC IZ0TST JN61      Tx1
150030 ← OH1XYZ JA1ABC -15       the DX answers someone else
150045   (you do not transmit: Enable Tx stays on, the wait gets longer)
150100 ← OH1XYZ JA1ABC RR73      he has finished with the other station
150115 → JA1ABC IZ0TST JN61      you call again
```

## 5. No answer

```
150015 → DL1ABC IZ0TST JN61
150045 → DL1ABC IZ0TST JN61
150115 → DL1ABC IZ0TST JN61
         after about 93 s (3 or 4 calls) without answer Enable Tx turns off
```

W&P was already off (it turns off after the choice): to wait for another CQ press **W&P** again.

# Common mistakes and FAQ

**I press W&P and it stays off.**
Check, in this order: «CQ:» must not be *CQ: None*; **Enable Tx** must be off; **Enable Wait features** on; you must not be in **Fox** mode. A tooltip says which one is missing.

**I cannot see the W&P button.**
Either you are in a mode without automatic answer to CQ (WSPR, FST4W, Echo, JT4): there it is hidden, and it comes back in FT8/FT4. Or you are in the **1024 view**, or in the compact or MSHV view with a narrow window: there use **☰ › Automation › Wait and Pounce**.

**W&P is green but calls nobody.**
- **Auto Seq** off: the «CQ:» drop-down disappears and no choice is made.
- The CQs you hear are **hidden or ignored** by the filters, or **already in the log** (with the rules other than «First»).
- With «Max Dist» the CQs **without a locator** do not count.
- They are **directed CQs** not for you.
- You are in **SWL mode**.

**W&P turned itself off.**
That is normal: after choosing a station it turns off (about 3 seconds later). It also turns off with Halt Tx, with Stop, with a double click on a line, with a click on Tx1–Tx6 or if you type by hand in DX Call.

**It called a station I had already worked.**
With «CQ: First» a station worked before is not skipped. Use another «CQ:» item or turn on **Ignore stations worked before on band** (Filters window; in the JTDX view turn **Ans. B4** off) or **Hide stations worked before on band**, which also removes them from the view. In 1.9.0 *Ignore* worked only in MSK144.

**Enable Tx is orange.**
It means W&P is armed and waiting. It turns red when it chooses a station and transmits.

**The right click on Enable Tx no longer arms W&P.**
That is intended: the right click is the **call lock** of the callsign written in DX Call. W&P has its own button.

**I want to answer the same DX every time, even after a while.**
Use the **call lock** (right click on Enable Tx): it stays armed even after the watchdog. W&P instead takes any CQ: once, or several times with the «stays armed» option.

**I want NBMODES to hunt by itself for an hour.**
Use **Hunt W&P+** (FT8/FT4 only), with the QSO limit and the inactivity stop on. Staying at the radio remains the operator's responsibility.

**Can I keep W&P and Hunt on together?**
They are two separate commands and the Hunt does not touch W&P. It is better to turn on only one, so you know who is deciding the call.

**Does W&P call CQ?**
No. W&P answers the CQs of others. The one that calls CQ by itself is **Hunt W&P+** (Auto CQ). When you call CQ yourself, whoever answers you is handled by the auto-sequence with «CQ:», or by **Multi Answer**.

**Where do I see what the program decided?**
In the verbose log `NBMODES-verbose.log` (data folder `%LOCALAPPDATA%\NBMODES-IC8TEM`, times in UTC): lines «Wait and Pounce…», «W&P: …», «TX: …», «CACCIA …» and «CQ DXCC+Dist: scelto …». It is the first thing to send when something goes wrong.
