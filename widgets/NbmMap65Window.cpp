// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 565: finestra MAP65 e QMAP, vedi NbmMap65Window.hpp
#include "NbmMap65Window.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QNetworkInterface>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QScopedValueRollback>
#include <QSettings>
#include <QTimer>
#include <QUdpSocket>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>
#include <vector>
#include "Audio/NbmIqNeeds.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "widgets/NbmPopupOnlyCombo.hpp"
#include "widgets/nbm_sdr_status.hpp"
#if defined (Q_OS_WIN)
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#endif

namespace nbm
{
  namespace
  {
    using iqneeds::mhz;

    // MHz. Il centro contiene entro 40 kHz le frequenze Q65 di models/FrequencyList.cpp, che da 5,7 GHz in su stanno a .200
    struct Band {char const * key; char const * name; double from, to, center;};
    Band const bands[] {
      {"6m", "6 m", 50, 54, 50.190}, {"2m", "2 m", 144, 148, 144.125}, {"1.25m", "1.25 m", 222, 225, 222.080},
      {"70cm", "70 cm", 420, 450, 432.080}, {"33cm", "33 cm", 902, 928, 902.080}, {"23cm", "23 cm", 1240, 1300, 1296.090},
      {"13cm", "13 cm", 2300, 2450, 2304.090}, {"9cm", "9 cm", 3300, 3500, 3400.090}, {"6cm", "6 cm", 5650, 5925, 5760.160},
      {"3cm", "3 cm", 10000, 10500, 10368.160}, {"1.25cm", "1.25 cm", 24000, 24250, 24048.160}};

    // I ricevitori che danno almeno 96 kHz, nell'ordine della tendina. device: che cosa si scrive nel suo campo; hint: esempio a
    // campo vuoto; rates: campionamenti utili dal piu' basso, uno solo = fisso
    enum class Device {None, File, Address, Card};
    struct Receiver {QString key; char const * label; Device device; char const * hint; QList<int> rates;};
    Receiver const& receiver (QString const& key)
    {
      static QList<Receiver> const list {
        {"sdrplay", QT_TRANSLATE_NOOP ("nbm::Map65Window", "SDRplay RSP"), Device::None, "", {96000, 192000, 384000, 768000, 2000000}},
        {"extio", QT_TRANSLATE_NOOP ("nbm::Map65Window", "ExtIO DLL"), Device::File, "ExtIO_….dll", {96000, 192000, 384000, 768000, 2000000}},
        {"ic7610", QT_TRANSLATE_NOOP ("nbm::Map65Window", "IC-7610 ([USB 2] port)"), Device::File,
         QT_TRANSLATE_NOOP ("nbm::Map65Window", "empty = automatic search"), {1920000}},
        {"tci", QT_TRANSLATE_NOOP ("nbm::Map65Window", "TCI (SunSDR, ExpertSDR)"), Device::Address, "localhost:40001", {96000, 192000, 384000}},
        {"rtl_tcp", QT_TRANSLATE_NOOP ("nbm::Map65Window", "RTL-SDR via network (rtl_tcp)"), Device::Address, "127.0.0.1:1234 gain=30", {240000, 960000, 2048000, 2400000}},
        {"spyserver", QT_TRANSLATE_NOOP ("nbm::Map65Window", "SpyServer (Airspy, HF+)"), Device::Address, "127.0.0.1:5555 gain=10", {96000, 192000, 384000, 768000}},
        {"soundiq", QT_TRANSLATE_NOOP ("nbm::Map65Window", "Stereo sound card (FUNcube, Softrock)"), Device::Card, "FUNcube", {96000, 192000, 384000}},
        // solo se e' gia' quello scelto, come gli altri motori (troppo stretti), che stanno sotto l'ultimo
        {"file", QT_TRANSLATE_NOOP ("nbm::Map65Window", "I/Q WAV file"), Device::File, "", {}},
        {"", "", Device::Address, "", {}}};
      for (auto const& r : list) if (r.key == key) return r;
      return list.last ();
    }

    QString labelOf (QString const& key)
    {
      auto const& r = receiver (key);
      return r.key.isEmpty () ? key : QCoreApplication::translate ("nbm::Map65Window", r.label);
    }

    QString rateText (double hz)
    {
      return hz < 1e6 ? QLocale {}.toString (hz / 1e3, 'g', 6) + QStringLiteral (" kS/s") : QLocale {}.toString (hz / 1e6, 'g', 6) + QStringLiteral (" MS/s");
    }

    // SpyServer legge il campionamento solo dall'indirizzo (rate=192000, anche 192k): qui lo sceglie la tendina
    QRegularExpression const& rateToken ()
    {
      static QRegularExpression const re {QStringLiteral ("[\\s,;&?]*\\brate=([0-9.]*)([km]?)[^\\s,;&?]*"), QRegularExpression::CaseInsensitiveOption};
      return re;
    }

