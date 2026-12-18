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

    // IC8TEM-Claude (18/12, voce 490, IC8TEM: «Ridurre solo se non ce la fa»): quando ridurre la banda a 3000 Hz e
    // quando tornare a 4000. Guarda la stessa misura del regolatore del carico (DecodeLoadGovernor, NbmDecodeLoad.hpp):
    // la durata della decodifica finale contro il tempo utile (4 s FT8, 2 s FT4, 30% del periodo negli altri).
    //  - riduce quando kLateToReduce delle ultime kWindow decodifiche sono oltre il tempo: una sola lenta (antivirus,
    //    salvataggio di CALL3) non basta; con «2 su 3» (revisione) anche un PC a cavallo del limite (in ritardo, in
    //    tempo, in ritardo...) viene ridotto, dove «2 di fila» non scattava mai;
    //  - le prime kSkip decodifiche dopo l'avvio, un nuovo modo o un cambio delle impostazioni non contano: nella prova
    //    della voce 490 la prima decodifica dopo l'avvio durava 7-17 s anche sull'i7 (revisione: falso positivo);
    //  - torna a 4000 dopo need () decodifiche di fila sotto kFastPct% del tempo: misurate a 3000 Hz, con il +11-27%
    //    dei 4000 Hz restano sotto l'80% del tempo. Una decodifica oltre il kFastPct% azzera il conto;
    //  - se dopo un ritorno a 4000 si deve ridurre di nuovo entro kRelapsePeriods decodifiche, il ritorno successivo
    //    chiede il doppio (20, 40, 80, al massimo 160 decodifiche: 5-40 minuti in FT8), cosi' un PC al confine non
    //    cambia banda ogni pochi minuti;
    //  - reset () (nuovo modo, impostazioni del decoder): di nuovo 4000 Hz, conti a zero e di nuovo kSkip da saltare; il raddoppio resta per la
    //    sessione, perche' dice quanto e' veloce il PC.
    class BandGuard
    {
    public:
      static int constexpr kLateToReduce = 2;
      static int constexpr kWindow = 3;
      static int constexpr kSkip = 2;
      static int constexpr kFastPct = 60;
      static int constexpr kRestoreBase = 20;
      static int constexpr kRestoreMax = 160;
      static int constexpr kRelapsePeriods = 40;

      enum class Change {None, Reduced, Restored};

      bool reduced () const {return reduced_;}
      int need () const {return need_;}
      int fastRun () const {return fast_;}

      void reset ()
      {
        reduced_ = false;
        hist_ = 0;
        skip_ = kSkip;
        fast_ = 0;
        sinceRestore_ = 1 << 20;
      }

      // una decodifica finale finita: durata e tempo utile in ms
      Change observe (long long elapsedMs, long long budgetMs)
      {
        if (elapsedMs < 0 || budgetMs <= 0) return Change::None;
        if (skip_ > 0) {--skip_; return Change::None;}
        if (sinceRestore_ < (1 << 20)) ++sinceRestore_;
        bool const late = elapsedMs > budgetMs;
        if (!reduced_)
          {
            hist_ = ((hist_ << 1) | (late ? 1u : 0u)) & ((1u << kWindow) - 1);
            int n = 0;
            for (unsigned h = hist_; h; h >>= 1) n += int (h & 1u);
            if (n < kLateToReduce) return Change::None;
            reduced_ = true;
            hist_ = 0;
            fast_ = 0;
            if (sinceRestore_ <= kRelapsePeriods) need_ = std::min (kRestoreMax, need_ * 2);
            return Change::Reduced;
          }
        fast_ = (elapsedMs * 100 <= budgetMs * kFastPct) ? fast_ + 1 : 0;
        if (fast_ < need_) return Change::None;
        reduced_ = false;
        fast_ = 0;
        hist_ = 0;
        sinceRestore_ = 0;
        return Change::Restored;
      }

    private:
      bool reduced_ {false};
      unsigned hist_ {0};   // ultime kWindow decodifiche, 1 = oltre il tempo (la piu' recente nel bit 0)
      int skip_ {kSkip};
      int fast_ {0};
      int need_ {kRestoreBase};
      int sinceRestore_ {1 << 20};
    };
  }
}

#endif
