// IC8TEM-Claude (7/12): colori e scelte della scheda Notifications di JTDX (valori dal JTDX.ini di IC8TEM)
#include <QtTest>
#include "widgets/NbmJtdxNotifyImport.hpp"

using namespace nbm::jtdxNotify;

class TestNbmJtdxNotifyImport : public QObject
{
  Q_OBJECT

  static QVariantMap sample ()
  {
    QVariantMap raw;
    raw["ccolorCQ"] = QColor {0, 0, 0};
    raw["colorMyCall"] = QColor {0x85, 0, 0};
    raw["colorMyCall_dark"] = QColor {0x86, 0xff, 0x86};
    raw["colorTxMsg"] = QColor {0xff, 0xff, 0};
    raw["colorNewDXCC"] = QColor {0xff, 0x6f, 0xff};
    raw["colorNewDXCC_dark"] = QColor {0xff, 0x9b, 0x73};
    raw["colorNewDXCCBand"] = QColor {0xd7, 0x92, 0xd7};
    raw["colorNewPx"] = QColor {0, 0xc3, 0x4e};
    raw["colorWorkedCall"] = QColor {0, 0xff, 0};
    raw["colorStandardCall"] = QColor {0x3e, 0x3e, 0x3e};
    raw["newDXCC"] = "true";
    raw["newDXCCBand"] = "true";
    raw["newDXCCBandMode"] = "false";
    raw["newPx"] = "false";
    raw["BeepOnNewDXCC"] = "false";
    raw["workedColor"] = "true";
    raw["workedStriked"] = "true";
    raw["workedDontShow"] = "true";
    raw["redMarker"] = "true";
    raw["newPotential"] = "false";
    return raw;
  }

private Q_SLOTS:
  void lightSet ()
  {
    int colours = -1, choices = -1;
    auto const p = payload (sample (), false, &colours, &choices);
    QCOMPARE (p.value ("fg/CQ").value<QColor> (), QColor (0, 0, 0));          // dal refuso «ccolorCQ»
    QCOMPARE (p.value ("fg/MyCall").value<QColor> (), QColor (0x85, 0, 0));
    QCOMPARE (p.value ("bg/Tx").value<QColor> (), QColor (0xff, 0xff, 0));
    QCOMPARE (p.value ("bg/DXCC").value<QColor> (), QColor (0xff, 0x6f, 0xff));
    QCOMPARE (p.value ("bg/DXCCBand").value<QColor> (), QColor (0xd7, 0x92, 0xd7));
    QCOMPARE (p.value ("bg/NewPrefix").value<QColor> (), QColor (0, 0xc3, 0x4e));
    QCOMPARE (p.value ("worked/color").value<QColor> (), QColor (0, 0xff, 0));
    QCOMPARE (p.value ("otherStd").value<QColor> (), QColor (0x3e, 0x3e, 0x3e));
    QCOMPARE (colours, 8);
    QCOMPARE (p.value ("on/DXCC").toBool (), true);
    QCOMPARE (p.value ("band/DXCC").toBool (), true);
    QCOMPARE (p.value ("mode/DXCC").toBool (), false);
    QCOMPARE (p.value ("on/Prefix").toBool (), false);
    QCOMPARE (p.value ("worked/hide").toBool (), true);
    QCOMPARE (p.value ("markRed").toBool (), true);
    QVERIFY (!p.contains ("on/Grid"));   // non nel file: la scelta di NBMODES resta
    QCOMPARE (choices, 10);
  }
  void darkSet ()
  {
    int colours = -1;
    auto const p = payload (sample (), true, &colours);
    QCOMPARE (p.value ("fg/MyCall").value<QColor> (), QColor (0x86, 0xff, 0x86));
    QCOMPARE (p.value ("bg/DXCC").value<QColor> (), QColor (0xff, 0x9b, 0x73));
    QVERIFY (!p.contains ("fg/CQ"));      // niente colorCQ_dark: il refuso vale solo per la serie chiara
    QVERIFY (!p.contains ("bg/Tx"));
    QCOMPARE (colours, 2);
  }
  void keysAndEmpty ()
  {
    auto const k = iniKeys ();
    QVERIFY (k.contains ("colorNewGridBand_dark"));
    QVERIFY (k.contains ("newCallBandMode"));
    QVERIFY (k.contains ("BeepOnNewPx"));
    QVERIFY (!k.contains ("JTDX_contest\\colorCQ"));
    QVERIFY (payload ({}, false).isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmJtdxNotifyImport)
#include "test_nbm_jtdx_notify_import.moc"
