// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): la sorgente SDR vera (nbm::SdrAudioInput, motore «ic7610») con una
// FTD3XX.dll finta (nbm_fake_d3xx.cpp): audio giusto da letture spezzate, centro solo dalla frequenza della radio, cavo
// staccato detto e ripresa da sola, risposta NG, nessun comando a un dispositivo che non e' la 7610. Niente radio.
#include "Audio/AudioDevice.hpp"
#include "Audio/NbmSdrInput.hpp"

#include <QAudioDeviceInfo>
#include <QFile>
#include <QLibrary>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>

class TestNbmIcomD3xx : public QObject
{
  Q_OBJECT

private:
  // chi riceverebbe l'audio della scheda: nelle prove la scheda e' vuota e non ne arriva
  struct Receiver final : AudioDevice
  {
    qint64 readData (char *, qint64) override {return 0;}
    qint64 writeData (char const *, qint64 n) override {return n;}
  };

  QLibrary dll_ {QStringLiteral (FAKE_D3XX_DLL)};
  void (* set_) (int, int, int) {};
  void (* clear_) () {};
  int (* commands_) (unsigned char *, int) {};
  int (* opened_) () {};
  int (* misuse_) () {};

  QByteArray commands () const
  {
    unsigned char b[4096];
    int const n = commands_ (b, sizeof b);
    return QByteArray {reinterpret_cast<char *> (b), n}.toHex ();
  }

  static QVariantMap config ()
  {
    QVariantMap c;
    c["enabled"] = false;
    c["backend"] = "ic7610";
    c["device"] = QStringLiteral (FAKE_D3XX_DLL);
    c["rate"] = 192000;
    c["centerHz"] = 14074000.0;
    c["wideDials"] = QVariantList {14074000.0};
    return c;
  }

  static double dbAt (QVector<short> const& x, double f)
  {
    double const pi = 3.14159265358979323846;
    double re = 0, im = 0, sum = 0;
    int const n = x.size ();
    for (int k = 0; k < n; ++k)
      {
        double const w = 0.5 - 0.5 * std::cos (2 * pi * k / (n - 1));
        re += w * x[k] * std::cos (2 * pi * f * k / 12000.0);
        im -= w * x[k] * std::sin (2 * pi * f * k / 12000.0);
        sum += w;
      }
    return 10 * std::log10 ((re * re + im * im) / (sum * sum) + 1e-30);
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY2 (dll_.load (), qPrintable (dll_.errorString ()));
    set_ = reinterpret_cast<decltype (set_)> (dll_.resolve ("FAKE_Set"));
    clear_ = reinterpret_cast<decltype (clear_)> (dll_.resolve ("FAKE_Clear"));
    commands_ = reinterpret_cast<decltype (commands_)> (dll_.resolve ("FAKE_Commands"));
    opened_ = reinterpret_cast<decltype (opened_)> (dll_.resolve ("FAKE_Opened"));
    misuse_ = reinterpret_cast<decltype (misuse_)> (dll_.resolve ("FAKE_Misuse"));
    QVERIFY (set_ && clear_ && commands_ && opened_ && misuse_);
  }

  void init ()
  {
    set_ (1, 0xfb, 0);
    clear_ ();
  }

  // tono a +1500 Hz dal Main: a 1500 Hz nel canale sulla frequenza della radio. Poi cavo staccato e ricollegato
  void audioUnplugAndReturn ()
  {
    QStringList warnings;
    QVector<short> audio;
    qint64 samples = 0;
    {
      nbm::SdrAudioInput sdr;
      connect (&sdr, &nbm::SdrAudioInput::sdrWarning, this, [&] (QString t) {warnings << t;});
      connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int, QVector<short> x, qint64) {
          samples += x.size ();
          if (audio.size () < 24000) audio += x;
        });
      sdr.setConfig (config ());
      sdr.setDial (14074000.0);
      sdr.startSecondOnly ();
      QTRY_COMPARE_WITH_TIMEOUT (commands (), QByteArray ("fefe98e01a0b01fd"), 10000);
      QTRY_VERIFY_WITH_TIMEOUT (audio.size () >= 24000, 10000);
      auto const tail = audio.mid (6000);
      double const tone = dbAt (tail, 1500);
      QVERIFY2 (tone > dbAt (tail, 1000) + 40 && tone > dbAt (tail, 4000) + 40, qPrintable (QString::number (tone)));

