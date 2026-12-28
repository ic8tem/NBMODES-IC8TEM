#include "NbmOtherAdifAppend.hpp"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutex>
#include <QMutexLocker>
#include <QSaveFile>

#include <algorithm>
#include <vector>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/stat.h>
#endif

namespace
{
  QString clean (QString const& path)
  {
    return path.trimmed ().isEmpty () ? QString {} : QDir::cleanPath (QFileInfo {QDir::fromNativeSeparators (path.trimmed ())}.absoluteFilePath ());
  }

  bool sameText (QString const& a, QString const& b)
  {
#ifdef Q_OS_WIN
    return a.compare (b, Qt::CaseInsensitive) == 0;
#else
    return a == b;
#endif
  }

  // la coda: la finestra aggiunge, il thread toglie. Si tiene solo per il tempo di leggerla o riscriverla
  QMutex& queueMutex () {static QMutex m; return m;}
  // una scrittura alla volta, anche se la finestra si e' rifatta (cambio di configurazione) col lavoro di prima in corso
  QMutex& flushMutex () {static QMutex m; return m;}

  constexpr qint64 kTail = 64 * 1024;
  constexpr int kAnchor = 256;

  // QSO gia' nel file: 8 byte l'uno. La prima volta si legge tutto (serve comunque la copia), poi solo quello che si e' aggiunto
  struct Index
  {
    QString path;
    qint64 size {-1};
    QByteArray anchor;               // ultimi byte letti: se ci sono ancora, il file e' soltanto cresciuto
    std::vector<quint64> keys;
  };
  Index& index () {static Index i; return i;}   // si usa solo con flushMutex

