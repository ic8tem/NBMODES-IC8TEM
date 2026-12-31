// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmAddressedToMe.hpp"
#include "NbmMenuTips.hpp"
#include "widgets/NbmWideWatch.hpp"
#include "Decoder/decodedtext.h"
#include "widgets/NbmWideTabs.hpp"
#include "widgets/NbmMshvEngine.hpp"
#include "widgets/NbmWideModes.hpp"
#include "widgets/NbmNetLearn.hpp"
#include "widgets/NbmAppSettings.hpp"   // voce 461 (secondo giro): impostazioni nello stesso .ini del programma

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTableWidget>
#include <QTabWidget>
#include <QTimer>
#include <QMenu>
#include <QVBoxLayout>
#include <QSettings>
#include <QStyle>
#include <QSpinBox>
#include <algorithm>
#include <cmath>
#include <complex>
#include "Logger.hpp"
#include "qt_helpers.hpp"

#include "moc_NbmWideWatch.cpp"

namespace nbm
{
  QList<double> WideWatch::defaultDialsMHz ()
  {
    // FT8 standard e frequenze F/H usate dalle spedizioni (HF), come punto di partenza modificabile
    return {7.074, 7.056, 10.136, 10.131, 14.074, 14.090, 18.100, 18.095, 21.074, 21.091, 24.915, 24.911, 28.074, 28.091};
  }

