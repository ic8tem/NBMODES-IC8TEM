#ifndef NBM_WHEEL_DIAL_HPP
#define NBM_WHEEL_DIAL_HPP

// IC8TEM-Claude (28/12, voce 802, DK5EW: «when I scroll, it jumps back and forth. That only happens with you»):
// regola della rotella sulla frequenza.
//
// Il difetto: 150 ms dopo l'ultimo scatto la frequenza partiva per la radio e la rotella dimenticava tutto. Finche' la
// radio non conferma (0,3-2 s) OperatingFrequency rifiuta un'altra frequenza: gli scatti dati in quel momento si vedevano,
// venivano rifiutati in silenzio e la cifra tornava indietro. Inoltre l'aggiornamento di ogni secondo riscriveva il
// valore della radio mentre si girava.
//
// La regola:
// - dal primo scatto fino a poco dopo la conferma della radio comanda la frequenza della rotella: e' quella mostrata e
//   quella da cui parte lo scatto dopo;
// - radio occupata: si aspetta e si manda una sola volta l'ultima frequenza;
// - la correzione (Doppler, transverter, coppia) mostrata resta quella del primo scatto: la cifra non si muove da sola;
// - il passo resta quello della cifra scelta finche' il mouse sta fermo, anche se il testo si sposta (99,999 -> 100,000);
// - i resti di una rotella fine si buttano al cambio di verso e dopo una pausa.
//
// Funzioni pure, senza Qt e senza orologio (l'ora la da' chi chiama), per provarle in test_nbm_wheel_dial.

namespace nbm
{
  class WheelDial
  {
  public:
    static constexpr int kSendMs = 150;            // dall'ultimo scatto all'invio
    static constexpr int kRetryMs = 100;           // giro di controllo mentre si aspetta la radio
    static constexpr long long kSettleMs = 700;    // dopo la conferma: una lettura vecchia in coda non si mostra
    static constexpr long long kStaleMs = 2000;    // ... e se la radio dice altro, al massimo fin qui
    static constexpr long long kGiveUpMs = 10000;  // radio che non risponde: si torna al valore vero
    static constexpr long long kPauseMs = 1000;    // pausa che butta il resto di uno scatto
    static constexpr long long kSameDigitMs = 1500;
    static constexpr int kSameDigitPx = 4;
    static constexpr long long kElsewhereHz = 1000;   // fuori dalle cifre

    enum class Do {Nothing, Wait, Send, Release};

    // scatti interi (120 = uno) di questo evento; rotelle ad alta risoluzione e touchpad mandano frazioni
    int notches (int delta, long long nowMs)
    {
      if ((delta > 0 && accum_ < 0) || (delta < 0 && accum_ > 0) || nowMs - deltaMs_ > kPauseMs) accum_ = 0;
      deltaMs_ = nowMs;
      accum_ += delta;
      int const n = accum_ / 120;
      accum_ -= n * 120;
      return n;
    }

    // passo in Hz: underMouse = peso della cifra sotto il mouse, 0 = fuori dalle cifre
    long long weight (int x, long long underMouse, long long nowMs)
    {
      int const moved = x > weightX_ ? x - weightX_ : weightX_ - x;
      if (!weight_ || moved > kSameDigitPx || nowMs - weightMs_ > kSameDigitMs)
        {
          weight_ = underMouse > 0 ? underMouse : kElsewhereHz;
          weightX_ = x;
        }
      weightMs_ = nowMs;
      return weight_;
    }

    // uno o piu' scatti: nominal e correction sono quelli di adesso, contano solo per il primo
    void turn (int steps, long long weightHz, long long nominal, long long correction, long long nowMs)
    {
      if (phase_ == Phase::Idle)
        {
          target_ = nominal;
          correction_ = correction;
        }
      long long const next = target_ + steps * weightHz;
      if (next > 0 && next + correction_ > 0) target_ = next;   // mai sotto zero: lo scatto non vale
      phase_ = Phase::Turning;
      sinceMs_ = nowMs;
    }

    // allo scadere del timer. awaiting = la radio non ha ancora confermato la frequenza di prima; nominal = quella di adesso
    Do tick (bool awaiting, long long nominal, long long nowMs)
    {
      switch (phase_)
        {
        case Phase::Turning:
          if (!awaiting) return Do::Send;
          break;
        case Phase::Sent:
          if (!awaiting)
            {
              phase_ = Phase::Settling;
              sinceMs_ = nowMs;
              return Do::Wait;
            }
          break;
        case Phase::Settling:
          if (nowMs - sinceMs_ < (nominal == target_ ? kSettleMs : kStaleMs)) return Do::Wait;
          cancel ();
          return Do::Release;
        case Phase::Idle:
          return Do::Nothing;
        }
      if (nowMs - sinceMs_ < kGiveUpMs) return Do::Wait;
      cancel ();
      return Do::Release;
    }

    // esito della richiesta: rifiutata (TX, fuori gamma...) = si torna al valore vero
    void sent (bool accepted, long long nowMs)
    {
      if (!accepted) {cancel (); return;}
      phase_ = Phase::Sent;
      sinceMs_ = nowMs;
    }

    // un'altra strada ha cambiato la frequenza, la radio l'ha rifiutata o si e' guastata
    void cancel () {phase_ = Phase::Idle;}

    bool active () const {return phase_ != Phase::Idle;}
    long long target () const {return target_;}                 // nominale da chiedere alla radio
    long long shown () const {return target_ + correction_;}    // da mostrare finche' active ()

  private:
    enum class Phase {Idle, Turning, Sent, Settling};
    Phase phase_ {Phase::Idle};
    long long target_ {0};
    long long correction_ {0};
    long long sinceMs_ {0};
    int accum_ {0};
    long long deltaMs_ {0};
    long long weight_ {0};
    int weightX_ {0};
    long long weightMs_ {0};
  };
}

#endif
