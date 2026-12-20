// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 543, IK0LYL su macOS 10.15: «Righe del registro dettagliato: 0»): cosa mette «Segnala
// problema» del registro verboso e dei rapporti di crash. Funzioni pure, provate da test_nbm_report_log.
// - Il registro scrive l'ora in UTC (Logger.cpp: attrs::utc_clock), il filtro «ultimi 15 minuti» la leggeva come ora
//   locale: in Italia (UTC+1) ogni riga sembrava vecchia di un'ora e lo zip aveva 0 righe, su ogni sistema. Ora si
//   confronta in UTC.
// - Le copie dei giorni passati stanno in verbose-archive (NBMODES-verbose-AAAA-MM-GG.log), non piu' in verbose-logs.
// - Dopo una chiusura improvvisa la segnalazione si fa al riavvio, spesso oltre i 15 minuti: si aggiungono le ultime
//   righe della sessione prima dell'ultimo «Log Start», con il segno se era finita bene («Log Finish») o no.
// - Rapporti di crash: i nostri (CrashReports/crash-*.txt) e, su macOS, quelli del sistema in
//   ~/Library/Logs/DiagnosticReports (.crash fino a 11, .ips da 12), solo quelli di NBMODES (bundle it.ic8tem.nbmodes o
//   NBMODES-IC8TEM.app: il programma principale su Mac si chiama ancora «wsjtx», il decoder «jt9»).
#ifndef NBM_REPORT_LOG_HPP
#define NBM_REPORT_LOG_HPP

#include <QByteArray>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QList>
#include <QString>
#include <QStringList>

#include <algorithm>
#include <deque>

namespace nbm
{
  namespace reportlog
  {
    // ora UTC di una riga del registro «[CANALE][AAAA-MM-GG hh:mm:ss.ffffff][livello] ...»; non valida se la riga non
    // comincia cosi' (righe di continuazione di un messaggio su piu' righe)
    inline QDateTime lineTimeUtc (QByteArray const& line)
    {
      if (line.size () < 22 || line.at (0) != '[') return {};
      int const close = line.indexOf (']');
      if (close < 1 || close > 16 || line.size () < close + 21 || line.at (close + 1) != '[') return {};
      // data e ora lette a parte e messe in UTC: un'ora che nel fuso locale non esiste (cambio dell'ora legale) resta valida
      auto const d = QDate::fromString (QString::fromLatin1 (line.mid (close + 2, 10)), QStringLiteral ("yyyy-MM-dd"));
      auto const h = QTime::fromString (QString::fromLatin1 (line.mid (close + 13, 8)), QStringLiteral ("hh:mm:ss"));
      if (!d.isValid () || !h.isValid () || line.at (close + 12) != ' ') return {};
      return QDateTime {d, h, Qt::UTC};
    }

    struct Extract
    {
      QByteArray recent;            // righe dal limite in poi (in UTC)
      qint64 recentLines {0};
      QByteArray previousTail;      // ultime righe prima dell'ultimo «Log Start» (fine della sessione precedente)
      qint64 previousTailLines {0};
      bool previousEndedClean {true};
      bool previousInRecent {false};   // la fine della sessione precedente e' gia' nelle righe recenti
    };

