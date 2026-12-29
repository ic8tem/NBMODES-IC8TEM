// IC8TEM-Claude (29/12, voce 811): decodifiche Q65 e JT65 a LiveCQ di N6NU. Server finto su questo PC: niente va al sito vero
#include <QtTest>

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrlQuery>

#include "Decoder/decodedtext.h"
#include "Network/NbmLiveCq.hpp"

using nbm::livecq::Reception;
using nbm::livecq::Sender;

namespace
{
  // risponde a ogni POST con lo stato scelto (0 = non risponde) e tiene i corpi ricevuti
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
                  auto data = s->property ("data").toByteArray () + s->readAll ();
                  auto const end = data.indexOf ("\r\n\r\n");
                  auto const at = data.toLower ().indexOf ("content-length: ");
                  int const size = at < 0 ? 0 : data.mid (at + 16, data.indexOf ("\r\n", at) - at - 16).toInt ();
                  if (end < 0 || data.size () < end + 4 + size) {s->setProperty ("data", data); return;}
                  s->setProperty ("data", QByteArray {});
                  headers << data.left (end);
                  bodies << data.mid (end + 4, size);
                  if (status) s->write ("HTTP/1.1 " + QByteArray::number (status) + " x\r\nContent-Length: 0\r\n\r\n");
                });
              connect (s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            }
        });
    }

    QByteArrayList headers;
    QByteArrayList bodies;
    int status {200};
  };

  // la richiesta e' quella vera, cambia solo la destinazione
  class LocalTransport final
    : public LiveCQUpload::Transport
  {
  public:
    explicit LocalTransport (quint16 port) : port_ {port} {}
    QNetworkReply * post (QNetworkRequest const& request, QByteArray const& body) override
    {
      asked << request.url ();
      QNetworkRequest local {request};
      local.setUrl (QUrl {QStringLiteral ("http://127.0.0.1:%1/api/livecq_update").arg (port_)});
      return manager_.post (local, body);
    }
    QList<QUrl> asked;

  private:
    quint16 port_;
    QNetworkAccessManager manager_;
  };

  QDateTime const now {QDate {2026, 12, 29}, QTime {8, 1, 5}, Qt::UTC};
  Reception q65 () {return {"Q65", 1, 60., 144118000u, "IC8TEM", "JN70CN"};}

  // colonne vere di una riga del decoder: ora, dB, DT, Hz, segno, messaggio
  DecodedText line (QString const& message, QString const& time = "0800", QChar mark = ':')
  {
    return DecodedText {QStringLiteral ("%1 -21  2.6 1593 %2  %3").arg (time, QString {mark}, message)};
  }

  QUrlQuery spotOf (QString const& message, Reception const& rx = q65 ())
  {
    return nbm::livecq::spot (line (message), rx, now);
  }

  Sender::Limits quick ()
  {
    Sender::Limits l;
    l.busyPollMs = 20;
    l.timeoutMs = 300;
    l.retryFirstMs = 60;
    l.retryMaxMs = 240;
    return l;
  }
}

