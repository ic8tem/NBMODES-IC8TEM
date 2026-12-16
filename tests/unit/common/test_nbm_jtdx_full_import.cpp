// IC8TEM-Claude (10/12, voce 122): import completo delle impostazioni JTDX (tabella, conversioni, intervalli)
// e valori applicati al riavvio. JTDX.ini finto, scritto qui: nessun dato personale.
#include <QtTest>
#include <QTemporaryDir>
#include "widgets/NbmJtdxFullImport.hpp"
#include "widgets/NbmImportPending.hpp"

using namespace nbm;

class TestNbmJtdxFullImport : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;

  QString writeIni (QByteArray const& text)
  {
    auto const p = dir_.filePath ("JTDX.ini");
    QFile f {p};
    f.open (QIODevice::WriteOnly | QIODevice::Truncate);
    f.write (text);
    return p;
  }

  static QByteArray sample ()
  {
    return "[WideGraph]\n"
           "PlotZero=7\nPercent2D=30\nWaterfallPalette=Default\nPlotWidth=834\ngeometry=@ByteArray(abc)\n"
           "[Configuration]\n"
           "MyCall=N0CALL\nTxDelayInt=100\nTxWatchdogTimer=6\nTuneTimer=30\nClearCallGrid=true\n"
           "WriteDecodedALLTXT=true\nhideEurope=true\nAggressive=1\nnPreampass=4\nEQSLPasswd=x\n"
           "Macros=@@ TNX 73, TU ^ 73\ncolorCQ=@Variant(\\0\\0\\0\\x43\\x1\\xff\\xff\\0\\0\\0\\0\\0\\0\\0\\0)\n"
           "FrequenciesForModes=\"@Variant(\\0\\0\\0\\x7f\\0\\0\\0!FrequencyList_v2::FrequencyItems\\0\\0\\0\\0\\0)\"\n"
           "[Common]\n"
           "Mode=T10\nNDepth=2\nFT8Sensitivity=1\nNFT8Passes=3\nSaveWav=1\nLockTxFreq=true\nAutoSequence=true\n"
           "RxFreq=1500\nTxFreq=9999\nNFT8Cycles=5\nSeqAnswerCQCount=false\n"
           "QuickCall=false\nbh_20m=true\nQRG1=3567\nSkipTx1=true\n"
           "RRR\\RR73=true\n"
           "[WSPR%20Band%20Hopping]\nGrayLineDuration=60\n"
           "[MainWindow]\nTxFirst=true\nMRUdir=C:/x\n";
  }

  struct Read
  {
    QVariantMap vals;
    QStringList all;
  };

  Read readSample ()
  {
    Read r;
    QSet<QString> wanted;
    for (auto const& k : jtdxFull::sourceKeys ()) wanted.insert (k);
    auto const out = dir_.filePath ("JTDX.ini.full.ini");
    if (!importPending::filterRaw (writeIni (sample ()), wanted, out, &r.all)) return r;
    QSettings s {out, QSettings::IniFormat};
    for (auto const& k : s.allKeys ()) r.vals[k] = s.value (k);
    return r;
  }

  static QVariant target (jtdxFull::Result const& res, QString const& key)
  {
    for (auto const& c : res.changes) if (c.nbm.contains (key)) return c.nbm.value (key);
    return {};
  }

