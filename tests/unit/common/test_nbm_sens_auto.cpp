// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 746: motore sensibile FT4 acceso da solo sui PC veloci (widgets/NbmSensAuto.hpp)
#include <QTest>
#include "NbmDecodeLoad.hpp"
#include "widgets/NbmSensAuto.hpp"

using nbm::SensAuto;
using Change = nbm::SensAuto::Change;

class TestNbmSensAuto : public QObject
{
  Q_OBJECT
  qint64 const budget = nbm::decode_budget_ms (7.5);

  // un PC che senza motore impiega ms: quante volte cambia stato in n decodifiche, col motore al 45% in piu'
  int changes (SensAuto& a, qint64 ms, int n, double cost = 1.45)
  {
    int c = 0;
    for (int i = 0; i < n; ++i)
      {
        bool const ran = a.on ();
        if (a.observe (ran ? qint64 (ms * cost) : ms, budget, ran, true) != Change::None) ++c;
      }
    return c;
  }

private slots:
  void fastPcTurnsItOnOnce ()
  {
    QCOMPARE (budget, qint64 (2000));
    SensAuto a;
    QVERIFY (!a.on ());
    QCOMPARE (changes (a, 300, SensAuto::kNeedMin - 1), 0);
    QCOMPARE (changes (a, 300, 1), 1);
    QVERIFY (a.on ());
    QCOMPARE (changes (a, 300, 5000), 0);
    // al limite della soglia: col motore resta nel tempo e non oscilla
    SensAuto b;
    QCOMPARE (changes (b, 700, 5000), 1);
    QVERIFY (b.on ());
  }

  void slowPcNeverGetsIt ()
  {
    for (qint64 ms : {701, 1000, 1900, 2500, 6000})
      {
        SensAuto a;
        QCOMPARE (changes (a, ms, 2000), 0);
        QVERIFY (!a.on ());
      }
  }

  // una lenta in mezzo (antivirus, avvio) fa ripartire il conto
  void fastOnesMustBeInARow ()
  {
    SensAuto a;
    for (int i = 0; i < 200; ++i) a.observe (i % SensAuto::kNeedMin ? 300 : 900, budget, false, true);
    QVERIFY (!a.on ());
  }

  void lateDecodeTurnsItOffAtOnce ()
  {
    SensAuto a;
    changes (a, 300, SensAuto::kNeedMin);
    QCOMPARE (a.observe (2000, budget, true, true), Change::None);   // in tempo, una sola oltre il 75%
    QCOMPARE (a.observe (2001, budget, true, true), Change::Late);
    QVERIFY (!a.on ());
    SensAuto b;
    changes (b, 300, SensAuto::kNeedMin);
    QCOMPARE (b.observe (1600, budget, true, true), Change::None);
    QCOMPARE (b.observe (1400, budget, true, true), Change::None);
    QCOMPARE (b.observe (1600, budget, true, true), Change::None);
    QCOMPARE (b.observe (1600, budget, true, true), Change::Off);
  }

  // il motore che su quel PC costa molto di piu' del previsto: pochi tentativi, sempre piu' radi
  void doesNotOscillate ()
  {
    SensAuto a;
    int const c = changes (a, 600, 1000, 4.);
    QVERIFY2 (c <= 2 * 11, qPrintable (QString::number (c)));
    QCOMPARE (a.need (), int (SensAuto::kNeedMax));
    // regge a lungo: un picco dopo ore non pesa come il primo
    a = SensAuto {};
    changes (a, 300, SensAuto::kNeedMin);
    a.observe (3000, budget, true, true);
    QCOMPARE (a.need (), 2 * SensAuto::kNeedMin);
    changes (a, 300, 2 * SensAuto::kNeedMin + SensAuto::kHeld);
    QCOMPARE (a.need (), int (SensAuto::kNeedMin));
  }

  void depthOrLoadReducedMeansOff ()
  {
    SensAuto a;
    changes (a, 300, SensAuto::kNeedMin);
    QCOMPARE (a.observe (300, budget, true, false), Change::Off);
    QCOMPARE (a.need (), int (SensAuto::kNeedMin));   // non e' colpa del motore
    for (int i = 0; i < 100; ++i) QCOMPARE (a.observe (300, budget, false, false), Change::None);
    QVERIFY (!a.on ());
  }

  // decodifica partita prima dell'accensione, tempi assurdi: non contano
  void strayTimes ()
  {
    SensAuto a;
    changes (a, 300, SensAuto::kNeedMin);
    QCOMPARE (a.observe (5000, budget, false, true), Change::None);
    QVERIFY (a.on ());
    QCOMPARE (a.observe (-1, budget, true, true), Change::None);
    QCOMPARE (a.observe (300, 0, true, true), Change::None);
  }
};

QTEST_GUILESS_MAIN (TestNbmSensAuto)
#include "test_nbm_sens_auto.moc"
