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
  }
}

#endif