  WideWatch::WideWatch (QWidget * parent)
    : QWidget {parent, Qt::Window}
  {
    setWindowTitle (tr ("HF wide listening (FT8/FT4 from the SDR)"));
    // IC8TEM-Claude (6/12, IC8TEM: «la finestra dei ping, pure con la schermata scura, rimane a sfondo chiaro»):
    // una QWidget finestra non e' QDialog/QMainWindow, il tema la riconosce da questa proprieta'
    setProperty ("nbmWindow", true);
    setAttribute (Qt::WA_StyledBackground);
    resize (900, 520);
    {
      // IC8TEM-Claude (11/12, voce 11): i pesi della N6 stanno in Reti-apprese.txt (nbm::n6Neuron, letti dalla finestra
      // principale all'avvio, vecchi pesi di QSettings compresi)
      // IC8TEM-Claude (5/12, T3 multimodo): il modo si ritrova all'avvio (prima ripartiva sempre in FT8); voce 829: loadUse
    }
    auto * v = new QVBoxLayout {this};
    uses_ = new WideTabs {this};
    v->addWidget (uses_);
    connect (uses_, &WideTabs::openMap65, this, &WideWatch::openMap65);
    freqRow_ = new QWidget {this};
    auto * row = new QHBoxLayout {freqRow_};
    row->setContentsMargins (0, 0, 0, 0);
    row->addWidget (new QLabel {tr ("Frequencies (MHz)"), this});
    edit_ = new QLineEdit {this};
    edit_->setToolTip (tr ("Comma separated dial frequencies in MHz; all must fall inside the SDR band. "
                           "A frequency can be followed by its modes, e.g. 14.074, 14.080 FT4, 14.090 FT8+FT4, 50.260 MSK144; "
                           "without a mode it uses the mode chosen on the right"));
    row->addWidget (edit_, 1);
    modeBox_ = new QComboBox {this};
    modeBox_->addItems ({"FT8", "FT4", "FT2", "FT8+FT4", "FT8+FT4+FT2"});   // IC8TEM-Claude (5/12, T3 multimodo)
    modeBox_->setToolTip (tr ("Mode of the channels without their own mode in the list. With two or three modes every "
                              "channel is decoded in each of them: the CPU load adds up (FT2 costs about twice FT8 or FT4)"));
    if (modeBox_->findText (mode_) < 0) modeBox_->addItem (mode_);   // es. "FT4+FT2" salvato a mano
    modeBox_->setCurrentText (mode_);
    row->addWidget (modeBox_);
    auto * apply = new QPushButton {tr ("Apply"), this};
    row->addWidget (apply);
    v->addWidget (freqRow_);
    bandWarn_ = new QLabel {this};
    bandWarn_->setObjectName ("nbmErrorBanner");
    bandWarn_->setWordWrap (true);
    bandWarn_->hide ();
    v->addWidget (bandWarn_);
    streamWarn_ = new QLabel {this};
    streamWarn_->setWordWrap (true);
    streamWarn_->hide ();
    v->addWidget (streamWarn_);
    // T2 (30/11): un intero segmento di banda a passi di 2,8 kHz (l'audio 200-3000 Hz di ogni canale
    // copre il passo), per scoprire le spedizioni fuori dalle frequenze standard
    segRow_ = new QWidget {this};
    auto * segAll = new QHBoxLayout {segRow_};
    segAll->setContentsMargins (0, 0, 0, 0);
    segPart_ = new QWidget {segRow_};          // voce 829: i segmenti sono tutti in HF
    auto * segRow = new QHBoxLayout {segPart_};
    segRow->setContentsMargins (0, 0, 0, 0);
    segRow->addWidget (new QLabel {tr ("Whole segment"), this});
    auto * segBox = new QComboBox {this};
    struct Seg {char const * name; double lo, hi;};
    static Seg const segs[] = {{"40 m  7.040-7.080", 7.040, 7.080}, {"30 m  10.130-10.145", 10.130, 10.145},
                               {"20 m  14.070-14.100", 14.070, 14.100}, {"17 m  18.090-18.110", 18.090, 18.110},
                               {"15 m  21.070-21.100", 21.070, 21.100}, {"12 m  24.905-24.925", 24.905, 24.925},
                               {"10 m  28.060-28.100", 28.060, 28.100}};
    for (auto const& g : segs) segBox->addItem (QString::fromLatin1 (g.name));
    segRow->addWidget (segBox);
    auto * fill = new QPushButton {tr ("Fill"), this};
    fill->setToolTip (tr ("Puts in the list one channel every 2.8 kHz over the whole segment; then press Apply. Channels the decoder cannot follow in time are skipped, the status line says how many"));
    segRow->addWidget (fill);
    // IC8TEM-Claude (20/12, IC8TEM: «cerca le frequenze di ft2, unisci con 144,177 e 432,177 e 1296,177»): le frequenze
    // di chiamata FT2 pronte (wide::ft2Frequencies), aggiunte al campo con il modo FT2
    segRow->addSpacing (12);
    segAll->addWidget (segPart_);
    segAll->addWidget (new QLabel {QStringLiteral ("FT2"), this});
    ft2Box_ = new QComboBox {this};            // voce 829: la riempie loadUse, con le bande della linguetta
    ft2Box_->setToolTip (tr ("FT2 calling frequencies (dial, USB). No IARU band plan lists them yet: they are the defaults "
                            "of Decodium (IU8LMC) and MSHV (LZ2HV). 40 m has two in use, 7.052 and 7.062"));
    segAll->addWidget (ft2Box_);
    auto * ft2Add = new QPushButton {tr ("Add"), this};
    ft2Add->setToolTip (tr ("Adds the chosen FT2 frequency to the list, with the FT2 mode; then press Apply"));
    segAll->addWidget (ft2Add);
    connect (ft2Add, &QPushButton::clicked, this, [this] {
        auto const& all = wide::ft2Frequencies ();
        int const i = ft2Box_->currentIndex () < 0 ? -1 : ft2Box_->currentData ().toInt ();
        if (i < 0 || i >= all.size ()) return;
        edit_->setText (wide::addChannel (edit_->text (), all[i].mhz, QStringLiteral ("FT2")));
        LOG_INFO ("Ascolto a banda larga: aggiunta la frequenza FT2 " << all[i].band << " " << all[i].mhz << " MHz");
      });
    segAll->addStretch (1);
    v->addWidget (segRow_);
    connect (fill, &QPushButton::clicked, this, [this, segBox] {
        auto const& g = segs[qBound (0, segBox->currentIndex (), int (sizeof segs / sizeof segs[0]) - 1)];
        QStringList t;
        for (double f = g.lo; f < g.hi - 0.0005; f += 0.0028) t << QString::number (f, 'f', 4);
        edit_->setText (t.join (", "));
        LOG_INFO ("Ascolto a banda larga: segmento " << g.name << ", " << t.size () << " canali");
      });
    // IC8TEM-Claude (12/12, voce 392, F14 di JTSkimmer): colonna Modo visibile (prima stava solo nascosta nella colonna UTC),
    // in fondo per non spostare le colonne che legge rowInfo
    table_ = new QTableWidget {0, 7, this};
    table_->setHorizontalHeaderLabels ({tr ("UTC"), tr ("MHz"), tr ("dB"), tr ("Audio Hz"), tr ("Message"), tr ("DXCC"), tr ("Mode")});
    table_->horizontalHeader ()->setSectionResizeMode (4, QHeaderView::Stretch);
    // IC8TEM-Claude (31/12, foto della 1.18): mai piu' stretta del titolo («Modo», «Modus» erano tagliati)
    auto const titled = [] (QTableWidget * t, int c, int width) {
        t->setColumnWidth (c, qMax (width, t->horizontalHeader ()->fontMetrics ().horizontalAdvance (t->horizontalHeaderItem (c)->text ()) + 16));
      };
    titled (table_, 6, fontMetrics ().horizontalAdvance (QStringLiteral ("FT8 ")) + 16);   // revisione: non ruba spazio al messaggio a 1024x768
    table_->setToolTip (tr ("Double click: tune the radio there and put the call in DX Call · right click: spot to the DX cluster · "
                            "red: a call to me, orange: Wanted, violet: new DXCC"));
    // IC8TEM-Claude (4/12, T2): elenco dei DX sentiti, un rigo per nominativo e banda, il piu' recente in cima
    heard_ = new QTableWidget {0, 9, this};
    heard_->setHorizontalHeaderLabels ({tr ("Call"), tr ("Band"), tr ("Mode"), tr ("MHz"), tr ("dB"), tr ("UTC"), tr ("Count"), tr ("DXCC"), tr ("New")});
    heard_->setToolTip (tr ("One row per call and band, the latest on top · double click: tune the radio there · right click: spot it (always with the confirmation window)"));
    {
      // larghezze fisse dal font (niente ResizeToContents: costa a ogni decodifica sui PC lenti); la colonna DXCC si allarga
      auto const fm = fontMetrics ();
      auto const w = [&fm] (QString const& t) {return fm.horizontalAdvance (t) + 16;};
      int const widths[] = {w ("WW9WWW/P"), w ("160m"), w ("FT8"), w ("28.0000"), w ("-24"), w ("000000"), w ("Count"), 0, w ("band")};
      for (int c = 0; c < 9; ++c) if (widths[c] > 0) titled (heard_, c, widths[c]);
      heard_->horizontalHeader ()->setSectionResizeMode (7, QHeaderView::Stretch);
    }
    // IC8TEM-Claude (16/12, voce 62 / T3, IC8TEM: «T3: la segnalazione DX multimodo… questo ci vorrebbe», poi «si», «solo
    // qua», «no», «solo pskrep»): scheda Segnalazioni DX, un rigo per DX con tutte le bande e i modi in cui si sente, dal
    // piu' importante (DXCC nuovo, banda nuova, modo nuovo, spedizione, Ricercato). Solo qui: niente suono, niente spot
    // automatici (PSK Reporter resta la casella di sotto). Il rigo esce dopo 15 minuti senza ascolto o dopo il QSO a log.
    dx_ = new QTableWidget {0, 7, this};
    dx_->setHorizontalHeaderLabels ({tr ("Why"), tr ("Call"), tr ("DXCC"), tr ("Heard on"), tr ("dB"), tr ("UTC"), tr ("CQ")});
    dx_->setToolTip (tr ("Only the DX worth a QSO, one row per station with every band and mode it is heard on, the most important "
                         "first: new DXCC, new band, new mode, DXpedition, Wanted. A row leaves after 15 minutes without hearing "
                         "the station or when the QSO is logged · double click: tune the radio there, in its mode (FT8/FT4) · "
                         "right click: spot it (always with the confirmation window)"));
    {
      auto const fm = fontMetrics ();
      auto const w = [&fm] (QString const& t) {return fm.horizontalAdvance (t) + 16;};
      int const widths[] = {w (tr ("new DXCC")), w ("WW9WWW/P"), 0, w ("20m FT8, 17m FT4, 15m FT8"), w ("-24"), w ("000000"), w (tr ("CQ"))};
      for (int c = 0; c < 7; ++c) if (widths[c] > 0) titled (dx_, c, widths[c]);
      dx_->horizontalHeader ()->setSectionResizeMode (2, QHeaderView::Stretch);
    }
    dxExpire_ = new QTimer {this};
    dxExpire_->setInterval (30000);
    connect (dxExpire_, &QTimer::timeout, this, [this] {expireDx ();});
    for (auto * t : {table_, heard_, dx_})
      {
        t->verticalHeader ()->hide ();
        t->verticalHeader ()->setDefaultSectionSize (fontMetrics ().height () + 6);
        t->setShowGrid (false);
        t->setEditTriggers (QAbstractItemView::NoEditTriggers);
        t->setSelectionBehavior (QAbstractItemView::SelectRows);
        t->setContextMenuPolicy (Qt::CustomContextMenu);
        connect (t, &QWidget::customContextMenuRequested, this, [this, t] (QPoint const& p) {contextMenu (t, p);});
        connect (t, &QTableWidget::cellDoubleClicked, this, [this, t] (int r, int) {
            RowInfo ri;
            rowInfo (t, r, ri);   // anche senza nominativo (messaggio libero) porta la radio li'
            if (ri.dialHz > 0) Q_EMIT tuneRequested (ri.dialHz, ri.audio, ri.call, ri.mode);
          });
      }
    tabs_ = new QTabWidget {this};
    tabs_->addTab (table_, tr ("All decodes"));
    tabs_->addTab (heard_, tr ("DX heard"));
    tabs_->addTab (dx_, tr ("DX alerts"));
    connect (tabs_, &QTabWidget::currentChanged, this, [this] (int) {if (dxDirty_) refreshDx ();});
    v->addWidget (tabs_, 1);
    status_ = new QLabel {this};
    status_->setObjectName ("nbmMuted");
    // IC8TEM-Claude (4/12, T2): segnalazione a PSK Reporter, spenta di serie; serve anche l'opzione di WSJT-X
    psk_ = new QCheckBox {tr ("Report these decodes to PSK Reporter"), this};
    psk_->setToolTip (tr ("Sends the decodes with a locator or a CQ to PSK Reporter, on their real frequency. "
                          "It also needs \"Enable PSK Reporter Spotting\" in Settings › Reporting. "
                          "Leave it off if the SDR frequency is not exact: the spots would be public and wrong."));
    connect (psk_, &QCheckBox::toggled, this, [this] (bool on) {Q_EMIT pskReportingChanged (on);});
    // IC8TEM-Claude (12/12, voce 392): avvisi della banda larga e «Pulisci» (JTSkimmer ha tutti e due)
    alerts_ = new QCheckBox {tr ("Alerts"), this};
    alerts_->setChecked (true);
    alerts_->setToolTip (tr ("New DXCC (desktop and Telegram notifications, with the rules of Settings › Notifications: at most once "
                             "every 10 minutes per country and band, together with Band Activity) and Wanted stations (status bar: "
                             "once every 10 minutes per station and band) also from these channels"));
    connect (alerts_, &QCheckBox::toggled, this, [this] (bool on) {Q_EMIT alertsChanged (on);});
    auto * clear = new QPushButton {tr ("Clear"), this};
    clear->setToolTip (tr ("Empties both lists"));
    connect (clear, &QPushButton::clicked, this, [this] {
        table_->setRowCount (0);
        heard_->setRowCount (0);
        board_.clear ();                    // voce 62 / T3
        dx_->setRowCount (0);
        decodes_ = 0;
        status_->setText (tr ("%1 channels, %2").arg (dials_.size ()).arg (modesText ()));
      });
    auto * bottom = new QHBoxLayout;
    bottom->addWidget (status_, 1);
    bottom->addWidget (alerts_);
    bottom->addWidget (psk_);
    bottom->addWidget (clear);
    v->addLayout (bottom);
    // IC8TEM-Claude (12/12, voce 393, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer, gruppo 2): uscite per gli altri
    // programmi, tutte spente di serie
    auto * feeds = new QHBoxLayout;
    feeds->addWidget (new QLabel {tr ("Send to other programs:"), this});
    feedUdp_ = new QCheckBox {tr ("UDP"), this};
    feedUdp_->setToolTip (tr ("Sends these decodes to the UDP server of Settings › Reporting (WSJT-X format, for GridTracker and loggers), "
                              "as a separate client «… - WIDE» with the channel frequency, so the radio frequency does not seem to change. "
                              "The client appears with the first wide decode; the extra UDP destinations do not get these lines"));
    feedAll_ = new QCheckBox {tr ("ALL_WIDE file"), this};
    feedAll_->setToolTip (tr ("Writes these decodes to ALL_WIDE_yyyymmdd.TXT (one file per day) next to ALL.TXT. "
                              "With many channels up to 100 MB a day: files older than 30 days are deleted"));
    feedServer_ = new QCheckBox {tr ("DX cluster server, port"), this};
    feedServer_->setToolTip (tr ("Telnet DX cluster server: «DX de» spots of the stations decoded here and by the radio, for N1MM+, "
                                 "DXLog, Log4OM… (connect the logger to 127.0.0.1 and this port). The same station on the same band "
                                 "is spotted at most every 5 minutes"));
    feedPort_ = new QSpinBox {this};
    feedPort_->setRange (1024, 65535);
    feedPort_->setValue (7300);
    feedLan_ = new QCheckBox {tr ("also from the network"), this};
    feedLan_->setToolTip (tr ("Also other computers of the local network can connect (Windows may ask to allow it in the firewall)"));
    for (auto * w : {static_cast<QWidget *> (feedUdp_), static_cast<QWidget *> (feedAll_), static_cast<QWidget *> (feedServer_),
                     static_cast<QWidget *> (feedPort_), static_cast<QWidget *> (feedLan_)})
      feeds->addWidget (w);
    feeds->addStretch (1);
    v->addLayout (feeds);
    for (auto * c : {feedUdp_, feedAll_, feedServer_, feedLan_})
      connect (c, &QCheckBox::toggled, this, [this] {Q_EMIT feedsChanged ();});
    connect (feedPort_, &QSpinBox::editingFinished, this, [this] {if (feedServer_->isChecked ()) Q_EMIT feedsChanged ();});
    connect (apply, &QPushButton::clicked, this, [this] {
        // IC8TEM-Claude (5/12, T3 multimodo): ogni frequenza puo' avere i suoi modi ("14.080 FT4")
        QList<double> d;
        QList<QStringList> m;
        QStringList ignored;
        wide::parseDials (edit_->text (), d, m, &ignored);
        // voce 829: un canale di un'altra linguetta avrebbe l'oscillatore sbagliato. Non si sposta da solo: lo si dice
        QStringList const foreign = wide::takeForeign (use (), d, m, uses_->loHz ());
        mode_ = modeBox_->currentText ();
        if (loHz_ != uses_->loHz ())
          {
            stale_ = true;
            ++gen_;
          }
        loHz_ = uses_->loHz ();
        wide::save (*nbm::appSettings (), use (), {d, modesToSave (d, m), mode_, loHz_});
        drafts_.remove (int (use ()));
        setChannels (d, m);
        if (!foreign.isEmpty ())
          {
            status_->setText (status_->text () + QStringLiteral (" · ") + tr ("for the other tab: %1").arg (foreign.join (QStringLiteral (", "))));
            LOG_INFO ("Ascolto a banda larga: canali dell'altra linguetta, non messi qui: " << foreign.join (QStringLiteral (", ")).toStdString ());
          }
        // IC8TEM-Claude (8/12, voce 22): quello che non e' una frequenza ne' un modo si dice, nel riquadro e nel registro
        if (!ignored.isEmpty ())
          {
            status_->setText (status_->text () + QStringLiteral (" · ") + tr ("not understood: %1").arg (ignored.join (QStringLiteral (", "))));
            LOG_INFO ("Ascolto a banda larga: testo non capito nel campo Frequenze: " << ignored.join (QStringLiteral (" | ")).toStdString ());
          }
        Q_EMIT dialsChanged (dials_, mode_);
      });
    uses_->setUse (wide::useFromKey (nbm::appSettings ()->value ("NBM/Wide/Tab").toString ()));
    loadUse ();
    connect (uses_, &WideTabs::useChanged, this, &WideWatch::useChosen);
  }

