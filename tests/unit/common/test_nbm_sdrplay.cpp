// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 632, MAP65 e QMAP con SDRplay): il motore SDRplay (Audio/NbmSdrPlay.cpp) nella sorgente vera di
// NBMODES, con un'API finta (nbm_fake_sdrplay.cpp): i parametri che le arrivano, il tono alla frequenza giusta nei pacchetti per
// MAP65 e QMAP, il cavo staccato o il guasto detti una volta sola, la ripresa, la chiusura mentre arriva l'avviso, Init che non
// riesce. Niente radio, solo Windows. Mai con l'API vera, che sul PC puo' essere installata: vedi init ().
// Voce 707: il ricevitore si apre e si chiude in un thread suo, anche con un'API lenta o piantata (test_nbm_sdr_no_gap: quanto
// si ferma l'audio).
#include "Audio/AudioDevice.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "Network/LinradPacket.hpp"
#include "Network/LinradSequence.hpp"
#include "widgets/NbmCloseOrder.hpp"

#include <QAudioDeviceInfo>
#include <QFileInfo>
#include <QLibrary>
#include <QThread>
#include <QUdpSocket>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include <vector>

#include <windows.h>

namespace
{
  using Sdr = nbm::SdrAudioInput;
  double constexpr ToneRf = 144146000.0;        // la portante dell'RSP finto

  // MAP65 o QMAP visto dalla rete: i pacchetti Linrad a 96 kHz come li legge lui (vedi test_nbm_iq_out_sdr)
  struct Program
  {
    QUdpSocket socket;
    std::vector<std::complex<double>> iq;
    double centerMHz {0};
    int live {0};                               // campioni di fila, fin qui, senza silenzio

    bool open ()
    {
      if (!socket.bind (QHostAddress {QHostAddress::LocalHost}, 0)) return false;
      socket.setSocketOption (QUdpSocket::ReceiveBufferSizeSocketOption, LinradSequence::SocketBytes);
      QObject::connect (&socket, &QUdpSocket::readyRead, [this] {read ();});
      return true;
    }
    void read ()
    {
      LinradPacket packet;
      while (socket.hasPendingDatagrams ())
        {
          if (packet.receive (socket) != 174) continue;
          centerMHz = packet.cfreq;
          float f[2 * 174];
          std::memcpy (f, packet.d8, sizeof f);
          for (int i = 0; i < 174; ++i)
            {
              std::complex<double> const x {f[2 * i], -f[2 * i + 1]};
              live = std::abs (x) > 0 ? live + 1 : 0;
              iq.push_back (i & 1 ? x : -x);
            }
        }
    }
    void clear ()
    {
      iq.clear ();
      live = 0;
    }
    // mezzo secondo, con l'ultimo quarto senza buchi
    bool heard () const {return iq.size () > 48000 && live >= 24000;}
    // scarto (Hz) del tono dalla sua frequenza vera, dall'ultimo quarto di secondo
    double toneError () const
    {
      std::complex<double> sum {0, 0};
      for (size_t i = iq.size () - 24000; i + 1 < iq.size (); ++i) sum += iq[i + 1] * std::conj (iq[i]);
      return centerMHz * 1e6 + std::arg (sum) * 96000.0 / 6.283185307179586 - ToneRf;
    }
  };

  struct Detector final : AudioDevice
  {
    qint64 readData (char *, qint64) override {return 0;}
    qint64 writeData (char const *, qint64 size) override {return size;}
  };

  // NBMODES che riceve dalla scheda audio (qui nessuna) e apre l'RSP solo per MAP65 e QMAP
  struct Station
  {
    Program qmap;
    Detector detector;
    QVariantMap config;
    QStringList warnings, errors;
    int state {-1}, health {0};
    double rate {0}, center {0};
    qint64 upMs {0};                            // il piu' alto detto da sdrStats: 0 = mai aperto
    Sdr sdr;                                    // per ultima: si chiude per prima

