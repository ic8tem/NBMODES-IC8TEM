// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): finestra MAP65 e QMAP
// (widgets/NbmMap65Window.hpp) e controllo di quello che serve al ricevitore (Audio/NbmIqNeeds.hpp). Niente ricevitori,
// niente DLL vere (le intestazioni PE si scrivono a mano) e nessun programma avviato: l'avvio e' una funzione finta.
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkInterface>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUdpSocket>
#include <QtTest>
#include "Audio/NbmIqNeeds.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "widgets/NbmMap65Window.hpp"

namespace nbm
{
  // al posto di Audio/NbmSdrInput.cpp: gli stessi nomi, su ogni sistema
  QStringList iqBackendNames ()
  {
    return {"file", "extio", "sdrplay", "tci", "ic7610auto", "ic7610", "soundiq", "sdrangel", "rtl_tcp", "spyserver", "kiwisdr", "kiwisdr-audio"};
  }
}

using nbm::Map65Window;
using Sdr = nbm::SdrAudioInput;

namespace
{
  void writeFile (QString const& path, QByteArray const& data = "x")
  {
    QDir {}.mkpath (QFileInfo {path}.absolutePath ());
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write (data);
  }

  // intestazione PE minima: «MZ», a 0x3C la posizione di «PE\0\0», poi Machine
  QByteArray dll (quint16 machine)
  {
    QByteArray b (0x200, '\0');
    b[0] = 'M';
    b[1] = 'Z';
    b[0x3c] = '\x40';
    b[0x40] = 'P';
    b[0x41] = 'E';
    b[0x44] = char (machine & 0xff);
    b[0x45] = char (machine >> 8);
    return b;
  }

#if defined (Q_OS_WIN)
  QString const exe {".exe"};
#else
  QString const exe;
#endif

  // come MAP65 e QMAP aperti da NBMODES, solo su questo PC: su tutti gli indirizzi il firewall di Windows farebbe la sua domanda
  bool listenOn (QUdpSocket& s, int port) {return s.bind (QHostAddress {QHostAddress::LocalHost}, quint16 (port), QUdpSocket::ShareAddress);}

  int freePort ()
  {
    QUdpSocket s;
    s.bind (QHostAddress {QHostAddress::LocalHost}, 0);
    return s.localPort ();
  }

  // una finestra con le sue impostazioni, la cartella dei programmi e quello che ha provato ad avviare
  struct Bench
  {
    QTemporaryDir dir;
    QSettings settings {dir.filePath ("a.ini"), QSettings::IniFormat};
    QStringList launched;
    bool launchOk {true}, q65 {true}, testMode {false}, radio {true}, byHand {false}, tx {false}, otherMap65 {false};
    double stationOffset {0};
    std::unique_ptr<Map65Window> w;
    std::unique_ptr<QSignalSpy> applied;
    QVariantMap reception;

    explicit Bench (QVariantMap const& saved = {}, bool qmap = true)
    {
      writeFile (dir.filePath ("map65" + exe));
      if (qmap) writeFile (dir.filePath ("qmap" + exe));
      settings.setValue ("NBM/Sdr/IqOutPort", freePort ());
      settings.setValue ("NBM/Sdr/IqOutPort2", freePort ());
      settings.setValue ("NBM/Sdr/IqOutPort3", freePort ());
      writeFile (dir.filePath ("mskmap" + exe));
      for (auto i = saved.cbegin (); i != saved.cend (); ++i) settings.setValue (i.key (), i.value ());
      reception = receptionNow ();
    }
    // qualunque cosa si faccia nella finestra, «Sorgente SDR in ricezione» resta com'era
    ~Bench () {QCOMPARE (receptionNow (), reception);}
    QVariantMap receptionNow () const
    {
      QVariantMap m;
      for (auto const * k : {"Enabled", "Backend", "Device", "Rate", "LoOffsetHz", "CenterHz", "Ppm"}) m[k] = sdr (k);
      return m;
    }
    // quello che riceve la sorgente SDR; listening: MAP65 o QMAP aperto
    QVariant config (char const * key, bool listening = true) const {return Map65Window::sdrConfig (settings, listening, radio).value (key);}

    Map65Window& open ()
    {
      Map65Window::Env env;
      env.stationOffsetHz = [this] (double) {return stationOffset;};
      env.programDir = dir.path ();
      env.testMode = testMode;
      env.qsyServer = "nome";
      env.q65Mode = [this] {return q65;};
      env.radioKnown = [this] {return radio;};
      env.radioByHand = [this] {return byHand;};
      env.transmitting = [this] {return tx;};
      env.launch = [this] (QString const& program, QStringList const& args) {
          launched << QFileInfo {program}.fileName () + ' ' + args.join (' ');
          return launchOk;
        };
      env.map65Running = [this] {return otherMap65;};      // sul PC potrebbe essercene uno vero
      env.portOwnedBy = owner;
      w.reset (new Map65Window {&settings, env});
      applied.reset (new QSignalSpy {w.get (), &Map65Window::applyConfig});
      w->show ();
      return *w;
    }

    template<typename T> T * get (char const * name) const {return w->findChild<T *> (name);}
    QPushButton * button (QString const& text) const
    {
      for (auto * b : w->findChildren<QPushButton *> ()) if (b->text () == text) return b;
      return nullptr;
    }
    bool shows (QString const& text) const
    {
      for (auto const * l : w->findChildren<QLabel *> ()) if (l->text ().contains (text)) return true;
      return false;
    }
    void choose (char const * combo, QString const& key)
    {
      auto * c = get<QComboBox> (combo);
      QVERIFY2 (c->findData (key) >= 0, qPrintable (key));
      c->setCurrentIndex (c->findData (key));
    }
    QString status () const {return get<QLabel> ("nbmMap65Status")->text ();}
    QVariant sdr (QString const& name) const {return settings.value ("NBM/Sdr/" + name);}
    // qui MAP65 e QMAP sono una porta aperta da questa stessa prova
    static bool owner (int port, QStringList const&) {return nbm::iqprograms::portBusy (port);}
    int sampleRate () const {return get<QComboBox> ("nbmMap65Rate")->currentData ().toInt ();}
    QVariantMap all () const
    {
      QVariantMap m;
      for (auto const& k : settings.allKeys ()) m[k] = settings.value (k);
      return m;
    }
  };
}

class TestNbmMap65Window final : public QObject
{
  Q_OBJECT

#if defined (Q_OS_WIN)
  static constexpr char const * icom {"ic7610auto"};   // voce 833: la scelta proposta
#else
  static constexpr char const * icom {"ic7610"};
#endif

private Q_SLOTS:
  void initTestCase () {QLocale::setDefault (QLocale::c ());}

