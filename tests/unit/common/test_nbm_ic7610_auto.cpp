// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 833, IK0XBX: «crea un ibrido di funzionamento»): «IC-7610 (automatico)». La scelta della strada
// (Audio/NbmIc7610Auto.hpp) e la sorgente SDR vera con la FTD3XX.dll e la DLL ExtIO a 32 bit finte. Niente radio: la FTD3XX.dll
// finta sta accanto a questa prova, dove il motore la cerca per prima, e Program Files e' una cartella vuota.
#include "Audio/NbmIc7610Auto.hpp"
#include "Audio/NbmSdrClosings.hpp"
#include "Audio/NbmSdrInput.hpp"

#include <QDir>
#include <QFile>
#include <QLibrary>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>
#include <complex>
#include <windows.h>
#include <tlhelp32.h>

using namespace nbm;
using ic7610::File;
using ic7610::Kind;
using ic7610::Route;
using M = d3xx::PeMachine;
using U = d3xx::UsbDriver;

namespace
{
  QString text (QList<ic7610::Step> const& steps)
  {
    QStringList l;
    for (auto const& s : steps) l << (s.route == Route::Direct ? "D" : "E") + (s.file.isEmpty () ? QString {} : ':' + s.file);
    return l.join (' ');
  }

  // ponti della ExtIO vivi, avviati da qui
  int bridges ()
  {
    int n = 0;
    HANDLE const snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W e {};
    e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW (snap, &e); ok; ok = Process32NextW (snap, &e))
      if (e.th32ParentProcessID == GetCurrentProcessId () && QString::fromWCharArray (e.szExeFile).startsWith ("nbm-extio", Qt::CaseInsensitive)) ++n;
    CloseHandle (snap);
    return n;
  }

  struct Station
  {
    SdrAudioInput sdr;
    QVariantMap config;
    QStringList errors, warnings;
    QString label;
    double centre {0};
    qint64 samples {0};
    int health {0};
    qint64 upMs {0};
    QVector<short> last;                 // l'ultimo secondo del canale largo
    Station ()
    {
      QObject::connect (&sdr, &SdrAudioInput::sdrError, [this] (QString t) {errors << t;});
      QObject::connect (&sdr, &SdrAudioInput::sdrWarning, [this] (QString t) {warnings << t;});
      QObject::connect (&sdr, &SdrAudioInput::wideChannel, [this] (int, QVector<short> x, qint64) {
          samples += x.size ();
          last += x;
          if (last.size () > 12000) last.remove (0, last.size () - 12000);
        });
      QObject::connect (&sdr, &SdrAudioInput::sdrStats, [this] (QString l, double, double c, bool, qint64, int h, int, qint64 up, bool, bool) {
          health = h;
          upMs = up;
          label = l;
          centre = c;
        });
    }
    // quanta parte dell'ultimo secondo e' il tono a 1000 Hz: la DLL ExtIO finta ha una portante a 7074 kHz
    double tone () const
    {
      std::complex<double> sum {0, 0};
      double power = 0;
      for (int i = 0; i < last.size (); ++i)
        {
          sum += double (last[i]) * std::polar (1.0, -2 * 3.14159265358979 * i / 12.0);
          power += double (last[i]) * last[i];
        }
      return power > 0 ? 2 * std::norm (sum) / (power * last.size ()) : 0;
    }
    void open (QString const& backend, QString const& device, bool radioKnown = true, double dial = 7074000.0, double shift = 0)
    {
      config = {{"enabled", false}, {"backend", backend}, {"device", device}, {"rate", 192000}, {"centerHz", 28000000.0},
                      {"wideDials", QVariantList {dial}}, {"radioKnown", radioKnown}, {"icomCatMs", 1000}};
      sdr.setConfig (config);
      sdr.setRadioShift (shift);
      sdr.setDial (dial);
      sdr.startSecondOnly ();
    }
  };
}

class TestNbmIc7610Auto : public QObject
{
  Q_OBJECT

  QTemporaryDir temp_;
  QLibrary ftdi_ {QCoreApplication::applicationDirPath () + QStringLiteral ("/FTD3XX.dll")};
  void (* set_) (int, int, int) {};
  void (* clear_) () {};
  int (* opened_) () {};
  int (* misuse_) () {};
  QString extio_;                      // come sul PC di IK0XBX

