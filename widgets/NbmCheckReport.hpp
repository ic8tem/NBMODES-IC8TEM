// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, giro 31): esito delle prove nel programma vero (NBM_FT4_CHECK, NBM_SPOT_CHECK). Il file si riscrive a
// ogni esecuzione: con la ripetizione di ctest le righe ERRORE della prima volta andavano perse. Ora escono anche sull'uscita
// del programma e restano nel registro di ctest.
#ifndef NBM_CHECK_REPORT_HPP
#define NBM_CHECK_REPORT_HPP

#include <cstdio>

#include <QFile>
#include <QStringList>

namespace nbm
{
  inline void writeCheckReport (QString const& file, QStringList lines, int errors)
  {
    lines << QStringLiteral ("errori: %1").arg (errors);
    QFile f {file};
    if (f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) f.write ((lines.join ('\n') + '\n').toUtf8 ());
    for (auto const& l : lines)
      if (l.startsWith (QLatin1String ("ERRORE")) || l.startsWith (QLatin1String ("errori"))) std::fprintf (stdout, "%s\n", l.toUtf8 ().constData ());
    std::fflush (stdout);
  }
}

#endif
