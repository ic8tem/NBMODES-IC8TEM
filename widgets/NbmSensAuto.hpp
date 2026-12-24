// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 746: motore sensibile FT4 acceso da solo sui PC veloci (solo logica)
// IC8TEM-Claude (24/12, voce 746, IC8TEM: «Acceso sui PC veloci»). «PC veloce» non e' il nome della CPU: e' il tempo delle
// decodifiche FT4 finali dal vivo contro quello utile (nbm::decode_budget_ms, 2 s). Vale solo finche' l'operatore non ha
// scelto a mano (NBM/SensitiveEngine assente): la sua scelta non si tocca.
//
// Si accende dopo need_ decodifiche di fila entro il 35% del tempo: il motore costa circa il 45% in piu' (voce 391), quindi
// acceso resta attorno al 50%. Si spegne alla prima decodifica arrivata tardi, o dopo due di fila oltre il 75%. Fra le due
// soglie non succede niente, e dopo ogni spegnimento servono il doppio delle decodifiche veloci (fino a 128, 16 minuti di
// ricezione continua): non oscilla. Un'accensione che regge 100 decodifiche riporta il conto all'inizio.
#ifndef NBM_SENS_AUTO_HPP
#define NBM_SENS_AUTO_HPP

#include <QtGlobal>
#include <algorithm>

namespace nbm
{
  class SensAuto
  {
  public:
    static int constexpr kFastPct = 35, kSlowPct = 75, kNeedMin = 8, kNeedMax = 128, kHeld = 100;
    enum class Change {None, On, Off, Late};   // Late: spento da una decodifica fuori tempo

    bool on () const {return on_;}
    int need () const {return need_;}

    // una decodifica finale dal vivo. ran: il motore ha girato in questa; usable: puo' girare (profondita' Profonda e decoder
    // non gia' ridotto dall'adattamento al PC), se no si riparte da spento senza penalita'
    Change observe (qint64 elapsedMs, qint64 budgetMs, bool ran, bool usable)
    {
      if (elapsedMs < 0 || budgetMs <= 0) return Change::None;
      if (!usable)
        {
          fast_ = slow_ = held_ = 0;
          bool const was = on_;
          on_ = false;
          return was ? Change::Off : Change::None;
        }
      if (!on_)
        {
          fast_ = elapsedMs * 100 <= budgetMs * kFastPct ? fast_ + 1 : 0;
          if (fast_ < need_) return Change::None;
          fast_ = slow_ = held_ = 0;
          on_ = true;
          return Change::On;
        }
      if (!ran) return Change::None;   // partita prima dell'accensione: non dice niente del motore
      bool const late = elapsedMs > budgetMs;
      slow_ = elapsedMs * 100 > budgetMs * kSlowPct ? slow_ + 1 : 0;
      if (!late && slow_ < 2)
        {
          if (++held_ >= kHeld) need_ = kNeedMin;
          return Change::None;
        }
      need_ = std::min (int (kNeedMax), need_ * 2);
      fast_ = slow_ = held_ = 0;
      on_ = false;
      return late ? Change::Late : Change::Off;
    }

  private:
    bool on_ {false};
    int need_ {kNeedMin};
    int fast_ {0};
    int slow_ {0};
    int held_ {0};
  };
}
#endif
