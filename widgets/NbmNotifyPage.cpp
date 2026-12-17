// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmNotifyPage.hpp"
#include "logbook/NbmNotify.hpp"
#include "NbmNotifyColors.hpp"

#include <QCheckBox>
#include <QColorDialog>
#include <QMetaEnum>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QVBoxLayout>
#include <algorithm>

namespace
{
  using H = DecodeHighlightingModel::Highlight;

  struct CatDef
  {
    nbm::NotifyCat cat;
    H base;
    H band;
    char const * key;
    bool defOn;
    bool defBand;
  };

  // ordine e valori iniziali del bozzetto (scheda Notifications di JTDX, 30/11)
  CatDef const kCats[] = {
    {nbm::NotifyCQZone, H::CQZone, H::CQZoneBand, "CQZ", false, false},
    {nbm::NotifyITUZone, H::ITUZone, H::ITUZoneBand, "ITUZ", false, false},
    {nbm::NotifyDXCC, H::DXCC, H::DXCCBand, "DXCC", true, true},
    {nbm::NotifyState, H::State, H::StateBand, "State", true, true},
    {nbm::NotifyGrid, H::Grid, H::GridBand, "Grid", true, true},
    {nbm::NotifyPrefix, H::NewPrefix, H::PrefixBand, "Prefix", false, false},
    {nbm::NotifyCall, H::Call, H::CallBand, "Call", false, false},   // 1/12: spento, colorava quasi tutto
  };

  QString catText (nbm::NotifyCat c)
  {
    switch (c)
      {
      case nbm::NotifyCQZone: return nbm::NotifyPage::tr ("Check and highlight new CQZ");
      case nbm::NotifyITUZone: return nbm::NotifyPage::tr ("Check and highlight new ITUZ");
      case nbm::NotifyDXCC: return nbm::NotifyPage::tr ("Check and highlight new DXCC");
      case nbm::NotifyState: return nbm::NotifyPage::tr ("Check and highlight new state");
      case nbm::NotifyGrid: return nbm::NotifyPage::tr ("Check and highlight new grids");
      case nbm::NotifyPrefix: return nbm::NotifyPage::tr ("Check and highlight new prefixes");
      case nbm::NotifyCall: return nbm::NotifyPage::tr ("Check and highlight new calls");
      default: return {};
      }
  }

  QString rowText (H h)
  {
    switch (h)
      {
      case H::CQZone: return nbm::NotifyPage::tr ("New CQZ");
      case H::CQZoneBand: return nbm::NotifyPage::tr ("New CQZ on Band/Mode");
      case H::ITUZone: return nbm::NotifyPage::tr ("New ITUZ");
      case H::ITUZoneBand: return nbm::NotifyPage::tr ("New ITUZ on Band/Mode");
      case H::DXCC: return nbm::NotifyPage::tr ("New DXCC");
      case H::DXCCBand: return nbm::NotifyPage::tr ("New DXCC on Band/Mode");
      case H::State: return nbm::NotifyPage::tr ("New State");
      case H::StateBand: return nbm::NotifyPage::tr ("New State on Band/Mode");
      case H::Grid: return nbm::NotifyPage::tr ("New Grid");
      case H::GridBand: return nbm::NotifyPage::tr ("New Grid on Band/Mode");
      case H::NewPrefix: return nbm::NotifyPage::tr ("New Prefix");
      case H::PrefixBand: return nbm::NotifyPage::tr ("New Prefix on Band/Mode");
      case H::Call: return nbm::NotifyPage::tr ("New Call");
      case H::CallBand: return nbm::NotifyPage::tr ("New Call on Band/Mode");
      default: return {};
      }
  }

  QString swatchStyle (QColor const& bg, QColor const& fg, bool strike)
  {
    return QString {"QLabel{background:%1;color:%2;border-radius:3px;font-weight:bold;%3}"}
      .arg (bg.isValid () ? bg.name () : QStringLiteral ("transparent"), fg.name (),
            strike ? QStringLiteral ("text-decoration:line-through;") : QString {});
  }

  QString const kGroup {"NBM/Notify/"};
}

