// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 68): protocollo Icom LAN senza radio. Una finta radio (tre QUdpSocket su
// 127.0.0.1) fa la parte della radio: presentazione dei flussi, login con utente e password
// offuscati, gettone, annuncio del modello (IC-705, CI-V A4h), concessione dei flussi, CI-V e audio
// a 48 kHz nei due sensi. Si prova il nucleo (Audio/NbmIcomLan.cpp), mai una radio vera.
#include "Audio/NbmIcomLan.hpp"

#include <QSignalSpy>
#include <QUdpSocket>
#include <QtTest>

#include <vector>

namespace
{
  using namespace nbm;

  quint16 le16 (QByteArray const& p, int o) {return quint16 (quint8 (p.at (o)) | (quint8 (p.at (o + 1)) << 8));}
  quint32 le32 (QByteArray const& p, int o)
  {
    return quint32 (quint8 (p.at (o))) | (quint32 (quint8 (p.at (o + 1))) << 8)
      | (quint32 (quint8 (p.at (o + 2))) << 16) | (quint32 (quint8 (p.at (o + 3))) << 24);
  }
  quint16 be16 (QByteArray const& p, int o) {return quint16 ((quint8 (p.at (o)) << 8) | quint8 (p.at (o + 1)));}
  quint32 be32 (QByteArray const& p, int o)
  {
    return (quint32 (quint8 (p.at (o))) << 24) | (quint32 (quint8 (p.at (o + 1))) << 16)
      | (quint32 (quint8 (p.at (o + 2))) << 8) | quint32 (quint8 (p.at (o + 3)));
  }
  void putLE16 (QByteArray & p, int o, quint16 v) {p[o] = char (v & 0xff); p[o + 1] = char (v >> 8);}
  void putLE32 (QByteArray & p, int o, quint32 v) {for (int i = 0; i < 4; ++i) p[o + i] = char ((v >> (8 * i)) & 0xff);}
  void putBE16 (QByteArray & p, int o, quint16 v) {p[o] = char (v >> 8); p[o + 1] = char (v & 0xff);}
  void putBE32 (QByteArray & p, int o, quint32 v) {for (int i = 0; i < 4; ++i) p[o + i] = char ((v >> (8 * (3 - i))) & 0xff);}

  // la finta radio: risponde come una IC-705 sulla rete
  class FakeRadio : public QObject
  {
    Q_OBJECT

  public:
    QString user {"ic8tem"};
    QString password {"segreta73"};
    bool rejectLogin {false};
    QByteArray radioId {QByteArray::fromHex ("00112233445566778899aabbccddeeff")};
    QByteArray token {QByteArray::fromHex ("a1b2c3d4")};

    struct Stream
    {
      QUdpSocket * sock {nullptr};
      quint32 id {0};
      quint32 client {0};
      quint16 clientPort {0};
      quint16 seq {1};
    } st[3];

    // quanto ha visto
    bool loginSeen {false};
    bool loginCredentialsOk {false};
    bool requestOk {false};
    quint32 rxRate {0};
    quint32 txRate {0};
    int rxCodec {-1};
    bool serialOpened {false};
    QList<QByteArray> civIn;                  // trame CI-V ricevute
    QList<QByteArray> audioIn;                // pacchetti audio ricevuti (interi)
    QByteArray txPcm;                         // audio TX ricomposto

    FakeRadio ()
    {
      for (int i = 0; i < 3; ++i)
        {
          st[i].sock = new QUdpSocket {this};
          st[i].sock->bind (QHostAddress {QHostAddress::LocalHost}, 0);
          st[i].id = 0x52000000u + quint32 (i);
          connect (st[i].sock, &QUdpSocket::readyRead, this, [this, i] {read (i);});
        }
    }

    quint16 port (int i) const {return st[i].sock->localPort ();}

    void send (int i, QByteArray const& p)
    {
      st[i].sock->writeDatagram (p, QHostAddress::LocalHost, st[i].clientPort);
    }

    QByteArray packet (int i, int len, quint16 type, quint16 seq = 0)
    {
      return icomlan::packet (len, type, st[i].id, st[i].client, seq);
    }