      // in TX il flusso fermo non si giudica
      sdr.setTransmitting (true);
      set_ (0, 0xfb, 0);
      QTest::qWait (4000);
      QCOMPARE (warnings.size (), 0);
      sdr.setTransmitting (false);
      QTRY_COMPARE_WITH_TIMEOUT (warnings.size (), 1, 5000);
      QTRY_VERIFY (!opened_ ());                 // la porta si chiude un attimo dopo l'avviso

      // la radio torna: porta riaperta, I/Q riacceso, audio di nuovo
      qint64 const before = samples;
      clear_ ();
      set_ (1, 0xfb, 0);
      QTRY_COMPARE_WITH_TIMEOUT (warnings.size (), 2, 20000);
      QCOMPARE (commands (), QByteArray ("fefe98e01a0b01fd"));
      QTRY_VERIFY_WITH_TIMEOUT (samples > before + 12000, 5000);
      clear_ ();
    }
    QCOMPARE (commands (), QByteArray ("fefe98e01a0b00fd"));      // alla chiusura l'I/Q si spegne
    QVERIFY (!opened_ ());
    QCOMPARE (misuse_ (), 0);
  }

  // il secondo canale fuori dalla banda non sposta il centro «sulla carta»: la radio resta sul Main
  void centreFollowsOnlyTheRadio ()
  {
    nbm::SdrAudioInput sdr;
    double centre = 0;
    connect (&sdr, &nbm::SdrAudioInput::sdrStats, this, [&] (QString label, double, double c, bool, qint64, int, int, qint64, bool, bool) {
        if (!label.isEmpty ()) centre = c;
      });
    auto c = config ();
    c.remove ("wideDials");
    c["ch2Enabled"] = true;
    c["ch2DialHz"] = 50313000.0;
    sdr.setConfig (c);
    sdr.setDial (14074000.0);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (centre > 0, 5000);
    QCOMPARE (centre, 14074000.0);
    centre = 0;
    sdr.setDial (50310000.0);                                      // la radio va sui 6 m: il centro la segue
    QTRY_COMPARE_WITH_TIMEOUT (centre, 50310000.0, 5000);
  }

  // secondo canale esattamente un campionamento piu' su: fuori banda. Prima si ripiegava e portava il tono del Main
  void secondChannelOutOfBandIsSilent ()
  {
    nbm::SdrAudioInput sdr;
    qint64 samples = 0;
    double peak = 0;
    connect (&sdr, &nbm::SdrAudioInput::secondChannel, this, [&] (QVector<short> x, qint64) {
        samples += x.size ();
        for (short s : x) peak = std::max (peak, std::abs (double (s)));
      });
    auto c = config ();
    c.remove ("wideDials");
    c["ch2Enabled"] = true;
    c["ch2DialHz"] = 14074000.0 + 1920000.0;
    sdr.setConfig (c);
    sdr.setDial (14074000.0);
    sdr.startSecondOnly ();
    QTest::qWait (2000);
    QVERIFY2 (peak < 1, qPrintable (QString::number (peak)));
    c["ch2DialHz"] = 14074000.0;                                   // controprova: in banda il tono c'e'
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 12000 && peak > 100, 20000);   // PC carico: servivano 6,5 s
  }

  // NBMODES aperto prima di accendere la radio: niente errore, e quando la radio arriva l'I/Q parte da solo
  void radioSwitchedOnLater ()
  {
    set_ (0, 0xfb, 0);
    nbm::SdrAudioInput sdr;
    QStringList errors, warnings;
    qint64 samples = 0;
    connect (&sdr, &nbm::SdrAudioInput::sdrError, this, [&] (QString t) {errors << t;});
    connect (&sdr, &nbm::SdrAudioInput::sdrWarning, this, [&] (QString t) {warnings << t;});
    connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int, QVector<short> x, qint64) {samples += x.size ();});
    sdr.setConfig (config ());
    sdr.setDial (14074000.0);
    sdr.startSecondOnly ();
    QTRY_COMPARE_WITH_TIMEOUT (warnings.size (), 1, 3000);
    QCOMPARE (errors, QStringList {});
    set_ (1, 0xfb, 0);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 12000, 40000);           // 5 s di attesa e 1 s di audio: largo per un PC carico
  }

  // voce 607: si accende la radio con NBMODES aperto, e la sua scheda USB torna (e fa ripartire la ricezione) prima che la porta
  // [USB 2] risponda. Il motore che aspettava resta aperto e ci riprova: prima si chiudeva, il nuovo provava una volta sola e
  // l'I/Q restava spento
  void cardComesBackBeforeTheRadioAnswers ()
  {
    set_ (0, 0xfb, 0);
    nbm::SdrAudioInput sdr;
    Receiver receiver;
    QStringList errors;
    qint64 samples = 0;
    connect (&sdr, &nbm::SdrAudioInput::sdrError, this, [&] (QString t) {errors << t;});
    connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int, QVector<short> x, qint64) {samples += x.size ();});
    sdr.setConfig (config ());
    sdr.setDial (14074000.0);
    sdr.start (QAudioDeviceInfo {}, 1024, &receiver, 4);
    QTest::qWait (11000);                                        // piu' di 10 s senza I/Q
    set_ (1, 0, 0);                                              // in elenco, ma non risponde ancora
    sdr.start (QAudioDeviceInfo {}, 1024, &receiver, 4);
    QTest::qWait (500);
    set_ (1, 0xfb, 0);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 12000, 40000);
    QCOMPARE (errors, QStringList {});
  }

  // voce 607: riaccendendo il Monitor la scheda puo' riaprirsi per nome (start, senza resume): il secondo canale acceso dopo
  // riceve. Prima l'SDR restava in pausa dal Monitor spento
  void secondChannelAfterTheMonitor ()
  {
    nbm::SdrAudioInput sdr;
    Receiver receiver;
    qint64 samples = 0;
    connect (&sdr, &nbm::SdrAudioInput::secondChannel, this, [&] (QVector<short> x, qint64) {samples += x.size ();});
    auto c = config ();
    c.remove ("wideDials");
    sdr.setConfig (c);
    sdr.setDial (14074000.0);
    sdr.start (QAudioDeviceInfo {}, 1024, &receiver, 4);
    sdr.suspend ();
    sdr.start (QAudioDeviceInfo {}, 1024, &receiver, 4);
    c["ch2Enabled"] = true;
    c["ch2DialHz"] = 14074000.0;
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (samples > 12000, 20000);
  }

  // voce 596: lo stesso con la sola FTD3XXWU.dll (driver WinUSB) e la radio accesa dopo da NBMODES (voce 413). Prima
  // l'apertura falliva e nessuno riprovava
  void radioSwitchedOnLaterWinUsb ()
  {
    QTemporaryDir dir;
    QString const wu = dir.filePath (QStringLiteral ("FTD3XXWU.dll"));
    QVERIFY (QFile::copy (QStringLiteral (FAKE_D3XX_DLL), wu));
    QLibrary lib {wu};
    QVERIFY2 (lib.load (), qPrintable (lib.errorString ()));
    auto const set = reinterpret_cast<decltype (set_)> (lib.resolve ("FAKE_Set"));
    QVERIFY (set);
    set (0, 0xfb, 0);
    {
      nbm::SdrAudioInput sdr;
      QStringList errors, warnings;
      qint64 samples = 0;
      connect (&sdr, &nbm::SdrAudioInput::sdrError, this, [&] (QString t) {errors << t;});
      connect (&sdr, &nbm::SdrAudioInput::sdrWarning, this, [&] (QString t) {warnings << t;});
      connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int, QVector<short> x, qint64) {samples += x.size ();});
      auto c = config ();
      c["device"] = wu;
      sdr.setConfig (c);
      sdr.setDial (14074000.0);
      sdr.startSecondOnly ();
      QTRY_COMPARE_WITH_TIMEOUT (warnings.size () + errors.size (), 1, 3000);
      QCOMPARE (errors, QStringList {});
      set (1, 0xfb, 0);
      QTRY_VERIFY_WITH_TIMEOUT (samples > 12000, 40000);
    }
    lib.unload ();
  }

  // voce 596: FTD3XX.dll classica caricata a radio spenta, poi Windows da' alla radio il driver WinUSB, che la classica
  // non vede: si passa da soli alla FTD3XXWU.dll accanto al programma. Senza quella DLL (Windows 7) lo si dice
  void switchesToTheWinUsbDll_data ()
  {
    QTest::addColumn<bool> ("wuThere");
    QTest::newRow ("FTD3XXWU.dll accanto al programma") << true;
    QTest::newRow ("FTD3XXWU.dll che manca") << false;
  }
  void switchesToTheWinUsbDll ()
  {
    QFETCH (bool, wuThere);
    QString const wu = QCoreApplication::applicationDirPath () + QStringLiteral ("/FTD3XXWU.dll");
    if (QFile::exists (wu)) QSKIP ("c'e' gia' una FTD3XXWU.dll vera accanto alla prova");
    QLibrary lib {wu};
    auto const tidy = qScopeGuard ([&] {
        qunsetenv ("NBM_TEST_USB_DRIVER");
        if (lib.isLoaded ()) lib.unload ();
        if (wuThere) QFile::remove (wu);
      });
    if (wuThere)
      {
        QVERIFY (QFile::copy (QStringLiteral (FAKE_D3XX_DLL), wu));
        QVERIFY2 (lib.load (), qPrintable (lib.errorString ()));
        reinterpret_cast<decltype (set_)> (lib.resolve ("FAKE_Set")) (1, 0xfb, 0);
      }
    set_ (0, 0xfb, 0);                                             // la classica non la vedra' mai
    {
      nbm::SdrAudioInput sdr;
      QStringList errors, warnings;
      qint64 samples = 0;
      connect (&sdr, &nbm::SdrAudioInput::sdrError, this, [&] (QString t) {errors << t;});
      connect (&sdr, &nbm::SdrAudioInput::sdrWarning, this, [&] (QString t) {warnings << t;});
      connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int, QVector<short> x, qint64) {samples += x.size ();});
      sdr.setConfig (config ());
      sdr.setDial (14074000.0);
      sdr.startSecondOnly ();
      QTRY_COMPARE_WITH_TIMEOUT (warnings.size (), 1, 3000);
      QCOMPARE (errors, QStringList {});
      qputenv ("NBM_TEST_USB_DRIVER", "WinUSB");
      if (wuThere)
        QTRY_VERIFY_WITH_TIMEOUT (samples > 12000, 45000);         // un tentativo per cambiare DLL, uno per aprire
      else
        {
          QTRY_COMPARE_WITH_TIMEOUT (warnings.size (), 2, 15000);
          QTest::qWait (6000);
          QCOMPARE (warnings.size (), 2);                          // detto una volta sola
          QCOMPARE (samples, qint64 (0));
        }
    }
    QCOMPARE (misuse_ (), 0);
  }

  void refusedOrForeign_data ()
  {
    QTest::addColumn<int> ("answer");
    QTest::addColumn<int> ("foreign");
    QTest::addColumn<QString> ("text");
    QTest::newRow ("NG") << 0xfa << 0 << "answered NG";
    QTest::newRow ("nessuna risposta") << 0 << 0 << "firmware 1.20";
    QTest::newRow ("altro dispositivo") << 0xfb << 1 << "no D3XX device";
  }

  void refusedOrForeign ()
  {
    QFETCH (int, answer);
    QFETCH (int, foreign);
    QFETCH (QString, text);
    set_ (1, answer, foreign);
    nbm::SdrAudioInput sdr;
    QStringList errors;
    connect (&sdr, &nbm::SdrAudioInput::sdrError, this, [&] (QString t) {errors << t;});
    sdr.setConfig (config ());
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (!errors.isEmpty (), 5000);
    QVERIFY2 (errors.first ().contains (text), qPrintable (errors.first ()));
    QVERIFY (!opened_ ());
    if (foreign) QCOMPARE (commands (), QByteArray {});            // nessun comando CI-V a chi non e' la 7610
  }
};

QTEST_GUILESS_MAIN (TestNbmIcomD3xx)
#include "test_nbm_icom_d3xx.moc"
