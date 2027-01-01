#include "NbmGridWindow.hpp"
#include "NbmContrast.hpp"
#include "NbmTheme.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QVBoxLayout>

#include "logbook/logbook.h"
#include "logbook/AD1CCty.hpp"

namespace
{
  struct Band {char const * adif; char const * label;};
  Band const kBands[] = {{"160M", "160 m"}, {"80M", "80 m"}, {"60M", "60 m"}, {"40M", "40 m"}, {"30M", "30 m"},
                         {"20M", "20 m"}, {"17M", "17 m"}, {"15M", "15 m"}, {"12M", "12 m"}, {"10M", "10 m"},
                         {"6M", "6 m"}, {"2M", "2 m"}, {"70CM", "70 cm"}};
  int const kRows = int (sizeof kBands / sizeof kBands[0]);

  QColor const kAccent {0x1f, 0x6f, 0xd1};

  // casellina colorata della legenda (il testo ricco di QLabel non disegna i bordi)
  QPixmap gridSwatchPixmap (QColor const& c, bool border)
  {
    QPixmap pm {12, 12};
    pm.fill (Qt::transparent);
    QPainter p {&pm};
    p.setRenderHint (QPainter::Antialiasing);
    p.setBrush (border ? QColor {Qt::white} : c);
    p.setPen (border ? QPen {c, 2} : Qt::NoPen);
    p.drawRoundedRect (QRectF {1, 1, 10, 10}, 3, 3);
    return pm;
  }

  // bordo blu intorno alla riga della banda in uso (bozzetto)
  class CurrentRowDelegate final : public QStyledItemDelegate
  {
  public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint (QPainter * p, QStyleOptionViewItem const& o, QModelIndex const& i) const override
    {
      // sfondo della riga disegnato qui: il foglio di stile e la cella corrente lo coprivano (riga in uso bianca)
      auto const bg = i.data (Qt::BackgroundRole).value<QBrush> ();
      if (bg.style () != Qt::NoBrush) p->fillRect (o.rect, bg);
      QStyleOptionViewItem opt {o};
      opt.state &= ~(QStyle::State_Selected | QStyle::State_HasFocus);
      opt.backgroundBrush = Qt::NoBrush;
      QStyledItemDelegate::paint (p, opt, i);
      if (!i.data (Qt::UserRole + 1).toBool ()) return;
      p->save ();
      p->setPen (QPen {kAccent, 2});
      auto const r = o.rect.adjusted (0, 1, 0, -1);
      p->drawLine (r.topLeft (), r.topRight ());
      p->drawLine (r.bottomLeft (), r.bottomRight ());
      if (i.column () == 0) p->drawLine (r.topLeft () + QPoint {1, 0}, r.bottomLeft () + QPoint {1, 0});
      if (i.column () == i.model ()->columnCount () - 1) p->drawLine (r.topRight (), r.bottomRight ());
      p->restore ();
    }
  };

  QLabel * value (QWidget * parent)
  {
    auto * l = new QLabel {parent};
    auto f = l->font ();
    f.setBold (true);
    l->setFont (f);
    return l;
  }

  QLabel * name (QString const& text, QWidget * parent)
  {
    auto * l = new QLabel {text, parent};
    l->setObjectName ("nbmMuted");
    return l;
  }
}

