// NBMODES-IC8TEM - MSHV in parallelo per i confronti (GPLv3)
#include "NbmMshvParallel.hpp"
#include "NbmMshvConfig.hpp"
#include "NbmJtdx.hpp"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSettings>
#include <QTextStream>
#include <QTimer>

#include <algorithm>

#include "Logger.hpp"

namespace nbm
{
  namespace
  {
    QString const kCopy {QStringLiteral ("NBMODES-MSHV-COLLAUDO")};
    // cartelle dei dati dell'utente: non si copiano (la copia ne crea di sue, vuote)
    QStringList const kSkipDirs {QStringLiteral ("AllTxtMonthly"), QStringLiteral ("RxWavs"), QStringLiteral ("log"),
                                 QStringLiteral ("ExportLog"), QStringLiteral ("Screenshots")};

    QString localAppData ()
    {
      auto v = QProcessEnvironment::systemEnvironment ().value (QStringLiteral ("LOCALAPPDATA"));
      if (v.isEmpty ()) v = QDir::homePath () + QStringLiteral ("/.config");
      return QDir::fromNativeSeparators (v);
    }

    bool isMshvExe (QString const& name)
    {
      auto const n = name.toLower ();
      return n.endsWith (QLatin1String (".exe")) && n.startsWith (QLatin1String ("mshv"))
        && !n.contains (QLatin1String ("unins")) && !n.contains (QLatin1String ("_rc"));   // MSHV_WIN64_2767_rc014.exe e' l'installatore
    }

    QStringList readLines (QString const& path)
    {
      QStringList lines;
      QFile f {path};
      if (f.open (QIODevice::ReadOnly | QIODevice::Text))
        {
          QTextStream ts {&f};
          ts.setCodec ("UTF-8");
          while (!ts.atEnd ()) lines << ts.readLine ();
        }
      return lines;
    }

    bool writeLines (QString const& path, QStringList const& lines)
    {
      QFile f {path};
      if (!f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) return false;
      QTextStream ts {&f};
      ts.setCodec ("UTF-8");
      for (auto const& l : lines) ts << l << '\n';
      return true;
    }
  }

  MshvCompanion::MshvCompanion (QSettings * settings, QObject * parent)
    : QObject {parent}
    , settings_ {settings}
  {
  }

  MshvCompanion::~MshvCompanion ()
  {
    stop ();
  }

  // MSHV installato: quello scelto l'ultima volta, altrimenti il piu' recente fra C:/MSHV*, D:/MSHV* e Programmi/MSHV*
  QString MshvCompanion::findExecutable (QSettings * settings)
  {
    auto const saved = settings->value (QStringLiteral ("NBM/MshvPath")).toString ();
    if (!saved.isEmpty () && QFileInfo::exists (saved)) return saved;
    auto const env = QProcessEnvironment::systemEnvironment ();
    QStringList roots {QStringLiteral ("C:/"), QStringLiteral ("D:/")};
    for (auto const& var : {QStringLiteral ("ProgramFiles"), QStringLiteral ("ProgramFiles(x86)")})
      {
        auto const p = QDir::fromNativeSeparators (env.value (var));
        if (!p.isEmpty ()) roots << p;
      }
    QFileInfoList found;
    for (auto const& r : roots)
      for (auto const& d : QDir {r}.entryInfoList ({QStringLiteral ("MSHV*")}, QDir::Dirs | QDir::NoDotAndDotDot))
        for (auto const& e : QDir {d.absoluteFilePath ()}.entryInfoList ({QStringLiteral ("*.exe")}, QDir::Files))
          if (isMshvExe (e.fileName ())) found << e;
    if (found.isEmpty ()) return {};
    std::sort (found.begin (), found.end (), [] (QFileInfo const& a, QFileInfo const& b) {return a.lastModified () > b.lastModified ();});
    return found.first ().absoluteFilePath ();
  }

  QString MshvCompanion::copyDir () const
  {
    return localAppData () + QLatin1Char ('/') + kCopy;
  }

