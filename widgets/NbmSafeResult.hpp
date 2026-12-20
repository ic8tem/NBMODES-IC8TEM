// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes, e non va bene»):
// risultato di un lavoro in sottofondo (QtConcurrent::run) senza far chiudere il programma.
//
// Il caso: un'eccezione nel thread (std::bad_alloc con poca memoria, mentre un browser riempie la RAM del Mac;
// length_error; ...) QtConcurrent la conserva e result () la rilancia nello slot finished, nel thread della finestra.
// Da li' ExceptionCatchingApplication::notify -> qFatal -> abort: su macOS la finestra «chiusura inattesa». Succedeva
// per esempio con la fusione quotidiana di CALL3.TXT (centinaia di MB per qualche secondo) e con l'indice dei locatori.
// Ora il chiamante riceve il valore di riserva e una riga nel registro (qWarning, che il registro di NBMODES raccoglie);
// senza eccezioni il comportamento e' identico su tutti i sistemi.
#ifndef NBM_SAFE_RESULT_HPP
#define NBM_SAFE_RESULT_HPP

#include <QFuture>
#include <QFutureWatcher>
#include <QtGlobal>

#include <exception>
#include <utility>

namespace nbm
{
  template <typename T>
  T safeResult (QFuture<T> const& future, T fallback, char const * context)
  {
    try
      {
        return future.result ();
      }
    catch (std::exception const& e)
      {
        qWarning ("%s: errore nel lavoro in sottofondo (%s), il programma continua", context, e.what ());
      }
    catch (...)
      {
        qWarning ("%s: errore sconosciuto nel lavoro in sottofondo, il programma continua", context);
      }
    return fallback;
  }

  template <typename T>
  T safeResult (QFutureWatcher<T> const& watcher, T fallback, char const * context)
  {
    return safeResult (watcher.future (), std::move (fallback), context);
  }
}

#endif