namespace nbm
{
  NotifyPage::NotifyPage (DecodeHighlightingModel * model, QSettings * settings, bool dark, QWidget * parent)
    : QWidget {parent}
    , model_ {model}
    , settings_ {settings}
    , dark_ {dark}
  {
    auto * outer = new QVBoxLayout {this};
    auto * box = new QGroupBox {tr ("'New one' and 'worked B4' status notifications"), this};
    auto * g = new QGridLayout {box};
    g->setVerticalSpacing (4);
    int r = 0;
    for (auto const& d : kCats)
      {
        Row row {d.base, d.band, new QCheckBox {catText (d.cat), box}, new QCheckBox {tr ("per band"), box},
                 new QCheckBox {tr ("per mode"), box}, new QCheckBox {tr ("Beep as well"), box}};
        g->addWidget (row.on, r, 0);
        g->addWidget (row.perBand, r, 1);
        g->addWidget (row.perMode, r, 2);
        g->addWidget (row.beep, r, 3);
        auto sync = [row, this] {
            bool const on = row.on->isChecked ();
            row.perBand->setEnabled (on);
            row.perMode->setEnabled (on);
            row.beep->setEnabled (on);
            refreshPreview ();
          };
        connect (row.on, &QCheckBox::toggled, this, sync);
        connect (row.perBand, &QCheckBox::toggled, this, [this] {refreshPreview ();});
        rows_ << row;
        ++r;
      }
    workedOn_ = new QCheckBox {tr ("Highlight worked ones"), box};
    strike_ = new QCheckBox {tr ("strike it"), box};
    underline_ = new QCheckBox {tr ("underline it"), box};
    hide_ = new QCheckBox {tr ("don't show it"), box};
    g->addWidget (workedOn_, r, 0);
    g->addWidget (strike_, r, 1);
    g->addWidget (underline_, r, 2);
    g->addWidget (hide_, r, 3);
    ++r;
    connect (strike_, &QCheckBox::toggled, this, [this] (bool on) {if (on) underline_->setChecked (false); refreshPreview ();});
    connect (underline_, &QCheckBox::toggled, this, [this] (bool on) {if (on) strike_->setChecked (false); refreshPreview ();});
    connect (workedOn_, &QCheckBox::toggled, this, [this] {refreshPreview ();});
    beepMyCall_ = new QCheckBox {tr ("Beep on my call"), box};
    beepFirst_ = new QCheckBox {tr ("Beep on 1st decoded message"), box};
    // IC8TEM-Claude (7/12, da JTDX 2.2.160 rc9): «Show DX» accanto ai bip, come JTDX
    showDx_ = new QCheckBox {tr ("Show DX"), box};
    showDx_->setToolTip (tr ("Show the DX country name/prefix in the message with the colour of «My Call in message»"));
    g->addWidget (showDx_, r, 1);
    g->addWidget (beepMyCall_, r, 2);
    g->addWidget (beepFirst_, r, 3);
    // IC8TEM-Claude (4/12, C13): voci JTDX «altri messaggi standard», «inverti», segni a fine riga
    ++r;
    potential_ = new QCheckBox {tr ("Highlight other standard messages"), box};
    potential_->setToolTip (tr ("Check new DXCC/grid/call also on reports, RRR and 73, not only on CQ and calls to me"));
    inverse_ = new QCheckBox {tr ("Inverse text/background color"), box};
    inverse_->setToolTip (tr ("Swap text and background colour of received messages"));
    g->addWidget (potential_, r, 0, 1, 2);
    g->addWidget (inverse_, r, 2, 1, 2);
    ++r;
    {
      auto * h = new QHBoxLayout;
      h->addWidget (new QLabel {tr ("Markers"), box});
      markRed_ = new QCheckBox {tr ("red / my call in message"), box};
      markBlue_ = new QCheckBox {tr ("blue / my call at QSO"), box};
      markRed_->setToolTip (tr ("Red marker at the end of the line when the message is addressed to you"));
      markBlue_->setToolTip (tr ("Blue marker instead of red when the message comes from the station of the QSO in progress"));
      hideHint_ = new QCheckBox {tr ("Hide hint char"), box};
      markOther_ = new QCheckBox {tr ("Other standard messages"), box};
      markOther_->setToolTip (tr ("Use a marker at the end of the line instead of the background colour for other standard messages"));
      hideHint_->setToolTip (tr ("Do not show the a priori tag (a1...a9) at the end of the line; '?' stays"));
      // IC8TEM-Claude (4/12, #14): i quattro segni su una sola riga (~900 px in italiano) erano la
      // parte piu' larga della finestra Impostazioni: ora due righe, rosso/blu e poi suggerimento/altri,
      // stessi widget, stesso ordine di tabulazione e stessi collegamenti
      h->addWidget (markRed_);
      h->addWidget (markBlue_);
      h->addStretch (1);
      g->addLayout (h, r, 0, 1, 5);
      ++r;
      auto * h2 = new QHBoxLayout;
      h2->addSpacing (box->fontMetrics ().horizontalAdvance (tr ("Markers")) + qMax (6, h->spacing ()));
      h2->addWidget (hideHint_);
      h2->addWidget (markOther_);
      h2->addStretch (1);
      g->addLayout (h2, r, 0, 1, 5);
    }
    // IC8TEM-Claude (9/12, voce 34 / V8): notifica del desktop (senza suono) per DXCC dal log locale; spenta di serie
    {
      ++r;
      desktopAtno_ = new QCheckBox {tr ("Desktop notification: new DXCC (ATNO)"), box};
      desktopAtno_->setToolTip (tr ("A station of a DXCC never worked in the log appears in Band Activity: Windows notification "
                                    "and message in the status bar, without sound. The line keeps the New DXCC colour."));
      desktopNewBand_ = new QCheckBox {tr ("Desktop notification: DXCC new on the band"), box};
      desktopNewBand_->setToolTip (tr ("A DXCC already worked, but never on the band in use: same notification, with the "
                                       "bands worked and whether it is confirmed on LoTW"));
      auto * h3 = new QHBoxLayout;
      h3->addWidget (desktopAtno_);
      h3->addWidget (desktopNewBand_);
      h3->addStretch (1);
      g->addLayout (h3, r, 0, 1, 5);
    }
    connect (markRed_, &QCheckBox::toggled, markBlue_, &QWidget::setEnabled);
    connect (potential_, &QCheckBox::toggled, this, [this] (bool on) {markOther_->setEnabled (on); refreshPreview ();});
    connect (inverse_, &QCheckBox::toggled, this, [this] {refreshPreview ();});
    connect (markOther_, &QCheckBox::toggled, this, [this] {refreshPreview ();});
    g->setColumnStretch (4, 1);
    outer->addWidget (box);

    // IC8TEM-Claude (7/12, bozzetto approvato): quale serie di colori si modifica (chiaro/scuro) e predefiniti
    {
      auto * h = new QHBoxLayout;
      h->addWidget (new QLabel {tr ("Colour set to edit:"), this});
      lightSet_ = new QRadioButton {tr ("light theme"), this};
      darkSet_ = new QRadioButton {tr ("dark theme"), this};
      lightSet_->setToolTip (tr ("NBMODES uses by itself the set of the theme in use; the other one is kept for when you change theme"));
      darkSet_->setToolTip (lightSet_->toolTip ());
      auto * reset = new QPushButton {tr ("Default colours"), this};
      reset->setToolTip (tr ("Back to the standard colours of the chosen set (Cancel discards)"));
      h->addWidget (lightSet_);
      h->addWidget (darkSet_);
      h->addStretch (1);
      h->addWidget (reset);
      outer->addLayout (h);
      connect (darkSet_, &QRadioButton::toggled, this, [this] (bool dark) {switchSet (dark);});
      connect (reset, &QPushButton::clicked, this, [this] {resetSet ();});
    }
    // tabella dei colori: pulsante (sceglie il colore) e due anteprime come in JTDX
    auto * tips = new QLabel {tr ("Configuration tips: click a button to choose its colour"), this};
    tips->setWordWrap (true);   // IC8TEM-Claude (4/12, #14): va a capo sugli schermi stretti
    outer->addWidget (tips);
    auto * tableBox = new QWidget {this};
    table_ = new QGridLayout {tableBox};
    table_->setHorizontalSpacing (4);
    table_->setVerticalSpacing (3);
    auto button = [this, tableBox] (QString const& text) {
        auto * b = new QPushButton {text, tableBox};
        b->setMinimumWidth (150);
        return b;
      };
    auto swatch = [tableBox] {
        auto * l = new QLabel {"K1ABC", tableBox};
        l->setAlignment (Qt::AlignCenter);
        l->setMinimumSize (150, 20);
        return l;
      };
    int t = 0;
    {
      auto * b = button (tr ("Transmitted message"));
      txSwatch_ = swatch ();
      table_->addWidget (b, t, 0);
      table_->addWidget (txSwatch_, t, 1);
      connect (b, &QPushButton::clicked, this, [this] {pick (H::Tx, true, tr ("Transmitted message"));});
      ++t;
    }
    {
      // IC8TEM-Claude (4/12, C13): casella RR73/73 (come JTDX) e colore «altro messaggio standard»
      rr73_ = new QCheckBox {tr ("RR73/73"), tableBox};
      rr73_->setLayoutDirection (Qt::RightToLeft);   // come JTDX
      rr73_->setChecked (true);                      // come «Configuration/Highlight73»; bindRr73 lo allinea
      table_->addWidget (rr73_, t, 0, Qt::AlignRight);
      cqButton_ = button (tr ("CQ/73 in message"));
      auto * my = button (tr ("My Call in message"));
      auto * other = button (tr ("Other standard message"));
      table_->addWidget (cqButton_, t, 1);
      table_->addWidget (my, t, 2);
      table_->addWidget (other, t, 3);
      connect (cqButton_, &QPushButton::clicked, this, [this] {pick (H::CQ, false, cqButton_->text ());});
      connect (my, &QPushButton::clicked, this, [this] {pick (H::MyCall, false, tr ("My Call in message"));});
      connect (rr73_, &QCheckBox::toggled, this, [this] (bool on) {cqButton_->setText (on ? tr ("CQ/73 in message") : tr ("CQ in message"));});
      connect (other, &QPushButton::clicked, this, [this] {
          auto const c = QColorDialog::getColor (otherStd_, this, tr ("Other standard message"));
          if (c.isValid () && c != otherStd_) {otherStd_ = c; otherStdChosen_ = true; refreshPreview ();}
        });
      ++t;
      cqText_ = swatch ();
      myText_ = swatch ();
      otherText_ = swatch ();
      table_->addWidget (cqText_, t, 1);
      table_->addWidget (myText_, t, 2);
      table_->addWidget (otherText_, t, 3);
      ++t;
    }
    for (auto const& d : kCats)
      for (H h : {d.base, d.band})
        {
          auto * b = button (rowText (h));
          auto * s1 = swatch ();
          auto * s2 = swatch ();
          auto * s3 = swatch ();
          table_->addWidget (b, t, 0);
          table_->addWidget (s1, t, 1);
          table_->addWidget (s2, t, 2);
          table_->addWidget (s3, t, 3);
          swatches_.insert (int (h), {s1, s2});
          otherSwatches_.insert (int (h), s3);
          connect (b, &QPushButton::clicked, this, [this, h] {pick (h, true, rowText (h));});
          ++t;
        }
    {
      auto * b = button (tr ("Worked one"));
      workedSwatch_ = {swatch (), swatch ()};
      table_->addWidget (b, t, 0);
      table_->addWidget (workedSwatch_.first, t, 1);
      table_->addWidget (workedSwatch_.second, t, 2);
      workedOther_ = swatch ();
      table_->addWidget (workedOther_, t, 3);
      connect (b, &QPushButton::clicked, this, [this] {
          auto const c = QColorDialog::getColor (workedColor_.isValid () ? workedColor_ : QColor {Qt::white}, this, tr ("Worked one"));
          if (c.isValid ()) {workedColor_ = c; refreshPreview ();}
        });
    }
    table_->setColumnStretch (4, 1);
    outer->addWidget (tableBox);
    outer->addStretch (1);
  }

