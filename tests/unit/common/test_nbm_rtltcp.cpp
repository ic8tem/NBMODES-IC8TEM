// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, S4): sorgente SDR rtl_tcp senza chiavetta. Un finto server rtl_tcp (QTcpServer su
// 127.0.0.1) manda l'intestazione "RTL0" e un tono sintetico in I/Q a 8 bit senza segno; si controllano i
// comandi ricevuti dal server, il tono alla frequenza audio attesa dopo IqChannel, la riconnessione e che
// start() non blocchi quando il server non c'e'.
#include "Audio/NbmRtlTcp.hpp"
#include "lib/nbm_iqchan.hpp"

#include <QBuffer>
#include <QElapsedTimer>
#include <QMutex>
#include <QMutexLocker>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QtTest>
#include <cmath>

using namespace nbm;

namespace
{
  double constexpr Pi = 3.14159265358979323846;

  // finto rtl_tcp: un client per volta, registra i comandi, manda un tono a +toneOffset dal centro
  class FakeRtlTcp : public QObject
  {
  public:
    explicit FakeRtlTcp (quint32 rate, double toneOffset) : rate_ {rate}, tone_ {toneOffset}
    {
      QObject::connect (&server_, &QTcpServer::newConnection, this, [this] {
          while (auto * s = server_.nextPendingConnection ())
            {
              ++accepted;
              if (client_) client_->abort ();
              client_ = s;
              QByteArray h {"RTL0"};
              h += rtltcp::command (0, 5).mid (1);       // R820T
              h += rtltcp::command (0, 29).mid (1);      // 29 guadagni
              s->write (h);
              QObject::connect (s, &QTcpSocket::readyRead, this, [this, s] {
                  received += s->readAll ();
                });
            }
        });
      timer_.setInterval (20);
      QObject::connect (&timer_, &QTimer::timeout, this, [this] {sendBlock ();});
    }

    bool listen (quint16 port = 0) {return server_.listen (QHostAddress::LocalHost, port);}
    quint16 port () const {return server_.serverPort ();}
    void stopListening () {server_.close ();}
    void startTone () {timer_.start ();}
    void dropClient () {if (client_) client_->abort ();}

    // comandi completi ricevuti (5 byte ciascuno)
    QList<QPair<int, quint32>> commands () const
    {
      QList<QPair<int, quint32>> out;
      for (int i = 0; i + 5 <= received.size (); i += 5)
        {
          auto const * u = reinterpret_cast<unsigned char const *> (received.constData () + i);
          out << qMakePair (int (u[0]), quint32 (u[1]) << 24 | quint32 (u[2]) << 16 | quint32 (u[3]) << 8 | quint32 (u[4]));
        }
      return out;
    }
    bool hasCommand (int cmd, quint32 param) const {return commands ().contains (qMakePair (cmd, param));}

    QByteArray received;
    int accepted {0};

  private:
    void sendBlock ()
    {
      if (!client_ || client_->state () != QAbstractSocket::ConnectedState) return;
      int const n = int (rate_ / 50);
      QByteArray b (2 * n, '\0');
      for (int i = 0; i < n; ++i, ++k_)
        {
          double const ph = 2 * Pi * tone_ * double (k_) / rate_;
          b[2 * i] = char (std::lround (127.5 + 0.5 * 127.5 * std::cos (ph)));
          b[2 * i + 1] = char (std::lround (127.5 + 0.5 * 127.5 * std::sin (ph)));
        }
      client_->write (b);
    }

    QTcpServer server_;
    QPointer<QTcpSocket> client_;
    QTimer timer_;
    quint32 rate_;
    double tone_;
    qint64 k_ {0};
  };

  double goertzel (std::vector<short> const& x, size_t from, double f, double fs)
  {
    double const w = 2 * Pi * f / fs, c = 2 * std::cos (w);
    double s1 = 0, s2 = 0;
    for (size_t i = from; i < x.size (); ++i)
      {
        double const s0 = x[i] + c * s1 - s2;
        s2 = s1;
        s1 = s0;
      }
    return s1 * s1 + s2 * s2 - c * s1 * s2;
  }

