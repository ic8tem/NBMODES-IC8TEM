// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 550): riga normale dell'elenco LoTW («IC8TEM,2026-12-20,18:03:11») letta dai byte, senza
// QString e senza QDate::fromString col formato (che in Qt 5.15 costruisce un analizzatore a ogni riga). Con le 239.000
// righe dell'elenco vero il caricamento a ogni avvio teneva un core occupato per secondi. Funzione stretta: accetta solo
// nominativi di A-Z, 0-9 e / e date «aaaa-mm-gg» valide; per tutto il resto risponde falso e LotWUsers usa la strada di
// prima, cosi' l'elenco e' lo stesso. Provata da test_lotw_users.
#ifndef NBM_LOTW_CSV_HPP
#define NBM_LOTW_CSV_HPP

#include <QDate>

namespace nbm
{
  // line[0, n): la riga senza a capo. Vero = nominativo in line[0, call_size), date valida
  inline bool lotwFastLine (char const * line, int n, int& call_size, QDate& date)
  {
    int c = 0;
    while (c < n && ((line[c] >= 'A' && line[c] <= 'Z') || (line[c] >= '0' && line[c] <= '9') || line[c] == '/')) ++c;
    if (c == 0 || c + 11 > n || line[c] != ',') return false;
    char const * d = line + c + 1;
    if (c + 11 < n && d[10] != ',') return false;
    if (d[4] != '-' || d[7] != '-') return false;
    int v[3] {0, 0, 0};
    static int const from[3] {0, 5, 8}, size[3] {4, 2, 2};
    for (int k = 0; k < 3; ++k)
      for (int i = from[k]; i < from[k] + size[k]; ++i)
        {
          if (d[i] < '0' || d[i] > '9') return false;
          v[k] = 10 * v[k] + (d[i] - '0');
        }
    if (v[0] < 1900) return false;   // anni strani: decide la strada di prima
    date = QDate {v[0], v[1], v[2]};
    call_size = c;
    return date.isValid ();
  }
}

#endif