  bool refreshIndex (Index& ix, QString const& path, QFile& f)
  {
    auto const size = f.size ();
    bool grown = sameText (ix.path, path) && ix.size >= 0 && size >= ix.size;
    if (grown)
      grown = f.seek (ix.size - ix.anchor.size ()) && f.read (ix.anchor.size ()) == ix.anchor;
    if (!grown)
      {
        ix = {};
        ix.path = path;
        ix.size = 0;
      }
    if (!f.seek (ix.size)) {ix.size = -1; return false;}
    QByteArray data;
    qint64 at = ix.size;
    while (at < size)
      {
        auto const more = f.read (qMin<qint64> (1 << 20, size - at));
        if (more.isEmpty ()) {ix.size = -1; return false;}
        at += more.size ();
        ix.anchor = (ix.anchor + more.right (kAnchor)).right (kAnchor);
        data += more;
        auto const lower = data.toLower ();
        int start = 0;
        for (int end; (end = lower.indexOf ("<eor>", start)) >= 0; start = end + 5)
          if (auto const k = nbm::otheradif::qsoKey (data.mid (start, end - start))) ix.keys.push_back (k);
        data.remove (0, start);
        if (data.size () > (4 << 20)) data.clear ();   // non e' un ADIF: lo dira' la fine del file
      }
    ix.size = size;
    return true;
  }

#ifdef Q_OS_WIN
  // Apre solo per aggiungere: con FILE_APPEND_DATA e basta e' Windows stesso a non lasciar toccare i byte che ci sono gia'.
  // Si condivide tutto: l'altro programma non deve trovare il suo log bloccato da noi
  bool appendBytes (QString const& path, QByteArray const& bytes, qint64& written, QString& error)
  {
    written = 0;
    auto const native = QDir::toNativeSeparators (path);
    HANDLE const h = CreateFileW (reinterpret_cast<wchar_t const *> (native.utf16 ()), FILE_APPEND_DATA | SYNCHRONIZE,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {error = qt_error_string (int (GetLastError ())); return false;}
    DWORD n = 0;
    bool ok = WriteFile (h, bytes.constData (), DWORD (bytes.size ()), &n, nullptr);
    if (!ok) error = qt_error_string (int (GetLastError ()));
    written = n;
    FlushFileBuffers (h);   // corrente che va via: il QSO si toglie dalla coda solo quando e' sul disco
    CloseHandle (h);
    return ok && n == DWORD (bytes.size ());
  }
#else
  bool appendBytes (QString const& path, QByteArray const& bytes, qint64& written, QString& error)
  {
    written = 0;
    QFile f {path};
    if (!f.open (QIODevice::WriteOnly | QIODevice::Append | QIODevice::ExistingOnly | QIODevice::Unbuffered))
      {
        error = f.errorString ();
        return false;
      }
    written = qMax<qint64> (0, f.write (bytes));
    if (written != bytes.size ()) error = f.errorString ();
    return written == bytes.size ();
  }
#endif

  // Copia di «size» byte, in un file a parte finche' non e' intera: una copia a meta' non deve passare per quella di oggi
  bool copyFile (QFile& from, qint64 size, QString const& to, QString& error)
  {
    QSaveFile out {to};
    if (!from.seek (0)) {error = from.errorString (); return false;}
    if (!out.open (QIODevice::WriteOnly)) {error = out.errorString (); return false;}
    for (qint64 done = 0; done < size;)
      {
        auto const part = from.read (qMin<qint64> (1 << 20, size - done));
        if (part.isEmpty ()) {error = from.errorString (); return false;}
        if (out.write (part) != part.size ()) {error = out.errorString (); return false;}
        done += part.size ();
      }
    if (!out.commit ()) {error = out.errorString (); return false;}
    return true;
  }

  // Una copia al giorno per ogni file: <nome>.<sigla del percorso>.AAAAMMGG.adi
  bool dailyCopy (QFile& from, qint64 size, QString const& path, nbm::otheradif::Job const& job, QString& made, QString& error)
  {
    QDir const dir {job.copies};
    if (job.copies.isEmpty () || !QDir {}.mkpath (job.copies)) {error = QStringLiteral ("cartella delle copie non creata"); return false;}
#ifdef Q_OS_WIN
    auto const text = path.toCaseFolded ();
#else
    auto const text = path;
#endif
    auto const id = QString::fromLatin1 (QCryptographicHash::hash (text.toUtf8 (), QCryptographicHash::Md5).toHex ().left (8));
    auto const prefix = QFileInfo {path}.completeBaseName () + QLatin1Char ('.') + id + QLatin1Char ('.');
    auto const name = prefix + job.today.toString (QStringLiteral ("yyyyMMdd")) + QStringLiteral (".adi");
    if (dir.exists (name)) return true;
    if (!copyFile (from, size, dir.absoluteFilePath (name), error)) return false;
    made = dir.absoluteFilePath (name);
    QStringList mine;
    for (auto const& f : dir.entryList (QDir::Files, QDir::Name | QDir::Reversed)) if (f.startsWith (prefix) && f.endsWith (QLatin1String (".adi"))) mine << f;
    for (int i = nbm::otheradif::kKeptCopies; i < mine.size (); ++i)
      if (mine[i] != name) QFile::remove (dir.absoluteFilePath (mine[i]));   // mai quella di adesso (orologio indietro)
    return true;
  }

  QByteArray line (nbm::otheradif::Pending const& p)
  {
    return QJsonDocument {QJsonObject {{QStringLiteral ("file"), p.file}, {QStringLiteral ("adif"), QString::fromUtf8 (p.record)}}}.toJson (QJsonDocument::Compact) + '\n';
  }

  QList<nbm::otheradif::Pending> parseQueue (QByteArray const& data)
  {
    QList<nbm::otheradif::Pending> out;
    for (auto const& l : data.split ('\n'))
      {
        auto const o = QJsonDocument::fromJson (l).object ();   // una riga tagliata da un crash non si legge e si salta
        nbm::otheradif::Pending p {o.value (QStringLiteral ("file")).toString (), o.value (QStringLiteral ("adif")).toString ().toUtf8 ()};
        if (!p.file.isEmpty () && !p.record.isEmpty ()) out << p;
      }
    return out;
  }

  bool readQueue (QString const& path, QList<nbm::otheradif::Pending>& out)
  {
    QFile f {path};
    if (!f.exists ()) return true;
    if (!f.open (QIODevice::ReadOnly)) return false;
    out = parseQueue (f.readAll ());
    return f.error () == QFileDevice::NoError;
  }

  // Toglie dalla coda i QSO finiti nel file. Si rilegge: intanto la finestra puo' averne aggiunti altri
  bool dropDone (QString const& path, QList<nbm::otheradif::Pending> done, QString& error)
  {
    QMutexLocker lock {&queueMutex ()};
    QList<nbm::otheradif::Pending> now;
    if (!readQueue (path, now)) {error = QStringLiteral ("coda non leggibile"); return false;}
    QByteArray rest;
    for (auto const& p : now)
      {
        auto const it = std::find_if (done.begin (), done.end (), [&p] (nbm::otheradif::Pending const& d) {return d.file == p.file && d.record == p.record;});
        if (it != done.end ()) done.erase (it);
        else rest += line (p);
      }
    if (rest.isEmpty () && QFile::remove (path)) return true;
    QSaveFile out {path};
    if (!out.open (QIODevice::WriteOnly) || out.write (rest) != rest.size () || !out.commit ()) {error = out.errorString (); return false;}
    return true;
  }
}

namespace nbm
{
  namespace otheradif
  {
    QStringList setAppend (QStringList const& consents, QString const& baseCall, QString const& path, bool on)
    {
      auto const call = baseCall.trimmed ().toUpper ();
      QStringList out;
      for (auto const& c : consents) if (c.section (QLatin1Char ('|'), 0, 0) != call) out << c;
      if (on && !call.isEmpty () && !clean (path).isEmpty ()) out << call + QLatin1Char ('|') + clean (path);
      return out;
    }

