#ifndef NBM_POPUP_ONLY_COMBO_HPP__
#define NBM_POPUP_ONLY_COMBO_HPP__

// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 407, punto 3 della verifica notturna 451): le tendine Modo e Banda della riga unica
// (vista normale su finestra piccola) cambiano modo o banda SOLO scegliendo una voce dall'elenco aperto.
//
// Prima la protezione era quella delle altre tendine (la rotella non agisce senza fuoco, NbmWheelGuard, e dopo una scelta
// il fuoco torna via). Ma se l'elenco veniva aperto e chiuso senza scegliere (Esc, clic fuori), la tendina restava col
// fuoco: la rotella o una freccia in su/giu' cambiavano banda (e la radio col CAT) senza volerlo, perche' ogni cambio
// da tastiera o da rotella e' un «activated» che l'ascolto della tendina trasforma in clic sulla pillola.
// Qui la tendina:
//  - non risponde mai alla rotella (l'evento passa al genitore, che scorre);
//  - non risponde alle frecce, a Pag su/giu', Inizio, Fine e alle lettere con l'elenco chiuso (restano Spazio, F4 e
//    Alt+freccia giu' per aprirlo, e Tab per passare oltre);
//  - quando l'elenco si chiude toglie il fuoco alla tendina.

#include <QAbstractItemView>
#include <QComboBox>
#include <QEvent>
#include <QKeyEvent>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QWheelEvent>

namespace nbm
{
  class PopupOnlyCombo final : public QObject
  {
  public:
    explicit PopupOnlyCombo (QComboBox * combo)
      : QObject {combo}
      , combo_ {combo}
    {
      combo->installEventFilter (this);
      // la finestra a comparsa dell'elenco: alla chiusura la tendina non tiene il fuoco
      if (auto * view = combo->view ())
        if (auto * popup = view->window ())
          if (popup != combo->window ()) popup->installEventFilter (this);
    }

    // il tasto cambierebbe la voce corrente senza aprire l'elenco
    static bool changesCurrent (QKeyEvent const * e)
    {
      switch (e->key ())
        {
        case Qt::Key_Up:
          return true;   // Alt+freccia su NON apre l'elenco (lo fa solo Alt+giu'): cambierebbe la voce
        case Qt::Key_Down:
          return !(e->modifiers () & Qt::AltModifier);   // Alt+freccia giu' apre l'elenco
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
        case Qt::Key_Home:
        case Qt::Key_End:
          return true;
        default:
          break;
        }
      // le lettere cercano una voce e la scelgono
      auto const text = e->text ();
      return !text.isEmpty () && text.at (0).isPrint () && e->key () != Qt::Key_Space
          && e->key () != Qt::Key_Tab;
    }

  protected:
    bool eventFilter (QObject * watched, QEvent * event) override
    {
      if (watched == combo_.data ())
        {
          if (event->type () == QEvent::Wheel)
            {
              event->ignore ();   // passa al genitore (area che scorre)
              return true;
            }
          if (event->type () == QEvent::KeyPress && changesCurrent (static_cast<QKeyEvent *> (event)))
            {
              event->accept ();
              return true;
            }
        }
      else if (event->type () == QEvent::Hide)
        {
          QPointer<QComboBox> c = combo_;
          QTimer::singleShot (0, combo_.data (), [c] {if (c) c->clearFocus ();});
        }
      return QObject::eventFilter (watched, event);
    }

  private:
    QPointer<QComboBox> combo_;
  };
}

#endif
