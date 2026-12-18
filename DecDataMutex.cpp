#include "DecDataMutex.hpp"
#include "NbmLazyAlloc.hpp"

#include <atomic>
#include <QMutex>

namespace
{
std::atomic_bool& input_blocked ()
{
  static std::atomic_bool blocked {false};
  return blocked;
}
}

QMutex& dec_data_mutex()
{
  static QMutex mutex;
  return mutex;
}

bool dec_data_input_blocked ()
{
  return input_blocked ().load (std::memory_order_acquire);
}

void set_dec_data_input_blocked (bool blocked)
{
  input_blocked ().store (blocked, std::memory_order_release);
}

// NBMODES-IC8TEM: allocazione a zeri su richiesta (vedi NbmLazyAlloc.hpp). Sta qui perché ogni
// programma che usa le aree audio collega già DecDataMutex.cpp.

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <sys/mman.h>
#endif

namespace nbm
{
#ifdef _WIN32
  // IC8TEM-Claude (17/12, voce 481 A9, IC8TEM: «Sì, stasera»): aree riservate e impegnate a richiesta (NbmLazyAlloc.hpp).
  // Tabella fissa senza lock: il gestore delle eccezioni la legge da qualsiasi thread, anche dentro il Fortran.
  // Dopo la revisione avversaria: base e misura lette una volta sola; misura arrotondata alla pagina (prima un accesso
  // oltre n nella stessa pagina funzionava); al massimo 8 ripetizioni dello stesso indirizzo (mai un ciclo infinito);
  // memoria impegnata esaurita = eccezione STATUS_COMMITMENT_LIMIT (0xC000012D), riconoscibile nel rapporto di crash,
  // non una violazione d'accesso qualsiasi; NBM_LAZY_COMMIT=0 torna a impegnare tutto subito (prove, debugger, ritorno
  // indietro sul campo).
  namespace
  {
    constexpr std::size_t kChunk = 1u << 20;   // si impegna a pezzi da 1 MB: poche eccezioni anche scrivendo in fila
    constexpr std::size_t kPage = 4096;
    constexpr int kSlots = 16;
    struct Region
    {
      std::atomic<std::uintptr_t> base {0};
      std::atomic<std::size_t> size {0};
    };
    Region g_regions[kSlots];
    std::atomic<std::uintptr_t> g_lastFault {0};
    std::atomic<int> g_sameFault {0};

    struct Span {std::uintptr_t base; std::size_t size;};

    bool find_region (std::uintptr_t a, Span& out)
    {
      for (auto const& r : g_regions)
        {
          auto const size = r.size.load (std::memory_order_acquire);
          auto const base = r.base.load (std::memory_order_acquire);
          if (size && base && a >= base && a - base < size) {out = {base, size}; return true;}
        }
      return false;
    }

    // impegna i pezzi da 1 MB che coprono [a, a + n) dentro l'area; vero se ci sono riusciti
    bool commit_range (Span const& r, std::uintptr_t a, std::size_t n)
    {
      auto const first = (a - r.base) / kChunk * kChunk;
      auto const last = std::min (r.size, (a - r.base + (n ? n : 1) + kChunk - 1) / kChunk * kChunk);
      return VirtualAlloc (reinterpret_cast<void *> (r.base + first), last - first, MEM_COMMIT, PAGE_READWRITE) != nullptr;
    }

    LONG CALLBACK on_access_violation (EXCEPTION_POINTERS * info)
    {
      auto const * rec = info ? info->ExceptionRecord : nullptr;
      if (!rec || rec->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || rec->NumberParameters < 2)
        return EXCEPTION_CONTINUE_SEARCH;
      if (rec->ExceptionInformation[0] == 8) return EXCEPTION_CONTINUE_SEARCH;   // esecuzione (DEP): non e' nostra
      auto const a = static_cast<std::uintptr_t> (rec->ExceptionInformation[1]);
      Span r;
      if (!find_region (a, r)) return EXCEPTION_CONTINUE_SEARCH;
      // gia' impegnata da un altro thread nello stesso istante: si ripete l'accesso. Con un'altra protezione, o se lo
      // stesso indirizzo torna piu' di 8 volte di seguito, l'errore non si risolve impegnando: si lascia cadere
      MEMORY_BASIC_INFORMATION mbi;
      if (VirtualQuery (reinterpret_cast<void const *> (a), &mbi, sizeof mbi) && mbi.State == MEM_COMMIT)
        {
          if (mbi.Protect != PAGE_READWRITE) return EXCEPTION_CONTINUE_SEARCH;
          if (g_lastFault.exchange (a) == a) {if (g_sameFault.fetch_add (1) >= 8) return EXCEPTION_CONTINUE_SEARCH;}
          else g_sameFault.store (0);
          return EXCEPTION_CONTINUE_EXECUTION;
        }
      if (commit_range (r, a, 1)) return EXCEPTION_CONTINUE_EXECUTION;
      RaiseException (kLazyCommitFailed, EXCEPTION_NONCONTINUABLE, 0, nullptr);   // memoria impegnata esaurita
      return EXCEPTION_CONTINUE_SEARCH;
    }

