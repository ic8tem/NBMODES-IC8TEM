// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): il motore ExtIO con le DLL a
// 32 bit (ponte nbm-extio32.exe) e a 64 bit (ponte nbm-extio64.exe e dentro NBMODES), con DLL finte: niente radio, niente finestre.
// La DLL finta (extio_finta32.c) simula una portante a 7074 kHz e si comanda con variabili d'ambiente (prima di aprirla) e
// con centri sotto i 100 Hz (mentre va).
#include <QtTest>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>
#include <windows.h>
#define PSAPI_VERSION 2
#include <psapi.h>
#include <tlhelp32.h>
#include "Audio/NbmSdrClosings.hpp"
#include "Audio/NbmSdrExtIo.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "widgets/NbmCloseOrder.hpp"

namespace nbm {std::unique_ptr<IqBackend> makeExtIoBackend ();}

namespace
{
  double constexpr Rf = 7074000;       // FINTA_RF
  double constexpr Pi = 3.14159265358979323846;
  // come nella DLL finta
  enum {GuastoInit = 1, GuastoOpen, GuastoStart, CrashInit, BloccoInit, BloccoStop, CrashStop, EsceInit};
  enum {OrdineRate = 1, OrdineCentro, OrdineCrash, OrdineBlocco, OrdineStop, OrdineStart, OrdineFloat, OrdineScambio,
        OrdineTimer, OrdineBlocchi, OrdineRegola, OrdineAtt, OrdineAgc, OrdineMessaggi};

  void finta (QByteArray const& name, int value) {qputenv ("NBM_FINTA_" + name, QByteArray::number (value));}

  // voce 707: close () torna subito e la DLL si chiude in un altro thread: falso = dopo ms non ha ancora finito
  bool closed (int ms) {return nbm::SdrClosings::wait (nbm::SdrClosings::last (), ms);}

  // il motore come lo usa SdrAudioInput, che pero' qui registra tutto
  struct Receiver
  {
    std::unique_ptr<nbm::IqBackend> b {nbm::makeExtIoBackend ()};
    QString error;
    QThread * const home {QThread::currentThread ()};
    std::mutex mutex;
    std::vector<std::complex<float>> x;      // campioni dall'ultimo take ()
    qint64 count {0};
    int wrongRate {0};                       // blocchi col tono non al suo posto secondo sampleRate ()
    double expected {0};                     // Hz del tono in RF meno il centro; 0 = non controllare i blocchi
    std::atomic<int> pauseMs {0};            // onSamples che si ferma, una volta
    std::vector<double> centers, rates;
    std::vector<int> healths;
    QStringList warnings;
    std::vector<nbm::IqControls> controls;
    int opened {0};                          // chiamate a onOpened
    int wrongThread {0};

    Receiver ()
    {
      b->onSamples = [this] (std::complex<float> const * s, int n) {
          if (int const ms = pauseMs.exchange (0)) QThread::msleep (ms);
          double const fs = b->sampleRate ();
          std::lock_guard<std::mutex> lock {mutex};
          count += n;
          if (expected && n > 1)
            {
              // la rotazione da un campione all'altro dice il campionamento vero del blocco
              double const step = std::arg (std::complex<double> {s[1]} * std::conj (std::complex<double> {s[0]}));
              if (std::abs (step - 2 * Pi * expected / fs) > 0.1) ++wrongRate;
            }
          if (x.size () < 4000000) x.insert (x.end (), s, s + n);
        };
      b->onCenterChanged = [this] (double hz) {here (); centers.push_back (hz);};
      b->onRateChanged = [this] (double fs) {
          here ();
          if (fs != b->sampleRate ()) ++wrongThread;
          rates.push_back (fs);
        };
      b->onHealth = [this] (int code, int) {here (); healths.push_back (code);};
      b->onWarning = [this] (QString const& text) {here (); warnings << text;};
      b->onControls = [this] (nbm::IqControls const& list) {here (); controls.push_back (list);};
      b->onOpened = [this] (QString const& e) {here (); ++opened; error = e;};
    }
    ~Receiver () {b->close ();}
    void here () {if (QThread::currentThread () != home) ++wrongThread;}

    // open () torna subito; com'e' andata lo dice onOpened, o error se non e' nemmeno partito
    bool begin (QString const& dll, double center = 7050000, QVariantMap config = {})
    {
      config["device"] = dll;
      config["centerHz"] = center;
      if (!config.contains ("rate")) config["rate"] = 96000;
      error.clear ();
      opened = 0;
      return b->open (config, &error);
    }

    bool open (QString const& dll, double center = 7050000, QVariantMap const& config = {})
    {
      if (!begin (dll, center, config)) return false;
      QElapsedTimer t;
      t.start ();
      while (b->opening () && t.elapsed () < 20000)
        {
          QCoreApplication::processEvents ();
          QThread::msleep (1);
        }
      if (b->opening ()) error = "non ha detto com'e' andata";
      else if (opened != 1) error = QString {"onOpened %1 volte"}.arg (opened);
      if (error.isEmpty ()) return true;
      b->close ();
      return false;
    }

    void clear ()
    {
      std::lock_guard<std::mutex> lock {mutex};
      x.clear ();
    }

    // i prossimi n campioni di fila
    std::vector<std::complex<float>> take (size_t n)
    {
      clear ();
      QElapsedTimer t;
      t.start ();
      for (;;)
        {
          QCoreApplication::processEvents ();
          {
            std::lock_guard<std::mutex> lock {mutex};
            if (x.size () >= n || t.elapsed () > 3000) return x;
          }
          QThread::msleep (5);
        }
    }

    // frequenza del tono dal centro (Hz, col segno), ampiezza e salti di fase (campioni persi, doppi o di un altro blocco)
    struct Tone {double hz, amplitude; int jumps; size_t n;};
    Tone tone (size_t n = 9600)
    {
      auto const s = take (n);
      if (s.size () < n) return {0, 0, 0, s.size ()};
      std::complex<double> turn {0, 0};
      double power = 0;
      for (size_t i = 1; i < s.size (); ++i)
        {
          turn += std::complex<double> {s[i]} * std::conj (std::complex<double> {s[i-1]});
          power += std::norm (s[i]);
        }
      double const step = std::arg (turn);
      int jumps = 0;
      for (size_t i = 1; i < s.size (); ++i)
        {
          auto const d = std::complex<double> {s[i]} * std::conj (std::complex<double> {s[i-1]})
            * std::polar (1.0, -step);
          if (std::abs (std::arg (d)) > 0.1) ++jumps;
        }
      return {step * b->sampleRate () / (2 * Pi), std::sqrt (power / (s.size () - 1)), jumps, s.size ()};
    }

    // il tono e' dove deve essere: alla RF di sempre, qualunque sia il centro. La DLL finta, come una radio, cambia i campioni
    // un attimo dopo aver risposto: si riprova
    bool inPlace (double amplitudeError = 0.001)
    {
      for (int attempt = 1;; ++attempt)
        {
          auto const t = tone ();
          if (std::abs (b->centerHz () + t.hz - Rf) < 1 && std::abs (t.amplitude - 0.5) < amplitudeError && !t.jumps)
            return true;
          if (attempt < 20 && t.n) continue;
          qWarning ("centro %.1f, tono a %.2f Hz, ampiezza %.5f, %d salti, %d campioni", b->centerHz (), t.hz, t.amplitude,
                    t.jumps, int (t.n));
          return false;
        }
    }
  };

