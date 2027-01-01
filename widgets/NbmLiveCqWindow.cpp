// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmLiveCqWindow.hpp"

#include <QCheckBox>
#include <QCloseEvent>
#include <QHeaderView>
#include <QLabel>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>

namespace nbm
{
  LiveCqWindow::LiveCqWindow (livecq::Reader * reader, QSettings * settings, QWidget * parent)
    : QWidget {parent, Qt::Window}
    , reader_ {reader}
    , settings_ {settings}
  {
    setObjectName (QStringLiteral ("nbmLiveCqWindow"));
    setProperty ("nbmWindow", true);   // foto della 1.19 (1/1/2027): sfondo del tema, se no nei temi scuri restava chiara
    setAttribute (Qt::WA_StyledBackground);
    setAttribute (Qt::WA_DeleteOnClose);
    setWindowTitle (QStringLiteral ("LiveCQ (N6NU)"));
    auto * v = new QVBoxLayout {this};
    read_ = new QCheckBox {tr ("Read from the site once a minute"), this};
    read_->setObjectName ("nbmLiveCqRead");
    read_->setToolTip (tr ("Asks livecq.n6nu.org who was heard in the last hour on the band in use. Only while this window is open, never during decoding or transmission. Your callsign is not sent."));
    read_->setChecked (settings_ && settings_->value ("NBM/LiveCq/Read", false).toBool ());
    v->addWidget (read_);
    status_ = new QLabel {this};
    status_->setObjectName ("nbmMuted");
    status_->setWordWrap (true);
    status_->setTextFormat (Qt::PlainText);
    v->addWidget (status_);

    table_ = new QTableWidget {0, 10, this};
    table_->setObjectName ("nbmLiveCqTable");
    table_->setHorizontalHeaderLabels ({"UTC", tr ("Call"), tr ("Locator"), tr ("Mode"), tr ("Message"), "dB", "DT", "MHz", tr ("Heard by"), tr ("Program")});
    // colonne alla misura del testo, fisse: nessun ricalcolo a ogni lettura (PC vecchi)
    auto const fm = fontMetrics ();
    char const * const sample[] {"00:00:00", "EA8/IC8TEM", "JN70CN", "Q65-120E", "> EA8/IC8TEM", "-30", "-0.0", "10368.000", "IC8TEM JN70CN", "WSJT-X"};
    for (int c = 0; c < 10; ++c)
      table_->setColumnWidth (c, qMax (fm.horizontalAdvance (QLatin1String {sample[c]}), fm.horizontalAdvance (table_->horizontalHeaderItem (c)->text ())) + 20);
    table_->horizontalHeader ()->setStretchLastSection (true);
    table_->verticalHeader ()->hide ();
    table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior (QAbstractItemView::SelectRows);
    table_->setSelectionMode (QAbstractItemView::SingleSelection);
    v->addWidget (table_, 1);
    auto * hint = new QLabel {tr ("Double click: DX call, locator and frequency. Mode and period stay yours, TX never starts."), this};
    hint->setObjectName ("nbmMuted");
    hint->setWordWrap (true);
    v->addWidget (hint);

    connect (read_, &QCheckBox::toggled, this, [this] (bool on) {
        if (settings_) settings_->setValue ("NBM/LiveCq/Read", on);
        if (!on) fill ({});
        updateActive ();
      });
    connect (table_, &QTableWidget::cellDoubleClicked, this, [this] (int row, int) {
        if (row >= 0 && row < rows_.size ()) Q_EMIT activated (rows_.at (row));
      });
    if (reader_)
      {
        connect (reader_, &livecq::Reader::reports, this, &LiveCqWindow::fill);
        connect (reader_, &livecq::Reader::stateChanged, this, &LiveCqWindow::updateState);
      }
    updateState ();
    auto const g = settings_ ? settings_->value ("NBM/LiveCq/Geometry").toByteArray () : QByteArray {};
    if (g.isEmpty () || !restoreGeometry (g)) resize (820, 420);
  }

  LiveCqWindow::~LiveCqWindow ()
  {
    if (reader_)
      {
        disconnect (reader_, nullptr, this, nullptr);
        reader_->setActive (false);
      }
  }

  LiveCqWindow * LiveCqWindow::find (QObject * parent)
  {
    return parent ? parent->findChild<LiveCqWindow *> (QStringLiteral ("nbmLiveCqWindow"), Qt::FindDirectChildrenOnly) : nullptr;
  }

  void LiveCqWindow::updateActive ()
  {
    if (reader_) reader_->setActive (read_->isChecked () && isVisible () && !isMinimized ());
  }

  void LiveCqWindow::updateState ()
  {
    using State = livecq::Reader::State;
    auto const state = reader_ ? reader_->state () : State::Off;
    QString text;
    switch (state)
      {
      case State::Off: text = tr ("Reading is off."); break;
      case State::NoBand: text = tr ("The site does not cover this band."); break;
      case State::Waiting: text = tr ("Waiting for the site…"); break;
      case State::Ok:
        updated_ = QDateTime::currentDateTimeUtc ().toString ("hh:mm:ss");
        text = tr ("Updated at %1 UTC, band %2 MHz: %3 reports in the last hour.").arg (updated_).arg (reader_->band ()).arg (rows_.size ());
        break;
      case State::Failing:
        text = tr ("The site is not answering. Next try at %1 UTC.")
          .arg (QDateTime::currentDateTimeUtc ().addMSecs (reader_->msToNext ()).toString ("hh:mm"));
        break;
      }
    status_->setText (text);
  }

  void LiveCqWindow::fill (QVector<livecq::Report> const& rows)
  {
    rows_ = rows;
    table_->setUpdatesEnabled (false);
    table_->setRowCount (rows_.size ());
    for (int i = 0; i < rows_.size (); ++i)
      {
        auto const& r = rows_.at (i);
        QString const cells[] {r.utc.toString ("hh:mm:ss"), r.call, r.grid, r.mode,
          r.to.isEmpty () ? r.qrz ? QStringLiteral ("QRZ") : QStringLiteral ("CQ") : QStringLiteral ("→ ") + r.to,
          QString::number (r.dB), QString::number (r.dt, 'f', 1), QString::number (r.dialHz / 1.e6, 'f', 3),
          r.spotterGrid.isEmpty () ? r.spotter : r.spotter + ' ' + r.spotterGrid, r.app};
        for (int c = 0; c < 10; ++c)
          {
            auto * item = table_->item (i, c);
            if (!item) table_->setItem (i, c, item = new QTableWidgetItem);
            item->setText (cells[c]);
          }
      }
    table_->clearSelection ();
    table_->setUpdatesEnabled (true);
  }

  void LiveCqWindow::showEvent (QShowEvent * e)
  {
    QWidget::showEvent (e);
    updateActive ();
  }

  void LiveCqWindow::hideEvent (QHideEvent * e)
  {
    QWidget::hideEvent (e);
    updateActive ();
  }

  void LiveCqWindow::changeEvent (QEvent * e)
  {
    QWidget::changeEvent (e);
    if (e->type () == QEvent::WindowStateChange) updateActive ();
  }

  void LiveCqWindow::closeEvent (QCloseEvent * e)
  {
    if (settings_) settings_->setValue ("NBM/LiveCq/Geometry", saveGeometry ());
    QWidget::closeEvent (e);
  }
}