  // tono complesso a 8 bit senza segno (ampiezza meta' scala)
  QByteArray u8Tone (quint32 rate, double hz, int pairs)
  {
    QByteArray b (2 * pairs, '\0');
    for (int k = 0; k < pairs; ++k)
      {
        double const ph = 2 * Pi * hz * k / rate;
        b[2 * k] = char (std::lround (127.5 + 0.5 * 127.5 * std::cos (ph)));
        b[2 * k + 1] = char (std::lround (127.5 + 0.5 * 127.5 * std::sin (ph)));
      }
    return b;
  }

  // rotazione media fra campioni successivi (rad): positiva = frequenza sopra il centro
  double meanStep (std::vector<std::complex<float>> const& x, size_t from)
  {
    std::complex<double> acc {0, 0};
    for (size_t i = from + 1; i < x.size (); ++i) acc += std::complex<double> (x[i]) * std::conj (std::complex<double> (x[i - 1]));
    return std::arg (acc);
  }
}

class TestNbmRtlTcp : public QObject
{
  Q_OBJECT

private slots:
  void commandIsFiveBytesBigEndian ()
  {
    auto const b = rtltcp::command (rtltcp::SetFrequency, 144174000u);
    QCOMPARE (b.size (), 5);
    QCOMPARE (quint8 (b[0]), quint8 (0x01));
    QCOMPARE (quint8 (b[1]), quint8 (0x08));
    QCOMPARE (quint8 (b[2]), quint8 (0x97));
    QCOMPARE (quint8 (b[3]), quint8 (0xEB));
    QCOMPARE (quint8 (b[4]), quint8 (0xB0));
    auto const ppm = rtltcp::command (rtltcp::SetFreqCorrection, quint32 (qint32 (-3)));
    QCOMPARE (ppm, QByteArray::fromHex ("05fffffffd"));
  }

  void headerAndTuner ()
  {
    quint32 t = 0, g = 0;
    QVERIFY (rtltcp::parseHeader (QByteArray::fromHex ("52544c30000000050000001d"), &t, &g));
    QCOMPARE (t, 5u);
    QCOMPARE (g, 29u);
    QCOMPARE (rtltcp::tunerName (5), QString {"R820T"});
    QVERIFY (!rtltcp::parseHeader (QByteArray::fromHex ("000102030405060708090a0b"), &t, &g));
    QVERIFY (!rtltcp::parseHeader ("RTL0", &t, &g));
  }

  void legalRates ()
  {
    QCOMPARE (rtltcp::legalRate (48000), 240000u);
    QCOMPARE (rtltcp::legalRate (192000), 240000u);
    QCOMPARE (rtltcp::legalRate (250000), 250000u);
    QCOMPARE (rtltcp::legalRate (384000), 960000u);
    QCOMPARE (rtltcp::legalRate (768000), 960000u);
    QCOMPARE (rtltcp::legalRate (2048000), 2048000u);
    QCOMPARE (rtltcp::legalRate (3200000), 3200000u);
    QCOMPARE (rtltcp::legalRate (10e6), 2400000u);
    QCOMPARE (rtltcp::legalRate (0), 240000u);
    QCOMPARE (rtltcp::frequencyParam (-5), 0u);
    QCOMPARE (rtltcp::frequencyParam (5e9), 4294967295u);
    QCOMPARE (rtltcp::frequencyParam (144174000.4), 144174000u);
  }

  void u8Conversion ()
  {
    unsigned char const p[] {0, 255, 127, 128};
    std::complex<float> out[2];
    rtltcp::u8ToIq (p, 2, out);
    QVERIFY (std::fabs (out[0].real () + 1.f) < 1e-6f);
    QVERIFY (std::fabs (out[0].imag () - 1.f) < 1e-6f);
    QVERIFY (std::fabs (out[1].real ()) < 0.01f);
    QVERIFY (std::fabs (out[1].imag ()) < 0.01f);
  }

  void backlogDropKeepsPairsAndRecentData ()
  {
    // 240 kS/s: 480000 byte/s, limite 500 ms = 240000 byte
    QCOMPARE (rtltcp::bytesToDrop (240000, 240000, 500), qint64 (0));
    qint64 const d = rtltcp::bytesToDrop (480001, 240000, 500);
    QVERIFY (d > 0);
    QCOMPARE (d % 2, qint64 (0));
    QVERIFY (480001 - d <= 120001);             // resta al massimo un quarto di secondo
  }

