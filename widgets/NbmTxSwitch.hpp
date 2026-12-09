// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 0, IC8TEM: «Cambiare la TX in aria»; domande dell'8/12 sera: «Finche' si decodifica»,
// registrazione «A fine periodo di TX», Multi Answer «puoi cambiare entro 4,4 sec in ft8 e 2,1 sec in ft4 se non hai
// attivi SMSG per quella stazione», CQ -> risposta entro 3 s: «Si', stessa regola»).
//
// Cambio del messaggio di una TX FT8/FT4 gia' in aria. Il Modulator non riparte: continua dal campione in corso con
// l'onda nuova, quindi chi ascolta riceve i simboli VECCHI fino al punto del cambio e i NUOVI dopo. I simboli uguali
// nei due messaggi non fanno danno: nello stesso QSO (-05, R-05, RR73, 73) i primi 58 bit sono i due nominativi e
// in FT8 i primi 19 simboli dati coincidono (diverso dal simbolo 26, 4,66 s dall'inizio del periodo); in FT4 coincide
// tutto il primo blocco dati (diverso dal simbolo 37, 2,12 s). Prima di li' il messaggio in aria e' ESATTAMENTE quello
// nuovo. Dopo, i simboli dati gia' andati sono SBAGLIATI (non mancanti come in una partenza tardiva): il codice LDPC ne
// regge pochi, misurati con ft8sim/ft4sim (docs/TX-IN-ARIA-MISURE.md).
//
// Solo decisioni pure (niente Qt GUI, niente Fortran): i toni li calcola il chiamante (genft8_/genft4_).
#pragma once

