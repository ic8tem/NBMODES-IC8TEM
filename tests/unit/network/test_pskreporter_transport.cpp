#include <QtTest>

#include <QHostAddress>
#include <QSet>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>

#include "Network/PSKReporter.hpp"
#include "Network/PSKReporterRules.hpp"

namespace
{
  quint16 u16(QByteArray const& bytes, int offset)
  {
    return (static_cast<quint8>(bytes[offset]) << 8)
      | static_cast<quint8>(bytes[offset + 1]);
  }

  QList<quint16> setIds(QByteArray const& payload)
  {
    QList<quint16> ids;
    int offset = 16;
    while (offset + 4 <= payload.size()) {
      auto const length = u16(payload, offset + 2);
      ids.append(u16(payload, offset));
      if (length < 4) {
        break;
      }
      offset += length;
    }
    return ids;
  }

  void verifyReport(QByteArray const& payload, bool includeDescriptors)
  {
    QVERIFY(payload.size() >= 16);
    QCOMPARE(u16(payload, 0), quint16(10));
    QCOMPARE(u16(payload, 2), static_cast<quint16>(payload.size()));

    auto const ids = setIds(payload);
    QVERIFY(ids.contains(quint16(0x50e2)));
    QVERIFY(ids.contains(quint16(0x50e3)));
    QCOMPARE(ids.contains(quint16(2)), includeDescriptors);
    QCOMPARE(ids.contains(quint16(3)), includeDescriptors);
  }

  PSKReporter::Options options(bool useTcpIp, quint16 port)
  {
    return {useTcpIp, QString {}, "MAP65 transport test", "127.0.0.1", port};
  }

  bool addSpots(PSKReporter& reporter, QString const& prefix,
                QStringList& callsigns)
  {
    for (int i = 0; i < 2048; ++i) {
      auto suffixIndex = i;
      QString suffix;
      for (int j = 0; j < 4; ++j) {
        suffix.prepend(QChar {
          static_cast<ushort>('A' + (suffixIndex % 26))});
        suffixIndex /= 26;
      }
      auto const callsign = prefix + QString::number((i / 26) % 10) + suffix;
      if (!reporter.addRemoteStation(
            callsign, "FN20", 50313000u, "Q65-60A", -12,
            QDateTime {{2026, 8, 17}, {12, 0, 0}, Qt::UTC})) {
        return false;
      }
      callsigns.append(callsign);
    }
    return true;
  }

  // voce 522: sopra i 49 MHz ogni spot entra in coda, anche se lo stesso nominativo c'e' gia'
  bool addSpot(PSKReporter& reporter, QString const& callsign)
  {
    return reporter.addRemoteStation(
      callsign, "FN20", 50313000u, "FT8", -12,
      QDateTime {{2026, 12, 19}, {6, 3, 0}, Qt::UTC});
  }

  // porta libera su cui non ascolta nessuno: il collegamento viene rifiutato
  quint16 closedPort()
  {
    QTcpServer server;
    return server.listen(QHostAddress {QHostAddress::LocalHost}, 0)
      ? server.serverPort() : quint16 {0};
  }

#ifdef Q_OS_WIN
  // chiude il socket UDP di questo processo collegato alla porta: lo trova provando i descrittori. Chiude anche gli altri
  // che incontra prima: qui c'e' solo quello del reporter
  bool breakUdpSocketTo(quint16 port)
  {
    for (qintptr descriptor = 4; descriptor < 0x8000; descriptor += 4) {
      QUdpSocket other;
      if (other.setSocketDescriptor(descriptor, QAbstractSocket::ConnectedState)
          && other.peerPort() == port) {
        return true;   // il distruttore lo chiude
      }
    }
    return false;
  }
#endif

  void accountForPayload(QByteArray const& payload, QSet<QString>& remaining)
  {
    for (auto const& callsign : remaining.values()) {
      if (payload.contains(callsign.toUtf8())) {
        remaining.remove(callsign);
      }
    }
  }

  QList<QByteArray> takeCompleteFrames(QByteArray& stream)
  {
    QList<QByteArray> frames;
    while (stream.size() >= 4) {
      auto const length = u16(stream, 2);
      if (length < 16 || stream.size() < length) {
        break;
      }
      frames.append(stream.left(length));
      stream.remove(0, length);
    }
    return frames;
  }
}

