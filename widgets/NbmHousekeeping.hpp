// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 487, decisioni di IC8TEM via la sessione generale): pulizie all'avvio, in un thread.
//  - registri verbosi vecchi: «30 giorni». Al massimo una volta al giorno si tolgono le copie piu' vecchie di 30 giorni
//    in verbose-archive (NBMODES-verbose-AAAA-MM-GG.log, data dal nome) e in verbose-logs (NBMODES-verbose*.log delle
//    installazioni vecchie, data dell'ultima modifica). Mai NBMODES-verbose.log, il file in uso. Il numero di giorni e'
//    quello di File › Log verboso (archive_days in NBMODES-verbose.cfg, di serie 30; 0 = mai), lo stesso della regola
//    che gia' sfoltiva verbose-archive all'avvio (NbmVerboseRest.hpp): qui si aggiunge verbose-logs e il conto in MB.
//  - avanzo della voce 484: «Sì, al primo avvio». Una volta sola si tolgono i .wav di %TEMP%\NBMODES-tardiva (la
//    cartella comune di prima, ora ogni istanza ha la sua) e la cartella se resta vuota. Solo file normali direttamente
//    in quella cartella: niente rimozioni ricorsive, niente collegamenti, niente giunzioni (lezione della voce 454).
//    Solo WAV fermi da almeno 10 minuti: una versione vecchia ancora aperta (per esempio in aria) puo' usarla.
#ifndef NBM_HOUSEKEEPING_HPP
#define NBM_HOUSEKEEPING_HPP

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QString>

namespace nbm
{
  namespace housekeeping
  {
    // ---- funzioni pure ----

    // vero se una copia del giorno fileDay e' da togliere oggi (today) tenendo days giorni (0 = mai)
    inline bool expired (QDate const& fileDay, QDate const& today, int days)
    {
      return days > 0 && fileDay.isValid () && today.isValid () && fileDay < today.addDays (-days);
    }

    // giorno di una copia del registro: dal nome in verbose-archive (NBMODES-verbose-AAAA-MM-GG.log), altrimenti
    // dall'ultima modifica. Non valido se il nome non ha la data
    inline QDate copyDay (QString const& fileName, QDateTime const& lastModified, bool fromName)
    {
      if (!fromName) return lastModified.date ();
      static QString const prefix = QStringLiteral ("NBMODES-verbose-");
      if (!fileName.startsWith (prefix) || !fileName.endsWith (QStringLiteral (".log"))) return {};
      return QDate::fromString (fileName.mid (prefix.size (), 10), Qt::ISODate);
    }

    // al massimo una volta al giorno (con l'orologio tornato indietro, lastRun nel futuro, si rifa' una volta)
    inline bool dueToday (QDate const& lastRun, QDate const& today)
    {
      return !lastRun.isValid () || lastRun != today;
    }

    // un WAV della cartella comune di prima si toglie se e' fermo da almeno minAgeSecs
    inline bool oldEnough (QDateTime const& lastModified, QDateTime const& now, qint64 minAgeSecs)
    {
      return lastModified.isValid () && lastModified.secsTo (now) >= minAgeSecs;
    }

    // una cartella si tocca solo se e' una cartella vera (non un collegamento, non una giunzione)
    inline bool plainDir (QFileInfo const& fi)
    {
      return fi.exists () && fi.isDir () && !fi.isSymLink () && !fi.isJunction ();
    }

    inline bool plainFile (QFileInfo const& fi)
    {
      return fi.exists () && fi.isFile () && !fi.isSymLink () && !fi.isJunction ();
    }

    struct Removed
    {
      int files {0};
      qint64 bytes {0};
      int failed {0};
      int left {0};     // WAV lasciati perche' recenti (forse in uso)
    };

    inline void removeIf (QFileInfo const& fi, Removed& r)
    {
      qint64 const size = fi.size ();
      if (QFile::remove (fi.absoluteFilePath ())) {++r.files; r.bytes += size;}
      else ++r.failed;
    }