    // legge i file in ordine (dal piu' vecchio al registro in uso) riga per riga, senza tenerli in memoria
    inline Extract extract (QStringList const& sources, QDateTime const& cutoffUtc, int tailLines = 300)
    {
      Extract e;
      std::deque<QByteArray> ring;     // ultime righe viste
      std::deque<QByteArray> lastTail; // copia del ring al momento dell'ultimo «Log Start»
      bool keep = false;
      bool sawStart = false;
      QDateTime ringFirst;      // ora della prima riga con data nel ring (le piu' vecchie sono gia' uscite)
      QDateTime lastTailFirst;  // la stessa per la coda della sessione precedente
      for (auto const& s : sources)
        {
          QFile f {s};
          if (!f.open (QIODevice::ReadOnly)) continue;
          while (!f.atEnd ())
            {
              auto const l = f.readLine ();
              auto const t = lineTimeUtc (l);
              if (t.isValid ()) keep = t >= cutoffUtc;
              if (t.isValid () && l.contains ("] Log Start - "))
                {
                  sawStart = true;
                  lastTail = ring;
                  lastTailFirst = ringFirst;
                  ringFirst = QDateTime {};
                  ring.clear ();
                }
              if (keep) {e.recent += l; ++e.recentLines;}
              ring.push_back (l);
              if (int (ring.size ()) > tailLines)
                {
                  ring.pop_front ();
                  ringFirst = QDateTime {};
                  for (auto const& r : ring) {auto const rt = lineTimeUtc (r); if (rt.isValid ()) {ringFirst = rt; break;}}
                }
              else if (!ringFirst.isValid () && t.isValid ()) ringFirst = t;
            }
        }
      if (sawStart && !lastTail.empty ())
        {
          e.previousEndedClean = false;
          for (auto it = lastTail.rbegin (); it != lastTail.rend () && it - lastTail.rbegin () < 8; ++it)
            if (it->contains ("] Log Finish")) {e.previousEndedClean = true; break;}
          for (auto const& l : lastTail) {e.previousTail += l; ++e.previousTailLines;}
          // la coda e' gia' tutta fra le righe recenti solo se la sua riga piu' vecchia lo e' (revisione: prima si guardava
          // l'ora del «Log Start» della sessione attuale, e dopo un riavvio recente la fine della sessione caduta mancava)
          e.previousInRecent = lastTailFirst.isValid () && lastTailFirst >= cutoffUtc;
        }
      return e;
    }

    // file del registro da leggere: copie di verbose-archive e verbose-logs toccate dopo «since», poi quello in uso
    inline QStringList verboseSources (QDir const& data, QDateTime const& since)
    {
      QStringList out;
      QFileInfoList older;
      older += QDir {data.filePath (QStringLiteral ("verbose-archive"))}
        .entryInfoList ({QStringLiteral ("NBMODES-verbose*.log")}, QDir::Files);
      older += QDir {data.filePath (QStringLiteral ("verbose-logs"))}
        .entryInfoList ({QStringLiteral ("NBMODES-verbose*.log")}, QDir::Files);
      std::sort (older.begin (), older.end (), [] (QFileInfo const& a, QFileInfo const& b) {
          return a.lastModified () < b.lastModified ();
        });
      for (auto const& fi : older)
        if (fi.lastModified () >= since) out << fi.absoluteFilePath ();
      if (QFileInfo::exists (data.filePath (QStringLiteral ("NBMODES-verbose.log"))))
        out << data.filePath (QStringLiteral ("NBMODES-verbose.log"));
      return out;
    }

    // rapporti di crash recenti, dal piu' nuovo: i nostri (crash-*.txt) in ours, quelli di macOS in diagnostic (solo
    // se nelle prime righe c'e' NBMODES: il programma su Mac si chiama ancora wsjtx, come WSJT-X)
    inline QFileInfoList crashReports (QDir const& ours, QDir const& diagnostic, QDateTime const& since, int max = 3)
    {
      QFileInfoList out;
      auto const recent = [&since] (QFileInfoList l) {
          QFileInfoList r;
          for (auto const& fi : l) if (fi.lastModified () >= since) r << fi;
          return r;
        };
      int n = 0;
      for (auto const& fi : recent (ours.entryInfoList ({QStringLiteral ("crash-*.txt")}, QDir::Files, QDir::Time)))
        if (n++ < max) out << fi;
      n = 0;
      for (auto const& fi : recent (diagnostic.entryInfoList ({QStringLiteral ("wsjtx*.crash"), QStringLiteral ("wsjtx*.ips"),
                                                                QStringLiteral ("jt9*.crash"), QStringLiteral ("jt9*.ips"),
                                                                QStringLiteral ("nbmodes*.crash"), QStringLiteral ("nbmodes*.ips"),
                                                                QStringLiteral ("NBMODES*.crash"), QStringLiteral ("NBMODES*.ips")},
                                                               QDir::Files, QDir::Time)))
        {
          if (n >= max) break;
          QFile f {fi.absoluteFilePath ()};
          if (!f.open (QIODevice::ReadOnly)) continue;
          auto const head = f.read (16 * 1024);
          if (head.contains ("NBMODES") || head.contains ("it.ic8tem.nbmodes")) {out << fi; ++n;}
        }
      return out;
    }
  }
}

#endif
