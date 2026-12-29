// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): i motori che usano la libreria
// del produttore (RTL-SDR, Airspy, Airspy HF+, HackRF, SoapySDR 0.7 e 0.8) con librerie finte (nbm_fake_usbsdr.cpp): tono alla
// frequenza giusta e dal lato giusto, cambio di centro, campionamento, regolazioni, ricevitore staccato, libreria che manca,
// due canali con lo sfasamento conservato. Mai una libreria vera: NBM_TEST_SDR_LIBS c'e' sempre, vedi init ().
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmSdrUsbLib.hpp"
#include "Audio/NbmSdrClosings.hpp"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QLibrary>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>
#include <complex>
#include <memory>
#include <mutex>
#include <vector>

namespace nbm
{
  std::unique_ptr<IqBackend> makeRtlSdrBackend ();
  std::unique_ptr<IqBackend> makeAirspyBackend ();
  std::unique_ptr<IqBackend> makeAirspyHfBackend ();
  std::unique_ptr<IqBackend> makeHackRfBackend ();
  std::unique_ptr<IqBackend> makeSoapyBackend ();
}

namespace
{
  using Complex = std::complex<float>;
  double constexpr ToneRf = 144146000.0;

  struct Kind
  {
    char const * name;
    char const * folder;
    char const * library;
    std::unique_ptr<nbm::IqBackend> (* make) ();
  };
  Kind const kinds[] {
    {"rtlsdr", "usb", "rtlsdr", nbm::makeRtlSdrBackend}, {"airspy", "usb", "airspy", nbm::makeAirspyBackend},
    {"airspyhf", "usb", "airspyhf", nbm::makeAirspyHfBackend}, {"hackrf", "usb", "hackrf", nbm::makeHackRfBackend},
    {"soapy 0.7", "soapy7", "SoapySDR", nbm::makeSoapyBackend}, {"soapy 0.8", "soapy8", "SoapySDR", nbm::makeSoapyBackend}};

  // la libreria finta di quel motore, e i suoi comandi
  struct Fake
  {
    explicit Fake (Kind const& k)
      : folder {QStringLiteral (FAKE_USB_DIR "/") + k.folder}
#if defined (Q_OS_WIN)
      , lib {folder + '/' + k.library + ".dll"}
#elif defined (Q_OS_MACOS)
      , lib {folder + "/lib" + k.library + ".dylib"}
#else
      , lib {folder + "/lib" + k.library + ".so"}
#endif
    {
      if (!lib.load ()) qFatal ("%s", qPrintable (lib.errorString ()));
      reset = reinterpret_cast<void (*) ()> (lib.resolve ("FAKE_Reset"));
      set = reinterpret_cast<void (*) (char const *, double)> (lib.resolve ("FAKE_Set"));
      get = reinterpret_cast<double (*) (char const *)> (lib.resolve ("FAKE_Get"));
      if (!reset || !set || !get) qFatal ("libreria finta senza comandi");
      qputenv (nbm::usbsdr::Library::TestDir, folder.toUtf8 ());
      reset ();
      set ("inputs", 2);
    }
    ~Fake () {qputenv (nbm::usbsdr::Library::TestDir, FAKE_USB_DIR "/niente");}
    QString folder;
    QLibrary lib;
    void (* reset) () {};
    void (* set) (char const *, double) {};
    double (* get) (char const *) {};

    // tutto chiuso e in ordine, niente dal thread dei campioni, e mai trasmissione ne' tensione sull'antenna
    void finished ()
    {
      QVERIFY (nbm::SdrClosings::wait (nbm::SdrClosings::last (), 10000));
      QCOMPARE (get ("misuse"), 0.0);
      QCOMPARE (get ("fromFeeder"), 0.0);
      QCOMPARE (get ("tx"), 0.0);
      QCOMPARE (get ("bias"), 0.0);
      QCOMPARE (get ("allocated"), get ("freed"));
    }
  };