  bool MshvCompanion::prepareCopy (QString const& exe, QString * exeCopy, QString * error)
  {
    QDir const src {QFileInfo {exe}.absolutePath ()};
    QDir dst {copyDir ()};
    if (dst.exists () && dst.dirName () == kCopy) dst.removeRecursively ();   // resti di una prova interrotta
    if (!QDir {}.mkpath (dst.absolutePath ()))
      {
        if (error) *error = tr ("cannot create %1").arg (dst.absolutePath ());
        return false;
      }
    int files = 0;
    QDirIterator it {src.absolutePath (), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories};
    while (it.hasNext ())
      {
        auto const path = it.next ();
        auto const rel = src.relativeFilePath (path);
        if (kSkipDirs.contains (rel.section ('/', 0, 0), Qt::CaseInsensitive)) continue;
        auto const name = QFileInfo {path}.fileName ().toLower ();
        if (name.startsWith (QLatin1String ("unins")) || name.startsWith (QLatin1String ("uninstall"))) continue;
        if (name.endsWith (QLatin1String (".exe")) && name.contains (QLatin1String ("_rc"))) continue;   // installatori
        auto const to = dst.absoluteFilePath (rel);
        QDir {}.mkpath (QFileInfo {to}.absolutePath ());
        if (!QFile::copy (path, to))
          {
            if (error) *error = tr ("cannot copy %1").arg (rel);
            return false;
          }
        ++files;
      }
    for (auto const& d : kSkipDirs) dst.mkpath (d);
    // configurazione sicura: niente CAT, PTT, uscita audio, invii in rete
    auto const settingsFile = dst.absoluteFilePath (QStringLiteral ("settings/ms_settings"));
    auto const netFile = dst.absoluteFilePath (QStringLiteral ("settings/ms_stinfonet"));
    if (!writeLines (settingsFile, mshvSafeSettings (readLines (settingsFile))))
      {
        if (error) *error = tr ("cannot write %1").arg (settingsFile);
        return false;
      }
    if (QFileInfo::exists (netFile) && !writeLines (netFile, mshvSafeNet (readLines (netFile))))
      {
        if (error) *error = tr ("cannot write %1").arg (netFile);
        return false;
      }
    *exeCopy = dst.absoluteFilePath (src.relativeFilePath (exe));
    LOG_INFO ("MSHV parallelo: copiati " << files << " file da " << src.absolutePath ().toStdString () << " in "
              << dst.absolutePath ().toStdString () << " (radio e porte «None», niente uscita audio, PSKReporter e invii in rete "
              << "spenti; l'MSHV installato non e' toccato)");
    return true;
  }

  bool MshvCompanion::start (QString const& exe, QString * error)
  {
    if (running ()) return true;
    if (exe.isEmpty () || !QFileInfo::exists (exe))
      {
        if (error) *error = tr ("MSHV not found");
        return false;
      }
    QString copy;
    if (!prepareCopy (exe, &copy, error)) return false;
    settings_->setValue (QStringLiteral ("NBM/MshvPath"), exe);
    proc_ = new QProcess {this};
    proc_->setProgram (copy);
    proc_->setWorkingDirectory (QFileInfo {copy}.absolutePath ());
    connect (proc_, QOverload<int, QProcess::ExitStatus>::of (&QProcess::finished), this, [this] (int code, QProcess::ExitStatus) {
        LOG_INFO ("MSHV parallelo: MSHV chiuso (codice " << code << ")");
        if (timer_) timer_->stop ();
        Q_EMIT finished ();
      });
    proc_->start ();
    if (!proc_->waitForStarted (8000))
      {
        if (error) *error = proc_->errorString ();
        proc_->deleteLater ();
        proc_ = nullptr;
        return false;
      }
    LOG_INFO ("MSHV parallelo: avviata la copia " << copy.toStdString () << " di " << exe.toStdString () << " (pid " << proc_->processId () << ")");
    allFile_.clear ();
    allPos_ = -1;
    if (!timer_)
      {
        timer_ = new QTimer {this};
        connect (timer_, &QTimer::timeout, this, &MshvCompanion::poll);
      }
    timer_->start (2000);
    return true;
  }

