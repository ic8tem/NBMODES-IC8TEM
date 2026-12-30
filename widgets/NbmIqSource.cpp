// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 813: popup della fonte e della polarizzazione di MAP65 e QMAP, vedi NbmIqSource.hpp
#include "widgets/NbmIqSource.hpp"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QVBoxLayout>
#include "Audio/NbmIqNeeds.hpp"
#include "Audio/NbmIqSourceLink.hpp"
#include "Network/LinradPolarization.hpp"
#include "Network/NbmIqLaunch.hpp"
#include "widgets/NbmIqControlsRow.hpp"
#include "widgets/NbmIqPrograms.hpp"
#include "widgets/NbmIqReceivers.hpp"
#include "widgets/NbmPopupOnlyCombo.hpp"

namespace nbm
{
  namespace
  {
    using iqneeds::mhz;
    using iqreceivers::rateText;

    char const * nameOf (IqProgram p) {return p == IqProgram::Map65 ? "MAP65" : p == IqProgram::Qmap ? "QMAP" : "MSKMAP";}
    char const * fileOf (IqProgram p) {return p == IqProgram::Map65 ? "map65" : p == IqProgram::Qmap ? "qmap" : "mskmap";}
    double centreFor (IqProgram p, iqreceivers::Band const& b) {return p == IqProgram::Mskmap ? iqreceivers::msk144Centre (b) : b.center;}

    // chiavi della tendina che non sono ricevitori
    char const * const networkKey = "network";
    char const * const cardKey = "card";

    // stati di SdrAudioInput::iqOutStatus: quella classe qui non e' collegata
    enum {StateOff = 0, StateSending = 1, StateNoSamples = 2, StateRateTooLow = 3, StateOutOfBand = 4};

    QString key (char const * name) {return QStringLiteral ("NbmSource/") + QLatin1String (name);}
    QString polKey (char const * name, IqChoice::Kind kind, bool fixed)
    {
      return key (name) + QLatin1String (fixed ? "Nbmodes" : kind == IqChoice::Sdr ? "Sdr" : "");
    }

    // il ricevitore gia' aperto dall'altro programma: si parte da quello, mai uno diverso preso da vecchie impostazioni
    void adopt (IqChoice& c, QVariantMap const& running, QSettings const& s)
    {
      if (running.value ("backend").toString ().isEmpty ()) return;
      c.kind = IqChoice::Sdr;
      c.backend = running["backend"].toString ();
      c.rate = running["rate"].toInt ();
      c.device = running["device"].toString ();
      if (c.backend == QLatin1String ("spyserver")) c.device.remove (iqreceivers::rateToken ());
      c.centerMHz = running["iqOutCenterHz"].toDouble () / 1e6;
      c.dllWindow = running["extioShowGui"].toBool ();
      double const ifHz = running["iqOutIfHz"].toDouble ();                 // voce 821
      c.tap = IfTapChoice::load (s, key (""), c.backend, c.device);
      c.tap.on = ifHz > 0;
      if (!c.tap.on) c.loMHz = running["iqOutLoHz"].toDouble () / 1e6;   // con la IF non c'e': resta quello salvato
      else
        {
          c.tap.ifMHz = ifHz / 1e6;
          c.tap.inverted = running["iqOutIfInverted"].toBool ();
        }
    }
  }

  IqChoice IqChoice::load (QSettings const& s, IqProgram program, bool fixed)
  {
    IqChoice c;
    bool const map65 = program == IqProgram::Map65;
    c.backend = s.value (key ("Backend"), c.backend).toString ();
    c.device = s.value (key ("Device/") + c.backend).toString ();
    c.rate = s.value (key ("Rate"), c.rate).toInt ();
    c.centerMHz = s.value (key ("CenterMHz"), map65 ? 144.125 : program == IqProgram::Mskmap ? 144.350 : 1296.090).toDouble ();
    c.loMHz = s.value (key ("LoMHz"), 0.0).toDouble ();
    c.dllWindow = s.value (key ("DllWindow"), false).toBool ();
    c.tap = IfTapChoice::load (s, key (""), c.backend, c.device);
    c.ask = s.value (key ("AskAtStart"), true).toBool ();
    if (s.value (key ("Kind")).toString () == QLatin1String ("sdr")) c.kind = Sdr;
    else if (map65 && !s.value ("Common/NetworkInput", true).toBool ()) c.kind = Card;
    c.loadPolarization (s, program, fixed);
    return c;
  }

  void IqChoice::loadPolarization (QSettings const& s, IqProgram program, bool fixed)
  {
    antennas = 0;
    swapped = s.value (polKey ("Swapped", kind, fixed), false).toBool ();
    if (program != IqProgram::Map65) antennas = qBound (0, s.value (polKey ("Receive", kind, fixed), 0).toInt (), int (Minus45));
    // aperto da NBMODES con due antenne: chi le ha accese la' le vuole anche qui
    else if (fixed || kind == Sdr) antennas = qBound (0, s.value (polKey ("Antennas", kind, fixed), fixed ? 1 : 0).toInt (), int (Cross));
    else if (s.value ("Common/Xpol", false).toBool ()) antennas = s.value ("Common/XpolX", false).toBool () ? Cross : Plus;
  }

