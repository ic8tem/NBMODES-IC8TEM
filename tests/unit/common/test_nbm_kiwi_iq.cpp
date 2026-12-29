// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7): sorgente KiwiSDR I/Q senza ricevitore. Un finto KiwiSDR (QWebSocketServer su
// 127.0.0.1) aspetta «SET auth», risponde con audio_rate e sample_rate e, arrivato «SET mod=iq … freq=», manda un tono
// in I/Q a 16 bit big-endian con l'ora GPS dei frame spostata di un ritardo finto. Si controllano: indirizzo letto dal
// campo, comandi, tono dopo IqChannel, nuova frequenza, ritardo misurato con l'ora GPS e scritto a mano,
// riconnessione dopo la chiusura e che start() non blocchi quando il server non c'e'. Voce 830: per ogni motivo di chiusura
// si contano i collegamenti (rifiuto: nessun altro finche' l'operatore non conferma; rete caduta: al massimo quattro in tutto).
#include "Audio/AudioStreamClock.hpp"
#include "Audio/NbmKiwiIq.hpp"
#include "lib/nbm_iqchan.hpp"

#include <QDateTime>
#include <QElapsedTimer>
#include <QPointer>
#include <QRegularExpression>
#include <QTimer>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QtTest>
#include <cmath>
#include <cstdlib>

using namespace nbm;

namespace
{
  double constexpr Pi = 3.14159265358979323846;

  void put16be (QByteArray& b, qint16 v)
  {
    b.append (char (quint16 (v) >> 8)).append (char (quint16 (v) & 0xff));
  }

  void put32le (QByteArray& b, quint32 v)
  {
    for (int i = 0; i < 4; ++i) b.append (char (v >> (8 * i) & 0xff));
  }

  // corpo di un SND in I/Q (senza le 3 lettere): flag, sequenza, S-meter, ora GPS, campioni
  QByteArray sndBody (quint8 flags, quint32 seq, quint8 lastGps, quint32 gpssec, quint32 gpsnsec,
                      std::vector<std::complex<double>> const& x, bool littleEndian = false)
  {
    QByteArray b;
    b.append (char (flags | (littleEndian ? kiwi::FlagLittleEndian : 0)));
    put32le (b, seq);
    b.append (char (0x05)).append (char (0x10));
    b.append (char (lastGps)).append (char (0));
    put32le (b, gpssec);
    put32le (b, gpsnsec);
    for (auto const& v : x)
      {
        auto const re = qint16 (std::lround (v.real ())), im = qint16 (std::lround (v.imag ()));
        if (littleEndian)
          {
            b.append (char (quint16 (re) & 0xff)).append (char (quint16 (re) >> 8));
            b.append (char (quint16 (im) & 0xff)).append (char (quint16 (im) >> 8));
          }
        else
          {
            put16be (b, re);
            put16be (b, im);
          }
      }
    return b;
  }

  // finto KiwiSDR: un client per volta
  class FakeKiwi : public QObject
  {
  public:
    explicit FakeKiwi (double toneOffset) : server_ {"fake-kiwi", QWebSocketServer::NonSecureMode}, tone_ {toneOffset}
    {
      QObject::connect (&server_, &QWebSocketServer::newConnection, this, [this] {
          while (auto * s = server_.nextPendingConnection ())
            {
              ++accepted;
              acceptMs << QDateTime::currentMSecsSinceEpoch ();
              paths << s->requestUrl ().path ();
              if (client_) client_->abort ();
              client_ = s;
              streaming_ = false;
              QObject::connect (s, &QWebSocket::textMessageReceived, this, [this, s] (QString const& t) {
                  if (s != client_) return;
                  texts << t;
                  onText (t);
                });
              QObject::connect (s, &QWebSocket::disconnected, s, &QObject::deleteLater);
            }
        });
      timer_.setInterval (20);
      QObject::connect (&timer_, &QTimer::timeout, this, [this] {sendBlock ();});
      timer_.start ();
    }

    bool listen () {return server_.listen (QHostAddress::LocalHost, 0);}
    quint16 port () const {return server_.serverPort ();}
    void drop () {if (client_) client_->abort ();}
    void closeNicely () {if (client_) client_->close ();}
    bool sent (QString const& prefix) const
    {
      for (auto const& t : texts) if (t.startsWith (prefix)) return true;
      return false;
    }
    QString lastWith (QString const& prefix) const
    {
      for (int i = texts.size () - 1; i >= 0; --i) if (texts[i].startsWith (prefix)) return texts[i];
      return {};
    }

    QStringList texts;
    QStringList paths;
    QList<qint64> acceptMs;
    int accepted {0};
    QString password;                  // se non vuota la si pretende
    QString limitMsg;                  // mandato dopo sample_rate (es. «inactivity_timeout=30»)
    QString refuseWith;                // voce 830: al posto dei dati questo messaggio, e il collegamento resta aperto
    bool closeAtAuth {false};          // chiude subito (dopo refuseWith, se c'e')
    int dropAfterBlocks {0};           // la rete cade dopo tanti blocchi, a ogni collegamento
    void tell (QString const& m) {if (client_) client_->sendBinaryMessage (("MSG " + m).toLatin1 ());}
    double sampleRate {12001.135};
    double delayS {0.8};               // ritardo finto della rete: l'ora GPS dei frame e' indietro di tanto
    bool gps {true};
    double freqKHz {0};

  private:
    void onText (QString const& t)
    {
      if (t.startsWith ("SET auth"))
        {
          if (!refuseWith.isEmpty ()) tell (refuseWith);
          if (closeAtAuth) client_->close ();
          if (closeAtAuth || !refuseWith.isEmpty ()) return;
          if (!password.isEmpty () && !t.endsWith ("p=" + password))
            {
              client_->sendBinaryMessage ("MSG badp=1");
              return;                                     // come il vero: si aspetta che il client chiuda
            }
          client_->sendBinaryMessage ("MSG badp=0");
          client_->sendBinaryMessage ("MSG version_maj=1 version_min=550");
          client_->sendBinaryMessage ("MSG audio_rate=12000");
          client_->sendBinaryMessage (QString {"MSG sample_rate=%1"}.arg (sampleRate, 0, 'f', 3).toLatin1 ());
          if (!limitMsg.isEmpty ()) client_->sendBinaryMessage (("MSG " + limitMsg).toLatin1 ());
        }
      else if (t.startsWith ("SET mod=iq"))
        {
          auto const m = QRegularExpression {"freq=([0-9.]+)"}.match (t);
          if (m.hasMatch ()) freqKHz = m.captured (1).toDouble ();
          streaming_ = true;
          blocks_ = 0;
        }
    }

