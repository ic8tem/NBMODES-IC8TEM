// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, IC8TEM: «tronca il log verboso a 1 giorno quello attuale, e gli altri li metti a riposo. nel menù
// file metti una opzione per la formazione del log verboso»): all'avvio, prima che il registro si apra, NBMODES-verbose.log
// tiene solo gli ultimi N giorni (di serie 1); le righe piu' vecchie vanno «a riposo» nella cartella verbose-archive, un
// file per giorno (NBMODES-verbose-AAAA-MM-GG.log), e l'archivio si sfoltisce dopo M giorni (di serie 30; 0 = mai).
// Le scelte stanno in NBMODES-verbose.cfg nella cartella dei dati (le scrive il menu File › Log verboso), perche' il
// registro parte prima delle impostazioni del programma. Niente rotazione di Boost (il 2/12 fermava la scrittura).
//
// IC8TEM-Claude (22/12, voce 549, IC8TEM: «sì, fai le tre correzioni della 549»; IK0LYL, macOS 10.15, rapporto del 21/12
// 23:00: avvio fermo da 135 s qui dentro, finestra mai comparsa):
//  - la data si confronta come testo: prima ogni riga passava da QDateTime::fromString (26 dei 32 us a riga);
//  - di un registro enorme si legge solo la fine: il resto entra nell'archivio con una rinomina, e la finestra non aspetta;
//  - chiudere a forza a meta' non perde e non raddoppia righe (prima 20.000 righe diventavano 40.000);
//  - il limite dei giorni e' in UTC come le righe del registro (Logger.cpp: utc_clock), prima era in ora locale.
#ifndef NBM_VERBOSE_REST_HPP
#define NBM_VERBOSE_REST_HPP

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QThread>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>
#ifdef Q_OS_WIN
#include <wchar.h>
#endif

