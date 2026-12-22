// NBMODES-IC8TEM - TX rimandata al periodo dopo da un doppio clic tardivo (GPLv3)
// IC8TEM-Claude (22/12, voce 521, IC8TEM: «Con la TX rimandata dopo un doppio clic tardivo, "TX tra N s" sul pulsante e
// niente effetto da un secondo doppio clic sulla stessa riga»). Dopo la voce 555 in FT8 il doppio clic parte subito fino a
// circa 11,3 s; oltre, e in FT4 dopo 1,8 s, la TX va al periodo dopo e lo diceva solo la barra di stato, nascosta. Qui si
// ricorda il doppio clic e si dice se la TX aspetta ancora: QUANDO parte la decide sempre e solo guiUpdate.
// Solo regole: nessun timer, nessuna finestra. Le prove sono in test_nbm_tx_defer.
#ifndef NBM_TX_DEFER_HPP
#define NBM_TX_DEFER_HPP

#include <QChar>
#include <QString>
#include <QtGlobal>

#include "widgets/NbmTxSwitch.hpp"

namespace nbm
{
  namespace txdefer
  {
    // periodo: numero del periodo T/R dalla mezzanotte UTC, come in guiUpdate (FT8 e FT4 ne hanno un numero pari al giorno)
    inline bool myPeriod (qint64 period, bool txFirst) {return (period % 2 == 0) == txFirst;}

    // secondi (per eccesso, almeno 1) al prossimo inizio di un mio periodo di TX, escluso quello in corso
    inline int secondsToStart (qint64 msOfDay, qint64 periodMs, bool txFirst)
    {
      if (periodMs <= 0) return 0;
      qint64 next = msOfDay / periodMs + 1;
      if (!myPeriod (next, txFirst)) ++next;
      return int ((next * periodMs - msOfDay + 999) / 1000);
    }

    // il doppio clic e' arrivato nel mio periodo di TX ma troppo tardi per partire adesso (stessa regola di guiUpdate)
    inline bool deferred (bool mine, txswitch::Start start)
    {
      return mine && (start == txswitch::Start::Wait || start == txswitch::Start::NoTime);
    }

    // la riga come la prende il doppio clic: senza i segni grafici, che cambiano mentre la riga e' a video
    inline QString sameLineKey (QString line)
    {
      for (ushort const mark : {0x25CF, 0x25C6, 0x26A0, 0x25B6}) line.remove (QChar (mark));
      line.remove (QStringLiteral ("📶"));
      return line.trimmed ().left (61).trimmed ();
    }

    // com'e' adesso la finestra
    struct Context
    {
      bool autoTx {false};         // Abilita TX
      bool transmitting {false};   // TX in aria o PTT acceso
      bool tune {false};
      bool multiAnswer {false};
      bool hunt {false};           // Caccia W&P+
      bool txFirst {false};
      QString mode;
      QString band;
      QString dx;                  // nominativo base del DX
    };

    // perche' l'attesa e' finita
    enum class End {None, Started, TxOff, Tune, MultiAnswer, Hunt, Mode, Band, Dx, PeriodReached};

    // per il registro (in italiano, come le altre righe)
    inline char const * text (End e)
    {
      switch (e)
        {
        case End::None: return "aspetta ancora";
        case End::Started: return "TX partita";
        case End::TxOff: return "Abilita TX spento";
        case End::Tune: return "Tune acceso";
        case End::MultiAnswer: return "Multi Answer accesa";
        case End::Hunt: return "Caccia accesa";
        case End::Mode: return "modo cambiato";
        case End::Band: return "banda cambiata";
        case End::Dx: return "DX cambiato";
        case End::PeriodReached: return "periodo di TX arrivato";
        }
      return "?";
    }

    class Pending
    {
    public:
      bool waiting () const {return stage_ == Stage::Waiting;}

      // doppio clic accettato: sostituisce quello di prima. Da solo non e' un'attesa: lo diventa con defer
      void click (QString const& line, int modifiers, Context const& now, qint64 period)
      {
        stage_ = Stage::Idle;
        if (!now.autoTx || now.transmitting || now.tune || now.multiAnswer) return;
        stage_ = Stage::Clicked;
        line_ = sameLineKey (line);
        modifiers_ = modifiers;
        at_ = now;
        period_ = period;
      }

      // la TX di questo periodo non parte. Vale solo se il doppio clic e' di questo periodo: le partenze automatiche
      // rimandate (sequenza, Caccia) non hanno il conto alla rovescia. Vero se l'attesa comincia adesso
      bool defer (qint64 period)
      {
        if (stage_ != Stage::Clicked || period != period_) return false;
        stage_ = Stage::Waiting;
        return true;
      }

      End check (Context const& now, qint64 period) const
      {
        if (!waiting ()) return End::None;
        if (now.transmitting) return End::Started;
        if (!now.autoTx) return End::TxOff;
        if (now.tune) return End::Tune;
        if (now.multiAnswer) return End::MultiAnswer;
        if (now.hunt && !at_.hunt) return End::Hunt;
        if (now.mode != at_.mode) return End::Mode;
        if (now.band != at_.band) return End::Band;
        if (now.dx != at_.dx) return End::Dx;
        // un mio periodo dopo quello del clic: la TX parte, o la ferma altro (radio, TCI): il conto non ricomincia
        if (period != period_ && myPeriod (period, now.txFirst)) return End::PeriodReached;
        return End::None;
      }

      // secondo doppio clic, uguale al primo, mentre la TX aspetta: non deve fare niente. Con il periodo di TX cambiato a mano,
      // o un altro messaggio scelto dall'operatore nel frattempo, vale come prima: rimette quello della riga
      bool repeated (QString const& line, int modifiers, Context const& now, qint64 period) const
      {
        return waiting () && !line_.isEmpty () && modifiers == modifiers_ && now.txFirst == at_.txFirst
          && End::None == check (now, period) && sameLineKey (line) == line_;
      }

      void operatorChose () {line_.clear ();}   // Tx1-Tx6 o Abilita TX: la TX aspetta ancora, la riga non conta piu'

      void clear () {stage_ = Stage::Idle;}

    private:
      enum class Stage {Idle, Clicked, Waiting};
      Stage stage_ {Stage::Idle};
      QString line_;
      int modifiers_ {0};
      Context at_;
      qint64 period_ {-1};
    };
  }
}

#endif
