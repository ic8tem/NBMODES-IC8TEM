// IC8TEM-Claude (23/12, voce 729, da WSJT-X 9c43989bb, e069b9ea0, a1fa3cd85): uno scaricamento e' finito solo quando il file
// e' salvato. Chi lo riceve lo usa subito (cty.dat, libhamlib-4.dll).
#include <QtTest>
#include <QFile>
#include <QHostAddress>
#include <QNetworkAccessManager>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>

#include "Network/FileDownload.hpp"

class DownloadNetwork final : public QNetworkAccessManager
{
  Q_OBJECT
Q_SIGNALS:
  void bodyFinished ();
protected:
  QNetworkReply * createRequest (Operation op, QNetworkRequest const& request, QIODevice * body) override
  {
    auto * reply = QNetworkAccessManager::createRequest (op, request, body);
    if (op == GetOperation) connect (reply, &QNetworkReply::finished, this, &DownloadNetwork::bodyFinished);
    return reply;
  }
};

class TestFileDownload final : public QObject
{
  Q_OBJECT

  QTcpServer server_;
  QByteArray length_ {"3"};
  bool close_ {true};
  QString url () const {return QStringLiteral ("http://127.0.0.1:%1/file").arg (server_.serverPort ());}
  static QByteArray content (QString const& path)
  {
    QFile f {path};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {"?"};
  }
  static void put (QString const& path, QByteArray const& data)
  {
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    QCOMPARE (f.write (data), qint64 (data.size ()));
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY (server_.listen (QHostAddress::LocalHost, 0));
    connect (&server_, &QTcpServer::newConnection, this, [this] {
      while (auto * socket = server_.nextPendingConnection ())
        connect (socket, &QTcpSocket::readyRead, socket, [this, socket] {
          bool const head = socket->readAll ().startsWith ("HEAD ");
          socket->write ("HTTP/1.1 200 OK\r\nContent-Length: " + length_ + "\r\nConnection: close\r\n\r\n" + (head ? "" : "new"));
          if (head || close_) socket->disconnectFromHost ();
        });
    });
  }

  void init () {length_ = "3"; close_ = true;}

  void completionRequiresSavedFile_data ()
  {
    QTest::addColumn<bool> ("failOpen");
    QTest::newRow ("open failure") << true;
    QTest::newRow ("commit failure") << false;
  }

  void completionRequiresSavedFile ()
  {
    QFETCH (bool, failOpen);
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const dest = dir.filePath ("destination");
    put (dest, "old");

    DownloadNetwork manager;
    FileDownload download;
    QSignalSpy completed {&download, &FileDownload::complete};
    QSignalSpy error {&download, &FileDownload::error};
    QSignalSpy downloadError {&download, &FileDownload::download_error};
    QSignalSpy finished {&download, &FileDownload::load_finished};
    auto const target = failOpen ? dest + "/child" : dest;
    download.configure (&manager, url (), target, "test");
    if (!failOpen)
      connect (&manager, &DownloadNetwork::bodyFinished, this, [&] {
        // una cartella al posto del file: il salvataggio non puo' riuscire
        QVERIFY (QFile::rename (dest, dir.filePath ("original")));
        QVERIFY (QDir {}.mkdir (dest));
      });
    download.start_download ();
    QTRY_VERIFY (finished.size () || completed.size ());
    QCOMPARE (completed.size (), 0);
    QCOMPARE (finished.size (), 1);
    QCOMPARE (error.size (), 1);
    QCOMPARE (downloadError.size (), 1);
    QVERIFY (error.first ().first ().toString ().contains (QDir::toNativeSeparators (target)));
    if (!failOpen)
      {
        disconnect (&manager, &DownloadNetwork::bodyFinished, this, nullptr);
        QVERIFY (QDir {}.rmdir (dest));
        QVERIFY (QFile::rename (dir.filePath ("original"), dest));
      }
    QCOMPARE (content (dest), QByteArray {"old"});

    // e si puo' riprovare subito
    download.configure (&manager, url (), dest, "test");
    download.start_download ();
    QTRY_COMPARE (completed.size (), 1);
    QCOMPARE (error.size (), 1);
    QCOMPARE (content (dest), QByteArray {"new"});
  }

  void tooLargeIsRefusedOnce ()
  {
    QTemporaryDir dir;
    auto const dest = dir.filePath ("destination");
    put (dest, "old");
    QNetworkAccessManager manager;
    FileDownload download;
    QSignalSpy completed {&download, &FileDownload::complete};
    QSignalSpy error {&download, &FileDownload::error};
    QSignalSpy finished {&download, &FileDownload::load_finished};
    download.configure (&manager, url (), dest, "test");
    length_ = QByteArray::number (qint64 (257) * 1024 * 1024);
    close_ = false;
    download.start_download ();
    QTRY_COMPARE_WITH_TIMEOUT (finished.size (), 1, 3000);
    QTest::qWait (100);
    QCOMPARE (finished.size (), 1);
    QCOMPARE (error.size (), 1);
    QCOMPARE (completed.size (), 0);
    QCOMPARE (content (dest), QByteArray {"old"});
    QCOMPARE (QDir {dir.path ()}.entryList (QDir::Files).size (), 1);   // niente resti
  }
};

QTEST_GUILESS_MAIN (TestFileDownload)
#include "test_file_download.moc"
