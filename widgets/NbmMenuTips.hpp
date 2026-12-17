#ifndef NBM_MENU_TIPS_HPP__
#define NBM_MENU_TIPS_HPP__

// IC8TEM-Claude (16/12, voce 412, IC8TEM: «permetti la formazione di fumetti per ogni selezione del menu a
// tendina»): i fumetti di tutti i menu in un punto solo. Il filtro dei fumetti (NbmToolTipWrap) riceve l'evento
// ToolTip di un QMenu qualsiasi, anche creato dopo l'avvio, e chiama showMenuToolTip(): nessun lavoro
// all'apertura dei menu, nessun timer, setToolTipsVisible non serve.
//
// Testo: il fumetto proprio della voce, se dice piu' del nome (cosi' restano quelli che cambiano da soli);
// altrimenti la tabella di NbmMenuTipTexts (per objectName); per le voci che sono solo un valore, quello del
// sottomenu. Voce grigia: in coda il perche'. Il fumetto sta di fianco al menu, all'altezza della voce.

#include <QAction>
#include <QRect>
#include <QString>
#include <QVector>

class QAction;
class QWidget;
class QHelpEvent;
class QMenu;
class QSize;

namespace nbm
{
  // Vista › «Fumetti nei menu» (NBM/MenuTips), di serie acceso
  void setMenuTipsEnabled (bool on);
  bool menuTipsEnabled ();

  struct MenuTipText
  {
    char const * key;      // objectName della voce, o del sottomenu
    char const * text;     // inglese (contesto di traduzione «NbmMenuTips»)
    char const * why;      // perche' la voce e' grigia, o nullptr
    bool values;           // le voci del sottomenu senza testo proprio prendono questo
    bool replaces;         // vince anche sul fumetto proprio (vecchio, sbagliato o scarno)
  };
  // la tabella dei testi (NbmMenuTipTexts.cpp)
  QVector<MenuTipText> const& menuTipTable ();

  // nome interno a una voce appena creata (la tabella dei fumetti va per nome): connect (named (...), ...)
  // inline: lo usano anche file che le prove compilano da soli, senza collegare NbmMenuTips.cpp
  inline QAction * named (QAction * action, char const * name)
  {
    if (action) action->setObjectName (QLatin1String {name});
    return action;
  }

  // fumetti per le singole voci di alcune tendine sotto 'root' (dopo che sono state riempite)
  void applyComboTips (QWidget * root);

  // il fumetto proprio dell'azione, vuoto se non c'e' o se ripete il nome
  QString ownMenuTip (QAction const * action);

  // il testo da mostrare per la voce 'action' del menu 'menu'; vuoto = niente fumetto
  QString menuTipText (QAction const * action, QMenu const * menu);

  // posizione (angolo in alto a sinistra, globale) del fumetto: a destra del menu, se no a sinistra, sotto,
  // sopra: la prima che sta nello schermo senza coprire un menu aperto; in mancanza, sopra o sotto la voce
  QPoint menuTipPosition (QRect const& menu, QRect const& entry, QSize const& tip,
                          QRect const& screen, QVector<QRect> const& openMenus);

  // risponde all'evento ToolTip arrivato a un menu (sempre true: il fumetto di Qt non deve piu' partire)
  bool showMenuToolTip (QMenu * menu, QHelpEvent const * help);
}

#endif