  wide::Use WideWatch::use () const {return uses_->use ();}

  // IC8TEM-Claude (29/12, voce 829): ogni linguetta ritrova i suoi canali, i suoi modi e il suo transverter. Gli elenchi delle
  // decodifiche restano: ogni riga ha la frequenza con cui e' stata ricevuta
  void WideWatch::loadUse ()
  {
    auto const u = shown_ = use ();
    bool const on = wide::listens (u);
    freqRow_->setVisible (on);
    segRow_->setVisible (on);
    segPart_->setVisible (u == wide::Use::Hf);
    psk_->setEnabled (u == wide::Use::Hf);   // a PSK Reporter vanno solo le righe da 1,8 a 30 MHz
    if (!on)
      {
        setChannels ({}, {});
        status_->clear ();
        return;
      }
    auto const c = wide::load (*nbm::appSettings (), u);
    auto const m = wide::parseModes (c.mode);
    mode_ = m.isEmpty () ? QStringLiteral ("FT8") : m.join ('+');   // forma normale: "FT8+FT4"
    if (modeBox_->findText (mode_) < 0) modeBox_->addItem (mode_);
    loHz_ = c.loHz;
    if (u == wide::Use::Vhf) uses_->setLoHz (loHz_);
    ft2Box_->clear ();
    auto const& all = wide::ft2Frequencies ();
    for (int i = 0; i < all.size (); ++i)
      {
        if (wide::useOf (all[i].mhz * 1e6, loHz_) != u) continue;
        ft2Box_->addItem (QStringLiteral ("%1  %2").arg (QString::fromLatin1 (all[i].band), wide::formatMHz (all[i].mhz * 1e6)), i);
        ft2Box_->setItemData (ft2Box_->count () - 1, tr ("Source: %1").arg (QString::fromLatin1 (all[i].source)), Qt::ToolTipRole);
      }
    ft2Box_->setCurrentIndex (std::max (0, ft2Box_->findText (u == wide::Use::Hf ? QStringLiteral ("20 m  14.084") : QStringLiteral ("2 m  144.177"))));
    setDialsHz (c.dialsHz);
    if (drafts_.contains (int (u)))
      {
        auto const w = drafts_.take (int (u));
        edit_->setText (w.text);
        modeBox_->setCurrentText (w.mode);
        if (u == wide::Use::Vhf) uses_->setLoHz (w.loHz);
      }
  }

