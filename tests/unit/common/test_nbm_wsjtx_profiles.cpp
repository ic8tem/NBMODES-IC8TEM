// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 882): configurazioni di WSJT-X importate come profili completi. Il .ini finto e' scritto riga per
// riga come lo scrive WSJT-X (gruppo [MultiSettings], nomi con spazi e «&», tipi @Variant che NBMODES non deve decodificare)
#include <QtTest>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>

#include "MultiSettings.hpp"
#include "widgets/NbmWsjtxProfiles.hpp"

#include "widgets/itoneAndicw.h"
// simboli normalmente di MainWindow, richiesti dal trasmettitore TCI dentro wsjt_qt
int volatile itone[MAX_NUM_SYMBOLS] {};
float gran () {return 0;}

using namespace nbm::wsjtxProfiles;

class TestNbmWsjtxProfiles : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;
  QString wsjtx_, own_;

private slots:
  // come register_types () del programma: i tipi scritti nel .ini si leggono solo se registrati
  void initTestCase ()
  {
    qRegisterMetaTypeStreamOperators<TransceiverFactory::PTTMethod> ("TransceiverFactory::PTTMethod");
  }

  void init ()
  {
    QVERIFY (dir_.isValid ());
    wsjtx_ = dir_.filePath (QString {"%1-WSJT-X.ini"}.arg (QTest::currentTestFunction ()));
    own_ = dir_.filePath (QString {"%1-NBMODES.ini"}.arg (QTest::currentTestFunction ()));
    QFile f {wsjtx_};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write (R"ini([General]
Something=1

[MultiSettings]
CurrentName=Default
IC-9700%20%26%26%20casa\Configuration\MyCall=k1abc/p
IC-9700%20%26%26%20casa\Configuration\MyGrid=JN70ab
IC-9700%20%26%26%20casa\Configuration\Rig=Icom IC-9700
IC-9700%20%26%26%20casa\Configuration\CATSerialPort=COM250
IC-9700%20%26%26%20casa\Configuration\CATSerialRate=115200
IC-9700%20%26%26%20casa\Configuration\PTTMethod=@Variant(\0\0\0\x7f\0\0\0\x1eTransceiverFactory::PTTMethod\0\0\0\0\xfPTT_method_CAT\0)
IC-9700%20%26%26%20casa\Configuration\FrequenciesForRegionModes_v2=@Variant(\0\0\0\x7f\0\0\0\x1eTipoCheNonEsiste\0)
IC-9700%20%26%26%20casa\Configuration\SoundInName=Scheda 9700
IC-9700%20%26%26%20casa\Common\Mode=MSK144
IC-9700%20%26%26%20casa\Common\DialFreq=144360000
IC-9700%20%26%26%20casa\MainWindow\geometry=@ByteArray(x)
Rara\Configuration\MyCall=non un nominativo
Rara\Configuration\Rig=Radio che non c'e'
Rara\Configuration\CATSerialPort=COM251
Rara\Configuration\PTTMethod=@Variant(\0\0\0\x7f\0\0\0\x1eTransceiverFactory::PTTMethod\0\0\0\0\xfPTT_method_RTS\0)
Rara\Common\Mode=JT9

[Configuration]
MyCall=K1ABC
Rig=None
UDPServerPort=2238
AutoLog=true

[Common]
Mode=FT4
DialFreq=14080000
)ini");
    QSettings s {own_, QSettings::IniFormat};
    s.setValue ("MultiSettings/CurrentName", "Default");
    s.setValue ("Configuration/MyCall", "IC8TEM");
    s.setValue ("Configuration/Rig", "TCI Client RX1");
    s.setValue ("Configuration/CATTCIPort", "127.0.0.1:40001");
    s.setValue ("Configuration/IcomLanUser", "tizio");
    s.setValue ("Configuration/PTTport", "COM9");
    s.setValue ("NBM/Sdr/Enabled", true);
    s.setValue ("NBM/Theme", "dark");
  }

  void everyConfigurationIsListed ()
  {
    QString error;
    auto const all = read (wsjtx_, &error);
    QVERIFY2 (error.isEmpty (), qPrintable (error));
    QCOMPARE (all.size (), 3);
    QCOMPARE (all[0].name, QStringLiteral ("Default"));
    QVERIFY (all[0].inUse && !all[1].inUse && !all[2].inUse);
    QCOMPARE (all[0].values.value ("Common/Mode").toString (), QStringLiteral ("FT4"));
    QCOMPARE (all[1].name, QStringLiteral ("IC-9700 && casa"));
    QCOMPARE (all[1].values.value ("Configuration/Rig").toString (), QStringLiteral ("Icom IC-9700"));
    QVERIFY (!all[1].values.contains ("Configuration/FrequenciesForRegionModes_v2"));
    QVERIFY (!read (dir_.filePath ("non-esiste.ini"), &error).size () && !error.isEmpty ());
  }

  void chosenConfigurationsBecomeProfiles ()
  {
    auto const all = read (wsjtx_);
    QCOMPARE (all.size (), 3);
    MultiSettings ms {QString {}, own_};
    auto const free = [&ms] (QString const& n) {return ms.name_problem (n).isEmpty ();};
    QStringList names;
    for (auto const& e : all)
      {
        auto const rig = e.values.value ("Configuration/Rig").toString ();
        names << freeName (e.name, free);
        QVERIFY (ms.copy_configuration (names.last (), overrides (e.values, rig.startsWith ("Icom") ? rig : QString {})));
      }
    QCOMPARE (names, (QStringList {"WSJT-X Default", "IC-9700 && casa", "Rara"}));   // «Default» c'era gia'
    QCOMPARE (freeName ("Default", free), QStringLiteral ("WSJT-X Default (2)"));
    QCOMPARE (ms.configurations ().size (), 4);
    QCOMPARE (ms.configuration_name (), QStringLiteral ("Default"));                  // non si cambia da soli
    QCOMPARE (ms.configuration_value ("Default", "Configuration/MyCall").toString (), QStringLiteral ("IC8TEM"));
    QCOMPARE (ms.configuration_value ("Default", "Configuration/IcomLanUser").toString (), QStringLiteral ("tizio"));

    auto const v = [&ms] (char const * name, char const * key) {return ms.configuration_value (name, key);};
    auto const * p = "IC-9700 && casa";
    QCOMPARE (v (p, "Configuration/MyCall").toString (), QStringLiteral ("K1ABC/P"));
    QCOMPARE (v (p, "Configuration/MyGrid").toString (), QStringLiteral ("JN70AB"));
    QCOMPARE (v (p, "Configuration/Rig").toString (), QStringLiteral ("Icom IC-9700"));
    QCOMPARE (v (p, "Configuration/CATSerialPort").toString (), QStringLiteral ("COM250"));
    QCOMPARE (v (p, "Configuration/CATSerialRate").toInt (), 115200);
    QCOMPARE (v (p, "Configuration/PTTMethod").value<TransceiverFactory::PTTMethod> (), TransceiverFactory::PTT_method_CAT);
    QCOMPARE (v (p, "Configuration/SoundInName").toString (), QStringLiteral ("Scheda 9700"));
    QCOMPARE (v (p, "Common/Mode").toString (), QStringLiteral ("MSK144"));
    QCOMPARE (v (p, "Common/DialFreq").toULongLong (), 144360000ull);
    QCOMPARE (v (p, "NBM/Theme").toString (), QStringLiteral ("dark"));               // il resto e' del profilo in uso
    // niente della radio del profilo copiato
    for (auto const * k : {"Configuration/IcomLanUser", "Configuration/CATTCIPort", "Configuration/PTTport"}) QVERIFY2 (!v (p, k).isValid (), k);
    QCOMPARE (v (p, "NBM/Sdr/Enabled").toBool (), false);

    // radio sconosciuta: senza CAT e senza PTT; nominativo e modo che non vanno restano quelli di NBMODES
    QCOMPARE (v ("Rara", "Configuration/Rig").toString (), QStringLiteral ("None"));
    QCOMPARE (v ("Rara", "Configuration/PTTMethod").value<TransceiverFactory::PTTMethod> (), TransceiverFactory::PTT_method_VOX);
    QVERIFY (!v ("Rara", "Configuration/CATSerialPort").isValid ());
    QCOMPARE (v ("Rara", "Configuration/MyCall").toString (), QStringLiteral ("IC8TEM"));
    QVERIFY (!v ("Rara", "Common/Mode").isValid ());

    QCOMPARE (v ("WSJT-X Default", "Configuration/UDPServerPort").toUInt (), 2238u);
    QCOMPARE (v ("WSJT-X Default", "Configuration/AutoLog").toBool (), true);
  }

  // il file di WSJT-X si legge soltanto
  void sourceIsNotTouched ()
  {
    QFile f {wsjtx_};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const before = f.readAll ();
    f.close ();
    read (wsjtx_);
    QVERIFY (f.open (QIODevice::ReadOnly));
    QCOMPARE (f.readAll (), before);
  }
};

QTEST_MAIN (TestNbmWsjtxProfiles)
#include "test_nbm_wsjtx_profiles.moc"
