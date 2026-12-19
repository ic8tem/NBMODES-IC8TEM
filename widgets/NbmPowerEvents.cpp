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
    void install (std::function<void (Event)> onEvent)
    {
      static PowerFilter filter;
      static bool installed = false;
      handler () = std::move (onEvent);
      if (!installed)
        if (auto * app = QCoreApplication::instance ())
          {
            app->installNativeEventFilter (&filter);
            installed = true;
          }
    }
  }
}
#else
namespace nbm
{
  namespace power
  {
    void install (std::function<void (Event)>) {}
  }
}
#endif

#if defined (Q_OS_LINUX)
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
#else
      static QElapsedTimer const t = [] {QElapsedTimer e; e.start (); return e;} ();
      return t.elapsed () + 1;
#endif
    }
  }
}