  void WideWatch::useChosen ()
  {
    if (use () == shown_) return;
    if (wide::listens (shown_) && (edit_->text () != wide::formatDials (dials_, explicit_) || modeBox_->currentText () != mode_
                                   || (shown_ == wide::Use::Vhf && uses_->typedLoHz () != loHz_)))
      drafts_[int (shown_)] = {edit_->text (), modeBox_->currentText (), uses_->typedLoHz ()};
    nbm::appSettings ()->setValue ("NBM/Wide/Tab", wide::useKey (use ()));
    loadUse ();
    LOG_INFO ("Ascolto a banda larga: linguetta " << wide::useKey (use ()).toStdString () << ", " << dials_.size () << " canali, oscillatore "
              << qint64 (loHz_) << " Hz");
    Q_EMIT dialsChanged (dials_, mode_);
  }

  void WideWatch::setClash (QString const& text)
  {
    uses_->setClash (text);
    if (text.isEmpty ()) return;
    bandWarn_->clear ();
    bandWarn_->hide ();
    setStreamHealth (0, -1);
  }

  WideWatch::~WideWatch () = default;

  void WideWatch::setPskReporting (bool on)
  {
    QSignalBlocker block {psk_};
    psk_->setChecked (on);
  }

  bool WideWatch::pskReporting () const {return psk_->isChecked ();}

  void WideWatch::setAlerts (bool on)
  {
    QSignalBlocker block {alerts_};
    alerts_->setChecked (on);
  }

  bool WideWatch::alerts () const {return alerts_->isChecked ();}

  void WideWatch::setFeeds (Feeds const& f)
  {
    QSignalBlocker b1 {feedUdp_}, b2 {feedAll_}, b3 {feedServer_}, b4 {feedLan_}, b5 {feedPort_};
    feedUdp_->setChecked (f.udp);
    feedAll_->setChecked (f.allWide);
    feedServer_->setChecked (f.server);
    feedLan_->setChecked (f.lan);
    feedPort_->setValue (f.port);
  }

  WideWatch::Feeds WideWatch::feeds () const
  {
    Feeds f;
    f.udp = feedUdp_->isChecked ();
    f.allWide = feedAll_->isChecked ();
    f.server = feedServer_->isChecked ();
    f.lan = feedLan_->isChecked ();
    f.port = feedPort_->value ();
    return f;
  }

  void WideWatch::callGridOf (QString const& message, QString& call, QString& grid)
  {
    // IC8TEM-Claude (4/12, T2): "CQ CALL GRID", "CQ DX CALL GRID", "A CALL GRID", "A CALL -12" ...; i nominativi
    // abbreviati <...> non si segnalano; il locatore solo se e' un locatore vero (non RR73)
    call.clear ();
    grid.clear ();
    auto const w = message.simplified ().split (' ');
    if (w.size () < 2) return;
    static QRegularExpression const callRe {"^[A-Z0-9/]*[0-9][A-Z0-9/]*$"};
    static QRegularExpression const letterRe {"[A-Z]"};
    auto const isCall = [] (QString const& c) {
        return c.size () >= 3 && !c.startsWith ('<') && callRe.match (c).hasMatch () && letterRe.match (c).hasMatch ();
      };
    // "CQ DX CALL", "CQ POTA CALL GRID": se la seconda parola non e' un nominativo si prende la terza
    int const ci = w[0] == "CQ" && w.size () >= 3 && !isCall (w[1]) ? 2 : 1;
    auto const c = w.value (ci);
    // voce 844: «IZ0DZX JN61» (testo libero): la stazione e' IZ0DZX, non JN61. Il locatore resta vuoto: da un testo libero
    // non deve partire uno spot a PSK Reporter
    if (isLocatorWord (c) || (ci == 1 && w.size () == 2 && isLocatorOf (w[0], c)))   // voce 873: anche JN61FW
      {
        call = parseDecodedMessage (message.simplified ()).sender;
        return;
      }
    if (!isCall (c)) return;
    call = c;
    static QRegularExpression const gridRe {"^[A-R]{2}[0-9]{2}$"};
    auto const g = w.value (ci + 1);
    if (w.size () == ci + 2 && g != "RR73" && gridRe.match (g).hasMatch ()) grid = g;
  }

  bool WideWatch::rowInfo (QTableWidget * t, int r, RowInfo& out) const
  {
    if (!t || r < 0 || r >= t->rowCount ()) return false;
    auto const at = [t, r] (int c) {return t->item (r, c);};
    if (t == dx_)
      {
        // IC8TEM-Claude (16/12, voce 62 / T3): il DX dalla scheda, l'ascolto piu' importante (banda e modo)
        auto const * e = at (1) ? board_.find (at (1)->data (Qt::UserRole).toString ()) : nullptr;
        auto const * best = e ? e->bestSpot () : nullptr;
        if (!best) return false;
        auto const& s = *best;
        out.call = e->call;
        out.grid = e->grid;
        out.mode = s.mode;
        out.dialHz = s.dialHz;
        out.audio = s.audio;
        out.db = s.db;
        return true;
      }
    if (t == heard_)
      {
        if (!at (0) || !at (2) || !at (3) || !at (4)) return false;
        out.call = at (0)->text ();
        out.grid = at (0)->data (Qt::UserRole + 1).toString ();
        out.mode = at (2)->text ();
        out.dialHz = at (3)->data (Qt::UserRole).toDouble ();
        out.audio = at (3)->data (Qt::UserRole + 1).toInt ();
        out.db = at (4)->text ().toInt ();
      }
    else
      {
        if (!at (0) || !at (1) || !at (2) || !at (3) || !at (4)) return false;
        out.dialHz = at (1)->data (Qt::UserRole).toDouble ();
        if (out.dialHz <= 0) out.dialHz = at (1)->text ().toDouble () * 1e6;
        out.audio = at (3)->text ().toInt ();
        out.db = at (2)->text ().toInt ();
        out.mode = at (0)->data (Qt::UserRole).toString ();
        if (out.mode.isEmpty ()) out.mode = wide::parseModes (mode_).value (0, "FT8");   // IC8TEM-Claude (5/12, T3 multimodo): mai "FT8+FT4"
        callGridOf (at (4)->text (), out.call, out.grid);
      }
    return !out.call.isEmpty ();
  }

