// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, IC8TEM: «tronca il log verboso a 1 giorno quello attuale, e gli altri li metti a riposo. nel menù
// file metti una opzione per la formazione del log verboso»): all'avvio, prima che il registro si apra, NBMODES-verbose.log
// tiene solo gli ultimi N giorni (di serie 1); le righe piu' vecchie vanno «a riposo» nella cartella verbose-archive, un
// file per giorno (NBMODES-verbose-AAAA-MM-GG.log), e l'archivio si sfoltisce dopo M giorni (di serie 30; 0 = mai).
// Le scelte stanno in NBMODES-verbose.cfg nella cartella dei dati (le scrive il menu File › Log verboso), perche' il
// registro parte prima delle impostazioni del programma. Niente rotazione di Boost (il 2/12 fermava la scrittura).
#ifndef NBM_VERBOSE_REST_HPP
#define NBM_VERBOSE_REST_HPP

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QSettings>
#include <QString>
#include <QStringList>

namespace nbm
{
  struct VerboseOptions
  {
    int keepDays {1};       // giorni nel file attuale
    int archiveDays {30};   // giorni nell'archivio (0 = per sempre)
    bool rigDebug {false};  // CAT in dettaglio (debug della radio)
  };

  inline QString verboseConfigPath (QDir const& appData)
  {
    return appData.absoluteFilePath (QStringLiteral ("NBMODES-verbose.cfg"));
  }

  inline VerboseOptions readVerboseOptions (QDir const& appData)
  {
    VerboseOptions o;
    QSettings s {verboseConfigPath (appData), QSettings::IniFormat};
    o.keepDays = qBound (1, s.value (QStringLiteral ("keep_days"), 1).toInt (), 30);
    o.archiveDays = qBound (0, s.value (QStringLiteral ("archive_days"), 30).toInt (), 3650);
    o.rigDebug = s.value (QStringLiteral ("rig_debug"), false).toBool ();
    return o;
  }

  inline void writeVerboseOptions (QDir const& appData, VerboseOptions const& o)
  {
    QSettings s {verboseConfigPath (appData), QSettings::IniFormat};
    s.setValue (QStringLiteral ("keep_days"), o.keepDays);
    s.setValue (QStringLiteral ("archive_days"), o.archiveDays);
    s.setValue (QStringLiteral ("rig_debug"), o.rigDebug);
    s.sync ();
  }

  // data e ora di una riga «[CANALE][AAAA-MM-GG hh:mm:ss.uuuuuu][livello] ...»; non valida se la riga non ne ha
  inline QDateTime verboseLineTime (QByteArray const& line)
  {
    if (line.size () < 24 || line.at (0) != '[') return {};
    int const at = line.indexOf ("][", 1);
    if (at < 0 || at > 16 || line.size () < at + 21) return {};
    auto const text = QString::fromLatin1 (line.mid (at + 2, 19));
    return QDateTime::fromString (text, QStringLiteral ("yyyy-MM-dd HH:mm:ss"));
  }

  // sposta in archivio le righe piu' vecchie di keepDays; torna una riga di riepilogo per il registro (vuota = niente)
  inline QString restVerboseLog (QDir const& appData, VerboseOptions const& o, QDateTime const& now)
  {
    QString const path = appData.absoluteFilePath (QStringLiteral ("NBMODES-verbose.log"));
    QDir const archive {appData.absoluteFilePath (QStringLiteral ("verbose-archive"))};
    QDateTime const cutoff = now.addDays (-o.keepDays);
    QString summary;
    QFile in {path};
    if (in.exists () && in.open (QIODevice::ReadOnly))
      {
        // la prima riga con la data: se e' gia' dentro il periodo da tenere non c'e' niente da fare
        QDateTime first;
        while (!in.atEnd () && !first.isValid ()) first = verboseLineTime (in.readLine ());
        if (first.isValid () && first < cutoff)
          {
            in.seek (0);
            archive.mkpath (QStringLiteral ("."));
            QFile out {path + QStringLiteral (".tmp")};
            if (out.open (QIODevice::WriteOnly | QIODevice::Truncate))
              {
                QHash<QString, QFile *> days;
                qint64 moved = 0, kept = 0;
                bool keep = false;       // le righe senza data seguono quella prima
                QString day;
                while (!in.atEnd ())
                  {
                    auto const line = in.readLine ();
                    auto const t = verboseLineTime (line);
                    if (t.isValid ())
                      {
                        keep = t >= cutoff;
                        day = t.date ().toString (Qt::ISODate);
                      }
                    if (keep || day.isEmpty ())
                      {
                        out.write (line);
                        ++kept;
                        continue;
                      }
                    auto * f = days.value (day);
                    if (!f && !days.contains (day))
                      {
                        f = new QFile {archive.absoluteFilePath (QStringLiteral ("NBMODES-verbose-%1.log").arg (day))};
                        if (!f->open (QIODevice::WriteOnly | QIODevice::Append)) {delete f; f = nullptr;}
                        days.insert (day, f);
                      }
                    if (f) {f->write (line); ++moved;}
                    else {out.write (line); ++kept;}
                  }
                for (auto * f : days) delete f;
                out.close ();
                in.close ();
                if (QFile::remove (path) && QFile::rename (out.fileName (), path))
                  summary = QStringLiteral ("Log verboso: %1 righe a riposo in verbose-archive (%2 giorni), %3 tenute "
                                            "nel file attuale (ultimi %4 giorni)")
                    .arg (moved).arg (days.size ()).arg (kept).arg (o.keepDays);
                else
                  {
                    QFile::remove (out.fileName ());
                    summary = QStringLiteral ("Log verboso: non riesco a sostituire il file attuale, resta com'era");
                  }
              }
          }
      }
    // archivio: via i giorni piu' vecchi di archiveDays
    if (o.archiveDays > 0 && archive.exists ())
      {
        QDate const oldest = now.date ().addDays (-o.archiveDays);
        int removed = 0;
        for (auto const& name : archive.entryList ({QStringLiteral ("NBMODES-verbose-*.log")}, QDir::Files))
          {
            auto const d = QDate::fromString (name.mid (16, 10), Qt::ISODate);
            if (d.isValid () && d < oldest && QFile::remove (archive.absoluteFilePath (name))) ++removed;
          }
        if (removed)
          summary += (summary.isEmpty () ? QString {} : QStringLiteral ("; "))
            + QStringLiteral ("archivio: %1 giorni tolti (piu' vecchi di %2 giorni)").arg (removed).arg (o.archiveDays);
      }
    return summary;
  }
}

#endif