  void IqChoice::saveCommon (QSettings& s) const
  {
    s.setValue ("Common/NetworkInput", kind == Network);
    s.setValue ("Common/Xpol", two ());
    if (two ()) s.setValue ("Common/XpolX", antennas == Cross);
  }

  void IqChoice::save (QSettings& s, IqProgram program, bool fixed) const
  {
    bool const map65 = program == IqProgram::Map65;
    s.setValue (key ("AskAtStart"), ask);
    if (canTwo)
      {
        s.setValue (polKey ("Swapped", kind, fixed), swapped);
        if (!map65) s.setValue (polKey ("Receive", kind, fixed), antennas);
        else if (fixed || kind == Sdr) s.setValue (polKey ("Antennas", kind, fixed), antennas);
      }
    if (fixed) return;
    s.setValue (key ("Kind"), kind == Sdr ? "sdr" : "own");
    if (kind == Sdr)
      {
        s.setValue (key ("Backend"), backend);
        s.setValue (key ("Device/") + backend, device);
        s.setValue (key ("Rate"), rate);
        s.setValue (key ("CenterMHz"), centerMHz);
        if (!tap.on) s.setValue (key ("LoMHz"), loMHz);
        s.setValue (key ("DllWindow"), dllWindow);
        tap.save (s, key (""), backend, device);
      }
    else if (map65)                            // le voci di sempre, quelle della finestra Setup
      saveCommon (s);
  }

  QVariantMap IqChoice::sdrConfig (QSettings const& s) const
  {
    QVariantMap c {{"backend", backend}, {"device", iqreceivers::deviceFor (backend, device, rate)}, {"rate", rate},
            {"centerHz", double (qRound64 ((centerMHz - loMHz) * 1e6))}, {"loOffsetHz", loMHz * 1e6},
            {"iqOutCenterHz", centerMHz * 1e6}, {"iqOutLoHz", loMHz * 1e6},
            {"dualPol", two () && iqreceivers::find (backend).two},
            {"extioSetRate", true}, {"extioShowGui", dllWindow}, {"controls", s.value (key ("Controls/") + backend).toMap ()}};
    if (tap.ifHz () > 0)                       // voce 821: centerMHz e' la frequenza della radio, il ricevitore sta sulla IF
      {
        c["centerHz"] = tap.ifHz ();
        c["loOffsetHz"] = c["iqOutLoHz"] = 0.0;
        c["iqOutIfHz"] = tap.ifHz ();
        c["iqOutIfInverted"] = tap.inverted;
      }
    return c;
  }

  // ---------------------------------------------------------------- IqSourceClient

  IqSourceClient::IqSourceClient (QString program, bool testMode, QObject * parent)
    : QObject {parent}
    , program_ {std::move (program)}
    , testMode_ {testMode}
  {
    retry_.setInterval (250);
    connect (&retry_, &QTimer::timeout, this, &IqSourceClient::tryAgain);
    connect (&socket_, &QLocalSocket::readyRead, this, &IqSourceClient::read);
    connect (&socket_, &QLocalSocket::connected, this, [this] {
        retry_.stop ();
        tries_ = 0;
        if (wanted_) send ({{"cmd", "open"}, {"config", QJsonObject::fromVariantMap (config_)}});
      });
    connect (&socket_, &QLocalSocket::disconnected, this, [this] {
        status_ = {};
        controls_ = {};
        running_.clear ();
        if (!wanted_) return;
        // la libreria del ricevitore si e' portata via il processo: due volte si riprova, poi lo si dice. Si ricomincia a contare
        // solo dopo un minuto buono: una che cade dopo qualche secondo di campioni ripartirebbe per sempre
        if (sending_.isValid () && sending_.elapsed () > 60000) restarts_ = 0;
        sending_.invalidate ();
        if (++restarts_ > 2) return fail (tr ("The program that reads the receiver closed by itself."));
        tries_ = 0;
        retry_.start ();
        Q_EMIT changed ();
      });
  }

  // il socket, chiudendosi, dice «disconnected» quando gli altri dati di qui non ci sono gia' piu': memoria rovinata all'uscita
  IqSourceClient::~IqSourceClient ()
  {
    socket_.disconnect (this);
    socket_.abort ();
  }

  QVariantMap IqSourceClient::running (int waitMs)
  {
    if (socket_.state () == QLocalSocket::UnconnectedState) socket_.connectToServer (iqlink::serverName (testMode_));
    if (!socket_.waitForConnected (waitMs)) {socket_.abort (); return {};}
    while (running_.isEmpty () && socket_.waitForReadyRead (waitMs)) read ();
    return running_;
  }

  void IqSourceClient::open (QVariantMap const& config)
  {
    config_ = config;
    wanted_ = true;
    restarts_ = 0;
    error_.clear ();
    if (socket_.state () == QLocalSocket::ConnectedState) return send ({{"cmd", "open"}, {"config", QJsonObject::fromVariantMap (config_)}});
    tries_ = 0;
    tryAgain ();
    if (socket_.state () != QLocalSocket::ConnectedState) retry_.start ();
  }

