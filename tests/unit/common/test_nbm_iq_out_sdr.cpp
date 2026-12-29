// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «poi ho ancora sempre da inserire sdrplay, le extio, ic7610 per uso di map65 e
// qmap»): l'uscita I/Q con la sorgente SDR vera (nbm::SdrAudioInput) come la usa NBMODES: motore TCI (finto server),
// motore dell'IC-7610 (FTD3XX.dll finta, solo Windows) e motore ExtIO (DLL finte a 32 e a 64 bit, solo Windows a 64 bit).
// Due programmi in ascolto insieme, Monitor spento, frequenza giusta anche col transverter e con la correzione Doppler,
// ricevitore fermo, DLL che va in errore, stato per la finestra. Niente radio.
// I decoder veri dei due programmi li provano test_nbm_iq_map65 e test_nbm_iq_qmap.
#include "Audio/AudioDevice.hpp"
#include "Audio/NbmSdrClosings.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "Network/LinradPacket.hpp"
#include "Network/LinradSequence.hpp"
#include "nbm_fake_tci.hpp"

#include <QAudioDeviceInfo>
#include <QElapsedTimer>
#include <QFile>
#include <QLibrary>
#include <QSet>
#include <QTemporaryDir>
#include <QUdpSocket>
#include <QtTest>

#include <boost/log/core.hpp>
#include <boost/log/utility/setup/console.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include <functional>
#include <sstream>

namespace
{
  // quante volte si e' provato ad aprire la scheda audio: senza una scheda vera ogni avvio lo scrive nel registro
  class CardStarts
  {
  public:
    ~CardStarts () {boost::log::core::get ()->remove_sink (sink_);}
    int count () const
    {
      auto const locked = sink_->locked_backend ();
      return QString::fromStdString (text_.str ()).count (QStringLiteral ("no sound card selected"));
    }

  private:
    std::ostringstream text_;
    decltype (boost::log::add_console_log (std::declval<std::ostream&> ())) sink_ {
      boost::log::add_console_log (text_, boost::log::keywords::format = "%Message%")};
  };

  // MAP65 o QMAP visti dalla rete: legge i pacchetti come loro
  struct Program
  {
    QUdpSocket socket;
    LinradSequence sequence;
    std::vector<std::complex<float>> iq;
    double centerMHz {0};
    int lost {0};
    int live {0};                               // campioni di fila, fin qui, senza silenzio
    qint64 samples {0};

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
          if (packet.receive (socket) != linradPairs) continue;
          int const missing = sequence.missing (packet.iblk);
          if (missing > 0) lost += missing;
          centerMHz = packet.cfreq;
          samples += (1 + std::max (0, missing)) * linradPairs;
          float f[2 * linradPairs];
          std::memcpy (f, packet.d8, sizeof f);
          for (int i = 0; i < linradPairs; ++i)
            {
              std::complex<float> const x {f[2 * i], -f[2 * i + 1]};
              live = x == std::complex<float> {0, 0} ? 0 : live + 1;
              iq.push_back (i & 1 ? x : -x);
            }
        }
    }
    void clear ()
    {
      iq.clear ();
      live = 0;
    }
    // n campioni, e un quarto di secondo di segnale senza buchi per misurare il tono: su un PC carico i ricevitori finti
    // vanno piano, e al posto di quello che manca arriva silenzio
    bool heard (size_t n) const {return iq.size () > n && live >= 24000;}
    // qualche pacchetto si puo' saltare solo se il PC si ferma per piu' di un secondo
    bool almostNoneLost () const {return lost < 1200;}
    // frequenza vera (Hz) del tono, dagli ultimi 24000 campioni (un quarto di secondo)
    double toneRf () const
    {
      std::complex<double> sum {0, 0};
      for (size_t i = iq.size () - 24000; i + 1 < iq.size (); ++i) sum += std::complex<double> {iq[i + 1] * std::conj (iq[i])};
      return centerMHz * 1e6 + std::arg (sum) * 96000.0 / 6.283185307179586;
    }

    static constexpr int linradPairs {174};
  };

  // la ricezione di NBMODES: conta i campioni che arrivano al Detector
  struct Detector final : AudioDevice
  {
    qint64 samples {0};
    qint64 readData (char *, qint64) override {return 0;}
    qint64 writeData (char const *, qint64 size) override {samples += size / 2; return size;}
  };

  struct Status
  {
    int state {-1}, packets {0};
    double rate {0}, center {0}, out {0};
    QString receiver;
  };
}

class TestNbmIqOutSdr : public QObject
{
  Q_OBJECT

private:
  static void watch (nbm::SdrAudioInput& sdr, Status& s)
  {
    connect (&sdr, &nbm::SdrAudioInput::iqOutStatus, [&s] (int state, QString receiver, double rate, double center, double out,
                                                          double, int packets) {
        s = {state, packets, rate, center, out, receiver};
      });
  }

  static QVariantMap output (Program const& a, Program const& b)
  {
    QVariantMap c;
    c["enabled"] = false;                       // «Ricevi dall'SDR» spento: l'audio di NBMODES viene dalla radio
    c["iqOut"] = true;
    c["iqOutCenterHz"] = 144125000.0;
    c["iqOutHost"] = "127.0.0.1";
    c["iqOutPort"] = a.socket.localPort ();
    c["iqOutPort2"] = b.socket.localPort ();
    return c;
  }

private Q_SLOTS:
  void tciFeedsBothPrograms_data ()
  {
    QTest::addColumn<int> ("rate");
    QTest::newRow ("96000") << 96000;
    QTest::newRow ("192000") << 192000;
    QTest::newRow ("384000") << 384000;
  }