private Q_SLOTS:
  void initTestCase () {QVERIFY (dir_.isValid ());}

  void settingsKeyForm ()
  {
    QCOMPARE (importPending::settingsKey ("[Common]", "RRR\\RR73"), QString {"Common/RRR/RR73"});
    QCOMPARE (importPending::settingsKey ("[WSPR%20Band%20Hopping]", "GrayLineDuration"), QString {"WSPR Band Hopping/GrayLineDuration"});
  }

  void rawFilterKeepsOnlyTableKeys ()
  {
    auto const r = readSample ();
    QVERIFY (r.vals.contains ("Configuration/TxDelayInt"));
    QVERIFY (r.vals.contains ("Common/RRR/RR73"));
    QVERIFY (r.vals.contains ("WSPR Band Hopping/GrayLineDuration"));
    // i tipi @Variant di JTDX non arrivano mai a QSettings
    QVERIFY (!r.vals.contains ("Configuration/FrequenciesForModes"));
    QVERIFY (!r.vals.contains ("Configuration/colorCQ"));
    QVERIFY (r.all.contains ("Configuration/FrequenciesForModes"));
    QVERIFY (r.all.contains ("Common/SeqAnswerCQCount"));
  }

  // voce 428 (IZ0JNY): JTDX ha una sola casella per l'audio TCI; in NBMODES deve accendere (o spegnere)
  // sia l'audio RX (TCIAudio) sia quello TX (TCIAudioTX), altrimenti in TX la radio TCI non modula.
  void tciAudioGoesToRxAndTx_data ()
  {
    QTest::addColumn<QString> ("jtdx");
    QTest::addColumn<bool> ("expected");
    QTest::newRow ("acceso") << "true" << true;
    QTest::newRow ("spento") << "false" << false;
  }

  void tciAudioGoesToRxAndTx ()
  {
    QFETCH (QString, jtdx);
    QFETCH (bool, expected);
    QVariantMap const vals {{"Configuration/TCIAudio", jtdx}};
    auto const res = jtdxFull::convert (vals, vals.keys (), {});
    QCOMPARE (target (res, "Configuration/TCIAudio").toBool (), expected);
    QCOMPARE (target (res, "Configuration/TCIAudioTX").toBool (), expected);
    QVERIFY (res.skipped.isEmpty ());
  }

  void conversions ()
  {
    auto const r = readSample ();
    auto const res = jtdxFull::convert (r.vals, r.all, {{"Common/NDepth", 3 | 16 | 64}});
    QCOMPARE (target (res, "Configuration/TxDelay").toDouble (), 0.1);
    QCOMPARE (target (res, "Configuration/TxWatchdog").toInt (), 6);
    QCOMPARE (target (res, "Configuration/TuneWatchdog").toBool (), true);
    QCOMPARE (target (res, "Configuration/TuneWatchdogTime").toInt (), 30);
    QCOMPARE (target (res, "Configuration/clear_DXcall").toBool (), true);
    QCOMPARE (target (res, "Configuration/clear_DXgrid").toBool (), true);
    QCOMPARE (target (res, "Common/disableWritingOfAllTxt").toBool (), false);
    QCOMPARE (target (res, "Common/HideEU").toString (), QString {"true"});
    QCOMPARE (target (res, "Common/NDepth").toInt (), 2 | 16 | 64);     // bit AP/medie di NBMODES conservati
    QCOMPARE (target (res, "Common/FT8Sensitivity").toInt (), 2);        // JTDX 0..2 -> NBMODES 1..3
    QCOMPARE (target (res, "Common/NFT8Cycles").toInt (), 3);            // NFT8Passes (2.2.160)
    QCOMPARE (target (res, "Common/SaveNone").toBool (), false);
    QCOMPARE (target (res, "Common/SaveDecoded").toBool (), true);
    QCOMPARE (target (res, "Common/SaveAll").toBool (), false);
    QCOMPARE (target (res, "Common/HoldTxFreq").toString (), QString {"true"});
    QCOMPARE (target (res, "Common/AutoSeq").toString (), QString {"true"});
    QCOMPARE (target (res, "Common/RR73").toString (), QString {"true"});
    QCOMPARE (target (res, "Common/RxFreq").toInt (), 1500);
    QCOMPARE (target (res, "MainWindow/TxFirst").toString (), QString {"true"});
    QCOMPARE (target (res, "WSPR Band Hopping/GrayLineDuration").toInt (), 60);
    QCOMPARE (target (res, "WideGraph/PlotZero").toString (), QString {"7"});
    QCOMPARE (target (res, "Configuration/QuickCall").toString (), QString {"false"});   // 2.2.160: in [Common]
    QCOMPARE (target (res, "Common/bh_20m").toString (), QString {"true"});
    QCOMPARE (target (res, "Common/QRG1").toInt (), 3567);
    QCOMPARE (target (res, "Common/tx1State").toBool (), false);   // Skip Tx1 acceso = Tx1 spento
    QVERIFY (!target (res, "Common/SkipTx1").isValid ());
  }

  void outOfRangeAndUnknownSkipped ()
  {
    auto const r = readSample ();
    auto const res = jtdxFull::convert (r.vals, r.all);
    QVERIFY (!target (res, "Common/Mode").isValid ());          // T10: NBMODES non ce l'ha
    QVERIFY (!target (res, "Common/TxFreq").isValid ());        // 9999 Hz fuori intervallo
    QVERIFY (res.skipped.join ('|').contains ("Common/Mode: T10"));
    QVERIFY (res.skipped.join ('|').contains ("Common/NFT8Cycles: 5"));   // contest 3.0: 5 cicli, NBMODES 1..3
  }

  void listsUnavailableAndNever ()
  {
    auto const r = readSample ();
    auto const res = jtdxFull::convert (r.vals, r.all);
    QVERIFY (res.unavailable.contains ("Configuration/nPreampass"));
    QVERIFY (res.unavailable.contains ("Configuration/Aggressive"));     // scale diverse: non equivalente
    QVERIFY (res.unavailable.contains ("Common/SeqAnswerCQCount"));
    QVERIFY (!res.unavailable.contains ("Configuration/MyCall"));         // percorso interattivo
    QVERIFY (!res.unavailable.contains ("Configuration/colorCQ"));        // scheda Notifications
    QVERIFY (res.never.contains ("Configuration/EQSLPasswd"));
    QVERIFY (res.never.contains ("Configuration/Macros"));
    QVERIFY (res.never.contains ("WideGraph/geometry"));
    QVERIFY (res.never.contains ("MainWindow/MRUdir"));
    QVERIFY (res.never.contains ("WideGraph/PlotWidth"));
  }

  void pendingAppliedOnceAtStart ()
  {
    auto const pending = dir_.filePath ("pending/" + importPending::fileName ());
    QDir {}.mkpath (dir_.filePath ("pending"));
    QVERIFY (importPending::add (pending, {{"Common/RR73", true}, {"Configuration/TxDelay", 0.1}}));
    QVERIFY (importPending::add (pending, {{"WideGraph/PlotZero", 7}}));   // si aggiunge, non sostituisce il file
    QSettings target {dir_.filePath ("NBMODES.ini"), QSettings::IniFormat};
    target.setValue ("Common/RR73", false);
    target.setValue ("Common/Other", 5);
    auto const done = importPending::apply (&target, pending, "prova");
    QCOMPARE (done.size (), 3);
    QCOMPARE (target.value ("Common/RR73").toBool (), true);
    QCOMPARE (target.value ("Configuration/TxDelay").toDouble (), 0.1);
    QCOMPARE (target.value ("WideGraph/PlotZero").toInt (), 7);
    QCOMPARE (target.value ("Common/Other").toInt (), 5);
    QVERIFY (!QFile::exists (pending));
    QVERIFY (QFile::exists (pending + ".applicato-prova"));
    QVERIFY (importPending::apply (&target, pending).isEmpty ());     // mai due volte
  }
};

QTEST_GUILESS_MAIN (TestNbmJtdxFullImport)
#include "test_nbm_jtdx_full_import.moc"
