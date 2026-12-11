// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 202, idea di sq5wbw/BANDHOPPER, codice riscritto): ascolto a rotazione delle bande,
// solo RX. Logica pura: alba e tramonto (NbmSolar.hpp), parte del giorno, scelta della banda (NbmRxHop.hpp),
// blocco della TX; finestra delle opzioni.
#include <QtTest/QtTest>

#include <QCheckBox>
#include <QSettings>
#include <QTemporaryDir>

#include "widgets/NbmRxHop.hpp"
#include "widgets/NbmSolar.hpp"

namespace solar = nbm::solar;
namespace rxhop = nbm::rxhop;

class TestNbmRxHop : public QObject
{
  Q_OBJECT

private:
  static qint64 utc (int y, int m, int d, int hh, int mm)
  {
    return QDateTime {QDate {y, m, d}, QTime {hh, mm}, Qt::UTC}.toMSecsSinceEpoch ();
  }

  static void near (int got, int expected, int tolerance, char const * what)
  {
    QVERIFY2 (solar::minutesApart (got, expected) <= tolerance,
              qPrintable (QStringLiteral ("%1: %2 invece di %3").arg (what).arg (got).arg (expected)));
  }

private Q_SLOTS:
  void gridCenter ()
  {
    double lat {0.0}, lon {0.0};
    QVERIFY (solar::gridToLatLon ("JN70", lat, lon));
    QCOMPARE (lat, 40.5);
    QCOMPARE (lon, 15.0);
    QVERIFY (solar::gridToLatLon ("jn70ku", lat, lon));
    QVERIFY (lat > 40.8 && lat < 40.9 && lon > 14.8 && lon < 14.9);   // Napoli
    QVERIFY (!solar::gridToLatLon ("", lat, lon));
    QVERIFY (!solar::gridToLatLon ("ZZ99", lat, lon));
    QVERIFY (!solar::gridToLatLon ("JN7", lat, lon));
  }

  void sunriseSunsetNaples ()
  {
    // JN70 (40,5 N 15 E): 21/6 alba ~03:28 UTC, tramonto ~18:38 UTC; 21/12 alba ~06:25, tramonto ~15:40 (effemeridi)
    auto const june = solar::sunTimes (QDate {2026, 6, 21}, 40.5, 15.0);
    QVERIFY (!june.polarDay && !june.polarNight);
    near (june.sunriseMin, 3 * 60 + 28, 8, "alba 21/6");
    near (june.sunsetMin, 18 * 60 + 38, 8, "tramonto 21/6");
    auto const dec = solar::sunTimes (QDate {2026, 12, 21}, 40.5, 15.0);
    near (dec.sunriseMin, 6 * 60 + 25, 8, "alba 21/12");
    near (dec.sunsetMin, 15 * 60 + 40, 8, "tramonto 21/12");
    // dall'altra parte del mondo (Sydney, QF56: 33,5 S 151 E), 21/6 = inverno: alba ~20:59 UTC del giorno prima
    auto const syd = solar::sunTimes (QDate {2026, 6, 21}, -33.5, 151.0);
    near (syd.sunriseMin, 20 * 60 + 59, 12, "alba Sydney");
    near (syd.sunsetMin, 6 * 60 + 55, 12, "tramonto Sydney");
  }

  void polarDayAndNight ()
  {
    // Svalbard (JQ78, 78,5 N): sole sempre su a giugno, sempre giu' a dicembre
    QVERIFY (solar::sunTimes (QDate {2026, 6, 21}, 78.5, 15.0).polarDay);
    QVERIFY (solar::sunTimes (QDate {2026, 12, 21}, 78.5, 15.0).polarNight);
    QCOMPARE (solar::dayPart (utc (2026, 6, 21, 0, 0), 78.5, 15.0, 60), solar::DayPart::Day);
    QCOMPARE (solar::dayPart (utc (2026, 12, 21, 12, 0), 78.5, 15.0, 60), solar::DayPart::Night);
  }

  void dayParts ()
  {
    QCOMPARE (solar::dayPart (utc (2026, 6, 21, 11, 0), 40.5, 15.0, 60), solar::DayPart::Day);
    QCOMPARE (solar::dayPart (utc (2026, 6, 21, 23, 0), 40.5, 15.0, 60), solar::DayPart::Night);
    QCOMPARE (solar::dayPart (utc (2026, 6, 21, 3, 30), 40.5, 15.0, 60), solar::DayPart::Sunrise);
    QCOMPARE (solar::dayPart (utc (2026, 6, 21, 18, 40), 40.5, 15.0, 60), solar::DayPart::Sunset);
    // linea grigia di 60 minuti: 45 minuti dopo l'alba e' gia' giorno; con 120 minuti e' ancora alba
    QCOMPARE (solar::dayPart (utc (2026, 6, 21, 4, 15), 40.5, 15.0, 60), solar::DayPart::Day);
    QCOMPARE (solar::dayPart (utc (2026, 6, 21, 4, 15), 40.5, 15.0, 120), solar::DayPart::Sunrise);
    // linea grigia a 0: solo giorno e notte
    QCOMPARE (solar::dayPart (utc (2026, 6, 21, 3, 20), 40.5, 15.0, 0), solar::DayPart::Night);
    QCOMPARE (solar::dayPart (utc (2026, 6, 21, 3, 40), 40.5, 15.0, 0), solar::DayPart::Day);
    // altezza del sole: a mezzogiorno vero di giugno a 40,5 N circa 73 gradi
    double const noon = solar::sunElevationDeg (utc (2026, 6, 21, 10, 58), 40.5, 15.0);
    QVERIFY2 (noon > 71.5 && noon < 74.0, qPrintable (QString::number (noon)));
  }