  void receiversAndLowestRate ()
  {
    Bench b;
    b.open ();
    auto * r = b.get<QComboBox> ("nbmMap65Receiver");
    QStringList keys;
    for (int i = 0; i < r->count (); ++i) keys << r->itemData (i).toString ();
    // senza KiwiSDR e SDRangel (troppo stretti) e senza il file
    QCOMPARE (keys, (QStringList {"sdrplay", "extio", icom, "tci", "rtl_tcp", "spyserver", "soundiq"}));
    QCOMPARE (r->currentData ().toString (), QString {"sdrplay"});

    struct {char const * key; int rate; bool choice, device, file, dll;} const rows[] {
      {"sdrplay", 192000, true, true, false, false}, {"extio", 192000, true, true, true, true},
      {icom, 1920000, false, true, true, QString {icom} == "ic7610auto"}, {"tci", 192000, true, true, false, false},
      {"rtl_tcp", 240000, true, true, false, false}, {"spyserver", 192000, true, true, false, false},
      {"soundiq", 192000, true, true, false, false}};
    for (auto const& x : rows)
      {
        b.choose ("nbmMap65Receiver", x.key);
        QVERIFY2 (b.sampleRate () == x.rate, x.key);
        auto * rate = b.get<QComboBox> ("nbmMap65Rate");
        QCOMPARE (rate->isEnabled (), x.choice);
        for (int i = 0; i < rate->count (); ++i) QVERIFY (rate->itemData (i).toInt () >= 96000);
        QCOMPARE (b.get<QLineEdit> ("nbmMap65Device")->isVisible (), x.device);
        QCOMPARE (b.button ("Browse…")->isVisible (), x.file);
        QCOMPARE (b.get<QCheckBox> ("nbmMap65DllWindow")->isVisible (), x.dll);
      }
  }

  // IC8TEM-Claude (29/12, voce 821): l'SDR sull'uscita IF della radio. Una risposta per ogni DLL; radio muta = una riga, mai un blocco
  void ifOutputOfTheRadio ()
  {
    Bench b;
    b.open ();
    auto * where = b.get<QComboBox> ("nbmTapWhere");
    b.choose ("nbmMap65Receiver", icom);
    QVERIFY (!where->isVisible ());
    b.choose ("nbmMap65Receiver", "extio");
    QVERIFY (where->isVisible ());
    b.get<QLineEdit> ("nbmMap65Device")->setText ("C:/sdr/ExtIO_Uno.dll");
    b.button ("Open MAP65")->click ();
    QVERIFY (!b.config ("iqOutIfHz").isValid ());                  // senza la IF tutto come prima
    where->setCurrentIndex (1);
    QVERIFY (!b.button ("Open QMAP")->isEnabled ());               // manca il numero
    QVERIFY (b.shows ("Write the IF of the radio."));
    b.get<QDoubleSpinBox> ("nbmTapIf")->setValue (73.095);
    b.get<QCheckBox> ("nbmTapInverted")->setChecked (true);
    QTRY_COMPARE (b.config ("iqOutIfHz").toDouble (), 73095000.0);
    QCOMPARE (b.config ("iqOutIfInverted").toBool (), true);
    QCOMPARE (b.config ("iqOutCenterHz").toDouble (), 144125000.0);
    QVERIFY (b.button ("Open QMAP")->isEnabled () && !b.get<QDoubleSpinBox> ("nbmMap65Center")->isEnabled ());
    b.radio = false;
    QCOMPARE (b.config ("iqOutRadioSilent").toBool (), true);
    QCOMPARE (b.config ("iqOutWait").toBool (), false);
    using Item = nbm::iftap::Item;
    b.w->setIqOutStatus (nbm::SdrAudioInput::IqOutSending, "ExtIO", 192000, 73.046e6, 432.065e6, -72, 552);
    b.w->setIfTap ({int (Item::RadioSilent), int (Item::CentreOk), int (Item::Narrow)});
    QVERIFY (b.shows ("The radio does not answer (CAT)") && b.shows ("Checked: the receiver is on 73.046 MHz"));
    // senza schermo il carattere e' largo il triplo: si misura in caratteri (130 sono meno di 1000 pixel su un PC vero)
    QVERIFY2 (b.w->sizeHint ().width () <= 130 * b.w->fontMetrics ().averageCharWidth () && b.w->minimumHeight () <= 700,
              qPrintable (QString {"%1 x %2"}.arg (b.w->sizeHint ().width ()).arg (b.w->minimumHeight ())));
    b.choose ("nbmMap65Receiver", "rtl_tcp");
    QCOMPARE (where->currentIndex (), 0);
    QTRY_VERIFY (!b.config ("iqOutIfHz").isValid ());
    b.choose ("nbmMap65Receiver", "extio");
    QCOMPARE (where->currentIndex (), 1);
    QCOMPARE (b.get<QDoubleSpinBox> ("nbmTapIf")->value (), 73.095);
    QTRY_COMPARE (b.config ("iqOutIfHz").toDouble (), 73095000.0);
  }

  // voce 813: due antenne solo coi ricevitori a due ingressi, e lo si dice a MAP65; regolazioni salvate col testo
  void twoAntennasAndControls ()
  {
    Bench b;
    b.open ();
    auto * two = b.get<QCheckBox> ("nbmMap65Two");
    QVERIFY (two->isVisible ());
    two->setChecked (true);
    b.button ("Open MAP65")->click ();
    QVERIFY (b.launched.value (0).endsWith ("--nbmodes-channels=2"));
    QVERIFY (b.config ("dualPol").toBool ());
    QSignalSpy asked {b.w.get (), &nbm::Map65Window::controlAsked};
    b.w->setControls ({{"gain", "Gain", {"10 dB", "20 dB"}, 0}});
    auto * gain = b.get<QComboBox> ("nbmControl_gain");
    QCOMPARE (gain->currentIndex (), 0);
    Q_EMIT gain->activated (1);
    QCOMPARE (asked.count (), 1);
    QCOMPARE (b.config ("controls").toMap ()["gain"].toString (), QString {"20 dB"});
    b.choose ("nbmMap65Receiver", "tci");
    QVERIFY (!two->isVisible ());
    QTRY_VERIFY (!b.config ("dualPol").toBool ());
  }

  void aSavedReceiverStays ()
  {
    Bench b {{{"NBM/Sdr/Backend", "kiwisdr"}, {"NBM/Sdr/Device", "kiwi.example:8073"}, {"NBM/Sdr/IqOut", true}, {"NBM/Sdr/Rate", 250000}}};
    b.open ();
    QCOMPARE (b.get<QComboBox> ("nbmMap65Receiver")->currentData ().toString (), QString {"kiwisdr"});
    QVERIFY (b.shows ("too narrow"));
    // il campionamento in uso si vede anche se non e' fra quelli proposti
    Bench c {{{"NBM/Sdr/Backend", "sdrplay"}, {"NBM/Sdr/IqOut", true}, {"NBM/Sdr/Rate", 250000}}};
    c.open ();
    QCOMPARE (c.sampleRate (), 250000);
  }

  void openingChangesNothing ()
  {
    QVariantMap const hf {{"NBM/Sdr/Enabled", true}, {"NBM/Sdr/Backend", "extio"}, {"NBM/Sdr/Device", "C:/x/ExtIO_a.dll"},
                          {"NBM/Sdr/Rate", 48000}, {"NBM/Sdr/LoOffsetHz", 125e6}, {"NBM/Sdr/CenterHz", 14.1e6}};
    QVariantMap const spy {{"NBM/Sdr/Backend", "spyserver"}, {"NBM/Sdr/Device", "10.0.0.2:5555, rate=384k; gain=9"}, {"NBM/Sdr/IqOut", true},
                           {"NBM/Sdr/IqOutHost", "192.168.1.20"}, {"NBM/Sdr/IqOutCenterMHz", 1296.065}, {"NBM/Sdr/LoOffsetHz", 1268e6}};
    for (auto const& saved : {QVariantMap {}, hf, spy})
      {
        Bench b {saved};
        auto const before = b.all ();
        b.stationOffset = -116e6;
        QVERIFY (!b.config ("backend").isValid ());                     // mai usata: vale ancora il ricevitore di NBM/Sdr/*
        b.open ();
        QTest::qWait (700);                  // piu' del ritardo del salvataggio
        b.w->load ();
        // un campo da cui si esce senza scrivere niente non e' una modifica
        for (auto const * e : {"nbmMap65Device", "nbmMap65Host"}) Q_EMIT b.get<QLineEdit> (e)->editingFinished ();
        b.w->close ();
        if (saved == spy)                    // con l'I/Q acceso si controlla anche il salvataggio: stesso ricevitore
          {
            QTest::qWait (700);
            QCOMPARE (b.sampleRate (), 384000);
            QCOMPARE (b.get<QLineEdit> ("nbmMap65Device")->text (), QString {"10.0.0.2:5555; gain=9"});
            QCOMPARE (b.config ("backend").toString (), QString {"spyserver"});
            QCOMPARE (b.config ("device").toString (), QString {"10.0.0.2:5555; gain=9 rate=384000"});
            QCOMPARE (b.config ("iqOutLoHz").toDouble (), 1268e6);
            QCOMPARE (b.config ("centerHz").toDouble (), 28.065e6);
            QCOMPARE (b.config ("iqOutHost").toString (), QString {"192.168.1.20"});
            continue;
          }
        QCOMPARE (b.all (), before);
        QCOMPARE (b.applied->count (), 0);
      }
  }

