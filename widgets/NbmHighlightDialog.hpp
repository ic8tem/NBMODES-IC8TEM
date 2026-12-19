// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 441; IC8TEM alla domanda «solo vista JTDX o tutte?»: «In tutte le viste»): finestra
// «Evidenzia» raggiungibile da ogni vista (Strumenti, anche dal menu ☰). Scrive le STESSE impostazioni delle righe
// nominativi / locatori / paesi della vista JTDX (NBM/Jtdx/Hl*): quelle righe ne sono una copia e si riallineano da
// sole (regola 445: mai una seconda logica). Le liste non hanno limite di lunghezza (voce 444): campi a piu' righe.
#ifndef NBM_HIGHLIGHT_DIALOG_HPP
#define NBM_HIGHLIGHT_DIALOG_HPP

#include <functional>

#include <QCheckBox>
#include <QColor>
#include <QColorDialog>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QGridLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

#include "widgets/NbmJtdxHighlight.hpp"

namespace nbm
{
  // chiavi comuni (le usano anche la vista JTDX e MainWindow::nbmLoadFilter)
  struct HighlightKeys
  {
    static QString calls () {return QStringLiteral ("NBM/Jtdx/HlCalls");}
    static QString grids () {return QStringLiteral ("NBM/Jtdx/HlGrids");}
    static QString countries () {return QStringLiteral ("NBM/Jtdx/HlCountries");}
    static QString callsOn () {return QStringLiteral ("NBM/Jtdx/HlCallsOn");}
    static QString gridsOn () {return QStringLiteral ("NBM/Jtdx/HlGridsOn");}
    static QString countriesOn () {return QStringLiteral ("NBM/Jtdx/HlCountriesOn");}
    static QString color () {return QStringLiteral ("NBM/Jtdx/HlColor");}
  };

  class HighlightDialog final
    : public QDialog
  {
  public:
    // traduzioni nel contesto «nbm::HighlightDialog», lo stesso che darebbe lupdate (la classe non ha Q_OBJECT:
    // QDialog::tr darebbe «QDialog»)
    static QString tr (char const * s) {return QCoreApplication::translate ("nbm::HighlightDialog", s);}

    // reload: dopo OK, per ricaricare le liste (MainWindow::nbmLoadFilter)
    HighlightDialog (QSettings * settings, std::function<void ()> reload, QWidget * parent = nullptr)
      : QDialog {parent}
      , settings_ {settings}
      , reload_ {std::move (reload)}
    {
      setObjectName ("nbmHighlightDialog");
      setWindowTitle (tr ("Highlight callsigns, grids and countries"));
      setMinimumWidth (560);
      auto * v = new QVBoxLayout {this};
      auto * intro = new QLabel {tr ("The decodes that match are written in italic capitals, in the colour chosen below, "
                                     "in every view. The lines that call me stay red."), this};
      intro->setWordWrap (true);
      v->addWidget (intro);
      auto * g = new QGridLayout;
      g->setColumnStretch (1, 1);
      int r = 0;
      auto row = [&] (QString const& label, QString const& tip, QString const& key, QString const& onKey,
                      QCheckBox *& on, QPlainTextEdit *& e) {
          on = new QCheckBox {label, this};
          on->setChecked (settings_->value (onKey, true).toBool ());
          on->setToolTip (tr ("List switched on"));
          e = new QPlainTextEdit {this};   // senza limite di lunghezza (QLineEdit si ferma a 32767)
          e->setPlainText (settings_->value (key).toString ());
          e->setToolTip (tip);
          e->setTabChangesFocus (true);
          e->setFixedHeight (e->fontMetrics ().lineSpacing () * 3 + 12);
          g->addWidget (on, r, 0, Qt::AlignTop);
          g->addWidget (e, r, 1);
          ++r;
        };
      row (tr ("Callsigns"), tr ("Separate with commas or spaces; * = any characters, e.g. 3Y*, */P. "
                                 "IC8TEM also matches IC8TEM/P and EA8/IC8TEM"),
           HighlightKeys::calls (), HighlightKeys::callsOn (), callsOn_, calls_);
      row (tr ("Grids"), tr ("The grid written in the message, e.g. JN*, KN05. A 6-character grid also matches "
                             "its 4-character square, because FT8 messages carry only 4 characters"),
           HighlightKeys::grids (), HighlightKeys::gridsOn (), gridsOn_, grids_);
      row (tr ("Countries"), tr ("Names as in the DXCC list or prefixes, separated by commas, e.g. Italy, OH, HB9"),
           HighlightKeys::countries (), HighlightKeys::countriesOn (), countriesOn_, countries_);
      v->addLayout (g);
      {
        auto * h = new QHBoxLayout;
        colourButton_ = new QPushButton {tr ("Colour…"), this};
        colourButton_->setObjectName ("nbmHighlightColour");
        colourButton_->setToolTip (tr ("Colour of the highlighted decodes"));
        QColor const c {settings_->value (HighlightKeys::color ()).toString ()};
        colour_ = c.isValid () ? c : JtdxHighlight::defaultColor ();
        sample_ = new QLabel {QStringLiteral ("123000 -12  0.2 1200 ~  cq 3y0j jd15"), this};
        auto f = sample_->font ();
        f.setItalic (true);
        f.setCapitalization (QFont::AllUppercase);
        sample_->setFont (f);
        sample_->setToolTip (tr ("How a highlighted decode looks"));
        h->addWidget (colourButton_);
        h->addWidget (sample_, 1);
        v->addLayout (h);
        showColour ();
        connect (colourButton_, &QPushButton::clicked, this, [this] {
            auto const c = QColorDialog::getColor (colour_, this, tr ("Colour of the highlighted decodes"));
            if (c.isValid ()) {colour_ = c; showColour ();}
          });
      }
      auto * box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this};
      connect (box, &QDialogButtonBox::accepted, this, &QDialog::accept);
      connect (box, &QDialogButtonBox::rejected, this, &QDialog::reject);
      v->addWidget (box);
    }

