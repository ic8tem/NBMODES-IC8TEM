// IC8TEM-Claude (23/12, voce 698): la domanda sui certificati (Network/NetworkAccessManager.cpp) non ferma il programma
#include <QtTest>
#include <QApplication>
#include <QElapsedTimer>
#include <QNetworkReply>
#include <QPushButton>
#include <QTimer>

#include "Network/NetworkAccessManager.hpp"

QString program_title (QString const&) {return QStringLiteral ("prova");}

namespace
{
  class Reply final : public QNetworkReply
  {
  public:
    explicit Reply (QString const& url) {setRequest (QNetworkRequest {QUrl {url}});}
    void abort () override {}
    int passed {0};   // quanti errori le si e' detto di ignorare

  protected:
    qint64 readData (char *, qint64) override {return -1;}
    void ignoreSslErrorsImplementation (QList<QSslError> const& errors) override {passed = errors.size ();}
  };

  QList<QMessageBox *> boxes ()
  {
    QList<QMessageBox *> found;
    for (auto * w : QApplication::topLevelWidgets ())
      if (auto * b = qobject_cast<QMessageBox *> (w)) if (b->isVisible ()) found << b;
    return found;
  }
}

class TestNbmSslQuestion : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void nonFerma ()
  {
    QWidget window;
    window.show ();
    NetworkAccessManager m {&window};
    QList<QSslError> const errors {QSslError {QSslError::CertificateExpired}};
    // col codice di prima exec () aspetta qui: lo chiude questo timer
    QTimer::singleShot (1500, &window, [] {if (auto * w = QApplication::activeModalWidget ()) w->close ();});
    QElapsedTimer clock;
    clock.start ();
    Reply first {"https://uno.example/"};
    Q_EMIT m.sslErrors (&first, errors);
    QVERIFY2 (clock.elapsed () < 1000, "la domanda ha fermato il programma");
    QCOMPARE (boxes ().size (), 1);
    QVERIFY (!QApplication::activeModalWidget ());
    QCOMPARE (first.passed, 0);            // senza risposta non passa niente

    Reply second {"https://due.example/"};
    Q_EMIT m.sslErrors (&second, errors);
    QCOMPARE (boxes ().size (), 1);        // una domanda sola
    QCOMPARE (second.passed, 0);

    boxes ().first ()->button (QMessageBox::Abort)->click ();
    QCoreApplication::sendPostedEvents (nullptr, QEvent::DeferredDelete);
    QCOMPARE (boxes ().size (), 0);
    Reply third {"https://uno.example/"};
    Q_EMIT m.sslErrors (&third, errors);   // «Interrompi» non accetta niente: si chiede di nuovo
    QCOMPARE (third.passed, 0);
    QCOMPARE (boxes ().size (), 1);

    boxes ().first ()->button (QMessageBox::Ignore)->click ();
    QCoreApplication::sendPostedEvents (nullptr, QEvent::DeferredDelete);
    Reply fourth {"https://uno.example/"};
    Q_EMIT m.sslErrors (&fourth, errors);
    QCOMPARE (fourth.passed, 1);           // dopo «Ignora» passa, senza altre domande
    QCOMPARE (boxes ().size (), 0);
    // un errore diverso si chiede ancora
    Reply fifth {"https://uno.example/"};
    Q_EMIT m.sslErrors (&fifth, {QSslError {QSslError::SelfSignedCertificate}});
    QCOMPARE (boxes ().size (), 1);
  }
};

QTEST_MAIN (TestNbmSslQuestion)
#include "test_nbm_ssl_question.moc"