  struct Receiver
  {
    std::mutex mutex;
    std::vector<Complex> a, b;
    bool opened {false};
    int healths {0};
    QString error;
    QStringList warnings;
    nbm::IqControls controls;
    double movedTo {0};
    std::unique_ptr<nbm::IqBackend> sdr;                // per ultimo: si chiude per primo

    Receiver (Kind const& k, QVariantMap config)
      : sdr {k.make ()}
    {
      if (!config.contains ("centerHz")) config["centerHz"] = 144125000.0;
      if (!config.contains ("rate")) config["rate"] = 192000;
      sdr->onSamples = [this] (Complex const * x, int n) {
          std::lock_guard<std::mutex> l {mutex};
          a.insert (a.end (), x, x + n);
        };
      sdr->onPair = [this] (Complex const * x, Complex const * y, int n) {
          std::lock_guard<std::mutex> l {mutex};
          a.insert (a.end (), x, x + n);
          b.insert (b.end (), y, y + n);
        };
      sdr->onOpened = [this] (QString const& e) {opened = true; error = e;};
      sdr->onControls = [this] (nbm::IqControls const& c) {controls = c;};
      sdr->onHealth = [this] (int code, int) {if (code == 5) ++healths;};
      sdr->onWarning = [this] (QString const& w) {warnings << w;};
      sdr->onCenterChanged = [this] (double hz) {movedTo = hz;};
      QString none;
      sdr->open (config, &none);
      QElapsedTimer t;
      t.start ();
      while (!opened && t.elapsed () < 15000) QTest::qWait (5);
      if (!opened) error = "mai aperto";
    }
    size_t count () {std::lock_guard<std::mutex> l {mutex}; return a.size ();}
    void clear () {std::lock_guard<std::mutex> l {mutex}; a.clear (); b.clear ();}
    // un decimo di secondo di campioni nuovi, saltando l'inizio (filtri ancora vuoti)
    std::vector<Complex> listen ()
    {
      clear ();
      size_t const n = size_t (sdr->sampleRate () / 10);
      QElapsedTimer t;
      t.start ();
      while (count () < 2 * n && t.elapsed () < 15000) QTest::qWait (5);
      std::lock_guard<std::mutex> l {mutex};
      return a.size () < 2 * n ? std::vector<Complex> {} : std::vector<Complex> {a.end () - std::ptrdiff_t (n), a.end ()};
    }
    // frequenza RF del tono, 0 = non c'e'; livello in *level
    double tone (double * level = nullptr)
    {
      auto const x = listen ();
      std::complex<double> sum {0, 0};
      double power = 0;
      for (size_t i = 0; i + 1 < x.size (); ++i)
        {
          sum += std::complex<double> (x[i + 1]) * std::conj (std::complex<double> (x[i]));
          power += std::norm (x[i]);
        }
      if (level) *level = x.empty () ? 0 : std::sqrt (power / double (x.size ()));
      return x.empty () ? 0 : sdr->centerHz () + std::arg (sum) * sdr->sampleRate () / 6.283185307179586;
    }
    nbm::IqControl control (QString const& id) const
    {
      for (auto const& c : controls)
        if (c.id == id) return c;
      return {};
    }
    QString now (QString const& id) const {auto const c = control (id); return c.options.value (c.current);}
    QStringList ids () const {QStringList l; for (auto const& c : controls) l << c.id; return l;}
  };

  void eachKind ()
  {
    QTest::addColumn<int> ("kind");
    for (int i = 0; i < int (sizeof kinds / sizeof *kinds); ++i) QTest::newRow (kinds[i].name) << i;
  }
  enum {Rtl, Air, AirHf, Hack, Soapy7, Soapy8};
}