    void sendBlock ()
    {
      if (!client_ || client_->state () != QAbstractSocket::ConnectedState || !streaming_) return;
      if (dropAfterBlocks > 0 && ++blocks_ > dropAfterBlocks) return drop ();
      int const pairs = 240;
      std::vector<std::complex<double>> x (pairs);
      for (int i = 0; i < pairs; ++i, ++k_)
        x[size_t (i)] = std::polar (8000.0, 2 * Pi * tone_ * double (k_) / sampleRate);
      // ora del primo campione: adesso meno il ritardo finto e la durata del blocco, in secondi della settimana GPS
      double const t = QDateTime::currentMSecsSinceEpoch () / 1000.0 - delayS - pairs / sampleRate;
      double const tow = std::fmod (t - 315964800.0 + 18.0, 604800.0);
      quint32 const sec = quint32 (std::floor (tow));
      quint32 const nsec = quint32 ((tow - std::floor (tow)) * 1e9);
      client_->sendBinaryMessage ("SND" + sndBody (kiwi::FlagIq, ++seq_, gps ? 0 : 255, gps ? sec : 0, gps ? nsec : 0, x));
    }

    QWebSocketServer server_;
    QPointer<QWebSocket> client_;
    QTimer timer_;
    bool streaming_ {false};
    int blocks_ {0};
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

  kiwi::Options local (FakeKiwi const& s, QString const& extra = {})
  {
    auto o = kiwi::parseDevice (QString {"127.0.0.1:%1 %2"}.arg (s.port ()).arg (extra));
    o.schemeGiven = true;                     // niente prova wss contro il finto server
    o.retryMs = 600;
    o.reopenMs = 50;                          // di serie 3 s: qui il finto server libera il posto subito
    return o;
  }
}

class TestNbmKiwiIq : public QObject
{
  Q_OBJECT

private slots:
  void init () {kiwi::operatorRetry ();}              // i tentativi valgono per host:porta: ogni prova da zero

  void parseDevice_data ()
  {
    QTest::addColumn<QString> ("text");
    QTest::addColumn<bool> ("ok");
    QTest::addColumn<QString> ("host");
    QTest::addColumn<int> ("port");
    QTest::addColumn<bool> ("tls");
    QTest::addColumn<QString> ("pwd");
    QTest::addColumn<int> ("delay");
    QTest::newRow ("solo host") << "kiwi.example.org" << true << "kiwi.example.org" << 8073 << false << "" << -1;
    QTest::newRow ("porta e pwd") << "kiwi.example.org:8074 pwd=Segreto" << true << "kiwi.example.org" << 8074 << false << "Segreto" << -1;
    QTest::newRow ("ritardo virgola") << "1.2.3.4:8073 ritardo=0,8" << true << "1.2.3.4" << 8073 << false << "" << 800;
    QTest::newRow ("ritardo ms") << "1.2.3.4 ritardo=1500ms" << true << "1.2.3.4" << 8073 << false << "" << 1500;
    QTest::newRow ("indirizzo del browser") << "http://kiwi.example.org:8073/?f=14074usb" << true << "kiwi.example.org" << 8073 << false << "" << -1;
    QTest::newRow ("https senza porta") << "https://kiwi.example.org/" << true << "kiwi.example.org" << 443 << true << "" << -1;
    QTest::newRow ("wss con porta") << "wss://kiwi.example.org:8073" << true << "kiwi.example.org" << 8073 << true << "" << -1;
    QTest::newRow ("porta 443") << "kiwi.example.org:443" << true << "kiwi.example.org" << 443 << true << "" << -1;
    QTest::newRow ("ipv6") << "[::1]:8073" << true << "::1" << 8073 << false << "" << -1;
    QTest::newRow ("mode=iq") << "kiwi.example.org mode=iq agc=0 gain=40" << true << "kiwi.example.org" << 8073 << false << "" << -1;
    QTest::newRow ("vuoto") << "" << false << "" << 0 << false << "" << -1;
    QTest::newRow ("file wav") << "C:\\registrazioni\\iq.wav" << false << "" << 0 << false << "" << -1;
    QTest::newRow ("mode=usb") << "kiwi.example.org mode=usb" << false << "" << 0 << false << "" << -1;
    QTest::newRow ("ritardo troppo") << "kiwi.example.org ritardo=12" << false << "" << 0 << false << "" << -1;
    QTest::newRow ("chiave ignota") << "kiwi.example.org foo=1" << false << "" << 0 << false << "" << -1;
    QTest::newRow ("porta sbagliata") << "kiwi.example.org:99999" << false << "" << 0 << false << "" << -1;
  }

  void parseDevice ()
  {
    QFETCH (QString, text);
    QFETCH (bool, ok);
    auto const o = kiwi::parseDevice (text);
    QCOMPARE (o.ok, ok);
    if (!ok)
      {
        QVERIFY (!o.error.isEmpty ());
        return;
      }
    QFETCH (QString, host);
    QFETCH (int, port);
    QFETCH (bool, tls);
    QFETCH (QString, pwd);
    QFETCH (int, delay);
    QCOMPARE (o.host, host);
    QCOMPARE (int (o.port), port);
    QCOMPARE (o.tls, tls);
    QCOMPARE (o.password, pwd);
    QCOMPARE (int (o.delayMs), delay);
  }

