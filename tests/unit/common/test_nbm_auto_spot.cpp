// IC8TEM-Claude (29/12, voce 838, IC8FAX: «la messa automatica dello spot sul cluster opzionale con un tickbox»): regole pure e
// client contro un cluster finto su 127.0.0.1. Mai un cluster vero
#include <QtTest>
#include <QFile>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>

#include "widgets/NbmAutoSpot.hpp"
#include "widgets/NbmCluster.hpp"

using namespace nbm;

namespace
{
  autospot::Qso good ()
  {
    autospot::Qso q;
    q.enabled = q.logged = q.dialKnown = true;
    q.testMode = q.fromFile = q.closing = q.satellite = false;
    q.dialKHz = 14074.0;
    q.qsoDialKHz = 14074.0;
    q.call = QStringLiteral ("K1ABC");
    q.grid = QStringLiteral ("FN42");
    q.mode = QStringLiteral ("FT8");
    q.report = QStringLiteral ("-12");
    q.myCall = q.clusterCall = QStringLiteral ("IZ0TST");
    q.now = QDateTime {{2026, 12, 29}, {21, 0}, Qt::UTC};
    q.end = q.now.addSecs (-20);
    return q;
  }

  struct Node
  {
    QTcpServer srv;
    QTcpSocket * peer {nullptr};
    QByteArray got;
    int logins {0};
    bool mute {false};
    Node ()
    {
      srv.listen (QHostAddress::LocalHost);
      QObject::connect (&srv, &QTcpServer::newConnection, &srv, [this] {
          peer = srv.nextPendingConnection ();
          ++logins;
          QObject::connect (peer, &QTcpSocket::readyRead, &srv, [this] {
              auto const text = peer->readAll ();
              got += text;
              if (!mute && text.startsWith ("IZ0TST")) peer->write ("IZ0TST de DB0TST 29-Dec-2026 2100Z >\r\n");
            });
          peer->write ("login: ");
        });
    }
    ClusterSettings settings () const
    {
      ClusterSettings s;
      s.server = QStringLiteral ("127.0.0.1:%1").arg (srv.serverPort ());
      s.callsign = QStringLiteral ("IZ0TST-2");
      s.autoReconnect = false;
      return s;
    }
    int spots () const {return got.count ("DX ");}
  };
}

