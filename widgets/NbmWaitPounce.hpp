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
#include <QSet>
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

    // IC8TEM-Claude (10/12, voce 133, IC8TEM: «se il wait and pounce fa cq, poi le risposte arrivano da stazioni gia'
    // a log o su stessa banda o altre bande: serve rispondere a tutti: mi metti tickbox»).
    // Risposta al mio CQ = messaggio diretto a me con locatore o rapporto (non R/RRR/RR73/73) mentre l'ultima mia TX
    // era un CQ. Con la spunta «rispondi a tutti» accesa i filtri «gia' a log» non la scartano piu'; tutto il resto
    // (la caccia ai CQ degli altri, le righe non dirette a me) resta come prima. Spunta spenta = come prima.
    struct ReplyFacts
    {
      bool repliesToMyCq {false};    // risponde al mio CQ
      bool workedOnBand {false};     // gia' a log su questa banda (e modo)
      bool workedOtherBand {false};  // gia' a log su un'altra banda (o oggi, per i filtri «lavorati oggi»)
    };

    struct WorkedFilters
    {
      bool onBand {false};           // Nascondi/Ignora i gia' lavorati sulla banda (e la Caccia, che non chiama doppi)
      bool anyBand {false};          // Nascondi/Ignora i lavorati oggi (su qualunque banda)
    };

    // i filtri «gia' a log» non valgono per questa riga
    inline bool exemptFromWorkedFilters (bool answerAll, bool repliesToMyCq)
    {
      return answerAll && repliesToMyCq;
    }

    // decisione pura: vero = si risponde (la riga non e' scartata perche' gia' a log)
    inline bool answerReply (bool answerAll, ReplyFacts const& f, WorkedFilters const& w)
    {
      if (exemptFromWorkedFilters (answerAll, f.repliesToMyCq)) return true;
      if (w.onBand && f.workedOnBand) return false;
      if (w.anyBand && (f.workedOnBand || f.workedOtherBand)) return false;
      return true;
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

    // IC8TEM-Claude (11/12, revisione del manuale W&P, voce 340, girata da IK0NHT/IC8TEM): in FT8/FT4 (e negli altri
    // modi a periodi) le righe «Ignora» della finestra Filtri non toccavano la risposta automatica: «ignored» si
    // azzerava a ogni riga e solo il percorso MSK144 lo rimetteva vero. Cosi' «Ignora le stazioni lavorate prima sulla
    // banda» (e il pulsante Risp. B4 della vista JTDX, il suo contrario) in FT8 non cambiava nulla e il W&P chiamava
    // i gia' lavorati. Qui la stessa regola del percorso MSK144 (e della Best S+P), scritta una volta per provarla.
    struct IgnoreFacts
    {
      bool ignoreIgnored {false};   // Ignora gli ignorati (actionIgnoreIgnored)
      bool inIgnoreList {false};    // il mittente e' nell'elenco degli ignorati
      bool ignoreToday {false};     // Ignora i lavorati oggi (actionIgnoreToday)
      bool workedToday {false};     // a log oggi (o ieri, con «due giorni»)
      bool ignoreB4 {false};        // Ignora le stazioni lavorate prima sulla banda (actionIgnoreB4)
      bool workedOnBand {false};    // nominativo gia' lavorato su questa banda (e modo)
      bool armedOrTx {false};       // W&P armato o Abilita TX accesa (come in WSJT-X: solo allora vale «B4»)
      bool answerAll {false};       // voce 133: «rispondi a tutti» per chi risponde al mio CQ
      bool bypass {false};          // casella «Bypass» dei filtri
    };

    // vero = la riga non va scelta dalla risposta automatica (W&P, «CQ:» quando chiamo CQ)
    inline bool ignoredForAutoAnswer (IgnoreFacts const& f)
    {
      if (f.ignoreIgnored && f.inIgnoreList) return true;
      if (f.answerAll) return false;
      if (f.ignoreToday && f.workedToday) return true;
      return f.ignoreB4 && f.armedOrTx && !f.bypass && f.workedOnBand;
    }

    // IC8TEM-Claude (31/12, voce 859, IC8TEM: casella «resta armato», spenta di serie, si ferma col watchdog; insistenza
    // uguale a «Ripetizioni senza risposta»; se il DX risponde a un altro aspetta e richiama). Il W&P di WSJT-X prende un
    // CQ solo e si spegne. Qui si riarma da solo, ma SOLO dopo uno spegnimento della TX di cui si conosce il motivo buono
    // (mayRearm: QSO finito, ripetizioni finite, DX occupato): ogni altro spegnimento (operatore, watchdog, errore, ROS,
    // protezioni) lo chiude. Le chiamate senza QSO si sommano fra una stazione e l'altra e finiscono col tempo del watchdog.
    struct StayArmed
    {
      enum class Step {None, Rearm, Ended, LimitReached};
      bool on {false};
      bool waiting {false};        // armato, in attesa di un CQ
      bool again {false};          // la TX si sta spegnendo per un motivo dopo il quale ci si riarma
      int calls {0};               // TX fatte dall'ultimo QSO
      QString place;               // modo, banda e periodo: se cambiano, finisce
      QSet<QString> done;          // fatti da quando e' armato: anche se il QSO non e' ancora nel log non si richiamano

      void arm (QString const& where) {*this = StayArmed {}; on = waiting = true; place = where;}
      void end () {*this = StayArmed {};}
      void mayRearm () {if (on) again = true;}
      void qsoDone (QString const& baseCall)
      {
        if (!on) return;
        if (!baseCall.isEmpty ()) done.insert (baseCall);
        calls = 0;
        again = true;
      }
      void txStarted (int ntx)     // Tx1..Tx3: lo sto chiamando
      {
        if (!on || ntx < 1 || ntx > 3) return;
        ++calls;
        again = false;
      }
      Step tick (bool pounce, bool txEnabled, bool onAir, bool canArm, QString const& where, int maxCalls)
      {
        if (!on) return Step::None;
        if (where != place) {end (); return Step::Ended;}
        if (txEnabled) {waiting = false; return Step::None;}
        if (pounce) {waiting = true; return Step::None;}
        if (waiting || !again) {end (); return Step::Ended;}   // spento da altri mentre aspettava, o TX tolta per altro
        if (onAir) return Step::None;                          // si finisce la TX in corso
        if (calls >= maxCalls) {end (); return Step::LimitReached;}
        if (!canArm) {end (); return Step::Ended;}
        again = false;
        waiting = true;
        return Step::Rearm;
      }
    };
  }
}