  // ponti avviati da questo processo (o da parent) e ancora vivi
  std::vector<DWORD> bridges (DWORD parent = GetCurrentProcessId ())
  {
    std::vector<DWORD> v;
    HANDLE const snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W e {};
    e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW (snap, &e); ok; ok = Process32NextW (snap, &e))
      if (e.th32ParentProcessID == parent
          && (!_wcsicmp (e.szExeFile, L"nbm-extio32.exe") || !_wcsicmp (e.szExeFile, L"nbm-extio64.exe"))) v.push_back (e.th32ProcessID);
    CloseHandle (snap);
    return v;
  }

  // Un processo da tenere d'occhio anche dopo la sua fine (l'handle impedisce che il numero passi a un altro)
  struct Watched
  {
    HANDLE h;
    explicit Watched (DWORD pid)
      : h {OpenProcess (SYNCHRONIZE | PROCESS_TERMINATE | PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid)} {}
    ~Watched () {if (h) CloseHandle (h);}
    bool ends (int ms) const {return h && WaitForSingleObject (h, ms) == WAIT_OBJECT_0;}
    // cicli del processore usati fin qui: GetProcessTimes conta a scatti di 15 ms e i lavori brevi non li vede
    double cycles () const
    {
      ULONG64 n = 0;
      QueryProcessCycleTime (h, &n);
      return double (n);
    }
  };

  DWORD handles ()
  {
    DWORD n = 0;
    GetProcessHandleCount (GetCurrentProcess (), &n);
    return n;
  }

  // «NBMODES» che si chiude di colpo: apre la DLL, lo dice e resta li' finche' non lo si termina
  int child (QStringList const& args)
  {
    Receiver r;
    bool const ok = r.open (args.value (2), 7050000, {{"extioCloseMs", 1000}});
    std::printf ("%s\n", ok ? "PRONTO" : qPrintable (r.error));    // nel registro questa parola non c'e'
    std::fflush (stdout);
    return ok ? QCoreApplication::exec () : 1;
  }
}

class TestNbmExtIoBridge : public QObject
{
  Q_OBJECT

private:
  QString const dll32 {FINTA32_DLL}, poor32 {FINTA32_POVERA_DLL}, dll64 {FINTA64_DLL};

private slots:
  void initTestCase ()
  {
    QVERIFY2 (QFileInfo::exists (dll32) && QFileInfo::exists (poor32) && QFileInfo::exists (dll64), "DLL finte non compilate");
  }

  void init ()
  {
    qputenv ("NBM_EXTIO32", NBM_EXTIO32_EXE);
    qputenv ("NBM_EXTIO64", NBM_EXTIO64_EXE);
    qunsetenv ("NBM_EXTIO_DIRECT");
    for (auto const * n : {"RATE", "TIPO", "CNT", "GUASTO", "NOME", "ORDINE", "LENTA", "REGOLE", "GUADAGNI", "DICE", "MUTA"}) qunsetenv (QByteArray ("NBM_FINTA_") + n);
    QVERIFY (bridges ().empty ());
  }

  // nessuna prova lascia un ponte in giro. Con il PC carico Windows puo' metterci piu' di un secondo a togliere un processo
  // gia' terminato
  void cleanup () {QTRY_COMPARE_WITH_TIMEOUT (int (bridges ().size ()), 0, 10000);}

  // ---- col ponte ----

  void opening ()
  {
    Receiver r;
    QVERIFY2 (r.open (dll32, 7050300), qPrintable (r.error));
    QCOMPARE (r.b->name (), QString {"extio"});                // impostazioni e finestre non cambiano
    QCOMPARE (r.b->label (), QString {"ExtIO Finta a 32 bit"});
    QCOMPARE (r.b->sampleRate (), 96000.0);
    QCOMPARE (r.b->centerHz (), 7050000.0);                    // quello vero: la DLL va a passi di 1 kHz
    QCOMPARE (int (bridges ().size ()), 1);
    QVERIFY (!r.b->stopped ());
    QVERIFY (r.inPlace ());                                    // a +24 kHz: il verso di I e Q e' giusto
    r.b->close ();
    QVERIFY (r.warnings.isEmpty ());
  }

  // voce 833 (IK0XBX): la DLL dell'IC-7610 cerca FTD3XX.dll per nome, e il pacchetto di Icom la mette nella sottocartella
  // col nome della DLL: C:/Program Files (x86)/HDSDR/ExtIO_IC7610/FTD3XX.dll
  void ftdiInTheSubfolder ()
  {
    qputenv ("NBM_FINTA_NOME", "2");
    QTemporaryDir d;
    QString const dll = d.filePath ("ExtIO_IC7610.dll");
    QVERIFY (QFile::copy (dll32, dll));
    {
      Receiver r;
      QVERIFY (!r.open (dll));                                   // senza: la DLL di Icom non parte
      QVERIFY2 (!r.error.isEmpty (), "nessun errore");
    }
    QVERIFY (QDir {d.path ()}.mkpath ("ExtIO_IC7610"));
    QVERIFY (QFile::copy (dll32, d.filePath ("ExtIO_IC7610/FTD3XX.dll")));
    Receiver r;
    QVERIFY2 (r.open (dll, 7050300), qPrintable (r.error));
    QVERIFY (r.inPlace ());
    r.b->close ();
  }

  // voce 833: il centro vale quello che dice la radio quando la DLL parte, non quando la si e' chiesta; finche' non lo dice si aspetta
  void startsWhereTheRadioIsNow ()
  {
    double radio = 0;
    Receiver r;
    std::vector<double> asked;
    r.b->radioCentre = [&] {return radio;};
    r.b->onCenterAsked = [&] (double hz) {asked.push_back (hz);};
    QVERIFY (r.begin (dll32, 3573000, {{"extioHoldCenter", true}}));
    QTest::qWait (1500);
    QCOMPARE (int (bridges ().size ()), 0);
    QVERIFY (r.b->opening ());
    radio = 7070000;
    QTRY_COMPARE_WITH_TIMEOUT (r.opened, 1, 20000);
    QCOMPARE (r.error, QString {});
    QCOMPARE (r.b->centerHz (), 7070000.0);
    QVERIFY (r.inPlace ());
    QVERIFY (asked.empty ());                                    // niente per il paracadute
    r.b->close ();
    // il ponte appena chiuso resta qualche istante nell'elenco di Windows e veniva contato al posto di quello nuovo (1/1)
    QTRY_COMPARE_WITH_TIMEOUT (int (bridges ().size ()), 0, 10000);
    // banda cambiata mentre la DLL parte: la DLL riporta li' la radio, e il paracadute lo sa
    qputenv ("NBM_FINTA_LENTA", "1500");
    QVERIFY (r.begin (dll32, 3573000, {{"extioHoldCenter", true}}));
    for (int i = 0; i < 500 && bridges ().empty (); ++i) QTest::qWait (20);   // a passi corti: la DLL finta parte in 1,5 s
    QCOMPARE (int (bridges ().size ()), 1);
    radio = 14074000;
    QTRY_COMPARE_WITH_TIMEOUT (r.opened, 1, 20000);
    QCOMPARE (asked, std::vector<double> {7070000});
  }

  void center ()
  {
    Receiver r;
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    QVERIFY (r.b->setCenterHz (7080700));                      // sopra il tono: a -6 kHz
    QCOMPARE (r.b->centerHz (), 7080700.0);                    // in attesa della risposta
    QTRY_COMPARE (r.b->centerHz (), 7080000.0);
    QCOMPARE (r.centers, std::vector<double> {7080000});
    QVERIFY (r.inPlace ());
    // la stessa richiesta non si ripete, altrimenti onCenterChanged -> applyDial -> setCenterHz girerebbe per sempre
    QVERIFY (!r.b->setCenterHz (7080700));
    QTest::qWait (100);
    QCOMPARE (int (r.centers.size ()), 1);
    // fuori dai limiti la DLL resta dov'era e il motore lo dice
    QVERIFY (r.b->setCenterHz (50e6));
    QTRY_COMPARE (r.b->centerHz (), 7080000.0);
    QVERIFY (r.inPlace ());
    // manopola girata in fretta: conta l'ultima
    for (int i = 0; i <= 507; ++i) r.b->setCenterHz (7040000 + 100 * i);
    QTRY_COMPARE (r.b->centerHz (), 7090000.0);
    QVERIFY (r.inPlace ());
    QCOMPARE (r.wrongThread, 0);
  }

