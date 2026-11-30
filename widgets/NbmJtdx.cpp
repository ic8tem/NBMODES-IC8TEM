// NBMODES-IC8TEM - JTDX in parallelo per i collaudi (GPLv3)
#include "NbmJtdx.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>
#include <QTimer>

#include "Logger.hpp"

namespace nbm
{
  namespace
  {
    QString const kInstance {QStringLiteral ("NBMCOLLAUDO")};

    QString localAppData ()
    {
      auto const env = QProcessEnvironment::systemEnvironment ();
      auto v = env.value (QStringLiteral ("LOCALAPPDATA"));
      if (v.isEmpty ()) v = QDir::homePath () + QStringLiteral ("/.config");   // Linux: come Qt ConfigLocation
      return QDir::fromNativeSeparators (v);
    }
  }

  JtdxCompanion::JtdxCompanion (QSettings * settings, QObject * parent)
    : QObject {parent}
    , settings_ {settings}
  {
  }

  JtdxCompanion::~JtdxCompanion ()
  {
    stop ();
  }

  QString JtdxCompanion::findExecutable (QSettings * settings)
  {
    auto const saved = settings->value (QStringLiteral ("NBM/JtdxPath")).toString ();
    if (!saved.isEmpty () && QFileInfo::exists (saved)) return saved;
    auto const env = QProcessEnvironment::systemEnvironment ();
    QStringList roots {QStringLiteral ("C:/JTDX64"), QStringLiteral ("C:/JTDX"), QStringLiteral ("D:/JTDX64"), QStringLiteral ("D:/JTDX")};
    for (auto const& var : {QStringLiteral ("ProgramFiles"), QStringLiteral ("ProgramFiles(x86)"), QStringLiteral ("ProgramW6432")})
      {
        auto const p = QDir::fromNativeSeparators (env.value (var));
        if (!p.isEmpty ()) roots << p + QStringLiteral ("/JTDX64") << p + QStringLiteral ("/JTDX");
      }
    for (auto const& r : roots)
      for (auto const& exe : {QStringLiteral ("/bin/jtdx.exe"), QStringLiteral ("/jtdx.exe")})
        if (QFileInfo::exists (r + exe)) return r + exe;
    auto const onPath = QStandardPaths::findExecutable (QStringLiteral ("jtdx"));
    return onPath;
  }

  QString JtdxCompanion::instanceDir () const
  {
    // come Qt: ConfigLocation/AppLocalDataLocation = %LOCALAPPDATA%/<nome applicazione>
    return localAppData () + QStringLiteral ("/JTDX - ") + kInstance;
  }

