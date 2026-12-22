// IC8TEM-Claude (20/12, voce 551, IC8TEM: «sembra che più programmi aperti sul mac mandino in crisi nbmodes, e non va
// bene»): pila dei thread di Qt (QThread, QThreadPool, QtConcurrent) uguale su Windows e sul Mac.
//
// Il caso: la voce 545 ha dato 16 MB ai thread nativi di MSHV dopo il crash di DV6YDG («Thread stack size exceeded»).
// Gli altri thread del programma restavano con la pila di serie: su Windows e' quella scritta nell'eseguibile (wsjtx e'
// linkato con -Wl,--stack di 16 MB), su Linux ulimit -s (8 MB), sul Mac 512 KB fissi. Fra questi ci sono thread che
// chiamano il Fortran o Hamlib: il pool globale di QtConcurrent (decodifica veloce JT9, WAV, ricerca della radio con
// rig_open su tutti i modelli), il pool della decodifica MSK144 (mskrtd), il thread dell'audio (Detector e Modulator),
// il thread della radio (Hamlib). Finora nessun superamento dei 512 KB visto in questi thread (non misurato), ma ogni
// percorso provato su Windows ha 32 volte piu'
// margine che sul Mac: lo stesso meccanismo del crash di DV6YDG. Qui la pila di quei thread diventa almeno quella di
// lib/nbm_thread_stack.h (16 MB) fuori da Windows.
//
// Su Windows non cambia niente: stackSize resta 0 (pila dell'eseguibile, come prima). E' memoria virtuale riservata:
// le pagine si occupano solo se il thread le usa davvero, quindi niente RAM in piu' sul Mac.
#ifndef NBM_QT_THREAD_STACK_HPP
#define NBM_QT_THREAD_STACK_HPP

#include <QThread>
#include <QThreadPool>

#include "lib/nbm_thread_stack.h"

namespace nbm
{
  // pila da dare a un QThread o a un QThreadPool: 0 = lasciare quella di serie (sempre su Windows)
  inline uint qtThreadStackBytes ()
  {
#ifdef _WIN32
    return 0;
#else
    size_t current = 0;
    pthread_attr_t attr;
    if (pthread_attr_init (&attr) == 0)
      {
        if (pthread_attr_getstacksize (&attr, &current) != 0) current = 0;
        pthread_attr_destroy (&attr);
      }
    return uint (nbm_thread_stack_wanted (current));
#endif
  }

  // da chiamare prima che il pool crei i suoi thread (vale per i thread creati dopo)
  inline void applySafeStack (QThreadPool * pool)
  {
    auto const bytes = qtThreadStackBytes ();
    if (pool && bytes && pool->stackSize () < bytes) pool->setStackSize (bytes);
  }

  // da chiamare prima di start ()
  inline void applySafeStack (QThread * thread)
  {
    auto const bytes = qtThreadStackBytes ();
    if (thread && bytes && !thread->isRunning () && thread->stackSize () < bytes) thread->setStackSize (bytes);
  }
}

#endif
