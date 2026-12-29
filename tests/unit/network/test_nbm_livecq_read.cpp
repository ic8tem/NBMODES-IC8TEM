// IC8TEM-Claude (29/12, voce 824): chi si sente secondo LiveCQ di N6NU. Server finto su questo PC: niente va al sito vero.
// Le righe hanno la forma di una risposta vera letta il 29/12, con nominativi inventati
#include <QtTest>

#include <QCheckBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QUrlQuery>

#include "Network/NbmLiveCqRead.hpp"
#include "NbmLiveCqWindow.hpp"

Q_DECLARE_METATYPE (nbm::livecq::Report)

using nbm::LiveCqWindow;
using nbm::livecq::Reader;
using nbm::livecq::Report;
using State = nbm::livecq::Reader::State;

namespace
{
  QDateTime const now {QDate {2026, 12, 29}, QTime {10, 13, 36}, Qt::UTC};

  QJsonObject spot (QString const& call, QDateTime const& utc = now.addSecs (-150))
  {
    return {{"id", 603207}, {"utc", utc.toString ("yyyy-MM-ddTHH:mm:ss.zzz") + 'Z'}, {"callsign", call}, {"grid", "IN95"},
            {"mode", "Q65-60B"}, {"band", 144}, {"msgtype", "DIR"}, {"tocall", "IK0ABC"}, {"dB", -30}, {"dt", 2.7},
            {"skedfreq", 144.139}, {"rxfreq", -347}, {"rpol", "--"}, {"txpol", "--"}, {"spotter", "IK0ABC"},
            {"spottergrid", "JN61FW"}, {"apptype", "EME65"}, {"flags", "1"}, {"disk", false}};
  }
  QJsonObject with (QString const& key, QJsonValue const& value)
  {
    auto o = spot ("F1ABC");
    o[key] = value;
    return o;
  }
  QByteArray body (QJsonArray const& spots)
  {
    return QJsonDocument {QJsonObject {{"spots", spots}, {"total", spots.size ()}}}.toJson (QJsonDocument::Compact);
  }

  class FakeSite final
    : public QTcpServer
  {
  public:
    FakeSite ()
    {
      connect (this, &QTcpServer::newConnection, this, [this] {
          while (auto * s = nextPendingConnection ())
            {
              connect (s, &QTcpSocket::readyRead, this, [this, s] {
                  auto const data = s->property ("data").toByteArray () + s->readAll ();
                  s->setProperty ("data", data);
                  if (!data.contains ("\r\n\r\n")) return;
                  s->setProperty ("data", QByteArray {});
                  requests << data;
                  if (status) s->write ("HTTP/1.1 " + QByteArray::number (status) + " x\r\n" + extra + "Content-Length: "
                                        + QByteArray::number (answer.size ()) + "\r\n\r\n" + answer);
                });
              connect (s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            }
        });
      listen (QHostAddress::LocalHost);
    }
    QByteArrayList requests;
    QByteArray answer;
    QByteArray extra;
    int status {200};
  };

  // lettore vero, cambia solo la destinazione
  struct Rig
  {
    explicit Rig (int everyMs = 150)
    {
      limits.tickMs = 10;
      limits.everyMs = everyMs;
      limits.spreadMs = 0;
      limits.retryMaxMs = 100000;
      limits.timeoutMs = 2000;   // largo: col PC carico anche il server finto tarda
      site.answer = body ({spot ("F1ABC", QDateTime::currentDateTimeUtc ())});
      reader.reset (new Reader {"NBMODES-prova", [this] (QNetworkRequest const& r) {
            asked << r.url ();
            QNetworkRequest local {r};
            local.setUrl (QUrl {QStringLiteral ("http://127.0.0.1:%1/api/spots?%2").arg (site.serverPort ()).arg (r.url ().query ())});
            return manager.get (local);
          }, [this] {return dial;}, [this] {return busy;}, limits});
    }
    FakeSite site;
    QNetworkAccessManager manager;
    QList<QUrl> asked;
    quint64 dial {144118000u};
    bool busy {false};
    Reader::Limits limits;
    QScopedPointer<Reader> reader;
  };
}

class TestNbmLiveCqRead final
  : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void initTestCase ()
  {
    qRegisterMetaType<QVector<Report>> ("QVector<nbm::livecq::Report>");
    qRegisterMetaType<Report> ("nbm::livecq::Report");
  }

