// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7): KiwiSDR in audio USB senza un KiwiSDR vero. Un finto KiwiSDR (QWebSocketServer su
// 127.0.0.1) aspetta «SET auth», risponde coi MSG di un KiwiSDR (versione, banda, audio_rate, sample_rate) e, dopo
// «SET AR OK», manda un tono a 1000 Hz in IMA ADPCM (o PCM big-endian). Si controllano: il decodificatore ADPCM contro
// un codificatore scritto qui (stessi campioni, bit per bit, anche a cavallo di due frame), i comandi del modo audio,
// la nuova frequenza, il server pieno (avviso, un tentativo per intervallo), la riconnessione dopo la chiusura (il
// decodificatore riparte da zero con il codificatore), il ritardo scritto a mano e il trucco (2x, 0) attraverso il
// canalizzatore. Connessione, password e rifiuti in generale li prova gia' test_nbm_kiwi_iq (stesso client).
#include "Audio/NbmKiwiIq.hpp"
#include "Audio/NbmKiwiAudio.hpp"
#include "lib/nbm_iqchan.hpp"

#include <QElapsedTimer>
#include <QPointer>
#include <QRegularExpression>
#include <QTimer>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QtTest>
#include <cmath>
#include <complex>
#include <vector>

using namespace nbm;

namespace
{
  double constexpr Pi = 3.14159265358979323846;
  double constexpr KiwiRate = 12001.135;
  double constexpr ToneAmp = 12000 / 32768.0;

  // codificatore IMA ADPCM standard, scritto qui a parte (il programma ha solo il decodificatore)
  class ImaEncoder
  {
  public:
    int encode (int sample)
    {
      static int const step[89] = {
        7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
        107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
        876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
        5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
        27086, 29794, 32767};
      static int const adjust[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
      int diff = sample - prev;
      int code = 0;
      if (diff < 0) {code = 8; diff = -diff;}
      int s = step[index];
      int vp = s >> 3;
      if (diff >= s) {code |= 4; diff -= s; vp += s;}
      s >>= 1;
      if (diff >= s) {code |= 2; diff -= s; vp += s;}
      s >>= 1;
      if (diff >= s) {code |= 1; vp += s;}
      prev += (code & 8) ? -vp : vp;
      prev = std::min (32767, std::max (-32768, prev));
      index = std::min (88, std::max (0, index + adjust[code & 7]));
      return code;
    }
    int prev {0};
    int index {0};
  };

  // n campioni (pari) di tono -> ADPCM; recon: i campioni che un decodificatore giusto deve ridare
  QByteArray adpcmTone (ImaEncoder& enc, double rate, double hz, qint64& k, int n, std::vector<int> * recon = nullptr)
  {
    QByteArray b;
    for (int i = 0; i < n; i += 2)
      {
        int c[2];
        for (int j = 0; j < 2; ++j, ++k)
          {
            c[j] = enc.encode (int (std::lround (12000 * std::sin (2 * Pi * hz * double (k) / rate))));
            if (recon) recon->push_back (enc.prev);
          }
        b.append (char (c[0] | c[1] << 4));
      }
    return b;
  }

  QByteArray pcmTone (double rate, double hz, qint64& k, int n)
  {
    QByteArray b;
    for (int i = 0; i < n; ++i, ++k)
      {
        auto const v = quint16 (qint16 (std::lround (12000 * std::sin (2 * Pi * hz * double (k) / rate))));
        b.append (char (v >> 8)).append (char (v & 0xff));
      }
    return b;
  }

  // corpo di un SND (senza le 3 lettere): flag, sequenza little-endian, S-meter big-endian, dati
  QByteArray sndBody (quint8 flags, quint32 seq, QByteArray const& data)
  {
    QByteArray f;
    f.append (char (flags));
    for (int i = 0; i < 4; ++i) f.append (char (seq >> (8 * i) & 0xff));
    quint16 const smeter = 1270 - 730;           // -73 dBm
    f.append (char (smeter >> 8)).append (char (smeter & 0xff));
    return f + data;
  }

