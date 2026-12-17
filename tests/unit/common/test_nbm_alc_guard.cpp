// IC8TEM-Claude (16/12, voce 405): regola di Vol TX con l'ALC che lavora (NbmAlcGuard.hpp)
#include <QtTest>
#include "widgets/NbmAlcGuard.hpp"

using A = nbm::AlcGuard::Action;

class TestNbmAlcGuard : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void onlyZeroOrFullNeverLowers ()   // Elecraft K4 via Hamlib: solo 0 o 100 %
  {
    nbm::AlcGuard g;
    int att = 0, n = 0, warn = 0;
    for (int i = 0; i < 300; ++i)
      {
        auto a = g.feed (i % 3 ? 1000 : 0, i * 1000, att, 450, &att);
        if (a == A::Lower) ++n;
        if (a == A::OnlyZeroOrFull) ++warn;
      }
    QCOMPARE (n, 0);
    QCOMPARE (att, 0);
    QCOMPARE (warn, 1);
  }
  void needsThreeInARow ()
  {
    nbm::AlcGuard g;
    int att = 0;
    g.feed (150, 0, att, 450, &att);   // lettura vera
    QCOMPARE (g.feed (500, 1000, att, 450, &att), A::None);
    QCOMPARE (g.feed (500, 2000, att, 450, &att), A::None);
    QCOMPARE (g.feed (500, 3000, att, 450, &att), A::Lower);
    QCOMPARE (att, 5);
    QCOMPARE (g.feed (100, 4000, att, 450, &att), A::None);   // sotto soglia: si riparte
    QCOMPARE (g.feed (500, 5000, att, 450, &att), A::None);
  }
  void atMostOneStepPerSecond ()
  {
    nbm::AlcGuard g;
    int att = 0;
    g.feed (150, 0, att, 450, &att);
    for (int t = 100; t <= 300; t += 100) g.feed (500, t, att, 450, &att);
    QCOMPARE (att, 5);
    QCOMPARE (g.feed (500, 900, att, 450, &att), A::None);
    QCOMPARE (g.feed (500, 1400, att, 450, &att), A::Lower);
    QCOMPARE (att, 10);
  }
  void stopsSixDbBelowOperatorChoice ()
  {
    nbm::AlcGuard g;
    int att = 20, warn = 0;
    g.feed (150, 0, att, 450, &att);
    for (int i = 1; i < 100; ++i)
      if (g.feed (800, i * 1000, att, 450, &att) == A::LimitReached) ++warn;
    QCOMPARE (att, 80);
    QCOMPARE (warn, 1);
    // l'operatore rialza a mano: e' la sua nuova scelta, al massimo altri 6 dB
    att = 30;
    g.operatorMoved ();
    for (int i = 100; i < 200; ++i) g.feed (800, i * 1000, att, 450, &att);
    QCOMPARE (att, 90);
  }
  // voce 457 (verifica 451, punto 4): il valore gia' abbassato rimesso dal programma non e' una scelta dell'operatore
  void programRestoreKeepsCeiling ()
  {
    nbm::AlcGuard g;
    g.setBand ("20m", 0);
    int att = 20;
    g.feed (150, 0, att, 450, &att);
    for (int i = 1; i < 100; ++i) g.feed (800, i * 1000, att, 450, &att);
    QCOMPARE (att, 80);
    // stesso Vol TX (senza memoria Tune propria, che ha un conto a parte): Tune ad att 100, poi 80 rimesso dal
    // programma: prima diventava la base e scendeva a 140
    att = 100;
    for (int i = 100; i < 110; ++i) g.feed (800, i * 1000, att, 450, &att);
    QCOMPARE (att, 100);
    att = 80;
    for (int i = 110; i < 200; ++i) g.feed (800, i * 1000, att, 450, &att);
    QCOMPARE (att, 80);
    QCOMPARE (g.dropped (), 60);
  }
  void restartKeepsCeiling ()   // riavvio: il conto della banda torna dal .ini
  {
    nbm::AlcGuard g;
    g.setBand ("20m", 60);
    int att = 80;
    g.feed (150, 0, att, 450, &att);
    for (int i = 1; i < 100; ++i) g.feed (800, i * 1000, att, 450, &att);
    QCOMPARE (att, 80);
    nbm::AlcGuard h;
    h.setBand ("20m", 25);   // aveva abbassato 2,5 dB: ne restano 3,5
    att = 45;
    h.feed (150, 0, att, 450, &att);
    for (int i = 1; i < 100; ++i) h.feed (800, i * 1000, att, 450, &att);
    QCOMPARE (att, 80);
    QCOMPARE (h.dropped (), 60);
  }
  void bandHasItsOwnBudget ()
  {
    nbm::AlcGuard g;
    g.setBand ("20m", 60);
    int att = 80, warn = 0;
    g.feed (150, 0, att, 450, &att);
    for (int i = 1; i < 10; ++i) g.feed (800, i * 1000, att, 450, &att);
    QCOMPARE (att, 80);
    g.setBand ("40m", 0);
    att = 10;
    for (int i = 10; i < 100; ++i)
      if (g.feed (800, i * 1000, att, 450, &att) == nbm::AlcGuard::Action::LimitReached) ++warn;
    QCOMPARE (att, 70);
    QCOMPARE (warn, 1);
  }
  void limitWarnedOncePerBand ()   // verifica 451, R4-4: non a ogni TX
  {
    nbm::AlcGuard g;
    g.setBand ("20m", 60);
    int att = 80, warn = 0;
    g.feed (150, 0, att, 450, &att);
    for (int tx = 0; tx < 5; ++tx)
      {
        for (int i = 1; i < 10; ++i)
          if (g.feed (800, tx * 100000 + i * 1000, att, 450, &att) == nbm::AlcGuard::Action::LimitReached) ++warn;
        g.endTx ();
      }
    QCOMPARE (warn, 1);
  }
  void gestureCauses ()
  {
    QVERIFY (nbm::AlcGuard::operatorGesture ("rotella"));
    QVERIFY (nbm::AlcGuard::operatorGesture ("cursore"));
    QVERIFY (nbm::AlcGuard::operatorGesture ("tastiera"));
    QVERIFY (nbm::AlcGuard::operatorGesture ("valore scritto"));
    QVERIFY (!nbm::AlcGuard::operatorGesture ("programma"));
    QVERIFY (!nbm::AlcGuard::operatorGesture ("memoria potenza per banda"));
    QVERIFY (!nbm::AlcGuard::operatorGesture ("memoria potenza (fine Tune)"));
    QVERIFY (!nbm::AlcGuard::operatorGesture (nullptr));
  }
  void neverPastMaximum ()
  {
    nbm::AlcGuard g;
    int att = 440;
    g.feed (150, 0, att, 450, &att);
    for (int i = 1; i < 20; ++i) g.feed (800, i * 1000, att, 450, &att);
    QCOMPARE (att, 450);
  }
};

QTEST_GUILESS_MAIN (TestNbmAlcGuard)
#include "test_nbm_alc_guard.moc"
