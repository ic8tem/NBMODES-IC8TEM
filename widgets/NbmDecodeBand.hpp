#ifndef NBM_DECODE_BAND_HPP
#define NBM_DECODE_BAND_HPP

// IC8TEM-Claude (17/12, voce 483 seguito, IC8TEM: «Decodifica sempre fino a 4000 Hz»): lo spettro parte di base da
// 0-3000 Hz (voce 483), ma il limite alto della decodifica (nfb) non segue piu' il bordo destro dello spettro quando e'
// piu' basso: e' almeno 4000 Hz. Se lo spettro va oltre, vale il bordo dello spettro, come prima (WideGraph::Fmax ()
// arriva al massimo a 5000 Hz). Vale per il decoder principale, la fase tardiva e il secondo canale SDR del doppio
// ascolto; non cambia le eccezioni dei modi (Hound a 1000 Hz, FST4 coi suoi limiti, filtro RX della radio della voce 253).
//
// IC8TEM-Claude (18/12, voce 490, IC8TEM: «Ridurre solo se non ce la fa»): sui PC dove il decoder non finisce in tempo
// il limite minimo torna da 4000 a 3000 Hz da solo (BandGuard qui sotto), e lo si scrive nel registro verboso; sugli
// altri PC resta 4000. Misura della voce 490 (docs/studio-490-ottimizzazioni-finali.md): fino a 4000 Hz il decoder
// costa l'11% di CPU in piu' in FT8, il 14% in Q65 e il 18-27% in FT4; sul PC vecchio a 2 core circa 0,5-0,8 s di CPU
// in piu' a periodo FT8, mentre il tempo utile e' 4 s (FT8) e 2 s (FT4).

#include <algorithm>

namespace nbm
{
  namespace decodeband
  {
    int constexpr kMinHighHz = 4000;
    int constexpr kReducedHighHz = 3000;   // voce 490: limite minimo quando il PC non ce la fa

    // limite alto della decodifica dato il bordo destro dello spettro (Hz)
    constexpr int highHz (int spectrumHighHz)
    {
      return std::max (kMinHighHz, spectrumHighHz);
    }

    // voce 490: con «reduced» il minimo e' 3000 Hz invece di 4000 (lo spettro piu' largo scelto dall'operatore vince
    // sempre, come prima della voce 483)
    constexpr int highHz (int spectrumHighHz, bool reduced)
    {
      return std::max (reduced ? kReducedHighHz : kMinHighHz, spectrumHighHz);
    }

    // voce 490: un limite alto accettabile per lo spettro dato (pieno o ridotto); per le prove dal vivo
    constexpr bool isHighHz (int nfb, int spectrumHighHz)
    {
      return nfb == highHz (spectrumHighHz, false) || nfb == highHz (spectrumHighHz, true);
    }

