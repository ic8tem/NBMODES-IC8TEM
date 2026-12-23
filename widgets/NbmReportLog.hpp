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
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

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

    // dove comincia la data nella riga, nullptr se non c'e' il posto per averla (le stesse condizioni di lineTimeUtc)
    inline char const * stampOf (char const * line, std::size_t size)
    {
      if (size < 22 || line[0] != '[') return nullptr;
      auto const * bracket = static_cast<char const *> (std::memchr (line, ']', std::min<std::size_t> (size, 17)));
      std::size_t const close = bracket ? std::size_t (bracket - line) : 0;
      return close < 1 || size < close + 21 || line[close + 1] != '[' ? nullptr : line + close + 2;
    }

    // legge i file in ordine (dal piu' vecchio al registro in uso) riga per riga, senza tenerli in memoria
    // IC8TEM-Claude (23/12, voce 681): interpretava la data di ogni riga, anche due volte, con la finestra ferma: circa un
    // secondo per MB sul PC di IC8TEM (8 MB veri: 8,7 s, ora 0,3), e un suo giorno arriva a 32 MB. Le righe dello stesso secondo hanno la stessa
    // data: si interpreta solo quando cambia. Si legge a pezzi da 256 kB, le ultime righe stanno in posti riusati.
    // Il risultato e' quello di prima, byte per byte (test_nbm_report_log_big)
    inline Extract extract (QStringList const& sources, QDateTime const& cutoffUtc, int tailLines = 300)
    {
      Extract e;
      std::size_t const room = std::size_t (std::max (1, tailLines));
      std::vector<std::string> ring (room);     // ultime righe viste
      std::size_t next = 0, count = 0;
      std::vector<std::string> lastTail;         // copia del ring al momento dell'ultimo «Log Start»
      bool keep = false;
      bool sawStart = false;
      char stamp[19] = {};
      bool stampValid = false;
      auto const oneLine = [&] (char const * l, std::size_t size) {
          bool dated = false;
          if (auto const * s = stampOf (l, size))
            {
              if (std::memcmp (s, stamp, sizeof stamp))
                {
                  std::memcpy (stamp, s, sizeof stamp);
                  auto const t = lineTimeUtc (QByteArray::fromRawData (l, int (std::min<std::size_t> (size, 64))));
                  stampValid = t.isValid ();
                  if (stampValid) keep = t >= cutoffUtc;
                }
              dated = stampValid;
            }
          if (dated && std::string_view {l, size}.find ("] Log Start - ") != std::string_view::npos)
            {
              sawStart = true;
              lastTail.clear ();
              for (std::size_t i = 0; i < count; ++i) lastTail.push_back (ring[(next + room - count + i) % room]);
              count = 0;
            }
          if (keep) {e.recent.append (l, int (size)); ++e.recentLines;}
          ring[next].assign (l, size);
          next = (next + 1) % room;
          if (count < room) ++count;
        };
      QByteArray buffer;
      for (auto const& s : sources)
        {
          QFile f {s};
          if (!f.open (QIODevice::ReadOnly | QIODevice::Unbuffered)) continue;
          buffer.clear ();
          for (;;)
            {
              auto const more = f.read (256 * 1024);
              if (more.isEmpty ()) break;
              buffer += more;
              char const * at = buffer.constData ();
              char const * const end = at + buffer.size ();
              while (auto const * nl = static_cast<char const *> (std::memchr (at, '\n', std::size_t (end - at))))
                {
                  oneLine (at, std::size_t (nl + 1 - at));
                  at = nl + 1;
                }
              buffer.remove (0, int (at - buffer.constData ()));
            }
          if (!buffer.isEmpty ()) oneLine (buffer.constData (), std::size_t (buffer.size ()));   // ultima riga senza a capo
        }
      if (sawStart && !lastTail.empty ())
        {
          e.previousEndedClean = false;
          for (auto it = lastTail.rbegin (); it != lastTail.rend () && it - lastTail.rbegin () < 8; ++it)
            if (it->find ("] Log Finish") != std::string::npos) {e.previousEndedClean = true; break;}
          QDateTime first;   // ora della prima riga con data della coda
          for (auto const& l : lastTail)
            {
              auto const line = QByteArray::fromRawData (l.data (), int (l.size ()));
              if (!first.isValid ()) first = lineTimeUtc (line);
              e.previousTail += line;
              ++e.previousTailLines;
            }
          // la coda e' gia' tutta fra le righe recenti solo se la sua riga piu' vecchia lo e' (revisione: prima si guardava
          // l'ora del «Log Start» della sessione attuale, e dopo un riavvio recente la fine della sessione caduta mancava)
          e.previousInRecent = first.isValid () && first >= cutoffUtc;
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
