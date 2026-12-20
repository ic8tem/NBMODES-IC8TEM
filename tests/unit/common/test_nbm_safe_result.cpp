// IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»): risultato dei lavori
// in sottofondo (widgets/NbmSafeResult.hpp). Un'eccezione nel thread di QtConcurrent (std::bad_alloc con poca memoria)
// non deve piu' uscire da result () nello slot della finestra (lì diventava qFatal -> abort = «chiusura inattesa»):
// arriva il valore di riserva. Senza eccezioni il valore e' quello del lavoro.
#include <QtTest>
#include <QtConcurrent>
#include <QFutureWatcher>
#include <QRegularExpression>
#include <QSignalSpy>

#include <new>
#include <stdexcept>

#include "widgets/NbmSafeResult.hpp"

class TestNbmSafeResult : public QObject
{
  Q_OBJECT

private slots:
  void valuePassesThrough ()
  {
    auto f = QtConcurrent::run ([] {return 42;});
    QCOMPARE (nbm::safeResult (f, -1, "prova"), 42);
  }

  void badAllocGivesFallback ()
  {
    QFutureWatcher<int> watcher;
    QSignalSpy finished {&watcher, &QFutureWatcher<int>::finished};
    watcher.setFuture (QtConcurrent::run ([] () -> int {throw std::bad_alloc {};}));
    QVERIFY (finished.wait (10000) || finished.count () == 1);
    QTest::ignoreMessage (QtWarningMsg, QRegularExpression {"^prova: errore nel lavoro in sottofondo"});
    int got = 0;
    bool escaped = false;
    try {got = nbm::safeResult (watcher, -1, "prova");}
    catch (...) {escaped = true;}
    QVERIFY (!escaped);
    QCOMPARE (got, -1);
  }

  void unknownExceptionGivesFallback ()
  {
    auto f = QtConcurrent::run ([] () -> QString {throw std::runtime_error {"pieno"};});
    // Qt 5 conserva le eccezioni non QException come QUnhandledException: il testo originale non arriva
    QTest::ignoreMessage (QtWarningMsg, QRegularExpression {"^prova: errore nel lavoro in sottofondo"});
    QCOMPARE (nbm::safeResult (f, QStringLiteral ("riserva"), "prova"), QStringLiteral ("riserva"));
  }
};

QTEST_GUILESS_MAIN (TestNbmSafeResult)

#include "test_nbm_safe_result.moc"