  void WideWatch::contextMenu (QTableWidget * t, QPoint const& p)
  {
    RowInfo ri;
    if (!rowInfo (t, t->rowAt (p.y ()), ri)) return;
    double const rf = ri.dialHz + ri.audio;
    QMenu m;
    auto * spot = nbm::named (m.addAction (tr ("Spot %1 to the DX cluster…").arg (ri.call)), "nbmActSpotCluster");
    QAction * dxs {nullptr};
    if (dxSummitEnabled && dxSummitEnabled ()) dxs = nbm::named (m.addAction (tr ("Spot %1 to DXSummit…").arg (ri.call)), "nbmActSpotSummit");
    auto * tune = nbm::named (m.addAction (tr ("Tune the radio there")), "nbmActWideTune");
    auto * got = m.exec (t->viewport ()->mapToGlobal (p));
    if (!got) return;
    if (got == spot || got == dxs) Q_EMIT spotRequested (rf, ri.call, ri.grid, ri.mode, ri.db, got == dxs);
    else if (got == tune) Q_EMIT tuneRequested (ri.dialHz, ri.audio, ri.call, ri.mode);
  }

  void WideWatch::updateHeard (QString const& call, QString const& grid, QString const& band, QString const& country,
                               bool newDxcc, bool newBand, bool newMode, QString const& utc, double dialHz, int audio, int db,
                               QString const& mode)
  {
    auto const key = call + '|' + band;
    int count = 1, best = db;
    QString keepGrid = grid;
    for (int r = 0; r < heard_->rowCount (); ++r)
      {
        auto * it = heard_->item (r, 0);
        if (!it || it->data (Qt::UserRole).toString () != key) continue;
        count = heard_->item (r, 6)->text ().toInt () + 1;
        best = std::max (db, heard_->item (r, 4)->text ().toInt ());
        if (keepGrid.isEmpty ()) keepGrid = it->data (Qt::UserRole + 1).toString ();
        heard_->removeRow (r);
        break;
      }
    double const rf = dialHz + audio;
    heard_->insertRow (0);
    QStringList const cols {call, band, mode, QString::number (rf / 1e6, 'f', 4), QString::number (best), utc.left (6),
                            QString::number (count), country,
                            newDxcc ? tr ("DXCC") : newBand ? tr ("band") : newMode ? tr ("mode") : QString {}};
    for (int c = 0; c < cols.size (); ++c)
      {
        auto * it = new QTableWidgetItem {cols[c]};
        if (newDxcc) it->setBackground (QColor {0xc0, 0x00, 0xc0, 60});
        else if (newBand) it->setBackground (QColor {0xc0, 0x00, 0xc0, 25});
        if (c == 0)
          {
            it->setData (Qt::UserRole, key);
            it->setData (Qt::UserRole + 1, keepGrid);
            if (!keepGrid.isEmpty ()) it->setToolTip (keepGrid);
          }
        if (c == 3)
          {
            it->setData (Qt::UserRole, dialHz);
            it->setData (Qt::UserRole + 1, audio);
          }
        heard_->setItem (0, c, it);
      }
    while (heard_->rowCount () > 300) heard_->removeRow (heard_->rowCount () - 1);
  }

  // i modi scritti a mano si ricordano per frequenza
  QStringList WideWatch::modesToSave (QList<double> const& d, QList<QStringList> const& explicitModes) const
  {
    QStringList out;
    for (int i = 0; i < d.size () && i < explicitModes.size (); ++i)
      if (!explicitModes[i].isEmpty ()) out << QString::number (d[i] / 1e6, 'f', 4) + '=' + explicitModes[i].join ('+');
    return out;
  }

  void WideWatch::setDialsHz (QList<double> const& d)
  {
    // IC8TEM-Claude (5/12, T3 multimodo): i modi delle frequenze vengono da quelli salvati all'ultimo Applica
    QStringList const saved = wide::load (*nbm::appSettings (), use ()).modes;
    QList<QStringList> m;
    for (double hz : d)
      {
        QString const key = QString::number (hz / 1e6, 'f', 4) + '=';
        QStringList modes;
        for (auto const& e : saved) if (e.startsWith (key)) modes = wide::parseModes (e.mid (key.size ()));
        m << modes;
      }
    setChannels (d, m);
  }

  void WideWatch::setChannels (QList<double> const& d, QList<QStringList> const& explicitModes)
  {
    bool const sameDials = d == dials_;
    dials_ = d;
    explicit_ = explicitModes;
    while (explicit_.size () < d.size ()) explicit_ << QStringList {};
    QStringList const def = wide::parseModes (mode_).isEmpty () ? QStringList {"FT8"} : wide::parseModes (mode_);
    chanModes_.clear ();
    lanes_.clear ();
    for (int i = 0; i < d.size (); ++i)
      {
        chanModes_ << (explicit_[i].isEmpty () ? def : explicit_[i]);
        for (auto const& m : chanModes_.last ())
          {
            Lane l;
            l.ch = i;
            l.mode = m;
            lanes_ << l;
          }
      }
    edit_->setText (wide::formatDials (d, explicit_));
    modeBox_->setCurrentText (mode_);
    jobs_.clear ();
    skipped_ = 0;
    status_->setText (tr ("%1 channels, %2").arg (d.size ()).arg (modesText ()));
    if (!sameDials)   // voce 115: gli indici sono cambiati, l'SDR ridice quali canali non riceve
      {
        ++gen_;
        stale_ = true;   // voce 829: fino ad allora l'audio in arrivo e' ancora quello dei canali di prima
        bandWarn_->clear ();
        bandWarn_->hide ();
      }
  }

  void WideWatch::setBandCheck (QList<int> const& outOfBand, double loRfHz, double hiRfHz, int centre, int gen)
  {
    // voce 829: la conferma di un elenco gia' cambiato, o di prima che il ricevitore passasse ad altri, non vale
    if (gen >= 0 && (gen != gen_ || !uses_->clash ().isEmpty ())) return;
    stale_ = false;
    QList<int> out;
    for (int i : outOfBand) if (i >= 0 && i < dials_.size ()) out << i;
    QString const t = wide::outOfBandWarning (dials_, out, loRfHz, hiRfHz, centre);   // voce 380: col TCI il DDS
    bandWarn_->setText (t.isEmpty () ? QString {} : QStringLiteral ("⚠ ") + t);
    bandWarn_->setVisible (!t.isEmpty ());
    if (!t.isEmpty ()) LOG_INFO ("Ascolto a banda larga: " << out.size () << " canali su " << dials_.size () << " fuori dalla banda dell'SDR");
  }

  QString WideWatch::bandWarning () const {return bandWarn_->text ();}