  void bandSteps ()
  {
    rxhop::Settings s;
    s.periods = 3;
    s.bands[int (solar::DayPart::Day)] = QStringList {"20m", "17m", "15m"};
    s.bands[int (solar::DayPart::Night)] = QStringList {"80m"};
    s.bands[int (solar::DayPart::Sunset)] = QStringList {};
    // banda fuori dalla lista (appena acceso, o parte del giorno cambiata): subito la prima
    auto st = rxhop::step (s, solar::DayPart::Day, "40m", 1);
    QCOMPARE (int (st.kind), int (rxhop::Step::Hop));
    QCOMPARE (st.band, QStringLiteral ("20m"));
    // sulla lista: si resta fino a N periodi, poi la successiva, e in giro
    QCOMPARE (int (rxhop::step (s, solar::DayPart::Day, "20m", 2).kind), int (rxhop::Step::Stay));
    QCOMPARE (rxhop::step (s, solar::DayPart::Day, "20m", 3).band, QStringLiteral ("17m"));
    QCOMPARE (rxhop::step (s, solar::DayPart::Day, "15m", 3).band, QStringLiteral ("20m"));
    // una banda sola: si resta
    QCOMPARE (int (rxhop::step (s, solar::DayPart::Night, "80m", 9).kind), int (rxhop::Step::Stay));
    // nessuna banda per la parte del giorno: niente cambi
    QCOMPARE (int (rxhop::step (s, solar::DayPart::Sunset, "20m", 9).kind), int (rxhop::Step::NoBands));
    // banda rifiutata dalla radio: si salta
    QCOMPARE (rxhop::step (s, solar::DayPart::Day, "20m", 3, {"17m"}).band, QStringLiteral ("15m"));
    QCOMPARE (rxhop::step (s, solar::DayPart::Day, "40m", 1, {"20m"}).band, QStringLiteral ("17m"));
    QCOMPARE (int (rxhop::step (s, solar::DayPart::Night, "20m", 1, {"80m"}).kind), int (rxhop::Step::NoBands));
    QCOMPARE (rxhop::nextBand ({}, "20m"), QString {});
  }

  void txAlwaysBlocked ()
  {
    // il controllo che usano Abilita TX, Tune e l'avvio della TX
    QVERIFY (rxhop::txBlocked (true));
    QVERIFY (!rxhop::txBlocked (false));
  }

  void settingsRoundTrip ()
  {
    QTemporaryDir dir;
    QSettings ini {dir.filePath ("t.ini"), QSettings::IniFormat};
    rxhop::Settings s;
    QVERIFY (s.bandsFor (solar::DayPart::Night).contains ("80m"));   // valori di serie sensati
    QVERIFY (s.bandsFor (solar::DayPart::Day).contains ("20m"));
    s.periods = 8;
    s.greyMinutes = 40;
    s.bands[int (solar::DayPart::Day)] = QStringList {"15m", "10m"};
    s.bands[int (solar::DayPart::Sunset)] = QStringList {};
    s.save (&ini);
    rxhop::Settings t;
    t.load (&ini);
    QCOMPARE (t.periods, 8);
    QCOMPARE (t.greyMinutes, 40);
    QCOMPARE (t.bandsFor (solar::DayPart::Day), (QStringList {"15m", "10m"}));
    QVERIFY (t.bandsFor (solar::DayPart::Sunset).isEmpty ());
  }

  void dialogKeepsBandOrder ()
  {
    rxhop::Settings s;
    s.bands[int (solar::DayPart::Day)] = QStringList {"20m", "10m"};
    QStringList const all {"160m", "80m", "40m", "30m", "20m", "17m", "15m", "12m", "10m"};
    rxhop::Dialog d {&s, all, "JN70", nullptr};
    int changes = 0;
    connect (&d, &rxhop::Dialog::changed, [&changes] {++changes;});
    auto const boxes = d.findChildren<QCheckBox *> ();
    QCOMPARE (boxes.size (), all.size () * 4);
    // riga di 15m (indice 6), colonna Giorno (2): si accende e finisce fra 20m e 10m
    boxes[6 * 4 + 2]->setChecked (true);
    QCOMPARE (s.bandsFor (solar::DayPart::Day), (QStringList {"20m", "15m", "10m"}));
    boxes[4 * 4 + 2]->setChecked (false);   // 20m giorno spento
    QCOMPARE (s.bandsFor (solar::DayPart::Day), (QStringList {"15m", "10m"}));
    QCOMPARE (changes, 2);
  }
};

QTEST_MAIN (TestNbmRxHop)
#include "test_nbm_rxhop.moc"
