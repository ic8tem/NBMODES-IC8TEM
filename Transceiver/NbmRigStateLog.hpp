#ifndef NBM_RIG_STATE_LOG_HPP
#define NBM_RIG_STATE_LOG_HPP

// IC8TEM-Claude (22/12, voce 522, dal registro di IW2DNI del 19/12): riga «#:» del registro verboso. Con il TCI lo stato
// della radio arriva a ogni lettura di potenza, ROS e ALC: era il 29% delle righe. La riga intera si scrive solo quando
// cambia altro (frequenza, modo, split, PTT...), quando risponde un comando o quando in TX la potenza cade a zero; le
// misure stanno in una riga a fine TX.
// Logica pura. Prova: test_transceiver_frequency.

#include <QString>

#include "Transceiver/Transceiver.hpp"

namespace nbm
{
  class RigStateLog
  {
  public:
    using State = Transceiver::TransceiverState;

    // vero = scrivere la riga intera. requested: PTT o accordo chiesti da NBMODES
    bool worthALine (State const& state, unsigned sequence, bool requested)
    {
      note (state, requested);
      auto same = last_;
      last_ = state;
      bool const dropped = state.ptt () && same.power () && !state.power ();   // finale in protezione: serve l'ora
      same.level (state.level ());
      same.power (state.power ());
      same.swr (state.swr ());
      same.alc (state.alc ());
      bool const write = first_ || dropped || sequence != sequence_ || same != state;
      first_ = false;
      sequence_ = sequence;
      return write;
    }

    // misure della TX appena finita, una volta sola; vuoto se non c'e' o se la radio non ne da' mai. Senza misure non e'
    // una TX a 0 W se il PTT non l'ha chiesto NBMODES (microfono, o letto in ritardo dopo la fine: IC-9700, 1,2 s) o se
    // c'e' solo l'eco del comando: con Hamlib la prima lettura arriva dopo 1-1,5 s
    QString finishedTx ()
    {
      if (!ended_) return {};
      ended_ = false;
      bool const measured = power_.count || swr_.count || alc_.count;
      if (!hasMeters_ || (!measured && (!requested_ || readings_ < 2))) return {};
      auto text = QStringLiteral ("TX finita: potenza media %1 W, massima %2 W").arg (power_.mean () / 1000., 0, 'f', 1).arg (power_.top / 1000., 0, 'f', 1);
      if (swr_.count) text += QStringLiteral ("; ROS medio %1, massimo %2").arg (swr_.mean () / 100., 0, 'f', 2).arg (swr_.top / 100., 0, 'f', 2);
      if (alc_.count) text += QStringLiteral ("; ALC medio %1%, massimo %2%").arg (qRound (alc_.mean () / 10.)).arg (qRound (alc_.top / 10.));
      return text + QStringLiteral ("; %1 letture").arg (readings_);
    }

    // radio chiusa o caduta: lo stato finale col PTT spento non arriva. Misure della TX a meta', poi si riparte da capo
    QString closed ()
    {
      if (last_.ptt ()) ended_ = true;
      auto const text = finishedTx ();
      *this = RigStateLog {};
      return text;
    }

  private:
    // media delle letture sopra zero: la prima e l'ultima cadono spesso a portante spenta
    struct Meter
    {
      void add (unsigned value)
      {
        if (!value) return;
        sum += value;
        ++count;
        if (value > top) top = value;
      }
      double mean () const {return count ? sum / count : 0.;}
      double sum {0.};
      int count {0};
      unsigned top {0};
    };

    void note (State const& state, bool requested)
    {
      if (state.ptt ())
        {
          if (!last_.ptt ())
            {
              power_ = swr_ = alc_ = Meter {};
              readings_ = 0;
              requested_ = false;
            }
          ++readings_;
          if (requested) requested_ = true;
          power_.add (state.power ());
          swr_.add (state.swr ());
          alc_.add (state.alc ());
          if (state.power () || state.swr () || state.alc ()) hasMeters_ = true;
        }
      else if (last_.ptt ()) ended_ = true;
    }

    State last_;
    unsigned sequence_ {0};
    bool first_ {true};
    bool ended_ {false};
    bool requested_ {false};
    bool hasMeters_ {false};   // la radio ha dato almeno una misura: da qui anche una TX a 0 W si scrive
    int readings_ {0};
    Meter power_;
    Meter swr_;
    Meter alc_;
  };
}

#endif