  Q_SLOT void bandsOfTheSite ()
  {
    using nbm::livecq::siteBand;
    QCOMPARE (siteBand (50190000u), 50);
    QCOMPARE (siteBand (144118000u), 144);
    QCOMPARE (siteBand (432065000u), 432);
    QCOMPARE (siteBand (1296065000u), 1296);
    QCOMPARE (siteBand (2320100000u), 2304);
    QCOMPARE (siteBand (quint64 (10368100000)), 10368);
    QCOMPARE (siteBand (100000000u), 0);
    QCOMPARE (siteBand (0u), 0);
  }

  Q_SLOT void aGoodRow ()
  {
    bool ok = false;
    auto cq = spot ("DL1ABC/P", now.addSecs (-30));
    cq["msgtype"] = "CQ"; cq["grid"] = "--"; cq.remove ("tocall");
    auto const rows = nbm::livecq::parse (body ({spot ("F1ABC"), cq}), now, 50, &ok);
    QVERIFY (ok);
    QCOMPARE (rows.size (), 2);
    QCOMPARE (rows[0].call, QString {"DL1ABC/P"});     // la piu' nuova in cima
    QVERIFY (rows[0].grid.isEmpty () && rows[0].to.isEmpty () && !rows[0].qrz);
    auto const& r = rows[1];
    QCOMPARE (r.call, QString {"F1ABC"});
    QCOMPARE (r.grid, QString {"IN95"});
    QCOMPARE (r.mode, QString {"Q65-60B"});
    QCOMPARE (r.to, QString {"IK0ABC"});
    QCOMPARE (r.dB, -30);
    QCOMPARE (r.dialHz, quint64 (144139000u));
    QCOMPARE (r.spotterGrid, QString {"JN61FW"});
    QCOMPARE (r.app, QString {"EME65"});
  }

  // i testi del sito sono dati: la riga con un campo che conta sbagliato non passa
  Q_SLOT void strangeRowsAreDropped_data ()
  {
    QTest::addColumn<QString> ("key");
    QTest::addColumn<QJsonValue> ("value");
    QTest::newRow ("html") << "callsign" << QJsonValue {"<b>F1ABC"};
    QTest::newRow ("spazi") << "callsign" << QJsonValue {"F1 ABC"};
    QTest::newRow ("a capo") << "callsign" << QJsonValue {"F1ABC\nX"};
    QTest::newRow ("lungo") << "callsign" << QJsonValue {QString (5000, 'A')};
    QTest::newRow ("numero") << "callsign" << QJsonValue {5};
    QTest::newRow ("chi riceve") << "spotter" << QJsonValue {"'; --"};
    QTest::newRow ("chiamato") << "tocall" << QJsonValue {"<IK0ABC>"};
    QTest::newRow ("tipo") << "msgtype" << QJsonValue {"XYZ"};
    QTest::newRow ("modo") << "mode" << QJsonValue {"<img src=x>"};
    QTest::newRow ("frequenza testo") << "skedfreq" << QJsonValue {"144.139"};
    QTest::newRow ("frequenza negativa") << "skedfreq" << QJsonValue {-144.};
    QTest::newRow ("frequenza enorme") << "skedfreq" << QJsonValue {1e30};
    QTest::newRow ("dB") << "dB" << QJsonValue {1e9};
    QTest::newRow ("DT") << "dt" << QJsonValue {QJsonValue::Null};
    QTest::newRow ("ora") << "utc" << QJsonValue {"ieri"};
    QTest::newRow ("futuro") << "utc" << QJsonValue {"2027-12-29T10:11:00.000Z"};
    QTest::newRow ("vecchia") << "utc" << QJsonValue {"2025-12-29T10:11:00.000Z"};
    QTest::newRow ("registrazione") << "disk" << QJsonValue {true};
  }
  Q_SLOT void strangeRowsAreDropped ()
  {
    QFETCH (QString, key);
    QFETCH (QJsonValue, value);
    bool ok = false;
    auto const rows = nbm::livecq::parse (body ({with (key, value), spot ("F5XYZ")}), now, 50, &ok);
    QVERIFY (ok);
    QCOMPARE (rows.size (), 1);
    QCOMPARE (rows[0].call, QString {"F5XYZ"});
  }

