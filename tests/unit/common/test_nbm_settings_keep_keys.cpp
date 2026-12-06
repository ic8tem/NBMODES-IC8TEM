// IC8TEM-Claude (7/12, voce 28 «V1 impostazioni che non perdono le chiavi che non conoscono»):
//  1. il file .ini di NBMODES passa da QSettings (Configuration e MainWindow scrivono chiave per chiave): una chiave
//     sconosciuta (di WSJT-X piu' nuovo, di un'altra variante o scritta a mano) resta dopo una scrittura NBM;
//  2. la copia di JTDX.ini per «JTDX in parallelo» tiene ogni riga sconosciuta e toglie solo CAT/PTT/UDP/PSKReporter.
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include <QFile>
#include "widgets/NbmJtdxConfig.hpp"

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
};

QTEST_GUILESS_MAIN (TestNbmSettingsKeepKeys)
#include "test_nbm_settings_keep_keys.moc"
