#include <QtTest>
#include <QNetworkDatagram>
#include <QUdpSocket>

#include "Network/MessageClient.hpp"
#include "Network/NbmUdpId.hpp"
#include "Network/NetworkMessage.hpp"
#include "logbook/AdifQso.hpp"

class TestMessageClientAdif final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void sends_jtty_with_current_header ()
  {
    QUdpSocket receiver;
    QVERIFY (receiver.bind (QHostAddress {QHostAddress::LocalHost}, 0));
    MessageClient client {"test-client", "version", "revision", "127.0.0.1",
                          receiver.localPort (), {}, 1};
    QTRY_VERIFY (receiver.hasPendingDatagrams ());
    while (receiver.hasPendingDatagrams ()) receiver.receiveDatagram ();

    auto const time = QDateTime {QDate {2026, 10, 15}, QTime {12, 0}, Qt::UTC};
    auto const record = AdifQso::to_adif ("K1ABC", "FN42", "JTTY", "-10", "-12", time, time,
                                        "20m", {}, {}, "14.080000", "W1AW", "FN31", {}, {},
                                        {}, {}, {}, {}, {}, {}, AdifQso::Contest::None);
    client.logged_ADIF (record);
    QTRY_VERIFY (receiver.hasPendingDatagrams ());
    NetworkMessage::Reader reader {receiver.receiveDatagram ().data ()};
    QCOMPARE (reader.type (), NetworkMessage::LoggedADIF);
    QCOMPARE (reader.id (), QString {"test-client"});
    QByteArray adif;
    reader >> adif;
    QCOMPARE (reader.status (), QDataStream::Ok);
    QCOMPARE (adif, QByteArray {"\n<adif_ver:5>3.1.8\n<programid:6>WSJT-X\n<EOH>\n"}
              + record + " <EOR>");
    QVERIFY (adif.contains ("<mode:4>MFSK <submode:4>JTTY"));
  }

  // IC8TEM-Claude (11/12, IW1DQS: «flusso di dati su porta 2237 con messa a log automatica non giunge a easylog»):
  // nome del client UDP con l'opzione «Presentati come WSJT-X»: stesso suffisso di --rig-name / --test-mode
  void udp_client_id_as_wsjtx ()
  {
    QCOMPARE (nbm::udpClientId ("NBMODES-IC8TEM", false), QString {"NBMODES-IC8TEM"});
    QCOMPARE (nbm::udpClientId ("NBMODES-IC8TEM", true), QString {"WSJT-X"});
    QCOMPARE (nbm::udpClientId ("NBMODES-IC8TEM - IC7300", true), QString {"WSJT-X - IC7300"});
    QCOMPARE (nbm::udpClientId ("NBMODES-IC8TEM - laytest - test", true), QString {"WSJT-X - laytest - test"});
    QCOMPARE (nbm::udpClientId ("NBMODES-COLLAUDO", true), QString {"WSJT-X"});
  }

  // a programma acceso: Close col vecchio nome, heartbeat e QSO registrato (5 e 12) col nome nuovo
  void set_id_switches_logged_qso_to_wsjtx ()
  {
    QUdpSocket receiver;
    QVERIFY (receiver.bind (QHostAddress {QHostAddress::LocalHost}, 0));
    MessageClient client {"NBMODES-IC8TEM", "version", "revision", "127.0.0.1",
                          receiver.localPort (), {}, 1};
    QTRY_VERIFY (receiver.hasPendingDatagrams ());
    while (receiver.hasPendingDatagrams ()) receiver.receiveDatagram ();

    client.set_id (nbm::udpClientId ("NBMODES-IC8TEM", true));
    QCOMPARE (client.id (), QString {"WSJT-X"});
    QTRY_VERIFY (receiver.hasPendingDatagrams ());
    {
      NetworkMessage::Reader close {receiver.receiveDatagram ().data ()};
      QCOMPARE (close.type (), NetworkMessage::Close);
      QCOMPARE (close.id (), QString {"NBMODES-IC8TEM"});
    }
    QTRY_VERIFY (receiver.hasPendingDatagrams ());
    {
      NetworkMessage::Reader heartbeat {receiver.receiveDatagram ().data ()};
      QCOMPARE (heartbeat.type (), NetworkMessage::Heartbeat);
      QCOMPARE (heartbeat.id (), QString {"WSJT-X"});
    }
    while (receiver.hasPendingDatagrams ()) receiver.receiveDatagram ();   // eventuale InhibitStatus

    auto const time = QDateTime {QDate {2026, 12, 11}, QTime {12, 0}, Qt::UTC};
    client.qso_logged (time, "K1ABC", "FN42", 14074000, "FT8", "-10", "-12", "100", "", "", time,
                       "", "IC8TEM", "JN70", "", "", "", "", "", "");
    client.logged_ADIF ("<call:5>K1ABC <mode:3>FT8");
    // gli heartbeat periodici (ogni 15 s, se il PC e' lento) non contano
    int seen {0};
    while (seen != 3)
      {
        QTRY_VERIFY (receiver.hasPendingDatagrams ());
        NetworkMessage::Reader reader {receiver.receiveDatagram ().data ()};
        QCOMPARE (reader.id (), QString {"WSJT-X"});
        if (reader.type () == NetworkMessage::QSOLogged) seen |= 1;
        else if (reader.type () == NetworkMessage::LoggedADIF) seen |= 2;
        else QCOMPARE (reader.type (), NetworkMessage::Heartbeat);
      }

    // stesso nome: niente Close (al massimo un heartbeat periodico, sempre col nome nuovo)
    client.set_id ("WSJT-X");
    QTest::qWait (100);
    while (receiver.hasPendingDatagrams ())
      {
        NetworkMessage::Reader reader {receiver.receiveDatagram ().data ()};
        QCOMPARE (reader.type (), NetworkMessage::Heartbeat);
        QCOMPARE (reader.id (), QString {"WSJT-X"});
      }
  }
};

QTEST_GUILESS_MAIN (TestMessageClientAdif)
#include "test_message_client_adif.moc"
