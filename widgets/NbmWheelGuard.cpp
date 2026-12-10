#include "NbmWheelGuard.hpp"

// IC8TEM-Claude (10/12, voce 113 = voce 32 V6): vedi NbmWheelGuard.hpp.

#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QEvent>
#include <QLineEdit>
#include <QWidget>
#include <QtGlobal>

namespace nbm
{
  char const wheelWithoutClickProperty[] = "nbmWheelWithoutClick";

  namespace
  {
    bool isGuardedType (QWidget const * w)
    {
      return qobject_cast<QAbstractSpinBox const *> (w) || qobject_cast<QComboBox const *> (w);
    }

    // il bit che distingue WheelFocus da StrongFocus (WheelFocus = StrongFocus | 0x8)
    constexpr int wheelFocusBit = Qt::WheelFocus & ~Qt::StrongFocus;

    void dropWheelFocus (QWidget * w)
    {
      if (!w) return;
      int const policy = w->focusPolicy ();
      if (policy & wheelFocusBit) w->setFocusPolicy (static_cast<Qt::FocusPolicy> (policy & ~wheelFocusBit));
    }

    // il campo ha il fuoco (o lo ricorda, se la sua finestra non e' attiva): dopo un clic o col Tab
    bool fieldHasFocus (QWidget const * field)
    {
      if (field->hasFocus ()) return true;
      QWidget const * fw = field->window () ? field->window ()->focusWidget () : nullptr;
      return fw && (fw == field || field->isAncestorOf (fw));
    }

    class WheelGuard final : public QObject
    {
    public:
      explicit WheelGuard (QObject * parent) : QObject {parent} {}

    protected:
      bool eventFilter (QObject * watched, QEvent * event) override
      {
        switch (event->type ())
          {
          case QEvent::Polish:
            if (auto * w = qobject_cast<QWidget *> (watched))
              {
                if (wheelGuardApplies (w))
                  {
                    dropWheelFocus (w);
                  }
                else if (qobject_cast<QLineEdit *> (w) && w->parentWidget ()
                         && isGuardedType (w->parentWidget ()))
                  {
                    dropWheelFocus (w);   // la riga di testo interna della casella o della tendina
                  }
              }
            break;

          case QEvent::Wheel:
            if (auto * field = qobject_cast<QWidget *> (watched))
              {
                if (wheelGuardApplies (field) && field->focusPolicy () != Qt::NoFocus
                    && !fieldHasFocus (field))
                  {
                    // non tocca il valore: l'evento rifiutato passa al genitore (Qt lo propaga
                    // finche' qualcuno lo accetta: di solito l'area che scorre)
                    event->ignore ();
                    return true;
                  }
              }
            break;

          default:
            break;
          }
        return QObject::eventFilter (watched, event);
      }
    };
  }

  bool wheelGuardApplies (QWidget const * field)
  {
    if (!field || !isGuardedType (field)) return false;
    if (field->property (wheelWithoutClickProperty).toBool ()) return false;
    // nei menu e nelle finestre a comparsa non c'e' niente da scorrere: la rotella resta com'era
    if (auto const * window = field->window ())
      {
        if (window->windowType () == Qt::Popup) return false;
      }
    return true;
  }

  QObject * createWheelGuard (QObject * parent)
  {
    return new WheelGuard {parent};
  }

  void installWheelGuard (QApplication * app)
  {
    if (!app) return;
    if (qEnvironmentVariable ("NBM_WHEEL_GUARD") == QLatin1String {"0"})
      {
        qInfo ("Rotella: guardia di caselle e tendine spenta (NBM_WHEEL_GUARD=0)");
        return;
      }
    app->installEventFilter (createWheelGuard (app));
  }
}
