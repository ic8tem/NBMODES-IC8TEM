#ifndef NBM_DECODE_LOAD_HPP_
#define NBM_DECODE_LOAD_HPP_
// NBMODES-IC8TEM: adattamento del decoder alla potenza del PC.
// Si misura il tempo di ogni decodifica finale dal vivo. Se supera il tempo disponibile si toglie lavoro
// (livello +1, o +2 se molto oltre); dopo una serie di decodifiche ben dentro il tempo si restituisce
// un livello. Se un livello restituito torna subito a sforare, per il prossimo tentativo servono
// il doppio delle decodifiche veloci (massimo 48), così il decoder non oscilla.
// Livello 0 = impostazioni scelte dall'utente, che non vengono mai modificate.
#include <QString>
#include <QtGlobal>
#include <algorithm>

namespace nbm
{
  struct Ft8Work { int cycles; int sensitivity; int candthin {100}; };

  // 1.1.0 (richiesta del 2/12 08:39): candidate list thinning di JTDX come PRIMI gradini del regolatore,
  // prima di togliere sensibilita' e cicli. Misura sul decoder multithread di NBMODES, 40 WAV FT8 del 1/12:
  //   100% 1694 righe 87,2 s | 60% 1695 righe 82,2 s (-6%) | 40% 1691 righe 76,2 s (-13%) | 25% 1679 righe 64,6 s (-26%)
  // cioe' a 25% si perde lo 0,9% delle righe per un quarto del tempo, molto meno che togliendo un ciclo.
  constexpr int kThinSteps = 3;
  inline int candthin_at (int level) {static int const t[] = {100, 60, 40, 25}; return t[std::min (std::max (level, 0), kThinSteps)];}

  // IC8TEM-Claude (5/12, D11): gradini dei candidati che il regolatore puo' usare: kThinSteps con la riduzione
  // Automatica, 0 se l'utente l'ha fissata (Spenta o 60/40/25%). Prima i tre gradini restavano anche col valore
  // fisso: sul PC lento simulato (1 core) 5 periodi oltre il tempo all'avvio invece di 2, gradini che non toglievano nulla.
  inline int ft8_thin_steps (int fixedCandThin) {return fixedCandThin >= 10 && fixedCandThin <= 100 ? 0 : kThinSteps;}

  // Sequenza dei livelli FT8 multithread: prima la sensibilità 3 -> 2 (niente sottopassaggio),
  // poi i cicli uno alla volta fino a 1, infine la sensibilità 2 -> 1 (soglia normale).
  inline Ft8Work ft8_work_at (int cycles, int sensitivity, int level, int thinSteps = kThinSteps)
  {
    thinSteps = std::min (std::max (thinSteps, 0), kThinSteps);
    Ft8Work w {std::max (1, cycles), std::max (1, sensitivity), candthin_at (std::min (level, thinSteps))};
    for (int i = 0; i < level - thinSteps; ++i)
      {
        if (w.sensitivity == 3) w.sensitivity = 2;
        else if (w.cycles > 1) --w.cycles;
        else if (w.sensitivity == 2) w.sensitivity = 1;
        else break;
      }
    return w;
  }

  inline int ft8_max_level (int cycles, int sensitivity, int thinSteps = kThinSteps)
  {
    int n = 0;
    while (true)
      {
        auto const a = ft8_work_at (cycles, sensitivity, n, thinSteps);
        auto const b = ft8_work_at (cycles, sensitivity, n + 1, thinSteps);
        if (a.cycles == b.cycles && a.sensitivity == b.sensitivity && a.candthin == b.candthin) return n;
        ++n;
      }
  }

  // Profondità (Quick=1, Medium=2, Deep=3) per FT4 e per FT8 a un solo thread
  inline int depth_at (int depth, int level) {return std::max (1, depth - level);}
  inline int depth_max_level (int depth) {return std::max (0, depth - 1);}