    // CI-V verso il programma (sequenza tenuta dalla radio)
    void sendCiv (QByteArray const& civ, int seqOverride = -1)
    {
      QByteArray p = packet (1, 21 + civ.size (), icomlan::Idle, quint16 (seqOverride >= 0 ? seqOverride : st[1].seq++));
      p[16] = char (0xc1);
      putLE16 (p, 17, quint16 (civ.size ()));
      putBE16 (p, 19, 0);
      p.replace (21, civ.size (), civ);
      send (1, p);
    }

    // audio verso il programma: 16 bit LE mono
    QByteArray audioPacket (QVector<qint16> const& samples, quint16 seq)
    {
      int const n = samples.size () * 2;
      QByteArray p = packet (2, 24 + n, icomlan::Idle, seq);
      putBE16 (p, 16, 0x9781);
      putBE16 (p, 18, seq);
      putBE16 (p, 22, quint16 (n));
      for (int k = 0; k < samples.size (); ++k) putLE16 (p, 24 + 2 * k, quint16 (samples[k]));
      return p;
    }

  private:
    void read (int i)
    {
      while (st[i].sock->hasPendingDatagrams ())
        {
          QByteArray d;
          d.resize (int (st[i].sock->pendingDatagramSize ()));
          QHostAddress from;
          quint16 fport = 0;
          st[i].sock->readDatagram (d.data (), d.size (), &from, &fport);
          if (d.size () < 16) continue;
          st[i].clientPort = fport;
          handle (i, d);
        }
    }

    void handle (int i, QByteArray const& p)
    {
      quint16 const type = le16 (p, 4);
      quint32 const sender = be32 (p, 8);
      if (icomlan::AreYouThere == type)
        {
          st[i].client = sender;
          send (i, packet (i, 16, icomlan::IAmHere));
          return;
        }
      if (icomlan::AreYouReady == type)
        {
          send (i, packet (i, 16, icomlan::AreYouReady));
          return;
        }
      if (icomlan::Idle != type || p.size () <= 16) return;
      if (0 == i) control (p);
      else if (1 == i)
        {
          if (0xc0 == quint8 (p.at (16)) && 22 == p.size () && 5 == p.at (21)) serialOpened = true;
          if (0xc1 == quint8 (p.at (16)) && p.size () > 21)
            {
              QByteArray const civ = p.mid (21, le16 (p, 17));
              civIn << civ;
              // la radio risponde alla lettura della frequenza (03) con 14.074.000 Hz
              if (civ == QByteArray::fromHex ("fefea4e003fd"))
                sendCiv (icomlan::civFrame (0xE0, 0xA4, QByteArray::fromHex ("03") + icomlan::bcdFrequency (14074000)));
            }
        }
      else if (2 == i)
        {
          audioIn << p;
          if (p.size () > 24) txPcm.append (p.mid (24, be16 (p, 22)));
        }
    }

    void control (QByteArray const& p)
    {
      int const n = p.size ();
      if (128 == n && 0 == p.at (21))           // login
        {
          loginSeen = true;
          loginCredentialsOk = p.mid (64, 16) == icomlan::passcode (user)
            && p.mid (80, 16) == icomlan::passcode (password)
            && p.mid (96, 7) == "icom-pc";
          quint16 const requestId = le16 (p, 26);
          QByteArray r = packet (0, 96, icomlan::Idle, st[0].seq++);
          putLE16 (r, 26, requestId);
          r.replace (28, 4, token);
          putBE32 (r, 48, rejectLogin || !loginCredentialsOk ? 0xfeffffffu : 0u);
          send (0, r);
          if (rejectLogin || !loginCredentialsOk) return;
          // annuncio della radio: nome e indirizzo CI-V
          QByteArray c = packet (0, 168, icomlan::Idle, st[0].seq++);
          c.replace (66, 16, radioId);
          QByteArray name {"IC-705"};
          c.replace (82, name.size (), name);
          c[148] = char (0xA4);
          send (0, c);
        }
      else if (64 == n && 5 == p.at (21))       // rinnovo del gettone
        {
          QByteArray r = packet (0, 64, icomlan::Idle, st[0].seq++);
          r[20] = 2;
          r[21] = 5;
          putBE16 (r, 22, be16 (p, 22));
          r.replace (26, 6, p.mid (26, 6));
          putLE32 (r, 48, 0);
          send (0, r);
        }
      else if (144 == n && 3 == p.at (21))      // richiesta dei flussi
        {
          rxCodec = quint8 (p.at (114));
          rxRate = be32 (p, 116);
          txRate = be32 (p, 120);
          requestOk = p.mid (32, 16) == radioId && 1 == p.at (112) && 1 == p.at (113) && 4 == p.at (115)
            && be32 (p, 124) != 0 && be32 (p, 128) != 0;
          QByteArray r = packet (0, 144, icomlan::Idle, st[0].seq++);
          r[20] = 3;
          r[21] = 0;
          r.replace (26, 6, p.mid (26, 6));
          r.replace (32, 16, radioId);
          r[96] = 1;
          send (0, r);
        }
    }
  };
}