  static void finta (char const * name, int value) {qputenv ((QByteArray ("NBM_FINTA_") + name).constData (), QByteArray::number (value));}

private Q_SLOTS:
  void initTestCase ()
  {
    QFile::remove (ftdi_.fileName ());
    QVERIFY (QFile::copy (QStringLiteral (FAKE_D3XX_DLL), ftdi_.fileName ()));
    QVERIFY2 (ftdi_.load (), qPrintable (ftdi_.errorString ()));
    set_ = reinterpret_cast<decltype (set_)> (ftdi_.resolve ("FAKE_Set"));
    clear_ = reinterpret_cast<decltype (clear_)> (ftdi_.resolve ("FAKE_Clear"));
    opened_ = reinterpret_cast<decltype (opened_)> (ftdi_.resolve ("FAKE_Opened"));
    misuse_ = reinterpret_cast<decltype (misuse_)> (ftdi_.resolve ("FAKE_Misuse"));
    QVERIFY (set_ && clear_ && opened_ && misuse_);
    QDir const pf {temp_.path ()};
    QVERIFY (pf.mkpath ("pf/HDSDR/ExtIO_IC7610") && pf.mkpath ("vuota"));
    extio_ = pf.filePath ("pf/HDSDR/ExtIO_IC7610.dll");
    QVERIFY (QFile::copy (QStringLiteral (FINTA32_DLL), extio_));
    // la FTD3XX.dll a 32 bit nella sottocartella: qui basta una DLL a 32 bit qualunque
    QVERIFY (QFile::copy (QStringLiteral (FINTA32_DLL), pf.filePath ("pf/HDSDR/ExtIO_IC7610/FTD3XX.dll")));
    qputenv ("NBM_EXTIO32", NBM_EXTIO32_EXE);
  }

  void init ()
  {
    for (auto const * v : {"ProgramFiles", "ProgramW6432", "ProgramFiles(x86)"}) qputenv (v, temp_.filePath ("vuota").toLocal8Bit ());
    qputenv ("NBM_TEST_USB_DRIVER", "FTDIBUS3");
    for (auto const * v : {"NBM_FINTA_GUASTO", "NBM_FINTA_MUTA"}) qunsetenv (v);
    finta ("RATE", 1920000);
    finta ("NOME", 2);                 // senza la FTD3XX.dll della sottocartella non parte
    set_ (1, 0xfb, 0);
    clear_ ();
  }

  void cleanup ()
  {
    QVERIFY (SdrClosings::wait (SdrClosings::last (), 20000));
    QVERIFY (!opened_ ());
    QTRY_COMPARE_WITH_TIMEOUT (bridges (), 0, 10000);
    QCOMPARE (misuse_ (), 0);
  }

  void cleanupTestCase ()
  {
    ftdi_.unload ();
    QFile::remove (ftdi_.fileName ());
  }

  void order ()
  {
    File const e32 {"e32", Kind::ExtIo, M::X86}, e64 {"e64", Kind::ExtIo, M::X64}, d32 {"d32", Kind::D3xx, M::X86}, d64 {"d64", Kind::D3xx, M::X64},
      other {"altra", Kind::Other, M::X86}, gone {"manca", Kind::ExtIo, M::Missing};
    auto const p = [] (QList<File> u, QList<File> k, M app, U d = U::D3xx) {return text (ic7610::plan (u, k, app, d, true));};
    QCOMPARE (p ({}, {}, M::X64), QString {"D"});
    QCOMPARE (p ({e32}, {}, M::X64), QString {"E:e32 D"});                  // la foto
    QCOMPARE (p ({}, {e32}, M::X64), QString {"E:e32 D"});
    QCOMPARE (p ({d64}, {e32}, M::X64), QString {"D:d64 E:e32"});           // indicata proprio lei
    QCOMPARE (p ({d32}, {e32}, M::X64), QString {"E:e32 D"});               // quella di HDSDR, con NBMODES a 64 bit
    QCOMPARE (p ({d32}, {}, M::X86), QString {"D:d32"});
    QCOMPARE (p ({e64}, {e32}, M::X86), QString {"E:e32 D"});
    QCOMPARE (p ({e64, d64}, {e32}, M::X64), QString {"E:e64 E:e32 D:d64"});   // una cartella con tutte e due
    QCOMPARE (p ({other}, {}, M::X64), QString {"D"});
    QCOMPARE (p ({gone}, {}, M::X64), QString {"D"});
    QCOMPARE (p ({e32}, {e32}, M::X64), QString {"E:e32 D"});
    QCOMPARE (p ({e32}, {}, M::X64, U::WinUsb), QString {"D E:e32"});
    QCOMPARE (p ({e32}, {}, M::X64, U::NoDriver), QString {"E:e32 D"});
    QVERIFY (ic7610::only64 ({e64, d32}, M::X86) && !ic7610::only64 ({e64, e32}, M::X86) && !ic7610::only64 ({e64}, M::X64) && !ic7610::only64 ({}, M::X86));

    // tutte le combinazioni: la diretta una volta sola, al piu' tre tentativi, mai una DLL dei bit sbagliati
    QList<QList<File>> const users {{}, {e32}, {e64}, {d32}, {d64}, {e32, d32}, {e64, d64}, {other}, {gone}};
    QList<QList<File>> const knowns {{}, {e32}, {e64}, {e64, e32}, {gone}};
    for (auto const& u : users) for (auto const& k : knowns) for (M app : {M::X86, M::X64}) for (bool windows : {true, false})
      for (U d : {U::Unknown, U::NoDriver, U::D3xx, U::WinUsb, U::Other})
        {
          auto const steps = ic7610::plan (u, k, app, d, windows);
          int direct = 0;
          for (auto const& s : steps)
            {
              if (s.route == Route::Direct) ++direct;
              QVERIFY (s.file != "manca" && s.file != "altra");
              if (app == M::X86) QVERIFY (!s.file.endsWith ("64"));
              else QVERIFY (s.file != "d32");
            }
          QCOMPARE (direct, 1);
          QVERIFY (steps.size () <= 3 && (windows || steps.size () == 1));
        }
  }