    QString dotted (char const * color, QString const& html)
    {
      return QStringLiteral ("<span style=\"color:%1\">●</span>&nbsp; %2").arg (QLatin1String (color), html);
    }
    char const * const grey = "#8a93a3";

#if defined (Q_OS_WIN)
    template<typename Table, typename Get> bool inTable (Get get, int port)
    {
      ULONG size {0};
      std::vector<char> room;
      DWORD result = get (nullptr, &size, FALSE);
      while (result == ERROR_INSUFFICIENT_BUFFER)
        {
          room.resize (size += 4096);
          result = get (reinterpret_cast<Table *> (room.data ()), &size, FALSE);
        }
      if (result != NO_ERROR || room.empty ()) return false;
      auto const& table = *reinterpret_cast<Table const *> (room.data ());
      for (DWORD i = 0; i < table.dwNumEntries; ++i)
        if (::ntohs (u_short (table.table[i].dwLocalPort)) == port) return true;
      return false;
    }
#endif

    // MAP65 e QMAP aprono la loro porta appena partiti: se e' in uso sono gia' aperti. Su Windows si legge l'elenco delle porte
    // (1 ms) invece di provare ad aprirla: aprendola compare la domanda del firewall per NBMODES, col PC carico ci si ferma fino
    // a 300 ms (misurato il 22/12) e, se capita mentre MAP65 parte, e' lui a trovarla occupata
    bool portBusy (int port)
    {
#if defined (Q_OS_WIN)
      return inTable<MIB_UDPTABLE> (::GetUdpTable, port) || inTable<MIB_UDP6TABLE> (::GetUdp6Table, port);
#else
      QUdpSocket socket;
      return !socket.bind (quint16 (port), QUdpSocket::DontShareAddress);
#endif
    }

    // Porta di QMAP e porta di MAP65: mai la stessa, i pacchetti arriverebbero a uno solo dei due
    std::pair<int, int> ports (QSettings const& s)
    {
      int const qmap = s.value ("NBM/Sdr/IqOutPort", 50004).toInt (), map65 = s.value ("NBM/Sdr/IqOutPort2", 50005).toInt ();
      return {qmap, map65 != qmap ? map65 : qmap < 65535 ? qmap + 1 : qmap - 1};
    }
  }

  QVariantMap Map65Window::sdrConfig (QSettings const& s, bool listening, bool radioKnown)
  {
    auto const host = s.value ("NBM/Sdr/IqOutHost").toString ().trimmed ();
    bool const here = thisComputer (host), on = s.value ("NBM/Sdr/IqOut", false).toBool () && (listening || !here);
    double const center = s.value ("NBM/Sdr/IqOutCenterMHz", 144.125).toDouble () * 1e6;
    auto const p = ports (s);
    QVariantMap c {{"iqOut", on}, {"iqOutCenterHz", center}, {"iqOutPort", p.first}, {"iqOutPort2", p.second},
                   // MAP65 e QMAP aperti da NBMODES ascoltano solo su 127.0.0.1
                   {"iqOutHost", here ? QStringLiteral ("127.0.0.1") : host},
                   {"iqOutHold", s.value ("NBM/Sdr/IqOutHold", false).toBool ()},
                   // ExtIO: la DLL tiene il suo campionamento, ma per MAP65 e QMAP deve dare quello scelto; la sua finestra
                   // (guadagno, antenna) si apre a richiesta
                   {"extioSetRate", on}, {"extioShowGui", s.value ("NBM/Sdr/ExtioShowGui", false).toBool ()}};
    auto const backend = s.value ("NBM/Map65/Backend").toString ();
    // l'I/Q dell'IC-7610 e' centrato dov'e' la radio, e lo dice solo il CAT. Finche' non risponde non si manda niente: MAP65
    // segnala da solo a PSK Reporter, di serie, e gli spot uscirebbero sulla frequenza sbagliata (regola della voce 579)
    c["iqOutWait"] = on && !radioKnown
      && (backend.isEmpty () ? s.value ("NBM/Sdr/Backend").toString () : backend) == QLatin1String ("ic7610");
    if (!on || backend.isEmpty ()) return c;             // vuoto: uscita accesa nella 1.12, col ricevitore di NBM/Sdr/*
    double const lo = s.value ("NBM/Map65/LoMHz").toDouble () * 1e6;
    int const rate = s.value ("NBM/Map65/Rate", 192000).toInt ();
    auto device = s.value ("NBM/Map65/Device/" + backend).toString ();
    if (backend == QLatin1String ("spyserver")) device = (device.remove (rateToken ()) + QStringLiteral (" rate=%1").arg (rate)).trimmed ();
    c["backend"] = backend;
    c["device"] = device;
    c["rate"] = rate;
    c["iqOutLoHz"] = lo;
    c["centerHz"] = double (qRound64 (center - lo));
    // correzione del quarzo e oscillatore di «Sorgente SDR in ricezione» sono dell'altro ricevitore. Voce 636: col suo oscillatore
    // il secondo canale e la banda larga ascoltavano questo sulla frequenza sbagliata
    if (backend != s.value ("NBM/Sdr/Backend").toString ())
      {
        c["ppm"] = 0.0;
        c["loOffsetHz"] = lo;
      }
    return c;
  }

