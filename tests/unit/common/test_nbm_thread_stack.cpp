// IC8TEM-Claude (20/12, voce 545, Mac di DV6YDG Rick: «Thread stack size exceeded» 39 s dopo l'avvio): pila dei thread
// nativi di decodifica (lib/nbm_thread_stack.h, usata da mshv/mshv_thread_helper.h per i thread di DecoderMs).
//  - decisione pura: fuori da Windows almeno 16 MB, mai meno della pila di serie; su Windows niente (resta quella
//    dell'eseguibile, -Wl,--stack);
//  - thread vero: misura la pila del thread creato (Linux pthread_getattr_np, macOS pthread_get_stacksize_np) e la
//    confronta con 16 MB. Sul Mac della CI di GitHub e' la prova che conta: lì la pila di serie e' 512K.
//  - il thread usa davvero 4 MB di pila (array locale toccato pagina per pagina, come DecoderFt8 nella fase tardiva):
//    con la pila di serie del Mac questo si chiuderebbe come da DV6YDG.
//  - se il sistema rifiuta la pila grande (voce 713): il thread nasce con quella di serie solo se basta (Linux, 8 MB); sul
//    Mac (512K) torna l'errore, e DecoderMs salta il periodo invece di cadere.
#include <QtTest>
#include <atomic>
#include <cstring>
#include <pthread.h>
#include "lib/nbm_thread_stack.h"
#include "mshv/mshv_thread_helper.h"
#include "nbm_thread_stack_refused.hpp"

namespace
{
  std::atomic<size_t> g_stack {0};
  std::atomic<bool> g_ran {false};
  std::atomic<unsigned> g_sum {0};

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
    return 0;   // Windows: la pila dei thread e' quella dell'eseguibile, qui non si misura
#endif
  }

  // 4 MB sulla pila, toccati una pagina alla volta (il compilatore non li puo' togliere: la somma esce dal thread)
  void __attribute__ ((noinline)) bigFrame ()
  {
    volatile unsigned char buf[4u << 20];
    for (size_t i = 0; i < sizeof buf; i += 4096) buf[i] = static_cast<unsigned char> (i >> 12);
    unsigned s = 0;
    for (size_t i = 0; i < sizeof buf; i += 4096) s += buf[i];
    g_sum.store (s);
  }

  void* body (void*)
  {
    g_stack.store (currentThreadStack ());
    bigFrame ();
    g_ran.store (true);
    return nullptr;
  }
}

class TestNbmThreadStack : public QObject
{
  Q_OBJECT

private slots:
  void wanted ()
  {
#ifdef _WIN32
    QCOMPARE (nbm_thread_stack_wanted (0), size_t {0});
    QCOMPARE (nbm_thread_stack_wanted (512u << 10), size_t {0});
#else
    QCOMPARE (NBM_THREAD_STACK_BYTES, size_t {16} << 20);
    QCOMPARE (nbm_thread_stack_wanted (0), NBM_THREAD_STACK_BYTES);              // sconosciuta -> 16 MB
    QCOMPARE (nbm_thread_stack_wanted (512u << 10), NBM_THREAD_STACK_BYTES);     // macOS (caso DV6YDG)
    QCOMPARE (nbm_thread_stack_wanted (8u << 20), NBM_THREAD_STACK_BYTES);       // Linux, ulimit -s 8 MB
    QCOMPARE (nbm_thread_stack_wanted (16u << 20), size_t {0});                  // gia' abbastanza
    QCOMPARE (nbm_thread_stack_wanted (64u << 20), size_t {0});                  // mai rimpicciolire
#endif
  }

  void attr ()
  {
    pthread_attr_t a;
    QCOMPARE (pthread_attr_init (&a), 0);
    QCOMPARE (nbm_thread_stack_attr (&a), 0);
#ifndef _WIN32
    size_t s = 0;
    QCOMPARE (pthread_attr_getstacksize (&a, &s), 0);
    QVERIFY2 (s >= NBM_THREAD_STACK_BYTES, qPrintable (QString::number (s)));
#endif
    pthread_attr_destroy (&a);
  }

  void refusedStack_data ()
  {
    QTest::addColumn<int> ("defaultKb");
    QTest::addColumn<bool> ("refuseSet");
    QTest::addColumn<bool> ("refuseCreate");
    QTest::addColumn<bool> ("refuseAll");
    QTest::addColumn<bool> ("started");
    QTest::addColumn<int> ("small");   // thread chiesti con la pila di serie
    QTest::newRow ("Mac, tutto bene") << 512 << false << false << false << true << 0;
    QTest::newRow ("Mac, misura rifiutata") << 512 << true << false << false << false << 0;
    QTest::newRow ("Mac, thread rifiutato") << 512 << false << true << false << false << 0;
    QTest::newRow ("pila di serie sconosciuta") << 0 << false << true << false << false << 0;
    QTest::newRow ("Linux, tutto bene") << 8192 << false << false << false << true << 0;
    QTest::newRow ("Linux, misura rifiutata") << 8192 << true << false << false << true << 1;
    QTest::newRow ("Linux, thread rifiutato") << 8192 << false << true << false << true << 1;
    QTest::newRow ("Linux, rifiutati tutti e due") << 8192 << false << true << true << false << 1;
  }

  void refusedStack ()
  {
    QFETCH (int, defaultKb);
    QFETCH (bool, refuseSet);
    QFETCH (bool, refuseCreate);
    QFETCH (bool, refuseAll);
    QFETCH (bool, started);
    QFETCH (int, small);
    RefusedStack r {size_t (defaultKb) << 10, refuseSet, refuseCreate, refuseAll, 0, 0};
    int const e = createWith (r);
    QCOMPARE (r.small, small);
    QCOMPARE (r.big, refuseSet ? 0 : 1);
    QCOMPARE (e == 0, started);
  }

  void realThread_data ()
  {
    QTest::addColumn<bool> ("mshv");
    QTest::newRow ("nbm_pthread_create") << false;
    QTest::newRow ("mshv_pthread_create") << true;   // quella che usa DecoderMs::SetDecode
  }

  void realThread ()
  {
    QFETCH (bool, mshv);
    g_stack.store (0);
    g_ran.store (false);
    pthread_t t;
    QCOMPARE (mshv ? mshv_pthread_create (&t, body, nullptr) : nbm_pthread_create (&t, body, nullptr), 0);
    QCOMPARE (pthread_join (t, nullptr), 0);
    QVERIFY (g_ran.load ());
#if defined (__APPLE__) || defined (__linux__)
    QVERIFY2 (g_stack.load () >= NBM_THREAD_STACK_BYTES, qPrintable (QString::number (g_stack.load ())));
#endif
  }
};

QTEST_GUILESS_MAIN (TestNbmThreadStack)
#include "test_nbm_thread_stack.moc"
