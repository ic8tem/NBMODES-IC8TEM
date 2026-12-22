// IC8TEM-Claude (23/12, voce 713): vedi nbm_thread_stack_refused.cpp
#ifndef NBM_THREAD_STACK_REFUSED_HPP
#define NBM_THREAD_STACK_REFUSED_HPP

#include <cstddef>

struct RefusedStack
{
  std::size_t defaultBytes;   // pila di serie dei thread
  bool refuseSet;             // il sistema rifiuta la misura (pthread_attr_setstacksize)
  bool refuseCreate;          // rifiuta il thread con la pila grande
  bool refuseAll;             // rifiuta anche quello con la pila di serie
  int big;                    // quante volte e' stato chiesto con la pila grande
  int small;                  // quante con quella di serie
};

int createWith (RefusedStack&);   // nbm_pthread_create con quel sistema: 0 o l'errore

#endif
