// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 707, MAP65 e QMAP con un SDR): aprire e chiudere un ricevitore SDR non ferma il thread dell'audio
// della radio, nemmeno se l'apparecchio ci mette mezzo secondo. La sorgente vera (nbm::SdrAudioInput) sta in un thread come
// m_audioThread di NBMODES, che qui batte ogni 5 ms, e i ricevitori finti sono rallentati apposta. Fermo piu' di 200 ms (la
// memoria audio di serie di Qt su Windows) mancherebbero campioni al periodo che si sta ricevendo.
// Niente radio, solo Windows, e mai l'API SDRplay vera: vedi init ().
#include "Audio/AudioDevice.hpp"
#include "Audio/NbmSdrClosings.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "Network/LinradPacket.hpp"
#include "nbm_fake_tci.hpp"
#include "widgets/NbmCloseOrder.hpp"

#include <QAudioDeviceInfo>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLibrary>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QUdpSocket>
#include <QtTest>

#include <algorithm>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include <windows.h>
#include <winioctl.h>
#include <tlhelp32.h>

namespace
{
  int constexpr MaxStopMs = 50;

  double nowMs ()
  {
    static QElapsedTimer const clock = [] {QElapsedTimer t; t.start (); return t;} ();
    return clock.nsecsElapsed () * 1e-6;
  }

  // Un thread come m_audioThread di NBMODES, che segna l'ora ogni 5 ms
  struct AudioThread
  {
    QThread thread;
    std::mutex mutex;
    std::vector<double> beats;

    AudioThread ()
    {
      auto * timer = new QTimer;
      timer->setTimerType (Qt::PreciseTimer);
      timer->setInterval (5);
      timer->moveToThread (&thread);
      QObject::connect (&thread, &QThread::started, timer, QOverload<>::of (&QTimer::start));
      QObject::connect (&thread, &QThread::finished, timer, &QObject::deleteLater);
      QObject::connect (timer, &QTimer::timeout, timer, [this] {
          std::lock_guard<std::mutex> lock {mutex};
          beats.push_back (nowMs ());
        });
      thread.start (QThread::HighPriority);
    }
    ~AudioThread () {quit ();}
    void quit ()
    {
      thread.quit ();
      thread.wait ();
    }
    std::vector<double> since (double from)
    {
      std::vector<double> v {from};
      std::lock_guard<std::mutex> lock {mutex};
      std::copy_if (beats.begin (), beats.end (), std::back_inserter (v), [from] (double t) {return t > from;});
      v.push_back (nowMs ());
      return v;
    }
  };

  // MAP65 visto dalla rete: quanti campioni di fila, fin qui, non sono silenzio
  struct Program
  {
    QUdpSocket socket;
    int live {0};

    bool open ()
    {
      QObject::connect (&socket, &QUdpSocket::readyRead, [this] {read ();});
      return socket.bind (QHostAddress {QHostAddress::LocalHost}, 0);
    }
    void read ()
    {
      LinradPacket packet;
      while (socket.hasPendingDatagrams ())
        {
          if (packet.receive (socket) != 174) continue;
          float f[2 * 174];
          std::memcpy (f, packet.d8, sizeof f);
          for (int i = 0; i < 174; ++i) live = f[2 * i] != 0 || f[2 * i + 1] != 0 ? live + 1 : 0;
        }
    }
  };

  struct Detector final : AudioDevice
  {
    qint64 readData (char *, qint64) override {return 0;}
    qint64 writeData (char const *, qint64 size) override {return size;}
  };

  struct Receiver
  {
    QVariantMap config;
    std::function<void (int ms)> slow;           // da qui in poi l'apparecchio e' lento
    std::function<bool ()> released;             // chiuso davvero: un altro programma lo potrebbe usare
  };

  // NBMODES che riceve dalla scheda audio (qui nessuna) e apre il ricevitore solo per MAP65
  struct Station
  {
    AudioThread audio, twin;                     // il secondo non ha niente da fare: se si ferma anche lui e' il PC occupato
    Program map65;
    Detector detector;
    QVariantMap config;
    nbm::SdrAudioInput * sdr {new nbm::SdrAudioInput};
    QStringList errors;
    double from {0};