  // la sorgente, a ogni risposta, richiede a turno due centri che la DLL rifiuta: deve finire
  void refusedCenters ()
  {
    Receiver r;
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    auto const onCenter = r.b->onCenterChanged;
    r.b->onCenterChanged = [&] (double hz) {
        onCenter (hz);
        r.b->setCenterHz (r.centers.size () % 2 ? 50e6 : 60e6);
      };
    QVERIFY (r.b->setCenterHz (60e6));
    QTRY_VERIFY (r.centers.size () > 1);
    size_t n = 0;
    for (int i = 0; i < 10 && n != r.centers.size (); ++i)
      {
        n = r.centers.size ();
        QTest::qWait (300);
      }
    QCOMPARE (r.centers.size (), n);
    QVERIFY2 (n < 8, qPrintable (QString::number (n)));
    QCOMPARE (r.b->centerHz (), 7050000.0);
    r.b->onCenterChanged = onCenter;
    QVERIFY (r.b->setCenterHz (7080000));                      // una richiesta nuova va
    QTest::qWait (100);
    QCOMPARE (r.b->centerHz (), 7080000.0);
    QVERIFY (r.inPlace ());
  }

  void eventsFromDll ()
  {
    Receiver r;
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    {
      std::lock_guard<std::mutex> lock {r.mutex};
      r.expected = Rf - 7050000;
    }
    r.b->setCenterHz (OrdineRate);                             // la DLL passa a 192 kS/s e, ripartendo, si sposta di 1 kHz
    QTRY_COMPARE (r.rates, std::vector<double> {192000});
    QCOMPARE (r.b->sampleRate (), 192000.0);
    QTRY_COMPARE (r.b->centerHz (), 7051000.0);
    QVERIFY (r.inPlace ());
    {
      std::lock_guard<std::mutex> lock {r.mutex};
      QCOMPARE (r.wrongRate, 0);                               // mai campioni di un campionamento con sampleRate () dell'altro
      r.expected = 0;
    }
    r.b->setCenterHz (OrdineCentro);
    QTRY_COMPARE (r.b->centerHz (), 7076000.0);
    QVERIFY (r.inPlace ());
    r.b->setCenterHz (OrdineTimer);                            // arriva da un timer di Windows della DLL
    QTRY_COMPARE (r.b->centerHz (), 7081000.0);
    QVERIFY (r.inPlace ());
    QVERIFY (r.healths.empty ());
    r.b->setCenterHz (OrdineStop);
    QTRY_VERIFY (r.b->stopped ());
    QCOMPARE (r.healths, std::vector<int> {5});
    QCOMPARE (r.warnings.size (), 1);
    r.clear ();
    QTest::qWait (150);
    QVERIFY (r.x.empty ());
    r.b->setCenterHz (OrdineStart);
    QTRY_VERIFY (!r.b->stopped ());
    QCOMPARE (r.healths.back (), 0);
    QTRY_COMPARE (r.b->centerHz (), 7081000.0);
    QVERIFY (r.inPlace ());
    QCOMPARE (r.wrongThread, 0);                               // tutto nel thread di open ()
  }

  // il cambio di campionamento dal thread dei dati della DLL, come fanno quelle vere
  void eventsFromDllThread ()
  {
    finta ("ORDINE", OrdineRate);
    Receiver r;
    r.expected = Rf - 7050000;
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    QTRY_COMPARE (r.rates, std::vector<double> {192000});
    QTRY_COMPARE (r.b->centerHz (), 7051000.0);
    QVERIFY (r.inPlace ());
    std::lock_guard<std::mutex> lock {r.mutex};
    QCOMPARE (r.wrongRate, 0);
    QCOMPARE (r.wrongThread, 0);
  }

  void formats_data ()
  {
    QTest::addColumn<int> ("type");
    QTest::addColumn<double> ("error");
    QTest::newRow ("3, 16 bit") << 3 << 0.001;
    QTest::newRow ("5, 24 bit") << 5 << 0.0001;
    QTest::newRow ("6, 24 bit in 32") << 6 << 0.0001;
    QTest::newRow ("7, virgola mobile") << 7 << 0.0001;
    QTest::newRow ("8, HPSDR") << 8 << 0.0001;
    QTest::newRow ("9, 8 bit senza segno") << 9 << 0.005;
    QTest::newRow ("10, 8 bit") << 10 << 0.006;
    QTest::newRow ("11, 32 bit pieni") << 11 << 0.0001;
    QTest::newRow ("6, ma 32 bit pieni") << 66 << 0.0001;
  }

  void formats ()
  {
    QFETCH (int, type);
    QFETCH (double, error);
    finta ("TIPO", type);
    Receiver r;
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    QVERIFY (r.inPlace (error));
  }

  void formatChanges ()
  {
    Receiver r;
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    r.b->setCenterHz (OrdineFloat);
    QTest::qWait (100);
    QTRY_COMPARE (r.b->centerHz (), 7050000.0);
    QVERIFY (r.inPlace (0.0001));
    r.b->setCenterHz (OrdineScambio);
    QTest::qWait (100);
    QTRY_COMPARE (r.b->centerHz (), 7050000.0);
    QVERIFY (r.inPlace (0.0001));
  }

  // «Buffer Size» delle DLL SDRplay cambiato mentre vanno: blocchi piu' lunghi di quelli detti in StartHW, dichiarati con lo
  // stato 100 allo stesso campionamento. Prima se ne prendeva solo l'inizio
  void longerBlocks_data ()
  {
    QTest::addColumn<QString> ("dll");
    QTest::newRow ("32 bit") << dll32;
    QTest::newRow ("64 bit") << dll64;
    QTest::newRow ("64 bit dentro NBMODES") << dll64;
  }

  void longerBlocks ()
  {
    QFETCH (QString, dll);
    if (QByteArray {QTest::currentDataTag ()}.contains ("dentro")) qputenv ("NBM_EXTIO_DIRECT", "1");
    Receiver r;
    QVERIFY2 (r.open (dll), qPrintable (r.error));
    QVERIFY (r.inPlace ());
    r.b->setCenterHz (OrdineBlocchi);
    QTest::qWait (200);
    QVERIFY (r.inPlace ());
    QCOMPARE (r.b->sampleRate (), 96000.0);
    qint64 const before = [&] {std::lock_guard<std::mutex> lock {r.mutex}; return r.count;} ();
    QElapsedTimer t;
    t.start ();
    QTest::qWait (1000);
    std::lock_guard<std::mutex> lock {r.mutex};
    double const rate = double (r.count - before) * 1000 / t.elapsed ();
    QVERIFY2 (std::abs (rate - 96000) < 8000, qPrintable (QString::number (rate)));   // a blocchi di 43 ms
  }

  void strangeCount ()                                         // cnt che non sono le coppie: vale StartHW, come in HDSDR
  {
    finta ("CNT", 2048);
    Receiver r;
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    QVERIFY (r.inPlace ());
  }

