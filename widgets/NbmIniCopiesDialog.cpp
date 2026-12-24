// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmIniCopiesDialog.hpp"

#include <QDate>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "NbmIniBackup.hpp"

namespace nbm
{
  IniCopiesDialog::IniCopiesDialog (QString const& ini, QWidget * parent)
    : QDialog {parent}
    , ini_ {ini}
  {
    setObjectName (QStringLiteral ("nbmIniCopiesDialog"));
    setWindowTitle (tr ("Settings of the past days"));
    auto * note = new QLabel {tr ("NBMODES keeps a copy of the settings for each of the last 7 days it was used. "
                                  "Going back changes radio, audio, profiles and all the options; the log and ALL.TXT are not touched."), this};
    note->setWordWrap (true);
    list_ = new QTreeWidget {this};
    list_->setObjectName (QStringLiteral ("nbmIniCopiesList"));
    list_->setRootIsDecorated (false);
    list_->setAllColumnsShowFocus (true);
    list_->setHeaderLabels ({tr ("Day"), tr ("Callsign"), tr ("Radio"), tr ("Audio input")});
    pending_ = new QLabel {tr ("The chosen settings will be back at the next start of NBMODES."), this};
    pending_->setObjectName (QStringLiteral ("nbmIniCopiesPending"));
    pending_->setWordWrap (true);
    auto button = [this] (QString const& text, char const * name) {
        auto * b = new QPushButton {text, this};
        b->setObjectName (QLatin1String (name));
        b->setAutoDefault (false);
        return b;
      };
    restore_ = button (tr ("Go back to this day…"), "nbmIniCopiesRestore");
    cancel_ = button (tr ("Keep the current settings"), "nbmIniCopiesCancel");
    auto * close = button (tr ("Close"), "nbmIniCopiesClose");
    auto * row = new QHBoxLayout;
    row->addWidget (restore_);
    row->addWidget (cancel_);
    row->addStretch (1);
    row->addWidget (close);
    auto * all = new QVBoxLayout {this};
    all->addWidget (note);
    all->addWidget (list_, 1);
    all->addWidget (pending_);
    all->addLayout (row);

    connect (list_, &QTreeWidget::currentItemChanged, this, [this] {refresh ();});
    connect (restore_, &QPushButton::clicked, this, [this] {restore ();});
    connect (cancel_, &QPushButton::clicked, this, [this] {inibackup::cancelRestore (ini_); refresh ();});
    connect (close, &QPushButton::clicked, this, &QDialog::reject);
    fill ();
  }

  void IniCopiesDialog::fill ()
  {
    auto const add = [this] (QString const& title, QString const& path) {
        // una copia rovinata (disco) non si propone
        if (inibackup::checkFile (path) != inibackup::Health::Good) return;
        QSettings const s {path, QSettings::IniFormat};
        auto const value = [&s] (char const * key) {return s.value (QStringLiteral ("Configuration/") + QLatin1String (key)).toString ();};
        auto const rig = value ("Rig");
        auto * item = new QTreeWidgetItem {list_};
        item->setText (0, title);
        item->setText (1, value ("MyCall"));
        item->setText (2, rig == QLatin1String ("None") ? QString {} : rig);
        item->setText (3, value ("SoundInName"));
        item->setData (0, Qt::UserRole, path);
      };
    auto const before = inibackup::beforeRestorePath (ini_);
    if (QFileInfo::exists (before)) add (tr ("Before the last time you went back"), before);
    auto const today = QDate::currentDate ();
    for (auto const& day : inibackup::dailyDays (ini_))
      {
        auto const date = locale ().toString (day, QLocale::ShortFormat);
        add (day == today ? tr ("Today, first start (%1)").arg (date) : locale ().dayName (day.dayOfWeek ()) + ' ' + date,
             inibackup::dailyPath (ini_, day));
      }
    int width = 40;   // cornice e barra di scorrimento
    for (int c = 0; c < 4; ++c) {list_->resizeColumnToContents (c); width += list_->columnWidth (c);}
    // IC8TEM-Claude (24/12, voce 739, controllo a video): la finestra nasceva stretta e la radio restava fuori vista
    list_->setMinimumWidth (qBound (380, width, 640));
    refresh ();
  }

  void IniCopiesDialog::refresh ()
  {
    bool const waiting = inibackup::restorePending (ini_);
    restore_->setEnabled (list_->currentItem ());
    pending_->setVisible (waiting);
    cancel_->setVisible (waiting);
  }

  bool IniCopiesDialog::request ()
  {
    auto const * item = list_->currentItem ();
    bool const ok = item && inibackup::requestRestore (ini_, item->data (0, Qt::UserRole).toString ());
    refresh ();
    return ok;
  }

  void IniCopiesDialog::restore ()
  {
    auto const * item = list_->currentItem ();
    if (!item) return;
    QMessageBox ask {QMessageBox::Question, windowTitle (),
                     tr ("Go back to these settings: %1?\n\nNBMODES closes now: open it again and you will find them. "
                         "The current settings are kept and stay in this list.").arg (item->text (0)),
                     QMessageBox::Cancel, this};
    auto * go = ask.addButton (tr ("Close NBMODES and go back"), QMessageBox::AcceptRole);
    ask.setDefaultButton (QMessageBox::Cancel);
    ask.exec ();
    if (ask.clickedButton () != go) return;
    if (request ()) accept ();
    else QMessageBox::warning (this, windowTitle (), tr ("The settings file cannot be written: nothing was changed."));
  }
}