  void transverterFromTheSettings ()
  {
    // Impostazioni: radio - frequenza mostrata = -116 MHz, cioe' oscillatore a +116 e ricevitore su 28.125
    Bench b;
    b.stationOffset = -116e6;
    b.open ();
    QCOMPARE (b.get<QComboBox> ("nbmMap65Band")->currentData ().toString (), QString {"2m"});
    QCOMPARE (b.get<QDoubleSpinBox> ("nbmMap65Lo")->value (), 116.0);
    QVERIFY (b.shows ("receiver on 28.125 MHz"));

    b.button ("Open MAP65")->click ();
    QCOMPARE (b.config ("iqOutLoHz").toDouble (), 116e6);
    QCOMPARE (b.config ("centerHz").toDouble (), 28.125e6);

    // un oscillatore piu' alto della banda e' un errore di scrittura: non si salva e non si apre niente
    b.get<QDoubleSpinBox> ("nbmMap65Lo")->setValue (1160);
    QVERIFY (b.shows ("too high for this band"));
    QVERIFY (!b.button ("Open QMAP")->isEnabled ());
    QTest::qWait (700);
    QCOMPARE (b.config ("iqOutLoHz").toDouble (), 116e6);
    // 0 scritto a mano vince sulle Impostazioni
    b.get<QDoubleSpinBox> ("nbmMap65Lo")->setValue (0);
    QTRY_COMPARE (b.config ("iqOutLoHz").toDouble (), 0.0);
    QVERIFY (b.button ("Open QMAP")->isEnabled ());
    b.choose ("nbmMap65Band", "70cm");
    b.choose ("nbmMap65Band", "2m");
    QCOMPARE (b.get<QDoubleSpinBox> ("nbmMap65Lo")->value (), 0.0);
  }

  // il transverter dei 2 metri non finisce sui 70 cm, a I/Q acceso o spento, nemmeno riaprendo la finestra
  void transverterOfItsBand ()
  {
    for (bool const on : {false, true})
      {
        Bench b {{{"NBM/Sdr/IqOut", on}, {"NBM/Sdr/Backend", "sdrplay"}}};
        b.open ();
        auto const lo = [&b] {return b.get<QDoubleSpinBox> ("nbmMap65Lo")->value ();};
        b.get<QDoubleSpinBox> ("nbmMap65Lo")->setValue (116);
        b.choose ("nbmMap65Band", "70cm");
        QCOMPARE (lo (), 0.0);
        QTest::qWait (700);
        b.open ();
        QCOMPARE (b.get<QComboBox> ("nbmMap65Band")->currentData ().toString (), QString {"70cm"});
        QCOMPARE (lo (), 0.0);
        b.choose ("nbmMap65Band", "2m");
        QCOMPARE (lo (), 116.0);
      }
  }

  void valuesOfEachBand ()
  {
    Bench b;
    b.open ();
    auto * center = b.get<QDoubleSpinBox> ("nbmMap65Center");
    auto * lo = b.get<QDoubleSpinBox> ("nbmMap65Lo");
    // di serie il centro tiene dentro (entro 40 kHz) le frequenze Q65 di models/FrequencyList.cpp
    struct {char const * band; double center; QList<double> q65;} const rows[] {
      {"6m", 50.190, {50.211}}, {"2m", 144.125, {144.116}}, {"1.25m", 222.080, {222.065}}, {"70cm", 432.080, {432.065}},
      {"33cm", 902.080, {902.065}}, {"23cm", 1296.090, {1296.065}}, {"13cm", 2304.090, {2304.065}}, {"9cm", 3400.090, {3400.065}},
      {"6cm", 5760.160, {5760.200}}, {"3cm", 10368.160, {10368.200}}, {"1.25cm", 24048.160, {24048.200}}};
    for (auto const& x : rows)
      {
        b.choose ("nbmMap65Band", x.band);
        QCOMPARE (center->value (), x.center);
        for (double f : x.q65) QVERIFY2 (qAbs (f - center->value ()) < 0.0401, x.band);
      }
    b.choose ("nbmMap65Band", "2m");
    center->setValue (144.150);
    b.choose ("nbmMap65Band", "23cm");
    lo->setValue (1268);
    b.choose ("nbmMap65Band", "2m");
    QCOMPARE (center->value (), 144.150);
    QCOMPARE (lo->value (), 0.0);
    b.choose ("nbmMap65Band", "23cm");
    QCOMPARE (center->value (), 1296.090);
    QCOMPARE (lo->value (), 1268.0);
    QCOMPARE (b.settings.value ("NBM/Map65/2m/CenterMHz").toDouble (), 144.150);
    QCOMPARE (b.settings.value ("NBM/Map65/23cm/LoMHz").toDouble (), 1268.0);
    QTRY_COMPARE (b.sdr ("IqOutCenterMHz").toDouble (), 1296.090);
    QCOMPARE (b.applied->count (), 0);       // l'I/Q e' spento: niente da riaprire
  }

  void opensThePrograms ()
  {
    Bench b;
    b.testMode = true;
    b.open ();
    auto const port = [&b] (char const * name) {return QString::number (b.sdr (name).toInt ());};
    b.button ("Open MAP65")->click ();
    QCOMPARE (b.launched, (QStringList {"map65" + exe + " --nbmodes-iq=" + port ("IqOutPort2") + " --nbmodes-source=SDRplay RSP --test-mode"}));
    QVERIFY (b.get<QCheckBox> ("nbmMap65Send")->isChecked ());
    QVERIFY (b.sdr ("IqOut").toBool ());
    QCOMPARE (b.config ("backend").toString (), QString {"sdrplay"});
    QCOMPARE (b.config ("rate").toInt (), 192000);
    QCOMPARE (b.applied->count (), 1);
    QCOMPARE (b.applied->at (0).at (0).toBool (), false);
    QVERIFY (!b.button ("Open MAP65")->isEnabled ());   // sta partendo: niente doppio clic
    QVERIFY (b.get<QLabel> ("nbmMap65Map65State")->text ().contains ("Opening"));

    b.testMode = false;
    b.open ();
    b.launched.clear ();
    b.button ("Open QMAP")->click ();
    QCOMPARE (b.launched, (QStringList {"qmap" + exe + " --nbmodes-iq=" + port ("IqOutPort") + " --nbmodes-source=SDRplay RSP"}));

    b.launchOk = false;
    b.open ();
    b.button ("Open MAP65")->click ();
    QVERIFY (b.get<QLabel> ("nbmMap65Map65State")->text ().contains ("did not start"));
  }

