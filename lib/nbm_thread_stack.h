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

/* Su Windows decide l'eseguibile. NBM_THREAD_STACK_TEST lo mette solo la prova, per provare anche li' le regole degli
 * altri sistemi (tests/unit/common/nbm_thread_stack_refused.cpp). */
#if defined (_WIN32) && !defined (NBM_THREAD_STACK_TEST)
#define NBM_THREAD_STACK_FROM_EXE 1
#else
#define NBM_THREAD_STACK_FROM_EXE 0
#endif

/* Pila minima chiesta ai thread nativi fuori da Windows: 16 MB, come -Wl,--stack di wsjtx su Windows. */
#define NBM_THREAD_STACK_BYTES ((size_t) 16 << 20)
/* IC8TEM-Claude (23/12, voce 713): pila di serie con cui si puo' lavorare lo stesso se quella grande e' rifiutata: 4 MB,
 * il doppio della catena piu' lunga di MSHV (ISCAT, 2 MB; FT8 0,6; FT4 0,7: misure in test_nbm_mshv_threads). */
#define NBM_THREAD_STACK_ENOUGH_BYTES ((size_t) 4 << 20)

/* Decisione pura (provata in tests/unit/common/test_nbm_thread_stack.cpp): data la pila di serie dei thread
 * (0 se non si sa), la pila da chiedere; 0 = lasciare quella di serie. Mai piu' piccola di quella di serie. */
static inline size_t nbm_thread_stack_wanted (size_t default_bytes)
{
#if NBM_THREAD_STACK_FROM_EXE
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

/* Decisione pura (voce 713): se la pila grande e' rifiutata, il thread puo' nascere con quella di serie? Si' solo se si sa
 * quant'e' e basta: Linux (8 MB) si', macOS (512K) no. */
static inline int nbm_thread_stack_default_ok (size_t default_bytes)
{
  return default_bytes >= NBM_THREAD_STACK_ENOUGH_BYTES;
}

/* Al posto di pthread_create (thr, NULL, fn, arg). Su Windows e' proprio quella chiamata.
 * IC8TEM-Claude (23/12, voce 713, IC8TEM: «Sì, falla»; Mac di IK0LYL, caduto il 22/12 22:20:34 con la 1.11.0 perche' MSHV
 * chiedeva 583.680 byte di pila e ne aveva 524.288): prima, se il sistema rifiutava la pila grande, il thread nasceva lo
 * stesso con quella di serie, senza dirlo: sul Mac la stessa caduta. Ora la pila di serie si usa solo se basta; se no
 * torna l'errore e chi chiama rinuncia (DecoderMs salta il periodo e lo scrive nel registro). */
static inline int nbm_pthread_create (pthread_t *thr, void *(*fn) (void *), void *arg)
{
#if NBM_THREAD_STACK_FROM_EXE
  return pthread_create (thr, NULL, fn, arg);
#else
  pthread_attr_t attr;
  size_t default_bytes = 0;
  int r = pthread_attr_init (&attr);
  if (r != 0) return r;
  if (pthread_attr_getstacksize (&attr, &default_bytes) != 0) default_bytes = 0;
  r = nbm_thread_stack_attr (&attr);
  if (r == 0) r = pthread_create (thr, &attr, fn, arg);
  pthread_attr_destroy (&attr);
  if (r != 0 && nbm_thread_stack_default_ok (default_bytes)) r = pthread_create (thr, NULL, fn, arg);
  return r;
#endif
}

#endif
