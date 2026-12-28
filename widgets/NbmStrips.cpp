#include "NbmStrips.hpp"
#include "NbmPopupOnlyCombo.hpp"   // voce 407: le tendine della riga unica cambiano solo dall elenco aperto
#include "NbmMainMenu.hpp"         // voce 568: le voci del menu in orizzontale
#include "NbmHeaderFit.hpp"        // voce 478: cosa sta nella barra blu, secondo la larghezza
#include "NbmChoicePill.hpp"       // voce 656: showBandNow
#include "Logger.hpp"

#include <QAction>
#include <QCoreApplication>
#include <QMenu>
#include <QMenuBar>
#include <QResizeEvent>
#include <QTimer>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QAbstractItemView>
#include <QStandardItemModel>
#include <QRegularExpression>
#include <QStyle>
#include <QVBoxLayout>
#include <QFontMetrics>
#include <QEvent>
#include <QGuiApplication>
#include <QVector>

#include <algorithm>

namespace
{
  // larghezza della pillola dal testo (in grassetto, come quando e' scelta) e non dal minimo di 80 px dello stile:
  // pillole compatte come nel bozzetto anche quando la fascia va a capo
  int pillWidth (QPushButton const * b)
  {
    QFont f = b->font ();
    f.setBold (true);
    return QFontMetrics {f}.horizontalAdvance (b->text ().remove ('&')) + 22;   // voce 554: bordo e margine interno sono 18 px (NbmTheme.cpp); con 28 «Stato» andava a capo da solo a 1260 px
  }

  void fitPill (QPushButton * b)
  {
    b->setFixedWidth (pillWidth (b));
  }

  QPushButton * pill (QString const& text, QWidget * parent)
  {
    auto * b = new QPushButton {text, parent};
    b->setProperty ("nbmPill", true);
    b->setCheckable (true);
    b->setFocusPolicy (Qt::NoFocus);
    b->setCursor (Qt::PointingHandCursor);
    b->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
    fitPill (b);
    return b;
  }

  QWidget * separator (QWidget * parent)
  {
    auto * f = new QFrame {parent};
    f->setFrameShape (QFrame::VLine);
    f->setFixedHeight (18);
    return f;
  }

  QString bandLabel (QString t)
  {
    // "20m" -> "20 m", "70cm" -> "70 cm", "1.25cm" -> "1,25 cm"
    t = t.trimmed ();
    static QRegularExpression const re {"^([0-9.]+)\\s*(mm|cm|m)$"};
    auto const m = re.match (t);
    if (!m.hasMatch ()) return t;
    auto num = m.captured (1);
    num.replace ('.', ',');
    // IC8TEM-Claude (9/12, voce 45): in arabo, ebraico e urdu «160 m» usciva «m 160»; un segno LRM
    // invisibile davanti al numero lo tiene da sinistra a destra (il testo delle pillole non si rilegge)
    if (QGuiApplication::layoutDirection () == Qt::RightToLeft) num.prepend (QChar {0x200E});
    return num + ' ' + m.captured (2);
  }
}

namespace nbm
{
  TopBars::TopBars (QWidget * parent)
    : QWidget {parent}
  {
    auto * v = new QVBoxLayout {this};
    v->setContentsMargins (0, 0, 0, 0);
    v->setSpacing (0);

    // sinistra della barra: titolo e sottotitolo
    headerLeft_ = new QWidget;
    headerLeft_->setObjectName ("nbmHeader");
    headerLeft_->setAttribute (Qt::WA_StyledBackground);
    auto * h = new QHBoxLayout {headerLeft_};
    h->setContentsMargins (20, 8, 24, 8);
    h->setSpacing (16);
    auto * title = new QLabel {"NBMODES-IC8TEM", headerLeft_};
    title->setObjectName ("nbmTitle");
    title_ = title;
    auto tf = title->font ();
    tf.setBold (true);
    tf.setPointSizeF (tf.pointSizeF () * 1.6);
    title->setFont (tf);
    subtitle_ = new QLabel {tr ("narrow-band digital modes\nby Costantino IC8TEM"), headerLeft_};
    subtitle_->setObjectName ("nbmSubtitle");
    h->addWidget (title);
    h->addWidget (subtitle_);

    // destra della barra: "Apri spettro" e "Apri display MS"
    headerRight_ = new QWidget;
    headerRight_->setObjectName ("nbmHeader");
    headerRight_->setAttribute (Qt::WA_StyledBackground);
    auto * hr = new QHBoxLayout {headerRight_};
    hr->setContentsMargins (8, 8, 20, 8);
    hr->setSpacing (8);
    auto * spectrum = new QPushButton {tr ("Open spectrum"), headerRight_};
    auto * ms = new QPushButton {tr ("Open MS display"), headerRight_};
    spectrum->setToolTip (tr ("Open the wide spectrum and waterfall window"));
    ms->setToolTip (tr ("Open the meteor scatter display (pings and their decodes)"));
    for (auto * b : {spectrum, ms})
      {
        b->setFocusPolicy (Qt::NoFocus);
        b->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);   // mai accorciati da chi sta accanto (tendina dei profili)
      }
    connect (spectrum, &QPushButton::clicked, this, &TopBars::openSpectrum);
    connect (ms, &QPushButton::clicked, this, [this] {
        if (wspr_) Q_EMIT openSpotMap (); else Q_EMIT openMsDisplay ();
      });
    msButton_ = ms;
    hr->addWidget (spectrum);
    hr->addWidget (ms);

