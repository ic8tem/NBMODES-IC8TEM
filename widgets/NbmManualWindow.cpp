// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12): finestra del manuale NBMODES (vedi NbmManualWindow.hpp).
#include "NbmManualWindow.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QShortcut>
#include <QStringList>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextDocument>
#include <QUrl>
#include <QVBoxLayout>

#include "Logger.hpp"

namespace
{
  QString htmlResource (QString const& lang) {return QStringLiteral (":/manual/manual_%1.html").arg (lang);}
  QString pdfResource (QString const& lang) {return QStringLiteral (":/manual/NBMODES-manuale-%1.pdf").arg (lang);}
}

namespace nbm
{
  QString ManualWindow::manualLanguage (QString const& language)
  {
    QStringList tries;
    auto const wanted = language.isEmpty () ? QLocale {}.name () : language;   // "it_IT", "pt_BR", "de"
    tries << wanted << wanted.section ('_', 0, 0).section ('-', 0, 0) << QStringLiteral ("en") << QStringLiteral ("it");
    for (auto const& l : tries)
      if (!l.isEmpty () && QFile::exists (htmlResource (l))) return l;
    return QStringLiteral ("it");
  }

  ManualWindow::ManualWindow (QString const& language, QWidget * parent)
    : QWidget {parent, Qt::Window}
    , lang_ {manualLanguage (language)}
    , browser_ {new QTextBrowser {this}}
    , search_ {new QLineEdit {this}}
    , note_ {new QLabel {this}}
  {
    // IC8TEM-Claude (6/12, IC8TEM: «la finestra dei ping, pure con la schermata scura, rimane a sfondo chiaro»):
    // una QWidget finestra non e' QDialog/QMainWindow, il tema la riconosce da questa proprieta'
    setProperty ("nbmWindow", true);
    setAttribute (Qt::WA_StyledBackground);
    setAttribute (Qt::WA_DeleteOnClose);
    setObjectName (QStringLiteral ("nbmManualWindow"));
    setWindowTitle (tr ("NBMODES manual"));
    resize (860, 700);

    auto * back = new QPushButton {tr ("Back"), this};
    back->setEnabled (false);
    auto * contents = new QPushButton {tr ("Contents"), this};
    search_->setPlaceholderText (tr ("Find in the manual…"));
    search_->setClearButtonEnabled (true);
    auto * prev = new QPushButton {QStringLiteral ("▲"), this};
    prev->setToolTip (tr ("Previous"));
    auto * next = new QPushButton {QStringLiteral ("▼"), this};
    next->setToolTip (tr ("Next"));
    auto * pdf = new QPushButton {tr ("Open PDF"), this};
    pdf->setToolTip (tr ("Open the same manual as a PDF file, to print it or read it with your PDF reader"));

    auto * bar = new QHBoxLayout;
    bar->addWidget (back);
    bar->addWidget (contents);
    bar->addSpacing (12);
    bar->addWidget (search_, 1);
    bar->addWidget (prev);
    bar->addWidget (next);
    bar->addSpacing (12);
    bar->addWidget (pdf);

    browser_->setOpenExternalLinks (true);   // i link http si aprono nel browser
    browser_->setSource (QUrl {QStringLiteral ("qrc") + htmlResource (lang_)});

    auto * v = new QVBoxLayout {this};
    v->addLayout (bar);
    v->addWidget (browser_, 1);
    v->addWidget (note_);
    note_->setVisible (false);

    connect (back, &QPushButton::clicked, browser_, &QTextBrowser::backward);
    connect (browser_, &QTextBrowser::backwardAvailable, back, &QPushButton::setEnabled);
    connect (contents, &QPushButton::clicked, this, [this] {browser_->scrollToAnchor (QStringLiteral ("inizio"));});
    connect (search_, &QLineEdit::returnPressed, this, [this] {find (false);});
    connect (next, &QPushButton::clicked, this, [this] {find (false);});
    connect (prev, &QPushButton::clicked, this, [this] {find (true);});
    connect (pdf, &QPushButton::clicked, this, [this] {openPdf ();});
    auto * findKey = new QShortcut {QKeySequence::Find, this};
    connect (findKey, &QShortcut::activated, this, [this] {search_->setFocus (); search_->selectAll ();});
    auto * closeKey = new QShortcut {QKeySequence {Qt::Key_Escape}, this};
    connect (closeKey, &QShortcut::activated, this, &QWidget::close);

    LOG_INFO ("Manuale aperto: lingua " << lang_.toStdString ());
  }

  void ManualWindow::find (bool backward)
  {
    auto const text = search_->text ().trimmed ();
    note_->setVisible (false);
    if (text.isEmpty ()) return;
    QTextDocument::FindFlags const flags = backward ? QTextDocument::FindBackward : QTextDocument::FindFlags {};
    if (browser_->find (text, flags)) return;
    // ricomincia dall'inizio (o dalla fine) del manuale
    auto cursor = browser_->textCursor ();
    cursor.movePosition (backward ? QTextCursor::End : QTextCursor::Start);
    browser_->setTextCursor (cursor);
    if (browser_->find (text, flags)) return;
    note_->setText (tr ("Not found: %1").arg (text));
    note_->setVisible (true);
  }

  void ManualWindow::openPdf ()
  {
    note_->setVisible (false);
    auto lang = lang_;
    if (!QFile::exists (pdfResource (lang))) lang = QStringLiteral ("it");
    // copia in una cartella temporanea: il lettore PDF del sistema non legge dentro l'eseguibile
    auto const path = QDir {QDir::tempPath ()}.filePath (QStringLiteral ("NBMODES-manuale-%1.pdf").arg (lang));
    if (QFile::exists (path))
      {
        QFile::setPermissions (path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);   // la copia da qrc e' in sola lettura
        QFile::remove (path);
      }
    if (!QFile::copy (pdfResource (lang), path) || !QDesktopServices::openUrl (QUrl::fromLocalFile (path)))
      {
        LOG_WARN ("Manuale: PDF non aperto (" << path.toStdString () << ")");
        note_->setText (tr ("The PDF manual could not be opened: %1").arg (QDir::toNativeSeparators (path)));
        note_->setVisible (true);
        return;
      }
    LOG_INFO ("Manuale: PDF aperto (" << path.toStdString () << ")");
  }
}