  // SunSDR: DDS a 700 Hz dal centro chiesto (a 96 kS/s la banda utile e' tutta li')
  void tciFeedsBothPrograms ()
  {
    QFETCH (int, rate);
    FakeTciServer server {quint32 (rate), 20300.0};
    server.dds0 = 144125700.0;
    QVERIFY (server.listen ());
    Program qmap, map65, mskmap;                // la terza porta: MSKMAP, voce 820
    QVERIFY (qmap.open () && map65.open () && mskmap.open ());
    Status status;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    auto c = output (qmap, map65);
    c["iqOutPort3"] = mskmap.socket.localPort ();
    c["backend"] = "tci";
    c["tciControl"] = server.address ();
    c["tciControlRx"] = 0;
    c["rate"] = rate;
    c["centerHz"] = 144125000.0;
    c["tciTickMs"] = 100;
    c["tciStallMs"] = 60000;                    // il flusso fermo qui sotto lo decide la prova
    QElapsedTimer clock;
    sdr.setConfig (c);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (96000) && map65.heard (96000) && mskmap.heard (96000), 20000);
    clock.start ();
    qint64 const from = qmap.samples;
    for (auto * p : {&qmap, &map65, &mskmap})
      {
        QCOMPARE (p->centerMHz, 144.125);
        QVERIFY2 (std::abs (p->toneRf () - 144146000.0) < 2, qPrintable (QString::number (p->toneRf (), 'f', 1)));
        QVERIFY2 (p->almostNoneLost (), qPrintable (QString::number (p->lost)));
      }
    QTRY_VERIFY_WITH_TIMEOUT (status.state == nbm::SdrAudioInput::IqOutSending && status.packets > 0, 5000);
    QCOMPARE (status.rate, double (rate));
    QCOMPARE (status.center, 144125700.0);
    QCOMPARE (status.out, 144125000.0);
    QVERIFY (!status.receiver.isEmpty ());