    void install_handler ()
    {
      static void * const handler = AddVectoredExceptionHandler (1, on_access_violation);
      (void) handler;
    }

    bool lazy_enabled ()
    {
      static bool const on = [] {
        char const * v = std::getenv ("NBM_LAZY_COMMIT");
        return !(v && v[0] == '0');
      } ();
      return on;
    }
  }
#endif

  void * lazy_zero_alloc (std::size_t n)
  {
#ifdef _WIN32
    if (!lazy_enabled ())   // NBM_LAZY_COMMIT=0: come prima della voce 481
      {
        void * p = VirtualAlloc (nullptr, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (!p) throw std::bad_alloc {};
        return p;
      }
    install_handler ();
    void * p = VirtualAlloc (nullptr, n, MEM_RESERVE, PAGE_READWRITE);
    if (!p) throw std::bad_alloc {};
    bool placed = false;
    for (auto& r : g_regions)
      {
        std::uintptr_t free_base = 0;   // posto libero: base 0; l'area vale per il gestore solo quando ha la misura
        if (r.base.compare_exchange_strong (free_base, reinterpret_cast<std::uintptr_t> (p), std::memory_order_acq_rel))
          {
            r.size.store ((n + kPage - 1) / kPage * kPage, std::memory_order_release);
            placed = true;
            break;
          }
      }
    if (!placed)   // tabella piena (non succede: 3-4 aree): come prima, tutto impegnato subito
      {
        if (!VirtualAlloc (p, n, MEM_COMMIT, PAGE_READWRITE)) {VirtualFree (p, 0, MEM_RELEASE); throw std::bad_alloc {};}
      }
#else
    void * p = mmap (nullptr, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) throw std::bad_alloc {};
#endif
    return p;
  }

  void lazy_free (void * p, std::size_t n)
  {
    if (!p) return;
#ifdef _WIN32
    (void) n;
    for (auto& r : g_regions)
      if (r.base.load (std::memory_order_acquire) == reinterpret_cast<std::uintptr_t> (p))
        {
          r.size.store (0, std::memory_order_release);   // prima la misura: il gestore non la vede piu'
          r.base.store (0, std::memory_order_release);
        }
    VirtualFree (p, 0, MEM_RELEASE);
#else
    munmap (p, n);
#endif
  }

  bool lazy_commit (void const * p, std::size_t n)
  {
#ifdef _WIN32
    auto const a = reinterpret_cast<std::uintptr_t> (p);
    Span r;
    if (!find_region (a, r)) return true;
    return commit_range (r, a, std::min (n, r.size - (a - r.base)));
#else
    (void) p;
    (void) n;
    return true;
#endif
  }

  void lazy_zero (void * p, std::size_t n)
  {
#ifdef _WIN32
    auto a = reinterpret_cast<std::uintptr_t> (p);
    Span r;
    if (!find_region (a, r)) {std::memset (p, 0, n); return;}
    auto const end = std::min (a + n, r.base + r.size);
    while (a < end)
      {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery (reinterpret_cast<void const *> (a), &mbi, sizeof mbi)) {std::memset (reinterpret_cast<void *> (a), 0, end - a); return;}
        auto const stop = std::min<std::uintptr_t> (end, reinterpret_cast<std::uintptr_t> (mbi.BaseAddress) + mbi.RegionSize);
        if (mbi.State == MEM_COMMIT) std::memset (reinterpret_cast<void *> (a), 0, stop - a);   // le altre sono gia' a zero
        a = stop;
      }
#else
    std::memset (p, 0, n);
#endif
  }

  std::size_t lazy_committed_bytes (void const * base)
  {
#ifdef _WIN32
    Span r;
    if (!find_region (reinterpret_cast<std::uintptr_t> (base), r)) return 0;
    auto const end = r.base + r.size;
    std::size_t total = 0;
    for (auto q = r.base; q < end; )
      {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery (reinterpret_cast<void const *> (q), &mbi, sizeof mbi)) break;
        auto const step = std::min<std::uintptr_t> (mbi.RegionSize, end - q);
        if (mbi.State == MEM_COMMIT) total += step;
        q += step;
      }
    return total;
#else
    (void) base;
    return 0;
#endif
  }
}
