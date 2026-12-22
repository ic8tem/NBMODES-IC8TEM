#ifndef QMAP_CLICK_POLICY_H
#define QMAP_CLICK_POLICY_H

struct QMapClickPolicy
{
  bool disarmBeforeQsy {};
  bool enableAutoTx {};
  bool disableAutoTx {};
  bool restartTransmission {};
};

constexpr QMapClickPolicy qmapClickPolicy (bool doubleClick,
                                           bool frequencyChanged,
                                           bool autoTxEnabled,
                                           bool transmitting) noexcept
{
  return {
    doubleClick && autoTxEnabled,
    doubleClick && frequencyChanged,
    !doubleClick && autoTxEnabled,
    frequencyChanged && transmitting
  };
}

// IC8TEM-Claude (22/12, voce 637): un clic in Stazioni Attive cambia «Abilita TX»? Il doppio clic arriva come due clic entro
// mezzo secondo: senza contest il clic la spegne e il doppio clic la accende, nei contest il contrario. onStation: la radio e'
// sulla stazione, o ci sta andando per il primo dei due clic. Se ha rifiutato la frequenza la TX non si accende mai, e accesa
// si spegne: la stazione verrebbe chiamata da dove la radio e' rimasta
constexpr bool stationClickTogglesTx (bool onStation, bool contest, bool secondClick, bool autoTxEnabled) noexcept
{
  return autoTxEnabled ? !onStation || secondClick == contest : onStation && secondClick != contest;
}

#endif // QMAP_CLICK_POLICY_H
