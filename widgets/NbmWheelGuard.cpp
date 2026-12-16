#include "NbmWheelGuard.hpp"

// IC8TEM-Claude (10/12, voce 113 = voce 32 V6): vedi NbmWheelGuard.hpp.

#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QElapsedTimer>
#include <QEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPointer>
#include <QSlider>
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

    // voce 446: proprieta' dei cursori dei volumi e dell'etichetta del loro valore
    char const volumeSliderProperty[] = "nbmVolumeWheel";
    char const volumeLabelProperty[] = "nbmVolumeLabel";
    char const volumeLinkName[] = "nbmVolumeSliderLink";
    // la casella AGC del riquadro comandi (vista G19) scrive nell'AGC software: e' un gesto dell'operatore
    char const agcBoxName[] = "nbmG19CmdAgc";
    // dopo un clic su cursore o valore la rotella vale per 30 s, rinnovati da ogni scatto, tasto o clic su di lui
    constexpr qint64 armMs = 30 * 1000;

    // l'etichetta del valore ricorda il suo cursore (si azzera da solo se il cursore sparisce)
    class VolumeSliderLink final : public QObject
    {
    public:
      VolumeSliderLink (QWidget * label, QSlider * s) : QObject {label}, slider {s}
      {
        setObjectName (QLatin1String {volumeLinkName});
      }
      QPointer<QSlider> slider;
    };

    // orologio monotono (non salta con la correzione dell'ora di Windows)
    qint64 nowMs ()
    {
      static QElapsedTimer const clock = [] {QElapsedTimer t; t.start (); return t;} ();
      return clock.elapsed ();
    }

    // l'ultimo gesto dell'operatore su un volume, il cursore armato e la causa esplicita del programma
    char const * g_inputKind {nullptr};
    qint64 g_inputMs {0};
    bool g_buttonHeld {false};           // tasto sinistro giu' su un cursore di volume (trascinamento, ripetizione)
    QPointer<QSlider> g_armed;
    QPointer<QWidget> g_armedBy;          // il cursore o l'etichetta cliccati
    qint64 g_armedMs {0};
    qint64 g_valueDblClickMs {-1};
    char const * g_explicitCause {nullptr};

    void noteVolumeInput (char const * kind)
    {
      g_inputKind = kind;
      g_inputMs = nowMs ();
    }

    void arm (QSlider * s)
    {
      g_armed = s;
      g_armedMs = nowMs ();
    }

    bool isArmed (QSlider const * s)
    {
      return s && g_armed.data () == s && nowMs () - g_armedMs < armMs;
    }

    // il cursore del volume a cui appartiene l'oggetto (il cursore stesso o l'etichetta del valore), o nullptr
    QSlider * volumeSliderOf (QObject * o)
    {
      if (!o || !o->isWidgetType ()) return nullptr;
      if (auto * s = qobject_cast<QSlider *> (o))
        {
          return s->property (volumeSliderProperty).toBool () ? s : nullptr;
        }
      if (!o->property (volumeLabelProperty).toBool ()) return nullptr;
      auto * link = dynamic_cast<VolumeSliderLink *> (o->findChild<QObject *> (QLatin1String {volumeLinkName},
                                                                                Qt::FindDirectChildrenOnly));
      return link ? link->slider.data () : nullptr;
    }

    // la casella AGC del riquadro comandi (o la sua riga di testo interna)
    bool isAgcBox (QObject const * o)
    {
      if (!o || !o->isWidgetType ()) return false;
      if (o->objectName () == QLatin1String {agcBoxName}) return true;
      auto const * p = o->parent ();
      return p && p->objectName () == QLatin1String {agcBoxName};
    }

    class WheelGuard final : public QObject
    {
    public:
      explicit WheelGuard (QObject * parent, bool block = true) : QObject {parent}, block_ {block} {}

    protected:
      bool eventFilter (QObject * watched, QEvent * event) override
      {
        switch (event->type ())
          {
          case QEvent::MouseButtonPress:
          case QEvent::MouseButtonDblClick:
            if (static_cast<QMouseEvent *> (event)->button () == Qt::LeftButton)
              {
                if (QSlider * vs = volumeSliderOf (watched))
                  {
                    // clic sul cursore o sul suo valore: arma la rotella di quel cursore (il clic sul valore non
                    // sposta il fuoco: chi scrive in DX Call continua a scrivere li')
                    arm (vs);
                    g_armedBy = qobject_cast<QWidget *> (watched);
                    if (watched == vs)
                      {
                        noteVolumeInput ("cursore");
                        g_buttonHeld = true;
                      }
                    else if (event->type () == QEvent::MouseButtonDblClick)
                      {
                        g_valueDblClickMs = nowMs ();   // doppio clic sul valore: si apre il campo per scrivere
                      }
                  }
                else
                  {
                    // clic altrove: la rotella dei volumi torna bloccata. Il clic sul valore, che l'etichetta non
                    // usa, risale ai genitori: i genitori di chi ha armato non contano
                    auto const * w = qobject_cast<QWidget *> (watched);
                    if (!g_armed.isNull () && w && !(g_armedBy && w->isAncestorOf (g_armedBy)))
                      {
                        g_armed.clear ();
                      }
                    if (isAgcBox (watched)) noteVolumeInput ("casella");
                  }
              }
            break;

          case QEvent::MouseButtonRelease:
            g_buttonHeld = false;
            break;

          case QEvent::MouseMove:
            // trascinamento del cursore (solo col tasto premuto: il semplice passaggio non conta)
            if (g_buttonHeld && static_cast<QMouseEvent *> (event)->buttons () != Qt::NoButton
                && qobject_cast<QSlider *> (watched) && volumeSliderOf (watched))
              {
                noteVolumeInput ("cursore");
              }
            break;

          case QEvent::KeyPress:
            if (QSlider * vs = volumeSliderOf (watched))
              {
                noteVolumeInput ("tastiera");
                if (isArmed (vs)) arm (vs);
              }
            else if (isAgcBox (watched))
              {
                noteVolumeInput ("casella");
              }
            else if (g_valueDblClickMs >= 0)
              {
                // Invio nel campo aperto col doppio clic sul valore (finestra a comparsa con una riga di testo)
                auto const key = static_cast<QKeyEvent *> (event)->key ();
                auto const * w = qobject_cast<QLineEdit *> (watched);
                if ((key == Qt::Key_Return || key == Qt::Key_Enter) && w && w->window () == w
                    && w->windowType () == Qt::Popup && nowMs () - g_valueDblClickMs < 10 * 60 * 1000)
                  {
                    noteVolumeInput ("valore scritto");
                    g_valueDblClickMs = -1;
                  }
              }
            break;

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
            if (QSlider * vs = volumeSliderOf (watched))
              {
                // voce 446: cursore di un volume o suo valore senza un clic recente: la rotella non lo cambia,
                // l'evento passa al genitore (di solito l'area che scorre)
                if (block_ && !isArmed (vs))
                  {
                    event->ignore ();
                    return true;
                  }
                noteVolumeInput ("rotella");
                if (isArmed (vs)) arm (vs);
                break;
              }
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
                if (isAgcBox (field)) noteVolumeInput ("casella");
              }
            break;

          default:
            break;
          }
        return QObject::eventFilter (watched, event);
      }

    private:
      bool block_;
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

  QObject * createWheelGuard (QObject * parent, bool block)
  {
    return new WheelGuard {parent, block};
  }

  void installWheelGuard (QApplication * app)
  {
    if (!app) return;
    if (qEnvironmentVariable ("NBM_WHEEL_GUARD") == QLatin1String {"0"})
      {
        qInfo ("Rotella: guardia di caselle e tendine spenta (NBM_WHEEL_GUARD=0)");
        // voce 446: senza guardia restano le cause dei cambi di volume nel registro
        app->installEventFilter (createWheelGuard (app, false));
        return;
      }
    app->installEventFilter (createWheelGuard (app));
  }

  void guardVolumeWheel (QSlider * slider, QWidget * valueLabel)
  {
    if (!slider) return;
    slider->setProperty (volumeSliderProperty, true);
    // la rotella da sola non deve dare il fuoco al cursore
    int const policy = slider->focusPolicy ();
    if (policy & wheelFocusBit) slider->setFocusPolicy (static_cast<Qt::FocusPolicy> (policy & ~wheelFocusBit));
    if (valueLabel && !valueLabel->findChild<QObject *> (QLatin1String {volumeLinkName}, Qt::FindDirectChildrenOnly))
      {
        new VolumeSliderLink {valueLabel, slider};
        valueLabel->setProperty (volumeLabelProperty, true);
      }
  }

  char const * volumeChangeCause ()
  {
    if (g_explicitCause) return g_explicitCause;
    if (g_inputKind)
      {
        // il gesto cambia il valore subito (stesso evento); col tasto tenuto premuto sul solco del cursore il valore
        // si ripete senza altri eventi: vale finche' quel tasto resta giu'
        qint64 const age = nowMs () - g_inputMs;
        if (age < 1000 || (g_buttonHeld && qstrcmp (g_inputKind, "cursore") == 0)) return g_inputKind;
      }
    return "programma";
  }

  VolumeCauseScope::VolumeCauseScope (char const * cause)
    : prev_ {g_explicitCause}
  {
    g_explicitCause = cause;
  }

  VolumeCauseScope::~VolumeCauseScope ()
  {
    g_explicitCause = prev_;
  }
}
