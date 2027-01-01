// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 940): QSO corretto nel log. Funzioni pure, poi le code vere con un server finto su 127.0.0.1.
#include <QtTest>
#include <QNetworkAccessManager>
#include <QTemporaryDir>

#include "NbmFakeHttp.hpp"
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmLotwAuto.hpp"
#include "widgets/NbmQsoFix.hpp"

using namespace nbm;

namespace
{
  auto const kQrz = LogUpload::Service::Qrz;
  QString rec (QString const& call, QString const& rst = "+05", QString const& time = "101500")
  {
    return QStringLiteral ("<CALL:%1>%2 <MODE:4>MFSK <SUBMODE:3>FT4 <RST_SENT:3>%3 <QSO_DATE:8>20270101 <TIME_ON:6>%4 <BAND:3>20m")
      .arg (call.size ()).arg (call, rst, time);
  }
  qsofix::Fixes one (QString const& from, QString const& to) {return qsofix::fixes ({qMakePair (from, to)});}
  QByteArray slurp (QString const& path) {QFile f {path}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};}
}

class TestNbmQsoFix : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase ()
  {
    QStandardPaths::setTestModeEnabled (true);
    qputenv ("NBM_TEST_UPLOAD_NOW", "1");
    qputenv ("NBM_TEST_UPLOAD_CRED", "a@b.c|pw|api|chiave");
  }

  void pure ()
  {
    QCOMPARE (qsofix::names ("<call:5>N0AAA <comment:9><MODE:3>X <mode:3:S>FT8 <eor>"), (QStringList {"CALL", "COMMENT", "MODE"}));
    // stesso QSO anche se uno ha campi in piu', secondi diversi o il modo senza MFSK
    QVERIFY (qsofix::same (rec ("N0AAA"), "<call:5>n0aaa <mode:3>FT4 <qso_date:8>20270101 <time_on:4>1015 <band:3>20M <eor>"));
    QVERIFY (!qsofix::same (rec ("N0AAA"), rec ("N0AAB")));
    QVERIFY (!qsofix::same (rec ("N0AAA"), rec ("N0AAA", "+05", "101600")));
    QVERIFY (!qsofix::changed ("<call:5>N0AAA", "<CALL:5>N0AAA"));
    QVERIFY (qsofix::changed (rec ("N0AAA"), rec ("N0AAA", "-01")));
    // solo i campi cambiati; i nuovi prima di <eor>; quelli tolti spariscono
    QCOMPARE (qsofix::apply ("<call:5>N0AAA <name:3>Bob <app_eqsl_qth_nickname:4>Casa <eor>", "<CALL:5>N0AAA <NAME:3>Bob", "<CALL:4>N0AB <STATE:2>OH"),
              QString {"<CALL:4>N0AB  <app_eqsl_qth_nickname:4>Casa <STATE:2>OH <eor>"});
    QCOMPARE (qsofix::closed ("<CALL:4>N0AB "), QString {"<CALL:4>N0AB <EOR>"});
    QCOMPARE (qsofix::closed ("<CALL:4>N0AB <eor>"), QString {"<CALL:4>N0AB <eor>"});
  }

  void inFlight ()
  {
    QStringList q {rec ("N0AAA"), rec ("N0BBB"), rec ("N0CCC")};
    qsofix::Flight f;
    f.count = 1;
    QVERIFY (qsofix::replace (q, f, one (rec ("N0AAA"), rec ("N0AAB"))).isEmpty ());   // in viaggio
    QVERIFY (qsofix::replace (q, f, one (rec ("N0AAB"), rec ("N0AAC"))).isEmpty ());   // corretto due volte
    QCOMPARE (q[0], rec ("N0AAA"));
    QCOMPARE (qsofix::replace (q, f, one (rec ("N0BBB"), rec ("N0BBD"))), QSet<QString> {qsofix::key (rec ("N0BBB"))});
    QVERIFY (qsofix::land (q, f));
    QCOMPARE (q, (QStringList {rec ("N0AAC"), rec ("N0BBD"), rec ("N0CCC")}));
    // rimandato dall'operatore mentre era in viaggio: una volta sola
    f.count = 1;
    qsofix::replace (q, f, one (rec ("N0AAC"), rec ("N0AAE")));
    q << rec ("N0AAE");
    QVERIFY (qsofix::land (q, f));
    QCOMPARE (q, (QStringList {rec ("N0BBD"), rec ("N0CCC"), rec ("N0AAE")}));
    QVERIFY (!qsofix::land (q, f));
    // due in viaggio, tutti e due corretti e gia' rimandati: nessun doppione
    q = QStringList {rec ("N0AAA"), rec ("N0BBB"), rec ("N0AAB"), rec ("N0BBC")};
    f.count = 2;
    f.newer = {{0, rec ("N0AAB")}, {1, rec ("N0BBC")}};
    QCOMPARE (qsofix::onDisk (q, f, 0), rec ("N0AAB"));
    QCOMPARE (qsofix::waiting (q, f).size (), 2);
    QVERIFY (qsofix::land (q, f));
    QCOMPARE (q, (QStringList {rec ("N0AAB"), rec ("N0BBC")}));
  }

  void heldAndPending ()
  {
    QByteArray const text = "QRZ\t" + rec ("N0AAA").toUtf8 () + " <eor>\nEQSL\t" + rec ("N0BBB").toUtf8 () + "\n";
    QMap<QString, QSet<QString>> where;
    auto const fixed = qsofix::fixHeld (text, one (rec ("N0AAA"), rec ("N0AAB")), &where);
    QCOMPARE (where.keys (), QStringList {"QRZ"});
    QCOMPARE (fixed, QByteArray {text}.replace ("N0AAA", "N0AAB"));
    QCOMPARE (qsofix::fixHeld (text, one (rec ("N0ZZZ"), rec ("N0ZZY"))), text);
    QStringList pending;
    qsofix::ask (pending, {qMakePair (rec ("N0AAA"), rec ("N0AAB"))});
    qsofix::ask (pending, {qMakePair (rec ("N0AAB"), rec ("N0AAC")), qMakePair (rec ("N0BBB"), rec ("N0BBC"))});
    QCOMPARE (pending, (QStringList {rec ("N0AAC"), rec ("N0BBC")}));
    qsofix::refresh (pending, one (rec ("N0AAC"), rec ("N0AAD")));        // corretto ancora, con la domanda aperta
    QCOMPARE (pending, (QStringList {rec ("N0AAD"), rec ("N0BBC")}));
  }

  void oldVersionNeverLeaves ()
  {
    NbmFakeHttp server;
    server.body = "RESULT=OK&COUNT=1";
    QTemporaryDir dir;
    QNetworkAccessManager nam;
    qputenv ("NBM_TEST_UPLOAD_URL", "http://127.0.0.1:1");
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    up.setEnabled (kQrz, true);
    QSignalSpy result {&up, &LogUpload::result};
    up.submit (rec ("N0AAA") + " <eor>");
    QTRY_COMPARE_WITH_TIMEOUT (result.size (), 1, 15000);               // senza rete: resta in coda
    QCOMPARE (up.correct (one (rec ("N0AAA"), rec ("N0AAB"))).keys (), QList<int> {int (kQrz)});
    QVERIFY (slurp (dir.filePath ("coda.adi")).contains ("N0AAB"));
    QVERIFY (up.correct (one (rec ("N0ZZZ"), rec ("N0ZZY"))).isEmpty ());   // non era in coda: da chiedere
    qputenv ("NBM_TEST_UPLOAD_URL", server.url ());
    up.resend (kQrz, {rec ("N0ZZY"), rec ("N0AAB"), rec ("N0ZZY")});      // N0AAB aspetta gia': una volta sola
    up.resend (LogUpload::Service::Eqsl, {rec ("N0ZZY")});              // spento: niente
    QCOMPARE (up.queued (LogUpload::Service::Eqsl), 0);
    QTRY_COMPARE_WITH_TIMEOUT (up.queued (kQrz), 0, 20000);
    QCOMPARE (server.got.size (), 2);
    QVERIFY (server.got[0].contains ("N0AAB"));
    QVERIFY (server.got[1].contains ("N0ZZY") && server.got[1].contains ("EOR"));
    QVERIFY (!server.got.join ().contains ("N0AAA"));
  }

  // rifiutato mentre l'operatore lo correggeva: si riprova quello giusto, niente in uploads-rifiutati.adi
  void correctedInFlight ()
  {
    NbmFakeHttp server;
    server.body = "RESULT=FAIL&REASON=bad";
    qputenv ("NBM_TEST_UPLOAD_URL", server.url ());
    QTemporaryDir dir;
    QNetworkAccessManager nam;
    LogUpload up {&nam, dir.filePath ("coda.adi")};
    up.setEnabled (kQrz, true);
    bool queued = true;
    QByteArray onDisk;
    server.beforeReply = [&] {
        if (server.got.size () == 1)
          {
            queued = !up.correct (one (rec ("N0AAA"), rec ("N0AAB"))).isEmpty ();
            onDisk = slurp (dir.filePath ("coda.adi"));                      // se il programma si chiude adesso
          }
        else server.body = "RESULT=OK&COUNT=1";
      };
    up.submit (rec ("N0AAA") + " <eor>");
    QTRY_COMPARE_WITH_TIMEOUT (up.queued (kQrz), 0, 20000);
    QVERIFY (!queued);
    QVERIFY (onDisk.contains ("N0AAB") && !onDisk.contains ("N0AAA"));
    QCOMPARE (server.got.size (), 2);
    QVERIFY (server.got[1].contains ("N0AAB"));
    QVERIFY (!QFile::exists (dir.filePath ("uploads-rifiutati.adi")));
  }

  void lotw ()
  {
    QTemporaryDir dir;
    LotwAuto a {dir.filePath ("lotw.adi")};
    a.setup (true, "manca", "Casa", "");
    a.submit (rec ("N0AAA") + " <eor>", "N0ME");
    QCOMPARE (a.correct (one (rec ("N0AAA"), rec ("N0AAB"))).size (), 1);
    QVERIFY (a.correct (one (rec ("N0AAA"), rec ("N0AAC"))).isEmpty ());
    QCOMPARE (a.queued (), 1);
    QVERIFY (slurp (dir.filePath ("lotw.adi")).startsWith ("Casa\t<CALL:5>N0AAB"));
  }
};

QTEST_MAIN (TestNbmQsoFix)
#include "test_nbm_qso_fix.moc"
