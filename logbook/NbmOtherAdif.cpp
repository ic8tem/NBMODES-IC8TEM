#include "NbmOtherAdif.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

#include <algorithm>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <fcntl.h>
#include <io.h>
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
}

namespace nbm
{
  namespace otheradif
  {
    bool sameFile (QString const& a, QString const& b)
    {
      auto const x = clean (a), y = clean (b);
      if (x.isEmpty () || y.isEmpty ()) return false;
      if (sameText (x, y)) return true;
      auto const cx = QFileInfo {x}.canonicalFilePath (), cy = QFileInfo {y}.canonicalFilePath ();
      return !cx.isEmpty () && sameText (cx, cy);
    }

    State state (QStringList const& files, QString const& remembered)
    {
      State s;
      s.path = clean (remembered);
      // chi aveva gia' una fonte dello storico prima di questa opzione la ritrova accesa sul primo file
      if (s.path.isEmpty () && !files.isEmpty ()) s.path = clean (files.first ());
      for (auto const& f : files)
        {
          if (!s.path.isEmpty () && sameText (clean (f), s.path)) s.on = true;
          else ++s.others;
        }
      return s;
    }

    QStringList apply (QStringList const& files, QString const& remembered, bool on, QString const& path)
    {
      auto const old = state (files, remembered);
      auto const wanted = clean (path);
      QStringList out;
      bool placed {false};
      for (auto const& f : files)
        {
          auto const c = clean (f);
          if (on && !wanted.isEmpty () && sameText (c, wanted))
            {
              if (!placed) out << f;
              placed = true;
            }
          else if (old.on && sameText (c, old.path))
            {
              // il file dell'opzione: cambiato (il nuovo prende il suo posto) o spento
              if (on && !wanted.isEmpty () && !placed && !files.contains (wanted))
                {
                  out << wanted;
                  placed = true;
                }
              else if (on && wanted.isEmpty ()) out << f;
            }
          else out << f;
        }
      if (on && !wanted.isEmpty () && !placed) out << wanted;
      return out;
    }

    QList<Candidate> candidates (QStringList const& mshvFolders, QString const& dataBase)
    {
      struct Found {Candidate c; QDateTime when;};
      QList<Found> found;
      auto add = [&found] (QString const& label, QString const& path) {
          QFileInfo const fi {path};
          if (!fi.isFile () || !fi.size ()) return;
          for (auto const& f : found) if (sameFile (f.c.path, path)) return;
          found << Found {{label, QDir::cleanPath (fi.absoluteFilePath ())}, fi.lastModified ()};
        };
      auto const base = dataBase.isEmpty () ? QStandardPaths::writableLocation (QStandardPaths::GenericDataLocation) : dataBase;
      if (!base.isEmpty ())
        for (auto const& app : {QStringLiteral ("WSJT-X"), QStringLiteral ("JTDX")})
          for (auto const& d : QDir {base}.entryInfoList ({app, app + QStringLiteral (" - *")}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
            {
              auto const rig = d.fileName ().mid (app.size () + 3).trimmed ();
              add (rig.isEmpty () ? app : QStringLiteral ("%1 (%2)").arg (app, rig),
                   QDir {d.absoluteFilePath ()}.filePath (QStringLiteral ("wsjtx_log.adi")));
            }
      for (auto const& folder : mshvFolders)
        {
          auto name = QDir {folder}.dirName ();
          if (name.compare (QStringLiteral ("MSHV"), Qt::CaseInsensitive) != 0) name = QStringLiteral ("MSHV (%1)").arg (name);
          add (name, QDir {folder}.filePath (QStringLiteral ("log/mshvlog.adi")));
        }
      std::stable_sort (found.begin (), found.end (), [] (Found const& a, Found const& b) {return a.when > b.when;});
      QList<Candidate> out;
      for (auto const& f : found) out << f.c;
      return out;
    }

    bool logHasQsos (QString const& path)
    {
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly)) return false;
      return f.read (256 * 1024).toLower ().contains ("<call:");
    }

    bool openSharedRead (QFile& file, QString const& path)
    {
#ifdef Q_OS_WIN
      auto const native = QDir::toNativeSeparators (path);
      HANDLE const h = CreateFileW (reinterpret_cast<wchar_t const *> (native.utf16 ()), GENERIC_READ,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                    FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
      if (h != INVALID_HANDLE_VALUE)
        {
          int const fd = _open_osfhandle (reinterpret_cast<intptr_t> (h), _O_RDONLY | _O_BINARY);
          if (fd < 0) CloseHandle (h);
          else if (file.open (fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) return true;
          else _close (fd);
        }
#endif
      // altrove, o se non e' riuscito: apertura normale, che da' anche il testo dell'errore
      file.setFileName (path);
      return file.open (QIODevice::ReadOnly);
    }
  }
}
