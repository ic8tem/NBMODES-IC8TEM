// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_FSK441N_HPP
#define NBM_FSK441N_HPP

// IC8TEM-Claude (11/12, voce 210, IC8TEM: «magari questo motore lo chiami in altro modo mettendo una lettera nelle
// parentesi, scegli tu»): secondo motore di decodifica FSK441, «N» (Naylor, nuovo). Gira sullo stesso audio del decoder
// di MSHV (LZ2HV) a fine passata; le righe trovate solo da lui escono con «(N)» nella colonna delle annotazioni.
//
// Idee prese (riscritte in C++, nessun codice copiato, nessuna dipendenza nuova):
//  - wstools di Jonathan Naylor G4KLX, fsk441/FSK441BurstData.cpp e tools/FSK441Decoder.cpp (GPL-2.0-or-later,
//    https://sources.debian.org/src/wstools/0.4.8d-1/): ping con isteresi (inizia sopra una soglia alta, finisce sotto
//    una piu' bassa); rumore misurato fuori dai 4 toni; un solo spostamento di frequenza comune ai 4 toni scelto dal bin
//    piu' forte (+-400 Hz); ping scartati sotto 20 ms o sotto 6 dB;
//  - sdroxide PR #555, sdroxide-dsp/src/fsk441.rs (MIT, riscrittura di FSK441-PLUS di Nythbran23,
//    https://github.com/dividebysandwich/sdroxide/pull/555): rumore preso dal blocco piu' silenzioso del periodo (non
//    dalla mediana: con due stazioni una dopo l'altra la mediana sta sul segnale e i ping si perdono); periodo tutto
//    entro 6 dB = un'unica corsa; regola «il tono 3 non inizia mai un carattere» per l'inquadramento; controllo a tono
//    singolo di R26/R27/RRR/73 prima della ricerca completa; rifinitura della frequenza coi 4 toni insieme;
//  - George Smart M1GEO, «Meteor Scatter Reception on RTL-SDR» (george-smart.co.uk, 2015): il termostato del vicino da'
//    impulsi brevi a larga banda che MSHV prende per ping e decodifica in testo spazzatura. Qui un ping vale solo se
//    l'energia sta sui 4 toni e non anche fra un tono e l'altro.
// Specifica FSK441 (K1JT, 2001): 11025 Hz, 441 baud (25 campioni per simbolo), toni 882/1323/1764/2205 Hz, 3 simboli
// per carattere (nc = 16*d0 + 4*d1 + d2), alfabeto di 48 caratteri come c_FSK441_RX di MSHV.
//
// Costo: pensato per i PC vecchi (Win7, 2 core). Lo spettro del periodo (FFT da 256, passo 128) e i filtri adattati solo
// sui ping trovati; misura nel test (test_nbm_fsk441n, «timing»).

#include <string>
#include <vector>

namespace nbm
{
  namespace fsk441n
  {
    int constexpr kFs = 11025;
    int constexpr kNsps = 25;                 // campioni per simbolo a 11025 Hz
    double constexpr kBaud = 441.0;
    double constexpr kTone0 = 882.0;          // toni 882, 1323, 1764, 2205 Hz

    struct Params
    {
      double startRatio {5.0};   // ping: inizia con i 4 toni 5 volte sopra il loro rumore (circa 6 dB di eccesso)...
      double endRatio {2.5};     // ...e finisce quando scendono sotto 2,5 volte (isteresi, G4KLX)
      int minFrames {2};         // almeno 2 spettri (circa 35 ms): sotto i 20 ms di G4KLX non c'e' un carattere
      double maxGapShare {0.5};  // impulso a larga banda: energia fra i toni oltre la meta' di quella sui toni
                                 // (misura: ping FSK441 0,28-0,43, impulsi di rumore 0,39-0,73)
      double minConf {0.6};      // fiducia media dei simboli (0..1): ping veri da 0,65 in su, impulsi 0,37-0,57
      int dfTolHz {400};         // ricerca dello spostamento comune +-400 Hz (F Tol di FSK441 al massimo)
      int maxChars {46};         // caratteri per riga (come la riga dei modi MS)
      double maxSeconds {2.0};   // al massimo 2 s di audio per ping (come MSHV)
      // IC8TEM-Claude (11/12, voce 210, IC8TEM: «idea interessante, manda a compilare»): scarto degli impulsi corti a
      // larga banda anche qui, con la stessa funzione di MSHV (lib/nbm_impulse_reject.hpp); lo accende l'opzione
      bool impulseReject {false};
    };