  void labelAndCommands ()
  {
    QCOMPARE (kiwi::sourceLabel ("kiwi.example.org:8074 pwd=Segreto"), QString {"KiwiSDR I/Q kiwi.example.org:8074"});
    auto o = kiwi::parseDevice ("kiwi.example.org");
    QCOMPARE (kiwi::streamUrl (o, false, 1234).toString (), QString {"ws://kiwi.example.org:8073/1234/SND"});
    QCOMPARE (kiwi::streamUrl (o, true, 1234).toString (), QString {"wss://kiwi.example.org:8073/1234/SND"});
    QCOMPARE (kiwi::tuneCommand (14076500.0), QString {"SET mod=iq low_cut=-5000 high_cut=5000 freq=14076.500"});
    QCOMPARE (kiwi::agcCommand (o), QString {"SET agc=1 hang=0 thresh=-100 slope=6 decay=1000 manGain=50"});
    o = kiwi::parseDevice ("kiwi.example.org agc=0 gain=40");
    QCOMPARE (kiwi::agcCommand (o), QString {"SET agc=0 hang=0 thresh=-100 slope=6 decay=1000 manGain=40"});
  }

  void messagesAndRefusals ()
  {
    auto const kv = kiwi::parseMsg (" audio_rate=12000 sample_rate=12001.135  flag");
    QCOMPARE (kv.size (), 3);
    QCOMPARE (kv[0].first, QString {"audio_rate"});
    QCOMPARE (kv[1].second, QString {"12001.135"});
    QCOMPARE (kv[2].first, QString {"flag"});
    QVERIFY (kv[2].second.isEmpty ());
    QCOMPARE (kiwi::refusalOf ("too_busy", "4"), kiwi::Refusal::TooBusy);
    QCOMPARE (kiwi::refusalOf ("badp", "1"), kiwi::Refusal::BadPassword);
    QCOMPARE (kiwi::refusalOf ("badp", "0"), kiwi::Refusal::None);
    QCOMPARE (kiwi::refusalOf ("down", ""), kiwi::Refusal::Down);
    QCOMPARE (kiwi::refusalOf ("redirect", "http://altro"), kiwi::Refusal::Redirect);
    QCOMPARE (kiwi::refusalOf ("audio_rate", "12000"), kiwi::Refusal::None);
    for (auto r : {kiwi::Refusal::TooBusy, kiwi::Refusal::BadPassword, kiwi::Refusal::Down, kiwi::Refusal::Redirect, kiwi::Refusal::TimeLimit})
      QVERIFY (!kiwi::refusalText (r, "x").isEmpty ());
  }

  void sndFrames ()
  {
    std::vector<std::complex<double>> x {{16384, -16384}, {-32768, 32767}, {0, 1}};
    std::vector<std::complex<float>> out;
    kiwi::SndFrame f;
    QVERIFY (kiwi::parseSnd (sndBody (kiwi::FlagIq, 77, 3, 123456, 500000000, x), true, &f, out));
    QCOMPARE (f.pairs, 3);
    QCOMPARE (f.seq, 77u);
    QCOMPARE (f.smeter, quint16 (0x0510));
    QVERIFY (f.gps);
    QCOMPARE (f.gpssec, 123456u);
    QCOMPARE (f.gpsnsec, 500000000u);
    QCOMPARE (out[0], std::complex<float> (0.5f, -0.5f));
    QCOMPARE (out[1].real (), -1.f);
    QVERIFY (std::fabs (out[1].imag () - 32767.f / 32768.f) < 1e-6f);
    // stessi campioni in little-endian (bandiera 0x80)
    QVERIFY (kiwi::parseSnd (sndBody (kiwi::FlagIq, 78, 3, 123456, 0, x, true), true, &f, out));
    QCOMPARE (out[0], std::complex<float> (0.5f, -0.5f));
    // senza GPS (255 = mai) e con ora zero
    QVERIFY (kiwi::parseSnd (sndBody (kiwi::FlagIq, 79, 255, 123456, 0, x), true, &f, out));
    QVERIFY (!f.gps);
    QVERIFY (kiwi::parseSnd (sndBody (kiwi::FlagIq, 80, 0, 0, 0, x), true, &f, out));
    QVERIFY (!f.gps);
    // compresso o troppo corto: scartato
    QVERIFY (!kiwi::parseSnd (sndBody (kiwi::FlagIq | kiwi::FlagCompressed, 81, 0, 1, 0, x), true, &f, out));
    QVERIFY (!kiwi::parseSnd (QByteArray (12, '\0'), true, &f, out));
    // voce 460 (verifica 451 R1-4): frame oltre 64 KB scartato, iq_ non cresce
    std::vector<std::complex<double>> big (size_t (kiwi::MaxSndBytes / 4), {1, 1});
    out.clear ();
    out.shrink_to_fit ();
    QVERIFY (!kiwi::parseSnd (sndBody (kiwi::FlagIq, 82, 0, 1, 0, big), true, &f, out));
    QVERIFY (out.capacity () == 0);
    big.resize (big.size () - 8);
    QVERIFY (kiwi::parseSnd (sndBody (kiwi::FlagIq, 83, 0, 1, 0, big), true, &f, out));
    QCOMPARE (f.pairs, int (big.size ()));
  }

