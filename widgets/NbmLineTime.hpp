// -*- Mode: C++ -*-
#ifndef NBM_LINE_TIME_HPP
#define NBM_LINE_TIME_HPP

#include <QString>

// IC8TEM-Claude (17/12, voce 457, verifica 451 R3-8: i segni del doppio ascolto scorrevano fino a 600 righe per segno,
// due volte, anche nella finestra RX dove la riga quasi mai c'e'): ora l'orario all'inizio della riga di decodifica
// (hhmmss o hhmm) dice quando fermarsi cercando dal fondo. Funzioni pure: provate in test_nbm_diversity.
namespace nbm
{
  namespace linetime
  {
    // secondi del giorno dalle prime cifre di una riga (hhmmss o hhmm, la stessa lunghezza di «form»), -1 se non e' un
    // orario
    inline int secondsOf (QString const& text, int digits)
    {
      if ((digits != 6 && digits != 4) || text.size () < digits) return -1;
      for (int i = 0; i < digits; ++i)
        if (!text.at (i).isDigit () || text.at (i).unicode () > '9') return -1;
      int const hh = text.mid (0, 2).toInt (), mm = text.mid (2, 2).toInt ();
      int const ss = digits == 6 ? text.mid (4, 2).toInt () : 0;
      if (hh > 23 || mm > 59 || ss > 59) return -1;
      return hh * 3600 + mm * 60 + ss;
    }

    // vero se la riga ha un orario piu' vecchio di hms di oltre slackSec secondi (e meno di 12 ore, per passare la
    // mezzanotte): cercando dal fondo le righe sono in ordine di tempo, quindi la riga di hms non c'e' piu' sopra.
    // slackSec lascia passare le righe tardive di un periodo vicino scritte fuori ordine
    inline bool olderThan (QString const& lineText, QString const& hms, int slackSec = 0)
    {
      int const digits = hms.size ();
      int const want = secondsOf (hms, digits);
      int const have = secondsOf (lineText, digits);
      if (want < 0 || have < 0) return false;
      int const back = (want - have + 86400) % 86400;
      return back > slackSec && back < 43200;
    }
  }
}

#endif
