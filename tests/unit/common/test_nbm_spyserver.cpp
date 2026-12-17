// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7): sorgente SpyServer senza Airspy. Un finto SpyServer (QTcpServer su 127.0.0.1)
// aspetta HELLO, risponde con DEVICE_INFO e CLIENT_SYNC e, acceso il flusso, manda un tono in I/Q int16 alla
// decimazione chiesta. Si controllano i comandi ricevuti, il campionamento scelto, il tono dopo IqChannel, il
// centro portato dentro i limiti di un server che non si lascia comandare, la riconnessione e che start() non
// blocchi quando il server non c'e'.
#include "Audio/NbmSpyServer.hpp"
#include "lib/nbm_iqchan.hpp"

#include <QBuffer>
#include <QElapsedTimer>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QtTest>
#include <cmath>
#include <cstring>

using namespace nbm;

namespace
{
  double constexpr Pi = 3.14159265358979323846;

  void put32 (QByteArray& b, quint32 v)
  {
    for (int i = 0; i < 4; ++i) b.append (char (v >> (8 * i) & 0xff));
  }

  quint32 get32 (QByteArray const& b, int at)
  {
    auto const * u = reinterpret_cast<unsigned char const *> (b.constData () + at);
    return quint32 (u[0]) | quint32 (u[1]) << 8 | quint32 (u[2]) << 16 | quint32 (u[3]) << 24;
  }

  QByteArray message (quint32 type, QByteArray const& body, quint32 flags = 0, quint32 seq = 0)
  {
    QByteArray m;
    put32 (m, spyserver::ProtocolVersion);
    put32 (m, type | flags << 16);
    put32 (m, type >= 100 ? spyserver::StreamTypeIq : 0);
    put32 (m, seq);
    put32 (m, quint32 (body.size ()));
    return m + body;
  }

  QByteArray int16Tone (double rate, double hz, qint64& k, int pairs)
  {
    QByteArray b;
    b.reserve (4 * pairs);
    for (int i = 0; i < pairs; ++i, ++k)
      {
        double const ph = 2 * Pi * hz * double (k) / rate;
        auto const re = qint16 (std::lround (8000 * std::cos (ph)));
        auto const im = qint16 (std::lround (8000 * std::sin (ph)));
        b.append (char (quint16 (re) & 0xff)).append (char (quint16 (re) >> 8));
        b.append (char (quint16 (im) & 0xff)).append (char (quint16 (im) >> 8));
      }
    return b;
  }

  // finto SpyServer: un client per volta, registra i comandi SET_SETTING, manda un tono a +toneOffset dal centro
  class FakeSpyServer : public QObject
  {
  public:
    FakeSpyServer (quint32 maxRate, double toneOffset) : maxRate_ {maxRate}, tone_ {toneOffset}
    {
      QObject::connect (&server_, &QTcpServer::newConnection, this, [this] {
          while (auto * s = server_.nextPendingConnection ())
            {
              ++accepted;
              if (client_) client_->abort ();
              client_ = s;
              in_.clear ();
              enabled_ = false;
              QObject::connect (s, &QTcpSocket::readyRead, this, [this, s] {
                  in_ += s->readAll ();
                  parse ();
                });
            }
        });
      timer_.setInterval (20);
      QObject::connect (&timer_, &QTimer::timeout, this, [this] {sendBlock ();});
      timer_.start ();
    }

    bool listen (quint16 port = 0) {return server_.listen (QHostAddress::LocalHost, port);}
    quint16 port () const {return server_.serverPort ();}
    void dropClient () {if (client_) client_->abort ();}
    bool has (quint32 setting, quint32 value) const {return settings.contains (qMakePair (setting, value));}
    quint32 last (quint32 setting) const
    {
      for (int i = settings.size () - 1; i >= 0; --i)
        if (settings[i].first == setting) return settings[i].second;
      return 0xffffffffu;
    }

    QList<QPair<quint32, quint32>> settings;
    QByteArray helloBody;
    int accepted {0};
    bool canControl {true};
    bool syncFirst {false};                     // CLIENT_SYNC prima di DEVICE_INFO
    quint32 minIq {0}, maxIq {0};