  Q_SLOT void lessImportantFieldsAreBlanked ()
  {
    bool ok = false;
    auto const rows = nbm::livecq::parse (body ({with ("grid", "<i>"), with ("spottergrid", 7), with ("apptype", "<script>")}), now, 50, &ok);
    QCOMPARE (rows.size (), 3);
    QVERIFY (rows[0].grid.isEmpty ());
    QVERIFY (rows[1].spotterGrid.isEmpty ());
    QVERIFY (rows[2].app.isEmpty ());
  }

  Q_SLOT void brokenAnswers ()
  {
    for (QByteArray const& b : {QByteArray {}, QByteArray {"<html>"}, QByteArray {"[]"}, QByteArray {"{\"spots\":5}"}})
      {
        bool ok = true;
        QVERIFY (nbm::livecq::parse (b, now, 50, &ok).isEmpty ());
        QVERIFY (!ok);
      }
    bool ok = false;
    QVERIFY (nbm::livecq::parse ("{\"spots\":[]}", now, 50, &ok).isEmpty ());
    QVERIFY (ok);
    QJsonArray many;
    for (int i = 0; i < 80; ++i) many << spot ("F1ABC");
    QCOMPARE (nbm::livecq::parse (body (many), now, 50, &ok).size (), 50);
  }

  Q_SLOT void asksOnlyWhenActive ()
  {
    Rig t;
    QTest::qWait (100);
    QCOMPARE (t.asked.size (), 0);
    QSignalSpy got {t.reader.data (), &Reader::reports};
    t.reader->setActive (true);
    QTRY_COMPARE (t.reader->state (), State::Ok);
    QCOMPARE (got.last ().at (0).value<QVector<Report>> ().size (), 1);
    QCOMPARE (t.asked.first ().toString (), QString {"https://livecq.n6nu.org/api/spots?limit=100&offset=0&minutes=60&lists=0&band=144"});
    QVERIFY (t.site.requests.first ().startsWith ("GET "));
    QVERIFY (t.site.requests.first ().contains ("NBMODES-prova"));
    QTRY_VERIFY (t.asked.size () >= 2);
    t.reader->setActive (false);
    auto const n = t.asked.size ();
    QTest::qWait (300);
    QCOMPARE (t.asked.size (), n);
    QCOMPARE (t.reader->state (), State::Off);
  }

  // chiudere e riaprire, o cambiare banda, non fa domande piu' fitte
  Q_SLOT void neverMoreOftenThanTheLimit ()
  {
    Rig t {100000};
    t.reader->setActive (true);
    QTRY_COMPARE (t.reader->state (), State::Ok);
    for (int i = 0; i < 5; ++i) {t.reader->setActive (false); t.reader->setActive (true); QTest::qWait (20);}
    QSignalSpy got {t.reader.data (), &Reader::reports};
    t.dial = 432065000u;
    QTRY_COMPARE (t.reader->band (), 432);
    QCOMPARE (got.last ().at (0).value<QVector<Report>> ().size (), 0);   // via le righe della banda di prima
    QTest::qWait (100);
    QCOMPARE (t.asked.size (), 1);
    QCOMPARE (Reader::Limits {}.everyMs, 60000);
  }

  Q_SLOT void waitsForDecodingAndTx ()
  {
    Rig t;
    t.busy = true;
    t.reader->setActive (true);
    QTest::qWait (150);
    QCOMPARE (t.asked.size (), 0);
    t.busy = false;
    QTRY_COMPARE (t.reader->state (), State::Ok);
  }

  Q_SLOT void unknownBandAsksNothing ()
  {
    Rig t;
    t.dial = 100000000u;
    t.reader->setActive (true);
    QTest::qWait (100);
    QCOMPARE (t.asked.size (), 0);
    t.dial = 144118000u;
    QTRY_COMPARE (t.reader->state (), State::Ok);
    t.dial = 100000000u;
    QTRY_COMPARE (t.reader->state (), State::NoBand);
  }