  void neverASecondCopy ()
  {
    Bench b;
    QUdpSocket map65;                        // come apre la porta MAP65 (map65/soundin.cpp)
    QVERIFY (listenOn (map65, b.sdr ("IqOutPort2").toInt ()));
    b.open ();
    auto * state = b.get<QLabel> ("nbmMap65Map65State");
    QVERIFY (state->text ().contains ("Already open"));
    QVERIFY (b.get<QLabel> ("nbmMap65QmapState")->text ().contains ("Ready"));
    b.button ("Open MAP65")->click ();
    QVERIFY (b.launched.isEmpty ());
    QVERIFY (b.sdr ("IqOut").toBool ());     // ma l'I/Q parte
    map65.close ();
    QTRY_VERIFY_WITH_TIMEOUT (state->text ().contains ("Ready"), 4000);

    // aperto da qui: «Opening…», poi «It is open» quando ha preso la porta
    QUdpSocket qmap;
    b.q65 = false;
    b.button ("Open QMAP")->click ();
    QVERIFY (listenOn (qmap, b.sdr ("IqOutPort").toInt ()));
    auto * q = b.get<QLabel> ("nbmMap65QmapState");
    QTRY_VERIFY_WITH_TIMEOUT (q->text ().contains ("It is open.") && q->text ().contains ("only with NBMODES in Q65"), 4000);
    QVERIFY (b.button ("Open QMAP")->isEnabled ());
  }

  // voce 820: MSKMAP si apre come gli altri due, e il ricevitore va dove si usa l'MSK144. Se un altro e' aperto resta dov'e'
  void opensMskmap ()
  {
    Bench b;
    b.open ();
    auto * center = b.get<QDoubleSpinBox> ("nbmMap65Center");
    center->setValue (144.130);
    b.button ("Open MSKMAP")->click ();
    QCOMPARE (b.launched, (QStringList {QStringLiteral ("mskmap%1 --nbmodes-iq=%2 --nbmodes-source=SDRplay RSP --nbmodes-qsy=nome").arg (exe).arg (b.sdr ("IqOutPort3").toInt ())}));
    QCOMPARE (center->value (), 144.350);
    QCOMPARE (b.config ("iqOutCenterHz").toDouble (), 144350000.0);
    QCOMPARE (b.config ("iqOutPort3").toInt (), b.sdr ("IqOutPort3").toInt ());
    center->setValue (144.340);                // il suo centro si ricorda a parte

    QUdpSocket mskmap;
    QVERIFY (listenOn (mskmap, b.sdr ("IqOutPort3").toInt ()));
    QVERIFY (Map65Window::programListening (b.settings, Bench::owner));
    QTRY_VERIFY_WITH_TIMEOUT (b.get<QLabel> ("nbmMap65MskmapState")->text ().contains ("It is open"), 4000);
    b.button ("Open QMAP")->click ();
    QCOMPARE (center->value (), 144.340);
    mskmap.close ();
    b.button ("Open MAP65")->click ();        // QMAP sta ancora aprendosi: non gli si toglie la banda
    QCOMPARE (center->value (), 144.340);
    b.open ();
    center = b.get<QDoubleSpinBox> ("nbmMap65Center");
    b.button ("Open MAP65")->click ();
    QCOMPARE (center->value (), 144.130);
    QTRY_COMPARE (b.sdr ("IqOutCenterMHz").toDouble (), 144.130);
    b.open ();
    b.button ("Open MSKMAP")->click ();
    QCOMPARE (b.get<QDoubleSpinBox> ("nbmMap65Center")->value (), 144.340);
  }

  // voce 851, IC8TEM: MSKMAP parte «Sempre 2 metri»; chi sceglie un'altra banda prima di premere trova quella
  void mskmapStartsOnTwoMetres ()
  {
    for (bool const byHand : {false, true})
      {
        Bench b;
        b.open ();
        auto * band = b.get<QComboBox> ("nbmMap65Band");
        band->setCurrentIndex (0);
        QCOMPARE (b.get<QDoubleSpinBox> ("nbmMap65Center")->value (), 50.190);
        if (byHand) Q_EMIT band->activated (0);
        b.button ("Open MSKMAP")->click ();
        QCOMPARE (b.get<QDoubleSpinBox> ("nbmMap65Center")->value (), byHand ? 50.270 : 144.350);
      }
  }

  void qmapNotIncluded ()
  {
    Bench b {{}, false};
    b.open ();
    QVERIFY (!b.button ("Open QMAP")->isEnabled ());
    QVERIFY (b.shows ("Not found in the NBMODES folder"));
  }

  void anotherComputer ()
  {
    Bench b {{{"NBM/Sdr/IqOut", true}, {"NBM/Sdr/Backend", "sdrplay"}}};
    b.open ();
    b.get<QComboBox> ("nbmMap65Computer")->setCurrentIndex (1);
    QVERIFY (!b.button ("Open MAP65")->isEnabled ());
    QVERIFY (!b.button ("Open QMAP")->isEnabled ());
    QVERIFY (b.get<QLabel> ("nbmMap65QmapState")->text ().contains (QString::number (b.sdr ("IqOutPort").toInt ())));
    QVERIFY (b.get<QLabel> ("nbmMap65Map65State")->text ().contains (QString::number (b.sdr ("IqOutPort2").toInt ())));
    auto * host = b.get<QLineEdit> ("nbmMap65Host");
    auto const write = [host] (char const * t) {host->setText (t); Q_EMIT host->editingFinished ();};
    // un nome o un indirizzo a meta' non si salva
    for (auto const * bad : {"", "shack", "192.168.1", "300.1.1.1"})
      {
        write (bad);
        QVERIFY2 (b.status ().contains ("Write the IP address"), bad);
      }
    QTest::qWait (700);
    QVERIFY (!b.settings.contains ("NBM/Sdr/IqOutHost"));
    write ("192.168.1.20");
    QTRY_COMPARE (b.sdr ("IqOutHost").toString (), QString {"192.168.1.20"});
    b.get<QComboBox> ("nbmMap65Computer")->setCurrentIndex (0);
    QTRY_COMPARE (b.sdr ("IqOutHost").toString (), QString {"127.0.0.1"});
    QVERIFY (b.button ("Open MAP65")->isEnabled ());

    // un altro computer non si sa se ascolta: si manda sempre
    QCOMPARE (b.config ("iqOut", false).toBool (), false);
    write ("203.0.113.20");
    b.get<QComboBox> ("nbmMap65Computer")->setCurrentIndex (1);
    write ("203.0.113.20");
    QTRY_COMPARE (b.config ("iqOut", false).toBool (), true);
    QCOMPARE (b.config ("iqOutHost").toString (), QString {"203.0.113.20"});

    for (auto const * here : {"", "localhost", "LocalHost ", "127.0.0.1", "127.0.1.1"}) QVERIFY2 (Map65Window::thisComputer (here), here);
    for (auto const * there : {"203.0.113.20", "shack"}) QVERIFY2 (!Map65Window::thisComputer (there), there);
    // l'indirizzo di rete di questo stesso PC: MAP65 e QMAP aperti da qui ascoltano solo su 127.0.0.1
    for (auto const& a : QNetworkInterface::allAddresses ())
      {
        if (a.isLoopback () || a.protocol () != QAbstractSocket::IPv4Protocol) continue;
        QVERIFY2 (Map65Window::thisComputer (a.toString ()), qPrintable (a.toString ()));
        write (qPrintable (a.toString ()));
        QTRY_COMPARE (b.get<QComboBox> ("nbmMap65Computer")->currentIndex (), 0);
        QCOMPARE (b.config ("iqOutHost").toString (), QString {"127.0.0.1"});
        QCOMPARE (b.config ("iqOut", false).toBool (), false);
        break;
      }
  }

