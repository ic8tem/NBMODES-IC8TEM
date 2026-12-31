// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): prove delle opzioni di avvio
// di MAP65 e QMAP e dei valori dell'operatore che restano nel .ini (Network/NbmIqLaunch.hpp)
#include <vector>

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "Network/NbmIqLaunch.hpp"

namespace
{
  NbmIqLaunch parse (std::vector<char const *> arguments)
  {
    arguments.insert (arguments.begin (), "map65");
    return NbmIqLaunch::parse (int (arguments.size ()), arguments.data ());
  }

  QByteArray contents (QString const& path)
  {
    QFile file {path};
    return file.open (QIODevice::ReadOnly) ? file.readAll () : QByteArray {};
  }
}

class TestNbmIqLaunch : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void plain_start_changes_nothing ()
  {
    auto const launch = parse ({});
    QVERIFY (!launch.active ());
    QVERIFY (!launch.testMode);
    QCOMPARE (launch.port, 0);
  }

  void reads_the_port ()
  {
    auto const launch = parse ({"--nbmodes-iq=50010"});
    QVERIFY (launch.active ());
    QCOMPARE (launch.port, 50010);
    QVERIFY (!launch.testMode);
    QCOMPARE (launch.title (), QString {"I/Q from NBMODES-IC8TEM, port 50010"});
    QCOMPARE (parse ({"--nbmodes-iq=1"}).port, 1);
    QCOMPARE (parse ({"--nbmodes-iq=65535"}).port, 65535);
  }

  void both_options_in_any_order ()
  {
    for (auto const& launch : {parse ({"--test-mode", "--nbmodes-iq=50010"}), parse ({"--nbmodes-iq=50010", "--test-mode"})})
      {
        QVERIFY (launch.testMode);
        QCOMPARE (launch.port, 50010);
      }
  }

  // voce 820: a MSKMAP si dice quale NBMODES spostare
  void the_name_for_mskmap ()
  {
    QCOMPARE (parse ({"--nbmodes-iq=50006", "--nbmodes-qsy=nbmodes-qsy-abc"}).qsyServer, QString {"nbmodes-qsy-abc"});
    QVERIFY (parse ({"--nbmodes-iq=50006"}).qsyServer.isEmpty ());
  }

  void unknown_arguments_are_ignored ()
  {
    auto const launch = parse ({"-style", "fusion", "--pippo", "50010", "--test-mode-no", "--nbmodes-iq", "--Nbmodes-iq=50010"});
    QVERIFY (!launch.active ());
    QVERIFY (!launch.testMode);
  }

  // una porta sbagliata vale come avvio normale: meglio le impostazioni dell'operatore di una porta a caso
  void wrong_ports_are_ignored ()
  {
    for (auto const * argument : {"--nbmodes-iq=", "--nbmodes-iq=0", "--nbmodes-iq=-1", "--nbmodes-iq=65536",
                                  "--nbmodes-iq=99999999999", "--nbmodes-iq=abc", "--nbmodes-iq=50010x"})
      {
        QVERIFY2 (!parse ({argument}).active (), argument);
      }
    QCOMPARE (parse ({"--nbmodes-iq=50010", "--nbmodes-iq=abc"}).port, 50010);
  }

  void the_program_name_is_not_an_option ()
  {
    char const * const name[] = {"--nbmodes-iq=50010"};
    QVERIFY (!NbmIqLaunch::parse (1, name).active ());
    QVERIFY (!NbmIqLaunch::parse (0, nullptr).active ());
  }

  // un avvio da NBMODES salva come sempre, ma nel .ini tornano i valori dell'operatore scritti come prima
  void the_operator_settings_stay_in_the_ini ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const path {dir.filePath ("map65.ini")};
    QByteArray const mine {"[Common]\nFSam96000=2\nFadd=116.5\nMyCall=IC8TEM\nNetworkInput=false\nUDPport=50004\n"};
    {
      QFile file {path};
      QVERIFY (file.open (QIODevice::WriteOnly));
      file.write (mine);
    }

    QStringList const keys {"Fadd", "FSam96000", "IQswap", "NetworkInput", "UDPport"};     // IQswap nel .ini non c'e'
    NbmIqOperatorSettings kept;
    for (int save = 0; save < 2; ++save)
      {
        QSettings settings {path, QSettings::IniFormat};
        settings.beginGroup ("Common");
        if (!save) kept.remember (settings, keys);
        settings.setValue ("Fadd", 0.0);
        settings.setValue ("FSam96000", "1");
        settings.setValue ("IQswap", false);
        settings.setValue ("MyCall", save ? "IZ8XXX" : "IC8TEM");                          // questa la salva il programma
        settings.setValue ("NetworkInput", true);
        settings.setValue ("UDPport", 50010);
        kept.putBack (settings);
        settings.endGroup ();
        settings.sync ();
        QByteArray expected {mine};
        if (save) expected.replace ("IC8TEM", "IZ8XXX");
        QCOMPARE (contents (path).replace ("\r\n", "\n"), expected);
      }
  }

  void a_plain_start_puts_nothing_back ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QSettings settings {dir.filePath ("qmap.ini"), QSettings::IniFormat};
    settings.setValue ("Common/UDPport", 50004);
    NbmIqOperatorSettings {}.putBack (settings);
    QCOMPARE (settings.value ("Common/UDPport").toInt (), 50004);
  }
};

QTEST_GUILESS_MAIN (TestNbmIqLaunch)
#include "test_nbm_iq_launch.moc"
