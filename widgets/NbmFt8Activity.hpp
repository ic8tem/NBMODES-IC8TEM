// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 112): FT8 Activity con un solo comando. Qui solo le decisioni, senza finestre:
// di quale serata e' «adesso», se il comando va acceso o spento da solo (auto-mercoledi') e da che ora
// conta il gia' lavorato. MainWindow (widgets/mainwindow_nbmlayout.cpp) le applica al comando vero;
// la prova e' tests/unit/common/test_nbm_ft8_activity.cpp con date finte.
#ifndef NBM_FT8_ACTIVITY_HPP
#define NBM_FT8_ACTIVITY_HPP

#include <QDate>
#include <QDateTime>
#include <QTime>

namespace nbm
{
  namespace ft8activity
  {
    // Data della serata a cui appartiene nowUtc: oggi se oggi e' il giorno dell'attivita' (1 = lunedi' ...
    // 7 = domenica); ieri se la serata di ieri passa la mezzanotte UTC e non e' ancora finita; altrimenti
    // una data non valida (oggi non c'e' serata).
    inline QDate eveningDate (QDateTime const& nowUtc, int activityDay, QTime const& startUtc, QTime const& endUtc)
    {
      QDateTime const now = nowUtc.toUTC ();
      QDate const today = now.date ();
      if (startUtc.isValid () && endUtc.isValid () && !(startUtc < endUtc))
        {
          QDate const yesterday = today.addDays (-1);
          if (yesterday.dayOfWeek () == activityDay && now < QDateTime {today, endUtc, Qt::UTC}) return yesterday;
        }
      if (today.dayOfWeek () == activityDay) return today;
      return {};
    }

    enum class Step {None, On, OffForToday};

    // Cosa fare da soli col comando.
    //  savedOn:    l'operatore l'ha lasciato acceso (chiave NBM/Ft8Activity);
    //  running:    il comando e' acceso adesso;
    //  startup:    controllo all'avvio (spegnere un giorno qualsiasi solo qui, con l'avviso: chi lo accende a mano
    //              di martedi' non se lo vede spegnere dopo un minuto);
    //  evening:    eveningDate() di adesso (non valida = oggi non c'e' serata);
    //  offEvening: serata gia' chiusa (fine orario con «Stop a fine orario»): non si riaccende piu' fino alla prossima.
    inline Step autoStep (bool savedOn, bool running, bool startup, QDate const& evening, QDate const& offEvening)
    {
      if (!savedOn) return Step::None;                       // spento dall'operatore: resta spento
      if (evening.isValid ())
        return !running && evening != offEvening ? Step::On : Step::None;
      // all'avvio la spunta non e' ancora accesa (running = false): conta che fosse salvata accesa, cosi' l'operatore
      // riceve l'avviso «spenta per oggi»
      return startup ? Step::OffForToday : Step::None;
    }

    // Da quando conta il gia' lavorato quando il comando si accende da solo: l'inizio salvato se e' della stessa
    // serata (l'operatore l'aveva scelto), altrimenti l'inizio della serata dalle Opzioni (UTC). Senza serata
    // resta quello salvato (puo' essere non valido: allora si chiede).
    inline QDateTime autoCutoff (QDateTime const& savedCutoff, QDate const& evening, QTime const& startUtc)
    {
      if (!evening.isValid () || !startUtc.isValid ()) return savedCutoff;
      if (savedCutoff.isValid ())
        {
          QDateTime const s = savedCutoff.toUTC ();
          QDateTime const eveningStart {evening, startUtc, Qt::UTC};
          // stessa serata: dalla mezzanotte UTC del giorno della serata fino a prima della serata successiva
          // (copre anche la serata che passa la mezzanotte)
          if (s >= QDateTime {evening, QTime {0, 0}, Qt::UTC} && s < eveningStart.addDays (1)) return s;
        }
      return QDateTime {evening, startUtc, Qt::UTC};
    }
  }
}

#endif
