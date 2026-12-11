// IC8TEM-Claude (10/12, voce 211, IC8TEM: «si procedi»): Controllo della stazione e «Cosa è cambiato?» (idea da
// Shack-Doctor di KF0OZX, codice scritto da zero). Prova le decisioni pure: elenco delle chiavi senza password,
// confronto delle impronte, interpretazione di porte, audio, programmi, orologio e UDP.
#include <QtTest>
#include "widgets/NbmStationCheckLogic.hpp"

using namespace nbm::station;

namespace
{
  Fields serialRig (QString const& port = QStringLiteral ("COM5"))
  {
    Fields f;
    f.insert ("Configuration/Rig", "Icom IC-7300");
    f.insert ("Configuration/CATSerialPort", port);
    f.insert ("Configuration/PTTMethod", "PTT_method_CAT");
    f.insert ("Configuration/SoundInName", "Microfono (USB Audio CODEC )");
    f.insert ("Configuration/SoundOutName", "Altoparlanti (USB Audio CODEC )");
    f.insert ("Configuration/UDPServer", "127.0.0.1");
    f.insert ("Configuration/UDPServerPort", "2237");
    return f;
  }

  Inputs base ()
  {
    Inputs in;
    in.cfgFound = true;
    in.cfg = serialRig ();
    in.catPortType = 1;
    in.portsKnown = true;
    in.ports = QStringList {"COM1", "COM5"};
    in.audioKnown = true;
    in.audioIn = QStringList {"Microfono (USB Audio CODEC )", "Microfono (Realtek High Definition Audio)"};
    in.audioOut = QStringList {"Altoparlanti (USB Audio CODEC )"};
    in.processesKnown = true;
    in.timeService = 1;
    in.timeType = "NTP";
    return in;
  }

  QVector<Item> of (QVector<Item> const& items, Area a)
  {
    QVector<Item> out;
    for (auto const& i : items) if (i.area == a) out.push_back (i);
    return out;
  }

  bool has (QVector<Item> const& items, Area a, Level l)
  {
    for (auto const& i : items) if (i.area == a && i.level == l) return true;
    return false;
  }
}

