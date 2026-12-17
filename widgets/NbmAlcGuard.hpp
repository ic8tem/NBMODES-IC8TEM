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
// IC8TEM-Claude (17/12, voce 457, verifica 451 punto 4: «il limite di 6 dB sotto il Vol TX dell'operatore scende un
// po' a ogni riavvio, Tune o cambio di banda. Deve restare fermo»): prima il «valore dell'operatore» era ogni Vol TX
// diverso dall'ultimo messo dalla guardia, quindi anche quello gia' abbassato rimesso dal programma (riavvio, fine
// Tune, memoria per banda): altri 6 dB ogni volta. Ora la guardia conta quanto ha abbassato lei stessa, per banda
// (MainWindow lo salva nel .ini), e il conto si azzera solo con un gesto dell'operatore su Vol TX
// (rotella, cursore, tastiera, valore scritto: nbm::volumeChangeCause della voce 446).
#ifndef NBM_ALC_GUARD_HPP
#define NBM_ALC_GUARD_HPP

#include <QString>
#include <QtGlobal>
#include <cstring>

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
      // voce 457: il margine e' quanto resta dei 6 dB della banda, non la distanza da un valore visto per ultimo
      int const step = qMin (qMin (stepTenthsDb, maxDropTenthsDb - dropped_), attMax - att);
      if (step <= 0)
        {
          // voce 457 (verifica 451, R4-4): l'avviso una volta per banda, non a ogni TX
          if (warnedLimit_) return Action::None;
          warnedLimit_ = true;
          return Action::LimitReached;
        }
      lastStepMs_ = nowMs;
      dropped_ += step;
      if (newAtt) *newAtt = att + step;
      return Action::Lower;
    }

    // fine della TX: si riparte da capo col conteggio di fila
    void endTx () {high_ = 0;}

    // voce 457: chiave del Vol TX (banda, «tutte» o «<banda>-Tune») e quanto la guardia l'aveva gia' abbassato (dal
    // .ini); azzera l'avviso del limite
    void setBand (QString const& band, int droppedTenthsDb)
    {
      band_ = band;
      dropped_ = qBound (0, droppedTenthsDb, maxDropTenthsDb);
      warnedLimit_ = false;
    }
    QString const& band () const {return band_;}
    int dropped () const {return dropped_;}

    // voce 457: l'operatore ha spostato Vol TX con un gesto: e' la sua scelta, di nuovo 6 dB a disposizione
    void operatorMoved () {dropped_ = 0; warnedLimit_ = false;}

    // voce 457: cause della voce 446 (nbm::volumeChangeCause) che sono un gesto dell'operatore
    static bool operatorGesture (char const * cause)
    {
      if (!cause) return false;
      for (char const * g : {"rotella", "cursore", "tastiera", "valore scritto"})
        if (!std::strcmp (cause, g)) return true;
      return false;
    }

    bool trustworthy () const {return trustworthy_;}

  private:
    QString band_;
    int dropped_ {0};   // decimi di dB abbassati dalla guardia sulla banda band_ dall'ultimo gesto dell'operatore
    int high_ {0};
    int fullSeen_ {0};
    qint64 lastStepMs_ {-1000000};
    bool trustworthy_ {false};
    bool warnedZeroFull_ {false};
    bool warnedLimit_ {false};
  };
}

#endif
