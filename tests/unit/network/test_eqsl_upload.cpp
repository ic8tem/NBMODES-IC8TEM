// Record e richiesta per eQSL; coda, risposte e nuovi tentativi (voce 939) stanno in test_nbm_eqsl_queue
#include <QtTest>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QScopedPointer>
#include <QUrl>

#include "Network/eqsl.h"

namespace
{
  class FakeReply final : public QNetworkReply
  {
  public:
    FakeReply (QNetworkRequest const& request, QObject * parent) : QNetworkReply {parent}
    {
      setRequest (request);
      setUrl (request.url ());
      setOpenMode (QIODevice::ReadOnly);
    }
    void abort () override {}

  protected:
    qint64 readData (char *, qint64) override {return -1;}
  };

  class FakeNetworkAccessManager final : public QNetworkAccessManager
  {
  public:
    Operation operation {UnknownOperation};
    QNetworkRequest request;
    QByteArray body;

  protected:
    QNetworkReply * createRequest (Operation requestedOperation, QNetworkRequest const& requestedRequest,
                                   QIODevice * outgoingData) override
    {
      operation = requestedOperation;
      request = requestedRequest;
      if (outgoingData) body = outgoingData->readAll ();
      return new FakeReply {requestedRequest, this};
    }
  };
}

class TestEqslUpload final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void mode_fields_data ()
  {
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<QString> ("fields");
    QTest::newRow ("jtty") << "<mode:4>MFSK <submode:4>JTTY" << "<MODE:4>MFSK<SUBMODE:4>JTTY";
    QTest::newRow ("ft4") << "<mode:4>MFSK <submode:3>FT4" << "<MODE:4>MFSK<SUBMODE:3>FT4";
    QTest::newRow ("ft4 senza submode") << "<mode:3>FT4" << "<MODE:4>MFSK<SUBMODE:3>FT4";
    QTest::newRow ("ft8") << "<mode:3>FT8" << "<MODE:3>FT8";
    QTest::newRow ("rtty") << "<mode:4>RTTY" << "<MODE:4>RTTY";
    QTest::newRow ("ssb") << "<mode:3>SSB <submode:3>USB" << "<MODE:3>SSB<SUBMODE:3>USB";
  }

  void mode_fields ()
  {
    QFETCH (QString, mode);
    QFETCH (QString, fields);

    auto const adif = eqsl::adif ("<call:5>K1ABC <gridsquare:4>FN42 " + mode + " <rst_sent:3>-10 <rst_rcvd:3>-12 <qso_date:8>20261015 "
                                  "<time_on:6>123456 <band:3>20m <comment:3>TNX <APP_EQSL_QTH_NICKNAME:7>station");
    QCOMPARE (adif, "<ADIF_VER:5>3.1.8<PROGRAMID:4>JTDX<EOH><APP_EQSL_QTH_NICKNAME:7>station<CALL:5>K1ABC" + fields
              + "<QSO_DATE:8>20261015<TIME_ON:4>1234<RST_SENT:3>-10<BAND:3>20m<QSLMSG:3>TNX<EOR>");

    FakeNetworkAccessManager manager;
    QUrl const url {QStringLiteral ("https://www.eqsl.cc/qslcard/importADIF.cfm")};
    QScopedPointer<QNetworkReply> reply {eqsl::post (&manager, url, "user", "password", adif)};
    QCOMPARE (manager.operation, QNetworkAccessManager::PostOperation);
    QCOMPARE (manager.request.url (), url);   // utente e password mai nell'indirizzo
    QCOMPARE (manager.request.attribute (QNetworkRequest::RedirectPolicyAttribute).toInt (),
              static_cast<int> (QNetworkRequest::NoLessSafeRedirectPolicy));
    QVERIFY (manager.request.header (QNetworkRequest::ContentTypeHeader).toByteArray ().startsWith ("multipart/form-data; boundary="));
    QVERIFY (manager.body.contains ("name=\"EQSL_USER\""));
    QVERIFY (manager.body.contains ("\r\n\r\nuser\r\n"));
    QVERIFY (manager.body.contains ("name=\"EQSL_PSWD\""));
    QVERIFY (manager.body.contains ("\r\n\r\npassword\r\n"));
    QVERIFY (manager.body.contains ("name=\"Filename\"; filename=\"wsjtx.adi\""));
    QVERIFY (manager.body.contains (adif.toUtf8 ()));
  }

  void empty_comment ()
  {
    QVERIFY (!eqsl::adif ("<CALL:5>K1ABC <MODE:3>FT8").contains ("QSLMSG"));
  }
};

QTEST_GUILESS_MAIN (TestEqslUpload)
#include "test_eqsl_upload.moc"
