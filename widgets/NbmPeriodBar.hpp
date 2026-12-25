// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 527, IT9SVJ: «la barra di avanzamento dei secondi appaia in tutte le gui, con il timeout
// di conteggio»): i conti della barra del periodo («09:13:07 UTC · 1° pari · 8 s»), separati dai widget. Prima stavano
// dentro il timer della vista normale; ora le barre sono una per vista (normale, fascia della compatta e della MSHV,
// riga sotto l'orologio della JTDX) e i conti devono essere gli stessi per tutte. Senza Qt Widgets: si provano in
// tests/unit/common/test_nbm_period_bar.cpp con FT4 (7,5 s), FT8 (15 s), Q65 e MSK144 (30-300 s).
#pragma once

#include <QtGlobal>
#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace periodbar
  {
    struct State
    {
      qint64 index {0};    // numero del periodo dalla mezzanotte UTC
      bool even {true};    // primo periodo (pari): 00/30 in FT8, 00/15/30/45 con «Tx pari/1o»...
      bool mine {false};   // e' il periodo in cui trasmetto (Tx pari/1o)
      int left {0};        // secondi che restano alla fine del periodo, da ceil(periodo) a 1: mai 0
      int value {0};       // avanzamento 0..1000 (la barra va da 0 a 1000)
    };

    // ms = millisecondi UTC dall'epoca (gia' corretti dall'orologio, nbm::clockfix::nowMs); trPeriod = periodo T/R in
    // secondi (m_TRperiod: 7,5 in FT4, 15 in FT8, 30-300 in Q65, 15 o 30 in MSK144); 0 o meno vale 15 come prima.
    // Stessi conti della barra della vista normale fino alla 1.11.0, cosi' nella normale non cambia niente.
    inline State compute (qint64 ms, double trPeriod, bool txFirst)
    {
      State s;
      double const trp = trPeriod > 0 ? trPeriod : 15.0;
      qint64 const perMs = std::max<qint64> (1, qint64 (std::llround (trp * 1000)));
      if (ms < 0) ms = 0;
      s.index = (ms % 86400000) / perMs;
      double const into = double (ms % perMs) / perMs;
      s.even = s.index % 2 == 0;
      s.mine = txFirst == s.even;
      // ceil: a inizio periodo «15 s», nell'ultimo secondo «1 s»; in FT4 7,5 s parte da «8 s»
      s.left = std::max (1, int (std::ceil ((1.0 - into) * trp - 1e-9)));
      s.value = std::min (1000, std::max (0, int (into * 1000)));
      return s;
    }

    // IC8TEM-Claude (25/12, voce 786, DK5EW in Q65: «it should stay green in active TX/RX session in RX mode»): con Abilita TX
    // acceso il periodo in cui ascolto l'altro era grigio come a programma fermo, e il verde si vedeva solo in coda alla mia
    // TX. Adesso in una sessione TX/RX chi riceve e' sempre verde; senza Abilita TX tutto come prima
    inline bool green (bool mine, bool enableTx, bool monitoring) {return mine || (enableTx && monitoring);}

    // colore della pista: rosso mentre trasmetto (come JTDX), verde nel mio periodo di TX, grigio in ascolto
    // (piu' scuro sui temi scuri, cosi' la scritta chiara si legge). Stessi colori della vista normale
    inline char const * color (bool txNow, bool mine, bool dark)
    {
      return txNow ? "#d93025" : mine ? "#2e9e48" : dark ? "#56607a" : "#9aa0a6";
    }
  }
}
