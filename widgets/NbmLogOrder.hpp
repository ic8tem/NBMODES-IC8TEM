// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 837, IC8FAX: «messa in ordine del log per data e ora»): nella finestra Log la colonna Data si
// ordinava col solo testo della data: giorni dal piu' recente, ma dentro il giorno restava l'ordine del file, cioe' ore a
// salire; e Inizio e Fine mescolavano i giorni. Qui il numero con cui si ordinano Data, Inizio e Fine: data e ora insieme.
// Solo per la vista: il file ADIF non si riordina. Si prova con test_nbm_log_window.
#ifndef NBM_LOG_ORDER_HPP
#define NBM_LOG_ORDER_HPP

#include <QDate>
#include <QString>

namespace nbm
{
  namespace logorder
  {
    // AAAAMMGG e hhmm[ss] come numero AAAAMMGGhhmmss; 0 se la data non c'e' (in fondo, col piu' recente in alto)
    inline qint64 when (QString const& date, QString const& time)
    {
      auto digits = [] (QString const& s, int size) -> qint64 {
        qint64 n = 0;
        for (int i = 0; i < size; ++i)
          {
            int const d = i < s.size () ? s.at (i).unicode () - '0' : 0;
            if (d < 0 || d > 9) return 0;
            n = n * 10 + d;
          }
        return n;
      };
      if (date.size () != 8) return 0;
      auto const day = digits (date, 8);
      return day ? day * 1000000 + digits (time, 6) : 0;
    }

    // fine del QSO: con la sua data se c'e'; se no, un'ora di fine prima di quella d'inizio e' del giorno dopo
    inline qint64 end (QString const& date, QString const& timeOn, QString const& dateOff, QString const& timeOff)
    {
      if (timeOff.isEmpty ()) return when (date, timeOn);
      if (auto const w = when (dateOff, timeOff)) return w;
      auto const w = when (date, timeOff);
      // un programma puo' scrivere 140015 e 1400: si guardano i minuti, se no la fine andrebbe al giorno dopo
      if (!w || w / 100 >= when (date, timeOn) / 100) return w;
      auto const next = QDate::fromString (date, QStringLiteral ("yyyyMMdd")).addDays (1);
      return next.isValid () ? when (next.toString (QStringLiteral ("yyyyMMdd")), timeOff) : w;
    }
  }
}

#endif
