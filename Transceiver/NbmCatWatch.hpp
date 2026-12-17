// NBMODES-IC8TEM - controllo del thread della radio (GPLv3)
// IC8TEM-Claude (17/12, voce 479, tester IK0LYL, Yaesu FTDX-10 su COM4, registro del 17/12, ore UTC): alle 15:03:35 il
// clic sulla cifra dei 100 Hz non ha prodotto nessun comando verso la radio, alle 15:03:38 la X; il processo e' rimasto
// vivo senza finestre e nemmeno Gestione attivita' lo chiudeva (IC8TEM: «impossibile chiudere da gestione attività in
// windows»), e al riavvio delle 15:22 la porta risultava ancora aperta («serial port COM4 is already open», Access
// denied). Quadro di un thread della radio fermo dentro il driver della porta: nessun errore, nessuna riconnessione,
// nessun avviso, e i cambi di banda in coda dietro la chiamata mai finita (IC8TEM: «vivo che non rispondeva»).
// Ogni 5 s la finestra manda al thread della radio un «ping» vuoto; se non torna entro 45 s il CAT e' fermo e lo si
// dice. Funzioni pure: le prova test_nbm_hamlib_error.
#ifndef NBM_CAT_WATCH_HPP
#define NBM_CAT_WATCH_HPP

#include <QtGlobal>

namespace nbm
{
  namespace cat
  {
    class ThreadWatch
    {
    public:
      static constexpr qint64 kStuckMs = 45000;   // rig_open lento (radio spenta, tentativi di Hamlib) resta sotto

      enum class Tick {Nothing, SendPing, Stuck};

      // chiamata ogni 5 s dalla finestra principale
      Tick tick (qint64 now, bool rigActive)
      {
        if (!sent_)
          {
            if (!rigActive) return Tick::Nothing;   // niente radio aperta: niente da controllare
            sent_ = now ? now : 1;
            return Tick::SendPing;
          }
        if (!stuck_ && now - sent_ >= kStuckMs)
          {
            stuck_ = true;
            return Tick::Stuck;
          }
        return Tick::Nothing;
      }

      // il ping e' tornato: vero se prima il thread era stato dato per fermo (allora si dice che e' ripartito)
      bool pong (qint64 now)
      {
        lastDelayMs_ = sent_ ? now - sent_ : 0;
        sent_ = 0;
        bool const was = stuck_;
        stuck_ = false;
        return was;
      }

      bool stuck () const {return stuck_;}
      qint64 waitingMs (qint64 now) const {return sent_ ? now - sent_ : 0;}
      qint64 lastDelayMs () const {return lastDelayMs_;}

    private:
      qint64 sent_ = 0;          // ora del ping in viaggio (0 = nessuno)
      bool stuck_ = false;
      qint64 lastDelayMs_ = 0;
    };
  }
}

#endif
