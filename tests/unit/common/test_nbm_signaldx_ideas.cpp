// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voci 796, 799 e 800): regole del token di Club Log, suggerimento per «<...>», asterischi negli ignorati.
// Nominativi inventati, nessuna rete vera: per il token risponde un server finto su 127.0.0.1.
#include <QtTest>

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>

#include "NbmCallLists.hpp"
#include "widgets/NbmHashGuess.hpp"
#include "widgets/NbmLogBatchUpload.hpp"
#include "widgets/NbmLogUpload.hpp"

using namespace nbm;

namespace
{
  // Club Log finto: tiene le richieste intere e risponde con quello che gli si dice
  struct Server : QObject
  {
    QTcpServer srv;
    QList<QByteArray> got;
    QByteArray status {"201 Created"}, body {"{\"status\":\"created\",\"qsoid\":7}"};
    Server ()
    {
      srv.listen (QHostAddress::LocalHost);
      connect (&srv, &QTcpServer::newConnection, this, [this] {
          auto * s = srv.nextPendingConnection ();
          auto buffer = std::make_shared<QByteArray> ();
          connect (s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
          connect (s, &QTcpSocket::readyRead, this, [this, s, buffer] {
              *buffer += s->readAll ();
              int const head = buffer->indexOf ("\r\n\r\n");
              if (head < 0) return;
              int const at = buffer->toLower ().indexOf ("content-length:");
              int const n = buffer->mid (at + 15, buffer->indexOf ("\r\n", at) - at - 15).trimmed ().toInt ();
              if (buffer->size () < head + 4 + n) return;
              got << *buffer;
              buffer->clear ();
              s->write ("HTTP/1.1 " + status + "\r\nContent-Length: " + QByteArray::number (body.size ()) + "\r\nConnection: close\r\n\r\n" + body);
              s->disconnectFromHost ();
            });
        });
    }
  };
  QString const kRecord {"<CALL:5>N0AAA <STATION_CALLSIGN:6>N0ME/P <QSO_DATE:8>20261228 <TIME_ON:6>201500 <BAND:3>20m <MODE:3>FT8"};
}

class TestNbmSignaldxIdeas : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void initTestCase () {QStandardPaths::setTestModeEnabled (true); QCoreApplication::setApplicationVersion ("1.17.0");}

  // ---- 800
  void ignoreStars ()
  {
    QString const list {"N0AAA,\nK1*,\n*XYZ,\nW*QRP,\nIK8/P,\n"};
    QVERIFY (nbm_ignore_has (list, "N0AAA"));
    QVERIFY (!nbm_ignore_has (list, "WN0AAA"));      // le voci senza asterisco restano esatte
    QVERIFY (nbm_ignore_has (list, "K1ABC"));
    QVERIFY (nbm_ignore_has (list, "K1"));
    QVERIFY (nbm_ignore_has (list, "F/K1ABC"));      // come le voci esatte: vale anche per il barrato
    QVERIFY (nbm_ignore_has (list, "K1ABC/P"));
    QVERIFY (!nbm_ignore_has (list, "WK1ABC"));
    QVERIFY (nbm_ignore_has (list, "G4XYZ"));
    QVERIFY (!nbm_ignore_has (list, "G4XYA"));
    QVERIFY (nbm_ignore_has (list, "W5QRP"));
    QVERIFY (!nbm_ignore_has (list, "W5QRO"));
    QVERIFY (!nbm_ignore_has (list, ""));
    QVERIFY (nbm_ignore_has ("k1*,", "K1ABC"));      // file scritto a mano
  }
  void ignoreStarsTooWide ()
  {
    for (auto const * w : {"*,", "**,", "K*,", "*A,", "/*,"}) QVERIFY2 (!nbm_ignore_has (w, "K1ABC/A"), w);
    QVERIFY (!nbm_ignore_glob ("AB*BA", "ABA"));     // inizio e fine non si sovrappongono
    QVERIFY (nbm_ignore_glob ("AB*BA", "ABBA"));
  }

