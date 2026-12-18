// IC8TEM-Claude (17/12, voce 481 A9, IC8TEM: «Sì, stasera»): aree audio riservate e impegnate solo per il periodo del
// modo (NbmLazyAlloc.hpp, DecDataMutex.cpp). Ogni accesso oltre la parte impegnata deve funzionare come prima (il gestore
// delle eccezioni impegna il pezzo e l'accesso riparte), anche da piu' thread insieme.
#include <QTest>
#include <QTemporaryFile>
#include <atomic>
#include <cstring>
#include <thread>
#include <vector>

#include "NbmLazyAlloc.hpp"
#include "ReceiveAudio.hpp"

namespace
{
  constexpr std::size_t kMB = 1u << 20;
  constexpr std::size_t kD2 = std::size_t (NTMAX) * RX_SAMPLE_RATE * sizeof (short);
}

class TestNbmLazyAlloc : public QObject
{
  Q_OBJECT
private slots:
  void reservedNotCommitted ()
  {
    auto * p = static_cast<unsigned char *> (nbm::lazy_zero_alloc (48 * kMB));
#ifdef _WIN32
    QCOMPARE (nbm::lazy_committed_bytes (p), std::size_t {0});
#endif
    nbm::lazy_free (p, 48 * kMB);
  }

  void commitPeriodOnly ()
  {
    auto * p = static_cast<short *> (nbm::lazy_zero_alloc (kD2));
    nbm::lazy_commit (p, 15 * 12000 * sizeof (short));   // FT8: 360 KB -> un pezzo da 1 MB
#ifdef _WIN32
    QCOMPARE (nbm::lazy_committed_bytes (p), kMB);
#endif
    for (int i = 0; i < 15 * 12000; ++i) QCOMPARE (p[i], short {0});
    p[15 * 12000 - 1] = 1234;
    QCOMPARE (p[15 * 12000 - 1], short {1234});
    nbm::lazy_free (p, kD2);
  }

  // scrittura e lettura oltre la parte impegnata (codice che va oltre il periodo): niente violazione d'accesso
  void accessBeyondCommitted ()
  {
    auto * p = static_cast<short *> (nbm::lazy_zero_alloc (kD2));
    auto const n = kD2 / sizeof (short);
    QCOMPARE (p[n / 2], short {0});        // lettura in mezzo
    p[n - 1] = -7;                         // ultimo campione dell'area
    QCOMPARE (p[n - 1], short {-7});
    std::memset (p + 100, 0x11, 10 * kMB);  // 10 MB in fila, a cavallo di 11 pezzi
    QCOMPARE (p[100 + 5 * kMB / sizeof (short)], short {0x1111});
#ifdef _WIN32
    auto const c = nbm::lazy_committed_bytes (p);
    QVERIFY (c >= 12 * kMB && c <= 14 * kMB);
#endif
    nbm::lazy_free (p, kD2);
  }

  // otto thread scrivono insieme negli stessi pezzi mai toccati: ognuno ritrova i suoi valori
  void concurrentFirstTouch ()
  {
    auto * p = static_cast<int *> (nbm::lazy_zero_alloc (kD2));
    auto const n = int (kD2 / sizeof (int));
    std::atomic<int> bad {0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t)
      threads.emplace_back ([p, n, t, &bad] {
        for (int i = t; i < n; i += 8 * 997) p[i] = i ^ 0x5a5a;
        for (int i = t; i < n; i += 8 * 997) if (p[i] != (i ^ 0x5a5a)) ++bad;
      });
    for (auto& th : threads) th.join ();
    QCOMPARE (bad.load (), 0);
    nbm::lazy_free (p, kD2);
  }

  // regola scritta in NbmLazyAlloc.hpp: il kernel non passa dal gestore, una scrittura su file da pagine mai toccate
  // fallisce; dopo lazy_commit funziona
  void kernelNeedsLazyCommit ()
  {
    auto * p = static_cast<short *> (nbm::lazy_zero_alloc (kD2));
    QTemporaryFile f;
    QVERIFY (f.open ());
#ifdef _WIN32
    QVERIFY (f.write (reinterpret_cast<char const *> (p + 4 * kMB), 2 * kMB) <= 0);
#endif
    QVERIFY (nbm::lazy_commit (p, 60 * 12000 * sizeof (short)));
    QCOMPARE (f.write (reinterpret_cast<char const *> (p), 60 * 12000 * sizeof (short)), qint64 (60 * 12000 * sizeof (short)));
    nbm::lazy_free (p, kD2);
  }

  // accesso oltre la misura chiesta ma nella stessa pagina: funzionava prima e funziona ancora
  void beyondSizeInSamePage ()
  {
    std::size_t const n = 3 * kMB + 10;
    auto * p = static_cast<unsigned char *> (nbm::lazy_zero_alloc (n));
    p[n + 100] = 9;
    QCOMPARE (p[n + 100], (unsigned char) 9);
    nbm::lazy_free (p, n);
  }