  void gpsLatency ()
  {
    qint64 const now = 1797000000000;                 // dicembre 2026
    double const rate = 12000;
    int const pairs = 240;
    double const delay = 0.8;
    double const first = now / 1000.0 - delay - pairs / rate;
    auto tow = [] (double utc, double leap) {return std::fmod (utc - 315964800.0 + leap, 604800.0);};
    qint64 l = 0;
    // settimana GPS vera (con i 18 s)
    double t = tow (first, 18);
    QVERIFY (kiwi::gpsLatencyMs (now, quint32 (t), quint32 ((t - std::floor (t)) * 1e9), pairs, rate, &l));
    QVERIFY2 (std::llabs (l - 800) <= 1, qPrintable (QString::number (l)));
    // settimana in UTC (senza i 18 s)
    t = tow (first, 0);
    QVERIFY (kiwi::gpsLatencyMs (now, quint32 (t), quint32 ((t - std::floor (t)) * 1e9), pairs, rate, &l));
    QVERIFY (std::llabs (l - 800) <= 1);
    // secondi Unix
    QVERIFY (kiwi::gpsLatencyMs (now, quint32 (first), quint32 ((first - std::floor (first)) * 1e9), pairs, rate, &l));
    QVERIFY (std::llabs (l - 800) <= 1);
    // a cavallo della fine della settimana
    double const sunday = 315964800.0 - 18 + 604800.0 * 2400;     // inizio di una settimana GPS, in UTC
    t = tow (sunday - 0.5, 18);                                     // campioni dell'ultimo mezzo secondo della settimana
    QVERIFY (kiwi::gpsLatencyMs (qint64 ((sunday + 0.5) * 1000), quint32 (t), quint32 ((t - std::floor (t)) * 1e9), 0, rate, &l));
    QVERIFY2 (std::llabs (l - 1000) <= 1, qPrintable (QString::number (l)));
    // ora senza senso (30 s nel futuro, un'ora fa): niente correzione
    t = tow (now / 1000.0 + 30, 18);
    QVERIFY (!kiwi::gpsLatencyMs (now, quint32 (t), 0, pairs, rate, &l));
    t = tow (now / 1000.0 - 3600, 18);
    QVERIFY (!kiwi::gpsLatencyMs (now, quint32 (t), 0, pairs, rate, &l));
    QVERIFY (!kiwi::gpsLatencyMs (now, 0, 0, pairs, rate, &l));
  }

  void delayMedian ()
  {
    kiwi::DelayEstimator e;
    QCOMPARE (e.median (), qint64 (0));
    for (qint64 v : {800, 820, 790, 3000, 810, 805, 50}) e.add (v);
    QCOMPARE (e.median (), qint64 (805));
    for (int i = 0; i < 200; ++i) e.add (1200);
    QCOMPARE (e.count (), kiwi::DelayEstimator::Keep);
    QCOMPARE (e.median (), qint64 (1200));
  }

  // la sorgente (applyDial) mette il centro del KiwiSDR sull'audio (sintonia + 2500 Hz): a 12 kS/s il canale sta in
  // banda solo cosi'; lo spostamento di fs/4 sotto la sintonia (3 kHz) lo lascia fuori (fs/4 va bene solo sopra
  // 19,8 kS/s: |2500 + fs/4| + 2450 < fs/2)
  void lowRateCenterFitsChannel ()
  {
    double const dial = 14074000;
    for (double fs : {12000.0, 12001.135, 20250.0})
      {
        IqChannel ok {fs, dial + 2500.0, dial};
        QVERIFY2 (ok.inBand (), qPrintable (QString::number (fs)));
        IqChannel quarter {fs, dial - std::min (50000.0, 0.25 * fs), dial};
        QCOMPARE (quarter.inBand (), fs > 19800.0);
      }
    // la banda I/Q chiesta al KiwiSDR (+-5 kHz) contiene tutto l'audio 100-4900 Hz
    QVERIFY (2500.0 - 100 <= kiwi::PassHz && 4900 - 2500.0 <= kiwi::PassHz);
  }

  void fakeServerToneFrequencyDelayAndReconnect ()
  {
    double const dial = 14074000, center = dial + 2500, toneRf = dial + 1500;
    FakeKiwi server {toneRf - center};
    server.password = "Segreto";
    QVERIFY (server.listen ());

    std::vector<std::complex<float>> iq;
    QList<double> rates;
    QStringList logs, notices;
    KiwiIqClient client;
    client.onSamples = [&] (std::complex<float> const * x, int n) {if (iq.size () < 36000) iq.insert (iq.end (), x, x + n);};
    client.onRate = [&] (double fs) {rates << fs;};
    client.onLog = [&] (QString const& l, bool) {logs << l;};
    client.onNotice = [&] (QString const& n) {notices << n;};
    client.start (local (server, "pwd=Segreto"), center);
    QCOMPARE (client.rate (), kiwi::NominalRate);    // provvisorio, prima di sample_rate

    QTRY_VERIFY_WITH_TIMEOUT (server.sent ("SET mod=iq"), 5000);
    QCOMPARE (server.paths.size (), 1);
    QVERIFY2 (QRegularExpression {"^/\\d+/SND$"}.match (server.paths[0]).hasMatch (), qPrintable (server.paths[0]));
    QVERIFY (server.sent ("SET auth t=prot p=Segreto"));   // voce 44b, revisione: t=prot con la password (kiwiclient)
    QVERIFY (server.sent ("SET AR OK in=12000 out=44100"));
    QVERIFY (server.sent ("SET agc=1"));
    QVERIFY (server.sent ("SET compression=0"));
    QCOMPARE (server.lastWith ("SET mod=iq"), kiwi::tuneCommand (center));
    QCOMPARE (rates, QList<double> {12001.135});
    QCOMPARE (client.rate (), 12001.135);

    QTRY_VERIFY_WITH_TIMEOUT (iq.size () >= 36000, 10000);
    QVERIFY (client.streaming ());
    IqChannel ch {client.rate (), center, dial};
    QVERIFY (ch.inBand ());
    std::vector<short> audio;
    ch.process (iq.data (), int (iq.size ()), audio);
    QVERIFY (audio.size () > 100000);
    double const p1500 = goertzel (audio, audio.size () / 2, 1500, 48000);
    double const p1200 = goertzel (audio, audio.size () / 2, 1200, 48000);
    double const p1800 = goertzel (audio, audio.size () / 2, 1800, 48000);
    QVERIFY2 (p1500 > 100 * p1200 && p1500 > 100 * p1800,
              qPrintable (QString {"1500 Hz %1, 1200 Hz %2, 1800 Hz %3"}.arg (p1500).arg (p1200).arg (p1800)));

    // ritardo dall'ora GPS: 0,8 s finti piu' la rete locale (pochi ms)
    QTRY_VERIFY_WITH_TIMEOUT (client.gpsLatencyKnown (), 5000);
    QVERIFY2 (client.latencyMs () >= 780 && client.latencyMs () <= 950, qPrintable (QString::number (client.latencyMs ())));
    QVERIFY (notices.isEmpty ());

    // la radio cambia frequenza: nuovo SET mod con la frequenza nuova
    client.setCenterHz (7076500);
    QTRY_COMPARE_WITH_TIMEOUT (server.freqKHz, 7076.5, 3000);
    QCOMPARE (client.center (), 7076500.0);

    // keepalive ogni secondo
    QTRY_VERIFY_WITH_TIMEOUT (server.sent ("SET keepalive"), 8000);

    // il server chiude: riconnessione da sola con l'ultima frequenza, senza nuovo cambio di campionamento
    int const before = server.accepted;
    server.texts.clear ();
    server.freqKHz = 0;
    server.drop ();
    QTRY_VERIFY_WITH_TIMEOUT (server.accepted > before, 5000);
    QTRY_COMPARE_WITH_TIMEOUT (server.freqKHz, 7076.5, 5000);
    QCOMPARE (client.connects (), 2);
    QCOMPARE (rates.size (), 1);

    QElapsedTimer t;
    t.start ();
    client.stop ();
    QVERIFY (t.elapsed () < 1000);
  }