  QColor NotifyPage::colorOf (H type, bool background) const
  {
    for (auto const& i : editItems ())
      if (i.type_ == type)
        {
          auto const& b = background ? i.background_ : i.foreground_;
          return b.style () == Qt::NoBrush ? QColor {} : b.color ();
        }
    return {};
  }

  void NotifyPage::setColor (H type, bool background, QColor const& c)
  {
    for (auto& i : editItems ())
      if (i.type_ == type) (background ? i.background_ : i.foreground_) = QBrush {c};
  }

  void NotifyPage::pick (H type, bool background, QString const& title)
  {
    auto const cur = colorOf (type, background);
    auto const c = QColorDialog::getColor (cur.isValid () ? cur : QColor {Qt::white}, this, title);
    if (!c.isValid ()) return;
    setColor (type, background, c);
    refreshPreview ();
  }

  void NotifyPage::refreshPreview ()
  {
    // IC8TEM-Claude (7/12): anteprime sul fondo della serie che si modifica (bianco o scuro), non della finestra
    QColor const base = editDark_ ? QColor {0x1b, 0x1b, 0x1b} : QColor {Qt::white};
    QColor const text = editDark_ ? QColor {0xe8, 0xe8, 0xe8} : QColor {Qt::black};
    QColor const cqFg = colorOf (H::CQ, false).isValid () ? colorOf (H::CQ, false) : text;
    QColor const myFg = colorOf (H::MyCall, false).isValid () ? colorOf (H::MyCall, false) : QColor {Qt::red};
    // IC8TEM-Claude (4/12, C13): «inverti» scambia testo e sfondo (stessi ripieghi di displaytext);
    // le righe trasmesse non si invertono
    auto sty = [this, base, text] (QColor bg, QColor fg, bool strike) {
        if (inverse_->isChecked ())
          {
            QColor const nbg = fg.isValid () ? fg : text;
            fg = bg.isValid () ? bg : base;
            bg = nbg;
          }
        return swatchStyle (bg.isValid () ? bg : base, fg, strike);
      };
    bool const potential = potential_->isChecked ();
    bool const asMarker = markOther_->isChecked ();
    txSwatch_->setStyleSheet (swatchStyle (colorOf (H::Tx, true).isValid () ? colorOf (H::Tx, true) : base, colorOf (H::Tx, false).isValid () ? colorOf (H::Tx, false) : cqFg, false));
    cqText_->setStyleSheet (sty ({}, cqFg, false));
    myText_->setStyleSheet (sty ({}, myFg, false));
    otherText_->setVisible (potential);
    otherText_->setStyleSheet (sty ({}, otherStd_, false));
    for (auto const& row : rows_)
      {
        bool const on = row.on->isChecked ();
        for (H h : {row.base, row.band})
          {
            bool const visible = on && (h == row.base || row.perBand->isChecked ());
            auto const s = swatches_.value (int (h));
            auto const bg = colorOf (h, true);
            auto const fg = colorOf (h, false).isValid () ? colorOf (h, false) : cqFg;
            s.first->setVisible (visible);
            s.second->setVisible (visible);
            s.first->setStyleSheet (sty (bg, fg, false));
            s.second->setStyleSheet (sty (bg, myFg, false));
            if (auto * o = otherSwatches_.value (int (h)))
              {
                // con il segno al posto dello sfondo, l'anteprima mostra il segno (■) e niente sfondo
                o->setVisible (visible && potential);
                o->setText (asMarker ? QString {"K1ABC <span style=\"color:%1\">&#9632;</span>"}
                                         .arg ((bg.isValid () ? bg : fg).name ())
                                     : QStringLiteral ("K1ABC"));
                o->setStyleSheet (sty (asMarker ? QColor {} : bg, otherStd_, false));
              }
          }
      }
    bool const w = workedOn_->isChecked ();
    workedSwatch_.first->setVisible (w);
    workedSwatch_.second->setVisible (w);
    workedOther_->setVisible (w && potential);
    workedSwatch_.first->setStyleSheet (sty (workedColor_, cqFg, strike_->isChecked ()));
    workedSwatch_.second->setStyleSheet (sty (workedColor_, myFg, strike_->isChecked ()));
    workedOther_->setStyleSheet (sty (workedColor_, otherStd_, strike_->isChecked ()));
    auto f = workedSwatch_.first->font ();
    f.setStrikeOut (strike_->isChecked ());
    f.setUnderline (underline_->isChecked ());
    workedSwatch_.first->setFont (f);
    workedSwatch_.second->setFont (f);
    workedOther_->setFont (f);
  }

