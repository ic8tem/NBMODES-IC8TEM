/* IC8TEM-Claude (9/12, COMMIT-MANCANTI voce 96): lock comune per mskrtd (lib/mskrtd.f90).
 * mskrtd ha stato 'save' (cdat, rumore, dupe-check, medie) e non e' rientrante. Lo chiamano hspec nel thread
 * principale (tempo reale MSK144, ogni ~0,3 s) e nbm_msk144_pick nel thread del clic del display MS.
 * Senza lock le due chiamate si mescolavano: righe del periodo nuovo con l'ora del periodo cliccato.
 * Il clic prende il lock per ogni finestra (una chiamata a mskrtd), non per tutto il clic, e cede il passo
 * quando il tempo reale aspetta: il tempo reale aspetta al piu' una chiamata, mai i 3-5 s di un clic.
 * (Il lock di Windows non e' equo: senza la precedenza il clic se lo riprendeva subito e hspec restava
 * fermo fino a 2,4 s nella prova test_mskrtd_threads.)
 * Dal Fortran: hspec  -> call nbm_mskrtd_lock_live() / call nbm_mskrtd_unlock()
 *              clic   -> call nbm_mskrtd_lock()      / call nbm_mskrtd_unlock() */
#ifdef _WIN32
#include <windows.h>
static SRWLOCK nbm_mskrtd_srw = SRWLOCK_INIT;
static volatile LONG nbm_mskrtd_live_waiting = 0;
void nbm_mskrtd_lock_live_ (void)
{
  InterlockedIncrement (&nbm_mskrtd_live_waiting);
  AcquireSRWLockExclusive (&nbm_mskrtd_srw);
  InterlockedDecrement (&nbm_mskrtd_live_waiting);
}
void nbm_mskrtd_lock_ (void)
{
  while (InterlockedCompareExchange (&nbm_mskrtd_live_waiting, 0, 0) > 0) Sleep (1);
  AcquireSRWLockExclusive (&nbm_mskrtd_srw);
}
void nbm_mskrtd_unlock_ (void) {ReleaseSRWLockExclusive (&nbm_mskrtd_srw);}
#else
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
static pthread_mutex_t nbm_mskrtd_mutex = PTHREAD_MUTEX_INITIALIZER;
static atomic_int nbm_mskrtd_live_waiting = 0;
void nbm_mskrtd_lock_live_ (void)
{
  atomic_fetch_add (&nbm_mskrtd_live_waiting, 1);
  pthread_mutex_lock (&nbm_mskrtd_mutex);
  atomic_fetch_sub (&nbm_mskrtd_live_waiting, 1);
}
void nbm_mskrtd_lock_ (void)
{
  while (atomic_load (&nbm_mskrtd_live_waiting) > 0) sched_yield ();
  pthread_mutex_lock (&nbm_mskrtd_mutex);
}
void nbm_mskrtd_unlock_ (void) {pthread_mutex_unlock (&nbm_mskrtd_mutex);}
#endif
