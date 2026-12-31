// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, bozzetto KST approvato): righe vere di ON4KST (schermata di IC8TEM, 8/12) -> messaggi, utenti,
// inviti da nascondere.
#include <QtTest>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include "widgets/NbmKstChat.hpp"

class TestNbmKstParse : public QObject
{
  Q_OBJECT
private slots:
  void messageWithName ()
  {
    nbm::KstMessage m;
    QVERIFY (nbm::parseKstMessage ("1056 IC8TEM  Costy> 105515 -3 10.6 1488 &  CQ DM5KM JO43      DL", m));
    QCOMPARE (m.from, QString {"IC8TEM"});
    QCOMPARE (m.name, QString {"Costy"});
    QVERIFY (m.to.isEmpty ());
    QVERIFY (m.text.startsWith ("105515"));
    QCOMPARE (m.utc.time ().hour (), 10);
    QCOMPARE (m.utc.time ().minute (), 56);
  }
  void directedMessage ()
  {
    nbm::KstMessage m;
    QVERIFY (nbm::parseKstMessage ("1056Z DM5KM Klaus> (IC8TEM) pse sked 50.280 now", m));
    QCOMPARE (m.from, QString {"DM5KM"});
    QCOMPARE (m.to, QString {"IC8TEM"});
    QCOMPARE (m.text, QString {"pse sked 50.280 now"});
  }
  void oldForms ()
  {
    nbm::KstMessage m;
    QVERIFY (nbm::parseKstMessage ("IK7XYZ: hello", m));
    QCOMPARE (m.from, QString {"IK7XYZ"});
    QCOMPARE (m.text, QString {"hello"});
    QVERIFY (nbm::parseKstMessage ("1421 IK7XYZ Ciao a tutti", m));
    QCOMPARE (m.from, QString {"IK7XYZ"});
  }
  void promptAndService ()
  {
    QVERIFY (nbm::isKstPrompt ("1056 IC8TEM  50/70 MHz chat>"));
    QVERIFY (!nbm::isKstPrompt ("1056 IC8TEM  Costy> 50280:"));
    nbm::KstMessage m;
    QVERIFY (!nbm::parseKstMessage ("50/70 MHz.............1", m));
    QVERIFY (!nbm::parseKstMessage ("Your choice           :", m));
  }
  void users ()
  {
    nbm::KstUser u;
    QVERIFY (nbm::parseKstUser ("(G4RGK)          IO91NO Dave", u));
    QCOMPARE (u.call, QString {"G4RGK"});
    QCOMPARE (u.grid, QString {"IO91NO"});
    QCOMPARE (u.name, QString {"Dave"});
    QVERIFY (u.away);
    QVERIFY (nbm::parseKstUser ("PA2RU            JO32LT René", u));
    QVERIFY (!u.away);
    QVERIFY (!nbm::parseKstUser ("1056 IC8TEM  Costy> JN70 test", u));
  }

  // voce 875: cambiato il profilo leggero la chat esce e rientra col nominativo nuovo, senza mandare messaggi
  void reloginWithTheNewCall ()
  {
    QTcpServer server;
    QVERIFY (server.listen (QHostAddress::LocalHost));
    QList<QByteArray> got;
    connect (&server, &QTcpServer::newConnection, &server, [&server, &got] {
        while (auto * s = server.nextPendingConnection ())
          {
            int const n = got.size ();
            got << QByteArray {};
            connect (s, &QTcpSocket::readyRead, &server, [s, n, &got] {got[n] += s->readAll ();});
            s->write ("Login: ");
          }
      });
    nbm::KstChat chat;
    nbm::KstSettings s;
    s.server = QStringLiteral ("127.0.0.1:%1").arg (server.serverPort ());
    s.callsign = QStringLiteral ("IC8TEM");
    QVERIFY (!chat.relogin (s));                 // chat chiusa: si cambiano solo i dati
    QCOMPARE (chat.settings ().callsign, QString {"IC8TEM"});
    QTest::qWait (50);
    QCOMPARE (got.size (), 0);
    chat.connectToChat ();
    QTRY_COMPARE (got.value (0), QByteArray {"IC8TEM\r\n"});
    chat.sendChat (QStringLiteral ("sked?"));     // scritto prima di entrare: resta in attesa
    s.callsign = QStringLiteral ("IC8TEM/P");
    s.chatGroup = QStringLiteral ("2");
    QVERIFY (chat.relogin (s));
    QTRY_COMPARE (got.value (1), QByteArray {"IC8TEM/P\r\n"});
    for (auto const * t : chat.findChildren<QTimer *> ()) QVERIFY (!t->isActive ());   // nessun tentativo in attesa
    QTRY_COMPARE_WITH_TIMEOUT (got.value (1), QByteArray {"IC8TEM/P\r\n2\r\n"}, 5000);
    QTest::qWait (300);
    QVERIFY (!got.value (0).contains ("sked") && !got.value (1).contains ("sked"));
    QCOMPARE (got.size (), 2);
  }
};

QTEST_MAIN (TestNbmKstParse)
#include "test_nbm_kst_parse.moc"