  // potenza relativa del tono hz (Goertzel) rispetto alla potenza totale; amplitude: ampiezza di picco del tono
  double purity (float const * x, int n, double rate, double hz, double * amplitude = nullptr)
  {
    double const w = 2 * Pi * hz / rate;
    std::complex<double> acc {0, 0};
    double total = 0;
    for (int i = 0; i < n; ++i)
      {
        acc += double (x[i]) * std::polar (1.0, -w * i);
        total += double (x[i]) * x[i];
      }
    double const amp = 2 * std::abs (acc) / n;
    if (amplitude) *amplitude = amp;
    return total > 0 ? (amp * amp / 2) / (total / n) : 0;
  }

  class FakeKiwi : public QObject
  {
  public:
    enum Mode {Normal, Busy, CloseAfter};
    Mode mode {Normal};
    bool compressed {true};
    int closeAfterFrames {12};
    int skipAtFrame {-1};                // solo nella prima connessione: un numero di sequenza saltato (frame perso)
    int connections {0};
    QStringList received;
    QStringList paths;

    FakeKiwi ()
    {
      connect (&server_, &QWebSocketServer::newConnection, this, [this] {
          while (auto * ws = server_.nextPendingConnection ())
            {
              ++connections;
              paths << ws->requestUrl ().path ();
              ws->setParent (this);
              current_ = ws;
              frames_ = 0;
              enc_ = ImaEncoder {};                  // il codificatore riparte da zero a ogni connessione
              connect (ws, &QWebSocket::textMessageReceived, this, [this, ws] (QString const& t) {onText (ws, t);});
              connect (ws, &QWebSocket::disconnected, this, [this, ws] {
                  if (current_ == ws) audio_.stop ();
                  ws->deleteLater ();
                });
            }
        });
      audio_.setInterval (30);
      connect (&audio_, &QTimer::timeout, this, [this] {sendAudio ();});
    }

    bool listen () {return server_.listen (QHostAddress::LocalHost, 0);}
    quint16 port () const {return server_.serverPort ();}
    void close () {server_.close ();}
    int countStarting (QString const& prefix) const
    {
      int n = 0;
      for (auto const& r : received) if (r.startsWith (prefix)) ++n;
      return n;
    }
    QString last (QString const& prefix) const
    {
      for (int i = received.size () - 1; i >= 0; --i) if (received[i].startsWith (prefix)) return received[i];
      return {};
    }

  private:
    void msg (QWebSocket * ws, QByteArray const& text) {ws->sendBinaryMessage ("MSG " + text);}

    void onText (QWebSocket * ws, QString const& t)
    {
      received << t;
      if (t.startsWith ("SET auth"))
        {
          msg (ws, "version_maj=1 version_min=560 bandwidth=30000000 freq_offset=0.000");
          if (mode == Busy) {msg (ws, "too_busy=4"); ws->close (); return;}
          msg (ws, "badp=0");
          msg (ws, "audio_init=0 audio_rate=12000 sample_rate=12001.135");
        }
      else if (t.startsWith ("SET AR OK") && ws == current_) audio_.start ();
    }

    void sendAudio ()
    {
      if (!current_) {audio_.stop (); return;}
      if (mode == CloseAfter && frames_ >= closeAfterFrames)
        {
          audio_.stop ();
          current_->close ();
          return;
        }
      int const n = 512;                           // ~43 ms a 12 kHz, un frame ogni 30 ms: meglio in anticipo
      QByteArray const data = compressed ? adpcmTone (enc_, KiwiRate, 1000, k_, n) : pcmTone (KiwiRate, 1000, k_, n);
      if (frames_ == skipAtFrame && connections == 1)
        {
          ++seq_;
          adpcmTone (enc_, KiwiRate, 1000, k_, n);   // il frame perso fa avanzare il codificatore
        }
      current_->sendBinaryMessage ("SND" + sndBody (compressed ? kiwi::FlagCompressed : 0, seq_++, data));
      ++frames_;
    }