    explicit Station (QVariantMap const& receiver) : config {receiver}
    {
      QObject::connect (sdr, &nbm::SdrAudioInput::sdrError, &detector, [this] (QString text) {errors << text;});
      sdr->moveToThread (&audio.thread);
      QObject::connect (&audio.thread, &QThread::finished, sdr, &QObject::deleteLater);
    }
    bool start ()
    {
      if (!map65.open ()) return false;
      config["enabled"] = false;
      config["iqOutHost"] = "127.0.0.1";
      config["iqOutPort"] = map65.socket.localPort ();
      config["iqOutCenterHz"] = config["centerHz"];
      mapOpen (false);
      QMetaObject::invokeMethod (sdr, [this] {
          sdr->setDial (config["centerHz"].toDouble ());
          sdr->start (QAudioDeviceInfo {}, 1024, &detector, 4);
        }, Qt::BlockingQueuedConnection);
      return true;
    }
    // MAP65 che si apre o si chiude, come lo dice la finestra principale (nbmApplySdrConfig)
    void mapOpen (bool on)
    {
      config["iqOut"] = on;
      QMetaObject::invokeMethod (sdr, [this, c = config] {sdr->setConfig (c);}, Qt::QueuedConnection);
    }
    void mark ()
    {
      from = nowMs ();
      map65.live = 0;
    }
    // quanto e' rimasto fermo di fila, da mark () in qua, il thread dell'audio mentre l'altro andava
    double longestStop ()
    {
      auto const a = audio.since (from), b = twin.since (from);
      double worst = 0;
      for (size_t i = 1; i < a.size (); ++i)
        {
          double const start = a[i - 1], end = a[i];
          if (end - start < MaxStopMs / 2) continue;
          double pc = 0;
          for (size_t k = 1; k < b.size (); ++k) pc = std::max (pc, std::min (b[k], end) - std::max (b[k - 1], start));
          worst = std::max (worst, end - start - pc);
        }
      return worst;
    }
  };

  // Un disco che dormiva: chi apre il file aspetta. Finche' chi ha chiesto un oplock non lo rende, Windows tiene ferma
  // l'apertura degli altri
  struct SleepingDisk
  {
    HANDLE file {INVALID_HANDLE_VALUE}, touched {CreateEventW (nullptr, TRUE, FALSE, nullptr)};
    OVERLAPPED request {};
    std::thread wakes;

    ~SleepingDisk ()
    {
      if (wakes.joinable ())
        {
          SetEvent (touched);
          wakes.join ();
        }
      CloseHandle (touched);
    }
    bool sleeps (QString const& path, int ms)   // falso = il file e' ancora aperto da qualcuno (l'antivirus)
    {
      if (wakes.joinable ()) wakes.join ();
      file = CreateFileW (reinterpret_cast<wchar_t const *> (path.utf16 ()), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                          nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
      if (file == INVALID_HANDLE_VALUE) return false;
      ResetEvent (touched);
      request = {};
      request.hEvent = touched;
      if (DeviceIoControl (file, FSCTL_REQUEST_BATCH_OPLOCK, nullptr, 0, nullptr, 0, nullptr, &request) || GetLastError () != ERROR_IO_PENDING)
        {
          CloseHandle (file);
          return false;
        }
      wakes = std::thread {[this, ms] {
          WaitForSingleObject (touched, INFINITE);
          Sleep (DWORD (ms));
          CloseHandle (file);
        }};
      return true;
    }
  };

  int bridges ()
  {
    int n = 0;
    HANDLE const snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W e {};
    e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW (snap, &e); ok; ok = Process32NextW (snap, &e))
      n += e.th32ParentProcessID == GetCurrentProcessId () && !_wcsicmp (e.szExeFile, L"nbm-extio32.exe");
    CloseHandle (snap);
    return n;
  }
}

class TestNbmSdrNoGap : public QObject
{
  Q_OBJECT

private:
  QLibrary sdrplay_ {QStringLiteral (FAKE_SDRPLAY_DLL)}, d3xx_ {QStringLiteral (FAKE_D3XX_DLL)};
  std::unique_ptr<FakeTciServer> tci_;
  QTemporaryDir folder_;
  SleepingDisk disk_;

