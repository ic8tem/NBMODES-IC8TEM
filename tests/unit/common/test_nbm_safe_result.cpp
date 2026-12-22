// IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»): risultato dei lavori
// in sottofondo (widgets/NbmSafeResult.hpp). Un'eccezione nel thread di QtConcurrent (std::bad_alloc con poca memoria)
// non deve piu' uscire da result () nello slot della finestra (lì diventava qFatal -> abort = «chiusura inattesa»):
// arriva il valore di riserva. Senza eccezioni il valore e' quello del lavoro.
#include <QtTest>
#include <QtConcurrent>
#include <QFutureSynchronizer>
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
    bool failed = false;
    QCOMPARE (nbm::safeResult (f, QStringLiteral ("riserva"), "prova", &failed), QStringLiteral ("riserva"));
    QVERIFY (failed);
    auto good = QtConcurrent::run ([] {return QStringLiteral ("fatto");});
    QCOMPARE (nbm::safeResult (good, QStringLiteral ("riserva"), "prova", &failed), QStringLiteral ("fatto"));
    QVERIFY (!failed);
  }

  // IC8TEM-Claude (22/12, voce 551, seconda revisione): la chiusura dopo un salvataggio WAV caduto per la memoria. Il
  // primo controllo e' il fatto di Qt che rende necessaria safeWait: l'eccezione esce di nuovo a ogni attesa
  void waitDoesNotThrowAgain ()
  {
    QRegularExpression const note {"^prova: il lavoro in sottofondo era finito con un errore"};
    auto f = QtConcurrent::run ([] () -> int {throw std::bad_alloc {};});
    int thrown = 0;
    for (int i = 0; i < 2; ++i)
      try {f.waitForFinished ();}
      catch (...) {++thrown;}
    QCOMPARE (thrown, 2);

    bool escaped = false;
    try
      {
        QTest::ignoreMessage (QtWarningMsg, note);
        nbm::safeWait (f, "prova");
        QFutureWatcher<int> watcher;
        watcher.setFuture (f);
        QTest::ignoreMessage (QtWarningMsg, note);
        nbm::safeWait (watcher, "prova");
        // come in ~MainWindow: attesa di ognuno, poi elenco vuoto (il distruttore del sincronizzatore aspetta anche lui)
        QFutureSynchronizer<int> saves;
        saves.addFuture (f);
        saves.addFuture (QtConcurrent::run ([] {return 1;}));
        QTest::ignoreMessage (QtWarningMsg, note);
        for (auto save : saves.futures ()) nbm::safeWait (save, "prova");
        saves.clearFutures ();
      }
    catch (...) {escaped = true;}
    QVERIFY (!escaped);
  }
};

QTEST_GUILESS_MAIN (TestNbmSafeResult)

#include "test_nbm_safe_result.moc"
