#ifndef NBM_TCI_PTT_HPP
#define NBM_TCI_PTT_HPP

// IC8TEM-Claude (18/12, voce 508, IC8TEM: «iw2dni con sunsdr e ros 1.90 si blocca in tx la radio»; registro di
// IW2DNI, 1.10.0 su ExpertSDR via TCI, 18/12 17:03:00 UTC): alle .070 e .072 arrivano due set con PTT acceso (il
// secondo annidato nell'attesa della conferma del primo) e alle .075 il set con PTT spento del watchdog. L'OFF
// arrivava mentre il PTT-on aspettava ancora la conferma della radio (fino a 1 s, «busy_PTT_») e veniva ignorato.
// La radio conferma il TX alle .173/.330 e resta in TX senza audio per 36 minuti (decodifiche a 0) finche' alle
// 17:39 l'operatore spegne l'SDR. Nella 1.11.0 il release_ptt del watchdog e' gia' rimandato a fine set (voce 494);
// deferOff copre i set annidati e la chiusura della radio (stop, offline) durante l'attesa. Qui le decisioni pure,
// per la prova test_nbm_tci_ptt.

#include <QtGlobal>

namespace nbm
{
  namespace tciptt
  {
    // un «trx:...,true» della radio entro questo tempo dal NOSTRO PTT-on, quando l'abbiamo gia' spento, e' la coda di
    // quell'ON (conferma tardiva) e si corregge. Revisione: misurata dal nostro OFF la finestra spegneva anche il MOX
    // dato a mano o la TX di un altro client TCI subito dopo la fine della nostra TX (una TX FT8 dura 13 s)
    constexpr qint64 kResendWindowMs = 2000;
    constexpr int kMaxResends = 3;
    // tentativi del PTT-off quando la radio non lo conferma entro 1 s
    constexpr int kOffAttempts = 3;

    // un PTT-off chiesto mentre un PTT-on e' in corso (inviato, conferma non ancora arrivata) non si perde:
    // si manda subito e si conferma appena il PTT-on finisce
    inline bool deferOff (bool on, bool busy, bool requestedOn)
    {
      return !on && busy && requestedOn;
    }

    // la radio dice TX, l'ultima richiesta era RX e nessun comando e' in corso: si rimanda il PTT-off solo poco
    // dopo il nostro PTT-on (sinceOnMs < 0: nessun ON) e non piu' di kMaxResends volte
    inline bool resendOff (bool radioTx, bool requestedOn, bool busy, qint64 sinceOnMs, int resends)
    {
      return radioTx && !requestedOn && !busy && sinceOnMs >= 0 && sinceOnMs <= kResendWindowMs
        && resends < kMaxResends;
    }

    // IC8TEM-Claude (22/12, voce 509, IC8TEM: «opzione A con sblocco a 20sec»): la radio e' in TX ma NBMODES non sta
    // trasmettendo (MOX rimasto premuto, un altro programma, un OFF perso). Un MOX breve a mano resta libero: dopo 10 s
    // l'avviso, dopo 20 s NBMODES manda lo stop, al massimo kForeignStops volte ogni kForeignRepeatMs. Una TX di NBMODES
    // (own) chiude l'episodio: qui non si ferma mai.
    constexpr qint64 kForeignWarnMs = 10000;
    constexpr qint64 kForeignStopMs = 20000;
    constexpr qint64 kForeignRepeatMs = 2000;
    constexpr int kForeignStops = 3;

    struct ForeignLimits
    {
      qint64 warnMs {kForeignWarnMs};
      qint64 stopMs {kForeignStopMs};
      qint64 repeatMs {kForeignRepeatMs};
    };

    // tutto quello che NBMODES puo' avere chiesto: PTT voluto o in corso, modulatore attivo (messaggi, Multi Answer, CW,
    // JTTY), Tune. Il PTT non via CAT (VOX, DTR, RTS) arriva dalla radio come TX senza richiesta: e' nostro lo stesso
    struct TxOwner
    {
      bool pttViaCat {true};
      bool pttRequested {false};
      bool pttBusy {false};
      bool modulating {false};
      bool tuning {false};
    };

    inline bool ownTx (TxOwner const& o)
    {
      return !o.pttViaCat || o.pttRequested || o.pttBusy || o.modulating || o.tuning;
    }

    class ForeignTx
    {
    public:
      enum class Action {None, Warn, Stop, GiveUp};

      explicit ForeignTx (ForeignLimits const& limits = {}) : limits_ {limits} {}

      // stato della radio visto adesso; va chiamata a ogni cambio e quando scade nextMs ()
      Action update (qint64 now, bool radioTx, bool own)
      {
        if (!radioTx || own)
          {
            active_ = false;
            return Action::None;
          }
        if (!active_)
          {
            active_ = true;
            since_ = now;
            next_ = now + limits_.warnMs;
            warned_ = false;
            stops_ = 0;
            return Action::None;
          }
        if (next_ < 0 || now < next_) return Action::None;
        if (!warned_)
          {
            warned_ = true;
            // dopo uno standby del PC l'avviso puo' arrivare tardi: fra avviso e stop c'e' sempre il suo tempo
            next_ = qMax (since_ + limits_.stopMs, now + limits_.stopMs - limits_.warnMs);
            return Action::Warn;
          }
        if (stops_ < kForeignStops)
          {
            ++stops_;
            next_ = now + limits_.repeatMs;
            return Action::Stop;
          }
        next_ = -1;
        return Action::GiveUp;
      }

      bool active () const {return active_;}
      bool warned () const {return active_ && warned_;}
      int stops () const {return stops_;}
      qint64 elapsedMs (qint64 now) const {return active_ ? now - since_ : 0;}
      // fra quanto richiamare update; -1: niente da fare
      qint64 waitMs (qint64 now) const {return active_ && next_ >= 0 ? qMax<qint64> (0, next_ - now) : -1;}

    private:
      ForeignLimits limits_;
      bool active_ {false};
      bool warned_ {false};
      int stops_ {0};
      qint64 since_ {0};
      qint64 next_ {-1};
    };
  }
}

#endif
