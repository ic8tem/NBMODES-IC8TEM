// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 456, IK0NHT: vista JTDX sugli schermi da 15"): misure delle tre colonne (NbmJtdxFit.hpp).
#include <QtTest>
#include "widgets/NbmJtdxFit.hpp"

using namespace nbm::jtdxfit;

namespace
{
  // carattere piccolo degli schermi sotto 1600x900: Courier New 10 (8 px), comandi 550x430 (foto del 16/12)
  Input small15 (int width, int height)
  {
    Input in;
    in.width = width;
    in.height = height;
    in.gap = 6;
    in.sideMin = 550;
    in.sideNeedH = 430;
    in.charW = 8;
    in.paneExtra = 32;
    return in;
  }
}

class TestNbmJtdxFit : public QObject
{
  Q_OBJECT

private slots:
  // 1366x768 (finestra massimizzata, corpo circa 1342x610): tre colonne, decodifiche uguali, niente strisce vuote
  void laptop_1366 ()
  {
    auto const in = small15 (1342, 610);
    auto const p = plan (in);
    QVERIFY (p.three);
    QCOMPARE (p.band, p.rx);
    QVERIFY (p.band >= paneWidth (in, 44));
    QCOMPARE (p.band + p.rx + p.side + 2 * in.gap, in.width);
    QVERIFY (p.side >= in.sideMin);
  }

  // 1920x1080 al 150% (1280x720): ci stanno ancora, con righe fino al secondo nominativo
  void laptop_1280 ()
  {
    auto const p = plan (small15 (1240, 620));
    QVERIFY (p.three);
    QVERIFY (p.band >= paneWidth (small15 (1240, 620), minChars));
  }

  // la finestra di serie (876x688) resta come prima
  void default_window_stays ()
  {
    QVERIFY (!plan (small15 (852, 600)).three);
  }

  // carattere grande a 1366: i comandi non lasciano posto, resta la disposizione di prima
  void big_font_1366_stays ()
  {
    auto in = small15 (1342, 610);
    in.charW = 10;
    in.sideMin = 794;
    QVERIFY (!plan (in).three);
  }

  // troppo bassa per la colonna dei comandi
  void low_window_stays ()
  {
    QVERIFY (!plan (small15 (1342, 400)).three);
  }

  // finestra larga: le decodifiche si fermano a 60 caratteri, il resto ai comandi
  void wide_window_caps_decodes ()
  {
    auto const in = small15 (1900, 900);
    auto const p = plan (in);
    QVERIFY (p.three);
    QCOMPARE (p.band, paneWidth (in, maxChars));
    QCOMPARE (p.rx, p.band);
    QCOMPARE (p.side, in.width - 2 * in.gap - 2 * p.band);
  }

  // entrare chiede un margine, restare no: niente avanti e indietro
  void hysteresis ()
  {
    auto in = small15 (0, 600);
    in.width = 2 * paneWidth (in, minChars) + in.sideMin + 2 * in.gap + enterMargin / 2;
    QVERIFY (!plan (in).three);
    in.wasThree = true;
    QVERIFY (plan (in).three);
    in.width -= enterMargin;
    QVERIFY (!plan (in).three);
  }

  // il divisore trascinato col mouse (voce 405) vale, ma Frequenza RX e comandi restano interi
  void user_share ()
  {
    auto in = small15 (1500, 700);
    in.userShare = 250;
    auto p = plan (in);
    QVERIFY (p.three);
    QCOMPARE (p.band, (1500 - 6) * 250 / 1000);
    QCOMPARE (p.band + p.rx + p.side + 2 * in.gap, in.width);
    in.userShare = 999;
    p = plan (in);
    QCOMPARE (p.rx, paneWidth (in, minChars));
    QVERIFY (p.side >= in.sideMin);
    in.userShare = 1;
    p = plan (in);
    QCOMPARE (p.band, paneWidth (in, minChars));
    QVERIFY (p.side >= in.sideMin);
  }

