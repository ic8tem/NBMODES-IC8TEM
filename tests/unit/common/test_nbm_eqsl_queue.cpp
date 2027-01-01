// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 939): eQSL nella coda di QRZ e Club Log. Solo un server finto su 127.0.0.1, dati inventati.
#include <QtTest>
#include <QNetworkAccessManager>
#include <QTemporaryDir>

#include "NbmFakeHttp.hpp"
#include "widgets/NbmLogUpload.hpp"

using namespace nbm;

namespace
{
  auto const kEqsl = LogUpload::Service::Eqsl;
  QString record (QString const& call)
  {
    return QStringLiteral ("<call:%1>%2 <mode:3>FT8 <rst_sent:3>+05 <qso_date:8>20270101 <time_on:6>101500 <band:3>20m").arg (call.size ()).arg (call);
  }
  QByteArray page (QByteArray const& text) {return "<HTML><HEAD></HEAD><BODY>\r\n<!-- Reply from eQSL.cc ADIF Interface -->\r\n" + text + "<BR>\r\n</BODY></HTML>";}
  QByteArray const kAdded = page ("Information: From: N0ME To: N0AAA<BR>Result: 1 out of 1 records added");
}

class TestNbmEqslQueue : public QObject
{
  Q_OBJECT
  QString user_ {"n0me"}, pass_ {"finta+1"}, nick_ {"Casa"};
  void login (LogUpload& up)
  {
    up.setEqsl ([this] {LogUpload::Creds c; c.a = user_; c.b = pass_; c.c = nick_; return c;}, [this] {return nick_;});
  }
  static QByteArray slurp (QString const& path) {QFile f {path}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};}

