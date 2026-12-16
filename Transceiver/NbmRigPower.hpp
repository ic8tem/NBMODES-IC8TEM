// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 413, IZ0BTV): accendere e spegnere la radio via CAT, come JTDX.
// Regole in un posto solo, provate da tests/unit/common/test_nbm_rig_power.cpp.
//  - accensione: Hamlib e CAT nativo su seriale/USB, TCI; solo alla prima apertura del CAT.
//  - spegnimento: Hamlib e CAT nativo su seriale/USB. Mai TCI (l'SDR puo' servire altri client: altre
//    istanze, JTDX, logger), mai radio in rete (rigctld, flrig, Icom LAN), OmniRig, DX Lab, HRD (lo fa il
//    loro programma) e «None». Solo all'uscita confermata dall'utente, con la casella spuntata, radio
//    collegata, fuori dalla TX (anche Tune e TX abilitata) e senza i server Rigctl/TCI accesi per altri.
//    Una seconda istanza sulla stessa porta seriale non apre il CAT, quindi non e' collegata e non spegne.
#ifndef NBM_RIG_POWER_HPP__
#define NBM_RIG_POWER_HPP__

#include "TransceiverFactory.hpp"

namespace nbm
{
  namespace rigpower
  {
    inline bool canPowerOn (TransceiverFactory::Capabilities::PortType port, bool basic_rig)
    {
      if (basic_rig) return false;
      return TransceiverFactory::Capabilities::serial == port
        || TransceiverFactory::Capabilities::usb == port
        || TransceiverFactory::Capabilities::tci == port;
    }

    inline bool canPowerOff (TransceiverFactory::Capabilities::PortType port, bool basic_rig)
    {
      if (basic_rig) return false;
      return TransceiverFactory::Capabilities::serial == port
        || TransceiverFactory::Capabilities::usb == port;
    }

    enum class OffDecision {PowerOff, NotWanted, NotConnected, Transmitting, Shared, Engine};

    inline OffDecision offDecision (bool wanted, bool connected, bool tx_busy, bool shared, bool capable)
    {
      if (!wanted) return OffDecision::NotWanted;
      if (!connected) return OffDecision::NotConnected;
      if (tx_busy) return OffDecision::Transmitting;
      if (shared) return OffDecision::Shared;
      if (!capable) return OffDecision::Engine;
      return OffDecision::PowerOff;
    }
  }
}

#endif