#include <QString>
#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace txswitch
  {
    // disposizione dei simboli in aria: inizio del primo simbolo dall'inizio del periodo (Modulator: FT8 500 ms,
    // FT4 300 ms piu' un simbolo di rampa), durata del simbolo, numero di toni (senza rampa)
    struct Layout
    {
      int nsym {0};
      double t0 {0.0};
      double tsym {1.0};
      int ramp {0};
    };

    inline Layout layout (QString const& mode)
    {
      if (mode == QLatin1String ("FT8")) return {79, 0.5, 0.16, 0};
      if (mode == QLatin1String ("FT4")) return {103, 0.3, 0.048, 1};
      return {};
    }

    // simboli di sincronismo (Costas): uguali in tutti i messaggi, non contano mai come sbagliati
    inline bool isSync (QString const& mode, int k)
    {
      if (mode == QLatin1String ("FT8")) return k < 7 || (k >= 36 && k < 43) || k >= 72;
      if (mode == QLatin1String ("FT4")) return k < 4 || (k >= 33 && k < 37) || (k >= 66 && k < 70) || k >= 99;
      return false;
    }

    inline int firstDataSymbol (QString const& mode) {return mode == QLatin1String ("FT4") ? 4 : 7;}

    inline double symbolStartS (Layout const& l, int k) {return l.t0 + (k + l.ramp) * l.tsym;}

    // simbolo in aria all'istante t (secondi dall'inizio del periodo); negativo prima dell'inizio
    inline int symbolAt (Layout const& l, double t)
    {
      return int (std::floor ((t - l.t0) / l.tsym)) - l.ramp;
    }

    inline int firstDiff (int const * a, int const * b, int n)
    {
      for (int k = 0; k < n; ++k)
        if (a[k] != b[k]) return k;
      return n;
    }

    // il filtro gaussiano (GFSK) allunga ogni simbolo di circa un simbolo per parte: il cambio e' esatto se arriva
    // almeno un simbolo e mezzo prima del primo simbolo diverso (FT8 simbolo 26 -> 4,42 s; FT4 simbolo 37 -> 2,05 s)
    double constexpr kGfskMarginSymbols = 1.5;

    inline double exactLimitS (QString const& mode, int diff)
    {
      auto const l = layout (mode);
      return symbolStartS (l, diff) - kGfskMarginSymbols * l.tsym;
    }

    // simboli dati gia' andati con il messaggio vecchio (dal primo diverso a quello in aria, piu' quello che il
    // filtro gaussiano mescola): sono quelli che il decoder riceve sbagliati
    inline int wrongDataSymbols (QString const& mode, int diff, double t)
    {
      auto const l = layout (mode);
      if (l.nsym <= 0) return 0;
      int const last = std::min (l.nsym - 1, symbolAt (l, t) + 1);
      int n = 0;
      for (int k = std::max (0, diff); k <= last; ++k)
        if (!isSync (mode, k)) ++n;
      return n;
    }

    // simboli dati gia' andati che nei due messaggi sono davvero diversi (gli uguali non fanno danno)
    inline int differingDataSymbols (QString const& mode, int const * a, int const * b, double t)
    {
      auto const l = layout (mode);
      if (l.nsym <= 0) return 0;
      int const last = std::min (l.nsym - 1, symbolAt (l, t) + 1);
      int n = 0;
      for (int k = 0; k <= last; ++k)
        if (!isSync (mode, k) && a[k] != b[k]) ++n;
      return n;
    }

    // i due messaggi hanno gli stessi nominativi (stesso QSO): diversi solo dal simbolo 26 in FT8, 37 in FT4
    inline bool sameCalls (QString const& mode, int diff)
    {
      return diff >= (mode == QLatin1String ("FT4") ? 37 : 26);
    }

    // Limiti MISURATI (8/12, docs/TX-IN-ARIA-MISURE.md: ft8sim/ft4sim, 15 messaggi per punto, decoder di NBMODES, jt9 di
    // WSJT-X 2.7 senza a priori e FT8/FT4 di MSHV; FT8 -17/-20/-21 dB, FT4 -13/-16 dB). Il numero di simboli sbagliati
    // da solo non basta a prevederlo (CQ -> risposta regge 9 simboli sbagliati, -05 -> RR73 ne perde gia' con 4 a
    // -20 dB): si usa l'ultimo istante in cui TUTTI i decoder decodificano ancora come il messaggio pulito.
    //  - stesso QSO: solo il cambio esatto. NBMODES e jt9 reggerebbero fino a 5,0 s in FT8 (2,5 s in FT4), ma MSHV
    //    con i segnali deboli perde appena il cambio non e' piu' esatto (-20 dB: 4-5/15 esatto, 1-2/15 a 5 s);
    //  - nominativi diversi (CQ -> risposta): FT8 2,0 s (MSHV a -17 dB 15/15, a 2,5 s 13/15, a 3 s 6/15; NBMODES e jt9
    //    15/15 fino a 3 s), FT4 1,5 s (NBMODES e jt9 15/15 fino a 2,0 s; MSHV in FT4 non misurato: prudenza).
    inline double measuredLimitS (QString const& mode, int diff)
    {
      bool const ft4 = mode == QLatin1String ("FT4");
      if (sameCalls (mode, diff)) return 0.0;   // decide: vale il limite esatto
      return ft4 ? 1.5 : 2.0;
    }

    // Multi Answer (IC8TEM 8/12): solo cambi esatti, mai oltre 4,4 s in FT8 e 2,1 s in FT4
    inline double maCapS (QString const& mode) {return mode == QLatin1String ("FT4") ? 2.1 : 4.4;}

    enum class Kind
    {
      Same,      // stesso messaggio: niente da cambiare
      Exact,     // in aria va esattamente il messaggio nuovo
      Mixed,     // qualche simbolo dati sbagliato, entro quanto il decoder regge (solo senza Multi Answer)
      TooLate    // non piu' decodificabile: il vecchio finisce intero, il nuovo parte al periodo dopo
    };

    struct Decision
    {
      Kind kind {Kind::TooLate};
      int diff {0};          // primo simbolo diverso
      int wrong {0};         // simboli dati sbagliati se si cambia adesso
      double limitS {0.0};   // ultimo istante utile per questo cambio
    };

    // t = istante (s dall'inizio del periodo) in cui i campioni nuovi escono davvero dalla scheda audio
    // (ora + buffer audio non ancora suonato, vedi latencyS). ma: regole della Multi Answer (solo esatto, tetto
    // 4,4/2,1 s, mai con un messaggio composto SMSG).
    inline Decision decide (QString const& mode, int const * oldTones, int const * newTones, double t, bool ma,
                            bool smsg = false)
    {
      Decision d;
      auto const l = layout (mode);
      if (l.nsym <= 0) return d;
      d.diff = firstDiff (oldTones, newTones, l.nsym);
      if (d.diff >= l.nsym)
        {
          d.kind = Kind::Same;
          d.limitS = 1e9;
          return d;
        }
      d.wrong = t < exactLimitS (mode, d.diff) ? 0 : std::max (1, differingDataSymbols (mode, oldTones, newTones, t));
      if (ma)
        {
          d.limitS = smsg ? 0.0 : std::min (exactLimitS (mode, d.diff), maCapS (mode));
          d.kind = !smsg && t <= d.limitS ? Kind::Exact : Kind::TooLate;
          return d;
        }
      double const exact = exactLimitS (mode, d.diff);
      d.limitS = std::max (exact, measuredLimitS (mode, d.diff));
      if (t <= exact) d.kind = Kind::Exact;
      else if (t <= d.limitS) d.kind = Kind::Mixed;
      else d.kind = Kind::TooLate;
      return d;
    }

    // CQ -> risposta (1.3.31, IC8TEM 6/12 «entro 3 secondi», 8/12 «stessa regola»): i nominativi cambiano dal primo
    // simbolo dati, vale il limite misurato per i nominativi diversi, mai oltre i 3 s gia' decisi
    inline double crossLimitS (QString const& mode)
    {
      return std::min (3.0, measuredLimitS (mode, firstDataSymbol (mode)));
    }

    // ritardo fra il ricalcolo dell'onda e l'uscita dei campioni nuovi: un giro di guiUpdate (100 ms) piu' il buffer
    // audio gia' riempito dal Modulator. Il buffer lo sceglie Qt (WSJT_TX_AUDIO_BUFFER_FRAMES lo forza) e vive nel
    // thread audio: non lo si interroga da qui, si conta per prudenza 0,4 s (con WASAPI di solito 0,1-0,3 s)
    double constexpr kAssumedTxBufferS = 0.4;

    inline double latencyS (double bufferS = kAssumedTxBufferS)
    {
      return qBound (0.1, 0.1 + bufferS, 1.0);
    }

    inline char const * kindName (Kind k)
    {
      switch (k)
        {
        case Kind::Same: return "uguale";
        case Kind::Exact: return "esatto";
        case Kind::Mixed: return "misto";
        default: return "troppo tardi";
        }
    }
  }
}
