#include "NbmOtherAdifDialog.hpp"

#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace nbm
{
  OtherAdifDialog::OtherAdifDialog (Setup const& setup, std::function<void (Choice, QString const&)> chosen, QWidget * parent)
    : QDialog {parent}
    , setup_ {setup}
    , chosen_ {std::move (chosen)}
  {
    setObjectName (QStringLiteral ("nbmOtherAdifDialog"));
    setWindowTitle (tr ("ADIF of another program"));
    setWindowFlags (windowFlags () & ~Qt::WindowContextHelpButtonHint);
    auto * l = new QVBoxLayout {this};
    auto label = [this, l] (QString const& text) {
        auto * w = new QLabel {text, this};
        w->setTextFormat (Qt::PlainText);
        w->setWordWrap (true);
        l->addWidget (w);
        return w;
      };
    if (setup_.proposal)
      label (tr ("The NBMODES log is still empty. Do you already have your QSOs in WSJT-X, JTDX, MSHV or in your station log?"));
    label (tr ("NBMODES can also use that ADIF file for \"worked before\", for the colours, for new DXCC and grids, for the filters, "
               "for Multi Answer and for the hunt."));

    auto * row = new QHBoxLayout;
    files_ = new QComboBox {this};
    files_->setObjectName (QStringLiteral ("nbmOtherAdifFiles"));
    files_->setAccessibleName (tr ("ADIF file of the other program"));
    files_->setSizeAdjustPolicy (QComboBox::AdjustToMinimumContentsLengthWithIcon);
    files_->setMinimumContentsLength (34);
    auto * pick = new QPushButton {tr ("Choose file…"), this};
    pick->setObjectName (QStringLiteral ("nbmOtherAdifBrowse"));
    pick->setAutoDefault (false);
    row->addWidget (files_, 1);
    row->addWidget (pick);
    l->addLayout (row);
    note_ = label ({});
    note_->setObjectName (QStringLiteral ("nbmOtherAdifNote"));

    readOnly_ = label (tr ("Use it: the file is only read, never changed. New QSOs go only into the NBMODES log, and the QSOs of this file are "
               "never sent to Club Log, eQSL, LoTW or other services.\n"
               "Import it: its QSOs are copied once into the NBMODES log, without duplicates."));
    append_ = label (tr ("Your new QSOs are also added at the end of this file."));   // voce 805
    append_->setObjectName (QStringLiteral ("nbmOtherAdifAppend"));
    if (setup_.proposal) label (tr ("This question is asked only once. You find it again in File › Log and in Settings › Log and LoTW."));

    auto * buttons = new QHBoxLayout;
    use_ = new QPushButton {tr ("Use it"), this};
    use_->setObjectName (QStringLiteral ("nbmOtherAdifUse"));
    import_ = new QPushButton {tr ("Import it"), this};
    import_->setObjectName (QStringLiteral ("nbmOtherAdifImport"));
    auto * off = new QPushButton {setup_.proposal ? tr ("No, thanks") : setup_.state.on ? tr ("Do not use it any more") : tr ("Close"), this};
    off->setObjectName (QStringLiteral ("nbmOtherAdifOff"));
    buttons->addStretch (1);
    for (auto * b : {use_, import_, off})
      {
        b->setAutoDefault (false);
        buttons->addWidget (b);
      }
    l->addLayout (buttons);

    if (!setup_.state.path.isEmpty ()) addPath ({}, setup_.state.path);
    for (auto const& c : setup_.found) addPath (c.label, c.path);
    if (files_->count ()) files_->setCurrentIndex (0);

    connect (pick, &QPushButton::clicked, this, [this] {browse ();});
    connect (files_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {refresh ();});
    connect (use_, &QPushButton::clicked, this, [this] {choose (Choice::Use);});
    connect (import_, &QPushButton::clicked, this, [this] {choose (Choice::Import);});
    connect (off, &QPushButton::clicked, this, [this] {choose (!setup_.proposal && setup_.state.on ? Choice::Off : Choice::Nothing);});
    refresh ();
    resize (qMax (560, sizeHint ().width ()), sizeHint ().height ());
  }

  QString OtherAdifDialog::path () const
  {
    return files_->currentData ().toString ();
  }

  void OtherAdifDialog::addPath (QString const& name, QString const& path)
  {
    for (int i = 0; i < files_->count (); ++i)
      if (otheradif::sameFile (files_->itemData (i).toString (), path)) return;
    if (otheradif::sameFile (path, setup_.ownLog)) return;
    auto const native = QDir::toNativeSeparators (path);
    files_->addItem (name.isEmpty () ? native : QStringLiteral ("%1 — %2").arg (name, native), path);
    files_->setItemData (files_->count () - 1, native, Qt::ToolTipRole);
  }

  void OtherAdifDialog::browse ()
  {
    auto const start = path ().isEmpty () ? QDir::homePath () : path ();
    auto const chosen = QFileDialog::getOpenFileName (this, tr ("ADIF file of the other program"), start,
                                                      tr ("ADIF (*.adi *.adif);;All files (*)"));
    if (chosen.isEmpty ()) return;
    if (otheradif::sameFile (chosen, setup_.ownLog))
      {
        note_->setText (tr ("This is the NBMODES log: it is already used."));
        return;
      }
    addPath ({}, chosen);
    for (int i = 0; i < files_->count (); ++i)
      if (otheradif::sameFile (files_->itemData (i).toString (), chosen)) files_->setCurrentIndex (i);
    refresh ();
  }

  void OtherAdifDialog::refresh ()
  {
    auto const file = path ();
    bool const any = !file.isEmpty ();
    QFileInfo const fi {file};
    use_->setEnabled (any);
    import_->setEnabled (any && fi.isFile ());
    files_->setEnabled (any);
    bool const append = any && otheradif::sameFile (file, setup_.append);   // voce 805: «solo letto» si dice solo se e' vero
    readOnly_->setVisible (!append);
    append_->setVisible (append);
    if (!any) note_->setText (tr ("No log of another program found on this computer: choose the ADIF file."));
    else if (!fi.isFile ()) note_->setText (tr ("The file is not there now. NBMODES reads it as soon as it comes back."));
    else
      {
        auto text = tr ("%1 MB, last written %2.").arg (locale ().toString (fi.size () / 1048576.0, 'f', 1),
                                                       locale ().toString (fi.lastModified (), QLocale::ShortFormat));
        if (setup_.state.on && otheradif::sameFile (file, setup_.state.path)) text += QLatin1Char (' ') + tr ("In use now.");
        note_->setText (text);
      }
  }

  void OtherAdifDialog::choose (Choice c)
  {
    choice_ = c;
    done (c == Choice::Nothing ? QDialog::Rejected : QDialog::Accepted);
  }

  void OtherAdifDialog::done (int result)
  {
    auto const file = path ();
    auto const callback = std::move (chosen_);
    chosen_ = nullptr;
    QDialog::done (result);
    if (callback) callback (choice_, file);
  }
}