  void options ()
  {
    Receiver r;
    // il campionamento piu' basso della DLL che basti: 48000, 250000, 192000 e 2000000 fra cui scegliere
    QVERIFY2 (r.open (dll32, 7050000, {{"extioSetRate", true}, {"rate", 100000}, {"extioShowGui", true}}),
              qPrintable (r.error));
    QCOMPARE (r.b->sampleRate (), 192000.0);
    QCOMPARE (r.b->centerHz (), 7053000.0);                    // ShowGUI della DLL finta sposta il centro di 3 kHz
    QVERIFY (r.inPlace ());
  }

  // comando «mostra» mentre la DLL va, direttamente sul collegamento
  void showWhileRunning ()
  {
    struct Log : nbm::extio::Listener
    {
      std::mutex mutex;
      std::vector<double> centers;
      std::atomic<bool> hello {false};
      void message (NbmExtIoHeader const& head, void const * data) override
      {
        if (head.type == NbmExtIoMsgHello) hello = true;
        if (head.type != NbmExtIoMsgCenter) return;
        double hz;
        std::memcpy (&hz, data, sizeof hz);
        std::lock_guard<std::mutex> lock {mutex};
        centers.push_back (hz);
      }
      void flush () override {}
      void gone (QString const&) override {}
      std::vector<double> seen () {std::lock_guard<std::mutex> lock {mutex}; return centers;}
    } log;
    auto const link = nbm::extio::makeBridgeLink ();
    nbm::extio::Params p;
    p.dll = QFileInfo {dll32}.absoluteFilePath ();
    p.centerHz = 7050000;
    link->start (p, &log);
    QTRY_VERIFY (log.hello);
    link->showGui (true);
    QTRY_COMPARE (log.seen (), std::vector<double> {7053000});
    link->showGui (false);
    QTRY_COMPARE (log.seen (), (std::vector<double> {7053000, 7050000}));
    link->stop (true);
  }

  // voce 806 (IK0NHT): il centro della DLL dell'IC-7610 e' la frequenza della radio. NBMODES non la sposta mai, nemmeno mentre si
  // apre, e segue il centro che dice lei
  void radioCenter ()
  {
    for (bool const direct : {false, true})
    for (auto const& dll : {dll32, dll64})
      {
        if (direct) qputenv ("NBM_EXTIO_DIRECT", "1");
        QTemporaryDir temp;
        QString const icom = temp.filePath ("ExtIO_IC7610.dll");
        QVERIFY (QFile::copy (dll, icom));
        Receiver r;
        QVERIFY (r.begin (icom));
        QVERIFY (!r.b->setCenterHz (7020000));
        QTRY_VERIFY (!r.b->opening ());
        QVERIFY2 (r.error.isEmpty (), qPrintable (r.error));
        QVERIFY (!r.b->setCenterHz (7020000));
        QTest::qWait (200);
        QCOMPARE (r.b->centerHz (), 7050000.0);
        QVERIFY (r.centers.empty ());
        r.b->showWindow (true);                                  // la radio cambia frequenza (qui di 3 kHz) e la DLL lo dice
        QTRY_COMPARE (r.centers, std::vector<double> {7053000});
        QCOMPARE (r.b->centerHz (), 7053000.0);
        QVERIFY (r.inPlace ());
        r.b->close ();
        QVERIFY (closed (10000));
      }
  }

  // DLL coi nomi decorati e le sole funzioni obbligatorie, in una cartella con spazi e accenti, che importa una DLL accanto e
  // ne carica un'altra per nome
  void poorDll ()
  {
    QTemporaryDir temp;
    QString const folder = temp.filePath (QString::fromUtf8 ("DLL ExtIO \xc3\xa8 qui"));
    QVERIFY (QDir {}.mkpath (folder));
    QString const dll = folder + "/ExtIO povera.dll";
    QVERIFY (QFile::copy (poor32, dll));
    Receiver r;
    QVERIFY (!r.open (dll));                                   // manca extio_finta32.dll
    QVERIFY2 (r.error.contains ("Visual C++"), qPrintable (r.error));
    QVERIFY (QFile::copy (dll32, folder + "/extio_finta32.dll") && QFile::copy (dll32, folder + "/per_nome.dll"));
    finta ("NOME", 1);
    QVERIFY2 (r.open (dll), qPrintable (r.error));
    QCOMPARE (r.b->sampleRate (), 96000.0);                    // senza GetHWSR quello della finestra SDR
    QCOMPARE (r.b->centerHz (), 7050000.0);                    // senza GetHWLO quello chiesto
    QVERIFY (r.inPlace ());
    QVERIFY (r.b->setCenterHz (7080000));
    QTest::qWait (100);
    QCOMPARE (r.b->centerHz (), 7080000.0);
    QVERIFY (r.inPlace ());
    r.b->close ();
  }

  void errors ()
  {
    Receiver r;
    QVERIFY (!r.open ("Z:/non/esiste/ExtIO_niente.dll"));
    QVERIFY2 (r.error.startsWith ("ExtIO DLL not loaded:"), qPrintable (r.error));
    QVERIFY (!r.open (qEnvironmentVariable ("SystemRoot") + "/SysWOW64/version.dll"));
    QVERIFY2 (r.error.contains ("not a complete ExtIO"), qPrintable (r.error));
    finta ("GUASTO", GuastoInit);
    QVERIFY (!r.open (dll32));
    QCOMPARE (r.error, QString {"InitHW: device not found"});
    finta ("GUASTO", GuastoOpen);
    QVERIFY (!r.open (dll32));
    QCOMPARE (r.error, QString {"OpenHW: opening failed"});
    finta ("GUASTO", GuastoStart);
    QVERIFY (!r.open (dll32));
    QCOMPARE (r.error, QString {"StartHW: stream not started"});
    finta ("GUASTO", CrashInit);
    QVERIFY (!r.open (dll32));
    QVERIFY2 (r.error.contains ("0xc0000005"), qPrintable (r.error));
    finta ("GUASTO", 0);
    finta ("TIPO", 4);                                         // I/Q dalla scheda audio
    QVERIFY (!r.open (dll32));
    QCOMPARE (r.error, QString {"ExtIO I/Q format 4 not supported"});
    qputenv ("NBM_EXTIO32", "C:/non/esiste/nbm-extio32.exe");
    QVERIFY (!r.open (dll32));
    QVERIFY2 (r.error.contains ("bridge") && r.error.contains ("missing"), qPrintable (r.error));
    qunsetenv ("NBM_EXTIO32");                                 // il posto di serie: accanto a questa prova non c'e'
    QVERIFY (!r.open (dll32));
    QVERIFY2 (r.error.contains ("extio32\\nbm-extio32.exe"), qPrintable (r.error));
    QVERIFY (r.warnings.isEmpty () && r.healths.empty ());
  }