  // una porta sola per tutti e due (scritta a mano nella 1.12): i pacchetti arriverebbero a uno solo
  void portsNeverTheSame ()
  {
    int const port = freePort ();
    Bench b {{{"NBM/Sdr/IqOutPort", port}, {"NBM/Sdr/IqOutPort2", port}}};
    QCOMPARE (b.config ("iqOutPort").toInt (), port);
    QCOMPARE (b.config ("iqOutPort2").toInt (), port < 65535 ? port + 1 : port - 1);
    b.open ();
    b.button ("Open MAP65")->click ();
    b.button ("Open QMAP")->click ();
    // e la terza, scritta uguale a una delle altre due, si sposta
    b.settings.setValue ("NBM/Sdr/IqOutPort3", port);
    QVERIFY (b.config ("iqOutPort3").toInt () != port && b.config ("iqOutPort3").toInt () != b.config ("iqOutPort2").toInt ());
    QCOMPARE (b.launched, (QStringList {QStringLiteral ("map65%1 --nbmodes-iq=%2 --nbmodes-source=SDRplay RSP").arg (exe).arg (b.config ("iqOutPort2").toInt ()),
                                        QStringLiteral ("qmap%1 --nbmodes-iq=%2 --nbmodes-source=SDRplay RSP").arg (exe).arg (port)}));
  }

  // il ricevitore si apre solo se MAP65 o QMAP e' aperto su questo PC
  void theReceiverRestsWithoutPrograms ()
  {
    Bench b;
    b.open ();
    b.get<QCheckBox> ("nbmMap65Send")->setChecked (true);
    QTRY_VERIFY (b.sdr ("IqOut").toBool ());
    QVERIFY (b.status ().contains ("opens together with MAP65 or QMAP"));
    QVERIFY (!Map65Window::programListening (b.settings, Bench::owner));
    QCOMPARE (b.config ("iqOut", false).toBool (), false);
    QVERIFY (!b.config ("backend", false).isValid ());                  // la ricezione di NBMODES ha il suo
    for (auto const * port : {"IqOutPort", "IqOutPort2"})
      {
        QUdpSocket program;
        QVERIFY (listenOn (program, b.sdr (port).toInt ()));
        QVERIFY (Map65Window::programListening (b.settings, Bench::owner));
#if defined (Q_OS_WIN)
        QVERIFY (!Map65Window::programListening (b.settings));          // voce 640: la porta e' di questa prova, non di MAP65 o QMAP
#endif
        QTRY_VERIFY_WITH_TIMEOUT (b.status ().contains ("Waiting for the samples"), 4000);
      }
    QCOMPARE (b.config ("iqOut").toBool (), true);
  }

  // voce 640: chi si cerca su ogni porta. MAP65 aperto a mano per Linrad sta sulla 50004, quella di QMAP: li' non conta, se non
  // per chi ha acceso l'uscita nella 1.12 e i programmi li apre a mano
  void onlyMap65AndQmapOpenTheReceiver ()
  {
    Bench b {{{"NBM/Sdr/IqOut", true}, {"NBM/Map65/Backend", "sdrplay"}, {"NBM/Sdr/IqOutPort", 50004}, {"NBM/Sdr/IqOutPort2", 50005}, {"NBM/Sdr/IqOutPort3", 50006}}};
    auto const opens = [&b] (int busyPort, QString const& program) {
        return Map65Window::programListening (b.settings, [&] (int port, QStringList const& programs) {return port == busyPort && programs.contains (program);});
      };
    QVERIFY (opens (50004, "qmap") && opens (50005, "map65"));
    QVERIFY (!opens (50004, "map65") && !opens (50005, "qmap"));
    QVERIFY (!opens (50004, "chrome") && !opens (50005, "chrome"));
    b.settings.remove ("NBM/Map65/Backend");
    for (int port : {50004, 50005})
      {
        QVERIFY (opens (port, "qmap") && opens (port, "map65"));
        QVERIFY (!opens (port, "chrome"));
      }
  }

  // voce 639: MAP65 aperto a mano su un'altra porta, o con la scheda audio. Un secondo gli rovinerebbe le decodifiche
  void aMap65OpenedByHand ()
  {
    Bench b;
    b.otherMap65 = true;
    b.open ();
    auto * state = b.get<QLabel> ("nbmMap65Map65State");
    QVERIFY (state->text ().contains ("Ready"));
    b.button ("Open MAP65")->click ();
    QVERIFY (b.launched.isEmpty ());
    QVERIFY (state->text ().contains ("already open, but not from here"));
    QVERIFY (!b.get<QCheckBox> ("nbmMap65Send")->isChecked ());
    b.button ("Open QMAP")->click ();        // QMAP ha il suo blocco e la sua porta
    QCOMPARE (b.launched.size (), 1);
    b.otherMap65 = false;                    // chiuso
    QTRY_VERIFY_WITH_TIMEOUT (state->text ().contains ("Ready"), 4000);
    b.button ("Open MAP65")->click ();
    QCOMPARE (b.launched.size (), 2);
  }

  // uscita gia' accesa nella 1.12: senza passare dalla finestra tutto resta come prima
  void theOldOutputGoesOn ()
  {
    Bench b {{{"NBM/Sdr/IqOut", true}, {"NBM/Sdr/Backend", "rtl_tcp"}, {"NBM/Sdr/Device", "10.0.0.2:1234"}, {"NBM/Sdr/Rate", 240000},
              {"NBM/Sdr/LoOffsetHz", 116e6}, {"NBM/Sdr/IqOutCenterMHz", 144.12}}};
    for (auto const * k : {"backend", "device", "rate", "centerHz", "iqOutLoHz", "ppm"}) QVERIFY2 (!b.config (k).isValid (), k);
    QCOMPARE (b.config ("iqOut").toBool (), true);
    QCOMPARE (b.config ("iqOutCenterHz").toDouble (), 144.12e6);
    b.open ();                               // e la finestra mostra quello in uso
    QCOMPARE (b.get<QComboBox> ("nbmMap65Receiver")->currentData ().toString (), QString {"rtl_tcp"});
    QCOMPARE (b.get<QDoubleSpinBox> ("nbmMap65Lo")->value (), 116.0);
    b.get<QCheckBox> ("nbmMap65Hold")->setChecked (true);
    QTRY_COMPARE (b.config ("backend").toString (), QString {"rtl_tcp"});
    QCOMPARE (b.config ("device").toString (), QString {"10.0.0.2:1234"});
    QCOMPARE (b.config ("rate").toInt (), 240000);
    QCOMPARE (b.config ("iqOutLoHz").toDouble (), 116e6);
    for (auto const * k : {"ppm", "loOffsetHz"}) QVERIFY2 (!b.config (k).isValid (), k);   // stesso ricevitore: stesso quarzo e oscillatore
    b.choose ("nbmMap65Receiver", "sdrplay");
    QTRY_COMPARE (b.config ("backend").toString (), QString {"sdrplay"});
    QCOMPARE (b.config ("ppm"), QVariant (0.0));
    // voce 636: anche il secondo canale e la banda larga ascoltano questo ricevitore, col suo oscillatore e non con l'altro
    QCOMPARE (b.config ("loOffsetHz").toDouble (), 116e6);
    b.get<QDoubleSpinBox> ("nbmMap65Lo")->setValue (0);
    QTRY_COMPARE (b.config ("iqOutLoHz").toDouble (), 0.0);
    QCOMPARE (b.config ("loOffsetHz"), QVariant (0.0));
    QVERIFY (!b.config ("loOffsetHz", false).isValid ());               // MAP65 e QMAP chiusi: la ricezione ha di nuovo il suo
  }