class TestNbmIcomLan : public QObject
{
  Q_OBJECT

private:
  icomlan::Settings settingsFor (FakeRadio const& radio)
  {
    icomlan::Settings s;
    s.host = "127.0.0.1";
    s.controlPort = radio.port (0);
    s.civPort = radio.port (1);
    s.audioPort = radio.port (2);
    s.user = radio.user;
    s.password = radio.password;
    return s;
  }

  // collega nucleo e finta radio fino a Connected
  bool connectCore (IcomLanCore & core, FakeRadio & radio, QSignalSpy & status)
  {
    core.start (settingsFor (radio));
    for (int t = 0; t < 100 && !core.connected (); ++t) QTest::qWait (50);
    return core.connected () && !status.isEmpty ();
  }

private Q_SLOTS:
  void initTestCase ()
  {
    qRegisterMetaType<nbm::icomlan::Settings> ();
  }

  void passcode_is_16_bytes_from_the_table ()
  {
    auto const p = icomlan::passcode ("A");
    QCOMPARE (p.size (), 16);
    QCOMPARE (quint8 (p.at (0)), quint8 (0x5e));          // 'A' (0x41) -> tabella[0x21]
    for (int i = 1; i < 16; ++i) QCOMPARE (p.at (i), char (0));
    // la posizione si somma al carattere; oltre 126 si torna a 32
    QCOMPARE (quint8 (icomlan::passcode ("~~").at (1)), quint8 (0x47));
    QVERIFY (icomlan::passcode ("abc") != icomlan::passcode ("abd"));
    QVERIFY (icomlan::credentialValid ("ic8tem"));
    QVERIFY (!icomlan::credentialValid (""));
    QVERIFY (!icomlan::credentialValid ("12345678901234567"));
    QVERIFY (!icomlan::credentialValid (QString::fromUtf8 ("pàss")));
  }

  void packet_header_layout ()
  {
    auto const p = icomlan::packet (21, icomlan::Ping, 0x01020304, 0x0a0b0c0d, 0x1234);
    QCOMPARE (p.size (), 21);
    QCOMPARE (le32 (p, 0), quint32 (21));                  // lunghezza little-endian
    QCOMPARE (le16 (p, 4), quint16 (icomlan::Ping));
    QCOMPARE (le16 (p, 6), quint16 (0x1234));
    QCOMPARE (be32 (p, 8), quint32 (0x01020304));         // identificativi big-endian
    QCOMPARE (be32 (p, 12), quint32 (0x0a0b0c0d));
  }

  void civ_frequency_and_frames ()
  {
    QCOMPARE (icomlan::bcdFrequency (14074000), QByteArray::fromHex ("0040071400"));
    QCOMPARE (icomlan::frequencyFromBcd (QByteArray::fromHex ("0040071400"), 0, 5), quint64 (14074000));
    QCOMPARE (icomlan::frequencyFromBcd (icomlan::bcdFrequency (10368100000ull, 6), 0, 6), quint64 (10368100000ull));
    QCOMPARE (icomlan::frequencyFromBcd (QByteArray::fromHex ("0a"), 0, 1), quint64 (0));   // non BCD
    QCOMPARE (icomlan::civFrame (0xA4, 0xE0, QByteArray::fromHex ("1c0001")), QByteArray::fromHex ("fefea4e01c0001fd"));
    QCOMPARE (icomlan::modelName (0xA4), QString {"IC-705"});
    QCOMPARE (icomlan::modelName (0xB6), QString {"IC-7300MK2"});
    QVERIFY (icomlan::modelName (0x01).isEmpty ());
  }

