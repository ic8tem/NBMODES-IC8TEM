// IC8TEM-Claude (20/12, voce 551, processi del Mac): pila dei thread di Qt (lib/nbm_qt_thread_stack.hpp).
//  - su Windows nessun cambiamento: qtThreadStackBytes () == 0 e i pool restano con stackSize 0;
//  - fuori da Windows un QThreadPool (anche quello globale di QtConcurrent) e un QThread preparati con applySafeStack
//    danno ai loro thread almeno 16 MB. La misura e' quella vera del thread (macOS pthread_get_stacksize_np, Linux
//    pthread_getattr_np): sul Mac del workflow dei pacchetti (nbmodes-macos.yml, voce 551) la pila di serie e' 512 KB,
//    quindi e' li' che la prova conta;
//  - il thread usa davvero 2 MB di pila (array toccato pagina per pagina): con 512 KB si chiuderebbe.
#include <QtTest>
#include <QtConcurrent>
#include <QThread>
#include <QThreadPool>

#include <atomic>
#include <cstring>
#include <memory>
#include <pthread.h>

#include "lib/nbm_qt_thread_stack.hpp"

#ifndef _WIN32
namespace
{
  size_t currentThreadStack ()
  {
#if defined (__APPLE__)
    return pthread_get_stacksize_np (pthread_self ());
#elif defined (__linux__)
    pthread_attr_t a;
    size_t s = 0;
    if (pthread_getattr_np (pthread_self (), &a) == 0)
      {
        pthread_attr_getstacksize (&a, &s);
        pthread_attr_destroy (&a);
      }
    return s;
#else
    return 0;
#endif
  }

  // 2 MB sulla pila, una pagina alla volta; la somma esce dal thread (il compilatore non puo' togliere l'array)
  unsigned useStack ()
  {
    volatile unsigned char big[2 << 20];
    for (std::size_t i = 0; i < sizeof big; i += 4096) big[i] = static_cast<unsigned char> (i >> 12);
    unsigned sum = 0;
    for (std::size_t i = 0; i < sizeof big; i += 4096) sum += big[i];
    return sum;
  }

  struct Measure
  {
    size_t stack;
    unsigned sum;
  };

  Measure measure ()
  {
    Measure m {currentThreadStack (), 0};
    if (m.stack >= NBM_THREAD_STACK_BYTES) m.sum = useStack ();   // solo con la pila grande: con quella di serie cadrebbe
    return m;
  }
}
#endif

class TestNbmQtThreadStack : public QObject
{
  Q_OBJECT

private slots:
  void windowsUnchanged ()
  {
#ifdef _WIN32
    QCOMPARE (nbm::qtThreadStackBytes (), 0u);
    QThreadPool pool;
    nbm::applySafeStack (&pool);
    QCOMPARE (pool.stackSize (), 0u);
    QThread t;
    nbm::applySafeStack (&t);
    QCOMPARE (t.stackSize (), 0u);
#else
    QVERIFY (nbm::qtThreadStackBytes () == 0 || nbm::qtThreadStackBytes () >= NBM_THREAD_STACK_BYTES);
#endif
  }

  void privatePoolGetsSafeStack ()
  {
#ifdef _WIN32
    QSKIP ("Windows: pila dell'eseguibile, invariata");
#else
    QThreadPool pool;
    pool.setMaxThreadCount (1);
    nbm::applySafeStack (&pool);
    auto const m = QtConcurrent::run (&pool, measure).result ();
    QVERIFY2 (m.stack >= NBM_THREAD_STACK_BYTES, qPrintable (QString::number (m.stack)));
    QVERIFY (m.sum > 0);
#endif
  }

  void globalPoolGetsSafeStack ()
  {
#ifdef _WIN32
    QSKIP ("Windows: pila dell'eseguibile, invariata");
#else
    // come main.cpp: prima del primo QtConcurrent::run sul pool globale
    nbm::applySafeStack (QThreadPool::globalInstance ());
    auto const m = QtConcurrent::run (measure).result ();
    QVERIFY2 (m.stack >= NBM_THREAD_STACK_BYTES, qPrintable (QString::number (m.stack)));
    QVERIFY (m.sum > 0);
#endif
  }

  void qthreadGetsSafeStack ()
  {
#ifdef _WIN32
    QSKIP ("Windows: pila dell'eseguibile, invariata");
#else
    Measure m {0, 0};
    std::unique_ptr<QThread> t {QThread::create ([&m] {m = measure ();})};
    nbm::applySafeStack (t.get ());
    t->start ();
    QVERIFY (t->wait (20000));
    QVERIFY2 (m.stack >= NBM_THREAD_STACK_BYTES, qPrintable (QString::number (m.stack)));
    QVERIFY (m.sum > 0);
#endif
  }

  void neverShrinks ()
  {
    // una pila gia' piu' grande non si tocca
    QThreadPool pool;
    pool.setStackSize (64u << 20);
    nbm::applySafeStack (&pool);
    QCOMPARE (pool.stackSize (), 64u << 20);
  }
};

QTEST_GUILESS_MAIN (TestNbmQtThreadStack)

#include "test_nbm_qt_thread_stack.moc"
