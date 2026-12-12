// IC8TEM-Claude (12/12, voce 393, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA, gruppo 2): prove delle parti pure
// delle uscite per gli altri programmi (widgets/NbmSpotFormat.hpp): riga «DX de» a colonne fisse, doppioni per 5 minuti,
// riga e data di ALL_WIDE.
#include <QtTest>
#include "widgets/NbmSpotFormat.hpp"

using namespace nbm::spot;

class TestNbmSpotFormat : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void dx_line_columns ()
  {
    auto const l = dxLine ("IC8TEM-#", 14075234.0, "K1ABC", comment ("FT8", -12, 1234, true, "FN42"), "1234");
    QCOMPARE (l.left (16), QStringLiteral ("DX de IC8TEM-#: "));
    QCOMPARE (l.mid (16, 8), QStringLiteral (" 14075.2"));                 // la frequenza finisce alla colonna 24
    QCOMPARE (l.mid (26, 5), QStringLiteral ("K1ABC"));                    // il nominativo parte dalla colonna 27
    QVERIFY (l.mid (39).startsWith (QStringLiteral ("FT8 -12 dB 1234 Hz CQ FN42")));
    QVERIFY (l.endsWith (QStringLiteral ("1234Z")));
    QCOMPARE (l.mid (70, 5), QStringLiteral ("1234Z"));                    // l'ora alla colonna 71, come RBN
    QCOMPARE (l.size (), 75);
  }

  void dx_line_long_call_and_comment ()
  {
    auto const l = dxLine ("IC8TEM-#", 7074000.0, "VP2V/K1ABCDEF", QString (40, 'x'), "235959");
    QVERIFY (l.contains (QStringLiteral ("VP2V/K1ABCDEF ")));             // nominativo lungo non tagliato, seguito da uno spazio
    QVERIFY (l.endsWith (QString (30, 'x') + QStringLiteral (" 2359Z"))); // commento tagliato a 30, spazio prima dell'ora
  }

  void five_minutes_dupes ()
  {
    Recent r;
    QVERIFY (r.fresh ("K1ABC|14|FT8", 0));
    QVERIFY (!r.fresh ("K1ABC|14|FT8", 60000));
    QVERIFY (r.fresh ("K1ABC|21|FT8", 60000));                            // altra banda
    QVERIFY (r.fresh ("K1ABC|14|FT4", 60000));                            // altro modo
    QVERIFY (r.fresh ("K1ABC|14|FT8", 300000));                           // passati 5 minuti
    QVERIFY (r.size () <= 3);
  }

  void band_key ()
  {
    QCOMPARE (bandKey (14074000.0), bandKey (14090500.0));
    QVERIFY (bandKey (14074000.0) != bandKey (18100000.0));
  }

  void all_wide_line_and_date ()
  {
    auto const l = allWideLine (QDate {2026, 12, 12}, "120015", 14074000.0, "FT8", -12, 1234, "CQ K1ABC FN42");
    QCOMPARE (l, QStringLiteral ("261212_120015    14.0740 Rx FT8    -12  0.0 1234 CQ K1ABC FN42"));
    QCOMPARE (dateOf ("235945", QDate {2026, 12, 13}, 0), QDate (2026, 12, 12));   // periodo di ieri scritto dopo mezzanotte
    QCOMPARE (dateOf ("120000", QDate {2026, 12, 13}, 12), QDate (2026, 12, 13));
  }
};

QTEST_GUILESS_MAIN (TestNbmSpotFormat)
#include "test_nbm_spot_format.moc"