    auto strip = [this, v] (QString const& name, QString const& label) {
      auto * w = new QWidget {this};
      w->setObjectName (name);
      w->setAttribute (Qt::WA_StyledBackground);
      auto * l = new FlowLayout {w, 6, 6};   // va a capo se la finestra e' stretta
      l->setContentsMargins (20, 7, 20, 7);
      auto * lab = new QLabel {label, w};
      lab->setObjectName ("nbmStripLabel");
      lab->setMinimumWidth (48);
      l->addWidget (lab);
      stripLabels_ << lab;
      v->addWidget (w);
      return l;
    };
    modes_ = strip ("nbmModeStrip", tr ("Mode"));
    modes_->addStretch (1);
    bands_ = strip ("nbmBandStrip", tr ("Band"));
    bands_->addStretch (1);
    bands_->parentWidget ()->hide ();   // visibile solo con setBandSource ()
    // voce 407: «Stato» sta nelle fasce (in coda alle bande, o in fondo alla riga unica): nell'angolo della barra dei
    // menu finiva sotto il pulsante Fox/Hound, perche' quell'angolo non si ridispone da solo
    asideButton_ = pill (tr ("Status"), bands_->parentWidget ());
    asideButton_->setObjectName ("nbmStatusButton");
    asideButton_->setToolTip (tr ("On a small window the Status, Queues and lists and Receive options cards are folded to leave "
                                  "room to the decodes: this button shows them again."));
    asideButton_->hide ();
    asideButton_->installEventFilter (this);   // voce 478: il suo comparire cambia la misura dell'angolo della barra blu

