#ifndef NBM_DOPPLER_STEP_HPP
#define NBM_DOPPLER_STEP_HPP

// NBMODES-IC8TEM voce 107 (voce 79): correzioni Doppler RX/TX date alla radio
// arrotondate in modo coerente al passo della radio, senza oscillazioni fra un
// aggiornamento e l'altro.
//
// - Passo: dalla risoluzione della radio (Impostazioni › Radio), come in WSJT-X:
//   |res| > 2 -> 100 Hz, |res| > 1 -> 20 Hz, |res| = 1 -> 10 Hz, 0 -> 1 Hz;
//   res < 0 = la radio tronca (verso zero).
// - Arrotondamento al piu' vicino simmetrico sui negativi (voce 27: prima
//   -130 diventava 0 invece di -100). roundToStep(-x) == -roundToStep(x), cosi'
//   con CFOM (TX = -RX + Tx Shift) RX e TX restano speculari dopo il passo.
// - Niente oscillazioni: astrosub da' le Doppler gia' arrotondate all'Hz
//   (nint) e CFOM ne prende la meta' (divisione intera): vicino a un mezzo Hz,
//   o a meta' passo della radio, il valore puo' andare avanti e indietro di 1 Hz
//   fra un aggiornamento (1 s) e l'altro, e la radio riceveva un passo intero
//   avanti e indietro. StepHold segue subito la Doppler nella sua direzione,
//   ma torna indietro solo se il valore grezzo si e' mosso all'indietro di
//   piu' di kReversalHz: un tremolio di 1 Hz non cambia piu' quello che va
//   alla radio. Lo scarto che resta lo misura Astro::echoAudioOffset sulle
//   correzioni davvero date alla radio (voce 27), quindi l'eco non si perde.
//
// Funzioni pure, senza Qt, per provarle in test_doppler_step.

namespace nbm
{
  namespace doppler
  {
    // margine all'indietro: copre il nint di astrosub (+/-1 Hz) e la meta'
    // intera di CFOM (+/-1 Hz)
    constexpr long long kReversalHz = 2;

    // passo della radio in Hz dalla risoluzione (0 = 1 Hz, nessun arrotondamento)
    inline int stepForResolution (int res)
    {
      return (res > 2 || res < -2) ? 100 : (res > 1 || res < -1) ? 20 : res ? 10 : 1;
    }

    inline bool truncatesForResolution (int res)
    {
      return res < 0;
    }

    // IC8TEM-Claude (25/12, voce 790, IC8TEM: «È lo sked»): frequenza scritta a mano -> frequenza nominale. Col Doppler della
    // Luna il numero scritto e' lo sked e la correzione la aggiunge NBMODES (prima lo sked si spostava del Doppler). Con una
    // coppia crossband la correzione e' la deriva dell'LNB: li' si scrive, come prima, la frequenza che si vede
    inline long long nominalFromTyped (long long typed, long long shownMinusNominal, bool pair)
    {
      return pair ? typed - shownMinusNominal : typed;
    }

    inline long long roundToStep (long long x, int step, bool truncate)
    {
      if (step <= 1) return x;
      if (truncate) return x / step * step;            // verso zero
      long long const half = step / 2;
      return (x >= 0 ? (x + half) / step : -((-x + half) / step)) * step;
    }

    // Una correzione (RX o TX) con il suo ultimo valore dato alla radio.
    class StepHold
    {
    public:
      void reset ()
      {
        valid_ = false;
        dir_ = 0;
      }

      long long sent () const { return sent_; }
      bool valid () const { return valid_; }

      // valore grezzo (Hz) -> valore da dare alla radio
      long long update (long long raw, int step, bool truncate)
      {
        if (step < 1) step = 1;
        long long const target = roundToStep (raw, step, truncate);
        if (!valid_ || step != step_ || truncate != truncate_)
          {
            valid_ = true;
            step_ = step;
            truncate_ = truncate;
            dir_ = 0;
            sent_ = target;
            return sent_;
          }
        if (target == sent_) return sent_;
        int const dir = target > sent_ ? 1 : -1;
        if (dir_ != 0 && dir != dir_)
          {
            // all'indietro: solo se il grezzo, riportato indietro del
            // margine, porta ancora oltre l'ultimo valore dato
            long long const back = roundToStep (raw - dir * kReversalHz, step, truncate);
            if ((back - sent_) * dir <= 0) return sent_;
          }
        dir_ = dir;
        sent_ = target;
        return sent_;
      }

    private:
      bool valid_ {false};
      bool truncate_ {false};
      int step_ {1};
      int dir_ {0};
      long long sent_ {0};
    };

    // Coppia RX/TX: si azzera quando cambiano il metodo o il Tx Shift (salto voluto)
    class RxTxHold
    {
    public:
      struct Pair
      {
        long long rx;
        long long tx;
      };

      void reset ()
      {
        rx_.reset ();
        tx_.reset ();
        keyed_ = false;
      }

      Pair update (long long rawRx, long long rawTx, int res, int method, long long shift)
      {
        if (!keyed_ || method != method_ || shift != shift_)
          {
            rx_.reset ();
            tx_.reset ();
            keyed_ = true;
            method_ = method;
            shift_ = shift;
          }
        int const step = stepForResolution (res);
        bool const trunc = truncatesForResolution (res);
        // della TX si arrotonda solo la parte Doppler (TX - Tx Shift): lo shift
        // (multiplo di 1 kHz) non si tocca e con CFOM RX e TX restano speculari
        // anche a meta' passo (2475 + 2 MHz non va arrotondato come un numero solo)
        long long const base = shift % step == 0 ? shift : 0;
        return {rx_.update (rawRx, step, trunc), base + tx_.update (rawTx - base, step, trunc)};
      }

    private:
      StepHold rx_;
      StepHold tx_;
      bool keyed_ {false};
      int method_ {0};
      long long shift_ {0};
    };
  }
}

#endif
