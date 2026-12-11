// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 260, IC8TEM: «poi anche 256 260 261», JTDX 2.2.160 «QSY message creator»): compone il
// messaggio libero per spostarsi d'accordo con il corrispondente («QSY 14080 FT4»). Il testo libero FT8/FT4 sta in
// 13 caratteri: se non ci sta tutto si toglie prima il modo, poi «QSY ». Solo testo: la TX resta all'operatore.
#pragma once

#include <QString>

namespace nbm
{
  namespace qsymsg
  {
    // kHz: frequenza di arrivo in kHz (anche con decimali, «144174.5» -> «144174.5» se ci sta, se no intero)
    inline QString compose (double kHz, QString const& mode, int maxLen = 13)
    {
      if (!(kHz > 0.)) return {};
      QString f = QString::number (kHz, 'f', 1);
      if (f.endsWith (QLatin1String (".0"))) f.chop (2);
      QString const whole = QString::number (qint64 (kHz + 0.5));
      QString const m = mode.trimmed ().toUpper ();
      for (QString const& fq : {f, whole})
        {
          QString t = QStringLiteral ("QSY ") + fq;
          if (!m.isEmpty () && t.size () + 1 + m.size () <= maxLen) t += ' ' + m;
          if (t.size () <= maxLen) return t;
        }
      return whole.size () <= maxLen ? whole : QString {};
    }
  }
}
