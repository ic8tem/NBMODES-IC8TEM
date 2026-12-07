// IC8TEM-Claude (7/12): parte pura della finestra Log (come MSHV-IC8TEM)
#include <QtTest>
#include "widgets/NbmLogBook.hpp"

using namespace nbm::logbook;

class TestNbmLogBook : public QObject
{
  Q_OBJECT
  QString const text {QStringLiteral (
    "NBMODES<EOH>\n"
    "<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:6>180500 <BAND:2>2m <MODE:3>FT8 <EOR>\n"
    "<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:6>180530 <BAND:2>2m <MODE:3>FT8 <GRIDSQUARE:4>JN61 <RST_SENT:3>-10 <EOR>\n"
    "<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:6>181500 <BAND:2>2m <MODE:3>FT8 <EOR>\n"
    "<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:6>180500 <BAND:4>70cm <MODE:3>FT8 <EOR>\n"
    "<CALL:5>I1XYZ <QSO_DATE:8>20261203 <TIME_ON:6>090000 <BAND:2>2m <MODE:4>MFSK <SUBMODE:3>Q65 <EOR>\n")};
private Q_SLOTS:
  void parseAndSerialize ()
  {
    auto const b = parse (text);
    QCOMPARE (b.records.size (), 5);
    QVERIFY (b.header.endsWith ("<EOH>"));
    auto const again = parse (serialize (b));
    QCOMPARE (again.records, b.records);
  }
  void fields ()
  {
    auto r = QStringLiteral ("<CALL:5>I0ABC <MODE:3>FT8");
    QCOMPARE (field (r, "call"), QStringLiteral ("I0ABC"));
    r = setField (r, "MODE", "Q65");
    QCOMPARE (field (r, "MODE"), QStringLiteral ("Q65"));
    r = setField (r, "COMMENT", "tropo forte");
    QCOMPARE (field (r, "COMMENT"), QStringLiteral ("tropo forte"));
    r = setField (r, "COMMENT", QString {});
    QVERIFY (field (r, "COMMENT").isEmpty ());
    QCOMPARE (field (r, "CALL"), QStringLiteral ("I0ABC"));
  }
  void duplicates ()
  {
    auto const recs = parse (text).records;
    auto const same = duplicateGroups (recs, 0);            // stesso inizio al minuto: 18:05:00 e 18:05:30
    QCOMPARE (same.size (), 1);
    QCOMPARE (same.first (), (QList<int> {1, 0}));
    auto const w = duplicateGroups (recs, 1, 5);            // entro 5 min: ancora quei due (18:15 resta fuori)
    QCOMPARE (w.size (), 1);
    QCOMPARE (w.first ().first (), 1);                      // tenuto il piu' completo (locatore e rapporto)
    QCOMPARE (w.first ().size (), 2);
    auto const d = duplicateGroups (recs, 2);               // stesso giorno: tre QSO 2m FT8 con I0ABC
    QCOMPARE (d.size (), 1);
    QCOMPARE (d.first ().size (), 3);
  }
  void stats ()
  {
    auto const s = statistics (parse (text).records);
    QCOMPARE (s.value ("2m").value ("FT8"), 3);
    QCOMPARE (s.value ("70cm").value ("FT8"), 1);
    QCOMPARE (s.value ("2m").value ("Q65"), 1);
  }
  void ediExport ()
  {
    auto const e = edi (parse (text).records, "IC8TEM", "JN70CN", "2m", "Test", [] (QString const&) {return 200;});
    QVERIFY (e.startsWith ("[REG1TEST;1]"));
    QVERIFY (e.contains ("[QSORecords;4]"));
    QVERIFY (e.contains ("261202;1805;I0ABC;6;-10;;;;;JN61;200;;;;"));
  }
};

QTEST_GUILESS_MAIN (TestNbmLogBook)
#include "test_nbm_logbook.moc"
