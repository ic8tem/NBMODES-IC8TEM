// IC8TEM-Claude (20/12, voce 551, processi del Mac): four2a chiamata da piu' thread insieme.
// Sul Mac il programma usa la libreria Fortran senza OpenMP: li' le sezioni critiche di lib/four2a.f90 sono vuote e i
// soli lucchetti sono quelli di lib/ft8var/ft8_tsan.c. Senza di loro due thread che preparano una FFT nello stesso
// momento si scambiano il piano (numeri sbagliati) o rovinano la memoria (chiusura inattesa).
// Il CMake compila qui dentro four2a senza OpenMP e i lucchetti del Mac (altrove con NBM_FFTW_REAL_LOCK): la prova vale
// su ogni sistema, qualunque sia la variante della libreria Fortran. Coi ganci vuoti le prime due falliscono.
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <thread>
#include <vector>

// con ThreadSanitizer i ganci di ft8_tsan.c sono solo segnali per lui, non lucchetti. Il salto sta dentro le prove: moc
// non vede le opzioni del compilatore, uno slot sotto #if non partirebbe mai
#if defined(__SANITIZE_THREAD__)
#define NBM_SKIP_WITH_TSAN QSKIP ("ThreadSanitizer: i ganci non sono lucchetti")
#else
#define NBM_SKIP_WITH_TSAN do {} while (false)
#endif

extern "C"
{
  void four2a_ (std::complex<float> * a, int * nfft, int * ndim, int * isign, int * iform);
  void wsjt_tsan_acquire_fftw (void);
  void wsjt_tsan_release_fftw (void);
  void wsjt_tsan_acquire_four2a_setup (void);
  void wsjt_tsan_release_four2a_setup (void);
}

namespace
{
  // il secondo thread deve restare fermo finche' il primo tiene il lucchetto
  void checkExclusive (void (* acquire) (void), void (* release) (void))
  {
    std::atomic<bool> started {false};
    std::atomic<bool> entered {false};
    acquire ();
    std::thread other {[&] {
      started = true;
      acquire ();
      entered = true;
      release ();
    }};
    while (!started) std::this_thread::yield ();
    std::this_thread::sleep_for (std::chrono::milliseconds {300});
    bool const tooEarly = entered;
    release ();
    other.join ();                // se non tornasse, il limite di tempo di ctest lo segnala
    QVERIFY2 (!tooEarly, "il lucchetto e' vuoto: due thread insieme nel pianificatore di FFTW");
    QVERIFY (entered);
  }
}

class TestNbmFftwLock
  : public QObject
{
  Q_OBJECT

private slots:
  void plannerIsExclusive ()
  {
    NBM_SKIP_WITH_TSAN;
    checkExclusive (wsjt_tsan_acquire_fftw, wsjt_tsan_release_fftw);
  }

  void planTableIsExclusive ()
  {
    NBM_SKIP_WITH_TSAN;
    checkExclusive (wsjt_tsan_acquire_four2a_setup, wsjt_tsan_release_four2a_setup);
  }

  // Quattro thread preparano ed eseguono FFT di lunghezze diverse nello stesso momento: andata e ritorno devono ridare
  // il segnale di partenza. 4 x 100 x 2 = 800 piani, sotto i 2100 della tabella di four2a.
  void threadsTogetherKeepTheirOwnPlans ()
  {
    NBM_SKIP_WITH_TSAN;
    constexpr int kThreads = 4;
    constexpr int kLoops = 100;
    std::atomic<int> ready {0};
    std::atomic<int> wrong {0};
    std::vector<std::vector<std::complex<float>>> data (kThreads * kLoops);
    for (int t = 0; t < kThreads; ++t)
      for (int i = 0; i < kLoops; ++i)       // memoria tutta viva: ogni vettore ha il suo indirizzo e quindi il suo piano
        data[t * kLoops + i].resize (64 + 2 * (t * kLoops + i));

    std::vector<std::thread> pool;
    for (int t = 0; t < kThreads; ++t)
      pool.emplace_back ([&, t] {
        ++ready;
        while (ready < kThreads) std::this_thread::yield ();
        for (int i = 0; i < kLoops; ++i)
          {
            auto & a = data[t * kLoops + i];
            int const n = static_cast<int> (a.size ());
            auto const want = [n] (int k) {
              return std::complex<float> {std::cos (0.37f * k) + 0.001f * n, std::sin (0.11f * k)};
            };
            for (int k = 0; k < n; ++k) a[static_cast<size_t> (k)] = want (k);
            int nfft = n, ndim = 1, form = 1, forward = -1, backward = 1;
            four2a_ (a.data (), &nfft, &ndim, &forward, &form);
            four2a_ (a.data (), &nfft, &ndim, &backward, &form);
            float worst = 0.f;
            for (int k = 0; k < n; ++k)
              worst = std::max (worst, std::abs (a[static_cast<size_t> (k)] / static_cast<float> (n) - want (k)));
            if (!(worst < 1e-3f)) ++wrong;
          }
      });
    for (auto & th : pool) th.join ();
    QCOMPARE (wrong.load (), 0);

    int nfft = -1, ndim = 1, sign = 1, form = 1;     // libera i piani, come fa main.cpp all'uscita
    four2a_ (nullptr, &nfft, &ndim, &sign, &form);
  }
};

QTEST_GUILESS_MAIN (TestNbmFftwLock)
#include "test_nbm_fftw_lock.moc"
