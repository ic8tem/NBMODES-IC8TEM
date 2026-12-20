/* IC8TEM-Claude (20/12, voce 545, Mac di DV6YDG Rick, rapporto di crash del 20/12 16:51 +0800): pila dei thread nativi.
 *
 * Il caso: NBMODES 1.11.0 si chiudeva 39 s dopo l'avvio su un Mac Apple Silicon (macOS 27.2.1) con «Thread stack size
 * exceeded». Il thread rotto aveva 544K di pila (512K + guardia, la pila di serie dei thread secondari di macOS), nessun
 * frame Qt (da _pthread_start dritto in wsjtx) e in cima ___chkstk_darwin: una funzione con un grande array locale.
 * A fine del primo periodo parte la fase tardiva (widgets/mainwindow_late.cpp), che fa decodificare il periodo anche al
 * decoder FT8 di MSHV (nbm::MshvEngine -> DecoderMs::SetDecode): quel decoder crea i suoi thread con
 * pthread_create (..., NULL, ...), cioe' con la pila di serie del sistema, e DecoderFt8 tiene sulla pila array grandi:
 * sync8 circa 179 KB e subito sotto la FFT di decoderpom.cpp (four2a_d2c, double complex aa[16394]) circa 262 KB.
 *
 * Pila di serie dei thread creati senza attributi:
 *  - Windows: quella scritta nell'eseguibile, che winpthreads e std::thread usano anche per i thread secondari; la
 *    build dei pacchetti (con OpenMP) linka wsjtx con -Wl,--stack di 16 MB (CMakeLists.txt), senza OpenMP resta il
 *    valore di serie di ld (2 MB): su Windows funziona da sempre;
 *  - Linux: ulimit -s, di solito 8 MB: funziona;
 *  - macOS: 512K fissi, qualunque cosa dica il linker (-stack_size vale solo per il thread principale): si rompe.
 *
 * Scelta: fuori da Windows i thread nativi che fanno lavoro di decodifica chiedono almeno 16 MB, come la pila che
 * l'eseguibile ha gia' su Windows (e come STREAM_DECODE_STACK in lib/stream_decode.c), cosi' i tre sistemi si
 * comportano allo stesso modo. Se la pila di serie e' gia' piu' grande (ulimit -s alto su Linux) resta quella: non
 * si rimpicciolisce mai. Su Windows non cambia niente: stesso pthread_create con attributi NULL di prima (PC con
 * Windows 7 e 4 GB: nessun costo nuovo). La pila e' memoria virtuale riservata: le pagine si occupano solo quando il
 * thread le usa davvero, quindi 16 MB invece di 512K non costano RAM in piu' sui Mac e sui PC Linux.
 *
 * Funzioni in C (le usa anche il codice C), header-only: nessun file nuovo da compilare. */
#ifndef NBM_THREAD_STACK_H
#define NBM_THREAD_STACK_H

#include <stddef.h>
#include <pthread.h>

/* Pila minima chiesta ai thread nativi fuori da Windows: 16 MB, come -Wl,--stack di wsjtx su Windows. */
#define NBM_THREAD_STACK_BYTES ((size_t) 16 << 20)

/* Decisione pura (provata in tests/unit/common/test_nbm_thread_stack.cpp): data la pila di serie dei thread
 * (0 se non si sa), la pila da chiedere; 0 = lasciare quella di serie. Mai piu' piccola di quella di serie. */
static inline size_t nbm_thread_stack_wanted (size_t default_bytes)
{
#ifdef _WIN32
  (void) default_bytes;
  return 0;
#else
  return default_bytes >= NBM_THREAD_STACK_BYTES ? 0 : NBM_THREAD_STACK_BYTES;
#endif
}

/* Imposta in attr la pila di nbm_thread_stack_wanted. attr gia' inizializzato con pthread_attr_init.
 * Ritorna 0 se attr va bene cosi' (anche quando la pila resta quella di serie), altrimenti l'errore. */
static inline int nbm_thread_stack_attr (pthread_attr_t *attr)
{
  size_t current = 0;
  size_t wanted;
  if (pthread_attr_getstacksize (attr, &current) != 0) current = 0;
  wanted = nbm_thread_stack_wanted (current);
  return wanted ? pthread_attr_setstacksize (attr, wanted) : 0;
}

/* Al posto di pthread_create (thr, NULL, fn, arg). Su Windows e' proprio quella chiamata. Fuori da Windows, se la
 * pila grande non si puo' avere (limite del sistema), si crea comunque il thread con la pila di serie, come prima. */
static inline int nbm_pthread_create (pthread_t *thr, void *(*fn) (void *), void *arg)
{
#ifdef _WIN32
  return pthread_create (thr, NULL, fn, arg);
#else
  pthread_attr_t attr;
  int r;
  if (pthread_attr_init (&attr) != 0) return pthread_create (thr, NULL, fn, arg);
  if (nbm_thread_stack_attr (&attr) != 0)
    {
      pthread_attr_destroy (&attr);
      return pthread_create (thr, NULL, fn, arg);
    }
  r = pthread_create (thr, &attr, fn, arg);
  pthread_attr_destroy (&attr);
  if (r != 0) r = pthread_create (thr, NULL, fn, arg);
  return r;
#endif
}

#endif