  private:
    void parse ()
    {
      while (in_.size () >= 8)
        {
          quint32 const cmd = get32 (in_, 0), size = get32 (in_, 4);
          if (in_.size () < int (8 + size)) return;
          QByteArray const body = in_.mid (8, int (size));
          in_.remove (0, int (8 + size));
          if (cmd == spyserver::CmdHello)
            {
              helloBody = body;
              QByteArray info;
              for (quint32 v : {2u, 0x12345678u, maxRate_, maxRate_ * 4 / 5, 9u, 1u, 16u, 1000u, 31000000u, 16u, 0u, 0u}) put32 (info, v);
              QByteArray sync;
              for (quint32 v : {canControl ? 1u : 0u, 5u, 14100000u, 14100000u, 14100000u, minIq, maxIq, minIq, maxIq}) put32 (sync, v);
              if (syncFirst) client_->write (message (spyserver::MsgClientSync, sync));
              client_->write (message (spyserver::MsgDeviceInfo, info));
              if (!syncFirst) client_->write (message (spyserver::MsgClientSync, sync));
            }
          else if (cmd == spyserver::CmdSetSetting && size >= 8)
            {
              settings << qMakePair (get32 (body, 0), get32 (body, 4));
              if (get32 (body, 0) == spyserver::StreamingEnabled) enabled_ = get32 (body, 4) != 0;
            }
        }
    }

    void sendBlock ()
    {
      if (!client_ || client_->state () != QAbstractSocket::ConnectedState || !enabled_) return;
      quint32 const dec = last (spyserver::IqDecimation);
      if (dec > 20) return;
      double const rate = double (maxRate_) / double (1u << dec);
      client_->write (message (spyserver::MsgInt16Iq, int16Tone (rate, tone_, k_, int (rate / 50)), 7u, ++seq_));
    }

    QTcpServer server_;
    QPointer<QTcpSocket> client_;
    QTimer timer_;
    QByteArray in_;
    bool enabled_ {false};
    quint32 maxRate_;
    double tone_;
    qint64 k_ {0};
    quint32 seq_ {0};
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

  spyserver::DeviceInfo device (quint32 maxRate, quint32 stages, quint32 minDec = 0)
  {
    spyserver::DeviceInfo d;
    d.maxRate = maxRate;
    d.decimationStages = stages;
    d.minDecimation = minDec;
    return d;
  }
}

class TestNbmSpyServer : public QObject
{
  Q_OBJECT

private slots:
  void commandsAreLittleEndian ()
  {
    QCOMPARE (spyserver::setSetting (spyserver::IqFrequency, 14074000u),
              QByteArray::fromHex ("02000000" "08000000" "65000000" "90c0d600"));
    auto const h = spyserver::hello ("AB");
    QCOMPARE (h, QByteArray::fromHex ("00000000" "06000000" "a4060002") + "AB");
  }

  void headerDeviceInfoAndSync ()
  {
    auto const m = message (spyserver::MsgInt16Iq, QByteArray (8, '\0'), 0xabcd, 42);
    auto const h = spyserver::parseHeader (m.constData ());
    QCOMPARE (h.type, quint32 (spyserver::MsgInt16Iq));          // bandiere tolte
    QCOMPARE (h.sequence, 42u);
    QCOMPARE (h.bodySize, 8u);
    QVERIFY (spyserver::compatible (h.protocol));
    QVERIFY (!spyserver::compatible (3u << 24));

    QByteArray info;
    for (quint32 v : {1u, 7u, 10000000u, 8000000u, 9u, 3u, 21u, 24000000u, 1800000000u, 12u}) put32 (info, v);
    spyserver::DeviceInfo d;
    QVERIFY (spyserver::parseDeviceInfo (info, &d));             // server vecchio: 10 campi
    QCOMPARE (d.maxRate, 10000000u);
    QCOMPARE (d.maxGainIndex, 21u);
    QCOMPARE (d.minDecimation, 0u);
    QCOMPARE (spyserver::deviceName (d.type), QString {"Airspy R2/Mini"});
    QVERIFY (!spyserver::parseDeviceInfo (info.left (36), &d));

    QByteArray sync;
    for (quint32 v : {0u, 5u, 1u, 2u, 3u, 7000000u, 7300000u}) put32 (sync, v);
    spyserver::ClientSync s;
    QVERIFY (spyserver::parseClientSync (sync, &s));
    QVERIFY (!s.canControl);
    QCOMPARE (s.maxIqCenter, 7300000u);
    QVERIFY (!spyserver::parseClientSync (sync.left (24), &s));
  }

