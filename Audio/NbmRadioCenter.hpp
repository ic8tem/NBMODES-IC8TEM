// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 806, IK0NHT: «Quando mi sposto di banda il software mi manda su una qrg non standard»):
// ricevitori I/Q il cui centro e' la frequenza della radio. La DLL ExtIO dell'IC-7610 non ha un oscillatore suo: SetHWLO
// sposta il Main. Col doppio ascolto il centro si chiedeva 30 kHz sotto la sintonia (giusto per un SDR a parte, che cosi' tiene
// la riga dello zero fuori dal canale) e la radio finiva a 3,543 e 7,044 MHz invece di 3,573 e 7,074.
#ifndef NBM_RADIO_CENTER_HPP
#define NBM_RADIO_CENTER_HPP

#include <QRegularExpression>
#include <QString>

namespace nbm
{
  // name: nome del file della DLL, o quello che la DLL dice di se'. Solo l'IC-7610: delle altre DLL di radio non si sa
  inline bool extioCenterIsRadio (QString const& name)
  {
    static QRegularExpression const model {QStringLiteral ("(^|[^0-9])7610([^0-9]|$)")};
    return model.match (name).hasMatch ();
  }

  // Dove aprire una DLL cosi': dove la radio sta gia' (frequenza mostrata piu' transverter e Doppler, radioShift), non sul
  // centro delle impostazioni, che la sposterebbe. Oltre i 60 MHz, dove la 7610 non arriva, si toglie l'oscillatore del
  // transverter. Se la frequenza non si sa, o non e' della radio, resta il centro delle impostazioni
  inline double radioStartCenter (double configured, double dialRf, double radioShift, double lo)
  {
    if (!(dialRf > 0)) return configured;
    double radio = dialRf + radioShift;
    if (radio > 60.0e6) radio -= lo;
    return radio > 0 && radio <= 60.0e6 ? radio : configured;
  }
}

#endif
