// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 482, IK0NHT): prove della scelta «Permetti la TX sulla stessa frequenza del DX»
// (widgets/NbmTxOnDxFreq.hpp). Il caso col piano vero dell'auto-sequenza e' in test_auto_sequence_reaction
// (sameFrequencyStopFollowsOption).
#include <QtTest>

#include <limits>

#include "widgets/NbmTxOnDxFreq.hpp"

class TestNbmTxOnDxFreq final
  : public QObject
{
  Q_OBJECT

private slots:
  void optionActiveOnlyOutsideHuntAndMultiAnswer ()
  {
    QVERIFY (nbm::txondx::optionActive (true, false, false));
    QVERIFY (!nbm::txondx::optionActive (false, false, false));
    QVERIFY (!nbm::txondx::optionActive (true, true, false));    // Caccia W&P+: lascia il DX occupato
    QVERIFY (!nbm::txondx::optionActive (true, false, true));    // Multi Answer: idem
  }

  void keepCalling_data ()
  {
    QTest::addColumn<bool> ("allow");
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<bool> ("special");
    QTest::addColumn<unsigned> ("tolerance");
    QTest::addColumn<bool> ("keep");
    unsigned const any = std::numeric_limits<unsigned>::max ();
    QTest::newRow ("ft8-acceso") << true << "FT8" << false << 50u << true;
    QTest::newRow ("ft4-acceso") << true << "FT4" << false << 50u << true;
    QTest::newRow ("q65-50hz") << true << "Q65" << false << 50u << false;
    QTest::newRow ("fst4-50hz") << true << "FST4" << false << 50u << false;
    QTest::newRow ("ft8-spento-come-wsjtx") << false << "FT8" << false << 50u << false;
    QTest::newRow ("ft8-fox-hound-contest") << true << "FT8" << true << 50u << false;
    QTest::newRow ("q65-regola-senza-frequenza") << true << "Q65" << false << any << false;
    QTest::newRow ("ft8-tolleranza-infinita") << true << "FT8" << false << any << false;
    QTest::newRow ("msk144-ftol") << true << "MSK144" << false << 200u << false;
    QTest::newRow ("jt65") << true << "JT65" << false << any << false;
  }

  void keepCalling ()
  {
    QFETCH (bool, allow);
    QFETCH (QString, mode);
    QFETCH (bool, special);
    QFETCH (unsigned, tolerance);
    QFETCH (bool, keep);
    QCOMPARE (nbm::txondx::keepCallingOnDxFrequency (allow, mode, special, tolerance), keep);
  }
};

QTEST_MAIN (TestNbmTxOnDxFreq)
#include "test_nbm_tx_on_dx_freq.moc"