  void decimation ()
  {
    // Airspy HF+: 768 kS/s, 9 stadi -> 48 kS/s e' lo stadio 4
    QCOMPARE (spyserver::pickDecimation (device (768000, 9), 48000), 4);
    QCOMPARE (spyserver::pickDecimation (device (768000, 9), 20000), 5);
    QCOMPARE (spyserver::pickDecimation (device (768000, 9), 1e6), 0);
    // Airspy R2: 10 MS/s -> 78125 (39062 non basta)
    QCOMPARE (spyserver::pickDecimation (device (10000000, 9), 48000), 7);
    QCOMPARE (spyserver::rateFor (device (10000000, 9), 7), 78125.0);
    // pochi stadi: si arriva al piu' basso possibile
    QCOMPARE (spyserver::pickDecimation (device (10000000, 3), 48000), 2);
    // decimazione minima imposta dal server
    QCOMPARE (spyserver::pickDecimation (device (768000, 9, 2), 1e6), 2);
    QCOMPARE (spyserver::pickDecimation (device (768000, 0), 48000), 0);
    QCOMPARE (spyserver::pickDecimation (device (0, 9), 48000), -1);
  }

  // voce 460 (verifica 451 R1-1, R1-2): limiti del campionamento del server e buffer di lettura di ~250 ms
  void rateLimitsAndReadBuffer ()
  {
    QVERIFY (spyserver::rateAcceptable (2000));
    QVERIFY (spyserver::rateAcceptable (48000));
    QVERIFY (spyserver::rateAcceptable (20e6));
    QVERIFY (!spyserver::rateAcceptable (1000));
    QVERIFY (!spyserver::rateAcceptable (20e6 + 10));
    QVERIFY (!spyserver::rateAcceptable (4e9));
    QVERIFY (!spyserver::rateAcceptable (0));
    QVERIFY (!spyserver::rateAcceptable (std::nan ("")));
    // server rotto: 4 GS/s senza stadi -> lo stadio 0 resta fuori dai limiti
    QVERIFY (!spyserver::rateAcceptable (spyserver::rateFor (device (4000000000u, 0),
                                                              spyserver::pickDecimation (device (4000000000u, 0), 48000))));
    QCOMPARE (spyserver::readBufferBytes (48000, spyserver::FormatInt16), qint64 (65536));      // minimo
    QCOMPARE (spyserver::readBufferBytes (2400000, spyserver::FormatInt16), qint64 (2400000));  // 250 ms
    QCOMPARE (spyserver::readBufferBytes (2400000, spyserver::FormatFloat), qint64 (4800000));
    QCOMPARE (spyserver::readBufferBytes (2400000, spyserver::FormatUint8), qint64 (1200000));
    QCOMPARE (spyserver::readBufferBytes (20e6, spyserver::FormatFloat), qint64 (8 << 20));     // massimo
  }

  void clamp ()
  {
    spyserver::ClientSync s;
    spyserver::DeviceInfo d;
    QCOMPARE (spyserver::clampCenter (14074000.4, s, d), 14074000u);
    QCOMPARE (spyserver::clampCenter (0, s, d), 0u);
    s.minIqCenter = 7000000;
    s.maxIqCenter = 7300000;
    QCOMPARE (spyserver::clampCenter (14074000, s, d), 7300000u);
    QCOMPARE (spyserver::clampCenter (3573000, s, d), 7000000u);
    QCOMPARE (spyserver::clampCenter (7074000, s, d), 7074000u);
    // col comando contano i limiti dell'apparecchio, non la finestra attuale: il cambio di banda passa
    s.canControl = true;
    d.minFrequency = 1000;
    d.maxFrequency = 31000000;
    QCOMPARE (spyserver::clampCenter (14074000, s, d), 14074000u);
    QCOMPARE (spyserver::clampCenter (50313000, s, d), 31000000u);
  }

  // revisione: applyDial sposta il centro di min(50 kHz, fs/4) sotto la sintonia; con 50 kHz fissi a 48-78 kS/s
  // il canale restava fuori banda (nessun audio)
  void centerOffsetFitsLowRates ()
  {
    for (double fs : {48000.0, 57000.0, 78125.0, 240000.0})
      {
        double const dial = 14074000;
        IqChannel ok {fs, dial - std::min (50000.0, 0.25 * fs), dial};
        QVERIFY2 (ok.inBand (), qPrintable (QString::number (fs)));
        if (fs < 110000)
          {
            IqChannel old {fs, dial - 50000.0, dial};
            QVERIFY (!old.inBand ());
          }
      }
  }