    QWebSocketServer server_ {QStringLiteral ("finto KiwiSDR"), QWebSocketServer::NonSecureMode};
    QPointer<QWebSocket> current_;
    QTimer audio_;
    ImaEncoder enc_;
    qint64 k_ {0};
    quint32 seq_ {0};
    int frames_ {0};
  };

  // opzioni del motore «kiwisdr-audio» verso il finto server
  kiwi::Options audioOptions (quint16 port, QString const& extra = {}, int retryMs = kiwi::RetryMs)
  {
    auto o = kiwi::parseDevice (QString {"127.0.0.1:%1 %2"}.arg (port).arg (extra));
    o.audio = true;
    o.retryMs = retryMs;
    return o;
  }

  // parte reale / 2 (il client da' (2x, 0))
  void collect (std::vector<float>& audio, std::complex<float> const * x, int n, bool * imagZero = nullptr)
  {
    for (int i = 0; i < n; ++i)
      {
        audio.push_back (x[i].real () / 2);
        if (imagZero && x[i].imag () != 0.0f) *imagZero = false;
      }
  }
}

class TestNbmKiwiAudio : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void parseDevice ()
  {
    auto o = kiwi::parseDevice ("kiwi.example.org:8074 pwd=Segreto ritardo=1,2 comp=0 agc=0 gain=40");
    QVERIFY (o.ok);
    QCOMPARE (o.host, QString {"kiwi.example.org"});
    QCOMPARE (int (o.port), 8074);
    QCOMPARE (o.password, QString {"Segreto"});
    QCOMPARE (o.delayMs, qint64 {1200});
    QVERIFY (!o.compression);
    QVERIFY (!o.audio);                               // lo mette il motore, non il campo
    QVERIFY (kiwi::parseDevice ("kiwi.example.org comp=1").compression);
    QVERIFY (kiwi::parseDevice ("kiwi.example.org").compression);   // di serie compresso
    QVERIFY (!kiwi::parseDevice ("kiwi.example.org comp=forse").ok);
    // l'etichetta non mostra la password
    QCOMPARE (kiwi::sourceLabel ("kiwi.example.org:8073 pwd=Segreto", true), QString {"KiwiSDR audio kiwi.example.org:8073"});
    QCOMPARE (kiwi::sourceLabel ("kiwi.example.org:8073", false), QString {"KiwiSDR I/Q kiwi.example.org:8073"});
  }

  Q_SLOT void commands ()
  {
    QCOMPARE (kiwi::tuneCommand (14074000.0, true), QString {"SET mod=usb low_cut=100 high_cut=4900 freq=14074.000"});
    QCOMPARE (kiwi::tuneCommand (14076500.0), QString {"SET mod=iq low_cut=-5000 high_cut=5000 freq=14076.500"});
    QCOMPARE (kiwi::authCommand (""), QString {"SET auth t=kiwi p="});
    QCOMPARE (kiwi::authCommand ("abc"), QString {"SET auth t=prot p=abc"});   // come kiwiclient
  }

