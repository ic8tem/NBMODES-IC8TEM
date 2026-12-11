// IC8TEM-Claude (10/12, voce 212, IC8TEM: «si procedi»): blocco della TX fra istanze (idea dal «transmit interlock»
// di WS-Hub di WA1HCO, codice scritto da zero). Prova la logica pura: due istanze mai insieme, scadenza, proprietario
// morto, gruppi, parola sporca; e la memoria condivisa vera dentro un processo (due oggetti, stesso gruppo).
#include <QtTest>
#include <QSet>
#include <thread>
#include <vector>
#include "widgets/NbmTxLock.hpp"
#include "widgets/NbmTxLockShared.hpp"

using namespace nbm::txlock;

namespace
{
  auto const allAlive = [] (quint32) {return true;};
}

class TestNbmTxLock : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void pack_unpack ()
  {
    auto const w = pack (1234u, 0xfffffff0u);
    QCOMPARE (ownerOf (w), 1234u);
    QCOMPARE (beatOf (w), 0xfffffff0u);
    QCOMPARE (ownerOf (0), 0u);
  }

  // A trasmette: B e' bloccato; A finisce: B parte
  void two_instances_never_together ()
  {
    std::atomic<Word> w {0};
    auto a = acquire (w, 100, 1000, allAlive);
    QCOMPARE (a.result, Result::Acquired);
    auto b = acquire (w, 200, 1001, allAlive);
    QCOMPARE (b.result, Result::Busy);
    QCOMPARE (b.owner, 100u);
    QCOMPARE (b.ageTicks, 1);
    // A rinfresca durante la TX (13 s di FT8): B resta bloccato tutto il tempo
    for (quint32 t = 1001; t < 1130; ++t)
      {
        QVERIFY (refresh (w, 100, t));
        QCOMPARE (acquire (w, 200, t, allAlive).result, Result::Busy);
      }
    // B non puo' liberare il gruppo di A
    QVERIFY (!release (w, 200));
    QCOMPARE (ownerOf (w.load ()), 100u);
    QVERIFY (release (w, 100));
    QCOMPARE (w.load (), Word {0});
    QCOMPARE (acquire (w, 200, 1131, allAlive).result, Result::Acquired);
    // chi ha gia' il gruppo lo rinfresca soltanto
    QCOMPARE (acquire (w, 200, 1132, allAlive).result, Result::Refreshed);
  }

  // istanza bloccata (viva ma senza battito): il gruppo scade da solo dopo kExpireTicks, mai per sempre
  void stuck_owner_expires ()
  {
    std::atomic<Word> w {0};
    QCOMPARE (acquire (w, 100, 5000, allAlive).result, Result::Acquired);
    QCOMPARE (acquire (w, 200, 5000 + kExpireTicks, allAlive).result, Result::Busy);
    QCOMPARE (acquire (w, 200, 5000 + kExpireTicks + 1, allAlive).result, Result::Acquired);
    // A si risveglia: il gruppo non e' piu' suo, e lo sa (deve fermare la TX)
    QVERIFY (!refresh (w, 100, 5000 + kExpireTicks + 2));
    QVERIFY (!release (w, 100));
    QCOMPARE (ownerOf (w.load ()), 200u);
  }

  // istanza chiusa male (processo sparito): il gruppo si prende subito, senza aspettare la scadenza
  void dead_owner_released_at_once ()
  {
    std::atomic<Word> w {0};
    QCOMPARE (acquire (w, 100, 10, allAlive).result, Result::Acquired);
    auto const only200 = [] (quint32 pid) {return pid == 200;};
    QCOMPARE (acquire (w, 200, 11, only200).result, Result::Acquired);
    QCOMPARE (holder (w.load (), 12, only200), 200u);
    QCOMPARE (holder (w.load (), 12, [] (quint32) {return false;}), 0u);
  }

  // parola sporca o orologio a 32 bit che gira: mai un blocco eterno
  void dirty_word_and_wraparound ()
  {
    std::atomic<Word> w {pack (100, 1000000)};   // battito molto «nel futuro»
    QCOMPARE (acquire (w, 200, 10, allAlive).result, Result::Acquired);
    // battito appena nel futuro (scritto dopo la nostra lettura dell'orologio): vale come fresco
    w = pack (100, 12);
    QCOMPARE (acquire (w, 200, 10, allAlive).result, Result::Busy);
    // giro dell'orologio a 32 bit: 0xffffffff -> 3 sono 4 decimi
    w = pack (100, 0xffffffffu);
    auto const b = acquire (w, 200, 3, allAlive);
    QCOMPARE (b.result, Result::Busy);
    QCOMPARE (b.ageTicks, 4);
    QCOMPARE (acquire (w, 200, 3 + kExpireTicks, allAlive).result, Result::Acquired);
  }

  void groups ()
  {
    QCOMPARE (normalizeGroup ("  Antenna   1 "), QString {"antenna 1"});
    QCOMPARE (normalizeGroup (""), QString {"1"});
    QCOMPARE (sharedName ("Antenna 1"), sharedName ("antenna 1"));
    QVERIFY (sharedName ("antenna 1") != sharedName ("antenna 2"));
    QVERIFY (sharedName ("x").startsWith ("NBMODES-TXLOCK-v2-"));
    // gruppi diversi = parole diverse: due istanze di gruppi diversi trasmettono insieme
    std::atomic<Word> g1 {0}, g2 {0};
    QCOMPARE (acquire (g1, 100, 1, allAlive).result, Result::Acquired);
    QCOMPARE (acquire (g2, 200, 1, allAlive).result, Result::Acquired);
  }

  // molti «processi» (thread) che partono nello stesso istante: uno solo prende il gruppo
  void race_only_one_wins ()
  {
    for (int round = 0; round < 50; ++round)
      {
        std::atomic<Word> w {0};
        std::atomic<int> winners {0};
        std::vector<std::thread> threads;
        for (quint32 pid = 1; pid <= 8; ++pid)
          threads.emplace_back ([&w, &winners, pid] {
              if (acquire (w, pid, 500, allAlive).result == Result::Acquired) ++winners;
            });
        for (auto& t : threads) t.join ();
        QCOMPARE (winners.load (), 1);
      }
  }

  // IC8TEM-Claude (11/12, revisione voce 212): due istanze FT8 sulla stessa parita' che partono insieme a ogni
  // periodo (A arriva sempre prima al giro di guiUpdate). Senza turno vincerebbe sempre A; con il turno si alternano.
  void alternate_turns_same_parity ()
  {
    std::atomic<Word> w {0}, waiter {0};
    std::atomic<quint32> last {0};
    quint32 ya = 0, yb = 0;
    quint32 const waitFresh = 2 * 150 + 50;   // FT8: due periodi + 5 s
    QString winners;
    for (int period = 0; period < 6; ++period)
      {
        quint32 const t0 = 1000 + 300 * period;   // ogni 30 s (stessa parita')
        quint32 who = 0, txEnd = 0;
        for (quint32 t = t0; t < t0 + 150; ++t)
          {
            // partenza in ritardo ammessa solo nei primi 2 s: chi non trasmette ci prova a ogni giro (prima A)
            if (t < t0 + 20)
              for (quint32 pid : {100u, 200u})
                if (who != pid && acquireTurn (w, waiter, last, pid, t, waitFresh, pid == 100 ? ya : yb,
                                               allAlive).result == Result::Acquired)
                  {
                    QCOMPARE (who, 0u);
                    who = pid;
                    txEnd = t + 126;
                  }
            if (who && t > txEnd - 126 && t < txEnd) QVERIFY (refresh (w, who, t));
            else if (who && t == txEnd) QVERIFY (releaseTurn (w, last, who));
            // mai due insieme
            QVERIFY (ownerOf (w.load ()) == 0 || ownerOf (w.load ()) == who);
          }
        QVERIFY (who);
        winners += who == 100 ? 'A' : 'B';
      }
    QCOMPARE (winners, QString {"ABABAB"});
  }

  // il turno non blocca mai per sempre: chi aspettava sparisce, muore o smette di chiedere
  void yield_never_forever ()
  {
    std::atomic<Word> w {0}, waiter {pack (200, 1000)};
    std::atomic<quint32> last {100};
    quint32 ya = 0;
    // B aspetta da poco e non si fa vivo: A cede al massimo kYieldGraceTicks, poi trasmette
    quint32 t = 1000;
    int yielded = 0;
    for (; t < 1100; ++t)
      {
        auto const o = acquireTurn (w, waiter, last, 100, t, 350, ya, allAlive);
        if (o.result == Result::Acquired) break;
        QVERIFY (o.yielded);
        QCOMPARE (o.owner, 200u);
        QCOMPARE (ownerOf (waiter.load ()), 200u);   // chi cede non si scrive come «in attesa»
        ++yielded;
      }
    QVERIFY (yielded > 0);
    QVERIFY (t <= 1000 + 2 * kYieldGraceTicks);
    QVERIFY (releaseTurn (w, last, 100));
    // B e' morto: nessuna cessione
    waiter.store (pack (200, t));
    ya = 0;
    QCOMPARE (acquireTurn (w, waiter, last, 100, t + 1, 350, ya, [] (quint32 pid) {return pid != 200;}).result,
              Result::Acquired);
    QVERIFY (releaseTurn (w, last, 100));
    // l'attesa di B e' vecchia (oltre waitFresh): nessuna cessione
    waiter.store (pack (200, t));
    ya = 0;
    QCOMPARE (acquireTurn (w, waiter, last, 100, t + 351, 350, ya, allAlive).result, Result::Acquired);
    QVERIFY (releaseTurn (w, last, 100));
    // chi non ha trasmesso per ultimo non cede mai
    waiter.store (pack (200, t + 400));
    last.store (300);
    ya = 0;
    QCOMPARE (acquireTurn (w, waiter, last, 100, t + 401, 350, ya, allAlive).result, Result::Acquired);
  }

  // memoria condivisa vera: due oggetti dello stesso gruppo vedono la stessa parola; l'osservatore non libera mai
  void shared_memory_same_process ()
  {
    auto const group = QStringLiteral ("prova-test-%1").arg (QCoreApplication::applicationPid ());
    Shared a {group, "prova-a"};
    QVERIFY (a.ok ());
    QCOMPARE (a.holderPid (), 0u);
    QCOMPARE (a.acquire ().result, Result::Acquired);
    QVERIFY (a.mine ());
    {
      Shared watch {group, {}, true};
      QVERIFY (watch.ok ());
      QCOMPARE (watch.holderPid (), Shared::myPid ());
      QCOMPARE (watch.holderName (), QString {"prova-a"});
    }
    QVERIFY (a.mine ());   // l'osservatore distrutto non ha liberato il gruppo
    QVERIFY (a.refresh ());
    QVERIFY (a.release ());
    QCOMPARE (a.holderPid (), 0u);
    QVERIFY (Shared::alive (Shared::myPid ()));
    QVERIFY (!Shared::alive (0));
    auto const t0 = Shared::nowTicks ();   // orologio monotono in decimi
    QThread::msleep (350);
    QVERIFY (Shared::nowTicks () - t0 >= 2u);
  }
};

QTEST_GUILESS_MAIN (TestNbmTxLock)
#include "test_nbm_tx_lock.moc"