  bool MshvCompanion::running () const
  {
    return proc_ && proc_->state () != QProcess::NotRunning;
  }

  void MshvCompanion::stop ()
  {
    if (timer_) timer_->stop ();
    if (proc_)
      {
        auto * p = proc_;
        proc_ = nullptr;
        p->disconnect (this);                  // la chiusura voluta non e' una chiusura "a mano"
        if (p->state () != QProcess::NotRunning)
          {
            p->terminate ();                   // WM_CLOSE: MSHV si chiude da solo
            if (!p->waitForFinished (8000))
              {
                p->kill ();
                p->waitForFinished (3000);
              }
          }
        p->deleteLater ();
        QDir dir {copyDir ()};
        if (dir.exists () && dir.dirName () == kCopy)
          {
            dir.removeRecursively ();
            LOG_INFO ("MSHV parallelo: chiuso, copia cancellata (" << dir.absolutePath ().toStdString () << ")");
          }
      }
    nbm_.clear ();
    mshv_.clear ();
  }

  void MshvCompanion::addNbm (QString const& period, QString const& decodedLine)
  {
    auto const n = JtdxCompanion::normalize (decodedLine);
    if (!n.isEmpty ()) nbm_[period].insert (n);
  }

  void MshvCompanion::poll ()
  {
    if (!running ()) return;
    auto const name = QStringLiteral ("ALL_%1.TXT").arg (QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("yyyy_MM")));
    auto const path = QDir {copyDir ()}.absoluteFilePath (QStringLiteral ("AllTxtMonthly/") + name);
    QFile f {path};
    if (!f.exists ()) return;
    if (path != allFile_)
      {
        allFile_ = path;
        allPos_ = 0;                           // la copia parte vuota: tutto e' di questa prova
        LOG_INFO ("MSHV parallelo: leggo " << allFile_.toStdString ());
      }
    if (!f.open (QIODevice::ReadOnly)) return;
    if (f.size () < allPos_) allPos_ = 0;      // MSHV riscrive il file del mese: se si accorcia si rilegge
    f.seek (allPos_);
    auto const data = QString::fromUtf8 (f.readAll ());
    auto const lastNl = data.lastIndexOf ('\n');
    if (lastNl < 0) return;
    allPos_ += data.left (lastNl + 1).toUtf8 ().size ();
    for (auto const& raw : data.left (lastNl).split ('\n', Qt::SkipEmptyParts))
      {
        QString period, mode, msg;
        if (!mshvAllTxtLine (raw.trimmed (), &period, &mode, &msg)) continue;
        LOG_INFO ("MSHV RX: " << raw.trimmed ().toStdString ());
        mshv_[period].insert (msg);
      }
  }

  void MshvCompanion::comparePeriod (QString const& period)
  {
    if (!running ()) return;
    poll ();
    auto const a = nbm_.take (period);
    auto const b = mshv_.take (period);
    auto onlyN = a;
    onlyN.subtract (b);
    auto onlyM = b;
    onlyM.subtract (a);
    auto common = a;
    common.intersect (b);
    auto list = [] (QSet<QString> const& s) {QStringList l {s.begin (), s.end ()}; l.sort (); return l.join (QStringLiteral (" | "));};
    LOG_INFO ("CONFRONTO MSHV " << period.toStdString () << ": NBMODES " << a.size () << ", MSHV " << b.size ()
              << ", in comune " << common.size () << ", solo NBMODES " << onlyN.size () << ", solo MSHV " << onlyM.size ());
    if (!onlyN.isEmpty ()) LOG_INFO ("CONFRONTO MSHV " << period.toStdString () << " solo NBMODES: " << list (onlyN).toStdString ());
    if (!onlyM.isEmpty ()) LOG_INFO ("CONFRONTO MSHV " << period.toStdString () << " solo MSHV: " << list (onlyM).toStdString ());
    for (auto * h : {&nbm_, &mshv_})
      for (auto it = h->begin (); it != h->end ();)
        if (it.key () < period) it = h->erase (it); else ++it;
  }
}