    // ricevitore fermo: lo si dice, e ai due programmi va silenzio: il resto del minuto resta al suo posto
    server.setPaused (true);
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutNoSamples), 6000);
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.iq.size () > 24000, 3000);
    QCOMPARE (qmap.iq.back (), (std::complex<float> {0, 0}));
    server.setPaused (false);
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutSending), 6000);
    double const late = clock.elapsed () * 96.0 - double (qmap.samples - from);
    QVERIFY2 (std::abs (late) < 60000, qPrintable (QString::number (late)));      // mezzo secondo di tolleranza
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 10000);
    QVERIFY2 (std::abs (qmap.toneRf () - 144146000.0) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
    QVERIFY (server.onlyReceiveCommands ());

    // uscita spenta: il flusso si chiude e la finestra lo sa
    c["iqOut"] = false;
    sdr.setConfig (c);
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutOff), 3000);
    QTRY_VERIFY_WITH_TIMEOUT (!server.connectedClient (), 5000);
  }

  // un server TCI che non dice dove sta il ricevitore (dds): il centro della finestra e' quello che si vorrebbe, non quello
  // vero, e MAP65 segnalerebbe frequenze sbagliate. Si aspetta
  void tciWaitsForItsCentre ()
  {
    FakeTciServer server {192000, 20300.0};
    server.dds0 = 0;                            // «dds:0,0»: come se non l'avesse detto
    QVERIFY (server.listen ());
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    auto c = output (qmap, map65);
    c["backend"] = "tci";
    c["tciControl"] = server.address ();
    c["tciControlRx"] = 0;
    c["rate"] = 192000;
    c["centerHz"] = 144125000.0;
    c["tciTickMs"] = 100;
    c["tciRetryMinMs"] = 200;
    sdr.setConfig (c);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (server.pairsSent > 192000, 15000);
    QVERIFY2 (qmap.iq.empty () && map65.iq.empty (), "I/Q mandato senza sapere dov'e' il ricevitore");
    QVERIFY (status.state != nbm::SdrAudioInput::IqOutSending);

    server.dds0 = 144125700.0;
    server.dropClient ();                       // si ricollega, e questa volta il server lo dice
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (96000) && map65.heard (96000), 20000);
    QVERIFY2 (std::abs (qmap.toneRf () - 144146000.0) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutSending), 5000);
  }

  // il DDS del SunSDR lontano dal centro chiesto, campionamento troppo basso, indirizzo che non e' un IP
  void statusSaysWhatIsWrong_data ()
  {
    QTest::addColumn<int> ("rate");
    QTest::addColumn<double> ("dds");
    QTest::addColumn<QString> ("host");
    QTest::addColumn<int> ("state");
    QTest::newRow ("fuori banda") << 192000 << 144300000.0 << "127.0.0.1" << int (nbm::SdrAudioInput::IqOutOutOfBand);
    QTest::newRow ("48 kS/s") << 48000 << 144125000.0 << "127.0.0.1" << int (nbm::SdrAudioInput::IqOutRateTooLow);
    QTest::newRow ("nome di rete") << 192000 << 144125000.0 << "shack" << int (nbm::SdrAudioInput::IqOutBadAddress);
  }

  void statusSaysWhatIsWrong ()
  {
    QFETCH (int, rate);
    QFETCH (double, dds);
    QFETCH (QString, host);
    QFETCH (int, state);
    FakeTciServer server {quint32 (rate), 1500.0};
    server.dds0 = dds;
    QVERIFY (server.listen ());
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    auto c = output (qmap, map65);
    c["backend"] = "tci";
    c["tciControl"] = server.address ();
    c["rate"] = rate;
    c["centerHz"] = 144125000.0;
    c["iqOutHost"] = host;
    sdr.setConfig (c);
    sdr.startSecondOnly ();
    QTRY_COMPARE_WITH_TIMEOUT (status.state, state, 8000);
    QVERIFY (qmap.iq.empty () && map65.iq.empty ());
    if (state == nbm::SdrAudioInput::IqOutOutOfBand) QTRY_COMPARE_WITH_TIMEOUT (status.center, dds, 5000);
  }

  // La ricezione dalla scheda audio e, a parte, il ricevitore per MAP65: aprirlo e chiuderlo non ferma la scheda (un buco nel
  // periodo che si sta ricevendo), e l'oscillatore della ricezione non entra nel conto dell'uscita I/Q
  void theSoundCardGoesOn ()
  {
    FakeTciServer server {192000, 20300.0};
    server.dds0 = 28125700.0;
    QVERIFY (server.listen ());
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    CardStarts card;
    Detector detector;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    auto c = output (qmap, map65);
    c["backend"] = "tci";
    c["tciControl"] = server.address ();
    c["rate"] = 192000;
    c["loOffsetHz"] = 9750000000.0;             // LNB del QO-100
    c["iqOutLoHz"] = 116000000.0;
    c["iqOut"] = false;
    sdr.setConfig (c);
    sdr.start (QAudioDeviceInfo {}, 1024, &detector, 4);
    QCOMPARE (card.count (), 1);
    c["iqOut"] = true;
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (96000), 20000);
    QCOMPARE (qmap.centerMHz, 144.125);
    QVERIFY2 (std::abs (qmap.toneRf () - 144146000.0) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
    QTRY_COMPARE_WITH_TIMEOUT (status.center, 144125700.0, 5000);
    QCOMPARE (card.count (), 1);
    // a radio spenta la scheda riparte da sola ogni 5 s: il ricevitore che va resta aperto, niente buchi in MAP65 e QMAP
    int const connections = server.accepted;
    for (int i = 0; i < 3; ++i)
      {
        sdr.start (QAudioDeviceInfo {}, 1024, &detector, 4);
        QTest::qWait (100);
      }
    QCOMPARE (card.count (), 4);
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 10000);
    QVERIFY2 (std::abs (qmap.toneRf () - 144146000.0) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
    QCOMPARE (server.accepted, connections);
    QCOMPARE (status.state, int (nbm::SdrAudioInput::IqOutSending));
    c["iqOut"] = false;
    sdr.setConfig (c);
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutOff), 3000);
    QTRY_VERIFY_WITH_TIMEOUT (!server.connectedClient (), 5000);
    QCOMPARE (card.count (), 4);
    // con la ricezione dall'SDR invece la sorgente audio riparte, com'e' sempre stato
    c["enabled"] = true;
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (server.connectedClient (), 5000);
    c["enabled"] = false;
    sdr.setConfig (c);
    QCOMPARE (card.count (), 5);
    sdr.stop ();
  }

