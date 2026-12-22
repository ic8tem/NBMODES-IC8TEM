// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce MSHV 230, IC8TEM: «ti indico da 220 a 225, poi da 229 a 234»): rapporto di crash come
// MSHV-IC8TEM (ic8tem.41, src/ic8tem_crash.h). Codice scritto da zero.
// Al crash si scrive il meno possibile (il processo sta crollando): in <dati>/CrashReports un minidump (.dmp, solo
// Windows, dbghelp caricata al momento) e un testo con versione, ora UTC, codice dell'eccezione, indirizzo, modulo e
// spostamento nel modulo. Al prossimo avvio, prima che il registro verboso riparta, finalizePending aggiunge al testo
// le ultime 48 righe del registro (le operazioni prima del crash), a programma sano.
// Costo: nullo finche' non c'e' un crash (un gestore registrato, nessun thread, nessuna memoria in piu').
#ifndef NBM_CRASH_REPORT_HPP
#define NBM_CRASH_REPORT_HPP

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace crash
  {
    // registra il gestore; dir = cartella dei rapporti (creata qui), version = versione di NBMODES
    void install (QString const& dir, QString const& version);
    // da qui in poi un crash scrive il rapporto e chiude il processo senza la finestra di errore di Windows (voce 559:
    // alla chiusura del programma). Altrove non fa niente
    void noDialogFromNow ();
    // completa i rapporti del crash precedente con le ultime righe del registro verboso; ritorna i file completati
    QStringList finalizePending (QString const& dir, QString const& verboseLog, int lines = 48);
    // rapporti completati a questo avvio (per l'avviso nella finestra principale)
    QStringList & finalizedAtStart ();
    // marca che separa il testo del crash dalle righe del registro (un rapporto che la contiene e' gia' completo)
    inline QString verboseMarker () {return QStringLiteral ("== ultime righe del registro verboso prima del crash ==");}
    // ultime n righe di un testo (pura, provata da test_nbm_mshv_settings)
    QStringList tailLines (QByteArray const& text, int n);

    // IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»):
    //  - noteException: il testo di un'eccezione C++ che sta per chiudere il programma (ExceptionCatchingApplication ->
    //    qFatal -> abort). Si copia in un buffer fisso prima del registro: il rapporto di SIGABRT lo riporta, cosi' il
    //    prossimo crash dice QUALE eccezione e non solo «abort». Nessun effetto sul comportamento.
    //  - ignoreBrokenPipe: fuori da Windows SIGPIPE ignorato (una scrittura su un socket o una pipe chiusa da' EPIPE
    //    invece di chiudere il processo in silenzio). Oggi lo fa per caso Qt alla prima scrittura su socket o Hamlib a
    //    network_open; qui all'avvio, prima di tutto. I figli lanciati con QProcess ripartono da SIG_DFL (Qt5
    //    execChild). Su Windows SIGPIPE non esiste: non fa niente.
    void noteException (char const * what);
    char const * notedException ();   // per le prove: il testo salvato ("" se nessuno)
    void ignoreBrokenPipe ();
    // IC8TEM-Claude (22/12, voce 551): solo per le prove (test_nbm_posix_signals): funzione chiamata dal gestore POSIX
    // mentre scrive il rapporto, per provare che un guasto li' dentro chiude il processo invece di girare senza fine
    void testInsideHandler (void (* f) ());
  }
}

#endif