  // IC8TEM-Claude (11/12, voce 13, IC8TEM: «la rete OSSERVA … e CORREGGE DA SOLA»): l'operatore vede che cosa sta
  // succedendo al flusso I/Q mentre la correzione automatica lavora (prima la finestra restava muta e vuota)
  void WideWatch::setStreamHealth (int code, int otherRx)
  {
    QString t;
    switch (code)
      {
      case 1: t = tr ("I/Q stream: not connected, reconnecting by itself…"); break;
      case 2: t = tr ("I/Q stream: connected but no samples, restarting the stream…"); break;
      case 3: t = tr ("I/Q stream: the server sends receiver %1, not the chosen one").arg (otherRx + 1); break;
      case 4: t = tr ("I/Q stream: all samples are zero (is the SDR receiver on?)"); break;
      case 5: t = tr ("I/Q stream stopped after several attempts: close and reopen this window, or the SDR receive source, to try again"); break;
      default: break;
      }
    streamWarn_->setObjectName (code == 5 ? QStringLiteral ("nbmErrorBanner") : QString {});
    streamWarn_->setStyleSheet (code == 5 || t.isEmpty () ? QString {}
                                : QStringLiteral ("QLabel {background: #fff3c4; color: #5a4500; padding: 3px;}"));
    streamWarn_->style ()->unpolish (streamWarn_);
    streamWarn_->style ()->polish (streamWarn_);
    streamWarn_->setText (t.isEmpty () ? QString {} : QStringLiteral ("⚠ ") + t);
    streamWarn_->setVisible (!t.isEmpty ());
  }

  QString WideWatch::streamHealthText () const {return streamWarn_->text ();}

  QString WideWatch::modesText () const
  {
    QStringList all;
    for (auto const& m : chanModes_) all << m;
    QStringList const u = wide::parseModes (all.join ('+'));
    return u.isEmpty () ? mode_ : u.join ('+');
  }

  void WideWatch::addSamples (int index, QVector<short> const& x, qint64 utcMs)
  {
    if (stale_ || index < 0 || index >= dials_.size ()) return;
    // IC8TEM-Claude (5/12, T3 multimodo): lo stesso audio va in ogni corsia del canale, ognuna con il suo periodo
    for (auto& l : lanes_)
      {
        if (l.ch != index) continue;
        // voce 380: utcMs e' l'ora dell'ultimo campione; un blocco a cavallo di due periodi si taglia al confine
        wide::laneAddTimed (l.buf, l.period, l.mode, x, utcMs, [this, index, &l] (qint64 startMs, QVector<short> const& samples) {
            // IC8TEM-Claude (12/12, voce 392, revisione): periodo soprattutto muto = coperto dalla propria TX (la
            // sorgente SDR manda zeri, «Pausa in TX»): non si decodifica e non conta fra i saltati
            if (wide::digitalSilence (samples) > 0.5) return;
            Job job;
            job.index = index;
            job.dialHz = dials_.value (index);
            job.mode = l.mode;
            job.utc = QDateTime::fromMSecsSinceEpoch (startMs, Qt::UTC).toString ("hhmmss");
            job.samples = samples;
            job.queuedMs = QDateTime::currentMSecsSinceEpoch ();
            {
              // IC8TEM-Claude (11/12, voce 11): N6 sotto il tetto comune di CPU delle reti; spenta, il canale ha
              // p=0,5 e non si salta mai per la rete
              nbm::NetBudget::Scope n6Cpu {nbm::Net::N6};
              // voce 394: la N6 ha imparato gli spettri FT8/FT4: un periodo MSK144 (ping di pochi decimi) non si giudica
              if (n6Cpu.on () && job.mode != QLatin1String ("MSK144"))
                {
                  n6Features (job);
                  job.p = n6Score (job.x);
                  job.n6 = true;
                }
            }
            jobs_.enqueue (job);
            if (jobs_.size () > 2 * lanes_.size ())   // il decoder non sta al passo: si salta quello con meno probabilita' di segnale (N6)
              {
                int worst = 0;
                for (int i = 1; i < jobs_.size (); ++i) if (jobs_[i].p < jobs_[worst].p) worst = i;
                jobs_.removeAt (worst);
                ++skipped_;
                status_->setText (tr ("%1 channels, %2 - %3 periods skipped: too many channels for this PC").arg (dials_.size ()).arg (modesText ()).arg (skipped_));
              }
          });
      }
    if (current_ < 0) decodeNext ();
  }

  void WideWatch::decodeNext ()
  {
    // IC8TEM-Claude (5/12, T3 multimodo, revisione): un periodo rimasto in coda piu' di due dei suoi periodi non si
    // decodifica piu' (PC sovraccarico, specie con FT2 che riempie la coda quattro volte piu' di FT8): niente spot vecchi
    {
      qint64 const now = QDateTime::currentMSecsSinceEpoch ();
      for (int i = jobs_.size () - 1; i >= 0; --i)
        if (now - jobs_[i].queuedMs > 2 * wide::periodMs (jobs_[i].mode)) {jobs_.removeAt (i); ++skipped_;}
    }
    if (jobs_.isEmpty ()) {current_ = -1; return;}
    if (!engine_)
      {
        engine_ = new MshvEngine {this};
        engine_->setAllowMsk144 (true);   // IC8TEM-Claude (12/12, voce 394, F6): canali MSK144 (decoder di MSHV)
        connect (engine_.data (), &MshvEngine::decoded, this,
                 [this] (QString const& utc, double, int, int db, int df, QString const& msg, bool) {
                     // voce 394, revisione: i dB MSK144 di MSHV (da -4 a +24) sulla scala di WSJT-X, come il secondo canale
                     onDecoded (utc, cur_.mode == QLatin1String ("MSK144") ? MshvEngine::msk144DbToWsjtx (db) : db, df, msg);
                   });
        connect (engine_.data (), &MshvEngine::finished, this, [this] {
            // IC8TEM-Claude (23/12, voce 713): un periodo che MSHV non ha potuto decodificare conta fra i saltati e non insegna
            // alla rete che il canale e' vuoto (i pesi restano su disco)
            if (current_ >= 0) {if (curLost_) ++skipped_; else n6Learn (cur_, curDecodes_);}
            decodeNext ();
          });
        connect (engine_.data (), &MshvEngine::periodSkipped, this, [this] {curLost_ = true;});
      }
    // N6: prima i canali con piu' probabilita' di segnale; quelli quasi certamente vuoti si saltano se c'e' coda,
    // ma uno ogni cinque si decodifica lo stesso perche' la rete continui a imparare
    int best = 0;
    for (int i = 1; i < jobs_.size (); ++i) if (jobs_[i].p > jobs_[best].p) best = i;
    for (int i = jobs_.size () - 1; i >= 0 && jobs_.size () > lanes_.size (); --i)
      if (i != best && jobs_[i].n6 && nbm::n6Neuron ().skippable (jobs_[i].x) && (++n6Explore_ % 5) != 0)
        {
          jobs_.removeAt (i);
          if (i < best) --best;
          ++n6Dropped_;
        }
    cur_ = jobs_.takeAt (best);
    curDecodes_ = 0;
    curLost_ = false;
    current_ = cur_.index;
    // IC8TEM-Claude (4/12, T2): il modo del periodo, non quello attuale. (5/12, T3 multimodo): setMode solo la prima
    // volta (thread fermo); poi il modo lo cambia il motore quando il thread del periodo prima ha finito
    if (engine_->mode ().isEmpty ()) engine_->setMode (cur_.mode);
    engine_->setApScope (QString::number (cur_.dialHz, 'f', 0));        // IC8TEM-Claude (5/12, filtro a priori, revisione): a priori per canale
    engine_->setApDialHz (qint64 (cur_.dialHz));                         // 6/12: dai 50 MHz in su spento di serie, per canale
    engine_->decodePeriod (cur_.samples.constData (), cur_.samples.size (), cur_.utc, cur_.mode);
  }