class TestNbmStationCheck : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // nessuna chiave da password o credenziali nell'elenco, e il filtro le scarta anche se arrivano
  void no_secrets_in_fingerprint ()
  {
    for (auto const& k : fingerprintKeys ())
      {
        QVERIFY2 (!secretLike (k), qPrintable (k));
        QVERIFY2 (!k.contains ("MyCall", Qt::CaseInsensitive), qPrintable (k));
      }
    QVERIFY (secretLike ("Configuration/LotwPassword"));
    QVERIFY (secretLike ("NBM/QrzApiKey"));
    QVERIFY (secretLike ("NBM/ClubLog/ApiKey"));
    QVERIFY (secretLike ("Configuration/IcomLanPwd"));
    Fields in = serialRig ();
    in.insert ("Configuration/LotwPassword", "segreto");
    in.insert ("Configuration/MyCall", "IZ0XXX");
    in.insert ("NBM/QrzApiKey", "abc");
    auto const out = onlyAllowed (in);
    QVERIFY (!out.contains ("Configuration/LotwPassword"));
    QVERIFY (!out.contains ("Configuration/MyCall"));
    QVERIFY (!out.contains ("NBM/QrzApiKey"));
    QCOMPARE (out.value ("Configuration/CATSerialPort"), QString {"COM5"});
    QVERIFY (allowed ("Configuration/SoundInName"));
    QVERIFY (!allowed ("Configuration/MyCall"));
  }

  void compare_fingerprints ()
  {
    auto const a = serialRig ("COM5");
    QVERIFY (compare (a, a).isEmpty ());
    auto b = a;
    b.insert ("Configuration/CATSerialPort", "COM7");
    b.insert ("Configuration/SoundInName", "Microfono (Realtek High Definition Audio)");
    b.insert ("Configuration/MyCall", "ignorato");   // fuori elenco: non e' una differenza
    auto const d = compare (a, b);
    QCOMPARE (d.size (), 2);
    QCOMPARE (d[0].key, QString {"Configuration/CATSerialPort"});   // ordine dell'elenco
    QCOMPARE (d[0].before, QString {"COM5"});
    QCOMPARE (d[0].after, QString {"COM7"});
    QCOMPARE (d[1].key, QString {"Configuration/SoundInName"});
    // una chiave che manca vale vuota; gli spazi ai lati non contano
    auto c = a;
    c.remove ("Configuration/UDPServer");
    c.insert ("Configuration/Rig", "  Icom IC-7300 ");
    auto const e = compare (a, c);
    QCOMPARE (e.size (), 1);
    QCOMPARE (e[0].after, QString {});
  }

  void change_items ()
  {
    auto none = changeItems (false, {}, {});
    QCOMPARE (none.size (), 1);
    QCOMPARE (none[0].level, Level::Info);
    auto same = changeItems (true, "2026-12-10 20:00 UTC", {});
    QCOMPARE (same.size (), 1);
    QCOMPARE (same[0].level, Level::Ok);
    auto diff = changeItems (true, "2026-12-10 20:00 UTC", {{"Configuration/PTTMethod", "PTT_method_CAT", "PTT_method_DTR"}});
    QCOMPARE (diff.size (), 1);
    QCOMPARE (diff[0].level, Level::Warn);
    QVERIFY (diff[0].text.contains ("DTR"));
    QVERIFY (!diff[0].text.contains ("PTT_method_"));
    QCOMPARE (prettyValue ("PTT_method_RTS"), QString {"RTS"});
    QCOMPARE (prettyValue ("split_mode_emulate"), QString {"emulate"});
  }

  void cat_kind ()
  {
    QCOMPARE (catKind ("None", -1, "COM3", {}), Cat::None);
    QCOMPARE (catKind ("", 1, "COM3", {}), Cat::None);
    QCOMPARE (catKind ("OmniRig Rig 1", 1, "COM3", {}), Cat::OmniRig);
    QCOMPARE (catKind ("TCI-client1", -1, {}, {}), Cat::Tci);
    QCOMPARE (catKind ("Icom IC-7300", 1, "COM3", {}), Cat::Serial);
    QCOMPARE (catKind ("Icom IC-7300", 2, "COM3", "localhost:4532"), Cat::Network);   // Configuration vince
    QCOMPARE (catKind ("Hamlib NET rigctl", -1, "COM3", "localhost:4532"), Cat::Network);
    QCOMPARE (catKind ("FLRig FLRig", -1, {}, "127.0.0.1:12345"), Cat::Network);
    QCOMPARE (catKind ("Yaesu FT-991", -1, "COM4", {}), Cat::Serial);
    QCOMPARE (catKind ("Yaesu FT-991", -1, {}, "host:1"), Cat::Network);
    QCOMPARE (normPort ("\\\\.\\com12"), QString {"COM12"});
    QVERIFY (portPresent ("com5", {"COM1", "COM5"}));
    QVERIFY (!portPresent ("COM6", {"COM1", "COM5"}));
  }

  void ports_present_and_missing ()
  {
    auto in = base ();
    auto items = evaluate (in);
    QVERIFY (has (items, Area::Radio, Level::Ok));
    QVERIFY (!has (items, Area::Radio, Level::Bad));
    in.ports = QStringList {"COM1"};   // cavo staccato
    items = evaluate (in);
    QVERIFY (has (items, Area::Radio, Level::Bad));
    for (auto const& i : of (items, Area::Radio))
      if (i.level == Level::Bad) QVERIFY (!i.remedy.isEmpty ());   // ogni rosso ha il suo rimedio
    in.portsKnown = false;   // elenco non leggibile: niente rosso inventato
    items = evaluate (in);
    QVERIFY (!has (items, Area::Radio, Level::Bad));
    // nessuna porta scelta per una radio seriale
    in = base ();
    in.cfg.insert ("Configuration/CATSerialPort", "");
    QVERIFY (has (evaluate (in), Area::Radio, Level::Bad));
  }

  void ptt_port ()
  {
    auto in = base ();
    in.cfg.insert ("Configuration/PTTMethod", "PTT_method_RTS");
    in.cfg.insert ("Configuration/PTTport", "COM9");
    QVERIFY (has (evaluate (in), Area::Radio, Level::Bad));   // COM9 non c'e'
    in.ports << "COM9";
    QVERIFY (!has (evaluate (in), Area::Radio, Level::Bad));
    in.cfg.insert ("Configuration/PTTport", "CAT");          // DTR/RTS sulla porta del CAT
    in.ports = QStringList {"COM5"};
    QVERIFY (!has (evaluate (in), Area::Radio, Level::Bad));
    // PTT via CAT senza radio
    in = base ();
    in.cfg.insert ("Configuration/Rig", "None");
    QVERIFY (has (evaluate (in), Area::Radio, Level::Bad));
    // VOX senza radio: solo informazione
    in.cfg.insert ("Configuration/PTTMethod", "PTT_method_VOX");
    QVERIFY (!has (evaluate (in), Area::Radio, Level::Bad));
  }

  // IC8TEM-Claude (11/12, revisione voce 211): radio di rete non Hamlib con la COM di prima rimasta nel .ini, tipo
  // non noto con indizi in conflitto, porta PTT «None» (valore vecchio), DTR/RTS «sulla porta del CAT» senza COM
  void review_211_false_alarms ()
  {
    QCOMPARE (catKind ("Icom LAN", -1, "COM3", "192.168.1.10"), Cat::Network);
    QCOMPARE (catKind ("Icom IC-7610", -1, "COM3", "192.168.1.10:4532"), Cat::Unknown);
    auto in = base ();
    in.catPortType = -1;
    in.cfg.insert ("Configuration/Rig", "Icom LAN");
    in.cfg.insert ("Configuration/CATSerialPort", "COM3");
    in.cfg.insert ("Configuration/CATNetworkPort", "192.168.1.10");
    in.ports.clear ();
    QVERIFY (!has (evaluate (in), Area::Radio, Level::Bad));
    // altra istanza con radio di rete: la COM rimasta non e' «la stessa porta»
    QVERIFY (catSerialPort (in.cfg, catKind ("Icom LAN", -1, "COM3", "192.168.1.10")).isEmpty ());
    // PTTport=None: come vuota (porta del CAT), non «NONE non esiste»
    in = base ();
    in.cfg.insert ("Configuration/PTTMethod", "PTT_method_DTR");
    in.cfg.insert ("Configuration/PTTport", "None");
    QVERIFY (!has (evaluate (in), Area::Radio, Level::Bad));
    // DTR sulla porta del CAT ma la radio non e' su una COM: rosso (prima era un verde falso)
    in.cfg.insert ("Configuration/Rig", "None");
    QVERIFY (has (evaluate (in), Area::Radio, Level::Bad));
    // ... tranne con un programma della radio in mezzo (PTT indiretto)
    in.cfg.insert ("Configuration/Rig", "Hamlib NET rigctl");
    in.cfg.insert ("Configuration/CATNetworkPort", "localhost:4532");
    in.cfg.insert ("Configuration/PTTport", "CAT");
    in.catPortType = 2;
    QVERIFY (!has (evaluate (in), Area::Radio, Level::Bad));
  }

  void reference_per_configuration ()
  {
    QCOMPARE (referenceGroup ({}), QString {"Reference"});
    QCOMPARE (referenceGroup ("  "), QString {"Reference"});
    QVERIFY (referenceGroup ("HF") != referenceGroup ("QO-100"));
    QVERIFY (!referenceGroup ("a/b").contains ('/'));
  }

  void network_rig_ignores_com ()
  {
    auto in = base ();
    in.cfg.insert ("Configuration/Rig", "OmniRig Rig 1");
    in.ports.clear ();
    auto items = evaluate (in);
    QVERIFY (!has (items, Area::Radio, Level::Bad));
    in.cfg.insert ("Configuration/Rig", "TCI-client1");
    QVERIFY (!has (evaluate (in), Area::Radio, Level::Bad));
  }

  void audio ()
  {
    auto in = base ();
    QVERIFY (has (evaluate (in), Area::Audio, Level::Ok));
    QVERIFY (!has (evaluate (in), Area::Audio, Level::Bad));
    in.audioIn = QStringList {"Microfono (Realtek High Definition Audio)"};   // scheda USB staccata
    auto items = evaluate (in);
    QVERIFY (has (items, Area::Audio, Level::Bad));
    // nome tagliato a 31 caratteri da WinMM (Windows 7): stessa scheda
    QVERIFY (audioPresent ("Microfono (USB Audio CODEC )", {"Microfono (USB Audio CODEC"}));
    QVERIFY (!audioPresent ("Microfono (USB Audio CODEC )", {"Microfono"}));
    // audio via TCI: niente scheda da cercare
    in.cfg.insert ("Configuration/SoundInName", "TCI audio");
    QVERIFY (!has (evaluate (in), Area::Audio, Level::Bad));
    // nessuna scheda scelta
    in.cfg.insert ("Configuration/SoundOutName", "");
    QVERIFY (has (evaluate (in), Area::Audio, Level::Bad));
  }

  void programs ()
  {
    auto in = base ();
    auto items = evaluate (in);
    QCOMPARE (of (items, Area::Programs).size (), 1);   // «nessun altro programma»
    QCOMPARE (of (items, Area::Programs)[0].level, Level::Ok);
    in.processes << "jtdx.exe" << "explorer.exe";
    items = evaluate (in);
    QVERIFY (has (items, Area::Programs, Level::Warn));
    // OmniRig aperto con la radio OmniRig: e' giusto cosi'
    in = base ();
    in.cfg.insert ("Configuration/Rig", "OmniRig Rig 1");
    in.processes << "omnirig.exe";
    QVERIFY (!has (evaluate (in), Area::Programs, Level::Warn));
    in.cfg.insert ("Configuration/Rig", "Icom IC-7300");
    QVERIFY (has (evaluate (in), Area::Programs, Level::Warn));
    // un'altra istanza di NBMODES con la stessa COM: rosso; con un'altra COM: verde
    in = base ();
    in.others.push_back ({"IC9700", "COM7", {}});
    QVERIFY (!has (evaluate (in), Area::Programs, Level::Bad));
    in.others.push_back ({"prova-b", "com5", {}});
    QVERIFY (has (evaluate (in), Area::Programs, Level::Bad));
    // PTT di un'altra istanza sulla mia porta del CAT
    in.others = {{"prova-c", {}, "COM5"}};
    QVERIFY (has (evaluate (in), Area::Programs, Level::Bad));
    // processi non leggibili
    in = base ();
    in.processesKnown = false;
    QVERIFY (has (evaluate (in), Area::Programs, Level::Info));
  }

  void clock ()
  {
    auto in = base ();
    QVERIFY (has (evaluate (in), Area::Clock, Level::Ok));
    in.timeService = 0;
    QVERIFY (has (evaluate (in), Area::Clock, Level::Warn));
    in.ntpValid = true;            // servizio fermo ma orologio giusto: solo informazione
    in.ntpOffset = 0.12;
    QVERIFY (!has (evaluate (in), Area::Clock, Level::Warn));
    in.ntpOffset = -0.9;
    QVERIFY (has (evaluate (in), Area::Clock, Level::Warn));
    in.ntpOffset = 2.4;
    QVERIFY (has (evaluate (in), Area::Clock, Level::Bad));
    in = base ();
    in.timeType = "NoSync";
    QVERIFY (has (evaluate (in), Area::Clock, Level::Bad));
    in = base ();
    in.timeService = -1;
    in.timeType.clear ();
    QVERIFY (!has (evaluate (in), Area::Clock, Level::Bad));
  }

  void udp ()
  {
    auto in = base ();
    QVERIFY (has (evaluate (in), Area::Udp, Level::Ok));
    in.cfg.insert ("Configuration/UDPServerPort", "0");
    QCOMPARE (of (evaluate (in), Area::Udp)[0].level, Level::Info);   // spento
    in.cfg.insert ("Configuration/UDPServerPort", "80");
    QVERIFY (has (evaluate (in), Area::Udp, Level::Warn));
    in.cfg.insert ("Configuration/UDPServerPort", "99999");
    QVERIFY (has (evaluate (in), Area::Udp, Level::Bad));
    in.cfg.insert ("Configuration/UDPServerPort", "abc");
    QVERIFY (has (evaluate (in), Area::Udp, Level::Bad));
    in.cfg.insert ("Configuration/UDPServerPort", "2237");
    in.cfg.insert ("Configuration/UDPServer", "224.0.0.1");
    QVERIFY (has (evaluate (in), Area::Udp, Level::Warn));   // multicast senza interfaccia
    in.cfg.insert ("Configuration/UDPInterface", "loopback_0");
    QVERIFY (has (evaluate (in), Area::Udp, Level::Ok));
    in.cfg.insert ("Configuration/UDPServer", "192.168.1.20");
    QVERIFY (has (evaluate (in), Area::Udp, Level::Info));
    in.cfg.insert ("Configuration/UDPServer", "un indirizzo sbagliato");
    QVERIFY (has (evaluate (in), Area::Udp, Level::Bad));
    in = base ();
    in.cfg.insert ("Configuration/BroadcastToN1MM", "true");
    in.cfg.insert ("Configuration/N1MMServer", "127.0.0.1");
    in.cfg.insert ("Configuration/N1MMServerPort", "2237");
    QVERIFY (has (evaluate (in), Area::Udp, Level::Warn));
  }

  void never_started ()
  {
    Inputs in;
    auto items = evaluate (in);
    QCOMPARE (items.size (), 1);
    QCOMPARE (items[0].level, Level::Bad);
  }
};

QTEST_GUILESS_MAIN (TestNbmStationCheck)
#include "test_nbm_station_check.moc"