    // voce 478 (IC8TEM 17/12): nell'angolo destro della barra blu, prima dei pulsanti: la pillola del profilo (la riempie
    // la finestra), le tendine Modo e Banda (solo con le righe nascoste) e «Stato». Tutto nascosto finche' non serve
    headerExtra_ = new QWidget {headerRight_};
    headerExtra_->setObjectName ("nbmHeaderExtra");
    extraLayout_ = new QHBoxLayout {headerExtra_};
    extraLayout_->setContentsMargins (0, 0, 0, 0);
    extraLayout_->setSpacing (8);
    profileSlot_ = new QWidget {headerLeft_};   // IC8TEM 17/12: «subito dopo il titolo», a sinistra, prima di ☰ Menu
    profileSlot_->setObjectName ("nbmProfileSlot");
    auto * ps = new QHBoxLayout {profileSlot_};
    ps->setContentsMargins (0, 0, 0, 0);
    ps->setSpacing (4);
    qobject_cast<QHBoxLayout *> (headerLeft_->layout ())->addWidget (profileSlot_);
    hdrModeLabel_ = new QLabel {tr ("Mode"), headerExtra_};
    hdrMode_ = makeCombo (headerExtra_, "nbmHeaderMode", modes_);
    hdrBandLabel_ = new QLabel {tr ("Band"), headerExtra_};
    hdrBand_ = makeCombo (headerExtra_, "nbmHeaderBand", bands_);
    hdrMode_->setToolTip (tr ("Mode: choose it from the list (the Mode row is hidden; show it again in View › Show the Mode and Band rows)"));
    hdrBand_->setToolTip (tr ("Band: choose it from the list (the Band row is hidden; show it again in View › Show the Mode and Band rows)"));
    extraLayout_->addWidget (hdrModeLabel_);
    extraLayout_->addWidget (hdrMode_);
    extraLayout_->addWidget (hdrBandLabel_);
    extraLayout_->addWidget (hdrBand_);
    for (auto * w : {static_cast<QWidget *> (profileSlot_), static_cast<QWidget *> (hdrModeLabel_), static_cast<QWidget *> (hdrMode_),
                     static_cast<QWidget *> (hdrBandLabel_), static_cast<QWidget *> (hdrBand_), headerExtra_})
      w->hide ();
    qobject_cast<QHBoxLayout *> (headerRight_->layout ())->insertWidget (0, headerExtra_);
    connect (asideButton_, &QPushButton::clicked, this, &TopBars::asideToggled);
  }

  void TopBars::addModeGroup (QList<QAction *> const& actions)
  {
    auto * parent = modes_->parentWidget ();
    int insertAt = modes_->count () - 1;        // prima dello stretch finale
    if (modeGroups_++ > 0) {separators_ << separator (parent); modes_->insertWidget (insertAt++, separators_.last ());}
    for (auto * a : actions)
      {
        if (!a) continue;
        auto * b = pill (a->text ().remove ('&'), parent);
        b->setToolTip (a->toolTip ());
        b->setChecked (a->isChecked ());
        b->setVisible (a->isVisible ());
        connect (b, &QPushButton::clicked, a, [a, b] {
            if (!a->isChecked ()) a->trigger ();
            b->setChecked (a->isChecked ());
          });
        connect (a, &QAction::toggled, b, &QPushButton::setChecked);
        connect (a, &QAction::changed, b, [a, b] { b->setVisible (a->isVisible ()); b->setEnabled (a->isEnabled ()); });
        modes_->insertWidget (insertAt++, b);
        modePills_.insert (b->text (), b);
        modeOrder_ << b->text ();
      }
  }

  void TopBars::addModeGroup (QList<ModeItem> const& items)
  {
    auto * parent = modes_->parentWidget ();
    int insertAt = modes_->count () - 1;
    if (modeGroups_++ > 0) {separators_ << separator (parent); modes_->insertWidget (insertAt++, separators_.last ());}
    for (auto const& it : items)
      {
        auto * a = it.second;
        if (a)
          {
            auto * b = pill (it.first, parent);
            b->setToolTip (a->toolTip ());
            b->setChecked (a->isChecked ());
            connect (b, &QPushButton::clicked, a, [a, b] {
                if (!a->isChecked ()) a->trigger ();
                b->setChecked (a->isChecked ());
              });
            connect (a, &QAction::toggled, b, &QPushButton::setChecked);
            connect (a, &QAction::changed, b, [a, b] { b->setEnabled (a->isEnabled ()); });
            modes_->insertWidget (insertAt++, b);
            modePills_.insert (it.first, b);
            modeOrder_ << it.first;
          }
        else
          {
            auto * b = pill (it.first, parent);
            b->setCheckable (false);
            b->setEnabled (false);
            b->setProperty ("nbmSoon", true);
            b->setToolTip (tr ("%1: coming in the next versions").arg (it.first));
            modes_->insertWidget (insertAt++, b);
            modePills_.insert (it.first, b);
            modeOrder_ << it.first;
          }
      }
  }

  void TopBars::addToggle (QString const& name, QAction * a)
  {
    if (!a) return;
    auto * parent = modes_->parentWidget ();
    int insertAt = modes_->count () - 1;
    if (modeGroups_++ > 0) {separators_ << separator (parent); modes_->insertWidget (insertAt++, separators_.last ());}
    auto * b = pill (name, parent);
    b->setObjectName (QStringLiteral ("nbmTogglePill_") + name);
    b->setToolTip (a->toolTip ());
    b->setChecked (a->isChecked ());
    connect (b, &QPushButton::clicked, a, [a, b] {
        a->trigger ();                     // acceso <-> spento
        b->setChecked (a->isChecked ());
      });
    connect (a, &QAction::toggled, b, &QPushButton::setChecked);
    modes_->insertWidget (insertAt, b);
  }

  void TopBars::setModeLocked (QString const& name, bool locked, QString const& tip)
  {
    auto * b = modePills_.value (name);
    if (!b || b->property ("nbmSoon").toBool ()) return;
    if (b->property ("nbmLocked").toBool () != locked)
      {
        b->setProperty ("nbmLocked", locked);
        b->style ()->unpolish (b);   // il selettore [nbmLocked="true"] vale solo dopo un nuovo polish
        b->style ()->polish (b);
        b->update ();
      }
    b->setToolTip (tip);
  }

  void TopBars::setHiddenModes (QStringList const& hidden)
  {
    for (auto it = modePills_.begin (); it != modePills_.end (); ++it)
      it.value ()->setVisible (!hidden.contains (it.key ()));
  }

  void TopBars::addModeHint ()
  {
    auto * parent = modes_->parentWidget ();
    auto * hint = new QLabel {parent};
    hint->setObjectName ("nbmStripHint");
    hint->setTextFormat (Qt::RichText);
    hint->setCursor (Qt::PointingHandCursor);
    hint->setToolTip (tr ("Choose which mode buttons appear here (like the Mode Switcher Buttons of MSHV).\n"
                          "Click, or View › Mode buttons."));
    hint->setText (modeHintHtml (side_));
    connect (hint, &QLabel::linkActivated, this, [this] (QString const&) {Q_EMIT openModeSettings ();});
    modes_->insertWidget (modes_->count () - 1, hint);
    modeHint_ = hint;
    if (side_) setSide (true);   // in colonna: testo corto «Scegli modi e bande»
  }

  void TopBars::adoptBandButtons (QList<QList<QPushButton *>> const& groups)
  {
    auto * parent = bands_->parentWidget ();
    // voce 478: le fasce si mostrano da applyRowsVisibility (con le righe nascoste dalle opzioni restano nascoste)
    int insertAt = bands_->count () - 1;
    bool first = true;
    for (auto const& g : groups)
      {
        if (!first) {separators_ << separator (parent); bands_->insertWidget (insertAt++, separators_.last ());}
        first = false;
        for (auto * b : g)
          {
            if (!b) continue;
            b->setParent (parent);
            b->setMinimumSize (0, 0);
            b->setMaximumSize (QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
            b->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
            b->setFocusPolicy (Qt::NoFocus);
            b->setCursor (Qt::PointingHandCursor);
            fitPill (b);
            bands_->insertWidget (insertAt++, b);
            b->installEventFilter (this);   // vedi eventFilter: bande nascoste dall'operatore
            if (hiddenBands_.contains (b->objectName ())) b->hide ();
          }
        bandGroups_ << g;
      }
    auto * hint = new QLabel {parent};
    hint->setObjectName ("nbmStripHint");
    hint->setTextFormat (Qt::RichText);
    hint->setCursor (Qt::PointingHandCursor);
    hint->setToolTip (tr ("Two sets of band buttons: HF (160 m - 70 cm, with 8 m and 4 m) or VHF/UHF (8 m - 1,25 cm),\n"
                          "switched in View › VHF / UHF Buttons. The frequency used on each band comes from\n"
                          "File › Settings › Frequencies (click here to open it)."));
    hint->setText (bandHintText ());
    connect (hint, &QLabel::linkActivated, this, [this] (QString const&) {Q_EMIT openBandSettings ();});
    bandHint_ = hint;
    bands_->addWidget (hint);
    hint->setVisible (!side_);
    if (asideAt_ == AsideAt::Bands) bands_->addWidget (asideButton_);   // voce 407
    applySideWidths ();
    bandRow_ = bandRowUsed ();   // voce 554
    placeAsideButton ();
    applyRowsVisibility ();
  }

  void TopBars::setBandSource (QComboBox * bands)
  {
    bandSource_ = bands;
    if (!bands) return;
    // (le fasce si mostrano da applyRowsVisibility)
    auto * m = bands->model ();
    connect (m, &QAbstractItemModel::modelReset, this, &TopBars::rebuildBands);
    connect (m, &QAbstractItemModel::rowsInserted, this, &TopBars::rebuildBands);
    connect (m, &QAbstractItemModel::rowsRemoved, this, &TopBars::rebuildBands);
    connect (m, &QAbstractItemModel::layoutChanged, this, &TopBars::rebuildBands);
    connect (bands, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int i) {
        for (int k = 0; k < bandPills_.size (); ++k) bandPills_[k]->setChecked (k == i);
      });
    rebuildBands ();
    applyRowsVisibility ();
  }

  void TopBars::rebuildBands ()
  {
    for (auto * b : bandPills_) b->deleteLater ();
    bandPills_.clear ();
    if (!bandSource_) return;
    auto * parent = bands_->parentWidget ();
    int const n = bandSource_->count ();
    for (int i = 0; i < n; ++i)
      {
        auto const text = bandSource_->itemText (i);
        if (text.trimmed ().isEmpty ()) continue;
        auto * b = pill (bandLabel (text), parent);
        b->setChecked (i == bandSource_->currentIndex ());
        connect (b, &QPushButton::clicked, this, [this, i] {
            if (!bandSource_) return;
            bandSource_->setCurrentIndex (i);
            Q_EMIT bandSource_->activated (i);
          });
        bands_->insertWidget (bands_->count () - 1, b);
        bandPills_ << b;
      }
    applySideWidths ();
    checkBandRow ();
  }

  void TopBars::setWsprLook (bool wspr)
  {
    wspr_ = wspr;
    if (msButton_) msButton_->setText (wspr ? tr ("Spot map") : tr ("Open MS display"));
    scheduleHeaderFit ();   // voce 478: il testo del pulsante cambia la misura dell angolo
    if (bandHint_) bandHint_->setText (wspr ? tr ("underlined orange = in the band hopping rotation")
                                            : bandHintText ());
  }

  QString TopBars::bandHintText () const
  {
    return QString {"<a href='bands' style='color:%1'>⚙ %2</a>"}
      .arg (linkColor_, tr ("Bands: View › VHF / UHF Buttons · frequencies: File › Settings › Frequencies").toHtmlEscaped ());
  }

  // IC8TEM-Claude (5/12, colonna destra): in alto «Modi: Vista › Pulsanti dei modi», in colonna il testo
  // corto «Scegli modi e bande»; colore dal tema (setLinkColor)
  QString TopBars::modeHintHtml (bool side) const
  {
    return QString {"<a href='modes' style='color:%1'>⚙ %2</a>"}
      .arg (linkColor_, (side ? tr ("Choose modes and bands") : tr ("Modes: View › Mode buttons")).toHtmlEscaped ());
  }

  QList<QPushButton *> TopBars::shownPills (FlowLayout * l) const
  {
    QList<QPushButton *> out;
    for (int i = 0; i < l->count (); ++i)
      if (auto * b = qobject_cast<QPushButton *> (l->itemAt (i)->widget ()))
        if (b != asideButton_ && !b->isHidden () && !b->property ("nbmSoon").toBool () && !b->objectName ().startsWith ("nbmTogglePill_"))
          out << b;
    return out;
  }

  int TopBars::pillsNeed () const
  {
    int need = 0;
    for (auto * l : {modes_, bands_})
      {
        if (l == bands_ && !bandRow_) continue;   // voce 554: riga nascosta
        int w = 40, n = 0;   // margini della fascia
        for (int i = 0; i < l->count (); ++i)
          {
            auto * it = l->itemAt (i)->widget ();
            if (!it || it == asideButton_ || it->isHidden () || it->objectName () == QLatin1String ("nbmStripHint")) continue;
            if (auto * b = qobject_cast<QPushButton *> (it))
              w += b->property ("nbmPill").toBool () ? pillWidth (b)
                  : std::max (b->minimumWidth (), std::min (b->sizeHint ().width (), b->maximumWidth ()));
            else w += std::max (it->minimumWidth (), it->sizeHint ().width ());
            ++n;
          }
        // voce 554: senza pulsanti di banda «Stato» sta in coda ai modi
        if (l == (bandRow_ ? bands_ : modes_) && !asideButton_->isHidden ()) {w += pillWidth (asideButton_); ++n;}
        need = std::max (need, w + 6 * std::max (0, n - 1));
      }
    return need;
  }

  bool TopBars::fillCombo (QComboBox * c, QList<QPushButton *> const& pills)
  {
    if (c->view ()->isVisible ()) return false;   // tendina aperta: non si tocca sotto il mouse
    bool same = c->count () == pills.size ();
    for (int i = 0; same && i < pills.size (); ++i) same = c->itemText (i) == pills[i]->text ();
    if (!same)
      {
        c->clear ();
        for (auto * b : pills) c->addItem (b->text ());
      }
    auto * model = qobject_cast<QStandardItemModel *> (c->model ());
    int current = -1;
    for (int i = 0; i < pills.size (); ++i)
      {
        if (model)
          if (auto * item = model->item (i))
            if (item->isEnabled () != pills[i]->isEnabled ()) item->setEnabled (pills[i]->isEnabled ());
        if (c->itemData (i, Qt::ToolTipRole).toString () != pills[i]->toolTip ()) c->setItemData (i, pills[i]->toolTip (), Qt::ToolTipRole);
        if (pills[i]->isChecked () || (selected_ && selected_ (pills[i]))) current = i;
      }
    if (c->currentIndex () != current) c->setCurrentIndex (current);
    // voce 656: una banda tolta non torna nell elenco nemmeno se e' quella in uso; la tendina chiusa dice comunque dove sei
    if (bandNow_ && (c == bandCombo_ || c == hdrBand_)) showBandNow (c, current < 0 ? bandNow_ () : QString {});
    return !same;
  }

  void TopBars::syncOneRow ()
  {
    // le tendine della riga unica e quelle della barra blu (voce 478) hanno gli stessi modi e le stesse bande delle pillole
    if (oneStrip_)
      {
        fillCombo (modeCombo_, shownPills (modes_));
        fillCombo (bandCombo_, shownPills (bands_));
        for (int i = 0; i < toggles_->count (); ++i)
          if (auto * copy = qobject_cast<QPushButton *> (toggles_->itemAt (i)->widget ()))
            if (auto * b = modes_->parentWidget ()->findChild<QPushButton *> (copy->property ("nbmPillName").toString ()))
              copy->setChecked (b->isChecked ());
      }
    if (hdrMode_ && hdrBand_)
      {
        bool const changed = fillCombo (hdrMode_, shownPills (modes_)) | fillCombo (hdrBand_, shownPills (bands_));
        hdrMode_->setEnabled (hdrMode_->count () > 0);
        hdrBand_->setEnabled (hdrBand_->count () > 0);
        if (changed && wantCombos_ && !rowsShown_) scheduleHeaderFit ();   // piu' o meno voci cambiano la larghezza
      }
  }

  // una tendina che cambia modo o banda facendo il clic della pillola giusta: le pillole restano il comando vero
  QComboBox * TopBars::makeCombo (QWidget * parent, char const * name, FlowLayout * pills)
  {
    auto * c = new QComboBox {parent};
    c->setObjectName (name);
    c->setFocusPolicy (Qt::StrongFocus);   // la rotella sopra, senza un clic, non cambia banda o modo (NbmWheelGuard)
    new PopupOnlyCombo {c};   // ... e nemmeno dopo un clic: ne rotella ne frecce, solo l elenco aperto (451, punto 3)
    c->setSizeAdjustPolicy (QComboBox::AdjustToContents);
    c->setMaxVisibleItems (30);
    connect (c, QOverload<int>::of (&QComboBox::activated), this, [this, c, pills] (int i) {
        auto const shown = shownPills (pills);
        if (i >= 0 && i < shown.size () && shown[i]->text () == c->itemText (i)) shown[i]->click ();
        c->clearFocus ();   // scelta fatta: la rotella torna a non toccarla
        syncOneRow ();
      });
    return c;
  }

  void TopBars::setOneRow (bool on)
  {
    if (on == oneRow_) return;
    auto * v = qobject_cast<QVBoxLayout *> (layout ());
    if (!v) return;
    if (on && !oneStrip_)
      {
        oneStrip_ = new QWidget {this};
        oneStrip_->setObjectName ("nbmModeStrip");   // stesso aspetto delle fasce
        oneStrip_->setAttribute (Qt::WA_StyledBackground);
        oneLayout_ = new QHBoxLayout {oneStrip_};
        oneLayout_->setContentsMargins (20, 4, 20, 4);
        oneLayout_->setSpacing (8);
        auto combo = [this] (QString const& label, char const * name, FlowLayout * pills) {
            auto * lab = new QLabel {label, oneStrip_};
            lab->setObjectName ("nbmStripLabel");
            oneLayout_->addWidget (lab);
            if (pills == bands_) bandComboLabel_ = lab;   // voce 554
            auto * c = makeCombo (oneStrip_, name, pills);
            oneLayout_->addWidget (c);
            return c;
          };
        modeCombo_ = combo (tr ("Mode"), "nbmOneRowMode", modes_);
        bandCombo_ = combo (tr ("Band"), "nbmOneRowBand", bands_);
        toggles_ = new QHBoxLayout;
        toggles_->setSpacing (6);
        oneLayout_->addLayout (toggles_);
        oneLayout_->addStretch (1);
        // le pillole che si accendono e si spengono (non modi): una copia che fa il loro clic
        for (auto * b : modes_->parentWidget ()->findChildren<QPushButton *> ())
          if (b->objectName ().startsWith ("nbmTogglePill_"))
            {
              auto * copy = pill (b->text (), oneStrip_);
              copy->setToolTip (b->toolTip ());
              copy->setProperty ("nbmPillName", b->objectName ());
              connect (copy, &QPushButton::clicked, b, [this, b] {b->click (); syncOneRow ();});
              toggles_->addWidget (copy);
            }
        v->insertWidget (0, oneStrip_);
      }
    oneRow_ = on;
    placeAsideButton ();
    applyRowsVisibility ();
    if (on) syncOneRow ();
    updateGeometry ();
  }

  // il pulsante «Stato» sta in coda alle bande, in fondo alla riga unica o, con le righe nascoste, nella barra blu
  void TopBars::placeAsideButton ()
  {
    AsideAt const want = !rowsShown_ ? AsideAt::Header : (oneRow_ ? AsideAt::OneRow : bandRow_ ? AsideAt::Bands : AsideAt::Modes);
    if (want == asideAt_) return;
    bool const hidden = asideButton_->isHidden ();
    switch (asideAt_)
      {
      case AsideAt::Bands: bands_->removeWidget (asideButton_); break;
      case AsideAt::Modes: modes_->removeWidget (asideButton_); break;
      case AsideAt::OneRow: if (oneLayout_) oneLayout_->removeWidget (asideButton_); break;
      case AsideAt::Header: if (extraLayout_) extraLayout_->removeWidget (asideButton_); break;
      }
    switch (want)
      {
      case AsideAt::Bands: asideButton_->setParent (bands_->parentWidget ()); bands_->addWidget (asideButton_); break;
      case AsideAt::Modes: asideButton_->setParent (modes_->parentWidget ()); modes_->addWidget (asideButton_); break;
      case AsideAt::OneRow: asideButton_->setParent (oneStrip_); oneLayout_->addWidget (asideButton_); break;
      case AsideAt::Header: asideButton_->setParent (headerExtra_); extraLayout_->addWidget (asideButton_); break;
      }
    asideAt_ = want;
    asideButton_->setVisible (!hidden);
  }

  void TopBars::applyRowsVisibility ()
  {
    modes_->parentWidget ()->setVisible (rowsShown_ && !oneRow_);
    bands_->parentWidget ()->setVisible (rowsShown_ && !oneRow_ && bandRow_);
    if (oneStrip_) oneStrip_->setVisible (rowsShown_ && oneRow_);
    for (auto * w : {static_cast<QWidget *> (bandComboLabel_), static_cast<QWidget *> (bandCombo_)})
      if (w && w->isHidden () == bandRow_) w->setVisible (bandRow_);
  }

  // IC8TEM-Claude (22/12, voce 554, IW1ACL: «la striscia BAND (in alto) se vuota non serve»): con i pulsanti delle bande
  // spenti (Vista › Pulsanti delle bande) o tutti nascosti la riga restava, vuota, sopra le decodifiche. isHidden e non
  // isVisible: conta quello che hanno deciso il programma e l'operatore, non se la riga in questo momento si vede
  bool TopBars::bandRowUsed () const
  {
    for (auto const& g : bandGroups_)
      for (auto * b : g)
        if (b && !b->isHidden ()) return true;
    for (auto * b : bandPills_)
      if (b && !b->isHidden ()) return true;
    return false;
  }

  void TopBars::checkBandRow ()
  {
    bandCheckPending_ = false;
    bool const used = bandRowUsed ();
    if (used == bandRow_) return;
    bandRow_ = used;
    LOG_INFO ("Riga delle bande " << (used ? "visibile" : "nascosta: nessun pulsante di banda da mostrare"));
    placeAsideButton ();
    applyRowsVisibility ();
    if (oneRow_ || hdrMode_) syncOneRow ();
    updateGeometry ();
    scheduleHeaderFit ();
  }

  void TopBars::setVisible (bool visible)
  {
    visibleWanted_ = visible;
    QWidget::setVisible (visible && rowsShown_);
  }

  void TopBars::setRowsShown (bool shown)
  {
    if (shown == rowsShown_) return;
    // la disposizione chiede show () o hide () della barra senza sapere delle righe: si ricorda quello che voleva, con le
    // righe di nuovo visibili la barra torna se la finestra la vuole (la mainwindow la ridispone subito dopo)
    rowsShown_ = shown;
    placeAsideButton ();
    applyRowsVisibility ();
    QWidget::setVisible (visibleWanted_ && rowsShown_);
    if (hdrMode_) syncOneRow ();
    updateGeometry ();
    scheduleHeaderFit ();
  }

  void TopBars::setLinkColor (QString const& color)
  {
    QString const c = color.isEmpty () ? QStringLiteral ("#5f6b7a") : color;
    if (c == linkColor_) return;
    linkColor_ = c;
    if (modeHint_) modeHint_->setText (modeHintHtml (side_));
    if (bandHint_ && !wspr_) bandHint_->setText (bandHintText ());
  }

  void TopBars::setHiddenBands (QStringList const& objectNames)
  {
    hiddenBands_ = objectNames;
    for (auto const& g : bandGroups_)
      for (auto * b : g)
        if (b && hiddenBands_.contains (b->objectName ())) b->hide ();
    // quelle tornate visibili le rimostra il programma (gruppo HF o VHF/UHF): vedi nbmModeButtonsDialog
  }

  bool TopBars::eventFilter (QObject * o, QEvent * e)
  {
    // voce 554: un pulsante di banda compare o sparisce: a giro finito (il programma li cambia tutti insieme) si guarda se
    // la riga serve ancora
    if ((e->type () == QEvent::ShowToParent || e->type () == QEvent::HideToParent) && o != asideButton_ && o != bar_.data ()
        && !bandCheckPending_)
      {
        bandCheckPending_ = true;
        QTimer::singleShot (0, this, &TopBars::checkBandRow);
      }
    // il programma rimostra i pulsanti del gruppo HF o VHF/UHF a ogni cambio di frequenza: quelli
    // nascosti dall'operatore si rinascondono subito, prima che vengano disegnati
    // voce 478: la barra blu rifa i conti quando cambia la sua larghezza e quando «Stato» compare o sparisce
    if ((o == bar_.data () && e->type () == QEvent::Resize)
        || (o == asideButton_ && (e->type () == QEvent::Show || e->type () == QEvent::Hide
                                   || e->type () == QEvent::ShowToParent || e->type () == QEvent::HideToParent)))
      scheduleHeaderFit ();
    if (e->type () == QEvent::Show && hiddenBands_.contains (o->objectName ()))
      if (auto * w = qobject_cast<QWidget *> (o)) QMetaObject::invokeMethod (w, "hide", Qt::QueuedConnection);
    return QWidget::eventFilter (o, e);
  }

  void TopBars::setSide (bool side, int)
  {
    if (side) setOneRow (false);   // voce 407: in colonna restano le pillole
    side_ = side;
    for (auto * s : separators_) s->setVisible (!side);
    // in colonna resta un collegamento corto per scegliere modi e bande
    if (modeHint_)
      {
        // IC8TEM-Claude (4/12, layout 1.3.13): sugli schermi bassi (fascia compatta) niente riga del collegamento
        modeHint_->setVisible (side || !property ("nbmCompact").toBool ());
        modeHint_->setWordWrap (side);
        modeHint_->setText (modeHintHtml (side));
      }
    if (bandHint_) bandHint_->setVisible (!side && !property ("nbmCompact").toBool ());
    for (auto * l : {modes_, bands_})
      l->setContentsMargins (side ? 8 : 20, 7, side ? 8 : 20, 7);
    applySideWidths ();
  }

  // IC8TEM-Claude (4/12, richiesta IC8TEM: «una unica colonna»): nel layout B le pillole di Modo e
  // Banda stanno una per riga, tutte larghe come la più larga, e la colonna è stretta quanto basta;
  // in alto ognuna torna larga quanto il suo testo. Richiamata anche quando le bande si ricostruiscono.
  void TopBars::applySideWidths ()
  {
    QList<QPushButton *> pills;
    for (auto * l : {modes_, bands_})
      for (int i = 0; i < l->count (); ++i)
        if (auto * b = qobject_cast<QPushButton *> (l->itemAt (i)->widget ())) pills << b;
    // larghezza della colonna: solo le pillole che si vedono (quelle spente dall'operatore non contano)
    // IC8TEM-Claude (12/12, voce 390 A2, IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU
    // e RAM»): la mainwindow chiama questa funzione ogni 500 ms. Prima ogni pillola passava dalla misura del testo
    // alla larghezza della colonna e ritorno, e in fondo c'era sempre updateGeometry: due cambi di misura a pillola e
    // la ridisposizione di tutta la finestra due volte al secondo. Ora le misure si calcolano prima e si applicano
    // solo se cambiano (setFixedWidth con la stessa misura non fa niente)
    auto const sizeKey = [&] {
        QVector<int> k;
        for (auto * b : pills) k << b->minimumWidth () << b->maximumWidth ();
        k << minimumWidth () << maximumWidth ();
        return k;
      };
    auto const before = sizeKey ();
    int col = 0, colAll = 0;
    for (auto * b : pills)
      {
        int const w = pillWidth (b);
        if (!side_) b->setFixedWidth (w);
        colAll = std::max (colAll, w);
        if (!b->isHidden ()) col = std::max (col, w);
      }
    if (col == 0) col = colAll;
    if (side_ && col > 0)
      {
        for (auto * b : pills) b->setFixedWidth (col);
        // «Modo» e «Banda» su una riga da soli, sopra le loro pillole
        for (auto * lab : stripLabels_) lab->setMinimumWidth (col);
        // IC8TEM-Claude (5/12, colonna destra): «Scegli modi e bande» va a capo dentro la colonna (prima
        // usciva a destra e «e» restava tagliata): larga quanto le pillole, alta quanto serve
        if (modeHint_)
          {
            modeHint_->setFixedWidth (col);
            modeHint_->setFixedHeight (modeHint_->heightForWidth (col));
          }
        setFixedWidth (col + 16);
      }
    else
      {
        if (modeHint_)
          {
            modeHint_->setMinimumSize (0, 0);
            modeHint_->setMaximumSize (QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
          }
        for (auto * lab : stripLabels_) lab->setMinimumWidth (48);
        setMinimumWidth (0);
        setMaximumWidth (QWIDGETSIZE_MAX);
      }
    if (sizeKey () != before) updateGeometry ();
  }

  void TopBars::setCompact (bool compact)
  {
    subtitle_->setVisible (!compact && subtitleFit_);
    // IC8TEM-Claude (4/12, layout 1.3.13): sugli schermi bassi (768 righe) i due collegamenti «Modi: Vista ›»
    // e «Bande: Vista ›» occupano due righe intere (circa 50 px tolti alle decodifiche): si nascondono,
    // le stesse voci restano nel menu Vista
    setProperty ("nbmCompact", compact);
    if (modeHint_) modeHint_->setVisible (side_ || !compact);
    if (bandHint_) bandHint_->setVisible (!side_ && !compact);
    headerLeft_->layout ()->setContentsMargins (20, compact ? 2 : 8, 24, compact ? 2 : 8);
    headerRight_->layout ()->setContentsMargins (8, compact ? 2 : 8, 20, compact ? 2 : 8);
    scheduleHeaderFit ();   // voce 478: il sottotitolo e i margini cambiano la misura dell angolo
  }

  // ---- barra blu (voce 478) ----
  void TopBars::attachMenuBar (QMenuBar * bar)
  {
    if (bar_ == bar) return;
    if (bar_) bar_->removeEventFilter (this);
    bar_ = bar;
    if (bar_) bar_->installEventFilter (this);   // la larghezza della barra decide cosa ci sta (fitHeader)
    scheduleHeaderFit ();
  }

  void TopBars::setHeaderWants (bool profile, bool combos)
  {
    if (profile == wantProfile_ && combos == wantCombos_) return;
    wantProfile_ = profile;
    wantCombos_ = combos;
    if (combos) syncOneRow ();   // le tendine si riempiono prima di essere misurate
    fitHeader ();
  }

  void TopBars::setMenuRow (QMenu * root, bool wanted)
  {
    menuRoot_ = root;
    wantMenuRow_ = wanted;
    scheduleHeaderFit ();
  }

  void TopBars::setDxpedButton (QWidget * button, std::function<int (bool)> width, std::function<void (bool)> apply)
  {
    dxpedButton_ = button;
    dxpedWidth_ = std::move (width);
    dxpedApply_ = std::move (apply);
    scheduleHeaderFit ();
  }

  int TopBars::headerFirstButtonIndex () const
  {
    auto * l = headerRight_->layout ();
    return headerExtra_ && l ? l->indexOf (headerExtra_) + 1 : 0;
  }

  void TopBars::scheduleHeaderFit ()
  {
    if (fitPending_) return;
    fitPending_ = true;
    QTimer::singleShot (0, this, [this] {fitHeader ();});
  }

  // cosa sta nella barra blu: le misure sono quelle dei pezzi (non quelle che si vedono adesso), cosi' la scelta non rimbalza
  void TopBars::fitHeader ()
  {
    fitPending_ = false;
    if (!bar_ || bar_->width () < 200) return;   // la barra non e' ancora disposta
    bool const showCombos = wantCombos_ && !rowsShown_;
    auto * const slotLayout = profileSlot_->layout ();
    bool const slotFilled = slotLayout && slotLayout->count () > 0;
    int const gap = std::max (0, headerRight_->layout ()->spacing ());
    bool const compact = property ("nbmCompact").toBool ();
    headerfit::Widths w;
    {
      QMargins const m = headerLeft_->layout ()->contentsMargins ();
      w.title = m.left () + m.right () + title_->sizeHint ().width ();
      w.subtitle = compact ? 0 : subtitle_->sizeHint ().width () + headerLeft_->layout ()->spacing ();
    }
    {
      QFontMetrics const fm {bar_->font ()};
      int mw = 20;   // il pulsante «»» dei menu che non entrano
      auto const width = [&fm] (QAction const * a) {
          return a->isVisible () ? fm.horizontalAdvance (QString {a->text ()}.remove ('&')) + 28 : 0;
        };
      // voce 568: le voci in orizzontale si contano a parte, che si vedano adesso o no
      auto const row = mainmenu::rowEntries (menuRoot_);
      for (auto * a : bar_->actions ()) if (!row.contains (a)) mw += width (a);
      w.menus = mw;
      if (wantMenuRow_ && !bar_->isNativeMenuBar ()) for (auto * a : row) w.menuRow += width (a);
    }
    {
      auto * l = headerRight_->layout ();
      QMargins const m = l->contentsMargins ();
      int b = m.left () + m.right (), n = 0;
      for (int i = 0; i < l->count (); ++i)
        if (auto * it = l->itemAt (i)->widget ())
          if (it != headerExtra_ && !it->isHidden ())
            {
              // voce 801: il pulsante Fox/Hound si conta intero, comunque sia adesso
              bool const dxped = it == dxpedButton_.data () && dxpedWidth_;
              if (dxped) w.dxpedSave = std::max (0, dxpedWidth_ (false) - dxpedWidth_ (true));
              b += (dxped ? dxpedWidth_ (false) : it->sizeHint ().width ()) + (n++ ? gap : 0);
            }
      w.buttons = b;
    }
    w.profile = slotFilled ? profileSlot_->sizeHint ().width () + headerLeft_->layout ()->spacing () : 0;
    {
      int c = 0;
      for (auto * x : {static_cast<QWidget *> (hdrModeLabel_), static_cast<QWidget *> (hdrMode_),
                       static_cast<QWidget *> (hdrBandLabel_), static_cast<QWidget *> (hdrBand_)})
        if (bandRow_ || (x != hdrBandLabel_ && x != hdrBand_)) c += x->sizeHint ().width () + extraLayout_->spacing ();
      if (asideAt_ == AsideAt::Header && !asideButton_->isHidden ()) c += asideButton_->sizeHint ().width () + extraLayout_->spacing ();
      w.combos = c + gap;
      w.labels = hdrModeLabel_->sizeHint ().width () + extraLayout_->spacing ()
        + (bandRow_ ? hdrBandLabel_->sizeHint ().width () + extraLayout_->spacing () : 0);
    }
    auto const p = headerfit::plan (bar_->width (), w, wantProfile_ && slotFilled, showCombos);
    bool changed = false;
    auto set = [&changed] (QWidget * x, bool on) {
        if (x->isHidden () == on) {x->setVisible (on); changed = true;}
      };
    if (p.menuRow != menuRow_)
      {
        menuRow_ = p.menuRow;
        mainmenu::setRow (bar_, menuRoot_, menuRow_);
        changed = true;
      }
    if (p.dxpedShort != dxpedShort_ && dxpedApply_)   // voce 801
      {
        dxpedShort_ = p.dxpedShort;
        dxpedApply_ (dxpedShort_);
        changed = true;
      }
    subtitleFit_ = p.subtitle;
    set (subtitle_, p.subtitle && !compact);
    set (profileSlot_, p.profile);
    set (hdrMode_, p.combos);
    set (hdrBand_, p.combos && bandRow_);   // voce 554: senza pulsanti di banda la tendina sarebbe vuota
    set (hdrModeLabel_, p.combos && p.labels);
    set (hdrBandLabel_, p.combos && p.labels && bandRow_);
    bool const asideHere = asideAt_ == AsideAt::Header && !asideButton_->isHidden ();
    set (headerExtra_, p.combos || asideHere);
    if (changed)
      {
        LOG_INFO ("Barra blu: finestra " << bar_->width () << " px, servono titolo " << w.title << " + sottotitolo " << w.subtitle
                  << " + menu " << w.menus << " + voci " << w.menuRow << " + pulsanti " << w.buttons << " + profilo " << w.profile << " + tendine " << w.combos
                  << " (etichette " << w.labels << "): sottotitolo " << p.subtitle << ", voci in orizzontale " << p.menuRow << ", etichette " << p.labels
                  << ", profilo " << p.profile << ", tendine " << p.combos << ", Fox/Hound corto " << p.dxpedShort);
      }
    // l'angolo della barra dei menu non si ridispone da solo: rimettere gli angoli la fa rimisurare (QMenuBar::setCornerWidget
    // chiama il suo aggiornamento). Anche quando cambia solo la misura (nome del profilo piu' lungo, voci delle tendine)
    int const cornerKey = headerLeft_->sizeHint ().width () * 4096 + headerRight_->sizeHint ().width ();
    if (changed || cornerKey != cornerKey_)
      {
        cornerKey_ = cornerKey;
        headerLeft_->updateGeometry ();
        headerRight_->updateGeometry ();
        bar_->setCornerWidget (headerLeft_, Qt::TopLeftCorner);
        bar_->setCornerWidget (headerRight_, Qt::TopRightCorner);
        headerLeft_->show ();   // i due widget tornano visibili
        headerRight_->show ();
      }
    bool const firstFit = !headerFitted_;
    headerFitted_ = true;
    if (p.profile != profileInHeader_ || firstFit)
      {
        profileInHeader_ = p.profile;
        Q_EMIT profileHeaderChanged (p.profile);
      }
  }
}