  void formats ()
  {
    std::vector<std::complex<float>> out;
    QByteArray u8 = QByteArray::fromHex ("00ff8080");
    QCOMPARE (spyserver::toIq (spyserver::MsgUint8Iq, u8, out), 2);
    QCOMPARE (out[0], std::complex<float> (-1.f, 127.f / 128.f));
    QCOMPARE (out[1], std::complex<float> (0.f, 0.f));
    QByteArray s16 = QByteArray::fromHex ("0080" "ff7f");
    QCOMPARE (spyserver::toIq (spyserver::MsgInt16Iq, s16, out), 1);
    QCOMPARE (out[0], std::complex<float> (-1.f, 32767.f / 32768.f));
    QByteArray s24 = QByteArray::fromHex ("000080" "ffffff");
    QCOMPARE (spyserver::toIq (spyserver::MsgInt24Iq, s24, out), 1);
    QCOMPARE (out[0], std::complex<float> (-1.f, -1.f / 8388608.f));
    float const f[] {0.25f, -0.5f};
    QByteArray fl (reinterpret_cast<char const *> (f), 8);
    QCOMPARE (spyserver::toIq (spyserver::MsgFloatIq, fl, out), 1);
    QCOMPARE (out[0], std::complex<float> (0.25f, -0.5f));
    // voce 460 (verifica 451 R1-3): NaN e Inf dal server diventano 0
    float const bad[] {std::nanf (""), INFINITY, -INFINITY, 0.5f};
    QByteArray fb (reinterpret_cast<char const *> (bad), 16);
    QCOMPARE (spyserver::toIq (spyserver::MsgFloatIq, fb, out), 2);
    QCOMPARE (out[0], std::complex<float> (0.f, 0.f));
    QCOMPARE (out[1], std::complex<float> (0.f, 0.5f));
    QCOMPARE (spyserver::toIq (300, fl, out), 0);                  // FFT: ignorato
  }

  // messaggi spezzati a pezzi di 7 byte; poi un corpo enorme = flusso non SpyServer
  void readerSplitsAndRejects ()
  {
    QByteArray all = message (spyserver::MsgPong, {}) + message (spyserver::MsgInt16Iq, QByteArray::fromHex ("0100020003000400"))
      + message (spyserver::MsgUint8Iq, QByteArray::fromHex ("8081"));
    spyserver::MessageReader r;
    QList<QPair<quint32, QByteArray>> got;
    auto sink = [&got] (spyserver::Header const& h, QByteArray const& b) {got << qMakePair (h.type, b);};
    QByteArray pending;                          // come un socket: i byte non letti restano per la volta dopo
    for (int p = 0; p < all.size (); p += 7)
      {
        pending += all.mid (p, 7);
        QBuffer b {&pending};
        QVERIFY (b.open (QIODevice::ReadOnly));
        QVERIFY (r.read (b, sink));
        qint64 const used = b.pos ();
        b.close ();
        pending.remove (0, int (used));
      }
    QVERIFY (pending.isEmpty ());
    QCOMPARE (got.size (), 3);
    QCOMPARE (got[0].first, quint32 (spyserver::MsgPong));
    QVERIFY (got[0].second.isEmpty ());
    QCOMPARE (got[1].second, QByteArray::fromHex ("0100020003000400"));
    QCOMPARE (got[2].first, quint32 (spyserver::MsgUint8Iq));

    QByteArray bad;
    put32 (bad, spyserver::ProtocolVersion);
    put32 (bad, spyserver::MsgInt16Iq);
    put32 (bad, 1);
    put32 (bad, 0);
    put32 (bad, 5u << 20);
    QBuffer b {&bad};
    QVERIFY (b.open (QIODevice::ReadOnly));
    spyserver::MessageReader r2;
    QVERIFY (!r2.read (b, sink));
  }