  void manualDelayAndNoGps ()
  {
    FakeKiwi server {1000};
    server.gps = false;
    QVERIFY (server.listen ());
    QStringList notices;
    KiwiIqClient client;
    int samples = 0;
    client.onSamples = [&] (std::complex<float> const *, int n) {samples += n;};
    client.onNotice = [&] (QString const& n) {notices << n;};
    client.start (local (server, "ritardo=1,2"), 14076500);
    QCOMPARE (client.latencyMs (), qint64 (1200));   // subito, prima della connessione
    QTRY_VERIFY_WITH_TIMEOUT (samples > 24000, 8000);
    QCOMPARE (client.latencyMs (), qint64 (1200));
    QVERIFY (!client.gpsLatencyKnown ());
    QVERIFY (notices.isEmpty ());                     // ritardo a mano: niente avviso per l'ora GPS mancante
    client.stop ();

    // senza ritardo a mano e senza GPS: avviso dopo 200 frame, DT non corretto (0)
    KiwiIqClient c2;
    QStringList n2;
    c2.onNotice = [&] (QString const& n) {n2 << n;};
    c2.start (local (server), 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (!n2.isEmpty (), 10000);
    QCOMPARE (c2.latencyMs (), qint64 (0));
    c2.stop ();

    // ritardo a mano oltre 2 s: avviso subito
    KiwiIqClient c3;
    QStringList n3;
    c3.onNotice = [&] (QString const& n) {n3 << n;};
    c3.start (local (server, "ritardo=2.5"), 14076500);
    QCOMPARE (n3.size (), 1);
    c3.stop ();
  }

  void gpsDelayAboveTwoSecondsWarns ()
  {
    FakeKiwi server {1000};
    server.delayS = 2.6;
    QVERIFY (server.listen ());
    QStringList notices;
    KiwiIqClient client;
    client.onNotice = [&] (QString const& n) {notices << n;};
    client.start (local (server), 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (client.gpsLatencyKnown (), 8000);
    QVERIFY (client.latencyMs () >= 2580);
    QTRY_COMPARE_WITH_TIMEOUT (notices.size (), 1, 2000);
    client.stop ();
  }

  // voce 830: la decisione, senza rete
  void afterCloseTable ()
  {
    using kiwi::Refusal;
    for (auto r : {Refusal::TooBusy, Refusal::BadPassword, Refusal::Down, Refusal::Redirect, Refusal::TimeLimit,
                   Refusal::DailyLimit, Refusal::Excluded, Refusal::NoNetwork, Refusal::Closed})
      for (int n = 0; n < 10; ++n) QVERIFY (!kiwi::afterClose (r, n).retry);
    QVERIFY (kiwi::MaxAttempts < 5);                  // al quinto rifiuto il KiwiSDR mette l'indirizzo nella lista nera
    int const waits[] = {15000, 30000, 60000, 120000};
    for (int n = 0; n < kiwi::MaxAttempts; ++n)
      {
        auto const next = kiwi::afterClose (Refusal::None, n);
        QVERIFY (next.retry);
        QCOMPARE (next.waitMs, waits[n]);
      }
    for (int n = kiwi::MaxAttempts; n < 100; ++n) QVERIFY (!kiwi::afterClose (Refusal::None, n).retry);

    QCOMPARE (kiwi::refusalOf ("ip_limit", "30%2C1.2.3.4"), Refusal::DailyLimit);
    QCOMPARE (kiwi::refusalOf ("badp", "0"), Refusal::None);
    QCOMPARE (kiwi::refusalOf ("badp", "1"), Refusal::BadPassword);
    QCOMPARE (kiwi::refusalOf ("badp", "5"), Refusal::Excluded);
    QCOMPARE (kiwi::refusalOf ("password_timeout", ""), Refusal::BadPassword);
    QCOMPARE (kiwi::refusalOf ("badp", "2"), Refusal::Down);       // voce 832: il server si sta ancora avviando
    QCOMPARE (kiwi::refusalOf ("kiwi_kick", "1,You%20were%20kicked!"), Refusal::Closed);
    QCOMPARE (kiwi::refusalOf ("exclusive_use", ""), Refusal::TooBusy);
    QCOMPARE (kiwi::refusalOf ("wb_only", ""), Refusal::TooBusy);
    QVERIFY (kiwi::refusalText (Refusal::DailyLimit, "30,1.2.3.4").contains ("30 min"));
    QVERIFY (!kiwi::refusalText (Refusal::DailyLimit, "30,1.2.3.4").contains ("1.2.3.4"));
  }

  void refusedStaysClosed_data ()
  {
    QTest::addColumn<QString> ("message");            // vuoto: chiude senza dire niente; «+»: lo dice e chiude
    QTest::addColumn<int> ("reason");
    QTest::newRow ("server pieno, chiude lui") << "+too_busy=4" << int (kiwi::Refusal::TooBusy);
    QTest::newRow ("spento, chiude lui") << "+reason_disabled= down=0" << int (kiwi::Refusal::Down);
    QTest::newRow ("limite giornaliero") << "ip_limit=30%2C1.2.3.4" << int (kiwi::Refusal::DailyLimit);
    QTest::newRow ("server pieno") << "too_busy=4" << int (kiwi::Refusal::TooBusy);
    QTest::newRow ("password") << "badp=1" << int (kiwi::Refusal::BadPassword);
    QTest::newRow ("tempo per la password") << "password_timeout" << int (kiwi::Refusal::BadPassword);
    QTest::newRow ("un solo collegamento per indirizzo") << "badp=5" << int (kiwi::Refusal::Excluded);
    QTest::newRow ("spento") << "reason_disabled= down=0" << int (kiwi::Refusal::Down);
    QTest::newRow ("rimando") << "redirect=http%3A%2F%2Faltro.example.org%3A8073" << int (kiwi::Refusal::Redirect);
    QTest::newRow ("cacciato dal gestore") << "kiwi_kick=1%2CYou%20were%20kicked!" << int (kiwi::Refusal::Closed);
    QTest::newRow ("indirizzo escluso") << "" << int (kiwi::Refusal::Excluded);
  }

  // il gestore rifiuta: un collegamento solo, un avviso, e niente altro nemmeno se NBMODES riapre il motore da solo (scheda
  // audio, cambio di modo) o la radio esce dalla gamma e ci torna. Quando l'operatore conferma, si riceve
  void refusedStaysClosed ()
  {
    QFETCH (QString, message);
    QFETCH (int, reason);
    FakeKiwi server {1000};
    server.closeAtAuth = message.isEmpty () || message.startsWith ('+');
    server.refuseWith = message.startsWith ('+') ? message.mid (1) : message;
    QVERIFY (server.listen ());
    QStringList notices;
    int samples = 0;
    KiwiIqClient client;
    client.onSamples = [&] (std::complex<float> const *, int n) {samples += n;};
    client.onNotice = [&] (QString const& n) {notices << n;};
    auto o = local (server);
    o.retryMs = 60;
    client.start (o, 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (client.gaveUp (), 5000);
    QCOMPARE (int (client.lastRefusal ()), reason);
    QCOMPARE (notices.size (), 1);
    QVERIFY (!client.mayReopen ());
    QTest::qWait (700);                               // le quattro attese di prova insieme fanno 430 ms
    QVERIFY (!client.setCenterHz (50313000));
    QVERIFY (client.setCenterHz (14076500));
    QTest::qWait (200);
    client.start (o, 14076500);
    client.start (o, 7076500);
    QTest::qWait (300);
    QVERIFY (client.gaveUp ());
    QCOMPARE (server.accepted, 1);
    QCOMPARE (samples, 0);

    server.refuseWith.clear ();
    server.closeAtAuth = false;
    kiwi::operatorRetry ();
    QVERIFY (client.mayReopen ());
    client.start (o, 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 2400, 5000);
    QCOMPARE (server.accepted, 2);
    client.stop ();
  }

  // il KiwiSDR dice «inactivity_timeout» quando il tempo e' finito, mentre si riceve
  void inactivityStops ()
  {
    FakeKiwi server {1000};
    QVERIFY (server.listen ());
    QStringList notices;
    int samples = 0;
    KiwiIqClient client;
    client.onSamples = [&] (std::complex<float> const *, int n) {samples += n;};
    client.onNotice = [&] (QString const& n) {notices << n;};
    auto o = local (server);
    o.retryMs = 60;
    client.start (o, 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 2400, 5000);
    server.tell ("inactivity_timeout=30");
    server.closeNicely ();
    QTRY_VERIFY_WITH_TIMEOUT (client.gaveUp (), 3000);
    QCOMPARE (client.lastRefusal (), kiwi::Refusal::TimeLimit);
    QCOMPARE (notices, QStringList {kiwi::refusalText (kiwi::Refusal::TimeLimit, "inactivity_timeout=30")});
    QTest::qWait (700);
    QCOMPARE (server.accepted, 1);
    client.stop ();
  }

  // la rete cade ogni volta dopo pochi dati: attese crescenti, quattro collegamenti in tutto, poi fermo con un avviso; chi
  // riapre il motore a meta' strada non ricomincia da capo
  void networkDropsStopBeforeBlacklist ()
  {
    FakeKiwi server {1000};
    server.dropAfterBlocks = 3;
    QVERIFY (server.listen ());
    QStringList notices;
    KiwiIqClient client;
    client.onNotice = [&] (QString const& n) {notices << n;};
    auto o = local (server);
    o.retryMs = 300;
    client.start (o, 14076500);
    QTRY_COMPARE_WITH_TIMEOUT (server.accepted, 2, 5000);
    QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 5000);
    QTRY_VERIFY_WITH_TIMEOUT (!client.streaming (), 5000);
    client.start (o, 14076500);                       // aspetta quello che mancava
    QTRY_VERIFY_WITH_TIMEOUT (client.gaveUp (), 10000);
    QCOMPARE (client.lastRefusal (), kiwi::Refusal::NoNetwork);
    QCOMPARE (notices, QStringList {kiwi::refusalText (kiwi::Refusal::NoNetwork, "4")});
    QCOMPARE (server.accepted, kiwi::MaxAttempts);
    QTest::qWait (3000);
    QCOMPARE (server.accepted, kiwi::MaxAttempts);
    // attese 300, 600 e 1200 ms fra la caduta e il tentativo dopo
    for (int i = 1; i < server.acceptMs.size (); ++i)
      QVERIFY2 (server.acceptMs[i] - server.acceptMs[i - 1] >= (300 << (i - 1)) - 30,
                qPrintable (QString {"%1: %2 ms"}.arg (i).arg (server.acceptMs[i] - server.acceptMs[i - 1])));
    client.stop ();
  }

  // dati per il tempo stabile (di serie un minuto): i tentativi ricominciano da zero, e una caduta ogni tanto non ferma mai
  void stableStreamStartsCountAgain ()
  {
    FakeKiwi server {1000};
    QVERIFY (server.listen ());
    KiwiIqClient client;
    auto o = local (server);
    o.retryMs = 60;
    o.stableMs = 200;
    client.start (o, 14076500);
    for (int i = 1; i <= 7; ++i)
      {
        QTRY_COMPARE_WITH_TIMEOUT (server.accepted, i, 5000);
        QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 5000);
        QTest::qWait (500);
        server.drop ();
      }
    QVERIFY (!client.gaveUp ());
    client.stop ();
  }

  // cambi di modo ravvicinati: il motore si riapre mentre va bene, e non e' un tentativo fallito
  void reopeningGoodStreamIsNotAFailure ()
  {
    FakeKiwi server {1000};
    QVERIFY (server.listen ());
    KiwiIqClient client;
    for (int i = 1; i <= 7; ++i)
      {
        client.start (local (server), 14076500);
        QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 5000);
        QCOMPARE (server.accepted, i);
      }
    client.stop ();
  }