  void parseDevice_data ()
  {
    QTest::addColumn<QString> ("text");
    QTest::addColumn<bool> ("ok");
    QTest::addColumn<QString> ("host");
    QTest::addColumn<int> ("port");
    QTest::addColumn<int> ("gain");
    QTest::addColumn<int> ("ppm");
    QTest::addColumn<bool> ("agc");
    QTest::addColumn<int> ("direct");
    QTest::newRow ("vuoto") << "" << true << "127.0.0.1" << 1234 << -1 << 0 << false << 0;
    QTest::newRow ("indirizzo") << "192.168.1.20:1235" << true << "192.168.1.20" << 1235 << -1 << 0 << false << 0;
    QTest::newRow ("solo host") << "raspberrypi" << true << "raspberrypi" << 1234 << -1 << 0 << false << 0;
    QTest::newRow ("opzioni") << "tcp://10.0.0.5:7373 gain=33.8, ppm=-2;agc=on direct=q" << true << "10.0.0.5" << 7373 << 338 << -2 << true << 2;
    QTest::newRow ("ipv6") << "[::1]:1234 gain=auto" << true << "::1" << 1234 << -1 << 0 << false << 0;
    QTest::newRow ("percorso dll") << "C:\\SDR\\ExtIO_RTL.dll" << true << "127.0.0.1" << 1234 << -1 << 0 << false << 0;
    QTest::newRow ("porta errata") << "127.0.0.1:99999" << false << "" << 0 << 0 << 0 << false << 0;
    QTest::newRow ("opzione ignota") << "127.0.0.1 foo=1" << false << "" << 0 << 0 << 0 << false << 0;
    QTest::newRow ("guadagno errato") << "gain=99" << false << "" << 0 << 0 << 0 << false << 0;
    QTest::newRow ("due indirizzi") << "a:1 b:2" << false << "" << 0 << 0 << 0 << false << 0;
  }

  void parseDevice ()
  {
    QFETCH (QString, text);
    QFETCH (bool, ok);
    auto const o = rtltcp::parseDevice (text);
    QCOMPARE (o.ok, ok);
    if (!ok)
      {
        QVERIFY (!o.error.isEmpty ());
        return;
      }
    QFETCH (QString, host);
    QFETCH (int, port);
    QFETCH (int, gain);
    QFETCH (int, ppm);
    QFETCH (bool, agc);
    QFETCH (int, direct);
    QCOMPARE (o.host, host);
    QCOMPARE (int (o.port), port);
    QCOMPARE (o.gainTenths, gain);
    QCOMPARE (o.ppm, ppm);
    QCOMPARE (o.agc, agc);
    QCOMPARE (o.direct, direct);
  }

  // IC8TEM-Claude (5/12, S4 etichetta): nome leggibile con l'indirizzo, IPv6 tra parentesi, campo errato senza indirizzo
  void sourceLabel ()
  {
    QCOMPARE (rtltcp::sourceLabel (""), QString {"RTL-SDR via network (rtl_tcp) 127.0.0.1:1234"});
    QCOMPARE (rtltcp::sourceLabel ("192.168.1.20:7373 gain=30"), QString {"RTL-SDR via network (rtl_tcp) 192.168.1.20:7373"});
    QCOMPARE (rtltcp::sourceLabel ("[::1]:1235"), QString {"RTL-SDR via network (rtl_tcp) [::1]:1235"});
    QCOMPARE (rtltcp::sourceLabel ("gain=99"), QString {"RTL-SDR via network (rtl_tcp)"});
  }