  // ---- 799
  void hashParse ()
  {
    auto const l = hashguess::parse ("201500 -12  0.2 1234 ~  N0ME <...> -10                Italy");
    QVERIFY (l.valid);
    QCOMPARE (l.hz, 1234);
    QCOMPARE (l.target, QString {"N0ME"});
    QCOMPARE (l.sender, QString {"<...>"});
    QCOMPARE (hashguess::parse ("201500 -12  0.2 1234 ~  CQ DX PJ4/K1ABC").sender, QString {"PJ4/K1ABC"});
    QCOMPARE (hashguess::parse ("201500 -12  0.2 1234 ~  CQ PJ4/K1ABC").sender, QString {"PJ4/K1ABC"});
    QCOMPARE (hashguess::parse ("201500 -12  0.2 1234 ~  <N0ME> PJ4/K1ABC RR73").sender, QString {"PJ4/K1ABC"});
    QCOMPARE (hashguess::parse ("201500 -12  0.2 1234 ~  K1ABC RR73; W9XYZ <KH1/KH7Z> -08").sender, QString {"KH1/KH7Z"});
    QVERIFY (hashguess::parse ("201500 -12  0.2 1234 ~  TNX BOB 73 GL").sender.isEmpty ());
    QVERIFY (!hashguess::parse ("------ 2026-12-28 - 20:15:00 UTC - 20m - FT8 ------").valid);
    QString const both {"201500 -12  0.2 1234 ~  <...> <...> RR73"};
    QCOMPARE (hashguess::senderPosition (both), both.lastIndexOf ("<...>"));
    QCOMPARE (hashguess::senderPosition ("201500 -12  0.2 1234 ~  <...> K1ABC RR73"), -1);   // il destinatario non si indovina
  }
  void hashGuess ()
  {
    QString const me {"201500 -12  0.2 1234 ~  N0ME <...> -10"};
    auto const call = [&] (QStringList const& before) {return hashguess::guess (before + QStringList {me}, before.size ()).call;};
    QCOMPARE (call ({"201430 -11  0.2 1235 ~  CQ PJ4/K1ABC"}), QString {"PJ4/K1ABC"});
    QCOMPARE (call ({"201430 -11  0.2 1238 ~  CQ PJ4/K1ABC"}), QString {});         // 4 Hz
    QCOMPARE (call ({"201445 -11  0.2 1234 ~  CQ PJ4/K1ABC"}), QString {});         // l'altro periodo
    QCOMPARE (call ({"200900 -11  0.2 1234 ~  CQ PJ4/K1ABC"}), QString {});         // 6 minuti
    QCOMPARE (call ({"201430 -11  0.2 1234 ~  CQ K1ABC"}), QString {});             // un normale non viaggia come <...> qui
    QCOMPARE (call ({"201330 -11  0.2 1234 ~  CQ PJ4/K1ABC", "201430 -11  0.2 1233 ~  CQ EO35UARL"}), QString {});   // due candidati
    QCOMPARE (call ({"------ 2026-12-28 - 20:14:30 UTC - 40m - FT8 ------", "201430 -11  0.2 1234 ~  CQ PJ4/K1ABC",
                     "------ 2026-12-28 - 20:15:00 UTC - 20m - FT8 ------"}), QString {});   // altra banda
    QStringList const after {me, "201530 -11  0.2 1234 ~  CQ PJ4/K1ABC"};           // letto in chiaro subito dopo
    QCOMPARE (hashguess::guess (after, 0).call, QString {"PJ4/K1ABC"});
    QStringList const midnight {"235930 -11  0.2 1234 ~  CQ PJ4/K1ABC", "000000 -12  0.2 1234 ~  N0ME <...> -10"};
    QCOMPARE (hashguess::guess (midnight, 1).call, QString {"PJ4/K1ABC"});
    QVERIFY (hashguess::guess ({}, 0).call.isEmpty ());
  }