class TestNbmSdrNative : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void init () {qputenv (nbm::usbsdr::Library::TestDir, FAKE_USB_DIR "/niente");}

  void toneAndCentre_data () {eachKind ();}
  void toneAndCentre ()
  {
    QFETCH (int, kind);
    Fake fake {kinds[kind]};
    {
      Receiver r {kinds[kind], {}};
      QCOMPARE (r.error, QString {});
      double level = 0, hz = r.tone (&level);
      QVERIFY2 (std::abs (hz - ToneRf) < 5, qPrintable (QString::number (hz, 'f', 1)));      // sopra il centro
      QVERIFY2 (std::abs (level - 0.5) < 0.01, qPrintable (QString::number (level)));         // fondo scala 1
      QVERIFY (r.sdr->setCenterHz (144170000.0));
      QTRY_COMPARE (fake.get ("tunedHz"), 144170000.0);
      QTest::qWait (300);
      hz = r.tone (&level);
      QVERIFY2 (std::abs (hz - ToneRf) < 5, qPrintable (QString::number (hz, 'f', 1)));      // e adesso sotto
      QVERIFY (std::abs (level - 0.5) < 0.01);
      QCOMPARE (r.sdr->channels (), 1);
      QCOMPARE (r.healths, 0);
    }
    fake.finished ();
  }

  void rates_data ()
  {
    QTest::addColumn<int> ("kind");
    QTest::addColumn<QString> ("special");
    QTest::addColumn<int> ("wanted");
    QTest::addColumn<double> ("rate");
    QTest::newRow ("rtlsdr 96k") << int (Rtl) << "" << 96000 << 240000.0;
    QTest::newRow ("rtlsdr 192k") << int (Rtl) << "" << 192000 << 240000.0;
    QTest::newRow ("rtlsdr 400k") << int (Rtl) << "" << 400000 << 960000.0;
    QTest::newRow ("rtlsdr troppo") << int (Rtl) << "" << 9000000 << 2400000.0;
    QTest::newRow ("airspy R2 96k") << int (Air) << "" << 96000 << 156250.0;
    QTest::newRow ("airspy R2 192k") << int (Air) << "" << 192000 << 312500.0;
    QTest::newRow ("airspy Mini 192k") << int (Air) << "mini" << 192000 << 375000.0;
    QTest::newRow ("airspy R2 3M") << int (Air) << "" << 3000000 << 5000000.0;
    QTest::newRow ("airspyhf 96k") << int (AirHf) << "" << 96000 << 192000.0;
    QTest::newRow ("airspyhf 200k") << int (AirHf) << "" << 200000 << 256000.0;
    QTest::newRow ("hackrf sotto il minimo") << int (Hack) << "" << 1000 << 125000.0;
    QTest::newRow ("hackrf 192k") << int (Hack) << "" << 192000 << 250000.0;
    QTest::newRow ("hackrf 2M") << int (Hack) << "" << 2000000 << 2000000.0;
    QTest::newRow ("soapy 96k") << int (Soapy8) << "" << 96000 << 100000.0;
    QTest::newRow ("soapy 192k") << int (Soapy8) << "" << 192000 << 192000.0;
    QTest::newRow ("soapy solo alti") << int (Soapy8) << "coarse" << 192000 << 250000.0;
  }
  void rates ()
  {
    QFETCH (int, kind);
    QFETCH (QString, special);
    QFETCH (int, wanted);
    QFETCH (double, rate);
    Fake fake {kinds[kind]};
    if (!special.isEmpty ()) fake.set (special.toLatin1 ().constData (), 1);
    {
      Receiver r {kinds[kind], {{"rate", wanted}}};
      QCOMPARE (r.error, QString {});
      QCOMPARE (r.sdr->sampleRate (), rate);
      double level = 0;
      double const hz = r.tone (&level);
      QVERIFY2 (std::abs (hz - ToneRf) < 5 * rate / 192000 + 5, qPrintable (QString::number (hz, 'f', 1)));
      QVERIFY2 (std::abs (level - 0.5) < 0.01, qPrintable (QString::number (level)));
    }
    fake.finished ();
  }

  void controls_data ()
  {
    QTest::addColumn<int> ("kind");
    QTest::addColumn<QString> ("ids");
    QTest::addColumn<QString> ("id");
    QTest::addColumn<QString> ("option");
    QTest::addColumn<QString> ("sent");
    QTest::addColumn<double> ("value");
    QTest::newRow ("rtlsdr") << int (Rtl) << "direct gain" << "gain" << "32.8 dB" << "gain=" << 328.0;
    QTest::newRow ("rtlsdr AGC") << int (Rtl) << "direct gain" << "gain" << "Automatic" << "manual=" << 0.0;
    QTest::newRow ("airspy") << int (Air) << "gain" << "gain" << "21" << "gain=" << 21.0;
    QTest::newRow ("airspyhf att") << int (AirHf) << "agc att lna" << "att" << "-12 dB" << "att=" << 12.0;
    QTest::newRow ("airspyhf agc") << int (AirHf) << "agc att lna" << "agc" << "Off" << "agc=" << 0.0;
    QTest::newRow ("airspyhf lna") << int (AirHf) << "agc att lna" << "lna" << "On" << "lna=" << 1.0;
    QTest::newRow ("hackrf amp") << int (Hack) << "amp lna vga" << "amp" << "On" << "amp=" << 1.0;
    QTest::newRow ("hackrf lna") << int (Hack) << "amp lna vga" << "lna" << "40 dB" << "lna=" << 40.0;
    QTest::newRow ("hackrf vga") << int (Hack) << "amp lna vga" << "vga" << "62 dB" << "vga=" << 62.0;
    QTest::newRow ("soapy 0.7 gain") << int (Soapy7) << "ant agc gain" << "gain" << "61 dB" << "gain0" << 61.0;
    QTest::newRow ("soapy agc") << int (Soapy8) << "ant agc gain" << "agc" << "On" << "agc0" << 1.0;
    QTest::newRow ("soapy ant") << int (Soapy8) << "ant agc gain" << "ant" << "LNAH" << "ant0" << double ('H');
  }
  // cambiata mentre va, e rimessa da config all'apertura dopo
  void controls ()
  {
    QFETCH (int, kind);
    QFETCH (QString, ids);
    QFETCH (QString, id);
    QFETCH (QString, option);
    QFETCH (QString, sent);
    QFETCH (double, value);
    Fake fake {kinds[kind]};
    auto const key = sent.toLatin1 ();
    {
      Receiver r {kinds[kind], {}};
      QCOMPARE (r.error, QString {});
      QCOMPARE (r.ids ().join (' '), ids);
      for (auto const& c : r.controls)
        {
          QVERIFY (!c.label.isEmpty () && c.current >= 0 && c.current < c.options.size () && c.options.size () <= 40);
          QCOMPARE (QSet<QString> (c.options.begin (), c.options.end ()).size (), c.options.size ());
        }
      int const i = r.control (id).options.indexOf (option);
      QVERIFY2 (i >= 0, qPrintable (r.control (id).options.join (' ')));
      fake.set (key.constData (), -1);
      r.sdr->setControl (id, i);
      QTRY_COMPARE (fake.get (key.constData ()), value);
      QTRY_COMPARE (r.now (id), option);
      if (kind < Soapy7)
        {
          // il ricevitore non la prende: resta quella di prima, e lo si dice
          fake.set ("failSettings", 1);
          int const other = i ? 0 : 1;
          r.controls.clear ();
          r.sdr->setControl (id, other);
          QTRY_VERIFY (!r.controls.isEmpty ());
          QCOMPARE (r.now (id), option);
          fake.set ("failSettings", 0);
        }
      r.controls.clear ();
      r.sdr->setControl (id, 999);
      QTRY_VERIFY (!r.controls.isEmpty ());
      QCOMPARE (r.now (id), option);
    }
    fake.finished ();
    fake.set (key.constData (), -1);
    {
      Receiver r {kinds[kind], {{"controls", QVariantMap {{id, option}, {"altro", "x"}}}}};
      QCOMPARE (r.error, QString {});
      QTRY_COMPARE (r.now (id), option);
      QCOMPARE (fake.get (key.constData ()), value);
    }
    {
      Receiver r {kinds[kind], {{"controls", QVariantMap {{id, "non c'e' piu'"}}}}};
      QCOMPARE (r.error, QString {});
      QVERIFY (r.control (id).current >= 0);
    }
    fake.finished ();
  }

  // HF con le chiavette: ingresso diretto da solo sotto i 24 MHz, e ritorno al sintonizzatore col suo guadagno
  void rtlDirect ()
  {
    Fake fake {kinds[Rtl]};
    {
      Receiver r {kinds[Rtl], {{"centerHz", 14074000.0}, {"controls", QVariantMap {{"gain", "9.0 dB"}}}}};
      QCOMPARE (r.error, QString {});
      QCOMPARE (fake.get ("direct="), 2.0);
      QCOMPARE (fake.get ("tunedHz"), 14074000.0);
      QCOMPARE (fake.get ("gain"), 0.0);          // col sintonizzatore spento non si tocca
      r.sdr->setControl ("direct", 1);            // il sintonizzatore a 14 MHz non ci arriva
      QTest::qWait (200);
      QCOMPARE (r.control ("direct").current, 0);
      QCOMPARE (fake.get ("direct="), 2.0);
      QCOMPARE (fake.get ("tunedHz"), 14074000.0);
      QVERIFY (r.sdr->setCenterHz (144125000.0));
      QTRY_COMPARE (fake.get ("tunedHz"), 144125000.0);
      QCOMPARE (fake.get ("direct="), 0.0);
      QCOMPARE (fake.get ("gain="), 90.0);
      QVERIFY (std::abs (r.tone () - ToneRf) < 5);
    }
    fake.finished ();
    fake.reset ();
    fake.set ("tuner", 6);                        // V4: niente ingresso diretto da solo
    {
      Receiver r {kinds[Rtl], {{"centerHz", 14074000.0}}};
      QVERIFY (r.error.contains ("14.074"));
    }
    fake.finished ();
  }

  void devices_data ()
  {
    QTest::addColumn<int> ("kind");
    QTest::addColumn<QString> ("device");
    QTest::addColumn<int> ("index");
    for (int k = 0; k < 6; ++k)
      {
        QTest::addRow ("%s, il primo", kinds[k].name) << k << "" << 0;
        QTest::addRow ("%s, DLL di un'altra sorgente", kinds[k].name) << k << "C:\\HDSDR\\ExtIO_RTL.dll" << 0;
        QTest::addRow ("%s, indirizzo di un'altra sorgente", kinds[k].name) << k << "192.168.1.20:1234 gain=30" << 0;
        QTest::addRow ("%s, posizione", kinds[k].name) << k << "1" << 1;
        QTest::addRow ("%s, che non c'e'", kinds[k].name) << k << "driver=pippo" << -1;
        QTest::addRow ("%s, posizione che non c'e'", kinds[k].name) << k << "7" << -1;
      }
    QTest::newRow ("rtlsdr, numero di serie") << int (Rtl) << "00000077" << 1;
    QTest::newRow ("airspy, numero di serie") << int (Air) << "0xab12cd00000001" << 1;
    QTest::newRow ("airspyhf, numero di serie") << int (AirHf) << "00AB12CD00000001" << 1;
    QTest::newRow ("hackrf, numero di serie") << int (Hack) << "457863c82f1a2b3d" << 1;
    QTest::newRow ("soapy, argomenti") << int (Soapy8) << "driver=lime,serial=B2" << 1;
    QTest::newRow ("soapy, bias-tee") << int (Soapy8) << "driver=lime,biasT_ctrl=true" << -1;
    QTest::newRow ("soapy, solo il driver") << int (Soapy7) << "lime" << 0;
  }
  void devices ()
  {
    QFETCH (int, kind);
    QFETCH (QString, device);
    QFETCH (int, index);
    Fake fake {kinds[kind]};
    {
      Receiver r {kinds[kind], {{"device", device}}};
      QCOMPARE (r.error.isEmpty (), index >= 0);
      if (index >= 0) QCOMPARE (fake.get ("index"), double (index));
      else QVERIFY2 (r.error.contains (device), qPrintable (r.error));
    }
    fake.finished ();
  }

  // Staccato mentre riceve: detto una volta sola, e poi si riapre
  void unplugged_data ()
  {
    QTest::addColumn<int> ("kind");
    QTest::addColumn<QString> ("how");
    QTest::addColumn<double> ("value");
    for (int k = 0; k < 6; ++k) QTest::addRow ("%s, staccato", kinds[k].name) << k << "plugged" << 0.0;
    QTest::newRow ("rtlsdr, fermo") << int (Rtl) << "stalled" << 1.0;
    QTest::newRow ("hackrf, fermo") << int (Hack) << "stalled" << 1.0;
    QTest::newRow ("soapy, fermo") << int (Soapy8) << "stalled" << 1.0;
  }
  void unplugged ()
  {
    QFETCH (int, kind);
    QFETCH (QString, how);
    QFETCH (double, value);
    Fake fake {kinds[kind]};
    {
      Receiver r {kinds[kind], {}};
      QCOMPARE (r.error, QString {});
      QVERIFY (r.tone () > 0);
      fake.set (how.toLatin1 ().constData (), value);
      QTRY_COMPARE_WITH_TIMEOUT (r.healths, 1, 10000);
      QVERIFY (r.sdr->stopped ());
      QTest::qWait (400);
      QCOMPARE (r.healths, 1);
      QCOMPARE (r.warnings.size (), 1);
      QVERIFY (!r.sdr->setCenterHz (144150000.0));
    }
    fake.finished ();
    fake.set (how.toLatin1 ().constData (), 1 - value);
    {
      Receiver r {kinds[kind], {}};
      QCOMPARE (r.error, QString {});
      QVERIFY (std::abs (r.tone () - ToneRf) < 5);
    }
    fake.finished ();
  }

  void cannotOpen_data () {eachKind ();}
  void cannotOpen ()
  {
    QFETCH (int, kind);
    auto const& k = kinds[kind];
    {
      Receiver r {k, {}};                         // init (): una cartella che non c'e'
      QVERIFY2 (r.error.contains ("not found") && r.error.contains (k.library), qPrintable (r.error));
      QVERIFY (r.sdr->stopped ());
    }
    Fake fake {k};
    fake.set ("plugged", 0);
    {
      Receiver r {k, {}};
      QVERIFY2 (r.error.contains ("connected") || r.error.contains ("finds no receiver"), qPrintable (r.error));
    }
    fake.finished ();
    fake.reset ();
    fake.set ("inputs", 2);
    fake.set ("busy", 1);
    {
      Receiver r {k, {}};
      QVERIFY2 (r.error.contains ("does not open"), qPrintable (r.error));
    }
    fake.finished ();
    fake.reset ();
    fake.set ("inputs", 2);
    fake.set ("failTune", 1);
    {
      Receiver r {k, {}};
      QVERIFY2 (r.error.contains ("144.125"), qPrintable (r.error));
    }
    fake.finished ();
    QCOMPARE (fake.get ("close"), fake.get ("open"));
  }