  void whichFile ()
  {
    QCOMPARE (ic7610::kindOf ("C:/x/ExtIO_IC7610.dll"), Kind::ExtIo);
    QCOMPARE (ic7610::kindOf ("C:/x/ftd3xx.DLL"), Kind::D3xx);
    QCOMPARE (ic7610::kindOf ("C:/x/ExtIO_RTL.dll", "InitHW StartHW"), Kind::Other);            // un'altra radio: non si apre
    QCOMPARE (ic7610::kindOf ("C:/x/icom.dll", "InitHW StartHW IC-7610"), Kind::ExtIo);         // nome cambiato
    QCOMPARE (ic7610::kindOf ("C:/x/usb.dll", "FT_CreateDeviceInfoList"), Kind::D3xx);
    QCOMPARE (ic7610::kindOf ("C:/x/altro.dll", "niente"), Kind::Other);
    QCOMPARE (ic7610::userFiles ('"' + QDir::toNativeSeparators (extio_) + '"').value (0).kind, Kind::ExtIo);
    QCOMPARE (ic7610::userFiles (QFileInfo {extio_}.path ()).size (), 1);                       // la cartella
    QCOMPARE (ic7610::userFiles ("").size (), 0);
    QCOMPARE (ic7610::knownExtIo (temp_.path (), {temp_.filePath ("pf")}).value (0).machine, M::X86);

    QString const io = "C:\\Program Files (x86)\\HDSDR\\ExtIO_IC7610.dll", ft = "C:/x/FTD3XX.dll";
    QCOMPARE (ic7610::effectiveBackend ("ic7610", io), ic7610::autoKey ());                     // la foto
    QCOMPARE (ic7610::effectiveBackend ("extio", ft), ic7610::autoKey ());
    // le scelte giuste di chi le ha gia' salvate restano
    QCOMPARE (ic7610::effectiveBackend ("ic7610", ""), QString {"ic7610"});
    QCOMPARE (ic7610::effectiveBackend ("ic7610", ft), QString {"ic7610"});
    QCOMPARE (ic7610::effectiveBackend ("ic7610", "C:/x/ExtIO_RTL.dll"), QString {"ic7610"});   // rimasta da un altro SDR
    QCOMPARE (ic7610::effectiveBackend ("extio", io), QString {"extio"});
    QCOMPARE (ic7610::effectiveBackend ("sdrplay", io), QString {"sdrplay"});
    QVERIFY (ic7610::centredOnRadio ("extio", io) && ic7610::centredOnRadio ("ic7610auto", "") && !ic7610::centredOnRadio ("extio", "ExtIO_RTL.dll"));
  }

  void oneShortMessage ()
  {
    auto const first = [] (QString const& t) {return t.section ('\n', 0, 0);};
    auto const none = ic7610::failure (U::NoDriver, "a", "b", false);
    QVERIFY (first (none).contains ("driver of the IC-7610 is missing") && first (none).contains ("run setup"));
    QVERIFY (none.contains ("ExtIO: a") && none.contains ("FTD3XX: b"));
    QVERIFY (first (ic7610::failure (U::D3xx, {}, "b", false)).startsWith ("ExtIO_IC7610.dll is missing"));
    QVERIFY (first (ic7610::failure (U::D3xx, "a", "b", false)).contains ("close HDSDR"));
    QCOMPARE (ic7610::failure (U::D3xx, "a", "b", true), QString {"a\nFTD3XX: b"});
  }

