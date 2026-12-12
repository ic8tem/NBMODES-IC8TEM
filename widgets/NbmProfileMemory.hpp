#ifndef NBM_PROFILE_MEMORY_HPP__
#define NBM_PROFILE_MEMORY_HPP__

// IC8TEM-Claude (12/12, IC8TEM: «crea dei sottoprofili che si caricano nella GUI per piu' nominativi diversi che non
// perdano le decodifiche fatte», «gli ultimi 4 periodi»): cambiando configurazione WSJT-X ricostruisce la finestra
// principale e le due finestre delle decodifiche si svuotano. Qui la memoria (nel processo, non su disco) degli ultimi
// periodi di ogni profilo sta in mainwindow_profili.cpp; qui la funzione pura che decide quante righe tenere.

#include <QString>
#include <QStringList>

namespace nbm
{
  namespace prof
  {
    constexpr int kKeepPeriods = 4;

    // le righe di decodifica e di Tx cominciano con l'ora del periodo, 6 cifre (151945)
    inline bool hasStamp (QString const& line)
    {
      if (line.size () < 6) return false;
      for (int i = 0; i < 6; ++i) if (!line[i].isDigit ()) return false;
      return true;
    }

    // indice del primo blocco da tenere: quello dopo l'ultima riga del (n+1)-esimo periodo piu' recente.
    // Le righe senza ora (separatori «------ data ------») seguono il periodo che le precede, 0 = tieni tutto.
    inline int firstKept (QStringList const& blocks, int n = kKeepPeriods)
    {
      if (n <= 0) return blocks.size ();
      QStringList seen;
      for (int i = blocks.size () - 1; i >= 0; --i)
        {
          if (!hasStamp (blocks[i])) continue;
          auto const stamp = blocks[i].left (6);
          if (seen.contains (stamp)) continue;
          if (seen.size () == n) return i + 1;
          seen << stamp;
        }
      return 0;
    }
  }
}

#endif
