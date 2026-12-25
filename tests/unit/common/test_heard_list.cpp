// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 503, IU1DOF): logica pura di «Chi mi riceve» (widgets/nbm_heard_list.hpp): lettura della
// risposta di PSK Reporter, una riga per nominativo, filtro per eta' e banda, ordine per tempo o distanza, righe massime.
#include <QtTest>
#include "widgets/nbm_heard_list.hpp"

using nbm::heard::Entry;

namespace
{
  Entry mk (char const * call, qint64 t, int snr, int km = -1, char const * band = "20m")
  {
    Entry e;
    e.call = call;
    e.t = t;
    e.snr = snr;
    e.km = km;
    e.band = band;
    return e;
  }
  QStringList calls (QVector<Entry> const& v)
  {
    QStringList out;
    for (auto const& e : v) out << e.call;
    return out;
  }
}

class TestHeardList : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void parseReadsReports ()
  {
    QByteArray const xml =
      "<receptionReports>"
      "<receptionReport receiverCallsign=\"ik0nht\" receiverLocator=\"JN61fv12\" senderCallsign=\"IC8TEM\" frequency=\"14075123\""
      " flowStartSeconds=\"1700000000\" mode=\"FT8\" sNR=\"-12\"/>"
      "<receptionReport receiverCallsign=\"K1ABC\" frequency=\"14075999\" flowStartSeconds=\"1700000060\" sNR=\"3\"/>"
      "<receptionReport receiverLocator=\"JN70\" flowStartSeconds=\"1700000060\"/>"   // senza nominativo: scartata
      "<receptionReport receiverCallsign=\"G4XYZ\" sNR=\"1\"/>"                       // senza ora: scartata
      "<activeReceiver callsign=\"XX1XX\"/>"
      "</receptionReports>";
    auto const v = nbm::heard::parse (xml);
    QCOMPARE (v.size (), 2);
    QCOMPARE (v[0].call, QStringLiteral ("IK0NHT"));
    QCOMPARE (v[0].grid, QStringLiteral ("JN61FV"));
    QCOMPARE (v[0].snr, -12);
    QCOMPARE (v[0].freq, qint64 (14075123));
    QCOMPARE (v[0].t, qint64 (1700000000));
    QCOMPARE (v[0].km, -1);
    // voce 782: modo, e livello assente distinto da 0 dB
    QCOMPARE (v[0].mode, QStringLiteral ("FT8"));
    QVERIFY (v[0].hasSnr);
    QVERIFY (v[1].mode.isEmpty ());
    QVERIFY (v[1].grid.isEmpty ());
    QVERIFY (nbm::heard::parse ("non e' xml").isEmpty ());
  }

  void onePerCallMostRecent ()
  {
    qint64 const now = 100000;
    auto const v = nbm::heard::pick ({mk ("G4XYZ", now - 1200, -3, 1700), mk ("G4XYZ", now - 360, -12), mk ("K1ABC", now - 120, -19, 6000)},
                                     now, 1800, {}, false, 0);
    QCOMPARE (calls (v), (QStringList {"K1ABC", "G4XYZ"}));
    QCOMPARE (v[1].snr, -12);      // la ricezione piu' recente, non la migliore
    QCOMPARE (v[1].km, 1700);      // la distanza nota della stessa stazione resta
    // voce 782: con la distanza restano anche puntamento e locatore
    {
      auto a = mk ("G4XYZ", now - 1200, -3, 1700);
      a.az = 320;
      a.grid = QStringLiteral ("IO91");
      auto const x = nbm::heard::pick ({a, mk ("G4XYZ", now - 360, -12)}, now, 1800, {}, false, 0);
      QCOMPARE (x[0].az, 320);
      QCOMPARE (x[0].grid, QStringLiteral ("IO91"));
    }
    // a pari ora vince il segnale migliore
    auto const w = nbm::heard::pick ({mk ("G4XYZ", now - 60, -15), mk ("G4XYZ", now - 60, -2)}, now, 1800, {}, false, 0);
    QCOMPARE (w.size (), 1);
    QCOMPARE (w[0].snr, -2);
  }

  void ageFilter ()
  {
    qint64 const now = 100000;
    auto const v = nbm::heard::pick ({mk ("OLD", now - 1801, 0), mk ("EDGE", now - 1800, 0), mk ("SKEW", now + 30, 0),
                                      mk ("FUTURE", now + 61, 0)}, now, 1800, {}, false, 0);
    QCOMPARE (calls (v), (QStringList {"SKEW", "EDGE"}));
    QCOMPARE (nbm::heard::minutesAgo (now, now - 59), 0);
    QCOMPARE (nbm::heard::minutesAgo (now, now - 125), 2);
    QCOMPARE (nbm::heard::minutesAgo (now, now + 30), 0);
    // la stazione vecchia non «rinfresca» quella giovane: si scarta prima di scegliere
    auto const w = nbm::heard::pick ({mk ("G4XYZ", now - 3000, 5, 1700), mk ("G4XYZ", now - 100, -10)}, now, 1800, {}, false, 0);
    QCOMPARE (w.size (), 1);
    QCOMPARE (w[0].km, -1);
  }

  void bandFilter ()
  {
    qint64 const now = 100000;
    auto const v = nbm::heard::pick ({mk ("A1A", now - 60, 0, 10, "20m"), mk ("B1B", now - 60, 0, 10, "40m"), mk ("C1C", now - 30, 0, 10, "")},
                                     now, 1800, QStringLiteral ("20m"), false, 0);
    QCOMPARE (calls (v), (QStringList {"A1A"}));
    QCOMPARE (nbm::heard::pick ({mk ("A1A", now - 60, 0, 10, "20m")}, now, 1800, QStringLiteral ("6m"), false, 0).size (), 0);
  }

  void orderRecentAndFar ()
  {
    qint64 const now = 100000;
    QVector<Entry> const in {mk ("NEAR", now - 60, -5, 300), mk ("FAR", now - 600, -20, 16000), mk ("NOKM", now - 30, -1),
                             mk ("MID", now - 300, -10, 2500), mk ("SAMEB", now - 300, -4, 2500)};
    QCOMPARE (calls (nbm::heard::pick (in, now, 1800, {}, false, 0)), (QStringList {"NOKM", "NEAR", "SAMEB", "MID", "FAR"}));
    QCOMPARE (calls (nbm::heard::pick (in, now, 1800, {}, true, 0)), (QStringList {"FAR", "SAMEB", "MID", "NEAR", "NOKM"}));
  }

  void maxRows ()
  {
    qint64 const now = 100000;
    QVector<Entry> in;
    for (int i = 0; i < 50; ++i) in << mk (qPrintable (QStringLiteral ("S%1").arg (i)), now - i * 10, 0);
    auto const v = nbm::heard::pick (in, now, 1800, {}, false, 3);
    QCOMPARE (calls (v), (QStringList {"S0", "S1", "S2"}));
    QCOMPARE (nbm::heard::pick (in, now, 1800, {}, false, 0).size (), 50);
    QCOMPARE (nbm::heard::pick ({}, now, 1800, {}, false, 3).size (), 0);
  }

  void storeGeneration ()
  {
    auto const g = nbm::heard::store ().gen;
    nbm::heard::storeSet ({mk ("A1A", 10, 0)}, 20);
    QCOMPARE (nbm::heard::store ().gen, g + 1);
    QCOMPARE (nbm::heard::store ().fetchedS, qint64 (20));
    QCOMPARE (nbm::heard::store ().entries.size (), 1);
    nbm::heard::storeSet ({}, 0);
    QVERIFY (nbm::heard::store ().entries.isEmpty ());
    // cambio di nominativo: si svuota, e una risposta partita per il nominativo vecchio non entra
    nbm::heard::storeSet ({mk ("A1A", 10, 0)}, 20);
    nbm::heard::storeReset (QStringLiteral (" ic8tem "));
    QVERIFY (nbm::heard::store ().entries.isEmpty ());
    QCOMPARE (nbm::heard::store ().fetchedS, qint64 (0));
    QVERIFY (!nbm::heard::storeSet ({mk ("B1B", 10, 0)}, 30, QStringLiteral ("IU1DOF")));
    QVERIFY (nbm::heard::store ().entries.isEmpty ());
    QVERIFY (nbm::heard::storeSet ({mk ("B1B", 10, 0)}, 30, QStringLiteral ("ic8tem")));
    QCOMPARE (nbm::heard::store ().entries.size (), 1);
  }
};

QTEST_GUILESS_MAIN (TestHeardList)
#include "test_heard_list.moc"
