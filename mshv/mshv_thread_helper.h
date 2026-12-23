// Provenienza: adattamento di MSHV per macOS, probabilmente dal port mshv-macos-port di Manoj Kumar R VU2CPL
// (GPLv3), arrivato con i sorgenti di MSHV (da confermare). Vedi docs/PROVENIENZA.md (voce 155, 10/12/2026).
/* MSHV pthread helper — bump stack size on macOS.
 *
 * macOS pthreads default to ~512 KB of stack; the WSJT-X-derived FT8/MSK
 * decoders allocate large arrays on the stack and overflow. Match the Linux
 * 8 MB default so __chkstk_darwin doesn't trip.
 *
 * Use mshv_pthread_create() in place of pthread_create(thr, NULL, fn, arg)
 * for any thread that runs MSHV decoder/generator/display work.
 */
#ifndef MSHV_THREAD_HELPER_H
#define MSHV_THREAD_HELPER_H

#include <pthread.h>

/* IC8TEM-Claude (20/12, voce 545, Mac di DV6YDG Rick): questo aiuto c'era ma non lo usava nessuno, e la sua condizione
 * _MACOS_ non e' mai definita (Mshv.cmake definisce _LINUX_ anche su Mac): i thread di DecoderMs nascevano con 512K e
 * la fase tardiva FT8 a fine periodo sforava la pila. Ora decoderms.cpp lo usa e la decisione sta in
 * lib/nbm_thread_stack.h: almeno 16 MB fuori da Windows, Windows come prima. */
#include "../lib/nbm_thread_stack.h"

static inline int mshv_pthread_create(pthread_t *thr, void *(*fn)(void *), void *arg)
{
    return nbm_pthread_create(thr, fn, arg);
}

#endif