class TestNbmAutoSpot : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void rules ()
  {
    QCOMPARE (autospot::refusal (good ()), QString {});
    QVERIFY (!autospot::refusal (autospot::Qso {}).isEmpty ());   // di serie non parte niente
    auto no = [] (std::function<void (autospot::Qso&)> const& change) {
        auto q = good ();
        change (q);
        return !autospot::refusal (q).isEmpty ();
      };
    QVERIFY (no ([] (autospot::Qso& q) {q.enabled = false;}));
    QVERIFY (no ([] (autospot::Qso& q) {q.testMode = true;}));
    QVERIFY (no ([] (autospot::Qso& q) {q.fromFile = true;}));
    QVERIFY (no ([] (autospot::Qso& q) {q.closing = true;}));
    QVERIFY (no ([] (autospot::Qso& q) {q.logged = false;}));
    QVERIFY (no ([] (autospot::Qso& q) {q.satellite = true;}));
    QVERIFY (no ([] (autospot::Qso& q) {q.dialKnown = false;}));
    QVERIFY (no ([] (autospot::Qso& q) {q.dialKHz = 7074.0;}));                       // radio gia' su un'altra banda
    QVERIFY (no ([] (autospot::Qso& q) {q.qsoDialKHz = 0.;}));                            // dial del QSO sconosciuto
    // revisione: finestra Log QSO aperta e intanto si passa all'FT4 della stessa banda, o si torna all'FT8
    QVERIFY (no ([] (autospot::Qso& q) {q.dialKHz = 14080.0;}));
    QVERIFY (no ([] (autospot::Qso& q) {q.qsoDialKHz = 3575.0; q.dialKHz = 3573.0;}));
    QVERIFY (!no ([] (autospot::Qso& q) {q.dialKHz = 14074.05;}));                    // Doppler
    QVERIFY (no ([] (autospot::Qso& q) {q.end = q.now.addSecs (-660);}));
    QVERIFY (no ([] (autospot::Qso& q) {q.end = QDateTime {};}));
    QVERIFY (no ([] (autospot::Qso& q) {q.myCall = QStringLiteral ("IZ0ALT");}));     // profilo cambiato
    QVERIFY (no ([] (autospot::Qso& q) {q.clusterCall.clear (); q.myCall.clear ();}));
    for (auto const * bad : {"", "IZ0TST", "<...>", "CQ", "K1ABC\r\nbye", "K1ABC 1", "12345"})
      QVERIFY2 (no ([bad] (autospot::Qso& q) {q.call = QString::fromLatin1 (bad);}), bad);
    for (auto const * ok : {"A6E", "VP8/K1ABC", "K1ABC/P", "3DA0RU"})
      QVERIFY2 (!no ([ok] (autospot::Qso& q) {q.call = QString::fromLatin1 (ok);}), ok);
  }

  void comments ()
  {
    auto q = good ();
    QCOMPARE (autospot::comment (q), QStringLiteral ("FN42 FT8 -12 dB"));
    q.grid = QStringLiteral ("RR73");
    q.report = QStringLiteral ("599");
    QCOMPARE (autospot::comment (q), QStringLiteral ("FT8"));
  }

  // collegato: uno spot solo per stazione e banda, anche se il primo era a mano; scollegato: niente, e nessun collegamento nuovo
  void oneSpotOnlyWhenConnected ()
  {
    Node node;
    ClusterClient c;
    c.setSettings (node.settings ());
    QVERIFY (!c.sendAutoSpot (14074.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT8")).isEmpty ());
    QTest::qWait (200);
    QVERIFY (!c.isConnected ());
    QCOMPARE (node.logins, 0);
    c.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (c.isServing (), 5000);
    QTest::qWait (1700);                             // partono i comandi in coda: lo spot rifiutato non deve esserci
    QCOMPARE (node.spots (), 0);
    QCOMPARE (c.sendAutoSpot (14074.0, QStringLiteral ("K1ABC"), QStringLiteral ("FN42 FT8 -12 dB")), QString {});
    QTRY_VERIFY (node.got.contains ("DX 14074.0 K1ABC FN42 FT8 -12 dB\r\n"));
    QVERIFY (!c.sendAutoSpot (14080.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT4")).isEmpty ());   // stessa banda
    QCOMPARE (c.sendAutoSpot (7074.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT8")), QString {});    // altra banda
    c.sendSpot (14074.0, QStringLiteral ("K2ABC"), QStringLiteral ("FT8"));                              // a mano
    QVERIFY (!c.sendAutoSpot (14074.0, QStringLiteral ("K2ABC"), QStringLiteral ("FT8")).isEmpty ());
    c.sendCommand (QStringLiteral ("dx k3abc 14074 ciao"));                                               // scritto nella finestra Telnet
    QVERIFY (!c.sendAutoSpot (14074.0, QStringLiteral ("K3ABC"), QStringLiteral ("FT8")).isEmpty ());
    QTest::qWait (300);
    QCOMPARE (node.spots (), 3);                     // K1ABC due bande, K2ABC a mano
    c.disconnectFromCluster ();
    QTRY_VERIFY (!c.isConnected ());
    QVERIFY (!c.sendAutoSpot (50313.0, QStringLiteral ("K4ABC"), QStringLiteral ("FT8")).isEmpty ());
    QTest::qWait (300);
    QCOMPARE (node.logins, 1);                       // nessun accesso aperto per uno spot automatico
    QVERIFY (!node.got.contains ("K4ABC"));
  }

  // collegato ma il server non ha ancora risposto, oppure aspetta una password: niente
  void notBeforeTheServerAnswers ()
  {
    Node node;
    node.mute = true;
    ClusterClient c;
    c.setSettings (node.settings ());
    c.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (node.got.contains ("IZ0TST-2"), 5000);
    QVERIFY (!c.sendAutoSpot (14074.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT8")).isEmpty ());
    node.peer->write ("IZ0TST-2 de DB0TST >\r\nEnter old password: ");
    QTRY_VERIFY (c.expectsSecret ());
    QVERIFY (!c.sendAutoSpot (14074.0, QStringLiteral ("K1ABC"), QStringLiteral ("FT8")).isEmpty ());
    QTest::qWait (1800);
    QCOMPARE (node.spots (), 0);
    c.disconnectFromCluster ();
  }

  // una volta sola per nominativo e banda, senza scadenza
  void oncePerCallAndBand ()
  {
    autospot::Sent s;
    s.note (QStringLiteral ("k1abc"), QStringLiteral ("20m"));
    QVERIFY (s.has (QStringLiteral ("K1ABC"), QStringLiteral ("20m")));
    QVERIFY (!s.has (QStringLiteral ("K1ABC"), QStringLiteral ("40m")));
    QVERIFY (!s.has (QStringLiteral ("K2ABC"), QStringLiteral ("20m")));
    s.clear ();                                      // cambio di nominativo del cluster
    QVERIFY (!s.has (QStringLiteral ("K1ABC"), QStringLiteral ("20m")));
  }

  // si chiama da un posto solo, dopo che il QSO e' andato a log; importazioni e QSO via UDP non passano di li'
  void calledOnlyWhenAQsoIsLogged ()
  {
    int calls = 0;
    for (auto const& name : QDir {QStringLiteral (NBM_SOURCE_DIR "/widgets")}.entryList ({QStringLiteral ("mainwindow*.cpp")}))
      {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + name};
        QVERIFY (f.open (QIODevice::ReadOnly | QIODevice::Text));
        auto const text = QString::fromUtf8 (f.readAll ());
        int const n = text.count (QStringLiteral (" nbmAutoSpot ("));
        calls += n;
        if (!n) continue;
        QCOMPARE (name, QStringLiteral ("mainwindow.cpp"));
        auto const at = text.indexOf (QStringLiteral ("void MainWindow::acceptQSO (")), call = text.indexOf (QStringLiteral (" nbmAutoSpot ("));
        QVERIFY (at > 0 && call > at && call < text.indexOf (QStringLiteral ("\n}\n"), at));
      }
    QCOMPARE (calls, 1);
  }
};

QTEST_MAIN (TestNbmAutoSpot)
#include "test_nbm_auto_spot.moc"
