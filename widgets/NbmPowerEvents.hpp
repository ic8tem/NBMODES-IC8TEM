// NBMODES-IC8TEM - avvisi di standby e risveglio del PC (GPLv3)
// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): su Windows il messaggio WM_POWERBROADCAST
// (PBT_APMSUSPEND prima dello standby, PBT_APMRESUMEAUTOMATIC / PBT_APMRESUMESUSPEND al risveglio; da Windows 2000,
// quindi anche Windows 7). Il filtro guarda soltanto: il messaggio prosegue come prima. Su Linux non fa nulla (li' il
// risveglio si vede dal buco nel timer, nbm::resume::Detector::tick).
// IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»; IK0LYL: errore
// sulla porta USB dopo uno stop del Mac): fino alla 1.12.0 sul Mac non arrivava nessun avviso e il controllo di
// riserva era cieco (uptimeMs si fermava durante lo stop, vedi sotto): niente stop della TX prima dello stop e niente
// riapertura ordinata di radio e audio dopo. Ora sul Mac gli avvisi arrivano da IOKit (IORegisterForSystemPower, API
// C, nessun Objective-C): kIOMessageSystemWillSleep -> Suspend, kIOMessageSystemHasPoweredOn -> Resume; a ogni
// richiesta di macOS si risponde con IOAllowPowerChange (altrimenti macOS aspetta 30 s prima dello stop): subito, o 1 s
// dopo lo stop della TX, il tempo di togliere il PTT.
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
    // Windows 7); Linux: CLOCK_BOOTTIME; macOS (voce 551): CLOCK_MONOTONIC_RAW (mach_continuous_time, conta lo stop;
    // il QElapsedTimer di prima usava mach_absolute_time, che durante lo stop si ferma: il risveglio sembrava un salto
    // dell'ora); altrove il monotono di Qt. Sempre maggiore di 0 (0 = «mai» nei controlli).
    qint64 uptimeMs ();

    // IC8TEM-Claude (20/12, voce 551): messaggi di IOKit sul Mac (valori di IOMessage.h, iokit_common_msg) e che cosa
    // farne. Pura, provata da test_nbm_resume su ogni sistema.
    enum class MacAction {Ignore, Allow, SuspendThenAllow, Resume};
    constexpr unsigned kMacCanSystemSleep = 0xE0000270u;    // kIOMessageCanSystemSleep (stop a riposo, si puo' negare)
    constexpr unsigned kMacSystemWillSleep = 0xE0000280u;   // kIOMessageSystemWillSleep (stop deciso, anche forzato)
    constexpr unsigned kMacSystemHasPoweredOn = 0xE0000300u;   // kIOMessageSystemHasPoweredOn (risveglio)
    inline MacAction mapMacMessage (unsigned message)
    {
      switch (message)
        {
        case kMacCanSystemSleep: return MacAction::Allow;   // NBMODES non impedisce mai lo stop
        case kMacSystemWillSleep: return MacAction::SuspendThenAllow;
        case kMacSystemHasPoweredOn: return MacAction::Resume;
        default: return MacAction::Ignore;
        }
    }
    // IC8TEM-Claude (1/1, voce 934, IC8TEM: «PC sveglio col Monitor acceso; lo schermo può spegnersi»): finche' si riceve o si
    // trasmette il PC non si addormenta da solo. Si lascia 30 s dopo: fra RX e TX il Monitor si spegne e si riaccende, e
    // Windows non deve trovare il buco. La sospensione chiesta dall'operatore (menu, coperchio, pulsante) funziona sempre
    class AwakeHold
    {
    public:
      static constexpr qint64 kReleaseMs = 30000;
      // vero = il PC deve restare sveglio adesso
      bool want (bool receiving, bool transmitting, bool closing, qint64 nowMs)
      {
        if (closing) on_ = false;
        else if (receiving || transmitting) {on_ = true; lastMs_ = nowMs;}
        else if (on_ && nowMs - lastMs_ >= kReleaseMs) on_ = false;
        return on_;
      }
    private:
      bool on_ {false};
      qint64 lastMs_ {0};
    };
    // Windows: SetThreadExecutionState (da Windows XP), solo il sistema, non lo schermo; vale per il thread che la chiama,
    // quindi sempre dalla finestra principale. Falso se il sistema non l'accetta. Linux e Mac: non fa niente, falso
    bool keepAwake (bool on);

    // vero dopo un install riuscito con gli avvisi del sistema (Windows: filtro; Mac: porta IOKit). Per le prove
    bool systemEventsInstalled ();
  }

  // IC8TEM-Claude (22/12, voce 604, IC8TEM: «il sistema operativo opera una sorta di protezione»): dopo una chiusura di
  // colpo macOS puo' chiedere, prima di ogni finestra, se riaprire quelle di prima, e il programma resta fermo finche' non si
  // risponde. NBMODES le sue finestre se le ricorda da solo: la domanda non si fa. Da chiamare prima di QApplication; sugli
  // altri sistemi non fa niente. Sta in questo file perche' e' quello che usa gia' CoreFoundation
  void noReopenQuestion ();
}

#endif
