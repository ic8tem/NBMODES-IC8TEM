// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, bozzetto KST approvato con le correzioni di IC8TEM: arancione per i messaggi verso di me, righe
// strette): vedi NbmKstDialog.hpp.
#include "NbmKstDialog.hpp"
#include "NbmMenuTips.hpp"
#include "NbmFsk441Seq.hpp"   // IC8TEM-Claude (11/12, voce 178): sked da KST
#include "NbmKstChat.hpp"   // per nbm::KstMessage
#include <QAction>
#include <QComboBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QTextCursor>
#include <QSplitter>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
  QColor const kForMeBg {0xF5, 0xA0, 0x40};    // arancione (IC8TEM 8/12)
  QColor const kQsoBg {0xFF, 0xF2, 0xA8};      // giallo: la stazione del QSO
  QColor const kDark {0x10, 0x10, 0x10};
  QColor const kMine {0x8A, 0x97, 0xA8};
  QColor const kGreen {0x27, 0xAE, 0x60};

  QColor airColor (nbm::KstAir a)
  {
    switch (a)
      {
      case nbm::KstAir::Now:        return QColor {0x8e, 0x44, 0xad};   // viola
      case nbm::KstAir::Soon:       return QColor {0xe7, 0x4c, 0x3c};   // rosso
      case nbm::KstAir::PlanNotAlt: return QColor {0xe6, 0x7e, 0x22};   // arancio
      default:                      return QColor {};
      }
  }

  QString airTip (nbm::KstAir a)
  {
    switch (a)
      {
      case nbm::KstAir::Now:        return QObject::tr ("aircraft in the common volume now");
      case nbm::KstAir::Soon:       return QObject::tr ("aircraft within 3 minutes");
      case nbm::KstAir::PlanNotAlt: return QObject::tr ("aircraft aligned with the path but not high enough");
      default:                      return {};
      }
  }

  // tabella a righe strette, senza griglia, come nel bozzetto
  void tight (QTableWidget * t)
  {
    t->setEditTriggers (QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior (QAbstractItemView::SelectRows);
    t->setSelectionMode (QAbstractItemView::SingleSelection);
    t->setShowGrid (false);
    t->setWordWrap (false);
    t->verticalHeader ()->setVisible (false);
    int const h = t->fontMetrics ().height () + 3;
    t->verticalHeader ()->setMinimumSectionSize (h);
    t->verticalHeader ()->setDefaultSectionSize (h);
    t->horizontalHeader ()->setHighlightSections (false);
  }

  QTableWidgetItem * cell (QString const& text)
  {
    return new QTableWidgetItem {text};
  }

  QTableWidgetItem * num (int v, bool show)
  {
    auto * it = new QTableWidgetItem;
    if (show) it->setData (Qt::DisplayRole, v);
    it->setTextAlignment (Qt::AlignRight | Qt::AlignVCenter);
    return it;
  }
}

