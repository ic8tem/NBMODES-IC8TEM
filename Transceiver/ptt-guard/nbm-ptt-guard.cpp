// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 926, IC8TEM: «Sì, nella 1.19»): guardiano del PTT. Lo avvia NBMODES quando apre una radio col PTT
// via CAT; dorme sul processo di NBMODES (nessun controllo a tempo) e finisce con lui. Se NBMODES e' finito col PTT acceso, manda
// alla radio il comando di spegnimento che NBMODES aveva preparato, una volta, e finisce.
//   - mai con NBMODES vivo; mai dopo una chiusura normale (evento «-fine»); mai se un'altra copia ha la stessa radio aperta;
//   - non conosce nessun comando che accende il PTT;
//   - al massimo kActionLimitMs, poi si chiude comunque: non deve tenere la porta ne' bloccare un aggiornamento.
// Solo API di Windows 7, senza Qt e senza finestre: in attesa costa un thread fermo.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <hamlib/rig.h>
#include <cstdio>
#include <cwchar>

#include "Transceiver/NbmPttGuardPlan.hpp"

using namespace nbm::pttguard;

namespace
{
  Shared const * shared;
  Plan plan;                      // copia: da qui in poi non cambia piu'

  void note (char const * what, long code = 0)
  {
    if (!shared->log[0]) return;
    auto const file = CreateFileW (shared->log, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
    if (INVALID_HANDLE_VALUE == file) return;
    SYSTEMTIME t;
    GetSystemTime (&t);
    char line[512];
    int n = std::snprintf (line, sizeof line, "%04d-%02d-%02d %02d:%02d:%02d.%03d UTC  %.150s  %s (%ld)\r\n", t.wYear, t.wMonth,
                           t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, plan.radio, what, code);
    if (n > int (sizeof line) - 1) n = sizeof line - 1;
    DWORD done;
    if (n > 0) WriteFile (file, line, DWORD (n), &done, nullptr);
    CloseHandle (file);
  }

  void name (wchar_t * to, std::size_t room, wchar_t const * prefix, char const * radio)
  {
    std::size_t i = 0;
    for (; prefix[i] && i + 1 < room; ++i) to[i] = prefix[i];
    for (; *radio && i + 1 < room; ++i) to[i] = static_cast<unsigned char> (*radio++);
    to[i] = 0;
  }

  // la radio e' aperta da un'altra copia di NBMODES. L'annuncio di quella finita lo chiude Windows: mezzo secondo di pazienza
  bool someone_else ()
  {
    wchar_t in_use[256];
    name (in_use, 256, kInUsePrefix, plan.radio);
    for (int i = 0; ; ++i)
      {
        auto const event = OpenEventW (SYNCHRONIZE, FALSE, in_use);
        if (!event) return ERROR_FILE_NOT_FOUND != GetLastError ();   // non si sa: meglio non toccare la radio
        CloseHandle (event);
        if (i >= 5) return true;
        Sleep (100);
      }
  }

  // --- dialogo a byte, su seriale o rete ---
  class Link
  {
  public:
    virtual bool write (void const *, unsigned) = 0;
    virtual int read (void *, unsigned size, unsigned ms) = 0;   // -1 = collegamento finito
  protected:
    ~Link () {}
  };

  char received[65536];
  unsigned received_size, searched;
  bool answered;                  // almeno una risposta attesa e' arrivata

  int find_last (char const * text)
  {
    unsigned const n = static_cast<unsigned> (std::strlen (text));
    int at = -1;
    for (unsigned i = 0; n && i + n <= received_size; ++i)
      {
        unsigned k = 0;
        while (k < n && (received[i + k] | 0x20) == (text[k] | 0x20)) ++k;
        if (k == n) at = int (i);
      }
    return at;
  }

  // vero = risposta trovata. Senza risposta da aspettare e' solo una pausa
  bool wait_for (Link& link, Step const& step)
  {
    auto const start = GetTickCount ();
    for (;;)
      {
        if (step.waitSize)
          for (unsigned i = searched; i + step.waitSize <= received_size; ++i)
            {
              unsigned k = 0;
              // lettere maiuscole e minuscole uguali solo per i testi
              while (k < step.waitSize && (std::uint8_t (received[i + k]) == step.wait[k]
                     || (step.wait[k] >= 'a' && step.wait[k] <= 'z' && (std::uint8_t (received[i + k]) | 0x20) == step.wait[k]))) ++k;
              if (k == step.waitSize)
                {
                  searched = i + k;
                  answered = true;
                  return true;
                }
            }
        auto const spent = GetTickCount () - start;
        if (spent >= step.waitMs) return !step.waitSize;
        if (received_size + 4096 > sizeof received)
          {
            // resta la coda, che puo' avere meta' della risposta
            unsigned const keep = 1024;
            unsigned const gone = received_size - keep;
            std::memmove (received, received + gone, keep);
            received_size = keep;
            searched = searched > gone ? searched - gone : 0;
          }
        auto const left = step.waitMs - spent;
        int const n = link.read (received + received_size, 4096, left < 100 ? left : 100);
        if (n < 0) return false;
        received_size += unsigned (n);
      }
  }

  bool send_step (Link& link, Step const& step)
  {
    if (step.sendSize)
      {
        searched = received_size;       // la risposta e' quella che arriva da adesso
        if (!link.write (step.send, step.sendSize)) return false;
      }
    return true;
  }

  bool talk (Link& link)
  {
    received_size = searched = 0;
    answered = false;
    unsigned sent = 0;
    unsigned first = 0;
    for (int attempt = 0; attempt < 4; ++attempt)
      {
        bool good = true;
        for (unsigned i = first; good && i < plan.stepCount; ++i)
          {
            auto const& step = plan.steps[i];
            if (i == plan.repeatFrom && !attempt && plan.idle[0])
              {
                // un server puo' dire lo stato vero subito dopo il saluto
                Step pause {};
                pause.waitMs = 300;
                wait_for (link, pause);
                int const idle = find_last (plan.idle), busy = find_last (plan.busy);
                if (idle > busy)
                  {
                    note ("la radio dice di essere gia' in ricezione, niente da fare");
                    return true;
                  }
              }
            if (!send_step (link, step))
              {
                note ("comando non scritto", long (GetLastError ()));
                return false;
              }
            if (!wait_for (link, step) && step.required) good = false;
          }
        // il collegamento non e' nemmeno partito: ripetere solo il PTT non serve
        if (!good && !attempt && first < plan.repeatFrom && !answered && plan.steps[0].required) return false;
        first = plan.repeatFrom;
        if (good && ++sent >= plan.sendAtLeast) return true;
      }
    return false;
  }

  class SerialLink final : public Link
  {
  public:
    explicit SerialLink (HANDLE h) : h_ {h} {}
    bool write (void const * data, unsigned size) override
    {
      DWORD done = 0;
      return WriteFile (h_, data, size, &done, nullptr) && done == size;
    }
    int read (void * data, unsigned size, unsigned ms) override
    {
      COMMTIMEOUTS t {};
      t.ReadIntervalTimeout = MAXDWORD;
      t.ReadTotalTimeoutMultiplier = MAXDWORD;
      t.ReadTotalTimeoutConstant = ms ? ms : 1;
      t.WriteTotalTimeoutConstant = 1000;
      DWORD done = 0;
      if (!SetCommTimeouts (h_, &t) || !ReadFile (h_, data, size, &done, nullptr)) return -1;
      return int (done);
    }
  private:
    HANDLE h_;
  };

  // la porta della copia finita puo' restare occupata ancora un attimo
  bool wait_again (DWORD start)
  {
    if (GetTickCount () - start > 6000) return false;
    Sleep (200);
    return true;
  }

  bool act_serial ()
  {
    wchar_t path[80];
    name (path, 80, L"\\\\.\\", plan.port);
    auto const start = GetTickCount ();
    HANDLE h;
    while (INVALID_HANDLE_VALUE == (h = CreateFileW (path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr)))
      if (!wait_again (start))
        {
          note ("la porta della radio non si apre", long (GetLastError ()));
          return false;
        }
    DCB dcb {};
    dcb.DCBlength = sizeof dcb;
    bool ok = GetCommState (h, &dcb);
    dcb.BaudRate = plan.baud;
    dcb.ByteSize = BYTE (plan.dataBits);
    dcb.StopBits = 2 == plan.stopBits ? TWOSTOPBITS : ONESTOPBIT;
    dcb.Parity = NOPARITY;
    dcb.fParity = FALSE;
    dcb.fBinary = TRUE;
    dcb.fAbortOnError = FALSE;
    dcb.fNull = FALSE;
    dcb.fErrorChar = FALSE;
    dcb.fDsrSensitivity = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fOutxCtsFlow = 2 == plan.flow;
    dcb.fOutX = dcb.fInX = 1 == plan.flow;
    dcb.fDtrControl = plan.dtr ? DTR_CONTROL_ENABLE : DTR_CONTROL_DISABLE;
    dcb.fRtsControl = 2 == plan.flow ? RTS_CONTROL_HANDSHAKE : plan.rts ? RTS_CONTROL_ENABLE : RTS_CONTROL_DISABLE;
    ok = ok && SetCommState (h, &dcb);
    if (ok)
      {
        PurgeComm (h, PURGE_RXCLEAR);
        SerialLink link {h};
        char nothing;
        link.read (&nothing, 0, 1);     // mette i limiti di tempo prima della prima scrittura
        ok = talk (link);
        FlushFileBuffers (h);
      }
    else note ("la porta non accetta le impostazioni", long (GetLastError ()));
    CloseHandle (h);
    return ok;
  }

  class SocketLink final : public Link
  {
  public:
    explicit SocketLink (SOCKET s) : s_ {s} {}
    bool write (void const * data, unsigned size) override
    {
      return int (size) == send (s_, static_cast<char const *> (data), int (size), 0);
    }
    int read (void * data, unsigned size, unsigned ms) override
    {
      fd_set set;
      FD_ZERO (&set);
      FD_SET (s_, &set);
      timeval t {long (ms / 1000), long (ms % 1000) * 1000};
      if (select (0, &set, nullptr, nullptr, &t) <= 0) return 0;
      int const n = recv (s_, static_cast<char *> (data), int (size), 0);
      return n > 0 ? n : -1;
    }
  private:
    SOCKET s_;
  };

  SOCKET connect_to_radio ()
  {
    char port[16];
    std::snprintf (port, sizeof port, "%u", unsigned (plan.tcpPort));
    addrinfo hints {}, * found {nullptr};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo (plan.host, port, &hints, &found)) return INVALID_SOCKET;
    SOCKET result = INVALID_SOCKET;
    for (auto a = found; a && INVALID_SOCKET == result; a = a->ai_next)
      {
        auto const s = socket (a->ai_family, a->ai_socktype, a->ai_protocol);
        if (INVALID_SOCKET == s) continue;
        u_long on = 1, off = 0;
        ioctlsocket (s, FIONBIO, &on);
        connect (s, a->ai_addr, int (a->ai_addrlen));
        fd_set done, failed;
        FD_ZERO (&done);
        FD_SET (s, &done);
        FD_ZERO (&failed);
        FD_SET (s, &failed);
        timeval t {2, 0};
        if (select (0, nullptr, &done, &failed, &t) > 0 && FD_ISSET (s, &done))
          {
            ioctlsocket (s, FIONBIO, &off);
            DWORD limit = 1000;
            setsockopt (s, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<char const *> (&limit), sizeof limit);
            result = s;
          }
        else closesocket (s);
      }
    freeaddrinfo (found);
    return result;
  }

