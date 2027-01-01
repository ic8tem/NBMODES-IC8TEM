// IC8TEM-Claude (10/12, voce 123): import completo delle impostazioni MSHV (tabella, conversioni, F Tol MSK144,
// chiavi senza equivalente). ms_settings finto, scritto qui: nessun dato personale.
#include <QtTest>
#include <QTemporaryDir>
#include "widgets/NbmMshvImport.hpp"
#include "widgets/NbmMshvFullImport.hpp"

using namespace nbm;

class TestNbmMshvFullImport : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;

  QMap<QString, QString> read (QByteArray const& text)
  {
    auto const p = dir_.filePath ("ms_settings");
    QFile f {p};
    f.open (QIODevice::WriteOnly | QIODevice::Truncate);
    f.write (text);
    f.close ();
    QMap<QString, QString> v;
    MshvSettings::readFile (p, v);
    return v;
  }

  static QVariant target (mshvFull::Result const& r, QString const& nbmKey)
  {
    for (auto const& c : r.changes) if (c.nbm.contains (nbmKey)) return c.nbm.value (nbmKey);
    return {};
  }

  static bool skippedKey (mshvFull::Result const& r, QString const& key)
  {
    for (auto const& s : r.skipped) if (s.startsWith (key + ":")) return true;
    return false;
  }

