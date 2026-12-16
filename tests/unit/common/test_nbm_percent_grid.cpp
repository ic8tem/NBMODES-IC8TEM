// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 406): quote in percentuale con minimi, massimi e ordine di chi cede
#include <numeric>
#include <QtTest>
#include "widgets/NbmPercentGrid.hpp"

using nbm::grid::Track;
using nbm::grid::plan;

class TestNbmPercentGrid final : public QObject
{
  Q_OBJECT

  // la vista MSHV: display (cede) e corpo con decodifiche e comandi (non cede)
  static QVector<Track> mshv (int bodyNeed)
  {
    return {{150, 330, 36, 1}, {bodyNeed, 100000, 64, 0}};
  }

  static int sum (QVector<int> const& v) {return std::accumulate (v.begin (), v.end (), 0);}

private Q_SLOTS:
  void sharesWhenThereIsRoom ()
  {
    auto const p = plan (900, mshv (400));
    QCOMPARE (p.size[0], 324);   // 36%
    QCOMPARE (p.size[1], 576);
    QCOMPARE (p.rest, 0);
    QVERIFY (p.fits);
  }

  void maximumGivesTheRestToTheOthers ()
  {
    auto const p = plan (1100, mshv (400));
    QCOMPARE (p.size[0], 330);
    QCOMPARE (p.size[1], 770);
  }

  void theSpectrumGivesWayFirst ()
  {
    auto const p = plan (700, mshv (510));
    QCOMPARE (p.size[0], 190);
    QCOMPARE (p.size[1], 510);
    QVERIFY (p.fits);
  }

  void theCommandsGiveWayOnlyWhenTheSpectrumIsAtItsMinimum ()
  {
    auto const p = plan (600, mshv (510));
    QCOMPARE (p.size[0], 150);
    QCOMPARE (p.size[1], 510);
    QVERIFY (!p.fits);
  }

  void order ()
  {
    QVector<Track> const t {{10, 100, 40, 2}, {10, 100, 40, 1}, {10, 100, 20, 0}};
    auto const p = plan (60, t);   // vogliono 24, 24, 12: entra
    QCOMPARE (sum (p.size) + p.rest, 60);
    auto const q = plan (30, {{20, 20, 50, 2}, {5, 40, 50, 1}, {5, 40, 0, 0}});
    QCOMPARE (q.size[1], 5);
    QCOMPARE (q.size[0], 20);
    QCOMPARE (q.size[2], 5);
  }

  void emptyRowTakesWhatNobodyWants ()
  {
    auto const p = plan (500, {{0, 100, 50, 1}, {0, 100, 50, 2}});
    QCOMPARE (p.rest, 300);
  }

  void neverBelowMinimumAndNeverOverTotalWhenItFits ()
  {
    for (int total = 500; total <= 1100; ++total)
      {
        auto const p = plan (total, mshv (420));
        QVERIFY (p.size[0] >= 150 && p.size[1] >= 420);
        if (p.fits) QCOMPARE (sum (p.size) + p.rest, total);
      }
  }

  void oneMorePixelNeverShrinksARow ()
  {
    auto last = plan (400, mshv (420));
    for (int total = 401; total <= 1200; ++total)
      {
        auto const p = plan (total, mshv (420));
        for (int i = 0; i < p.size.size (); ++i) QVERIFY (p.size[i] >= last.size[i] - 1);
        last = p;
      }
  }
};

QTEST_APPLESS_MAIN (TestNbmPercentGrid)
#include "test_nbm_percent_grid.moc"
