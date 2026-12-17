// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce MSHV 230): rapporto di crash (vedi NbmCrashReport.hpp). Solo API presenti da Windows XP/7:
// SetUnhandledExceptionFilter, GetModuleHandleExW, CreateThread, MiniDumpWriteDump presa da dbghelp.dll con
// GetProcAddress (nessun collegamento a dbghelp in compilazione: se manca, il testo si scrive lo stesso).
// Dopo la revisione avversaria:
// - il lavoro si fa in un thread di servizio con la sua pila (256 KB): con la pila esaurita (EXCEPTION_STACK_OVERFLOW)
//   il gestore sul thread caduto non ha spazio per LoadLibrary/MiniDumpWriteDump e il processo spariva senza nulla;
// - prima il testo, chiuso su disco, poi il minidump (la parte fragile): se il dump cade o si blocca il testo c'e';
// - anche con abort (std::terminate, eccezione C++ non presa) si scrive il minidump con le pile dei thread;
// - un secondo thread che cade mentre il primo scrive aspetta, invece di far chiudere il processo a meta' rapporto;
// - il filtro installato prima (CRT di mingw) si chiama ancora dopo il rapporto.
#include "NbmCrashReport.hpp"
#include "NbmLazyAlloc.hpp"   // voce 481 A9: nbm::kLazyCommitFailed

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

#include <algorithm>
#include <cstring>

#include <csignal>
#include <cstdio>
#include <cwchar>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dbghelp.h>
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif

namespace nbm
{
  namespace crash
  {
    namespace
    {
      // copie fisse preparate a install: nel gestore niente Qt, niente allocazioni. I buffer sono statici (un solo
      // rapporto per processo: g_once), non sulla pila del thread caduto
      wchar_t g_dir[MAX_PATH] {};
      char g_version[64] {};
      volatile long g_once {0};

#ifdef Q_OS_WIN
      wchar_t g_base[MAX_PATH + 64];
      wchar_t g_path[MAX_PATH + 72];
      char g_line[1024];
      char g_name[MAX_PATH];
      EXCEPTION_POINTERS * g_ep {nullptr};
      char const * g_what {nullptr};
      DWORD g_thread {0};
      LPTOP_LEVEL_EXCEPTION_FILTER g_previous {nullptr};

      void writeAll (HANDLE h, char const * s)
      {
        DWORD w = 0;
        WriteFile (h, s, DWORD (std::strlen (s)), &w, nullptr);
      }

      void writeText (SYSTEMTIME const& st)
      {
        _snwprintf (g_path, MAX_PATH + 71, L"%ls.txt", g_base);
        g_path[MAX_PATH + 71] = 0;
        HANDLE f = CreateFileW (g_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) return;
        std::snprintf (g_line, sizeof g_line, "NBMODES-IC8TEM %s - rapporto di crash\r\nora UTC: %04u-%02u-%02u %02u:%02u:%02u\r\n",
                       g_version, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        writeAll (f, g_line);
        if (g_ep && g_ep->ExceptionRecord)
          {
            void * addr = g_ep->ExceptionRecord->ExceptionAddress;
            std::snprintf (g_line, sizeof g_line, "eccezione: 0x%08lX all'indirizzo %p\r\n",
                           static_cast<unsigned long> (g_ep->ExceptionRecord->ExceptionCode), addr);
            writeAll (f, g_line);
            // IC8TEM-Claude (17/12, voce 481 A9): sollevata dal gestore delle aree audio (DecDataMutex.cpp)
            if (g_ep->ExceptionRecord->ExceptionCode == nbm::kLazyCommitFailed)
              writeAll (f, "memoria impegnata esaurita: Windows non ha dato altra memoria alle aree audio (voce 481)\r\n");
            HMODULE mod = nullptr;
            if (GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                    reinterpret_cast<LPCWSTR> (addr), &mod) && mod)
              {
                g_name[0] = 0;
                GetModuleFileNameA (mod, g_name, MAX_PATH);
                // solo il nome del file del modulo: il percorso contiene il nome dell'utente
                char const * shortName = g_name;
                for (char const * p = g_name; *p; ++p) if (*p == '\\' || *p == '/') shortName = p + 1;
                std::snprintf (g_line, sizeof g_line, "modulo: %s + 0x%llX\r\n", shortName,
                               static_cast<unsigned long long> (reinterpret_cast<char *> (addr) - reinterpret_cast<char *> (mod)));
                writeAll (f, g_line);
              }
          }
        if (g_what)
          {
            std::snprintf (g_line, sizeof g_line, "segnale: %s\r\n", g_what);
            writeAll (f, g_line);
          }
        FlushFileBuffers (f);
        CloseHandle (f);
      }

      void writeDump ()
      {
        HMODULE dbg = LoadLibraryW (L"dbghelp.dll");
        if (!dbg) return;
        typedef BOOL (WINAPI * Fn) (HANDLE, DWORD, HANDLE, MINIDUMP_TYPE, PMINIDUMP_EXCEPTION_INFORMATION,
                                    PMINIDUMP_USER_STREAM_INFORMATION, PMINIDUMP_CALLBACK_INFORMATION);
        auto fn = reinterpret_cast<Fn> (reinterpret_cast<void *> (GetProcAddress (dbg, "MiniDumpWriteDump")));
        if (!fn) return;
        _snwprintf (g_path, MAX_PATH + 71, L"%ls.dmp", g_base);
        g_path[MAX_PATH + 71] = 0;
        HANDLE f = CreateFileW (g_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) return;
        // minidump piccolo (MiniDumpNormal: pile dei thread e moduli). Con abort non c'e' un'eccezione: le pile bastano
        MINIDUMP_EXCEPTION_INFORMATION mei;
        mei.ThreadId = g_thread;
        mei.ExceptionPointers = g_ep;
        mei.ClientPointers = FALSE;
        fn (GetCurrentProcess (), GetCurrentProcessId (), f, MiniDumpNormal, g_ep ? &mei : nullptr, nullptr, nullptr);
        CloseHandle (f);
      }

