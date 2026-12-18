// NBMODES-IC8TEM - avvisi di standby e risveglio del PC (GPLv3)
// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): su Windows il messaggio WM_POWERBROADCAST
// (PBT_APMSUSPEND prima dello standby, PBT_APMRESUMEAUTOMATIC / PBT_APMRESUMESUSPEND al risveglio; da Windows 2000,
// quindi anche Windows 7). Il filtro guarda soltanto: il messaggio prosegue come prima. Altrove non fa nulla (li' il
// risveglio si vede dal buco nel timer, nbm::resume::Detector::tick).
#ifndef NBM_POWER_EVENTS_HPP
#define NBM_POWER_EVENTS_HPP

#include <functional>

#include <QtGlobal>

namespace nbm
{
  namespace power
  {
    enum class Event {Suspend, Resume};
    // una sola funzione per volta: la finestra principale nuova (cambio di configurazione) sostituisce la vecchia
    void install (std::function<void (Event)> onEvent);

    // IC8TEM-Claude (18/12, voce 495, generale: «la voce 476 corregge da sola l'orologio di Windows»): millisecondi
    // dall'avvio del PC, standby e ibernazione compresi, sempre in avanti e mai toccati dall'ora di Windows. La 476
    // sposta l'ora (NTP o DT medio delle decodifiche): con l'ora di Windows un salto avanti di 5 s sembrava audio
    // fermo (TX spenta) e uno di oltre un minuto sembrava uno standby. Windows: GetTickCount64 (da Vista, va bene per
    // Windows 7); Linux: CLOCK_BOOTTIME; altrove il monotono di Qt. Sempre maggiore di 0 (0 = «mai» nei controlli).
    qint64 uptimeMs ();
  }
}

#endif