  void WideWatch::n6Features (Job& job) const
  {
    // spettro medio a 5.86 Hz (FFT 2048 a 12 kHz) e persistenza nel tempo delle bande da 50 Hz tra 200 e 3000 Hz
    int const N = 2048;
    auto const& s = job.samples;
    int const frames = s.size () / N;
    job.x[0] = 1; job.x[1] = job.x[2] = job.x[3] = 0;
    if (frames < 8) return;
    int const b0 = 200 * N / 12000, b1 = 3000 * N / 12000;
    int const bandBins = 9;                                  // ~50 Hz, la larghezza di un segnale FT8
    int const nb = (b1 - b0) / bandBins;
    std::vector<double> avg (nb, 0.0);
    std::vector<std::vector<float>> perFrame (frames, std::vector<float> (nb, 0.f));
    std::vector<std::complex<double>> a (N);
    for (int f = 0; f < frames; ++f)
      {
        for (int i = 0; i < N; ++i)
          {
            double const win = 0.5 - 0.5 * std::cos (2 * M_PI * i / (N - 1));
            a[i] = {s[f * N + i] * win, 0.0};
          }
        // FFT radix-2 in loco
        for (int i = 1, j = 0; i < N; ++i)
          {
            int bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap (a[i], a[j]);
          }
        for (int len = 2; len <= N; len <<= 1)
          {
            std::complex<double> const wl {std::cos (-2 * M_PI / len), std::sin (-2 * M_PI / len)};
            for (int i = 0; i < N; i += len)
              {
                std::complex<double> w {1, 0};
                for (int k = 0; k < len / 2; ++k, w *= wl)
                  {
                    auto const u = a[i + k], v = a[i + k + len / 2] * w;
                    a[i + k] = u + v;
                    a[i + k + len / 2] = u - v;
                  }
              }
          }
        for (int b = 0; b < nb; ++b)
          {
            double e = 0;
            for (int k = 0; k < bandBins; ++k) e += std::norm (a[b0 + b * bandBins + k]);
            perFrame[f][b] = float (e);
            avg[b] += e;
          }
      }
    std::vector<double> sorted = avg;
    std::nth_element (sorted.begin (), sorted.begin () + nb / 2, sorted.end ());
    double const med = std::max (1e-9, sorted[nb / 2]);
    int occupied = 0, top = 0;
    double maxDb = 0;
    for (int b = 0; b < nb; ++b)
      {
        double const db = 10 * std::log10 (std::max (1e-9, avg[b]) / med);
        if (db > 2) ++occupied;
        if (db > maxDb) {maxDb = db; top = b;}
      }
    // persistenza: in quante finestre la banda piu' forte resta sopra il fondo (FT8 ~85%, un disturbo impulsivo poche)
    double const frameMed = med / frames;
    int on = 0;
    for (int f = 0; f < frames; ++f) if (perFrame[f][top] > 1.6 * frameMed) ++on;
    job.x[1] = float (occupied) / nb;
    job.x[2] = float (std::min (30.0, maxDb));
    job.x[3] = float (on) / frames;
  }

  // IC8TEM-Claude (11/12, voce 11, revisione): la piu' alta fra la rete imparata e quella di serie: con la coda piena
  // si toglie il canale con p piu' bassa, e pesi imparati male non devono far togliere un canale che i pesi di serie
  // avrebbero tenuto
  double WideWatch::n6Score (float const * x) const
  {
    auto const& n = nbm::n6Neuron ();
    return std::max (n.scoreLearned (x), n.scorePrior (x));
  }

  void WideWatch::n6Learn (Job const& job, int decodes)
  {
    if (!job.n6) return;     // canale non valutato (N6 spenta dal tetto di CPU)
    double p = 0;
    {
      nbm::NetBudget::Scope n6Cpu {nbm::Net::N6};
      if (!n6Cpu.on ()) return;
      p = n6Score (job.x);
      nbm::n6Neuron ().learn (job.x, decodes);
    }
    LOG_INFO ("N6 canale " << job.index << " " << job.mode << " p=" << p << " decodifiche=" << decodes << " occ=" << job.x[1] << " picco=" << job.x[2] << "dB pers=" << job.x[3]
               << " saltati=" << n6Dropped_);
  }

  void WideWatch::onDecoded (QString const& utc, int db, int df, QString const& message)
  {
    // IC8TEM-Claude (4/12, T2): dial e modo del periodo in decodifica (cur_), non dials_[current_]/mode_ che un Apply puo'
    // aver gia' cambiato: altrimenti i DX sentiti su 20 m finirebbero su PSK Reporter come sentiti sulla nuova banda
    if (current_ < 0 || cur_.dialHz <= 0) return;
    double const rf = cur_.dialHz;
    QString const mode = cur_.mode;
    QString const words = message.simplified ();
    // IC8TEM-Claude (7/12, voce 22): lo stesso segnale sentito anche dal canale vicino (passo 2,8 kHz) non si ripete
    if (dups_.seen (utc.left (6) + QLatin1Char {' '} + mode, words, rf + df)) return;
    auto const w = words.split (' ');
    QString call, grid, band;
    callGridOf (words, call, grid);
    bool newDxcc = false, newBand = false, newMode = false;
    // IC8TEM-Claude (4/12, T2): DXCC e novita' per la banda e il modo di questa finestra (prima: sempre FT8, senza banda)
    QString const country = countryOf && !call.isEmpty () ? countryOf (call, rf + df, mode, &band, &newDxcc, &newBand, &newMode) : QString {};
    // IC8TEM-Claude (12/12, voce 392, F14 di JTSkimmer): una chiamata a me (rosso) o un Ricercato (arancio) si vedono
    // subito anche qui, sopra il viola del DXCC nuovo. Il mio nominativo si confronta senza /P e prefissi (base)
    bool const toMe = myCall && nbm::addressedToMe (words, myCall ());   // voce 442
    bool const isWanted = !call.isEmpty () && wanted && wanted (call, country, grid);
    table_->insertRow (0);
    QStringList const cols {utc.left (6), QString::number (rf / 1e6, 'f', 3), QString::number (db), QString::number (df), words, country, mode};
    for (int c = 0; c < cols.size (); ++c)
      {
        auto * it = new QTableWidgetItem {cols[c]};
        if (toMe) {it->setBackground (nbm::toMeBackground ()); it->setForeground (Qt::black);}   // voce 442: rosso pieno
        else if (isWanted) it->setBackground (QColor {0xff, 0x99, 0x00, 80});
        else if (newDxcc) it->setBackground (QColor {0xc0, 0x00, 0xc0, 60});       // DXCC nuovo, come i colori delle decodifiche
        if (w.value (0) == "CQ") {QFont f = it->font (); f.setBold (true); it->setFont (f);}
        if (c == 0) it->setData (Qt::UserRole, mode);
        if (c == 1) it->setData (Qt::UserRole, rf);   // la dial esatta (i canali del segmento hanno 4 decimali)
        table_->setItem (0, c, it);
      }
    while (table_->rowCount () > 500) table_->removeRow (table_->rowCount () - 1);
    if (!call.isEmpty ()) updateHeard (call, grid, band, country, newDxcc, newBand, newMode, utc, rf, df, db, mode);
    // IC8TEM-Claude (16/12, voce 62 / T3): scheda Segnalazioni DX. Solo righe sicure (niente «?» ne' a priori), mai il mio
    // nominativo; newDxcc/newBand/newMode li da' countryOf solo per entita' conosciute (fra < > niente)
    if (!call.isEmpty () && !country.isEmpty () && dx::sureLine (words))
      {
        int flags = (newDxcc ? dx::NewDxcc : 0) | (newBand ? dx::NewBand : 0) | (newMode ? dx::NewMode : 0)
          | (isWanted ? dx::Wanted : 0);
        if (dxpedition && dxpedition (call, country, grid, band, mode)) flags |= dx::Dxpedition;
        bool mine = false;
        if (myCall)
          {
            auto const me = myCall ().trimmed ().toUpper ();
            mine = !me.isEmpty () && (call == me || call.split ('/').contains (me));
          }
        if (flags && !mine && board_.add (call, country, grid, band, mode, rf, df, db, utc.left (6),
                                          QDateTime::currentMSecsSinceEpoch (), flags, w.value (0) == "CQ"))
          {
            if (!dxExpire_->isActive ()) dxExpire_->start ();
            scheduleDxRefresh ();
          }
      }
    ++decodes_;
    ++curDecodes_;
    // IC8TEM-Claude (5/12, T3): i periodi saltati restano scritti (prima la decodifica dopo li cancellava)
    status_->setText (tr ("%1 channels, %2 · %3 decodes · last %4 on %5 MHz").arg (dials_.size ()).arg (modesText ()).arg (decodes_)
                      .arg (call).arg (rf / 1e6, 0, 'f', 3)
                      + (skipped_ > 0 ? tr (" · %1 periods skipped").arg (skipped_) : QString {}));
    Q_EMIT spotted (utc, rf + df, db, words, mode);
    Q_EMIT decodedRow (utc, rf, df, db, words, mode);     // voce 393
  }