// Ogni operazione sul disco dell'archiviazione passa da qui. Nel programma vale sempre vero; test_nbm_verbose_rest la
// ridefinisce per far fallire, o interrompere, una qualsiasi di esse
#ifndef NBM_REST_DISK_OP
#define NBM_REST_DISK_OP() true
#endif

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

  // data e ora di una riga «[CANALE][AAAA-MM-GG hh:mm:ss.uuuuuu][livello] ...»: puntatore ai 19 caratteri, nullptr se la
  // riga non ne ha. AAAA-MM-GG hh:mm:ss e' gia' in ordine alfabetico: per confrontare due orari basta memcmp
  inline char const * verboseLineStamp (char const * line, qint64 size)
  {
    if (size < 24 || line[0] != '[') return nullptr;
    qint64 at = 1;
    while (at <= 16 && at + 1 < size && !(line[at] == ']' && line[at + 1] == '[')) ++at;
    if (at > 16 || size < at + 21) return nullptr;
    char const * const t = line + at + 2;
    static char const shape[] = "dddd-dd-dd dd:dd:dd";
    for (int i = 0; i < 19; ++i)
      if (shape[i] == 'd' ? (t[i] < '0' || t[i] > '9') : t[i] != shape[i]) return nullptr;
    return t;
  }

  // Archiviazione a prova di chiusura forzata. L = NBMODES-verbose.log:
  //  1. si legge L: le righe da tenere in L.nuovo, quelle vecchie in un .part per giorno, che porta nel nome il peso che il
  //     file d'archivio di quel giorno aveva prima (NBMODES-verbose-AAAA-MM-GG.log.PESO.part). Di un registro oltre
  //     SplitLimit si legge solo la fine: i primi T byte andranno in archivio interi (T = 0: niente);
  //  2. L.nuovo diventa L.N.T.pronto, con N = peso di L: la lettura e' completa;
  //  3. L diventa L.N.T.prima e .pronto diventa L;
  //  4. ogni .part si aggiunge al suo giorno; .prima si taglia ai primi T byte ed entra in archivio, o si cancella.
  // Al prossimo avvio i nomi dicono dove si era rimasti (resume).
  namespace verboserest
  {
    // per ogni giorno da tenere, al massimo per tre (un giorno normale pesa da 1 a 32 MB, e il tetto di tutti i registri e'
    // 200): oltre, all'avvio si leggerebbe per troppo tempo prima della finestra
    inline constexpr qint64 SplitLimit {64 << 20};
    inline constexpr qint64 Block {1 << 20};

    // rinomina di sistema: QFile::rename, se non riesce, copia il file, e una chiusura a meta' copia lascerebbe un file
    // incompleto con il nome buono. Su Windows si riprova: l'antivirus puo' tenere aperto un file appena scritto
    inline bool renameFile (QString const& from, QString const& to)
    {
      if (!NBM_REST_DISK_OP () || QFile::exists (to)) return false;
#ifdef Q_OS_WIN
      auto const a = QDir::toNativeSeparators (from).toStdWString ();
      auto const b = QDir::toNativeSeparators (to).toStdWString ();
      for (int i = 0; i < 5; ++i)
        {
          if (i) QThread::msleep (20);
          if (0 == ::_wrename (a.c_str (), b.c_str ())) return true;
        }
      return false;
#else
      return 0 == std::rename (QFile::encodeName (from).constData (), QFile::encodeName (to).constData ());
#endif
    }

    inline bool removeFile (QString const& path) {return !QFile::exists (path) || (NBM_REST_DISK_OP () && QFile::remove (path));}
    inline bool openFile (QFile& f, QIODevice::OpenMode mode) {return NBM_REST_DISK_OP () && f.open (mode);}
    inline bool writeAll (QFile& f, char const * data, qint64 size)
    {
      return !size || (NBM_REST_DISK_OP () && f.write (data, size) == size);
    }
    // disco pieno: QFile lo dice solo quando scarica il suo buffer
    inline bool flushFile (QFile& f) {return NBM_REST_DISK_OP () && f.flush ();}
    // vuoto alla fine del file, e anche se la lettura non riesce: allora atEnd () resta falso per sempre
    inline QByteArray readBlock (QFile& f, qint64 size = Block) {return NBM_REST_DISK_OP () ? f.read (size) : QByteArray {};}

    // giorno AAAA-MM-GG che esiste: una riga rovinata si tratta come una senza data
    inline bool validDay (char const * stamp)
    {
      return QDate::fromString (QString::fromLatin1 (stamp, 10), Qt::ISODate).isValid ();
    }

    // primo orario in un pezzo di registro, o il piu' recente (non l'ultimo: un PC con la pila scarica scrive anche righe
    // del 2009); vuoto se non ce n'e'
    inline QByteArray stampIn (QByteArray const& text, bool latest)
    {
      QByteArray found;
      for (int pos = 0; pos < text.size () && (latest || found.isEmpty ());)
        {
          int const nl = text.indexOf ('\n', pos);
          int const next = nl < 0 ? text.size () : nl + 1;
          char const * const t = verboseLineStamp (text.constData () + pos, next - pos);
          bool const later = t && (found.isEmpty () || std::memcmp (t, found.constData (), 19) > 0);
          if (later && validDay (t)) found = QByteArray {t, 19};
          pos = next;
        }
      return found;
    }

    inline QString newPath (QString const& log) {return log + QStringLiteral (".nuovo");}

    // .pronto e .prima, con i loro due numeri; path vuoto se non c'e'
    struct Work
    {
      QString path;
      qint64 size {0};
      qint64 head {0};
    };

    inline Work work (QString const& log, qint64 size, qint64 head, QString const& kind)
    {
      return {log + '.' + QString::number (size) + '.' + QString::number (head) + kind, size, head};
    }

    inline Work findWork (QString const& log, QString const& kind)
    {
      QFileInfo const l {log};
      for (auto const& name : l.dir ().entryList ({l.fileName () + QStringLiteral (".*.*") + kind}, QDir::Files, QDir::Name))
        {
          auto const numbers = name.mid (l.fileName ().size () + 1).split ('.');
          bool a = false, b = false;
          auto const w = work (log, numbers.value (0).toLongLong (&a), numbers.value (1).toLongLong (&b), kind);
          if (a && b) return w;
        }
      return {};
    }

    // un'altra istanza sta archiviando: ci sono i suoi file di lavoro (e non, per esempio, un .zip fatto dall'operatore)
    inline bool working (QString const& log)
    {
      return QFile::exists (newPath (log)) || !findWork (log, QStringLiteral (".pronto")).path.isEmpty ()
        || !findWork (log, QStringLiteral (".prima")).path.isEmpty ();
    }

    inline QStringList parts (QDir const& archive)
    {
      return archive.entryList ({QStringLiteral ("NBMODES-verbose-*.log.*.part")}, QDir::Files, QDir::Name);
    }

    // butta via una lettura che non vale; per ultimo il file che lo dice (.nuovo, o il .pronto di un registro poi cresciuto)
    inline bool discard (QDir const& archive, QString const& marker)
    {
      for (auto const& name : parts (archive))
        if (!removeFile (archive.absoluteFilePath (name))) return false;
      return removeFile (marker);
    }

    // file d'archivio di un giorno; «n» oltre 1 per un secondo file dello stesso giorno: -2, -3...
    inline QString dayPath (QDir const& archive, QString const& day, int n = 1)
    {
      auto const number = n > 1 ? '-' + QString::number (n) : QString {};
      return archive.absoluteFilePath (QStringLiteral ("NBMODES-verbose-") + day + number + QStringLiteral (".log"));
    }

    // un file che diventa da solo un file di quel giorno, con il primo nome libero
    inline bool renameToDay (QString const& from, QDir const& archive, QString const& day)
    {
      int n = 1;
      while (QFile::exists (dayPath (archive, day, n))) ++n;
      return renameFile (from, dayPath (archive, day, n));
    }

    // peso del giorno prima che una 1.12.0, poi chiusa a forza, ci aggiungesse le righe che sono ancora nel registro: il
    // punto dove c'e' gia' la prima. A blocchi, e non in un giorno piu' grande di quanto si legge del registro: la finestra
    // aspetta
    inline qint64 weightBefore (QString const& day, QByteArray const& firstLine)
    {
      QFile f {day};
      if (f.size () > 3 * SplitLimit || !f.open (QIODevice::ReadOnly)) return f.size ();
      QByteArray text;   // comincia sempre a inizio riga, al byte «at»
      for (qint64 at = 0;;)
        {
          auto const block = f.read (Block);
          text += block;
          for (int i = 0; (i = text.indexOf (firstLine, i)) >= 0; ++i)
            if (!i || '\n' == text[i - 1]) return at + i;
          if (block.isEmpty ()) return f.size ();
          int const lines = text.lastIndexOf ('\n') + 1;
          at += lines;
          text.remove (0, lines);
        }
    }

    // byte di «part» gia' nel giorno, dopo i primi «weight»: un'aggiunta interrotta. Se poi li' c'e' altro (una versione
    // vecchia che ha archiviato nel frattempo) contano le righe intere uguali: il resto si aggiunge in fondo, non si tronca
    // mai niente. -1 se non si legge
    inline qint64 alreadyAdded (QFile& part, QFile& day, qint64 weight)
    {
      qint64 const size = qMin (day.size () - weight, part.size ());
      if (size <= 0) return 0;
      if (!day.seek (weight)) return -1;
      qint64 lines = 0;
      for (qint64 same = 0; same < size;)
        {
          auto const a = readBlock (day, qMin (size - same, Block));
          auto const b = readBlock (part, a.size ());
          if (a.isEmpty () || b.size () != a.size ()) return -1;
          int const equal = int (std::mismatch (a.begin (), a.end (), b.begin ()).first - a.begin ());
          int const nl = a.left (equal).lastIndexOf ('\n');
          if (nl >= 0) lines = same + nl + 1;
          if (equal < a.size ()) return lines;
          same += equal;
        }
      return size;
    }

    // falso se qualcosa resta da aggiungere (disco pieno, file in uso)
    inline bool mergeParts (QDir const& archive)
    {
      bool all = true;
      for (auto const& name : parts (archive))
        {
          auto const body = name.left (name.size () - 5);
          int const dot = body.lastIndexOf ('.');
          auto const from = archive.absoluteFilePath (name);
          qint64 const weight = body.mid (dot + 1).toLongLong ();
          QFile in {from}, out {archive.absoluteFilePath (body.left (dot))};
          // il giorno non c'e' ancora, oppure non si lascia scrivere (sola lettura, permessi) e non ha ancora preso niente:
          // le righe restano in un file loro, se no l'archiviazione si fermerebbe qui a ogni avvio
          if (!out.exists () || (!openFile (out, QIODevice::ReadWrite) && out.size () == weight))
            {
              all = renameToDay (from, archive, body.mid (16, 10)) && all;
              continue;
            }
          bool ok = out.isOpen () && openFile (in, QIODevice::ReadOnly);
          qint64 const added = ok ? alreadyAdded (in, out, weight) : -1;
          ok = added >= 0 && in.seek (added) && out.seek (out.size ());
          while (ok && !in.atEnd ())
            {
              auto const block = readBlock (in);
              ok = !block.isEmpty () && writeAll (out, block.constData (), block.size ());
            }
          ok = ok && flushFile (out);
          in.close ();
          out.close ();
          all = ok && removeFile (from) && all;
        }
      return all;
    }

    // un file intero in archivio, con il giorno della sua riga piu' recente: con quello della prima la regola dei giorni
    // toglierebbe anche righe recenti
    inline bool archiveWhole (QString const& path, QDir const& archive)
    {
      QFile f {path};
      if (!openFile (f, QIODevice::ReadOnly) || !archive.mkpath (QStringLiteral ("."))) return false;
      f.seek (qMax (qint64 {0}, f.size () - Block));
      auto day = QString::fromLatin1 (stampIn (readBlock (f), true).left (10));
      f.close ();
      auto const today = QDateTime::currentDateTimeUtc ().date ().toString (Qt::ISODate);
      if (day.isEmpty () || day > today) day = today;   // senza date, o scritte con l'orologio avanti
      return renameToDay (path, archive, day);
    }

    // i primi «head» byte; l'ora del file resta quella dell'ultima riga («Segnala problema» legge le copie recenti)
    inline bool cutFile (QString const& path, qint64 head)
    {
      auto const written = QFileInfo {path}.lastModified ();
      QFile f {path};
      if (f.size () <= head) return true;
      if (!openFile (f, QIODevice::ReadWrite) || !NBM_REST_DISK_OP () || !f.resize (head)) return false;
      f.setFileTime (written, QFileDevice::FileModificationTime);
      return true;
    }

    // dal passo 3 in poi, da dove i nomi dicono che si era arrivati. Falso se resta qualcosa: si riprova al prossimo avvio
    inline bool resume (QString const& log, QDir const& archive)
    {
      auto const ready = findWork (log, QStringLiteral (".pronto"));
      auto before = findWork (log, QStringLiteral (".prima"));
      bool const logThere = QFile::exists (log);
      if (ready.path.isEmpty ())
        {
          if (QFile::exists (newPath (log))) return discard (archive, newPath (log));   // lettura a meta', L e' intero
        }
      else if (logThere && !before.path.isEmpty ())
        {
          // .pronto non era entrato al posto di L, e questo L e' di una sessione venuta dopo: non si tocca
          if (!mergeParts (archive) || !archiveWhole (ready.path, archive)) return false;
        }
      else if (logThere && QFileInfo {log}.size () != ready.size)
        return discard (archive, ready.path);   // L e' cresciuto dopo la lettura
      else
        {
          if (logThere)
            {
              before = work (log, ready.size, ready.head, QStringLiteral (".prima"));
              if (!renameFile (log, before.path)) return false;
            }
          if (!renameFile (ready.path, log))
            {
              if (!before.path.isEmpty ()) renameFile (before.path, log);   // si rimette L, che e' intero
              return false;
            }
        }
      bool const merged = mergeParts (archive);
      if (before.path.isEmpty ()) return merged;
      // la parte grande entra dopo i pezzi: se prendesse prima il nome del loro giorno, il peso scritto nel nome di un pezzo
      // rimasto fuori non varrebbe piu', e le sue righe potrebbero raddoppiare
      return before.head ? cutFile (before.path, before.head) && merged && archiveWhole (before.path, archive)
        : removeFile (before.path) && merged;
    }

    struct Split
    {
      bool ok {true};
      qint64 bytes {0};   // letti
      qint64 moved {0};   // righe nei .part
      qint64 kept {0};    // righe in out
      int days {0};
    };

    // passo 1, da dove si trova «in» alla fine. Si legge a blocchi e si scrivono insieme le righe di fila che vanno nello
    // stesso file. «again»: una 1.12.0 chiusa a forza ne ha gia' messe in archivio una parte
    inline Split split (QFile& in, QDir const& archive, QByteArray const& cutoff, QFile& out, bool again)
    {
      Split r;
      std::map<QByteArray, std::unique_ptr<QFile>> days;
      auto const partOf = [&] (QByteArray const& d, QByteArray const& line) {
          auto& f = days[d];
          if (!f)
            {
              auto const target = dayPath (archive, QString::fromLatin1 (d));
              qint64 const weight = again ? weightBefore (target, line) : QFileInfo {target}.size ();
              f.reset (new QFile {target + '.' + QString::number (weight) + QStringLiteral (".part")});
              r.ok = openFile (*f, QIODevice::WriteOnly | QIODevice::Truncate);
            }
          return f.get ();
        };
      QByteArray day {"0000-00-00"};   // ultimo giorno letto
      QFile * part = nullptr;    // il suo .part, quando serve
      QFile * to = &out;         // dove va la riga in corso: una riga senza data segue quella prima
      bool start = true;         // si e' all'inizio di una riga
      std::vector<char> block (static_cast<std::size_t> (Block));
      std::size_t tail = 0;      // inizio di una riga spezzata, riportato in testa al blocco
      for (bool end = false; r.ok && !end;)
        {
          qint64 const n = NBM_REST_DISK_OP () ? in.read (block.data () + tail, qint64 (block.size () - tail)) : -1;
          if (n < 0) {r.ok = false; break;}
          r.bytes += n;
          end = !n;
          char const * const b = block.data ();
          std::size_t const size = tail + std::size_t (n);
          std::size_t pos = 0, run = 0;   // [run, pos) aspetta di essere scritto in «to»
          while (r.ok && pos < size)
            {
              auto const * const nl = static_cast<char const *> (std::memchr (b + pos, '\n', size - pos));
              if (!nl && !end && (pos || size < block.size ())) break;   // il resto della riga e' nel blocco dopo
              std::size_t const next = nl ? std::size_t (nl - b) + 1 : size;
              char const * const t = start ? verboseLineStamp (b + pos, qint64 (next - pos)) : nullptr;
              bool const sameDay = t && !std::memcmp (day.constData (), t, 10);
              if (t && (sameDay || validDay (t)))
                {
                  if (!sameDay)
                    {
                      day = QByteArray {t, 10};
                      part = nullptr;
                    }
                  bool const keep = std::memcmp (t, cutoff.constData (), 19) >= 0;
                  if (!keep && !part) part = partOf (day, QByteArray::fromRawData (b + pos, int (next - pos)));
                  QFile * const dest = keep ? &out : part;
                  if (dest != to)
                    {
                      r.ok = r.ok && writeAll (*to, b + run, qint64 (pos - run));
                      run = pos;
                      to = dest;
                    }
                }
              if (start) ++(to == &out ? r.kept : r.moved);
              start = nl != nullptr;
              pos = next;
            }
          r.ok = r.ok && writeAll (*to, b + run, qint64 (pos - run));
          tail = size - pos;
          if (tail) std::memmove (block.data (), b + pos, tail);
        }
      for (auto const& d : days) r.ok = r.ok && flushFile (*d.second);
      r.ok = r.ok && flushFile (out);
      r.days = int (days.size ());
      return r;
    }

    // sposta in archivio le righe piu' vecchie di keepDays; torna una riga di riepilogo per il registro (vuota = niente)
    inline QString restVerboseLog (QDir const& appData, VerboseOptions const& o, QDateTime const& now,
                                   qint64 splitLimit = SplitLimit)
    {
      QString const log = appData.absoluteFilePath (QStringLiteral ("NBMODES-verbose.log"));
      QDir const archive {appData.absoluteFilePath (QStringLiteral ("verbose-archive"))};
      QDateTime const nowUtc = now.toUTC ();
      // in formato ISO: con un formato scritto a mano QDateTime userebbe le cifre della lingua del sistema
      QByteArray const cutoff = nowUtc.addDays (-o.keepDays).toString (Qt::ISODate).left (19).replace ('T', ' ').toLatin1 ();
      QString summary;

      bool const resumed = resume (log, archive);
      // .tmp di una versione fino alla 1.12.0 chiusa a forza mentre archiviava: senza registro e' lui il registro, se no
      // e' una copia incompleta e dice che una parte delle righe e' gia' in archivio: si toglie ad archiviazione finita
      auto const old = log + QStringLiteral (".tmp");
      if (resumed && QFile::exists (old) && !QFile::exists (log)) renameFile (old, log);
      QFile in {log};
      if (!resumed)
        summary = QStringLiteral ("Log verboso: archiviazione precedente non finita, si riprova al prossimo avvio");
      else if (in.open (QIODevice::ReadOnly))
        {
          QByteArray first;
          for (QByteArray text; first.isEmpty () && in.pos () < splitLimit && !(text = readBlock (in, 1 << 16)).isEmpty ();)
            first = stampIn (text, false);
          if (first >= cutoff) removeFile (old);
          else if (!first.isEmpty () && archive.mkpath (QStringLiteral (".")))
            {
              qint64 const limit = splitLimit * qMin (o.keepDays, 3);
              qint64 head = 0;
              QFile out {newPath (log)};
              Split r;
              if (in.size () > limit)
                {
                  head = in.size () - limit;
                  in.seek (head);
                  auto const text = readBlock (in);
                  r.ok = !text.isEmpty ();
                  head += text.indexOf ('\n') + 1;   // da dove comincia una riga
                }
              r.ok = r.ok && in.seek (head) && openFile (out, QIODevice::WriteOnly | QIODevice::Truncate);
              if (r.ok) r = split (in, archive, cutoff, out, QFile::exists (old));
              in.close ();
              out.close ();
              if (!r.ok || !renameFile (newPath (log), work (log, head + r.bytes, head, QStringLiteral (".pronto")).path))
                {
                  discard (archive, newPath (log));
                  summary = QStringLiteral ("Log verboso: archiviazione non riuscita (disco pieno?), resta com'era");
                }
              else if (!resume (log, archive))
                summary = QStringLiteral ("Log verboso: archiviazione non finita, si riprova al prossimo avvio");
              else
                {
                  removeFile (old);
                  summary = QStringLiteral ("Log verboso: %1 righe a riposo in verbose-archive (%2 giorni), %3 tenute "
                                            "nel file attuale (ultimi %4 giorni)")
                    .arg (r.moved).arg (r.days).arg (r.kept).arg (o.keepDays);
                  if (head)
                    summary += QStringLiteral ("; registro grande, i primi %1 MB in archivio interi").arg (head >> 20);
                }
            }
        }
      // archivio: via i giorni piu' vecchi di archiveDays
      if (o.archiveDays > 0 && archive.exists ())
        {
          QDate const oldest = nowUtc.date ().addDays (-o.archiveDays);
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
  // sta nel namespace dei suoi pezzi: mainwindow.h ha anche nbm::resume (NbmResume.hpp), e da qui i nomi si scontrerebbero
  using verboserest::restVerboseLog;

  // filtro del registro verboso per Boost.Log fuori da Windows, uguale a quello scritto in WSJTXLogging.cpp per Windows.
  // IC8TEM-Claude (22/12, voce 549, IK0LYL, Mac): qui il debug di Hamlib si scriveva sempre, senza guardare «CAT della
  // radio in dettaglio»: era il 92% del registro, 1 MB ogni 3 minuti. Ora da info in su, errori CAT compresi
  inline QString verboseFilter (bool rigDebug)
  {
    return QStringLiteral ("!(%Channel% = \"RIGCTRL\" & %Severity% < %1)")
      .arg (rigDebug ? QStringLiteral ("debug") : QStringLiteral ("info"));
  }
}

#endif
