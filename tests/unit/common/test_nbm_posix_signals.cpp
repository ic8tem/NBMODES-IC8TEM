// IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»): segnali del
// processo sul Mac e su Linux (widgets/NbmCrashReport.cpp).
//  - SIGPIPE: senza ignoreBrokenPipe una scrittura su una pipe chiusa chiude il processo; con ignoreBrokenPipe la
//    scrittura torna -1/EPIPE e il processo va avanti. I figli lanciati con QProcess restano col SIGPIPE di serie.
//  - SIGTRAP (trappola di __builtin_trap: brk su Apple Silicon, ud2 = SIGILL su Intel) e SIGSYS: il gestore scrive
//    crash-*.txt e il processo si chiude come senza gestore (non va avanti). Su Intel la trappola vera e' int3.
//  - un guasto dentro il gestore stesso chiude il processo (su macOS un segnale bloccato si ripeteva senza fine).
//  - eccezione C++ portata ad abort: il rapporto di SIGABRT contiene il testo dell'eccezione.
// Le prove con il segnale vero girano in un processo figlio (questo stesso eseguibile con --probe <modo> <cartella>):
// un processo che muore non chiude il test. Su Windows resta solo la prova pura del testo salvato.
#include <QtTest>
#include <QCoreApplication>
#include <QDir>
#include <QProcess>
#include <QTemporaryDir>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#ifndef Q_OS_WIN
#include <cerrno>
#include <unistd.h>
#endif

#include "widgets/NbmCrashReport.hpp"

namespace
{
#ifndef Q_OS_WIN
  // codici di uscita del figlio
  enum : int {kWriteOk = 3, kEpipe = 4, kOtherErrno = 5, kTrapReturned = 6};

  int probe (char const * mode, char const * dir)
  {
    if (!std::strcmp (mode, "pipe-default") || !std::strcmp (mode, "pipe-ignored"))
      {
        ::signal (SIGPIPE, SIG_DFL);   // revisione: indipendente da cio' che Qt o altri test hanno gia' fatto
        if (!std::strcmp (mode, "pipe-ignored")) nbm::crash::ignoreBrokenPipe ();
        int fd[2];
        if (::pipe (fd) != 0) return 10;
        ::close (fd[0]);
        auto const w = ::write (fd[1], "x", 1);
        if (w == 1) return kWriteOk;
        return errno == EPIPE ? kEpipe : kOtherErrno;
      }
    if (!std::strcmp (mode, "trap"))
      {
        nbm::crash::install (QString::fromLocal8Bit (dir), QStringLiteral ("prova-551"));
        __builtin_trap ();
        return kTrapReturned;   // non si deve arrivare qui
      }
    if (!std::strcmp (mode, "raise-trap") || !std::strcmp (mode, "raise-sys"))
      {
        nbm::crash::install (QString::fromLocal8Bit (dir), QStringLiteral ("prova-551"));
        ::raise (std::strcmp (mode, "raise-trap") ? SIGSYS : SIGTRAP);
        return kTrapReturned;
      }
#if defined (__x86_64__) || defined (__i386__)
    if (!std::strcmp (mode, "int3"))
      {
        nbm::crash::install (QString::fromLocal8Bit (dir), QStringLiteral ("prova-551"));
        __asm__ volatile ("int3");   // ritornando dal gestore si andrebbe avanti: lo chiude il rilancio del segnale
        return kTrapReturned;
      }
#endif
    if (!std::strcmp (mode, "fault-inside"))
      {
        nbm::crash::install (QString::fromLocal8Bit (dir), QStringLiteral ("prova-551"));
        nbm::crash::testInsideHandler ([] {
            int volatile * volatile nowhere = nullptr;
            *nowhere = 1;
          });
        std::abort ();
      }
    if (!std::strcmp (mode, "abort-exception"))
      {
        nbm::crash::install (QString::fromLocal8Bit (dir), QStringLiteral ("prova-551"));
        nbm::crash::noteException ("prova-notify 551");
        std::abort ();
      }
    return 11;
  }
#endif

  QString g_self;
}

class TestNbmPosixSignals : public QObject
{
  Q_OBJECT

#ifndef Q_OS_WIN
  struct Result
  {
    QProcess::ExitStatus status;
    int code;
    QString report;   // testo del crash-*.txt scritto nella cartella (vuoto se nessuno)
  };

  Result runProbe (QString const& mode)
  {
    QTemporaryDir dir;
    Result r {QProcess::NormalExit, -1, {}};
    if (!dir.isValid ()) return r;
    QProcess p;
    p.setProcessChannelMode (QProcess::ForwardedChannels);
    p.start (g_self, {QStringLiteral ("--probe"), mode, dir.path ()});
    if (!p.waitForFinished (20000))
      {
        p.kill ();
        p.waitForFinished (2000);
        return r;
      }
    r.status = p.exitStatus ();
    r.code = p.exitCode ();   // con CrashExit Qt 5 mette qui il numero del segnale (WTERMSIG)
    for (auto const& f : QDir {dir.path ()}.entryList ({QStringLiteral ("crash-*.txt")}, QDir::Files))
      {
        QFile file {QDir {dir.path ()}.filePath (f)};
        if (file.open (QIODevice::ReadOnly)) r.report += QString::fromUtf8 (file.readAll ());
      }
    return r;
  }
#endif

private slots:
  void noteExceptionKeepsBoundedCopy ()
  {
    nbm::crash::noteException ("prima");
    QCOMPARE (QString::fromLatin1 (nbm::crash::notedException ()), QStringLiteral ("prima"));
    std::string longText (2000, 'x');
    nbm::crash::noteException (longText.c_str ());
    auto const saved = std::strlen (nbm::crash::notedException ());
    QVERIFY (saved > 0);
    QVERIFY (saved < 512);
    nbm::crash::noteException (nullptr);
    QCOMPARE (nbm::crash::notedException ()[0], '\0');
  }