  // comandi all'avvio, tono al posto giusto, nuova frequenza, riconnessione dopo la caduta del server
  void fakeServerToneAndCommands ()
  {
    quint32 const rate = 240000;
    double const center = 100e6, toneOff = 30000.0;
    FakeRtlTcp server {rate, toneOff};
    QVERIFY (server.listen ());
    server.startTone ();

    QMutex m;
    std::vector<std::complex<float>> iq;
    QStringList logs;
    RtlTcpClient client;
    client.onSamples = [&] (std::complex<float> const * x, int n) {
        QMutexLocker lock {&m};
        if (iq.size () < size_t (rate)) iq.insert (iq.end (), x, x + n);
      };
    client.onLog = [&] (QString const& line) {QMutexLocker lock {&m}; logs << line;};
    auto opt = rtltcp::parseDevice (QString {"127.0.0.1:%1 gain=30 ppm=-3"}.arg (server.port ()));
    QVERIFY (opt.ok);
    client.start (opt, rate, center);

    QTRY_VERIFY_WITH_TIMEOUT (server.commands ().size () >= 6, 5000);
    QVERIFY (server.hasCommand (rtltcp::SetSampleRate, rate));
    QVERIFY (server.hasCommand (rtltcp::SetFreqCorrection, quint32 (qint32 (-3))));
    QVERIFY (server.hasCommand (rtltcp::SetGainMode, 1));
    QVERIFY (server.hasCommand (rtltcp::SetGain, 300));
    QVERIFY (server.hasCommand (rtltcp::SetAgcMode, 0));
    QVERIFY (server.hasCommand (rtltcp::SetFrequency, quint32 (center)));
    QTRY_COMPARE_WITH_TIMEOUT (client.tunerType (), 5u, 5000);

    // un secondo di I/Q (240000 campioni), poi il tono a +30 kHz deve uscire a 1500 Hz di audio USB
    QTRY_VERIFY_WITH_TIMEOUT ([&] {QMutexLocker lock {&m}; return iq.size () >= size_t (rate);} (), 10000);
    std::vector<std::complex<float>> copy;
    {
      QMutexLocker lock {&m};
      copy = iq;
    }
    IqChannel ch {double (rate), center, center + toneOff - 1500.0};
    QVERIFY (ch.inBand ());
    std::vector<short> audio;
    ch.process (copy.data (), int (copy.size ()), audio);
    QVERIFY (audio.size () > 40000);
    size_t const skip = 4800;                    // 100 ms di transitorio dei filtri
    double const p1500 = goertzel (audio, skip, 1500, IqChannel::OutRate);
    double const p1200 = goertzel (audio, skip, 1200, IqChannel::OutRate);
    double const p1800 = goertzel (audio, skip, 1800, IqChannel::OutRate);
    QVERIFY2 (p1500 > 100 * p1200 && p1500 > 100 * p1800,
              qPrintable (QString {"1500 Hz %1, 1200 Hz %2, 1800 Hz %3"}.arg (p1500).arg (p1200).arg (p1800)));

    // nuova frequenza centrale dal thread di chi chiama
    client.setCenterHz (100.1e6);
    QTRY_VERIFY_WITH_TIMEOUT (server.hasCommand (rtltcp::SetFrequency, 100100000u), 3000);

    // il server chiude: il client si riconnette da solo e rimanda i comandi con l'ultima frequenza
    int const before = server.accepted;
    server.received.clear ();
    server.dropClient ();
    QTRY_VERIFY_WITH_TIMEOUT (server.accepted > before, 8000);
    QTRY_VERIFY_WITH_TIMEOUT (server.hasCommand (rtltcp::SetFrequency, 100100000u), 3000);
    QTRY_VERIFY_WITH_TIMEOUT (client.connected (), 3000);
    QCOMPARE (client.connects (), 2);

    QElapsedTimer t;
    t.start ();
    client.stop ();
    QVERIFY (t.elapsed () < 2000);
    QVERIFY (!client.connected ());
  }

