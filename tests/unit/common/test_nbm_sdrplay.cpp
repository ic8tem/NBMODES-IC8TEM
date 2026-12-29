// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 632, MAP65 e QMAP con SDRplay): il motore SDRplay (Audio/NbmSdrPlay.cpp) nella sorgente vera di
// NBMODES, con un'API finta (nbm_fake_sdrplay.cpp): i parametri che le arrivano, il tono alla frequenza giusta nei pacchetti per
// MAP65 e QMAP, il cavo staccato o il guasto detti una volta sola, la ripresa, la chiusura mentre arriva l'avviso, Init che non
// riesce. Niente radio, solo Windows. Mai con l'API vera, che sul PC puo' essere installata: vedi init ().
// Voce 707: il ricevitore si apre e si chiude in un thread suo, anche con un'API lenta o piantata (test_nbm_sdr_no_gap: quanto
// si ferma l'audio).
#include "Audio/AudioDevice.hpp"
#include "Audio/NbmSdrClosings.hpp"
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
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

#include <windows.h>

namespace nbm
{
  std::unique_ptr<IqBackend> makeSdrplayBackend ();
  int soundIqPairs (char const * data, int bytes, int bits, std::vector<std::complex<float>>& a, std::vector<std::complex<float>>& b);
}

namespace
{
  double constexpr DuoPhase = 1.0;               // B e' avanti di tanto, e a meta' ampiezza (nbm_fake_sdrplay)

  // il motore da solo, coi due canali come li da'
  struct Engine
  {
    std::unique_ptr<nbm::IqBackend> motor {nbm::makeSdrplayBackend ()};
    nbm::IqControls controls;
    QStringList opened, warnings;
    std::mutex mutex;                            // i campioni arrivano dal thread dell'API
    std::vector<std::complex<float>> a, b;
    std::atomic<int> single {0};

    ~Engine () {close ();}
    void close ()                                // fino in fondo: la chiusura e' in un thread suo
    {
      motor->close ();
      nbm::SdrClosings::wait (nbm::SdrClosings::last (), nbm::SdrClosings::WaitMs);
    }
    void open (QVariantMap config)
    {
      if (!config.contains ("rate")) config["rate"] = 96000;
      if (!config.contains ("centerHz")) config["centerHz"] = 144125000.0;
      motor->onOpened = [this] (QString const& e) {opened << e;};
      motor->onControls = [this] (nbm::IqControls const& list) {controls = list;};
      motor->onWarning = [this] (QString const& w) {warnings << w;};
      motor->onSamples = [this] (std::complex<float> const *, int n) {single += n;};
      motor->onPair = [this] (std::complex<float> const * x, std::complex<float> const * y, int n) {
          std::lock_guard<std::mutex> l {mutex};
          a.insert (a.end (), x, x + n);
          b.insert (b.end (), y, y + n);
        };
      motor->open (config, nullptr);
    }
    int got ()
    {
      std::lock_guard<std::mutex> l {mutex};
      return int (a.size ());
    }
    QString now (QString const& id) const
    {
      for (auto const& c : controls) if (c.id == id) return c.options.value (c.current);
      return "niente";
    }
    void set (QString const& id, QString const& option)
    {
      for (auto const& c : controls) if (c.id == id) motor->setControl (id, c.options.indexOf (option));
    }
  };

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

  // ---- voce 813: due polarizzazioni, scelta del ricevitore, regolazioni ----

  void dualTuner_data ()
  {
    QTest::addColumn<int> ("rate");
    QTest::addColumn<bool> ("messy");
    QTest::addColumn<bool> ("rawUnits");
    QTest::addColumn<double> ("out");
    QTest::newRow ("in ordine, 96 k") << 96000 << false << false << 125000.0;
    QTest::newRow ("in disordine, 96 k") << 96000 << true << false << 125000.0;
    QTest::newRow ("in disordine, conteggio non decimato") << 192000 << true << true << 250000.0;
    QTest::newRow ("in disordine, 2 M") << 2000000 << true << false << 2000000.0;
  }

