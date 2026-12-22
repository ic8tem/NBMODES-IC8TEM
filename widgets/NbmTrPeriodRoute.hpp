// NBMODES-IC8TEM - a chi va il periodo T/R con l'audio TCI (GPLv3)
// IC8TEM-Claude (22/12, voce 558): RX e TX possono passare dal TCI separatamente. Prima i cambi di modo guardavano solo la
// RX: con la sola RX sul TCI il modulatore della scheda audio teneva il periodo del modo di prima, e con la sola TX sul
// TCI il transceiver non riceveva il periodo nuovo. Funzione pura: la prova test_nbm_q65_presets.
#ifndef NBM_TR_PERIOD_ROUTE_HPP
#define NBM_TR_PERIOD_ROUTE_HPP

namespace nbm
{
  namespace trperiod
  {
    struct Route
    {
      bool modulator;   // modulatore della scheda audio (TX)
      bool detector;    // detector della scheda audio (RX)
      bool tci;         // transceiver TCI
    };

    constexpr Route route (bool tciRxAudio, bool tciTxAudio)
    {
      return {!tciTxAudio, !tciRxAudio, tciRxAudio || tciTxAudio};
    }
  }
}

#endif