#ifdef FAKE_D3XX_DLL
  // IC-7610 col transverter da 116 MHz: la radio e' su 28,120, MAP65 e QMAP devono leggere 144 MHz. Il tono della DLL finta
  // sta sempre a +1500 Hz dal centro della radio
  void icomWithTransverter_data ()
  {
    QTest::addColumn<double> ("dial");
    QTest::addColumn<double> ("shift");
    QTest::newRow ("transverter solo nella finestra") << 28120000.0 << 0.0;       // NBMODES mostra 28,120
    QTest::newRow ("transverter nelle Impostazioni") << 144120000.0 << -116000000.0;
    QTest::newRow ("transverter nella radio") << 144120000.0 << 0.0;              // la radio stessa dice 144,120
  }

  void icomWithTransverter ()
  {
    QFETCH (double, dial);
    QFETCH (double, shift);
    QLibrary dll {QStringLiteral (FAKE_D3XX_DLL)};
    QVERIFY2 (dll.load (), qPrintable (dll.errorString ()));
    reinterpret_cast<void (*) (int, int, int)> (dll.resolve ("FAKE_Set")) (1, 0xfb, 0);
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    auto c = output (qmap, map65);
    c["backend"] = "ic7610";
    c["device"] = QStringLiteral (FAKE_D3XX_DLL);
    c["rate"] = 192000;
    c["iqOutLoHz"] = 116000000.0;
    c["centerHz"] = 28125000.0;
    sdr.setConfig (c);
    sdr.setDial (dial);
    sdr.setRadioShift (shift);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (96000) && map65.heard (96000), 20000);
    for (auto * p : {&qmap, &map65})
      {
        QCOMPARE (p->centerMHz, 144.125);
        QVERIFY2 (std::abs (p->toneRf () - 144121500.0) < 2, qPrintable (QString::number (p->toneRf (), 'f', 1)));
      }
    QTRY_VERIFY_WITH_TIMEOUT (status.state == nbm::SdrAudioInput::IqOutSending, 5000);
    QCOMPARE (status.rate, 1920000.0);
    QCOMPARE (status.center, 144120000.0);

    // correzione Doppler data alla radio via CAT: 700 Hz piu' su del numero che NBMODES mostra
    sdr.setRadioShift (shift + 700.0);
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (96000), 10000);
    QVERIFY2 (std::abs (qmap.toneRf () - 144122200.0) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));

    // voce 635: la propria TX diventa silenzio in tutti e tre i casi, se no MAP65 la decodifica come una stazione
    sdr.setTransmitting (true);
    QTest::qWait (700);
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.iq.size () > 24000, 5000);
    QCOMPARE (qmap.live, 0);
    sdr.setTransmitting (false);
    QTRY_VERIFY_WITH_TIMEOUT (qmap.live > 0, 5000);

    // la radio va lontano (oltre 914 kHz): fuori banda, e si torna da soli
    sdr.setDial (dial + 1080000.0);
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutOutOfBand), 5000);
    sdr.setDial (dial + 780000.0);
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutSending), 5000);
  }

  // finche' non si sa dov'e' la radio (CAT che non risponde) non parte niente: MAP65 segnala a PSK Reporter da solo, e
  // sbaglierebbe frequenza. L'IC-7610 intanto resta aperta: riaprirla a ogni incertezza del CAT fermerebbe l'audio
  void icomWaitsForTheRadio ()
  {
    using Sdr = nbm::SdrAudioInput;
    QLibrary dll {QStringLiteral (FAKE_D3XX_DLL)};
    QVERIFY2 (dll.load (), qPrintable (dll.errorString ()));
    reinterpret_cast<void (*) (int, int, int)> (dll.resolve ("FAKE_Set")) (1, 0xfb, 0);
    auto const opened = reinterpret_cast<int (*) ()> (dll.resolve ("FAKE_Opened"));
    auto const commands = [&dll] {
        std::vector<unsigned char> sent (65536);
        return reinterpret_cast<int (*) (unsigned char *, int)> (dll.resolve ("FAKE_Commands")) (sent.data (), int (sent.size ()));
      };
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    auto c = output (qmap, map65);
    c["backend"] = "ic7610";
    c["device"] = QStringLiteral (FAKE_D3XX_DLL);
    c["rate"] = 192000;
    c["iqOutWait"] = true;
    sdr.setConfig (c);
    sdr.setDial (144120000.0);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (opened (), 10000);
    QTest::qWait (2000);
    QVERIFY2 (qmap.iq.empty () && map65.iq.empty (), "I/Q mandato senza sapere dov'e' la radio");
    QVERIFY (status.state != Sdr::IqOutSending);

    c["iqOutWait"] = false;                      // la radio ha risposto
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (96000) && map65.heard (96000), 20000);
    QVERIFY2 (std::abs (qmap.toneRf () - 144121500.0) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (Sdr::IqOutSending), 5000);
    int const sentSoFar = commands ();

    c["iqOutWait"] = true;                       // il CAT cade
    sdr.setConfig (c);
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (Sdr::IqOutOff), 5000);
    QTest::qWait (300);                          // i pacchetti gia' in viaggio
    qmap.clear ();
    map65.clear ();
    QTest::qWait (1500);
    QVERIFY2 (qmap.iq.empty () && map65.iq.empty (), "I/Q ancora mandato col CAT caduto");

    c["iqOutWait"] = false;                      // e torna
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (96000) && map65.heard (96000), 20000);
    QVERIFY2 (std::abs (map65.toneRf () - 144121500.0) < 2, qPrintable (QString::number (map65.toneRf (), 'f', 1)));
    QVERIFY (opened ());
    QCOMPARE (commands (), sentSoFar);           // ne' chiusa ne' riaperta: nessun comando alla radio
  }
#endif

#ifdef FINTA64_DLL
private:
  // la DLL finta ha una portante ferma a 7074 kHz e parte a 48 kS/s
  static QVariantMap extio (Program const& a, Program const& b, char const * dll, int rate)
  {
    qputenv ("NBM_EXTIO32", NBM_EXTIO32_EXE);
    qputenv ("NBM_FINTA_RATE", "48000");
    qunsetenv ("NBM_FINTA_ORDINE");
    qunsetenv ("NBM_FINTA_GUASTO");
    auto c = output (a, b);
    c["backend"] = "extio";
    c["device"] = QString {dll};
    c["rate"] = rate;
    c["centerHz"] = 7100000.0;
    c["iqOutCenterHz"] = 7100000.0;
    c["extioSetRate"] = true;
    return c;
  }
  static constexpr double ToneRf {7074000.0};

