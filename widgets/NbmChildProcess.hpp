// NBMODES-IC8TEM - processi figli della finestra alla chiusura (GPLv3)
// IC8TEM-Claude (22/12, voce 559, tester IU1DOF, IC8TEM: «iu1dof produce altra segnalazione per gli aggiornamenti»).
// Nel registro di IU1DOF due chiusure su sette finiscono in crash (18/12 14:56:31 e 20/12 09:26:26 UTC, la seconda
// durante l'aggiornamento dalla 1.10.0 alla 1.11.0), sempre con la stessa ultima riga:
//   «QProcess: Destroyed while process ("...nbmodes-decoder.exe") is still running.»
// e sempre con la fase tardiva appena avviata e non finita. Il decoder tardivo e' un QProcess figlio della finestra:
// QWidget cancella i figli DOPO che i membri di MainWindow sono gia' distrutti e PRIMA che QObject stacchi i segnali;
// ~QProcess ferma il processo, aspetta e manda finished() alla finestra smontata (m_mode, m_nbmLateSeen...).
// Un QProcess figlio di un QObject semplice non ha il problema: ~QObject stacca i segnali prima di cancellare i figli.
// Quindi: chi e' figlio di una finestra si ferma qui, a finestra intera.
#ifndef NBM_CHILD_PROCESS_HPP
#define NBM_CHILD_PROCESS_HPP

#include <QProcess>

namespace nbm
{
  namespace childproc
  {
    // stacca tutti i segnali di p e lo ferma subito (il risultato non serve piu'). Non lo cancella: resta al suo padre.
    // Si puo' chiamare piu' volte e con nullptr
    enum class Stop {NotRunning, Stopped, StillAlive};
    inline Stop stopSilently (QProcess * p, int waitMs = 3000)
    {
      if (!p) return Stop::NotRunning;
      p->disconnect ();   // prima di fermarlo: waitForFinished manda finished() da dentro
      if (p->state () == QProcess::NotRunning) return Stop::NotRunning;
      p->kill ();
      p->waitForFinished (waitMs);
      return p->state () == QProcess::NotRunning ? Stop::Stopped : Stop::StillAlive;
    }

    // per il registro: vuoto se non girava
    inline char const * stopText (Stop s)
    {
      switch (s)
        {
        case Stop::NotRunning: return "";
        case Stop::Stopped: return "fermato";
        case Stop::StillAlive: return "NON si ferma";
        }
      return "?";
    }
  }
}

#endif
