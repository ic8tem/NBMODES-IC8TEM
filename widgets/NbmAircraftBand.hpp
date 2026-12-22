// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 603, IC8TEM: «se riconosci che l'utente non vada in banda 2m o superiore di frequenza, il
// motore di calcolo degli aerei lo disabiliti ... se riconosci che l'utente sceglie una banda 2m o superiore (70cm e più
// su, eccetto qo-100) riabiliti il motore di calcolo»): dove serve il calcolo degli aerei (Accessori › Aircraft scatter).
// Parte pura, senza finestre: la usano MainWindow e tests/unit/common/test_nbm_aircraft_band.cpp.
#ifndef NBM_AIRCRAFT_BAND_HPP
#define NBM_AIRCRAFT_BAND_HPP

#include <QString>
#include <QtGlobal>

#include "NbmCrossband.hpp"
#include "NbmQo100.hpp"

namespace nbm
{
  // Ok = si calcola; gli altri dicono perche' il calcolo e' in pausa
  enum class AircraftBand {Ok, Below2m, Qo100};

  constexpr qint64 kAircraftMinHz = 144000000LL;   // bordo basso dei 2 m (models/Bands.cpp)

  // rxDial = frequenza nominale di ricezione, cioe' quella in aria: l'offset del transverter e l'LNB dell'SDR sono gia'
  // tolti. engaged = coppia crossband attiva (nullptr se spenta o fuori finestra)
  inline AircraftBand aircraftBand (qint64 rxDial, crossband::Profile const * engaged = nullptr)
  {
    if (engaged)
      {
        // anche la coppia personale con la media frequenza (es. 432,540 col satellite QO-100)
        auto sat = engaged->satName.toUpper ();
        sat.remove (QLatin1Char {'-'}).remove (QLatin1Char {' '});
        if (sat == QLatin1String {"QO100"}) return AircraftBand::Qo100;
      }
    if (rxDial < kAircraftMinHz) return AircraftBand::Below2m;
    if (qo100::inDownlink (rxDial)) return AircraftBand::Qo100;
    // sulla salita (13 cm): quel tratto esiste solo per QO-100, il 13 cm terrestre a banda stretta e' a 2320
    if (rxDial >= qo100::kUpLow && rxDial <= qo100::kUpHigh) return AircraftBand::Qo100;
    // media frequenza dell'LNB di serie (739,5-740,0 MHz), se si ascolta senza dire al programma l'offset
    qint64 const lo = qint64 (qo100::kDefaultLnbLoHz);
    if (qo100::inDownlink (rxDial + lo)) return AircraftBand::Qo100;
    return AircraftBand::Ok;
  }
}

#endif