  bool Map65Window::programListening (QSettings const& settings)
  {
    auto const p = ports (settings);
    return portBusy (p.first) || portBusy (p.second);
  }

  Map65Window::Map65Window (QSettings * settings, Env env, QWidget * parent)
    : QDialog {parent}
    , settings_ {settings}
    , env_ {std::move (env)}
    , saveTimer_ {new QTimer {this}}
    , watchTimer_ {new QTimer {this}}
  {
    if (!env_.launch) env_.launch = [] (QString const& program, QStringList const& args) {return QProcess::startDetached (program, args);};
    setObjectName (QStringLiteral ("nbmMap65Window"));
    setWindowTitle (tr ("MAP65 and QMAP from the SDR"));
    setWindowFlag (Qt::WindowContextHelpButtonHint, false);
    auto * all = new QVBoxLayout {this};
    auto const box = [this, all] (QString const& title) {
        auto * b = new QGroupBox {title, this};
        all->addWidget (b);
        return new QVBoxLayout {b};
      };
    auto const row = [] (QVBoxLayout * v) {
        auto * h = new QHBoxLayout;
        v->addLayout (h);
        return h;
      };
    auto const text = [] (QString const& t, char const * name = nullptr) {
        auto * l = new QLabel {t};
        l->setObjectName (QString::fromLatin1 (name));
        return l;
      };
    auto const button = [] (QString const& t) {
        auto * b = new QPushButton {t};
        b->setAutoDefault (false);           // Invio in un campo non deve aprire un programma
        return b;
      };
    // righe che vanno a capo: lo spazio c'e' gia', cosi' la finestra non salta quando cambiano
    auto const lines = [this] (char const * name, int n) {
        auto * l = new QLabel;
        l->setObjectName (QString::fromLatin1 (name));
        l->setWordWrap (true);
        l->setOpenExternalLinks (true);
        l->setAlignment (Qt::AlignLeft | Qt::AlignTop);
        l->setMinimumHeight (n * fontMetrics ().lineSpacing () + 2);
        return l;
      };

    auto * v = box (tr ("Receiver"));
    auto * h = row (v);
    receiver_ = new QComboBox;
    receiver_->setObjectName (QStringLiteral ("nbmMap65Receiver"));
    auto const available = iqBackendNames ();
    for (auto const * k : {"sdrplay", "extio", "ic7610", "tci", "rtl_tcp", "spyserver", "soundiq"})
      if (available.contains (QLatin1String (k))) receiver_->addItem (labelOf (k), QString {k});
    rate_ = new QComboBox;
    rate_->setObjectName (QStringLiteral ("nbmMap65Rate"));
    rate_->setSizeAdjustPolicy (QComboBox::AdjustToContents);
    rate_->setToolTip (tr ("The proposed rate is enough: a higher one only uses more CPU"));
    h->addWidget (receiver_, 1);
    h->addWidget (text (tr ("Sample rate")));
    h->addWidget (rate_);
    h = row (v);
    deviceLabel_ = text ({});
    device_ = new QLineEdit;
    device_->setObjectName (QStringLiteral ("nbmMap65Device"));
    browse_ = button (tr ("Browse…"));
    dllWindow_ = new QCheckBox {tr ("DLL window")};
    dllWindow_->setObjectName (QStringLiteral ("nbmMap65DllWindow"));
    dllWindow_->setToolTip (tr ("Shows the window of the DLL, where the gain and the antenna are set"));
    h->addWidget (deviceLabel_);
    h->addWidget (device_, 1);
    h->addWidget (browse_);
    h->addWidget (dllWindow_);
    needs_ = lines ("nbmMap65Needs", 2);
    v->addWidget (needs_);

    v = box (tr ("Band"));
    h = row (v);
    band_ = new QComboBox;
    band_->setObjectName (QStringLiteral ("nbmMap65Band"));
    for (auto const& b : bands) band_->addItem (QString {b.name}, QString {b.key});
    center_ = new QDoubleSpinBox;
    center_->setObjectName (QStringLiteral ("nbmMap65Center"));
    center_->setDecimals (3);                // kHz interi: di piu' il formato Linrad non porta
    center_->setSingleStep (0.005);
    center_->setSuffix (QStringLiteral (" MHz"));
    h->addWidget (band_);
    h->addSpacing (12);
    h->addWidget (text (tr ("Centre")));
    h->addWidget (center_);
    h->addWidget (text (tr ("MAP65 and QMAP receive 43 kHz below and above"), "nbmMuted"));
    h->addStretch (1);
    h = row (v);
    lo_ = new QDoubleSpinBox;
    lo_->setObjectName (QStringLiteral ("nbmMap65Lo"));
    lo_->setRange (-6000, 50000);
    lo_->setDecimals (6);
    lo_->setSuffix (QStringLiteral (" MHz"));
    lo_->setToolTip (tr ("Frequency on the air minus frequency of the receiver: 116 for a 144 to 28 MHz transverter. 0 = no transverter"));
    if_ = text ({}, "nbmMuted");
    h->addWidget (text (tr ("Transverter oscillator (0 = none)")));
    h->addWidget (lo_);
    h->addWidget (if_);
    h->addStretch (1);
    for (auto * s : {center_, lo_}) s->setKeyboardTracking (false);   // si applica a numero finito, non a ogni cifra

    v = box (tr ("Programs"));
    auto * grid = new QGridLayout;
    v->addLayout (grid);
    programs_[0].name = "MAP65";
    programs_[1].name = "QMAP";
    for (int i = 0; i < 2; ++i)
      {
        auto& p = programs_[i];
        p.open = button (i ? tr ("Open QMAP") : tr ("Open MAP65"));
        p.state = lines (i ? "nbmMap65QmapState" : "nbmMap65Map65State", 1);
        p.state->setAlignment (Qt::AlignLeft | Qt::AlignVCenter);
        grid->addWidget (p.open, i, 0);
        grid->addWidget (p.state, i, 1);
        connect (p.open, &QPushButton::clicked, this, [this, &p] {openProgram (p);});
      }
    grid->setColumnStretch (1, 1);
    h = row (v);
    send_ = new QCheckBox {tr ("Send the I/Q")};
    send_->setObjectName (QStringLiteral ("nbmMap65Send"));
    send_->setToolTip (tr ("Sends 96 kHz of I/Q around the centre to MAP65 and QMAP while one of them is open, also with this window closed. It turns on by itself when you open them from here"));
    hold_ = new QCheckBox {tr ("Fixed level, to measure the noise of Sun and Moon")};
    hold_->setObjectName (QStringLiteral ("nbmMap65Hold"));
    hold_->setToolTip (tr ("Normally the level follows the noise, so MAP65 and QMAP always work at their best, but the noise they show never changes"));
    h->addWidget (send_);
    h->addSpacing (18);
    h->addWidget (hold_);
    h->addStretch (1);
    h = row (v);
    computer_ = new QComboBox;
    computer_->setObjectName (QStringLiteral ("nbmMap65Computer"));
    computer_->addItems ({tr ("This one"), tr ("Another one, IP address:")});
    host_ = new QLineEdit;
    host_->setObjectName (QStringLiteral ("nbmMap65Host"));
    host_->setPlaceholderText (QStringLiteral ("192.168.1.20"));
    h->addWidget (text (tr ("Computer")));
    h->addWidget (computer_);
    h->addWidget (host_);
    h->addStretch (1);
    for (auto * c : {receiver_, rate_, band_, computer_}) new PopupOnlyCombo {c};   // si applica tutto da solo: niente cambi con la rotella
    status_ = lines ("nbmMap65Status", 2);
    status_->setMinimumWidth (650);          // qui e non sulla finestra: una riga piu' lunga in un'altra lingua deve poterla allargare
    all->addWidget (status_);
    all->addStretch (1);

    connect (receiver_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {
        if (loading_) return;
        {
          QScopedValueRollback<bool> const guard {loading_, true};
          // ogni ricevitore ritrova il suo file o indirizzo
          settings_->setValue (QStringLiteral ("NBM/Map65/Device/") + backend_, device_->text ().trimmed ());
          backend_ = receiver_->currentData ().toString ();
          device_->setText (settings_->value (QStringLiteral ("NBM/Map65/Device/") + backend_).toString ());
          fillRates (0, false);
        }
        refreshNeeds ();
        changed ();
      });
    connect (band_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int i) {
        if (loading_ || i < 0) return;
        {
          QScopedValueRollback<bool> const guard {loading_, true};
          center_->setRange (bands[i].from, bands[i].to);
          center_->setValue (settings_->value (bandKey ("CenterMHz"), bands[i].center).toDouble ());
          lo_->setValue (transverterMHz (center_->value ()));
        }
        changed ();
      });
    auto const saveBand = [this] (QDoubleSpinBox * spin, char const * what) {
        connect (spin, QOverload<double>::of (&QDoubleSpinBox::valueChanged), this, [this, what] (double value) {
            if (loading_) return;
            // un oscillatore piu' alto della banda e' un errore di scrittura
            if (band_->currentIndex () >= 0 && ifHz () > 0) settings_->setValue (bandKey (what), value);
            changed ();
          });
      };
    saveBand (center_, "CenterMHz");
    saveBand (lo_, "LoMHz");
    for (auto * c : {rate_, computer_}) connect (c, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {changed ();});
    for (auto * c : {send_, hold_}) connect (c, &QCheckBox::toggled, this, [this] {changed ();});
    for (auto * e : {device_, host_}) connect (e, &QLineEdit::editingFinished, this, [this] {changed ();});
    connect (dllWindow_, &QCheckBox::toggled, this, [this] {if (!loading_) commit (false);});
    connect (browse_, &QPushButton::clicked, this, [this] {
        auto const f = QFileDialog::getOpenFileName (this, labelOf (backend_), device_->text (),
                                                     backend_ == QLatin1String ("file") ? tr ("WAV (*.wav)") : tr ("DLL (*.dll *.so *.dylib)"));
        if (f.isEmpty ()) return;
        device_->setText (QDir::toNativeSeparators (f));
        changed ();
      });
    saveTimer_->setSingleShot (true);
    saveTimer_->setInterval (500);           // un ricevitore riaperto a ogni scatto della tendina non serve
    connect (saveTimer_, &QTimer::timeout, this, [this] {commit (false);});
    watchTimer_->setInterval (2000);
    connect (watchTimer_, &QTimer::timeout, this, [this] {refreshPrograms (); refreshStatus ();});
    load ();
  }

  void Map65Window::load ()
  {
    QScopedValueRollback<bool> const guard {loading_, true};
    bool const on = settings_->value ("NBM/Sdr/IqOut", false).toBool ();

    // la prima volta si propone il ricevitore di «Sorgente SDR in ricezione»
    backend_ = settings_->value ("NBM/Map65/Backend").toString ();
    bool const used = !backend_.isEmpty ();
    if (!used) backend_ = settings_->value ("NBM/Sdr/Backend").toString ();
    auto device = settings_->value (used ? QStringLiteral ("NBM/Map65/Device/") + backend_ : QStringLiteral ("NBM/Sdr/Device")).toString ();
    int rate = settings_->value (used ? "NBM/Map65/Rate" : "NBM/Sdr/Rate", 192000).toInt ();
    // «file» senza un file e' il valore di serie, non una scelta
    if (backend_.isEmpty () || (backend_ == QLatin1String ("file") && device.isEmpty ())) backend_ = receiver_->itemData (0).toString ();
    if (receiver_->findData (backend_) < 0) receiver_->addItem (labelOf (backend_), backend_);
    receiver_->setCurrentIndex (receiver_->findData (backend_));
    if (!used && backend_ == QLatin1String ("spyserver"))
      {
        auto const m = rateToken ().match (device);
        rate = m.hasMatch () ? qRound (m.captured (1).toDouble () * (m.captured (2).isEmpty () ? 1 : m.captured (2).toLower () == "k" ? 1e3 : 1e6)) : 48000;
        device.remove (rateToken ());
      }
    device_->setText (device.trimmed ());
    dllWindow_->setChecked (settings_->value ("NBM/Sdr/ExtioShowGui", false).toBool ());
    fillRates (rate, on || used);

    double const center = settings_->value ("NBM/Sdr/IqOutCenterMHz", 144.125).toDouble ();
    int band = int (std::size (bands)) - 1;
    while (band >= 0 && !(center >= bands[band].from && center <= bands[band].to)) --band;   // -1 = centro fuori da tutte
    band_->setCurrentIndex (band);
    if (band < 0) center_->setRange (0.1, 50000); else center_->setRange (bands[band].from, bands[band].to);
    center_->setValue (center);
    // Mentre si manda, il transverter e' quello in uso. Se no quello della banda. La prima volta va bene anche quello di
    // «Sorgente SDR in ricezione», se puo' essere di questa banda (non un convertitore per le HF, ne' uno di una banda piu' alta)
    double lo = transverterMHz (center);
    double const sdrLo = settings_->value ("NBM/Sdr/LoOffsetHz", 0.0).toDouble () / 1e6;
    if (used) {if (on) lo = settings_->value ("NBM/Map65/LoMHz").toDouble ();}
    else if (on || (lo == 0 && !settings_->contains (bandKey ("LoMHz")) && sdrLo > 0 && sdrLo < center)) lo = sdrLo;
    lo_->setValue (lo);

    auto const p = ports (*settings_);
    programs_[0].port = p.second;
    programs_[1].port = p.first;
    send_->setChecked (on);
    hold_->setChecked (settings_->value ("NBM/Sdr/IqOutHold", false).toBool ());
    auto const host = settings_->value ("NBM/Sdr/IqOutHost").toString ().trimmed ();
    bool const here = thisComputer (host);
    computer_->setCurrentIndex (here ? 0 : 1);
    host_->setText (here ? QString {} : host);
    refresh ();
    refreshNeeds ();
  }

  bool Map65Window::thisComputer (QString const& host)
  {
    auto const h = host.trimmed ();
    QHostAddress const a {h};
    return h.isEmpty () || !h.compare (QLatin1String ("localhost"), Qt::CaseInsensitive) || a.isLoopback ()
      || (!a.isNull () && QNetworkInterface::allAddresses ().contains (a));
  }

  // saved: campionamento da mostrare, 0 = il piu' basso che basta; keep: e' quello in uso, si mostra anche se non e' fra gli utili
  void Map65Window::fillRates (int saved, bool keep)
  {
    auto rates = receiver (backend_).rates;
    bool const fixed = rates.size () < 2;
    int wanted = 0;
    for (int r : rates) if (!wanted && r >= 192000) wanted = r;
    if (!fixed && saved > 0 && (keep || rates.contains (saved)))
      {
        wanted = saved;
        if (!rates.contains (saved)) rates << saved;
        std::sort (rates.begin (), rates.end ());
      }
    rate_->clear ();
    for (int r : rates) rate_->addItem (rateText (r), r);
    rate_->setCurrentIndex (rate_->findData (wanted));
    rate_->setEnabled (!fixed);
  }

  QString Map65Window::bandKey (char const * what) const
  {
    return QStringLiteral ("NBM/Map65/%1/%2").arg (band_->currentData ().toString (), QLatin1String (what));
  }

  // RF - FI: quello salvato per la banda, se no quello delle Impostazioni (che e' radio - frequenza mostrata: segno opposto)
  double Map65Window::transverterMHz (double mhz) const
  {
    auto const saved = settings_->value (bandKey ("LoMHz"));
    if (saved.isValid ()) return saved.toDouble ();
    return env_.stationOffsetHz ? 0.0 - env_.stationOffsetHz (mhz * 1e6) / 1e6 : 0.0;
  }

  double Map65Window::ifHz () const {return double (qRound64 ((center_->value () - lo_->value ()) * 1e6));}

  // il motore non cerca i nomi dei computer: solo indirizzi IP
  QString Map65Window::hostText () const
  {
    if (!computer_->currentIndex ()) return QStringLiteral ("127.0.0.1");
    static QRegularExpression const ip {QStringLiteral ("^\\d+(\\.\\d+){3}$|:")};
    auto const t = host_->text ().trimmed ();
    return ip.match (t).hasMatch () && !QHostAddress {t}.isNull () ? t : QString {};
  }

  QString Map65Window::program (Program const& p) const
  {
#if defined (Q_OS_WIN)
    char const * const suffix = ".exe";
#else
    char const * const suffix = "";
#endif
    return QDir {env_.programDir}.filePath (QString {p.name}.toLower () + suffix);
  }

  void Map65Window::changed ()
  {
    if (loading_) return;
    saveTimer_->start ();
    refresh ();
  }

  void Map65Window::commit (bool reopen)
  {
    saveTimer_->stop ();
    bool const on = send_->isChecked ();
    bool const was = settings_->value ("NBM/Sdr/IqOut", false).toBool ();
    bool any = false;
    auto const put = [&] (QString const& name, QVariant const& value, QVariant const& byDefault) {
        auto const key = QStringLiteral ("NBM/") + name;
        if (value == settings_->value (key, byDefault)) return;          // un campo lasciato com'era non riapre niente
        settings_->setValue (key, value);
        any = true;
      };
    // l'indirizzo di questo PC, scritto come se fosse un altro
    if (computer_->currentIndex () && !hostText ().isEmpty () && thisComputer (hostText ()))
      {
        QScopedValueRollback<bool> const guard {loading_, true};
        computer_->setCurrentIndex (0);
        host_->clear ();
        refresh ();
      }
    put ("Map65/Backend", backend_, QString {});
    put ("Map65/Device/" + backend_, device_->text ().trimmed (), QString {});
    if (rate_->currentIndex () >= 0) put ("Map65/Rate", rate_->currentData (), 0);
    if (ifHz () > 0)                         // un oscillatore piu' alto della banda e' un errore di scrittura
      {
        put ("Map65/LoMHz", lo_->value (), 0.0);
        put ("Sdr/IqOutCenterMHz", center_->value (), 144.125);
      }
    put ("Sdr/IqOutHold", hold_->isChecked (), false);
    bool const dllWindow = dllWindow_->isChecked () != settings_->value ("NBM/Sdr/ExtioShowGui").toBool ();
    put ("Sdr/ExtioShowGui", dllWindow_->isChecked (), false);
    if (!hostText ().isEmpty ()) put ("Sdr/IqOutHost", hostText (), QStringLiteral ("127.0.0.1"));
    put ("Sdr/IqOut", on, false);
    // la finestra della DLL serve anche a chi la usa per ricevere, a I/Q spento
    if ((any || reopen) && (on || was || dllWindow))
      {
        bool const retry = on && (reopen || !error_.isEmpty ());
        error_.clear ();                     // si riprova: vale quello che dice adesso il ricevitore
        Q_EMIT applyConfig (retry);
      }
    refreshNeeds ();
    refreshStatus ();
  }

  void Map65Window::openProgram (Program& p)
  {
    p.failed = false;
    if (!portBusy (p.port))
      {
        QStringList args {QStringLiteral ("--nbmodes-iq=%1").arg (p.port)};
        if (env_.testMode) args << QStringLiteral ("--test-mode");
        p.failed = !env_.launch (program (p), args);
        p.phase = p.failed ? Program::Idle : Program::Starting;
        p.since.start ();
      }
    if (!p.failed)
      {
        send_->setChecked (true);
        // voce 632: anche a programma gia' aperto. Un ricevitore che si e' fermato si riapre, uno che sta partendo no (setConfig)
        commit (!error_.isEmpty () || last_.state == SdrAudioInput::IqOutNoSamples);
      }
    refreshPrograms ();
  }

  void Map65Window::refresh ()
  {
    auto const& r = receiver (backend_);
    bool const file = r.device == Device::File;
    deviceLabel_->setText (file ? tr ("File or DLL") : r.device == Device::Card ? tr ("Sound card") : tr ("Address"));
    device_->setPlaceholderText (QCoreApplication::translate ("nbm::Map65Window", r.hint));
    for (auto * w : {static_cast<QWidget *> (deviceLabel_), static_cast<QWidget *> (device_)}) w->setVisible (r.device != Device::None);
    browse_->setVisible (file);
    dllWindow_->setVisible (backend_ == QLatin1String ("extio"));
    host_->setVisible (computer_->currentIndex ());
    if_->setText (ifHz () > 0 ? tr ("receiver on %1").arg (mhz (ifHz ()))
                  : QStringLiteral ("<span style=\"color:%1\">%2</span>").arg (sdrstatus::levelColor (sdrstatus::Level::Bad), tr ("too high for this band")));
    refreshPrograms ();
    refreshStatus ();
  }

  void Map65Window::refreshNeeds ()
  {
    auto const n = iqneeds::check (backend_, device_->text (), ifHz (), rate_->currentData ().toInt () / 2.0 - 46000.0, iqneeds::thisPc (env_.programDir));
    needs_->setText (dotted (n.level == iqneeds::Level::Ok ? sdrstatus::levelColor (sdrstatus::Level::Ok)
                             : n.level == iqneeds::Level::Missing ? sdrstatus::levelColor (sdrstatus::Level::Bad) : grey, n.text));
  }

  void Map65Window::refreshPrograms ()
  {
    bool const here = !computer_->currentIndex ();
    for (auto& p : programs_)
      {
        bool const qmap = &p == &programs_[1];
        bool const busy = p.busy = here && portBusy (p.port);
        bool const there = QFileInfo::exists (program (p));
        if (busy ? p.phase == Program::Starting : p.phase == Program::Running) p.phase = busy ? Program::Running : Program::Idle;
        if (p.phase == Program::Starting && p.since.elapsed () > 30000) p.phase = Program::Idle;
        p.open->setEnabled (here && there && p.phase != Program::Starting && ifHz () > 0);
        auto const * color = grey;
        QString t;
        if (!here) t = tr ("On that computer: input from the network, port %1, 96000 Hz").arg (p.port);
        else if (busy)
          {
            color = sdrstatus::levelColor (sdrstatus::Level::Ok);
            t = p.phase == Program::Running ? tr ("It is open") : tr ("Already open (or port %1 is used by another program)").arg (p.port);
            if (qmap && env_.q65Mode && !env_.q65Mode ())
              t += QStringLiteral (". ") + tr ("Its stations arrive in «Active Stations» only with NBMODES in Q65");
          }
        else if (!there) t = qmap ? tr ("Not included: QMAP is only in the 64-bit Windows version") : tr ("Not included in this version");
        else if (p.failed)
          {
            color = sdrstatus::levelColor (sdrstatus::Level::Bad);
            t = tr ("It did not start: %1").arg (QDir::toNativeSeparators (program (p)).toHtmlEscaped ());
          }
        else t = p.phase == Program::Starting ? tr ("Opening…") : tr ("Ready");
        p.state->setText (dotted (color, t));
      }
  }

  void Map65Window::setIqOutStatus (int state, QString const& receiver, double rateHz, double centerRfHz, double outRfHz, double noiseDb, int packets)
  {
    last_ = {state, receiver, rateHz, centerRfHz, outRfHz, noiseDb, packets};
    if (state != SdrAudioInput::IqOutOff) error_.clear ();   // aperto: l'errore di prima non vale piu'
    if (state != SdrAudioInput::IqOutNoSamples) warning_.clear ();
    // acceso o spento da un'altra parte (pagina del consumo di CPU)
    if (!saveTimer_->isActive () && send_->isChecked () != settings_->value ("NBM/Sdr/IqOut", false).toBool ()) load ();
    refreshStatus ();
  }

  void Map65Window::setSdrError (QString const& message)
  {
    error_ = message;
    refreshStatus ();
  }

  // voce 632: la barra di stato, dove vanno gli avvisi, di solito e' nascosta: qui restava solo «In attesa dei campioni»
  void Map65Window::setSdrWarning (QString const& message)
  {
    warning_ = message;
    refreshStatus ();
  }

  void Map65Window::refreshStatus ()
  {
    using sdrstatus::Level;
    auto const say = [this] (char const * color, QString const& t) {status_->setText (dotted (color, t.toHtmlEscaped ()));};
    auto const * const ok = sdrstatus::levelColor (Level::Ok), * const wait = sdrstatus::levelColor (Level::Wait), * const bad = sdrstatus::levelColor (Level::Bad);
    if (!send_->isChecked ()) return say (grey, tr ("Off: it starts when you open MAP65 or QMAP."));
    if (hostText ().isEmpty ()) return say (bad, tr ("Write the IP address of the other computer, for example 192.168.1.20."));
    if (last_.state == SdrAudioInput::IqOutOff && !computer_->currentIndex () && !programs_[0].busy && !programs_[1].busy)
      return say (grey, tr ("Ready: the receiver opens together with MAP65 or QMAP."));
    auto const failed = [&] (QString const& why) {
        say (bad, computer_->currentIndex () ? why : why + (why.endsWith ('.') ? " " : ". ") + tr ("To try again press «Open MAP65» or «Open QMAP»."));
      };
    if (!error_.isEmpty ()) return failed (error_);
    if (last_.state == SdrAudioInput::IqOutOff && env_.transmitting && env_.transmitting ())
      return say (wait, tr ("NBMODES is transmitting: the receiver opens as soon as it ends."));
    double const lo = lo_->value () * 1e6;
    bool const icom = backend_ == QLatin1String ("ic7610"), follows = icom || backend_ == QLatin1String ("tci");   // il centro lo decide la radio
    if (icom && env_.radioKnown && !env_.radioKnown ())   // iqOutWait in sdrConfig
      return say (bad, tr ("The radio does not answer (CAT): NBMODES does not know its frequency and sends nothing to MAP65 and QMAP."));
    // radio «None»: l'I/Q dell'IC-7610 parte, ma il centro e' solo la frequenza scritta in NBMODES
    QString const blind = icom && env_.radioByHand && env_.radioByHand ()
      ? ' ' + tr ("The radio is not connected (CAT): this frequency may be wrong.") : QString {};
    switch (last_.state)
      {
      case SdrAudioInput::IqOutSending:
        {
          auto t = tr ("Running: %1, %2, centre %3").arg (last_.receiver, rateText (last_.rateHz), mhz (last_.outRfHz));
          if (last_.noiseDb != 0) t += tr (", noise %1 dB").arg (qRound (last_.noiseDb));
          if (last_.packets > 0) t += tr (", %1 packets/s").arg (last_.packets);
          t += '.';
          // il livello lo aggiusta NBMODES, ma fuori da questi limiti si perdono segnali: qui il guadagno e' di chi ascolta
          QString const where = backend_ == QLatin1String ("sdrplay") ? tr ("File › SDR receive source")
            : backend_ == QLatin1String ("extio") ? tr ("in the window of the DLL")
            : backend_ == QLatin1String ("rtl_tcp") || backend_ == QLatin1String ("spyserver") ? tr ("gain= in the address") : QString {};
          bool const low = last_.noiseDb < -90, high = last_.noiseDb > -35 && last_.noiseDb != 0;
          if (where.isEmpty () || (!low && !high)) return say (blind.isEmpty () ? ok : wait, t + blind);
          return say (wait, t + ' ' + (low ? tr ("Noise too low: raise the gain of the receiver (%1).") : tr ("Noise too high: lower the gain of the receiver (%1).")).arg (where));
        }
      case SdrAudioInput::IqOutRateTooLow:
        return say (bad, tr ("%1 gives only %2: MAP65 and QMAP need at least 96 kS/s. Choose a higher sample rate.").arg (last_.receiver, rateText (last_.rateHz)));
      case SdrAudioInput::IqOutOutOfBand:
        if (follows)
          return say (bad, tr ("Out of band: the radio is on %1. Tune it to %2, at most %3 kHz away.")
                           .arg (mhz (last_.centerRfHz - lo), mhz (last_.outRfHz - lo)).arg (qRound (last_.rateHz / 2e3 - 46)) + blind);
        return say (bad, tr ("Out of band: the receiver is on %1 and does not reach %2. Either the main reception or the HF wide listening is using it, or the transverter oscillator is missing.")
                         .arg (mhz (last_.centerRfHz), mhz (last_.outRfHz)));
      case SdrAudioInput::IqOutBadAddress:
        return say (bad, tr ("The address of the other computer is not valid: write its IP address."));
      default:
        if (!warning_.isEmpty ()) return failed (warning_);
        return say (wait, tr ("Waiting for the samples of the receiver…"));
      }
  }

  bool Map65Window::event (QEvent * e)
  {
    switch (e->type ())
      {
      case QEvent::Show:
        if (!e->spontaneous () && !saveTimer_->isActive ()) load ();
        watchTimer_->start ();
        break;
      case QEvent::Hide:
        watchTimer_->stop ();
        break;
      case QEvent::WindowActivate:           // si torna qui dopo aver installato quello che mancava
        refreshNeeds ();
        break;
      case QEvent::LayoutRequest:            // un testo che va a capo: la finestra cresce, il layout da solo schiaccia le righe
      case QEvent::Resize:
        setMinimumHeight (layout ()->totalHeightForWidth (width ()));
        break;
      default:
        break;
      }
    return QDialog::event (e);
  }
}

#include "moc_NbmMap65Window.cpp"