  // IC8TEM-Claude (11/12, voce 191 = proposta Q5 di studi/PROPOSTE-Q65.md, IC8TEM: «Q1 Q2 Q5 Q7 sono d'accordo»):
  // anche il Q65 si adatta al PC. Nel Q65 la profondita' decide i tentativi di q65_loops (Quick 1x1, Medium 3x3,
  // Deep 5x5 in frequenza e tempo, lib/qra/q65/q65_loops.f90), cioe' proprio il lavoro che manda fuori tempo un
  // PC a 2 core; si toglie quella, come per FT4 e FT8 a un thread. Ma la profondita' decide anche le iterazioni del
  // decoder (40/60/100) e, solo con Deep, l'allargamento della ricerca dello spread Doppler (lib/q65_decode.f90:443-449)
  // usato dalle decodifiche a lista e mediate dell'EME: per questo in EME il regolatore non riduce (q65_max_level).
  inline bool adapt_mode (QString const& mode)
  {
    return mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4") || mode == QLatin1String ("Q65");
  }
  inline bool adapt_by_depth (QString const& mode, bool ft8Multithread)
  {
    return mode == QLatin1String ("FT4") || mode == QLatin1String ("Q65") || (mode == QLatin1String ("FT8") && !ft8Multithread);
  }

  // Q65 fuori tempo: le impostazioni dell'operatore che costano di piu' e che il regolatore non tocca.
  // F Tol oltre 100 Hz allarga la ricerca in frequenza (Primer EME a microonde p.10: 100 Hz basta quasi sempre);
  // Max Drift diverso da 0 aggiunge la ricerca della deriva (50 = stadio W3SZ dell'aircraft scatter, il piu' pesante).
  // Tempo per una risposta puntuale: il Q65 decodifica a fine periodo (13,8 s nei 15 s, 27,6 nei 30, 56,4 nei 60,
  // 117,5 nei 120, 296,6 nei 300) e il cambio della TX gia' partita accetta al massimo 3 s (NbmTxSwitch.hpp): oltre
  // la risposta slitta di un periodo. Il 30% del periodo (decode_budget_ms) nel Q65-60 lasciava 18 s: troppo.
  // Valori della proposta Q5 (3 s nei 15 s, ~10 s nei 60 s) arrotondati sulla finestra della risposta.
  inline qint64 q65_budget_ms (double trPeriodSeconds)
  {
    if (trPeriodSeconds <= 16.) return 4000;
    if (trPeriodSeconds <= 31.) return 6000;
    if (trPeriodSeconds <= 61.) return 8000;
    if (trPeriodSeconds <= 121.) return 10000;
    return 15000;
  }

  // Gradini concessi nel Q65: in EME («Decode after EME delay») nessuno, la sensibilita' conta piu' di un periodo
  // di ritardo; altrimenti (aircraft scatter, ionoscatter, tropo) fino a Quick come FT4.
  inline int q65_max_level (int depth, bool eme) {return eme ? 0 : depth_max_level (depth);}

  enum Q65Hint {Q65HintNone = 0, Q65HintFtol = 1, Q65HintDrift = 2};
  inline int q65_hints (int ftol, int maxDrift)
  {
    return (ftol > 100 ? Q65HintFtol : 0) | (maxDrift > 0 ? Q65HintDrift : 0);
  }

  class DecodeLoadGovernor
  {
  public:
    void reset () {level_ = 0; good_ = 0; need_ = 6; sinceUp_ = 99; farOver_ = 0;}
    int level () const {return level_;}

    // IC8TEM-Claude (11/12, voce 191): un livello misurato in un modo non vale nell'altro (FT8 multithread conta
    // cicli e sensibilita', il Q65 la profondita') e nemmeno in un altro periodo (Quick raggiunto nel Q65-300
    // resterebbe nel Q65-15 e risalire chiede da 6 a 48 decodifiche buone): chiave = modo e periodo.
    // Restituisce true se ha azzerato.
    bool follow_mode (QString const& mode)
    {
      if (mode == mode_) return false;
      bool const first = mode_.isEmpty ();
      mode_ = mode;
      if (first) return false;
      reset ();
      return true;
    }

