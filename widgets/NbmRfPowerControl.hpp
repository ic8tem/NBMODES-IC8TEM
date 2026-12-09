#ifndef NBM_RF_POWER_CONTROL_HPP__
#define NBM_RF_POWER_CONTROL_HPP__

// NBMODES-IC8TEM (voce 47): cursore «Potenza» (potenza RF 0-100 % della radio via CAT), accanto a Vol TX.
// Resta nascosto finche' la radio non dice di leggere e scrivere RIG_LEVEL_RFPOWER. Il programma non
// cambia mai la potenza da solo: il comando parte solo quando l'operatore muove il cursore.

class QBoxLayout;
class QWidget;
class Configuration;

namespace nbm
{
  // Crea il controllo dentro parent, lo aggiunge a row e lo collega a config. Restituisce il contenitore.
  QWidget * addRfPowerControl (QBoxLayout * row, QWidget * parent, Configuration * config);
}

#endif