  double sdrplay (char const * name) {return reinterpret_cast<double (*) (char const *)> (sdrplay_.resolve ("FAKE_Get")) (name);}

  Receiver receiver (QString const& name)
  {
    Receiver r;
    if (name == "SDRplay")
      {
        r.config = {{"backend", "sdrplay"}, {"rate", 192000}, {"centerHz", 144125000.0}};
        r.slow = [this] (int ms) {reinterpret_cast<void (*) (char const *, double)> (sdrplay_.resolve ("FAKE_Set")) ("slowMs", ms);};
        r.released = [this] {return sdrplay ("Close") == sdrplay ("Open");};
      }
    else if (name == "IC-7610")
      {
        r.config = {{"backend", "ic7610"}, {"device", QStringLiteral (FAKE_D3XX_DLL)}, {"rate", 192000}, {"centerHz", 28125000.0}};
        r.slow = [this] (int ms) {reinterpret_cast<void (*) (int)> (d3xx_.resolve ("FAKE_Slow")) (ms);};
        r.released = [this] {return !reinterpret_cast<int (*) ()> (d3xx_.resolve ("FAKE_Opened")) ();};
      }
    else if (name.contains ("disco"))
      {
        QString const dll = folder_.filePath ("extio_lontana64.dll");
        QFile::copy (QStringLiteral (FINTA64_DLL), dll);
        r.config = {{"backend", "extio"}, {"device", dll}, {"rate", 192000}, {"extioSetRate", true}, {"centerHz", 7100000.0}};
        r.slow = [this, dll] (int ms) {
            bool asleep = false;
            for (int i = 0; i < 50 && !(asleep = disk_.sleeps (dll, ms)); ++i) QTest::qWait (100);
            QVERIFY2 (asleep, "il file della DLL finta resta aperto da un altro programma");
          };
        r.released = [] {return !GetModuleHandleW (L"extio_lontana64.dll");};
      }
    else if (name.startsWith ("ExtIO"))
      {
        bool const inside = name.contains ("64");
        r.config = {{"backend", "extio"}, {"device", inside ? QStringLiteral (FINTA64_DLL) : QStringLiteral (FINTA32_DLL)},
                    {"rate", 192000}, {"extioSetRate", true}, {"centerHz", 7100000.0}};
        r.slow = [] (int ms) {qputenv ("NBM_FINTA_LENTA", QByteArray::number (ms));};
        r.released = [inside] {return inside ? !GetModuleHandleW (L"extio_finta64.dll") : !bridges ();};
      }
    else
      {
        tci_.reset (new FakeTciServer {192000, 1500.0});
        tci_->dds0 = 144125000.0;
        if (tci_->listen ())
          r.config = {{"backend", "tci"}, {"tciControl", tci_->address ()}, {"tciControlRx", 0}, {"rate", 192000},
                      {"centerHz", 144125000.0}};
        r.slow = [] (int) {};
        r.released = [this] {return !tci_->connectedClient ();};
      }
    return r;
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY2 (!GetModuleHandleW (L"sdrplay_api.dll"), "un'altra sdrplay_api.dll e' gia' in memoria");
    QVERIFY2 (sdrplay_.load (), qPrintable (sdrplay_.errorString ()));
    QVERIFY2 (d3xx_.load (), qPrintable (d3xx_.errorString ()));
    QVERIFY (sdrplay_.resolve ("FAKE_Set") && sdrplay_.resolve ("FAKE_Get") && d3xx_.resolve ("FAKE_Slow"));
    qputenv ("NBM_EXTIO32", NBM_EXTIO32_EXE);
    qputenv ("NBM_FINTA_RATE", "48000");
  }