class TestPSKReporterTransport final : public QObject
{
  Q_OBJECT

private slots:
  void sendsAllIpfixReportsOverUdp()
  {
    QUdpSocket receiver;
    QVERIFY(receiver.bind(QHostAddress {QHostAddress::LocalHost}, 0));
    // sendReport writes the maximum queue synchronously, before this test
    // begins draining received datagrams.
    receiver.setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption,
                             256 * 1024);

    PSKReporter reporter {options(false, receiver.localPort())};
    reporter.setLocalStation("K1ABC", "FN21", "N/A", "N/A (MAP65)");
    QStringList callsigns;
    QVERIFY(addSpots(reporter, "UA", callsigns));
    QSet<QString> remaining {callsigns.begin(), callsigns.end()};

    reporter.sendReport();
    QList<QByteArray> reports;
    QTRY_VERIFY_WITH_TIMEOUT(([&] {
      while (receiver.hasPendingDatagrams()) {
        QByteArray payload;
        payload.resize(static_cast<int>(receiver.pendingDatagramSize()));
        if (receiver.readDatagram(payload.data(), payload.size())
            != static_cast<qint64>(payload.size())) {
          return false;
        }
        reports.append(payload);
        accountForPayload(payload, remaining);
      }
      return reports.size() > 1 && remaining.isEmpty();
    }()), 5000);