  // Nel thread che apre ci sono anche l'audio della radio e la trasmissione: una DLL che non risponde non lo ferma mai, ne'
  // aprendo ne' chiudendo, e la radio torna libera per chi riprova
  void dllHangsOpening ()
  {
    finta ("GUASTO", BloccoInit);
    Receiver r;
    QElapsedTimer t;
    qint64 slowest = 0;
    auto const quick = [&] (std::function<void ()> const& f) {
        t.start ();
        f ();
        slowest = std::max (slowest, t.elapsed ());
      };
    bool began = false;
    quick ([&] {began = r.begin (dll32, 7050000, {{"extioOpenMs", 2000}});});
    QVERIFY (began && r.b->opening () && !r.b->stopped ());
    quick ([&] {r.b->setCenterHz (7060000);});
    QTRY_VERIFY_WITH_TIMEOUT (!r.b->opening (), 8000);
    QVERIFY2 (r.error.contains ("InitHW"), qPrintable (r.error));
    QVERIFY (r.b->stopped () && r.opened == 1);
    quick ([&] {r.b->close ();});
    // chiusa mentre si apre: nessun errore
    quick ([&] {began = r.begin (dll32);});
    QVERIFY (began);
    QTRY_VERIFY (!bridges ().empty ());
    quick ([&] {r.b->close ();});
    QTest::qWait (50);
    QCOMPARE (r.opened, 0);
    QVERIFY (r.error.isEmpty ());
    // e chi riprova aspetta che il ponte di prima se ne vada, ma non nel thread che apre
    finta ("GUASTO", 0);
    quick ([&] {began = r.begin (dll32);});
    QVERIFY (began);
    QTRY_VERIFY_WITH_TIMEOUT (!r.b->opening (), 15000);
    QVERIFY2 (r.error.isEmpty () && r.opened == 1, qPrintable (r.error));
    QCOMPARE (int (bridges ().size ()), 1);
    QVERIFY (r.inPlace ());
    qInfo ("una DLL che non risponde ferma il thread della sorgente al massimo %lld ms", slowest);
    QVERIFY2 (slowest < 1500, qPrintable (QString::number (slowest)));   // chi l'aspettasse ci metterebbe almeno 2000
  }

  // centro chiesto mentre la DLL si sta ancora aprendo: vale quello, non quello del saluto. Subito se ne sta guardando il file
  // (voce 707), dopo e' dentro InitHW
  void centerWhileOpening ()
  {
    for (bool const direct : {false, true})
    for (auto const& dll : {dll32, dll64})
      for (int const after : {0, 300})
        {
          if (direct) qputenv ("NBM_EXTIO_DIRECT", "1");
          finta ("LENTA", after ? 800 : 0);
          Receiver r;
          QVERIFY (r.begin (dll));
          if (after) QTest::qWait (after);
          QVERIFY (r.b->opening ());
          QVERIFY (r.b->setCenterHz (7080700));
          finta ("LENTA", 0);
          QTRY_VERIFY (!r.b->opening ());
          QVERIFY2 (r.error.isEmpty (), qPrintable (r.error));
          QTRY_COMPARE (r.b->centerHz (), 7080000.0);
          QVERIFY (r.inPlace ());
        }
  }

  void dllHangsClosing ()
  {
    for (bool const tuning : {false, true})
      {
        finta ("GUASTO", tuning ? 0 : BloccoStop);
        Receiver r;
        QVERIFY2 (r.open (dll32), qPrintable (r.error));
        if (tuning)
          {
            QVERIFY (r.b->setCenterHz (OrdineBlocco));         // SetHWLO non torna piu', ma la sorgente non aspetta
            QTest::qWait (50);
            QVERIFY (r.b->setCenterHz (7060000));
          }
        QElapsedTimer t;
        t.start ();
        r.b->close ();
        QVERIFY2 (t.elapsed () < 2000, qPrintable (QString::number (t.elapsed ())));   // chi l'aspettasse, i 2500 di extioCloseMs
        QVERIFY (closed (nbm::closing::kSdrWaitMs));           // e la fine di NBMODES fa in tempo ad aspettarla
        QVERIFY (bridges ().empty ());
      }
  }

  void dllCrashes ()
  {
    Receiver r;
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    r.b->setCenterHz (OrdineCrash);
    QTRY_VERIFY (r.b->stopped ());
    QCOMPARE (r.warnings.size (), 1);
    QVERIFY2 (r.warnings[0].contains ("0xc0000005"), qPrintable (r.warnings[0]));
    QCOMPARE (r.healths, std::vector<int> {5});
    QVERIFY (!r.b->setCenterHz (7060000));
    QTRY_VERIFY (bridges ().empty ());
    QVERIFY2 (r.open (dll32), qPrintable (r.error));           // si riprova con lo stesso motore
    QVERIFY (!r.b->stopped () && r.inPlace ());
    r.b->close ();
    finta ("GUASTO", CrashStop);                               // errore mentre si chiude: nessun avviso, e' finita comunque
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    r.b->close ();
    QVERIFY (closed (2400));                                   // non i 2500 di extioCloseMs
    QCoreApplication::processEvents ();
    QCOMPARE (r.warnings.size (), 1);
  }

  void bridgeKilled ()
  {
    Receiver r;
    QVERIFY2 (r.open (dll32), qPrintable (r.error));
    auto const pids = bridges ();
    QCOMPARE (int (pids.size ()), 1);
    QVERIFY (TerminateProcess (Watched {pids[0]}.h, 77));
    QTRY_VERIFY (r.b->stopped ());
    QVERIFY2 (r.warnings.value (0).contains ("0x4d"), qPrintable (r.warnings.value (0)));
    r.b->close ();
    QVERIFY (closed (1000));
  }

  void openAndCloseTwentyTimes ()
  {
    {
      Receiver r;                                              // la prima volta carica quello che resta per sempre
      QVERIFY2 (r.open (dll32), qPrintable (r.error));
    }
    QVERIFY (closed (10000));
    DWORD const before = handles ();
    QElapsedTimer t;
    t.start ();
    for (int i = 0; i < 20; ++i)
      {
        Receiver r;
        QVERIFY2 (r.open (dll32), qPrintable (r.error));
        if (i % 5 == 0) QVERIFY (r.inPlace ());                // e a volte si chiude appena aperto
        r.b->close ();
        QTRY_VERIFY (bridges ().empty ());
      }
    QVERIFY (closed (10000));
    DWORD const after = handles ();
    qInfo ("20 aperture e chiusure: %.0f ms l'una, handle da %lu a %lu", t.elapsed () / 20.0, before, after);
    QVERIFY (after <= before + 3);
  }

  // voce 707: chiusa prima che il file della DLL sia letto, o appena partita. Non resta indietro niente, e poi si apre come sempre
  void closesAtOnce ()
  {
    for (bool const direct : {false, true})
    for (auto const& dll : {dll32, dll64})
      {
        if (direct) qputenv ("NBM_EXTIO_DIRECT", "1");
        Receiver r;
        for (int i = 0; i < 30; ++i)
          {
            QVERIFY (r.begin (dll));
            if (i % 3) QTest::qWait (i % 3 * 5);
            r.b->close ();
            QVERIFY (!r.b->opening ());
          }
        r.opened = 0;
        QTest::qWait (50);
        QCOMPARE (r.opened, 0);                                // le aperture lasciate non si fanno piu' sentire
        QVERIFY2 (r.open (dll), qPrintable (r.error));
        QVERIFY (r.inPlace ());
        QVERIFY (r.warnings.isEmpty () && r.healths.empty ());
      }
    QVERIFY (closed (10000));
    QTRY_COMPARE (nbm::closing::abandonedThreads ().load (), 0);
  }

  void twoAtOnce ()                                            // due NBMODES aperti: nessun nome in comune
  {
    Receiver a, b;
    QVERIFY2 (a.open (dll32), qPrintable (a.error));
    finta ("RATE", 192000);
    QVERIFY2 (b.open (dll32, 7090000), qPrintable (b.error));
    QCOMPARE (int (bridges ().size ()), 2);
    QVERIFY (a.inPlace () && b.inPlace ());
    a.b->close ();
    QVERIFY (b.inPlace ());
  }