  void brokenPipeKillsWithoutIgnore ()
  {
#ifdef Q_OS_WIN
    QSKIP ("SIGPIPE non esiste su Windows");
#else
    auto const r = runProbe (QStringLiteral ("pipe-default"));
    QCOMPARE (r.status, QProcess::CrashExit);
    QCOMPARE (r.code, int (SIGPIPE));
#endif
  }

  void brokenPipeGivesEpipeWhenIgnored ()
  {
#ifdef Q_OS_WIN
    QSKIP ("SIGPIPE non esiste su Windows");
#else
    auto const r = runProbe (QStringLiteral ("pipe-ignored"));
    QCOMPARE (r.status, QProcess::NormalExit);
    QCOMPARE (r.code, int (kEpipe));
#endif
  }

  void childrenKeepDefaultSigpipe ()
  {
#ifdef Q_OS_WIN
    QSKIP ("SIGPIPE non esiste su Windows");
#else
    // NBMODES ignora SIGPIPE: un figlio lanciato con QProcess (jt9, sonde) deve ripartire dal SIGPIPE di serie
    nbm::crash::ignoreBrokenPipe ();
    QProcess p;
    p.start (QStringLiteral ("/bin/sh"), {QStringLiteral ("-c"), QStringLiteral ("kill -PIPE $$; echo vivo")});
    QVERIFY (p.waitForFinished (10000));
    QCOMPARE (p.exitStatus (), QProcess::CrashExit);
    QVERIFY (!p.readAllStandardOutput ().contains ("vivo"));
#endif
  }

  void trapWritesReportAndStillCrashes ()
  {
#ifdef Q_OS_WIN
    QSKIP ("gestore POSIX: solo macOS e Linux");
#else
    auto const r = runProbe (QStringLiteral ("trap"));
    QCOMPARE (r.status, QProcess::CrashExit);
    QVERIFY2 (r.code == SIGTRAP || r.code == SIGILL, qPrintable (QString::number (r.code)));
    QVERIFY2 (r.report.contains (QStringLiteral ("SIGTRAP")) || r.report.contains (QStringLiteral ("SIGILL")),
              qPrintable (r.report));
#endif
  }

  // revisione del 22/12: su Intel __builtin_trap e' SIGILL, gestito gia' prima: SIGTRAP e SIGSYS si provano a parte
  void trapAndSysAreReportedToo ()
  {
#ifdef Q_OS_WIN
    QSKIP ("gestore POSIX: solo macOS e Linux");
#else
    auto const trap = runProbe (QStringLiteral ("raise-trap"));
    QCOMPARE (trap.status, QProcess::CrashExit);
    QCOMPARE (trap.code, int (SIGTRAP));
    QVERIFY2 (trap.report.contains (QStringLiteral ("SIGTRAP")), qPrintable (trap.report));
    auto const sys = runProbe (QStringLiteral ("raise-sys"));
    QCOMPARE (sys.status, QProcess::CrashExit);
    QCOMPARE (sys.code, int (SIGSYS));
    QVERIFY2 (sys.report.contains (QStringLiteral ("SIGSYS")), qPrintable (sys.report));
#if defined (__x86_64__) || defined (__i386__)
    auto const real = runProbe (QStringLiteral ("int3"));
    QCOMPARE (real.status, QProcess::CrashExit);
    QCOMPARE (real.code, int (SIGTRAP));
    QVERIFY2 (real.report.contains (QStringLiteral ("SIGTRAP")), qPrintable (real.report));
#endif
#endif
  }

  void faultInsideTheHandlerStillEnds ()
  {
#ifdef Q_OS_WIN
    QSKIP ("gestore POSIX: solo macOS e Linux");
#else
    // se il gestore gira senza fine runProbe lo ferma dopo 20 s e lo stato resta NormalExit
    auto const r = runProbe (QStringLiteral ("fault-inside"));
    QCOMPARE (r.status, QProcess::CrashExit);
    QVERIFY2 (r.code == SIGSEGV || r.code == SIGBUS, qPrintable (QString::number (r.code)));
#endif
  }

  void abortReportCarriesExceptionText ()
  {
#ifdef Q_OS_WIN
    QSKIP ("gestore POSIX: solo macOS e Linux");
#else
    auto const r = runProbe (QStringLiteral ("abort-exception"));
    QCOMPARE (r.status, QProcess::CrashExit);
    QCOMPARE (r.code, int (SIGABRT));
    QVERIFY2 (r.report.contains (QStringLiteral ("SIGABRT")), qPrintable (r.report));
    QVERIFY2 (r.report.contains (QStringLiteral ("prova-notify 551")), qPrintable (r.report));
#endif
  }
};

int main (int argc, char * argv[])
{
#ifndef Q_OS_WIN
  if (argc == 4 && !std::strcmp (argv[1], "--probe")) return probe (argv[2], argv[3]);
#endif
  QCoreApplication app {argc, argv};
  g_self = QCoreApplication::applicationFilePath ();
  TestNbmPosixSignals t;
  return QTest::qExec (&t, argc, argv);
}

#include "test_nbm_posix_signals.moc"
