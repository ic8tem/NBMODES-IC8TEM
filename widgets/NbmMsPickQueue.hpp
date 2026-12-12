#ifndef NBM_MS_PICK_QUEUE_HPP
#define NBM_MS_PICK_QUEUE_HPP

// IC8TEM-Claude (12/12, log di IZ7NLJ, IC8TEM: «log controllo da IZ7NLJ, se trovi altro proponimi le correzioni»,
// «tutte»): regole pure della coda dei clic sul display MS (decodifica MSK144 della zona cliccata).
// Nel log del 12/12 IZ7NLJ cliccava di continuo: 12 decodifiche in coda («clic ignorato, gia' 12 decodifiche in
// coda» alle 09:27:13 e 09:28:29), ogni clic destro circa 4 s di calcolo (risultati alle 09:27:30, 34, 38, 42...
// ancora del periodo 092700 durante la TX), 10 «Periodo perso» fra le 09:06 e le 09:55 e la TX delle 09:28:30
// partita alle 09:28:34,8. Ora:
//   - si tengono solo gli ultimi kKeep clic: uno piu' vecchio, quando arriva il suo turno, si salta;
//   - niente decodifica del clic nel secondo prima e dopo il cambio di periodo (fine periodo, avvio della TX):
//     il clic aspetta, non si perde. Conta anche quanto dura la decodifica (revisione: un clic destro di 4 s
//     partito 1,1 s prima del cambio girava lo stesso durante l'avvio della TX).
// Prova: test_nbm_ms_pick_queue.

#include <QtGlobal>
#include <algorithm>

namespace nbm
{
  namespace mspick
  {
    constexpr int kKeep = 3;           // clic tenuti: dopo kKeep clic piu' nuovi uno vecchio si salta
    constexpr int kGuardMs = 1000;     // pausa attorno al cambio di periodo

    // il clic numero seq (1, 2, ...) e' superato se dopo di lui ne sono arrivati almeno keep
    inline bool stale (int seq, int latest, int keep = kKeep)
    {
      return latest - seq >= keep;
    }

    // millisecondi da aspettare prima di una decodifica che dura runMs: 0 se puo' partire e finire fuori dalla fascia
    // di guardMs attorno al cambio di periodo. Se non c'e' posto (periodo sotto runMs + 2 guardie + 1 s): mai.
    inline int boundaryWaitMs (qint64 nowMs, int periodMs, int runMs = 0, int guardMs = kGuardMs)
    {
      if (periodMs <= 0 || guardMs <= 0 || runMs < 0 || periodMs < runMs + 2 * guardMs + 1000) return 0;
      int const pos = int (((nowMs % periodMs) + periodMs) % periodMs);
      if (pos < guardMs) return guardMs - pos;
      if (pos > periodMs - guardMs - runMs) return periodMs - pos + guardMs;
      return 0;
    }

    // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0, punto 4): pausa di ms a pezzi di stepMs che si interrompe
    // appena quit () e' vero (chiusura del programma). false = interrotta (o quit gia' vero): non decodificare
    template <typename Quit, typename Sleep>
    bool pauseUnlessQuit (int ms, Quit quit, Sleep sleep, int stepMs = 100)
    {
      for (int left = ms; left > 0 && !quit (); left -= stepMs) sleep (std::min (left, stepMs));
      return !quit ();
    }
  }
}

#endif