  // ---- 796
  void tokenOutcomes ()
  {
    using namespace uploadpolicy;
    QCOMPARE (clubLogTokenOutcome (201, "{\"status\":\"created\",\"qsoid\":12}"), Outcome::Sent);
    QCOMPARE (clubLogTokenOutcome (200, "{\"status\":\"duplicate\"}"), Outcome::Sent);
    QCOMPARE (clubLogTokenOutcome (201, "{\"status\":\"created\",\"qsoid\":null}"), Outcome::CredentialsRefused);   // token di prova
    QCOMPARE (clubLogTokenOutcome (422, "{\"message\":\"bad band\"}"), Outcome::Rejected);
    QCOMPARE (clubLogTokenOutcome (400, {}), Outcome::Rejected);
    QCOMPARE (clubLogTokenOutcome (401, {}), Outcome::CredentialsRefused);
    QCOMPARE (clubLogTokenOutcome (403, {}), Outcome::CredentialsRefused);
    QCOMPARE (clubLogTokenOutcome (429, {}), Outcome::SlowDown);
    QCOMPARE (clubLogTokenOutcome (503, {}), Outcome::RetryLater);
    QCOMPARE (clubLogTokenOutcome (0, {}), Outcome::RetryLater);
    QCOMPARE (clubLogTokenOutcome (302, {}), Outcome::Stop);
    QCOMPARE (clubLogTokenText ("{\"message\":\"bad band\"}"), QString {"bad band"});
    QVERIFY (clubLogTokenLooksRight ("cl_0123456789"));
    QVERIFY (!clubLogTokenLooksRight ("password1"));
    QVERIFY (!clubLogTokenLooksRight ("cl_0123 456789"));
    // 429: cinque minuti, e un QSO nuovo non li accorcia
    State s;
    apply (s, Outcome::SlowDown, 1000, false, true);
    newQso (s);
    QVERIFY (!s.stopped);
    QCOMPARE (nextStep (s, 1, 2000, false).action, Action::Wait);
    QCOMPARE (nextStep (s, 1, 1000 + kRetryMaxMs, false).action, Action::SendOne);
    QCOMPARE (clubLogSlowMs ("900"), qint64 (900 * 1000));     // tutto il Retry-After
    QCOMPARE (clubLogSlowMs (""), kRetryMaxMs);
    QCOMPARE (clubLogSlowMs ("20"), kRetryMaxMs);
    apply (s, Outcome::SlowDown, 1000, false, true, clubLogSlowMs ("900"));
    QCOMPARE (nextStep (s, 1, 1000 + 899 * 1000, false).action, Action::Wait);
    QCOMPARE (clubLogUserAgent ("1.17.0", "n0me/p"), QByteArray {"NBMODES-IC8TEM/1.17.0 (N0ME/P)"});
  }
  void tokenUpload ()
  {
    Server server;
    QTemporaryDir dir;
    qputenv ("NBM_TEST_UPLOAD_URL", "http://127.0.0.1:" + QByteArray::number (server.srv.serverPort ()));
    qputenv ("NBM_TEST_UPLOAD_CRED", "|||key|cl_prova123");
    qputenv ("NBM_TEST_UPLOAD_NOW", "1");
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    QSignalSpy result {&up, &LogUpload::result}, stopped {&up, &LogUpload::stopped};
    up.setMyCall ("N0ME");
    up.setEnabled (LogUpload::Service::ClubLog, true);
    up.submit (kRecord);
    QTRY_COMPARE_WITH_TIMEOUT (result.size (), 1, 10000);
    QVERIFY (result[0][1].toBool ());
    QCOMPARE (up.queued (LogUpload::Service::ClubLog), 0);
    QCOMPARE (server.got.size (), 1);
    auto const& r = server.got[0];
    QVERIFY (r.startsWith ("POST /api/v1/qso HTTP/1.1"));
    QVERIFY (r.contains ("Authorization: Bearer cl_prova123"));
    QVERIFY (r.contains ("User-Agent: NBMODES-IC8TEM/1.17.0 (N0ME)\r\n"));
    auto const o = QJsonDocument::fromJson (r.mid (r.indexOf ("\r\n\r\n") + 4)).object ();
    QCOMPARE (o.value ("call").toString (), QString {"N0ME/P"});      // il nominativo del QSO, non quello di adesso
    QVERIFY (o.value ("adif").toString ().contains ("<CALL:5>N0AAA"));
    QVERIFY (o.value ("adif").toString ().contains ("<EOR>"));

    // token rifiutato: fermo, un avviso, il QSO resta in coda
    server.status = "401 Unauthorized";
    server.body = "{\"message\":\"unknown token\"}";
    up.submit (kRecord);
    QTRY_COMPARE_WITH_TIMEOUT (stopped.size (), 1, 15000);
    QCOMPARE (up.queued (LogUpload::Service::ClubLog), 1);
    QVERIFY (up.credentialsRefused (LogUpload::Service::ClubLog));
    QVERIFY (QFile::exists (dir.filePath ("coda.adi")));
  }
  // ---- 835: chiave copiata con uno spazio in fondo, rapporto col «+», e la chiave rifiutata detta in chiaro
  void qrzKeyAndPlus ()
  {
    Server server;
    server.status = "200 OK";
    server.body = "RESULT=OK&LOGID=1&COUNT=1";
    QTemporaryDir dir;
    qputenv ("NBM_TEST_UPLOAD_URL", "http://127.0.0.1:" + QByteArray::number (server.srv.serverPort ()));
    qputenv ("NBM_TEST_UPLOAD_CRED", "||| 12AB-34CD ");
    qputenv ("NBM_TEST_UPLOAD_NOW", "1");
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    QSignalSpy result {&up, &LogUpload::result}, stopped {&up, &LogUpload::stopped};
    up.setMyCall ("N0ME");
    up.setEnabled (LogUpload::Service::Qrz, true);
    up.submit (kRecord + " <RST_SENT:3>+05");
    QTRY_COMPARE_WITH_TIMEOUT (result.size (), 1, 10000);
    QVERIFY (result[0][1].toBool ());
    QVERIFY (server.got[0].contains ("KEY=12AB-34CD&ACTION=INSERT&"));
    QVERIFY (server.got[0].contains ("%2B05"));
    server.body = "RESULT=FAIL&REASON=invalid api key 12AB";
    up.submit (kRecord);
    QTRY_COMPARE_WITH_TIMEOUT (stopped.size (), 1, 15000);
    QVERIFY (stopped[0][1].toString ().contains ("(invalid api key 12AB)"));
    QCOMPARE (up.queued (LogUpload::Service::Qrz), 1);
  }
  // token di sola lettura (messo per lo stato DXCC) e credenziali di prima: il QSO parte lo stesso, per la strada vecchia
  void refusedTokenUsesTheOldWay ()
  {
    Server server;
    server.status = "403 Forbidden";
    server.body = "{\"message\":\"read only\"}";
    QTemporaryDir dir;
    qputenv ("NBM_TEST_UPLOAD_URL", "http://127.0.0.1:" + QByteArray::number (server.srv.serverPort ()));
    qputenv ("NBM_TEST_UPLOAD_CRED", "a|b|c|key|cl_solalettura");
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    QSignalSpy result {&up, &LogUpload::result}, stopped {&up, &LogUpload::stopped};
    up.setMyCall ("N0ME");
    up.setEnabled (LogUpload::Service::ClubLog, true);
    up.submit (kRecord);
    QTRY_COMPARE_WITH_TIMEOUT (result.size (), 1, 10000);
    server.status = "200 OK";
    server.body = "QSO OK";
    QTRY_COMPARE_WITH_TIMEOUT (up.queued (LogUpload::Service::ClubLog), 0, 15000);
    QCOMPARE (stopped.size (), 0);
    QCOMPARE (server.got.size (), 2);
    QVERIFY (server.got[1].startsWith ("POST /realtime.php HTTP/1.1"));
  }

