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

  // IC8TEM-Claude (8/12, O9): copia di MSHV per «MSHV in parallelo»: porte e radio a None, server di rete e uscita audio
  // via, ogni altra riga tale e quale; le righe di AllTxtMonthly danno periodo e messaggio
  void mshv_copy_without_cat_and_ptt ()
  {
    QStringList const in {"[ms_settings]", "default_w=1209", "com_port_name=COM1", "default_rig_name=Icom IC-7300 (Hamlib)",
                          "com_port_name2=COM3", "net_rig_srv_port=127.0.0.1;4532", "default_out_dev=USB Audio CODEC",
                          "default_ptt_cat_type=0#1000", "unknown_future_key=7"};
    QStringList const out = nbm::mshvSafeSettings (in);
    QCOMPARE (out.value (0), QString {"[ms_settings]"});
    for (auto const& keep : {"default_w=1209", "default_ptt_cat_type=0#1000", "unknown_future_key=7"})
      QVERIFY2 (out.contains (QString::fromLatin1 (keep)), keep);
    for (auto const& gone : {"com_port_name=COM1", "default_rig_name=Icom IC-7300 (Hamlib)", "com_port_name2=COM3",
                             "net_rig_srv_port=127.0.0.1;4532", "default_out_dev=USB Audio CODEC"})
      QVERIFY2 (!out.contains (QString::fromLatin1 (gone)), gone);
    for (auto const& safe : {"com_port_name=None", "com_port_name2=None", "default_rig_name=None", "default_out_dev=None"})
      QVERIFY2 (out.count (QString::fromLatin1 (safe)) == 1, safe);
    QVERIFY (nbm::mshvSafeSettings ({}).contains ("com_port_name=None"));
    QVERIFY (nbm::mshvSettingsAreSafe (out));
    QVERIFY (nbm::mshvSettingsAreSafe (nbm::mshvSafeSettings ({})));
    QVERIFY (nbm::mshvSettingsAreSafe (nbm::mshvSafeSettings ({"default_w=1209"})));   // file senza intestazione
  }

  // IC8TEM-Claude (9/12, voce 84): il controllo fatto sulla copia prima di avviarla
  void mshv_copy_check_refuses_radio ()
  {
    QStringList const safe {"[ms_settings]", "com_port_name=None", "com_port_name2=None", "default_rig_name=None",
                            "default_out_dev=None", "default_device_alsa=Microfono (USB Audio CODEC )"};
    QVERIFY (nbm::mshvSettingsAreSafe (safe));
    QString why;
    for (auto const& bad : {"com_port_name=COM1", "com_port_name2=COM3", "default_rig_name=Icom LAN",
                            "default_out_dev=Altoparlanti (USB Audio CODEC )", "net_rig_srv_port=127.0.0.1;4532"})
      {
        auto l = safe;
        auto const key = QString::fromLatin1 (bad).section ('=', 0, 0);
        for (auto & x : l) if (x.startsWith (key + '=')) x = QString::fromLatin1 (bad);
        if (!l.contains (QString::fromLatin1 (bad))) l << QString::fromLatin1 (bad);
        QVERIFY2 (!nbm::mshvSettingsAreSafe (l, &why), bad);
      }
    auto missing = safe;
    missing.removeAll ("default_out_dev=None");               // senza la riga MSHV sceglierebbe da se' l'uscita
    QVERIFY (!nbm::mshvSettingsAreSafe (missing, &why));
    QCOMPARE (why, QString {"default_out_dev="});
    auto twice = safe;
    twice << "com_port_name=COM1";
    QVERIFY (!nbm::mshvSettingsAreSafe (twice, &why));
    QVERIFY (nbm::mshvSkippedSettingsFiles ().contains ("ms_stinfonet"));
    QVERIFY (nbm::mshvSkippedSettingsFiles ().contains ("ms_pwrswr"));
  }

  void mshv_all_line ()
  {
    QString period, message;
    QVERIFY (nbm::mshvParseAllLine ("13|RX 7074 FT8|220900|-16|0.2|495|cq  ic8tem jn70|0|0.7|2195", &period, &message));
    QCOMPARE (period, QString {"220900"});
    QCOMPARE (message, QString {"CQ IC8TEM JN70"});
    QVERIFY (!nbm::mshvParseAllLine ("13|TX 7074 FT8|220915|0|0|1500|CQ IC8TEM JN70|0|0|0", &period, &message));
    QVERIFY (!nbm::mshvParseAllLine ("riga qualunque", &period, &message));
  }
};

QTEST_GUILESS_MAIN (TestNbmSettingsKeepKeys)
#include "test_nbm_settings_keep_keys.moc"