    // ---- registri verbosi vecchi ----
    inline Removed pruneVerboseCopies (QDir const& appData, int days, QDate const& today)
    {
      Removed r;
      if (days <= 0) return r;
      struct Folder {char const * name; char const * pattern; bool fromName;};
      for (auto const& f : {Folder {"verbose-archive", "NBMODES-verbose-*.log", true},
                            Folder {"verbose-logs", "NBMODES-verbose*.log", false}})
        {
          QFileInfo const dirInfo {appData.absoluteFilePath (QString::fromLatin1 (f.name))};
          if (!plainDir (dirInfo)) continue;
          QDir const dir {dirInfo.absoluteFilePath ()};
          for (auto const& fi : dir.entryInfoList ({QString::fromLatin1 (f.pattern)}, QDir::Files | QDir::NoSymLinks | QDir::Hidden))
            {
              if (!plainFile (fi) || fi.fileName ().compare (QStringLiteral ("NBMODES-verbose.log"), Qt::CaseInsensitive) == 0)
                continue;   // il file in uso sta nella cartella dei dati, ma per sicurezza mai lui
              if (expired (copyDay (fi.fileName (), fi.lastModified (), f.fromName), today, days)) removeIf (fi, r);
            }
        }
      return r;
    }

    // ---- avanzo della voce 484 ----
    inline Removed cleanOldLateFolder (QString const& folder, QDateTime const& now, qint64 minAgeSecs = 600)
    {
      Removed r;
      QFileInfo const dirInfo {folder};
      if (!plainDir (dirInfo)) return r;
      QDir const dir {dirInfo.absoluteFilePath ()};
      for (auto const& fi : dir.entryInfoList ({QStringLiteral ("*.wav")}, QDir::Files | QDir::NoSymLinks | QDir::Hidden))
        if (!plainFile (fi)) continue;
        else if (oldEnough (fi.lastModified (), now, minAgeSecs)) removeIf (fi, r);
        else ++r.left;
      // rmdir toglie solo una cartella vuota (mai il contenuto)
      if (dir.entryList (QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System).isEmpty ())
        QDir {}.rmdir (dirInfo.absoluteFilePath ());
      return r;
    }

    inline QString megabytes (qint64 bytes)
    {
      return QString::number (bytes / (1024.0 * 1024.0), 'f', 1);
    }

    // tutto insieme, nel thread di sottofondo. Le date dell'ultima volta stanno in NBMODES-verbose.cfg (cartella dei
    // dati, come le scelte del registro). Torna le righe per il registro (vuote = niente da dire)
    inline QStringList runAtStart (QDir const& appData, QString const& oldLateFolder, QDateTime const& now)
    {
      QStringList lines;
      QSettings s {appData.absoluteFilePath (QStringLiteral ("NBMODES-verbose.cfg")), QSettings::IniFormat};
      int const days = qBound (0, s.value (QStringLiteral ("archive_days"), 30).toInt (), 3650);
      QDate const today = now.date ();
      if (dueToday (s.value (QStringLiteral ("housekeeping_day")).toDate (), today))
        {
          auto const r = pruneVerboseCopies (appData, days, today);
          s.setValue (QStringLiteral ("housekeeping_day"), today);
          if (r.files || r.failed)
            lines << QStringLiteral ("Registri verbosi vecchi (oltre %1 giorni, verbose-archive e verbose-logs): %2 file tolti, %3 MB%4")
                       .arg (days).arg (r.files).arg (megabytes (r.bytes))
                       .arg (r.failed ? QStringLiteral (", %1 non tolti").arg (r.failed) : QString {});
        }
      if (!s.value (QStringLiteral ("old_late_folder_cleaned"), false).toBool ())
        {
          bool const existed = QFileInfo::exists (oldLateFolder);
          auto const r = cleanOldLateFolder (oldLateFolder, now);
          bool const gone = !QFileInfo::exists (oldLateFolder);
          // fatto una volta sola: quando non resta nessun WAV (anche se restano decoded.txt, timer.out o decodium/ della
          // versione di prima, che la decisione non comprende). Se una versione vecchia la sta ancora usando (WAV
          // recenti) o un WAV non si e' potuto togliere, si riprova al prossimo avvio
          bool const done = gone || !existed || (!r.left && !r.failed);
          if (done) s.setValue (QStringLiteral ("old_late_folder_cleaned"), true);
          if (existed && (r.files || r.failed || gone))
            lines << QStringLiteral ("Cartella comune di prima della fase tardiva (%1): %2 WAV tolti, %3 MB, cartella %4")
                       .arg (QDir::toNativeSeparators (oldLateFolder)).arg (r.files).arg (megabytes (r.bytes))
                       .arg (gone ? QStringLiteral ("tolta") : done ? QStringLiteral ("lasciata (restano altri file)")
                                                                     : QStringLiteral ("lasciata, si riprova al prossimo avvio"));
        }
      s.sync ();
      return lines;
    }
  }
}

#endif