  void host_and_port ()
  {
    QString host;
    int port = 0;
    icomlan::splitHostPort (" 192.168.1.50 ", &host, &port);
    QCOMPARE (host, QString {"192.168.1.50"});
    QCOMPARE (port, 50001);
    icomlan::splitHostPort ("ic705.local:50011", &host, &port);
    QCOMPARE (host, QString {"ic705.local"});
    QCOMPARE (port, 50011);
    icomlan::splitHostPort ("[fe80::1]:50001", &host, &port);
    QCOMPARE (host, QString {"fe80::1"});
    QCOMPARE (port, 50001);
  }

  void password_goes_to_the_secret_store ()
  {
    QMap<QString, QString> keychain;
    icomlan::setSecretStore (
      [&keychain] (QString const& service, QString const& account) {return keychain.value (service + '|' + account);},
      [&keychain] (QString const& service, QString const& account, QString const& secret) {
        keychain.insert (service + '|' + account, secret);
        return true;
      });
    QVERIFY (icomlan::storePassword ("ic8tem", "192.168.1.50", "segreta73"));
    QCOMPARE (keychain.value ("NBMODES-IC8TEM/IcomLAN|ic8tem@192.168.1.50"), QString {"segreta73"});
    QCOMPARE (icomlan::loadPassword ("ic8tem", "192.168.1.50"), QString {"segreta73"});
    // senza portachiavi la password vale solo per la sessione
    icomlan::setSecretStore ({}, {});
    QVERIFY (!icomlan::storePassword ("ic8tem", "10.0.0.2", "altra"));
    QCOMPARE (icomlan::loadPassword ("ic8tem", "10.0.0.2"), QString {"altra"});
  }

  void login_streams_and_model ()
  {
    FakeRadio radio;
    IcomLanCore core;
    QSignalSpy status {&core, &IcomLanCore::status};
    QSignalSpy info {&core, &IcomLanCore::radioInfo};
    QVERIFY (connectCore (core, radio, status));
    QVERIFY (radio.loginSeen);
    QVERIFY (radio.loginCredentialsOk);
    QVERIFY (radio.requestOk);
    QCOMPARE (radio.rxCodec, 4);                           // LPCM 16 bit mono
    QCOMPARE (radio.rxRate, quint32 (48000));
    QCOMPARE (radio.txRate, quint32 (48000));
    QTRY_VERIFY (radio.serialOpened);
    QCOMPARE (info.size (), 1);
    QCOMPARE (info.at (0).at (0).toString (), QString {"IC-705"});
    QCOMPARE (info.at (0).at (1).toInt (), 0xA4);
    QCOMPARE (status.last ().at (1).toInt (), int (IcomLanCore::Connected));
    core.stop ();
    QVERIFY (!core.connected ());
  }

  void wrong_password_is_not_retried ()
  {
    FakeRadio radio;
    radio.password = "un'altra";               // la radio si aspetta questa: il programma ne manda un'altra
    IcomLanCore core;
    QSignalSpy status {&core, &IcomLanCore::status};
    auto s = settingsFor (radio);
    s.password = "sbagliata";
    core.start (s);
    QTRY_VERIFY_WITH_TIMEOUT (!status.isEmpty () && IcomLanCore::Disconnected == status.last ().at (1).toInt (), 5000);
    QVERIFY (status.last ().at (0).toString ().contains ("rejected"));
    QVERIFY (radio.loginSeen);
    QVERIFY (!radio.loginCredentialsOk);
    QTest::qWait (2500);                       // niente nuovo tentativo
    QCOMPARE (status.last ().at (1).toInt (), int (IcomLanCore::Disconnected));
    QVERIFY (!core.connected ());
  }