namespace nbm
{
  KstDialog::KstDialog (QWidget * parent)
    : QDialog {parent}
  {
    setWindowTitle (tr ("KST chat"));
    setWindowFlag (Qt::Window, true);
    resize (1240, 620);

    // ---- in alto
    room_ = new QComboBox {this};
    room_->setToolTip (tr ("ON4KST room"));
    connect (room_, QOverload<int>::of (&QComboBox::activated), this, [this] (int i) {
        Q_EMIT roomChanged (room_->itemData (i).toString ());
      });
    dot_ = new QLabel {QStringLiteral ("●"), this};
    state_ = new QLabel {tr ("not connected"), this};
    state_->setStyleSheet ("color:#888;");
    distance_ = new QComboBox {this};
    distance_->addItem (tr ("any distance"), 0);
    for (int km : {500, 1000, 2000, 3000}) distance_->addItem (tr ("within %1 km").arg (km), km);
    distance_->setCurrentIndex (3);
    connect (distance_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int) {rebuildMessages ();});
    auto mkToggle = [this] (QString const& text, QString const& tip) {
        auto * b = new QPushButton {text, this};
        b->setCheckable (true);
        b->setToolTip (tip);
        return b;
      };
    fAll_ = mkToggle (tr ("All"), tr ("All messages of the room"));
    fMe_ = mkToggle (tr ("For me"), tr ("Only the messages addressed to you"));
    fQrv_ = mkToggle (tr ("Only QRV in this mode"), tr ("Only the messages that name the mode you are using"));
    fHideWorked_ = mkToggle (tr ("Hide worked"), tr ("Hide the stations already worked on this band"));
    fAll_->setChecked (true);
    auto pick = [this] (Filter f) {
        filter_ = f;
        fAll_->setChecked (f == Filter::All);
        fMe_->setChecked (f == Filter::ForMe);
        fQrv_->setChecked (f == Filter::QrvMode);
        if (f == Filter::ForMe) {unreadForMe_ = 0; updateBadge ();}
        rebuildMessages ();
      };
    connect (fAll_, &QPushButton::clicked, this, [pick] {pick (Filter::All);});
    connect (fMe_, &QPushButton::clicked, this, [pick] {pick (Filter::ForMe);});
    connect (fQrv_, &QPushButton::clicked, this, [pick] {pick (Filter::QrvMode);});
    connect (fHideWorked_, &QPushButton::toggled, this, [this] (bool) {rebuildMessages (); rebuildUsers ();});
    auto * more = new QToolButton {this};
    more->setText (QStringLiteral ("⋯"));
    more->setPopupMode (QToolButton::InstantPopup);
    auto * menu = new QMenu {more};
    auto * rawAct = nbm::named (menu->addAction (tr ("Show the server text")), "nbmActKstRaw");
    rawAct->setCheckable (true);
    connect (nbm::named (menu->addAction (tr ("Refresh the user list")), "nbmActKstRefresh"), &QAction::triggered, this, [this] {Q_EMIT refreshUsers ();});
    connect (nbm::named (menu->addAction (tr ("KST chat settings…")), "nbmActKstDlgSettings"), &QAction::triggered, this, [this] {Q_EMIT openSettings ();});
    more->setMenu (menu);

    auto * top = new QHBoxLayout;
    top->addWidget (new QLabel {QStringLiteral ("<b>%1</b>").arg (tr ("KST chat")), this});
    top->addWidget (room_);
    top->addWidget (dot_);
    top->addWidget (state_);
    top->addStretch (1);
    top->addWidget (distance_);
    top->addWidget (fAll_);
    top->addWidget (fMe_);
    top->addWidget (fQrv_);
    top->addWidget (fHideWorked_);
    top->addWidget (more);

    // ---- a sinistra: messaggi
    service_ = new QLabel {this};
    service_->setStyleSheet ("color:#7b8794;font-size:11px;");
    service_->setTextInteractionFlags (Qt::TextSelectableByMouse);
    messages_ = new QTableWidget {0, 6, this};
    messages_->setHorizontalHeaderLabels ({tr ("UTC"), tr ("From"), tr ("To"), tr ("Loc"), tr ("km"), tr ("Message")});
    tight (messages_);
    messages_->horizontalHeader ()->setStretchLastSection (true);
    connect (messages_, &QTableWidget::cellClicked, this, [this] (int row, int col) {
        auto * it = messages_->item (row, col == 2 ? 2 : 1);
        if (it && !it->text ().isEmpty () && it->text () != tr ("all")) selectStation (it->text ());
      });
    connect (messages_, &QTableWidget::cellDoubleClicked, this, [this] (int row, int) {
        auto * it = messages_->item (row, 1);
        if (!it) return;
        auto const* s = station (it->text ());
        Q_EMIT stationPicked (it->text (), s ? s->grid : QString {});
      });