  bool act_tcp ()
  {
    WSADATA data;
    if (WSAStartup (MAKEWORD (2, 2), &data)) return false;
    bool ok = false;
    for (int i = 0; !ok && i < 2; ++i)
      {
        if (i) Sleep (300);
        auto const s = connect_to_radio ();
        if (INVALID_SOCKET == s)
          {
            note ("il programma della radio non risponde", WSAGetLastError ());
            continue;
          }
        SocketLink link {s};
        ok = talk (link);
        // chiusura pulita: un reset potrebbe far perdere il comando
        shutdown (s, SD_SEND);
        auto const start = GetTickCount ();
        while (GetTickCount () - start < 500 && link.read (received, 4096, 100) >= 0) {}
        closesocket (s);
      }
    return ok;
  }

  // --- Hamlib: la stessa DLL di NBMODES, caricata solo adesso ---
  template<typename F> bool get (HMODULE dll, char const * symbol, F& f)
  {
    f = reinterpret_cast<F> (reinterpret_cast<void *> (GetProcAddress (dll, symbol)));
    return nullptr != f;
  }

  bool act_hamlib ()
  {
    auto const dll = LoadLibraryExW (shared->hamlib, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!dll)
      {
        note ("la DLL di Hamlib non si carica", long (GetLastError ()));
        return false;
      }
    decltype (&rig_set_debug) set_debug;
    decltype (&rig_init) init;
    decltype (&rig_token_lookup) token_lookup;
    decltype (&rig_set_conf) set_conf;
    decltype (&rig_open) open;
    decltype (&rig_set_ptt) set_ptt;
    decltype (&rig_close) close;
    decltype (&rig_cleanup) cleanup;
    if (!get (dll, "rig_set_debug", set_debug) || !get (dll, "rig_init", init) || !get (dll, "rig_token_lookup", token_lookup)
        || !get (dll, "rig_set_conf", set_conf) || !get (dll, "rig_open", open) || !get (dll, "rig_set_ptt", set_ptt)
        || !get (dll, "rig_close", close) || !get (dll, "rig_cleanup", cleanup))
      {
        note ("la DLL di Hamlib non ha le funzioni attese");
        return false;
      }
    set_debug (RIG_DEBUG_NONE);
    auto const start = GetTickCount ();
    for (;;)
      {
        auto const rig = init (plan.model);
        if (!rig)
          {
            note ("Hamlib non conosce la radio", long (plan.model));
            return false;
          }
        for (unsigned at = 0; at < plan.confSize; )
          {
            auto const item = plan.conf + at;
            auto const value = item + std::strlen (item) + 1;
            at += unsigned (std::strlen (item) + std::strlen (value) + 2);
            auto const token = token_lookup (rig, item);
            if (RIG_CONF_END != token) set_conf (rig, token, value);
          }
        int result = open (rig);
        if (RIG_OK == result)
          {
            for (int i = 0; i < 3; ++i)
              {
                result = set_ptt (rig, RIG_VFO_CURR, RIG_PTT_OFF);
                if (RIG_OK == result) break;
                Sleep (200);
              }
            close (rig);
          }
        cleanup (rig);
        if (RIG_OK == result) return true;
        if (!wait_again (start))
          {
            note ("Hamlib non riesce a togliere il PTT", result);
            return false;
          }
      }
  }

