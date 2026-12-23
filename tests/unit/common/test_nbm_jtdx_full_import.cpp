// IC8TEM-Claude (10/12, voce 122): import completo delle impostazioni JTDX (tabella, conversioni, intervalli)
// e valori applicati al riavvio. JTDX.ini finto, scritto qui: nessun dato personale.
#include <QtTest>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include "widgets/NbmJtdxFullImport.hpp"
#include "widgets/NbmImportPending.hpp"
#include "widgets/NbmSettingsImport.hpp"
#include "widgets/NbmCtyPrefix.hpp"
#include "widgets/NbmJtdxLineOptions.hpp"

using namespace nbm;

class TestNbmJtdxFullImport : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;

  // voce 645, revisione: importata, ma l'interruttore lo accende l'operatore
  static QString advice (jtdxFull::Result const& r, QString const& jtdxKey)
  {
    for (auto const& c : r.changes) if (c.jtdxKey == jtdxKey) return c.advice;
    return {};
  }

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
           "HideFreeMsgs=true\nHideMsgsWithOwnContinent=true\n"
           "Macros=@@ TNX 73, TU ^ 73\ncolorCQ=@Variant(\\0\\0\\0\\x43\\x1\\xff\\xff\\0\\0\\0\\0\\0\\0\\0\\0)\n"
           "FrequenciesForModes=\"@Variant(\\0\\0\\0\\x7f\\0\\0\\0!FrequencyList_v2::FrequencyItems\\0\\0\\0\\0\\0)\"\n"
           "[Common]\n"
           "Mode=T10\nNDepth=2\nFT8Sensitivity=1\nNFT8Passes=3\nSaveWav=1\nLockTxFreq=true\nAutoSequence=true\n"
           "RxFreq=1500\nTxFreq=9999\nNFT8Cycles=5\nSeqAnswerCQCount=false\n"
           "QuickCall=false\nbh_20m=true\nQRG1=3567\nSkipTx1=true\n"
           "HideFTContestMessages=true\nHideTelemetryMessages=false\nClearWCallAtLog=false\n"
           "RRR\\RR73=true\n"
           "[WSPR%20Band%20Hopping]\nGrayLineDuration=60\n"
           "[MainWindow]\nTxFirst=true\nMRUdir=C:/x\n"
           // voce 465: liste Wanted finte (fra virgolette, come le scrive JTDX)
           "WantedCallCommaList=\"N0CALL,k1abc/p\"\nWantedPrefixCommaList=\"DU7,VY0*\"\n"
           "WantedGridCommaList=\"FN31,ZZ99,jn70ab\"\nWantedCountryCommaList=\"S0,YN\"\nShowWanted=true\n";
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

  // IC8TEM-Claude (18/12, voce 491): accensione e spegnimento della radio via CAT (voce 413), stesse chiavi di JTDX
  void rigPowerImported ()
  {
    QSet<QString> wanted;
    for (auto const& k : jtdxFull::sourceKeys ()) wanted.insert (k);
    QVERIFY (wanted.contains ("Configuration/RigPower"));
    QVERIFY (wanted.contains ("Configuration/RigPower_off"));
    // dal file vero: le righe passano il filtro e arrivano alle stesse chiavi di NBMODES
    auto const out = dir_.filePath ("JTDX-power.ini.full.ini");
    QStringList all;
    QVERIFY (importPending::filterRaw (writeIni ("[Configuration]\nRigPower=true\nRigPower_off=true\nMyCall=N0CALL\n"),
                                       wanted, out, &all));
    QVariantMap vals;
    {
      QSettings s {out, QSettings::IniFormat};
      for (auto const& k : s.allKeys ()) vals[k] = s.value (k);
    }
    auto res = jtdxFull::convert (vals, all, {});
    QCOMPARE (target (res, "Configuration/RigPower").toBool (), true);
    QCOMPARE (target (res, "Configuration/RigPower_off").toBool (), true);
    QVERIFY (!res.unavailable.contains ("Configuration/RigPower"));
    QVERIFY (!res.unavailable.contains ("Configuration/RigPower_off"));
    // spente in JTDX: si spengono anche in NBMODES
    QVariantMap const off {{"Configuration/RigPower", "false"}, {"Configuration/RigPower_off", "false"}};
    res = jtdxFull::convert (off, off.keys (), {});
    QCOMPARE (target (res, "Configuration/RigPower").toBool (), false);
    QCOMPARE (target (res, "Configuration/RigPower_off").toBool (), false);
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
    // voce 461: con NFT8Passes (2.2.160-rc8 e dopo) nel file, NFT8Cycles=5 e' un resto della versione vecchia
    QVERIFY (!res.skipped.join ('|').contains ("Common/NFT8Cycles"));
    QVERIFY (res.never.contains ("Common/NFT8Cycles"));
    QVERIFY (!res.unavailable.contains ("Common/NFT8Cycles"));
    // senza NFT8Passes (JTDX fino a rc7, 159, contest 3.0) vale NFT8Cycles, con l'intervallo di NBMODES
    QVariantMap old {{"Common/NFT8Cycles", "2"}};
    QCOMPARE (target (jtdxFull::convert (old, old.keys ()), "Common/NFT8Cycles").toInt (), 2);
    old["Common/NFT8Cycles"] = "5";
    QVERIFY (jtdxFull::convert (old, old.keys ()).skipped.join ('|').contains ("Common/NFT8Cycles: 5"));   // contest 3.0: 5 cicli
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

  // IC8TEM-Claude (17/12, voce 465): filtri di JTDX con equivalente in NBMODES e liste Wanted -> elenco Ricercati
  void voce465FiltersAndWanted ()
  {
    auto const r = readSample ();
    auto const res = jtdxFull::convert (r.vals, r.all, {{"NBM/Wanted", QStringList {"IC8TEM", "N0CALL", "\"Bouvet\""}}});
    QCOMPARE (target (res, "NBM/HideFreeText").toString (), QString {"true"});
    QCOMPARE (target (res, "NBM/HideContest").toString (), QString {"true"});
    QCOMPARE (target (res, "NBM/HideTelemetry").toString (), QString {"false"});
    QCOMPARE (target (res, "NBM/Filter/HideMyContinent").toBool (), true);
    QCOMPARE (target (res, "NBM/Filter/On").toBool (), true);   // se no «nascondi il mio continente» non vale
    QCOMPARE (target (res, "NBM/WantedClearAtLog").toString (), QString {"false"});
    // l'ultima delle tre liste porta tutte le voci NUOVE (niente doppioni con l'elenco di adesso): nominativi,
    // prefissi con *, locatori a 4; al riavvio si aggiungono all'elenco di quel momento (chiave con il «+»)
    QVariant last;
    for (auto const& c : res.changes) if (c.nbm.contains ("NBM/Wanted+")) last = c.nbm.value ("NBM/Wanted+");
    QCOMPARE (last.toStringList (), (QStringList {"K1ABC/P", "DU7*", "VY0*", "FN31", "JN70"}));
    QVERIFY (!target (res, "NBM/Wanted").isValid ());                   // l'elenco intero non si sostituisce mai
    QVERIFY (res.skipped.contains ("MainWindow/WantedGridCommaList: ZZ99"));   // scartata, ma elencata
    // i paesi di JTDX sono prefissi DXCC: senza cty.dat non si convertono, e lo si dice (voce 465, domanda 2)
    QVERIFY (!res.unavailable.contains ("MainWindow/WantedCountryCommaList"));
    QVERIFY (res.skipped.contains ("MainWindow/WantedCountryCommaList: S0 (cty.dat not read)"));
    QVERIFY (res.unavailable.contains ("MainWindow/ShowWanted"));
  }

  // voce 645, revisione: la nota «accendili tu a mano» si legge nella riga, per intero e anche se il gruppo e' gia' uguale
  void adviceIsReadInTheRow ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/NbmSettingsImport.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const window = QString::fromUtf8 (f.readAll ()).simplified ();
    QVERIFY (window.contains ("it.advice = warn (advice.join (\"; \")); it.note = it.advice + QStringLiteral (\" · \") + it.note;"));
    QVERIFY (window.contains ("tr (\"same value\") + (it.advice.isEmpty () ? QString {} : QStringLiteral (\" · \") + it.advice);"));
    QVERIFY (window.contains ("if (it.same () ? !it.advice.isEmpty () : !it.importable || it.note.startsWith (QString {\"⚠\"})) c3->setForeground (orange);"));
    // le altezze seguono la finestra: prima una nota di quattro righi si vedeva tagliata al primo
    QVERIFY (window.contains ("table->verticalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);"));
  }

  // voce 645: perche' una chiave non entra si legge nella finestra dell'importazione. Erano sei testi solo in italiano: ora ogni
  // lingua ha i suoi, con gli stessi segnaposto
  void voce645ReasonsInEveryLanguage ()
  {
    QList<QByteArray> const reasons {
      "%1 (country not found in cty.dat)",
      "%1 (cty.dat not read)",
      "%1 (%2, WAE only: the Filters use the DXCC country)",
      "the Filters are off and other filters are set: switch them on yourself",
      "filter off in JTDX, entries not copied: %1",
      "the ignore list already has callsigns (%1): switch on «Hide › ignore list» yourself",
      "%1 (NBMODES does not have this mode)",                      // questi due dall'importazione di MSHV, stessa finestra
      "%1 (NBMODES always starts MSK144 from %2 Hz)"};
    QDir const dir {QStringLiteral (NBM_SOURCE_DIR "/translations")};
    auto files = dir.entryList ({"wsjtx_*.ts"}, QDir::Files);
    files.removeAll ("wsjtx_en.ts");
    QVERIFY (files.size () > 30);
    for (auto const& name : files)
      {
        QFile file {dir.filePath (name)};
        QVERIFY2 (file.open (QIODevice::ReadOnly), qPrintable (name));
        auto const all = file.readAll ();
        int const from = all.indexOf ("<name>nbm::SettingsImportDialog</name>");
        QVERIFY2 (from > 0, qPrintable (name));
        auto const context = all.mid (from, all.indexOf ("</context>", from) - from);
        for (auto const& reason : reasons)
          {
            QByteArray const where {name.toUtf8 () + ": " + reason};
            int const source = context.indexOf ("<source>" + reason + "</source>");
            QVERIFY2 (source > 0, where.constData ());
            int const begin = context.indexOf ("<translation>", source) + 13;
            QVERIFY2 (begin > source && begin < context.indexOf ("</message>", source), where.constData ());   // non «unfinished»
            auto const words = context.mid (begin, context.indexOf ("</translation>", begin) - begin);
            QVERIFY2 (!words.trimmed ().isEmpty () && (words != reason || name == "wsjtx_en_GB.ts"), where.constData ());
            for (auto const& mark : {"%1", "%2"}) QVERIFY2 (words.count (mark) == reason.count (mark), where.constData ());
          }
      }
  }

  void voce465OwnContinentOffLeavesFilters ()
  {
    QVariantMap const vals {{"Configuration/HideMsgsWithOwnContinent", "false"}};
    auto const res = jtdxFull::convert (vals, vals.keys ());
    QCOMPARE (target (res, "NBM/Filter/HideMyContinent").toBool (), false);
    QVERIFY (!target (res, "NBM/Filter/On").isValid ());   // spenta: i Filtri di NBMODES non si toccano
  }

  // revisione 465: con i Filtri spenti ma un filtro DXCC gia' preparato, accenderli a vuoto lo riaccenderebbe
  void voce465OwnContinentKeepsOtherFiltersOff ()
  {
    QVariantMap const vals {{"Configuration/HideMsgsWithOwnContinent", "true"}};
    auto const res = jtdxFull::convert (vals, vals.keys (), {{"NBM/Filter/On", "false"}, {"NBM/Filter/DxccNo", "OH, SP"}});
    QCOMPARE (target (res, "NBM/Filter/HideMyContinent").toBool (), true);
    QVERIFY (!target (res, "NBM/Filter/On").isValid ());
    QVERIFY (res.skipped.isEmpty ());   // voce 645, revisione: la scelta e' importata, resta da accendere l'interruttore
    QCOMPARE (advice (res, "Configuration/HideMsgsWithOwnContinent"), QString {"the Filters are off and other filters are set: switch them on yourself"});
    auto const res2 = jtdxFull::convert (vals, vals.keys (), {{"NBM/Filter/On", "false"}, {"NBM/Filter/OnlyNew", "false"},
                                                              {"NBM/Filter/Continents", QStringList {}}});
    QCOMPARE (target (res2, "NBM/Filter/On").toBool (), true);       // niente altro impostato: si accendono
  }

  // voce 688: un elenco di 100 chiavi non fa piu' un fumetto piu' alto dello schermo; quelli corti restano interi
  void longListsAreCutInTheTooltip ()
  {
    QStringList keys;
    for (int i = 1; i <= 30; ++i) keys << QString {"Configuration/k%1"}.arg (i);
    QCOMPARE (nbm::shortDetail (keys.join ('\n')), keys.join ('\n'));
    QCOMPARE (nbm::shortDetail ({}), QString {});
    for (int i = 31; i <= 100; ++i) keys << QString {"Configuration/k%1"}.arg (i);
    auto const cut = nbm::shortDetail (keys.join ('\n')).split ('\n');
    QCOMPARE (cut.size (), 31);
    QCOMPARE (cut[29], QString {"Configuration/k30"});
    QCOMPARE (cut[30], QString {"… (+70)"});
  }

  // IC8TEM-Claude (22/12, voce 597, IC8TEM: «avvisi sonori mai»): gli avvisi sonori di JTDX non si portano piu'. Dalla
  // voce 465 accendevano le caselle della linguetta «Avvisi sonori», che non faceva suonare niente e ora non c'e' piu'
  void alertSoundsOfJtdxStayOut ()
  {
    QStringList const keys {
      "Configuration/BeepOnMyCall", "Configuration/BeepOnFirstMsg", "Configuration/BeepOnNewDXCC",   // voce 688
      "Configuration/AlertOnMyCall", "Configuration/AlertOnDXCall", "Configuration/AlertOnNewDXCC",
      "Configuration/AlertOnNewDXCCOB", "Configuration/AlertOnNewGrid", "Configuration/AlertOnNewGridOB",
      "Configuration/AlertOnNewCQZ", "Configuration/AlertOnNewCQZOB", "Configuration/AlertOnNewITUZ",
      "Configuration/AlertOnNewITUZOB", "Configuration/AlertOnNewPx", "Configuration/AlertOnNewPxOB"};
    QVariantMap on;
    for (auto const& k : keys) on[k] = "true";
    for (auto const& current : QList<QVariantMap> {
             {}, {{"Configuration/alert_Enabled", "false"}, {"Configuration/alert_CQ", "true"}}})
      {
        auto const res = jtdxFull::convert (on, keys, current);
        QVERIFY (res.changes.isEmpty ());   // nessuna casella accesa, e nemmeno l'interruttore generale
        QVERIFY (res.skipped.isEmpty ());   // nessun consiglio di accendere a mano una linguetta che non c'e'
        for (auto const& k : keys)
          {
            QVERIFY2 (res.never.contains (k), qPrintable (k));          // di proposito, come le password
            QVERIFY2 (!res.unavailable.contains (k), qPrintable (k));   // non «manca ancora»: non arrivera'
          }
      }
    // e la finestra di importazione le elenca nel fumetto dell'ultima riga, coi nomi soltanto
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/NbmSettingsImport.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const window = QString::fromUtf8 (f.readAll ());
    QVERIFY (window.contains ("never = res.never;"));
    QVERIFY (window.contains ("it.detail = never.join ('\\n');"));
    // nessun'altra chiave di JTDX accende gli avvisi sonori di NBMODES
    for (auto const& m : jtdxFull::table ())
      QVERIFY2 (!QString::fromLatin1 (m.nbm).contains ("alert_"), m.jtdx);
  }

  // voce 465: il locatore di JTDX si importa a 4, 6 e 8 caratteri (JN70CN83), non a 5, 7 o 9
  void voce465GridLengths ()
  {
    for (auto const* g : {"JN70", "JN70CN", "JN70CN83", "jn70cn83", "RR99XX99"})
      QVERIFY2 (nbm::importGridOk (QString::fromLatin1 (g)), g);
    for (auto const* g : {"", "JN7", "JN70C", "JN70CN8", "JN70CN83A", "JN70CN83AB", "SN70", "JN70YN", "JN70CNA3", "JN70 CN"})
      QVERIFY2 (!nbm::importGridOk (QString::fromLatin1 (g)), g);
  }

  void voce465WantedEntries ()
  {
    QCOMPARE (jtdxFull::wantedEntries (QStringList {"dl1abc", " ", "DL1ABC"}, 'C', {}), QStringList {"DL1ABC"});
    QCOMPARE (jtdxFull::wantedEntries ("3Y,FT5*", 'P', {"3y*"}), (QStringList {"3y*", "FT5*"}));
    QCOMPARE (jtdxFull::wantedEntries ("IO91,S0,AA0,io91xx,RR99", 'G', {}), (QStringList {"IO91", "RR99"}));
    QVERIFY (jtdxFull::wantedEntries ("", 'C', {}).isEmpty ());
    QStringList dropped;
    jtdxFull::wantedEntries ("N0CALL,THIS IS TEXT", 'C', {}, &dropped);
    QCOMPARE (dropped, QStringList {"THIS IS TEXT"});
  }

  // revisione 465: le voci Ricercati in attesa si AGGIUNGONO all'elenco del riavvio (che puo' essere cambiato
  // dopo l'importazione), senza doppioni; una chiave senza «+» sostituisce come sempre
  void voce465PendingAppendsWanted ()
  {
    QDir {}.mkpath (dir_.filePath ("pend465"));
    auto const pending = dir_.filePath ("pend465/" + importPending::fileName ());
    QVERIFY (importPending::add (pending, {{"NBM/Wanted+", QStringList {"K1ABC", "DU7*"}}, {"NBM/HideContest", true}}));
    QSettings target {dir_.filePath ("NBMODES-465.ini"), QSettings::IniFormat};
    target.setValue ("NBM/Wanted", QStringList {"\"Bouvet\"", "k1abc"});
    auto const done = importPending::apply (&target, pending, "prova465");
    QVERIFY (done.contains ("NBM/Wanted"));
    QCOMPARE (target.value ("NBM/Wanted").toStringList (), (QStringList {"\"Bouvet\"", "k1abc", "DU7*"}));
    QVERIFY (!target.contains ("NBM/Wanted+"));
    QCOMPARE (target.value ("NBM/HideContest").toBool (), true);
  }

  // ---- voce 465, risposte di IC8TEM (17/12) ----

  // cty.dat FINTO, nella forma vera: righe del paese a colonna 0, alias rientrati fino al «;»
  static QString fakeCty ()
  {
    return "Italy:                    15:  28:  EU:   42.82:   -12.58:    -1.0:  I:\n"
           "    4U,I,=II0PN/MM(40),=IT9AAK/0;\n"
           "African Italy:            33:  37:  AF:   35.67:   -12.67:    -1.0:  *IG9:\n"
           "    IG9,IH9,=IO9Y;\n"
           "Sardinia:                 15:  28:  EU:   40.15:    -9.27:    -1.0:  IS:\n"
           "    IM0,IS0,IW0U,=II0C;\n"
           "Sicily:                   15:  28:  EU:   37.50:   -14.00:    -1.0:  *IT9:\n"
           "    IB9,IT9,IW9,=II9HQ;\n"
           "Ogasawara:                27:  45:  AS:   27.05:  -142.20:    -9.0:  JD/o:\n"
           "    JD1,=8N1OGA;\n"
           "Minami Torishima:         27:  90:  OC:   24.28:  -153.97:   -10.0:  JD/m:\n"
           "    =JD1BMM,=JD1/JD1YAB;\n"
           "Mongolia:                 23:  32:  AS:   46.77:  -102.17:    -7.0:  JT:\n"
           "    JT,JU,\n"
           "    JT2[33],JU2(23)[33];\n";
  }

  static QString nameOf (cty::Table const& t, char const* prefix)
  {
    int const i = cty::find (t, QString::fromLatin1 (prefix));
    return i < 0 ? QString {} : t.entities[i].name;
  }

  void voce465CtyFake ()
  {
    auto const t = cty::parse (fakeCty ());
    QCOMPARE (t.entities.size (), 7);
    QVERIFY (t.entities[3].wae);                          // *IT9: solo WAE
    QCOMPARE (t.entities[3].primary, QString {"IT9"});
    QCOMPARE (nameOf (t, "IS0"), QString {"Sardinia"});   // alias (il principale e' «IS»)
    QCOMPARE (nameOf (t, "IT9"), QString {"Sicily"});     // WAE, non «Italy»
    QCOMPARE (nameOf (t, "it9"), QString {"Sicily"});
    QCOMPARE (nameOf (t, "*IT9"), QString {"Sicily"});   // voce 461: come le scrive il filtro paesi di JTDX
    QCOMPARE (nameOf (t, "I8"), QString {"Italy"});       // prefisso alias piu' lungo: «I»
    QCOMPARE (nameOf (t, "IH9"), QString {"African Italy"});
    QCOMPARE (nameOf (t, "JD1/O"), QString {"Ogasawara"});          // forma di JTDX di «JD/o»
    QCOMPARE (nameOf (t, "JD1/M"), QString {"Minami Torishima"});
    QCOMPARE (nameOf (t, "JT2"), QString {"Mongolia"});              // «JT2[33]»: zone tolte
    QCOMPARE (nameOf (t, "JU2"), QString {"Mongolia"});
    QCOMPARE (nameOf (t, "II9HQ"), QString {"Italy"});                // «=II9HQ» e' un nominativo, non un prefisso
    QVERIFY (nameOf (t, "8N1").isEmpty ());
    QVERIFY (nameOf (t, "JD1/X").isEmpty ());                        // «/» sconosciuto: scartato, non indovinato
    QVERIFY (nameOf (t, "ZZ").isEmpty ());
    QVERIFY (nameOf (t, "").isEmpty ());
    QVERIFY (cty::find (cty::Table {}, "I") < 0);
  }

  // il cty.dat VERO che va nell'installatore, con la lista Wanted dei paesi di un JTDX.ini reale (prefissi pubblici)
  void voce465CtyReal ()
  {
    QFile file {QFINDTESTDATA ("../../../cty.dat")};
    QVERIFY (file.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const t = cty::parse (QString::fromLatin1 (file.readAll ()));
    QVERIFY (t.entities.size () > 340);
    QCOMPARE (nameOf (t, "S0"), QString {"Western Sahara"});
    QCOMPARE (nameOf (t, "YN"), QString {"Nicaragua"});
    QCOMPARE (nameOf (t, "R1FJ"), QString {"Franz Josef Land"});
    QCOMPARE (nameOf (t, "JW"), QString {"Svalbard"});
    QCOMPARE (nameOf (t, "JD1/O"), QString {"Ogasawara"});
    QCOMPARE (nameOf (t, "JD1/M"), QString {"Minami Torishima"});
    QCOMPARE (nameOf (t, "IS0"), QString {"Sardinia"});
    QCOMPARE (nameOf (t, "IT9"), QString {"Sicily"});
    QCOMPARE (nameOf (t, "I8"), QString {"Italy"});
    QCOMPARE (nameOf (t, "IG9"), QString {"African Italy"});
    QCOMPARE (nameOf (t, "GM/S"), QString {"Shetland Islands"});
    QStringList dropped;
    auto const list = jtdxFull::countryEntries ("S0,YN,TI,C6,H4,8R,ZB,YJ,R1FJ,JW,JD1/O,JD1/M,IS0,IT9,Q9Q", &t, true, {}, &dropped);
    QCOMPARE (list.size (), 14);
    QVERIFY (list.contains ("\"Sicily\"") && list.contains ("\"Sardinia\"") && list.contains ("\"Ogasawara\""));
    QCOMPARE (dropped, QStringList {"Q9Q (country not found in cty.dat)"});
    // per «DXCC no» le entita' solo WAE non servono (i Filtri guardano il paese DXCC): scartate col perche'
    dropped.clear ();
    QCOMPARE (jtdxFull::countryEntries ("IS0,IT9,JD1/O", &t, false, {}, &dropped), (QStringList {"IS", "JD/O"}));
    QCOMPARE (dropped, QStringList {"IT9 (Sicily, WAE only: the Filters use the DXCC country)"});
    for (auto const& e : list) QVERIFY2 (e.startsWith ('"') && e.endsWith ('"') && e.size () > 2, qPrintable (e));
  }

  void voce465WantedCountries ()
  {
    auto const t = cty::parse (fakeCty ());
    QVariantMap const vals {{"MainWindow/WantedCountryCommaList", "IS0,IT9,I,JD1/O,XX9"},
                            {"MainWindow/WantedCallCommaList", "N0CALL"}};
    auto const res = jtdxFull::convert (vals, vals.keys (), {{"NBM/Wanted", QStringList {"\"sicily\""}}}, &t);
    QVariant last;
    for (auto const& c : res.changes) if (c.nbm.contains ("NBM/Wanted+")) last = c.nbm.value ("NBM/Wanted+");
    // «"sicily"» c'era gia' (niente doppione); il nominativo resta; ogni prefisso col suo nome
    QCOMPARE (last.toStringList (), (QStringList {"N0CALL", "\"Sardinia\"", "\"Italy\"", "\"Ogasawara\""}));
    QVERIFY (res.skipped.contains ("MainWindow/WantedCountryCommaList: XX9 (country not found in cty.dat)"));
    QVERIFY (!res.unavailable.contains ("MainWindow/WantedCountryCommaList"));
  }

  void voce465CallsignFilter ()
  {
    QVariantMap vals {{"Configuration/EnableCallsignFilter", "true"},
                      {"Configuration/CallsignFilterList", "N0AAA,n0bbb/p,N0CCC,THIS IS TEXT"}};
    // elenco ignorati vuoto: i nominativi e «Nascondi › elenco ignorati»
    auto res = jtdxFull::convert (vals, vals.keys ());
    QCOMPARE (target (res, "NBM/IgnoreList+").toStringList (), (QStringList {"N0AAA", "N0BBB/P", "N0CCC"}));
    QCOMPARE (target (res, "Common/HideIgnored").toBool (), true);
    // gia' nascosto, con N0CCC gia' nell'elenco: niente doppione
    res = jtdxFull::convert (vals, vals.keys (), {{"NBM/IgnoreList", QStringList {"N0CCC"}}, {"Common/HideIgnored", "true"}});
    QCOMPARE (target (res, "NBM/IgnoreList+").toStringList (), (QStringList {"N0AAA", "N0BBB/P"}));
    // voce 461: Nascondi gia' acceso e Filtri spenti: il filtro nominativi non tocca i Filtri e non avvisa
    QVERIFY (!target (res, "NBM/Filter/On").isValid ());
    for (auto const& c : res.changes) QVERIFY2 (!c.advice.contains ("the Filters are off"), qPrintable (c.jtdxKey));
    QVERIFY (res.skipped.contains ("Configuration/CallsignFilterList: THIS IS TEXT"));
    QVERIFY (!res.unavailable.contains ("Configuration/EnableCallsignFilter"));
    // filtro spento in JTDX: niente in NBMODES (nasconderebbe subito), detto nell'elenco
    // elenco ignorati gia' in uso: i nominativi si aggiungono, ma «Nascondi › elenco ignorati» lo accende l'operatore
    res = jtdxFull::convert (vals, vals.keys (), {{"NBM/IgnoreList", QStringList {"N0ZZZ"}}});
    QCOMPARE (target (res, "NBM/IgnoreList+").toStringList (), (QStringList {"N0AAA", "N0BBB/P", "N0CCC"}));
    QVERIFY (!target (res, "Common/HideIgnored").isValid ());
    // i nominativi sono copiati: l'avviso sta con loro, non fra i valori «non importati»
    QCOMPARE (advice (res, "Configuration/CallsignFilterList"), QString {"the ignore list already has callsigns (1): switch on «Hide › ignore list» yourself"});
    QCOMPARE (res.skipped, QStringList {"Configuration/CallsignFilterList: THIS IS TEXT"});
    res = jtdxFull::convert (vals, vals.keys (), {{"NBM/IgnoreList", QStringList {"N0ZZZ"}}, {"Common/HideIgnored", "true"}});
    QVERIFY (advice (res, "Configuration/CallsignFilterList").isEmpty ());
    vals["Configuration/EnableCallsignFilter"] = "false";
    res = jtdxFull::convert (vals, vals.keys ());
    QVERIFY (!target (res, "NBM/IgnoreList+").isValid ());
    QVERIFY (!target (res, "Common/HideIgnored").isValid ());
    QVERIFY (res.skipped.contains ("Configuration/CallsignFilterList: filter off in JTDX, entries not copied: 4"));
    // lista vuota: niente e nessuna riga
    vals = {{"Configuration/EnableCallsignFilter", "true"}, {"Configuration/CallsignFilterList", ""}};
    res = jtdxFull::convert (vals, vals.keys ());
    QVERIFY (res.changes.isEmpty () && res.skipped.isEmpty ());
  }

  void voce465CountryFilter ()
  {
    auto const t = cty::parse (fakeCty ());
    QVariantMap vals {{"Configuration/EnableCountryFilter", "true"}, {"Configuration/CountryFilterList", "IS0,JD1/O,I"}};
    auto res = jtdxFull::convert (vals, vals.keys (), {{"NBM/Filter/DxccNo", "I, OH"}}, &t);
    QCOMPARE (target (res, "NBM/Filter/DxccNo+").toStringList (), (QStringList {"IS", "JD/O"}));   // «I» c'era gia'
    QVERIFY (!target (res, "NBM/Filter/On").isValid ());   // DxccNo gia' impostato = altri filtri: non li riaccende
    QCOMPARE (advice (res, "Configuration/CountryFilterList"), QString {"the Filters are off and other filters are set: switch them on yourself"});
    QVERIFY (res.skipped.isEmpty ());   // i paesi sono copiati
    res = jtdxFull::convert (vals, vals.keys (), {}, &t);
    QCOMPARE (target (res, "NBM/Filter/On").toBool (), true);
    res = jtdxFull::convert (vals, vals.keys (), {{"NBM/Filter/On", "true"}}, &t);
    QVERIFY (!target (res, "NBM/Filter/On").isValid ());
    QVERIFY (res.skipped.isEmpty ());
  }

  void voce465LineOptions ()
  {
    QVariantMap const vals {{"Configuration/HideTxMessages", "true"}, {"Configuration/countryPrefix", "true"},
                            {"Configuration/stateName", "false"}};
    auto const res = jtdxFull::convert (vals, vals.keys ());
    QCOMPARE (target (res, "NBM/HidePartialTx").toString (), QString {"true"});
    QCOMPARE (target (res, "NBM/PrefixBesideCountry").toString (), QString {"true"});
    QCOMPARE (target (res, "Configuration/MapGridEntity").toString (), QString {"false"});
    QVERIFY (res.unavailable.isEmpty ());
    // la decisione della riga TX: solo entro 2 s, ultima riga, stessa frequenza, mai nel Fox
    QVERIFY (replacePreviousTx (true, 1500, true, true, false));
    QVERIFY (!replacePreviousTx (false, 1500, true, true, false));   // opzione spenta
    QVERIFY (!replacePreviousTx (true, 2000, true, true, false));    // 2 s pieni: resta
    QVERIFY (!replacePreviousTx (true, 500, false, true, false));    // dopo e' arrivata una decodifica
    QVERIFY (!replacePreviousTx (true, 5, true, false, false));      // Multi Answer: righe insieme su frequenze diverse
    QVERIFY (!replacePreviousTx (true, 5, true, true, true));        // Fox
    QVERIFY (!replacePreviousTx (true, -1, true, true, false));      // orologio tornato indietro
    QCOMPARE (countryText ("Sicily", "IT9", true), QString {"IT9 Sicily"});
    QCOMPARE (countryText ("Sicily", "IT9", false), QString {"Sicily"});
    QCOMPARE (countryText ("JW", "JW", true), QString {"JW"});
    QCOMPARE (countryText ("Italy", "", true), QString {"Italy"});
    // «USA e Canada» (IC8TEM): la provincia canadese dal nominativo
    QCOMPARE (canadaProvince ("VE3ABC"), QString {"ON"});
    QCOMPARE (canadaProvince ("va7xyz"), QString {"BC"});
    QCOMPARE (canadaProvince ("VE2/K1ABC"), QString {"QC"});
    QCOMPARE (canadaProvince ("K1ABC/VE9"), QString {"NB"});
    QCOMPARE (canadaProvince ("<VE1AB>"), QString {"NS"});
    QCOMPARE (canadaProvince ("VO1AA"), QString {"NL"});
    QCOMPARE (canadaProvince ("VO2AA"), QString {"NL"});
    QCOMPARE (canadaProvince ("VY0ERC"), QString {"NU"});
    QCOMPARE (canadaProvince ("VY1EI"), QString {"YT"});
    QCOMPARE (canadaProvince ("VY2TT"), QString {"PE"});
    QCOMPARE (canadaProvince ("VE8EV"), QString {"NT"});
    QCOMPARE (canadaProvince ("CG3AA"), QString {"ON"});
    QCOMPARE (canadaProvince ("XM6ABC"), QString {"AB"});
    QVERIFY (canadaProvince ("VE0XX").isEmpty ());   // in mare
    QVERIFY (canadaProvince ("VY9GV").isEmpty ());
    QVERIFY (canadaProvince ("K1ABC").isEmpty ());
    QVERIFY (canadaProvince ("VK3ABC").isEmpty ());
    QVERIFY (canadaProvince ("").isEmpty ());
  }

  // al riavvio: i nominativi vanno nel file ignore.list accanto ai valori in attesa (senza doppioni, anche /P), DXCC no
  // si allunga come testo con le virgole
  void voce465PendingIgnoreAndDxccNo ()
  {
    QDir {}.mkpath (dir_.filePath ("pend465b"));
    auto const pending = dir_.filePath ("pend465b/" + importPending::fileName ());
    auto const ignore = dir_.filePath ("pend465b/ignore.list");
    {
      QFile f {ignore};
      QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Text));
      f.write ("N0AAA,\nN0BBB,");   // senza a capo in fondo
    }
    QVERIFY (importPending::add (pending, {{"NBM/IgnoreList+", QStringList {"n0bbb", "N0CCC", "N0DDD/P", "BAD,X"}},
                                           {"NBM/Filter/DxccNo+", QStringList {"IS", "OH"}},
                                           {"Common/HideIgnored", true}}));
    QSettings target {dir_.filePath ("NBMODES-465b.ini"), QSettings::IniFormat};
    target.setValue ("NBM/Filter/DxccNo", "Italy, OH");
    auto const done = importPending::apply (&target, pending, "prova465b");
    QVERIFY (done.contains ("ignore.list"));
    QVERIFY (!target.contains ("NBM/IgnoreList+") && !target.contains ("NBM/IgnoreList"));
    QFile f {ignore};
    QVERIFY (f.open (QIODevice::ReadOnly | QIODevice::Text));
    QCOMPARE (QString::fromUtf8 (f.readAll ()), QString {"N0AAA,\nN0BBB,\nN0CCC,\nN0DDD/P,\n"});
    QCOMPARE (target.value ("NBM/Filter/DxccNo").toString (), QString {"Italy, OH, IS"});
    QCOMPARE (target.value ("Common/HideIgnored").toBool (), true);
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