  // voce 632: il ricevitore si ferma con MAP65 aperto (DLL ExtIO in errore, cavo dell'SDRplay staccato). La finestra dice perche',
  // e «Open MAP65» lo riapre anche se MAP65 e' gia' aperto
  void aFallenReceiverOpensAgain ()
  {
    Bench b {{{"NBM/Sdr/IqOut", true}, {"NBM/Map65/Backend", "extio"}, {"NBM/Map65/Rate", 192000}, {"NBM/Sdr/IqOutHost", "127.0.0.1"}}};
    QUdpSocket map65;
    QVERIFY (listenOn (map65, b.sdr ("IqOutPort2").toInt ()));
    b.open ();
    auto const status = [&b] (int state) {b.w->setIqOutStatus (state, "ExtIO", 192000, 144.155e6, 144.125e6, -72, state == Sdr::IqOutSending ? 552 : 0);};
    auto * open = b.button ("Open MAP65");
    status (Sdr::IqOutSending);
    open->click ();
    QCOMPARE (b.applied->count (), 0);       // riceve: premere di nuovo non tocca niente
    b.w->setSdrWarning ("the ExtIO DLL stopped working (error 0xc0000005): reopen the SDR source to try again");
    QVERIFY (b.status ().contains ("Running"));
    status (Sdr::IqOutNoSamples);
    QVERIFY (b.status ().contains ("stopped working (error 0xc0000005)") && b.status ().contains ("press «Open MAP65»"));
    open->click ();
    QVERIFY (b.launched.isEmpty ());
    QCOMPARE (b.applied->count (), 1);
    QCOMPARE (b.applied->at (0).at (0).toBool (), true);
    status (Sdr::IqOutSending);
    QVERIFY (b.status ().contains ("Running"));
    status (Sdr::IqOutNoSamples);            // l'avviso di prima non vale piu'
    QVERIFY (b.status ().contains ("Waiting for the samples"));
  }