    Station ()
    {
      QObject::connect (&sdr, &Sdr::iqOutStatus, [this] (int s, QString, double r, double c) {state = s; rate = r; center = c;});
      QObject::connect (&sdr, &Sdr::sdrStats, [this] (QString, double, double, bool, qint64, int, int, qint64 up) {upMs = std::max (upMs, up);});
      QObject::connect (&sdr, &Sdr::sdrWarning, [this] (QString text) {warnings << text;});
      QObject::connect (&sdr, &Sdr::sdrError, [this] (QString text) {errors << text;});
      QObject::connect (&sdr, &Sdr::streamHealth, [this] (int code) {health = code;});
    }
    bool start (int wanted)
    {
      if (!qmap.open ()) return false;
      config.insert ({{"enabled", false}, {"backend", "sdrplay"}, {"rate", wanted}, {"centerHz", 144125000.0},
                      {"sdrplayLna", 4}, {"sdrplayGr", 35}, {"sdrplayAgc", true}, {"iqOut", true}, {"iqOutCenterHz", 144125000.0},
                      {"iqOutHost", "127.0.0.1"}, {"iqOutPort", qmap.socket.localPort ()}});
      sdr.setConfig (config);
      sdr.start (QAudioDeviceInfo {}, 1024, &detector, 4);
      return true;
    }
  };
}

class TestNbmSdrplay : public QObject
{
  Q_OBJECT

private:
  QLibrary dll_ {QStringLiteral (FAKE_SDRPLAY_DLL)};
  void (*reset_) (int) {};
  void (*set_) (char const *, double) {};
  double (*get_) (char const *) {};
  void (*event_) (int) {};

  // la DLL che il motore trovera': cerca «sdrplay_api», e Windows gli da' quella gia' caricata con quel nome
  static QString apiInMemory ()
  {
    wchar_t path[2048] {};
    HMODULE const dll = GetModuleHandleW (L"sdrplay_api.dll");
    if (dll) GetModuleFileNameW (dll, path, 2047);
    return QFileInfo {QString::fromWCharArray (path)}.canonicalFilePath ();
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY2 (!GetModuleHandleW (L"sdrplay_api.dll"), "un'altra sdrplay_api.dll e' gia' in memoria");
    QVERIFY2 (dll_.load (), qPrintable (dll_.errorString ()));
    reset_ = reinterpret_cast<void (*) (int)> (dll_.resolve ("FAKE_Reset"));
    set_ = reinterpret_cast<void (*) (char const *, double)> (dll_.resolve ("FAKE_Set"));
    get_ = reinterpret_cast<double (*) (char const *)> (dll_.resolve ("FAKE_Get"));
    event_ = reinterpret_cast<void (*) (int)> (dll_.resolve ("FAKE_Event"));
    QVERIFY (reset_ && set_ && get_ && event_);
  }

  // Prima di ogni caso, e prima di aprire il motore: in memoria ci dev'essere la DLL finta. L'API SDRplay vera non si apre mai
  // da una prova: muoverebbe il ricevitore di chi compila
  void init ()
  {
    QString const fake = QFileInfo {QStringLiteral (FAKE_SDRPLAY_DLL)}.canonicalFilePath (), found = apiInMemory ();
    if (fake.isEmpty () || found.compare (fake, Qt::CaseInsensitive))
      QFAIL (qPrintable ("la sdrplay_api.dll in memoria non e' quella finta: " + found));
    reset_ (255);                                // un RSP1A appena collegato
  }

  // tutto chiuso e nell'ordine giusto, e dal thread dell'API nessuna chiamata
  void cleanup ()
  {
    if (!get_) return;
    QCOMPARE (get_ ("misuse"), 0.0);
    QCOMPARE (get_ ("fromApiThread"), 0.0);
    QCOMPARE (get_ ("Close"), get_ ("Open"));
    QCOMPARE (get_ ("ReleaseDevice"), get_ ("SelectDevice"));
  }

  void settingsAndTone_data ()
  {
    QTest::addColumn<int> ("rate");
    QTest::addColumn<int> ("receiver");
    QTest::addColumn<double> ("fs");
    QTest::addColumn<double> ("factor");
    QTest::addColumn<double> ("bandwidth");
    QTest::newRow ("96 kS/s, RSP1A") << 96000 << 255 << 3072000.0 << 32.0 << 200.0;
    QTest::newRow ("192 kS/s, RSPduo") << 192000 << 3 << 3072000.0 << 16.0 << 200.0;
    QTest::newRow ("2 MS/s, RSPdx") << 2000000 << 4 << 2000000.0 << 1.0 << 1536.0;
  }

