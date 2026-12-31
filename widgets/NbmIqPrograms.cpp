// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voci 639-641: MAP65 e QMAP su questo PC, vedi NbmIqPrograms.hpp
#include "NbmIqPrograms.hpp"

#include <QDir>
#include <QLockFile>
#include <QProcess>
#include <QStandardPaths>
#if defined (Q_OS_WIN)
#include <iterator>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <tlhelp32.h>
#else
#include <QUdpSocket>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace nbm
{
  namespace iqprograms
  {
#if defined (Q_OS_WIN)
    namespace
    {
      // c'e' una riga di quella porta che va bene a good
      template<typename Table, typename Get, typename Good> bool inTable (Get get, int port, Good good)
      {
        ULONG size {0};
        std::vector<char> room;
        DWORD result = get (nullptr, &size, FALSE);
        while (result == ERROR_INSUFFICIENT_BUFFER)
          {
            room.resize (size += 4096);
            result = get (reinterpret_cast<Table *> (room.data ()), &size, FALSE);
          }
        if (result != NO_ERROR || room.empty ()) return false;
        auto const& table = *reinterpret_cast<Table const *> (room.data ());
        for (DWORD i = 0; i < table.dwNumEntries; ++i)
          if (::ntohs (u_short (table.table[i].dwLocalPort)) == port && good (table.table[i])) return true;
        return false;
      }

      // nome del file, senza cartella e senza .exe
      QString programName (DWORD pid)
      {
        QString name;
        if (HANDLE const process = ::OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid))
          {
            wchar_t path[1024];
            DWORD n = DWORD (std::size (path));
            if (::QueryFullProcessImageNameW (process, 0, path, &n)) name = QString::fromWCharArray (path, int (n));
            ::CloseHandle (process);
          }
        // un servizio o il programma di un altro utente non si apre: il nome lo da' l'elenco dei processi, che costa di piu'
        // (12 ms con 600 processi, contro 0,3)
        HANDLE const all = name.isEmpty () ? ::CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0) : INVALID_HANDLE_VALUE;
        if (all != INVALID_HANDLE_VALUE)
          {
            PROCESSENTRY32W e {};
            e.dwSize = sizeof e;
            for (BOOL ok = ::Process32FirstW (all, &e); ok && name.isEmpty (); ok = ::Process32NextW (all, &e))
              if (e.th32ProcessID == pid) name = QString::fromWCharArray (e.szExeFile);
            ::CloseHandle (all);
          }
        name.remove (0, name.lastIndexOf ('\\') + 1);
        return name.endsWith (QLatin1String (".exe"), Qt::CaseInsensitive) ? name.chopped (4) : name;
      }
    }
#endif

    // MAP65 e QMAP aprono la loro porta appena partiti: se e' in uso sono gia' aperti. Su Windows si legge l'elenco delle porte
    // (1 ms) invece di provare ad aprirla: aprendola compare la domanda del firewall per NBMODES, col PC carico ci si ferma fino
    // a 300 ms (misurato il 22/12) e, se capita mentre MAP65 parte, e' lui a trovarla occupata
    bool portBusy (int port)
    {
#if defined (Q_OS_WIN)
      auto const anyone = [] (auto const&) {return true;};
      return inTable<MIB_UDPTABLE> (::GetUdpTable, port, anyone) || inTable<MIB_UDP6TABLE> (::GetUdp6Table, port, anyone);
#else
      QUdpSocket socket;
      return !socket.bind (quint16 (port), QUdpSocket::DontShareAddress);
#endif
    }

    // Per aprire il ricevitore una porta occupata non basta: 50004 e 50005 stanno fra quelle che Windows da' a caso a qualunque
    // programma. Il nome si cerca solo a porta occupata: questa si chiama ogni 2 s, anche su PC vecchi
    bool portOwnedBy (int port, QStringList const& programs)
    {
#if defined (Q_OS_WIN)
      auto const table = [] (ULONG family) {
          return [family] (void * rows, ULONG * size, BOOL sorted) {
              return ::GetExtendedUdpTable (rows, size, sorted, family, UDP_TABLE_OWNER_PID, 0);
            };
        };
      auto const theirs = [&programs] (auto const& row) {return programs.contains (programName (row.dwOwningPid), Qt::CaseInsensitive);};
      return inTable<MIB_UDPTABLE_OWNER_PID> (table (AF_INET), port, theirs)
        || inTable<MIB_UDP6TABLE_OWNER_PID> (table (AF_INET6), port, theirs);
#else
      Q_UNUSED (programs);
      return portBusy (port);
#endif
    }

    bool map65Running (wchar_t const * mapping)
    {
#if defined (Q_OS_WIN)
      HANDLE const block = ::OpenFileMappingW (FILE_MAP_READ, FALSE, mapping);
      if (!block) return ::GetLastError () == ERROR_ACCESS_DENIED;   // c'e', ma di un MAP65 aperto come amministratore
      ::CloseHandle (block);
      return true;
#else
      Q_UNUSED (mapping);
      return false;
#endif
    }

    QString startingFile (char const * program)
    {
      return QDir {QDir::tempPath ()}.filePath (QStringLiteral ("nbmodes-%1%2-starting.lock").arg (QLatin1String {program}, QLatin1String {QStandardPaths::isTestModeEnabled () ? "-test" : ""}));
    }
    QString startingFile (bool qmap) {return startingFile (qmap ? "qmap" : "map65");}

    bool starting (char const * program)
    {
      QLockFile file {startingFile (program)};
      file.setStaleLockTime (0);               // non scade: vale finche' vive il programma
      return !file.tryLock (0) && file.error () == QLockFile::LockFailedError;
    }
    bool starting (bool qmap) {return starting (qmap ? "qmap" : "map65");}

    // Con QProcess::startDetached da solo il programma si tiene aperto tutto quello che eredita. Linux: la porta della radio, che
    // staccata e riattaccata cambia nome (ttyUSB1) e NBMODES non la ritrova. Windows: NBMODES-verbose.log, che non si archivia
    bool launch (QString const& program, QStringList const& args)
    {
#if defined (Q_OS_WIN)
      QProcess p;
      p.setProgram (program);
      p.setArguments (args);
      p.setCreateProcessArgumentsModifier ([] (QProcess::CreateProcessArguments * a) {
          a->inheritHandles = false;
          a->startupInfo->dwFlags &= ~STARTF_USESTDHANDLES;
        });
      return p.startDetached ();
#else
      for (int fd = 3; fd < 1024; ++fd)
        if (::isatty (fd)) ::fcntl (fd, F_SETFD, ::fcntl (fd, F_GETFD) | FD_CLOEXEC);
      return QProcess::startDetached (program, args);
#endif
    }
  }
}
