// IC8TEM-Claude (23/12, voce 678): misure del divisore delle decodifiche tenute da parte nelle altre viste
#include <QtTest>

#include "widgets/NbmSplitKeep.hpp"

using nbm::splitkeep::Kept;
using nbm::splitkeep::entering;

class TestNbmSplitKeep : public QObject
{
  Q_OBJECT

private slots:
  void fromTheNormalViewTheSizesOnScreen ()
  {
    Kept other;
    auto const k = entering (true, {{600, 300}, true, false}, {&other});
    QVERIFY (k.valid () && k.right && !k.viaView);
    QCOMPARE (k.sizes, (QList<int> {600, 300}));
  }

  // partendo gia' in un'altra vista: le misure dell'avvio non sono dell'operatore
  void startingInAViewNothingIsNoted ()
  {
    Kept other;
    auto const k = entering (false, {{435, 270}, false, false}, {&other});
    QVERIFY (!k.valid () && k.viaView && k.set ());
  }

  void fromViewToViewTheFirstOnesStay ()
  {
    Kept mshv = entering (true, {{600, 300}, false, false}, {});
    Kept compact = entering (true, {{405, 495}, true, false}, {&mshv});
    QCOMPARE (compact.sizes, (QList<int> {600, 300}));
    QVERIFY (!compact.right);
    QVERIFY (!mshv.set ());   // non le rimette due volte
  }

  // MSHV all'avvio, poi JTDX: restano da leggere dalle impostazioni
  void startedInAViewThenAnother ()
  {
    Kept mshv = entering (false, {{435, 270}, false, false}, {});
    Kept jtdx = entering (false, {{405, 495}, false, false}, {&mshv});
    QVERIFY (jtdx.viaView && !jtdx.valid () && !mshv.set ());
  }

  void emptyPaneIsNotAMeasure ()
  {
    QVERIFY (!(Kept {{0, 900}, false, false}).valid ());
    QVERIFY (!(Kept {{900}, false, false}).valid ());
  }
};

QTEST_APPLESS_MAIN (TestNbmSplitKeep)

#include "test_nbm_split_keep.moc"
