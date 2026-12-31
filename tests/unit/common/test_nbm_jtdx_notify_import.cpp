// IC8TEM-Claude (7/12): colori e scelte della scheda Notifications di JTDX (valori dal JTDX.ini di IC8TEM)
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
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
    QCOMPARE (choices, 9);
    // voce 688: NBMODES non suona mai, i bip di JTDX non si portano
    for (auto const& k : p.keys ()) QVERIFY2 (!k.contains ("beep", Qt::CaseInsensitive), qPrintable (k));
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
  // IC8TEM-Claude (17/12, voce 465): le due serie intere nel pacchetto, ognuna col suo prefisso
  // IC8TEM-Claude (31/12, voce 878): il verde di serie di JTDX si corregge solo nella serie scura; uno scelto dall'operatore resta
  void darkWorkedGreenCorrected ()
  {
    for (bool const dark : {false, true})
      {
        QVariantMap raw;
        raw["colorWorkedCall"] = QColor {0, 0xbf, 0};        // sul chiaro l'ha scelto l'operatore
        raw["colorWorkedCall_dark"] = QColor {0, 0xbf, 0};
        raw["colorNewDXCC_dark"] = QColor {0, 0xbf, 0};      // un altro colore uguale non c'entra
        auto const p = nbm::jtdxNotify::payload (raw, dark);
        QCOMPARE (p["light/worked/color"].value<QColor> (), QColor (0, 0xbf, 0));
        QCOMPARE (p["dark/worked/color"].value<QColor> (), QColor (0x1a, 0x44, 0x1a));
        QCOMPARE (p["worked/color"].value<QColor> (), dark ? QColor (0x1a, 0x44, 0x1a) : QColor (0, 0xbf, 0));
        QCOMPARE (p["dark/bg/DXCC"].value<QColor> (), QColor (0, 0xbf, 0));
        raw["colorWorkedCall_dark"] = QStringLiteral ("#00bf00");   // scritto come testo
        QCOMPARE (nbm::jtdxNotify::payload (raw, dark)["dark/worked/color"].value<QColor> (), QColor (0x1a, 0x44, 0x1a));
        raw["colorWorkedCall_dark"] = QColor {0, 0xbe, 0};
        QCOMPARE (nbm::jtdxNotify::payload (raw, dark)["dark/worked/color"].value<QColor> (), QColor (0, 0xbe, 0));
      }
  }

  void bothSets ()
  {
    int colours = -1, others = -1;
    auto const p = payload (sample (), false, &colours, nullptr, &others);
    QCOMPARE (colours, 8);
    QCOMPARE (others, 2);
    QCOMPARE (p.value ("light/bg/DXCC").value<QColor> (), QColor (0xff, 0x6f, 0xff));
    QCOMPARE (p.value ("dark/bg/DXCC").value<QColor> (), QColor (0xff, 0x9b, 0x73));
    QCOMPARE (p.value ("dark/fg/MyCall").value<QColor> (), QColor (0x86, 0xff, 0x86));
    QCOMPARE (p.value ("light/worked/color").value<QColor> (), QColor (0, 0xff, 0));
    QVERIFY (!p.contains ("dark/worked/color"));
    QCOMPARE (p.value ("bg/DXCC").value<QColor> (), QColor (0xff, 0x6f, 0xff));   // senza prefisso: tema in uso
    auto const d = payload (sample (), true);
    QCOMPARE (d.value ("bg/DXCC").value<QColor> (), QColor (0xff, 0x9b, 0x73));
    QCOMPARE (d.value ("light/bg/DXCC").value<QColor> (), QColor (0xff, 0x6f, 0xff));
  }

  // voce 465: colori scritti come testo dalle versioni vecchie, alfa tolta, valori non colore scartati
  void colourForms ()
  {
    QCOMPARE (toColor (QColor (1, 2, 3)), QColor (1, 2, 3));
    QCOMPARE (toColor (QString {"#ff9b73"}), QColor (0xff, 0x9b, 0x73));
    QCOMPARE (toColor (QString {"#80ff9b73"}), QColor (0xff, 0x9b, 0x73));     // #aarrggbb: opaco
    QCOMPARE (toColor (QString {"#00112233"}), QColor (0x11, 0x22, 0x33));     // trasparente: opaco lo stesso
    QCOMPARE (toColor (QString {"red"}), QColor (Qt::red));
    QVERIFY (!toColor (QString {"true"}).isValid ());
    QVERIFY (!toColor (QString {"transparent"}).isValid ());                 // revisione: non diventa nero
    QVERIFY (!toColor (QString {"12"}).isValid ());
    QVERIFY (!toColor (QString {}).isValid ());
    QVERIFY (!toColor (QVariant {}).isValid ());
    QVariantMap raw {{"colorNewGrid_dark", QString {"#0091ff"}}, {"73RR73Marker", "false"}};
    auto const p = payload (raw, true);
    QCOMPARE (p.value ("bg/Grid").value<QColor> (), QColor (0, 0x91, 0xff));
    QCOMPARE (p.value ("rr73").toBool (), false);
  }

  // voce 465: un JTDX.ini finto (valori inventati) letto con QSettings come fa l'importazione: @Variant del QColor
  // anche fra virgolette (la 2.2.160 le mette quando nei byte c'e' «;»), il refuso ccolorCQ, i booleani come testo
  void fakeIniLikeJtdx ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = dir.filePath ("JTDX.ini");
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("[Configuration]\n"
               "MyCall=N0CALL\nEQSLPasswd=segreto-finto\n"
               "ccolorCQ=@Variant(\\0\\0\\0\\x43\\x1\\xff\\xff\\0\\0\\0\\0\\0\\0\\0\\0)\n"
               "colorNewDXCC_dark=@Variant(\\0\\0\\0\\x43\\x1\\xff\\xff\\xff\\xff\\x9b\\x9bss\\0\\0)\n"
               "colorNewITUZBand_dark=\"@Variant(\\0\\0\\0\\x43\\x1\\xff\\xffOOYY;;\\0\\0)\"\n"
               "colorWorkedCall_dark=@Variant(\\0\\0\\0\\x43\\x1\\xff\\xff####&&\\0\\0)\n"
               "newDXCC=true\nnewDXCCBand=true\nworkedDontShow=true\n73RR73Marker=true\n"
               "JTDX_contest\\colorCQ=@Variant(\\0\\0\\0\\x43\\x1\\xff\\xff\\xff\\xff\\0\\0\\0\\0\\0\\0)\n");
    }
    QVariantMap raw;
    {
      QSettings s {path, QSettings::IniFormat};
      s.beginGroup ("Configuration");
      for (auto const& k : iniKeys ()) if (s.contains (k)) raw[k] = s.value (k);
    }
    QVERIFY (!raw.contains ("EQSLPasswd"));   // la password non e' fra le chiavi lette
    QVERIFY (!raw.contains ("MyCall"));
    int colours = -1, others = -1;
    auto const p = payload (raw, true, &colours, nullptr, &others);
    QCOMPARE (p.value ("bg/DXCC").value<QColor> (), QColor (0xff, 0x9b, 0x73));
    QCOMPARE (p.value ("bg/ITUZoneBand").value<QColor> (), QColor (0x4f, 0x59, 0x3b));
    QCOMPARE (p.value ("worked/color").value<QColor> (), QColor (0x23, 0x23, 0x26));
    QCOMPARE (p.value ("light/fg/CQ").value<QColor> (), QColor (0, 0, 0));    // refuso, serie chiara
    QCOMPARE (colours, 3);
    QCOMPARE (others, 1);
    QCOMPARE (p.value ("worked/hide").toBool (), true);
    QCOMPARE (p.value ("rr73").toBool (), true);
  }

  void keysAndEmpty ()
  {
    auto const k = iniKeys ();
    QVERIFY (k.contains ("colorNewGridBand_dark"));
    QVERIFY (k.contains ("newCallBandMode"));
    QVERIFY (k.filter ("Beep").isEmpty ());
    QVERIFY (!k.contains ("JTDX_contest\\colorCQ"));
    QVERIFY (payload ({}, false).isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmJtdxNotifyImport)
#include "test_nbm_jtdx_notify_import.moc"