  // voce 634, regola del progetto: mentre si trasmette il ricevitore non si apre e non si chiude, ne' da solo ne' dalla finestra
  void neverWhileTransmitting ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow_nbmlayout.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const all = QString::fromUtf8 (f.readAll ());
    auto const body = [&all] (QString const& name) {
        auto const from = all.indexOf (name);
        return from < 0 ? QString {} : all.mid (from, all.indexOf ("\n}", from) - from);
      };
    auto const may = body ("bool MainWindow::nbmIqOutMayChange () const");
    for (auto const * busy : {"m_transmitting", "m_tune", "g_iptt"}) QVERIFY2 (may.contains (busy), busy);
    for (auto const * name : {"void MainWindow::nbmIqOutWatch ()", "void MainWindow::nbmIqOutApply ()"})
      {
        auto const b = body (name);
        int const rule = b.indexOf ("!nbmIqOutMayChange ()"), change = b.indexOf ("nbmApplySdrConfig (");
        QVERIFY2 (rule > 0 && change > rule, name);
      }
    auto const window = body ("void MainWindow::nbmShowMap65Window ()");
    QVERIFY (window.contains ("nbmIqOutApply ()") && !window.contains ("nbmApplySdrConfig ("));
    // voce 669: anche la pagina CPU LOAD e l'OK delle Impostazioni, che si possono premere in TX
    auto const piece = [] (char const * file, QString const& first, QString const& last) {
        QFile s {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + QLatin1String {file}};
        if (!s.open (QIODevice::ReadOnly | QIODevice::Text)) return QString {};
        auto const text = QString::fromUtf8 (s.readAll ());
        int const from = text.indexOf (first);
        return from < 0 ? QString {} : text.mid (from, text.indexOf (last, from) - from);
      };
    for (auto const& p : {piece ("mainwindow_cpuload.cpp", "key (\"iq_out\"", "\n"),
                          piece ("mainwindow.cpp", "revisione voce 13): dopo l'OK la sorgente SDR rilegge", "nbmExpRefresh (true)")})
      QVERIFY2 (p.contains ("nbmIqOutApply ()") && !p.contains ("nbmApplySdrConfig ("), qPrintable (p.left (200)));
  }

  void savesByItself ()
  {
    Bench b {{{"NBM/Sdr/IqOut", true}, {"NBM/Sdr/Backend", "sdrplay"}, {"NBM/Sdr/LoOffsetHz", 0.0}, {"NBM/Sdr/CenterHz", 144.125e6}}};
    b.open ();
    auto * center = b.get<QDoubleSpinBox> ("nbmMap65Center");
    for (double f : {144.130, 144.135, 144.140}) center->setValue (f);
    QCOMPARE (b.applied->count (), 0);
    QTRY_COMPARE (b.applied->count (), 1);   // tre scatti, un salvataggio solo
    QCOMPARE (b.config ("iqOutCenterHz").toDouble (), 144.140e6);
    QCOMPARE (b.config ("centerHz").toDouble (), 144.140e6);
    b.get<QCheckBox> ("nbmMap65Hold")->setChecked (true);
    QTRY_COMPARE (b.applied->count (), 2);
    QVERIFY (b.sdr ("IqOutHold").toBool ());
    QCOMPARE (b.applied->at (1).at (0).toBool (), false);
    // dopo un errore del ricevitore ogni modifica lo riapre
    b.w->setSdrError ("SDR source \"sdrplay\": no device");
    b.get<QCheckBox> ("nbmMap65Hold")->setChecked (false);
    QTRY_COMPARE (b.applied->count (), 3);
    QCOMPARE (b.applied->at (2).at (0).toBool (), true);
    QVERIFY (!b.status ().contains ("no device"));
  }

  void deviceOfEachReceiver ()
  {
    Bench b {{{"NBM/Sdr/IqOut", true}, {"NBM/Sdr/Backend", "extio"}, {"NBM/Sdr/Device", "C:/x/ExtIO_a.dll"}}};
    b.open ();
    auto * device = b.get<QLineEdit> ("nbmMap65Device");
    QCOMPARE (device->text (), QString {"C:/x/ExtIO_a.dll"});
    b.choose ("nbmMap65Receiver", "spyserver");
    QCOMPARE (device->text (), QString {});
    device->setText ("10.0.0.2:5555 gain=9");
    b.get<QComboBox> ("nbmMap65Rate")->setCurrentIndex (0);
    // SpyServer legge il campionamento dall'indirizzo
    QTRY_COMPARE (b.config ("device").toString (), QString {"10.0.0.2:5555 gain=9 rate=96000"});
    b.choose ("nbmMap65Receiver", "extio");
    QCOMPARE (device->text (), QString {"C:/x/ExtIO_a.dll"});
    QTRY_COMPARE (b.config ("backend").toString (), QString {"extio"});
    QCOMPARE (b.config ("device").toString (), QString {"C:/x/ExtIO_a.dll"});
    b.choose ("nbmMap65Receiver", "spyserver");
    QCOMPARE (device->text (), QString {"10.0.0.2:5555 gain=9"});
    // la finestra della DLL si apre e si chiude mentre il ricevitore va: niente da riaprire
    b.choose ("nbmMap65Receiver", "extio");
    b.applied->clear ();
    b.get<QCheckBox> ("nbmMap65DllWindow")->setChecked (true);
    QCOMPARE (b.applied->count (), 1);
    QCOMPARE (b.applied->at (0).at (0).toBool (), false);
    QVERIFY (b.sdr ("ExtioShowGui").toBool ());
    // vale subito anche a I/Q spento, per la DLL che riceve per NBMODES
    Bench c {{{"NBM/Sdr/Enabled", true}, {"NBM/Sdr/Backend", "extio"}, {"NBM/Sdr/Device", "C:/x/ExtIO_a.dll"}}};
    c.open ();
    c.get<QCheckBox> ("nbmMap65DllWindow")->setChecked (true);
    QVERIFY (c.config ("extioShowGui").toBool ());
    QCOMPARE (c.applied->count (), 1);
    QCOMPARE (c.applied->at (0).at (0).toBool (), false);
  }

  // chi riceve in HF dall'SDR: per MAP65 un altro ricevitore, col suo transverter, e finito tutto torna com'era
  void theReceptionInHfComesBack ()
  {
    Bench b {{{"NBM/Sdr/Enabled", true}, {"NBM/Sdr/Backend", "sdrplay"}, {"NBM/Sdr/Rate", 768000}, {"NBM/Sdr/LoOffsetHz", 0.0},
              {"NBM/Sdr/CenterHz", 14.1e6}, {"NBM/Sdr/Ppm", 3.5}}};
    b.stationOffset = -116e6;
    b.open ();
    b.choose ("nbmMap65Receiver", "tci");
    QTest::qWait (700);
    QVERIFY (!b.config ("backend").isValid ());      // a I/Q spento la finestra non conta
    QCOMPARE (b.applied->count (), 0);
    auto * send = b.get<QCheckBox> ("nbmMap65Send");
    send->setChecked (true);
    QTRY_COMPARE (b.config ("backend").toString (), QString {"tci"});
    QCOMPARE (b.config ("iqOutLoHz").toDouble (), 116e6);
    QCOMPARE (b.config ("centerHz").toDouble (), 28.125e6);
    QCOMPARE (b.config ("ppm"), QVariant (0.0));
    send->setChecked (false);
    QTRY_VERIFY (!b.sdr ("IqOut").toBool ());
    QVERIFY (!b.config ("backend").isValid ());
    QCOMPARE (b.applied->count (), 2);       // anche spegnendo: il motore deve saperlo
    // acceso o spento da un'altra finestra (consumo della CPU): la casella lo dice
    b.settings.setValue ("NBM/Sdr/IqOut", true);
    b.w->setIqOutStatus (Sdr::IqOutNoSamples, "SDRplay", 192000, 28.0e6, 144.125e6, 0, 0);
    QVERIFY (send->isChecked ());
    b.settings.setValue ("NBM/Sdr/IqOut", false);
    b.w->setIqOutStatus (Sdr::IqOutOff, {}, 0, 0, 0, 0, 0);
    QVERIFY (!send->isChecked ());
  }

  void statusOfEveryState ()
  {
    Bench b {{{"NBM/Sdr/IqOut", true}, {"NBM/Sdr/Backend", "sdrplay"}}};
    QUdpSocket map65;
    QVERIFY (listenOn (map65, b.sdr ("IqOutPort2").toInt ()));
    b.open ();
    auto const has = [&b] (QStringList const& texts, char const * color) {
        auto const s = b.status ();
        for (auto const& t : texts) if (!s.contains (t)) {qWarning () << "manca" << t << "in" << s; return false;}
        return s.contains (color);
      };
    auto const * const ok = "#139650", * const wait = "#d98e04", * const bad = "#d93025";
    QVERIFY (has ({"Waiting for the samples"}, wait));
    auto const status = [&b] (int state, double noise = 0, int packets = 0, double rate = 192000, double center = 144.155e6) {
        b.w->setIqOutStatus (state, "SDRplay RSP1", rate, center, 144.125e6, noise, packets);
      };
    status (Sdr::IqOutNoSamples);
    QVERIFY (has ({"Waiting for the samples"}, wait));
    status (Sdr::IqOutSending);
    QVERIFY (has ({"Running", "SDRplay RSP1", "192 kS/s", "144.125 MHz"}, ok));
    QVERIFY (!b.status ().contains ("dB") && !b.status ().contains ("packets"));   // non ancora misurati
    status (Sdr::IqOutSending, -72.4, 552);
    QVERIFY (has ({"noise -72 dB", "552 packets/s"}, ok));
    status (Sdr::IqOutSending, -95, 552);
    QVERIFY (has ({"Noise too low", "raise the gain", "SDR receive source"}, wait));
    status (Sdr::IqOutSending, -20, 552);
    QVERIFY (has ({"Noise too high", "lower the gain"}, wait));
    status (Sdr::IqOutRateTooLow, 0, 0, 48000);
    QVERIFY (has ({"48 kS/s", "at least 96 kS/s"}, bad));
    status (Sdr::IqOutOutOfBand, 0, 0, 192000, 14.1e6);
    QVERIFY (has ({"the receiver is on 14.100 MHz", "does not reach 144.125 MHz", "main reception"}, bad));
    status (Sdr::IqOutBadAddress);
    QVERIFY (has ({"address of the other computer"}, bad));
    b.w->setSdrError ("SDR source \"sdrplay\": <no> device");
    QVERIFY (has ({"&lt;no&gt; device"}, bad));
    status (Sdr::IqOutOff);                  // il motore si ferma e poi arriva l'errore, o il contrario
    QVERIFY (has ({"&lt;no&gt; device"}, bad));
    status (Sdr::IqOutNoSamples);
    QVERIFY (has ({"Waiting for the samples"}, wait));
    b.tx = true;                             // aperto mentre si trasmette: si aspetta la fine
    QVERIFY (has ({"Waiting for the samples"}, wait));
    status (Sdr::IqOutOff);
    QVERIFY (has ({"NBMODES is transmitting", "opens as soon as it ends"}, wait));
    status (Sdr::IqOutSending);
    QVERIFY (has ({"Running"}, ok));
    b.tx = false;

    // TCI e IC-7610: il centro e' quello della radio, si dice dove metterla (qui col transverter a 116 MHz)
    b.choose ("nbmMap65Receiver", "tci");
    b.get<QDoubleSpinBox> ("nbmMap65Lo")->setValue (116);
    status (Sdr::IqOutOutOfBand, 0, 0, 192000, 144.300e6);
    QVERIFY (has ({"the radio is on 28.300 MHz", "Tune it to 28.125 MHz", "at most 50 kHz"}, bad));
    status (Sdr::IqOutSending, -140, 552);   // col TCI il livello e' quello della radio: niente avviso
    QVERIFY (has ({"noise -140 dB"}, ok));
    b.radio = false;                         // il centro lo dice il server TCI, il CAT non c'entra
    status (Sdr::IqOutSending, -72, 552);
    QVERIFY (has ({"Running"}, ok));
    // IC-7610 col CAT che non risponde: dove sta la radio non si sa e non si manda niente
    b.choose ("nbmMap65Receiver", icom);
    status (Sdr::IqOutOff);
    QVERIFY (has ({"The radio does not answer (CAT)", "sends nothing"}, bad));
    b.radio = b.byHand = true;               // radio «None»: la frequenza la mette l'operatore
    status (Sdr::IqOutSending, -72, 552, 1920000);
    QVERIFY (has ({"Running", "The radio is not connected (CAT)"}, wait));
    status (Sdr::IqOutOutOfBand, 0, 0, 1920000, 160.1e6);
    QVERIFY (has ({"Out of band", "The radio is not connected (CAT)"}, bad));
    b.byHand = false;
    status (Sdr::IqOutSending, -72, 552, 1920000);
    QVERIFY (has ({"Running"}, ok) && !b.status ().contains ("CAT"));

    b.get<QCheckBox> ("nbmMap65Send")->setChecked (false);
    QVERIFY (b.status ().contains ("Off: it starts"));
  }

  // finche' la radio non dice dov'e' l'I/Q dell'IC-7610 aspetta: MAP65 segnala a PSK Reporter da solo, e di serie. Gli altri
  // ricevitori la loro frequenza la sanno da soli
  void onlyTheIcomWaitsForTheRadio ()
  {
    QTemporaryDir t;
    QSettings s {t.filePath ("a.ini"), QSettings::IniFormat};
    auto const waits = [&s] (bool listening, bool radioKnown) {
        auto const c = Map65Window::sdrConfig (s, listening, radioKnown);
        return c.contains ("iqOutWait") && c.value ("iqOutWait").toBool ();
      };
    s.setValue ("NBM/Sdr/IqOut", true);
    s.setValue ("NBM/Sdr/Backend", "ic7610");    // uscita accesa nella 1.12: il ricevitore e' quello normale
    QVERIFY (waits (true, false) && !waits (true, true));
    for (auto const * other : {"sdrplay", "extio", "tci", "rtl_tcp", "spyserver", "soundiq"})
      {
        s.setValue ("NBM/Map65/Backend", other);
        QVERIFY2 (!waits (true, false), other);
      }
    s.setValue ("NBM/Sdr/Backend", "sdrplay");
    for (auto const * k : {"ic7610auto", "ic7610"})
      {
        s.setValue ("NBM/Map65/Backend", k);
        QVERIFY (waits (true, false) && !waits (true, true));
      }
    QVERIFY (!waits (false, false));             // ne' MAP65 ne' QMAP aperti: non c'e' niente da mandare
    s.setValue ("NBM/Sdr/IqOutHost", "192.168.1.20");
    QVERIFY (waits (false, false));              // su un altro PC non si sa se ascoltano: si manda sempre, ma non alla cieca
    s.setValue ("NBM/Sdr/IqOut", false);
    QVERIFY (!waits (true, false));
  }

  void whatTheReceiverNeeds ()
  {
    using namespace nbm::iqneeds;
    QTemporaryDir t;
    Places p;
    p.appDir = t.filePath ("nbmodes");
    p.systemDir = t.filePath ("system32");
    p.programFiles = QStringList {t.filePath ("pf")};
    p.sdrplay = QStringList {t.filePath ("api/x64/sdrplay_api.dll"), t.filePath ("api/x86/sdrplay_api.dll")};
    auto const need = [&p] (char const * backend, QString const& device = {}, double ifHz = 28.125e6, double half = 50e3) {
        return check (backend, device, ifHz, half, p);
      };
    auto const is = [] (Need const& n, Level level, char const * text) {
        bool const good = n.level == level && n.text.contains (text);
        if (!good) qWarning () << int (n.level) << n.text;
        return good;
      };
    bool const app64 = QT_POINTER_SIZE == 8;
    quint16 const mine = app64 ? 0x8664 : 0x014c, other = app64 ? 0x014c : 0x8664;

    QVERIFY (is (need ("sdrplay"), Level::Missing, "install the SDRplay API 3.x"));
    QVERIFY (is (need ("tci"), Level::Info, "within 50 kHz of 28.125 MHz"));
    QVERIFY (is (need ("rtl_tcp"), Level::Info, "Start rtl_tcp first"));
    QVERIFY (is (need ("spyserver"), Level::Info, "Start SpyServer first"));
    QVERIFY (is (need ("soundiq"), Level::Missing, "name of the sound card"));
    QVERIFY (is (need ("soundiq", "FUNcube"), Level::Info, "tune it to 28.125 MHz"));
    QVERIFY (is (need ("file"), Level::Info, "recording"));
    QVERIFY (is (need ("sdrangel"), Level::Missing, "too narrow"));
    QVERIFY (is (need ("extio"), Level::Missing, "Choose the ExtIO DLL"));
    QVERIFY (is (need ("extio", t.filePath ("manca.dll")), Level::Missing, "does not exist"));
    QVERIFY (is (need ("ic7610", {}, 144.125e6), Level::Missing, "write the transverter oscillator"));
#if defined (Q_OS_WIN)
    writeFile (p.sdrplay[0], dll (other));   // solo quella dell'altra larghezza: non serve
    QVERIFY (is (need ("sdrplay"), Level::Missing, "not found"));
    writeFile (p.sdrplay[1], dll (mine));
    QVERIFY (is (need ("sdrplay"), Level::Ok, "found"));

    QString const io = t.filePath ("ExtIO_x.dll");
    writeFile (io, dll (mine));
    QVERIFY (is (need ("extio", io), Level::Ok, "opens it directly"));
    QVERIFY (is (need ("extio", '"' + io + '"'), Level::Ok, "opens it directly"));   // «Copia come percorso»
    // voce 813: col programma ponte della stessa larghezza la DLL gira a parte
    QString const own = QString {"/extio%1/nbm-extio%1.exe"}.arg (app64 ? 64 : 32);
    writeFile (p.appDir + own);
    QVERIFY (is (need ("extio", io), Level::Ok, app64 ? "nbm-extio64.exe" : "nbm-extio32.exe"));
    writeFile (io, dll (other));
    if (app64)
      {
        QVERIFY (is (need ("extio", io), Level::Missing, "nbm-extio32.exe program of NBMODES, which is missing"));
        writeFile (p.appDir + "/extio32/nbm-extio32.exe");
        QVERIFY (is (need ("extio", io), Level::Ok, "nbm-extio32.exe"));
      }
    else
      QVERIFY (is (need ("extio", io), Level::Missing, "needs the 64-bit NBMODES"));
    writeFile (io, "testo");
    QVERIFY (is (need ("extio", io), Level::Missing, "not a DLL"));

    QVERIFY (is (need ("ic7610"), Level::Missing, "install the Icom USB I/Q package"));
    // voce 833: con la scelta automatica basta la DLL ExtIO di Icom
    QVERIFY (is (need ("ic7610auto"), Level::Missing, "install the Icom USB I/Q package"));
    writeFile (t.filePath ("pf/HDSDR/ExtIO_IC7610.dll"), dll (0x014c));
    writeFile (p.appDir + "/extio32/nbm-extio32.exe");
    QVERIFY (is (need ("ic7610auto"), Level::Ok, "32-bit DLL"));
    QVERIFY (is (need ("ic7610"), Level::Missing, "FTD3XX.dll not found"));
    QVERIFY (is (need ("ic7610", t.filePath ("pf/HDSDR/ExtIO_IC7610.dll")), Level::Ok, "32-bit DLL"));   // la foto di IK0XBX
    writeFile (t.filePath ("pf/Icom/IC-7610/FTD3XX.dll"), dll (mine));
    QVERIFY (is (need ("ic7610", {}, 28.125e6, 914e3), Level::Ok, "Main of the radio within 914 kHz of 28.125 MHz"));
#endif
  }
};

QTEST_MAIN (TestNbmMap65Window)
#include "test_nbm_map65_window.moc"