  void nbmodesDies ()
  {
    for (int const guasto : {0, int (BloccoStop)})
      {
        finta ("GUASTO", guasto);
        QProcess p;
        p.start (QCoreApplication::applicationFilePath (), {"--figlio", dll32});
        QByteArray out;
        while (!out.contains ("PRONTO") && p.waitForReadyRead (20000)) out += p.readAll ();   // nel mezzo c'e' il registro
        QVERIFY2 (out.contains ("PRONTO"), out.constData ());
        auto const pids = bridges (DWORD (p.processId ()));
        QCOMPARE (int (pids.size ()), 1);
        Watched const bridge {pids[0]};
        QVERIFY (bridge.h && !bridge.ends (0));
        QElapsedTimer t;
        t.start ();
        p.kill ();
        QVERIFY (p.waitForFinished ());
        QVERIFY (bridge.ends (6000));
        qInfo ("NBMODES terminato di colpo%s: il ponte esce dopo %lld ms", guasto ? ", DLL piantata" : "", t.elapsed ());
      }
  }

  // 2 MS/s in tempo reale: nessun campione perso e ponte che costa poco
  void twoMegasamples ()
  {
    int constexpr Period = 2000, Seconds = 3;                  // il tono si ripete ogni 1 ms
    finta ("RATE", 2000000);
    Receiver r;
    std::vector<std::complex<float>> last (Period);
    qint64 n = 0, wrong = 0;
    std::atomic<qint64> seen {0};
    r.b->onSamples = [&] (std::complex<float> const * s, int k) {
        for (int i = 0; i < k; ++i, ++n)
          {
            auto& before = last[size_t (n % Period)];
            if (n >= Period && std::norm (s[i] - before) > 1e-6f) ++wrong;
            before = s[i];
          }
        seen = n;
      };
    QVERIFY2 (r.open (dll32, 7037000), qPrintable (r.error));
    QCOMPARE (r.b->sampleRate (), 2e6);
    Watched const bridge {bridges ()[0]}, self {GetCurrentProcessId ()};
    QTest::qWait (300);
    double const cpu = bridge.cycles (), own = self.cycles ();
    auto const clock = __rdtsc ();
    qint64 const from = seen;
    QElapsedTimer t;
    t.start ();
    QTest::qWait (1000 * Seconds);
    double const elapsed = t.nsecsElapsed () * 1e-9, core = double (__rdtsc () - clock) / 100;
    qint64 const got = seen - from;
    double const load = (bridge.cycles () - cpu) / core, ownLoad = (self.cycles () - own) / core;
    PROCESS_MEMORY_COUNTERS_EX m {};
    GetProcessMemoryInfo (bridge.h, reinterpret_cast<PROCESS_MEMORY_COUNTERS *> (&m), sizeof m);
    r.b->close ();
    qInfo ("2 MS/s per %d s: %.2f milioni di coppie, %lld fuori posto; ponte %.2f %% di un core, %.1f MB in RAM (%.1f suoi); "
           "NBMODES %.2f %%", Seconds, got * 1e-6, wrong, load, m.WorkingSetSize / 1048576.0, m.PrivateUsage / 1048576.0, ownLoad);
    QCOMPARE (wrong, qint64 (0));
    QVERIFY2 (std::abs (got / (2e6 * elapsed) - 1) < 0.1, qPrintable (QString::number (got / elapsed)));
    QVERIFY2 (load < 10, qPrintable (QString::number (load)));
  }

  // NBMODES fermo per 2 s a 2 MS/s: i campioni persi diventano zeri e il tempo resta giusto
  void slowReader ()
  {
    int constexpr Period = 2000;
    finta ("RATE", 2000000);
    Receiver r;
    std::vector<std::complex<float>> first;
    qint64 n = 0, zeros = 0, wrong = 0;
    std::atomic<int> pause {0};
    r.b->onSamples = [&] (std::complex<float> const * s, int k) {
        if (int const ms = pause.exchange (0)) QThread::msleep (ms);
        for (int i = 0; i < k; ++i, ++n)
          {
            if (n < Period) first.push_back (s[i]);
            else if (s[i] == std::complex<float> {}) ++zeros;
            else if (std::norm (s[i] - first[size_t (n % Period)]) > 1e-6f) ++wrong;
          }
      };
    QVERIFY2 (r.open (dll32, 7037000), qPrintable (r.error));
    QTest::qWait (300);
    pause = 2000;
    QTest::qWait (3000);
    r.b->close ();
    qInfo ("fermo per 2 s: %.2f s di zeri, %lld campioni fuori posto", zeros / 2e6, wrong);
    QVERIFY (zeros > 400000 && zeros < 2400000);
    QCOMPARE (wrong, qint64 (0));
  }

  // ---- voce 813: DLL a 64 bit col suo ponte, regolazioni, guadagni, messaggi ----

private:
  // le stesse prove nei tre modi: ponte a 32 bit, ponte a 64 bit, dentro NBMODES
  void threeWays ()
  {
    QTest::addColumn<QString> ("dll");
    QTest::addColumn<bool> ("direct");
    QTest::newRow ("ponte a 32 bit") << dll32 << false;
    QTest::newRow ("ponte a 64 bit") << dll64 << false;
    QTest::newRow ("dentro NBMODES") << dll64 << true;
  }

