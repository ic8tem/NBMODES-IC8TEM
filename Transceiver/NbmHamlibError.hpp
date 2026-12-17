// NBMODES-IC8TEM - testo degli errori di Hamlib (GPLv3)
// IC8TEM-Claude (17/12, voce 479, tester IK0LYL, Yaesu FTDX-10, foto delle 16:22:50): il riquadro rosso diceva
// «Errore Hamlib: rig_set_conf: ptt_share='1'» seguito da righe di debug (rig_token_lookup … no_xchg … not found,
// rig_close returning(-1) Invalid parameter, client='WSJTX', frontend_set_c…). Non era ptt_share a non andare: da
// Hamlib 4.5 rigerror () restituisce tutto il suo buffer di debug, dalla riga piu' vecchia, con la frase dell'errore
// (per esempio «Communication timed out» o «IO error») aggiunta IN FONDO; il riquadro taglia a 400 caratteri e la
// frase vera restava fuori. Qui si separa la frase (dal codice d'errore, con la tabella di Hamlib) dal debug, che va
// nel registro e nei «Dettagli». Funzioni pure: le prova test_nbm_hamlib_error.
#ifndef NBM_HAMLIB_ERROR_HPP
#define NBM_HAMLIB_ERROR_HPP

#include <QMutex>
#include <QMutexLocker>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace cat
  {
    // la tabella di Hamlib (rigerror_table, 4.7.2), per codice d'errore: le stesse frasi in inglese, perche' altrove
    // si cercano («timed out»)
    inline QString hamlibErrorPhrase (int code)
    {
      static char const * const table[] = {
        "Command completed successfully",                 // RIG_OK
        "Invalid parameter",                              // RIG_EINVAL
        "Invalid configuration",                          // RIG_ECONF
        "Memory shortage",                                // RIG_ENOMEM
        "Feature not implemented",                        // RIG_ENIMPL
        "Communication timed out",                        // RIG_ETIMEOUT
        "IO error",                                       // RIG_EIO
        "Internal Hamlib error",                          // RIG_EINTERNAL
        "Protocol error",                                 // RIG_EPROTO
        "Command rejected by the rig",                    // RIG_ERJCTED
        "Command performed, but arg truncated, result not guaranteed",   // RIG_ETRUNC
        "Feature not available",                          // RIG_ENAVAIL
        "Target VFO unaccessible",                        // RIG_ENTARGET
        "Communication bus error",                        // RIG_BUSERROR
        "Communication bus collision",                    // RIG_BUSBUSY
        "NULL RIG handle or invalid pointer parameter",   // RIG_EARG
        "Invalid VFO",                                    // RIG_EVFO
        "Argument out of domain of func",                 // RIG_EDOM
        "Function deprecated",                            // RIG_EDEPRECATED
        "Security error password not provided or crypto failure",        // RIG_ESECURITY
        "Rig is not powered on",                          // RIG_EPOWER
        "Limit exceeded",                                 // RIG_ELIMIT
        "Access denied",                                  // RIG_EACCESS
      };
      int const n = code < 0 ? -code : code;
      if (n >= int (sizeof table / sizeof table[0])) return {};
      return QString::fromLatin1 (table[n]);
    }

    struct HamlibErrorText
    {
      QString phrase;    // una riga: la frase dell'errore
      QString details;   // il debug di Hamlib che rigerror () ci mette intorno (vuoto se non c'e')
    };

    // full = rigerror (code). La frase viene dal codice; se il codice non e' in tabella (Hamlib piu' nuovo), l'ultima
    // riga non vuota (Hamlib >= 4.5 la mette in fondo) o, se c'e' una riga sola, quella.
    inline HamlibErrorText splitHamlibError (int code, QString const& full)
    {
      QStringList lines;
      for (auto const& l : full.split (QLatin1Char ('\n')))
        {
          auto const t = l.trimmed ();
          if (!t.isEmpty ()) lines << t;
        }
      HamlibErrorText r;
      r.phrase = hamlibErrorPhrase (code);
      if (r.phrase.isEmpty ()) r.phrase = lines.isEmpty () ? QStringLiteral ("Hamlib error %1").arg (code) : lines.last ();
      // la frase compare nel testo (in fondo con Hamlib >= 4.5, in testa con i vecchi): si toglie dal debug
      for (int i = lines.size () - 1; i >= 0; --i)
        if (lines.at (i) == r.phrase)
          {
            lines.removeAt (i);
            break;
          }
      r.details = lines.join (QLatin1Char ('\n'));
      return r;
    }

    // debug dell'ultimo errore di Hamlib, per i «Dettagli» del riquadro: lo scrive il thread della radio, lo legge la
    // finestra principale (al massimo 8000 caratteri, gli ultimi: sono quelli vicini all'errore)
    inline QMutex& lastDetailsMutex () {static QMutex m; return m;}
    inline QString& lastDetailsStore () {static QString s; return s;}
    inline void setLastHamlibDetails (QString const& d)
    {
      QMutexLocker lock {&lastDetailsMutex ()};
      lastDetailsStore () = d.size () > 8000 ? d.right (8000) : d;
    }
    inline QString lastHamlibDetails ()
    {
      QMutexLocker lock {&lastDetailsMutex ()};
      return lastDetailsStore ();
    }
  }
}

#endif