  // Lo sfasamento fra i due canali resta quello dell'antenna in ogni campione, anche coi blocchi in disordine, persi in un canale
  // solo e col conteggio che riparte
  void dualTuner ()
  {
    QFETCH (int, rate);
    QFETCH (bool, messy);
    QFETCH (bool, rawUnits);
    QFETCH (double, out);
    reset_ (3);
    set_ ("messy", messy);
    set_ ("rawUnits", rawUnits);
    Engine e;
    e.open ({{"dualPol", true}, {"rate", rate}});
    QTRY_COMPARE_WITH_TIMEOUT (e.opened.size (), 1, 10000);
    QVERIFY2 (e.opened[0].isEmpty (), qPrintable (e.opened[0]));
    QCOMPARE (e.motor->channels (), 2);
    QCOMPARE (e.motor->sampleRate (), out);
    QCOMPARE (get_ ("ifType"), 1620.0);
    QCOMPARE (get_ ("bwType"), out > 1.0e6 ? 1536.0 : 200.0);
    QCOMPARE (get_ ("decimationFactor"), 2.0e6 / out);
    int const wanted = int (out * 1.5);
    QTRY_VERIFY_WITH_TIMEOUT (e.got () > wanted, 20000);
    double const lost = get_ ("lostSamples");
    e.close ();
    QCOMPARE (get_ ("Close"), 1.0);
    QCOMPARE (int (e.single), 0);
    QVERIFY2 (e.warnings.isEmpty (), qPrintable (e.warnings.join ('\n')));

    size_t both = 0, holes = 0, wrong = 0;
    std::complex<double> turn {0, 0};
    for (size_t i = 0; i < e.a.size (); ++i)
      {
        std::complex<double> const x = e.a[i], y = e.b[i];
        if (std::abs (x) == 0 || std::abs (y) == 0) {++holes; continue;}
        ++both;
        if (std::abs (y - 0.5 * x * std::polar (1.0, DuoPhase)) > 2.5 / 32768) ++wrong;
        if (i && std::abs (e.a[i - 1]) > 0) turn += x * std::conj (std::complex<double> {e.a[i - 1]});
      }
    QCOMPARE (wrong, size_t (0));
    QVERIFY2 (both > e.a.size () * 9 / 10, qPrintable (QString::number (both)));
    double const hz = std::arg (turn) * out / 6.283185307179586;
    QVERIFY2 (std::abs (hz - 21000) < 2, qPrintable (QString::number (hz)));
    if (messy) QVERIFY2 (lost > 0 && holes > 0 && holes <= size_t (lost) + size_t (out / 100), qPrintable (QString {"%1 %2"}.arg (holes).arg (lost)));
    else QCOMPARE (holes, size_t (0));
  }

