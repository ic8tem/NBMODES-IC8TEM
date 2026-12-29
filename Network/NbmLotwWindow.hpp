// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 827, DD0VF: «Date in Future», «fe 01.01.2030»): chi conta come utente LoTW secondo la data
// del suo ultimo caricamento. Funzioni pure, provate da test_lotw_users.
//  - «fino al» spento (di serie): tutto come prima. Valgono i giorni, oppure «oppure dal» trasformato in giorni; con una data
//    futura in «oppure dal» i giorni diventano 0 e resta solo chi ha caricato oggi (UTC);
//  - «fino al» acceso: contano le date e non i giorni. Da solo: chiunque sia nell'elenco con l'ultimo caricamento entro quella
//    data, anche vecchio; con una data futura, quindi, tutto l'elenco. Insieme a «oppure dal»: chi sta fra le due date, estremi
//    compresi; scritte al contrario si scambiano, e un inizio ancora nel futuro non conta: se no non resterebbe nessuno,
//    senza che si capisca perche'.
#ifndef NBM_LOTW_WINDOW_HPP
#define NBM_LOTW_WINDOW_HPP

#include <utility>

#include <QDate>
#include <QtGlobal>

namespace nbm
{
  struct LotwWindow
  {
    qint64 days {365};      // usato se byDates e' falso
    bool byDates {false};
    QDate from;             // non valida = nessun inizio
    QDate to;
  };

  // today: il giorno locale, come prima della voce 827
  inline LotwWindow lotwWindow (int spinDays, bool sinceOn, QDate const& since, bool untilOn, QDate const& until, QDate const& today)
  {
    LotwWindow w;
    bool const from = sinceOn && since.isValid ();
    w.days = from ? qMax<qint64> (0, since.daysTo (today)) : spinDays;
    if (!untilOn || !until.isValid ()) return w;
    w.byDates = true;
    w.to = until;
    if (from) w.from = since;
    if (from && w.from > w.to) std::swap (w.from, w.to);
    if (w.from.isValid () && w.from > today) w.from = {};
    return w;
  }

  // todayUtc: le date dell'elenco LoTW sono UTC; un caricamento «di domani» non conta mai, come prima
  inline bool lotwCounts (QDate const& upload, QDate const& todayUtc, LotwWindow const& w)
  {
    if (!upload.isValid ()) return false;
    auto const age = upload.daysTo (todayUtc);
    if (age < 0) return false;
    if (!w.byDates) return age <= w.days;
    return (!w.from.isValid () || upload >= w.from) && upload <= w.to;
  }
}

#endif
