#ifndef RIGFREQUENCYCHANGEPOLICY_HPP__
#define RIGFREQUENCYCHANGEPOLICY_HPP__

namespace RigFrequencyChangePolicy
{
  enum class ChangeKind
  {
    NominalQsy,
    TxPathCorrection
  };

  enum class BlockReason
  {
    None,
    NominalQsyWhileRfActive,
    TxCorrectionDisabled
  };

  struct Activity
  {
    bool transmitRequested {false};
    bool transmitCommandPending {false};
    bool transmitting {false};
    bool tuning {false};
    bool jttyTransmitting {false};
    bool startDelayActive {false};
    bool stopDelayActive {false};
    bool rigPtt {false};
    bool rigTune {false};
  };

  struct Decision
  {
    bool allowed;
    BlockReason reason;
  };

  constexpr bool nominal_qsy_locked (Activity const& activity)
  {
    return activity.transmitRequested
      || activity.transmitCommandPending
      || activity.transmitting
      || activity.tuning
      || activity.jttyTransmitting
      || activity.startDelayActive
      || activity.stopDelayActive
      || activity.rigPtt
      || activity.rigTune;
  }

  constexpr bool tx_correction_requires_permission (Activity const& activity)
  {
    return activity.transmitCommandPending
      || activity.transmitting
      || activity.tuning
      || activity.jttyTransmitting
      || activity.startDelayActive
      || activity.stopDelayActive
      || activity.rigPtt
      || activity.rigTune;
  }

  constexpr Decision evaluate (ChangeKind kind, Activity const& activity,
                               bool correctionsAllowedWhileTransmitting)
  {
    return kind == ChangeKind::NominalQsy
      ? (nominal_qsy_locked (activity)
         ? Decision{false, BlockReason::NominalQsyWhileRfActive}
         : Decision{true, BlockReason::None})
      : (tx_correction_requires_permission (activity)
         && !correctionsAllowedWhileTransmitting
         ? Decision{false, BlockReason::TxCorrectionDisabled}
         : Decision{true, BlockReason::None});
  }

  constexpr bool tx_path_frequency_supported (bool hasTxFrequency, bool splitMode)
  {
    return !hasTxFrequency || splitMode;
  }

  // IC8TEM-Claude (12/12, registro di IZ8DSX, IC-9700, Split operation «None»): all'apertura Hamlib legge anche il VFO B
  // (144,277 MHz) e la lettura arrivava nello stato in cache come frequenza TX; al primo PTT quello stato tornava alla
  // radio, che accendeva lo split e trasmetteva su 144,277 invece che su 144,360. Senza split la frequenza TX letta
  // non si adotta: resta 0 (= niente split, come in WSJT-X).
  template<typename F>
  constexpr F adopted_tx_frequency (F observed, bool splitMode)
  {
    return splitMode ? observed : F {};
  }

  template<typename Action>
  bool applyIfAllowed (ChangeKind kind, Activity const& activity,
                       bool correctionsAllowedWhileTransmitting, Action action)
  {
    if (!evaluate (kind, activity, correctionsAllowedWhileTransmitting).allowed) return false;
    action ();
    return true;
  }

  template<typename Request, typename Commit>
  bool commitIfAccepted (Request request, Commit commit)
  {
    if (!request ()) return false;
    commit ();
    return true;
  }

  template<typename SetMonitoring, typename Request>
  bool requestWhileMonitoring (bool was_monitoring, SetMonitoring setMonitoring,
                               Request request)
  {
    auto const started_monitoring = !was_monitoring;
    if (started_monitoring) setMonitoring (true);
    if (request ()) return true;
    if (started_monitoring) setMonitoring (false);
    return false;
  }
}

#endif