  // frame audio: PCM big-endian, ADPCM con il decodificatore, scartati quelli I/Q e quelli compressi senza decodificatore
  Q_SLOT void sndAudioFrames ()
  {
    kiwi::SndFrame f;
    std::vector<std::complex<float>> out;
    QVERIFY (kiwi::parseSnd (sndBody (0, 0x01020304, QByteArray::fromHex ("7fff8000fffe0001")), false, &f, out));
    QCOMPARE (f.seq, quint32 {0x01020304});
    QCOMPARE (int (f.smeter), 1270 - 730);
    QCOMPARE (f.pairs, 4);
    QCOMPARE (out[0].real (), 32767 / 32768.0f);
    QCOMPARE (out[1].real (), -1.0f);
    QCOMPARE (out[2].real (), -2 / 32768.0f);
    QCOMPARE (out[3].real (), 1 / 32768.0f);
    QCOMPARE (out[3].imag (), 0.0f);

    ImaEncoder enc;
    qint64 k = 0;
    std::vector<int> recon;
    auto const data = adpcmTone (enc, 12000, 1000, k, 64, &recon);
    kiwi::ImaAdpcm dec;
    QVERIFY (!kiwi::parseSnd (sndBody (kiwi::FlagCompressed, 1, data), false, &f, out));          // senza decodificatore
    QVERIFY (kiwi::parseSnd (sndBody (kiwi::FlagCompressed, 1, data), false, &f, out, &dec));
    QCOMPARE (f.pairs, 64);
    for (int i = 0; i < 64; ++i) QCOMPARE (int (std::lround (out[size_t (i)].real () * 32768.0f)), recon[size_t (i)]);
    QVERIFY (!kiwi::parseSnd (sndBody (kiwi::FlagIq, 2, QByteArray (20, '\0')), false, &f, out, &dec));   // frame I/Q
    QVERIFY (!kiwi::parseSnd (sndBody (kiwi::FlagCompressed, 3, data), true, &f, out, &dec));    // I/Q compresso: no
    QVERIFY (!kiwi::parseSnd (QByteArray (5, '\0'), false, &f, out, &dec));
  }

  // ADPCM confrontato con un tono noto: stessi campioni del codificatore (bit per bit), anche a cavallo di due frame
  // (lo stato continua), e tono a 1000 Hz pulito
  Q_SLOT void adpcmKnownTone ()
  {
    ImaEncoder enc;
    qint64 k = 0;
    std::vector<int> recon;
    auto const a = adpcmTone (enc, 12000, 1000, k, 1024, &recon);
    auto const b = adpcmTone (enc, 12000, 1000, k, 1024, &recon);
    kiwi::ImaAdpcm dec;
    std::vector<float> out;
    dec.decode (reinterpret_cast<unsigned char const *> (a.constData ()), a.size (), out);
    dec.decode (reinterpret_cast<unsigned char const *> (b.constData ()), b.size (), out);
    QCOMPARE (int (out.size ()), 2048);
    for (size_t i = 0; i < out.size (); ++i)
      if (int (std::lround (out[i] * 32768.0f)) != recon[i]) QFAIL (qPrintable (QString {"campione %1 diverso"}.arg (i)));
    // rispetto al tono vero (dopo l'avvio del codificatore): rumore di quantizzazione sotto -25 dB
    double err = 0, sig = 0;
    for (int i = 256; i < 2048; ++i)
      {
        double const t = 12000 * std::sin (2 * Pi * 1000 * i / 12000.0) / 32768.0;
        err += (out[size_t (i)] - t) * (out[size_t (i)] - t);
        sig += t * t;
      }
    QVERIFY2 (10 * std::log10 (sig / err) > 25, qPrintable (QString::number (10 * std::log10 (sig / err))));
    double amp = 0;
    QVERIFY (purity (out.data () + 256, 1536, 12000, 1000, &amp) > 0.98);
    QVERIFY (std::fabs (amp - ToneAmp) < 0.02);
    dec.reset ();
    QCOMPARE (dec.prev (), 0);
    QCOMPARE (dec.index (), 0);
  }