  // password corretta nel campo: il nuovo start dopo la conferma riceve
  void passwordCorrected ()
  {
    FakeKiwi server {1000};
    server.password = "giusta";
    QVERIFY (server.listen ());
    int samples = 0;
    KiwiIqClient client;
    client.onSamples = [&] (std::complex<float> const *, int n) {samples += n;};
    client.start (local (server, "pwd=sbagliata"), 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (client.gaveUp (), 5000);
    QCOMPARE (client.lastRefusal (), kiwi::Refusal::BadPassword);
    kiwi::operatorRetry ();
    client.start (local (server, "pwd=giusta"), 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 2400, 5000);
    client.stop ();
  }

  // limite di tempo detto all'inizio e chiusura dopo la durata annunciata (1 minuto meno il minuto di margine = subito)
  void timeLimitClose ()
  {
    FakeKiwi server {1000};
    server.limitMsg = "inactivity_timeout=1";
    QVERIFY (server.listen ());
    QStringList notices;
    int samples = 0;
    KiwiIqClient client;
    client.onSamples = [&] (std::complex<float> const *, int n) {samples += n;};
    client.onNotice = [&] (QString const& n) {notices << n;};
    client.start (local (server), 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 2400, 5000);
    QVERIFY (notices.isEmpty ());                     // il limite da solo non e' un avviso
    server.closeNicely ();
    QTRY_COMPARE_WITH_TIMEOUT (notices.size (), 1, 3000);
    QCOMPARE (notices[0], kiwi::refusalText (kiwi::Refusal::TimeLimit, "inactivity_timeout=1"));
    QTest::qWait (1500);
    QCOMPARE (server.accepted, 1);
    client.stop ();
  }

  // voce 832: chiuso con ordine dal gestore mentre si riceve, senza dire perche': un avviso e ci si ferma
  void cleanCloseWithoutReasonStops ()
  {
    FakeKiwi server {1000};
    QVERIFY (server.listen ());
    QStringList notices;
    int samples = 0;
    KiwiIqClient client;
    client.onSamples = [&] (std::complex<float> const *, int n) {samples += n;};
    client.onNotice = [&] (QString const& n) {notices << n;};
    auto o = local (server);
    o.retryMs = 60;
    client.start (o, 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 2400, 5000);
    server.closeNicely ();
    QTRY_VERIFY_WITH_TIMEOUT (client.gaveUp (), 3000);
    QCOMPARE (client.lastRefusal (), kiwi::Refusal::Closed);
    QCOMPARE (notices, QStringList {kiwi::refusalText (kiwi::Refusal::Closed, {})});
    QTest::qWait (700);
    QCOMPARE (server.accepted, 1);
    client.stop ();
  }

  // voce 832: riaperto da NBMODES (cambio di modo): si lascia al server il tempo di liberare il posto
  void reopenWaitsForServer ()
  {
    FakeKiwi server {1000};
    QVERIFY (server.listen ());
    KiwiIqClient client;
    auto o = local (server);
    o.reopenMs = 700;
    client.start (o, 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 5000);
    qint64 const closedAt = QDateTime::currentMSecsSinceEpoch ();
    client.start (o, 14076500);
    QTRY_COMPARE_WITH_TIMEOUT (server.accepted, 2, 5000);
    QVERIFY (server.acceptMs[1] - closedAt >= 650);
    client.stop ();
  }

  // voce 832: la radio esce dalla gamma e ci torna subito: non e' una chiusura del gestore, si riprende da soli
  void quickReturnInRangeReconnects ()
  {
    FakeKiwi server {1000};
    QVERIFY (server.listen ());
    QStringList notices;
    KiwiIqClient client;
    client.onNotice = [&] (QString const& n) {notices << n;};
    client.start (local (server), 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 5000);
    QVERIFY (!client.setCenterHz (50313000));
    QVERIFY (client.setCenterHz (7076500));
    QTRY_COMPARE_WITH_TIMEOUT (server.accepted, 2, 5000);
    QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 5000);
    QVERIFY (!client.gaveUp ());
    QCOMPARE (notices.size (), 1);                    // solo «fuori gamma»
    client.stop ();
  }

