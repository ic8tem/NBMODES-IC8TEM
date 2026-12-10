// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 112): FT8 Activity con un solo comando (widgets/NbmFt8Activity.hpp).
// Date finte: mercoledi' 16/12/2026, giovedi' 17/12/2026, martedi' 15/12/2026; serata di serie 17:00-21:00 UTC.
#include <QAction>
#include <QApplication>
#include <QSignalBlocker>
#include <QTest>
#include "widgets/NbmFt8Activity.hpp"

using namespace nbm::ft8activity;

namespace
{
  QDateTime utc (int d, int h, int m = 0) {return QDateTime {QDate {2026, 12, d}, QTime {h, m}, Qt::UTC};}
  QTime const s17 {17, 0};
  QTime const e21 {21, 0};
  QTime const s22 {22, 0};
  QTime const e01 {1, 0};
  int const wed = 3;
}

class Ft8ActivityTest : public QObject
{
  Q_OBJECT

private slots:
  void datesAreWhatTheTestSays ()
  {
    QCOMPARE (QDate (2026, 12, 15).dayOfWeek (), 2);
    QCOMPARE (QDate (2026, 12, 16).dayOfWeek (), 3);
    QCOMPARE (QDate (2026, 12, 17).dayOfWeek (), 4);
  }

  void eveningOnWednesdayAnyHour ()
  {
    QCOMPARE (eveningDate (utc (16, 0, 5), wed, s17, e21), QDate (2026, 12, 16));
    QCOMPARE (eveningDate (utc (16, 18), wed, s17, e21), QDate (2026, 12, 16));
    QCOMPARE (eveningDate (utc (16, 23, 59), wed, s17, e21), QDate (2026, 12, 16));
  }

  void noEveningOnOtherDays ()
  {
    QVERIFY (!eveningDate (utc (15, 18), wed, s17, e21).isValid ());
    QVERIFY (!eveningDate (utc (17, 0, 30), wed, s17, e21).isValid ());   // serata finita alle 21 di ieri
    QCOMPARE (eveningDate (utc (17, 18), 4, s17, e21), QDate (2026, 12, 17));   // giorno scelto: giovedi'
  }

  void eveningPastMidnightBelongsToWednesday ()
  {
    QCOMPARE (eveningDate (utc (17, 0, 30), wed, s22, e01), QDate (2026, 12, 16));
    QVERIFY (!eveningDate (utc (17, 1, 0), wed, s22, e01).isValid ());
    QVERIFY (!eveningDate (utc (17, 12), wed, s22, e01).isValid ());
  }

  void switchedOffByOperatorStaysOff ()
  {
    QDate const ev {2026, 12, 16};
    QCOMPARE (autoStep (false, false, true, ev, {}), Step::None);
    QCOMPARE (autoStep (false, false, false, ev, {}), Step::None);
  }

  void wednesdayTurnsTheRealCommandOn ()
  {
    QDate const ev {2026, 12, 16};
    QCOMPARE (autoStep (true, false, true, ev, {}), Step::On);                    // all'avvio
    QCOMPARE (autoStep (true, false, false, ev, QDate {2026, 12, 15}), Step::On);  // aperto da martedi', spento quel giorno
    QCOMPARE (autoStep (true, true, false, ev, {}), Step::None);                  // gia' acceso
  }

  void eveningClosedAtEndTimeDoesNotComeBack ()
  {
    QDate const ev {2026, 12, 16};
    QCOMPARE (autoStep (true, false, false, ev, ev), Step::None);
    QCOMPARE (autoStep (true, false, true, ev, ev), Step::None);
    QCOMPARE (autoStep (true, false, false, QDate {2026, 12, 23}, ev), Step::On);   // il mercoledi' dopo si'
  }

  void otherDayOffOnlyAtStartup ()
  {
    QCOMPARE (autoStep (true, true, true, {}, {}), Step::OffForToday);
    // all'avvio la spunta e' ancora spenta: conta la chiave salvata (avviso «spenta per oggi»)
    QCOMPARE (autoStep (true, false, true, {}, {}), Step::OffForToday);
    // acceso a mano di martedi': il minuto dopo non si spegne
    QCOMPARE (autoStep (true, true, false, {}, {}), Step::None);
    QCOMPARE (autoStep (true, false, false, {}, {}), Step::None);
  }

  void cutoffMovesToThisEvening ()
  {
    QDate const ev {2026, 12, 16};
    // inizio salvato della settimana prima: si porta alle 17:00 UTC di questa serata
    QCOMPARE (autoCutoff (utc (9, 17), ev, s17), utc (16, 17));
    // nessun inizio salvato: inizio della serata
    QCOMPARE (autoCutoff ({}, ev, s17), utc (16, 17));
    // scelto dall'operatore oggi (16:30): resta
    QCOMPARE (autoCutoff (utc (16, 16, 30), ev, s17), utc (16, 16, 30));
    // salvato in ora locale (UTC+1): stesso istante, resta
    QDateTime const local = utc (16, 16, 30).toOffsetFromUtc (3600);
    QCOMPARE (autoCutoff (local, ev, s17), utc (16, 16, 30));
  }

  void cutoffForEveningPastMidnight ()
  {
    QDate const ev {2026, 12, 16};
    QCOMPARE (autoCutoff (utc (17, 0, 15), ev, s22), utc (17, 0, 15));   // acceso dopo mezzanotte, stessa serata
    QCOMPARE (autoCutoff (utc (15, 22), ev, s22), utc (16, 22));          // serata di martedi': no
  }

  void cutoffWithoutEveningKeepsSaved ()
  {
    QCOMPARE (autoCutoff (utc (9, 17), {}, s17), utc (9, 17));
    QVERIFY (!autoCutoff ({}, {}, s17).isValid ());
  }

  // Il comando e' collegato a «triggered» (clic). Il programma sposta la spunta con QSignalBlocker:
  // ne' triggered ne' toggled partono, quindi nbmSetFt8Activity non riparte e niente si riaccende.
  void programmaticUncheckDoesNotRerunTheCommand ()
  {
    QAction act {"FT8 Activity", nullptr};
    act.setCheckable (true);
    int triggered = 0, toggled = 0;
    QObject::connect (&act, &QAction::triggered, [&] (bool) {++triggered;});
    QObject::connect (&act, &QAction::toggled, [&] (bool) {++toggled;});
    act.trigger ();                     // clic dell'operatore
    QCOMPARE (triggered, 1);
    QVERIFY (act.isChecked ());
    {
      QSignalBlocker b {&act};
      act.setChecked (false);           // fine orario / annullato / auto-mercoledi'
    }
    QVERIFY (!act.isChecked ());
    QCOMPARE (triggered, 1);
    QCOMPARE (toggled, 1);              // solo quello del clic
    act.setChecked (true);              // senza blocco partirebbe «toggled» (per questo il blocco)
    QCOMPARE (triggered, 1);
    QCOMPARE (toggled, 2);
  }
};

QTEST_MAIN (Ft8ActivityTest)
#include "test_nbm_ft8_activity.moc"