  void NotifyPage::mirror (QCheckBox * mine, QCheckBox * target)
  {
    // il controllo di uguaglianza evita i giri infiniti senza bloccare i segnali (servono alle etichette)
    mine->setChecked (target->isChecked ());
    mine->setToolTip (target->toolTip ());
    connect (target, &QCheckBox::toggled, mine, [mine] (bool on) {if (mine->isChecked () != on) mine->setChecked (on);});
    connect (mine, &QCheckBox::toggled, target, [target] (bool on) {if (target->isChecked () != on) target->setChecked (on);});
  }

  void NotifyPage::bindRr73 (QCheckBox * target)
  {
    mirror (rr73_, target);
  }

  void NotifyPage::switchSet (bool dark)
  {
    if (dark == editDark_) return;
    workedSet_[editDark_] = workedColor_;
    otherStdSet_[editDark_] = otherStd_;
    editDark_ = dark;
    workedColor_ = workedSet_[dark];
    otherStd_ = otherStdSet_[dark];
    refreshPreview ();
  }

  void NotifyPage::resetSet ()
  {
    auto& items = editItems ();
    items = notifyColors::withPreset (items, DecodeHighlightingModel::nbm_color_preset (editDark_));
    if (!editDark_) items = notifyColors::noWhiteText (items);
    workedColor_ = notifyColors::defaultWorked (editDark_);
    otherStd_ = notifyColors::defaultOtherStd (editDark_);
    otherStdChosen_ = true;
    refreshPreview ();
  }

