// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmNotSentWindow.hpp"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmLogWindow.hpp"

namespace nbm
{
  namespace
  {
    constexpr int kEntryRole = Qt::UserRole + 1;
    QString field (notsent::Entry const& e, char const * name) {return logbook::field (e.record, QLatin1String (name)).trimmed ();}
    QString serviceName (notsent::Kind k) {return k == notsent::Kind::Lotw ? QStringLiteral ("LoTW") : LogUpload::name (LogUpload::Service (int (k)));}
  }

  NotSentWindow::NotSentWindow (Hooks hooks, QWidget * parent)
    : QDialog {parent}
    , hooks_ {std::move (hooks)}
    , table_ {new QTableWidget {this}}
    , note_ {new QLabel {this}}
    , send_ {new QPushButton {tr ("Send again"), this}}
    , remove_ {new QPushButton {tr ("Remove from the list"), this}}
  {
    setObjectName (QStringLiteral ("nbmNotSent"));
    setWindowTitle (tr ("QSOs not sent"));
    setAttribute (Qt::WA_DeleteOnClose);
    send_->setObjectName (QStringLiteral ("nbmNotSentSend"));
    remove_->setObjectName (QStringLiteral ("nbmNotSentRemove"));
    auto * head = new QLabel {tr ("Refused by the services, or skipped by TQSL. Nothing goes out until you press «Send again»; a QSO leaves the list when it is accepted."), this};
    head->setWordWrap (true);
    note_->setWordWrap (true);
    note_->hide ();
    table_->setColumnCount (7);
    table_->setHorizontalHeaderLabels ({tr ("Service"), LogWindow::tr ("Date"), LogWindow::tr ("Start"), LogWindow::tr ("Callsign"),
                                        LogWindow::tr ("Band"), LogWindow::tr ("Mode"), tr ("Reason")});
    table_->setSelectionBehavior (QAbstractItemView::SelectRows);
    table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table_->verticalHeader ()->hide ();
    table_->horizontalHeader ()->setStretchLastSection (true);
    auto * close = new QPushButton {LogWindow::tr ("Close"), this};
    auto * buttons = new QHBoxLayout;
    buttons->addWidget (send_);
    buttons->addWidget (remove_);
    buttons->addStretch (1);
    buttons->addWidget (close);
    auto * v = new QVBoxLayout {this};
    v->addWidget (head);
    v->addWidget (table_, 1);
    v->addWidget (note_);
    v->addLayout (buttons);
    for (auto * b : {send_, remove_, close}) b->setAutoDefault (false);
    connect (close, &QPushButton::clicked, this, &QDialog::close);
    auto const enable = [this] {
        bool const any = table_->selectionModel ()->hasSelection ();
        send_->setEnabled (any);
        remove_->setEnabled (any);
      };
    connect (table_, &QTableWidget::itemSelectionChanged, this, enable);
    connect (send_, &QPushButton::clicked, this, [this] {
        auto const off = hooks_.resend (selected ());
        note_->setText (off.isEmpty () ? QString {} : tr ("Automatic upload is off, turn it on first: %1").arg (off.join (QStringLiteral (", "))));
        note_->setVisible (!off.isEmpty ());
        refresh ();
      });
    connect (remove_, &QPushButton::clicked, this, [this] {
        auto const chosen = selected ();
        if (QMessageBox::question (this, windowTitle (), tr ("Remove %1 QSOs from this list? They stay in the log.").arg (chosen.size ())) != QMessageBox::Yes) return;
        hooks_.remove (chosen);
        refresh ();
      });
    resize (860, 420);
    refresh ();
    table_->resizeColumnsToContents ();
    enable ();
  }

  NotSentWindow::Entries NotSentWindow::selected () const
  {
    Entries out;
    for (auto const& i : table_->selectionModel ()->selectedRows ()) out << entries_.value (table_->item (i.row (), 0)->data (kEntryRole).toInt ());
    return out;
  }

  // la risposta di un servizio puo' arrivare mentre l'operatore sceglie: la scelta resta
  void NotSentWindow::refresh ()
  {
    QSet<QString> before;
    for (auto const& e : selected ()) before << notsent::key (e);
    entries_ = hooks_.load ();
    auto const queued = hooks_.queued ();
    table_->clearSelection ();
    table_->setRowCount (entries_.size ());
    auto const mode = table_->selectionMode ();
    table_->setSelectionMode (QAbstractItemView::MultiSelection);
    for (int r = 0; r < entries_.size (); ++r)
      {
        auto const& e = entries_[r];
        auto const date = field (e, "QSO_DATE"), time = field (e, "TIME_ON"), sub = field (e, "SUBMODE");
        auto reason = e.reason.isEmpty () && e.kind == notsent::Kind::Lotw ? tr ("Skipped by TQSL: already sent, or outside the dates of the certificate") : e.reason;
        if (queued.contains (notsent::key (e))) reason = tr ("Waiting in the queue") + QStringLiteral (" · ") + reason;
        int c = 0;
        for (auto const& text : {serviceName (e.kind), QStringLiteral ("%1-%2-%3").arg (date.left (4), date.mid (4, 2), date.mid (6, 2)),
                                 QStringLiteral ("%1:%2").arg (time.left (2), time.mid (2, 2)), field (e, "CALL").toUpper (), field (e, "BAND"),
                                 sub.isEmpty () ? field (e, "MODE") : sub, reason})
          {
            auto * it = new QTableWidgetItem {text};
            if (!c) it->setData (kEntryRole, r);
            if (c == 6) it->setToolTip (text);
            table_->setItem (r, c++, it);
          }
        if (before.contains (notsent::key (e))) table_->selectRow (r);
      }
    table_->setSelectionMode (mode);
  }
}