  void settingsAndTone ()
  {
    QFETCH (int, rate);
    QFETCH (int, receiver);
    QFETCH (double, fs);
    QFETCH (double, factor);
    QFETCH (double, bandwidth);
    reset_ (receiver);
    Station s;
    QVERIFY (s.start (rate));
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("Init"), 1.0, 10000);
    QVERIFY2 (s.errors.isEmpty (), qPrintable (s.errors.join ('\n')));
    struct {char const * name; double value;} const wanted[] {
      {"fsHz", fs}, {"decimation", factor > 1 ? 1.0 : 0.0}, {"decimationFactor", factor}, {"wideBandSignal", 1},
      {"bwType", bandwidth}, {"ifType", 0}, {"rfHz", 144125000.0}, {"LNAstate", 4}, {"gRdB", 35}, {"agc", 3}, {"DCenable", 1},
      {"IQenable", 1}};
    for (auto const& w : wanted)
      QVERIFY2 (get_ (w.name) == w.value,
                qPrintable (QString {"%1: %2 invece di %3"}.arg (w.name).arg (get_ (w.name)).arg (w.value)));

    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
    QCOMPARE (s.qmap.centerMHz, 144.125);
    QVERIFY2 (std::abs (s.qmap.toneError ()) < 2, qPrintable (QString::number (s.qmap.toneError ())));
    QTRY_COMPARE_WITH_TIMEOUT (s.state, int (Sdr::IqOutSending), 6000);
    QCOMPARE (s.rate, double (rate));
    QCOMPARE (s.center, get_ ("tunedHz"));

