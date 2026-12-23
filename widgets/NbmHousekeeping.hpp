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
//  - IC8TEM-Claude (18/12, voce 494, IC8TEM: «al massimo 200 MB», oltre ai 30 giorni): a ogni avvio, se i registri
//    verbosi (il file in uso piu' le copie di verbose-archive e verbose-logs) superano 200 MB in tutto, si tolgono le
//    copie piu' vecchie finche' si torna sotto. Il file in uso conta nel totale ma non si tocca mai. Ogni avvio e non
//    una volta al giorno: costa solo l'elenco di due cartelle, e un giorno con il CAT in dettaglio puo' scrivere molto.
//  - IC8TEM-Claude (18/12, voce 494 punto 3): disco con meno di 500 MB liberi, WAV salvati oltre 24 ore tolti dal piu'
//    vecchio finche' si torna alla soglia (freeDiskFromWavs; la finestra lo controlla ogni minuto, in sottofondo).
#ifndef NBM_HOUSEKEEPING_HPP
#define NBM_HOUSEKEEPING_HPP

#include "NbmSavedFiles.hpp"   // revisione 18/12: savedWavName usa la regola della pulizia P2
#include "NbmVerboseRest.hpp"  // voce 549: rinomina che non passa mai alla copia
#include <algorithm>
#include <functional>
#include <numeric>

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QString>
#include <QVector>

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
    // le copie del registro verboso (mai il file in uso, nemmeno con il suo nome in un'altra cartella)
    inline void forEachVerboseCopy (QDir const& appData, std::function<void (QFileInfo const&, bool fromName)> const& f)
    {
      struct Folder {char const * name; char const * pattern; bool fromName;};
      for (auto const& d : {Folder {"verbose-archive", "NBMODES-verbose-*.log", true},
                            Folder {"verbose-logs", "NBMODES-verbose*.log", false}})
        {
          QFileInfo const dirInfo {appData.absoluteFilePath (QString::fromLatin1 (d.name))};
          if (!plainDir (dirInfo)) continue;
          QDir const dir {dirInfo.absoluteFilePath ()};
          for (auto const& fi : dir.entryInfoList ({QString::fromLatin1 (d.pattern)}, QDir::Files | QDir::NoSymLinks | QDir::Hidden))
            {
              if (!plainFile (fi) || fi.fileName ().compare (QStringLiteral ("NBMODES-verbose.log"), Qt::CaseInsensitive) == 0)
                continue;   // il file in uso sta nella cartella dei dati, ma per sicurezza mai lui
              f (fi, d.fromName);
            }
        }
    }

    inline Removed pruneVerboseCopies (QDir const& appData, int days, QDate const& today)
    {
      Removed r;
      if (days <= 0) return r;
      forEachVerboseCopy (appData, [&] (QFileInfo const& fi, bool fromName) {
          if (expired (copyDay (fi.fileName (), fi.lastModified (), fromName), today, days)) removeIf (fi, r);
        });
      return r;
    }

    // ---- registri verbosi oltre i 200 MB (voce 494) ----
    static constexpr qint64 kVerboseCapBytes = qint64 {200} * 1024 * 1024;

    struct LogCopy
    {
      QString path;
      QDate day;            // dal nome (verbose-archive) o dall'ultima modifica; non valido = dall'ultima modifica
      QDateTime modified;
      qint64 size {0};
    };

    // funzione pura: quali copie togliere (indici in copies, dalla piu' vecchia) perche' il totale, file in uso
    // compreso, torni entro capBytes. Piu' vecchia = giorno prima, poi ultima modifica prima, poi nome (ordine fisso).
    // La copia piu' recente resta sempre (revisione avversaria: con «Tieni nel file attuale» a 7 giorni e il CAT in
    // dettaglio il file in uso da solo puo' passare i 200 MB, e senza questa regola sparirebbe a ogni avvio anche ieri,
    // la copia che serve per capire un problema). capBytes <= 0: nessun limite
    inline QVector<int> overCap (QVector<LogCopy> const& copies, qint64 inUseBytes, qint64 capBytes)
    {
      QVector<int> victims;
      if (capBytes <= 0) return victims;
      qint64 total = qMax<qint64> (0, inUseBytes);
      for (auto const& c : copies) total += qMax<qint64> (0, c.size);
      if (total <= capBytes) return victims;
      QVector<int> order (copies.size ());
      std::iota (order.begin (), order.end (), 0);
      auto const day = [&copies] (int i) {
        auto const& c = copies[i];
        return c.day.isValid () ? c.day : c.modified.date ();
      };
      std::sort (order.begin (), order.end (), [&] (int a, int b) {
          auto const da = day (a), db = day (b);
          // nessuna data (nemmeno l'ultima modifica): prima di tutte
          if (da != db) return !da.isValid () || (db.isValid () && da < db);
          if (copies[a].modified != copies[b].modified) return copies[a].modified < copies[b].modified;
          return copies[a].path < copies[b].path;
        });
      if (!order.isEmpty ()) order.removeLast ();   // la piu' recente resta
      for (int i : order)
        {
          if (total <= capBytes) break;
          victims << i;
          total -= qMax<qint64> (0, copies[i].size);
        }
      return victims;
    }

    // IC8TEM-Claude (22/12, voce 549): la parte vecchia di un registro enorme e' una copia sola (NbmVerboseRest.hpp), e
    // toglierla intera di 400 MB ne lascerebbe 64: se ne tiene la fine. Si scrive in un file accanto, che prende il nome
    // della copia quando e' completo; l'ora resta quella della copia («Segnala problema» legge quelle recenti). Torna i byte
    // tolti, 0 se non ci riesce
    inline QString shortened (QString const& copy) {return copy + QStringLiteral (".accorciata");}
    inline qint64 keepEnd (QFileInfo const& fi, qint64 bytes)
    {
      QString const copy {fi.absoluteFilePath ()};
#ifdef Q_OS_WIN
      if (!fi.isWritable ()) return 0;   // di sola lettura: non si toglierebbe, e si riscriverebbe per niente a ogni avvio
#endif
      QFile in {copy}, out {shortened (copy)};
      bool ok = in.open (QIODevice::ReadOnly) && in.seek (in.size () - bytes)
        && out.open (QIODevice::WriteOnly | QIODevice::Truncate);
      if (ok) in.readLine (1 << 20);   // da dove comincia una riga
      while (ok && !in.atEnd ())
        {
          auto const block = in.read (1 << 20);
          ok = !block.isEmpty () && out.write (block) == block.size ();
        }
      ok = ok && out.flush ();
      qint64 const kept = out.size ();
      if (ok) out.setFileTime (fi.lastModified (), QFileDevice::FileModificationTime);
      in.close ();
      out.close ();
      if (ok && QFile::remove (copy) && verboserest::renameFile (out.fileName (), copy)) return fi.size () - kept;
      if (QFile::exists (copy)) out.remove ();
      return 0;
    }

    // un accorciamento interrotto: se la copia c'e' ancora si butta, se no era gia' completo
    inline void finishShortened (QDir const& appData)
    {
      for (char const * folder : {"verbose-archive", "verbose-logs"})
        {
          QDir const dir {appData.absoluteFilePath (QString::fromLatin1 (folder))};
          if (!plainDir (QFileInfo {dir.absolutePath ()})) continue;
          for (auto const& name : dir.entryList ({shortened (QStringLiteral ("NBMODES-verbose*.log"))}, QDir::Files))
            {
              auto const from = dir.absoluteFilePath (name);
              auto const copy = from.left (from.size () - shortened ({}).size ());
              if (QFile::exists (copy)) QFile::remove (from);
              else verboserest::renameFile (from, copy);
            }
        }
    }

    inline Removed capVerboseCopies (QDir const& appData, qint64 capBytes, qint64 * totalBefore = nullptr,
                                     qint64 * totalAfter = nullptr)
    {
      Removed r;
      finishShortened (appData);
      QVector<LogCopy> copies;
      QVector<QFileInfo> infos;
      forEachVerboseCopy (appData, [&] (QFileInfo const& fi, bool fromName) {
          copies << LogCopy {fi.absoluteFilePath (), copyDay (fi.fileName (), fi.lastModified (), fromName),
                             fi.lastModified (), fi.size ()};
          infos << fi;
        });
      QFileInfo const inUse {appData.absoluteFilePath (QStringLiteral ("NBMODES-verbose.log"))};
      qint64 const inUseBytes = plainFile (inUse) ? inUse.size () : 0;
      qint64 total = inUseBytes;
      for (auto const& c : copies) total += c.size;
      if (totalBefore) *totalBefore = total;
      qint64 left = total;
      for (int i : overCap (copies, inUseBytes, capBytes))
        {
          left -= copies[i].size;
          // una copia che da sola vale piu' di un terzo del tetto si accorcia a quello che ci sta, meno un ottavo: senza
          // margine si riscriverebbe a ogni avvio per togliere pochi byte
          qint64 const room = capBytes - capBytes / 8 - left;
          qint64 const cut = copies[i].size > capBytes / 3 && room > 0 ? keepEnd (infos[i], room) : 0;
          if (cut) {++r.files; r.bytes += cut;}
          else removeIf (infos[i], r);
        }
      if (totalAfter) *totalAfter = total - r.bytes;
      return r;
    }

    // ---- disco quasi pieno: WAV salvati vecchi (voce 494, punto 3) ----
    // IC8TEM-Claude (18/12, voce 494, IC8TEM: con meno di 500 MB liberi «cancella i wav più vecchi e mantiene quelli a 1
    // giorno»): sotto i 500 MB liberi sul disco della cartella «save» si tolgono i WAV salvati piu' vecchi di 24 ore,
    // dal piu' vecchio, solo finche' lo spazio libero torna alla soglia. I WAV dell'ultimo giorno restano sempre, il file
    // in scrittura mai (e' comunque recente), niente fuori da «save» (niente sottocartelle: solo i WAV con i nomi di NBMODES li' dentro)
    static constexpr qint64 kMinFreeBytes = qint64 {500} * 1024 * 1024;
    static constexpr qint64 kKeepWavSecs = 24 * 3600;

    struct WavFile
    {
      QString path;
      QDateTime modified;
      qint64 size {0};
    };

    // funzione pura: quali WAV togliere (indici in files, dal piu' vecchio). freeBytes < 0 (spazio non letto) o
    // minFree <= 0: niente. Solo WAV con l'ultima modifica oltre keepSecs prima di now, mai inUse
    inline QVector<int> lowDiskWavVictims (QVector<WavFile> const& files, qint64 freeBytes, qint64 minFree,
                                           QDateTime const& now, QString const& inUse = {},
                                           qint64 keepSecs = kKeepWavSecs)
    {
      QVector<int> victims;
      if (freeBytes < 0 || minFree <= 0 || freeBytes >= minFree || !now.isValid ()) return victims;
      QVector<int> order;
      for (int i = 0; i < files.size (); ++i)
        {
          auto const& f = files[i];
          if (!f.modified.isValid () || f.modified.secsTo (now) <= keepSecs) continue;
          if (!inUse.isEmpty () && QFileInfo {f.path}.absoluteFilePath ().compare (QFileInfo {inUse}.absoluteFilePath (), Qt::CaseInsensitive) == 0)
            continue;
          order << i;
        }
      std::sort (order.begin (), order.end (), [&files] (int a, int b) {
          if (files[a].modified != files[b].modified) return files[a].modified < files[b].modified;
          return files[a].path < files[b].path;
        });
      qint64 freed = 0;
      for (int i : order)
        {
          if (freeBytes + freed >= minFree) break;
          victims << i;
          freed += qMax<qint64> (0, files[i].size);
        }
      return victims;
    }

    struct LowDisk
    {
      bool low {false};        // sotto la soglia prima della pulizia
      qint64 freeBefore {-1};
      Removed removed;
      int recentKept {0};      // WAV dell'ultimo giorno lasciati
    };

    // solo i nomi che scrive NBMODES nella cartella «save»: yyMMdd_hhmm[ss][...].wav (periodi, spezzoni dei ping, _S della
    // seconda scheda, WAV del QSO). La cartella la sceglie l'operatore: se ci tiene anche WAV suoi, quelli restano
    // IC8TEM-Claude (18/12, revisione avversaria della generale prima della 1.11.0): prima bastava che il nome cominciasse con
    // «aammgg_hhmm» e finisse in .wav, quindi anche un WAV dell'operatore come «251218_1045 IK0ABC.wav» poteva sparire.
    // Ora la stessa regola stretta della pulizia P2 (voci 458 e 474, NbmSavedFiles.hpp), solo .wav
    inline bool savedWavName (QString const& name)
    {
      if (!name.endsWith (QStringLiteral (".wav"), Qt::CaseInsensitive)) return false;
      return nbm::savedfiles::isProgramSavedName (name) || nbm::savedfiles::isPingSliceName (name);
    }

    // nel thread di sottofondo: freeBytes letto da chi chiama (QStorageInfo), cosi' le prove lo danno finto
    inline LowDisk freeDiskFromWavs (QString const& saveDir, qint64 freeBytes, QDateTime const& now,
                                     QString const& inUse = {}, qint64 minFree = kMinFreeBytes)
    {
      LowDisk d;
      d.freeBefore = freeBytes;
      d.low = freeBytes >= 0 && minFree > 0 && freeBytes < minFree;
      if (!d.low) return d;
      QFileInfo const dirInfo {saveDir};
      if (!plainDir (dirInfo)) return d;
      QDir const dir {dirInfo.absoluteFilePath ()};
      QVector<WavFile> files;
      QVector<QFileInfo> infos;
      for (auto const& fi : dir.entryInfoList ({QStringLiteral ("*.wav")}, QDir::Files | QDir::NoSymLinks | QDir::Hidden))
        {
          if (!plainFile (fi)) continue;
          if (!savedWavName (fi.fileName ())) continue;   // revisione: mai WAV con altri nomi
          files << WavFile {fi.absoluteFilePath (), fi.lastModified (), fi.size ()};
          infos << fi;
          if (fi.lastModified ().secsTo (now) <= kKeepWavSecs) ++d.recentKept;
        }
      for (int i : lowDiskWavVictims (files, freeBytes, minFree, now, inUse)) removeIf (infos[i], d.removed);
      return d;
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
      {
        // voce 494: dopo i 30 giorni, il tetto dei 200 MB (a ogni avvio)
        qint64 total = 0, after = 0;
        auto const r = capVerboseCopies (appData, kVerboseCapBytes, &total, &after);
        if (r.files || r.failed)
          lines << QStringLiteral ("Registri verbosi oltre %1 MB in tutto (erano %2 MB, file in uso compreso): %3 copie"
                                   " piu' vecchie tolte o accorciate, %4 MB%5%6")
                     .arg (kVerboseCapBytes / (1024 * 1024)).arg (megabytes (total)).arg (r.files).arg (megabytes (r.bytes))
                     .arg (r.failed ? QStringLiteral (", %1 non tolte").arg (r.failed) : QString {})
                     .arg (after > kVerboseCapBytes
                           ? QStringLiteral ("; ancora %1 MB: il file in uso e la copia piu' recente restano sempre").arg (megabytes (after))
                           : QString {});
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
