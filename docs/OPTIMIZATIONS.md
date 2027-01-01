# CPU, GPU and RAM optimizations

[Italiano](OTTIMIZZAZIONI.md) · **English**

NBMODES-IC8TEM is designed for old PCs too: Windows 7, 4 GB of RAM, 2 cores. These are the optimizations measured from 1.9.0 to 1.19.0.

## CPU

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
| 1.13.0 | Decodium turned off by itself when it adds nothing (removed in 1.14.0) | −95% of its time, 0.2% of lines lost |
| 1.13.0 | New line with a full Band Activity panel | 8.8 → 0.9 ms |
| 1.13.0 | Program start-up | 20.4 → 15.6 s of CPU |
| 1.14.0 | FT8 decoder with 2 threads, same lines found | 4.78 → 1.88 s (−61%) |
| 1.17.0 | Preparing the MSHV engine, with the window frozen | 405 → 9 ms |
| 1.17.0 | MSHV engine in FT8, same lines found | −3.7% CPU |
| 1.17.0 | FT8 decoder with one thread, same lines found | −1.4% CPU |
| 1.18.0 | Hourly save of CALL3.TXT (1.3 million lines) | 3.5-3.9 → 0.28 s |
| 1.18.0 | Measuring the command panel, once repeated at every start and end of TX | about 93 ms → done once and remembered |
| 1.19.0 | FT4 decoder, same lines found | about −45% CPU |
| 1.19.0 | MSHV in the FT8 late pass, identical lines over 80 periods | −20% time |
| 1.19.0 | Detailed log, writes to disk in about 15 s | 125 → 9 |

## GPU and waterfall

| Version | What | Before → after |
|---|---|---|
| 1.9.0 | Below 6 GB of RAM the processor draws the waterfall | the graphics card is no longer needed |
| 1.11.0 | Graphics card detected at start-up | 0.7-0.9 s → 12-14 ms |
| 1.11.0 | Graphics driver that leaks memory (case study) | the processor takes over the waterfall by itself |
| 1.12.0 | Mouse over a waterfall drawn by the processor | about 1.5 → 0.04 ms (−97%) |
| 1.13.0 | Full redraw of the waterfall | 440-960 → 63 ms |
| 1.17.0 | New line of a waterfall drawn by the processor | 1.00 → 0.48 ms (−52%) |

## RAM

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
| 1.17.0 | Late-pass decoder in FT8 (committed) | 101 → 60 MB |
| 1.17.0 | MSHV engine in FT8 (committed) | 166 → 158 MB |
| 1.18.0 | Late pass, 5 minutes after leaving FT8 and FT4 (committed) | 243 → 190 MB |
| 1.19.0 | MSHV engines, over the whole program (committed) | 71-78 MB less |

**Case study.** Windows PC with a 4-core processor, 8 GB of RAM and Intel UHD Graphics, running FT8. With the waterfall drawn by the graphics card, the driver leaked about 35 MB of memory per period, up to 5.8 GB committed. The same drawing stays stable on a PC with Intel HD 630. Since 1.11.0 NBMODES measures how fast memory grows: if it grows too fast, the processor takes over the waterfall and, in Automatic, NBMODES remembers it for 7 days.

**How to read the table**

- **The rows do not add up.** Each one is a separate test, in different conditions.
- **In 1.17.0 the single part gains, not the total.** The whole program, on 20 FT8 periods read from files, runs as before: 33 s of decoding and 139 MB committed by the window, with the same 479 lines. The gains in the table are for the waterfall and the late pass, measured on their own.
- **In 1.18.0 the idle window runs as in 1.17.0**: 3.8 s of CPU to start and about 123 MB committed, on two processors. The FT8 decoder, on 70 periods, uses the same CPU (86 s) and finds 2013 lines instead of 2003, losing none.
- **In 1.19.0 the FT8 late pass searches more on fast PCs** (4 threads or more): it costs about 18% more CPU in that pass, for the weak lines it adds. On 2-core PCs the heavier passes do not start.
- **Committed memory** is what the system reserves for the program. Where the table says "committed", the RAM actually in use stayed almost the same.
- **Test PC.** Measured on an Intel i7-7700, often limited to 2 cores and busy with other work: the ratio between before and after matters, not the number itself. They have not yet been repeated on a real Windows 7 PC with 4 GB.
- **One extra cost.** Since 1.11.0 decoding goes up to 4000 Hz, with about 11% more CPU in FT8. If the PC cannot keep up, NBMODES goes back to 3000 Hz by itself.
- **Decodium**: no longer used in FT8 and FT4 since 1.14.0.