  // Il motore SDRplay cerca «sdrplay_api», e Windows gli da' quella gia' in memoria: dev'essere la finta. Quella vera muoverebbe
  // il ricevitore di chi compila
  void init ()
  {
    wchar_t path[2048] {};
    if (HMODULE const dll = GetModuleHandleW (L"sdrplay_api.dll")) GetModuleFileNameW (dll, path, 2047);
    QCOMPARE (QFileInfo {QString::fromWCharArray (path)}.canonicalFilePath (), QFileInfo {QStringLiteral (FAKE_SDRPLAY_DLL)}.canonicalFilePath ());
    reinterpret_cast<void (*) (int)> (sdrplay_.resolve ("FAKE_Reset")) (255);
    reinterpret_cast<void (*) (int, int, int)> (d3xx_.resolve ("FAKE_Set")) (1, 0xfb, 0);
    reinterpret_cast<void (*) ()> (d3xx_.resolve ("FAKE_Clear")) ();
    reinterpret_cast<void (*) (int)> (d3xx_.resolve ("FAKE_Slow")) (0);
    qunsetenv ("NBM_FINTA_LENTA");
  }

  void openingAndClosing_data ()
  {
    QTest::addColumn<int> ("ms");
    QTest::newRow ("SDRplay") << 150;            // Open, SelectDevice, Init e Update; Uninit, ReleaseDevice e Close
    QTest::newRow ("IC-7610") << 150;            // porta e risposta della radio
    QTest::newRow ("ExtIO a 32 bit") << 600;     // InitHW; StopHW
    QTest::newRow ("ExtIO a 64 bit") << 600;
    QTest::newRow ("ExtIO su un disco che dormiva") << 600;   // il file della DLL, prima di tutto il resto
    QTest::newRow ("TCI") << 0;
  }

  void openingAndClosing ()
  {
    QFETCH (int, ms);
    auto const r = receiver (QTest::currentDataTag ());
    Station s {r.config};
    QVERIFY (s.start ());
    // un ricevitore che ferma l'audio lo fa ogni volta, il PC occupato da altro no: vale la migliore di tre
    double opening = 1e9, closing = 1e9;
    for (int i = 0; i < 3 && std::max (opening, closing) >= MaxStopMs; ++i)
      {
        r.slow (ms);
        s.mark ();
        s.mapOpen (true);
        QTRY_VERIFY_WITH_TIMEOUT (s.map65.live > 9600, 30000);
        double const toOpen = s.longestStop ();
        s.mark ();
        s.mapOpen (false);
        QTRY_VERIFY_WITH_TIMEOUT (r.released (), 10000);
        QTest::qWait (100);
        double const toClose = s.longestStop ();
        qInfo ("%s: aprendo il thread dell'audio si ferma al massimo %.0f ms, chiudendo %.0f ms", QTest::currentDataTag (), toOpen, toClose);
        opening = std::min (opening, toOpen);
        closing = std::min (closing, toClose);
      }
    QVERIFY2 (s.errors.isEmpty (), qPrintable (s.errors.join ('\n')));
    QVERIFY2 (opening < MaxStopMs && closing < MaxStopMs, "fermo troppo a lungo");
  }

  // L'operatore cambia ricevitore mentre una ExtIO si sta aprendo: il secondo si apre solo quando lei se n'e' andata
  void oneAtATime_data ()
  {
    QTest::addColumn<QString> ("name");
    for (auto const& name : {"ExtIO a 32 bit", "ExtIO a 64 bit"}) QTest::newRow (name) << name;
  }

  void oneAtATime ()
  {
    QFETCH (QString, name);
    auto const first = receiver (name), second = receiver ("SDRplay");
    Station s {first.config};
    QVERIFY (s.start ());
    first.slow (1500);
    s.mapOpen (true);
    QTRY_VERIFY (!first.released ());
    QCOMPARE (s.map65.live, 0);
    auto const port = s.config["iqOutPort"];
    s.config = second.config;
    s.config["enabled"] = false;
    s.config["iqOutHost"] = "127.0.0.1";
    s.config["iqOutPort"] = port;
    s.config["iqOutCenterHz"] = s.config["centerHz"];
    s.mapOpen (true);
    QElapsedTimer t;
    for (t.start (); sdrplay ("Open") < 1 && t.elapsed () < 10000;) QTest::qWait (1);
    QCOMPARE (sdrplay ("Open"), 1.0);
    QVERIFY2 (first.released (), "due ricevitori aperti insieme");
    QTRY_VERIFY_WITH_TIMEOUT (s.map65.live > 9600, 10000);
    QVERIFY2 (s.errors.isEmpty (), qPrintable (s.errors.join ('\n')));
  }