namespace nbm
{
  GridWindow::GridWindow (LogBook const& log, QWidget * parent)
    : QDialog {parent, Qt::Tool}
    , log_ {log}
  {
    setWindowTitle (QStringLiteral ("NBMODES-IC8TEM – ") + tr ("Locators and DXCC"));
    auto * v = new QVBoxLayout {this};
    v->setContentsMargins (12, 12, 12, 12);
    v->setSpacing (10);

    auto * card = new QFrame {this};
    card->setObjectName ("nbmCard");
    auto * g = new QGridLayout {card};
    g->setContentsMargins (12, 10, 12, 10);
    g->setHorizontalSpacing (10);
    g->setVerticalSpacing (5);
    call_label_ = value (card);
    grid_label_ = value (card);
    dxcc_label_ = value (card);
    cont_label_ = value (card);
    cq_label_ = value (card);
    itu_label_ = value (card);
    g->addWidget (name (tr ("Callsign"), card), 0, 0);
    g->addWidget (call_label_, 0, 1);
    g->addWidget (name (tr ("Locator"), card), 0, 2);
    g->addWidget (grid_label_, 0, 3);
    g->addWidget (name (tr ("DXCC"), card), 1, 0);
    g->addWidget (dxcc_label_, 1, 1);
    g->addWidget (name (tr ("Cont."), card), 1, 2);
    g->addWidget (cont_label_, 1, 3);
    g->addWidget (name (tr ("CQ zone"), card), 2, 0);
    g->addWidget (cq_label_, 2, 1);
    g->addWidget (name (tr ("ITU zone"), card), 2, 2);
    g->addWidget (itu_label_, 2, 3);
    g->setColumnStretch (1, 1);
    g->setColumnStretch (3, 1);
    v->addWidget (card);

    auto * row = new QHBoxLayout;
    row->setSpacing (12);
    what_ = new QComboBox {this};
    confirmed_ = new QCheckBox {tr ("confirmed only (LoTW)"), this};
    row->addWidget (what_);
    row->addWidget (confirmed_);
    row->addStretch (1);
    v->addLayout (row);
    hint_ = new QLabel {tr ("No LoTW confirmation in the log. Download your report from LoTW (lotwreport.adi, "
                            "with QSL details) and add it in Settings › Log and LoTW › History sources…: confirmations are "
                            "read from it without counting the QSOs twice."), this};
    hint_->setWordWrap (true);
    hint_->setObjectName ("nbmMuted");
    hint_->hide ();
    v->addWidget (hint_);

    table_ = new QTableWidget {kRows + 1, 5, this};
    table_->setHorizontalHeaderLabels ({tr ("Band"), "FT8", "FT4", tr ("Others"), tr ("Tot.")});
    table_->verticalHeader ()->hide ();
    table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table_->setSelectionMode (QAbstractItemView::NoSelection);
    table_->setFocusPolicy (Qt::NoFocus);
    table_->setShowGrid (false);
    table_->setItemDelegate (new CurrentRowDelegate {table_});
    table_->horizontalHeader ()->setSectionResizeMode (QHeaderView::Stretch);
    table_->verticalHeader ()->setDefaultSectionSize (24);
    table_->setVerticalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
    table_->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
    table_->setFixedHeight (24 * (kRows + 1) + 30);
    v->addWidget (table_);

    auto * leg = new QHBoxLayout;
    leg->setSpacing (12);
    auto swatch = [this] (QColor const& c, QString const& text, bool border, QLabel ** outIcon = nullptr) {
        auto * box = new QWidget {this};
        auto * h = new QHBoxLayout {box};
        h->setContentsMargins (0, 0, 0, 0);
        h->setSpacing (5);
        auto * icon = new QLabel {box};
        icon->setPixmap (gridSwatchPixmap (c, border));
        auto * t = new QLabel {text, box};
        t->setObjectName ("nbmMuted");
        h->addWidget (icon);
        h->addWidget (t);
        if (outIcon) *outIcon = icon;
        return box;
      };
    leg->addWidget (swatch (newGridColor_, tr ("new grid on the band"), false, &grid_swatch_));
    leg->addWidget (swatch (newDxccColor_, tr ("new DXCC on the band"), false, &dxcc_swatch_));
    leg->addStretch (1);
    v->addLayout (leg);
    auto * leg2 = new QHBoxLayout;
    leg2->addWidget (swatch (kAccent, tr ("band in use"), true));
    leg2->addStretch (1);
    v->addLayout (leg2);

    connect (what_, QOverload<int>::of (&QComboBox::activated), this, [this] {refresh ();});
    connect (confirmed_, &QCheckBox::toggled, this, [this] {refresh ();});
    setFixedWidth (420);
    refresh ();
  }

  void GridWindow::setStation (QString const& call, QString const& grid)
  {
    auto const c = call.trimmed ().toUpper ();
    auto const gr = grid.trimmed ().left (4).toUpper ();
    if (c == call_ && gr == grid_) return;
    call_ = c;
    grid_ = gr;
    fillCombo ();
    refresh ();
  }

  void GridWindow::setBand (QString const& adifBand)
  {
    auto const b = adifBand.toUpper ();
    if (b == band_) return;
    band_ = b;
    refresh ();
  }

  void GridWindow::setHighlightColors (QColor const& newGrid, QColor const& newDxcc)
  {
    if (newGrid == newGridColor_ && newDxcc == newDxccColor_) return;
    newGridColor_ = newGrid;
    newDxccColor_ = newDxcc;
    if (grid_swatch_) grid_swatch_->setPixmap (gridSwatchPixmap (newGridColor_, false));
    if (dxcc_swatch_) dxcc_swatch_->setPixmap (gridSwatchPixmap (newDxccColor_, false));
    refresh ();
  }

  void GridWindow::fillCombo ()
  {
    // stato del log come JTDX: quanti locatori (o DXCC, nominativi...) diversi per banda e modo
    if (what_->count ()) return;
    what_->addItem (tr ("Grids"), 0);
    what_->addItem (tr ("DXCC"), 1);
    what_->addItem (tr ("Callsigns"), 2);
    what_->addItem (tr ("CQ zones"), 3);
    what_->addItem (tr ("ITU zones"), 4);
    what_->addItem (tr ("Continents"), 5);
  }

