// NBMODES-IC8TEM - avvisi di standby e risveglio del PC (GPLv3)
// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): su Windows il messaggio WM_POWERBROADCAST
// (PBT_APMSUSPEND prima dello standby, PBT_APMRESUMEAUTOMATIC / PBT_APMRESUMESUSPEND al risveglio; da Windows 2000,
// quindi anche Windows 7). Il filtro guarda soltanto: il messaggio prosegue come prima. Altrove non fa nulla (li' il
// risveglio si vede dal buco nel timer, nbm::resume::Detector::tick).
#ifndef NBM_POWER_EVENTS_HPP
#define NBM_POWER_EVENTS_HPP

#include <functional>

namespace nbm
{
  namespace power
  {
    enum class Event {Suspend, Resume};
    // una sola funzione per volta: la finestra principale nuova (cambio di configurazione) sostituisce la vecchia
    void install (std::function<void (Event)> onEvent);
  }
}

#endif
