// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 407): chi cede per primo nella vista normale sulle finestre piccole
#include <QtTest>
#include "widgets/NbmNormalFold.hpp"

using namespace nbm::normalfold;

class TestNbmNormalFold final : public QObject
{
  Q_OBJECT

  static State normal () {State s; s.normalView = true; return s;}

private Q_SLOTS:
  void foldsOnSmallScreensOnly ()
  {
    QVERIFY (foldAside (1024, 768, normal ()));
    QVERIFY (foldAside (1366, 728, normal ()));
    QVERIFY (!foldAside (1440, 860, normal ()));
    QVERIFY (!foldAside (1280, 1000, normal ()));   // alta: la scheda ci sta accanto alla colonna
    QVERIFY (!foldAside (1803, 925, normal ()));
  }

  void otherViewsAreNotTouched ()
  {
    QVERIFY (!foldAside (1024, 768, State {}));
    QVERIFY (!offerButton (1024, 768, State {}));
  }

  void queuesAndSeparateWindowKeepTheColumn ()
  {
    auto s = normal ();
    s.queues = true;
    QVERIFY (!foldAside (1024, 768, s));
    s = normal ();
    s.detached = true;
    QVERIFY (!foldAside (1024, 768, s));
    QVERIFY (!offerButton (1024, 768, s));
  }

  void theOperatorCanReopenIt ()
  {
    auto s = normal ();
    s.stayOpen = true;
    QVERIFY (!foldAside (1024, 768, s));
    QVERIFY (offerButton (1024, 768, s));   // il pulsante resta, per richiuderla
  }

  void oneRowOnlyWhenPillsWouldWrap ()
  {
    QVERIFY (oneRowBars (true, false, 1024, 768, 1090));
    QVERIFY (!oneRowBars (true, false, 1366, 768, 1090));   // le pillole stanno gia' su una riga
    QVERIFY (!oneRowBars (true, false, 1024, 1000, 1090));  // finestra alta
    QVERIFY (!oneRowBars (true, true, 1024, 768, 1090));    // pillole in colonna a destra
    QVERIFY (!oneRowBars (false, false, 1024, 768, 1090));
  }
};

QTEST_APPLESS_MAIN (TestNbmNormalFold)
#include "test_nbm_normal_fold.moc"
