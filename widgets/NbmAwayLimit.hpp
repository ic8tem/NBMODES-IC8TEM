// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 927, IC8TEM: «Sì, spento di serie»): limite alla TX senza operatore. Il watchdog di sempre riparte a
// ogni messaggio nuovo: Multi Answer, Caccia, Wait and Pounce e CQ automatico possono trasmettere per ore senza nessuno davanti.
// Qui si contano i minuti senza mouse ne' tastiera su NBMODES. Finiti, si chiude il QSO in corso (con un tetto) e poi la TX si
// ferma: la riabilita solo l'operatore. Conta NBMODES e non tutto il PC: vale uguale su Windows, Mac e Linux, e chi usa il PC per
// altro, o un programma che comanda via UDP, non fa da operatore.
// Regole pure, senza finestra (test_nbm_away_limit); i collegamenti in widgets/mainwindow_v927.cpp.
#ifndef NBM_AWAY_LIMIT_HPP
#define NBM_AWAY_LIMIT_HPP

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPoint>
#include <QtGlobal>

namespace nbm
{
  namespace away
  {
    constexpr int kMaxMinutes = 240;

    struct Now
    {
      qint64 ms {0};          // orologio che va solo avanti (nbm::power::uptimeMs)
      int limitMin {0};       // 0 = spento
      bool beacon {false};    // WSPR e FST4W: esclusi, come nel watchdog
      bool armed {false};     // TX accesa o in partenza, oppure una funzione che la accende da sola
      bool inQso {false};
      bool onAir {false};     // un messaggio in aria adesso
      double periodS {15.};
    };

    enum class Step {None, Finish, Stop, Resume};

    // tetto per chiudere il QSO: 8 periodi, mai meno di 3 minuti ne' piu' di 15. Una stazione che ripete non lo allunga
    inline qint64 finishCapMs (double periodS)
    {
      return qBound (qint64 (180000), qint64 (8000. * periodS), qint64 (900000));
    }

    class Guard
    {
    public:
      // mouse o tastiera su NBMODES, o un gesto che vale lo stesso (Abilita TX)
      void touch (qint64 ms)
      {
        touchMs_ = ms;
        started_ = true;
        if (State::Counting == state_) return;
        state_ = State::Counting;   // subito: il clic stesso puo' accendere la TX
        resumed_ = true;
      }

      Step step (Now const& n)
      {
        beacon_ = n.beacon;
        if (n.limitMin <= 0)
          {
            // acceso il limite, il conto parte da li'
            bool const was = resumed_ || State::Counting != state_;
            state_ = State::Counting;
            started_ = resumed_ = false;
            return was ? Step::Resume : Step::None;
          }
        if (!started_) touch (n.ms);
        // in WSPR non si ferma niente, ma il tempo senza operatore passa: se no un programma che via UDP entra ed esce dal WSPR
        // farebbe ripartire il conto. L'operatore che cambia modo lo azzera da se', col clic
        if (n.beacon) return Step::None;
        if (n.ms - touchMs_ < qint64 (n.limitMin) * 60000)
          {
            bool const was = resumed_ || State::Counting != state_;   // non toccato: minuti alzati nelle Impostazioni
            state_ = State::Counting;
            resumed_ = false;
            return was ? Step::Resume : Step::None;
          }
        if (State::Stopped == state_) return Step::None;
        bool const first = State::Counting == state_;
        if (first)
          {
            if (!n.armed) {state_ = State::Stopped; return Step::None;}   // niente da fermare: resta solo il divieto
            state_ = State::Finishing;
            finishMs_ = n.ms;
          }
        qint64 const waited = n.ms - finishMs_;
        qint64 const cap = finishCapMs (n.periodS);
        // un messaggio partito non si taglia a meta'; oltre il tetto piu' un periodo si', se no un'aria senza fine lo terrebbe
        bool const wait = n.armed && (waited < cap ? n.inQso || n.onAir : n.onAir && waited < cap + qint64 (1000. * n.periodS));
        if (wait) return first ? Step::Finish : Step::None;
        state_ = State::Stopped;
        return Step::Stop;
      }

      bool finishing () const {return !beacon_ && State::Finishing == state_;}   // si chiude il QSO in corso, niente QSO nuovi
      bool stopped () const {return !beacon_ && State::Stopped == state_;}       // niente accende la TX da solo

    private:
      enum class State {Counting, Finishing, Stopped};
      State state_ {State::Counting};
      bool beacon_ {false};
      bool started_ {false};
      bool resumed_ {false};
      qint64 touchMs_ {0};
      qint64 finishMs_ {0};
    };

    // Un gesto vero sul programma. Solo eventi del sistema (spontaneous), non quelli che NBMODES si manda da solo. Windows rimanda
    // un movimento a mouse fermo quando una finestra cambia sotto il puntatore: conta solo se la posizione e' cambiata. Un tasto
    // tenuto giu' (o qualcosa appoggiato sulla tastiera) conta una volta. last: ultima posizione del mouse
    inline bool isTouch (QEvent * e, QPoint& last)
    {
      switch (e->type ())
        {
        case QEvent::MouseMove:
          {
            if (!e->spontaneous ()) return false;
            auto const at = static_cast<QMouseEvent *> (e)->globalPos ();
            if (at == last) return false;
            last = at;
            return true;
          }
        case QEvent::KeyPress:
        case QEvent::ShortcutOverride:   // un tasto preso da una scorciatoia non arriva come KeyPress
          return e->spontaneous () && !static_cast<QKeyEvent *> (e)->isAutoRepeat ();
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
        case QEvent::Wheel:
        case QEvent::TouchBegin:
        case QEvent::TabletPress:
          return e->spontaneous ();
        default:
          return false;
        }
    }
  }
}

#endif
