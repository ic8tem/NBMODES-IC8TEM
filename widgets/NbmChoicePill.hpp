#ifndef NBM_CHOICE_PILL_HPP__
#define NBM_CHOICE_PILL_HPP__
// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 656, IC8TEM: «se io clicco su una pillola delle bande, essa non si spegne del tutto, e rimane
// visibile»): la pillola che si accende e si spegne nelle finestre di dialogo, una sola per il programma e per la sua prova
// (test_nbm_choice_pill). In una QDialog il pulsante appena cliccato prende il fuoco e diventa «quello del tasto Invio»: il
// tema lo dipinge di blu come le pillole accese, quindi la pillola appena spenta sembrava ancora accesa, e Invio la
// riaccendeva invece di premere «Applica».

#include <QComboBox>
#include <QPushButton>
#include <QString>

namespace nbm
{
  inline QPushButton * choicePill (QString const& text, QWidget * parent, bool on)
  {
    auto * b = new QPushButton {text, parent};
    b->setCheckable (true);
    b->setAutoDefault (false);
    b->setProperty ("nbmPill", true);
    b->setChecked (on);
    b->setMinimumWidth (b->sizeHint ().width () + 8);
    return b;
  }

  // voce 656: la tendina Banda chiusa quando la banda in uso non e' nel suo elenco (pillola tolta): la dice lo stesso, in
  // grigio; name vuoto: niente. Prima restava vuota
  inline void showBandNow (QComboBox * c, QString const& name)
  {
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
    if (c->placeholderText () == name) return;
    c->setPlaceholderText (name);
    c->setMinimumContentsLength (name.size ());   // la tendina e' larga quanto le bande dell'elenco: «QO-100» deve starci
    c->update ();
#else
    Q_UNUSED (c)
    Q_UNUSED (name)
#endif
  }
}
#endif