private Q_SLOTS:
  // MAP65 e QMAP da una DLL a 32 bit (col ponte) e da una a 64: la DLL sale al campionamento che basta, e la sua finestra si
  // apre e si chiude mentre va (quella finta, aprendola, sposta il centro di 3 kHz)
  void extioFeedsBothPrograms_data ()
  {
    QTest::addColumn<QString> ("dll");
    QTest::newRow ("32 bit") << QStringLiteral (FINTA32_DLL);
    QTest::newRow ("64 bit") << QStringLiteral (FINTA64_DLL);
  }

  void extioFeedsBothPrograms ()
  {
    QFETCH (QString, dll);
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    qint64 up = 0;                              // ms dall'apertura del ricevitore
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    connect (&sdr, &nbm::SdrAudioInput::sdrStats, [&] (QString, double, double, bool, qint64, int, int, qint64 ms) {up = ms;});
    auto c = extio (qmap, map65, qPrintable (dll), 240000);
    sdr.setConfig (c);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (96000) && map65.heard (96000), 20000);
    for (auto * p : {&qmap, &map65})
      {
        QCOMPARE (p->centerMHz, 7.1);
        QVERIFY2 (std::abs (p->toneRf () - ToneRf) < 2, qPrintable (QString::number (p->toneRf (), 'f', 1)));
        QVERIFY2 (p->almostNoneLost (), qPrintable (QString::number (p->lost)));
      }
    QTRY_VERIFY_WITH_TIMEOUT (status.state == nbm::SdrAudioInput::IqOutSending && up > 0, 5000);
    QCOMPARE (status.rate, 250000.0);
    double const center = status.center;
    for (bool const on : {true, false})
      {
        qint64 const before = up;
        c["extioShowGui"] = on;
        sdr.setConfig (c);
        QTRY_COMPARE_WITH_TIMEOUT (status.center, on ? center + 3000 : center, 5000);
        qmap.clear ();
        QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000) && up != before, 10000);
        QVERIFY2 (std::abs (qmap.toneRf () - ToneRf) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
        QVERIFY2 (up > before, "il ricevitore si e' riaperto");
      }
    QVERIFY2 (qmap.almostNoneLost (), qPrintable (QString::number (qmap.lost)));
  }

  // IC8TEM-Claude (29/12, voce 821, IC8TEM: «dove c'è la IF della radio come panadapter, evidentemente lo stesso si muoverà con la
  // sintonia della radio: non creiamo imbarazzi, ma seguiamo senza fare intoppi»): l'SDR sta sulla IF (7,100 MHz) e non si muove mai;
  // la portante finta, 26 kHz sotto la IF, e' una stazione 26 kHz sotto la radio, o sopra se lo spettro e' invertito
  void extioOnTheIf_data ()
  {
    QTest::addColumn<QString> ("dll");
    QTest::addColumn<bool> ("inverted");
    QTest::newRow ("32 bit") << QStringLiteral (FINTA32_DLL) << false;
    QTest::newRow ("64 bit, invertito") << QStringLiteral (FINTA64_DLL) << true;
  }

  void extioOnTheIf ()
  {
    QFETCH (QString, dll);
    QFETCH (bool, inverted);
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    QList<int> items;
    qint64 up = 0;
    int closed = 0;
    QList<double> asked;
    QStringList warnings;
    QSet<double> centres;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    connect (&sdr, &nbm::SdrAudioInput::iqOutStatus, this, [&] (int state, QString, double, double center) {
        if (state == nbm::SdrAudioInput::IqOutSending) centres << center;
        else if (state == nbm::SdrAudioInput::IqOutOutOfBand || (state == nbm::SdrAudioInput::IqOutOff && !centres.isEmpty ())) ++closed;
      });
    connect (&sdr, &nbm::SdrAudioInput::iqOutTap, [&] (QList<int> list) {items = list;});
    connect (&sdr, &nbm::SdrAudioInput::sdrStats, [&] (QString, double, double, bool, qint64, int, int, qint64 ms) {up = ms;});
    connect (&sdr, &nbm::SdrAudioInput::centerAsked, [&] (double hz) {asked << hz;});
    connect (&sdr, &nbm::SdrAudioInput::sdrWarning, [&] (QString t) {warnings << t;});
    connect (&sdr, &nbm::SdrAudioInput::sdrError, [&] (QString t) {warnings << t;});
    auto c = extio (qmap, map65, qPrintable (dll), 240000);
    c["iqOutCenterHz"] = 144125000.0;
    c["iqOutIfHz"] = 7100000.0;
    c["iqOutIfInverted"] = inverted;
    c["txPause"] = true;
    c["ch2Enabled"] = true;                    // sposterebbe l'SDR sulla banda: si spegne, e lo si dice
    c["ch2FollowDial"] = true;
    double const off = inverted ? 26000.0 : -26000.0;
    auto const right = [&] (Program& p, double radio) {
        return std::abs (p.toneRf () - radio - off) < 2 && std::abs (p.centerMHz * 1e6 - radio) <= 5000;
      };
    double radio = 144125000.0;
    sdr.setConfig (c);
    sdr.setDial (radio);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (96000) && map65.heard (96000) && up > 0, 20000);
    for (auto * p : {&qmap, &map65}) QVERIFY2 (right (*p, radio), qPrintable (QString::number (p->toneRf (), 'f', 1)));
    using Item = nbm::iftap::Item;
    QTRY_VERIFY_WITH_TIMEOUT (items.contains (int (Item::CentreOk)) || items.contains (int (Item::CentreElsewhere)), 5000);
    QVERIFY (items.contains (int (Item::RadioOk)) && items.contains (int (Item::OthersOff)) && !items.contains (int (Item::OutOfReach)));

    // manopola lenta: il centro resta, e le stazioni sono sempre al posto giusto
    qint64 const opened = up;
    double const centre = qmap.centerMHz;
    for (int i = 0; i < 6; ++i)
      {
        sdr.setDial (radio += 300);
        QTest::qWait (60);
      }
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 10000);
    QCOMPARE (qmap.centerMHz, centre);
    QVERIFY2 (right (qmap, radio), qPrintable (QString::number (qmap.toneRf (), 'f', 1)));

    // manopola veloce: un centinaio di scatti, pochi centri nuovi
    double seen = qmap.centerMHz;
    int changes = 0;
    QElapsedTimer spin;
    spin.start ();
    for (int i = 0; i < 100; ++i)
      {
        sdr.setDial (radio += 2000);
        QTest::qWait (20);
        if (qmap.centerMHz != seen) ++changes;
        seen = qmap.centerMHz;
      }
    QVERIFY2 (changes >= 1 && changes <= int (spin.elapsed () / 250) + 1, qPrintable (QString::number (changes)));
    QTest::qWait (600);
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 10000);
    QVERIFY2 (right (qmap, radio), qPrintable (QString::number (qmap.toneRf (), 'f', 1)));

    // cambio di banda, e il transverter delle Impostazioni (la radio sta sui 28 MHz, NBMODES mostra i 432)
    radio = 432065000.0;
    sdr.setDial (radio);
    sdr.setRadioShift (-404000000.0, -404000000.0);
    QTest::qWait (600);
    for (auto * p : {&qmap, &map65}) p->clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000) && map65.heard (48000), 10000);
    for (auto * p : {&qmap, &map65})
      {
        QCOMPARE (p->centerMHz, 432.065);
        QVERIFY2 (right (*p, radio), qPrintable (QString::number (p->toneRf (), 'f', 1)));
        QVERIFY2 (p->almostNoneLost (), qPrintable (QString::number (p->lost)));
      }

    // la radio non risponde: si va avanti, e lo si dice
    c["iqOutRadioSilent"] = true;
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (items.contains (int (Item::RadioSilent)), 5000);
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 10000);

    // in trasmissione silenzio, anche se la TX e' su un'altra banda
    sdr.setDial (radio = 1296100000.0);
    sdr.setTransmitting (true);
    QTest::qWait (300);
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.iq.size () > 24000, 5000);
    QVERIFY (std::all_of (qmap.iq.begin (), qmap.iq.end (), [] (std::complex<float> x) {return x == std::complex<float> {0, 0};}));
    sdr.setTransmitting (false);
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 15000);
    QVERIFY2 (right (qmap, radio), qPrintable (QString::number (qmap.toneRf (), 'f', 1)));

    // mai mosso, mai riaperto, mai fermato, niente avvisi. Il paracadute della voce 810 sa solo del centro sulla IF
    QTRY_VERIFY_WITH_TIMEOUT (up > opened, 5000);
    QCOMPARE (centres.size (), 1);
    QVERIFY2 (std::abs (*centres.begin () - 7100000.0) < 79000, qPrintable (QString::number (*centres.begin (), 'f', 0)));
    for (double hz : asked) QVERIFY2 (std::abs (hz - 7100000.0) < 79000, qPrintable (QString::number (hz, 'f', 0)));
    QCOMPARE (closed, 0);
    QVERIFY2 (warnings.isEmpty (), qPrintable (warnings.join (' ')));
    sdr.stop ();
    QVERIFY (nbm::SdrClosings::wait (nbm::SdrClosings::last (), 10000));
  }

  // la DLL dell'IC-7610 e' la radio: dichiarata sulla IF per sbaglio, non deve finire sulla IF
  void extioRadioIsNotAnIf ()
  {
    QTemporaryDir temp;
    QString const dll = temp.filePath ("ExtIO_IC7610.dll");
    QVERIFY (QFile::copy (FINTA32_DLL, dll));
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    QList<int> items;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    connect (&sdr, &nbm::SdrAudioInput::iqOutTap, [&] (QList<int> list) {items = list;});
    auto c = extio (qmap, map65, qPrintable (dll), 240000);
    c["iqOutIfHz"] = 8830000.0;
    sdr.setConfig (c);
    sdr.setDial (7074000.0);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (items.contains (int (nbm::iftap::Item::CentreIsRadio)), 20000);
    QCOMPARE (status.center, 7074000.0);
    sdr.stop ();
    QVERIFY (nbm::SdrClosings::wait (nbm::SdrClosings::last (), 10000));
  }

  // Voce 806, IK0NHT: «Quando mi sposto di banda il software mi manda su una qrg non standard». Doppio ascolto con la DLL
  // dell'IC-7610: al cambio di banda l'SDR chiedeva il centro 30 kHz sotto, e la radio ci andava. Con le altre DLL si fa ancora
  void extioBandChange_data ()
  {
    QTest::addColumn<QString> ("name");
    QTest::addColumn<double> ("start");
    QTest::addColumn<double> ("after");
    QTest::newRow ("IC-7610") << "ExtIO_IC7610.dll" << 7074000.0 << 7074000.0;
    QTest::newRow ("SDR a parte") << "ExtIO_Altro.dll" << 7100000.0 << 3543000.0;
  }

  void extioBandChange ()
  {
    QFETCH (QString, name);
    QFETCH (double, start);
    QFETCH (double, after);
    QTemporaryDir temp;
    QString const dll = temp.filePath (name);
    QVERIFY (QFile::copy (FINTA32_DLL, dll));
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    auto c = extio (qmap, map65, qPrintable (dll), 240000);
    c["ch2Enabled"] = true;
    c["ch2FollowDial"] = true;
    sdr.setConfig (c);
    sdr.setDial (7074000.0);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 20000);
    QTRY_COMPARE_WITH_TIMEOUT (status.center, start, 5000);
    sdr.setDial (3573000.0);                     // il clic sulla banda: la radio e' gia' li'
    status.center = 0;
    QTRY_VERIFY_WITH_TIMEOUT (status.center > 0, 5000);
    QCOMPARE (status.center, after);
    sdr.stop ();
    QVERIFY (nbm::SdrClosings::wait (nbm::SdrClosings::last (), 10000));
  }

  // «Ricevi dall'SDR» acceso, con la DLL al suo campionamento: accendendo l'uscita I/Q sale a quello che serve
  void extioRateForTheOutput ()
  {
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    double rate = 0;
    Detector detector;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    connect (&sdr, &nbm::SdrAudioInput::sdrStats, [&] (QString, double hz) {rate = hz;});
    auto c = extio (qmap, map65, FINTA32_DLL, 192000);
    c["enabled"] = true;
    c["iqOut"] = false;
    c["extioSetRate"] = false;
    sdr.setConfig (c);
    sdr.setDial (7090000.0);
    sdr.start (QAudioDeviceInfo {}, 1024, &detector, 4);
    QTRY_VERIFY_WITH_TIMEOUT (detector.samples > 24000, 15000);
    QCOMPARE (rate, 48000.0);
    QVERIFY (qmap.iq.empty ());
    c["iqOut"] = true;
    c["extioSetRate"] = true;
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 15000);
    QCOMPARE (rate, 192000.0);
    QVERIFY2 (std::abs (qmap.toneRf () - ToneRf) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
    qint64 const heard = detector.samples;
    QTRY_VERIFY_WITH_TIMEOUT (detector.samples > heard + 24000, 5000);
    sdr.stop ();
  }

  // la ricezione viene dalla scheda audio, Monitor spento, e la DLL va in errore: NBMODES resta su e il ricevitore riparte
  // quando lo si riprova, senza riaccendere la ricezione
  void extioCrashAndRetry ()
  {
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    QStringList warnings;
    Detector detector;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    connect (&sdr, &nbm::SdrAudioInput::sdrWarning, [&] (QString text) {warnings << text;});
    auto c = extio (qmap, map65, FINTA32_DLL, 192000);
    c["wideDials"] = QVariantList {7072500.0};
    qint64 wide = 0;
    connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int, QVector<short> x) {wide += x.size ();});
    qputenv ("NBM_FINTA_ORDINE", "3");           // errore nella DLL dopo 0,3 s
    sdr.setConfig (c);
    sdr.start (QAudioDeviceInfo {}, 1024, &detector, 4);
    sdr.suspend ();
    QTRY_VERIFY_WITH_TIMEOUT (!warnings.isEmpty (), 15000);
    // voce 632: il primo stato dopo l'avviso dice gia' che non arriva niente, anche se prima del guasto qualcosa era arrivato:
    // con «in funzione» la finestra MAP65 e QMAP butterebbe via il motivo appena saputo
    status.state = -1;
    QTRY_VERIFY_WITH_TIMEOUT (status.state >= 0, 6000);
    QCOMPARE (status.state, int (nbm::SdrAudioInput::IqOutNoSamples));
    qunsetenv ("NBM_FINTA_ORDINE");
    qmap.clear ();
    wide = 0;
    sdr.setConfig (c);
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutSending), 15000);
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 10000);
    QVERIFY2 (std::abs (qmap.toneRf () - ToneRf) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
    QCOMPARE (wide, qint64 (0));                 // Monitor ancora spento: solo l'uscita I/Q
    sdr.resume ();
    QTRY_VERIFY_WITH_TIMEOUT (wide > 0, 5000);
    sdr.stop ();
  }

  // IC8TEM-Claude (29/12, voce 829, IK0NHT: «non deve poter confondere [...] ascolto utile a qmap o map65»): il centro e' di MAP65 e
  // QMAP. Aprendo la banda larga non si sposta; se c'era prima lei, glielo lascia. In tutti e due i casi si sa quali canali restano fuori
  void wideLeavesTheCentreToMap65 ()
  {
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    QList<int> out {-1};
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    connect (&sdr, &nbm::SdrAudioInput::wideBand, [&] (QList<int> o) {out = o;});
    auto c = extio (qmap, map65, FINTA32_DLL, 240000);
    sdr.setConfig (c);
    sdr.startSecondOnly ();
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutSending), 20000);
    double const center = status.center;
    c["wideDials"] = QVariantList {7300000.0, 7072500.0};
    sdr.setConfig (c);
    QTRY_COMPARE_WITH_TIMEOUT (out, QList<int> {0}, 5000);
    status.center = 0;
    QTRY_VERIFY_WITH_TIMEOUT (status.center > 0, 5000);
    QCOMPARE (status.center, center);

    // la banda larga da sola, lontano; poi si apre QMAP
    c["iqOut"] = false;
    c["wideDials"] = QVariantList {7300000.0};
    sdr.setConfig (c);
    QTRY_COMPARE_WITH_TIMEOUT (out, QList<int> {}, 5000);
    c["iqOut"] = true;
    qmap.clear ();
    sdr.setConfig (c);
    QTRY_COMPARE_WITH_TIMEOUT (out, QList<int> {0}, 5000);
    QTRY_COMPARE_WITH_TIMEOUT (status.state, int (nbm::SdrAudioInput::IqOutSending), 10000);
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 10000);
    QVERIFY2 (std::abs (qmap.toneRf () - ToneRf) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
    sdr.stop ();
  }

  // Ricezione dall'SDR: aprire, cambiare e chiudere la banda larga non riapre il ricevitore (bucava il periodo in corso)
  void wideDoesNotReopenTheReception ()
  {
    Program qmap, map65;
    Detector detector;
    qint64 up = 0, wide = 0;
    nbm::SdrAudioInput sdr;
    connect (&sdr, &nbm::SdrAudioInput::sdrStats, [&] (QString, double, double, bool, qint64, int, int, qint64 ms) {up = ms;});
    connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int, QVector<short> x) {wide += x.size ();});
    auto c = extio (qmap, map65, FINTA32_DLL, 192000);
    c["enabled"] = true;
    c["iqOut"] = false;
    sdr.setConfig (c);
    sdr.setDial (7072000.0);
    sdr.start (QAudioDeviceInfo {}, 1024, &detector, 4);
    QTRY_VERIFY_WITH_TIMEOUT (detector.samples > 24000 && up > 0, 15000);
    for (auto const& dials : {QVariantList {7072500.0}, QVariantList {7072500.0, 7070000.0}, QVariantList {}})
      {
        qint64 const before = up;
        wide = 0;
        c["wideDials"] = dials;
        sdr.setConfig (c);
        if (!dials.isEmpty ()) QTRY_VERIFY_WITH_TIMEOUT (wide > 6000, 5000);
        QTRY_VERIFY_WITH_TIMEOUT (up != before, 5000);
        QVERIFY2 (up > before, "il ricevitore si e' riaperto");
      }
    sdr.stop ();
  }

  // La DLL non risponde e la ricezione viene dalla scheda audio: il thread della sorgente, che e' anche quello dell'audio di
  // trasmissione, non si ferma mai; l'errore esce una volta sola e la scheda che riparte non riprova da se'. Riprova chi lo
  // chiede dalla finestra, e chi cambia uso non aspetta
  void extioDllHangs ()
  {
    Program qmap, map65;
    QVERIFY (qmap.open () && map65.open ());
    Status status;
    QStringList errors;
    int seen = 0;                                // righe di stato di un ricevitore aperto o che si apre
    qint64 slowest = 0;
    Detector detector;
    nbm::SdrAudioInput sdr;
    watch (sdr, status);
    connect (&sdr, &nbm::SdrAudioInput::sdrError, [&] (QString text) {errors << text;});
    connect (&sdr, &nbm::SdrAudioInput::sdrStats, [&] (QString label) {seen += !label.isEmpty ();});
    auto const quick = [&] (std::function<void ()> const& f) {
        QElapsedTimer t;
        t.start ();
        f ();
        slowest = std::max (slowest, t.elapsed ());
      };
    auto const card = [&] {quick ([&] {sdr.start (QAudioDeviceInfo {}, 1024, &detector, 4);});};
    auto c = extio (qmap, map65, FINTA32_DLL, 192000);
    auto const apply = [&] {quick ([&] {sdr.setConfig (c);});};
    auto const hangs = [&] (bool on) {           // InitHW che non torna piu', e la prova aspetta 1,5 s invece di 30
        qputenv ("NBM_FINTA_GUASTO", on ? "5" : "0");
        c["extioOpenMs"] = on ? 1500 : 30000;
      };
    hangs (true);
    apply ();
    for (int i = 0; i < 3; ++i)                  // riparte anche mentre il ricevitore si apre
      {
        card ();
        QTest::qWait (100);
      }
    QVERIFY (errors.isEmpty () && seen > 0);
    QTRY_COMPARE_WITH_TIMEOUT (errors.size (), 1, 8000);
    QVERIFY2 (errors[0].contains ("InitHW"), qPrintable (errors[0]));
    seen = 0;
    for (int i = 0; i < 3; ++i) card ();
    QTest::qWait (300);
    QCOMPARE (seen, 0);
    hangs (false);
    apply ();                                    // la stessa configurazione, dalla finestra
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 15000);
    QVERIFY2 (std::abs (qmap.toneRf () - ToneRf) < 2, qPrintable (QString::number (qmap.toneRf (), 'f', 1)));
    // «Ricevi dall'SDR» acceso con la DLL che non risponde, poi spento
    hangs (true);
    c["enabled"] = true;
    apply ();
    QTRY_COMPARE_WITH_TIMEOUT (errors.size (), 2, 8000);
    hangs (false);
    c["enabled"] = false;
    apply ();
    card ();
    qmap.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (qmap.heard (48000), 15000);
    // chiusa mentre si apre: niente errori dopo
    hangs (true);
    c["rate"] = 240000;
    sdr.setConfig (c);
    QTest::qWait (300);
    quick ([&] {sdr.stop ();});
    QTest::qWait (2500);
    QCOMPARE (errors.size (), 2);
    qInfo ("una DLL che non risponde ferma il thread della sorgente al massimo %lld ms", slowest);
    QVERIFY2 (slowest < 1200, qPrintable (QString::number (slowest)));   // chi l'aspettasse ci metterebbe almeno 1500
    hangs (false);
  }
#endif
};

QTEST_GUILESS_MAIN (TestNbmIqOutSdr)
#include "test_nbm_iq_out_sdr.moc"