    // salva e ricarica; con Annulla non cambia nulla
    void accept () override
    {
      save ();
      QDialog::accept ();
    }

    void save ()
    {
      settings_->setValue (HighlightKeys::calls (), calls_->toPlainText ());
      settings_->setValue (HighlightKeys::grids (), grids_->toPlainText ());
      settings_->setValue (HighlightKeys::countries (), countries_->toPlainText ());
      settings_->setValue (HighlightKeys::callsOn (), callsOn_->isChecked ());
      settings_->setValue (HighlightKeys::gridsOn (), gridsOn_->isChecked ());
      settings_->setValue (HighlightKeys::countriesOn (), countriesOn_->isChecked ());
      settings_->setValue (HighlightKeys::color (), colour_.name ());
      if (reload_) reload_ ();
    }

    // per la prova
    QPlainTextEdit * callsEdit () const {return calls_;}
    QPlainTextEdit * gridsEdit () const {return grids_;}
    QPlainTextEdit * countriesEdit () const {return countries_;}
    QCheckBox * callsSwitch () const {return callsOn_;}
    void setColour (QColor const& c) {colour_ = c; showColour ();}

  private:
    void showColour ()
    {
      QPixmap px {12, 12};
      px.fill (colour_);
      colourButton_->setIcon (QIcon {px});
      sample_->setStyleSheet (QStringLiteral ("color: %1;").arg (colour_.name ()));
    }

    QSettings * settings_;
    std::function<void ()> reload_;
    QCheckBox * callsOn_ {nullptr};
    QCheckBox * gridsOn_ {nullptr};
    QCheckBox * countriesOn_ {nullptr};
    QPlainTextEdit * calls_ {nullptr};
    QPlainTextEdit * grids_ {nullptr};
    QPlainTextEdit * countries_ {nullptr};
    QPushButton * colourButton_ {nullptr};
    QLabel * sample_ {nullptr};
    QColor colour_;
  };
}

#endif