    // ---- conversazione con la stazione scelta
    convTitle_ = new QLabel {tr ("Click a callsign to open the conversation"), this};
    convTitle_->setTextFormat (Qt::RichText);
    conv_ = new QPlainTextEdit {this};
    conv_->setReadOnly (true);
    conv_->setMaximumBlockCount (300);
    conv_->setFixedHeight (conv_->fontMetrics ().height () * 5 + 10);
    {
      QFont f {"Monospace"};
      f.setStyleHint (QFont::TypeWriter);
      conv_->setFont (f);
    }
    auto mkConv = [this] (QString const& text, QString const& tip) {
        auto * b = new QPushButton {text, this};
        b->setToolTip (tip);
        b->setEnabled (false);
        convButtons_ << b;
        return b;
      };
    auto * bDx = mkConv (tr ("Put in DX call"), tr ("DX call and locator of this station in NBMODES"));
    auto * bSked = mkConv (tr ("Sked?"), tr ("Prepare a sked request on your frequency and mode"));
    auto * bQrv = mkConv (tr ("QRV here"), tr ("Prepare a message with your frequency and mode"));
    auto * bRot = mkConv (tr ("Point the rotator"), tr ("Turn the antenna to this station"));
    auto * bAs = mkConv (tr ("Aircraft scatter"), tr ("Aircraft scatter windows towards this station"));
    auto * bWk = mkConv (tr ("Worked"), tr ("Mark this station as worked in this session"));
    auto * bSkip = mkConv (tr ("Skip"), tr ("Grey out this station for this session"));
    connect (bDx, &QPushButton::clicked, this, [this] {
        auto const* s = station (selected_);
        Q_EMIT stationPicked (selected_, s ? s->grid : QString {});
      });
    connect (bSked, &QPushButton::clicked, this, [this] {
        setRecipient (selected_);
        input_->setText (QStringLiteral ("sked? %1 %2").arg (freq_, mode_).simplified ());
        input_->setFocus ();
      });
    connect (bQrv, &QPushButton::clicked, this, [this] {
        setRecipient (selected_);
        input_->setText (QStringLiteral ("QRV %1 %2").arg (freq_, mode_).simplified ());
        input_->setFocus ();
      });
    connect (bRot, &QPushButton::clicked, this, [this] {
        auto const* s = station (selected_);
        if (s && s->distanceKm > 0) Q_EMIT pointRotator (int (s->azimuthDeg + 0.5), s->grid);
      });
    connect (bAs, &QPushButton::clicked, this, [this] {
        auto const* s = station (selected_);
        Q_EMIT aircraftScatter (selected_, s ? s->grid : QString {});
      });
    connect (bWk, &QPushButton::clicked, this, [this] {
        if (worked_.contains (selected_)) worked_.remove (selected_); else worked_.insert (selected_);
        skipped_.remove (selected_);
        rebuildUsers ();
        rebuildMessages ();
      });
    connect (bSkip, &QPushButton::clicked, this, [this] {
        if (skipped_.contains (selected_)) skipped_.remove (selected_); else skipped_.insert (selected_);
        rebuildUsers ();
        rebuildMessages ();
      });
    // IC8TEM-Claude (11/12, voce 178, proposta FSK441 17, IC8TEM: «sked da KST in un clic»): se l'ultimo messaggio della
    // stazione scelta e' una richiesta di sked («sked 144.370 FSK441 1st»), un pulsante la mette in NBMODES: DX call e
    // locatore, frequenza, modo, periodo di TX e sked (1st/2nd fisso, fine a tempo). Nella chat non parte niente
    skedGo_ = new QPushButton {this};
    skedGo_->setStyleSheet ("QPushButton{color:#000;background:#F5A040;font-weight:600;}");
    skedGo_->setToolTip (tr ("Sked request found in the last message of this station: one click sets DX call, frequency, "
                             "mode, Tx period and starts the sked in NBMODES (nothing is sent in the chat)"));
    skedGo_->hide ();
    connect (skedGo_, &QPushButton::clicked, this, [this] {
        auto const* s = station (selected_);
        Q_EMIT skedAccepted (selected_, s ? s->grid : QString {}, skedHz_, skedMode_, skedFirst_);
      });
    auto * convRow = new QHBoxLayout;
    for (auto * b : convButtons_) convRow->addWidget (b);
    convRow->addWidget (skedGo_);
    convRow->addStretch (1);
    auto * convBox = new QWidget {this};
    auto * cv = new QVBoxLayout {convBox};
    cv->setContentsMargins (0, 0, 0, 0);
    cv->setSpacing (3);
    cv->addWidget (convTitle_);
    cv->addWidget (conv_);
    cv->addLayout (convRow);