  void NotifyPage::applyImport (QVariantMap const& pack)
  {
    auto const me = QMetaEnum::fromType<H> ();
    // IC8TEM-Claude (17/12, voce 465, IC8TEM: «studia i colori di jtdx, le impostazioni, così migliori l'import»):
    // le due serie di JTDX («light/...» e «dark/...») vanno ognuna nella sua serie di NBMODES (items_ e' quella del
    // tema in uso, otherItems_ l'altra); un pacchetto vecchio, senza serie, va nella serie che si sta modificando
    bool const bothSets = std::any_of (pack.keyBegin (), pack.keyEnd (), [] (QString const& k) {
        return k.startsWith (QLatin1String ("light/")) || k.startsWith (QLatin1String ("dark/"));
      });
    for (auto i = pack.constBegin (); i != pack.constEnd (); ++i)
      {
        auto key = i.key ();
        int set = -1;   // -1 = senza serie
        if (key.startsWith (QLatin1String ("light/"))) {set = 0; key = key.mid (6);}
        else if (key.startsWith (QLatin1String ("dark/"))) {set = 1; key = key.mid (5);}
        if (bothSets && set < 0) continue;
        QColor const c = i.value ().value<QColor> ();
        if (!c.isValid ()) continue;
        if (set >= 0 && key == QLatin1String ("worked/color")) {workedSet_[set] = c; continue;}
        if (set >= 0 && key == QLatin1String ("otherStd")) {otherStdSet_[set] = c; continue;}
        bool const bg = key.startsWith (QLatin1String ("bg/")), fg = key.startsWith (QLatin1String ("fg/"));
        if (!bg && !fg) continue;
        bool ok = false;
        int const v = me.keyToValue (key.mid (3).toLatin1 ().constData (), &ok);
        if (!ok) continue;
        if (set < 0) {setColor (static_cast<H> (v), bg, c); continue;}
        auto& items = bool (set) == liveDark_ ? items_ : otherItems_;
        for (auto& it : items)
          if (it.type_ == static_cast<H> (v)) (bg ? it.background_ : it.foreground_) = QBrush {c};
      }
    if (bothSets)
      {
        // la serie che si sta guardando riprende i suoi colori «gia' lavorato» e «altri messaggi standard»
        workedColor_ = workedSet_[editDark_];
        otherStd_ = otherStdSet_[editDark_];
        if (pack.contains ("light/otherStd") || pack.contains ("dark/otherStd")) otherStdChosen_ = true;
      }
    if (pack.contains ("rr73")) rr73_->setChecked (pack.value ("rr73").toBool ());   // specchio di Highlight73
    for (int k = 0; k < rows_.size (); ++k)
      {
        auto const n = QLatin1String (kCats[k].key);
        auto const& row = rows_[k];
        auto set = [&pack] (QCheckBox * b, QString const& key) {if (pack.contains (key)) b->setChecked (pack.value (key).toBool ());};
        set (row.on, "on/" + n);
        set (row.perBand, "band/" + n);
        set (row.perMode, "mode/" + n);
        set (row.beep, "beep/" + n);
        row.perBand->setEnabled (row.on->isChecked ());
        row.perMode->setEnabled (row.on->isChecked ());
        row.beep->setEnabled (row.on->isChecked ());
      }
    auto set = [&pack] (QCheckBox * b, char const * key) {if (pack.contains (key)) b->setChecked (pack.value (key).toBool ());};
    set (workedOn_, "worked/on");
    set (hide_, "worked/hide");
    set (underline_, "worked/underline");
    set (strike_, "worked/strike");   // dopo «sottolinea»: barrato e sottolineato non vanno insieme
    set (beepMyCall_, "beepMyCall");
    set (beepFirst_, "beepFirst");
    set (showDx_, "showDx");
    set (inverse_, "inverse");
    set (markRed_, "markRed");
    set (markBlue_, "markBlue");
    set (hideHint_, "hideHint");
    set (potential_, "potential");
    set (markOther_, "markOther");
    markBlue_->setEnabled (markRed_->isChecked ());
    markOther_->setEnabled (potential_->isChecked ());
    if (!bothSets && pack.value ("worked/color").value<QColor> ().isValid ()) workedColor_ = pack.value ("worked/color").value<QColor> ();
    if (!bothSets && pack.value ("otherStd").value<QColor> ().isValid ())
      {
        otherStd_ = pack.value ("otherStd").value<QColor> ();
        otherStdChosen_ = true;
      }
    refreshPreview ();
  }

