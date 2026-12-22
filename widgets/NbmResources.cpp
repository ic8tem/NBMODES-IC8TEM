// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmResources.hpp"
#include "NbmMacMemory.hpp"   // IC8TEM-Claude (20/12, voce 551)

#include <algorithm>

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QThread>

#include "Logger.hpp"

#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#else
#include <unistd.h>
#ifdef Q_OS_MACOS
#include <mach/mach.h>
#include <sys/sysctl.h>
#endif
#endif

namespace nbm
{
  // IC8TEM-Claude (20/12, voce 551): memoria sul Mac, vedi NbmMacMemory.hpp
  namespace macmem
  {
    int pressureLevel ()
    {
#ifdef Q_OS_MACOS
      int level = 0;
      size_t size = sizeof level;
      if (sysctlbyname ("kern.memorystatus_vm_pressure_level", &level, &size, nullptr, 0) == 0
          && (level == kNormal || level == kWarning || level == kCritical))
        return level;
#endif
      return kUnknown;
    }

    double footprintMB ()
    {
#ifdef Q_OS_MACOS
      task_vm_info_data_t info {};
      mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
      if (task_info (mach_task_self (), TASK_VM_INFO, reinterpret_cast<task_info_t> (&info), &count) == KERN_SUCCESS)
        return double (info.phys_footprint) / 1048576.0;
#endif
      return -1.;
    }
  }

  int cpuCount () {return QThread::idealThreadCount ();}

  // IC8TEM-Claude (4/12, risorse): orologio monotono condiviso, partito alla prima lettura
  qint64 monoMs ()
  {
    static QElapsedTimer const t = [] {QElapsedTimer e; e.start (); return e;} ();
    return t.elapsed ();
  }

  // IC8TEM-Claude (17/12, voce 481, IC8TEM: «abbiamo troppa ram consumata»): memoria impegnata del solo programma, per
  // la guardia della cascata su GPU (NbmGpuLeakGuard.hpp); una chiamata leggera, senza i processi figli
  double ownCommitMB ()
  {
#ifdef Q_OS_WIN
    PROCESS_MEMORY_COUNTERS_EX m {};
    m.cb = sizeof m;
    if (GetProcessMemoryInfo (GetCurrentProcess (), reinterpret_cast<PROCESS_MEMORY_COUNTERS *> (&m), sizeof m))
      return m.PrivateUsage / 1048576.0;
#elif defined (Q_OS_MACOS)
    // IC8TEM-Claude (20/12, voce 551): sul Mac phys_footprint (prima -1: la guardia della cascata su GPU non partiva)
    return nbm::macmem::footprintMB ();
#endif
    return -1.;
  }

  // IC8TEM-Claude (22/12, voce 522)
  QString memoryStepText (double beforeMB, double peakMB, double afterMB, QString const& phase)
  {
    double const top = std::max (peakMB, afterMB);
    if (beforeMB < 0 || afterMB < 0 || top - beforeMB < 50.) return {};
    return QStringLiteral ("MEMORIA: +%1 MB in %2 (tutto il programma: da %3 a %4 MB, alla fine %5 MB)")
      .arg (qRound (top - beforeMB)).arg (phase).arg (qRound (beforeMB)).arg (qRound (top)).arg (qRound (afterMB));
  }

  MemoryStep::MemoryStep (char const * phase)
    : phase_ {phase}
    , before_ {ownCommitMB ()}
    , peak_ {before_}
  {
  }

  MemoryStep::~MemoryStep ()
  {
    try   // anche a memoria finita: da un distruttore non deve uscire niente
      {
        auto const line = text ();
        if (!line.isEmpty ()) LOG_INFO (line.toStdString ());
      }
    catch (...) {}
  }

  void MemoryStep::sample ()
  {
    peak_ = std::max (peak_, ownCommitMB ());
  }

  QString MemoryStep::text () const
  {
    return memoryStepText (before_, peak_, ownCommitMB (), QString::fromUtf8 (phase_));
  }

