// IC8TEM-Claude (18/12, voce 496, IC8TEM: «La riporto sullo schermo»): finestra fuori dallo schermo all'avvio
// (widgets/NbmScreenFit.hpp)
#include <QtTest>

#include "widgets/NbmScreenFit.hpp"

using nbm::screenfit::fit;

namespace
{
  // schermo principale 1920x1080 (barra delle applicazioni in basso, 40 px); secondo schermo a destra 1280x1024
  QRect const kMain {0, 0, 1920, 1040};
  QRect const kRight {1920, 0, 1280, 984};
}

class TestNbmScreenFit : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void dentroLoSchermoNonSiTocca ()
  {
    auto const f = fit ({100, 100, 800, 600}, {kMain}, kMain);
    QVERIFY (!f.change);
    // un po' fuori in basso (meno di meta'), barra del titolo visibile: resta dov'e'
    QVERIFY (!fit ({100, 600, 800, 600}, {kMain}, kMain).change);
    // fuori in basso per il 60%: torna su
    QVERIFY (fit ({100, 800, 800, 600}, {kMain}, kMain).change);
    // sul secondo schermo: resta li'
    QVERIFY (!fit ({2000, 100, 800, 600}, {kMain, kRight}, kMain).change);
  }

  void secondoSchermoStaccato ()
  {
    // salvata sul secondo schermo, che oggi non c'e': al centro del principale
    auto const f = fit ({2000, 100, 800, 600}, {kMain}, kMain);
    QVERIFY (f.change);
    QVERIFY (f.moved);
    QVERIFY (!f.resized);
    QCOMPARE (f.frame.size (), QSize (800, 600));
    QCOMPARE (f.frame.center (), kMain.center ());
  }

  void fuoriPiuDiMeta ()
  {
    // 75% fuori a destra: rientra, attaccata al bordo destro
    auto const f = fit ({1720, 100, 800, 600}, {kMain}, kMain);
    QVERIFY (f.change);
    QVERIFY (kMain.contains (f.frame));
    QCOMPARE (f.frame.right (), kMain.right ());
    QCOMPARE (f.frame.top (), 100);
  }

  void barraDelTitoloIrraggiungibile ()
  {
    // sopra il bordo alto: si vede piu' di meta' ma la barra del titolo no
    auto const f = fit ({100, -100, 800, 600}, {kMain}, kMain);
    QVERIFY (f.change);
    QCOMPARE (f.frame.top (), 0);
    QCOMPARE (f.frame.left (), 100);
  }

  void piuGrandeDelloSchermo ()
  {
    // salvata su un monitor 1920x1080, oggi un portatile 1366x728 utili: rimpicciolita e dentro
    QRect const laptop {0, 0, 1366, 728};
    auto const f = fit ({0, 0, 1920, 1040}, {laptop}, laptop);
    QVERIFY (f.change);
    QVERIFY (f.resized);
    QCOMPARE (f.frame, laptop);
    // piu' alta dello schermo ma dentro in larghezza
    auto const g = fit ({100, 0, 800, 1200}, {kMain}, kMain);
    QVERIFY (g.resized);
    QCOMPARE (g.frame.height (), kMain.height ());
    QCOMPARE (g.frame.width (), 800);
  }

  void stesaSuDueMonitor ()
  {
    // revisione: cascata larga 2400 px fra il 1920 e il 1280 a destra: resta com'e'
    QVERIFY (!fit ({500, 100, 2400, 600}, {kMain, kRight}, kMain).change);
  }

  void bordiInvisibiliDiWindows10 ()
  {
    // revisione: finestra alta quanto lo schermo con i bordi invisibili (7 px per lato): non si rimpicciolisce
    QVERIFY (!fit ({-7, 0, 974, 1047}, {kMain}, kMain).change);
  }

  void nessunoSchermo ()
  {
    QVERIFY (!fit ({100, 100, 800, 600}, {}, kMain).change);
    QVERIFY (!fit ({}, {kMain}, kMain).change);
  }

  void schermoPrincipaleASinistra ()
  {
    // principale a destra (x da 0), secondo a sinistra con x negative: una finestra li' resta
    QRect const left {-1280, 0, 1280, 984};
    QVERIFY (!fit ({-1000, 100, 800, 600}, {kMain, left}, kMain).change);
    // senza il secondo: torna sul principale
    auto const f = fit ({-1000, 100, 800, 600}, {kMain}, kMain);
    QVERIFY (f.change);
    QVERIFY (kMain.contains (f.frame));
  }
};

QTEST_GUILESS_MAIN (TestNbmScreenFit)

#include "test_nbm_screen_fit.moc"
