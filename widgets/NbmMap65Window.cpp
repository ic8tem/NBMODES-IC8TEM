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
#include <QPushButton>
#include <QRegularExpression>
#include <QScopedValueRollback>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>
#include "Audio/NbmIc7610Auto.hpp"
#include "Audio/NbmIqNeeds.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "widgets/NbmIfTapRow.hpp"
#include "widgets/NbmIqControlsRow.hpp"
#include "widgets/NbmIqReceivers.hpp"
#include "widgets/NbmPopupOnlyCombo.hpp"
#include "widgets/nbm_sdr_status.hpp"

namespace nbm
{
  namespace
  {
    using iqneeds::mhz;
    using iqprograms::portBusy;

    using iqreceivers::Device;
    using iqreceivers::labelOf;
    using iqreceivers::rateText;
    using iqreceivers::rateToken;
    QVector<iqreceivers::Band> const& bands = iqreceivers::bands ();
    iqreceivers::Receiver const& receiver (QString const& key) {return iqreceivers::find (key);}

    QString dotted (char const * color, QString const& html)
    {
      return QStringLiteral ("<span style=\"color:%1\">●</span>&nbsp; %2").arg (QLatin1String (color), html);
    }
    char const * const grey = "#8a93a3";
    QString const tapGroup {QStringLiteral ("NBM/Map65/")};

    // Porta di QMAP e porta di MAP65: mai la stessa, i pacchetti arriverebbero a uno solo dei due
    std::pair<int, int> ports (QSettings const& s)
    {
      int const qmap = s.value ("NBM/Sdr/IqOutPort", 50004).toInt (), map65 = s.value ("NBM/Sdr/IqOutPort2", 50005).toInt ();
      return {qmap, map65 != qmap ? map65 : qmap < 65535 ? qmap + 1 : qmap - 1};
    }
    // voce 820: quella di MSKMAP, diversa dalle altre due
    int mskPort (QSettings const& s)
    {
      auto const p = ports (s);
      int port = s.value ("NBM/Sdr/IqOutPort3", 50006).toInt ();
      while (port == p.first || port == p.second || port < 1 || port > 65535) port = port < 65535 ? port + 1 : 1024;
      return port;
    }
  }

  QVariantMap Map65Window::sdrConfig (QSettings const& s, bool listening, bool radioKnown)
  {
    auto const host = s.value ("NBM/Sdr/IqOutHost").toString ().trimmed ();
    bool const here = thisComputer (host), on = s.value ("NBM/Sdr/IqOut", false).toBool () && (listening || !here);
    double const center = s.value ("NBM/Sdr/IqOutCenterMHz", 144.125).toDouble () * 1e6;
    auto const p = ports (s);
    QVariantMap c {{"iqOut", on}, {"iqOutCenterHz", center}, {"iqOutPort", p.first}, {"iqOutPort2", p.second}, {"iqOutPort3", mskPort (s)},
                   // MAP65 e QMAP aperti da NBMODES ascoltano solo su 127.0.0.1
                   {"iqOutHost", here ? QStringLiteral ("127.0.0.1") : host},
                   {"iqOutHold", s.value ("NBM/Sdr/IqOutHold", false).toBool ()},
                   // ExtIO: la DLL tiene il suo campionamento, ma per MAP65 e QMAP deve dare quello scelto; la sua finestra
                   // (guadagno, antenna) si apre a richiesta
                   {"extioSetRate", on}, {"extioShowGui", s.value ("NBM/Sdr/ExtioShowGui", false).toBool ()}};
    auto const backend = s.value ("NBM/Map65/Backend").toString ();
    // l'I/Q dell'IC-7610 e' centrato dov'e' la radio, e lo dice solo il CAT. Finche' non risponde non si manda niente: MAP65
    // segnala da solo a PSK Reporter, di serie, e gli spot uscirebbero sulla frequenza sbagliata (regola della voce 579)
    // voce 833: anche con la scelta automatica, e col file dell'altra strada
    auto const inUse = backend.isEmpty () ? s.value ("NBM/Sdr/Backend").toString () : backend;
    c["iqOutWait"] = on && !radioKnown
      && ic7610::effectiveBackend (inUse, s.value (backend.isEmpty () ? QStringLiteral ("NBM/Sdr/Device") : "NBM/Map65/Device/" + backend).toString ())
           .startsWith (QLatin1String ("ic7610"));
    if (!on || backend.isEmpty ()) return c;             // vuoto: uscita accesa nella 1.12, col ricevitore di NBM/Sdr/*
    double const lo = s.value ("NBM/Map65/LoMHz").toDouble () * 1e6;
    int const rate = s.value ("NBM/Map65/Rate", 192000).toInt ();
    auto const device = iqreceivers::deviceFor (backend, s.value ("NBM/Map65/Device/" + backend).toString (), rate);
    c["backend"] = backend;
    c["device"] = device;
    c["rate"] = rate;
    c["dualPol"] = receiver (backend).two && s.value ("NBM/Map65/Two", false).toBool ();   // voce 813
    c["controls"] = s.value ("NBM/Map65/Controls/" + backend).toMap ();
    c["iqOutLoHz"] = lo;
    c["centerHz"] = double (qRound64 (center - lo));
    // IC8TEM-Claude (29/12, voce 821): sull'uscita IF della radio. Dove sta la radio lo dice il CAT; se tace si va avanti con
    // l'ultima frequenza e si scrive nella finestra (IC8TEM: «seguiamo senza fare intoppi»)
    auto const tap = IfTapChoice::load (s, tapGroup, backend, s.value ("NBM/Map65/Device/" + backend).toString ());
    if (tap.ifHz () > 0)
      {
        c["iqOutIfHz"] = tap.ifHz ();
        c["iqOutIfInverted"] = tap.inverted;
        c["iqOutRadioSilent"] = !radioKnown;
      }
    // correzione del quarzo e oscillatore di «Sorgente SDR in ricezione» sono dell'altro ricevitore. Voce 636: col suo oscillatore
    // il secondo canale e la banda larga ascoltavano questo sulla frequenza sbagliata
    if (backend != s.value ("NBM/Sdr/Backend").toString ())
      {
        c["ppm"] = 0.0;
        c["loOffsetHz"] = lo;
      }
    return c;
  }