  void GridWindow::refresh ()
  {
    if (!what_->count ()) fillCombo ();
    // IC8TEM-Claude (1/1/2027, foto della 1.19): nei temi scuri la tabella restava bianca. Lo stile si rifa' qui, cosi' segue anche
    // il cambio di tema; nei temi chiari e in «WSJT-X classico» i colori sono quelli di sempre
    auto const theme = qApp->property ("nbmTheme").toString ();
    bool const dark = nbm::isDarkTheme (theme);
    auto const tone = [&] (char const * name, char const * light) {return dark ? nbm::themeColor (theme, QLatin1String (name)) : QString {QLatin1String (light)};};
    auto const style = QStringLiteral ("QTableWidget {border: 1px solid %1; border-radius: 8px; background: %2;}"
                                       "QTableWidget::item {padding: 0 8px;}"
                                       "QHeaderView::section {background: %3; color: %4; font-weight: 600; border: 0; padding: 5px 8px;}")
                         .arg (tone ("border", "#D5DCEA"), tone ("panel", "#FFFFFF"), tone ("head", "#E6E8F0"), tone ("fore2", "#1B2430"));
    if (table_->styleSheet () != style)
      {
        table_->setStyleSheet (style);
        // l'intestazione e' piu' alta dei 30 px previsti: la riga «Tot.» usciva tagliata in basso
        table_->ensurePolished ();
        table_->setFixedHeight (24 * (kRows + 1) + qMax (30, table_->horizontalHeader ()->sizeHint ().height () + 4));
      }
    AD1CCty::Record rec {};
    if (!call_.isEmpty () && log_.countries ()) rec = log_.countries ()->lookup (call_);
    auto const dxcc = rec.identity (AD1CCty::EntityView::DXCC).name;
    call_label_->setText (call_.isEmpty () ? QStringLiteral ("—") : call_);
    grid_label_->setText (grid_.isEmpty () ? QStringLiteral ("—") : grid_);
    dxcc_label_->setText (dxcc.isEmpty () ? QStringLiteral ("—") : dxcc);
    cont_label_->setText (call_.isEmpty () ? QStringLiteral ("—") : QString {AD1CCty::continent (rec.continent)});
    cq_label_->setText (call_.isEmpty () ? QStringLiteral ("—") : QString::number (rec.CQ_zone));
    itu_label_->setText (call_.isEmpty () ? QStringLiteral ("—") : QString::number (rec.ITU_zone));

    using K = WorkedBefore::CountKind;
    auto const& wb = log_.worked_before ();
    bool const conf = confirmed_->isChecked ();
    hint_->setVisible (conf && !wb.has_confirmations ());
    auto const kind = static_cast<K> (what_->currentData ().toInt ());
    auto const counts = wb.distinct_counts (kind, conf);
    // novita' sulla banda per la stazione scelta: quadrato e DXCC
    auto const gridCounts = grid_.isEmpty () ? QMap<QString, QVector<int>> {} : wb.counts (K::Grid, grid_, 0, rec.continent, conf);
    auto const dxccCounts = dxcc.isEmpty () ? QMap<QString, QVector<int>> {} : wb.counts (K::Dxcc, dxcc, 0, rec.continent, conf);
    auto sum = [] (QVector<int> const& r) {int s = 0; for (int x : r) s += x; return s;};

    for (int i = 0; i <= kRows; ++i)
      {
        bool const last = i == kRows;
        // colonne: FT8, FT4, altri, totale della banda (elementi diversi, non la somma)
        QVector<int> r = counts.value (last ? QString {} : QString {kBands[i].adif}, QVector<int> (4, 0));
        QStringList cells {last ? tr ("Tot.") : QString::fromUtf8 (kBands[i].label)};
        for (int k = 0; k < 4; ++k) cells << QString::number (r[k]);
        QColor bg {tone ("panel", "#FFFFFF")};
        bool current {false};
        if (last) bg = QColor {tone ("head", "#E6E8F0")};
        else
          {
            if (!grid_.isEmpty () && !sum (gridCounts.value (kBands[i].adif))) bg = newGridColor_;
            if (!dxcc.isEmpty () && !sum (dxccCounts.value (kBands[i].adif))) bg = newDxccColor_;   // vince sul quadrato
            current = band_ == kBands[i].adif;
          }
        for (int c = 0; c < 5; ++c)
          {
            auto * it = table_->item (i, c);
            if (!it) {it = new QTableWidgetItem; table_->setItem (i, c, it);}
            it->setText (cells[c]);
            it->setTextAlignment ((c ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
            it->setBackground (bg);
            it->setForeground (dark ? nbm::readableText (QColor {nbm::themeColor (theme, QStringLiteral ("fore"))}, bg) : QColor {Qt::black});
            auto f = it->font ();
            f.setBold (last || current);
            it->setFont (f);
            it->setData (Qt::UserRole + 1, current);
          }
      }
  }
}