    QString appendTarget (State const& s, QStringList const& consents, QString const& baseCall)
    {
      auto const call = baseCall.trimmed ().toUpper ();
      if (!s.on || s.path.isEmpty () || call.isEmpty ()) return {};
      for (auto const& c : consents)
        if (c.section (QLatin1Char ('|'), 0, 0) == call && sameText (c.section (QLatin1Char ('|'), 1), clean (s.path))) return clean (s.path);
      return {};
    }

    bool sameFileOnDisk (QString const& a, QString const& b)
    {
      if (sameFile (a, b)) return true;
#ifdef Q_OS_WIN
      auto const id = [] (QString const& path, BY_HANDLE_FILE_INFORMATION& info) {
          auto const native = QDir::toNativeSeparators (path);
          HANDLE const h = CreateFileW (reinterpret_cast<wchar_t const *> (native.utf16 ()), 0,
                                        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
          if (h == INVALID_HANDLE_VALUE) return false;
          bool const ok = GetFileInformationByHandle (h, &info);
          CloseHandle (h);
          return ok;
        };
      BY_HANDLE_FILE_INFORMATION x, y;
      return id (a, x) && id (b, y) && x.dwVolumeSerialNumber == y.dwVolumeSerialNumber
        && x.nFileIndexHigh == y.nFileIndexHigh && x.nFileIndexLow == y.nFileIndexLow;
#else
      struct stat x, y;
      return !::stat (QFile::encodeName (a).constData (), &x) && !::stat (QFile::encodeName (b).constData (), &y)
        && x.st_dev == y.st_dev && x.st_ino == y.st_ino;
#endif
    }

    bool enqueue (QString const& queuePath, Pending const& p, QString * error)
    {
      QMutexLocker lock {&queueMutex ()};
      QFile f {queuePath};
      bool ok = f.open (QIODevice::ReadWrite);
      if (ok)
        {
          QByteArray bytes;
          // riga tagliata da un crash: la nuova comincia a capo, cosi' non si perde anche lei
          if (f.size () > 0 && f.seek (f.size () - 1) && f.read (1) != "\n") bytes = "\n";
          bytes += line (p);
          ok = f.seek (f.size ()) && f.write (bytes) == bytes.size () && f.flush ();
        }
      if (!ok && error) *error = f.errorString ();
      return ok;
    }

    QList<Pending> pending (QString const& queuePath)
    {
      QMutexLocker lock {&queueMutex ()};
      QList<Pending> out;
      readQueue (queuePath, out);
      return out;
    }

    quint64 qsoKey (QByteArray const& record)
    {
      QByteArray call, band, mode, submode, date, time;
      struct Field {char const * name; QByteArray * to;};
      Field const fields[] {{"call", &call}, {"band", &band}, {"mode", &mode}, {"submode", &submode}, {"qso_date", &date}, {"time_on", &time}};
      for (int at = 0; (at = record.indexOf ('<', at)) >= 0;)
        {
          auto const close = record.indexOf ('>', at);
          if (close < 0) break;
          auto const parts = record.mid (at + 1, close - at - 1).split (':');
          at = close + 1;
          bool ok = false;
          int const n = parts.size () > 1 ? parts[1].trimmed ().toInt (&ok) : 0;
          if (!ok || n < 0) continue;
          if (n > record.size () - at) continue;
          auto const name = parts[0].trimmed ().toLower ();
          for (auto const& f : fields)
            if (name == f.name)
              {
                if (f.to->isEmpty ()) *f.to = record.mid (at, n).trimmed ().toUpper ();
                at += n;
                break;
              }
          // gli altri campi si saltano per lunghezza solo se dopo c'e' davvero un campo: un COMMENT con «<» dentro non inganna
          if (at == close + 1 && n > 0)
            {
              auto const end = at + n;
              if (end == record.size () || record.at (end) == ' ' || record.at (end) == '<' || record.at (end) == '\r' || record.at (end) == '\n') at = end;
            }
        }
      if (call.isEmpty () || date.isEmpty () || time.isEmpty ()) return 0;
      if (mode.isEmpty () || mode == "MFSK") mode = submode;
      quint64 h = Q_UINT64_C (14695981039346656037);
      for (auto const& part : {call, band, mode, date, time.left (4)})
        {
          for (char const c : part) h = (h ^ quint8 (c)) * Q_UINT64_C (1099511628211);
          h = (h ^ 0xffu) * Q_UINT64_C (1099511628211);
        }
      return h ? h : 1;
    }

    Tail inspectTail (QByteArray const& bytes, bool wholeFile)
    {
      Tail t;
      auto const lower = bytes.toLower ();
      int end = lower.size ();
      while (end > 0 && (lower[end - 1] == ' ' || lower[end - 1] == '\t' || lower[end - 1] == '\r' || lower[end - 1] == '\n')) --end;
      auto const body = lower.left (end);
      bool const record = body.endsWith ("<eor>");
      if (!record && !body.endsWith ("<eoh>")) return t;
      if (record)
        {
          // l'ultimo QSO dev'essere un QSO: fra il segno di prima e questo c'e' un nominativo
          auto const before = qMax (body.lastIndexOf ("<eor>", end - 6), body.lastIndexOf ("<eoh>", end - 6));
          if (before < 0 && !wholeFile) return t;
          if (body.indexOf ("<call:", qMax (0, before)) < 0) return t;
          t.eor = bytes.mid (end - 5, 5);
        }
      else t.eor = "<eor>";   // solo l'intestazione: come scrivono WSJT-X e JTDX
      if (bytes.contains ("\r\n")) t.eol = "\r\n";
      else if (bytes.contains ('\n')) t.eol = "\n";
      else
#ifdef Q_OS_WIN
        t.eol = "\r\n";
#else
        t.eol = "\n";
#endif
      t.newline = !bytes.endsWith ('\n');
      t.ok = true;
      return t;
    }

    Result flush (Job const& job)
    {
      Result r;
      auto const target = clean (job.target);
      if (target.isEmpty ()) return r;
      QMutexLocker one {&flushMutex ()};
      QList<Pending> mine;
      {
        QMutexLocker lock {&queueMutex ()};
        QList<Pending> all;
        if (!readQueue (job.queue, all)) {r.outcome = Outcome::Unwritable; r.error = QStringLiteral ("coda non leggibile"); return r;}
        for (auto const& p : all) if (sameText (clean (p.file), target)) mine << p;
      }
      if (mine.isEmpty ()) return r;
      r.left = mine.size ();
      auto const stop = [&r] (Outcome o, QString const& why) {r.outcome = o; r.error = why; return r;};

      if (sameFileOnDisk (target, job.ownLog)) 
        {
          dropDone (job.queue, mine, r.error);   // ci sono gia'
          r.left = 0;
          return stop (Outcome::OwnLog, QStringLiteral ("e' il log di NBMODES"));
        }
      QFile f;
      if (!QFileInfo {target}.isFile () || !openSharedRead (f, target)) return stop (Outcome::Unwritable, f.errorString ());
      auto const size = f.size ();
      auto const from = qMax<qint64> (0, size - kTail);
      if (!f.seek (from)) return stop (Outcome::Unwritable, f.errorString ());
      auto const last = f.read (size - from);
      if (last.size () != size - from) return stop (Outcome::Unwritable, f.errorString ());
      auto const tail = inspectTail (last, !from);
      if (!tail.ok) return stop (Outcome::Damaged, QStringLiteral ("la fine del file non e' un QSO completo"));

      auto& ix = index ();
      if (!refreshIndex (ix, target, f)) return stop (Outcome::Unwritable, f.errorString ());
      QByteArray bytes;
      std::vector<quint64> fresh;
      for (auto const& p : mine)
        {
          auto const k = qsoKey (p.record);
          if (k && (std::find (ix.keys.cbegin (), ix.keys.cend (), k) != ix.keys.cend () || std::find (fresh.cbegin (), fresh.cend (), k) != fresh.cend ()))
            {
              ++r.already;
              continue;
            }
          if (k) fresh.push_back (k);
          // una riga per QSO, come scrive WSJT-X. Gli a capo diventano spazi: le lunghezze dei campi non cambiano
          auto record = p.record;
          record.replace ('\r', ' ').replace ('\n', ' ');
          bytes += record + ' ' + tail.eor + tail.eol;
          ++r.written;
        }
      if (!bytes.isEmpty ())
        {
          int const count = r.written;
          r.written = 0;
          QString why;
          if (!dailyCopy (f, size, target, job, r.copy, why)) return stop (Outcome::CopyFailed, why);
          // durante la copia l'altro programma ha scritto: si riguarda da capo al prossimo giro, la copia c'e' gia'
          if (QFile now; !openSharedRead (now, target) || now.size () != size)
            return stop (Outcome::Unwritable, QStringLiteral ("il file e' cambiato adesso"));
          f.close ();
          if (tail.newline) bytes.prepend (tail.eol);
          qint64 written = 0;
          if (!appendBytes (target, bytes, written, why))
            {
              // disco pieno a meta': si toglie solo il pezzo appena messo, e solo se in fondo c'e' proprio quello
              QFile back {target};
              if (written > 0 && back.open (QIODevice::ReadWrite) && back.size () == size + written && back.seek (size)
                  && back.readAll () == bytes.left (int (written)))
                back.resize (size);
              return stop (Outcome::Unwritable, why);
            }
          r.written = count;
        }
      f.close ();
      r.outcome = Outcome::Written;
      r.left = 0;
      // se la coda non si riscrive i QSO restano li': al prossimo giro risultano gia' nel file e non si ripetono
      dropDone (job.queue, mine, r.error);
      return r;
    }
  }
}
