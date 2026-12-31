// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 828): righe della fase mobile di MSK144 (lib/nbm_mskmobile.f90) nella finestra principale e nel
// display MS. Regola: solo in aggiunta. La riga mobile arriva spesso prima di quella del decoder di oggi (o di MSHV) sullo
// stesso ping, coi dB del solo bordo: quindi aspetta kHoldMs e si mostra solo se nel frattempo nessuno ha letto quel ping;
// e una riga di oggi non guarda mai le righe mobili: se arriva ancora dopo, passa come se non ci fossero.
// Prova: test_nbm_msk_mobile_rows.
#pragma once
#include <cmath>
#include <QString>

namespace nbm
{
  namespace mskmobile
  {
    constexpr int kHoldMs = 1500;     // due blocchi di mskrtd sovrapposti (0,6 s) e la lettura del ping appena finito
    constexpr double kSameS = 0.6;    // stesso ping in Attivita' di banda (voce 7/12)
    constexpr double kListS = 0.3;    // stesso ping nell'elenco del display MS

    // IC8TEM-Claude (30/12, voce 900): sigla «a2» come negli altri modi, dopo i 37 caratteri del messaggio
    inline QString withApTag (QString const& line)
    {
      int const at = line.indexOf (QLatin1String (" &  "));
      return at < 0 ? line : line.trimmed ().leftJustified (at + 4 + 37) + QStringLiteral (" a2");
    }

    // Attivita' di banda: chi ha gia' mostrato questo ping ('W', 'M', 'B'; 0 = nessuno). Riga: utc, T, msg, src, mobile
    template<class Rows, class S>
    char seenBy (Rows const& shown, S const& utc, S const& msg, double T, bool mobile)
    {
      for (auto const& w : shown)
        if ((mobile || !w.mobile) && w.utc == utc && w.msg == msg && std::abs (w.T - T) <= kSameS) return w.src;
      return 0;
    }

    // Elenco del display MS: -1 = riga nuova, -2 = gia' in elenco (si scarta), altrimenti l'indice della riga mobile che
    // questa riga di oggi sostituisce per intero. Riga: t, message, mobile
    template<class Rows, class Row>
    int place (Rows const& rows, Row const& d)
    {
      int found = -1;
      for (int i = 0; i < int (rows.size ()); ++i)
        {
          auto const& e = rows[i];
          if (!(e.message == d.message) || !(std::fabs (e.t - d.t) < kListS)) continue;
          if (d.mobile || !e.mobile) return -2;
          if (found < 0) found = i;
        }
      return found;
    }
  }
}
