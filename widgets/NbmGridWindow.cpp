#include "NbmGridWindow.hpp"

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

  QColor const kNewGrid {0xc8, 0xf2, 0xcf};
  QColor const kNewDxcc {0xe9, 0xc8, 0xf5};
  QColor const kAccent {0x1f, 0x6f, 0xd1};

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

    table_ = new QTableWidget {kRows + 1, 5, this};
    table_->setHorizontalHeaderLabels ({tr ("Band"), "FT8", "FT4", tr ("Others"), tr ("Tot.")});
    table_->verticalHeader ()->hide ();
    table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table_->setSelectionMode (QAbstractItemView::NoSelection);
    table_->setFocusPolicy (Qt::NoFocus);
    table_->setShowGrid (false);
    table_->setItemDelegate (new CurrentRowDelegate {table_});
    table_->setStyleSheet ("QTableWidget {border: 1px solid #D5DCEA; border-radius: 8px; background: white;}"
                           "QTableWidget::item {padding: 0 8px;}"
                           "QHeaderView::section {background: #E6E8F0; color: #1B2430; font-weight: 600; border: 0; padding: 5px 8px;}");
    table_->horizontalHeader ()->setSectionResizeMode (QHeaderView::Stretch);
    table_->verticalHeader ()->setDefaultSectionSize (24);
    table_->setVerticalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
    table_->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
    table_->setFixedHeight (24 * (kRows + 1) + 30);
    v->addWidget (table_);

    auto * leg = new QHBoxLayout;
    leg->setSpacing (12);
    auto swatch = [this] (QColor const& c, QString const& text, bool border) {
        // quadratino disegnato (il testo ricco di QLabel non fa i bordi)
        QPixmap pm {12, 12};
        pm.fill (Qt::transparent);
        {
          QPainter p {&pm};
          p.setRenderHint (QPainter::Antialiasing);
          p.setBrush (border ? QColor {Qt::white} : c);
          p.setPen (border ? QPen {c, 2} : Qt::NoPen);
          p.drawRoundedRect (QRectF {1, 1, 10, 10}, 3, 3);
        }
        auto * box = new QWidget {this};
        auto * h = new QHBoxLayout {box};
        h->setContentsMargins (0, 0, 0, 0);
        h->setSpacing (5);
        auto * icon = new QLabel {box};
        icon->setPixmap (pm);
        auto * t = new QLabel {text, box};
        t->setObjectName ("nbmMuted");
        h->addWidget (icon);
        h->addWidget (t);
        return box;
      };
    leg->addWidget (swatch (kNewGrid, tr ("new grid on the band"), false));
    leg->addWidget (swatch (kNewDxcc, tr ("new DXCC on the band"), false));
    leg->addStretch (1);
    v->addLayout (leg);
    auto * leg2 = new QHBoxLayout;
    leg2->addWidget (swatch (kAccent, tr ("band in use"), true));
    leg2->addStretch (1);
    v->addLayout (leg2);

    connect (what_, QOverload<int>::of (&QComboBox::activated), this, [this] {refresh ();});
    connect (confirmed_, &QCheckBox::toggled, this, [this] {refresh ();});
    setFixedWidth (380);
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

  void GridWindow::fillCombo ()
  {
    int const keep = what_->currentData ().isValid () ? what_->currentData ().toInt () : 0;
    QSignalBlocker block {what_};
    what_->clear ();
    AD1CCty::Record rec {};
    if (!call_.isEmpty () && log_.countries ()) rec = log_.countries ()->lookup (call_);
    auto const dxcc = rec.identity (AD1CCty::EntityView::DXCC).name;
    what_->addItem (tr ("Locator %1").arg (grid_), 0);
    what_->addItem (tr ("DXCC %1").arg (dxcc), 1);
    what_->addItem (tr ("Callsign %1").arg (call_), 2);
    what_->addItem (tr ("CQ zone %1").arg (rec.CQ_zone), 3);
    what_->addItem (tr ("ITU zone %1").arg (rec.ITU_zone), 4);
    what_->addItem (tr ("Continent %1").arg (QString {AD1CCty::continent (rec.continent)}), 5);
    int const at = what_->findData (keep);
    what_->setCurrentIndex (at < 0 ? 0 : at);
  }

  void GridWindow::refresh ()
  {
    if (!what_->count ()) fillCombo ();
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
    auto const kind = static_cast<K> (what_->currentData ().toInt ());
    QString valueText;
    int number {0};
    switch (kind)
      {
      case K::Grid: valueText = grid_; break;
      case K::Dxcc: valueText = dxcc; break;
      case K::Call: valueText = call_; break;
      case K::CQZone: number = rec.CQ_zone; break;
      case K::ITUZone: number = rec.ITU_zone; break;
      case K::Continent: break;
      }
    bool const empty = call_.isEmpty () && grid_.isEmpty ();
    auto const counts = empty ? QMap<QString, QVector<int>> {} : wb.counts (kind, valueText, number, rec.continent, conf);
    // novita' sulla banda: quadrato e DXCC, indipendenti da cosa si sta contando
    auto const gridCounts = grid_.isEmpty () ? QMap<QString, QVector<int>> {} : wb.counts (K::Grid, grid_, 0, rec.continent, conf);
    auto const dxccCounts = dxcc.isEmpty () ? QMap<QString, QVector<int>> {} : wb.counts (K::Dxcc, dxcc, 0, rec.continent, conf);
    auto sum = [] (QVector<int> const& r) {int s = 0; for (int x : r) s += x; return s;};

    QVector<int> tot (3, 0);
    for (int i = 0; i <= kRows; ++i)
      {
        bool const last = i == kRows;
        QVector<int> r = last ? tot : counts.value (kBands[i].adif, QVector<int> (3, 0));
        if (!last) for (int k = 0; k < 3; ++k) tot[k] += r[k];
        QStringList cells {last ? tr ("Tot.") : QString::fromUtf8 (kBands[i].label)};
        for (int k = 0; k < 3; ++k) cells << QString::number (r[k]);
        cells << QString::number (sum (r));
        QColor bg = Qt::white;
        bool current {false};
        if (last) bg = QColor {0xe6, 0xe8, 0xf0};
        else
          {
            if (!grid_.isEmpty () && !sum (gridCounts.value (kBands[i].adif))) bg = kNewGrid;
            if (!dxcc.isEmpty () && !sum (dxccCounts.value (kBands[i].adif))) bg = kNewDxcc;   // vince sul quadrato
            current = band_ == kBands[i].adif;
          }
        for (int c = 0; c < 5; ++c)
          {
            auto * it = table_->item (i, c);
            if (!it) {it = new QTableWidgetItem; table_->setItem (i, c, it);}
            it->setText (cells[c]);
            it->setTextAlignment ((c ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
            it->setBackground (bg);
            it->setForeground (Qt::black);
            auto f = it->font ();
            f.setBold (last || current);
            it->setFont (f);
            it->setData (Qt::UserRole + 1, current);
          }
      }
  }
}