  void NotifyPage::load ()
  {
    items_ = model_->items ();
    auto enabled = [this] (H h) {
        for (auto const& i : items_) if (i.type_ == h) return i.enabled_;
        return false;
      };
    for (int k = 0; k < rows_.size (); ++k)
      {
        auto const& row = rows_[k];
        auto const key = kGroup + kCats[k].key;
        QSignalBlocker b1 {row.on}, b2 {row.perBand}, b3 {row.perMode}, b4 {row.beep};
        row.on->setChecked (enabled (row.base));
        row.perBand->setChecked (enabled (row.band));
        row.perMode->setChecked (settings_->value (key + "/PerMode", false).toBool ());
        row.beep->setChecked (settings_->value (key + "/Beep", false).toBool ());
        row.perBand->setEnabled (row.on->isChecked ());
        row.perMode->setEnabled (row.on->isChecked ());
        row.beep->setEnabled (row.on->isChecked ());
      }
    QSignalBlocker b1 {strike_}, b2 {underline_};
    workedOn_->setChecked (settings_->value ("NBM/WorkedBackground", false).toBool ());
    strike_->setChecked (settings_->value ("NBM/WorkedStrike", true).toBool ());
    underline_->setChecked (!strike_->isChecked () && settings_->value ("NBM/WorkedUnderline", false).toBool ());
    // revisione C13: senza NBM/HideWorked vale la vecchia chiave HideB4 (come il menu), se no l'OK spegneva
    // «nascondi gia' lavorati» senza che l'operatore la toccasse
    hide_->setChecked (settings_->value ("NBM/HideWorked", settings_->value ("HideB4", false)).toBool ());
    beepMyCall_->setChecked (settings_->value (kGroup + "BeepMyCall", false).toBool ());
    beepFirst_->setChecked (settings_->value (kGroup + "BeepFirst", false).toBool ());
    showDx_->setChecked (settings_->value (kGroup + "ShowDx", false).toBool ());
    desktopAtno_->setChecked (settings_->value (kGroup + "DesktopAtno", false).toBool ());
    desktopNewBand_->setChecked (settings_->value (kGroup + "DesktopNewBand", false).toBool ());
    // IC8TEM-Claude (7/12): tema in uso e serie dell'altro tema (salvata, o i colori di serie di NBMODES)
    {
      liveDark_ = dark_;
      if (settings_->contains ("NBM/Theme"))
        {
          auto const theme = settings_->value ("NBM/Theme").toString ();
          liveDark_ = theme == "Notte" || theme == "Nero" || theme == "Scia meteorica";
        }
      editDark_ = liveDark_;
      bool const od = !liveDark_;
      auto const stored = settings_->value (notifyColors::setKey (od) + "Items").value<DecodeHighlightingModel::HighlightItems> ();
      otherItems_ = !stored.isEmpty () ? notifyColors::withColors (items_, stored)
        : notifyColors::withPreset (items_, DecodeHighlightingModel::nbm_color_preset (od));
      // revisione: il testo bianco si toglie solo dai colori di serie, non da quelli scelti dall'operatore
      if (!od && stored.isEmpty ()) otherItems_ = notifyColors::noWhiteText (otherItems_);
      workedSet_[liveDark_] = settings_->value ("NBM/WorkedColor").value<QColor> ();
      workedSet_[od] = settings_->value (notifyColors::setKey (od) + "WorkedColor").value<QColor> ();
      for (int d : {0, 1}) if (!workedSet_[d].isValid ()) workedSet_[d] = notifyColors::defaultWorked (d);
      QSignalBlocker b {darkSet_};
      darkSet_->setChecked (liveDark_);
      lightSet_->setChecked (!liveDark_);
    }
    workedColor_ = workedSet_[liveDark_];
    // IC8TEM-Claude (4/12, C13): voci JTDX; la casella RR73/73 segue da sola la scheda Registro e LoTW
    QSignalBlocker b3 {potential_}, b4 {inverse_}, b5 {markRed_}, b6 {markBlue_}, b7 {hideHint_}, b8 {markOther_};
    potential_->setChecked (settings_->value ("NBM/ColorEveryLine", false).toBool ());
    inverse_->setChecked (settings_->value (kGroup + "Inverse", false).toBool ());
    markRed_->setChecked (settings_->value (kGroup + "MarkMyCall", true).toBool ());
    markBlue_->setChecked (settings_->value (kGroup + "MarkQsoPartner", false).toBool ());
    markBlue_->setEnabled (markRed_->isChecked ());
    hideHint_->setChecked (settings_->value (kGroup + "HideHint", false).toBool ());
    markOther_->setChecked (settings_->value (kGroup + "MarkOtherStd", false).toBool ());
    markOther_->setEnabled (potential_->isChecked ());
    otherStd_ = settings_->value (kGroup + "OtherStdColor").value<QColor> ();
    otherStdChosen_ = otherStd_.isValid ();
    if (!otherStdChosen_)
      {
        // revisione C13: predefinito secondo il tema di adesso (dark_ e' quello di quando la pagina e' nata)
        bool dark = dark_;
        if (settings_->contains ("NBM/Theme"))
          {
            auto const theme = settings_->value ("NBM/Theme").toString ();
            dark = theme == "Notte" || theme == "Nero" || theme == "Scia meteorica";
          }
        otherStd_ = dark ? QColor {0x96, 0xac, 0xa2} : QColor {0x80, 0x80, 0x80};
      }
    otherStdSet_[liveDark_] = otherStd_;
    otherStdSet_[!liveDark_] = settings_->value (notifyColors::setKey (!liveDark_) + "OtherStdColor").value<QColor> ();
    if (!otherStdSet_[!liveDark_].isValid ()) otherStdSet_[!liveDark_] = notifyColors::defaultOtherStd (!liveDark_);
    refreshPreview ();
  }