  // voce 832: il limite del giorno e l'indirizzo escluso valgono anche dopo aver riaperto NBMODES, per un giorno
  void stoppedSurvivesRestart ()
  {
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    QString const row = QString {"kiwi.example.org:8073|%1|30|%2"}.arg (int (kiwi::Refusal::DailyLimit));
    kiwi::restoreStopped ({row.arg (now - kiwi::KeepStoppedMs - 1), row.arg (now + 60000), "rotta", "a|b|c|d",
                           QString {"kiwi.example.org:8073|%1||%2"}.arg (int (kiwi::Refusal::TooBusy)).arg (now)}, now);
    QVERIFY (!kiwi::isStopped ("kiwi.example.org:8073"));
    kiwi::restoreStopped ({row.arg (now - 3600000)}, now);
    QVERIFY (kiwi::isStopped ("http://Kiwi.example.org:8073/?f=7074usb"));
    QCOMPARE (kiwi::stoppedReceivers (), QStringList {row.arg (now - 3600000)});
    kiwi::operatorRetry ();
    QVERIFY (!kiwi::isStopped ("kiwi.example.org:8073"));
    QVERIFY (kiwi::stoppedReceivers ().isEmpty ());

    FakeKiwi server {1000};
    server.refuseWith = "ip_limit=30%2C1.2.3.4";
    QVERIFY (server.listen ());
    KiwiIqClient client;
    client.start (local (server), 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (client.gaveUp (), 5000);
    client.stop ();
    auto const kept = kiwi::stoppedReceivers ();
    QCOMPARE (kept.size (), 1);
    QVERIFY (!kept[0].contains ("1.2.3.4"));          // l'indirizzo dell'operatore non si salva
    kiwi::operatorRetry ();                           // come un NBMODES appena aperto
    kiwi::restoreStopped (kept, QDateTime::currentMSecsSinceEpoch ());
    client.start (local (server), 14076500);
    QVERIFY (client.gaveUp ());
    QTest::qWait (300);
    QCOMPARE (server.accepted, 1);
    client.stop ();
  }

  // voce 832: opzioni nostre scritte dopo «?», e niente password nell'errore
  void optionsAfterPage ()
  {
    auto const o = kiwi::parseDevice ("http://kiwi.example.org:8073/?f=7074usb gain=40");
    QVERIFY (o.ok);
    QCOMPARE (o.gain, 40);
    auto const bad = kiwi::parseDevice ("kiwi.example.org:8073 pwd=mia segreta");
    QVERIFY (!bad.ok);
    QVERIFY2 (!bad.error.contains ("segreta"), qPrintable (bad.error));
  }

  // limite lungo e chiusura presto (rete caduta, server riavviato): niente avviso di tempo finito, si riconnette
  void earlyCloseIsNotTimeLimit ()
  {
    FakeKiwi server {1000};
    server.limitMsg = "inactivity_timeout=30";
    QVERIFY (server.listen ());
    QStringList notices;
    int samples = 0;
    KiwiIqClient client;
    client.onSamples = [&] (std::complex<float> const *, int n) {samples += n;};
    client.onNotice = [&] (QString const& n) {notices << n;};
    client.start (local (server), 14076500);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 2400, 5000);
    server.drop ();
    QTRY_VERIFY_WITH_TIMEOUT (server.accepted >= 2, 5000);
    QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 5000);
    QVERIFY2 (notices.isEmpty (), qPrintable (notices.join ('|')));
    client.stop ();
  }