    // IC8TEM-Claude (18/12, voce 490, IC8TEM: «Ridurre solo se non ce la fa»; ordine deciso il 18/12 mattina, riga
    // «Altre decisioni del 18/12 mattina» in REQUISITI): la banda e' il PRIMO gradino del regolatore del carico
    // (DecodeLoadGovernor, NbmDecodeLoad.hpp). Guarda la stessa misura: la durata della decodifica finale contro il tempo
    // utile (4 s FT8, 2 s FT4, quello del Q65).
    //  - riduce alla prima decodifica oltre il tempo: chi chiama passa al regolatore spare = 1 (governorSpare), cosi'
    //    quella decodifica toglie solo la banda, anche se e' oltre il 175% (18/12 pomeriggio, IC8TEM: «Prima i 3000 Hz»:
    //    il regolatore toglie cicli o sensibilita' solo se a 3000 Hz il decoder e' ancora in ritardo). Dalla successiva
    //    in ritardo in poi il regolatore sale come prima;
    //  - le prime kSkip decodifiche dopo l'avvio, un nuovo modo o un cambio delle impostazioni non contano: nella prova
    //    della voce 490 la prima decodifica dopo l'avvio durava 5-17 s anche sull'i7. Revisione: non contano nemmeno per
    //    il regolatore (skipping ()), se no all'avvio cicli e sensibilita' scendevano prima della banda;
    //  - effective = false (spettro scelto oltre 4000 Hz: la riduzione non cambierebbe il limite): la banda non si segna
    //    ridotta, il regolatore sale come prima (revisione: restava ridotta e scattava in silenzio stringendo lo spettro).
    //    Se era gia' ridotta resta ridotta e il conto delle veloci si azzera (seconda revisione: allargando e poi
    //    stringendo lo spettro tornava a 4000 con il regolatore ancora sopra lo 0);
    //  - torna a 4000 per ultima: solo con il regolatore di nuovo al livello 0 (cicli e sensibilita' dell'operatore) e
    //    dopo need () decodifiche di fila sotto kFastPct% del tempo; misurate a 3000 Hz, con il +11-27% dei 4000 Hz
    //    restano sotto l'80%. Una decodifica oltre il kFastPct%, o il regolatore sopra lo 0, azzera il conto;
    //  - se dopo un ritorno a 4000 si deve ridurre di nuovo entro kRelapsePeriods decodifiche, il ritorno successivo
    //    chiede il doppio (20, 40, 80, al massimo 160 decodifiche: 5-40 minuti in FT8), cosi' un PC al confine non
    //    cambia banda ogni pochi minuti;
    //    dopo kCalmPeriods decodifiche di fila in tempo senza riduzioni l'attesa torna a meta' (revisione: un PC veloce
    //    con un picco ogni tanto non deve restare a 160 per tutta la sessione);
    //  - reset () (nuovo modo, impostazioni del decoder): di nuovo 4000 Hz, conti e attesa da capo, di nuovo kSkip da
    //    saltare (revisione: l'attesa presa con i 2 s dell'FT4 non vale per l'FT8).
    class BandGuard
    {
    public:
      static int constexpr kSkip = 2;
      static int constexpr kFastPct = 60;
      static int constexpr kRestoreBase = 20;
      static int constexpr kRestoreMax = 160;
      static int constexpr kRelapsePeriods = 40;
      static int constexpr kCalmPeriods = 160;

      enum class Change {None, Reduced, Restored};

      bool reduced () const {return reduced_;}
      int need () const {return need_;}
      int fastRun () const {return fast_;}
      bool skipping () const {return skip_ > 0;}   // la prossima decodifica non conta (nemmeno per il regolatore)

      void reset ()
      {
        reduced_ = false;
        skip_ = kSkip;
        fast_ = 0;
        need_ = kRestoreBase;
        calm_ = 0;
        sinceRestore_ = 1 << 20;
      }

      // una decodifica finale finita: durata e tempo utile in ms; governorIdle = regolatore al livello 0 PRIMA di
      // questa decodifica; effective = la riduzione cambierebbe davvero il limite alto
      Change observe (long long elapsedMs, long long budgetMs, bool governorIdle, bool effective = true)
      {
        if (elapsedMs < 0 || budgetMs <= 0) return Change::None;
        if (skip_ > 0) {--skip_; return Change::None;}
        if (sinceRestore_ < (1 << 20)) ++sinceRestore_;
        bool const late = elapsedMs > budgetMs;
        if (!effective)
          {
            fast_ = 0;   // il limite e' quello dello spettro: niente da ridurre; una riduzione gia' presa resta
            return Change::None;
          }
        if (!reduced_)
          {
            if (!late)
              {
                if (++calm_ >= kCalmPeriods) {need_ = std::max (kRestoreBase, need_ / 2); calm_ = 0;}
                return Change::None;
              }
            calm_ = 0;
            reduced_ = true;
            fast_ = 0;
            if (sinceRestore_ <= kRelapsePeriods) need_ = std::min (kRestoreMax, need_ * 2);
            return Change::Reduced;
          }
        fast_ = (governorIdle && elapsedMs * 100 <= budgetMs * kFastPct) ? fast_ + 1 : 0;
        if (fast_ < need_) return Change::None;
        reduced_ = false;
        fast_ = 0;
        sinceRestore_ = 0;
        return Change::Restored;
      }

    private:
      bool reduced_ {false};
      int skip_ {kSkip};
      int fast_ {0};
      int need_ {kRestoreBase};
      int calm_ {0};   // decodifiche di fila in tempo a 4000 Hz
      int sinceRestore_ {1 << 20};
    };

    // 1 se questa decodifica l'ha presa la banda: si e' appena ridotta e la riduzione cambia davvero il limite (con lo
    // spettro oltre 4000 Hz non cambia niente e il regolatore sale come prima). Il regolatore non sale per questa
    // decodifica (DecodeLoadGovernor::observe, spare)
    constexpr int governorSpare (BandGuard::Change change, bool reductionChangesLimit)
    {
      return change == BandGuard::Change::Reduced && reductionChangesLimit ? 1 : 0;
    }
  }
}

#endif
