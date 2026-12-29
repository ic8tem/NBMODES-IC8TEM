// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmKiwiPanel.hpp"

#include <QComboBox>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

namespace nbm
{
  QString KiwiPanel::addressTitle () {return tr ("Receiver address (File or DLL)");}

  KiwiPanel::KiwiPanel (QLineEdit * address, QStringList const& stored, QWidget * parent)
    : QWidget {parent}
    , address_ {address}
    , list_ {kiwilist::read (stored)}
    , known_ {new QComboBox}
    , favorite_ {new QToolButton}
    , remove_ {new QToolButton}
    , state_ {new QLabel}
  {
    known_->setObjectName (QStringLiteral ("nbmKiwiKnown"));
    known_->setSizeAdjustPolicy (QComboBox::AdjustToMinimumContentsLengthWithIcon);
    known_->setMinimumContentsLength (20);
    favorite_->setObjectName (QStringLiteral ("nbmKiwiFavorite"));
    favorite_->setText (QStringLiteral ("★"));
    favorite_->setCheckable (true);
    favorite_->setToolTip (tr ("Favorite: stays at the top of the list"));
    remove_->setObjectName (QStringLiteral ("nbmKiwiRemove"));
    remove_->setText (QStringLiteral ("✕"));
    remove_->setToolTip (tr ("Removes this receiver from the list"));
    auto * open = new QPushButton {tr ("Public list…")};
    open->setObjectName (QStringLiteral ("nbmKiwiPublic"));
    open->setAutoDefault (false);
    open->setToolTip (tr ("Opens the public list of KiwiSDR receivers in your browser. Choose one, copy the address of its page, "
                          "close the page (it takes up a place) and paste the address here."));
    auto * help = new QLabel {tr ("Paste the address of the KiwiSDR web page as it is. The frequency is the one of NBMODES: "
                                  "without a radio, choose the band in the main window.")};
    help->setWordWrap (true);
    state_->setObjectName (QStringLiteral ("nbmKiwiState"));
    state_->setWordWrap (true);
    state_->setTextFormat (Qt::PlainText);           // ci finisce quello che si incolla

    auto * row = new QHBoxLayout;
    row->addWidget (known_, 1);
    row->addWidget (favorite_);
    row->addWidget (remove_);
    row->addWidget (open);
    auto * all = new QVBoxLayout {this};
    all->setContentsMargins (0, 0, 0, 0);
    all->addWidget (state_);
    all->addLayout (row);
    all->addWidget (help);

    connect (address_, &QLineEdit::textChanged, this, [this] {refresh ();});
    connect (known_, QOverload<int>::of (&QComboBox::activated), this, [this] (int i) {
        if (i > 0) address_->setText (list_[i - 1].text);
      });
    connect (favorite_, &QToolButton::clicked, this, [this] (bool on) {
        kiwilist::put (list_, kiwi::withoutPage (address_->text ()), on);
        refresh ();
      });
    connect (remove_, &QToolButton::clicked, this, [this] {
        int const i = kiwilist::find (list_, address_->text ());
        if (i >= 0) list_.removeAt (i);
        refresh ();
      });
    // solo il browser dell'operatore: NBMODES non legge l'elenco
    connect (open, &QPushButton::clicked, this, [] {QDesktopServices::openUrl (QUrl {QStringLiteral ("http://rx.kiwisdr.com/")});});
    refresh ();
  }

  QStringList KiwiPanel::accept ()
  {
    address_->setText (kiwi::withoutPage (address_->text ()));
    kiwilist::used (list_, address_->text ());
    refresh ();
    return kiwilist::write (list_);
  }

  void KiwiPanel::refresh ()
  {
    auto const text = address_->text ();
    auto const o = kiwi::parseDevice (text);
    int const here = kiwilist::find (list_, text);
    {
      QSignalBlocker block {known_};
      known_->clear ();
      known_->addItem (tr ("Receivers used and favorites"));
      // mai la password: solo host e porta
      for (auto const& e : list_) known_->addItem ((e.favorite ? QStringLiteral ("★ ") : QString {}) + kiwilist::key (e.text));
      known_->setCurrentIndex (here + 1);
    }
    known_->setEnabled (!list_.isEmpty ());
    favorite_->setEnabled (o.ok);
    favorite_->setChecked (here >= 0 && list_[here].favorite);
    remove_->setEnabled (here >= 0);
    state_->setText (o.ok ? QStringLiteral ("✓ ") + kiwilist::key (text) : o.error);
  }
}