  void parseDevice_data ()
  {
    QTest::addColumn<QString> ("text");
    QTest::addColumn<bool> ("ok");
    QTest::addColumn<QString> ("host");
    QTest::addColumn<int> ("port");
    QTest::addColumn<double> ("rate");
    QTest::addColumn<int> ("gain");
    QTest::addColumn<int> ("format");
    QTest::newRow ("vuoto") << "" << true << "127.0.0.1" << 5555 << 48000.0 << -1 << int (spyserver::FormatInt16);
    QTest::newRow ("sdr://") << "sdr://airspy.example.org:5556/" << true << "airspy.example.org" << 5556 << 48000.0 << -1 << int (spyserver::FormatInt16);
    QTest::newRow ("opzioni") << "192.168.1.20:5555 rate=96k gain=10, fmt=uint8" << true << "192.168.1.20" << 5555 << 96000.0 << 10 << int (spyserver::FormatUint8);
    QTest::newRow ("ipv6") << "[::1]:5555 fmt=float" << true << "::1" << 5555 << 48000.0 << -1 << int (spyserver::FormatFloat);
    QTest::newRow ("percorso") << "C:\\SDR\\x.wav" << true << "127.0.0.1" << 5555 << 48000.0 << -1 << int (spyserver::FormatInt16);
    QTest::newRow ("rate errato") << "rate=1" << false << "" << 0 << 0.0 << 0 << 0;
    QTest::newRow ("formato errato") << "fmt=mp3" << false << "" << 0 << 0.0 << 0 << 0;
    QTest::newRow ("opzione ignota") << "a:1 ppm=3" << false << "" << 0 << 0.0 << 0 << 0;
    QTest::newRow ("due indirizzi") << "a:1 b:2" << false << "" << 0 << 0.0 << 0 << 0;
  }

  void parseDevice ()
  {
    QFETCH (QString, text);
    QFETCH (bool, ok);
    auto const o = spyserver::parseDevice (text);
    QCOMPARE (o.ok, ok);
    if (!ok)
      {
        QVERIFY (!o.error.isEmpty ());
        return;
      }
    QFETCH (QString, host);
    QFETCH (int, port);
    QFETCH (double, rate);
    QFETCH (int, gain);
    QFETCH (int, format);
    QCOMPARE (o.host, host);
    QCOMPARE (int (o.port), port);
    QCOMPARE (o.rate, rate);
    QCOMPARE (o.gain, gain);
    QCOMPARE (int (o.format), format);
    QCOMPARE (spyserver::sourceLabel ("10.0.0.5"), QString {"SpyServer (Airspy, network) 10.0.0.5:5555"});
  }

  void fakeServerToneCommandsAndReconnect ()
  {
    quint32 const maxRate = 912000;             // 912000 / 16 = 57000: il primo campionamento che basta per 48 kS/s
    double const center = 14074000, toneOff = 3000;
    FakeSpyServer server {maxRate, toneOff};
    QVERIFY (server.listen ());

    std::vector<std::complex<float>> iq;
    QList<double> rates;
    QStringList logs;
    SpyServerClient client;
    client.onSamples = [&] (std::complex<float> const * x, int n) {if (iq.size () < 57000) iq.insert (iq.end (), x, x + n);};
    client.onRate = [&] (double fs) {rates << fs;};
    client.onLog = [&] (QString const& l, bool) {logs << l;};
    auto opt = spyserver::parseDevice (QString {"127.0.0.1:%1 gain=3"}.arg (server.port ()));
    QVERIFY (opt.ok);
    client.start (opt, center);
    QCOMPARE (client.rate (), 48000.0);          // provvisorio, prima di DEVICE_INFO

    QTRY_VERIFY_WITH_TIMEOUT (server.has (spyserver::StreamingEnabled, 1), 5000);
    QVERIFY (server.helloBody.startsWith (QByteArray::fromHex ("a4060002")));
    QVERIFY (server.helloBody.endsWith ("NBMODES-IC8TEM"));
    QVERIFY (server.has (spyserver::StreamingMode, spyserver::StreamTypeIq));
    QVERIFY (server.has (spyserver::IqFormat, spyserver::FormatInt16));
    QVERIFY (server.has (spyserver::IqDecimation, 4));
    QVERIFY (server.has (spyserver::Gain, 3));
    QVERIFY (server.has (spyserver::IqFrequency, quint32 (center)));
    QCOMPARE (rates, QList<double> {57000.0});
    QCOMPARE (client.rate (), 57000.0);

    QTRY_VERIFY_WITH_TIMEOUT (iq.size () >= 57000, 10000);
    QVERIFY (client.streaming ());
    IqChannel ch {57000.0, center, center + toneOff - 1500.0};
    QVERIFY (ch.inBand ());
    std::vector<short> audio;
    ch.process (iq.data (), int (iq.size ()), audio);
    QVERIFY (audio.size () > 40000);
    double const p1500 = goertzel (audio, audio.size () / 2, 1500, 48000);
    double const p1200 = goertzel (audio, audio.size () / 2, 1200, 48000);
    double const p1800 = goertzel (audio, audio.size () / 2, 1800, 48000);
    QVERIFY2 (p1500 > 100 * p1200 && p1500 > 100 * p1800,
              qPrintable (QString {"1500 Hz %1, 1200 Hz %2, 1800 Hz %3"}.arg (p1500).arg (p1200).arg (p1800)));

    client.setCenterHz (14080000);
    QTRY_VERIFY_WITH_TIMEOUT (server.has (spyserver::IqFrequency, 14080000u), 3000);
    QCOMPARE (client.center (), 14080000.0);

    // il server chiude: riconnessione da sola con l'ultima frequenza, senza nuovo cambio di campionamento
    int const before = server.accepted;
    server.settings.clear ();
    server.dropClient ();
    QTRY_VERIFY_WITH_TIMEOUT (server.accepted > before, 8000);
    QTRY_VERIFY_WITH_TIMEOUT (server.has (spyserver::StreamingEnabled, 1), 5000);
    QVERIFY (server.has (spyserver::IqFrequency, 14080000u));
    QCOMPARE (client.connects (), 2);
    QCOMPARE (rates.size (), 1);

    QElapsedTimer t;
    t.start ();
    client.stop ();
    QVERIFY (t.elapsed () < 1000);
  }