  // la foto di IK0XBX: «IC-7610 diretto» col file ExtIO_IC7610.dll, e nessuna FTD3XX.dll a 64 bit che veda la radio
  void thePhoto ()
  {
    set_ (0, 0xfb, 0);
    {
      auto old = makeIqBackend ("ic7610");                                  // com'era: il motore diretto da solo
      QString error;
      bool done = false;
      old->onOpened = [&] (QString const& e) {error = e; done = true;};
      QVERIFY (old->open ({{"device", extio_}, {"centerHz", 7074000.0}}, &error));
      QTRY_VERIFY_WITH_TIMEOUT (done, 15000);
      QVERIFY (!error.isEmpty ());
      old->close ();
    }
    Station s;
    s.open ("ic7610", QDir::toNativeSeparators (extio_));
    QTRY_VERIFY_WITH_TIMEOUT (s.samples > 12000, 30000);
    QTRY_COMPARE_WITH_TIMEOUT (s.label, QString {"IC-7610 (ExtIO)"}, 5000);
    QCOMPARE (s.centre, 7074000.0);                                         // dov'e' la radio, non i 28 MHz della finestra
    QCOMPARE (s.errors, QStringList {});
    QVERIFY (!opened_ ());
  }

  // il tono sta dove deve: la DLL si e' aperta proprio dove NBMODES crede che sia il centro. Anche con un transverter scritto solo
  // nelle Impostazioni (la radio sta 116 MHz sotto quello che si vede)
  void theCentreIsTrue_data ()
  {
    QTest::addColumn<double> ("dial");
    QTest::addColumn<double> ("shift");
    QTest::newRow ("40 m") << 7073000.0 << 0.0;
    QTest::newRow ("transverter") << 123073000.0 << -116000000.0;
  }
  void theCentreIsTrue ()
  {
    QFETCH (double, dial);
    QFETCH (double, shift);
    Station s;
    s.open ("ic7610auto", extio_, true, dial, shift);
    QTRY_COMPARE_WITH_TIMEOUT (s.label, QString {"IC-7610 (ExtIO)"}, 30000);
    QTRY_VERIFY_WITH_TIMEOUT (s.samples > 24000, 20000);
    QTRY_VERIFY2_WITH_TIMEOUT (s.last.size () == 12000 && s.tone () > 0.9, qPrintable (QString::number (s.tone ())), 5000);
    QCOMPARE (s.centre, dial);
  }

  // campo vuoto: la DLL di Icom si trova da sola
  void findsTheDll ()
  {
    qputenv ("ProgramFiles(x86)", temp_.filePath ("pf").toLocal8Bit ());
    Station s;
    s.open ("ic7610auto", {});
    QTRY_COMPARE_WITH_TIMEOUT (s.label, QString {"IC-7610 (ExtIO)"}, 30000);
    QTRY_VERIFY_WITH_TIMEOUT (s.samples > 12000, 10000);
  }

  // la ExtIO non si apre, o si apre e tace: l'altra strada, da sola, e mai due insieme
  void otherRoute_data ()
  {
    QTest::addColumn<int> ("fault");
    QTest::addColumn<int> ("mute");
    QTest::addColumn<bool> ("known");
    QTest::newRow ("non si apre") << 2 << 0 << true;
    QTest::newRow ("si apre e tace") << 0 << 1 << true;
    QTest::newRow ("frequenza della radio ignota") << 0 << 0 << false;      // la ExtIO la sposterebbe
  }
  void otherRoute ()
  {
    QFETCH (int, fault);
    QFETCH (int, mute);
    QFETCH (bool, known);
    finta ("GUASTO", fault);
    finta ("MUTA", mute);
    Station s;
    bool together = false;
    QTimer watch;
    connect (&watch, &QTimer::timeout, [&] {together = together || (opened_ () && bridges ());});
    watch.start (20);
    s.open ("ic7610auto", extio_, known);
    QTRY_VERIFY_WITH_TIMEOUT (s.samples > 12000, 40000);
    QTRY_COMPARE_WITH_TIMEOUT (s.label, QString {"IC-7610 (FTD3XX)"}, 5000);
    QCOMPARE (s.centre, 7074000.0);
    QCOMPARE (s.errors, QStringList {});
    QVERIFY (!together);
  }