  void IqSourceClient::tryAgain ()
  {
    if (socket_.state () != QLocalSocket::UnconnectedState) return;
    // si avvia quando non c'e'; se due programmi lo avviano insieme ne resta uno (QLockFile) e ci si collega a quello. Dopo
    // qualche secondo di nuovo: poteva essere uno che stava finendo
    if (tries_ % 16 == 1 && !iqprograms::launch (program_, testMode_ ? QStringList {"--iq-source", "--test-mode"} : QStringList {"--iq-source"}))
      return fail (tr ("%1 did not start.").arg (QDir::toNativeSeparators (program_)));
    if (++tries_ > 120) return fail (tr ("The program that reads the receiver does not answer."));   // 30 s: PC vecchi, antivirus
    socket_.connectToServer (iqlink::serverName (testMode_));
  }

  void IqSourceClient::fail (QString const& text)
  {
    retry_.stop ();
    wanted_ = false;
    error_ = text;
    Q_EMIT failed (text);
    Q_EMIT changed ();
  }

  void IqSourceClient::close ()
  {
    wanted_ = false;
    retry_.stop ();
    socket_.disconnectFromServer ();
  }

  void IqSourceClient::setControl (QString const& id, int option)
  {
    send ({{"cmd", "control"}, {"id", id}, {"option", option}});
  }

  void IqSourceClient::send (QJsonObject const& o)
  {
    socket_.write (iqlink::line (o));
    socket_.flush ();
  }

  void IqSourceClient::read ()
  {
    while (socket_.canReadLine ())
      {
        auto const o = iqlink::parse (socket_.readLine ());
        auto const what = o["what"].toString ();
        if (what == QLatin1String ("running"))
          {
            running_ = o["config"].toObject ().toVariantMap ();
            // l'altro programma ha spostato il ricevitore: se il processo cade si richiede quello, non il nostro vecchio
            if (wanted_ && !running_.value ("backend").toString ().isEmpty ())
              {
                auto const two = config_["dualPol"];
                config_ = running_;
                config_["dualPol"] = two;
              }
          }
        else if (what == QLatin1String ("controls")) controls_ = o["list"].toArray ();
        else if (what == QLatin1String ("status"))
          {
            status_ = o;
            if (o["state"].toInt () == StateSending)
              {
                error_.clear ();
                if (!sending_.isValid ()) sending_.start ();
              }
          }
        else if (what == QLatin1String ("error"))
          {
            error_ = o["text"].toString ();
            if (wanted_) Q_EMIT failed (error_);
          }
        else if (what == QLatin1String ("warning") && status_["state"].toInt () != StateSending) error_ = o["text"].toString ();
      }
    Q_EMIT changed ();
  }

  // ---------------------------------------------------------------- IqSourceDialog