    QVERIFY(reports.size() > 1);
    for (int i = 0; i < reports.size(); ++i) {
      verifyReport(reports.at(i), i == 0);
    }
    reporter.sendReport(true);
  }

  void sendsAllIpfixReportsOverTcp()
  {
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress {QHostAddress::LocalHost}, 0));

    PSKReporter reporter {options(true, server.serverPort())};
    reporter.setLocalStation("K1ABC", "FN21", "N/A", "N/A (MAP65)");
    QTRY_VERIFY_WITH_TIMEOUT(server.hasPendingConnections(), 3000);
    auto *peer = server.nextPendingConnection();
    QVERIFY(peer);

    QStringList callsigns;
    QVERIFY(addSpots(reporter, "TA", callsigns));
    QSet<QString> remaining {callsigns.begin(), callsigns.end()};
    QByteArray stream;
    QList<QByteArray> reports;
    reporter.sendReport();

    QTRY_VERIFY_WITH_TIMEOUT(([&] {
      stream.append(peer->readAll());
      auto const newFrames = takeCompleteFrames(stream);
      for (auto const& frame : newFrames) {
        reports.append(frame);
        accountForPayload(frame, remaining);
      }
      return reports.size() > 1 && remaining.isEmpty();
    }()), 5000);

    QVERIFY(reports.size() > 1);
    for (int i = 0; i < reports.size(); ++i) {
      verifyReport(reports.at(i), i == 0);
    }
    reporter.sendReport(true);
  }

  // IC8TEM-Claude (22/12, voce 522, dal registro di IW2DNI del 19/12): attesa di 30 s dopo il primo errore di rete, 60 s
  // dopo i seguenti; il collegamento riuscito e «Riconnetti» la azzerano
  void waitsAfterNetworkErrors()
  {
    PSKReporterRules::Retry retry;
    QVERIFY(retry.due(0));
    retry.failed(1000);
    QVERIFY(!retry.due(1000));
    QVERIFY(!retry.due(30999));
    QVERIFY(retry.due(31000));
    retry.failed(31000);
    QVERIFY(!retry.due(90999));
    QVERIFY(retry.due(91000));
    retry.failed(91000);
    QVERIFY(!retry.due(150999));
    retry.reset();
    QVERIFY(retry.due(91001));
    retry.failed(200000);
    QVERIFY(!retry.due(229999));
    QVERIFY(retry.due(230000));
  }

  // la riga unica del registro dice quanto serviva prima: quanti, modi, frequenze, nominativi una volta sola
  void summarisesOneSendInOneLine()
  {
    QDateTime const when {{2026, 12, 19}, {6, 3, 0}, Qt::UTC};
    QList<PSKReporterIPFIX::Spot> spots {
      {"JA1ABC", "PM95", -12, 14075210u, "FT8", when},
      {"K1ABC", "FN42", -3, 14074310u, "FT8", when},
      {"DL1ABC", "", 4, 14080900u, "FT4", when},
      {"K1ABC", "FN42", -5, 14076800u, "FT8", when}};
    QCOMPARE(PSKReporterRules::sentLine(spots, 1, 512, 61, 2),
             QString {"mandati 4 spot in 1 pacchetti, 512 byte; FT4: 1 da 14080900 a 14080900 Hz; "
                      "FT8: 3 da 14074310 a 14076800 Hz; 61 ripetuti non mandati; 2 persi, coda piena: JA1ABC K1ABC DL1ABC"});
    QCOMPARE(PSKReporterRules::sentLine({}, 1, 90, 0, 0), QString {"mandati 0 spot in 1 pacchetti, 90 byte"});
    // dopo ore senza rete: riga corta lo stesso
    spots.clear();
    for (int i = 0; i < 2048; ++i) {
      spots.append({QString {"UA%1AAA"}.arg(i), "KO85", -12, 14074000u, "FT8", when});
    }
    auto const line = PSKReporterRules::sentLine(spots, 80, 90000, 0, 0);
    QVERIFY2(line.endsWith(" UA99AAA e altri 1948"), qPrintable(line.right(60)));
    QVERIFY(line.size() < 1200);
  }

  // con il DNS giu' un solo tentativo, non uno per spot (nome vuoto: errore «Host not found» senza domande in rete)
  void looksUpTheHostOnceWhileTheNetworkIsDown()
  {
    auto offline = options(false, 4739);
    offline.destination_host.clear();
    PSKReporter reporter {offline};
    int errors {0};
    connect(&reporter, &PSKReporter::errorOccurred, this, [&errors] {++errors;});
    reporter.setLocalStation("K1ABC", "FN21", "N/A", "N/A");
    QTRY_COMPARE(errors, 1);
    for (int i = 0; i < 20; ++i) {
      QVERIFY(addSpot(reporter, QString {"D%1AAA"}.arg(i)));
      QTest::qWait(10);
    }
    QTest::qWait(200);
    QCOMPARE(errors, 1);

    reporter.retryNow();   // «Riconnetti»
    QVERIFY(addSpot(reporter, "D21AAA"));
    QTRY_COMPARE(errors, 2);
  }

  // gli spot in attesa partono quando la rete torna (prima l'errore vuotava la coda)
  void keepsPendingSpotsUntilTheNetworkIsBack()
  {
    auto const port = closedPort();
    QVERIFY(port);
    PSKReporter reporter {options(true, port)};
    int errors {0};
    int ok {0};
    connect(&reporter, &PSKReporter::errorOccurred, this, [&errors] {++errors;});
    connect(&reporter, &PSKReporter::networkOk, this, [&ok] {++ok;});   // la riga Rete si pulisce
    reporter.setLocalStation("K1ABC", "FN21", "N/A", "N/A");
    QVERIFY(addSpot(reporter, "QA1AAA"));
    QVERIFY(addSpot(reporter, "QA2BBB"));
    QTRY_COMPARE_WITH_TIMEOUT(errors, 1, 15000);
    QCOMPARE(ok, 0);

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress {QHostAddress::LocalHost}, port));
    reporter.reconnect();
    QTRY_VERIFY_WITH_TIMEOUT(server.hasPendingConnections(), 15000);
    auto *peer = server.nextPendingConnection();
    QVERIFY(peer);
    QByteArray stream;
    QTRY_VERIFY_WITH_TIMEOUT(([&] {
      reporter.sendReport();
      stream.append(peer->readAll());
      return stream.contains("QA1AAA") && stream.contains("QA2BBB");
    }()), 5000);
    QVERIFY(ok > 0);
    reporter.sendReport(true);
  }

  // IC8TEM-Claude (22/12, voce 670): radio accesa dopo NBMODES: gli spot partivano senza nominativo e locatore di chi riceve.
  // Senza il nominativo aspettano in coda, poi partono
  void waitsForTheStationCallsign()
  {
    QUdpSocket receiver;
    QVERIFY(receiver.bind(QHostAddress {QHostAddress::LocalHost}, 0));
    PSKReporter reporter {options(false, receiver.localPort())};
    QVERIFY(addSpot(reporter, "QA1AAA"));
    reporter.sendReport();
    QTest::qWait(300);
    reporter.sendReport();
    QTest::qWait(100);
    QVERIFY(!receiver.hasPendingDatagrams());
    reporter.setLocalStation("K1ABC", "FN21", "N/A", "N/A");
    QByteArray received;
    QTRY_VERIFY_WITH_TIMEOUT(([&] {
      reporter.sendReport();
      while (receiver.hasPendingDatagrams()) {
        QByteArray payload;
        payload.resize(static_cast<int>(receiver.pendingDatagramSize()));
        receiver.readDatagram(payload.data(), payload.size());
        received += payload;
      }
      return received.contains("QA1AAA") && received.contains("K1ABC");
    }()), 5000);
    reporter.sendReport(true);
  }

  // rete staccata col collegamento UDP gia' aperto: nessun segnale, solo una scrittura che non riesce. Su Mac e Linux basta
  // la porta chiusa (la prima scrittura fa rifiutare la seconda), su Windows si chiude il socket di nascosto
  void keepsTheSpotsTheNetworkDidNotTake()
  {
    quint16 port {0};
    {
      QUdpSocket probe;
      QVERIFY(probe.bind(QHostAddress {QHostAddress::LocalHost}, 0));
      port = probe.localPort();
    }
    PSKReporter reporter {options(false, port)};
    int ok {0};
    connect(&reporter, &PSKReporter::networkOk, this, [&ok] {++ok;});
    reporter.setLocalStation("K1ABC", "FN21", "N/A", "N/A");
    QVERIFY(addSpot(reporter, "WA1AAA"));
    reporter.sendReport();
    QCOMPARE(ok, 1);
    QTest::qWait(300);
#ifdef Q_OS_WIN
    QVERIFY(breakUdpSocketTo(port));
#endif
    QVERIFY(addSpot(reporter, "WA2BBB"));
    reporter.sendReport();
    QTest::qWait(100);
    QCOMPARE(ok, 1);

    QUdpSocket receiver;
    QVERIFY(receiver.bind(QHostAddress {QHostAddress::LocalHost}, port));
    reporter.retryNow();
    QByteArray received;
    QTRY_VERIFY_WITH_TIMEOUT(([&] {
      reporter.sendReport();
      while (receiver.hasPendingDatagrams()) {
        QByteArray payload;
        payload.resize(static_cast<int>(receiver.pendingDatagramSize()));
        receiver.readDatagram(payload.data(), payload.size());
        received.append(payload);
      }
      return received.contains("WA2BBB");
    }()), 5000);
    QVERIFY(ok > 1);
    reporter.sendReport(true);
  }

  // coda piena: si avvisa una volta sola fino al prossimo invio, non a ogni spot
  void warnsOnceWhenTheQueueIsFull()
  {
    auto offline = options(false, 4739);
    offline.destination_host.clear();
    PSKReporter reporter {offline};
    QStringList callsigns;
    QVERIFY(addSpots(reporter, "FA", callsigns));
    QVERIFY(!addSpot(reporter, "FB1AAA"));
    QVERIFY(addSpot(reporter, "FB2AAA"));
    QVERIFY(addSpot(reporter, "FB3AAA"));
  }

  // la coda che ora resta non deve partire col nominativo o col locatore nuovi
  void neverSendsOldSpotsWithANewStation_data()
  {
    QTest::addColumn<QString>("call");
    QTest::addColumn<QString>("grid");
    QTest::newRow("nominativo") << "K2XYZ" << "FN21";
    QTest::newRow("locatore") << "K1ABC" << "FN42";
  }

  void neverSendsOldSpotsWithANewStation()
  {
    QFETCH(QString, call);
    QFETCH(QString, grid);
    auto const port = closedPort();
    QVERIFY(port);
    PSKReporter reporter {options(true, port)};
    int errors {0};
    connect(&reporter, &PSKReporter::errorOccurred, this, [&errors] {++errors;});
    reporter.setLocalStation("K1ABC", "FN21", "N/A", "N/A");
    QVERIFY(addSpot(reporter, "CA1AAA"));
    QTRY_COMPARE_WITH_TIMEOUT(errors, 1, 15000);
    reporter.setLocalStation(call, grid, "N/A", "N/A");
    QVERIFY(addSpot(reporter, "CA2BBB"));

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress {QHostAddress::LocalHost}, port));
    reporter.reconnect();
    QTRY_VERIFY_WITH_TIMEOUT(server.hasPendingConnections(), 15000);
    auto *peer = server.nextPendingConnection();
    QVERIFY(peer);
    QByteArray stream;
    QTRY_VERIFY_WITH_TIMEOUT(([&] {
      reporter.sendReport();
      stream.append(peer->readAll());
      return stream.contains("CA2BBB");
    }()), 5000);
    QVERIFY(stream.contains(call.toUtf8()));
    QVERIFY(stream.contains(grid.toUtf8()));
    QVERIFY(!stream.contains("CA1AAA"));
    reporter.sendReport(true);
  }
};

QTEST_MAIN(TestPSKReporterTransport)

#include "test_pskreporter_transport.moc"
