// IC8TEM-Claude (23/12, voce 713, Mac di IK0LYL): lib/nbm_thread_stack.h quando il sistema rifiuta la pila grande.
// Qui le chiamate pthread sono finte (la pila di serie e i rifiuti li decide la prova) e valgono le regole di Mac e Linux
// anche su Windows. File a parte: test_nbm_thread_stack.cpp usa la stessa intestazione con le chiamate vere.
#include <cerrno>
#include <pthread.h>
#include "nbm_thread_stack_refused.hpp"

namespace
{
  RefusedStack g;

  int fakeGet (pthread_attr_t const *, size_t * bytes) {*bytes = g.defaultBytes; return 0;}
  int fakeSet (pthread_attr_t *, size_t) {return g.refuseSet ? EINVAL : 0;}
  int fakeCreate (pthread_t *, pthread_attr_t const * attr, void * (*) (void *), void *)
  {
    if (attr)
      {
        ++g.big;
        return g.refuseCreate ? EAGAIN : 0;
      }
    ++g.small;
    return g.refuseAll ? EAGAIN : 0;
  }
}

#define NBM_THREAD_STACK_TEST
#define pthread_attr_getstacksize fakeGet
#define pthread_attr_setstacksize fakeSet
#define pthread_create fakeCreate
#include "lib/nbm_thread_stack.h"

int createWith (RefusedStack& r)
{
  g = r;
  pthread_t t;
  int const e = nbm_pthread_create (&t, nullptr, nullptr);
  r = g;
  return e;
}