#if defined (Q_OS_WIN)
  // Una DLL fatta per l'altro tipo di programma, e una che non e' lei
  void wrongLibrary ()
  {
    QTemporaryDir dir;
    QByteArray head (512, '\0');
    head.replace (0, 2, "MZ");
    head[0x3c] = '\x80';
    head.replace (0x80, 4, QByteArray ("PE\0\0", 4));
    quint16 const machine = sizeof (void *) == 8 ? nbm::PeMachineI386 : nbm::PeMachineAmd64;
    head[0x84] = char (machine & 0xff);
    head[0x85] = char (machine >> 8);
    QFile f {dir.filePath ("rtlsdr.dll")};
    QVERIFY (f.open (QIODevice::WriteOnly) && f.write (head) == head.size ());
    f.close ();
    qputenv (nbm::usbsdr::Library::TestDir, dir.path ().toUtf8 ());
    {
      Receiver r {kinds[Rtl], {}};
      QVERIFY2 (r.error.contains (QStringLiteral ("%1-bit copy").arg (8 * int (sizeof (void *)))), qPrintable (r.error));
    }
    QVERIFY (QFile::copy (FAKE_USB_DIR "/usb/airspyhf.dll", dir.filePath ("airspy.dll")));
    {
      Receiver r {kinds[Air], {}};
      QVERIFY2 (r.error.contains ("does not work") && r.error.contains ("airspy_open"), qPrintable (r.error));
    }
  }
