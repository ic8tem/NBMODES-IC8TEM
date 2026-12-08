// IC8TEM-Claude (7/12, voce 28 «V1 impostazioni che non perdono le chiavi che non conoscono»):
//  1. il file .ini di NBMODES passa da QSettings (Configuration e MainWindow scrivono chiave per chiave): una chiave
//     sconosciuta (di WSJT-X piu' nuovo, di un'altra variante o scritta a mano) resta dopo una scrittura NBM;
//  2. la copia di JTDX.ini per «JTDX in parallelo» tiene ogni riga sconosciuta e toglie solo CAT/PTT/UDP/PSKReporter.
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include <QFile>
#include "widgets/NbmJtdxConfig.hpp"
#include "widgets/NbmMshvConfig.hpp"

class TestNbmSettingsKeepKeys : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void qsettings_keeps_unknown_keys ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const path = dir.filePath ("NBMODES.ini");
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Text));
      f.write ("[Common]\nMode=FT8\nFutureWsjtxKey=42\n\n[MSHV]\nSomething=abc\n\n[NBM]\nLayout\\Side=false\n");
    }
    {
      QSettings s {path, QSettings::IniFormat};
      s.setValue ("NBM/Layout/Compact", true);         // come Vista › Vista compatta
      s.setValue ("NBM/Layout/Side", true);            // chiave nota cambiata
      s.beginGroup ("Common");
      s.setValue ("Mode", "MSK144");
      s.endGroup ();
      s.sync ();
      QCOMPARE (s.status (), QSettings::NoError);
    }
    QSettings r {path, QSettings::IniFormat};
    QCOMPARE (r.value ("Common/FutureWsjtxKey").toInt (), 42);   // sconosciute: restano
    QCOMPARE (r.value ("MSHV/Something").toString (), QString {"abc"});
    QCOMPARE (r.value ("Common/Mode").toString (), QString {"MSK144"});
    QCOMPARE (r.value ("NBM/Layout/Side").toBool (), true);
    QCOMPARE (r.value ("NBM/Layout/Compact").toBool (), true);
  }

  void jtdx_copy_keeps_unknown_lines ()
  {
    QStringList const in {"[General]", "Language=it", "Unknown=1", "[Configuration]", "MyCall=IC8TEM",
                          "Rig=Kenwood TS-2000", "PTTMethod=CAT", "CATSerialPort=COM5", "FutureJtdxOption=yes",
                          "UDPServerPort=2237", "[MainWindow]", "geometry=@ByteArray(x)"};
    QStringList const out = nbm::jtdxSafeConfig (in);
    for (auto const& keep : {"Language=it", "Unknown=1", "MyCall=IC8TEM", "FutureJtdxOption=yes", "geometry=@ByteArray(x)",
                             "[General]", "[Configuration]", "[MainWindow]"})
      QVERIFY2 (out.contains (QString::fromLatin1 (keep)), keep);
    for (auto const& gone : {"Rig=Kenwood TS-2000", "PTTMethod=CAT", "CATSerialPort=COM5", "UDPServerPort=2237"})
      QVERIFY2 (!out.contains (QString::fromLatin1 (gone)), gone);
    QVERIFY (out.contains ("Rig=None"));
    QVERIFY (out.contains ("UDPServerPort=0"));
    // le righe di sicurezza stanno nella sezione [Configuration], prima di [MainWindow]
    QVERIFY (out.indexOf ("Rig=None") > out.indexOf ("[Configuration]"));
    QVERIFY (out.indexOf ("Rig=None") < out.indexOf ("[MainWindow]"));
  }

  void jtdx_copy_without_configuration_section ()
  {
    QStringList const out = nbm::jtdxSafeConfig ({"[General]", "Language=it"});
    QCOMPARE (out.value (0), QString {"[General]"});
    QVERIFY (out.contains ("[Configuration]"));
    QVERIFY (out.contains ("PSKReporter=false"));
  }

  // IC8TEM-Claude (8/12, O9): copia della configurazione di MSHV per «MSHV in parallelo»
  void mshv_copy_has_no_cat_ptt_audio_out ()
  {
    QStringList const in {"[ms_settings]", "default_w=1200", "com_port_name=COM5", "com_port_ptt_rts_dtr=1",
                          "default_rig_name=Yaesu FT-991A", "default_ptt_cat_type=1#500", "com_port_name2=COM6",
                          "default_out_dev=Altoparlanti (USB Audio CODEC )", "future_mshv_key=7"};
    QStringList const out = nbm::mshvSafeSettings (in);
    for (auto const& keep : {"[ms_settings]", "default_w=1200", "com_port_ptt_rts_dtr=1", "future_mshv_key=7",
                             "default_rig_name=None", "com_port_name=None", "com_port_name2=None", "default_ptt_cat_type=0#500"})
      QVERIFY2 (out.contains (QString::fromLatin1 (keep)), keep);
    for (auto const& gone : {"com_port_name=COM5", "default_rig_name=Yaesu FT-991A", "default_ptt_cat_type=1#500",
                             "com_port_name2=COM6", "default_out_dev=Altoparlanti (USB Audio CODEC )"})
      QVERIFY2 (!out.contains (QString::fromLatin1 (gone)), gone);
    // chiavi mancanti: si aggiungono comunque spente
    QStringList const bare = nbm::mshvSafeSettings ({"[ms_settings]"});
    QVERIFY (bare.contains ("default_rig_name=None"));
    QVERIFY (bare.contains ("default_ptt_cat_type=0#1000"));
  }

  void mshv_copy_has_no_network_uploads ()
  {
    QStringList const out = nbm::mshvSafeNet ({"udp_server=report.pskreporter.info", "psk_spot_val=1", "st_info_all=x",
                                               "tcps_club_log_all=1#me#pw", "tcp_pass=secret", "udp_broad_log_all=1#1#1"});
    QVERIFY (out.contains ("udp_server=report.pskreporter.info"));
    QVERIFY (out.contains ("st_info_all=x"));
    for (auto const& gone : {"psk_spot_val=1", "tcps_club_log_all=1#me#pw", "tcp_pass=secret", "udp_broad_log_all=1#1#1"})
      QVERIFY2 (!out.contains (QString::fromLatin1 (gone)), gone);
  }

  void mshv_all_txt_line ()
  {
    QString period, mode, msg;
    QVERIFY (nbm::mshvAllTxtLine ("18|RX 144.174 FT8|094000|-23|0.2|1488|CQ K1JT FN20|AP1|0.6|USA", &period, &mode, &msg));
    QCOMPARE (period, QString {"094000"});
    QCOMPARE (mode, QString {"FT8"});
    QCOMPARE (msg, QString {"CQ K1JT FN20"});
    QVERIFY (!nbm::mshvAllTxtLine ("18|TX 144.174 FT8|094015|CQ IC8TEM JN70", &period, &mode, &msg));
    QVERIFY (!nbm::mshvAllTxtLine ("UTC Date: 2026 12 08", &period, &mode, &msg));
  }
};

QTEST_GUILESS_MAIN (TestNbmSettingsKeepKeys)
#include "test_nbm_settings_keep_keys.moc"