  // NBMODES si chiude mentre il ricevitore si sta aprendo: se risponde lo lascia libero, se e' piantato esce lo stesso
  void endsWhileOpening_data ()
  {
    QTest::addColumn<QString> ("name");
    QTest::addColumn<int> ("ms");
    for (auto const& name : {"SDRplay", "IC-7610", "ExtIO a 32 bit", "ExtIO a 64 bit"})
      for (int const ms : {400, 6000}) QTest::newRow (qPrintable (QString {"%1, %2 ms"}.arg (name).arg (ms))) << name << ms;
  }

  void endsWhileOpening ()
  {
    QFETCH (QString, name);
    QFETCH (int, ms);
    auto const r = receiver (name);
    QTRY_VERIFY_WITH_TIMEOUT (r.released (), 10000);
    int const before = nbm::closing::abandonedThreads ();
    QElapsedTimer t;
    {
      Station s {r.config};
      QVERIFY (s.start ());
      r.slow (ms);
      s.mapOpen (true);
      QTest::qWait (150);
      QCOMPARE (s.map65.live, 0);
      t.start ();
    }
    QVERIFY2 (t.elapsed () < nbm::closing::kAudioWaitMs, qPrintable (QString::number (t.elapsed ())));
    if (ms < 1000)
      {
        QVERIFY (r.released ());
        QCOMPARE (int (nbm::closing::abandonedThreads ()), before);
      }
    else if (!name.contains ("32")) QVERIFY (nbm::closing::abandonedThreads () > before);   // uscita diretta (main.cpp)
    r.slow (0);
    QVERIFY (nbm::SdrClosings::wait (nbm::SdrClosings::last (), 15000));
    QTRY_VERIFY_WITH_TIMEOUT (r.released (), 10000);   // la ExtIO dentro NBMODES dorme anche in StopHW: ci mette 12 s
  }

  // Un ricevitore che non finisce di chiudersi (la sua DLL si e' piantata) non ne ferma un altro. Lui invece non si richiama:
  // si dice, e quando la DLL risponde torna libero
  void stuckReceiver ()
  {
    auto const rsp = receiver ("SDRplay"), icom = receiver ("IC-7610");
    Station s {rsp.config}, other {icom.config};
    QVERIFY (s.start () && other.start ());
    s.mapOpen (true);
    QTRY_VERIFY_WITH_TIMEOUT (s.map65.live > 9600, 10000);
    rsp.slow (nbm::SdrClosings::WaitMs + 5000);
    s.mapOpen (false);
    QTRY_COMPARE_WITH_TIMEOUT (sdrplay ("slowCalls"), 1.0, 5000);
    rsp.slow (0);                                // si pianta solo la prima chiamata della chiusura
    s.mapOpen (true);
    other.mapOpen (true);
    QTRY_VERIFY_WITH_TIMEOUT (other.map65.live > 9600 && !s.errors.isEmpty (), nbm::SdrClosings::WaitMs + 4000);
    QCOMPARE (sdrplay ("Uninit"), 0.0);          // e' ancora la'
    QVERIFY2 (s.errors.size () == 1 && s.errors[0].contains ("does not answer"), qPrintable (s.errors.join ('\n')));
    QVERIFY2 (other.errors.isEmpty (), qPrintable (other.errors.join ('\n')));
    QTRY_VERIFY_WITH_TIMEOUT (rsp.released (), 10000);
    QCOMPARE (sdrplay ("Open"), 1.0);
    s.map65.live = 0;
    s.mapOpen (true);                            // come «Apri MAP65»: la stessa configurazione lo riprova
    QTRY_VERIFY_WITH_TIMEOUT (s.map65.live > 9600, 10000);
  }
};

QTEST_GUILESS_MAIN (TestNbmSdrNoGap)
#include "test_nbm_sdr_no_gap.moc"