  Q_SLOT void refusalsSlowDownQuietly ()
  {
    Rig t {60};
    t.site.status = 429;
    QSignalSpy bad {t.reader.data (), &Reader::failed};
    QSignalSpy good {t.reader.data (), &Reader::recovered};
    t.reader->setActive (true);
    QTest::qWait (700);       // 0, 120, 360, 840 ms: tre domande, non dodici
    QVERIFY (t.asked.size () >= 2 && t.asked.size () <= 3);
    QCOMPARE (bad.size (), 1);
    QCOMPARE (bad[0][0].toString (), QString {"HTTP 429"});
    QCOMPARE (t.reader->state (), State::Failing);
    QVERIFY (t.reader->msToNext () > 0);
    t.site.status = 200;
    QTRY_COMPARE (t.reader->state (), State::Ok);
    QCOMPARE (good.size (), 1);
  }

  Q_SLOT void badServers_data ()
  {
    QTest::addColumn<int> ("status");
    QTest::addColumn<QByteArray> ("answer");
    QTest::newRow ("muto") << 0 << QByteArray {};
    QTest::newRow ("html") << 200 << QByteArray {"<html>ciao</html>"};
    QTest::newRow ("enorme") << 200 << QByteArray (400000, ' ');
    QTest::newRow ("rinvio") << 302 << QByteArray {};
  }
  Q_SLOT void badServers ()
  {
    QFETCH (int, status);
    QFETCH (QByteArray, answer);
    Rig t {100000};
    t.site.status = status;
    t.site.answer = answer;
    if (status == 302) t.site.extra = "Location: http://127.0.0.1:" + QByteArray::number (t.site.serverPort ()) + "/altro\r\n";
    QSignalSpy bad {t.reader.data (), &Reader::failed};
    t.reader->setActive (true);
    QTRY_COMPARE (bad.size (), 1);
    QCOMPARE (t.reader->state (), State::Failing);
    QCOMPARE (t.site.requests.size (), 1);   // il rinvio non si segue
  }

  Q_SLOT void nothingInTestMode ()
  {
    Rig t;
    QStandardPaths::setTestModeEnabled (true);
    t.reader->setActive (true);
    QTest::qWait (100);
    QStandardPaths::setTestModeEnabled (false);
    QCOMPARE (t.asked.size (), 0);
  }

  Q_SLOT void windowStartsOffAndStopsWhenClosed ()
  {
    QTemporaryDir dir;
    QSettings settings {dir.filePath ("a.ini"), QSettings::IniFormat};
    Rig t;
    QWidget owner;
    auto * w = new LiveCqWindow {t.reader.data (), &settings, &owner};
    w->show ();
    QTest::qWait (100);
    auto * box = w->findChild<QCheckBox *> ("nbmLiveCqRead");
    auto * table = w->findChild<QTableWidget *> ("nbmLiveCqTable");
    QVERIFY (box && table && !box->isChecked ());   // spenta di serie
    QCOMPARE (t.asked.size (), 0);
    box->setChecked (true);
    QTRY_COMPARE (table->rowCount (), 1);
    QCOMPARE (table->item (0, 1)->text (), QString {"F1ABC"});
    QCOMPARE (table->item (0, 7)->text (), QString {"144.139"});
    QVERIFY (settings.value ("NBM/LiveCq/Read").toBool ());

    QSignalSpy hit {w, &LiveCqWindow::activated};
    Q_EMIT table->cellDoubleClicked (0, 3);
    QCOMPARE (hit.size (), 1);
    QCOMPARE (hit[0][0].value<Report> ().call, QString {"F1ABC"});

    w->hide ();
    QCOMPARE (t.reader->state (), State::Off);
    w->show ();
    QVERIFY (t.reader->state () != State::Off);
    QPointer<LiveCqWindow> gone {w};
    w->close ();
    QTRY_VERIFY (gone.isNull ());
    QCOMPARE (t.reader->state (), State::Off);
    auto const n = t.asked.size ();
    QTest::qWait (300);
    QCOMPARE (t.asked.size (), n);
  }

  // il doppio clic non accende mai la TX: lo dice il codice che lo riceve
  Q_SLOT void doubleClickNeverTransmits ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow_v824.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = QString::fromUtf8 (f.readAll ());
    QVERIFY (text.contains ("nbmSpotQsy (QStringLiteral (\"LiveCQ\")"));
    for (auto const& bad : {"auto_tx_mode", "autoButton", "startTx", "m_auto", "setRig", "ptt"}) QVERIFY2 (!text.contains (bad), bad);
  }
};

QTEST_MAIN (TestNbmLiveCqRead)

#include "test_nbm_livecq_read.moc"
