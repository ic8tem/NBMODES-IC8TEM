// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Libera e avvisa»): guardia della memoria della versione a 32 bit
// (widgets/NbmMemGuard.hpp): sopra circa 1,5 GB si libera una volta, di nuovo solo se la memoria torna a salire.
#include <QTest>

#include "widgets/NbmMemGuard.hpp"

using namespace nbm::memguard;

class TestNbmMemGuard : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void belowLimitNothing ()
  {
    Guard g;
    QVERIFY (!check (g, 300));
    QVERIFY (!check (g, kLimitMB - 1));
    QCOMPARE (g.times, 0);
  }

  Q_SLOT void failedMeasureNothing ()
  {
    Guard g;
    QVERIFY (!check (g, -1));
    QVERIFY (!check (g, 0));
  }

  Q_SLOT void oncePerRise ()
  {
    Guard g;
    QVERIFY (check (g, 1600));          // prima volta: libera
    QVERIFY (!check (g, 1590));         // un minuto dopo, ancora sopra ma non e' risalita
    QVERIFY (!check (g, 1650));         // +50 MB: ancora no
    QVERIFY (check (g, 1600 + kStepMB));   // risalita di 128 MB: di nuovo
    QCOMPARE (g.times, 2);
    QVERIFY (!check (g, 1700));
  }

  Q_SLOT void rearmAfterDrop ()
  {
    Guard g;
    QVERIFY (check (g, 1700));
    QVERIFY (!check (g, 1500));                  // appena sotto la soglia: non riarma ancora
    QVERIFY (!check (g, 1540));                  // e qui (sopra la soglia, sotto 1700+128) niente
    QVERIFY (!check (g, kLimitMB - kStepMB - 1));   // scesa bene: riarmo
    QVERIFY (check (g, kLimitMB));               // ripassa la soglia: di nuovo
    QCOMPARE (g.times, 2);
  }

  Q_SLOT void testLimit ()
  {
    // la soglia si puo' abbassare (prova in --test-mode con NBM_MEMGUARD_LIMIT_MB)
    Guard g;
    QVERIFY (check (g, 120, 100));
    QVERIFY (!check (g, 130, 100));
  }

  Q_SLOT void x64Constant ()
  {
    // il controllo vive solo nella x86: la scelta e' alla compilazione, come per le 2000 righe (voce 481 A14)
    QCOMPARE (kLimitMB, qint64 (1536));
  }
};

QTEST_GUILESS_MAIN (TestNbmMemGuard)
#include "test_nbm_mem_guard.moc"