  // Voce 640: ognuno sulla porta con cui lo apre questa finestra. Una porta occupata non basta (50004 e 50005 Windows le da' anche a
  // caso) e nemmeno MAP65 sulla 50004, dov'e' di serie per Linrad: il ricevitore si apriva, e Linrad lo trovava occupato. Con
  // l'uscita accesa nella 1.12 MAP65 e QMAP si aprivano a mano, e vanno bene tutti e due su tutte e due le porte
  bool Map65Window::programListening (QSettings const& settings, PortOwner const& ownedBy)
  {
    auto const p = ports (settings);
    QStringList qmap {QStringLiteral ("qmap")}, map65 {QStringLiteral ("map65")};
    if (settings.value ("NBM/Map65/Backend").toString ().isEmpty ()) qmap = map65 = qmap + map65;
    return ownedBy (p.first, qmap) || ownedBy (p.second, map65) || ownedBy (mskPort (settings), {QStringLiteral ("mskmap")});
  }

  Map65Window::Map65Window (QSettings * settings, Env env, QWidget * parent)
    : QDialog {parent}
    , settings_ {settings}
    , env_ {std::move (env)}
    , saveTimer_ {new QTimer {this}}
    , watchTimer_ {new QTimer {this}}
  {
    if (!env_.launch) env_.launch = iqprograms::launch;
    if (!env_.map65Running) env_.map65Running = [] {return iqprograms::map65Running ();};
    if (!env_.portOwnedBy) env_.portOwnedBy = iqprograms::portOwnedBy;
    setObjectName (QStringLiteral ("nbmMap65Window"));
    setWindowTitle (tr ("MAP65 / QMAP / MSKMAP from the SDR"));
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
    for (auto const& r : iqreceivers::all ())
      if (r.shown && available.contains (r.key)) receiver_->addItem (labelOf (r.key), r.key);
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
    // IC8TEM-Claude (29/12, voce 821): una volta sola per ogni DLL e per ogni ricevitore
    tap_ = new IfTapRow {[this] {
        if (loading_) return;
        changed ();
        refreshNeeds ();
      }};
    v->addWidget (tap_);
    tapInfo_ = lines ("nbmTapInfo", 2);
    v->addWidget (tapInfo_);
    // IC8TEM-Claude (29/12, voce 813, IC8TEM: «l'assegnazione della polarizzazione»)
    two_ = new QCheckBox {tr ("Two antennas, one for each polarization")};
    two_->setObjectName (QStringLiteral ("nbmMap65Two"));
    two_->setToolTip (tr ("For receivers with two inputs on the same clock: MAP65 decodes both polarizations, QMAP the one chosen when it opens. Close and open the two programs after changing it"));
    v->addWidget (two_);
    controls_ = new IqControlsRow {[this] (QString const& id, int option, QString const& text) {
        auto const k = QStringLiteral ("NBM/Map65/Controls/") + backend_;
        auto saved = settings_->value (k).toMap ();
        saved[id] = text;                      // il testo: con un altro ricevitore il numero sarebbe di un'altra voce
        settings_->setValue (k, saved);
        Q_EMIT controlAsked (id, option);
      }};
    v->addWidget (controls_);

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
    programs_[2].name = "MSKMAP";   // IC8TEM-Claude (29/12, voce 820): MSK144 su tutta la banda
    char const * const states[] {"nbmMap65Map65State", "nbmMap65QmapState", "nbmMap65MskmapState"};
    for (int i = 0; i < 3; ++i)
      {
        auto& p = programs_[i];
        p.open = button (i == 0 ? tr ("Open MAP65") : i == 1 ? tr ("Open QMAP") : tr ("Open MSKMAP"));
        p.state = lines (states[i], 1);
        p.state->setAlignment (Qt::AlignLeft | Qt::AlignVCenter);
        grid->addWidget (p.open, i, 0);
        grid->addWidget (p.state, i, 1);
        connect (p.open, &QPushButton::clicked, this, [this, &p] {openProgram (p);});
      }
    programs_[2].open->setToolTip (tr ("MSK144 on the whole width of the receiver, not only on the calling frequency"));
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
          tap_->setReceiver (*settings_, tapGroup, backend_, device_->text (), false);
        }
        refreshNeeds ();
        changed ();
      });
    connect (band_, QOverload<int>::of (&QComboBox::activated), this, [this] {bandByHand_ = true;});
    connect (band_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int i) {
        if (loading_ || i < 0) return;
        {
          QScopedValueRollback<bool> const guard {loading_, true};
          center_->setRange (bands[i].from, bands[i].to);
          center_->setValue (settings_->value (bandKey (msk_ ? "MskCenterMHz" : "CenterMHz"), msk_ ? iqreceivers::msk144Centre (bands[i]) : bands[i].center).toDouble ());
          lo_->setValue (transverterMHz (center_->value ()));
        }
        changed ();
      });
    auto const saveBand = [this] (QDoubleSpinBox * spin, char const * what) {
        connect (spin, QOverload<double>::of (&QDoubleSpinBox::valueChanged), this, [this, what] (double value) {
            if (loading_) return;
            // un oscillatore piu' alto della banda e' un errore di scrittura
            if (band_->currentIndex () >= 0 && ifHz () > 0) settings_->setValue (bandKey (msk_ && !qstrcmp (what, "CenterMHz") ? "MskCenterMHz" : what), value);
            changed ();
          });
      };
    saveBand (center_, "CenterMHz");
    saveBand (lo_, "LoMHz");
    for (auto * c : {rate_, computer_}) connect (c, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {changed ();});
    for (auto * c : {send_, hold_, two_}) connect (c, &QCheckBox::toggled, this, [this] {changed ();});
    for (auto * e : {device_, host_}) connect (e, &QLineEdit::editingFinished, this, [this] {changed ();});
    connect (device_, &QLineEdit::textChanged, this, [this] {
        if (loading_) return;
        tap_->setReceiver (*settings_, tapGroup, backend_, device_->text (), true);
        refresh ();
      });
    connect (dllWindow_, &QCheckBox::toggled, this, [this] {if (!loading_) commit (false);});
    connect (browse_, &QPushButton::clicked, this, [this] {
        auto const f = QFileDialog::getOpenFileName (this, labelOf (backend_), device_->text (),
                                                     backend_ == QLatin1String ("file") ? tr ("WAV (*.wav)") : tr ("DLL (*.dll *.so *.dylib)"));
        if (f.isEmpty ()) return;
        device_->setText (QDir::toNativeSeparators (f));
        tap_->setReceiver (*settings_, tapGroup, backend_, device_->text (), false);   // voce 821: un'altra DLL, un'altra risposta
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
    tap_->setReceiver (*settings_, tapGroup, backend_, device_->text (), false);

    double const center = settings_->value ("NBM/Sdr/IqOutCenterMHz", 144.125).toDouble ();
    int const band = iqreceivers::bandOf (center);   // -1 = centro fuori da tutte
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
    programs_[2].port = mskPort (*settings_);
    msk_ = settings_->value ("NBM/Map65/Msk", false).toBool ();
    send_->setChecked (on);
    two_->setChecked (settings_->value ("NBM/Map65/Two", false).toBool ());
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
    int wanted = iqreceivers::bestRate (rates);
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

  double Map65Window::ifHz () const
  {
    auto const tap = tap_->choice ();
    return tap.on ? tap.ifHz () : double (qRound64 ((center_->value () - lo_->value ()) * 1e6));
  }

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
    saveTimer_->start (tap_ && tap_->choice ().on ? 1500 : 500);   // voce 821: la IF si scrive una cifra alla volta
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
    {
      // voce 821
      auto const tap = tap_->choice ();
      auto const device = device_->text ();
      auto const k = IfTapChoice::key (tapGroup, backend_, device);
      auto const before = settings_->value (k);
      if (tap.ready ()) tap.save (*settings_, tapGroup, backend_, device);
      any = any || settings_->value (k) != before;
    }
    if (receiver (backend_).two) put ("Map65/Two", two_->isChecked (), false);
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

  bool Map65Window::starting (Program const& p) {return iqprograms::starting (QString {p.name}.toLower ().toLatin1 ().constData ());}

  void Map65Window::useCentre (bool msk)
  {
    int const band = band_->currentIndex ();
    if (msk == msk_ || band < 0) return;
    // quello che si lascia si ritrova, anche se era scritto solo come centro in uso (prima della 1.18)
    settings_->setValue (bandKey (msk_ ? "MskCenterMHz" : "CenterMHz"), center_->value ());
    msk_ = msk;
    settings_->setValue ("NBM/Map65/Msk", msk);
    {
      QScopedValueRollback<bool> const guard {loading_, true};
      center_->setValue (settings_->value (bandKey (msk ? "MskCenterMHz" : "CenterMHz"), msk ? iqreceivers::msk144Centre (bands[band]) : bands[band].center).toDouble ());
    }
    changed ();
  }

  void Map65Window::openProgram (Program& p)
  {
    // voce 820: il ricevitore e' uno. Se gli altri sono chiusi va dove serve a questo programma; se no resta dov'e'
    bool alone = true;
    for (auto const& o : programs_) if (&o != &p && (portBusy (o.port) || o.phase == Program::Starting || starting (o))) alone = false;   // anche ferma al suo popup
    if (alone && !portBusy (p.port))
      {
        useCentre (&p == &programs_[2]);
        // voce 851 (30/12, IC8TEM: MSKMAP parte «Sempre 2 metri»): qualunque banda sia rimasta dall'altra volta. Chi ne ha appena scelta
        // una qui, prima di premere, trova quella; con la IF il centro lo da' la radio
        int const two = iqreceivers::bandOf (144.350);
        if (&p == &programs_[2] && !bandByHand_ && !tap_->choice ().on && band_->currentIndex () != two) band_->setCurrentIndex (two);
        if (&p == &programs_[2]) bandByHand_ = false;
      }
    p.failed = false;
    // voce 639: un secondo MAP65 rovina le decodifiche del primo (stesso blocco di memoria) e vuole un altro giga e mezzo di RAM
    p.other = &p == &programs_[0] && !portBusy (p.port) && env_.map65Running ();
    if (p.other) return refreshPrograms ();
    if (!portBusy (p.port) && starting (p))
      {
        p.phase = Program::Starting;             // la sua finestra della fonte aspetta Start: un secondo no (voce 639)
        p.since.start ();
        return refreshPrograms ();
      }
    if (!portBusy (p.port))
      {
        // voce 813: per il popup d'avvio di MAP65 e QMAP
        QStringList args {QStringLiteral ("--nbmodes-iq=%1").arg (p.port), QStringLiteral ("--nbmodes-source=") + labelOf (backend_)};
        if (receiver (backend_).two && two_->isChecked ()) args << QStringLiteral ("--nbmodes-channels=2");
        if (&p == &programs_[2] && !env_.qsyServer.isEmpty ()) args << QStringLiteral ("--nbmodes-qsy=") + env_.qsyServer;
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
    deviceLabel_->setText (file ? tr ("File or DLL") : r.device == Device::Card ? tr ("Sound card") : r.device == Device::Serial
                           ? (backend_ == QLatin1String ("soapy") ? tr ("Device") : tr ("Serial number")) : tr ("Address"));
    two_->setVisible (r.two);
    device_->setPlaceholderText (QCoreApplication::translate ("nbm::Map65Window", r.hint));
    for (auto * w : {static_cast<QWidget *> (deviceLabel_), static_cast<QWidget *> (device_)}) w->setVisible (r.device != Device::None);
    browse_->setVisible (file);
    bool const dll = backend_ == QLatin1String ("extio") || backend_ == ic7610::autoKey ();   // voce 833
    dllWindow_->setVisible (dll);
    host_->setVisible (computer_->currentIndex ());
    // voce 821: con la IF il centro e' dov'e' la radio
    auto const tap = tap_->choice ();
    tapInfo_->setVisible (tap.on);
    center_->setEnabled (!tap.on);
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
    listening_ = here && programListening (*settings_, env_.portOwnedBy);
    for (auto& p : programs_)
      {
        bool const qmap = &p == &programs_[1];
        bool const busy = here && portBusy (p.port);
        bool const there = QFileInfo::exists (program (p));
        p.other = p.other && !busy && env_.map65Running ();
        if (busy ? p.phase == Program::Starting : p.phase == Program::Running) p.phase = busy ? Program::Running : Program::Idle;
        // voce 813: finche' e' aperta la sua finestra della fonte non ascolta ancora, e non e' detto che l'operatore prema subito
        if (p.phase == Program::Starting && p.since.elapsed () > 25000 && starting (p)) p.since.start ();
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
        else if (!there) t = tr ("Not found in the NBMODES folder");   // voce 706: MAP65 e QMAP sono in tutti i pacchetti
        else if (p.other)
          {
            color = sdrstatus::levelColor (sdrstatus::Level::Bad);
            t = tr ("MAP65 is already open, but not from here: close it and press again");
          }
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

  void Map65Window::setIfTap (QList<int> items)
  {
    tapItems_ = items;
    refreshStatus ();
  }

  void Map65Window::setControls (IqControls list)
  {
    // solo quelle del ricevitore di questa finestra: quello di «Sorgente SDR in ricezione» ha le sue impostazioni
    QVector<IqControlsRow::Item> items;
    if (send_->isChecked ()) for (auto const& c : list) items << IqControlsRow::Item {c.id, c.label, c.options, c.current};
    controls_->set (items);
  }

  void Map65Window::refreshStatus ()
  {
    using sdrstatus::Level;
    auto const say = [this] (char const * color, QString const& t) {status_->setText (dotted (color, t.toHtmlEscaped ()));};
    auto const * const ok = sdrstatus::levelColor (Level::Ok), * const wait = sdrstatus::levelColor (Level::Wait), * const bad = sdrstatus::levelColor (Level::Bad);
    bool const onIf = tap_->choice ().on;
    tapInfo_->setText (send_->isChecked () && last_.state != SdrAudioInput::IqOutOff && !tapItems_.isEmpty ()
                       ? IfTapRow::line (tapItems_, ifHz (), last_.centerRfHz) : IfTapRow::before (tap_->choice ()));
    if (!send_->isChecked ()) return say (grey, tr ("Off: it starts when you open MAP65 or QMAP."));
    if (hostText ().isEmpty ()) return say (bad, tr ("Write the IP address of the other computer, for example 192.168.1.20."));
    if (last_.state == SdrAudioInput::IqOutOff && !computer_->currentIndex () && !listening_)
      return say (grey, tr ("Ready: the receiver opens together with MAP65 or QMAP."));
    auto const failed = [&] (QString const& why) {
        say (bad, computer_->currentIndex () ? why : why + (why.endsWith ('.') ? " " : ". ") + tr ("To try again press «Open MAP65» or «Open QMAP»."));
      };
    if (!error_.isEmpty ()) return failed (error_);
    if (last_.state == SdrAudioInput::IqOutOff && env_.transmitting && env_.transmitting ())
      return say (wait, tr ("NBMODES is transmitting: the receiver opens as soon as it ends."));
    double const lo = lo_->value () * 1e6;
    bool const icom = ic7610::effectiveBackend (backend_, device_->text ()).startsWith (QLatin1String ("ic7610")), follows = icom || backend_ == QLatin1String ("tci");   // il centro lo decide la radio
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
        if (onIf) return say (bad, IfTapRow::line ({int (iftap::Item::OutOfReach)}, ifHz (), last_.centerRfHz));   // voce 821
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
