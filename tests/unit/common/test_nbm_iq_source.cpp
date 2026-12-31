// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «sia in map65, sia in qmap deve partire un popup con la fonte scelta e l'assegnazione
// della polarizzazione» e «devi mantenere la compatibilità con linrad»): popup di MAP65 e QMAP, voci che scrive nel .ini, e il
// processo del ricevitore (questo stesso eseguibile con --iq-source) con un server TCI finto. Niente ricevitori veri
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLibrary>
#include <QLineEdit>
#include <QLocalSocket>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUdpSocket>
#include <QtTest>
#include <cmath>
#include <complex>
#include <cstring>
#include <memory>

#include "Audio/NbmIqSourceLink.hpp"
#include "Audio/NbmIqSourceServer.hpp"
#include "Network/LinradPacket.hpp"
#include "Network/LinradPolarization.hpp"
#include "Network/NbmIqLaunch.hpp"
#include "nbm_fake_tci.hpp"
#include "widgets/NbmIqPrograms.hpp"
#include "widgets/NbmIqReceivers.hpp"
#include "widgets/NbmIqSource.hpp"

using nbm::IqChoice;
using nbm::IqProgram;
using nbm::IqSourceDialog;

class TestNbmIqSource : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;
  int n_ {0};
  QString ini () {return dir_.filePath (QStringLiteral ("%1.ini").arg (++n_));}
  template<typename T> static T * part (QWidget& w, char const * name)
  {
    auto * p = w.findChild<T *> (QLatin1String (name));
    if (!p) qFatal ("manca %s", name);
    return p;
  }
  static void pick (QComboBox * c, QVariant const& data)
  {
    int const i = c->findData (data);
    QVERIFY2 (i >= 0, qPrintable (data.toString ()));
    c->setCurrentIndex (i);
  }