  IqSourceDialog::IqSourceDialog (QSettings * settings, IqProgram program, QString const& programDir, QString const& fixedSource,
                                  int fixedChannels, IqSourceClient * client, bool live, QWidget * parent)
    : QDialog {parent}
    , settings_ {settings}
    , program_ {program}
    , programDir_ {programDir}
    , fixed_ {fixedSource}
    , fixedChannels_ {fixedChannels}
    , client_ {client}
    , live_ {live}
  {
    bool const map65 = program_ == IqProgram::Map65;
    setObjectName (QStringLiteral ("nbmIqSourceDialog"));
    setWindowTitle (QLatin1String {nameOf (program_)} + QStringLiteral (" - ") + tr ("Source and polarization"));
    setWindowFlag (Qt::WindowContextHelpButtonHint, false);
    auto * all = new QVBoxLayout {this};
    auto const row = [] (QVBoxLayout * v) {
        auto * h = new QHBoxLayout;
        v->addLayout (h);
        return h;
      };
    auto const wrapped = [this] (char const * name, int lines) {
        auto * l = new QLabel;
        l->setObjectName (QLatin1String (name));
        l->setWordWrap (true);
        l->setOpenExternalLinks (true);
        l->setAlignment (Qt::AlignLeft | Qt::AlignTop);
        l->setMinimumHeight (lines * fontMetrics ().lineSpacing () + 2);
        return l;
      };
    auto const combo = [] (char const * name) {
        auto * c = new QComboBox;
        c->setObjectName (QLatin1String (name));
        new PopupOnlyCombo {c};
        return c;
      };

    auto * h = row (all);
    source_ = combo ("nbmSource");
    if (!fixed_.isEmpty ())
      {
        source_->addItem (fixed_, QLatin1String (networkKey));
        source_->setEnabled (false);
      }
    else
      {
        source_->addItem (tr ("Network: Linrad or another program"), QLatin1String (networkKey));
        if (map65) source_->addItem (tr ("Sound card (chosen in Setup)"), QLatin1String (cardKey));
        source_->insertSeparator (source_->count ());
#if !defined (Q_OS_WIN)
        QString const onlyWindows {"extio"};
#else
        QString const onlyWindows;
#endif
        for (auto const& r : iqreceivers::all ())
          if (r.shown && r.key != onlyWindows) source_->addItem (iqreceivers::labelOf (r.key), r.key);
      }
    h->addWidget (new QLabel {tr ("Source")});
    h->addWidget (source_, 1);

    receiverBox_ = new QGroupBox {tr ("Receiver")};
    all->addWidget (receiverBox_);
    auto * v = new QVBoxLayout {receiverBox_};
    h = row (v);
    deviceLabel_ = new QLabel;
    device_ = new QLineEdit;
    device_->setObjectName (QStringLiteral ("nbmDevice"));
    browse_ = new QPushButton {tr ("Browse…")};
    browse_->setAutoDefault (false);
    dllWindow_ = new QCheckBox {tr ("DLL window")};
    rate_ = combo ("nbmRate");
    rate_->setSizeAdjustPolicy (QComboBox::AdjustToContents);
    h->addWidget (deviceLabel_);
    h->addWidget (device_, 1);
    h->addWidget (browse_);
    h->addWidget (dllWindow_);
    h->addWidget (new QLabel {tr ("Sample rate")});
    h->addWidget (rate_);
    needs_ = wrapped ("nbmNeeds", 2);
    v->addWidget (needs_);
    // IC8TEM-Claude (29/12, voce 821): una volta sola per ogni DLL e per ogni ricevitore
    tap_ = new IfTapRow {[this] {if (!loading_) refresh ();}};
    v->addWidget (tap_);
    tapInfo_ = wrapped ("nbmTapInfo", 2);
    v->addWidget (tapInfo_);
    h = row (v);
    band_ = combo ("nbmBand");
    for (auto const& b : iqreceivers::bands ()) band_->addItem (QString {b.name}, QString {b.key});
    center_ = new QDoubleSpinBox;
    center_->setObjectName (QStringLiteral ("nbmCenter"));
    center_->setDecimals (3);
    center_->setSingleStep (0.005);
    lo_ = new QDoubleSpinBox;
    lo_->setObjectName (QStringLiteral ("nbmLo"));
    lo_->setRange (-6000, 50000);
    lo_->setDecimals (6);
    lo_->setToolTip (tr ("Frequency on the air minus frequency of the receiver: 116 for a 144 to 28 MHz transverter. 0 = no transverter"));
    for (auto * s : {center_, lo_}) s->setSuffix (QStringLiteral (" MHz"));
    if_ = new QLabel;
    h->addWidget (band_);
    centerLabel_ = new QLabel;
    h->addWidget (centerLabel_);
    h->addWidget (center_);
    loLabel_ = new QLabel {tr ("Transverter oscillator (0 = none)")};
    h->addWidget (loLabel_);
    h->addWidget (lo_);
    h->addWidget (if_);
    h->addStretch (1);

    auto * box = new QGroupBox {tr ("Polarization")};
    all->addWidget (box);
    v = new QVBoxLayout {box};
    h = row (v);
    antennas_ = combo ("nbmAntennas");
    antennas_->setSizeAdjustPolicy (QComboBox::AdjustToContents);
    firstLabel_ = new QLabel {tr ("First channel")};
    first_ = combo ("nbmFirst");
    first_->setSizeAdjustPolicy (QComboBox::AdjustToContents);
    h->addWidget (antennas_);
    h->addSpacing (12);
    h->addWidget (firstLabel_);
    h->addWidget (first_);
    h->addStretch (1);
    hint_ = wrapped ("nbmHint", 2);
    v->addWidget (hint_);

    controlsBox_ = new QGroupBox {tr ("Gain")};
    controlsBox_->setObjectName (QStringLiteral ("nbmControls"));
    controls_ = new IqControlsRow {[this] (QString const& id, int option, QString const& text) {
        auto const k = key ("Controls/") + client_->running (0).value ("backend").toString ();
        auto saved = settings_->value (k).toMap ();
        saved[id] = text;                      // il testo: con un altro ricevitore il numero sarebbe di un'altra voce
        settings_->setValue (k, saved);
        client_->setControl (id, option);
      }};
    (new QHBoxLayout {controlsBox_})->addWidget (controls_);
    controlsBox_->hide ();
    all->addWidget (controlsBox_);

    status_ = wrapped ("nbmStatus", live_ ? 2 : 1);
    status_->setMinimumWidth (620);
    all->addWidget (status_);
    h = row (all);
    ask_ = new QCheckBox {tr ("Show at every start")};
    ask_->setObjectName (QStringLiteral ("nbmAsk"));
    ask_->setToolTip (tr ("This window stays in the menu: File › Source and polarization"));
    start_ = new QPushButton {live_ ? tr ("Apply") : tr ("Start")};
    start_->setObjectName (QStringLiteral ("nbmStart"));
    start_->setDefault (true);
    auto * cancel = new QPushButton {live_ ? tr ("Close") : tr ("As last time")};
    cancel->setAutoDefault (false);
    if (!live_) cancel->setToolTip (tr ("Starts with the source of the last time"));
    h->addWidget (ask_);
    h->addStretch (1);
    h->addWidget (start_);
    h->addWidget (cancel);
    connect (start_, &QPushButton::clicked, this, &QDialog::accept);
    connect (cancel, &QPushButton::clicked, this, &QDialog::reject);

    connect (source_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {
        if (loading_) return;
        {
          QScopedValueRollback<bool> const guard {loading_, true};
          fillDevice ();
          IqChoice c;
          c.kind = kind ();
          c.loMHz = lo_->value ();
          c.loadPolarization (*settings_, program_, !fixed_.isEmpty ());
          // lo stesso che usa gia' l'altro programma: si parte da come sta, se no Start glielo sposterebbe
          if (c.kind == IqChoice::Sdr && client_)
            {
              auto const running = client_->running (live_ ? 0 : 100);
              if (running.value ("backend").toString () == backend_)
                {
                  adopt (c, running, *settings_);
                  fillReceiver (c);
                }
            }
          fillAntennas (c.antennas);
          refresh ();
          first_->setCurrentIndex (c.swapped ? 1 : 0);
        }
      });
    connect (band_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int i) {
        if (loading_ || i < 0) return;
        auto const& b = iqreceivers::bands ()[i];
        {
          QScopedValueRollback<bool> const guard {loading_, true};
          center_->setRange (b.from, b.to);
          center_->setValue (settings_->value (bandKey ("CenterMHz"), centreFor (program_, b)).toDouble ());
          lo_->setValue (settings_->value (bandKey ("LoMHz"), 0.0).toDouble ());
        }
        refresh ();
      });
    for (auto * s : {center_, lo_})
      connect (s, QOverload<double>::of (&QDoubleSpinBox::valueChanged), this, [this] {if (!loading_) refresh ();});
    connect (antennas_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {if (!loading_) refresh ();});
    connect (device_, &QLineEdit::textChanged, this, [this] {
        if (loading_) return;
        tap_->setReceiver (*settings_, key (""), backend_, device_->text (), true);
        refresh ();
      });
    connect (browse_, &QPushButton::clicked, this, [this] {
        auto const f = QFileDialog::getOpenFileName (this, source_->currentText (), device_->text (), tr ("DLL (*.dll *.so *.dylib)"));
        if (f.isEmpty ()) return;
        device_->setText (QDir::toNativeSeparators (f));
        tap_->setReceiver (*settings_, key (""), backend_, device_->text (), false);   // voce 821: un'altra DLL, un'altra risposta
        refresh ();
      });
    if (client_) connect (client_, &IqSourceClient::changed, this, [this] {
        refresh ();
        refreshControls ();
      });
    connect (this, &QDialog::accepted, this, [this] {
        if (receiverBox_->isHidden () || band_->currentIndex () < 0) return;
        settings_->setValue (bandKey ("CenterMHz"), center_->value ());
        if (!tap_->choice ().on) settings_->setValue (bandKey ("LoMHz"), lo_->value ());
      });
    fill (IqChoice::load (*settings_, program_, !fixed_.isEmpty ()));
    refreshControls ();
  }

  QString IqSourceDialog::bandKey (char const * what) const
  {
    return key ("Band/") + band_->currentData ().toString () + '/' + QLatin1String (what);
  }

  void IqSourceDialog::fill (IqChoice const& saved)
  {
    auto c = saved;
    if (client_ && fixed_.isEmpty () && c.kind == IqChoice::Sdr) adopt (c, client_->running (live_ ? 0 : 300), *settings_);
    QScopedValueRollback<bool> const guard {loading_, true};
    int const at = source_->findData (c.kind == IqChoice::Sdr ? c.backend : QString {c.kind == IqChoice::Card ? cardKey : networkKey});
    source_->setCurrentIndex (qMax (0, at));
    fillDevice ();
    fillReceiver (c);
    fillAntennas (c.antennas);
    ask_->setChecked (c.ask);
    refresh ();
    first_->setCurrentIndex (c.swapped ? 1 : 0);   // le sue due voci le mette refresh ()
  }

  void IqSourceDialog::fillReceiver (IqChoice const& c)
  {
    if (c.kind == IqChoice::Sdr && c.backend == backend_)
      {
        device_->setText (c.device.trimmed ());
        if (rate_->findData (c.rate) < 0 && rate_->isEnabled ()) rate_->addItem (rateText (c.rate), c.rate);
        if (rate_->isEnabled ()) rate_->setCurrentIndex (rate_->findData (c.rate));
        tap_->setReceiver (*settings_, key (""), backend_, device_->text (), false);
        tap_->set (c.tap);
      }
    int const band = iqreceivers::bandOf (c.centerMHz);
    band_->setCurrentIndex (band);
    if (band < 0) center_->setRange (0.1, 50000);
    else center_->setRange (iqreceivers::bands ()[band].from, iqreceivers::bands ()[band].to);
    center_->setValue (c.centerMHz);
    lo_->setValue (c.loMHz);
    dllWindow_->setChecked (c.dllWindow);
  }

  // campi del ricevitore scelto: ognuno ritrova il suo numero di serie, indirizzo o DLL
  void IqSourceDialog::fillDevice ()
  {
    if (!backend_.isEmpty ()) settings_->setValue (key ("Device/") + backend_, device_->text ().trimmed ());
    auto const r = iqreceivers::find (source_->currentData ().toString ());
    backend_ = r.key;
    if (backend_.isEmpty ()) return;
    device_->setText (settings_->value (key ("Device/") + backend_).toString ());
    rate_->clear ();
    for (int v : r.rates) rate_->addItem (rateText (v), v);
    rate_->setCurrentIndex (rate_->findData (iqreceivers::bestRate (r.rates)));
    rate_->setEnabled (r.rates.size () > 1);
    tap_->setReceiver (*settings_, key (""), backend_, device_->text (), false);
  }

  void IqSourceDialog::fillAntennas (int wanted)
  {
    // la rete puo' portare due canali (Linrad), la scheda di MAP65 anche; un ricevitore solo se ha due ingressi in passo
    bool const two = !fixed_.isEmpty () ? fixedChannels_ > 1 : backend_.isEmpty () || iqreceivers::find (backend_).two;
    antennas_->clear ();
    antennas_->addItem (tr ("One antenna"), 0);
    if (two && program_ == IqProgram::Map65)
      {
        antennas_->addItem (tr ("Two antennas: horizontal and vertical (+)"), int (IqChoice::Plus));
        antennas_->addItem (tr ("Two antennas: 45° and 135° (×)"), int (IqChoice::Cross));
      }
    else if (two)
      {
        antennas_->addItem (tr ("Two channels: receive the first"), int (IqChoice::First));
        antennas_->addItem (tr ("Two channels: receive the second"), int (IqChoice::Second));
        antennas_->addItem (tr ("Two channels: 45° (sum)"), int (IqChoice::Plus45));
        antennas_->addItem (tr ("Two channels: 135° (difference)"), int (IqChoice::Minus45));
      }
    antennas_->setCurrentIndex (qMax (0, antennas_->findData (wanted)));
    antennas_->setEnabled (two);
  }

  IqChoice::Kind IqSourceDialog::kind () const
  {
    auto const k = source_->currentData ().toString ();
    return k == QLatin1String (networkKey) ? IqChoice::Network : k == QLatin1String (cardKey) ? IqChoice::Card : IqChoice::Sdr;
  }

  IqChoice IqSourceDialog::choice () const
  {
    auto c = IqChoice::load (*settings_, program_, !fixed_.isEmpty ());
    if (fixed_.isEmpty ()) c.kind = kind ();
    c.canTwo = antennas_->isEnabled ();
    if (c.kind == IqChoice::Sdr && fixed_.isEmpty ())
      {
        c.backend = backend_;
        c.device = device_->text ().trimmed ();
        c.rate = rate_->currentData ().toInt ();
        c.centerMHz = center_->value ();
        c.loMHz = lo_->value ();
        c.dllWindow = dllWindow_->isChecked ();
        c.tap = tap_->choice ();
      }
    c.antennas = antennas_->currentData ().toInt ();
    c.swapped = first_->currentIndex () == 1;
    c.ask = ask_->isChecked ();
    return c;
  }

  void IqSourceDialog::refresh ()
  {
    using iqreceivers::Device;
    bool const map65 = program_ == IqProgram::Map65;
    auto const& r = iqreceivers::find (backend_);
    bool const sdr = !backend_.isEmpty (), file = r.device == Device::File;
    receiverBox_->setVisible (sdr);
    bool ok = true;
    if (sdr)
      {
        deviceLabel_->setText (file ? tr ("File or DLL") : r.device == Device::Card ? tr ("Sound card") : r.device == Device::Serial
                               ? (backend_ == QLatin1String ("soapy") ? tr ("Device") : tr ("Serial number")) : tr ("Address"));
        device_->setPlaceholderText (QCoreApplication::translate ("nbm::Map65Window", r.hint));
        browse_->setVisible (file);
        dllWindow_->setVisible (backend_ == QLatin1String ("extio"));
        auto const tap = tap_->choice ();
        tapInfo_->setVisible (tap.on);
        centerLabel_->setText (tap.on ? tr ("Frequency of the radio") : tr ("Centre"));
        for (auto * w : {static_cast<QWidget *> (loLabel_), static_cast<QWidget *> (lo_), static_cast<QWidget *> (if_)}) w->setVisible (!tap.on);
        double const ifHz = tap.on ? tap.ifHz () : double (qRound64 ((center_->value () - lo_->value ()) * 1e6));
        ok = ifHz > 0;
        if_->setText (ok ? tr ("receiver on %1").arg (mhz (ifHz)) : tr ("too high for this band"));
        if (backend_.startsWith (QLatin1String ("ic7610")))
          {
            // la sua I/Q e' centrata dov'e' la radio, e lo sa solo chi le parla col CAT: senza, spot sulla frequenza sbagliata
            ok = false;
            needs_->setText (tr ("The IC-7610 works from NBMODES, which reads its frequency: Tools › MAP65 / QMAP / MSKMAP from the SDR."));
          }
        else
          needs_->setText (iqneeds::check (backend_, device_->text (), ifHz, rate_->currentData ().toInt () / 2.0 - 46000.0,
                                           iqneeds::thisPc (programDir_)).text);
      }
    start_->setEnabled (ok);

    int const a = antennas_->currentData ().toInt ();
    bool const pair = map65 && a != IqChoice::One;
    firstLabel_->setVisible (pair);
    first_->setVisible (pair);
    QStringList const names = a == IqChoice::Cross ? QStringList {tr ("45°"), tr ("135°")} : QStringList {tr ("horizontal"), tr ("vertical")};
    if (first_->itemText (0) != names[0])
      {
        int const keep = qMax (0, first_->currentIndex ());
        first_->clear ();
        first_->addItems (names);
        first_->setCurrentIndex (keep);
      }
    QString hint;
    if (!antennas_->isEnabled ())
      hint = !fixed_.isEmpty () ? tr ("NBMODES is sending one channel. For two antennas choose them in NBMODES, Tools › MAP65 / QMAP / MSKMAP from the SDR.")
        : tr ("This receiver has one input. Two antennas need two inputs on the same clock: RSPduo, SoapySDR with two channels, HPSDR with two converters, a 4-channel sound card, or Linrad.");
    else if (pair)
      hint = tr ("MAP65 finds the polarization of every station by itself. If the two cables have different lengths use Find Delta Phi in the Tools menu.");
    else if (!map65 && a >= IqChoice::Plus45)
      hint = tr ("The two receive chains must have cables of the same length.");
    else if (backend_.isEmpty () && fixed_.isEmpty ())
      hint = map65 ? tr ("Choose two antennas only if the other program sends two channels.")
        : tr ("Used only when the other program sends two channels.");
    hint_->setText (hint);

    QString s = error_;
    tapInfo_->setText (IfTapRow::before (tap_->choice ()));
    if (client_ && sdr)
      {
        auto const st = client_->status ();
        // voce 821: aperto, quello che si e' letto davvero
        QList<int> items;
        for (auto const& i : st["tap"].toArray ()) items << i.toInt ();
        double const onIf = items.isEmpty () ? 0 : client_->running (0).value ("iqOutIfHz").toDouble ();
        if (onIf > 0 && onIf == tap_->choice ().ifHz ()) tapInfo_->setText (IfTapRow::line (items, onIf, st["center"].toDouble ()));
        if (!client_->error ().isEmpty ()) s = client_->error ();
        else if (!st.isEmpty ())
          switch (st["state"].toInt ())
            {
            case StateSending:
              s = tr ("Running: %1, %2, centre %3").arg (st["receiver"].toString (), rateText (st["rate"].toDouble ()), mhz (st["out"].toDouble ()));
              if (st["noise"].toDouble () != 0) s += tr (", noise %1 dB").arg (qRound (st["noise"].toDouble ()));
              break;
            case StateRateTooLow: s = tr ("This sample rate is too low: at least 96 kS/s."); break;
            case StateOutOfBand: s = tr ("Out of band: the receiver is on %1.").arg (mhz (st["center"].toDouble ())); break;
            case StateNoSamples: s = tr ("Waiting for the samples of the receiver…"); break;
            default: break;
            }
      }
    status_->setText (s);
  }

  void IqSourceDialog::showError (QString const& text)
  {
    error_ = text;
    refresh ();
  }

  void IqSourceDialog::refreshControls ()
  {
    if (!client_) return;
    QVector<IqControlsRow::Item> items;
    for (auto const& v : client_->controls ())
      {
        auto const o = v.toObject ();
        QStringList options;
        for (auto const& t : o["options"].toArray ()) options << t.toString ();
        items << IqControlsRow::Item {o["id"].toString (), o["label"].toString (), options, o["current"].toInt (-1)};
      }
    controls_->set (items);
    controlsBox_->setVisible (!items.isEmpty () && !backend_.isEmpty ());
  }

  // ---------------------------------------------------------------- IqSource

  namespace
  {
    QString nbmodesProgram (QString const& dir)
    {
      if (qEnvironmentVariableIsSet ("NBM_IQ_SOURCE_PROGRAM")) return qEnvironmentVariable ("NBM_IQ_SOURCE_PROGRAM");   // prove
#if defined (Q_OS_WIN)
      return QDir {dir}.filePath (QStringLiteral ("nbmodes.exe"));
#else
      return QDir {dir}.filePath (QStringLiteral ("nbmodes"));
#endif
    }
  }

  IqSource::IqSource (QString const& settingsFile, IqProgram program, QString const& programDir, bool testMode)
    : settings_ {settingsFile, QSettings::IniFormat}
    , program_ {program}
    , programDir_ {programDir}
    , client_ {nbmodesProgram (programDir), testMode}
  {
    auto const& launch = NbmIqLaunch::current ();
    if (!launch.active ()) return;
    fixed_ = launch.source.isEmpty () ? QStringLiteral ("NBMODES-IC8TEM") : QStringLiteral ("NBMODES-IC8TEM: ") + launch.source;
    fixedChannels_ = launch.channels;
  }

  // MAP65 chiudendosi riscrive ingresso e antenne con cui era partito: la scelta fatta intanto si scrive dopo di lui
  IqSource::~IqSource ()
  {
    if (!pending_) return;
    pending_->saveCommon (settings_);
    settings_.sync ();
  }

  void IqSource::start ()
  {
    starting_.reset (new QLockFile {iqprograms::startingFile (fileOf (program_))});
    starting_->setStaleLockTime (0);
    starting_->tryLock (200);
    bool const fixed = !fixed_.isEmpty ();
    now_ = IqChoice::load (settings_, program_, fixed);
    // voce 851 (30/12, IC8TEM: MSKMAP parte «Sempre 2 metri»): la finestra d'avvio propone i 2 m anche se l'altra volta era in 6 m.
    // Con la IF il centro lo da' la radio
    if (!fixed && program_ == IqProgram::Mskmap && !now_.tap.on && iqreceivers::bandOf (now_.centerMHz) != iqreceivers::bandOf (144.350))
      {
        settings_.setValue (key ("CenterMHz"), 144.350);
        settings_.setValue (key ("LoMHz"), 0.0);              // era il transverter di un'altra banda
        now_ = IqChoice::load (settings_, program_, fixed);
      }
    if (fixed) now_.kind = IqChoice::Network;
    else if (now_.kind == IqChoice::Sdr) adopt (now_, client_.running (300), settings_);
    if (now_.ask && !NbmIqLaunch::current ().quiet)
      {
        IqSourceDialog d {&settings_, program_, programDir_, fixed_, fixedChannels_, &client_, false};
        d.show ();
        d.raise ();                            // avviato da NBMODES o da uno script non deve restare dietro
        d.activateWindow ();
        if (d.exec () == QDialog::Accepted)
          {
            now_ = d.choice ();
            now_.save (settings_, program_, fixed);
          }
      }
    settings_.sync ();                         // adesso le legge la finestra principale, con un QSettings suo
    take (now_, true);
  }

  void IqSource::take (IqChoice const& c, bool first)
  {
    bool const fixed = !fixed_.isEmpty (), map65 = program_ == IqProgram::Map65;
    auto& pol = LinradPolarization::current ();
    if (map65) pol.swapped = c.two () && c.swapped;
    else pol.receive = c.antennas == IqChoice::Second ? LinradPolarization::Second : c.antennas == IqChoice::Plus45 ? LinradPolarization::Plus45
           : c.antennas == IqChoice::Minus45 ? LinradPolarization::Minus45 : LinradPolarization::First;
    if (first)
      {
        auto& launch = NbmIqLaunch::current ();
        bool const two = c.two () && (fixed ? fixedChannels_ > 1 : iqreceivers::find (c.backend).two);
        launch.twoAntennas = map65 && two;
        launch.crossed = c.antennas == IqChoice::Cross;
        if (!fixed && c.kind == IqChoice::Sdr)
          {
            launch.port = map65 ? iqlink::Map65Port : program_ == IqProgram::Mskmap ? iqlink::MskmapPort : iqlink::QmapPort;
            launch.source = iqreceivers::labelOf (c.backend);
            launch.own = true;
          }
      }
    if (!fixed && c.kind == IqChoice::Sdr) client_.open (c.sdrConfig (settings_));
    else if (!fixed) client_.close ();         // si era solo guardato se l'altro programma ne aveva uno aperto
  }

  void IqSource::attach (QMainWindow * window)
  {
    window_ = window;
    starting_.reset ();                        // da qui lo si riconosce dalla porta
    if (auto * menu = window->findChild<QMenu *> (QStringLiteral ("menuFile")))
      {
        auto * act = new QAction {tr ("Source and polarization…"), window};
        act->setObjectName (QStringLiteral ("nbmActSource"));
        connect (act, &QAction::triggered, this, [this] {showLive ({});});
        auto * before = menu->actions ().value (0);
        menu->insertAction (before, act);
        menu->insertSeparator (before);
      }
    connect (&client_, &IqSourceClient::failed, this, [this] (QString const& text) {showLive (text);});
    if (!client_.error ().isEmpty ()) showLive (client_.error ());
  }

  void IqSource::showLive (QString const& error)
  {
    if (!window_) return;
    if (!dialog_)
      {
        dialog_ = new IqSourceDialog {&settings_, program_, programDir_, fixed_, fixedChannels_, &client_, true, window_};
        dialog_->setAttribute (Qt::WA_DeleteOnClose);
        connect (dialog_.data (), &QDialog::accepted, this, [this] {
            auto const before = now_;
            now_ = dialog_->choice ();
            now_.save (settings_, program_, !fixed_.isEmpty ());
            pending_.reset (program_ == IqProgram::Map65 && fixed_.isEmpty () && now_.kind != IqChoice::Sdr ? new IqChoice (now_) : nullptr);
            // ingresso e numero di antenne si decidono all'avvio (memoria, thread della rete); il resto cambia subito
            bool const restart = fixed_.isEmpty () && now_.kind != before.kind;
            bool const antennas = program_ == IqProgram::Map65 && now_.antennas != before.antennas;
            if (restart || antennas)
              {
                auto text = tr ("The new source starts when you close and open the program again.");
                if (!restart) text = tr ("The new number of antennas starts when you close and open the program again.");
                now_ = before;
                QMetaObject::invokeMethod (this, [this, text] {showLive (text);}, Qt::QueuedConnection);
                return;
              }
            take (now_, false);
          });
      }
    if (!error.isEmpty ()) dialog_->showError (error);
    dialog_->show ();
    dialog_->raise ();
  }
}

#include "moc_NbmIqSource.cpp"