  // audio reale x come complesso (2x, 0) centrato sulla portante: il canalizzatore lo rende come audio USB con la
  // stessa ampiezza di un vero segnale I/Q (analitico) alla stessa frequenza e senza l'immagine (scelta del motore come
  // IqBackend, vedi NbmSdrKiwiAudio.cpp)
  Q_SLOT void realAudioThroughIqChannel ()
  {
    double const fs = KiwiRate, dial = 14074000.0;
    auto run = [fs, dial] (double hz, bool analytic, double * amp) {
        IqChannel ch {fs, dial, dial};
        std::vector<std::complex<float>> in;
        for (int i = 0; i < 2 * int (fs); ++i)
          {
            double const ph = 2 * Pi * hz * i / fs;
            in.push_back (analytic ? std::complex<float> {float (0.3 * std::cos (ph)), float (0.3 * std::sin (ph))}
                                   : std::complex<float> {float (2 * 0.3 * std::cos (ph)), 0.0f});
          }
        std::vector<short> out;
        ch.process (in.data (), int (in.size ()), out);
        std::vector<float> f;
        for (size_t i = 9600; i < out.size (); ++i) f.push_back (out[i] / 32768.0f);
        return f.size () > 40000 ? purity (f.data (), int (f.size ()), 48000, hz, amp) : 0.0;
      };
    QVERIFY ((IqChannel {fs, dial, dial}).inBand ());
    for (double hz : {200.0, 300.0, 500.0, 1000.0, 2500.0, 4000.0})
      {
        double a = 0, r = 0;
        double const pa = run (hz, true, &a);
        double const pr = run (hz, false, &r);
        double const db = 20 * std::log10 (r / a);
        qInfo ("%4.0f Hz: I/Q %.4f (%.2f dB), audio (2x, 0) %.4f, differenza %.2f dB, purezza %.4f %.4f", hz, a,
               20 * std::log10 (a / 0.3), r, db, pa, pr);
        QVERIFY2 (pr > 0.97, qPrintable (QString {"%1 Hz: %2"}.arg (hz).arg (pr)));
        QVERIFY2 (std::fabs (db) < (hz < 500 ? 3.0 : 0.5), qPrintable (QString {"%1 Hz: %2 dB"}.arg (hz).arg (db)));
      }
  }

  Q_SLOT void toneFromFakeServer ()
  {
    FakeKiwi server;
    QVERIFY (server.listen ());
    KiwiIqClient kiwi;
    std::vector<float> audio;
    bool imagZero = true;
    QList<double> rates;
    QStringList notices;
    kiwi.onSamples = [&] (std::complex<float> const * x, int n) {collect (audio, x, n, &imagZero);};
    kiwi.onRate = [&] (double fs) {rates << fs;};
    kiwi.onNotice = [&] (QString const& t) {notices << t;};
    QElapsedTimer t;
    t.start ();
    kiwi.start (audioOptions (server.port ()), 14074000.0);
    QVERIFY (t.elapsed () < 500);                     // start() non aspetta il server
    QTRY_VERIFY_WITH_TIMEOUT (audio.size () > 24000, 15000);
    QCOMPARE (rates, QList<double> {KiwiRate});
    QCOMPARE (kiwi.rate (), KiwiRate);
    QVERIFY (server.paths.value (0).contains (QRegularExpression {"^/\\d+/SND$"}));
    QCOMPARE (server.received.value (0), QString {"SET auth t=kiwi p="});
    QVERIFY (server.received.contains ("SET AR OK in=12000 out=44100"));
    QVERIFY (server.received.contains ("SET compression=1"));
    QVERIFY (server.received.contains ("SET agc=1 hang=0 thresh=-100 slope=6 decay=1000 manGain=50"));
    QCOMPARE (server.last ("SET mod"), QString {"SET mod=usb low_cut=100 high_cut=4900 freq=14074.000"});
    QCOMPARE (server.countStarting ("SET mod=iq"), 0);
    QTRY_VERIFY_WITH_TIMEOUT (server.countStarting ("SET keepalive") >= 2, 5000);
    QVERIFY (imagZero);
    double amp = 0;
    QVERIFY (purity (audio.data () + 2000, 20000, KiwiRate, 1000, &amp) > 0.98);
    QVERIFY2 (std::fabs (amp - ToneAmp) < 0.02, qPrintable (QString::number (amp)));
    QCOMPARE (kiwi.latencyMs (), qint64 {0});        // in audio niente ora GPS: nessun ritardo senza ritardo=
    QVERIFY (!kiwi.gpsLatencyKnown ());
    QVERIFY (notices.isEmpty ());                     // tutto regolare: nessun avviso (nemmeno «niente ora GPS»)
    kiwi.stop ();
  }