  // ExtIO + FTD3XX.dll, la combinazione contraria
  void d3xxFileUnderExtIo ()
  {
    Station s;
    s.open ("extio", ftdi_.fileName ());
    QTRY_VERIFY_WITH_TIMEOUT (s.samples > 12000, 30000);
    QTRY_COMPARE_WITH_TIMEOUT (s.label, QString {"IC-7610 (FTD3XX)"}, 5000);
  }

  // non va nessuna: un errore solo, con la cosa da fare in testa, e poi fermi
  void bothFail ()
  {
    qputenv ("NBM_TEST_USB_DRIVER", "?");
    finta ("GUASTO", 1);
    set_ (0, 0xfb, 0);
    Station s;
    s.open ("ic7610auto", extio_);
    QTRY_COMPARE_WITH_TIMEOUT (s.errors.size (), 1, 40000);
    QVERIFY2 (s.errors[0].section ('\n', 0, 0).contains ("driver of the IC-7610 is missing"), qPrintable (s.errors[0]));
    QVERIFY2 (s.errors[0].contains ("ExtIO: InitHW"), qPrintable (s.errors[0]));
    // ne' da solo, ne' col CAT che va e viene, ne' con una configurazione uguale (cambio di banda, giro dei satelliti)
    for (bool on : {false, true, false, true}) s.sdr.setRadioKnown (on);
    s.sdr.setConfig (s.config);
    s.sdr.startSecondOnly ();
    QTest::qWait (7000);
    QCOMPARE (s.errors.size (), 1);
    QVERIFY (!bridges ());
    // l'operatore preme OK nella finestra: si riprova
    auto again = s.config;
    again["retry"] = true;
    s.sdr.setConfig (again);
    s.sdr.startSecondOnly ();
    QTRY_COMPARE_WITH_TIMEOUT (s.errors.size (), 2, 40000);
    QVERIFY (s.warnings.isEmpty ());
  }

  // radio spenta: lo si dice una volta, non si apre niente, e quando si accende si riceve
  void radioSwitchedOnLater ()
  {
    qputenv ("NBM_TEST_USB_DRIVER", "-");
    Station s;
    s.open ("ic7610auto", extio_);
    QTRY_COMPARE_WITH_TIMEOUT (s.warnings.size (), 1, 5000);
    QTest::qWait (6000);
    QCOMPARE (s.warnings.size (), 1);
    QVERIFY (s.errors.isEmpty () && !s.samples);
    QCOMPARE (s.health, 1);                    // riga SDR: non collegata
    QTRY_VERIFY_WITH_TIMEOUT (s.upMs > 0, 5000);
    qputenv ("NBM_TEST_USB_DRIVER", "FTDIBUS3");
    QTRY_VERIFY_WITH_TIMEOUT (s.samples > 12000, 30000);
    QCOMPARE (s.errors, QStringList {});
  }

  // il CAT risponde dopo che ci si era fermati: si riprova da soli, una volta
  void theRadioAnswersLater ()
  {
    set_ (0, 0xfb, 0);
    Station s;
    s.open ("ic7610auto", extio_, false);
    QTRY_COMPARE_WITH_TIMEOUT (s.errors.size (), 1, 40000);
    QVERIFY2 (s.errors[0].section ('\n', 0, 0).contains ("(CAT)"), qPrintable (s.errors[0]));
    s.sdr.setRadioKnown (true);
    QTRY_VERIFY_WITH_TIMEOUT (s.samples > 12000, 30000);
    QCOMPARE (s.errors.size (), 1);
  }

  // in trasmissione non si apre niente
  void notWhileTransmitting_data ()
  {
    QTest::addColumn<bool> ("extio");
    QTest::newRow ("ExtIO") << true;
    QTest::newRow ("FTD3XX") << false;
  }
  void notWhileTransmitting ()
  {
    QFETCH (bool, extio);
    Station s;
    s.sdr.setTransmitting (true);
    s.open ("ic7610auto", extio ? extio_ : ftdi_.fileName ());
    QTest::qWait (3000);
    QVERIFY (!opened_ () && !bridges () && !s.samples);
    s.sdr.setTransmitting (false);
    QTRY_VERIFY_WITH_TIMEOUT (s.samples > 12000, 30000);
  }

  // chiusa mentre sta ancora scegliendo
  void closedWhileChoosing ()
  {
    for (int ms : {0, 50, 300, 1000})
      {
        Station s;
        s.open ("ic7610auto", extio_);
        QTest::qWait (ms);
      }
  }
};

QTEST_GUILESS_MAIN (TestNbmIc7610Auto)
#include "test_nbm_ic7610_auto.moc"
