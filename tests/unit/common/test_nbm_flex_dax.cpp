// IC8TEM-Claude (11/12, voce 280, IC8TEM: «Sì, procedi»): riconoscimento delle schede DAX di SmartSDR e
// proposta con una radio Flex. Solo decisioni pure: nessuna scheda audio, nessuna radio.
#include <QtTest>
#include "widgets/NbmFlexDaxLogic.hpp"

using namespace nbm::flex;

namespace
{
  QString const rx1 {"DAX Audio RX 1 (FlexRadio Systems DAX Audio)"};
  QString const rx2 {"DAX Audio RX 2 (FlexRadio Systems DAX Audio)"};
  QString const tx {"DAX Audio TX (FlexRadio Systems DAX TX)"};
  QStringList const inputs {"Microfono (Realtek High Definition Audio)"
      , "DAX IQ RX 1 (FlexRadio Systems DAX IQ)"
      , "DAX RESERVED AUDIO RX 1 (FlexRadio Systems DAX Audio)"
      , "DAX MIC Audio (FlexRadio Systems DAX Audio)"
      , rx2, rx1};
  QStringList const outputs {"Altoparlanti (Realtek High Definition Audio)"
      , "DAX RESERVED AUDIO TX 1 (FlexRadio Systems DAX TX)"
      , tx};
  QString const mic {"Microfono (USB Audio CODEC )"};
  QString const speaker {"Altoparlanti (USB Audio CODEC )"};
}

class TestNbmFlexDax
  : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void rigs ()
  {
    QVERIFY (isSmartSdrRig ("FlexRadio 6xxx"));
    QVERIFY (isSmartSdrRig ("FlexRadio SmartSDR Slice C"));
    QVERIFY (!isSmartSdrRig ("FlexRadio/Apache PowerSDR"));
    QVERIFY (!isSmartSdrRig ("FlexRadio SDR-1000"));
    QVERIFY (!isSmartSdrRig ("Icom IC-7300"));
    QCOMPARE (sliceChannel ("FlexRadio SmartSDR Slice A"), 1);
    QCOMPARE (sliceChannel ("FlexRadio SmartSDR Slice H"), 8);
    QCOMPARE (sliceChannel ("FlexRadio 6xxx"), 0);
    QCOMPARE (sliceChannel ("FlexRadio SmartSDR Slice Z"), 0);
  }

  void deviceNames_data ()
  {
    QTest::addColumn<QString> ("device");
    QTest::addColumn<int> ("channel");
    QTest::addColumn<bool> ("isTx");

    QTest::newRow ("rx-lungo") << rx1 << 1 << false;
    QTest::newRow ("rx-breve") << "DAX RX 3 (FlexRadio DAX)" << 3 << false;
    QTest::newRow ("rx-troncato") << "DAX Audio RX 1 (FlexRadio Syste" << 1 << false;
    QTest::newRow ("rx-minuscolo") << "dax audio rx 8" << 8 << false;
    QTest::newRow ("tx-lungo") << tx << 0 << true;
    QTest::newRow ("tx-breve") << "DAX TX (FlexRadio DAX)" << 0 << true;
    QTest::newRow ("iq") << "DAX IQ RX 1 (FlexRadio Systems DAX IQ)" << 0 << false;
    QTest::newRow ("riserva-rx") << "DAX RESERVED AUDIO RX 1 (FlexRadio Systems DAX Audio)" << 0 << false;
    QTest::newRow ("riserva-tx") << "DAX RESERVED AUDIO TX 1 (FlexRadio Systems DAX TX)" << 0 << false;
    QTest::newRow ("mic") << "DAX MIC Audio (FlexRadio Systems DAX Audio)" << 0 << false;
    QTest::newRow ("usb") << mic << 0 << false;
    QTest::newRow ("tci") << "TCI audio" << 0 << false;
    QTest::newRow ("vuoto") << "" << 0 << false;
  }

  void deviceNames ()
  {
    QFETCH (QString, device);
    QFETCH (int, channel);
    QFETCH (bool, isTx);
    QCOMPARE (daxRxChannel (device), channel);
    QCOMPARE (isDaxTx (device), isTx);
  }

  void flexProposesTheSliceChannel ()
  {
    auto a = advise ("FlexRadio SmartSDR Slice B", mic, speaker, inputs, outputs);
    QCOMPARE (a.kind, Advice::Propose);
    QCOMPARE (a.rx, rx2);
    QCOMPARE (a.tx, tx);
    a = advise ("FlexRadio 6xxx", mic, speaker, inputs, outputs);   // senza slice: il canale piu' basso
    QCOMPARE (a.kind, Advice::Propose);
    QCOMPARE (a.rx, rx1);
  }

  void chosenDaxIsNeverReplaced ()
  {
    // Slice A con la DAX RX 2: il canale si assegna in SmartSDR, non si tocca
    auto a = advise ("FlexRadio SmartSDR Slice A", rx2, speaker, inputs, outputs);
    QCOMPARE (a.kind, Advice::Propose);
    QVERIFY (a.rx.isEmpty ());
    QCOMPARE (a.tx, tx);
    a = advise ("FlexRadio SmartSDR Slice A", rx2, tx, inputs, outputs);
    QCOMPARE (a.kind, Advice::InUse);
    QVERIFY (a.rx.isEmpty () && a.tx.isEmpty ());
  }

  void missingDaxIsSaid ()
  {
    QCOMPARE (advise ("FlexRadio 6xxx", mic, speaker, {mic}, {speaker}).kind, Advice::NotFound);
    QCOMPARE (advise ("FlexRadio 6xxx", mic, speaker, inputs, {speaker}).kind, Advice::NotFound);
    // la slice H non ha la sua DAX RX: non si propone quella di un'altra slice
    QCOMPARE (advise ("FlexRadio SmartSDR Slice H", mic, speaker, inputs, outputs).kind, Advice::NotFound);
  }

  void otherRigs ()
  {
    // senza Flex non si propone mai niente e non serve l'elenco delle schede
    QVERIFY (!needsDeviceLists ("Icom IC-7300", mic, speaker));
    QCOMPARE (advise ("Icom IC-7300", mic, speaker, inputs, outputs).kind, Advice::None);
    QVERIFY (adviceText (advise ("Icom IC-7300", mic, speaker, {}, {})).isEmpty ());
    // CAT di SmartSDR come Kenwood con le DAX gia' scelte: solo l'aiuto
    QCOMPARE (advise ("Kenwood TS-2000", rx1, tx, {}, {}).kind, Advice::InUse);
    QVERIFY (!needsDeviceLists ("FlexRadio 6xxx", rx1, tx));
    QVERIFY (needsDeviceLists ("FlexRadio 6xxx", rx1, speaker));
  }

  void texts ()
  {
    auto const a = advise ("FlexRadio 6xxx", mic, speaker, inputs, outputs);
    QVERIFY (adviceText (a).contains (rx1));
    QVERIFY (adviceText (a).contains (tx));
    QVERIFY (adviceText (a).contains ("DAX RX"));
    QVERIFY (!adviceText (Advice {Advice::NotFound, {}, {}}).isEmpty ());
    QVERIFY (!adviceText (Advice {Advice::InUse, {}, {}}).isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmFlexDax)

#include "test_nbm_flex_dax.moc"