#endif

  void openAndClose_data () {eachKind ();}
  void openAndClose ()
  {
    QFETCH (int, kind);
    Fake fake {kinds[kind]};
    for (int i = 0; i < 15; ++i)
      {
        Receiver r {kinds[kind], {}};
        QCOMPARE (r.error, QString {});
        if (i % 3 == 0) QTRY_VERIFY (r.count () > 0);
      }
    fake.finished ();
    QCOMPARE (fake.get ("open"), 15.0);
    QCOMPARE (fake.get ("close"), 15.0);
  }

  void twoChannels_data ()
  {
    QTest::addColumn<int> ("kind");
    QTest::addColumn<bool> ("coarse");
    QTest::newRow ("0.7") << int (Soapy7) << false;
    QTest::newRow ("0.8") << int (Soapy8) << false;
    QTest::newRow ("0.8, decimato") << int (Soapy8) << true;
  }
  void twoChannels ()
  {
    QFETCH (int, kind);
    QFETCH (bool, coarse);
    Fake fake {kinds[kind]};
    fake.set ("coarse", coarse);
    fake.set ("overflow", 3);                     // il PC in ritardo per un attimo non ferma niente
    {
      Receiver r {kinds[kind], {{"dualPol", true}}};
      QCOMPARE (r.error, QString {});
      QCOMPARE (r.sdr->channels (), 2);
      QVERIFY (std::abs (r.tone () - ToneRf) < 5);
      {
        std::lock_guard<std::mutex> l {r.mutex};
        QCOMPARE (r.a.size (), r.b.size ());
        size_t wrong = 0;
        for (size_t i = 0; i < r.a.size (); ++i) wrong += r.b[i] != Complex {-0.5f * r.a[i].imag (), 0.5f * r.a[i].real ()};
        QCOMPARE (wrong, size_t (0));             // 90 gradi e meta' ampiezza, al bit
      }
      QCOMPARE (fake.get ("hz0"), 144125000.0);
      QCOMPARE (fake.get ("hz1"), 144125000.0);
      QCOMPARE (fake.get ("rates"), 2.0);
      r.sdr->setControl ("gain", 5);
      r.sdr->setControl ("ant", 2);
      QTRY_COMPARE (fake.get ("ant1"), double ('L'));
      QCOMPARE (fake.get ("ant0"), double ('L'));
      QCOMPARE (fake.get ("gain1"), -2.0);
      QCOMPARE (fake.get ("gain0"), -2.0);
    }
    fake.finished ();
    fake.set ("inputs", 1);
    {
      Receiver r {kinds[kind], {{"dualPol", true}}};
      QVERIFY2 (r.error.contains ("only one channel"), qPrintable (r.error));
    }
    fake.finished ();
  }
  void oneChannelOnly ()
  {
    for (int k : {Rtl, Air, AirHf, Hack})
      {
        Fake fake {kinds[k]};
        Receiver r {kinds[k], {{"dualPol", true}}};
        QVERIFY2 (r.error.contains ("only one channel"), qPrintable (r.error));
      }
  }

  void soapyOddities ()
  {
    for (int k : {Soapy7, Soapy8})
      {
        Fake fake {kinds[k]};
        fake.set ("abi", 1);
        {
          Receiver r {kinds[k], {}};
          QVERIFY2 (r.error.contains (k == Soapy7 ? "0.6" : "1.0"), qPrintable (r.error));
        }
        fake.set ("abi", k == Soapy8 ? 2 : 0);                 // la 0.9 va come la 0.8
        // sintonia non precisa: il centro vero arriva alla sorgente
        {
          Receiver r {kinds[k], {}};
          QCOMPARE (r.error, QString {});
          fake.set ("offTune", 400);
          r.sdr->setCenterHz (144130000.0);
          QTRY_COMPARE (r.movedTo, 144130400.0);
          QVERIFY (std::abs (r.tone () - ToneRf) < 5);
        }
        fake.finished ();
      }
  }

  // Filtri della decimazione: piatti dove servono, e niente che ci ricade dentro. E quanto costano
  void decimation_data ()
  {
    QTest::addColumn<double> ("fs");
    QTest::newRow ("HackRF 2 MS/s") << 2e6;
    QTest::newRow ("Airspy R2 2,5 MS/s") << 2.5e6;
    QTest::newRow ("Airspy Mini 3 MS/s") << 3e6;
    QTest::newRow ("Airspy R2 10 MS/s") << 10e6;
  }
  void decimation ()
  {
    QFETCH (double, fs);
    double const want = 192000;
    auto const plan = nbm::usbsdr::halved (fs, want);
    int const block = 65536;
    auto const level = [&] (double hz) {
        nbm::usbsdr::Halver h {plan.k};
        std::vector<Complex> x (size_t (block / 4 * 3 + 1));   // un numero dispari: i resti fra un blocco e l'altro
        double phase = 0, power = 0;
        size_t n = 0;
        for (int i = 0; i < 4; ++i)
          {
            for (auto& s : x)
              {
                s = Complex (std::polar (1.0, phase));
                phase = std::remainder (phase + 6.283185307179586 * hz / fs, 6.283185307179586);
              }
            auto const y = h.process (x.data (), int (x.size ()));
            if (i < 1) continue;
            for (int j = 0; j < y.second; ++j) power += std::norm (y.first[j]);
            n += size_t (y.second);
          }
        return 10 * std::log10 (power / double (n) + 1e-30);
      };
    double ripple = 0, alias = -300;
    for (double f = -0.5 * want; f <= 0.5 * want; f += want / 16) ripple = std::max (ripple, std::abs (level (f)));
    for (int m = 1; m < (1 << plan.k); ++m)
      for (double f : {-0.5 * want, -0.2 * want, 0.0, 0.3 * want, 0.5 * want}) alias = std::max (alias, level (m * plan.out () + f));
    std::vector<Complex> x (size_t (block), Complex {0.3f, -0.2f});
    nbm::usbsdr::Halver h {plan.k};
    QElapsedTimer t;
    t.start ();
    double seconds = 0;
    for (; seconds < 2; seconds += block / fs) h.process (x.data (), block);
    double const cpu = 100 * double (t.nsecsElapsed ()) / 1e9 / seconds;
    qInfo ("%.0f / %d = %.0f S/s: ondulazione %.4f dB, ripiegamento %.1f dB, costo %.2f%% di un core", fs, 1 << plan.k, plan.out (), ripple, alias, cpu);
    QVERIFY (plan.out () >= 1.3 * want);
    QVERIFY (ripple < 0.01);
    QVERIFY (alias < -72);
  }
};

QTEST_GUILESS_MAIN (TestNbmSdrNative)
#include "test_nbm_sdr_native.moc"