private Q_SLOTS:
  void initTestCase () {QStandardPaths::setTestModeEnabled (true); qputenv ("NBM_TEST_UPLOAD_NOW", "1");}
  void init () {user_ = "n0me"; pass_ = "finta+1"; nick_ = "Casa";}

  void answers ()
  {
    using namespace uploadpolicy;
    auto const o = [] (int http, QByteArray const& text) {return eqslOutcome (http, QString::fromUtf8 (page (text)));};
    QCOMPARE (o (200, "Result: 1 out of 1 records added"), Outcome::Sent);
    QCOMPARE (o (200, "Warning: Y=2027 M=01 D=01 N0AAA 20M FT8 Bad record: Duplicate<BR>Result: 0 out of 1 records added"), Outcome::Sent);
    QCOMPARE (o (200, "Error: No match on eQSL_User/eQSL_Pswd"), Outcome::CredentialsRefused);
    QCOMPARE (o (200, "Error: No match on APP_EQSL_QTH_NICKNAME"), Outcome::CredentialsRefused);
    QCOMPARE (o (200, "Warning: Bad record: Invalid band<BR>Result: 0 out of 1 records added"), Outcome::Rejected);
    QCOMPARE (o (200, "Result: 0 out of 0 records added"), Outcome::Rejected);
    QCOMPARE (o (200, "Site under maintenance"), Outcome::RetryLater);
    QCOMPARE (o (200, ""), Outcome::RetryLater);
    QCOMPARE (o (503, "Result: 1 out of 1 records added"), Outcome::RetryLater);
    QCOMPARE (o (0, ""), Outcome::RetryLater);
    QCOMPARE (o (403, ""), Outcome::CredentialsRefused);
    QCOMPARE (o (404, ""), Outcome::Stop);
    QCOMPARE (eqslText (QString::fromUtf8 (kAdded)), QString {"Result: 1 out of 1 records added"});
  }

  void sentOneAtATime ()
  {
    NbmFakeHttp server;
    server.body = kAdded;
    qputenv ("NBM_TEST_UPLOAD_URL", server.url ());
    QTemporaryDir dir;
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    login (up);
    up.submit (record ("N0AAA"));                       // spento: non entra in coda
    QCOMPARE (up.queued (kEqsl), 0);
    up.setEnabled (kEqsl, true);
    QSignalSpy result {&up, &LogUpload::result};
    up.submit (record ("N0AAA"));
    nick_ = "Mare";                                     // il QSO tiene la posizione di quando e' stato fatto
    up.submit (record ("N0BBB"));
    QVERIFY (slurp (dir.filePath ("coda.adi")).contains ("EQSL\t<call:5>N0AAA"));
    QVERIFY (!slurp (dir.filePath ("coda.adi")).contains ("finta"));
    QTRY_COMPARE_WITH_TIMEOUT (result.size (), 2, 15000);
    QCOMPARE (server.got.size (), 2);
    QVERIFY (server.got[0].startsWith ("POST /qslcard/importADIF.cfm HTTP/1.1"));
    QVERIFY (server.got[0].contains ("<APP_EQSL_QTH_NICKNAME:4>Casa<CALL:5>N0AAA<MODE:3>FT8<QSO_DATE:8>20270101<TIME_ON:4>1015<RST_SENT:3>+05<BAND:3>20m<EOR>"));
    QVERIFY (server.got[0].contains ("\r\n\r\nfinta+1\r\n"));
    QVERIFY (server.got[1].contains (":4>Mare<CALL:5>N0BBB"));
    QVERIFY (!QFile::exists (dir.filePath ("coda.adi")));
  }

  void networkDownThenRestart ()
  {
    qputenv ("NBM_TEST_UPLOAD_URL", "http://127.0.0.1:1");
    QTemporaryDir dir;
    QNetworkAccessManager nam;
    {
      LogUpload up {&nam, dir.filePath ("coda.adi")};
      login (up);
      up.setEnabled (kEqsl, true);
      QSignalSpy result {&up, &LogUpload::result}, stopped {&up, &LogUpload::stopped};
      up.submit (record ("N0AAA"));
      QTRY_COMPARE_WITH_TIMEOUT (result.size (), 1, 15000);
      QVERIFY (!result[0][1].toBool ());
      QCOMPARE (stopped.size (), 0);
      QCOMPARE (up.queued (kEqsl), 1);
    }
    NbmFakeHttp server;                                 // al riavvio, con la rete
    server.body = page ("Bad record: Duplicate<BR>Result: 0 out of 1 records added");
    qputenv ("NBM_TEST_UPLOAD_URL", server.url ());
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    login (up);
    QCOMPARE (up.queued (kEqsl), 1);
    QSignalSpy result {&up, &LogUpload::result};
    up.setEnabled (kEqsl, true);
    QTRY_COMPARE_WITH_TIMEOUT (result.size (), 1, 15000);
    QVERIFY (result[0][1].toBool ());                   // doppione = fatto
    QCOMPARE (up.queued (kEqsl), 0);
  }

  void refusedPasswordStops ()
  {
    NbmFakeHttp server;
    server.body = page ("Error: No match on eQSL_User/eQSL_Pswd finta+1");
    qputenv ("NBM_TEST_UPLOAD_URL", server.url ());
    QTemporaryDir dir;
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    login (up);
    up.setEnabled (kEqsl, true);
    QSignalSpy result {&up, &LogUpload::result}, stopped {&up, &LogUpload::stopped};
    up.submit (record ("N0AAA"));
    QTRY_COMPARE_WITH_TIMEOUT (stopped.size (), 1, 15000);
    QVERIFY (!stopped[0][1].toString ().contains ("finta"));   // la password non arriva a video ne' nel registro
    up.submit (record ("N0BBB"));
    up.refresh (kEqsl, true);                                  // Impostazioni chiuse senza cambiare la password
    QTest::qWait (300);
    QCOMPARE (server.got.size (), 1);
    QCOMPARE (stopped.size (), 1);                             // un avviso solo
    QCOMPARE (up.queued (kEqsl), 2);
    server.body = kAdded;
    pass_ = "nuova";
    up.refresh (kEqsl, true);
    QTRY_COMPARE_WITH_TIMEOUT (up.queued (kEqsl), 0, 20000);
    QVERIFY (server.got[1].contains ("nuova"));
  }

  void correctedNicknameReachesTheQueue ()
  {
    NbmFakeHttp server;
    server.body = page ("Error: No match on APP_EQSL_QTH_NICKNAME");
    qputenv ("NBM_TEST_UPLOAD_URL", server.url ());
    QTemporaryDir dir;
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    login (up);
    nick_ = "Csaa";
    up.setEnabled (kEqsl, true);
    QSignalSpy stopped {&up, &LogUpload::stopped};
    up.submit (record ("N0AAA"));
    QTRY_COMPARE_WITH_TIMEOUT (stopped.size (), 1, 15000);
    server.beforeReply = [&server] {if (server.got.last ().contains (":4>Casa<CALL")) server.body = kAdded;};
    nick_ = "Casa";
    up.refresh (kEqsl, true);
    QTRY_COMPARE_WITH_TIMEOUT (up.queued (kEqsl), 0, 20000);
    QCOMPARE (server.got.size (), 3);
    QCOMPARE (stopped.size (), 1);
  }
};

QTEST_MAIN (TestNbmEqslQueue)
#include "test_nbm_eqsl_queue.moc"