  // i due sintonizzatori si spostano insieme, e la guida del guadagno vale per tutti e due (l'API finta li confronta)
  void dualTunerMoves ()
  {
    reset_ (3);
    Engine e;
    e.open ({{"dualPol", true}});
    QTRY_VERIFY_WITH_TIMEOUT (e.got () > 10000, 10000);
    QCOMPARE (e.now ("ant"), QString {"niente"});
    QVERIFY (e.motor->setCenterHz (144135000.0));
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("tunedHz"), 144135000.0, 5000);
    e.set ("gain", "25 dB");
    e.set ("lna", "7");
    e.set ("agc", "On");
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("agc"), 3.0, 5000);
    QCOMPARE (get_ ("gRdB"), 25.0);
    QCOMPARE (get_ ("LNAstate"), 7.0);
    QTRY_COMPARE (e.now ("agc"), QString {"On"});
  }

  void dualNeedsTheDuo ()
  {
    Engine e;
    e.open ({{"dualPol", true}});
    QTRY_COMPARE_WITH_TIMEOUT (e.opened.size (), 1, 10000);
    QVERIFY2 (e.opened[0].contains ("RSPduo"), qPrintable (e.opened[0]));
    QCOMPARE (get_ ("SelectDevice"), 0.0);
    // la sua meta' e' di un altro programma
    e.close ();
    QCOMPARE (get_ ("Close"), 1.0);
    reset_ (3);
    set_ ("duoTaken", 1);
    Engine taken;
    taken.open ({{"dualPol", true}});
    QTRY_COMPARE_WITH_TIMEOUT (taken.opened.size (), 1, 10000);
    QVERIFY2 (taken.opened[0].contains ("busy"), qPrintable (taken.opened[0]));
  }

  void choosesTheReceiver_data ()
  {
    QTest::addColumn<QString> ("device");
    QTest::addColumn<bool> ("dual");
    QTest::addColumn<double> ("serial");         // 0 = non c'e'
    QTest::newRow ("vuoto: il primo") << "" << false << 1.0;
    QTest::newRow ("il secondo") << " finto00002 " << false << 2.0;
    QTest::newRow ("rimasto da un'altra sorgente") << "C:\\sdr\\ExtIO_1.dll" << false << 1.0;
    QTest::newRow ("due polarizzazioni: l'RSPduo") << "" << true << 2.0;
    QTest::newRow ("non collegato") << "FINTO00009" << false << 0.0;
  }

  void choosesTheReceiver ()
  {
    QFETCH (QString, device);
    QFETCH (bool, dual);
    QFETCH (double, serial);
    set_ ("second", 3);
    Engine e;
    e.open ({{"device", device}, {"dualPol", dual}});
    QTRY_COMPARE_WITH_TIMEOUT (e.opened.size (), 1, 10000);
    if (serial > 0)
      {
        QVERIFY2 (e.opened[0].isEmpty (), qPrintable (e.opened[0]));
        QCOMPARE (get_ ("serial"), serial);
      }
    else QVERIFY2 (e.opened[0].contains ("FINTO00009") && e.opened[0].contains ("FINTO00001, FINTO00002"), qPrintable (e.opened[0]));
  }

  void controls ()
  {
    reset_ (2);                                  // RSP2
    set_ ("maxLna", 5);                          // la banda ne ha meno di quelli dell'elenco
    Engine e;
    e.open ({{"sdrplayGr", 35}, {"sdrplayLna", 4}, {"controls", QVariantMap {{"gain", "30 dB"}, {"agc", "On"}, {"ant", "Antenna B"}}}});
    QTRY_COMPARE_WITH_TIMEOUT (e.opened.size (), 1, 10000);
    QVERIFY2 (e.opened[0].isEmpty (), qPrintable (e.opened[0]));
    QCOMPARE (get_ ("gRdB"), 30.0);              // quella salvata vince sulla chiave vecchia
    QCOMPARE (get_ ("LNAstate"), 4.0);
    QCOMPARE (get_ ("agc"), 3.0);
    QCOMPARE (e.controls.size (), 4);
    QCOMPARE (e.controls[1].options.size (), 9);
    QCOMPARE (e.now ("ant"), QString {"Antenna B"});
    e.set ("ant", "Hi-Z");
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("rsp2AmPort"), 1.0, 5000);
    QCOMPARE (get_ ("why"), double (0x100));
    e.set ("ant", "Antenna A");
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("rsp2AmPort"), 0.0, 5000);
    QCOMPARE (get_ ("rsp2Antenna"), 5.0);
    e.set ("agc", "Off");
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("agc"), 0.0, 5000);
    e.set ("lna", "8");                          // rifiutato: si vede ancora quello vero
    e.set ("gain", "59 dB");
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("gRdB"), 59.0, 5000);
    QTRY_COMPARE (e.now ("gain"), QString {"59 dB"});
    QCOMPARE (e.now ("lna"), QString {"4"});
    QCOMPARE (get_ ("LNAstate"), 4.0);
    QVERIFY (e.single > 0);
  }

  // lo stadio dell'LNA salvato per un'altra banda non impedisce di aprire
  void savedLnaOutOfBand ()
  {
    reset_ (4);
    set_ ("maxLna", 5);
    Engine e;
    e.open ({{"controls", QVariantMap {{"lna", "20"}}}});
    QTRY_COMPARE_WITH_TIMEOUT (e.opened.size (), 1, 10000);
    QVERIFY2 (e.opened[0].isEmpty (), qPrintable (e.opened[0]));
    QCOMPARE (get_ ("LNAstate"), 2.0);
    QTRY_COMPARE (e.now ("lna"), QString {"2"});
    e.set ("ant", "Antenna C");
    QTRY_COMPARE_WITH_TIMEOUT (get_ ("dxAntenna"), 2.0, 5000);
    QCOMPARE (get_ ("whyDx"), 4.0);
    QCOMPARE (get_ ("why"), 0.0);
  }

  // scheda audio a quattro canali: I1 Q1 I2 Q2 nei tre formati, coi blocchi tagliati a meta'
  void soundCardPairs ()
  {
    std::vector<std::complex<float>> a, b;
    for (int bits : {16, 24, 32})
      {
        QByteArray data;
        for (int value : {16384, -16384, 8192, -32768, 1, 2, 3, 4})
          {
            auto const v = quint32 (value) << 16;
            for (int shift = 32 - bits; shift < 32; shift += 8) data.append (char (v >> shift & 0xff));
          }
        QCOMPARE (nbm::soundIqPairs (data.constData (), data.size () - 1, bits, a, b), 1);
        QCOMPARE (nbm::soundIqPairs (data.constData (), data.size (), bits, a, b), 2);
        QCOMPARE (a[0], (std::complex<float> {0.5f, -0.5f}));
        QCOMPARE (b[0], (std::complex<float> {0.25f, -1.f}));
        QCOMPARE (b[1], (std::complex<float> {3 / 32768.f, 4 / 32768.f}));
      }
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
