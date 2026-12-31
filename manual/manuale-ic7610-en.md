---
title: "NBMODES with the IC-7610 as an SDR, step by step"
subtitle: "NBMODES-IC8TEM"
lang: en
toc-title: "Contents"
---

<!-- File ricavato da manuale-en.md con scheda-ic7610.js: non modificarlo a mano -->

Suggested by Francesco, IK0XBX.


With this connection **NBMODES receives directly from the IC-7610 a whole piece of band**, about 830 kHz below and above the
frequency of the **Main** band, instead of the single audio channel. It does so from the **[USB 2]** port, by itself, without other
SDR programs. Transmission stays on the radio, as always.

# What you can do in NBMODES

| You want… | In NBMODES open | What you get |
|---|---|---|
| to hear many frequencies together | *Tools › HF wide listening (SDR)…* | FT8, FT4 and FT2 decodes from several channels, while you work on yours |
| a second channel | *File › SDR receive source…*, then the listening options | another frequency decoded next to the radio's |
| to use the EME programs | *Tools › MAP65 / QMAP / MSKMAP from the SDR…* | NBMODES passes them the I/Q (above 50 MHz a transverter is needed) |

For normal FT8 on **one** frequency it is not needed: the audio of [USB 1] is enough. The same antenna hears the same stations: in a
tester's log, on 40 and 80 metres, the lines read only from the I/Q were 1&nbsp;% at most. On **old PCs** (2 cores, 4 GB) use few
channels: dual listening roughly doubles the work of the CPU.

# The two cables

| Port of the radio | What goes through it | What the PC needs |
|---|---|---|
| **[USB 1]** | commands (CAT), PTT and audio | Icom's CP210x driver |
| **[USB 2]** | only the I/Q | Icom's USB I/Q package, a USB 3 port, a short USB 3 cable, no hub |

You need both: [USB 2] does not transmit and does not replace the CAT. Instead of [USB 1] you can also use the network
(**Icom LAN**).

# 32 or 64 bit: what to choose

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

# Before you start

1. Use **NBMODES 1.18.0 or later**, which has the **IC-7610 (automatic)** entry. Versions before 1.13.0 do not open the 32-bit DLL; from 1.13.0 to 1.16.0, when changing band, NBMODES could move
   the radio by 30 kHz.
2. The radio must have **firmware 1.20 or later**.
3. CAT and audio from [USB 1] must already work: in *Settings › Radio* choose the IC-7610 and its COM port. If the COM port does
   not appear, the driver is in the `drivers\icom-cp210x` folder of NBMODES: `Win10` for Windows 10 and 11, `Win7_81_10` for Windows 7
   and 8.1; the file ends in `x64` for 64-bit Windows, in `x86` for 32-bit Windows. With the audio of [USB 1], on the radio
   *SET › Connectors › MOD Input › DATA1 MOD* must be on **USB**.

# Installing Icom's package (once only)

1. Switch the radio off and **unplug the [USB 2] cable**: it is connected only afterwards.
2. Open the `drivers\icom-ic7610-usb-iq` folder inside the NBMODES folder and run `setup64.exe` or `setup32.exe`, according to
   **Windows** (with 64-bit NBMODES you find only `setup64.exe`: it is the right one).
3. Connect [USB 2] to a USB 3 port of the PC and switch the radio on.
4. In *Device Manager*, under the USB controllers, **IC-7610 I/Q OUT Port** must appear.
5. The package puts Icom's DLL, `ExtIO_IC7610.dll`, usually in the `C:\Program Files (x86)\HDSDR` folder
   (`C:\Program Files\HDSDR` on 32-bit Windows). It is only the name of the folder: **NBMODES does not use HDSDR**, neither
   before nor after. Leave the DLL where it is: it needs the files next to it.

# The steps in NBMODES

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

# What «IC-7610 (automatic)» does

There are two ways to get the I/Q: Icom's DLL (`ExtIO_IC7610.dll`) and FTDI's `FTD3XX.dll`. NBMODES first tries the file you chose,
then Icom's DLL in the folders where it usually is, then the `FTD3XX.dll` with the right bits. If one way does not open it moves to
the other by itself, **one at a time**; if neither works it stops and tells you the first thing to do. The **SDR** line of the
**Status** box says which one is in use: «IC-7610 (ExtIO)» or «IC-7610 (FTD3XX)».

- NBMODES **does not move the radio**: Icom's DLL is opened where the Main band is already tuned. This is why the CAT is needed: if
  the radio does not answer, that DLL is not opened.
- Nothing is opened while transmitting; if you switch the radio on after NBMODES, reception starts by itself.
- If you had already saved **ExtIO DLL** or **IC-7610 direct** and it works, you do not have to change anything.

# Checking that it works

- While receiving, after a few seconds, the **SDR** line of the **Status** box has a **green** dot and says «receiving 1920 kS/s».
- Turn the knob: the centre must follow the radio.
- If the kS/s are far fewer than 1920, check the cable and the USB 3 port.
- For those who want the detail: with wide listening or dual listening the `NBMODES-verbose.log` file writes the samples received
  every 10 minutes; they must be about 115 million in 60 seconds.

# If something is wrong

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

# The other way: the FTD3XX.dll

The second way does not use Icom's DLL but FTDI's `FTD3XX.dll`, which must have **the same bits as NBMODES**: with 64-bit NBMODES
the 32-bit one installed by Icom is not enough. On **Linux** and **macOS** it is the only one, and in **Source** it is called **IC-7610
direct, [USB 2] I/Q port**. So far this way, and the automatic move from one to the other, have been tested only with a fake radio. The
details are in the NBMODES manual, **SDR and wideband listening** chapter, **SDR sources** section; for **MAP65 and QMAP** see
**MAP65 / QMAP / MSKMAP from the SDR**.
