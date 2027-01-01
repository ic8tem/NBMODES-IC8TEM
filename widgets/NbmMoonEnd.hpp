// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 865, IC8TEM: «avvisi 10min 3min 1min»): Q65 in EME, quanto manca alla fine della finestra comune
// della Luna col DX (uno dei due la vede tramontare) e quando avvisare. Funzioni pure: le prova test_nbm_moon_end
#pragma once

#include <QString>

#include <functional>

namespace nbm
{
  namespace moonend
  {
    int constexpr kAhead = 600;   // si guarda avanti dieci minuti

    // secondi alla fine; -1 = la finestra non c'e' o dura piu' di dieci minuti. common (s): la Luna e' alta per tutti e due fra s
    // secondi? In dieci minuti tramonta una volta sola, quindi basta dimezzare
    inline int secondsLeft (std::function<bool (int)> const& common)
    {
      if (!common (0) || common (kAhead)) return -1;
      int up = 0, down = kAhead;
      while (down - up > 1)
        {
          int const half = (up + down) / 2;
          (common (half) ? up : down) = half;
        }
      return down;
    }

    // un avviso per soglia e per DX. Chi mette il DX quando mancano due minuti riceve subito quello dei tre
    class Warner
    {
    public:
      // 10, 3 o 1 quando c'e' da avvisare, 0 altrimenti
      int step (QString const& dx, int left)
      {
        if (dx != dx_ || left < 0) {dx_ = dx; done_ = 11;}
        if (left < 0) return 0;
        int const now = left <= 60 ? 1 : left <= 180 ? 3 : 10;
        if (now >= done_) return 0;
        done_ = now;
        return now;
      }

    private:
      QString dx_;
      int done_ {11};
    };
  }
}
