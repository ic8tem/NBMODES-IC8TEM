// IC8TEM-Claude (9/12, voce 99, IC8TEM: «il bottone wait and pounce va inserito ovunque, così come il bottone
// locatori e dx. poi questi bottoni vanno anche inseriti nel menu a tendina»).
// Parte pura (senza MainWindow), provata da test_nbm_wait_pounce:
// - in quali modi Wait and Pounce ha senso (gli stessi della tendina «CQ:» di WSJT-X, respondComboBox);
// - i pulsanti delle viste sono QToolButton legati alla STESSA QAction (setDefaultAction): spunta, testo e
//   abilitazione sono quelli dell'azione, quindi uguali ovunque (pulsanti, menu ☰, barra dei menu);
// - la visibilita' per modo, che QToolButton non prende dall'azione, la mette syncButtons.
#pragma once

#include <QAction>
#include <QList>
#include <QMenu>
#include <QSignalBlocker>
#include <QString>
#include <QToolButton>
#include <QVariant>
#include <QWidget>

namespace nbm
{
  namespace wp
  {
    char const * const buttonProperty = "nbmLinkedButton";   // valore: objectName dell'azione
    char const * const viewHiddenProperty = "nbmViewHidden";  // vero: la vista lo nasconde (c'e' un doppione in vista)

    // nasconde/mostra un pulsante per la vista, senza che sync lo rimetta
    inline void setViewHidden (QWidget * b, bool hidden)
    {
      if (!b) return;
      b->setProperty (viewHiddenProperty, hidden);
      if (hidden) b->hide ();
    }

    // modi con la risposta automatica al CQ (WSJT-X: on_cbAutoSeq_toggled). I modi MS di MSHV (MSKMS, FSK441,
    // JTMS, ISCAT, JT6M) girano con m_mode "MSK144": valgono anche per loro. WSPR, FST4W, Echo, JT4, FreqCal: no.
    inline bool modeHasWaitPounce (QString const& mode)
    {
      for (auto const* m : {"FT8", "FT4", "FST4", "Q65", "MSK144", "JT65", "JT9"})
        if (mode == QLatin1String {m}) return true;
      return false;
    }

    // IC8TEM-Claude (10/12, voce 101, collaudo): la tendina «CQ:» (respondComboBox) si nasconde DA SOLA per il modo e
    // per Auto Seq (setVisible sul controllo). Le viste compatta, MSHV e JTDX nascondono invece la scheda che la
    // contiene: con nbm::shown (che guarda anche i genitori) W&P e la risposta automatica ai CQ non scattavano mai in
    // quelle viste (provato col WAV FT8 di esempio: in vista JTDX nessuna scelta, in vista normale F5RXL). Per la
    // logica conta solo il controllo stesso.
    inline bool selfShown (QWidget const * w)
    {
      return w && !(w->testAttribute (Qt::WA_WState_ExplicitShowHide) && w->testAttribute (Qt::WA_WState_Hidden));
    }

    // la scelta «CQ:» e' attiva per la logica (W&P, risposta automatica ai CQ): tendina non nascosta per il modo o per
    // Auto Seq, e non in modo SWL (solo ascolto: li' W&P resta dormiente, come in WSJT-X, test_wsjtx_best_sp)
    inline bool respondAvailable (QWidget const * combo, bool swlMode)
    {
      return selfShown (combo) && !swlMode;
    }

    // IC8TEM-Claude (10/12, voce 101, collaudo): cosa fa un clic sul pulsante/voce W&P (era tutto dentro
    // MainWindow::nbmWaitPounceClick, il vecchio tasto destro di WSJT-X 3.3). Ordine dei controlli come in WSJT-X.
    enum class ClickOutcome
    {
      NeedCqMode,    // spento e «CQ:» = Nessuna: avviso sulla tendina «CQ:», resta spento
      Arm,           // si accende
      Disarm,        // era acceso: si spegne
      TxBusy,        // spento con Abilita TX acceso: resta spento (prima nessun avviso, ora un fumetto)
      Unavailable,   // spento con le funzioni Wait spente o in Fox: resta spento
    };

    inline ClickOutcome clickOutcome (bool pounce, bool cqNone, bool txEnabled, bool waitFeatures, bool fox)
    {
      if (!pounce && cqNone) return ClickOutcome::NeedCqMode;
      if (pounce) return ClickOutcome::Disarm;
      if (!waitFeatures || fox) return ClickOutcome::Unavailable;
      if (txEnabled) return ClickOutcome::TxBusy;
      return ClickOutcome::Arm;
    }

    // pulsante di una vista legato all'azione: il testo e' l'iconText dell'azione (corto, «W&P»)
    inline QToolButton * makeButton (QAction * action, QWidget * parent, QString const& objectName)
    {
      auto * b = new QToolButton {parent};
      b->setObjectName (objectName);
      b->setDefaultAction (action);
      b->setToolButtonStyle (Qt::ToolButtonTextOnly);
      b->setAutoRaise (false);
      b->setCursor (Qt::PointingHandCursor);
      b->setProperty (buttonProperty, action->objectName ());
      return b;
    }

    // tutti i pulsanti legati all'azione sotto root (anche in viste nascoste)
    inline QList<QToolButton *> linkedButtons (QWidget * root, QAction * action)
    {
      QList<QToolButton *> out;
      if (!root || !action) return out;
      for (auto * b : root->findChildren<QToolButton *> ())
        if (b->defaultAction () == action && b->property (buttonProperty).isValid ()) out << b;
      return out;
    }

    // stato dall'esterno (pounce di WSJT-X): spunta senza far scattare triggered/toggled; visibilita' per modo
    // all'azione (menu) e ai pulsanti
    inline void sync (QAction * action, QList<QToolButton *> const& buttons, bool on, bool modeOk, bool enabled)
    {
      if (!action) return;
      {
        QSignalBlocker block {action};
        if (action->isChecked () != on) action->setChecked (on);
      }
      if (action->isEnabled () != enabled) action->setEnabled (enabled);
      if (action->isVisible () != modeOk) action->setVisible (modeOk);
      for (auto * b : buttons)
        {
          if (!b) continue;
          bool const want = modeOk && !b->property (viewHiddenProperty).toBool ();
          if (b->isHidden () == want) b->setVisible (want);
        }
    }

    // sezione «In aria» del menu ☰: le voci date, nell'ordine, saltando i nullptr; nessun doppione
    inline void addOperating (QMenu * menu, std::initializer_list<QAction *> actions)
    {
      if (!menu) return;
      for (auto * a : actions)
        if (a && !menu->actions ().contains (a)) menu->addAction (a);
    }
  }
}
