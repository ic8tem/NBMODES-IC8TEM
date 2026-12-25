// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (25/12, voce 792, segnalazione di IC8FAX; IC8TEM: «riuniamo tutto e l'operatore che carica il profilo leggero
// compare sul cluster»): nominativo del cluster = profilo in uso piu' SSID (NbmClusterCall.hpp), e il client contro un cluster
// finto su 127.0.0.1: accesso col nominativo nuovo dopo il cambio, spot solo dopo quell'accesso. Un «minuto» dura 4 s, quindi
// il nuovo accesso parte 200 ms dopo il cambio. Nominativi inventati, nessuna rete vera.
#include <QtTest>

#include <QFile>
#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>

#include "widgets/NbmCluster.hpp"
#include "widgets/NbmClusterCall.hpp"

using namespace nbm;
using namespace nbm::clustercall;

namespace
{
  constexpr int kMinute = 4000;

  // cluster finto: per ogni collegamento tiene le righe ricevute (la prima e' il nominativo)
  struct Node : QObject
  {
    QTcpServer srv;
    QList<QStringList> got;
    bool askPassword {false};
    bool ban {false};           // dopo il nominativo: «banned for 900 secs»

    Node ()
    {
      srv.listen (QHostAddress::LocalHost);
      connect (&srv, &QTcpServer::newConnection, this, [this] {
          auto * p = srv.nextPendingConnection ();
          int const n = got.size ();
          got << QStringList {};
          connect (p, &QTcpSocket::disconnected, p, &QObject::deleteLater);
          connect (p, &QTcpSocket::readyRead, this, [this, p, n] {
              while (p->canReadLine ())
                {
                  auto const line = QString::fromLatin1 (p->readLine ()).trimmed ();
                  got[n] << line;
                  if (got[n].size () == 1 && ban) p->write ("banned for 900 secs\r\n");
                  else if (got[n].size () == 1) p->write (askPassword ? QByteArray {"password: "} : "Hello " + line.toLatin1 () + "\r\n");
                  // un «login:» in ritardo, a collegamento gia' in chiusura, non deve ricevere niente
                  if (line == QLatin1String ("bye")) {p->write ("login: "); p->disconnectFromHost ();}
                }
            });
          p->write ("login: ");
        });
    }
    QString address () const {return QStringLiteral ("127.0.0.1:%1").arg (srv.serverPort ());}
    // nominativi entrati, in ordine
    QStringList logins () const {QStringList r; for (auto const& c : got) if (!c.isEmpty ()) r << c.first (); return r;}
    // «nominativo: spot» di tutti gli spot arrivati
    QStringList spots () const
    {
      QStringList r;
      for (auto const& c : got) for (auto const& l : c) if (l.startsWith (QLatin1String ("DX "))) r << c.first () + QStringLiteral (": ") + l;
      return r;
    }
  };

  ClusterSettings settingsFor (Node const& node, QString const& call)
  {
    ClusterSettings s;
    s.server = node.address ();
    s.callsign = call;
    s.minuteMs = kMinute;
    return s;
  }
  void change (ClusterClient& c, QString const& call)
  {
    auto s = c.settings ();
    s.callsign = call;
    s.password = c.keptPassword (call);   // come MainWindow::nbmApplyClusterSettings
    c.setSettings (s);
  }
  QString const kA {QStringLiteral ("IZ0TST")}, kB {QStringLiteral ("IK9ABC")}, kC {QStringLiteral ("IU7XYZ")};
}

