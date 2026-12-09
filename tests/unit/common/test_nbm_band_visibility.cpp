// IC8TEM-Claude (9/12, voce 18): bande mostrate/nascoste, una sola scelta per pillole, tendina compatta e
// Impostazioni › Frequenze
#include <QtTest>
#include "widgets/NbmBandVisibility.hpp"

class TestNbmBandVisibility : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void bandsInOrderWithoutDuplicates ()
  {
    auto const bands = nbm::bandButtonBands ();
    QCOMPARE (bands.size (), 24);   // IC8TEM-Claude (9/12): + QO-100
    QCOMPARE (bands.first (), QStringLiteral ("160m"));
    QCOMPARE (bands.last (), QStringLiteral ("1.25cm"));
    QCOMPARE (bands.count (QStringLiteral ("6m")), 1);
    QVERIFY (bands.indexOf (QStringLiteral ("10m")) < bands.indexOf (QStringLiteral ("6m")));
  }

  void twoButtonsForSixTwoSeventy ()
  {
    QCOMPARE (nbm::buttonsOfBand (QStringLiteral ("6m")), (QStringList {"pb6", "pb50"}));
    QCOMPARE (nbm::buttonsOfBand (QStringLiteral ("2 M")), (QStringList {"pb2", "pb144"}));
    QCOMPARE (nbm::buttonsOfBand (QStringLiteral ("70cm")), (QStringList {"pb70", "pb432"}));
    QCOMPARE (nbm::buttonsOfBand (QStringLiteral ("20m")), QStringList {"pb20"});
    QVERIFY (nbm::buttonsOfBand (QStringLiteral ("2190m")).isEmpty ());
    QVERIFY (nbm::buttonsOfBand (QString {}).isEmpty ());
    QCOMPARE (nbm::bandOfButton (QStringLiteral ("pb50")), QStringLiteral ("6m"));
    QVERIFY (nbm::bandOfButton (QStringLiteral ("pbBandHopping")).isEmpty ());
  }

  void roundTrip ()
  {
    QStringList const hidden {"6m", "60m", "1.25cm"};
    auto const objects = nbm::buttonsFromHiddenBands (hidden);
    QCOMPARE (objects, (QStringList {"pb60", "pb6", "pb50", "pb24G"}));
    // tornano in ordine di frequenza
    QCOMPARE (nbm::hiddenBandsFromButtons (objects), (QStringList {"60m", "6m", "1.25cm"}));
    QVERIFY (nbm::buttonsFromHiddenBands ({}).isEmpty ());
    QVERIFY (nbm::buttonsFromHiddenBands ({"2190m", "xyz"}).isEmpty ());
  }

  void oldSettingsWithOneOfTwoButtons ()
  {
    // salvate a mano o da versioni vecchie con un solo pulsante dei due: la banda conta come nascosta
    QStringList const old {"pb144", "pb160"};
    QCOMPARE (nbm::hiddenBandsFromButtons (old), (QStringList {"160m", "2m"}));
    QVERIFY (nbm::isBandHidden (old, QStringLiteral ("2m")));
    QVERIFY (!nbm::isBandHidden (old, QStringLiteral ("6m")));
    QVERIFY (!nbm::isBandHidden (old, QString {}));
    // e rimessa giu' nasconde tutti e due
    QCOMPARE (nbm::buttonsFromHiddenBands (nbm::hiddenBandsFromButtons (old)), (QStringList {"pb160", "pb2", "pb144"}));
  }
};

QTEST_GUILESS_MAIN (TestNbmBandVisibility);
#include "test_nbm_band_visibility.moc"