    auto * left = new QWidget {this};
    auto * lv = new QVBoxLayout {left};
    lv->setContentsMargins (0, 0, 0, 0);
    lv->setSpacing (3);
    lv->addWidget (service_);
    lv->addWidget (messages_, 1);
    lv->addWidget (convBox);

    // ---- a destra: utenti
    usersTitle_ = new QLabel {this};
    search_ = new QLineEdit {this};
    search_->setPlaceholderText (tr ("search callsign or locator"));
    search_->setClearButtonEnabled (true);
    connect (search_, &QLineEdit::textChanged, this, [this] {rebuildUsers ();});
    stations_ = new QTableWidget {0, 10, this};
    stations_->setHorizontalHeaderLabels ({QString {}, tr ("Callsign"), tr ("Name"), tr ("Loc"), tr ("km"), tr ("Az°"),
                                           QStringLiteral ("✈"), tr ("PSK"), tr ("Worked"), tr ("Last")});
    tight (stations_);
    stations_->setSortingEnabled (true);
    stations_->horizontalHeader ()->setSectionResizeMode (2, QHeaderView::Stretch);
    connect (stations_, &QTableWidget::cellClicked, this, [this] (int row, int) {
        if (auto * it = stations_->item (row, 1)) selectStation (it->text ());
      });
    connect (stations_, &QTableWidget::cellDoubleClicked, this, [this] (int row, int) {
        auto * it = stations_->item (row, 1);
        if (!it) return;
        auto const* s = station (it->text ());
        Q_EMIT stationPicked (it->text (), s ? s->grid : QString {});
      });
    auto * legend = new QLabel {QStringLiteral ("<span style='color:#8e44ad'>●</span> %1 · <span style='color:#e74c3c'>●</span> %2 · "
                                                "<span style='color:#27ae60'>■</span> %3 · %4")
                                  .arg (tr ("aircraft now"), tr ("within 3 min"), tr ("hears you on PSK Reporter"),
                                        tr ("red dot = away")), this};
    legend->setStyleSheet ("color:#7b8794;font-size:11px;");
    legend->setWordWrap (true);
    auto * right = new QWidget {this};
    auto * rv = new QVBoxLayout {right};
    rv->setContentsMargins (0, 0, 0, 0);
    rv->setSpacing (3);
    auto * rt = new QHBoxLayout;
    rt->addWidget (usersTitle_);
    rt->addWidget (search_, 1);
    rv->addLayout (rt);
    rv->addWidget (stations_, 1);
    rv->addWidget (legend);

    auto * split = new QSplitter {Qt::Horizontal, this};
    split->addWidget (left);
    split->addWidget (right);
    split->setStretchFactor (0, 3);
    split->setStretchFactor (1, 2);

    // ---- in basso: invio
    recipient_ = new QPushButton {this};
    recipient_->setToolTip (tr ("Directed message: click to send to everybody instead"));
    recipient_->hide ();
    connect (recipient_, &QPushButton::clicked, this, [this] {setRecipient ({});});
    input_ = new QLineEdit {this};
    input_->setPlaceholderText (tr ("Message, or a command starting with /"));
    auto * send = new QPushButton {tr ("Send"), this};
    send->setDefault (true);
    auto * toAll = new QPushButton {tr ("To all"), this};
    toAll->setToolTip (tr ("Send to the whole room, without a recipient"));
    connect (input_, &QLineEdit::returnPressed, this, [this] {onSend (false);});
    connect (send, &QPushButton::clicked, this, [this] {onSend (false);});
    connect (toAll, &QPushButton::clicked, this, [this] {onSend (true);});
    auto * row = new QHBoxLayout;
    row->addWidget (recipient_);
    row->addWidget (input_, 1);
    row->addWidget (send);
    row->addWidget (toAll);

