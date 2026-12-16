// -*- Mode: C++ -*-
// IC8TEM-Claude (16/12, voce 405, IK3BNO con Elecraft K4: «la potenza cala»): regola per abbassare Vol TX quando
// l'ALC della radio lavora durante la TX. Prima abbassava 0,5 dB al secondo a ogni lettura sopra il 30 %, senza
// limite e senza mai rialzare: il K4 via Hamlib manda l'ALC solo come 0 o 100 % e in un'ora Vol TX e' sceso di
// 10,5 dB (potenza da 113 W a 6 W), anche dopo averlo rialzato a mano.
// Ora:
//  - nessun abbassamento finche' la radio non ha mandato almeno una lettura vera (fra 1 e 99 %): una radio che
//    risponde solo 0 o 100 % non dice quanto lavora l'ALC;
//  - servono tre letture di fila sopra la soglia, poi un passo da 0,5 dB al massimo ogni secondo;
//  - al massimo 6 dB sotto il valore scelto dall'operatore; se l'operatore sposta Vol TX quello diventa il suo valore.
#ifndef NBM_ALC_GUARD_HPP
#define NBM_ALC_GUARD_HPP

#include <QtGlobal>

namespace nbm
{
  class AlcGuard
  {
  public:
    enum class Action {None, Lower, LimitReached, OnlyZeroOrFull};

    static constexpr int threshold = 300;      // decimi di %: 30 %
    static constexpr int needHigh = 3;         // letture di fila sopra la soglia
    static constexpr int stepTenthsDb = 5;     // 0,5 dB
    static constexpr int maxDropTenthsDb = 60; // 6 dB
    static constexpr qint64 stepMs = 1000;

    // alc in decimi di % (0..1000), att = attenuazione attuale di Vol TX in decimi di dB, attMax il suo massimo.
    // Restituisce cosa fare; con Lower, *newAtt e' il valore da mettere.
    Action feed (int alc, qint64 nowMs, int att, int attMax, int * newAtt)
    {
      if (att != lastSet_) userAtt_ = att;     // Vol TX spostato dall'operatore (o primo giro)
      lastSet_ = att;
      if (alc > 0 && alc < 1000) trustworthy_ = true;
      if (alc <= threshold) {high_ = 0; return Action::None;}
      ++high_;
      if (!trustworthy_)
        {
          // l'avviso solo dopo 10 letture piene senza mai una vera: la prima lettura alta puo' arrivare prima di una vera
          if (warnedZeroFull_ || ++fullSeen_ < 10) return Action::None;
          warnedZeroFull_ = true;
          return Action::OnlyZeroOrFull;
        }
      if (high_ < needHigh || nowMs - lastStepMs_ < stepMs) return Action::None;
      int const limit = qMin (attMax, userAtt_ + maxDropTenthsDb);
      if (att >= limit)
        {
          if (warnedLimit_) return Action::None;
          warnedLimit_ = true;
          return Action::LimitReached;
        }
      lastStepMs_ = nowMs;
      lastSet_ = qMin (limit, att + stepTenthsDb);
      if (newAtt) *newAtt = lastSet_;
      return Action::Lower;
    }

    // fine della TX: si riparte da capo col conteggio di fila e con l'avviso del limite
    void endTx () {high_ = 0; warnedLimit_ = false;}

    bool trustworthy () const {return trustworthy_;}
    int userAtt () const {return userAtt_;}

  private:
    int userAtt_ {-1};
    int lastSet_ {-1};
    int high_ {0};
    int fullSeen_ {0};
    qint64 lastStepMs_ {-1000000};
    bool trustworthy_ {false};
    bool warnedZeroFull_ {false};
    bool warnedLimit_ {false};
  };
}

#endif