    // MAP65 su un'altra frequenza: l'RSP si risintonizza senza riaprirsi
    s.config["iqOutCenterHz"] = 144135000.0;
    s.sdr.setConfig (s.config);
    QTRY_COMPARE_WITH_TIMEOUT (s.qmap.centerMHz, 144.135, 10000);
    s.qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
    QVERIFY2 (std::abs (s.qmap.toneError ()) < 2, qPrintable (QString::number (s.qmap.toneError ())));
    QCOMPARE (get_ ("Init"), 1.0);
  }

  void stopsAndComesBack_data ()
  {
    QTest::addColumn<int> ("event");
    QTest::newRow ("cavo staccato") << 2;
    QTest::newRow ("guasto") << 4;
  }

  void stopsAndComesBack ()
  {
    QFETCH (int, event);
    Station s;
    QVERIFY (s.start (192000));
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);

    // guadagno, sovraccarico e modo dell'RSPduo non sono guasti
    for (int id : {0, 1, 3}) event_ (id);
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("events"), 3.0, 5000);
    for (int i = 0; i < 2; ++i)
      {
        s.state = -1;
        QTRY_VERIFY_WITH_TIMEOUT (s.state >= 0, 6000);
        QCOMPARE (s.state, int (Sdr::IqOutSending));
      }
    QVERIFY (s.warnings.isEmpty ());

    // l'avviso esce una volta sola, anche se l'API lo ripete. Il primo stato dopo dice gia' che non arriva niente, anche se
    // nello stesso giro di controllo qualche campione era arrivato (la mezza attesa)
    QTest::qWait (500);
    if (event == 2) set_ ("plugged", 0);
    for (int id : {event, event, 6 - event}) event_ (id);
    QTRY_VERIFY_WITH_TIMEOUT (!s.warnings.isEmpty (), 5000);
    QCOMPARE (s.health, 5);
    s.state = -1;
    QTRY_VERIFY_WITH_TIMEOUT (s.state >= 0, 6000);
    QCOMPARE (s.state, int (Sdr::IqOutNoSamples));
    QCOMPARE (get_ ("events"), 6.0);
    QCOMPARE (s.warnings.size (), 1);
    QCOMPARE (get_ ("Uninit"), 0.0);             // il motore non si chiude da solo: lo riapre setConfig

    // si riprova col cavo ancora staccato: si dice perche' non va
    if (event == 2)
      {
        s.sdr.setConfig (s.config);
        QTRY_COMPARE_WITH_TIMEOUT (s.errors.size (), 1, 10000);
        QVERIFY2 (s.errors[0].contains ("RSP"), qPrintable (s.errors[0]));
        QCOMPARE (get_ ("Close"), 2.0);
        set_ ("plugged", 1);
      }
    // la stessa configurazione lo riapre, e i campioni tornano
    s.sdr.setConfig (s.config);
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("Init"), 2.0, 10000);
    s.qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
    QVERIFY2 (std::abs (s.qmap.toneError ()) < 2, qPrintable (QString::number (s.qmap.toneError ())));
    QTRY_COMPARE_WITH_TIMEOUT (s.state, int (Sdr::IqOutSending), 6000);
    QCOMPARE (s.warnings.size (), 1);
  }

  // il ricevitore si stacca proprio mentre l'operatore lo chiude: niente cadute, e nessun avviso su un motore che non c'e' piu'
  void closesWhileTheEventArrives ()
  {
    int constexpr Times = 40;
    Station s;
    QVERIFY (s.start (192000));
    for (int i = 0; i < Times; ++i)
      {
        QTRY_COMPARE_WITH_TIMEOUT (get_ ("Init"), i + 1.0, 10000);
        event_ (i & 1 ? 2 : 4);
        // un caso su due: l'evento e' gia' arrivato e il suo avviso aspetta in coda. Se no arriva dentro la chiusura
        for (int ms = 0; i % 4 > 1 && get_ ("events") <= i && ms < 5000; ++ms) QThread::msleep (1);
        s.config["iqOut"] = false;
        s.sdr.setConfig (s.config);
        QTRY_COMPARE_WITH_TIMEOUT (get_ ("Close"), i + 1.0, 10000);
        QCOMPARE (get_ ("events"), i + 1.0);
        s.config["iqOut"] = i + 1 < Times;
        s.sdr.setConfig (s.config);
      }
    QTest::qWait (200);
    QVERIFY2 (s.warnings.isEmpty () && s.errors.isEmpty (), qPrintable ((s.warnings + s.errors).join ('\n')));
  }

  // Init che non riesce: si dice, si rilascia il ricevitore prima di chiudere l'API (dopo, la DLL non e' piu' in memoria), e la
  // volta dopo si apre
  void failedInitLetsTheReceiverGo ()
  {
    set_ ("failInit", 1);
    Station s;
    QVERIFY (s.start (192000));
    QTRY_COMPARE_WITH_TIMEOUT (s.errors.size (), 1, 10000);
    QCOMPARE (get_ ("ReleaseDevice"), 1.0);
    QCOMPARE (get_ ("Close"), 1.0);
    QCOMPARE (get_ ("misuse"), 0.0);
    set_ ("failInit", 0);
    s.sdr.setConfig (s.config);
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
  }

  // ---- voce 707: in un thread suo ----

  // MAP65 chiuso e riaperto subito, anche mentre il ricevitore si sta aprendo: la chiusura finisce prima dell'apertura dopo
  // (l'API finta conta gli ordini fuori posto: cleanup), e all'operatore non si dice niente
  void opensAgainWhileItCloses ()
  {
    set_ ("slowMs", 40);
    Station s;
    QVERIFY (s.start (192000));
    for (int i = 0; i < 6; ++i)
      {
        QTest::qWait (i * 60);
        s.config["iqOut"] = false;
        s.sdr.setConfig (s.config);
        s.config["iqOut"] = true;
        s.sdr.setConfig (s.config);
      }
    s.qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 30000);
    QVERIFY2 (std::abs (s.qmap.toneError ()) < 2, qPrintable (QString::number (s.qmap.toneError ())));
    QVERIFY2 (s.errors.isEmpty () && s.warnings.isEmpty (), qPrintable ((s.errors + s.warnings).join ('\n')));
    QCOMPARE (get_ ("Open"), get_ ("Close") + 1);
  }

  // Il ricevitore non va dove gli si chiede: resta dov'era, i pacchetti restano giusti e non glielo si richiede senza fine
  void refusesTheFrequency ()
  {
    set_ ("failUpdate", 1);
    Station s;
    QVERIFY (s.start (192000));
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
    QVERIFY2 (std::abs (s.qmap.toneError ()) < 2, qPrintable (QString::number (s.qmap.toneError ())));
    QTRY_COMPARE_WITH_TIMEOUT (s.state, int (Sdr::IqOutSending), 6000);
    QCOMPARE (s.center, 144125000.0);
    QCOMPARE (get_ ("Update"), 1.0);
    // piu' in la' della sua banda: si dice, e quando accetta ci va
    s.config["iqOutCenterHz"] = 144325000.0;
    s.sdr.setConfig (s.config);
    QTRY_COMPARE_WITH_TIMEOUT (s.state, int (Sdr::IqOutOutOfBand), 6000);
    QTest::qWait (200);
    QCOMPARE (get_ ("Update"), 2.0);
    s.sdr.setConfig (s.config);                  // «Apri MAP65» di nuovo: il rifiuto poteva essere di un momento, si riprova
    QTRY_COMPARE (get_ ("Update"), 3.0);
    QTest::qWait (200);
    QCOMPARE (get_ ("Update"), 3.0);
    QCOMPARE (s.state, int (Sdr::IqOutOutOfBand));
    set_ ("failUpdate", 0);
    s.config["iqOutCenterHz"] = 144135000.0;
    s.sdr.setConfig (s.config);
    s.qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
    QCOMPARE (s.qmap.centerMHz, 144.135);
    QVERIFY2 (std::abs (s.qmap.toneError ()) < 2, qPrintable (QString::number (s.qmap.toneError ())));
    QTRY_COMPARE_WITH_TIMEOUT (s.state, int (Sdr::IqOutSending), 6000);
    QCOMPARE (s.center, get_ ("tunedHz"));
    QVERIFY (s.errors.isEmpty () && s.warnings.isEmpty ());
  }

  // Un rifiuto che arriva tardi, quando la stessa frequenza e' gia' stata richiesta e questa volta va: vale la seconda risposta
  void lateRefusal ()
  {
    Station s;
    QVERIFY (s.start (192000));
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
    double const before = get_ ("Update");
    auto const ask = [&] (double hz) {
        s.config["iqOutCenterHz"] = hz;
        s.sdr.setConfig (s.config);
      };
    set_ ("failUpdate", 1);
    ask (144135000.0);
    // la sorgente sta in questo thread: finche' non si passa dal ciclo degli eventi il rifiuto resta in coda
    QElapsedTimer t;
    for (t.start (); get_ ("Update") == before && t.elapsed () < 5000;) QThread::msleep (1);
    QCOMPARE (get_ ("Update"), before + 1);
    QThread::msleep (100);
    set_ ("failUpdate", 0);
    ask (144125000.0);
    ask (144135000.0);
    QTest::qWait (300);
    s.qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
    QCOMPARE (s.qmap.centerMHz, 144.135);
    QVERIFY2 (std::abs (s.qmap.toneError ()) < 2, qPrintable (QString::number (s.qmap.toneError ())));
    QTRY_COMPARE_WITH_TIMEOUT (s.state, int (Sdr::IqOutSending), 6000);
    QCOMPARE (s.center, get_ ("tunedHz"));
  }

  // L'API non risponde: lo si dice una volta sola, e quando risponde il ricevitore si rilascia da se'; chi riprova l'aspetta
  void neverOpens ()
  {
    set_ ("slowMs", 1500);
    Station s;
    s.config = {{"openMs", 300}};
    QVERIFY (s.start (192000));
    QTRY_COMPARE_WITH_TIMEOUT (s.errors.size (), 1, 5000);
    QVERIFY2 (s.errors[0].contains ("does not answer"), qPrintable (s.errors[0]));
    QCOMPARE (get_ ("Open"), 0.0);
    QCOMPARE (s.upMs, qint64 (0));               // mai dato per aperto: la finestra ci toglierebbe l'errore del tentativo di prima
    set_ ("slowMs", 0);
    s.config["openMs"] = 30000;
    s.sdr.setConfig (s.config);
    QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
    QTRY_VERIFY (s.upMs > 0);
    QCOMPARE (get_ ("Open"), 2.0);
    QCOMPARE (get_ ("Close"), 1.0);
    QCOMPARE (s.errors.size (), 1);
  }

  // NBMODES si chiude: aspetta il ricevitore, ma se l'API si e' piantata non per sempre, e poi esce diretto (main.cpp)
  void nbmodesEnds ()
  {
    set_ ("slowMs", 150);
    {
      Station s;
      QVERIFY (s.start (192000));
      QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
    }
    QCOMPARE (get_ ("Close"), 1.0);
    QCOMPARE (int (nbm::closing::abandonedThreads ()), 0);
    set_ ("slowMs", 0);
    QElapsedTimer t;
    {
      Station s;
      QVERIFY (s.start (192000));
      QTRY_VERIFY_WITH_TIMEOUT (s.qmap.heard (), 20000);
      set_ ("slowMs", 4500);
      t.start ();
    }
    QVERIFY2 (t.elapsed () < nbm::closing::kAudioWaitMs, qPrintable (QString::number (t.elapsed ())));
    QCOMPARE (int (nbm::closing::abandonedThreads ()), 1);
    set_ ("slowMs", 0);
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("Close"), 2.0, 10000);
  }
};

QTEST_GUILESS_MAIN (TestNbmSdrplay)
#include "test_nbm_sdrplay.moc"
