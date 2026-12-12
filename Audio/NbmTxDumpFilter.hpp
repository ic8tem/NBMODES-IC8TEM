// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 396, registri di IW2DNI): le righe «TX playout evidence» riportavano a ogni TX tutte le
// sessioni TX passate (fino a 16, tre volte per TX): il 5/12 erano il 30% delle righe e il 56% dei byte del registro
// verboso. Si tengono solo le righe della sessione di cui si parla. Provata da tests/unit/common/test_nbm_dual_listen.cpp.
#ifndef NBM_TX_DUMP_FILTER_HPP
#define NBM_TX_DUMP_FILTER_HPP

#include <QString>
#include <QStringList>

namespace nbm
{
  inline QString txDumpForSession (QString const& dump, qint64 session)
  {
    QString const active = QStringLiteral ("active session=%1 ").arg (session);
    QString const terminal = QStringLiteral ("terminal session=%1 ").arg (session);
    QStringList kept;
    bool keep = false;   // le righe di continuazione (diagnostic con un a capo) seguono la loro voce
    for (auto const& line : dump.split (QLatin1Char ('\n'), Qt::SkipEmptyParts))
      {
        if (line.startsWith (QLatin1String ("active ")) || line.startsWith (QLatin1String ("terminal ")))
          keep = line.startsWith (active) || line.startsWith (terminal);
        if (keep) kept << line;
      }
    return kept.join (QLatin1Char ('\n'));
  }
}

#endif
