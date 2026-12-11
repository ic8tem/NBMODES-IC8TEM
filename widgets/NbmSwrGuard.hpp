// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 184: protezione SWR durante la TX (decisione pura)
// IC8TEM-Claude (10/12, voce 184, IC8TEM: «ok apri sessione e compila»): IDEA presa dal firmware sBITX di VU3EXH
// («SWR guard» in FEATURES.md di github.com/vroOoms/sbitx-vu3exh: SWR sopra 1,9 per 2 s di fila -> TX fermata).
// Codice scritto da zero. NBMODES aveva gia' «Ferma la TX sopra ROS» (R4, 30/11: due letture alte di fila);
// qui la regola diventa «SWR sopra la soglia per N secondi di fila» (N = 0: come prima, due letture alte).
// Una lettura a 0 (la radio non da' il valore, o TCI fra due TX) o in RX azzera il conto: niente stop su dati
// vecchi. Il chiamante deve richiamare feed () anche se la radio non manda letture nuove (Hamlib segnala solo i
// cambiamenti): per questo pendingMs () dice fra quanto ricontrollare.
#ifndef NBM_SWR_GUARD_HPP
#define NBM_SWR_GUARD_HPP

#include <QElapsedTimer>
#include <QtGlobal>

namespace nbm
{
  class SwrGuard
  {
  public:
    // swr100: SWR x100 (250 = 2,5), 0 = non letto; limit100: soglia x100; holdMs: per quanto deve restare sopra.
    // fresh = la lettura e' arrivata adesso dalla radio (conta come lettura alta); false = ricontrollo a tempo.
    // true = fermare la TX (una volta sola: poi il conto riparte)
    bool feed (qint64 nowMs, unsigned swr100, bool transmitting, unsigned limit100, int holdMs, bool fresh = true)
    {
      if (!transmitting || !swr100 || swr100 <= limit100)
        {
          reset ();
          return false;
        }
      if (highSinceMs_ < 0) highSinceMs_ = nowMs;
      if (fresh) ++highReads_;
      lastSwr_ = swr100;
      // holdMs = 0: come R4 (30/11), due letture alte di fila (un picco solo all'inizio della TX e' un transitorio).
      // holdMs > 0: e' il tempo a filtrare i transitori; basta che la radio non abbia mandato una lettura piu' bassa
      // (Hamlib manda solo i cambiamenti: un SWR fermo a 3,0 arriva una volta sola)
      if (holdMs <= 0 ? highReads_ >= 2 : nowMs - highSinceMs_ >= holdMs)
        {
          reset ();
          return true;
        }
      return false;
    }

    // IC8TEM-Claude (11/12, voce 184, revisione): orologio monotono (l'ora del PC puo' saltare indietro con la
    // sincronizzazione e ritardare lo stop)
    static qint64 monoMs ()
    {
      static QElapsedTimer t;
      if (!t.isValid ()) t.start ();
      return t.elapsed ();
    }

    // il tempo vale almeno un polling CAT e mezzo secondo: con il polling a 2 s o piu' una lettura alta isolata
    // (ROS 3,65 e poi 0 del 30/11) deve poter essere smentita dalla lettura successiva. 0 = due letture, invariato
    static int effectiveHoldMs (int holdMs, int pollS)
    {
      if (holdMs <= 0) return 0;
      return qMax (holdMs, qMax (0, pollS) * 1000 + 500);
    }

    // fra quanti ms ricontrollare senza letture nuove (-1 = niente da ricontrollare)
    qint64 pendingMs (qint64 nowMs, int holdMs) const
    {
      if (highSinceMs_ < 0) return -1;
      return qMax<qint64> (0, highSinceMs_ + qMax (0, holdMs) - nowMs);
    }

    bool high () const {return highSinceMs_ >= 0;}
    int highReads () const {return highReads_;}
    unsigned lastSwr () const {return lastSwr_;}
    void reset () {highSinceMs_ = -1; highReads_ = 0;}

  private:
    qint64 highSinceMs_ {-1};
    int highReads_ {0};
    unsigned lastSwr_ {0};
  };
}

#endif
