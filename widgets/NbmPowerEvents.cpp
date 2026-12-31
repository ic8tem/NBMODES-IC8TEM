// NBMODES-IC8TEM - avvisi di standby e risveglio del PC (GPLv3)
#include "NbmPowerEvents.hpp"

#include <QCoreApplication>

#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#include <QByteArray>
#include <windows.h>

namespace
{
  std::function<void (nbm::power::Event)>& handler ()
  {
    static std::function<void (nbm::power::Event)> h;
    return h;
  }

  class PowerFilter final : public QAbstractNativeEventFilter
  {
  public:
    bool nativeEventFilter (QByteArray const& type, void * message, long *) override
    {
      if (type != "windows_generic_MSG" || !message) return false;
      auto const * msg = static_cast<MSG const *> (message);
      if (msg->message != WM_POWERBROADCAST || !handler ()) return false;
      // il messaggio arriva a ogni finestra di primo livello: lo stesso risveglio piu' volte (ci pensa il Detector)
      switch (msg->wParam)
        {
        case PBT_APMSUSPEND: handler () (nbm::power::Event::Suspend); break;
        case PBT_APMRESUMEAUTOMATIC:
        case PBT_APMRESUMESUSPEND: handler () (nbm::power::Event::Resume); break;
        default: break;
        }
      return false;   // si guarda soltanto
    }
  };
}

namespace nbm
{
  namespace power
  {
    namespace {bool g_installed = false;}

    void install (std::function<void (Event)> onEvent)
    {
      static PowerFilter filter;
      handler () = std::move (onEvent);
      if (!g_installed)
        if (auto * app = QCoreApplication::instance ())
          {
            app->installNativeEventFilter (&filter);
            g_installed = true;
          }
    }

    bool systemEventsInstalled () {return g_installed;}

    bool keepAwake (bool on)   // voce 934
    {
      return SetThreadExecutionState (on ? ES_CONTINUOUS | ES_SYSTEM_REQUIRED : ES_CONTINUOUS) != 0;
    }
  }
}
#elif defined (Q_OS_MACOS)
// IC8TEM-Claude (20/12, voce 551): avvisi di stop e risveglio sul Mac con IOKit, API C (niente .mm). La sorgente va sul
// run loop principale, che il plugin cocoa di Qt fa girare: la callback arriva nel thread della finestra, come il
// filtro di Windows, anche con una finestra modale aperta. Una sola registrazione per processo, mai tolta (come il
// filtro di Windows); la finestra principale nuova sostituisce solo la funzione.
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOMessage.h>
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <QTimer>

static_assert (nbm::power::kMacCanSystemSleep == static_cast<unsigned> (kIOMessageCanSystemSleep), "IOMessage.h");
static_assert (nbm::power::kMacSystemWillSleep == static_cast<unsigned> (kIOMessageSystemWillSleep), "IOMessage.h");
static_assert (nbm::power::kMacSystemHasPoweredOn == static_cast<unsigned> (kIOMessageSystemHasPoweredOn), "IOMessage.h");

namespace
{
  std::function<void (nbm::power::Event)>& handler ()
  {
    static std::function<void (nbm::power::Event)> h;
    return h;
  }

  io_connect_t g_rootPort = MACH_PORT_NULL;
  IONotificationPortRef g_notifyPort = nullptr;
  io_object_t g_notifier = MACH_PORT_NULL;

  void onPower (void *, io_service_t, natural_t messageType, void * messageArgument)
  {
    using nbm::power::MacAction;
    auto const action = nbm::power::mapMacMessage (messageType);
    auto const id = reinterpret_cast<intptr_t> (messageArgument);
    // Un'eccezione dal gestore non deve mai saltare IOAllowPowerChange
    if (action == MacAction::SuspendThenAllow && handler ())
      {
        try {handler () (nbm::power::Event::Suspend);} catch (...) {}
      }
    // IC8TEM-Claude (22/12, voce 551, revisione avversaria): nbmPcSuspending chiede lo stop della TX, ma il comando alla
    // radio parte dal thread della radio: con la risposta immediata il Mac poteva fermarsi col PTT acceso. 1 s basta
    // e macOS ne aspetta fino a 30
    if (action == MacAction::SuspendThenAllow && QCoreApplication::instance ())
      QTimer::singleShot (1000, QCoreApplication::instance (), [id] {IOAllowPowerChange (g_rootPort, id);});
    else if (action == MacAction::Allow || action == MacAction::SuspendThenAllow)
      IOAllowPowerChange (g_rootPort, id);
    if (action == MacAction::Resume && handler ())
      {
        try {handler () (nbm::power::Event::Resume);} catch (...) {}
      }
  }
}

namespace nbm
{
  namespace power
  {
    void install (std::function<void (Event)> onEvent)
    {
      handler () = std::move (onEvent);
      if (g_rootPort != MACH_PORT_NULL) return;
      g_rootPort = IORegisterForSystemPower (nullptr, &g_notifyPort, onPower, &g_notifier);
      if (g_rootPort == MACH_PORT_NULL || !g_notifyPort)
        {
          g_rootPort = MACH_PORT_NULL;   // resta il controllo di riserva del timer (Detector)
          return;
        }
      CFRunLoopAddSource (CFRunLoopGetMain (), IONotificationPortGetRunLoopSource (g_notifyPort), kCFRunLoopCommonModes);
    }

    bool systemEventsInstalled () {return g_rootPort != MACH_PORT_NULL;}
  }

  // la chiave con cui Qt toglie la stessa domanda dalle sue prove (qtbase, src/testlib/qtestutil_macos.mm)
  void noReopenQuestion ()
  {
    CFPreferencesSetAppValue (CFSTR ("ApplePersistenceIgnoreState"), kCFBooleanTrue, kCFPreferencesCurrentApplication);
  }
}
#else
namespace nbm
{
  namespace power
  {
    void install (std::function<void (Event)>) {}
    bool systemEventsInstalled () {return false;}
  }
}
#endif

#ifndef Q_OS_MACOS
namespace nbm {void noReopenQuestion () {}}
#endif

#ifndef Q_OS_WIN
namespace nbm {namespace power {bool keepAwake (bool) {return false;}}}   // voce 934: solo Windows
#endif

#if defined (Q_OS_LINUX) || defined (Q_OS_MACOS)
#include <time.h>
#elif !defined (Q_OS_WIN)
#include <QElapsedTimer>
#endif

namespace nbm
{
  namespace power
  {
    qint64 uptimeMs ()
    {
#if defined (Q_OS_WIN)
      return static_cast<qint64> (GetTickCount64 ()) + 1;
#elif defined (Q_OS_LINUX)
      timespec ts {};
      clock_gettime (CLOCK_BOOTTIME, &ts);
      return static_cast<qint64> (ts.tv_sec) * 1000 + ts.tv_nsec / 1000000 + 1;
#elif defined (Q_OS_MACOS)
      // IC8TEM-Claude (20/12, voce 551): CLOCK_MONOTONIC_RAW = mach_continuous_time, conta anche lo stop e non risente
      // delle correzioni dell'ora (adjtime); da macOS 10.12, i pacchetti partono da 10.13
      timespec ts {};
      clock_gettime (CLOCK_MONOTONIC_RAW, &ts);
      return static_cast<qint64> (ts.tv_sec) * 1000 + ts.tv_nsec / 1000000 + 1;
#else
      static QElapsedTimer const t = [] {QElapsedTimer e; e.start (); return e;} ();
      return t.elapsed () + 1;
#endif
    }
  }
}