class TestNbmClusterCall final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // ---------- decisioni pure ----------
  void loginCall ()
  {
    QCOMPARE (login (QStringLiteral (" iz0tst "), {}), kA);
    QCOMPARE (login (kA, QStringLiteral ("2")), QStringLiteral ("IZ0TST-2"));
    QCOMPARE (login (QStringLiteral ("IZ0TST/P"), QStringLiteral ("-7")), QStringLiteral ("IZ0TST/P-7"));
    QCOMPARE (login (kA, QStringLiteral ("abc")), kA);
    QCOMPARE (login ({}, QStringLiteral ("2")), QString {});   // senza nominativo mai un «-2» da solo
  }

  void ssids ()
  {
    for (auto const * bad : {"", "0", "00", "100", "2a", "#", "-"}) QCOMPARE (cleanSsid (QString::fromLatin1 (bad)), QString {});
    QCOMPARE (cleanSsid (QStringLiteral (" 02 ")), QStringLiteral ("2"));
    QCOMPARE (cleanSsid (QStringLiteral ("99")), QStringLiteral ("99"));
    QCOMPARE (ssidOf (QStringLiteral ("IZ0TST-2")), QStringLiteral ("2"));
    QCOMPARE (ssidOf (QStringLiteral ("IZ0TST/P-12")), QStringLiteral ("12"));
    QCOMPARE (ssidOf (kA), QString {});
    QCOMPARE (ssidOf (QStringLiteral ("-2")), QString {});
  }

  // la chiave della 1.16.0: resta solo l'SSID, il nominativo salvato non vince piu' su quello del profilo
  void oldKey_data ()
  {
    QTest::addColumn<QString> ("saved");
    QTest::addColumn<QString> ("ssid");
    QTest::newRow ("altro operatore") << kB << QString {};
    QTest::newRow ("con SSID") << QStringLiteral ("IZ0TST-2") << QStringLiteral ("2");
    QTest::newRow ("vuota") << QString {} << QString {};
  }
  void oldKey ()
  {
    QFETCH (QString, saved);
    QFETCH (QString, ssid);
    QTemporaryDir dir;
    QSettings s {dir.filePath (QStringLiteral ("prova.ini")), QSettings::IniFormat};
    QCOMPARE (loadSsid (s), QString {});
    s.setValue (kOldCall, saved);
    QCOMPARE (loadSsid (s), ssid);
    QVERIFY (!s.contains (kOldCall));
    QCOMPARE (loadSsid (s), ssid);                       // la seconda volta e' la stessa cosa
    s.setValue (kSsid, QStringLiteral ("5"));
    QCOMPARE (loadSsid (s), QStringLiteral ("5"));
  }

  // ---------- cluster finto ----------
  void newProfileLogsInAgain ()
  {
    Node node;
    ClusterClient c;
    c.setSettings (settingsFor (node, kA));
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    QTRY_VERIFY (c.isServing ());
    c.sendSpot (14074.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT8"));   // chiesto un attimo prima: parte da chi l'ha chiesto
    change (c, kB);
    QVERIFY (!c.isServing ());
    c.sendSpot (14074.0, QStringLiteral ("K2ABC"), QStringLiteral ("FT8"));   // chiesto subito dopo: aspetta l'accesso nuovo
    QTRY_COMPARE_WITH_TIMEOUT (node.spots ().size (), 2, 10000);
    QCOMPARE (node.logins (), (QStringList {kA, kB}));
    QCOMPARE (node.spots (), (QStringList {kA + QStringLiteral (": DX 14074.0 K1ABC FT8"), kB + QStringLiteral (": DX 14074.0 K2ABC FT8")}));
    QCOMPARE (node.got[0].last (), QStringLiteral ("bye"));                    // chiusura pulita
    QVERIFY (c.isServing ());
    QCOMPARE (bad.count (), 0);                                               // non e' un errore di rete
    c.disconnectFromCluster ();
  }

  // cambio con lo spot ancora in coda (accesso appena fatto o non ancora fatto)
  void queuedSpotUsesTheNewCall ()
  {
    Node node;
    ClusterClient c;
    c.setSettings (settingsFor (node, kA));
    c.connectToCluster ();
    c.sendSpot (50313.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT8"));
    c.sendCommand (QStringLiteral ("set/password segretaprova"));
    QTRY_COMPARE (node.logins ().size (), 1);
    change (c, kB);
    QTRY_COMPARE_WITH_TIMEOUT (node.spots ().size (), 1, 10000);
    QTest::qWait (300);
    QCOMPARE (node.spots (), QStringList {kB + QStringLiteral (": DX 50313.0 K1ABC FT8")});
    for (auto const& l : node.got) QVERIFY (!l.join (' ').contains (QStringLiteral ("segretaprova")));   // era di chi c'era prima
    c.disconnectFromCluster ();
  }

  void quickChangesAreOneLogin ()
  {
    Node node;
    ClusterClient c;
    c.setSettings (settingsFor (node, kA));
    c.connectToCluster ();
    QTRY_VERIFY (c.isServing ());
    // uno spot in mezzo non anticipa l'accesso. Attesa di 1 s: un PC carico non deve superarla fra un cambio e l'altro
    {auto s = c.settings (); s.minuteMs = 20000; c.setSettings (s);}
    change (c, kB);
    c.sendSpot (14074.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT8"));
    QTest::qWait (20);
    c.sendSpot (14074.0, QStringLiteral ("K2ABC"), QStringLiteral ("FT8"));
    QTest::qWait (20);
    for (auto const& call : {kA, kB, kC}) change (c, call);
    QTRY_COMPARE_WITH_TIMEOUT (node.spots ().size (), 2, 10000);
    for (auto const& s : node.spots ()) QVERIFY (s.startsWith (kC));
    QCOMPARE (node.logins (), (QStringList {kA, kC}));
    QCOMPARE (node.got.size (), 2);
    c.disconnectFromCluster ();
  }

  // cambio mentre il collegamento e' ancora in corso
  void changeWhileConnecting ()
  {
    Node node;
    ClusterClient c;
    c.setSettings (settingsFor (node, kA));
    c.connectToCluster ();
    change (c, kB);
    QTRY_VERIFY_WITH_TIMEOUT (c.isServing (), 10000);
    QCOMPARE (node.logins (), QStringList {kB});
    c.disconnectFromCluster ();
  }

  void offStaysOff ()
  {
    Node node;
    ClusterClient c;
    c.setSettings (settingsFor (node, kA));
    change (c, kB);                                 // mai collegato
    QTest::qWait (600);
    QCOMPARE (node.got.size (), 0);
    c.connectToCluster ();
    QTRY_VERIFY (c.isServing ());
    c.disconnectFromCluster ();                     // spento dall'operatore
    change (c, kC);
    QTest::qWait (600);
    QCOMPARE (node.logins (), QStringList {kB});
    // spento durante l'attesa del nuovo accesso: resta spento
    c.connectToCluster ();
    QTRY_VERIFY (c.isServing ());
    change (c, kA);
    c.disconnectFromCluster ();
    QTest::qWait (600);
    QCOMPARE (node.logins (), (QStringList {kB, kC}));
  }

  // lo stesso nominativo (cambia solo il locatore, o «OK» nelle Impostazioni) non tocca il collegamento
  void sameCallKeepsTheLink ()
  {
    Node node;
    ClusterClient c;
    c.setSettings (settingsFor (node, kA));
    c.connectToCluster ();
    QTRY_VERIFY (c.isServing ());
    change (c, kA.toLower ());
    QTest::qWait (600);
    QVERIFY (c.isServing ());
    QCOMPARE (node.got.size (), 1);
    c.disconnectFromCluster ();
  }

  void noLoginWhileTransmitting ()
  {
    Node node;
    ClusterClient c;
    bool tx {false};
    c.setBusy ([&tx] {return tx;});
    c.setSettings (settingsFor (node, kA));
    c.connectToCluster ();
    QTRY_VERIFY (c.isServing ());
    tx = true;
    change (c, kB);
    QTest::qWait (50);
    c.sendSpot (14074.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT8"));   // nemmeno per uno spot
    QTest::qWait (900);
    QCOMPARE (node.logins (), QStringList {kA});
    tx = false;
    QTRY_COMPARE_WITH_TIMEOUT (node.logins (), (QStringList {kA, kB}), 10000);
    c.disconnectFromCluster ();
  }

  // il server ha detto di aspettare: ne' il cambio ne' uno spot entrano prima
  void banIsRespected ()
  {
    Node node;
    node.ban = true;
    ClusterClient c;
    c.setSettings (settingsFor (node, kA));
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    QTRY_COMPARE (bad.count (), 1);
    change (c, kB);
    QTest::qWait (50);
    c.sendSpot (14074.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT8"));
    QTest::qWait (900);
    QCOMPARE (node.got.size (), 1);
    c.disconnectFromCluster ();
  }

  // nominativo tolto dalle Impostazioni e poi rimesso: niente accesso vuoto, poi si rientra
  void emptyCallWaits ()
  {
    Node node;
    ClusterClient c;
    c.setSettings (settingsFor (node, kA));
    c.connectToCluster ();
    QTRY_VERIFY (c.isServing ());
    change (c, {});
    QTest::qWait (600);
    QCOMPARE (node.got.size (), 1);
    change (c, kB);
    QTRY_COMPARE_WITH_TIMEOUT (node.logins (), (QStringList {kA, kB}), 10000);
    c.disconnectFromCluster ();
  }

  void startupBelongsToItsWriter ()
  {
    QStringList const all {QStringLiteral ("set/ft8"), QStringLiteral ("set/password segreta"), QStringLiteral ("Set/Name Mario"),
                           QStringLiteral ("set/qra JN70"), QStringLiteral ("sh/dx 30")};
    QCOMPARE (startupFor (all, kA, QStringLiteral ("IZ0TST-2")), all);
    QCOMPARE (startupFor (all, kA, kB), (QStringList {QStringLiteral ("set/ft8"), QStringLiteral ("sh/dx 30")}));
  }

  // la password e' di chi l'ha salvata
  void passwordStaysWithItsCall ()
  {
    Node node;
    node.askPassword = true;
    ClusterClient c;
    c.keepPassword (kA, QStringLiteral ("primaprova"));
    c.keepPassword (kC, QStringLiteral ("terzaprova"));
    auto s = settingsFor (node, kA);
    s.password = c.keptPassword (kA);
    c.setSettings (s);
    c.connectToCluster ();
    QTRY_COMPARE (node.got.value (0), (QStringList {kA, QStringLiteral ("primaprova")}));
    change (c, kB);
    QTRY_COMPARE_WITH_TIMEOUT (node.logins (), (QStringList {kA, kB}), 10000);
    QTest::qWait (300);
    QCOMPARE (node.got[1], QStringList {kB});        // nessuna password salvata: non parte niente
    change (c, kC);
    QTRY_COMPARE_WITH_TIMEOUT (node.got.value (2), (QStringList {kC, QStringLiteral ("terzaprova")}), 10000);
    c.keepPassword (kC, {});
    QCOMPARE (c.keptPassword (kC), QString {});
    c.disconnectFromCluster ();
  }

  // sulla riserva: il nuovo accesso resta sulla riserva, non ricomincia dal principale che tace
  void backupKeepsServing ()
  {
    Node main, backup;
    main.srv.close ();                               // porta chiusa
    ClusterClient c;
    auto s = settingsFor (backup, kA);
    s.server = QStringLiteral ("127.0.0.1:1");
    s.backup = backup.address ();
    s.useBackup = true;
    c.setSettings (s);
    c.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (c.isServing (), 30000);
    QCOMPARE (c.currentServer (), backup.address ());
    change (c, kB);
    QTRY_VERIFY_WITH_TIMEOUT (c.isServing (), 10000);
    QCOMPARE (backup.logins (), (QStringList {kA, kB}));
    c.disconnectFromCluster ();
  }

  // i due posti dove cambia il nominativo avvisano il cluster, e nessuno legge piu' il nominativo salvato a parte
  void bothPathsTellTheCluster ()
  {
    auto source = [] (char const * name) {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + QLatin1String (name)};
        return f.open (QIODevice::ReadOnly) ? QString::fromUtf8 (f.readAll ()) : QString {};
      };
    auto const main = source ("mainwindow.cpp");
    auto const prof = main.indexOf (QStringLiteral ("void MainWindow::nbmProfApplyStation ()"));
    auto const set = main.indexOf (QStringLiteral ("void MainWindow::on_actionSettings_triggered()"));
    QVERIFY (prof > 0 && set > prof);
    QVERIFY (main.mid (prof, set - prof).contains (QStringLiteral ("nbmApplyClusterSettings ();")));
    auto const changed = main.indexOf (QStringLiteral ("if (m_config.my_callsign () != callsign) {"), set);
    QVERIFY (changed > 0);
    QVERIFY (main.mid (changed, main.indexOf (QStringLiteral ("\n    }"), changed) - changed).contains (QStringLiteral ("nbmApplyClusterSettings ();")));
    auto const layout = source ("mainwindow_nbmlayout.cpp");
    QVERIFY (!layout.isEmpty ());
    QVERIFY (!layout.contains (QStringLiteral ("NBM/Cluster/Call\"")));
  }
};

QTEST_GUILESS_MAIN (TestNbmClusterCall)
#include "test_nbm_cluster_call.moc"