    // Restituisce true se il livello è cambiato.
    // IC8TEM-Claude (5/12, D11): fastFloor = livello a cui saltare subito se la decodifica supera il tempo di oltre
    // il 25% per DUE decodifiche di fila (FT8 multithread Automatico: kThinSteps, cioe' 25% dei candidati). I gradini
    // 60% e 40% tolgono solo il 7-12% del tempo l'uno: sul PC lento simulato (1 core) salirli uno per periodo dava
    // 4 periodi in ritardo all'avvio, col salto 3. Due di fila e non una: una sola decodifica lenta (antivirus, primo
    // avvio) porterebbe al 25% un PC che di solito sta nel tempo, e da li' non scenderebbe piu' (al 25% resta sopra
    // il 45% del tempo). 0 = nessun salto (FT4, FT8 a un thread, riduzione dei candidati fissata).
    // IC8TEM-Claude (18/12, voce 490, IC8TEM: «Ridurre solo se non ce la fa», prima la banda e poi cicli e
    // sensibilita'; 18/12 pomeriggio: «Prima i 3000 Hz», il regolatore sale solo se a 3000 Hz il decoder e' ancora in
    // ritardo): spare > 0 = questa decodifica in ritardo l'ha presa la banda (nbm::decodeband::governorSpare). Era
    // misurata a 4000 Hz: non alza il livello, nemmeno oltre il 175%, non conta per il salto ai candidati (farOver_) ne'
    // per il raddoppio; azzera solo il conto delle buone. Giudicano le decodifiche dopo, a 3000 Hz.
    bool observe (qint64 elapsedMs, qint64 budgetMs, int maxLevel, int fastFloor = 0, int spare = 0)
    {
      if (elapsedMs < 0 || budgetMs <= 0) return false;
      int const old = level_;
      ++sinceUp_;
      if (elapsedMs <= budgetMs) farOver_ = 0;
      if (elapsedMs > budgetMs && spare > 0) {good_ = 0; farOver_ = 0;}
      else if (elapsedMs > budgetMs)
        {
          level_ += (elapsedMs > budgetMs * 7 / 4) ? 2 : 1;
          farOver_ = elapsedMs * 4 > budgetMs * 5 ? farOver_ + 1 : 0;
          if (fastFloor > 0 && farOver_ >= 2) level_ = std::max (level_, fastFloor);
          good_ = 0;
          if (sinceUp_ <= 3) need_ = std::min (48, need_ * 2);   // il livello restituito non regge
        }
      else if (elapsedMs * 100 < budgetMs * 45)
        {
          if (level_ > 0 && ++good_ >= need_) {--level_; good_ = 0; sinceUp_ = 0;}
        }
      else good_ = 0;
      level_ = std::max (0, std::min (level_, maxLevel));
      return level_ != old;
    }

  private:
    int level_ {0};
    int good_ {0};
    int need_ {6};
    int sinceUp_ {99};
    int farOver_ {0};   // decodifiche di fila oltre il 125% del tempo
    QString mode_;
  };

  // IC8TEM-Claude (1/1/2027, voce 931, IC8TEM: «decoder gia' al minimo e ancora in ritardo: avviso una volta per sessione»):
  // vero una volta sola, quando in 4 delle ultime 6 decodifiche dello stesso modo il decoder era gia' al minimo e ha finito
  // lo stesso oltre il tempo. Una decodifica lenta ogni tanto (antivirus) non basta. Il Q65 ha il suo avviso (voce 791)
  class FloorLateWatch
  {
  public:
    static constexpr int kWindow = 6;
    static constexpr int kLate = 4;
    // atFloor: il regolatore non aveva piu' niente da togliere GIA' in questa decodifica
    bool observe (QString const& mode, bool atFloor, qint64 elapsedMs, qint64 budgetMs)
    {
      if (warned_ || elapsedMs < 0 || budgetMs <= 0) return false;
      if (mode != QLatin1String ("FT8") && mode != QLatin1String ("FT4")) return false;
      if (mode != mode_ || !atFloor) last_ = 0;
      mode_ = mode;
      if (!atFloor) return false;
      bool const late = elapsedMs > budgetMs;
      last_ = ((last_ << 1) | unsigned (late)) & ((1u << kWindow) - 1);
      int n = 0;
      for (int i = 0; i < kWindow; ++i) n += int ((last_ >> i) & 1u);
      if (!late || n < kLate) return false;
      return warned_ = true;
    }

  private:
    QString mode_;
    unsigned last_ {0};
    bool warned_ {false};
  };

  // Tempo disponibile per la decodifica finale: oltre, la risposta automatica partirebbe in ritardo
  // e la decodifica invaderebbe il periodo successivo.
  inline qint64 decode_budget_ms (double trPeriodSeconds)
  {
    if (trPeriodSeconds <= 8.) return 2000;    // FT4
    if (trPeriodSeconds <= 16.) return 4000;   // FT8
    return qint64 (trPeriodSeconds * 1000. * 0.3);
  }
}
#endif