private slots:
  void modeIndexAndSubmode ()
  {
    QCOMPARE (mshvFull::modeNames ().size (), 19);
    QCOMPARE (mshvFull::bandNames ().size (), 33);
    auto r = mshvFull::convert (read ("[ms_settings]\nmod_identifaer=11\n"));
    QCOMPARE (target (r, "Common/Mode").toString (), QString {"FT8"});
    r = mshvFull::convert (read ("mod_identifaer=8\n"));   // JT65B
    QCOMPARE (target (r, "Common/Mode").toString (), QString {"JT65"});
    QCOMPARE (target (r, "SubMode_JT65").toInt (), 1);
    r = mshvFull::convert (read ("mod_identifaer=16\n"));  // Q65C
    QCOMPARE (target (r, "SubMode_Q65").toInt (), 2);
    r = mshvFull::convert (read ("mod_identifaer=2\n"));   // FSK441 -> MSK144 + pillola
    QCOMPARE (target (r, "Common/Mode").toString (), QString {"MSK144"});
    QCOMPARE (r.changes.first ().mshvText, QString {"FSK441 -> MSK144 (MS)"});   // voce 645, revisione: era «(MS pill)» in ogni lingua
    r = mshvFull::convert (read ("mod_identifaer=10\n"));  // PI4: NBMODES non lo ha
    QVERIFY (!target (r, "Common/Mode").isValid ());
    QVERIFY (r.skipped.contains ("mod_identifaer: PI4 (NBMODES does not have this mode)"));   // voce 645
  }

  void depthKeepsOtherBits ()
  {
    // FT8 in uso, profondita' 2; NBMODES aveva 3 + bit AP (64): resta il 64
    auto const r = mshvFull::convert (read ("mod_identifaer=11\ndef_dec_depth=MSK144=3#FT8=2#JT65A=1\n"), {{"Common/NDepth", 3 | 64}});
    QCOMPARE (target (r, "Common/NDepth").toInt (), 2 | 64);
  }

  void averagingBitsForJt65 ()
  {
    auto const r = mshvFull::convert (read ("mod_identifaer=7\ndef_dec_depth=JT65A=3\ndef_avg_decode=JT65A=1\n"
                                            "def_auto_clr_avg_afdec=1\n"), {{"Common/NDepth", 1}});
    QCOMPARE (target (r, "Common/NDepth").toInt (), 3 | 16 | 128);
    for (auto const& c : r.changes)
      {
        QVERIFY (!c.nbm.contains ("NDepthAvg"));
        QVERIFY (!c.nbm.contains ("NDepthClearAvg"));
      }
    QCOMPARE (target (r, "Common/AutoClearAvg").toBool (), true);
  }

  void ftolMsk144NeverNarrower ()
  {
    auto const r = mshvFull::convert (read ("getdftol_all=MSK144=100#FT8=200#JT65A=5000#Q65A=100\n"));
    QVERIFY (!target (r, "Ftol_MSK144").isValid ());
    QVERIFY (r.skipped.contains ("getdftol_all: MSK144=100 (NBMODES always starts MSK144 from 500 Hz)"));   // voce 645: testo da tradurre
    QCOMPARE (target (r, "Ftol_SF").toInt (), 200);
    QCOMPARE (target (r, "Ftol_Q65").toInt (), 100);
    QVERIFY (!target (r, "Ftol_JT65").isValid ());   // 5000 fuori intervallo
  }

  void periodsAndShortMessages ()
  {
    auto const r = mshvFull::convert (read ("default_period_time_all=MSK144=15#FT8=15#Q65A=60\n"
                                            "def_sh_op_all=MSK144=1#Q65A=0#JT65A=1\n"));
    QCOMPARE (target (r, "TRPeriod_MSK144").toInt (), 15);
    QCOMPARE (target (r, "TRPeriod_MSK144_2m").toInt (), 15);
    QCOMPARE (target (r, "TRPeriod_MSK144_6m").toInt (), 15);
    QCOMPARE (target (r, "TRPeriod_Q65").toInt (), 60);
    QCOMPARE (target (r, "ShMsgs_MSK144").toBool (), true);
    QCOMPARE (target (r, "ShMsgs_Q65").toBool (), false);
  }

  void stationAndOperating ()
  {
    auto const r = mshvFull::convert (read ("start_qso_from_tx2_or_tx1=1\ntx_watchdog_parms=1#15#10\nvd_rx_tx_freq=1200#1300\n"
                                            "static_tx_parms=1#1500\ndefault_mon_startup=1\ndef_app_fonts=Arial#9#Courier New#13\n"
                                            "def_thr_lev=1#1#1#1#1#1#1#1#1#1#1#4#1\ndef_vdisp_start_freq=100\n"));
    QCOMPARE (target (r, "Common/tx1State").toBool (), false);
    QCOMPARE (target (r, "Configuration/TxWatchdog").toInt (), 15);
    QCOMPARE (target (r, "Common/RxFreq").toInt (), 1200);
    QCOMPARE (target (r, "Common/HoldTxFreq").toBool (), true);
    QCOMPARE (target (r, "Configuration/MonitorOFF").toBool (), false);
    QCOMPARE (target (r, "Configuration/Font").toString (), QString {"Arial,9"});
    QCOMPARE (target (r, "Configuration/DecodedTextFont").toString (), QString {"Courier New,13"});
    QCOMPARE (target (r, "Common/FT8threads").toInt (), 4);
    QCOMPARE (target (r, "WideGraph/StartFreq").toInt (), 100);
    // static_tx_parms (dopo vd_rx_tx_freq) fissa la Tx
    QVariant tx;
    for (auto const& c : r.changes) if (c.nbm.contains ("Common/TxFreq")) tx = c.nbm.value ("Common/TxFreq");
    QCOMPARE (tx.toInt (), 1500);
  }

  void watchdogByCountIsUnavailable ()
  {
    auto const r = mshvFull::convert (read ("tx_watchdog_parms=2#20#6\n"));
    QVERIFY (!target (r, "Configuration/TxWatchdog").isValid ());
    QCOMPARE (r.unavailable.size (), 1);
    QCOMPARE (r.unavailable[0], QString {"tx_watchdog_parms = 2#20#6"});   // voce 645, revisione: niente inglese
  }

  void networkAndLog ()
  {
    auto r = mshvFull::convert (read ("tcp_server=cluster.example.org\ntcp_port=7300\nms_pwrswr/swr_lim=2.5\nlotw_min_date=2026-01-02\n"));
    QCOMPARE (target (r, "NBM/Cluster/Server").toString (), QString {"cluster.example.org:7300"});
    QCOMPARE (target (r, "NBM/SwrLimit").toInt (), 250);
    QCOMPARE (target (r, "NBM/LotwSince").toDate (), QDate (2026, 1, 2));
    QCOMPARE (target (r, "NBM/LotwUntilOn"), QVariant {false});   // voce 827: MSHV ha solo l'inizio
    r = mshvFull::convert (read ("tcp_server=dm4x.example.net\ntcp_port=8500\ndx_spot_telnet_val=1\n"));
    QCOMPARE (target (r, "NBM/Dm4x/Server").toString (), QString {"dm4x.example.net:8500"});
    QCOMPARE (target (r, "NBM/Dm4x/On").toBool (), true);
  }

  void readAllPrefixesPowerMeter ()
  {
    QDir {}.mkpath (dir_.filePath ("s"));
    auto put = [&] (QString const& n, QByteArray const& t) {QFile f {dir_.filePath ("s/" + n)}; f.open (QIODevice::WriteOnly); f.write (t);};
    put ("ms_settings", "[ms_settings]\nmod_identifaer=0\n");
    put ("ms_stinfonet", "tcp_port=7300\n");
    put ("ms_pwrswr", "port=4532\nswr_lim=3.0\ngeom=AAAA\n");
    QStringList paths;
    for (auto const& n : mshvFull::fileNames ()) paths << dir_.filePath ("s/" + n);
    QMap<QString, QString> v;
    mshvFull::readAll (paths, v);
    QVERIFY (!v.contains ("port"));
    QCOMPARE (v.value ("ms_pwrswr/port"), QString {"4532"});
    auto const r = mshvFull::convert (v);
    QCOMPARE (target (r, "NBM/SwrLimit").toInt (), 300);
    QVERIFY (r.never.contains ("ms_pwrswr/geom"));
  }

  void uncertainGroup ()
  {
    auto const r = mshvFull::convert (read ("def_msk_nb_zap=1#0\ndefaut_zap=1\nmulti_answer_mod=1#0\n"));
    for (auto const& c : r.changes) QCOMPARE (int (c.group), int (mshvFull::Uncertain));
    QCOMPARE (target (r, "NBM/MsNb").toBool (), true);
    QCOMPARE (target (r, "NBM/MsZap").toBool (), false);
    QVERIFY (!target (r, "NBM/MultiAnswer/On").isValid ());   // voce 933: parte sempre spenta
    QVERIFY (r.never.contains ("multi_answer_mod") && !r.unavailable.contains ("multi_answer_mod"));   // NBMODES ce l'ha
    QVERIFY (!r.unavailable.contains ("defaut_zap"));
  }

  void classification ()
  {
    auto const r = mshvFull::convert (read ("[ms_settings]\ndefault_w=1000\ndef_desk_pos_xy=1#2\nmacr_my_call=X1ABC\n"
                                            "tcp_pass=secret\ndef_cust_pall=1#2#3\nmacr_tx1=%T %M\nsigndb_all=MSK144=1\n"));
    QVERIFY (r.changes.isEmpty ());
    QCOMPARE (r.never, (QStringList {"def_desk_pos_xy", "default_w", "tcp_pass"}));
    QCOMPARE (r.unavailable, (QStringList {"def_cust_pall", "macr_tx1", "signdb_all"}));   // macr_my_call: interattiva
  }
};

QTEST_GUILESS_MAIN (TestNbmMshvFullImport)
#include "test_nbm_mshv_full_import.moc"