  // invio a mano col token: indirizzo, mai «clear», rifiuto non ripetuto, Retry-After rispettato
  void batchWithToken ()
  {
    Server server;
    qputenv ("NBM_TEST_UPLOAD_URL", "http://127.0.0.1:" + QByteArray::number (server.srv.serverPort ()));
    qputenv ("NBM_TEST_UPLOAD_CRED", "||||cl_prova123");
    QNetworkAccessManager nam;
    LogBatchUpload up {&nam, nullptr};
    QSignalSpy done {&up, &LogBatchUpload::finished};
    auto const send = [&] (QString const& rec) {
        int const n = done.size ();
        up.upload (LogBatchUpload::Target::ClubLog, {rec}, "N0ME/P", nullptr);
        QTRY_COMPARE_WITH_TIMEOUT (done.size (), n + 1, 10000);
      };
    server.status = "202 Accepted";
    server.body = "{}";
    send (kRecord);
    QVERIFY (done.last ()[1].toBool ());
    QVERIFY (server.got[0].startsWith ("POST /api/v1/logs/N0ME%2FP/uploads HTTP/1.1"));
    QVERIFY (server.got[0].contains ("(N0ME/P)\r\n") && !server.got[0].contains ("clear"));
    server.status = "422 Unprocessable Entity";
    server.body = "{\"message\":\"bad file\"}";
    send (kRecord);
    send (kRecord);                                        // la stessa: risposta di prima, senza rete
    QCOMPARE (server.got.size (), 2);
    QVERIFY (done.last ()[2].toString ().contains ("bad file"));
    server.status = "429 Too Many Requests\r\nRetry-After: 900";
    send (kRecord + " <COMMENT:1>x");
    send (kRecord + " <COMMENT:1>y");
    QCOMPARE (server.got.size (), 3);
    QVERIFY (done.last ()[2].toString ().contains ("15"));
  }

  // senza token resta l'indirizzo di prima
  void withoutTokenAsBefore ()
  {
    Server server;
    server.status = "200 OK";
    server.body = "QSO OK";
    QTemporaryDir dir;
    qputenv ("NBM_TEST_UPLOAD_URL", "http://127.0.0.1:" + QByteArray::number (server.srv.serverPort ()));
    qputenv ("NBM_TEST_UPLOAD_CRED", "a|b|c|key");
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    QSignalSpy result {&up, &LogUpload::result};
    up.setMyCall ("N0ME");
    up.setEnabled (LogUpload::Service::ClubLog, true);
    up.submit (kRecord);
    QTRY_COMPARE_WITH_TIMEOUT (result.size (), 1, 10000);
    QVERIFY (server.got.value (0).startsWith ("POST /realtime.php HTTP/1.1"));
    QVERIFY (!server.got.value (0).contains ("Bearer"));
  }
};

QTEST_GUILESS_MAIN (TestNbmSignaldxIdeas)
#include "test_nbm_signaldx_ideas.moc"
