// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 531 (19/12, IT9SVJ: «li riporti tutte le impostazioni di ZAP NB2 decoder sensibile etc etc etc.
// classifichi tutte queste opzioni ed esprimi un giudizio circa il carico di lavoro»): catalogo della linguetta
// «CPU LOAD». Unita' e classi in NbmCpuLoad.hpp.
//
// Da dove vengono i numeri: inventario della voce 531 (96 opzioni trovate da 5 agenti per area, un critico di
// completezza e 4 verifiche avversarie; file v531-inventario-carichi.json nelle note condivise). «misurato» = numeri
// degli studi 390 (memoria/studio-cpu-ram-12dic.md), 450, 462, 481, 487, 490 e della voce 160 (docs/V89-RISORSE.md),
// sull'i7 e riportati al core lento (x3); il resto e' stimato dal codice. Restano fuori, perche' a costo zero o
// troppo legate a un solo modo raro: tempo FST4 del blanker, prove JT65 (cbTwoPass, nTrials, correlazione), thread FT8
// fissi, decoder FT8 a un thread (spegnerlo toglie AP storico, superldpc e motore sensibile), finestre KST e Log.
// IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): fuori anche i modi decodificati su QO-100 (si scelgono nella linguetta
// QO-100 e pesano solo con l'SDR su QO-100) e FT8 Activity (finestra aperta a mano: il picco di memoria c'e' solo al
// clic). I modi per canale dell'ascolto a banda larga sono detti nella nota della riga «wide».
#include "NbmCpuLoad.hpp"

#include <QtGlobal>

// I testi passano da QT_TRANSLATE_NOOP scritto per intero, contesto compreso (lupdate non riconosce le macro): il
// contesto e' quello della pagina, che li traduce con tr ()