  DWORD WINAPI act (void *)
  {
    wchar_t acting[256];
    name (acting, 256, kActingPrefix, plan.radio);
    // finche' questo e' preso, una copia nuova aspetta prima di aprire la radio
    auto const turn = CreateMutexW (nullptr, FALSE, acting);
    auto const got = turn ? WaitForSingleObject (turn, 5000) : WAIT_FAILED;
    if (WAIT_OBJECT_0 != got && WAIT_ABANDONED != got)
      {
        note ("un altro guardiano lavora sulla stessa radio");
        return 0;
      }
    if (someone_else ()) note ("NBMODES finito in TX, ma un'altra copia ha gia' la radio: non tocco niente");
    else
      {
        note ("NBMODES e' finito in TX: tolgo il PTT");
        bool ok = false;
        switch (plan.route)
          {
          case Route::hamlib: ok = act_hamlib (); break;
          case Route::serial: ok = act_serial (); break;
          case Route::tcp: ok = act_tcp (); break;
          case Route::none: break;
          }
        note (ok ? "fatto" : "NON riuscito: controllare la radio a mano");
      }
    ReleaseMutex (turn);
    return 0;
  }

  int run (wchar_t const * suffix)
  {
    wchar_t text[256];
    if (std::wcslen (suffix) > 100) return 2;
    std::wcscpy (text, kSharedPrefix);
    std::wcscat (text, suffix);
    auto const map = OpenFileMappingW (FILE_MAP_READ | FILE_MAP_WRITE, FALSE, text);
    std::wcscat (text, kQuitSuffix);
    auto const quit = OpenEventW (SYNCHRONIZE, FALSE, text);
    auto const view = map ? static_cast<Shared *> (MapViewOfFile (map, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, sizeof (Shared))) : nullptr;
    if (!view || !quit || kMagic != view->magic || kVersion != view->version || sizeof (Shared) != view->size) return 2;
    shared = view;
    auto const parent = OpenProcess (SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, view->parentPid);
    FILETIME created, ended, kernel, user;
    if (!parent || !GetProcessTimes (parent, &created, &ended, &kernel, &user)
        || view->parentCreated != (std::uint64_t (created.dwHighDateTime) << 32 | created.dwLowDateTime)) return 2;
    InterlockedExchange (&view->ready, 1);
    // allo spegnimento di Windows questo processo va chiuso dopo NBMODES
    SetProcessShutdownParameters (0x100, SHUTDOWN_NORETRY);
    SetProcessWorkingSetSize (GetCurrentProcess (), SIZE_T (-1), SIZE_T (-1));

    HANDLE const events[] {quit, parent};   // se sono pronti tutti e due vince «-fine»
    if (WAIT_OBJECT_0 + 1 != WaitForMultipleObjects (2, events, FALSE, INFINITE)) return 0;
    if (!InterlockedCompareExchange (&view->armed, 0, 0)) return 0;
    std::memcpy (&plan, &view->plan, sizeof plan);
    plan.radio[sizeof plan.radio - 1] = plan.port[sizeof plan.port - 1] = plan.host[sizeof plan.host - 1] = 0;
    plan.idle[sizeof plan.idle - 1] = plan.busy[sizeof plan.busy - 1] = 0;
    if (plan.stepCount > 3 || plan.confSize > sizeof plan.conf || (plan.confSize && plan.conf[plan.confSize - 1])) return 2;

    auto const worker = CreateThread (nullptr, 0, act, nullptr, 0, nullptr);
    if (!worker) return 1;
    if (WAIT_OBJECT_0 != WaitForSingleObject (worker, kActionLimitMs)) note ("tempo scaduto: controllare la radio a mano");
    TerminateProcess (GetCurrentProcess (), 0);   // un thread fermo in un driver non deve tenere vivo il guardiano
    return 0;
  }
}

int WINAPI WinMain (HINSTANCE, HINSTANCE, LPSTR, int)
{
  SetErrorMode (SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
  // un solo argomento, senza spazi ne' virgolette: quello dopo l'ultimo spazio
  auto const line = GetCommandLineW ();
  auto const space = std::wcsrchr (line, L' ');
  return space && space[1] ? run (space + 1) : 2;
}