      DWORD WINAPI worker (LPVOID)
      {
        SYSTEMTIME st;
        GetSystemTime (&st);
        _snwprintf (g_base, MAX_PATH + 63, L"%ls\\crash-%04u%02u%02u-%02u%02u%02u", g_dir, st.wYear, st.wMonth, st.wDay,
                    st.wHour, st.wMinute, st.wSecond);
        g_base[MAX_PATH + 63] = 0;
        writeText (st);   // prima il testo, poi la parte fragile
        writeDump ();
        return 0;
      }

      void report (EXCEPTION_POINTERS * ep, char const * what)
      {
        if (InterlockedExchange (&g_once, 1))
          {
            Sleep (INFINITE);   // un altro thread sta gia' scrivendo il rapporto: non chiudere il processo a meta'
            return;
          }
        g_ep = ep;
        g_what = what;
        g_thread = GetCurrentThreadId ();
        // thread di servizio con una pila sua; se non parte (memoria finita) si prova sul thread caduto
        HANDLE h = CreateThread (nullptr, 256 * 1024, worker, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
        if (h)
          {
            WaitForSingleObject (h, 60000);
            CloseHandle (h);
          }
        else worker (nullptr);
      }

      LONG WINAPI onException (EXCEPTION_POINTERS * ep)
      {
        report (ep, nullptr);
        if (g_previous) return g_previous (ep);   // poi chi c'era prima (CRT), poi Windows come sempre
        return EXCEPTION_CONTINUE_SEARCH;
      }

      void onAbort (int)
      {
        report (nullptr, "SIGABRT (abort: std::terminate, eccezione C++ non gestita o assert)");
        std::signal (SIGABRT, SIG_DFL);
        std::raise (SIGABRT);
      }
#endif
    }

    void install (QString const& dir, QString const& version)
    {
      QDir {}.mkpath (dir);
      auto const native = QDir::toNativeSeparators (QDir {dir}.absolutePath ());
      int const n = std::min (int (native.size ()), int (MAX_PATH) - 1);
      native.left (n).toWCharArray (g_dir);
      g_dir[n] = 0;
      auto const v = version.toLatin1 ().left (int (sizeof g_version) - 1);
      std::memcpy (g_version, v.constData (), size_t (v.size ()));
      g_version[v.size ()] = 0;
#ifdef Q_OS_WIN
      g_previous = SetUnhandledExceptionFilter (onException);
      if (g_previous == onException) g_previous = nullptr;
      std::signal (SIGABRT, onAbort);
#endif
    }

    QStringList tailLines (QByteArray const& text, int n)
    {
      QStringList out;
      auto lines = QString::fromUtf8 (text).split (QRegularExpression {QStringLiteral ("\r?\n")});
      while (!lines.isEmpty () && lines.last ().trimmed ().isEmpty ()) lines.removeLast ();
      for (int i = std::max (0, int (lines.size ()) - n); i < lines.size (); ++i) out << lines.at (i);
      return out;
    }

    QStringList & finalizedAtStart ()
    {
      static QStringList l;
      return l;
    }

    QStringList finalizePending (QString const& dir, QString const& verboseLog, int lines)
    {
      QStringList done;
      QDir const d {dir};
      if (!d.exists ()) return done;
      // da completare: i .txt senza la marca. Le righe del registro valgono solo per il piu' recente (nome con data e
      // ora): un rapporto piu' vecchio rimasto in sospeso (avvio con una versione senza la voce) non le riceve
      QStringList pending;
      auto const names = d.entryList ({QStringLiteral ("crash-*.txt")}, QDir::Files, QDir::Name);
      for (auto const& name : names)
        {
          QFile f {d.absoluteFilePath (name)};
          if (f.open (QIODevice::ReadOnly) && !f.readAll ().contains (verboseMarker ().toUtf8 ())) pending << name;
        }
      for (auto const& name : pending)
        {
          QFile f {d.absoluteFilePath (name)};
          if (!f.open (QIODevice::ReadWrite | QIODevice::Append)) continue;
          QByteArray add = "\r\n" + verboseMarker ().toUtf8 () + "\r\n";
          if (name == pending.last ())
            {
              QFile v {verboseLog};
              if (v.open (QIODevice::ReadOnly))
                {
                  qint64 const want = 96 * 1024;   // bastano per 48 righe anche lunghe
                  if (v.size () > want) v.seek (v.size () - want);
                  for (auto const& l : tailLines (v.readAll (), lines)) add += l.toUtf8 () + "\r\n";
                }
              else add += "(registro verboso non trovato)\r\n";
            }
          else add += "(registro verboso gia' passato a un avvio successivo)\r\n";
          f.write (add);
          done << d.absoluteFilePath (name);
        }
      // si tengono gli ultimi 10 minidump (qualche MB ciascuno)
      auto dumps = d.entryList ({QStringLiteral ("crash-*.dmp")}, QDir::Files, QDir::Name);
      while (dumps.size () > 10) QFile::remove (d.absoluteFilePath (dumps.takeFirst ()));
      finalizedAtStart () = done;
      return done;
    }
  }
}