private Q_SLOTS:
  void init ()
  {
    NbmIqLaunch::current () = {};
    LinradPolarization::current ().swapped = false;
    LinradPolarization::current ().receive = LinradPolarization::First;
  }

  // chi usa Linrad preme Start e ha tutto come prima
  void default_is_the_network_as_before ()
  {
    for (auto program : {IqProgram::Map65, IqProgram::Qmap})
      {
        QSettings s {ini (), QSettings::IniFormat};
        s.setValue ("Common/UDPport", 50111);
        IqSourceDialog d {&s, program, {}, {}, 1, nullptr, false};
        auto const c = d.choice ();
        QCOMPARE (int (c.kind), int (IqChoice::Network));
        QCOMPARE (c.antennas, 0);
        QVERIFY (c.ask);
        c.save (s, program, false);
        QCOMPARE (s.value ("Common/UDPport").toInt (), 50111);
        if (program == IqProgram::Map65)
          {
            QCOMPARE (s.value ("Common/NetworkInput").toBool (), true);
            QCOMPARE (s.value ("Common/Xpol").toBool (), false);
          }
      }
  }

  // le due polarizzazioni gia' scelte nel Setup di MAP65 (Linrad a due canali) si ritrovano, e si scrivono li'
  void map65_two_antennas_from_linrad ()
  {
    QSettings s {ini (), QSettings::IniFormat};
    s.setValue ("Common/Xpol", true);
    s.setValue ("Common/XpolX", true);
    IqSourceDialog d {&s, IqProgram::Map65, {}, {}, 1, nullptr, false};
    QCOMPARE (d.choice ().antennas, int (IqChoice::Cross));
    pick (part<QComboBox> (d, "nbmAntennas"), int (IqChoice::Plus));
    QCOMPARE (part<QComboBox> (d, "nbmFirst")->itemText (0), QString {"horizontal"});
    part<QComboBox> (d, "nbmFirst")->setCurrentIndex (1);
    auto const c = d.choice ();
    QVERIFY (c.swapped);
    c.save (s, IqProgram::Map65, false);
    QCOMPARE (s.value ("Common/Xpol").toBool (), true);
    QCOMPARE (s.value ("Common/XpolX").toBool (), false);
  }

  void sound_card_is_only_for_map65 ()
  {
    QSettings s {ini (), QSettings::IniFormat};
    s.setValue ("Common/NetworkInput", false);
    IqSourceDialog m {&s, IqProgram::Map65, {}, {}, 1, nullptr, false};
    QCOMPARE (int (m.choice ().kind), int (IqChoice::Card));
    IqSourceDialog q {&s, IqProgram::Qmap, {}, {}, 1, nullptr, false};
    QCOMPARE (part<QComboBox> (q, "nbmSource")->findData ("card"), -1);
  }

  void every_receiver_is_listed ()
  {
    QSettings s {ini (), QSettings::IniFormat};
    IqSourceDialog d {&s, IqProgram::Qmap, {}, {}, 1, nullptr, false};
    auto * source = part<QComboBox> (d, "nbmSource");
    for (auto const * k : {"sdrplay", "rtlsdr", "airspy", "airspyhf", "hackrf", "soapy", "hpsdr", "tci", "rtl_tcp", "spyserver", "soundiq"})
      QVERIFY2 (source->findData (k) >= 0, k);
    // due antenne solo coi ricevitori a due ingressi
    auto * antennas = part<QComboBox> (d, "nbmAntennas");
    pick (source, "rtlsdr");
    QCOMPARE (antennas->count (), 1);
    pick (source, "sdrplay");
    QCOMPARE (antennas->count (), 5);
    pick (antennas, int (IqChoice::Second));
    QVERIFY (d.choice ().sdrConfig (s)["dualPol"].toBool ());
#if defined (Q_OS_WIN)
    pick (source, "ic7610auto");              // voce 833
#else
    pick (source, "ic7610");
#endif
                  // solo da NBMODES, che ne legge la frequenza
    QVERIFY (!part<QPushButton> (d, "nbmStart")->isEnabled ());
  }

  void receiver_settings_come_back ()
  {
    QSettings s {ini (), QSettings::IniFormat};
    {
      IqSourceDialog d {&s, IqProgram::Map65, {}, {}, 1, nullptr, false};
      pick (part<QComboBox> (d, "nbmSource"), "spyserver");
      part<QLineEdit> (d, "nbmDevice")->setText ("192.168.1.20:5555 gain=12");
      pick (part<QComboBox> (d, "nbmRate"), 384000);
      pick (part<QComboBox> (d, "nbmBand"), "70cm");
      part<QDoubleSpinBox> (d, "nbmLo")->setValue (404);
      d.accept ();
      d.choice ().save (s, IqProgram::Map65, false);
    }
    auto const c = IqChoice::load (s, IqProgram::Map65);
    QCOMPARE (int (c.kind), int (IqChoice::Sdr));
    auto const config = c.sdrConfig (s);
    QCOMPARE (config["device"].toString (), QString {"192.168.1.20:5555 gain=12 rate=384000"});
    QCOMPARE (config["iqOutCenterHz"].toDouble (), 432080000.0);
    QCOMPARE (config["centerHz"].toDouble (), 28080000.0);
    QCOMPARE (config["iqOutLoHz"].toDouble (), 404000000.0);
    IqSourceDialog again {&s, IqProgram::Map65, {}, {}, 1, nullptr, false};
    QCOMPARE (part<QLineEdit> (again, "nbmDevice")->text (), QString {"192.168.1.20:5555 gain=12"});
    QCOMPARE (part<QComboBox> (again, "nbmRate")->currentData ().toInt (), 384000);
  }

  // IC8TEM-Claude (29/12, voce 821, IC8TEM: «questo lo accerti nel popup iniziale»): una risposta per ogni DLL, chiesta una volta
  void if_output_is_remembered_for_every_dll ()
  {
    QSettings s {ini (), QSettings::IniFormat};
    {
      IqSourceDialog d {&s, IqProgram::Map65, {}, {}, 1, nullptr, false};
      auto * source = part<QComboBox> (d, "nbmSource");
      if (source->findData ("extio") < 0) source->addItem ("ExtIO", "extio");      // Linux e Mac
      pick (source, source->findData ("ic7610auto") >= 0 ? "ic7610auto" : "ic7610");   // voce 833: su Windows si propone l'automatico
      QVERIFY (part<QComboBox> (d, "nbmTapWhere")->parentWidget ()->isHidden ());
      pick (source, "extio");
      QVERIFY (!part<QComboBox> (d, "nbmTapWhere")->parentWidget ()->isHidden ());
      part<QLineEdit> (d, "nbmDevice")->setText ("C:\\sdr\\ExtIO_Uno.dll");
      QVERIFY (!d.choice ().sdrConfig (s).contains ("iqOutIfHz"));                  // chi non usa la IF ha tutto come prima
      part<QDoubleSpinBox> (d, "nbmLo")->setValue (116);
      part<QComboBox> (d, "nbmTapWhere")->setCurrentIndex (1);
      QVERIFY (!part<QPushButton> (d, "nbmStart")->isEnabled ());                   // manca la IF
      // coi tasti, senza Invio: Start si accende subito
      auto * edit = part<QDoubleSpinBox> (d, "nbmTapIf")->findChild<QLineEdit *> ();
      edit->selectAll ();
      QTest::keyClicks (edit, QString {"68"} + part<QDoubleSpinBox> (d, "nbmTapIf")->locale ().decimalPoint () + "33");
      part<QCheckBox> (d, "nbmTapInverted")->setChecked (true);
      QVERIFY (part<QPushButton> (d, "nbmStart")->isEnabled ());
      QVERIFY (part<QDoubleSpinBox> (d, "nbmLo")->isHidden ());
      d.show ();
      // senza schermo il carattere e' largo il triplo: si misura in caratteri (130 sono meno di 1000 pixel su un PC vero)
      QVERIFY2 (d.sizeHint ().width () <= 130 * d.fontMetrics ().averageCharWidth () && d.heightForWidth (d.sizeHint ().width ()) <= 700,
                qPrintable (QString {"%1 x %2"}.arg (d.sizeHint ().width ()).arg (d.heightForWidth (d.sizeHint ().width ()))));
      d.accept ();
      d.choice ().save (s, IqProgram::Map65, false);
    }
    auto const c = IqChoice::load (s, IqProgram::Map65).sdrConfig (s);
    QCOMPARE (c["iqOutIfHz"].toDouble (), 68330000.0);
    QCOMPARE (c["iqOutIfInverted"].toBool (), true);
    QCOMPARE (c["centerHz"].toDouble (), 68330000.0);
    QCOMPARE (c["iqOutCenterHz"].toDouble (), 144125000.0);
    s.setValue ("NbmSource/LoMHz", 116.0);
    {
      // la IF non cancella l'oscillatore del transverter salvato
      IqSourceDialog again {&s, IqProgram::Map65, {}, {}, 1, nullptr, false};
      part<QDoubleSpinBox> (again, "nbmLo")->setValue (0);
      again.accept ();
      again.choice ().save (s, IqProgram::Map65, false);
      if (again.choice ().tap.on) QCOMPARE (s.value ("NbmSource/LoMHz").toDouble (), 116.0);
    }

    IqSourceDialog d {&s, IqProgram::Map65, {}, {}, 1, nullptr, false};
    auto * where = part<QComboBox> (d, "nbmTapWhere");
    if (part<QComboBox> (d, "nbmSource")->findData ("extio") < 0) return;
    QCOMPARE (where->currentIndex (), 1);
    QCOMPARE (part<QDoubleSpinBox> (d, "nbmTapIf")->value (), 68.33);
    pick (part<QComboBox> (d, "nbmSource"), "rtlsdr");
    QCOMPARE (where->currentIndex (), 0);
    pick (part<QComboBox> (d, "nbmSource"), "extio");
    QCOMPARE (where->currentIndex (), 1);
    part<QLineEdit> (d, "nbmDevice")->setText ("D:/altro/EXTIO_UNO.dll");           // la stessa DLL, spostata
    QCOMPARE (where->currentIndex (), 1);
    part<QLineEdit> (d, "nbmDevice")->setText ("C:/sdr/ExtIO_IC7610.dll");          // la radio stessa: niente IF
    QVERIFY (where->parentWidget ()->isHidden ());
    QVERIFY (!d.choice ().tap.on);
  }

  // aperto da NBMODES: la fonte si vede e non si cambia, i valori di Linrad nel .ini restano
  void from_nbmodes ()
  {
    QSettings s {ini (), QSettings::IniFormat};
    s.setValue ("Common/NetworkInput", false);
    s.setValue ("Common/Xpol", true);
    IqSourceDialog one {&s, IqProgram::Map65, {}, "NBMODES-IC8TEM: SDRplay RSP", 1, nullptr, false};
    QVERIFY (!part<QComboBox> (one, "nbmSource")->isEnabled ());
    QCOMPARE (part<QComboBox> (one, "nbmSource")->currentText (), QString {"NBMODES-IC8TEM: SDRplay RSP"});
    QCOMPARE (one.choice ().antennas, 0);
    IqSourceDialog two {&s, IqProgram::Map65, {}, "NBMODES-IC8TEM: SDRplay RSP", 2, nullptr, false};
    QCOMPARE (two.choice ().antennas, int (IqChoice::Plus));
    two.choice ().save (s, IqProgram::Map65, true);
    QCOMPARE (s.value ("Common/NetworkInput").toBool (), false);
    QCOMPARE (s.value ("Common/Xpol").toBool (), true);
  }

  void start_without_popup_uses_the_last_choice ()
  {
    auto const file = ini ();
    {
      QSettings s {file, QSettings::IniFormat};
      s.setValue ("NbmSource/Receive", int (IqChoice::Minus45));
      s.setValue ("NbmSource/AskAtStart", false);
    }
    nbm::IqSource source {file, IqProgram::Qmap, {}, true};
    source.start ();
    QCOMPARE (LinradPolarization::current ().receive.load (), int (LinradPolarization::Minus45));
    QVERIFY (!NbmIqLaunch::current ().active ());        // rete: porta e indirizzo restano quelli dell'operatore
    QMainWindow w;
    auto * menu = w.menuBar ()->addMenu ("File");
    menu->setObjectName ("menuFile");
    menu->addAction ("Open");
    source.attach (&w);
    QCOMPARE (menu->actions ().value (0)->objectName (), QString {"nbmActSource"});
  }

  // revisione avversaria: antenne e primo canale di NBMODES, degli SDR e di Linrad non si mescolano
  void polarization_is_kept_per_source ()
  {
    QSettings s {ini (), QSettings::IniFormat};
    s.setValue ("Common/Xpol", true);
    {
      IqSourceDialog d {&s, IqProgram::Map65, {}, "NBMODES-IC8TEM", 1, nullptr, false};     // un canale: niente da salvare
      d.choice ().save (s, IqProgram::Map65, true);
    }
    {
      IqSourceDialog d {&s, IqProgram::Map65, {}, "NBMODES-IC8TEM", 2, nullptr, false};
      QCOMPARE (d.choice ().antennas, int (IqChoice::Plus));
      part<QComboBox> (d, "nbmFirst")->setCurrentIndex (1);
      d.choice ().save (s, IqProgram::Map65, true);
    }
    IqSourceDialog again {&s, IqProgram::Map65, {}, "NBMODES-IC8TEM", 2, nullptr, false};
    QCOMPARE (part<QComboBox> (again, "nbmFirst")->currentIndex (), 1);
    QVERIFY (again.choice ().swapped);
    IqSourceDialog linrad {&s, IqProgram::Map65, {}, {}, 1, nullptr, false};
    QCOMPARE (linrad.choice ().antennas, int (IqChoice::Plus));
    QVERIFY (!linrad.choice ().swapped);

    s.setValue ("NbmSource/Receive", int (IqChoice::Second));                              // QMAP con Linrad
    IqSourceDialog q {&s, IqProgram::Qmap, {}, {}, 1, nullptr, false};
    pick (part<QComboBox> (q, "nbmSource"), "rtlsdr");
    QCOMPARE (q.choice ().antennas, 0);
    q.choice ().save (s, IqProgram::Qmap, false);
    pick (part<QComboBox> (q, "nbmSource"), "network");
    QCOMPARE (q.choice ().antennas, int (IqChoice::Second));
  }

  // MAP65 all'uscita riscrive quello con cui era partito: la scelta fatta dal menu File deve restare
  void a_choice_made_while_running_survives_the_exit ()
  {
    auto const file = ini ();
    NbmIqLaunch::current ().quiet = true;
    {
      nbm::IqSource source {file, IqProgram::Map65, {}, true};
      source.start ();
      {
        QMainWindow w;
        w.menuBar ()->addMenu ("File")->setObjectName ("menuFile");
        source.attach (&w);
        w.findChild<QAction *> ("nbmActSource")->trigger ();
        auto * d = w.findChild<IqSourceDialog *> ();
        QVERIFY (d);
        pick (part<QComboBox> (*d, "nbmSource"), "card");
        part<QPushButton> (*d, "nbmStart")->click ();
        QSettings s {file, QSettings::IniFormat};         // ~MainWindow
        s.setValue ("Common/NetworkInput", true);
        s.setValue ("Common/Xpol", false);
      }
    }
    QSettings s {file, QSettings::IniFormat};
    QCOMPARE (s.value ("Common/NetworkInput").toBool (), false);
  }

  // NBMODES deve sapere che MAP65 c'e' anche se e' fermo al popup
  void nbmodes_sees_the_program_at_its_popup ()
  {
    QVERIFY (!nbm::iqprograms::starting (true));
    NbmIqLaunch::current ().quiet = true;
    nbm::IqSource source {ini (), IqProgram::Qmap, {}, true};
    source.start ();
    QVERIFY (nbm::iqprograms::starting (true));
    QVERIFY (!nbm::iqprograms::starting (false));
    QMainWindow w;
    source.attach (&w);
    QVERIFY (!nbm::iqprograms::starting (true));
  }

  // voce 820: MSKMAP ha il suo popup, come QMAP, e parte dove si usa l'MSK144
  void mskmap_has_its_own_popup ()
  {
    QSettings s {ini (), QSettings::IniFormat};
    IqSourceDialog d {&s, IqProgram::Mskmap, {}, {}, 1, nullptr, false};
    QVERIFY (d.windowTitle ().startsWith ("MSKMAP"));
    QCOMPARE (int (d.choice ().kind), int (IqChoice::Network));
    QCOMPARE (part<QComboBox> (d, "nbmSource")->findData ("card"), -1);
    pick (part<QComboBox> (d, "nbmSource"), "sdrplay");
    QCOMPARE (d.choice ().sdrConfig (s)["iqOutCenterHz"].toDouble (), 144350000.0);
    QCOMPARE (nbm::iqreceivers::msk144Centre (nbm::iqreceivers::bands ()[0]), 50.270);

    QVERIFY (!nbm::iqprograms::starting ("mskmap"));
    NbmIqLaunch::current ().quiet = true;
    s.setValue ("NbmSource/CenterMHz", 50.270);  // voce 851: l'altra volta era in 6 m, si riparte dai 2 m
    s.sync ();
    nbm::IqSource source {s.fileName (), IqProgram::Mskmap, {}, true};  // ini () darebbe un file nuovo
    source.start ();
    s.sync ();
    QCOMPARE (s.value ("NbmSource/CenterMHz").toDouble (), 144.350);
    QVERIFY (nbm::iqprograms::starting ("mskmap"));
    QVERIFY (!nbm::iqprograms::starting (true) && !nbm::iqprograms::starting (false));
  }

  // il processo del ricevitore finisce pulito anche col ricevitore aperto
  void server_ends_with_the_receiver_open ()
  {
    FakeTciServer server {192000, 20300.0};
    QVERIFY (server.listen ());
    auto const name = QStringLiteral ("nbm-prova-iq-%1").arg (QCoreApplication::applicationPid ());
    auto s = std::make_unique<nbm::IqSourceServer> ();
    QVERIFY (s->listen (name));
    QLocalSocket c;
    c.connectToServer (name);
    QVERIFY (c.waitForConnected (3000));
    c.write (nbm::iqlink::line ({{"cmd", "open"}, {"config", QJsonObject {{"backend", "tci"}, {"device", server.address ()}, {"rate", 192000},
      {"centerHz", 144125000.0}, {"iqOutCenterHz", 144125000.0}}}}));
    QTRY_VERIFY_WITH_TIMEOUT (server.connectedClient (), 10000);
    s.reset ();
    QTRY_VERIFY_WITH_TIMEOUT (!server.connectedClient (), 10000);
  }

  // tutta la catena: popup gia' risposto, nbmodes --iq-source avviato, ricevitore TCI finto, pacchetti Linrad alla porta di
  // MAP65 e di QMAP; poi QMAP trova lo stesso ricevitore e chiuso MAP65 continua a ricevere
  void receiver_process_feeds_both_programs ()
  {
    FakeTciServer server {192000, 20300.0};
    server.dds0 = 144125700.0;
    QVERIFY (server.listen ());
    QUdpSocket map65, qmap;
    if (!map65.bind (QHostAddress::LocalHost, nbm::iqlink::Map65Port) || !qmap.bind (QHostAddress::LocalHost, nbm::iqlink::QmapPort))
      QSKIP ("porte 50024 e 50025 occupate su questo PC");
    qputenv ("NBM_IQ_SOURCE_PROGRAM", QCoreApplication::applicationFilePath ().toLocal8Bit ());

    IqChoice c;
    c.kind = IqChoice::Sdr;
    c.backend = "tci";
    c.device = server.address ();
    QSettings s {ini (), QSettings::IniFormat};
    auto first = std::make_unique<nbm::IqSourceClient> (QCoreApplication::applicationFilePath (), true);
    QString failure;
    connect (first.get (), &nbm::IqSourceClient::failed, this, [&failure] (QString const& t) {failure = t;});
    first->open (c.sdrConfig (s));
    auto const packets = [] (QUdpSocket& socket) {
        int count = 0;
        LinradPacket p;
        while (socket.hasPendingDatagrams ()) if (p.receive (socket) && p.nrx == -1 && p.cfreq == 144.125) ++count;
        return count;
      };
    int a = 0, b = 0;
    QTRY_VERIFY2_WITH_TIMEOUT ((a += packets (map65)) > 300 && (b += packets (qmap)) > 300, qPrintable (failure), 60000);
    QTRY_COMPARE_WITH_TIMEOUT (first->status ()["state"].toInt (), int (nbm::SdrAudioInput::IqOutSending), 8000);

    nbm::IqSourceClient second {QCoreApplication::applicationFilePath (), true};
    auto const running = second.running (3000);
    QCOMPARE (running["backend"].toString (), QString {"tci"});
    int const opened = server.accepted;
    second.open (c.sdrConfig (s));
    first.reset ();                            // MAP65 si chiude
    QTest::qWait (1500);
    packets (qmap);
    b = 0;
    QTRY_VERIFY_WITH_TIMEOUT ((b += packets (qmap)) > 300, 10000);
    QCOMPARE (server.accepted, opened);        // lo stesso ricevitore, mai riaperto
    QVERIFY (server.onlyReceiveCommands ());
    second.close ();
    QTRY_VERIFY_WITH_TIMEOUT (!server.connectedClient (), 20000);   // nessuno collegato: ricevitore chiuso
  }

  // due antenne: ricevitore finto a due ingressi (SoapySDR), il secondo a meta' ampiezza e 90 gradi avanti. A MAP65 arrivano
  // pacchetti a due canali con quello sfasamento: e' da li' che ricava la polarizzazione
  void two_antennas_reach_map65 ()
  {
    QUdpSocket map65;
    if (!map65.bind (QHostAddress::LocalHost, nbm::iqlink::Map65Port)) QSKIP ("porta 50025 occupata su questo PC");
    qputenv ("NBM_TEST_SDR_LIBS", FAKE_SOAPY_DIR);
#if defined (Q_OS_WIN)
    QLibrary fake {QStringLiteral (FAKE_SOAPY_DIR "/SoapySDR.dll")};
#else
    QLibrary fake {QStringLiteral (FAKE_SOAPY_DIR "/libSoapySDR")};
#endif
    auto const reset = reinterpret_cast<void (*) ()> (fake.resolve ("FAKE_Reset"));     // un ricevitore collegato
    auto const set = reinterpret_cast<void (*) (char const *, double)> (fake.resolve ("FAKE_Set"));
    QVERIFY2 (reset && set, qPrintable (fake.errorString ()));
    reset ();
    set ("inputs", 2);
    double const tone = 144.15e6;
    nbm::IqSourceServer s;
    auto const name = QStringLiteral ("nbm-prova-due-%1").arg (QCoreApplication::applicationPid ());
    QVERIFY (s.listen (name));
    QLocalSocket c;
    c.connectToServer (name);
    QVERIFY (c.waitForConnected (3000));
    c.write (nbm::iqlink::line ({{"cmd", "open"}, {"config", QJsonObject {{"backend", "soapy"}, {"device", ""}, {"rate", 192000},
      {"dualPol", true}, {"centerHz", tone - 10000}, {"iqOutCenterHz", 144145000.0}}}}));
    QByteArray heard;
    std::complex<double> cross;
    double powerA = 0, powerB = 0;
    int good = 0;
    auto const take = [&] {
        heard += c.readAll ();
        LinradPacket p;
        while (map65.hasPendingDatagrams ())
          {
            if (!p.receive (map65) || p.nrx != -2) continue;
            float x[4 * 87];
            std::memcpy (x, p.d8, sizeof x);
            double power = 0;
            for (int i = 0; i < 87; ++i)
              {
                std::complex<double> const one {x[4 * i], -x[4 * i + 1]}, two {x[4 * i + 2], -x[4 * i + 3]};
                cross += two * std::conj (one);
                power += std::norm (one);
                powerB += std::norm (two);
              }
            powerA += power;
            if (power > 0) ++good;
          }
        return good > 400;
      };
    QTRY_VERIFY2_WITH_TIMEOUT (take (), heard.constData (), 20000);
    QVERIFY2 (std::abs (std::arg (cross) - 1.5707963) < 0.01, qPrintable (QString::number (std::arg (cross))));
    QVERIFY2 (std::abs (powerB / powerA - 0.25) < 0.01, qPrintable (QString::number (powerB / powerA)));
    qunsetenv ("NBM_TEST_SDR_LIBS");
  }

  void a_program_that_does_not_start_is_told ()
  {
    nbm::IqSourceClient client {dir_.filePath ("manca.exe"), true};
    QSignalSpy failed {&client, &nbm::IqSourceClient::failed};
    client.open ({{"backend", "tci"}});
    QTRY_COMPARE_WITH_TIMEOUT (failed.count (), 1, 10000);
    QVERIFY (failed[0][0].toString ().contains ("manca.exe"));
  }
};

int main (int argc, char * argv[])
{
  for (int i = 1; i < argc; ++i) if (!std::strcmp (argv[i], "--iq-source")) return nbm::iqSourceMain (argc, argv);
  QStandardPaths::setTestModeEnabled (true);
  QApplication a {argc, argv};
  TestNbmIqSource t;
  return QTest::qExec (&t, argc, argv);
}

#include "test_nbm_iq_source.moc"
