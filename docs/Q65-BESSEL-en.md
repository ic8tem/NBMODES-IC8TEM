# Q65: what the Bessel metric is

[Italiano](Q65-BESSEL-it.md) · English · [Deutsch](Q65-BESSEL-de.md)

For users of NBMODES-IC8TEM. The Bessel metric has been in the program since version 1.14.0. The measurements are from
23 December 2026, the text was updated on 25 December 2026. Version with pictures: [PDF](Q65-BESSEL-en.pdf).

## In short

- It is a second way of reading the Q65 tones. It helps with **weak, narrow** signals from stations **you have not
  entered as DX**.
- In computer tests it read more: in Q65-60A at −27 dB, 188 periods out of 200 instead of 126.
- If the signal is widened by Doppler, or the DX is already entered, almost nothing changes.
- It costs about **28% more computing** in periods where nothing is decoded.
- It is **on by default** and one click turns it off.
- **It has not yet been tested on the air, nor on a 2-core PC.**

## 1. Q65 and signals that spread

Q65 is a mode for very weak signals: EME, scatter, troposcatter, the higher bands. It uses 65 tones: one is for
synchronisation, the other 64 carry the message. Each transmission has 85 symbols, 22 for sync and 63 for data. For every
symbol the decoder must work out which tone was sent.

A tone leaves the transmitter narrow, but does not always arrive narrow. The Moon has a rough surface and, seen from here,
it moves: each point returns the signal with a slightly different Doppler shift. Something similar happens with scatter,
because the signal arrives from many moving points. The energy of the tone is therefore smeared over nearby frequencies:
this is **Doppler spread**. It usually grows with frequency.

At other times the signal stays almost steady and narrow. That is the case where the Bessel metric helps.

## 2. What changes in the decoder

The decoder divides the spectrum into narrow slots, called *bins*, and measures the energy in each one. Then, for every
symbol, it gives each of the 64 tones a probability. The rule that turns energies into probabilities is called the
**metric**.

**Before: spread signals only.** The decoder assumes that the tone is smeared over several bins. It adds up the energies
around each tone, giving more weight to the centre, and tries several widths one after the other:

> logarithm of the tone probability = sum of (weight × bin energy) / noise

This works well if the signal really is wide. If it is narrow, the side bins hold only noise, and adding them makes the
reading worse. An example: with "Deep" decoding the smallest width tried is about 1.7 Hz in 60A, but about 26 Hz in 60D.
This may explain why the gain in 60D is so large with a steady signal.

**Now: the narrow tone is tried first.** The Bessel metric looks at a single bin per tone, the central one:

> tone probability ∝ I₀(C × bin amplitude)

- **I₀** is the modified Bessel function of order zero. It tells how believable the measured amplitude is if that bin
  holds a steady tone plus noise, without knowing the phase of the tone.
- **C** depends on the estimated noise and on a fixed signal-to-noise ratio chosen for the decoder.
- **∝** means "proportional to": at the end the 64 probabilities are scaled so that they add up to 1.

If the Bessel metric is not enough, the decoder goes on with the usual widths. So it is an **extra** attempt, not a
replacement. The transmitted signal does not change, and the other station needs nothing special.

**The (B) mark.** Lines read this way carry **(B)** after the tag, for example `q0 (B)`. It means "read with the Bessel
metric", not "read only thanks to it": as it is tried first, the mark also appears on strong signals that were already
being decoded.

**Where it is not used.** In the search with known callsigns (`q3` lines) and in the narrow windows of "Q65 multiple FTOL
(narrow windows)". The (B) mark does not appear there.

## 3. What you gain

Tests with **simulated signals** (the `q65sim` program), 200 files per row, **without known callsigns**. The numbers show
how many files out of 200 were decoded.

| Submode and signal | dB | Before | With Bessel |
|---|---:|---:|---:|
| 60A, steady | −26 | 200 | 200 |
| 60A, steady | −27 | 126 | **188** |
| 60A, steady | −28 | 20 | **87** |
| 60A, steady | −29 | 0 | 9 |
| 30A, steady | −25 | 46 | **85** |
| 15A, steady | −22 | 54 | **71** |
| 60B, steady | −27 | 63 | **191** |
| 60D, steady | −25 | 9 | **198** |
| 60B, 5 Hz Doppler | −25 | 167 | 169 |
| 60B, 5 Hz Doppler | −26 | 54 | 54 |
| 60D, 20 Hz Doppler | −23 | 174 | 174 |