  static QJsonArray saved (QString const& file, QString const& dll)
  {
    QFile f {file};
    if (!f.open (QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson (f.readAll ()).object ().value ("dlls").toObject ().value (QFileInfo {dll}.fileName ().toLower ()).toArray ();
  }

  static QByteArray content (QString const& file)
  {
    QFile f {file};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
  }

  static nbm::IqControl control (nbm::IqControls const& list, QString const& id)
  {
    for (auto const& c : list) if (c.id == id) return c;
    return {};
  }

private slots:
  void wideBridge ()
  {
    Receiver r;
    QVERIFY2 (r.open (dll64, 7050300), qPrintable (r.error));
    QCOMPARE (int (bridges ().size ()), 1);
    QCOMPARE (r.b->label (), QString {"ExtIO Finta a 64 bit"});
    QVERIFY (r.inPlace ());
    QVERIFY (r.b->setCenterHz (7080700));
    QTRY_COMPARE (r.b->centerHz (), 7080000.0);
    QVERIFY (r.inPlace ());
    r.b->setCenterHz (OrdineCrash);                            // errore in un thread della DLL
    QTRY_VERIFY (r.b->stopped ());
    QVERIFY2 (r.warnings.value (0).contains ("0xc0000005"), qPrintable (r.warnings.value (0)));
    r.b->close ();
    finta ("GUASTO", CrashInit);                               // e nel thread dell'ospite
    QVERIFY (!r.open (dll64));
    QVERIFY2 (r.error.contains ("0xc0000005"), qPrintable (r.error));
    finta ("GUASTO", 0);
    QVERIFY2 (r.open (dll64), qPrintable (r.error));
    QVERIFY (r.inPlace ());
  }

  // una DLL che chiude il programma che la usa: NBMODES resta, e lo dice
  void dllExits ()
  {
    for (auto const& dll : {dll32, dll64})
      {
        finta ("GUASTO", EsceInit);
        Receiver r;
        QVERIFY (!r.open (dll));
        QVERIFY2 (r.error.contains ("0x5"), qPrintable (r.error));
        finta ("GUASTO", 0);
        QVERIFY2 (r.open (dll), qPrintable (r.error));
        QVERIFY (r.inPlace ());
      }
  }

  // il ponte a 64 bit manca, non e' un programma, o finisce senza aver detto niente: la DLL si apre dentro NBMODES, col centro
  // chiesto intanto
  void withoutWideBridge ()
  {
    QTemporaryDir temp;
    QString const broken = temp.filePath ("nbm-extio64.exe");
    SetErrorMode (SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);   // nessuna finestra di Windows per quello rotto
    {
      QFile f {broken};
      QVERIFY (f.open (QIODevice::WriteOnly) && f.write ("non sono un programma") > 0);
    }
    for (auto const& exe : {QString {"C:/non/esiste/nbm-extio64.exe"}, broken, qEnvironmentVariable ("SystemRoot") + "/System32/hostname.exe"})
      {
        qputenv ("NBM_EXTIO64", exe.toLocal8Bit ());
        Receiver r;
        QVERIFY (r.begin (dll64));
        QTest::qWait (5);
        QVERIFY (r.b->setCenterHz (7080700));
        QTRY_VERIFY_WITH_TIMEOUT (!r.b->opening (), 15000);
        QVERIFY2 (r.error.isEmpty () && r.opened == 1, qPrintable (exe + ": " + r.error));
        QVERIFY (bridges ().empty ());
        QTRY_COMPARE (r.b->centerHz (), 7080000.0);
        QVERIFY (r.inPlace ());
        QVERIFY (r.warnings.isEmpty ());
        r.b->close ();
        QVERIFY (closed (10000));
      }
  }

  void settings_data () {threeWays ();}
  void settings ()
  {
    QFETCH (QString, dll);
    QFETCH (bool, direct);
    if (direct) qputenv ("NBM_EXTIO_DIRECT", "1");
    QTemporaryDir temp;
    QString const file = temp.filePath ("cartella nuova/extio.json");
    QVariantMap const config {{"extioSettings", file}};
    QJsonArray good {"Finta 813", "07", QJsonObject {{"base64", "/w=="}}, ""};
    finta ("DICE", 1);
    finta ("REGOLE", 1);
    {
      Receiver r;                                              // senza file da usare: niente si chiede e niente si scrive
      QVERIFY2 (r.open (dll), qPrintable (r.error));
      QTRY_COMPARE (r.warnings, QStringList {"ExtIO: i2 i5 i6 i7 i8 i9 i10 i11"});
      r.b->close ();
      QVERIFY (closed (10000));
      QVERIFY (QDir {temp.path ()}.isEmpty ());
    }
    {
      Receiver r;                                              // la prima volta: niente da rimettere, si conserva chiudendo
      QVERIFY2 (r.open (dll, 7050000, config), qPrintable (r.error));
      QTRY_COMPARE (r.warnings, QStringList {"ExtIO: i1 i2 i5 i6 i7 i8 i9 i10 i11"});
      QVERIFY (!QFile::exists (file));
      r.b->close ();
      QVERIFY (closed (10000));
      QCOMPARE (saved (file, dll), good);
    }
    {
      Receiver r;                                              // la seconda si rimettono, e un cambio si conserva mentre va
      QVERIFY2 (r.open (dll, 7050000, config), qPrintable (r.error));
      QTRY_COMPARE (r.warnings, QStringList {"ExtIO: i1 i2 i5 i6 i7 i8 i9 i10 i11 -1=Finta 813 0=Finta 813 1=07 2=ff 3="});
      r.b->setCenterHz (OrdineRegola);
      QTest::qWait (200);
      QCOMPARE (saved (file, dll), good);                      // non subito
      good[1] = "08";
      QTRY_COMPARE_WITH_TIMEOUT (saved (file, dll), good, 8000);
      QVERIFY (r.inPlace ());
      auto const before = content (file);
      if (!direct)
        {
          r.b->setCenterHz (OrdineRegola);                     // cambiata e poi errore: resta l'ultimo buono
          r.b->setCenterHz (OrdineCrash);
          QTRY_VERIFY (r.b->stopped ());
        }
      r.b->close ();
      QVERIFY (closed (10000));
      if (!direct) QCOMPARE (content (file), before);
    }
    if (!direct)
      {
        auto const before = content (file);
        finta ("REGOLE", 3);                                   // errore mentre le da'
        Receiver r;
        QVERIFY2 (r.open (dll, 7050000, config), qPrintable (r.error));
        r.b->close ();
        QVERIFY (closed (10000));
        QCOMPARE (content (file), before);
        finta ("REGOLE", 1);
        finta ("GUASTO", GuastoOpen);                          // non aperta: non si chiede niente
        QVERIFY (!r.open (dll, 7050000, config));
        QVERIFY (closed (10000));
        QCOMPARE (content (file), before);
        finta ("GUASTO", 0);
      }
    // il bias-tee acceso nella finestra della DLL: ne' conservato ne' rimesso
    finta ("REGOLE", 4);
    good << QString {QChar {1}};
    for (int i = 0; i < 2; ++i)
      {
        Receiver r;
        QVERIFY2 (r.open (dll, 7050000, config), qPrintable (r.error));
        QTRY_COMPARE (r.warnings.size (), 1);
        QVERIFY2 (r.warnings[0].contains (" 3=") && !r.warnings[0].contains (" 4="), qPrintable (r.warnings[0]));
        r.b->close ();
        QVERIFY (closed (10000));
        QCOMPARE (saved (file, dll).size (), 5);
        QCOMPARE (saved (file, dll)[4], good[4]);
      }
    // spazzatura: ne' memoria rovinata ne' attese; e quelle di un'altra DLL restano
    QString const other = temp.filePath ("ExtIO_Altra.dll");
    QVERIFY (QFile::copy (dll, other));
    finta ("REGOLE", 2);
    for (int i = 0; i < 2; ++i)                                // la seconda volta si rimettono tutte: quasi 1 MB
      {
        Receiver r;
        QVERIFY2 (r.open (other, 7050000, config), qPrintable (r.error));
        QVERIFY (r.inPlace ());
        r.b->close ();
        QVERIFY (closed (10000));
        auto const list = saved (file, other);
        QCOMPARE (list.size (), NBM_EXTIO_MAX_SETTINGS);
        QCOMPARE (list[999].toString ().size (), NBM_EXTIO_MAX_SETTING);
      }
    QCOMPARE (saved (file, dll), good);
    // un file rovinato non impedisce di aprire
    {
      QFile f {file};
      QVERIFY (f.open (QIODevice::WriteOnly) && f.write ("{\"dlls\": {") > 0);
    }
    finta ("REGOLE", 1);
    Receiver r;
    QVERIFY2 (r.open (dll, 7050000, config), qPrintable (r.error));
    QTRY_VERIFY (r.warnings.value (0).endsWith (" i11"));
  }

  void controls_data () {threeWays ();}
  void controls ()
  {
    QFETCH (QString, dll);
    QFETCH (bool, direct);
    if (direct) qputenv ("NBM_EXTIO_DIRECT", "1");
    {
      Receiver r;                                              // una DLL che non ne ha
      QVERIFY2 (r.open (dll), qPrintable (r.error));
      QTest::qWait (200);
      QVERIFY (r.controls.empty ());
    }
    finta ("GUADAGNI", 1);
    {
      Receiver r;
      QVERIFY2 (r.open (dll), qPrintable (r.error));
      QTRY_COMPARE (int (r.controls.size ()), 1);
      auto list = r.controls.back ();
      QCOMPARE (list.size (), 3);
      QCOMPARE (control (list, "att").options, (QStringList {"-20 dB", "-10 dB", "0 dB", "+10 dB"}));
      QCOMPARE (control (list, "att").label, QString {"Attenuator"});
      QCOMPARE (control (list, "att").current, 2);
      QCOMPARE (control (list, "mgc").options, (QStringList {"0 dB", "14.5 dB", "29.7 dB"}));
      QCOMPARE (control (list, "mgc").current, 1);
      QCOMPARE (control (list, "agc").options, (QStringList {"Manuale", "Lento"}));
      QCOMPARE (control (list, "agc").current, 0);
      r.b->setCenterHz (OrdineAtt);                            // cambiato dalla finestra della DLL
      QTRY_COMPARE (control (r.controls.back (), "att").current, 0);
      r.b->setControl ("att", 1);
      QTRY_COMPARE (control (r.controls.back (), "att").current, 1);
      size_t const n = r.controls.size ();
      r.b->setControl ("att", 3);                              // rifiutato: la finestra torna al valore vero
      QTRY_COMPARE (r.controls.size (), n + 1);
      QCOMPARE (control (r.controls.back (), "att").current, 1);
      r.b->setControl ("att", 4);                              // fuori dall'elenco, o sconosciuto: niente
      r.b->setControl ("ant", 0);
      r.b->setControl ("mgc", 2);
      QTRY_COMPARE (control (r.controls.back (), "mgc").current, 2);
      r.b->setCenterHz (OrdineAgc);                            // con l'AGC il guadagno manuale non serve
      QTRY_COMPARE (r.controls.back ().size (), 2);
      QCOMPARE (control (r.controls.back (), "agc").current, 1);
      r.b->setControl ("agc", 0);
      QTRY_COMPARE (r.controls.back ().size (), 3);
      QCOMPARE (control (r.controls.back (), "mgc").current, 2);
      QCOMPARE (r.wrongThread, 0);
      QVERIFY (r.inPlace ());
      r.b->close ();
      QVERIFY (closed (10000));
    }
    {
      Receiver r;                                              // quelle salvate dalla finestra
      QVariantMap const wanted {{"att", "-10 dB"}, {"mgc", "29.7 dB"}, {"agc", "non c'e' piu'"}};
      QVERIFY2 (r.open (dll, 7050000, {{"controls", wanted}}), qPrintable (r.error));
      QTRY_VERIFY (!r.controls.empty () && control (r.controls.back (), "att").current == 1
                   && control (r.controls.back (), "mgc").current == 2);
      QCOMPARE (control (r.controls.back (), "agc").current, 0);
      r.b->close ();
      QVERIFY (closed (10000));
    }
    finta ("GUADAGNI", 2);                                     // annuncia un cambio dentro la lettura: non si gira a vuoto
    Receiver r;
    QVERIFY2 (r.open (dll), qPrintable (r.error));
    QTRY_VERIFY (!r.controls.empty ());
    QVERIFY (r.b->setCenterHz (7080000));
    QVERIFY (r.inPlace ());
    QCOMPARE (int (r.controls.size ()), 1);
  }

  void messages_data () {threeWays ();}
  void messages ()
  {
    QFETCH (QString, dll);
    QFETCH (bool, direct);
    if (direct) qputenv ("NBM_EXTIO_DIRECT", "1");
    Receiver r;
    QVERIFY2 (r.open (dll), qPrintable (r.error));
    r.b->setCenterHz (OrdineMessaggi);
    // 151 e 152 solo nel registro; lo stesso avviso ripetuto una volta sola
    QTRY_COMPARE (r.warnings, (QStringList {"ExtIO: a", "ExtIO: b", "ExtIO: c", "ExtIO: z"}));
    QVERIFY (r.inPlace ());
    QTest::qWait (100);
    QCOMPARE (r.warnings.size (), 4);
    QVERIFY (r.healths.empty () && !r.b->stopped ());
    QCOMPARE (r.wrongThread, 0);
  }

  // ---- DLL a 64 bit, dentro NBMODES ----

  void direct ()
  {
    qputenv ("NBM_EXTIO_DIRECT", "1");
    for (int i = 0; i < 3; ++i)
      {
        Receiver r;
        QVERIFY2 (r.open (dll64, 7050300, {{"extioShowGui", i == 1}}), qPrintable (r.error));
        QVERIFY (bridges ().empty ());
        QCOMPARE (r.b->label (), QString {"ExtIO Finta a 64 bit"});
        QCOMPARE (r.b->centerHz (), i == 1 ? 7053000.0 : 7050000.0);
        QVERIFY (r.inPlace ());
        QVERIFY (r.b->setCenterHz (7080700));
        QTRY_COMPARE (r.b->centerHz (), 7080000.0);
        QVERIFY (r.inPlace ());
        {
          std::lock_guard<std::mutex> lock {r.mutex};
          r.expected = Rf - r.b->centerHz ();
        }
        r.b->setCenterHz (OrdineRate);
        QTRY_COMPARE (r.rates, std::vector<double> {192000});
        QTRY_COMPARE (r.b->centerHz (), 7081000.0);
        QVERIFY (r.inPlace ());
        {
          std::lock_guard<std::mutex> lock {r.mutex};
          QCOMPARE (r.wrongRate, 0);
        }
        r.expected = 0;
        r.b->setCenterHz (OrdineTimer);
        QTRY_COMPARE (r.b->centerHz (), 7086000.0);
        QVERIFY (r.inPlace ());
        QCOMPARE (r.wrongThread, 0);
        // un'altra sorgente ExtIO nello stesso programma: la callback e' una sola
        Receiver other;
        QVERIFY (!other.open (dll64, 7050000, {{"extioCloseMs", 200}}));
        QVERIFY2 (other.error.contains ("busy"), qPrintable (other.error));
        r.b->close ();
      }
  }

  void directErrors ()
  {
    qputenv ("NBM_EXTIO_DIRECT", "1");
    Receiver r;
    finta ("GUASTO", GuastoInit);
    QVERIFY (!r.open (dll64));
    QCOMPARE (r.error, QString {"InitHW: device not found"});
    finta ("GUASTO", GuastoStart);
    QVERIFY (!r.open (dll64));
    QCOMPARE (r.error, QString {"StartHW: stream not started"});
    QVERIFY (!r.open (QCoreApplication::applicationFilePath () + "/niente.dll"));
    QVERIFY (r.error.startsWith ("ExtIO DLL not loaded:"));
    QVERIFY (!r.open (qEnvironmentVariable ("SystemRoot") + "/System32/version.dll"));
    QVERIFY2 (r.error.contains ("not a complete ExtIO"), qPrintable (r.error));
    finta ("GUASTO", 0);
    QVERIFY2 (r.open (dll64), qPrintable (r.error));
    QVERIFY (r.inPlace ());
  }

  // per ultima: la DLL piantata resta nel processo di prova
  void zDirectHangs ()
  {
    qputenv ("NBM_EXTIO_DIRECT", "1");
    finta ("GUASTO", BloccoStop);
    Receiver r;
    QVERIFY2 (r.open (dll64), qPrintable (r.error));
    QTRY_COMPARE (nbm::closing::abandonedThreads ().load (), 0);   // le DLL lasciate mentre si aprivano se ne sono andate
    QElapsedTimer t;
    t.start ();
    r.b->close ();
    QVERIFY2 (t.elapsed () < 2000, qPrintable (QString::number (t.elapsed ())));   // chi l'aspettasse, i 2500 di extioCloseMs
    QVERIFY (closed (nbm::closing::kSdrWaitMs));
    QCOMPARE (nbm::closing::abandonedThreads ().load (), 1);   // NBMODES uscira' senza passare da lei (main.cpp)
    r.clear ();
    QTest::qWait (100);
    QVERIFY (r.x.empty ());                                    // la DLL chiama ancora, ma non arriva piu' niente
    finta ("GUASTO", 0);
    QVERIFY (!r.open (dll64, 7050000, {{"extioCloseMs", 500}}));
    QVERIFY2 (r.error.contains ("restart NBMODES"), qPrintable (r.error));
    QVERIFY2 (r.open (dll32), qPrintable (r.error));           // il ponte invece va
    QVERIFY (r.inPlace ());
  }
};

int main (int argc, char * argv[])
{
  QCoreApplication app {argc, argv};
  if (app.arguments ().value (1) == "--figlio") return child (app.arguments ());
  TestNbmExtIoBridge t;
  return QTest::qExec (&t, argc, argv);
}

#include "test_nbm_extio_bridge.moc"