  Q_SLOT void pcmWithoutCompression ()
  {
    FakeKiwi server;
    server.compressed = false;
    QVERIFY (server.listen ());
    KiwiIqClient kiwi;
    std::vector<float> audio;
    kiwi.onSamples = [&] (std::complex<float> const * x, int n) {collect (audio, x, n);};
    kiwi.start (audioOptions (server.port (), "comp=0 agc=0 gain=40"), 7074000.0);
    QTRY_VERIFY_WITH_TIMEOUT (audio.size () > 12000, 15000);
    QVERIFY (server.received.contains ("SET compression=0"));
    QVERIFY (server.received.contains ("SET agc=0 hang=0 thresh=-100 slope=6 decay=1000 manGain=40"));
    double amp = 0;
    QVERIFY (purity (audio.data () + 1000, 10000, KiwiRate, 1000, &amp) > 0.99);
    QVERIFY (std::fabs (amp - ToneAmp) < 0.005);
  }

  Q_SLOT void newFrequency ()
  {
    FakeKiwi server;
    QVERIFY (server.listen ());
    KiwiIqClient kiwi;
    QStringList notices;
    kiwi.onNotice = [&] (QString const& t) {notices << t;};
    kiwi.start (audioOptions (server.port ()), 0.0);  // frequenza della radio non ancora nota: si aspetta
    QTest::qWait (300);
    QCOMPARE (server.connections, 0);
    QVERIFY (kiwi.setCenterHz (7074000.0));
    QTRY_COMPARE_WITH_TIMEOUT (server.last ("SET mod"), QString {"SET mod=usb low_cut=100 high_cut=4900 freq=7074.000"}, 5000);
    QVERIFY (kiwi.setCenterHz (7074000.0));           // stessa frequenza: niente comando ripetuto
    QVERIFY (kiwi.setCenterHz (10136000.0));
    QTRY_COMPARE_WITH_TIMEOUT (server.last ("SET mod"), QString {"SET mod=usb low_cut=100 high_cut=4900 freq=10136.000"}, 5000);
    QCOMPARE (server.countStarting ("SET mod"), 2);
    QCOMPARE (kiwi.center (), 10136000.0);
    QVERIFY (notices.isEmpty ());
    QVERIFY (!kiwi.setCenterHz (144174000.0));        // fuori dai 30 MHz: avviso, connessione chiusa, centro di prima
    QVERIFY (!notices.isEmpty ());
    QVERIFY (notices.last ().contains ("144.174"));
    QCOMPARE (kiwi.center (), 10136000.0);
    QCOMPARE (server.countStarting ("SET mod"), 2);
  }

  Q_SLOT void serverFull ()
  {
    int const retry = 3000;                           // margine largo: PC carico durante le compilazioni
    FakeKiwi server;
    server.mode = FakeKiwi::Busy;
    QVERIFY (server.listen ());
    KiwiIqClient kiwi;
    QStringList notices;
    kiwi.onNotice = [&] (QString const& t) {notices << t;};
    kiwi.start (audioOptions (server.port (), {}, retry), 14074000.0);
    QTRY_VERIFY_WITH_TIMEOUT (!notices.isEmpty (), 5000);
    QVERIFY2 (notices.first ().contains ("busy"), qPrintable (notices.first ()));
    QCOMPARE (server.connections, 1);
    QTest::qWait (1500);                              // prima dell'intervallo: nessun nuovo tentativo
    QCOMPARE (server.connections, 1);
    QTRY_COMPARE_WITH_TIMEOUT (server.connections, 2, 5000);
    QVERIFY (!kiwi.gaveUp ());
    QCOMPARE (notices.size (), 1);                    // stesso rifiuto: un avviso solo
    // al massimo un tentativo per intervallo
    QElapsedTimer t;
    t.start ();
    QTest::qWait (4000);
    QVERIFY2 (server.connections <= 2 + int (t.elapsed () / retry) + 1, qPrintable (QString::number (server.connections)));
    kiwi.stop ();
    int const after = server.connections;
    QTest::qWait (2000);
    QCOMPARE (server.connections, after);             // fermato: niente piu' tentativi
  }

