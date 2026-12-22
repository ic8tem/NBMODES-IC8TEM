#include "NativeSharedMemory.hpp"
#include "DecoderWorkerLock.hpp"
#include <memory>
#include <cstdio>
#include <exception>
#ifndef _WIN32
#include <unistd.h>
#include <chrono>
#include <thread>
#endif

namespace
{
  // Release the mapping before the lifetime lock, after all Fortran cleanup.
  std::unique_ptr<DecoderWorkerLock> worker_lock;
  NativeSharedMemory shmem;
#ifndef _WIN32
  pid_t launcher {0};

  // il ciclo di jt9 vede da solo che il padre non c'e' piu' ed esce con ordine, ma solo fra una decodifica e l'altra:
  // se dopo 2 s e' ancora qui stava decodificando per nessuno
  void watch_launcher ()
  {
    while (getppid () == launcher) std::this_thread::sleep_for (std::chrono::milliseconds {500});
    std::this_thread::sleep_for (std::chrono::seconds {2});
    _exit (0);
  }
#endif
}

extern "C"
{
  bool shmem_lock_worker (char const * path) noexcept
  {
#ifndef _WIN32
    launcher = getppid ();
#endif
    try
      {
        worker_lock.reset (new DecoderWorkerLock {path});
        if (worker_lock->tryLock ())
          {
#ifndef _WIN32
            try {std::thread {watch_launcher}.detach ();} catch (...) {}   // senza guardia resta il ciclo di jt9
#endif
            return true;
          }
        std::fprintf (stderr, "Decoder worker lock: %s\n", worker_lock->errorString ().c_str ());
      }
    catch (...)
      {
        std::fputs ("Decoder worker lock: initialization failed\n", stderr);
      }
    return false;
  }

  bool shmem_attach (char const * name) noexcept
  {
    try
      {
        if (shmem.attach (name)) return true;
        std::fprintf (stderr, "Decoder shared memory: %s\n", shmem.errorString ().c_str ());
      }
    catch (std::exception const& error)
      {
        std::fprintf (stderr, "Decoder shared memory: %s\n", error.what ());
      }
    catch (...)
      {
        std::fputs ("Decoder shared memory: unexpected attachment failure\n", stderr);
      }
    return false;
  }
  // IC8TEM-Claude (22/12, voce 549, rapporto di macOS del 21/12): NBMODES chiuso di colpo lasciava jt9 vivo, in attesa per
  // sempre con 60 MB. Fuori da Windows un processo senza padre passa a un altro (launchd): jt9 lo vede e finisce da solo
  bool shmem_parent_alive () noexcept
  {
#ifndef _WIN32
    return getppid () == launcher;
#else
    return true;
#endif
  }

  std::size_t shmem_size () noexcept {return shmem.size ();}
  void * shmem_address () noexcept {return shmem.data ();}
}