    raw_ = new QPlainTextEdit {this};
    raw_->setReadOnly (true);
    raw_->setMaximumBlockCount (1000);
    raw_->setFixedHeight (120);
    raw_->hide ();
    connect (rawAct, &QAction::toggled, raw_, &QWidget::setVisible);

    auto * hint = new QLabel {tr ("Click a callsign = conversation · double click = DX call and locator in NBMODES"), this};
    hint->setStyleSheet ("color:#7b8794;font-size:11px;");

    auto * lay = new QVBoxLayout {this};
    lay->setSpacing (4);
    lay->addLayout (top);
    lay->addWidget (split, 1);
    lay->addLayout (row);
    lay->addWidget (raw_);
    lay->addWidget (hint);

    usersTimer_ = new QTimer {this};
    usersTimer_->setInterval (120000);   // come QLog: la tabella utenti si richiede a intervalli
    connect (usersTimer_, &QTimer::timeout, this, [this] {if (isVisible ()) Q_EMIT refreshUsers ();});
    usersTimer_->start ();
    rebuildUsers ();
    setState (tr ("not connected"));
  }

  KstStationRow const * KstDialog::station (QString const& call) const
  {
    auto const it = rows_.constFind (call);
    return it == rows_.constEnd () ? nullptr : &it.value ();
  }

  void KstDialog::setState (QString const& state, bool connected)
  {
    state_->setText (state);
    dot_->setStyleSheet (connected ? "color:#22c55e;" : "color:#ef4444;");
  }

  void KstDialog::setRooms (QList<QPair<QString, QString>> const& rooms, QString const& current)
  {
    room_->clear ();
    for (auto const& r : rooms) room_->addItem (r.second, r.first);
    room_->setCurrentIndex (qMax (0, room_->findData (current)));
  }

  void KstDialog::setOperating (QString const& freqMHz, QString const& mode, QString const& band,
                                QString const& myCall, QString const& dxCall)
  {
    bool const changed = dxCall != dxCall_ || band != band_ || mode != mode_;
    freq_ = freqMHz;
    mode_ = mode;
    band_ = band;
    myCall_ = myCall.toUpper ();
    dxCall_ = dxCall.toUpper ();
    fQrv_->setText (mode_.isEmpty () ? tr ("Only QRV in this mode") : tr ("Only QRV in %1").arg (mode_));
    if (changed) {rebuildMessages (); rebuildUsers ();}
  }

  void KstDialog::appendRaw (QString const& line)
  {
    raw_->appendPlainText (line);
  }

  void KstDialog::updateBadge ()
  {
    fMe_->setText (unreadForMe_ > 0 ? tr ("For me (%1)").arg (unreadForMe_) : tr ("For me"));
    fMe_->setStyleSheet (unreadForMe_ > 0 ? "QPushButton{color:#000;background:#F5A040;}" : QString {});
  }

  bool KstDialog::passes (Msg const& m) const
  {
    if (m.from.isEmpty ()) return false;
    bool const forMe = !myCall_.isEmpty () && m.to == myCall_;
    if (filter_ == Filter::ForMe && !forMe && m.from != myCall_) return false;
    if (filter_ == Filter::QrvMode && !forMe && !mode_.isEmpty ()
        && !m.text.contains (mode_, Qt::CaseInsensitive)) return false;
    auto const* s = station (m.from);
    int const maxKm = distance_->currentData ().toInt ();
    if (maxKm > 0 && s && s->distanceKm > maxKm && !forMe) return false;
    if (fHideWorked_->isChecked () && !forMe && s && (worked_.contains (m.from) || s->workedBands.contains (band_)))
      return false;
    return true;
  }

  void KstDialog::addRow (Msg const& m)
  {
    auto const* s = station (m.from);
    bool const forMe = !myCall_.isEmpty () && m.to == myCall_;
    bool const mine = !myCall_.isEmpty () && m.from == myCall_;
    bool const qso = !dxCall_.isEmpty () && (m.from == dxCall_ || (mine && m.to == dxCall_));
    bool const skip = skipped_.contains (m.from);
    int const r = messages_->rowCount ();
    messages_->insertRow (r);
    QList<QTableWidgetItem *> its {
      cell (m.utc.isValid () ? m.utc.toString ("HH:mm") : QString {}), cell (m.from),
      cell (m.to.isEmpty () ? tr ("all") : m.to), cell (s ? s->grid : QString {}),
      num (s ? int (s->distanceKm + 0.5) : 0, s && s->distanceKm > 0), cell (m.text)};
    its[1]->setToolTip (m.name);
    if (forMe) {QFont f = its[2]->font (); f.setBold (true); its[2]->setFont (f);}
    for (int c = 0; c < its.size (); ++c)
      {
        auto * it = its[c];
        if (forMe) {it->setBackground (kForMeBg); it->setForeground (kDark);}
        else if (qso) {it->setBackground (kQsoBg); it->setForeground (kDark);}
        else if (mine || skip) {it->setForeground (kMine); QFont f = it->font (); f.setItalic (mine); it->setFont (f);}
        messages_->setItem (r, c, it);
      }
  }

  void KstDialog::rebuildMessages ()
  {
    bool const atBottom = messages_->rowCount () == 0
      || messages_->verticalScrollBar ()->value () >= messages_->verticalScrollBar ()->maximum () - 2;
    messages_->setRowCount (0);
    for (auto const& m : all_) if (passes (m)) addRow (m);
    messages_->resizeColumnsToContents ();
    messages_->horizontalHeader ()->setStretchLastSection (true);
    if (atBottom) messages_->scrollToBottom ();
    refreshConversation ();
  }

  void KstDialog::appendMessage (KstMessage const& km)
  {
    if (km.from.isEmpty ())
      {
        // righe di servizio: una sola riga stretta sopra la tabella, l'elenco nel fumetto
        serviceLines_ << km.text;
        while (serviceLines_.size () > 30) serviceLines_.removeFirst ();
        service_->setText (QStringLiteral ("%1  %2").arg (QDateTime::currentDateTimeUtc ().toString ("HH:mm"), km.text));
        service_->setToolTip (serviceLines_.join ('\n'));
        return;
      }
    Msg m {km.utc, km.from, km.name, km.to, km.text};
    all_ << m;
    while (all_.size () > 2000) all_.removeFirst ();
    lastSeen_[m.from] = QDateTime::currentDateTimeUtc ();
    if (!myCall_.isEmpty () && m.to == myCall_ && filter_ != Filter::ForMe) {++unreadForMe_; updateBadge ();}
    if (passes (m))
      {
        bool const atBottom = messages_->verticalScrollBar ()->value () >= messages_->verticalScrollBar ()->maximum () - 2;
        addRow (m);
        if (messages_->rowCount () < 30) messages_->resizeColumnsToContents ();
        messages_->horizontalHeader ()->setStretchLastSection (true);
        if (atBottom) messages_->scrollToBottom ();
      }
    if (!selected_.isEmpty () && (m.from == selected_ || m.to == selected_)) refreshConversation ();
  }

  void KstDialog::setStations (QList<KstStationRow> const& rows)
  {
    rows_.clear ();
    for (auto const& r : rows) rows_.insert (r.call, r);
    rebuildUsers ();
    rebuildMessages ();
  }

  void KstDialog::updateStation (KstStationRow const& row)
  {
    rows_.insert (row.call, row);
    rebuildUsers ();
  }

  void KstDialog::updateStations (QList<KstStationRow> const& rows)
  {
    for (auto const& r : rows) rows_.insert (r.call, r);
    rebuildUsers ();
  }

  void KstDialog::rebuildUsers ()
  {
    auto const q = search_->text ().trimmed ().toUpper ();
    auto const now = QDateTime::currentDateTimeUtc ();
    stations_->setSortingEnabled (false);
    stations_->setRowCount (0);
    int present = 0;
    for (auto const& s : rows_)
      {
        if (!s.away) ++present;
        if (!q.isEmpty () && !s.call.contains (q) && !s.grid.startsWith (q) && !s.name.toUpper ().contains (q)) continue;
        bool const wk = worked_.contains (s.call) || s.workedBands.contains (band_);
        if (fHideWorked_->isChecked () && wk) continue;
        int const r = stations_->rowCount ();
        stations_->insertRow (r);
        auto * st = cell (QStringLiteral ("●"));
        st->setForeground (s.away ? QColor {0xef, 0x44, 0x44} : QColor {0x22, 0xc5, 0x5e});
        st->setToolTip (s.away ? tr ("away") : tr ("present"));
        auto * air = cell (s.air == KstAir::None ? QString {} : QStringLiteral ("●"));
        if (s.air != KstAir::None) {air->setForeground (airColor (s.air)); air->setToolTip (airTip (s.air));}
        air->setTextAlignment (Qt::AlignCenter);
        auto * psk = cell (s.psk ? QStringLiteral ("■") : QString {});
        if (s.psk) {psk->setForeground (kGreen); psk->setToolTip (tr ("on PSKReporter"));}
        psk->setTextAlignment (Qt::AlignCenter);
        QStringList bands = s.workedBands;
        if (worked_.contains (s.call) && !band_.isEmpty () && !bands.contains (band_)) bands << band_;
        auto * wkb = cell (bands.join (QStringLiteral (" · ")));
        wkb->setForeground (kGreen);
        wkb->setToolTip (tr ("bands already worked"));
        QString last;
        if (lastSeen_.contains (s.call)) last = tr ("%1 min").arg (lastSeen_.value (s.call).secsTo (now) / 60);
        if (s.away) last = last.isEmpty () ? tr ("away") : tr ("%1 (away)").arg (last);
        QList<QTableWidgetItem *> its {st, cell (s.call), cell (s.name), cell (s.grid),
                                       num (int (s.distanceKm + 0.5), s.distanceKm > 0),
                                       num (int (s.azimuthDeg + 0.5), s.distanceKm > 0), air, psk, wkb, cell (last)};
        bool const grey = s.away || skipped_.contains (s.call);
        for (int c = 0; c < its.size (); ++c)
          {
            if (grey && c != 0 && c != 6 && c != 7 && c != 8) its[c]->setForeground (kMine);
            if (c == 1 && s.call == dxCall_) {its[c]->setBackground (kQsoBg); its[c]->setForeground (kDark);}
            stations_->setItem (r, c, its[c]);
          }
      }
    stations_->setSortingEnabled (true);
    stations_->resizeColumnsToContents ();
    stations_->horizontalHeader ()->setSectionResizeMode (2, QHeaderView::Stretch);
    usersTitle_->setText (QStringLiteral ("<b>%1</b>").arg (tr ("Connected users (%1)").arg (present)));
  }

  void KstDialog::selectStation (QString const& call)
  {
    selected_ = call.toUpper ();
    for (auto * b : convButtons_) b->setEnabled (!selected_.isEmpty ());
    if (!selected_.isEmpty () && selected_ != myCall_) setRecipient (selected_);
    refreshConversation ();
  }

  void KstDialog::refreshConversation ()
  {
    if (selected_.isEmpty ()) return;
    auto const* s = station (selected_);
    QString title = QStringLiteral ("<b>%1</b>").arg (tr ("Conversation with %1").arg (selected_));
    if (s && !s->grid.isEmpty ()) title += QStringLiteral (" · %1").arg (s->grid);
    if (s && s->distanceKm > 0) title += QStringLiteral (" · %1 km · az %2°").arg (int (s->distanceKm + 0.5)).arg (int (s->azimuthDeg + 0.5));
    if (s && s->air != KstAir::None)
      title += QStringLiteral (" · <span style='color:%1'>● %2</span>").arg (airColor (s->air).name (), airTip (s->air));
    if (worked_.contains (selected_)) title += QStringLiteral (" · <span style='color:#27ae60'>%1</span>").arg (tr ("worked"));
    if (skipped_.contains (selected_)) title += QStringLiteral (" · <span style='color:#888'>%1</span>").arg (tr ("skipped"));
    convTitle_->setText (title);
    QStringList lines;
    for (auto const& m : all_)
      if (m.from == selected_ || m.to == selected_)
        lines << QStringLiteral ("%1 %2 > %3  %4").arg (m.utc.toString ("HH:mm"), m.from,
                                                        m.to.isEmpty () ? tr ("all") : m.to, m.text);
    while (lines.size () > 200) lines.removeFirst ();
    conv_->setPlainText (lines.join ('\n'));
    conv_->moveCursor (QTextCursor::End);
    refreshSkedButton ();
  }

  // IC8TEM-Claude (11/12, voce 178, proposta 17): l'ultimo messaggio della stazione scelta (a me o a tutti), se e' uno
  // sked riconoscibile
  void KstDialog::refreshSkedButton ()
  {
    if (!skedGo_) return;
    bool ok = false;
    qint64 const here = qint64 (freq_.toDouble () * 1e6 + 0.5);
    for (int i = all_.size () - 1; i >= 0; --i)
      {
        auto const& m = all_[i];
        if (m.from != selected_ || (!m.to.isEmpty () && m.to != myCall_)) continue;
        auto const k = fsk441::parseKstSked (m.text, here);
        if (k.ok)
          {
            ok = true;
            skedHz_ = k.dialHz;
            skedMode_ = k.mode;
            skedFirst_ = k.myFirst;
          }
        break;   // conta solo l'ultimo messaggio: uno sked vecchio superato da altri messaggi non si offre
      }
    skedGo_->setVisible (ok);
    if (!ok) return;
    QStringList parts;
    if (skedHz_ > 0) parts << QString::number (double (skedHz_) / 1e6, 'f', 3);
    parts << (skedMode_.isEmpty () ? mode_ : skedMode_);
    if (skedFirst_ >= 0) parts << (skedFirst_ ? tr ("me 1st") : tr ("me 2nd"));
    skedGo_->setText (tr ("Sked: %1").arg (parts.join (QStringLiteral (" · "))));
  }

  bool KstDialog::proposeText (QString const& to, QString const& text)
  {
    if (!input_->text ().trimmed ().isEmpty ()) return false;
    // (revisione) un messaggio a tutti non toglie il destinatario che l'operatore ha scelto: si propone piu' tardi
    if (to.isEmpty () && !to_.isEmpty ()) return false;
    setRecipient (to);
    input_->setText (text);
    input_->setToolTip (tr ("Ready to send: press Send (or Enter) to send it, or clear it"));
    return true;
  }

  void KstDialog::setRecipient (QString const& call)
  {
    to_ = call.toUpper ();
    recipient_->setVisible (!to_.isEmpty ());
    recipient_->setText (tr ("To: %1 ✕").arg (to_));
  }

  void KstDialog::onSend (bool toAll)
  {
    auto const t = input_->text ().trimmed ();
    if (t.isEmpty ()) return;
    if (t.startsWith ('/')) Q_EMIT sendCommand (t);
    else if (!toAll && !to_.isEmpty ()) Q_EMIT sendCommand (QStringLiteral ("/cq %1 %2").arg (to_, t));   // messaggio diretto ON4KST
    else Q_EMIT sendText (t);
    input_->clear ();
  }
}
