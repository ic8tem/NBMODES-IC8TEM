#if defined(__SANITIZE_THREAD__)
#include <sanitizer/tsan_interface.h>
#endif

// GCC TSan does not observe libgomp synchronization. Stable tokens mirror the
// OpenMP edges without changing production synchronization.
#if defined(__SANITIZE_THREAD__)
#define WSJT_TSAN_SYNC(name)                            \
  static unsigned char name##_token;                    \
  void wsjt_tsan_acquire_##name(void)                    \
  {                                                      \
    __tsan_acquire(&name##_token);                       \
  }                                                      \
  void wsjt_tsan_release_##name(void)                    \
  {                                                      \
    __tsan_release(&name##_token);                       \
  }
#else
#define WSJT_TSAN_SYNC(name)                            \
  void wsjt_tsan_acquire_##name(void) {}                 \
  void wsjt_tsan_release_##name(void) {}
#endif

WSJT_TSAN_SYNC(ft8_mtd)
WSJT_TSAN_SYNC(four2avar_setup)
WSJT_TSAN_SYNC(ft8_find_dupes)
WSJT_TSAN_SYNC(ft8_update_structures)
WSJT_TSAN_SYNC(decoder_section_primary)
WSJT_TSAN_SYNC(decoder_section_secondary)
WSJT_TSAN_SYNC(msk40_sync)

// IC8TEM-Claude (20/12, voce 551): sul Mac il programma usa la libreria Fortran senza OpenMP (CMakeLists.txt), quindi
// !$omp critical(fftw) e critical(four2a_setup) li' sono solo commenti e niente proteggeva la tabella dei piani di
// four2a ne' il pianificatore di FFTW fra il thread della finestra e quelli di lavoro (decodifica dei ping MSK144,
// decodifica veloce, apertura di un WAV a 11025 Hz). Qui diventano lucchetti veri. Ordine sempre lo stesso:
// four2a_setup, poi fftw. In jt9 e wsjt-codec, che sul Mac hanno OpenMP, restano dentro la sezione critica con lo
// stesso nome: stesso ordine, nessuna attesa incrociata. Windows e Linux non cambiano: li' il programma ha OpenMP
// (salvo WSJT_FORTRAN_LIBRARY_VARIANTS=NON_OPENMP_ONLY). NBM_FFTW_REAL_LOCK serve solo alla prova test_nbm_fftw_lock.
#if (defined(__APPLE__) || defined(NBM_FFTW_REAL_LOCK)) && !defined(__SANITIZE_THREAD__)
#include <pthread.h>
#define NBM_REAL_SYNC(name)                                                 \
  static pthread_mutex_t name##_mutex = PTHREAD_MUTEX_INITIALIZER;          \
  void wsjt_tsan_acquire_##name(void) { pthread_mutex_lock(&name##_mutex); }   \
  void wsjt_tsan_release_##name(void) { pthread_mutex_unlock(&name##_mutex); }
#else
#define NBM_REAL_SYNC(name) WSJT_TSAN_SYNC(name)
#endif
NBM_REAL_SYNC(fftw)
NBM_REAL_SYNC(four2a_setup)
// critical(first_call): first-call setup; a block holding it calls nothing that takes it again.
WSJT_TSAN_SYNC(first_call)

WSJT_TSAN_SYNC(ft8_qso_state)
WSJT_TSAN_SYNC(ft8_hint_state)
