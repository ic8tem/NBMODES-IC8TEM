// NBMODES-IC8TEM - Niente TX a vuoto o inattesa (GPLv3)
// IC8TEM-Claude (23/12, voce 699, seguito della 651): tre casi in cui la radio andava in trasmissione senza niente da mandare,
// o senza che l'operatore se l'aspettasse:
//  - scheda di trasmissione assente: il PTT saliva lo stesso, e l'errore arrivava dopo. Ora si guarda prima (cardMissing);
//  - scheda che si ferma a TX partita senza dare errore (USB staccata, driver bloccato): PTT giu' e silenzio fino a fine
//    periodo, col Tune finche' qualcuno non lo spegneva. Ora lo dice CardWatch;
//  - thread della radio fermo nel driver della porta: i comandi, PTT compreso, restano in coda e partono tutti insieme quando
//    si sblocca. Fino ad allora niente TX (radioStuck).
// Pure (test_nbm_tx_idle); le usano mainwindow_anomalie.cpp e mainwindow.cpp
#ifndef NBM_TX_IDLE_HPP
#define NBM_TX_IDLE_HPP

#include <QtGlobal>

namespace nbm
{
  namespace txidle
  {
    // usesCard: l'audio di trasmissione esce da una scheda (non dal TCI, non dalla rete Icom LAN, non dalle prove finte);
    // chosen: nelle Impostazioni ce n'e' una; lost: cercata adesso e non trovata
    inline bool cardMissing (bool usesCard, bool chosen, bool lost) {return usesCard && (!chosen || lost);}

    // il TCI ha il suo controllo (voce 485)
    inline bool radioStuck (bool tci, bool threadStuck) {return !tci && threadStuck;}

    // La scheda manda un segno di vita al secondo, con quanto audio ha preso finora: se si dice attiva e il conto non cresce
    // e' ferma. A messaggio finito, in pausa o con un errore (che ha la sua strada) non conta. I limiti sono larghi: su 1566
    // TX vere dei registri di IC8TEM il segno tarda quasi sempre meno di 1,7 s, ma il 19/12 col PC carico una scheda buona ha
    // messo 5 s ad aprirsi e una e' rimasta indietro di 3. Fermare una TX buona e' peggio di due secondi di silenzio in piu'
    class CardWatch
    {
    public:
      static constexpr qint64 kOpenMs = 10000;    // per aprirla
      static constexpr qint64 kSilentMs = 6000;   // sei segni di vita mancati
      static constexpr qint64 kGapMs = 1500;      // giro della finestra (500 ms) in ritardo

      void start (qint64 now)
      {
        phase_ = Phase::Opening;
        processed_ = -1;
        sinceMs_ = tickMs_ = now;
      }
      void stop () {phase_ = Phase::Off;}
      bool running () const {return Phase::Off != phase_;}

      void seen (bool playing, qint64 processed, qint64 now)
      {
        if (!running ()) return;
        if (!playing) {phase_ = Phase::Quiet; return;}
        if (Phase::Playing != phase_ || processed != processed_) sinceMs_ = now;
        phase_ = Phase::Playing;
        processed_ = processed;
      }

      // vero una volta sola, poi si ferma da se'. Dopo un blocco della finestra i segni di vita sono ancora in coda: si
      // ricomincia a contare, se no si fermerebbe una TX buona
      bool stalled (qint64 now)
      {
        bool const late = now - tickMs_ > kGapMs || now < tickMs_;
        tickMs_ = now;
        if (Phase::Opening != phase_ && Phase::Playing != phase_) return false;
        if (late) {sinceMs_ = now; return false;}
        if (now - sinceMs_ < (Phase::Opening == phase_ ? kOpenMs : kSilentMs)) return false;
        stop ();
        return true;
      }

    private:
      enum class Phase {Off, Opening, Playing, Quiet};
      Phase phase_ {Phase::Off};
      qint64 processed_ {-1};
      qint64 sinceMs_ {0};
      qint64 tickMs_ {0};
    };
  }
}

#endif
