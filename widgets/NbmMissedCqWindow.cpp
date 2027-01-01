// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 183: finestra «CQ persi», vedi NbmMissedCqWindow.hpp
// IC8TEM-Claude (10/12, voce 183, IC8TEM: «ok apri sessione e compila»): idea di VU3EXH (firmware sBITX), codice
// scritto da zero. Il doppio clic su una riga chiama la stazione come il doppio clic sulla riga decodificata
// (stessa strada della finestra principale: e' l'operatore a sceglierla, la TX segue le sue impostazioni).
#include "NbmMissedCqWindow.hpp"

#include <QDateTime>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>

namespace nbm
{
  MissedCqWindow::MissedCqWindow (QWidget * parent)
    : QWidget {parent, Qt::Tool}
    , table_ {new QTableWidget {0, 5, this}}
    , info_ {new QLabel {this}}
    , timer_ {new QTimer {this}}
  {
    setObjectName (QStringLiteral ("nbmMissedCqWindow"));
    setProperty ("nbmWindow", true);   // foto della 1.19 (1/1/2027): sfondo del tema, se no nei temi scuri restava chiara
    setAttribute (Qt::WA_StyledBackground);
    setWindowTitle (tr ("Missed CQs"));
    resize (440, 360);
    auto * v = new QVBoxLayout {this};
    auto * hint = new QLabel {tr ("Who called CQ and is not in the log on that band (collected only while this window is open, "
                                  "at most %1). Double click: call it, like a double click on the decoded line.")
                                .arg (missedcq::kMaxEntries), this};
    hint->setWordWrap (true);
    hint->setObjectName ("nbmMuted");
    v->addWidget (hint);
    table_->setHorizontalHeaderLabels ({tr ("Call"), tr ("Band"), tr ("SNR"), tr ("Heard"), tr ("Last heard")});
    table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior (QAbstractItemView::SelectRows);
    table_->setSelectionMode (QAbstractItemView::SingleSelection);
    table_->verticalHeader ()->hide ();
    table_->horizontalHeader ()->setStretchLastSection (true);
    table_->setAlternatingRowColors (true);
    v->addWidget (table_, 1);
    auto * h = new QHBoxLayout;
    h->addWidget (info_, 1);
    auto * clear = new QPushButton {tr ("Clear"), this};
    connect (clear, &QPushButton::clicked, this, [this] {store_.clear (); refresh ();});
    h->addWidget (clear);
    v->addLayout (h);
    connect (table_, &QTableWidget::cellDoubleClicked, this, [this] (int row, int) {
        auto * it = table_->item (row, 0);
        if (!it) return;
        auto const line = it->data (Qt::UserRole).toString ();
        auto const mode = it->data (Qt::UserRole + 1).toString ();
        auto * b = table_->item (row, 1);
        if (!line.isEmpty () && b) Q_EMIT callRequested (line, mode, b->text ());
      });
    // «da quanto tempo» cambia da solo: ogni 5 s, e solo con la finestra visibile.
    // IC8TEM-Claude (11/12, voce 183, revisione): le righe si riordinano solo se e' arrivato un CQ nuovo e il mouse
    // NON e' sulla tabella; prima si riordinavano a ogni giro e, se il riordino cadeva fra i due clic del doppio
    // clic, si chiamava la stazione finita sotto il mouse (con «doppio clic = Abilita TX» anche la TX verso di lei).
    // Altrimenti si aggiorna solo la colonna «da quanto tempo».
    timer_->setInterval (5000);
    connect (timer_, &QTimer::timeout, this, [this] {refresh (dirty_ && !table_->viewport ()->underMouse ());});
    refresh ();
  }

  void MissedCqWindow::showEvent (QShowEvent * e)
  {
    QWidget::showEvent (e);
    timer_->start ();
    refresh ();
  }

  void MissedCqWindow::hideEvent (QHideEvent * e)
  {
    QWidget::hideEvent (e);
    timer_->stop ();
  }

  void MissedCqWindow::noteCq (QString const& call, QString const& band, QString const& mode, int snr, QString const& line, bool worked)
  {
    store_.note (call, band, mode, snr, QDateTime::currentMSecsSinceEpoch (), line, worked);
    dirty_ = true;   // la tabella si ridisegna al prossimo giro del timer (non per ogni riga)
  }

  void MissedCqWindow::noteWorked (QString const& call, QString const& band)
  {
    store_.worked (call, band);
    dirty_ = true;
  }

  void MissedCqWindow::refresh (bool full)
  {
    if (!isVisible ()) return;
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    if (!full)
      {
        for (int r = 0; r < table_->rowCount (); ++r)
          {
            auto * a = table_->item (r, 0);
            auto * t = table_->item (r, 4);
            if (a && t) t->setText (missedcq::ago (now - a->data (Qt::UserRole + 2).toLongLong ()));
          }
        return;
      }
    dirty_ = false;
    auto const list = store_.sorted ();
    QString selected;
    if (auto * it = table_->currentRow () >= 0 ? table_->item (table_->currentRow (), 0) : nullptr) selected = it->text () + '|' + table_->item (table_->currentRow (), 1)->text ();
    table_->setUpdatesEnabled (false);
    table_->setRowCount (list.size ());
    int selRow = -1;
    for (int r = 0; r < list.size (); ++r)
      {
        auto const& e = list[r];
        auto set = [&] (int c, QString const& t, bool right = false) {
            auto * it = table_->item (r, c);
            if (!it) {it = new QTableWidgetItem; table_->setItem (r, c, it);}
            it->setText (t);
            if (right) it->setTextAlignment (Qt::AlignRight | Qt::AlignVCenter);
            return it;
          };
        auto * first = set (0, e.call);
        first->setData (Qt::UserRole, e.line);
        first->setData (Qt::UserRole + 1, e.mode);
        first->setData (Qt::UserRole + 2, e.lastMs);
        set (1, e.band);
        set (2, QString::number (e.snr), true);
        set (3, QString::number (e.count), true);
        set (4, missedcq::ago (now - e.lastMs), true);
        if (selected == e.call + '|' + e.band) selRow = r;
      }
    if (selRow >= 0) table_->setCurrentCell (selRow, 0);
    table_->setUpdatesEnabled (true);
    info_->setText (tr ("%n station(s)", "", list.size ()));
  }
}