  QStringList ResourceAlarm::update (ResourceShare const& s)
  {
    QStringList out;
    // IC8TEM-Claude (4/12, risorse): decisione sulla media degli ultimi 60 s, solo a finestra piena
    window_ << s;
    while (window_.size () > kWindow) window_.removeFirst ();
    if (window_.size () < kWindow) return out;
    auto const a = average ();
    auto step = [&out] (bool & on, double v, char const * what) {
        if (v < 0) return;
        // IC8TEM-Claude (4/12, risorse): una cifra decimale (con %.0f 24,6 usciva «25% (sotto il 25%)»)
        if (!on && v >= kOn)
          {
            on = true;
            out << QString::asprintf ("RISORSE ALLARME: %s al %.1f%% del PC in media negli ultimi 60 s (soglia %.0f%%)", what, v, kOn);
          }
        else if (on && v < kOff)
          {
            on = false;
            out << QString::asprintf ("RISORSE rientrato: %s al %.1f%% del PC in media negli ultimi 60 s (sotto il %.0f%%)", what, v, kOff);
          }
      };
    step (ram_, a.ramPct, "RAM");
    step (cpu_, a.cpuPct, "CPU");
    return out;
  }

  ResourceShare ResourceAlarm::average () const
  {
    ResourceShare a;
    if (window_.isEmpty ()) return a;
    double ram = 0, cpu = 0;
    int n = 0;
    for (auto const& s : window_)
      {
        ram += s.ramPct;
        if (s.cpuPct >= 0) {cpu += s.cpuPct; ++n;}
      }
    a.ramPct = ram / window_.size ();
    a.cpuPct = n ? cpu / n : -1;
    return a;
  }

  namespace
  {
    // IC8TEM-Claude (4/12, risorse): gli aiutanti che NBMODES avvia (decoder per periodo, decoder principale,
    // WSPR); il resto dei figli (startDetached di browser e powershell, cmd di user_hardware, SDRangel) non
    // conta nella quota di NBMODES
    bool isHelper (QString const& name)
    {
      static QStringList const helpers {"nbmodes-decoder", "nbmodes-decodium", "nbmodes-wsprd", "jt9", "wsprd"};
      auto n = name.toLower ();
      if (n.endsWith (".exe")) n.chop (4);
      for (auto const& h : helpers)
        if (n == h || (n.size () == 15 && h.startsWith (n)))   // Linux: comm tagliato a 15 caratteri
          return true;
      return false;
    }
  }

#ifdef Q_OS_WIN
  namespace
  {
    HANDLE g_job {nullptr};
    bool g_jobBroken {false};

    void jobOff (char const * why, DWORD err)
    {
      g_jobBroken = true;
      BOOL in = FALSE;
      IsProcessInJob (GetCurrentProcess (), nullptr, &in);
      LOG_INFO ("RISORSE: misura dei decoder senza Job Object (" << why << ", errore " << err
                << (in ? ", NBMODES è già in un Job Object e questo Windows non li annida" : "")
                << "); la CPU dei decoder finiti fra due misure non si vede");
    }

    void assignToJob (qint64 pid)
    {
      if (g_jobBroken || pid <= 0) return;
      if (!g_job)
        {
          g_job = CreateJobObjectW (nullptr, nullptr);   // senza limiti, niente KILL_ON_JOB_CLOSE
          if (!g_job) {jobOff ("creazione non riuscita", GetLastError ()); return;}
        }
      HANDLE h = OpenProcess (PROCESS_SET_QUOTA | PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, DWORD (pid));
      if (!h) return;   // già finito
      if (!AssignProcessToJobObject (g_job, h))
        {
          DWORD const err = GetLastError ();
          DWORD code = 0;
          if (!(GetExitCodeProcess (h, &code) && code != STILL_ACTIVE))   // un decoder già finito non conta
            jobOff ("assegnazione non riuscita", err);
        }
      CloseHandle (h);
    }

