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
  }
}

#endif
