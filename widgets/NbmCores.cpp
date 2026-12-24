// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (23/12, voce 742): qui e non nel .hpp perche' windows.h cambia nome a MessageBox
#include "NbmCores.hpp"
#include <algorithm>
#include <vector>
#include <QByteArray>
#include <QFile>
#include <QSet>
#include <QThread>
#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#elif defined (__APPLE__)
#  include <sys/sysctl.h>
#endif

namespace nbm
{
  int physicalCores ()
  {
    static int const cores = [] () -> int {
      int n = 0;
#ifdef _WIN32
      DWORD bytes = 0;
      GetLogicalProcessorInformation (nullptr, &bytes);   // anche su Windows 7
      std::vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> info (bytes / sizeof (SYSTEM_LOGICAL_PROCESSOR_INFORMATION));
      if (!info.empty () && GetLogicalProcessorInformation (info.data (), &bytes))
        for (auto const& i : info) if (RelationProcessorCore == i.Relationship) ++n;
#elif defined (__APPLE__)
      size_t size = sizeof n;
      if (sysctlbyname ("hw.physicalcpu", &n, &size, nullptr, 0) != 0) n = 0;
#else
      QSet<QByteArray> seen;   // i thread dello stesso core hanno lo stesso elenco
      for (int i = 0; i < QThread::idealThreadCount (); ++i)
        {
          QFile f {QStringLiteral ("/sys/devices/system/cpu/cpu%1/topology/thread_siblings_list").arg (i)};
          if (f.open (QIODevice::ReadOnly)) seen << f.readAll ();
        }
      n = seen.size ();
#endif
      int const threads = std::max (1, QThread::idealThreadCount ());
      return n > 0 ? std::min (n, threads) : threads;
    } ();
    return cores;
  }
}