  // radio fuori dalla gamma del KiwiSDR: avviso, nessuna connessione e nessun dato; tornata in gamma si connette;
  // uscita di nuovo: avviso, connessione chiusa, il centro resta l'ultimo valido
  void outOfRangeFrequency ()
  {
    FakeKiwi server {1000};
    QVERIFY (server.listen ());
    QStringList notices;
    KiwiIqClient client;
    client.onNotice = [&] (QString const& n) {notices << n;};
    client.start (local (server), 144362500);         // la radio e' in 2 m
    QTRY_COMPARE_WITH_TIMEOUT (notices.size (), 1, 5000);
    QTest::qWait (800);
    QCOMPARE (server.accepted, 0);
    QVERIFY (!server.sent ("SET mod=iq"));
    QCOMPARE (client.center (), 0.0);

    QVERIFY (client.setCenterHz (14076500));
    QTRY_COMPARE_WITH_TIMEOUT (server.freqKHz, 14076.5, 3000);
    QTRY_VERIFY_WITH_TIMEOUT (client.streaming (), 3000);

    QVERIFY (!client.setCenterHz (50313000));         // 6 m
    QTRY_COMPARE_WITH_TIMEOUT (notices.size (), 2, 3000);
    QTRY_VERIFY_WITH_TIMEOUT (!client.streaming (), 3000);
    int const accepted = server.accepted;
    QTest::qWait (1500);                              // piu' del retryMs di prova: nessun nuovo tentativo
    QCOMPARE (server.accepted, accepted);
    QCOMPARE (client.center (), 14076500.0);
    client.stop ();
  }

  // ritardo di rete nel descrittore: senza ancora l'ora d'arrivo torna indietro di tanto, con l'ancora nulla cambia
  void arrivalLatencyMovesClock ()
  {
    AudioStreamDescriptor d;
    d.sample_rate_hz = 12000;
    d.sample_encoding = AudioStreamDescriptor::SampleEncoding::FloatingPoint;
    d.sample_size_bits = 32;
    d.byte_order = AudioStreamDescriptor::ByteOrder::LittleEndian;
    d.channel_count = 1;
    d.channel_layout = AudioStreamDescriptor::ChannelLayout::Mono;
    d.arrival_latency_ms = 800;
    AudioStreamClock clock;
    clock.setDescriptor (d);
    QVERIFY (clock.reference () == AudioStreamClock::Reference::ArrivalWallClock);
    QCOMPARE (clock.timestamp (987654321000), qint64 {987654320200});

    AudioStreamDescriptor other = d;
    other.arrival_latency_ms = 0;
    QVERIFY (!(other == d));                          // un ritardo nuovo e' un descrittore nuovo

    d.clock_domain = AudioStreamDescriptor::ClockDomain::SystemClock;
    d.timing_evidence = AudioStreamDescriptor::TimingEvidence::CaptureTimeAnchored;
    d.capture_anchor_utc_ms = 123456789000;
    clock.setDescriptor (d);
    QVERIFY (clock.reference () == AudioStreamClock::Reference::CaptureAnchor);
    QCOMPARE (clock.timestamp (987654321000), qint64 {123456789000});
  }

  void startDoesNotBlockWithoutServer ()
  {
    quint16 port = 0;
    {
      FakeKiwi probe {0};
      QVERIFY (probe.listen ());
      port = probe.port ();
    }
    QStringList logs;
    KiwiIqClient client;
    client.onLog = [&] (QString const& l, bool) {logs << l;};
    auto o = kiwi::parseDevice (QString {"127.0.0.1:%1"}.arg (port));
    o.retryMs = 600;
    QElapsedTimer t;
    t.start ();
    client.start (o, 14076500);
    QVERIFY (t.elapsed () < 500);
    // senza ws:// scritto si prova anche wss una volta, poi si aspetta
    QTRY_VERIFY_WITH_TIMEOUT (logs.size () >= 2, 10000);
    QVERIFY (!client.streaming ());
    t.restart ();
    client.stop ();
    QVERIFY (t.elapsed () < 1000);
  }
};

QTEST_GUILESS_MAIN (TestNbmKiwiIq)
#include "test_nbm_kiwi_iq.moc"