  bool NotifyPage::save ()
  {
    for (auto const& row : rows_)
      for (auto& i : items_)
        {
          if (i.type_ == row.base) i.enabled_ = row.on->isChecked ();
          if (i.type_ == row.band) i.enabled_ = row.on->isChecked () && row.perBand->isChecked ();
        }
    // IC8TEM-Claude (7/12): la serie che si stava modificando torna nei suoi posti prima di salvare
    workedSet_[editDark_] = workedColor_;
    otherStdSet_[editDark_] = otherStd_;
    auto const ordered = jtdxOrder (items_, false);
    bool changed = ordered != model_->items ();
    model_->items (ordered);
    auto set = [this, &changed] (QString const& key, QVariant const& v) {
        if (settings_->value (key) != v) {settings_->setValue (key, v); changed = true;}
      };
    for (int k = 0; k < rows_.size (); ++k)
      {
        auto const key = kGroup + kCats[k].key;
        set (key + "/PerMode", rows_[k].perMode->isChecked ());
        set (key + "/Beep", rows_[k].beep->isChecked ());
      }
    set ("NBM/WorkedBackground", workedOn_->isChecked ());
    set ("NBM/WorkedStrike", strike_->isChecked ());
    set ("NBM/WorkedUnderline", underline_->isChecked ());
    set ("NBM/HideWorked", hide_->isChecked ());
    set ("NBM/WorkedColor", workedSet_[liveDark_]);
    // IC8TEM-Claude (7/12): le due serie salvate (quella in uso anche qui, per tornarci dopo un cambio di tema)
    // revisione: QList<HighlightInfo> nel QVariant non si confronta per valore: confronto sugli elenchi
    auto setItems = [this, &changed] (QString const& key, DecodeHighlightingModel::HighlightItems const& v) {
        if (settings_->value (key).value<DecodeHighlightingModel::HighlightItems> () != v)
          {
            settings_->setValue (key, QVariant::fromValue (v));
            changed = true;
          }
      };
    setItems (notifyColors::setKey (liveDark_) + "Items", items_);
    setItems (notifyColors::setKey (!liveDark_) + "Items", otherItems_);
    for (int d : {0, 1})
      {
        set (notifyColors::setKey (d) + "WorkedColor", workedSet_[d]);
        set (notifyColors::setKey (d) + "OtherStdColor", otherStdSet_[d]);
      }
    otherStd_ = otherStdSet_[liveDark_];
    otherStdChosen_ = true;
    workedColor_ = workedSet_[liveDark_];
    editDark_ = liveDark_;
    set (kGroup + "BeepMyCall", beepMyCall_->isChecked ());
    set (kGroup + "BeepFirst", beepFirst_->isChecked ());
    set (kGroup + "ShowDx", showDx_->isChecked ());
    set (kGroup + "DesktopAtno", desktopAtno_->isChecked ());
    set (kGroup + "DesktopNewBand", desktopNewBand_->isChecked ());
    // IC8TEM-Claude (4/12, C13): voci JTDX
    set ("NBM/ColorEveryLine", potential_->isChecked ());
    set (kGroup + "Inverse", inverse_->isChecked ());
    set (kGroup + "MarkMyCall", markRed_->isChecked ());
    set (kGroup + "MarkQsoPartner", markBlue_->isChecked ());
    set (kGroup + "HideHint", hideHint_->isChecked ());
    set (kGroup + "MarkOtherStd", markOther_->isChecked ());
    // revisione C13: si salva solo un colore scelto davvero, se no il predefinito segue il tema
    if (otherStdChosen_) set (kGroup + "OtherStdColor", otherStd_);
    loadRules (settings_);
    return changed;
  }