  // il server chiude dopo qualche frame: si riconnette e l'audio torna pulito (decodificatore azzerato come il
  // codificatore del server nuovo)
  Q_SLOT void reconnectAfterClose ()
  {
    FakeKiwi server;
    server.mode = FakeKiwi::CloseAfter;
    server.closeAfterFrames = 40;
    QVERIFY (server.listen ());
    KiwiIqClient kiwi;
    std::vector<float> audio;
    kiwi.onSamples = [&] (std::complex<float> const * x, int n) {collect (audio, x, n);};
    kiwi.start (audioOptions (server.port (), {}, 1000), 14074000.0);
    QTRY_VERIFY_WITH_TIMEOUT (server.connections >= 2, 10000);
    size_t const before = audio.size ();
    QVERIFY (before > 15000);
    QTRY_VERIFY_WITH_TIMEOUT (audio.size () > before + 12000, 10000);
    QVERIFY (kiwi.connects () >= 2);
    QCOMPARE (server.countStarting ("SET auth"), server.connections);
    double amp = 0;
    QVERIFY (purity (audio.data () + before + 500, 10000, KiwiRate, 1000, &amp) > 0.98);
    QVERIFY2 (std::fabs (amp - ToneAmp) < 0.02, qPrintable (QString::number (amp)));
  }

  // frame perso in ADPCM: il decodificatore sarebbe fuori passo, si riconnette e l'audio torna pulito
  Q_SLOT void gapReconnects ()
  {
    FakeKiwi server;
    server.skipAtFrame = 10;
    QVERIFY (server.listen ());
    KiwiIqClient kiwi;
    std::vector<float> audio;
    QStringList logs;
    kiwi.onSamples = [&] (std::complex<float> const * x, int n) {collect (audio, x, n);};
    kiwi.onLog = [&] (QString const& l, bool) {logs << l;};
    kiwi.start (audioOptions (server.port (), {}, 1000), 14074000.0);
    QTRY_VERIFY_WITH_TIMEOUT (server.connections >= 2, 10000);
    QVERIFY (logs.filter ("ADPCM").size () == 1);
    QCOMPARE (kiwi.lostFrames (), 1);
    size_t const before = audio.size ();
    QTRY_VERIFY_WITH_TIMEOUT (audio.size () > before + 12000, 10000);
    QVERIFY (purity (audio.data () + before + 500, 10000, KiwiRate, 1000) > 0.98);
    QCOMPARE (server.connections, 2);
  }

  // ritardo= a mano: avviso oltre 2 s e ritardo dato cosi' com'e' (in audio non c'e' l'ora GPS)
  Q_SLOT void writtenDelay ()
  {
    KiwiIqClient kiwi;
    QStringList notices;
    kiwi.onNotice = [&] (QString const& t) {notices << t;};
    kiwi.start (audioOptions (1, "ritardo=2,5"), 0.0);   // nessuna connessione: frequenza non nota
    QCOMPARE (kiwi.latencyMs (), qint64 {2500});
    QCOMPARE (notices.size (), 1);
    QVERIFY (notices.first ().contains ("2.5"));
    kiwi.stop ();
    notices.clear ();
    kiwi.start (audioOptions (1, "ritardo=0,8"), 0.0);
    QCOMPARE (kiwi.latencyMs (), qint64 {800});
    QVERIFY (notices.isEmpty ());
    kiwi.stop ();
  }
};

QTEST_GUILESS_MAIN (TestNbmKiwiAudio)
#include "test_nbm_kiwi_audio.moc"