    struct Line
    {
      double t {0};         // secondi dall'inizio del periodo
      int ms {0};           // durata del ping in ms (multipli di 10)
      int db {0};           // forza sulla scala dei ping di MSHV (spettro di picco del ping sul rumore, -3 dB)
      int df {0};           // spostamento in Hz rispetto ai toni nominali
      std::string text;
      double conf {0};      // fiducia media dei simboli
      double ratio {0};     // picco dei 4 toni sul loro rumore (potenza)
      bool shorthand {false};
    };

    struct Stats
    {
      int frames {0};
      int runs {0};         // ping trovati dall'isteresi
      int shortRuns {0};    // troppo corti
      int impulses {0};     // scartati: impulso a larga banda (energia anche fra i toni)
      int lowConf {0};      // scartati: simboli incerti
      int implausible {0};  // scartati: testo senza senso
      int carriers {0};     // scartati: tono singolo che e' una portante o un CW (stesso bin fermo o ripetuto)
      int lines {0};
      bool uniform {false}; // periodo tutto entro 6 dB
      // impulsi scartati da lib/nbm_impulse_reject.hpp (Params::impulseReject), per il registro verboso
      struct Click {double t; double ms; int db;};
      std::vector<Click> clicks;
    };

    // 12000 Hz -> 11025 Hz (interpolazione lineare: la banda dei toni e' sotto 2,7 kHz)
    std::vector<float> resample12kTo11025 (short const * x, int n);

    // decodifica di un periodo (o di un pezzo) a 12000 Hz / 11025 Hz
    std::vector<Line> decode (short const * x12k, int n, Params const& p = Params {}, Stats * st = nullptr);
    std::vector<Line> decode11025 (float const * x, int n, Params const& p = Params {}, Stats * st = nullptr);

    // alfabeto FSK441 (indice nc 0..47); codeOf: primo indice del carattere, -1 se non c'e' (per il generatore dei test)
    char charOf (int nc);
    int codeOf (char c);

    // testo: spazi doppi tolti; plausibile = lettere e cifre prevalenti e almeno una parola che sembra un nominativo
    // o un rapporto/conferma (R26, 27, RRR, 73, TNX, CQ)
    std::string cleanText (std::string const& s);
    bool plausibleText (std::string const& s);

    // riga del motore principale (MSHV) dello stesso periodo, per non ripetere le righe
    struct MainLine
    {
      double t {0};
      int ms {0};
      int df {0};             // kUnknownDf: DF non noto, il doppione si giudica da tempo e testo
      std::string text;
    };

    // IC8TEM-Claude (11/12, voce 210, prova a vista): nel programma la riga di MSHV arriva col segnale
    // MshvEngine::decoded, che per FSK441 porta la colonna 7 (f0, la frequenza del ping, es. 1765 Hz) e non il DF
    // (colonna 5): confrontata col DF di N faceva passare per «nuova (N)» ogni doppione (periodo 120300, RRR)
    int constexpr kUnknownDf = -100000;
    // la riga N e' gia' stata data dal motore principale: stesso ping (tempo entro 0,5 s o durate che si sovrappongono,
    // DF entro 100 Hz) e stesso testo (uguale, o un pezzo comune lungo almeno il 70% della riga N, o tutte le sue parole
    // nella riga di MSHV). Revisione: col solo «pezzo di 4 caratteri» il mio nominativo, che c'e' quasi sempre in tutte e
    // due, nascondeva una riga N piu' completa («IC8TEM» di MSHV contro «IC8TEM IK0ABC 26» di N)
    bool duplicateOf (Line const& n, std::vector<MainLine> const& main);
    bool sameText (std::string const& n, std::string const& main);
  }
}

#endif
