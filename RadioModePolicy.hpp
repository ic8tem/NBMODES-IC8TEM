#ifndef RADIO_MODE_POLICY_HPP
#define RADIO_MODE_POLICY_HPP

#include "Transceiver/Transceiver.hpp"

class RadioModePolicy
{
public:
  using Mode = Transceiver::MODE;
  enum class State { Managed, Preparing, Yielded };

  State state () const { return state_; }
  bool ready () const { return state_ == State::Managed; }
  bool yielded () const { return state_ == State::Yielded; }
  bool preparation_failed () const { return preparation_failed_; }
  bool has_prepared () const { return prepared_; }

  void configure (Mode mode)
  {
    if (mode == desired_) return;
    desired_ = mode;
    prepared_ = false;
    preparation_failed_ = false;
    if (mode == Transceiver::UNK)
      {
        state_ = State::Managed;
        preparation_failed_ = false;
        restore_ = restoring_ = false;
      }
  }

  void prepare (unsigned sequence)
  {
    if (desired_ == Transceiver::UNK) return;
    prepared_ = true;
    if (restore_) restoring_ = true;   // la radio annuncia la stessa preparazione una seconda volta: resta segnata
    restore_ = false;
    sequence_ = sequence;
    state_ = State::Preparing;
    preparation_failed_ = false;
  }

  void observe (Transceiver::ModeStatus const& status, unsigned sequence)
  {
    if (desired_ == Transceiver::UNK || sequence < sequence_) return;
    switch (status.kind)
      {
      case Transceiver::ModeStatusKind::Preparing:
        if (yielded ()) return;
        prepare (sequence);
        break;
      case Transceiver::ModeStatusKind::Unavailable:
        if (state_ == State::Preparing)
          {
            state_ = State::Yielded;
            preparation_failed_ = true;
            restoring_ = false;
          }
        break;
      case Transceiver::ModeStatusKind::Applied:
      case Transceiver::ModeStatusKind::Observed:
        if (!prepared_ || status.mode == Transceiver::UNK) return;
        if (status.mode != desired_)
          {
            // due modi diversi letti mentre si aspetta di richiederlo: lo sta cambiando l'operatore, si lascia il suo
            if (restore_ && restore_seen_ != Transceiver::UNK && restore_seen_ != status.mode) restore_ = false;
            restore_seen_ = status.mode;
            restoring_ = false;
            state_ = State::Yielded;
            preparation_failed_ = false;
          }
        else if (!yielded ())
          {
            restoring_ = false;
            state_ = State::Managed;
            preparation_failed_ = false;
          }
        break;
      }
  }

  // IC8TEM-Claude (22/12, voce 515, IW2DNI con ExpertSDR): la radio si chiude per un guasto mentre NBMODES la stava
  // mettendo nel modo impostato. Il controllo risulta ceduto solo per la chiusura, non per una scelta dell'operatore:
  // alla riapertura il modo va richiesto una volta (se no restava in LSB, senza decodifiche). Se anche quella richiesta
  // finisce con un guasto non si insiste. Da chiamare prima di segnare il modo non disponibile
  void closing (bool failed)
  {
    if (state_ != State::Preparing) return;   // richiusa piu' tardi: vale la prima
    restore_ = failed && !restoring_;
    restoring_ = false;
    restore_seen_ = Transceiver::UNK;
  }
  bool restore_after_reopen () const { return restore_ && yielded (); }

private:
  Mode desired_ = Transceiver::UNK;
  State state_ = State::Managed;
  unsigned sequence_ = 0;
  bool prepared_ = false;
  bool preparation_failed_ = false;
  bool restore_ = false;
  bool restoring_ = false;
  Mode restore_seen_ = Transceiver::UNK;
};

#endif
