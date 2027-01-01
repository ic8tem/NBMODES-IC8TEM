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
#include "../Transceiver/NbmPttGuardPlan.hpp"   // voce 926: PTT acceso?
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
#else
// IC8TEM-Claude (19/12, voce 543, IK0LYL su macOS 10.15: «il programma è terminato all'improvviso», nessuna traccia):
// gestore dei segnali per macOS e Linux. Nel gestore solo chiamate sicure nei segnali (open, write, fsync, close, time)
// piu' backtrace/backtrace_symbols_fd (execinfo, macOS 10.5+ e glibc; preparata a install perche' non allochi al crash).
// Pila di riserva (sigaltstack) per il thread principale: con la pila esaurita il gestore ha ancora dove girare. Dopo
// il testo si rimette il gestore di prima (di solito quello di serie) e si ritorna: l'istruzione che e' caduta ricade e
// macOS scrive il suo rapporto in ~/Library/Logs/DiagnosticReports come sempre (con abort, abort stesso rilancia).
#include <atomic>
#include <cstdint>
#include <ctime>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <unistd.h>
#if defined (__has_include)
#  if __has_include (<execinfo.h>)
#    include <execinfo.h>
#    define NBM_CRASH_BACKTRACE 1
#  endif
#endif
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
      // rapporto per processo: g_once su Windows, g_owner su Mac e Linux), non sulla pila del thread caduto
      wchar_t g_dir[MAX_PATH] {};
      char g_version[64] {};
      // voce 551: testo dell'eccezione C++ che sta per chiudere il programma (noteException), riportato nel rapporto
      char g_exception[512] {};

#ifdef Q_OS_WIN
      volatile long g_once {0};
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
        if (g_exception[0])   // voce 551
          {
            std::snprintf (g_line, sizeof g_line, "eccezione C++ nel ciclo degli eventi: %s\r\n", g_exception);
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
        // IC8TEM-Claude (1/1/2027, voce 926): caduto col PTT acceso. La finestra «ha smesso di funzionare» terrebbe vivo il processo
        // finche' qualcuno la chiude, e il guardiano toglie il PTT solo a processo finito. In ricezione resta tutto come prima
        if (pttguard::armed ()) noDialogFromNow ();
        if (g_previous) return g_previous (ep);   // poi chi c'era prima (CRT), poi Windows come sempre
        return EXCEPTION_CONTINUE_SEARCH;
      }

      void onAbort (int)
      {
        report (nullptr, "SIGABRT (abort: std::terminate, eccezione C++ non gestita o assert)");
        std::signal (SIGABRT, SIG_DFL);
        std::raise (SIGABRT);
      }
#else
      char g_dirUtf8[1024] {};
      char g_path[1100] {};
      // IC8TEM-Claude (22/12, voce 551, revisione avversaria): thread che sta scrivendo il rapporto (0 = nessuno)
      std::atomic<std::uintptr_t> g_owner {0};
      void (* g_inside) () {nullptr};   // solo per le prove (testInsideHandler)
      // IC8TEM-Claude (20/12, voce 551): anche SIGTRAP e SIGSYS. Sui Mac Apple Silicon le trappole di libdispatch,
      // CoreFoundation e libc++ (__builtin_trap = brk) arrivano come SIGTRAP: macOS mostra «chiusura inattesa» ma
      // crash-*.txt non c'era. Per questi due il gestore rilancia sempre il segnale (vedi onSignal).
      int const g_signals[] {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP, SIGSYS};
      struct sigaction g_old[sizeof g_signals / sizeof g_signals[0]];
#ifndef __APPLE__
      alignas (16) char g_altStack[128 * 1024];
#endif
#ifdef NBM_CRASH_BACKTRACE
      void * g_frames[64];