  void rows_of_a_pane ()
  {
    QCOMPARE (rows (610, 40, 16), 35);
    QCOMPARE (rows (30, 40, 16), 0);
    QCOMPARE (rows (610, 40, 0), 0);
  }

  // ---- voce 466: due colonne come JTDX, fascia dei comandi sotto
  // 1366x768 ingrandita: corpo 1342x610, fascia alta 250, blocchi da 550
  void two_laptop_1366 ()
  {
    auto in = small15 (1342, 610);
    in.sideNeedH = 250;
    auto const p = planTwo (in);
    QVERIFY (p.two);
    QCOMPARE (p.band + p.rx + in.gap, in.width);
    QVERIFY (p.band >= paneWidth (in, 60));   // righe intere con paese e stato
    QCOMPARE (p.stripH, 250);
  }

  void two_needs_two_blocks_in_width ()
  {
    auto in = small15 (1100, 700);
    in.sideNeedH = 250;
    QVERIFY (!planTwo (in).two);               // 2 x 550 + gap non ci stanno
    in.width = 1160;
    QVERIFY (planTwo (in).two);
  }

  void two_needs_rows_above_the_strip ()
  {
    auto in = small15 (1342, 0);
    in.sideNeedH = 250;
    in.height = 250 + rowsHeader + minRows * in.rowH;     // appena le righe minime, ma serve il margine per entrare
    QVERIFY (!planTwo (in).two);
    in.height += enterMargin;
    QVERIFY (planTwo (in).two);
    in.wasThree = true;                                   // restarci non vuole margine
    in.height -= enterMargin;
    QVERIFY (planTwo (in).two);
    in.height -= 1;
    QVERIFY (!planTwo (in).two);
  }

  void two_user_share ()
  {
    auto in = small15 (1342, 610);
    in.sideNeedH = 250;
    in.userShare = 300;
    auto const p = planTwo (in);
    QVERIFY (p.two);
    QCOMPARE (p.band + p.rx + in.gap, in.width);
    QVERIFY (p.band < p.rx);
    in.userShare = 50;                                    // non scende sotto il minimo
    QCOMPARE (planTwo (in).band, paneWidth (in, minChars));
    in.userShare = 990;
    QCOMPARE (planTwo (in).rx, paneWidth (in, minChars));
  }

  // restarci non vuole il margine nemmeno in larghezza: dentro con 2 blocchi + gap + mezzo margine, fuori se ci si entra
  void two_width_hysteresis ()
  {
    auto in = small15 (0, 700);
    in.sideNeedH = 250;
    in.width = 2 * in.sideMin + 2 * in.gap + enterMargin / 2;
    QVERIFY (!planTwo (in).two);
    in.wasThree = true;
    QVERIFY (planTwo (in).two);
  }

  void two_row_height_zero_is_safe ()
  {
    auto in = small15 (1342, 610);
    in.sideNeedH = 250;
    in.rowH = 0;                                          // trattato come 1: niente divisioni, niente righe negative
    QVERIFY (planTwo (in).two);
  }

  void two_share_out_of_range_is_even ()
  {
    auto in = small15 (1342, 610);
    in.sideNeedH = 250;
    in.userShare = 0;
    QCOMPARE (planTwo (in).band, planTwo (in).rx + 0);    // metà e metà (differenza di un pixel al massimo)
    in.userShare = 1000;
    auto const p = planTwo (in);
    QVERIFY (p.band + p.rx + in.gap == in.width);
  }

  void two_unknown_input_is_not_two ()
  {
    Input in;
    QVERIFY (!planTwo (in).two);
    in = small15 (1342, 610);
    in.sideNeedH = 0;
    QVERIFY (!planTwo (in).two);                          // senza altezza della fascia non si sa se ci sta
  }
};

QTEST_APPLESS_MAIN (TestNbmJtdxFit)
#include "test_nbm_jtdx_fit.moc"