- **Steady, narrow signals:** about 0.6 dB in 60A, about 0.3 dB in 30A, about 1 dB or more in 60B and 60D.
- **Signals widened by Doppler:** no useful gain.
- **With known callsigns:** identical results, because the `q3` search already does the work there.
- **Lost decodes:** none, at any measured point.
- **False lines:** none in three tests of 1000 noise-only periods each, neither before nor with Bessel. Zero out of 1000
  does not mean "never": it means fewer than about 3 in 1000.

In EME, then, it helps when the spread is small and the other station is not entered as DX.

## 4. What it costs

Computing time for a period of **noise only**: there is nothing to read, so the decoder tries every path. Average over
1000 periods, on the development PC, with a single thread and "Deep" decoding:

| Case | Before | With Bessel | Extra |
|---|---:|---:|---:|
| 60A, without callsigns | 2599 ms | 3340 ms | about 28% |
| 60A, with callsigns | 2964 ms | 3790 ms | about 28% |
| 60B, without callsigns | 3096 ms | 3950 ms | about 28% |

- If the Bessel metric reads the signal at once, the decoder finishes **earlier**: in 60A at −27 dB from 1851 to 656 ms.
- The longest period seen is in 60A at −28 dB: the maximum goes from 8.3 to 10.4 seconds.
- RAM use is estimated to be the same.
- On a slow PC the times are longer. The program shows about 3 more seconds per period: this is an **estimate**, not a
  measurement.

## 5. Where to turn it on and off

**☰ › Decode › Q65 Bessel metric (narrow signals)**, at the bottom of the menu. A tick means it is on.

- By IC8TEM's decision it is **on by default**.
- The choice applies from the next decode, only in Q65, and is saved.

| Situation | Advice |
|---|---|
| Normal PC | Leave it on. |
| Slow PC, decodes arrive in time | Leave it on. |
| Slow PC, decodes arrive late | Turn it off, above all with 15-second periods. |
| You only work stations already entered as DX | You can turn it off: the gain is almost nil. |

## 6. What has not been tested yet

- **On the air: nothing.** All the numbers come from simulated signals. Since 1.15.0 Q65 is always enabled, like the
  other modes: on-air reports are welcome.
- **On a 2-core PC:** no measurements. The 28% comes from the development PC only.
- **With averaging of several periods on:** no measurements.
- **120 and 300 second periods, submodes C and E:** the notes hold no measurements.

If you try it on the air, write to ic8tem@gmail.com how it went: please give submode, band, type of path, the PC used and
a few lines with and without (B).

## 7. Sources and credits

- **Q65:** K1JT, G4WJS, K9AN and Nico Palermo IV3NWV, from the WSJT-X project. The QRA code and decoder are by IV3NWV
  (GPLv3).
- **The Bessel function** was already in IV3NWV's Q65 code that came with WSJT-X, but our decoder did not use it.
- **The idea of trying it first** was seen in the Aurora program by IU3WJQ (GPLv3).
- **The link to the decoder, the menu entry and the (B) mark** are by NBMODES. No code was copied from Aurora or from
  mfsk-core.

| Information | Where it is |
|---|---|
| Bessel metric | `lib/qra/q65/qracodes.c` (`qra_mfskbesselmetric`), `lib/qra/q65/q65_subs.c` (`q65_codec_intrinsics_narrow`) |
| Metric for spread signals | `lib/qra/q65/q65.c` (`q65_intrinsics_fastfading`) |
| Order of attempts and widths | `lib/qra/q65/q65.f90`, `lib/qra/q65/q65_loops.f90`, `lib/q65_decode.f90` |
| Tones and symbols | `docs/DECODIFICA-MODI.md`, chapter 5 (in Italian) |
| Main measurements and decision | `docs/REQUISITI-IC8TEM.md`, item 716 (in Italian) |
| Full tables and times | delivery note of item 716, 23 December 2026 (not in the repository) |
| Estimate for the slow PC | `widgets/NbmCpuLoadCatalog.cpp`, entry `q65_bessel` |
| Commits | `4d9d0c3b0`, `9323abfb8`, `0068eafdd` |