  // IC8TEM-Claude (16/12, voce 62 / T3): ridisegnare 300 righe a ogni decodifica costerebbe sui PC vecchi (con 8 canali
  // arrivano circa 8 righe al secondo): al massimo una volta ogni 2 s, e solo se la scheda si vede (altrimenti quando la si apre)
  void WideWatch::scheduleDxRefresh ()
  {
    dxDirty_ = true;
    if (dxRefreshQueued_) return;
    dxRefreshQueued_ = true;
    QTimer::singleShot (2000, this, [this] {
        dxRefreshQueued_ = false;
        if (dxDirty_ && isVisible () && tabs_ && tabs_->currentWidget () == dx_) refreshDx ();
      });
  }

  void WideWatch::refreshDx ()
  {
    dxDirty_ = false;
    // la riga scelta resta scelta (per nominativo) quando la scheda si ridisegna
    QString keep;
    if (auto * it = dx_->item (dx_->currentRow (), 1)) keep = it->data (Qt::UserRole).toString ();
    auto const list = board_.sorted ();
    dx_->setUpdatesEnabled (false);
    dx_->setRowCount (list.size ());
    int keepRow = -1;
    for (int r = 0; r < list.size (); ++r)
      {
        auto const& e = *list[r];
        int const f = e.flags ();
        QStringList why;
        if (f & dx::NewDxcc) why << tr ("new DXCC");
        if (f & dx::NewBand) why << tr ("new band");
        if (f & dx::NewMode) why << tr ("new mode");
        if (f & dx::Dxpedition) why << tr ("DXpedition");
        if (f & dx::Wanted) why << tr ("Wanted");
        QStringList const cols {why.join (QStringLiteral (", ")), e.call, e.country, e.where (), QString::number (e.bestDb ()),
                                e.spots.front ().utc, e.cq () ? tr ("CQ") : QString {}};
        // colori come le altre due schede: viola DXCC nuovo (piu' chiaro per la banda), arancio Ricercato
        QColor bg;
        if (f & dx::NewDxcc) bg = QColor {0xc0, 0x00, 0xc0, 60};
        else if (f & dx::NewBand) bg = QColor {0xc0, 0x00, 0xc0, 25};
        else if (f & dx::NewMode) bg = QColor {0xc0, 0x00, 0xc0, 12};
        else if (f & dx::Dxpedition) bg = QColor {0x00, 0xa0, 0x00, 45};
        else if (f & dx::Wanted) bg = QColor {0xff, 0x99, 0x00, 80};
        for (int c = 0; c < cols.size (); ++c)
          {
            auto * it = dx_->item (r, c);
            if (!it) {it = new QTableWidgetItem; dx_->setItem (r, c, it);}
            it->setText (cols[c]);
            it->setBackground (bg);
            QFont font = it->font ();
            font.setBold (c == 1 && e.cq ());
            it->setFont (font);
            if (c == 1) it->setData (Qt::UserRole, e.call);
            if (c == 2) it->setToolTip (e.grid);     // revisione: anche vuoto, la riga puo' essere di un altro DX
          }
        if (e.call == keep) keepRow = r;
      }
    if (keepRow >= 0) dx_->setCurrentCell (keepRow, dx_->currentColumn () < 0 ? 0 : dx_->currentColumn ());
    dx_->setUpdatesEnabled (true);
  }

  void WideWatch::showEvent (QShowEvent * e)
  {
    QWidget::showEvent (e);
    if (dxDirty_ && tabs_ && tabs_->currentWidget () == dx_) refreshDx ();
  }

  void WideWatch::expireDx ()
  {
    if (board_.expire (QDateTime::currentMSecsSinceEpoch ()) > 0) scheduleDxRefresh ();
    if (board_.size () == 0) dxExpire_->stop ();
  }

  void WideWatch::reclassifyDx ()
  {
    if (!board_.size () || !countryOf) return;
    int const changed = board_.reclassify ([this] (dx::Entry const& e, dx::Spot const& s) {
        QString band;
        bool newDxcc = false, newBand = false, newMode = false;
        countryOf (e.call, s.dialHz + s.audio, s.mode, &band, &newDxcc, &newBand, &newMode);
        int f = (newDxcc ? dx::NewDxcc : 0) | (newBand ? dx::NewBand : 0) | (newMode ? dx::NewMode : 0);
        // Ricercati: l'elenco puo' aver perso la voce col QSO (removeLogged); spedizione: esce quando e' a log su banda e modo
        if (wanted && wanted (e.call, e.country, e.grid)) f |= dx::Wanted;
        if (dxpedition && dxpedition (e.call, e.country, e.grid, s.band, s.mode)) f |= dx::Dxpedition;
        return f;
      });
    if (changed) scheduleDxRefresh ();
    if (board_.size () == 0) dxExpire_->stop ();
  }
}
