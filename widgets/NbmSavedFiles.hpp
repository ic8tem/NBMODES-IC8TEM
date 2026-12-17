// -*- Mode: C++ -*-
#ifndef NBM_SAVED_FILES_HPP
#define NBM_SAVED_FILES_HPP

#include <QDateTime>
#include <QRegularExpression>
#include <QString>

// IC8TEM-Claude (17/12, voce 458, segnalata dalla 412: «Remove saved files after 30 days cancella TUTTI i file piu'
// vecchi di 30 giorni nella cartella di salvataggio, non solo i *.wav e i *.c2»): la pulizia tocca solo i file che il
// programma stesso salva li', col nome di WSJT-X:
//  - yyMMdd_hhmmss.wav, periodi da 15 s in giu' e Echo;
//  - yyMMdd_hhmm.wav e yyMMdd_hhmm.c2, WSPR e FST4W;
//  - yyMMdd_hhmmss_S.wav, lo stesso nome col secondo canale del doppio ascolto (voce 450).
// Tutto il resto (altri WAV, documenti, cartelle) non si tocca mai. Funzioni pure: provate in test_nbm_saved_files.
namespace nbm
{
  namespace savedfiles
  {
    inline bool isProgramSavedName (QString const& fileName)
    {
      static QRegularExpression const re {
        QStringLiteral ("^\\d{6}_(?:\\d{6}(?:_S)?\\.wav|\\d{4}\\.(?:wav|c2))$"),
        QRegularExpression::CaseInsensitiveOption};
      return re.match (fileName).hasMatch ();
    }

    // vero se il file va cancellato: nome del programma e modificato prima di «adesso - giorni»
    inline bool removable (QString const& fileName, QDateTime const& lastModified, QDateTime const& now, int days)
    {
      if (days <= 0 || !lastModified.isValid () || !now.isValid ()) return false;
      return isProgramSavedName (fileName) && lastModified < now.addDays (-days);
    }
  }
}

#endif