class TestNbmLiveCq final
  : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void onlyEmeModes ()
  {
    using nbm::livecq::modeWanted;
    QVERIFY (modeWanted ("Q65", 144118000u));
    QVERIFY (modeWanted ("Q65", 14100000u));
    QVERIFY (modeWanted ("JT65", 144118000u));
    QVERIFY (!modeWanted ("JT65", 14076000u));
    for (auto const * m : {"FT8", "FT4", "MSK144", "JT4", "FST4", ""}) QVERIFY2 (!modeWanted (m, 144118000u), m);
  }

  Q_SLOT void fieldsOfACq ()
  {
    auto const q = spotOf ("CQ SP5GDM KO02");
    QCOMPARE (q.queryItemValue ("skedfreq"), QString {"144.118"});
    QCOMPARE (q.queryItemValue ("rxfreq"), QString {"1593"});
    QCOMPARE (q.queryItemValue ("dB"), QString {"-21"});
    QCOMPARE (q.queryItemValue ("dt"), QString {"2.60"});
    QCOMPARE (q.queryItemValue ("msgtype"), QString {"CQ"});
    QVERIFY (!q.hasQueryItem ("tocall"));
    QCOMPARE (q.queryItemValue ("callsign"), QString {"SP5GDM"});
    QCOMPARE (q.queryItemValue ("grid"), QString {"KO02"});
    QCOMPARE (q.queryItemValue ("mode"), QString {"Q65-60B"});
    QCOMPARE (q.queryItemValue ("utcdatetime"), QString {"2026-12-29T08:00:00Z"});
    QCOMPARE (q.queryItemValue ("spotter"), QString {"IC8TEM"});
    QCOMPARE (q.queryItemValue ("spottergrid"), QString {"JN70CN"});
    QCOMPARE (q.queryItemValue ("band"), QString {"144"});
    QCOMPARE (q.queryItemValue ("flags"), QString {"6"});
    QCOMPARE (q.queryItemValue ("apptype"), QString {"NBMODES"});
  }

  Q_SLOT void directedMessages_data ()
  {
    QTest::addColumn<QString> ("message");
    QTest::addColumn<QString> ("flags");
    QTest::addColumn<QString> ("grid");
    QTest::newRow ("locatore") << "W7GJ N6NU CM87" << "1" << "CM87";
    QTest::newRow ("rapporto") << "W7GJ N6NU -15" << "2" << "--";
    QTest::newRow ("R rapporto") << "W7GJ N6NU R-15" << "3" << "--";
    QTest::newRow ("RRR") << "W7GJ N6NU RRR" << "4" << "--";
    QTest::newRow ("RR73") << "W7GJ N6NU RR73" << "T" << "--";
    QTest::newRow ("73") << "W7GJ N6NU 73" << "E" << "--";
  }

  Q_SLOT void directedMessages ()
  {
    QFETCH (QString, message);
    QFETCH (QString, flags);
    QFETCH (QString, grid);
    auto const q = spotOf (message);
    QCOMPARE (q.queryItemValue ("msgtype"), QString {"DIR"});
    QCOMPARE (q.queryItemValue ("tocall"), QString {"W7GJ"});
    QCOMPARE (q.queryItemValue ("callsign"), QString {"N6NU"});
    QCOMPARE (q.queryItemValue ("flags"), flags);
    QCOMPARE (q.queryItemValue ("grid"), grid);
  }

  Q_SLOT void linesThatStayHome ()
  {
    QVERIFY (!spotOf ("CQ SP5GDM KO02").isEmpty ());
    QVERIFY (spotOf ("CQ IC8TEM JN70").isEmpty ());        // io stesso
    QVERIFY (spotOf ("TNX BOB 73 GL").isEmpty ());         // testo libero
    QVERIFY (spotOf ("<...> SP5GDM -15").isEmpty ());      // nominativo non risolto
    QVERIFY (nbm::livecq::spot (line (QStringLiteral ("CQ SP5GDM KO02").leftJustified (36) + '?'), q65 (), now).isEmpty ());
    auto rx = q65 ();
    rx.mode = "FT8";
    QVERIFY (spotOf ("CQ SP5GDM KO02", rx).isEmpty ());
    rx = q65 ();
    rx.myGrid.clear ();
    QVERIFY (spotOf ("CQ SP5GDM KO02", rx).isEmpty ());
    rx = q65 ();
    rx.myCall.clear ();
    QVERIFY (spotOf ("CQ SP5GDM KO02", rx).isEmpty ());
    rx = q65 ();
    rx.dialHz = 0;
    QVERIFY (spotOf ("CQ SP5GDM KO02", rx).isEmpty ());
  }

  Q_SLOT void jt65NameAndMidnight ()
  {
    Reception const rx {"JT65", 1, 60., 144118000u, "IC8TEM", "JN70CN"};
    auto const q = nbm::livecq::spot (line ("CQ SP5GDM KO02", "2359", '#'), rx, QDateTime {QDate {2026, 12, 30}, QTime {0, 0, 5}, Qt::UTC});
    QCOMPARE (q.queryItemValue ("mode"), QString {"JT65B"});
    QCOMPARE (q.queryItemValue ("utcdatetime"), QString {"2026-12-29T23:59:00Z"});
  }

  Q_SLOT void sendsToTheSite ()
  {
    FakeSite site;
    QVERIFY (site.listen (QHostAddress::LocalHost));
    LocalTransport net {site.serverPort ()};
    Sender s {"NBMODES prova", [] {return false;}, &net, quick ()};
    QVERIFY (s.add (spotOf ("CQ SP5GDM KO02"), 60.));
    QVERIFY (s.add (spotOf ("W7GJ N6NU -15"), 60.));
    QTRY_COMPARE (site.bodies.size (), 2);
    QTRY_COMPARE (s.pending (), 0);
    QCOMPARE (net.asked.at (0), QUrl {"https://livecq.n6nu.org/api/livecq_update"});
    QVERIFY (site.headers.at (0).startsWith ("POST /api/livecq_update "));
    QVERIFY (site.headers.at (0).contains ("application/x-www-form-urlencoded"));
    QVERIFY (site.headers.at (0).contains ("NBMODES prova"));
    QUrlQuery const got {QString::fromUtf8 (site.bodies.at (0))};
    QCOMPARE (got.queryItemValue ("callsign"), QString {"SP5GDM"});
    QCOMPARE (got.queryItemValue ("utcdatetime", QUrl::FullyDecoded), QString {"2026-12-29T08:00:00Z"});
  }

  Q_SLOT void oncePerStationAndPeriod ()
  {
    Sender s {"x", [] {return true;}, nullptr, quick ()};
    QVERIFY (s.add (spotOf ("W7GJ N6NU R-15"), 60.));
    QVERIFY (!s.add (spotOf ("W7GJ N6NU R-15"), 60.));
    QVERIFY (s.add (spotOf ("W7GJ N6NU RR73"), 60.));      // la fine del QSO conta a parte
    QVERIFY (!s.add (spotOf ("W7GJ N6NU 73"), 60.));
    QVERIFY (s.add (nbm::livecq::spot (line ("W7GJ N6NU R-15", "0801"), q65 (), now), 60.));
    QCOMPARE (s.pending (), 3);
    QVERIFY (!s.add (QUrlQuery {}, 60.));
  }

  Q_SLOT void waitsForDecodingAndTx ()
  {
    FakeSite site;
    QVERIFY (site.listen (QHostAddress::LocalHost));
    LocalTransport net {site.serverPort ()};
    bool busy {true};
    Sender s {"x", [&busy] {return busy;}, &net, quick ()};
    s.add (spotOf ("CQ SP5GDM KO02"), 60.);
    QTest::qWait (150);
    QCOMPARE (net.asked.size (), 0);
    busy = false;
    QTRY_COMPARE (site.bodies.size (), 1);
  }

  Q_SLOT void retriesQuietlyThenRecovers ()
  {
    FakeSite site;
    site.status = 500;
    QVERIFY (site.listen (QHostAddress::LocalHost));
    LocalTransport net {site.serverPort ()};
    Sender s {"x", [] {return false;}, &net, quick ()};
    QSignalSpy failed {&s, &Sender::failed};
    QSignalSpy recovered {&s, &Sender::recovered};
    s.add (spotOf ("CQ SP5GDM KO02"), 60.);
    QTRY_COMPARE (site.bodies.size (), 1);
    QTRY_COMPARE (failed.size (), 1);
    QCOMPARE (s.pending (), 1);
    s.add (spotOf ("W7GJ N6NU -15"), 60.);                 // uno spot nuovo non salta l'attesa
    QCOMPARE (site.bodies.size (), 1);
    QTRY_COMPARE (site.bodies.size (), 2);
    site.status = 200;
    QTRY_COMPARE (recovered.size (), 1);
    QTRY_COMPARE (s.pending (), 0);
    QCOMPARE (failed.size (), 1);                          // un avviso solo per tutta la serie
  }

  Q_SLOT void givesUpOnARefusedSpot ()
  {
    FakeSite site;
    site.status = 400;
    QVERIFY (site.listen (QHostAddress::LocalHost));
    LocalTransport net {site.serverPort ()};
    Sender s {"x", [] {return false;}, &net, quick ()};
    s.add (spotOf ("CQ SP5GDM KO02"), 60.);
    QTRY_COMPARE (s.pending (), 0);
    QCOMPARE (site.bodies.size (), 3);
    QTest::qWait (400);
    QCOMPARE (site.bodies.size (), 3);
  }

  Q_SLOT void silentServerTimesOut ()
  {
    FakeSite site;
    site.status = 0;
    QVERIFY (site.listen (QHostAddress::LocalHost));
    LocalTransport net {site.serverPort ()};
    Sender s {"x", [] {return false;}, &net, quick ()};
    QSignalSpy failed {&s, &Sender::failed};
    s.add (spotOf ("CQ SP5GDM KO02"), 60.);
    QTRY_COMPARE (failed.size (), 1);
    site.status = 200;
    QTRY_COMPARE (s.pending (), 0);
  }

  Q_SLOT void queueHasALimitAndClears ()
  {
    auto limits = quick ();
    limits.queue = 3;
    Sender s {"x", [] {return true;}, nullptr, limits};
    for (auto const * m : {"CQ SP5GDM KO02", "CQ N6NU CM87", "CQ W7GJ DN27", "CQ DL6ZG JO21", "CQ ES3RF KO29"})
      QVERIFY2 (s.add (spotOf (m), 60.), m);
    QCOMPARE (s.pending (), 3);
    s.clear ();
    QCOMPARE (s.pending (), 0);
  }

  Q_SLOT void oldSpotsAreDropped ()
  {
    FakeSite site;
    QVERIFY (site.listen (QHostAddress::LocalHost));
    LocalTransport net {site.serverPort ()};
    bool busy {true};
    auto limits = quick ();
    limits.maxAgeMs = 50;
    Sender s {"x", [&busy] {return busy;}, &net, limits};
    s.add (spotOf ("CQ SP5GDM KO02"), 60.);
    QTRY_COMPARE (s.pending (), 0);
    busy = false;
    QTest::qWait (100);
    QCOMPARE (site.bodies.size (), 0);
  }

  Q_SLOT void nothingInTestMode ()
  {
    QStandardPaths::setTestModeEnabled (true);
    Sender s {"x", [] {return true;}, nullptr, quick ()};
    bool const added = s.add (spotOf ("CQ SP5GDM KO02"), 60.);
    QStandardPaths::setTestModeEnabled (false);
    QVERIFY (!added);
    QCOMPARE (s.pending (), 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmLiveCq)

#include "test_nbm_livecq.moc"