namespace nbm
{
  namespace cpuload
  {
    QVector<char const *> groupNames ()
    {
      return {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Signal cleaning"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Decoder"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Extra decoders and late phase"),
              QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Receivers and servers"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Display"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Network, log and files")};
    }

    QVector<Option> const& options ()
    {
      // {id, gruppo, nome, dove, quando, CPU, MB, decoder in piu', misurato, profilo leggero, scelte, valore leggero,
      //  nota, conta in FT8, dipende da}
      static QVector<Option> const opts {
        // --- pulizia del segnale ---
        {"nb2", 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "NB2 with and without (FT8, FT4, Q65)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Signal row › NB2; ☰ › Decoding › Signal cleaning"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every period, but only when the audio has impulses; in FT4 and Q65 a second full decode"),
         8, 2, false, false, false, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Turn it on only with real impulse noise. In Q65 on a 2-core PC it can double the decoder work."), true},
        {"agcc", 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "AGCc, AGC compensation (FT8)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Signal row › AGCc"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8 only, final decode, only when the level changes by 2 dB or more"),
         1, 0, false, false, false, {}, 0, nullptr},
        {"ms_zap", 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "ZAP carriers (MSK144)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Signal cleaning"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSK144 only, at every audio block"), 0.3, 1.4, false, false, false, {}, 0, nullptr, false},
        {"ms_nb", 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "NB2 that spares the pings (MSK144)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Signal cleaning"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSK144 only, at every audio block"), 0.1, 1.4, false, false, false, {}, 0, nullptr, false},
        {"carrier_mask", 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Hide fixed carriers (learned mask)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › View › Appearance › Waterfall and spectrum drawing"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "at every waterfall line"), 0.1, 0.1, false, false, false, {}, 0, nullptr},
        {"nb_smart", 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "NB-smart on the SDR I/Q"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › File › SDR receive source…"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always while the SDR receives; more at high sample rates"), 0.6, 0.5, false, false, false, {}, 0,
         nullptr},

        // --- decoder ---
        {"sens", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Sensitive engine (experimental)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8 multithread final decode and FT4; it pauses by itself when the PC is at its limit"),
         5, 0, false, true, true, {}, 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8: about 4% more decoder work; FT4: about 45% more.")},
        {"rc9", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "JTDX rc9 front end (experimental)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every FT8 multithread decode; it pauses by itself when the PC is at its limit"),
         2, 1, false, false, false, {}, 0, nullptr},
        {"depth", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Decoding depth"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Signal row › Depth; ☰ › Decoding"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every decode: in FT8 multithread almost nothing, more in FT4, Q65, JT65 and MSK144"),
         0, 0, false, false, false,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Fast"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Normal"), 3, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Deep"), 8, 0, false}}, 1,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "In FT8 leave Deep: there it costs almost nothing."), false},
        {"ft8_cycles", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8 decoding cycles"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Parameters › Decoding cycles"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every FT8 multithread decode (1, 2, 3 cycles = 3, 6, 9 passes); the load regulator removes one when the PC is late"),
         0, 0, false, false, true,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "1 cycle"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "2 cycles"), 10, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "3 cycles"), 20, 0, false}}, 1,
         nullptr},
        // IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): con la TX spenta questa riga prende il posto di quella sopra
        {"swl_cycles", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8 decoding cycles when only listening"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Parameters › Decoding cycles › When only listening (TX off)"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "only with the TX off: it replaces the row above"), 0, 0, false, false, false,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Same as above"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "1 cycle"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "2 cycles"), 10, 0, false},
          {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "3 cycles"), 20, 0, false}}, 0, nullptr, false},
        {"ft8_sens", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8 decoder sensitivity"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Parameters › Decoder sensitivity"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every FT8 multithread decode; the load regulator lowers it first"), 0, 0, false, false, true,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Minimum"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Low thresholds"), 5, 0, false},
          {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Low thresholds + subpass"), 10, 0, false}}, 1, nullptr},
        {"ft8_start", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8 decoder start"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Parameters › Decoder start"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every FT8 period: 2-Stage and 3-Stage add one or two early decodes"), 0, 0, false, false, true,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "2-Stage"), 25, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "3-Stage"), 50, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Early"), 0, 0, false},
          {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Normal"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Late"), 0, 0, false}}, 3, nullptr},
        {"cand_thin", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8 candidate thinning (CL)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › PC power › FT8 candidate thinning (CL)"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every FT8 multithread decode"), 0, 0, false, true, true,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Automatic"), 15, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Off: all candidates"), 18, 0, false}, {"60%", 8, 0, false},
          {"40%", 4, 0, false}, {"25%", 0, 0, false}}, 3,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "On 40 test periods: 40% = 13% less time for 0.2% fewer decodes.")},
        {"adapt", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Adapt the decoder to the PC's power"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › PC power"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always: when the PC is late it removes candidates, sensitivity and cycles, and decodes up to 3000 Hz"),
         0, 0, false, false, true, {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "On"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Off"), 15, 0, false}}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Keep it on: on a slow PC it is the one that lightens the work.")},
        // IC8TEM-Claude (22/12, voce 577): 0 misurato (era 2,5 stimato). 40 periodi FT8 multithread, un thread: acceso 170-173 s
        // di CPU e 1100 righe, spento 174-178 s e 1033 righe. Spegnerlo non alleggerisce il PC
        {"ap_history", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "AP history"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › AP and averaging of several periods"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every FT8 multithread decode"), 0, 1, false, true, false, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Useful and cheap: fine also on an old PC.")},
        {"ap_filter", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Hold weak unconfirmed AP decodes"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › AP and averaging of several periods"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "for every weak AP line; a few requests to PSK Reporter"), 0.2, 1, false, false, false, {}, 0, nullptr},
        {"ft8_ap", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Enable AP"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › AP and averaging of several periods"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every FT8 decode"),
         1, 0, false, false, false, {}, 0, nullptr},
        {"wide_dx", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Wideband DX Call search"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Parameters"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every FT8 multithread decode with a DX call written"), 2, 0, false, false, false, {}, 0, nullptr},
        {"drift", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Drift recovery (from 144 MHz)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Drift recovery (from 144 MHz)"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8 from 144 MHz up, only in the periods when the DX is not decoded"), 2, 0, false, false, false, {},
         0, nullptr, false},
        {"superfox", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Recognize SuperFox in normal FT8"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Mode"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "one more SuperFox decode every 30 s"), 3, 2, false, false, true, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Already off by default on PCs with fewer than 4 threads.")},
        {"q65_avg", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Averaging (Q65, JT65)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › AP and averaging of several periods"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Q65 and JT65 only, every period"), 3, 3, false, false, false, {}, 0, nullptr, false},
        // IC8TEM-Claude (22/12, voce 564): stima dal banco: con tanti segnali deboli costa meno di prima (60A a -27 dB: da 11
        // a 4 s di CPU per periodo), con segnali forti o una stazione sola 1-2 s in piu' (x3 sul core lento, 60 s = 5-10 %);
        // RAM uguale. Il tempo vero di ogni decodifica e' nel registro («Q65 finestre strette: ... ms»)
        {"q65_multi", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Q65 multiple FTOL (narrow windows)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Q65 only, every period: it stops after 1-3 s when you may transmit, after 4-12 s when only listening"),
         5, 0, false, false, false, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "On a slow PC the last windows are skipped: they never delay your answer."), false},
        // IC8TEM-Claude (23/12, voce 716): dal banco, 60A: 0,7-0,9 s di CPU in piu' quando non si decodifica niente (+30 %), meno
        // quando legge subito; x3 sul core lento. RAM uguale
        {"q65_bessel", 1, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Q65 Bessel metric (narrow signals)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Q65 only, every period: about 1 s more when nothing is decoded (3 s on a slow PC)"),
         4, 0, false, false, false, {}, 0, nullptr, false},

        // --- decoder in piu' e fase tardiva ---
        {"late", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FT8/FT4 late phase"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › FT8/FT4 late phase"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every FT8/FT4 period after the final decode; it skips by itself when the final decode is late"),
         30, 45, true, true, true, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Less than 1% more lines on a busy band (6 hours of the operator's log).")},
        {"late_mshv", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Late phase: MSHV engine"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Settings › Advanced"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every period, only with the late phase on"), 15, 40, false, true, true, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Turned off, the engine already loaded stays in memory until the restart."), true, "late"},
        {"late_decodium", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Late phase: Decodium engine"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Settings › Advanced; ☰ › Decoding › Decodium engine (SuperLDPC)"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every period, only with the late phase on and Windows 10 or later"), 30, 100, false, false, true,
         {}, 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "It never runs on Windows 7."), true, "late"},
        {"jtdx_par", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "JTDX in parallel (comparison)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Tools › Tests and comparisons"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always while JTDX is open: a whole program that decodes every period"), 50, 200, true, false, true,
         {}, 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Only for tests.")},
        {"mshv_par", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSHV in parallel (comparison)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Tools › Tests and comparisons"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always while MSHV is open: a whole program that decodes every period"), 40, 150, true, false, true,
         {}, 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Only for tests.")},
        {"msk_dec", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSK144 decoders"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Meteor scatter › MSK144 decoders"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSK144 only, at every ping; much more with dense pings"), 0, 0, false, true, false,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Automatic (WSJT-X + MSHV)"), 50, 30, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "WSJT-X + MSHV"), 50, 30, false},
          {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "WSJT-X only"), 45, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSHV only"), 5, 30, false}}, 3,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSHV only is the lightest, but then WSJT-X no longer decodes each ping in real time."), false},
        {"msk_sum", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Sum frames within a ping (MSK144)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding › Meteor scatter › MSK144 decoders"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSK144 only, on the pings"), 5, 0, false, false, false, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Keep it on: off, the weak pings are lost."), false},
        {"ms_auto", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MS display: Auto (neural network)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MS display › Auto"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "end of every MS period: up to 4 zones decoded like a click"), 7, 1, false, true, false, {}, 0,
         nullptr, false},
        {"ms_live", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MS display: Real time"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MS display › Real time"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSK144 with pings: up to 12 pings per period, 2 tries each"), 70, 0, false, true, true, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "The decode at the end of the period and the one with the click stay."), false},
        {"ms_msk_also", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MS display: also MSK144"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MS display › Also MSK144 (FSK441, JTMS, ISCAT)"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "at every audio block, in FSK441, JTMS and ISCAT with the MS display"), 300, 65, true, true, true,
         {}, 0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Alone it takes more than one old core."), false},
        {"fsk441_n", 2, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FSK441: 2nd decoder (N)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Settings › Advanced; ☰ › Decoding › Meteor scatter"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FSK441 only, every period"), 0.2, 1, false, true, false, {}, 0, nullptr, false},

        // --- ricevitori e server ---
        {"dual_sdr", 3, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Dual listening SDR + radio"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Decoding"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always with the SDR on: a second channel decoded every period"), 10, 30, false, false, true, {}, 0,
         nullptr},
        {"sdr_ch2", 3, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "SDR second channel"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › File › SDR receive source…"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every period of the second channel"), 7, 30, false, false, true, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Lighter in FSK441, heavier in MSK144.")},
        {"wide", 3, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "HF wide listening (SDR)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Tools › HF wide listening"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every period of every channel; with «Fill» up to a whole old core"), 25, 40, false, true, true, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "On an old PC at most 2-4 FT8 channels; every extra mode on a channel (FT4, FT2) costs about as much again.")},
        {"iq_out", 3, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "I/Q output for QMAP/MAP65"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Tools › MAP65 / QMAP from the SDR…"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "while MAP65 or QMAP is open"), 2, 1, false, false, false, {}, 0, nullptr},
        {"tci_server", 3, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "TCI server for other programs"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Tools › Servers for other programs"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "only while a program is connected"), 0.5, 1, false, false, false, {}, 0, nullptr},
        {"rigctld", 3, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "rigctld server for other programs"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Tools › Servers for other programs"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "only when another program asks"), 0.2, 1, false, false, false, {}, 0, nullptr},

        // --- grafica ---
        {"gpu", 4, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Waterfall and spectrum drawing"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › View › Appearance › Waterfall and spectrum drawing"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always; with the GPU the video driver takes 30-75 MB"), 0, 0, false, true, true,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Automatic (GPU if suitable)"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Always with the GPU"), 2, 53, false},
          {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Always with the CPU"), 0, 0, false}}, 2,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Below 6 GB of RAM Automatic already draws with the CPU.")},
        {"freetype", 4, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Text drawing"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › View › Text with FreeType"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always, at every text drawn; the change takes effect at the next start"), 0, 0, false, true, true,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "FreeType"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Windows GDI"), 7, 0, false}}, 0, nullptr},
        {"view", 4, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Window view"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › View › Main window arrangement"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always, while the decodes arrive"), 0, 0, false, true, false,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Normal"), 2, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Compact"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "MSHV"), 5, 0, false},
          {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "JTDX"), 5, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "1024 view (essential FT8)"), 1, 0, false}}, 1, nullptr},
        // IC8TEM-Claude (20/12, voce 531, IT9SVJ; unione con 528 e 535): la JTDX a due colonne non c'e' piu' (voce 535); al
        // suo posto la Vista 1024 (voce 528), costruita sulla compatta: 1% per le 39 righe dell'Attivita' a tutta altezza
        {"tx_calls_me", 4, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Stations calling me under the TX box"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › View"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always, 4 times a second"), 0.5, 0, false, false, false, {}, 0, nullptr},
        {"aircraft", 4, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Aircraft scatter"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Accessories › Aircraft scatter"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every 30 s, only from 144 MHz up and not on QO-100"), 0.3, 1, false, true, false, {}, 0, nullptr},

        // --- rete, log e file ---
        {"call3_daily", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Update CALL3.TXT and LoTW every day"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › File › Lists and databases"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "once a day: download, merge and rewrite, with a short memory peak"), 0.1, 50, false, true, false, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "The only big peak of the day on a 4 GB PC: it can be turned off and updated by hand now and then.")},
        {"g7vrd", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Fill in missing locators from G7VRD"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › File › Lists and databases"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "at most one request a minute"), 0.4, 2, false, false, false, {}, 0, nullptr},
        {"psk_underline", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Yellow underline: has copied me (PSK Reporter)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › View › Appearance › Worked before"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "a request every 10 minutes and the DM4X cluster"), 0.5, 2, false, false, false, {}, 0, nullptr},
        {"dm4x", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "DM4X PSK Reporter cluster"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "only in the settings file (NBM/Dm4x/On)"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always while connected, only with the yellow underline on"), 0.3, 1, false, false, false, {}, 0,
         nullptr, true, "psk_underline"},
        {"psk_spot", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "PSK Reporter spotting"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Settings › Reporting"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every decoded line goes in a cache, a packet every 2 minutes"), 0.1, 0.5, false, false, false, {}, 0,
         nullptr},
        {"cloudlog", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Send frequency and mode to Cloudlog or Wavelog"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Settings › Advanced"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "a request a second while frequency or mode change, otherwise one a minute"), 0.3, 0.5, false, false,
         false, {}, 0, nullptr},
        {"wspr_heard", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "WSPR: who copied you (WSPRnet)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › Accessories › Windows"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "WSPR only: a request 5 minutes after each transmission"), 0.02, 0.2, false, false, false, {}, 0,
         nullptr, false},
        {"wav", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Save WAV files"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › File › Save"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every period: a copy of the audio written in a thread"), 0, 0, false, false, false,
         {{QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "None"), 0, 0, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Save decoded"), 0.5, 0.5, false}, {QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Save all"), 0.5, 0.5, false}},
         0, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Light for the CPU; on a small disk save only the decoded ones.")},
        {"log_copy", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Daily copy of the log (last 14 days)"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › File › Log"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "every hour, only if the log changed"), 0.05, 0, false, false, false, {}, 0, nullptr},
        {"verbose_cat", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Radio CAT in detail in the verbose log"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "☰ › File › Verbose log"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "always, after the restart: a line for every CAT poll"), 1.5, 0, false, false, false, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Only to study a radio problem.")},
        {"priority", 5, QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Higher priority for NBMODES and its decoders"), QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Settings › Extras › Slow PC"),
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "a look at the processes every 10 s"), 0.1, 0, false, false, false, {}, 0,
         QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", "Recommended on an old PC: an antivirus or a browser no longer makes the decodes late.")},
      };
      return opts;
    }
  }
}
