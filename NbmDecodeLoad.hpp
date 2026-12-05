#ifndef NBM_DECODE_LOAD_HPP_
#define NBM_DECODE_LOAD_HPP_
// NBMODES-IC8TEM: adattamento del decoder alla potenza del PC.
// Si misura il tempo di ogni decodifica finale dal vivo. Se supera il tempo disponibile si toglie lavoro
// (livello +1, o +2 se molto oltre); dopo una serie di decodifiche ben dentro il tempo si restituisce
// un livello. Se un livello restituito torna subito a sforare, per il prossimo tentativo servono
// il doppio delle decodifiche veloci (massimo 48), così il decoder non oscilla.
// Livello 0 = impostazioni scelte dall'utente, che non vengono mai modificate.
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

  class DecodeLoadGovernor
  {
  public:
    void reset () {level_ = 0; good_ = 0; need_ = 6; sinceUp_ = 99; farOver_ = 0;}
    int level () const {return level_;}

    // Restituisce true se il livello è cambiato.
    // IC8TEM-Claude (5/12, D11): fastFloor = livello a cui saltare subito se la decodifica supera il tempo di oltre
    // il 25% per DUE decodifiche di fila (FT8 multithread Automatico: kThinSteps, cioe' 25% dei candidati). I gradini
    // 60% e 40% tolgono solo il 7-12% del tempo l'uno: sul PC lento simulato (1 core) salirli uno per periodo dava
    // 4 periodi in ritardo all'avvio, col salto 3. Due di fila e non una: una sola decodifica lenta (antivirus, primo
    // avvio) porterebbe al 25% un PC che di solito sta nel tempo, e da li' non scenderebbe piu' (al 25% resta sopra
    // il 45% del tempo). 0 = nessun salto (FT4, FT8 a un thread, riduzione dei candidati fissata).
    bool observe (qint64 elapsedMs, qint64 budgetMs, int maxLevel, int fastFloor = 0)
    {
      if (elapsedMs < 0 || budgetMs <= 0) return false;
      int const old = level_;
      ++sinceUp_;
      if (elapsedMs <= budgetMs) farOver_ = 0;
      if (elapsedMs > budgetMs)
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
