// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmKstDialog.hpp"
#include "NbmKstChat.hpp"   // per nbm::KstMessage

#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>

namespace
{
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
}

namespace nbm
{
  KstDialog::KstDialog (QWidget * parent)
    : QDialog {parent}
  {
    setWindowTitle (tr ("KST chat"));
    setWindowFlag (Qt::Window, true);
    resize (820, 460);

    messages_ = new QPlainTextEdit {this};
    messages_->setReadOnly (true);
    messages_->setMaximumBlockCount (2000);
    messages_->setPlaceholderText (tr ("Chat messages appear here"));

    stations_ = new QTableWidget {0, 6, this};
    stations_->setHorizontalHeaderLabels ({tr ("Call"), tr ("Loc"), tr ("km"), tr ("Az°"), tr ("Air"), tr ("PSK")});
    stations_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    stations_->setSelectionBehavior (QAbstractItemView::SelectRows);
    stations_->setSelectionMode (QAbstractItemView::SingleSelection);
    stations_->setSortingEnabled (true);
    stations_->verticalHeader ()->setVisible (false);
    stations_->horizontalHeader ()->setStretchLastSection (false);
    stations_->horizontalHeader ()->setSectionResizeMode (0, QHeaderView::Stretch);
    connect (stations_, &QTableWidget::cellDoubleClicked, this, [this] (int row, int) {
        auto * it = stations_->item (row, 0);
        if (it) Q_EMIT stationPicked (it->text ());
      });

    auto * split = new QSplitter {Qt::Horizontal, this};
    split->addWidget (messages_);
    split->addWidget (stations_);
    split->setStretchFactor (0, 3);
    split->setStretchFactor (1, 2);

    input_ = new QLineEdit {this};
    input_->setPlaceholderText (tr ("Message, or a command starting with /"));
    auto * send = new QPushButton {tr ("Send"), this};
    auto * refresh = new QPushButton {tr ("Users"), this};
    connect (input_, &QLineEdit::returnPressed, this, &KstDialog::onSend);
    connect (send, &QPushButton::clicked, this, &KstDialog::onSend);
    connect (refresh, &QPushButton::clicked, this, [this] {Q_EMIT refreshUsers ();});

    auto * row = new QHBoxLayout;
    row->addWidget (input_, 1);
    row->addWidget (send);
    row->addWidget (refresh);

    state_ = new QLabel {tr ("not connected"), this};
    state_->setStyleSheet ("color:#888;");

    auto * lay = new QVBoxLayout {this};
    lay->addWidget (split, 1);
    lay->addLayout (row);
    lay->addWidget (state_);
  }

  void KstDialog::onSend ()
  {
    auto const t = input_->text ().trimmed ();
    if (t.isEmpty ()) return;
    if (t.startsWith ('/')) Q_EMIT sendCommand (t);
    else Q_EMIT sendText (t);
    input_->clear ();
  }

  void KstDialog::appendMessage (KstMessage const& m)
  {
    auto const hhmm = m.utc.isValid () ? m.utc.toString ("HHmm") : QString {};
    if (m.from.isEmpty ())
      messages_->appendPlainText (m.text);                               // riga di servizio
    else
      messages_->appendPlainText (QStringLiteral ("%1 %2  %3").arg (hhmm, m.from, m.text).trimmed ());
  }

  void KstDialog::setStations (QList<KstStationRow> const& rows)
  {
    stations_->setSortingEnabled (false);
    stations_->setRowCount (rows.size ());
    int r = 0;
    for (auto const& s : rows)
      {
        auto * call = new QTableWidgetItem {s.call};
        auto * loc  = new QTableWidgetItem {s.grid};
        auto * km   = new QTableWidgetItem;
        km->setData (Qt::DisplayRole, s.distanceKm > 0 ? int (s.distanceKm + 0.5) : 0);
        auto * az   = new QTableWidgetItem;
        az->setData (Qt::DisplayRole, s.distanceKm > 0 ? int (s.azimuthDeg + 0.5) : 0);
        auto * air  = new QTableWidgetItem {s.air == KstAir::None ? QString {} : QStringLiteral ("●")};
        if (s.air != KstAir::None) {air->setForeground (airColor (s.air)); air->setToolTip (airTip (s.air));}
        air->setTextAlignment (Qt::AlignCenter);
        auto * psk  = new QTableWidgetItem {s.psk ? QStringLiteral ("■") : QString {}};
        if (s.psk) {psk->setForeground (QColor {0x27, 0xae, 0x60}); psk->setToolTip (tr ("on PSKReporter"));}
        psk->setTextAlignment (Qt::AlignCenter);
        stations_->setItem (r, 0, call);
        stations_->setItem (r, 1, loc);
        stations_->setItem (r, 2, km);
        stations_->setItem (r, 3, az);
        stations_->setItem (r, 4, air);
        stations_->setItem (r, 5, psk);
        ++r;
      }
    stations_->setSortingEnabled (true);
    stations_->resizeColumnsToContents ();
    stations_->horizontalHeader ()->setSectionResizeMode (0, QHeaderView::Stretch);
  }

  void KstDialog::setState (QString const& state)
  {
    state_->setText (state);
  }
}