  void civ_both_ways ()
  {
    FakeRadio radio;
    IcomLanCore core;
    QSignalSpy status {&core, &IcomLanCore::status};
    QSignalSpy civ {&core, &IcomLanCore::civReceived};
    QVERIFY (connectCore (core, radio, status));
    core.sendCiv (icomlan::civFrame (0xA4, 0xE0, QByteArray::fromHex ("03")));
    QTRY_VERIFY (!radio.civIn.isEmpty ());
    QCOMPARE (radio.civIn.first (), QByteArray::fromHex ("fefea4e003fd"));
    QTRY_COMPARE (civ.size (), 1);
    auto const reply = civ.first ().first ().toByteArray ();
    QCOMPARE (reply, QByteArray::fromHex ("fefee0a4030040071400fd"));
    QCOMPARE (icomlan::frequencyFromBcd (reply, 5, 5), quint64 (14074000));
    // PTT via CAT: 1C 00 01
    core.sendCiv (icomlan::civFrame (0xA4, 0xE0, QByteArray::fromHex ("1c0001")));
    QTRY_COMPARE (radio.civIn.size (), 2);
    QCOMPARE (radio.civIn.last (), QByteArray::fromHex ("fefea4e01c0001fd"));
  }

  void rx_audio_in_order_even_if_packets_swap ()
  {
    FakeRadio radio;
    IcomLanCore core;
    QSignalSpy status {&core, &IcomLanCore::status};
    QVERIFY (connectCore (core, radio, status));
    QVector<qint16> a (960), b (960), c (960);
    for (int k = 0; k < 960; ++k)
      {
        a[k] = qint16 (k);
        b[k] = qint16 (1000 + k);
        c[k] = qint16 (-2000 - k);
      }
    radio.send (2, radio.audioPacket (a, 10));
    QTest::qWait (50);
    radio.send (2, radio.audioPacket (c, 12));            // arriva prima del 11
    QTest::qWait (20);
    radio.send (2, radio.audioPacket (b, 11));
    std::vector<qint16> got;
    QTRY_VERIFY ([&] {
        qint16 buf[4096];
        int const n = core.readRxAudio (buf, 4096);
        got.insert (got.end (), buf, buf + n);
        return got.size () >= 2880;
      } ());
    QCOMPARE (int (got.size ()), 2880);
    QCOMPARE (got[0], qint16 (0));
    QCOMPARE (got[959], qint16 (959));
    QCOMPARE (got[960], qint16 (1000));                    // 11 rimesso al suo posto
    QCOMPARE (got[1920], qint16 (-2000));
    QCOMPARE (got[2879], qint16 (-2959));
  }

  void tx_audio_only_when_keyed ()
  {
    FakeRadio radio;
    IcomLanCore core;
    QSignalSpy status {&core, &IcomLanCore::status};
    QVERIFY (connectCore (core, radio, status));
    std::vector<qint16> tone (4800);
    for (int k = 0; k < 4800; ++k) tone[size_t (k)] = qint16 (k % 2000 - 1000);
    // senza PTT niente audio alla radio
    core.writeTxAudio (tone.data (), int (tone.size ()));
    QTest::qWait (150);
    QVERIFY (radio.audioIn.isEmpty ());
    // con il PTT: si scarta il vecchio, poi pacchetti da 1364 + 556 byte ogni 20 ms
    core.setTxKeyed (true);
    QVERIFY (core.txKeyed ());
    QCOMPARE (core.txQueued (), 0);
    core.writeTxAudio (tone.data (), int (tone.size ()));
    QTRY_VERIFY_WITH_TIMEOUT (radio.txPcm.size () >= 4800 * 2, 3000);
    QCOMPARE (be16 (radio.audioIn.first (), 16), quint16 (0x8000));
    QCOMPARE (radio.audioIn.first ().size (), 24 + 1364);
    QCOMPARE (radio.audioIn.at (1).size (), 24 + 556);
    QCOMPARE (be16 (radio.audioIn.at (1), 18), quint16 (be16 (radio.audioIn.first (), 18) + 1));
    for (int k = 0; k < 4800; ++k)
      QCOMPARE (qint16 (le16 (radio.txPcm, 2 * k)), tone[size_t (k)]);
    core.setTxKeyed (false);
    QVERIFY (!core.txKeyed ());
  }
};

QTEST_GUILESS_MAIN (TestNbmIcomLan)
#include "test_nbm_icomlan.moc"