    quint64 ticks (FILETIME f) {return (quint64 (f.dwHighDateTime) << 32) | f.dwLowDateTime;}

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
          u.cpuSeconds = (ticks (k) + ticks (us)) / 1e7;
          // IC8TEM-Claude (4/12, risorse): creazione (chiave contro i pid riusati) ed età del processo
          u.created = ticks (c);
          FILETIME now;
          GetSystemTimeAsFileTime (&now);
          u.ageSeconds = ticks (now) > u.created ? (ticks (now) - u.created) / 1e7 : 0;
        }
      if (g_job && !g_jobBroken)
        {
          BOOL in = FALSE;
          u.inJob = IsProcessInJob (h, g_job, &in) && in;
        }
      CloseHandle (h);
      return true;
    }
  }

  void trackChildProcess (QProcess * p)
  {
    if (!p) return;
    QObject::connect (p, &QProcess::started, p, [p] {assignToJob (p->processId ());});
  }

  double jobCpuSeconds ()
  {
    if (g_jobBroken) return -1;
    if (!g_job) return 0;   // nessun decoder ancora avviato
    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION a {};
    if (!QueryInformationJobObject (g_job, JobObjectBasicAccountingInformation, &a, sizeof a, nullptr)) return -1;
    return (a.TotalUserTime.QuadPart + a.TotalKernelTime.QuadPart) / 1e7;
  }

  QList<ProcessUsage> measureProcesses ()
  {
    QList<ProcessUsage> out;
    DWORD const me = GetCurrentProcessId ();
    // IC8TEM-Claude (4/12, risorse): nascita di NBMODES, per scartare i figli «più vecchi» (pid riusato)
    static quint64 const born = [] {
        FILETIME c, e, k, us;
        return GetProcessTimes (GetCurrentProcess (), &c, &e, &k, &us) ? ticks (c) : quint64 (0);
      } ();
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
        if (!fill (e.th32ProcessID, u) && e.th32ProcessID != me) continue;
        if (e.th32ProcessID == me) {out.prepend (u); continue;}
        if (born && u.created && u.created < born) continue;
        if (!u.inJob && !isHelper (u.name)) continue;
        children << u;
      }
    CloseHandle (snap);
    return out + children;
  }

  // IC8TEM-Claude (12/12, voce 397 C8, IC8TEM: «Timer inutili»): l'allarme delle risorse misurava ogni 10 s con la
  // fotografia di TUTTI i processi del PC (CreateToolhelp32Snapshot: centinaia di processi e thread, 1-5 ms su un PC
  // lento). Ora la fotografia completa si fa al massimo ogni 60 s, o subito se nel Job Object dei decoder e' entrato
  // un processo nuovo; in mezzo si rimisurano solo NBMODES e i figli gia' trovati (un OpenProcess ciascuno). Un
  // figlio finito sparisce dalla lista; uno nuovo fuori dal Job Object si vede alla fotografia dopo (al massimo
  // 60 s; l'allarme decide sulla media di 60 s).
  QList<ProcessUsage> measureProcessesLight ()
  {
    static QList<ProcessUsage> cached;
    static QElapsedTimer full;
    static quint64 jobTotal = ~quint64 (0);
    // revisione: senza Job Object (Windows 7 con NBMODES gia' in un job, o creazione fallita) non si sa quando nasce
    // un decoder nuovo: fotografia completa a ogni misura, come prima
    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION a {};
    if (!g_job || g_jobBroken
        || !QueryInformationJobObject (g_job, JobObjectBasicAccountingInformation, &a, sizeof a, nullptr))
      {
        cached.clear ();
        return measureProcesses ();
      }
    quint64 const total = a.TotalProcesses;
    if (cached.isEmpty () || !full.isValid () || full.elapsed () >= 60 * 1000 || total != jobTotal)
      {
        cached = measureProcesses ();
        full.start ();
        jobTotal = total;
        return cached;
      }
    QList<ProcessUsage> out;
    for (auto const& old : cached)
      {
        ProcessUsage u;
        u.pid = old.pid;
        u.name = old.name;
        u.threads = old.threads;
        if (!fill (DWORD (old.pid), u)) continue;    // finito
        if (old.created && u.created != old.created) continue;   // pid riusato da un altro processo
        out << u;
      }
    if (out.isEmpty ()) {cached = measureProcesses (); full.start (); return cached;}
    return out;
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
      // IC8TEM-Claude (4/12, risorse): avvio in tick dall'accensione (chiave contro i pid riusati) ed età
      u.created = f[19].toULongLong ();
      QFile up {"/proc/uptime"};
      if (up.open (QIODevice::ReadOnly))
        u.ageSeconds = std::max (0., QString::fromLatin1 (up.readAll ()).section (' ', 0, 0).toDouble () - u.created / hz);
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

  // IC8TEM-Claude (4/12, risorse): niente Job Object fuori da Windows, si usa la fotografia dei processi
  void trackChildProcess (QProcess *) {}
  double jobCpuSeconds () {return -1;}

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
        // IC8TEM-Claude (4/12, risorse): solo aiutanti di NBMODES nati dopo NBMODES
        if (fill (pid, u, &parent) && parent == me && (!self.created || u.created >= self.created) && isHelper (u.name))
          out << u;
      }
    return out;
  }

  QList<ProcessUsage> measureProcessesLight () {return measureProcesses ();}
#endif
}
