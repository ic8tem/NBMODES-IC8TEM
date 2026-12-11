// NBMODES-IC8TEM - MSHV in parallelo per i confronti (GPLv3)
#include "NbmMshv.hpp"
#include "NbmJtdx.hpp"
#include "NbmMshvConfig.hpp"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSettings>
#include <QTextStream>
#include <QThread>
#include <QTimer>

#include "Logger.hpp"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace nbm
{
  namespace
  {
    QString const kInstance {QStringLiteral ("NBMCOLLAUDO")};

#ifdef Q_OS_WIN
    // IC8TEM-Claude (11/12, CI Win32 della 1.9.0: «invalid user-defined conversion ... to 'WNDENUMPROC'»): a 32 bit
    // WNDENUMPROC e' __stdcall e una lambda senza cattura si converte solo nella convenzione predefinita (cdecl);
    // a 64 bit le due coincidono e non se ne accorgeva nessuno. Funzione libera con CALLBACK, valida per entrambi.
    BOOL CALLBACK restoreIconicMshv (HWND w, LPARAM p)
    {
      DWORD owner = 0;
      GetWindowThreadProcessId (w, &owner);
      if (owner == DWORD (p) && IsWindowVisible (w) && GetWindow (w, GW_OWNER) == nullptr && IsIconic (w))
        {
          ShowWindow (w, SW_RESTORE);
          LOG_INFO ("MSHV parallelo: finestra di MSHV ridotta a icona riportata sullo schermo");
        }
      return TRUE;
    }
#endif

    QString localAppData ()
    {
      auto v = QProcessEnvironment::systemEnvironment ().value (QStringLiteral ("LOCALAPPDATA"));
      if (v.isEmpty ()) v = QDir::homePath () + QStringLiteral ("/.config");
      return QDir::fromNativeSeparators (v);
    }

    QStringList const& exeNames ()
    {
      static QStringList const n {QStringLiteral ("MSHV-IC8TEM.exe"), QStringLiteral ("MSHV_WIN64.exe"),
          QStringLiteral ("MSHV_WIN32.exe"), QStringLiteral ("MSHV.exe")};
      return n;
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

  QStringList MshvCompanion::findExecutables (QSettings * settings)
  {
    QStringList found;
    auto add = [&found] (QString const& p) {
        auto const c = QDir::cleanPath (QDir::fromNativeSeparators (p));
        if (QFileInfo::exists (c) && !found.contains (c, Qt::CaseInsensitive)) found << c;
      };
    add (settings->value (QStringLiteral ("NBM/MshvPath")).toString ());
    QStringList roots {QStringLiteral ("C:/"), QStringLiteral ("D:/")};
    auto const env = QProcessEnvironment::systemEnvironment ();
    for (auto const& var : {QStringLiteral ("ProgramFiles"), QStringLiteral ("ProgramFiles(x86)"), QStringLiteral ("ProgramW6432")})
      {
        auto const p = QDir::fromNativeSeparators (env.value (var));
        if (!p.isEmpty ()) roots << p;
      }
    for (auto const& r : roots)
      {
        QDir const d {r};
        // C:/MSHV, C:/MSHV-991, C:/MSHV-IC8TEM-NEW, ... (mai la copia del confronto)
        for (auto const& sub : d.entryList ({QStringLiteral ("MSHV*")}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
          for (auto const& exe : exeNames ())
            add (d.absoluteFilePath (sub) + '/' + exe);
      }
    return found;
  }

  QString MshvCompanion::copyDir () const
  {
    return localAppData () + QStringLiteral ("/MSHV - ") + kInstance;
  }

  bool MshvCompanion::prepareCopy (QString const& srcDir, QString * error)
  {
    QDir dst {copyDir ()};
    if (dst.exists () && dst.dirName ().endsWith (kInstance)) dst.removeRecursively ();   // resto di una volta precedente
    if (!QDir {}.mkpath (dst.absolutePath ()))
      {
        if (error) *error = tr ("cannot create %1").arg (dst.absolutePath ());
        return false;
      }
    QDir const src {srcDir};
    auto const skipDirs = mshvSkippedDirs ();
    auto const skipSettings = mshvSkippedSettingsFiles ();
    int files = 0;
    QDirIterator it {src.absolutePath (), QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories};
    while (it.hasNext ())
      {
        auto const path = it.next ();
        auto const rel = src.relativeFilePath (path);
        auto const top = rel.section ('/', 0, 0);
        if (rel.contains ('/') && skipDirs.contains (top, Qt::CaseInsensitive)) continue;
        if (top.compare (QStringLiteral ("settings"), Qt::CaseInsensitive) == 0 && rel.count ('/') == 1
            && skipSettings.contains (rel.section ('/', 1), Qt::CaseInsensitive))
          continue;
        auto const to = dst.absoluteFilePath (rel);
        QDir {}.mkpath (QFileInfo {to}.absolutePath ());
        if (rel.compare (QStringLiteral ("settings/ms_settings"), Qt::CaseInsensitive) == 0)
          {
            QStringList lines;
            QFile in {path};
            if (in.open (QIODevice::ReadOnly | QIODevice::Text))
              {
                QTextStream ts {&in};
                while (!ts.atEnd ()) lines << ts.readLine ();
              }
            QFile out {to};
            if (!out.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
              {
                if (error) *error = tr ("cannot write %1").arg (to);
                return false;
              }
            QTextStream os {&out};
            for (auto const& l : mshvSafeSettings (lines)) os << l << '\n';
          }
        else if (!QFile::copy (path, to))
          {
            if (error) *error = tr ("cannot copy %1").arg (path);
            return false;
          }
        ++files;
      }
    if (!QFileInfo::exists (dst.absoluteFilePath (QStringLiteral ("settings/ms_settings"))))
      {
        QDir {}.mkpath (dst.absoluteFilePath (QStringLiteral ("settings")));
        QFile out {dst.absoluteFilePath (QStringLiteral ("settings/ms_settings"))};
        if (out.open (QIODevice::WriteOnly | QIODevice::Text))
          {
            QTextStream os {&out};
            for (auto const& l : mshvSafeSettings ({})) os << l << '\n';
          }
      }
    LOG_INFO ("MSHV parallelo: copiati " << files << " file da " << src.absolutePath ().toStdString () << " in "
              << dst.absolutePath ().toStdString () << " (CAT e PTT a None, rete, misuratore e LoTW esclusi; MSHV originale non toccato)");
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
    QFileInfo const fi {exe};
    if (!prepareCopy (fi.absolutePath (), error)) return false;
    {
      // IC8TEM-Claude (9/12, voce 84): prima di avviare, si rilegge la configurazione della copia: porte COM, radio e
      // uscita audio devono essere None, altrimenti MSHV non parte (e la copia si cancella)
      QStringList lines;
      QFile in {copyDir () + QStringLiteral ("/settings/ms_settings")};
      if (in.open (QIODevice::ReadOnly | QIODevice::Text))
        {
          QTextStream ts {&in};
          while (!ts.atEnd ()) lines << ts.readLine ();
        }
      in.close ();
      QString why;
      if (!mshvSettingsAreSafe (lines, &why))
        {
          LOG_WARN ("MSHV parallelo: configurazione della copia non sicura (" << why.toStdString () << "), MSHV non avviato");
          QDir dir {copyDir ()};
          if (dir.dirName ().endsWith (kInstance)) dir.removeRecursively ();
          if (error) *error = tr ("the copy could still reach the radio (%1)").arg (why);
          return false;
        }
      LOG_INFO ("MSHV parallelo: controllo della copia superato (porte COM, radio e uscita audio a None, niente server di rete)");
    }
    settings_->setValue (QStringLiteral ("NBM/MshvPath"), fi.absoluteFilePath ());
    auto const copyExe = copyDir () + '/' + fi.fileName ();
    proc_ = new QProcess {this};
    proc_->setProgram (copyExe);
    proc_->setWorkingDirectory (copyDir ());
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
    // IC8TEM-Claude (8/12, prova O9 con MSHV vero): se non trova l'audio della configurazione MSHV parte ridotto a icona
    // (a -32000): dopo qualche secondo le sue finestre si riportano sullo schermo
#ifdef Q_OS_WIN
    for (int ms : {3000, 8000})
      QTimer::singleShot (ms, this, [this] {
          if (!running ()) return;
          DWORD const pid = DWORD (proc_->processId ());
          EnumWindows (restoreIconicMshv, LPARAM (pid));
        });
#endif
    LOG_INFO ("MSHV parallelo: avviato " << copyExe.toStdString () << " (copia di " << exe.toStdString () << ", pid " << proc_->processId () << ")");
    allFile_.clear ();
    allPos_ = -1;
    quietPolls_ = 0;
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
        p->disconnect (this);
        if (p->state () != QProcess::NotRunning)
          {
            // IC8TEM-Claude (9/12, voce 84, prova con MSHV-IC8TEM 2.76.7): al WM_CLOSE MSHV non si chiude (resta
            // acceso, ridotto a icona). Prima si aspettavano 8 s a programma fermo; la copia si butta comunque, quindi
            // dopo 2 s si chiude d'autorita'
            p->terminate ();
            if (!p->waitForFinished (2000))
              {
                p->kill ();
                p->waitForFinished (3000);
              }
          }
        p->deleteLater ();
      }
    // ripristino: si cancella la copia; l'installazione di MSHV non e' mai stata toccata
    QDir dir {copyDir ()};
    if (dir.exists () && dir.dirName ().endsWith (kInstance))
      {
        // appena chiuso MSHV, Windows puo' tenere ancora aperto qualche file (DLL, scheda audio): si riprova
        bool gone = false;
        for (int i = 0; i < 10 && !gone; ++i)
          {
            dir.removeRecursively ();
            gone = !dir.exists ();
            if (!gone) QThread::msleep (200);
          }
        if (gone) LOG_INFO ("MSHV parallelo: chiuso, copia cancellata (" << dir.absolutePath ().toStdString () << ")");
        else LOG_WARN ("MSHV parallelo: chiuso, ma la copia non si cancella del tutto (" << dir.absolutePath ().toStdString ()
                       << "): si cancella al prossimo avvio del confronto");
      }
    nbm_.clear ();
    mshv_.clear ();
  }

  void MshvCompanion::addNbm (QString const& period, QString const& message)
  {
    auto const n = JtdxCompanion::normalize (message);
    if (!n.isEmpty ()) nbm_[period].insert (n);
  }

  void MshvCompanion::poll ()
  {
    if (!running ()) return;
    QDir const dir {copyDir () + QStringLiteral ("/AllTxtMonthly")};
    auto const files = dir.entryInfoList ({QStringLiteral ("ALL*.TXT"), QStringLiteral ("all*.txt")}, QDir::Files, QDir::Time);
    // IC8TEM-Claude (9/12, voce 84): senza audio (o in un altro modo) MSHV non scrive nulla: lo si dice nel registro
    // una volta al minuto di silenzio, invece di confrontare in silenzio con «MSHV 0»
    if (++quietPolls_ % 30 == 0)
      LOG_INFO ("MSHV parallelo: nessuna decodifica nuova di MSHV da " << quietPolls_ * 2
                << " s (scheda audio d'ingresso di MSHV, modo o banda diversi da NBMODES?)");
    if (files.isEmpty ()) return;
    auto const newest = files.first ().absoluteFilePath ();
    if (newest != allFile_)
      {
        bool const first = allFile_.isEmpty ();
        allFile_ = newest;
        allPos_ = 0;                            // la copia parte senza AllTxtMonthly: tutto il file e' di adesso
        LOG_INFO ("MSHV parallelo: leggo " << allFile_.toStdString ());
        if (!first) return;
      }
    QFile f {allFile_};
    if (!f.open (QIODevice::ReadOnly)) return;
    if (f.size () < allPos_) allPos_ = 0;
    f.seek (allPos_);
    auto const raw = f.readAll ();
    auto const lastNl = raw.lastIndexOf ('\n');
    if (lastNl < 0) return;
    allPos_ += lastNl + 1;
    for (auto const& l : QString::fromUtf8 (raw.left (lastNl)).split ('\n', Qt::SkipEmptyParts))
      {
        QString period, message;
        if (!mshvParseAllLine (l.trimmed (), &period, &message)) continue;
        LOG_INFO ("MSHV RX: " << l.trimmed ().toStdString ());
        quietPolls_ = 0;
        mshv_[period].insert (message);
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
