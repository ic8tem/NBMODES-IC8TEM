// -*- Mode: C++ -*-
#ifndef NBM_SAVED_FILES_HPP
#define NBM_SAVED_FILES_HPP

#include <algorithm>
#include <numeric>

#include <QDate>
#include <QDateTime>
#include <QRegularExpression>
#include <QString>
#include <QVector>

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

    // IC8TEM-Claude (22/12, voce 514, registro di IW2DNI del 19/12): i 7 giorni di serie finivano in [Common] dell'ini,
    // perche' readSettings li scriveva dentro beginGroup ("Common"), mentre il menu File e la pulizia li leggono al primo
    // livello: dove nessuno aveva toccato il menu i WAV non si cancellavano mai (con Salva tutto fino a 2 GB al giorno).
    // Una volta sola per profilo, chiamata fuori da ogni gruppo: chi non ha mai scelto (chiave assente; 0 e' «Per sempre»
    // scelto da lui) prende i 7 giorni promessi dal manuale. Su un profilo gia' in uso la pulizia parte dal giorno dopo:
    // c'e' il tempo di leggere la novita' e scegliere «Per sempre». Ritorna vero se ha scritto i giorni.
    enum {defaultKeepDays = 7};
    template<typename Settings>
    bool applyDefaultKeepDays (Settings& settings, QDate const& today)
    {
      if (settings.value (QStringLiteral ("NBM/WavKeepDaysFixed"), false).toBool ()) return false;
      settings.setValue (QStringLiteral ("NBM/WavKeepDaysFixed"), true);
      if (settings.contains (QStringLiteral ("NBM/WavKeepDays"))) return false;
      settings.setValue (QStringLiteral ("NBM/WavKeepDays"), int (defaultKeepDays));
      if (settings.value (QStringLiteral ("Common/NBM/WavOnByDefault"), false).toBool ())
        settings.setValue (QStringLiteral ("NBM/WavKeepSince"), today.toString (Qt::ISODate));
      return true;
    }

    // IC8TEM-Claude (1/1/2027, voce 932, IC8TEM: «tetto di 5 GB, regolabile, via le piu' vecchie; restano i 7 giorni e la
    // regola dei 500 MB»). Vale solo per i WAV coi nomi del programma (isProgramSavedName e spezzoni dei ping). La prima
    // volta che si passa il tetto non si toglie niente: si avvisa, e si comincia capNoticeDays giorni dopo. Chi tiene tutto
    // «Per sempre» ha cosi' il tempo di scegliere «Nessun limite»
    enum {defaultCapGB = 5, capNoticeDays = 3};
    static constexpr qint64 kCapKeepSecs = 3600;   // l'ultima ora non si tocca: c'e' dentro il periodo in corso

    // byte; 0 = nessun limite
    template<typename Settings>
    qint64 capBytes (Settings const& settings)
    {
      return qint64 {qBound (0, settings.value (QStringLiteral ("NBM/WavCapGB"), int (defaultCapGB)).toInt (), 100000)} * 1024 * 1024 * 1024;
    }

    // revisione: con la batteria dell'orologio scarica il PC parte da anni fa. Una promessa fatta con quella data scadrebbe
    // appena l'ora si corregge: non si fa, e se c'e' non vale
    inline bool capDayOk (QDate const& day) {return day.isValid () && day >= QDate {2027, 1, 1};}

    // giorno da cui si puo' togliere. from = quello gia' promesso all'operatore (non valido = mai avvisato). Un giorno
    // troppo lontano viene da un orologio sbagliato: si rifa'
    inline QDate capStart (QDate const& from, QDate const& today)
    {
      auto const latest = today.addDays (capNoticeDays);
      return capDayOk (from) && from <= latest ? from : latest;
    }
    inline bool capMayDelete (QDate const& from, QDate const& today)
    {
      return capDayOk (from) && today.isValid () && from <= today;
    }

    struct SavedWav
    {
      QString name;          // senza cartella
      QDateTime modified;
      qint64 size {0};
    };

    // quali togliere (indici, dal piu' vecchio) perche' il totale torni entro cap. Mai inUse ne' quelli dell'ultima ora
    // (o con una data futura)
    inline QVector<int> overSpace (QVector<SavedWav> const& files, qint64 cap, QDateTime const& now, QString const& inUse = {},
                                   qint64 keepSecs = kCapKeepSecs)
    {
      QVector<int> victims;
      if (cap <= 0 || !now.isValid ()) return victims;
      qint64 total = 0;
      for (auto const& f : files) total += qMax<qint64> (0, f.size);
      if (total <= cap) return victims;
      QVector<int> order (files.size ());
      std::iota (order.begin (), order.end (), 0);
      std::sort (order.begin (), order.end (), [&files] (int a, int b) {
          auto const& x = files[a];
          auto const& y = files[b];
          return x.modified != y.modified ? x.modified < y.modified : x.name < y.name;
        });
      for (int i : order)
        {
          if (total <= cap) break;
          auto const& f = files[i];
          if (!f.modified.isValid () || f.modified.secsTo (now) <= keepSecs) continue;
          if (!inUse.isEmpty () && 0 == f.name.compare (inUse, Qt::CaseInsensitive)) continue;
          victims << i;
          total -= qMax<qint64> (0, f.size);
        }
      return victims;
    }

    // vero nel giorno in cui i 7 giorni sono arrivati su un profilo gia' in uso: per oggi non si toglie niente
    template<typename Settings>
    bool pruneWaits (Settings const& settings, QDate const& today)
    {
      return settings.value (QStringLiteral ("NBM/WavKeepSince")).toString () == today.toString (Qt::ISODate);
    }
  }
}

#endif
