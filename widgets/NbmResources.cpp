// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmResources.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QThread>

#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#else
#include <unistd.h>
#endif

namespace nbm
{
  int cpuCount () {return QThread::idealThreadCount ();}

#ifdef Q_OS_WIN
  namespace
  {
    bool fill (DWORD pid, ProcessUsage & u)
    {
      HANDLE h = OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
      if (!h) return false;
      PROCESS_MEMORY_COUNTERS_EX m {};
      m.cb = sizeof m;
      if (GetProcessMemoryInfo (h, reinterpret_cast<PROCESS_MEMORY_COUNTERS *> (&m), sizeof m))
        {
          u.ramMB = m.WorkingSetSize / 1048576.0;
          u.commitMB = m.PrivateUsage / 1048576.0;
          // IC8TEM-Claude (4/12, T1 misura): picchi dall'avvio del processo
          u.peakRamMB = m.PeakWorkingSetSize / 1048576.0;
          u.peakCommitMB = m.PeakPagefileUsage / 1048576.0;
        }
      FILETIME c, e, k, us;
      if (GetProcessTimes (h, &c, &e, &k, &us))
        {
          auto const t = [] (FILETIME f) {return ((quint64 (f.dwHighDateTime) << 32) | f.dwLowDateTime) / 1e7;};
          u.cpuSeconds = t (k) + t (us);
        }
      CloseHandle (h);
      return true;
    }
  }

  QList<ProcessUsage> measureProcesses ()
  {
    QList<ProcessUsage> out;
    DWORD const me = GetCurrentProcessId ();
    HANDLE snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return out;
    PROCESSENTRY32W e {};
    e.dwSize = sizeof e;
    QList<ProcessUsage> children;
    for (bool ok = Process32FirstW (snap, &e); ok; ok = Process32NextW (snap, &e))
      {
        if (e.th32ProcessID != me && e.th32ParentProcessID != me) continue;
        ProcessUsage u;
        u.pid = e.th32ProcessID;
        u.name = QString::fromWCharArray (e.szExeFile);
        u.threads = int (e.cntThreads);
        fill (e.th32ProcessID, u);
        if (e.th32ProcessID == me) out.prepend (u);
        else children << u;
      }
    CloseHandle (snap);
    return out + children;
  }
#else
  namespace
  {
    bool fill (qint64 pid, ProcessUsage & u, qint64 * ppid = nullptr)
    {
      QFile st {QString {"/proc/%1/stat"}.arg (pid)};
      if (!st.open (QIODevice::ReadOnly)) return false;
      auto const line = QString::fromLatin1 (st.readAll ());
      auto const close = line.lastIndexOf (')');
      u.name = line.mid (line.indexOf ('(') + 1, close - line.indexOf ('(') - 1);
      auto const f = line.mid (close + 2).split (' ');
      if (f.size () < 22) return false;
      if (ppid) *ppid = f[1].toLongLong ();
      double const hz = sysconf (_SC_CLK_TCK);
      u.cpuSeconds = (f[11].toDouble () + f[12].toDouble ()) / hz;
      u.threads = f[17].toInt ();
      u.commitMB = f[20].toDouble () / 1048576.0;
      u.ramMB = f[21].toDouble () * sysconf (_SC_PAGESIZE) / 1048576.0;
      u.pid = pid;
      // IC8TEM-Claude (4/12, T1 misura): picchi da /proc/<pid>/status (VmHWM, VmPeak), in kB
      QFile status {QString {"/proc/%1/status"}.arg (pid)};
      if (status.open (QIODevice::ReadOnly))
        {
          for (auto const& l : QString::fromLatin1 (status.readAll ()).split ('\n'))
            {
              auto const kB = l.section (':', 1).simplified ().section (' ', 0, 0).toDouble () / 1024.0;
              if (l.startsWith ("VmHWM:")) u.peakRamMB = kB;
              else if (l.startsWith ("VmPeak:")) u.peakCommitMB = kB;
            }
        }
      return true;
    }
  }

  QList<ProcessUsage> measureProcesses ()
  {
    QList<ProcessUsage> out;
    qint64 const me = QCoreApplication::applicationPid ();
    ProcessUsage self;
    if (fill (me, self)) out << self;
    for (auto const& d : QDir {"/proc"}.entryList (QDir::Dirs | QDir::NoDotAndDotDot))
      {
        bool ok {false};
        auto const pid = d.toLongLong (&ok);
        if (!ok || pid == me) continue;
        ProcessUsage u;
        qint64 parent {0};
        if (fill (pid, u, &parent) && parent == me) out << u;
      }
    return out;
  }
#endif
}
