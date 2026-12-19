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

    // IC8TEM-Claude (17/12, voce 474: la pulizia P2 «WAV salvati conservati per N giorni», accesa di serie a 7 giorni,
    // cancellava ogni *.wav/*.c2 vecchio della cartella, anche quelli dell'operatore): oltre ai nomi di WSJT-X, gli
    // spezzoni dei ping MSK144 che il programma salva da solo (voce 9a): <periodo yyMMdd_hhmmss>_<ss.s>s.wav
    inline bool isPingSliceName (QString const& fileName)
    {
      static QRegularExpression const re {QStringLiteral ("^\\d{6}_\\d{6}_\\d{2}\\.\\ds\\.wav$"),
                                          QRegularExpression::CaseInsensitiveOption};
      return re.match (fileName).hasMatch ();
    }

    // voce 474: regola della pulizia P2, i file che il programma salva in automatico (nomi di WSJT-X e spezzoni dei
    // ping); mai i Salva 1/2 del Display MS, i WAV dell'operatore, JTTY o altri programmi
    inline bool removableAutomatic (QString const& fileName, QDateTime const& lastModified, QDateTime const& now, int days)
    {
      if (days <= 0 || !lastModified.isValid () || !now.isValid ()) return false;
      return (isProgramSavedName (fileName) || isPingSliceName (fileName)) && lastModified < now.addDays (-days);
    }
  }
}

#endif