  bool JtdxCompanion::prepareConfig (QString * error)
  {
    QString const src = localAppData () + QStringLiteral ("/JTDX/JTDX.ini");
    QDir dir {instanceDir ()};
    if (!dir.exists () && !QDir {}.mkpath (dir.absolutePath ()))
      {
        if (error) *error = tr ("cannot create %1").arg (dir.absolutePath ());
        return false;
      }
    QString const dst = dir.absoluteFilePath (QStringLiteral ("JTDX - ") + kInstance + QStringLiteral (".ini"));
    QStringList lines;
    QFile in {src};
    if (in.open (QIODevice::ReadOnly | QIODevice::Text))
      {
        QTextStream ts {&in};
        while (!ts.atEnd ()) lines << ts.readLine ();
      }
    else
      {
        LOG_WARN ("JTDX parallelo: configurazione " << src.toStdString () << " non trovata, JTDX partira' con quella iniziale");
      }
    // nella sezione [Configuration]: niente CAT, PTT VOX (nessuna porta seriale aperta), niente UDP
    // verso altri programmi, niente PSKReporter (gli spot li manda gia' NBMODES), monitor acceso
    static QStringList const drop {QStringLiteral ("Rig"), QStringLiteral ("PTTMethod"), QStringLiteral ("PTTport"),
        QStringLiteral ("CATSerialPort"), QStringLiteral ("CATNetworkPort"), QStringLiteral ("UDPServerPort"),
        QStringLiteral ("PSKReporter"), QStringLiteral ("MonitorOFF"), QStringLiteral ("SoundOutName")};
    QStringList out;
    bool inConf = false, written = false;
    auto writeOverrides = [&] {
      out << QStringLiteral ("Rig=None") << QStringLiteral ("UDPServerPort=0") << QStringLiteral ("PSKReporter=false")
          << QStringLiteral ("MonitorOFF=false");
      written = true;
    };
    for (auto const& l : lines)
      {
        if (l.startsWith ('['))
          {
            if (inConf && !written) writeOverrides ();
            inConf = l.trimmed () == QStringLiteral ("[Configuration]");
            out << l;
            continue;
          }
        if (inConf)
          {
            auto const key = l.section ('=', 0, 0).trimmed ();
            if (drop.contains (key)) continue;
          }
        out << l;
      }
    if (inConf && !written) writeOverrides ();
    if (!written)
      {
        out << QStringLiteral ("[Configuration]");
        writeOverrides ();
      }
    QFile f {dst};
    if (!f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
      {
        if (error) *error = tr ("cannot write %1").arg (dst);
        return false;
      }
    QTextStream os {&f};
    for (auto const& l : out) os << l << '\n';
    LOG_INFO ("JTDX parallelo: configurazione copiata in " << dst.toStdString () << " (CAT spento, PTT VOX, UDP e PSKReporter spenti; JTDX.ini originale non toccato)");
    return true;
  }

  bool JtdxCompanion::start (QString const& exe, QString * error)
  {
    if (running ()) return true;
    if (exe.isEmpty () || !QFileInfo::exists (exe))
      {
        if (error) *error = tr ("JTDX not found");
        return false;
      }
    if (!prepareConfig (error)) return false;
    settings_->setValue (QStringLiteral ("NBM/JtdxPath"), exe);
    proc_ = new QProcess {this};
    proc_->setProgram (exe);
    proc_->setArguments ({QStringLiteral ("--rig-name=") + kInstance});
    proc_->setWorkingDirectory (QFileInfo {exe}.absolutePath ());
    connect (proc_, QOverload<int, QProcess::ExitStatus>::of (&QProcess::finished), this, [this] (int code, QProcess::ExitStatus) {
        LOG_INFO ("JTDX parallelo: JTDX chiuso (codice " << code << ")");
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
    LOG_INFO ("JTDX parallelo: avviato " << exe.toStdString () << " --rig-name=" << kInstance.toStdString () << " (pid " << proc_->processId () << ")");
    allFile_.clear ();
    allPos_ = -1;
    if (!timer_)
      {
        timer_ = new QTimer {this};
        connect (timer_, &QTimer::timeout, this, &JtdxCompanion::poll);
      }
    timer_->start (2000);
    return true;
  }

  bool JtdxCompanion::running () const
  {
    return proc_ && proc_->state () != QProcess::NotRunning;
  }

  void JtdxCompanion::stop ()
  {
    if (timer_) timer_->stop ();
    if (proc_)
      {
        auto * p = proc_;
        proc_ = nullptr;
        p->disconnect (this);                  // la chiusura voluta non e' una chiusura "a mano"
        if (p->state () != QProcess::NotRunning)
          {
            p->terminate ();                   // WM_CLOSE: JTDX si chiude da solo e salva nella copia
            if (!p->waitForFinished (8000))
              {
                p->kill ();
                p->waitForFinished (3000);
              }
          }
        p->deleteLater ();
        // ripristino: si cancella la copia; la configurazione originale di JTDX non e' mai stata toccata
        QDir dir {instanceDir ()};
        if (dir.exists () && dir.dirName ().endsWith (kInstance))
          {
            dir.removeRecursively ();
            LOG_INFO ("JTDX parallelo: chiuso, copia della configurazione cancellata (" << dir.absolutePath ().toStdString () << ")");
          }
      }
    nbm_.clear ();
    jtdx_.clear ();
  }

  QString JtdxCompanion::normalize (QString const& line0)
  {
    QString line = line0;
    auto const nb = line.indexOf (QChar::Nbsp);
    if (nb >= 0) line = line.left (nb);
    QStringList w;
    auto const tilde = line.indexOf ('~');
    if (tilde >= 0)
      w = line.mid (tilde + 1).split (' ', Qt::SkipEmptyParts);
    else
      {
        auto const t = line.split (' ', Qt::SkipEmptyParts);
        auto const rx = t.indexOf (QStringLiteral ("Rx"));
        if (rx >= 0) w = t.mid (rx + 5);          // Rx MODO SNR DT FREQ messaggio
      }
    // segni finali dei decoder: a1..a9, ?, *, ^, d, #
    static QRegularExpression const tail {R"(^(a\d+|\?|\*|\^|d|#|\.)$)"};
    while (!w.isEmpty () && tail.match (w.last ()).hasMatch ()) w.removeLast ();
    return w.join (' ').toUpper ();
  }

  void JtdxCompanion::addNbm (QString const& period, QString const& message)
  {
    auto const n = normalize (message);
    if (!n.isEmpty ()) nbm_[period].insert (n);
  }

  void JtdxCompanion::poll ()
  {
    if (!running ()) return;
    QDir dir {instanceDir ()};
    auto const files = dir.entryInfoList ({QStringLiteral ("*ALL*.TXT"), QStringLiteral ("*all*.txt")}, QDir::Files, QDir::Time);
    if (files.isEmpty ()) return;
    auto const newest = files.first ().absoluteFilePath ();
    if (newest != allFile_)
      {
        allFile_ = newest;
        allPos_ = files.first ().size ();     // si parte dalla fine: solo le decodifiche da adesso
        LOG_INFO ("JTDX parallelo: leggo " << allFile_.toStdString ());
        return;
      }
    QFile f {allFile_};
    if (!f.open (QIODevice::ReadOnly)) return;
    if (f.size () < allPos_) allPos_ = 0;
    f.seek (allPos_);
    auto const data = QString::fromUtf8 (f.readAll ());
    // si tengono solo righe complete
    auto const lastNl = data.lastIndexOf ('\n');
    if (lastNl < 0) return;
    allPos_ += data.left (lastNl + 1).toUtf8 ().size ();
    static QRegularExpression const periodRe {R"((?:^|_)(\d{6})(?!\d))"};
    for (auto const& raw : data.left (lastNl).split ('\n', Qt::SkipEmptyParts))
      {
        auto const line = raw.trimmed ();
        if (line.contains (QStringLiteral (" Tx ")) || line.startsWith (QStringLiteral ("---"))) continue;
        LOG_INFO ("JTDX RX: " << line.toStdString ());
        auto const m = periodRe.match (line);
        if (!m.hasMatch ()) continue;
        auto const n = normalize (line);
        if (!n.isEmpty ()) jtdx_[m.captured (1)].insert (n);
      }
  }

  void JtdxCompanion::comparePeriod (QString const& period)
  {
    if (!running ()) return;
    poll ();
    auto const a = nbm_.take (period);
    auto const b = jtdx_.take (period);
    auto onlyN = a;
    onlyN.subtract (b);
    auto onlyJ = b;
    onlyJ.subtract (a);
    auto common = a;
    common.intersect (b);
    auto list = [] (QSet<QString> const& s) {QStringList l {s.begin (), s.end ()}; l.sort (); return l.join (QStringLiteral (" | "));};
    LOG_INFO ("CONFRONTO JTDX " << period.toStdString () << ": NBMODES " << a.size () << ", JTDX " << b.size ()
              << ", in comune " << common.size () << ", solo NBMODES " << onlyN.size () << ", solo JTDX " << onlyJ.size ());
    if (!onlyN.isEmpty ()) LOG_INFO ("CONFRONTO JTDX " << period.toStdString () << " solo NBMODES: " << list (onlyN).toStdString ());
    if (!onlyJ.isEmpty ()) LOG_INFO ("CONFRONTO JTDX " << period.toStdString () << " solo JTDX: " << list (onlyJ).toStdString ());
    // i periodi vecchi non servono piu'
    for (auto * h : {&nbm_, &jtdx_})
      for (auto it = h->begin (); it != h->end ();)
        if (it.key () < period) it = h->erase (it); else ++it;
  }
}