  // server che non si lascia comandare, limitato a 7,0-7,3 MHz: centro portato dentro, guadagno non mandato,
  // centro nuovo comunicato alla sorgente
  void serverWithoutControlClampsCenter ()
  {
    FakeSpyServer server {768000, 1000};
    server.canControl = false;
    server.minIq = 7000000;
    server.maxIq = 7300000;
    QVERIFY (server.listen ());
    QList<double> centers;
    QStringList logs;
    SpyServerClient client;
    client.onCenter = [&] (double hz) {centers << hz;};
    client.onLog = [&] (QString const& l, bool) {logs << l;};
    auto opt = spyserver::parseDevice (QString {"127.0.0.1:%1 gain=3"}.arg (server.port ()));
    client.start (opt, 14074000);
    QTRY_VERIFY_WITH_TIMEOUT (server.has (spyserver::StreamingEnabled, 1), 5000);
    QVERIFY (server.has (spyserver::IqFrequency, 7300000u));
    QVERIFY (!server.has (spyserver::Gain, 3));
    QVERIFY (!client.canControl ());
    QTRY_COMPARE_WITH_TIMEOUT (centers, QList<double> {7300000.0}, 2000);
    QCOMPARE (client.center (), 7300000.0);
    QVERIFY (logs.join ('\n').contains ("non lascia comandare"));
    QVERIFY (logs.join ('\n').contains ("fuori dai limiti"));
    // stesso centro chiesto di nuovo: nessuna nuova notifica (niente giri a vuoto con la sorgente)
    client.setCenterHz (14074000);
    QTest::qWait (200);
    QCOMPARE (centers.size (), 1);
    client.setCenterHz (7074000);
    QTRY_VERIFY_WITH_TIMEOUT (server.has (spyserver::IqFrequency, 7074000u), 3000);
    QTRY_COMPARE_WITH_TIMEOUT (centers.size (), 2, 2000);
  }

  // revisione: un server che manda CLIENT_SYNC prima di DEVICE_INFO si configura lo stesso
  void syncBeforeDeviceInfo ()
  {
    FakeSpyServer server {768000, 1000};
    server.syncFirst = true;
    QVERIFY (server.listen ());
    SpyServerClient client;
    client.start (spyserver::parseDevice (QString {"127.0.0.1:%1"}.arg (server.port ())), 7074000);
    QTRY_VERIFY_WITH_TIMEOUT (server.has (spyserver::StreamingEnabled, 1), 5000);
    QVERIFY (server.has (spyserver::IqDecimation, 4));
    QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 3000);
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
    SpyServerClient client;
    QStringList logs;
    client.onLog = [&] (QString const& l, bool) {logs << l;};
    QElapsedTimer t;
    t.start ();
    client.start (spyserver::parseDevice (QString {"127.0.0.1:%1"}.arg (port)), 7074000);
    QVERIFY (t.elapsed () < 500);
    QTRY_VERIFY_WITH_TIMEOUT (logs.join ('\n').contains ("non risponde") || logs.join ('\n').contains ("scaduta"), 8000);   // Windows: rifiuto dopo ~3,7 s
    FakeSpyServer server {768000, 1000};
    QVERIFY (server.listen (port));
    QTRY_VERIFY_WITH_TIMEOUT (server.has (spyserver::StreamingEnabled, 1), 10000);
    QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 3000);
  }
};

QTEST_GUILESS_MAIN (TestNbmSpyServer)
#include "test_nbm_spyserver.moc"
