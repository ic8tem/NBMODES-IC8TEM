// IC8TEM-Claude (7/12): parte pura della finestra Log (come MSHV-IC8TEM)
#include <QtTest>
#include "widgets/NbmLogBook.hpp"
#include "logbook/NbmAdifTime.hpp"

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
  // voce 729: la lettura a mano da' sempre quello che dava Qt
  void adifTimeMatchesQt ()
  {
    for (auto const s : {"20260228", "20240229", "20260229", "19000229", "20000229", "20261301", "20260100", "00000101", "00010101",
                         "99991231", " 2026022", "2026-2-1", "+2026022", "2026022", "202602281", "", "abcdefgh", "2026 101", "-1230101"})
      QCOMPARE (nbm::adiftime::date (s), QDate::fromString (s, "yyyyMMdd"));
    QCOMPARE (nbm::adiftime::date (QString::fromUtf8 ("٢٠٢٦٠١٠١")), QDate::fromString (QString::fromUtf8 ("٢٠٢٦٠١٠١"), "yyyyMMdd"));
    for (auto d = QDate {1999, 12, 25}; d < QDate {2028, 3, 2}; d = d.addDays (1))
      QCOMPARE (nbm::adiftime::date (d.toString ("yyyyMMdd")), d);
    for (auto const s : {"000000", "235959", "240000", "126000", "120060", "1230", "", "12:3:4", "1 2 3 ", "-10000", "1234567"})
      QCOMPARE (nbm::adiftime::time (s), QTime::fromString (s, "HHmmss"));
    // misura, solo da leggere
    QStringList l;
    for (int i = 0; i < 20000; ++i) l << QDate {2000, 1, 1}.addDays (i % 9000).toString ("yyyyMMdd");
    qint64 a = 0, b = 0;
    QElapsedTimer t; t.start ();
    for (auto const& s : l) a += QDate::fromString (s, "yyyyMMdd").toJulianDay ();
    auto const qt = t.nsecsElapsed (); t.restart ();
    for (auto const& s : l) b += nbm::adiftime::date (s).toJulianDay ();
    auto const ours = t.nsecsElapsed ();
    QCOMPARE (a, b);
    qInfo ("20.000 date: Qt %.1f ms, a mano %.2f ms", qt / 1e6, ours / 1e6);
  }

  void parseAndSerialize ()
  {
    auto const b = parse (text);
    QCOMPARE (b.records.size (), 5);
    QVERIFY (b.header.endsWith ("<EOH>"));
    auto const again = parse (serialize (b));
    QCOMPARE (again.records, b.records);
  }
  // 13/12: finestra Log aperta mentre si opera: la modifica va sul file di adesso, i QSO nuovi restano
  void rebaseOnDisk ()
  {
    QStringList const loaded {"A", "B", "B", "C"};
    QCOMPARE (rebase (loaded, {"A", "B", "C"}, {"A", "B", "B", "C", "N1", "N2"}), (QStringList {"A", "B", "C", "N1", "N2"}));   // un doppio tolto
    QCOMPARE (rebase (loaded, {}, {"A", "B", "B", "C", "N1"}), (QStringList {"N1"}));                    // tutti tolti: resta quello nuovo
    QCOMPARE (rebase (loaded, {"A", "B2", "B", "C"}, loaded), (QStringList {"A", "B2", "B", "C"}));     // file uguale: solo la modifica
    QCOMPARE (rebase (loaded, loaded, {"A", "C"}), (QStringList {"A", "C"}));                            // tolti da un'altra istanza
    QCOMPARE (rebase (loaded, {"A", "B", "B", "C", "M"}, {"A", "B", "B", "C", "A"}), (QStringList {"A", "B", "B", "C", "M", "A"}));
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
  // IC8TEM-Claude (12/12, IZ7NLJ): estratto dei QSO con una stazione per l'OQRS
  void oqrsExtract ()
  {
    // revisione: baseCall tolta (la usava solo il test; l'estratto usa stationKey)
    QCOMPARE (stationKey ("oz7uv/p"), QStringLiteral ("OZ7UV"));
    QCOMPARE (stationKey ("EA8/OZ7UV/QRP"), QStringLiteral ("EA8/OZ7UV"));
    QCOMPARE (stationKey ("W1AW/4"), QStringLiteral ("W1AW/4"));
    QStringList const recs {
      QStringLiteral ("<CALL:5>OZ7UV <QSO_DATE:8>20261212 <TIME_ON:6>144900 <BAND:2>2m <FREQ:10>144.360000 <MODE:6>MSK144 <RST_SENT:2>26 <RST_RCVD:2>27"),
      QStringLiteral ("<CALL:6>OZ1HDF <QSO_DATE:8>20261212 <TIME_ON:6>150200 <BAND:2>2m <MODE:6>MSK144"),
      QStringLiteral ("<CALL:7>OZ7UV/P <QSO_DATE:8>20261101 <TIME_ON:4>0930 <BAND:3>20m <FREQ:9>14.080000 <MODE:4>MFSK <SUBMODE:3>FT4 <RST_SENT:3>-05 <RST_RCVD:3>+02"),
      QStringLiteral ("<CALL:6>OZ7UVX <QSO_DATE:8>20261101 <TIME_ON:4>0931 <BAND:3>20m <MODE:3>FT8"),
      QStringLiteral ("<CALL:9>EA8/OZ7UV <QSO_DATE:8>20261005 <TIME_ON:4>1200 <BAND:3>15m <MODE:3>SSB <SUBMODE:3>USB"),
      QStringLiteral ("<CALL:4>W1AW <QSO_DATE:8>20261005 <TIME_ON:4>1300 <BAND:3>40m <MODE:4>JT65 <SUBMODE:5>JT65B")};
    auto const idx = stationQsos (recs, "oz7uv");
    QCOMPARE (idx, (QList<int> {2, 0}));                    // anche /P, non OZ7UVX ne' EA8/OZ7UV; dal piu' vecchio
    QCOMPARE (stationQsos (recs, "ea8/oz7uv/p"), (QList<int> {4}));   // da EA8: solo quello, non OZ7UV da casa
    QCOMPARE (shownMode (recs[4]), QStringLiteral ("SSB"));            // non USB
    QCOMPARE (shownMode (recs[5]), QStringLiteral ("JT65"));           // non JT65B
    QCOMPARE (shownMode (recs[2]), QStringLiteral ("FT4"));            // MFSK: dal SUBMODE
    QStringList sel;
    for (int i : idx) sel << recs[i];
    auto const t = oqrsText (sel).split ('\n', Qt::SkipEmptyParts);
    QCOMPARE (t.size (), 3);
    QVERIFY (t[0].startsWith ("Date"));
    QVERIFY (t[1].startsWith ("2026-11-01  09:30  OZ7UV/P"));
    QVERIFY (t[1].contains ("14.080  FT4"));               // FT4 dal SUBMODE
    QVERIFY (t[1].endsWith ("-05   +02"));
    QVERIFY (t[2].contains ("144.360  MSK144"));
    auto const c = oqrsCsv (sel).split ("\r\n", Qt::SkipEmptyParts);
    QCOMPARE (c[0], QStringLiteral ("CALL,QSO_DATE,TIME_ON,BAND,FREQ,MODE,SUBMODE,RST_SENT,RST_RCVD"));
    QCOMPARE (c[1], QStringLiteral ("OZ7UV/P,20261101,0930,20m,14.080000,MFSK,FT4,-05,+02"));
    QCOMPARE (oqrsCsv ({QStringLiteral ("<CALL:5>I0ABC <MODE:5>a,b\"c")}).split ("\r\n")[1], QStringLiteral ("I0ABC,,,,,\"a,b\"\"c\",,,"));
    QVERIFY (stationQsos (recs, "").isEmpty ());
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