  void NotifyPage::loadRules (QSettings * settings)
  {
    auto& rules = notifyRules ();
    for (auto const& d : kCats)
      {
        auto const key = kGroup + d.key;
        rules.perMode[d.cat] = settings->value (key + "/PerMode", false).toBool ();
        rules.beep[d.cat] = settings->value (key + "/Beep", false).toBool ();
      }
    rules.beepMyCall = settings->value (kGroup + "BeepMyCall", false).toBool ();
    rules.beepFirstDecode = settings->value (kGroup + "BeepFirst", false).toBool ();
    rules.desktopAtno = settings->value (kGroup + "DesktopAtno", false).toBool ();
    rules.desktopNewBand = settings->value (kGroup + "DesktopNewBand", false).toBool ();
  }

  DecodeHighlightingModel::HighlightItems NotifyPage::jtdxOrder (DecodeHighlightingModel::HighlightItems items, bool defaults)
  {
    static H const order[] = {
      H::MyCall, H::DXpedition, H::Wanted,
      H::DXCC, H::DXCCBand, H::State, H::StateBand, H::CQZone, H::CQZoneBand, H::ITUZone, H::ITUZoneBand,
      H::Grid, H::GridBand, H::NewPrefix, H::PrefixBand, H::Call, H::CallBand,
      H::Continent, H::ContinentBand, H::DXCCGroup, H::GridGroup, H::CallGroup,
      H::LotW, H::Uncertain, H::CQ, H::Tx};
    DecodeHighlightingModel::HighlightItems out;
    for (H h : order)
      for (auto const& i : items)
        if (i.type_ == h) out << i;
    for (auto const& i : items)   // tipi non elencati (non dovrebbero esserci): in fondo
      if (std::find (std::begin (order), std::end (order), i.type_) == std::end (order)) out << i;
    for (auto& i : out)
      {
        switch (i.type_)
          {
          case H::Continent: case H::ContinentBand:
          case H::DXCCGroup: case H::GridGroup: case H::CallGroup:
            i.enabled_ = false;   // non ci sono nel bozzetto JTDX; i gruppi di bande sono tolti (30/11)
            break;
          default:
            break;
          }
        if (!defaults) continue;
        for (auto const& d : kCats)
          {
            if (i.type_ == d.base) i.enabled_ = d.defOn;
            if (i.type_ == d.band) i.enabled_ = d.defOn && d.defBand;
          }
        if (i.type_ == H::MyCall || i.type_ == H::CQ || i.type_ == H::Tx || i.type_ == H::Wanted
            || i.type_ == H::DXpedition || i.type_ == H::Uncertain)
          i.enabled_ = true;
      }
    return out;
  }
}