#endif

      void putStr (int fd, char const * s)
      {
        auto const n = std::strlen (s);
        if (n) {auto const w = ::write (fd, s, n); (void) w;}
      }

      // intero senza segno in decimale, con zeri davanti fino a width (niente snprintf nel gestore)
      void putUInt (int fd, unsigned long long v, int width = 0)
      {
        char b[24];
        int n = 0;
        do {b[n++] = char ('0' + v % 10); v /= 10;} while (v && n < 23);
        while (n < width && n < 23) b[n++] = '0';
        char r[24];
        for (int i = 0; i < n; ++i) r[i] = b[n - 1 - i];
        r[n] = 0;
        putStr (fd, r);
      }

      void putHex (int fd, std::uintptr_t v)
      {
        char r[2 + 2 * sizeof v + 1];
        int n = 0;
        r[n++] = '0';
        r[n++] = 'x';
        bool started = false;
        for (int s = int (sizeof v * 8) - 4; s >= 0; s -= 4)
          {
            unsigned const d = unsigned ((v >> s) & 0xF);
            if (!d && !started && s) continue;
            started = true;
            r[n++] = "0123456789abcdef"[d];
          }
        r[n] = 0;
        putStr (fd, r);
      }

      // giorno civile da giorni dal 1970-01-01 (algoritmo di H. Hinnant, solo aritmetica)
      void civil (long long z, long long& y, unsigned& m, unsigned& d)
      {
        z += 719468;
        long long const era = (z >= 0 ? z : z - 146096) / 146097;
        unsigned const doe = unsigned (z - era * 146097);
        unsigned const yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        unsigned const doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        unsigned const mp = (5 * doy + 2) / 153;
        d = doy - (153 * mp + 2) / 5 + 1;
        m = mp < 10 ? mp + 3 : mp - 9;
        y = (long long) yoe + era * 400 + (m <= 2 ? 1 : 0);
      }

      char const * signalName (int sig)
      {
        switch (sig)
          {
          case SIGSEGV: return "SIGSEGV (accesso a memoria non valida)";
          case SIGBUS: return "SIGBUS (accesso a memoria non valido o non allineato)";
          case SIGILL: return "SIGILL (istruzione non valida)";
          case SIGFPE: return "SIGFPE (errore aritmetico)";
          case SIGABRT: return "SIGABRT (abort: std::terminate, eccezione C++ non gestita o assert)";
          case SIGTRAP: return "SIGTRAP (trappola: controllo interno di una libreria di sistema o __builtin_trap)";
          case SIGSYS: return "SIGSYS (chiamata di sistema non valida)";
          default: return "segnale";
          }
      }

      // percorso «<dir>/crash-AAAAMMGG-hhmmss.txt» in g_path, carattere per carattere
      void buildPath (long long y, unsigned mo, unsigned d, unsigned h, unsigned mi, unsigned s)
      {
        std::size_t n = 0;
        auto add = [&n] (char c) {if (n + 1 < sizeof g_path) g_path[n++] = c;};
        for (char const * p = g_dirUtf8; *p; ++p) add (*p);
        for (char const * p = "/crash-"; *p; ++p) add (*p);
        auto num = [&add] (unsigned long long v, int w) {
            char b[24];
            int k = 0;
            do {b[k++] = char ('0' + v % 10); v /= 10;} while (v && k < 23);
            while (k < w) b[k++] = '0';
            while (k) add (b[--k]);
          };
        num ((unsigned long long) (y < 0 ? 0 : y), 4); num (mo, 2); num (d, 2);
        add ('-');
        num (h, 2); num (mi, 2); num (s, 2);
        for (char const * p = ".txt"; *p; ++p) add (*p);
        g_path[n] = 0;
      }

      std::uintptr_t currentThread ()
      {
        pthread_t const t = pthread_self ();   // puntatore sul Mac, intero su Linux
        std::uintptr_t v {0};
        std::memcpy (&v, &t, std::min (sizeof v, sizeof t));
        return v;
      }

      // SIGTRAP e SIGSYS non si ripetono da soli ritornando dal gestore: si rilanciano (22/12: nei thread di libdispatch
      // raise puo' fallire, allora il segnale va a tutto il processo)
      void raiseAgain (int sig)
      {
        if (raise (sig) != 0) kill (getpid (), sig);
      }

      void onSignal (int sig, siginfo_t * info, void *)
      {
        auto const me = currentThread ();
        std::uintptr_t owner {0};
        if (!g_owner.compare_exchange_strong (owner, me))
          {
            // IC8TEM-Claude (22/12, voce 551, revisione avversaria): guasto dentro questo gestore, nello stesso thread
            // (pila quasi finita, memoria rovinata). Niente secondo rapporto: azione di serie e il processo si chiude
            if (owner == me)
              {
                ::signal (sig, SIG_DFL);
                if (sig == SIGTRAP || sig == SIGSYS || sig == SIGABRT) raiseAgain (sig);
                return;   // l'istruzione si ripete, senza gestore
              }
            for (;;) pause ();   // un altro thread sta gia' scrivendo il rapporto: non chiudere il processo a meta'
          }
#ifdef __APPLE__
        // IC8TEM-Claude (22/12, voce 551, revisione avversaria): se il gestore stesso ha un guasto, Linux chiude il
        // processo anche a segnale bloccato; macOS lo lascia in attesa e ripete la stessa istruzione senza fine (finestra
        // ferma, CPU al 100%, nessun rapporto). Mentre si scrive, quindi, i segnali di crash restano aperti: li blocca
        // sa_mask, e abort () li blocca tutti prima di mandare SIGABRT. Alla fine si rimette la maschera di prima
        sigset_t crashSignals, maskBefore;
        sigemptyset (&crashSignals);
        for (auto const s : g_signals) sigaddset (&crashSignals, s);
        pthread_sigmask (SIG_UNBLOCK, &crashSignals, &maskBefore);
#endif
        if (g_inside) g_inside ();
        long long const t = (long long) std::time (nullptr);
        long long const days = t >= 0 ? t / 86400 : (t - 86399) / 86400;
        long long const secs = t - days * 86400;
        long long y; unsigned mo, d;
        civil (days, y, mo, d);
        unsigned const h = unsigned (secs / 3600), mi = unsigned (secs % 3600 / 60), s = unsigned (secs % 60);
        buildPath (y, mo, d, h, mi, s);
        int const fd = ::open (g_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0)
          {
            putStr (fd, "NBMODES-IC8TEM "); putStr (fd, g_version); putStr (fd, " - rapporto di crash\n");
            putStr (fd, "ora UTC: ");
            putUInt (fd, (unsigned long long) (y < 0 ? 0 : y), 4); putStr (fd, "-"); putUInt (fd, mo, 2); putStr (fd, "-");
            putUInt (fd, d, 2); putStr (fd, " "); putUInt (fd, h, 2); putStr (fd, ":"); putUInt (fd, mi, 2);
            putStr (fd, ":"); putUInt (fd, s, 2); putStr (fd, "\n");
            putStr (fd, "segnale: "); putStr (fd, signalName (sig)); putStr (fd, " n. "); putUInt (fd, unsigned (sig));
            putStr (fd, "\n");
            if (g_exception[0])   // voce 551: l'eccezione che ha portato ad abort
              {
                putStr (fd, "eccezione C++ nel ciclo degli eventi: "); putStr (fd, g_exception); putStr (fd, "\n");
              }
            if (info && sig != SIGABRT)
              {
                putStr (fd, "indirizzo: "); putHex (fd, reinterpret_cast<std::uintptr_t> (info->si_addr));
                putStr (fd, " codice "); putUInt (fd, (unsigned long long) (info->si_code < 0 ? 0 : info->si_code));
                putStr (fd, "\n");
              }
#ifdef NBM_CRASH_BACKTRACE
            putStr (fd, "pila del thread caduto (i nomi sono quelli esportati: gli indirizzi si leggono con atos/addr2line):\n");
            int const frames = backtrace (g_frames, int (sizeof g_frames / sizeof g_frames[0]));
            backtrace_symbols_fd (g_frames, frames, fd);
#endif
            ::fsync (fd);
            ::close (fd);
          }
#ifdef __APPLE__
        pthread_sigmask (SIG_SETMASK, &maskBefore, nullptr);
#endif
        // il gestore di prima (di serie: chiusura con il rapporto di macOS); un «ignora» diventerebbe un giro infinito
        for (std::size_t i = 0; i < sizeof g_signals / sizeof g_signals[0]; ++i)
          if (g_signals[i] == sig)
            {
              struct sigaction a = g_old[i];
              if (!(a.sa_flags & SA_SIGINFO) && a.sa_handler == SIG_IGN) a.sa_handler = SIG_DFL;
              sigaction (sig, &a, nullptr);
            }
        // segnale mandato da fuori (kill) invece che dal processore: si rilancia, altrimenti il processo andrebbe avanti
        // (revisione: kill, tgkill/pthread_kill, sigqueue; su macOS SI_USER..SI_MESGQ o 0; i guasti veri hanno codici > 0)
        if (info)
          {
            int const code = info->si_code;
#ifdef __APPLE__
            bool const external = code == 0 || (code >= SI_USER && code <= SI_MESGQ);
#else
            bool const external = code <= 0;
#endif
            if (external) raise (sig);
            // IC8TEM-Claude (20/12, voce 551, revisione avversaria): SIGTRAP e SIGSYS non si ripetono da soli
            // ritornando (int3 su Intel lascia il PC dopo l'istruzione, SIGSYS fa solo fallire la chiamata con
            // ENOSYS): si rilanciano sempre, cosi' il processo si chiude come senza gestore
            else if (sig == SIGTRAP || sig == SIGSYS) raiseAgain (sig);
          }
        else if (sig == SIGTRAP || sig == SIGSYS) raiseAgain (sig);
      }