  // azzeramento che non impegna: le pagine mai toccate restano non impegnate, quelle scritte tornano a zero
  void zeroOnlyCommitted ()
  {
    auto * p = static_cast<short *> (nbm::lazy_zero_alloc (kD2));
    p[10] = 5;
    p[3 * kMB / sizeof (short)] = 6;
#ifdef _WIN32
    auto const before = nbm::lazy_committed_bytes (p);
    QCOMPARE (before, 2 * kMB);
#endif
    nbm::lazy_zero (p, kD2);
#ifdef _WIN32
    QCOMPARE (nbm::lazy_committed_bytes (p), before);
#endif
    QCOMPARE (p[10], short {0});
    QCOMPARE (p[3 * kMB / sizeof (short)], short {0});
    QCOMPARE (p[20 * kMB / sizeof (short)], short {0});
    std::vector<short> v (100, 7);
    nbm::lazy_zero (v.data (), 50 * sizeof (short));   // memoria normale: come memset
    QCOMPARE (v[49], short {0});
    QCOMPARE (v[50], short {7});
    nbm::lazy_free (p, kD2);
  }

  // le aree liberate lasciano il posto: molte piu' aree delle 16 della tabella, una dopo l'altra
  void freeReusesSlots ()
  {
    for (int i = 0; i < 40; ++i)
      {
        auto * p = static_cast<short *> (nbm::lazy_zero_alloc (4 * kMB));
#ifdef _WIN32
        QCOMPARE (nbm::lazy_committed_bytes (p), std::size_t {0});
#endif
        p[4 * kMB / sizeof (short) - 1] = short (i);
        QCOMPARE (p[4 * kMB / sizeof (short) - 1], short (i));
        nbm::lazy_free (p, 4 * kMB);
      }
  }

  // memoria normale (non pigra): lazy_commit non fa niente
  void commitIgnoresOtherMemory ()
  {
    std::vector<short> v (1000, 3);
    nbm::lazy_commit (v.data (), v.size () * sizeof (short));
    QCOMPARE (nbm::lazy_committed_bytes (v.data ()), std::size_t {0});
    QCOMPARE (v[999], short {3});
  }

  // il produttore dell'audio (Detector, TCI): il Detector nasce con 1800 s (mainwindow.cpp, Detector.cpp) e poi passa al
  // periodo del modo; si impegna solo quello che l'audio scrive
  void producerCommitsThePeriod ()
  {
    ReceiveAudioProducer producer;
    {
      QMutexLocker lock {&dec_data_mutex ()};
      producer.reset (double (NTMAX), false);
      producer.reset (15.0, true);
      producer.data ().d2[15 * 12000 - 1] = 42;
      producer.setFrames (15 * 12000);
    }
#ifdef _WIN32
    auto const ft8 = nbm::lazy_committed_bytes (producer.data ().d2);
    QVERIFY2 (ft8 <= 2 * kMB, qPrintable (QString::number (ft8)));   // periodo + pezzo con kin in fondo
#endif
    auto const block = producer.capture (15 * 12000, 15.0);
    QCOMPARE (block->samples.back (), short {42});
    {
      QMutexLocker lock {&dec_data_mutex ()};
      producer.reset (1800.0, true);
      for (int i = 0; i < 1800 * 12000; i += 6000) producer.data ().d2[i] = 1;   // FST4W-1800: tutto il periodo
      producer.setFrames (1800 * 12000);
    }
#ifdef _WIN32
    QVERIFY (nbm::lazy_committed_bytes (producer.data ().d2) >= kD2 - kMB);
#endif
  }

  // il consumatore (dec_data della GUI) impegna il periodo del blocco nuovo e i campioni arrivano al loro posto
  void consumerCommitsThePeriod ()
  {
    std::unique_ptr<dec_data_t, nbm::LazyDelete<dec_data_t>> target {nbm::lazy_zero_new<dec_data_t> ()};
    ReceiveAudioProducer producer;
    ReceiveAudioConsumer consumer;
    {
      QMutexLocker lock {&dec_data_mutex ()};
      producer.reset (15.0, true);
      for (int i = 0; i < 12000; ++i) producer.data ().d2[i] = short (i % 100);
      producer.setFrames (12000);
    }
    auto const block = producer.capture (12000, 15.0);
    QVERIFY (consumer.accept (block, *target));
#ifdef _WIN32
    QVERIFY (nbm::lazy_committed_bytes (target.get ()) <= 3 * kMB);
#endif
    // primo blocco con 1800 s (Detector appena nato) e poi FT8: gli zeri non impegnano tutta l'area
    ReceiveAudioConsumer consumer2;
    ReceiveAudioProducer producer2;
    {
      QMutexLocker lock {&dec_data_mutex ()};
      producer2.reset (double (NTMAX), false);
      for (int i = 0; i < 12000; ++i) producer2.data ().d2[i] = short (i % 100);
      producer2.setFrames (12000);
    }
    QVERIFY (consumer2.accept (producer2.capture (12000, double (NTMAX)), *target));
    QCOMPARE (target->d2[11999], short (11999 % 100));
#ifdef _WIN32
    QVERIFY (nbm::lazy_committed_bytes (target.get ()) <= 3 * kMB);
#endif
    QCOMPARE (target->params.kin, 12000);
    QCOMPARE (target->d2[11999], short (11999 % 100));
    QCOMPARE (target->d2[12000], short {0});
#ifdef _WIN32
    // ss e savg (5 MB) non toccati: impegnati solo i pezzi di d2 del periodo e quello di params
    QVERIFY (nbm::lazy_committed_bytes (target.get ()) <= 4 * kMB);
#endif
  }
};

QTEST_GUILESS_MAIN (TestNbmLazyAlloc)
#include "test_nbm_lazy_alloc.moc"
