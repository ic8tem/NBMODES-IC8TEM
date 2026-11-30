#include "NbmSysStats.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStorageInfo>
#include <QStringList>
#include <QSysInfo>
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
  QString systemSpecs ()
  {
    QStringList parts;
    QString cpu;
    qint64 ramMb = 0;
    QStringList gpus;
#ifdef Q_OS_WIN
    {
      QSettings r {"HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", QSettings::NativeFormat};
      cpu = r.value ("ProcessorNameString").toString ().simplified ();
    }
    {
      MEMORYSTATUSEX m;
      m.dwLength = sizeof m;
      if (GlobalMemoryStatusEx (&m)) ramMb = qint64 (m.ullTotalPhys / (1024 * 1024));
    }
    {
      QSettings r {"HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}",
                   QSettings::NativeFormat};
      for (auto const& g : r.childGroups ())
        {
          auto const name = r.value (g + "/DriverDesc").toString ().simplified ();
          if (!name.isEmpty () && !gpus.contains (name)) gpus << name;
        }
    }
#else
    {
      QFile f {"/proc/cpuinfo"};
      if (f.open (QIODevice::ReadOnly))
        for (auto const& l : QString::fromLatin1 (f.readAll ()).split ('\n'))
          if (l.startsWith ("model name")) {cpu = l.section (':', 1).simplified (); break;}
    }
    {
      QFile f {"/proc/meminfo"};
      if (f.open (QIODevice::ReadOnly))
        for (auto const& l : QString::fromLatin1 (f.readAll ()).split ('\n'))
          if (l.startsWith ("MemTotal")) {ramMb = l.section (':', 1).simplified ().section (' ', 0, 0).toLongLong () / 1024; break;}
    }
#endif
    parts << QStringLiteral ("CPU %1, %2 thread").arg (cpu.isEmpty () ? QStringLiteral ("?") : cpu).arg (QThread::idealThreadCount ());
    parts << QStringLiteral ("RAM %1 GB").arg (ramMb / 1024.0, 0, 'f', 1);
    for (auto const& v : QStorageInfo::mountedVolumes ())
      {
        if (!v.isValid () || !v.isReady () || v.bytesTotal () < (qint64 (4) << 30)) continue;
        auto const dataDir = QCoreApplication::applicationDirPath ();
        bool const here = dataDir.startsWith (v.rootPath (), Qt::CaseInsensitive);
        parts << QStringLiteral ("disco %1 %2 GB (%3 GB liberi, %4)%5").arg (v.rootPath ())
          .arg (v.bytesTotal () >> 30).arg (v.bytesAvailable () >> 30).arg (QString::fromLatin1 (v.fileSystemType ()))
          .arg (here ? QStringLiteral (" ← programma") : QString {});
      }
    parts << QStringLiteral ("GPU %1").arg (gpus.isEmpty () ? QStringLiteral ("?") : gpus.join (" + "));
    parts << QStringLiteral ("%1 (%2)").arg (QSysInfo::prettyProductName (), QSysInfo::currentCpuArchitecture ());
    return parts.join (" · ");
  }

  bool processStat (qint64 pid, ProcStat& out)
  {
#ifdef Q_OS_WIN
    HANDLE h = pid ? OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, DWORD (pid))
                   : GetCurrentProcess ();
    if (!h) return false;
    FILETIME c, e, k, u;
    bool ok = GetProcessTimes (h, &c, &e, &k, &u);
    if (ok)
      {
        auto tick = [] (FILETIME const& t) {return (quint64 (t.dwHighDateTime) << 32 | t.dwLowDateTime) / 1e7;};
        out.cpuSeconds = tick (k) + tick (u);
      }
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo (h, &pmc, sizeof pmc)) out.ramKb = qint64 (pmc.WorkingSetSize / 1024);
    if (pid) CloseHandle (h);
    return ok;
#else
    QString const base = pid ? QStringLiteral ("/proc/%1/").arg (pid) : QStringLiteral ("/proc/self/");
    QFile st {base + "stat"};
    if (!st.open (QIODevice::ReadOnly)) return false;
    auto const s = QString::fromLatin1 (st.readAll ());
    auto const f = s.mid (s.lastIndexOf (')') + 2).split (' ');
    if (f.size () < 22) return false;
    double const hz = double (sysconf (_SC_CLK_TCK));
    out.cpuSeconds = (f[11].toDouble () + f[12].toDouble ()) / hz;
    out.ramKb = f[21].toLongLong () * (sysconf (_SC_PAGESIZE) / 1024);
    return true;
#endif
  }

  qint64 childProcessNamed (QString const& exeName)
  {
    qint64 const me = QCoreApplication::applicationPid ();
#ifdef Q_OS_WIN
    HANDLE snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof pe;
    qint64 found = 0;
    if (Process32FirstW (snap, &pe))
      do
        {
          if (qint64 (pe.th32ParentProcessID) == me
              && QString::fromWCharArray (pe.szExeFile).compare (exeName, Qt::CaseInsensitive) == 0)
            {found = pe.th32ProcessID; break;}
        }
      while (Process32NextW (snap, &pe));
    CloseHandle (snap);
    return found;
#else
    for (auto const& d : QDir {"/proc"}.entryList (QDir::Dirs | QDir::NoDotAndDotDot))
      {
        bool num = false;
        qint64 const pid = d.toLongLong (&num);
        if (!num) continue;
        QFile st {QStringLiteral ("/proc/%1/stat").arg (pid)};
        if (!st.open (QIODevice::ReadOnly)) continue;
        auto const s = QString::fromLatin1 (st.readAll ());
        auto const name = s.section ('(', 1).section (')', 0, 0);
        auto const f = s.mid (s.lastIndexOf (')') + 2).split (' ');
        if (f.size () > 1 && f[1].toLongLong () == me && exeName.startsWith (name)) return pid;
      }
    return 0;
#endif
  }
}