#endif
    }

    void noDialogFromNow ()
    {
#ifdef Q_OS_WIN
      // il gestore onException gira comunque: Windows guarda SEM_NOGPFAULTERRORBOX solo dopo
      SetErrorMode (SetErrorMode (0) | SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
    }

    void noteException (char const * what)
    {
      // copia limitata senza allocazioni (si chiama mentre il programma sta per chiudersi)
      std::size_t n = 0;
      if (what)
        for (; what[n] && n + 1 < sizeof g_exception; ++n) g_exception[n] = what[n];
      g_exception[n] = 0;
#ifndef Q_OS_WIN
      // anche su stderr (visibile se NBMODES e' avviato dal Terminale); write e' sicuro anche qui
      putStr (2, "NBMODES: eccezione C++ nel ciclo degli eventi: ");
      putStr (2, g_exception);
      putStr (2, "\n");
#endif
    }

    char const * notedException ()
    {
      return g_exception;
    }

    void testInsideHandler (void (* f) ())
    {
#ifndef Q_OS_WIN
      g_inside = f;
#else
      (void) f;
#endif
    }

    void ignoreBrokenPipe ()
    {
#ifndef Q_OS_WIN
      ::signal (SIGPIPE, SIG_IGN);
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
#else
      {
        auto const utf8 = QFile::encodeName (QDir {dir}.absolutePath ());
        auto const n = std::min (int (utf8.size ()), int (sizeof g_dirUtf8) - 1);
        std::memcpy (g_dirUtf8, utf8.constData (), size_t (n));
        g_dirUtf8[n] = 0;
      }
#ifdef NBM_CRASH_BACKTRACE
      {
        void * warm[2];
        backtrace (warm, 2);   // la prima chiamata carica cio' che serve (su glibc puo' allocare): qui, non al crash
      }
#endif
#ifndef __APPLE__
      // pila di riserva solo fuori dal Mac (revisione): su macOS backtrace si ferma se il frame non sta nella pila del
      // thread, e dalla pila di riserva non stamperebbe niente; il .crash di macOS ha comunque la pila intera
      stack_t ss {};
      ss.ss_sp = g_altStack;
      ss.ss_size = sizeof g_altStack;
      ss.ss_flags = 0;
      sigaltstack (&ss, nullptr);
#endif
      for (std::size_t i = 0; i < sizeof g_signals / sizeof g_signals[0]; ++i)
        {
          struct sigaction a {};
          a.sa_sigaction = onSignal;
          // revisione: gli altri segnali di crash bloccati durante il gestore; un guasto dentro il gestore stesso chiude il
          // processo con l'azione di serie invece di aspettare per sempre in pause () (su Linux da solo; su macOS perche'
          // onSignal riapre i segnali e riconosce il proprio thread)
          sigemptyset (&a.sa_mask);
          for (auto const other : g_signals) sigaddset (&a.sa_mask, other);
#ifdef __APPLE__
          a.sa_flags = SA_SIGINFO;
#else
          a.sa_flags = SA_SIGINFO | SA_ONSTACK;
#endif
          sigaction (g_signals[i], &a, &g_old[i]);
        }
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