  // nessun server: start() torna subito, poi quando il server appare il client si collega da solo
  void startDoesNotBlockAndConnectsLater ()
  {
    quint16 port = 0;
    {
      QTcpServer probe;
      QVERIFY (probe.listen (QHostAddress::LocalHost));
      port = probe.serverPort ();
    }
    QStringList logs;
    QMutex m;
    RtlTcpClient client;                         // dopo logs e m: si ferma prima che spariscano
    client.onLog = [&] (QString const& line) {QMutexLocker lock {&m}; logs << line;};
    rtltcp::Options opt;
    opt.port = port;
    QElapsedTimer t;
    t.start ();
    client.start (opt, 240000, 7.074e6);
    QVERIFY (t.elapsed () < 500);
    QTRY_VERIFY_WITH_TIMEOUT ([&] {QMutexLocker lock {&m}; return logs.join ('\n').contains ("non risponde");} (), 5000);
    QVERIFY (!client.connected ());

    FakeRtlTcp server {240000, 1000.0};
    QVERIFY (server.listen (port));
    QTRY_VERIFY_WITH_TIMEOUT (client.connected (), 8000);
    QTRY_VERIFY_WITH_TIMEOUT (server.hasCommand (rtltcp::SetFrequency, 7074000u), 3000);
    QVERIFY (server.hasCommand (rtltcp::SetGainMode, 0));      // guadagno automatico
    QVERIFY (!server.hasCommand (rtltcp::SetFreqCorrection, 0));
    client.stop ();
  }

  // byte dispari in sospeso e poi uno scarto per ritardo: le coppie restano allineate (tono a +30 kHz,
  // non specchiato a -30 kHz come succederebbe con I e Q scambiati)
  void dropKeepsIqAlignment ()
  {
    quint32 const rate = 240000;
    QByteArray const s = u8Tone (rate, 30000.0, int (rate) * 5 / 2);       // 2,5 s
    rtltcp::StreamReader r;
    r.reset (rate);
    std::vector<std::complex<float>> out;
    auto sink = [&out] (std::complex<float> const * x, int n) {out.insert (out.end (), x, x + n);};
    QByteArray first = QByteArray::fromHex ("52544c30000000050000001d") + s.left (1);
    QBuffer b1 {&first};
    QVERIFY (b1.open (QIODevice::ReadOnly));
    QCOMPARE (r.read (b1, sink, {}, 0), qint64 (13));
    QVERIFY (out.empty ());                      // solo il byte I in sospeso
    QByteArray rest = s.mid (1);
    QBuffer b2 {&rest};
    QVERIFY (b2.open (QIODevice::ReadOnly));
    QCOMPARE (r.read (b2, sink, {}, 0), qint64 (rest.size ()));
    QVERIFY (r.dropped () > 0);
    QCOMPARE (r.dropped () % 2, qint64 (0));
    QVERIFY (out.size () < size_t (s.size () / 2));
    QCOMPARE (r.tuner (), 5u);
    QVERIFY2 (meanStep (out, 1) > 0.7 && meanStep (out, 1) < 0.9, qPrintable (QString::number (meanStep (out, 1))));   // +pi/4
  }

  // server senza intestazione RTL0 e coppie spezzate fra una lettura e l'altra (3 byte per volta)
  void noHeaderAndSplitPairs ()
  {
    quint32 const rate = 240000;
    QByteArray const s = u8Tone (rate, -20000.0, 4000);
    rtltcp::StreamReader r;
    r.reset (rate);
    std::vector<std::complex<float>> out;
    auto sink = [&out] (std::complex<float> const * x, int n) {out.insert (out.end (), x, x + n);};
    QStringList logs;
    for (int p = 0; p < s.size (); p += 3)
      {
        QByteArray piece = s.mid (p, p == 0 ? 12 : 3);
        if (p == 0) p = 9;                       // primi 12 byte, poi 3 alla volta
        QBuffer b {&piece};
        QVERIFY (b.open (QIODevice::ReadOnly));
        r.read (b, sink, [&logs] (QString const& l) {logs << l;}, 0);
      }
    QCOMPARE (int (out.size ()), s.size () / 2);
    std::vector<std::complex<float>> ref (size_t (s.size () / 2));
    rtltcp::u8ToIq (reinterpret_cast<unsigned char const *> (s.constData ()), int (ref.size ()), ref.data ());
    for (size_t i = 0; i < ref.size (); ++i) QCOMPARE (out[i], ref[i]);
    QVERIFY (logs.join ('\n').contains ("intestazione RTL0 assente"));
    QCOMPARE (r.dropped (), qint64 (0));
    QVERIFY (meanStep (out, 1) < -0.4);          // -20 kHz: -pi/6
  }
};

QTEST_GUILESS_MAIN (TestNbmRtlTcp)
#include "test_nbm_rtltcp.moc"
