// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 475): scheda Multi Answer piu' piccola nella vista JTDX fino a 1366 px (NbmMaCardFit.hpp).
#include <QtTest>
#include "widgets/NbmMaCardFit.hpp"

using namespace nbm::macard;

class TestNbmMaCardFit : public QObject
{
  Q_OBJECT

private slots:
  void tight_up_to_1366_in_jtdx ()
  {
    QVERIFY (isTight (1366, true));
    QVERIFY (isTight (1280, true));
    QVERIFY (isTight (876, true));
  }

  // sopra i 1366 px niente cambia
  void not_tight_above_1366 ()
  {
    QVERIFY (!isTight (1367, true));
    QVERIFY (!isTight (1536, true));
    QVERIFY (!isTight (1920, true));
  }

  // fuori dalla vista JTDX niente cambia, nemmeno su finestre strette
  void not_tight_outside_jtdx ()
  {
    QVERIFY (!isTight (1366, false));
    QVERIFY (!isTight (1000, false));
  }

  void unknown_width_is_not_tight ()
  {
    QVERIFY (!isTight (0, true));
    QVERIFY (!isTight (-1, true));
  }

  // le misure non strette sono quelle di sempre: margini 12, spazio 6, elenco al massimo 170
  void normal_metrics_are_todays ()
  {
    auto const m = metrics (false);
    QCOMPARE (m.marginH, 12);
    QCOMPARE (m.marginV, 12);
    QCOMPARE (m.spacing, 6);
    QCOMPARE (m.listMax, 170);
  }

  void tight_metrics_are_smaller_everywhere ()
  {
    auto const n = metrics (false);
    auto const t = metrics (true);
    QVERIFY (t.marginH < n.marginH);
    QVERIFY (t.marginV < n.marginV);
    QVERIFY (t.spacing < n.spacing);
    QVERIFY (t.listMax < n.listMax);
    QVERIFY (t.marginH > 0 && t.marginV > 0 && t.spacing > 0 && t.listMax > 0);
    // quanto si risparmia in altezza con titolo, stato ed elenco (due spazi, due margini): almeno 20 px
    QVERIFY ((n.marginV - t.marginV) * 2 + (n.spacing - t.spacing) * 2 >= 20);
  }
};

QTEST_APPLESS_MAIN (TestNbmMaCardFit)
#include "test_nbm_ma_card_fit.moc"
