// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 504, IU8MHG): potenza in TX dell'FT-847 dal misuratore PO (Transceiver/NbmFt847Meter.hpp)
// e scritta al posto del cursore Potenza quando la radio non accetta la potenza via CAT
// (Transceiver/NbmRfPowerLevel.hpp). La prova col motore Hamlib (radio finta) e' in test_hamlib_transceiver.
#include <cmath>
#include <limits>

#include <QtTest>

#include "Transceiver/NbmFt847Meter.hpp"
#include "Transceiver/NbmRfPowerLevel.hpp"

namespace ft = nbm::ft847;
namespace rp = nbm::rfpower;

class TestNbmFt847Meter final : public QObject
{
  Q_OBJECT

private:
  // solo FT-847 (1001), solo con la casella spuntata, solo senza wattmetro vero, solo se Hamlib legge l'ALC
  Q_SLOT void onlyFt847WithBoxTickedAndNoWattmeter ()
  {
    QVERIFY (ft::usesPoMeter (1001u, true, false, true));
    QVERIFY (!ft::usesPoMeter (1001u, false, false, true));   // casella non spuntata: nessun comando in piu'
    QVERIFY (!ft::usesPoMeter (1001u, true, true, true));     // wattmetro vero: vince quello
    QVERIFY (!ft::usesPoMeter (1001u, true, false, false));   // Hamlib senza RIG_LEVEL_ALC
    QVERIFY (!ft::usesPoMeter (1038u, true, false, true));    // FT-847UNI: a senso unico, Hamlib non legge
    QVERIFY (!ft::usesPoMeter (1045u, true, false, true));    // mcHF QRP: stesso file Hamlib, altra radio
    QVERIFY (!ft::usesPoMeter (3073u, true, false, true));    // IC-7300 e le altre: come prima
    QVERIFY (!ft::usesPoMeter (1u, true, false, true));       // radio finta di Hamlib
  }

  // tabella del fork Hamlib di JTDX (ft847_power2mW): 32 tacche, crescente, da 0 a 120 W
  Q_SLOT void tableMatchesJtdx ()
  {
    QCOMPARE (int (sizeof ft::kPoTableMilliwatts / sizeof ft::kPoTableMilliwatts[0]), 32);
    QCOMPARE (ft::kPoTableMilliwatts[0], 0);
    QCOMPARE (ft::kPoTableMilliwatts[1], 2000);
    QCOMPARE (ft::kPoTableMilliwatts[15], 20000);
    QCOMPARE (ft::kPoTableMilliwatts[29], 100000);
    QCOMPARE (ft::kPoTableMilliwatts[31], 120000);
    for (int i = 1; i != 32; ++i) QVERIFY (ft::kPoTableMilliwatts[i] > ft::kPoTableMilliwatts[i - 1]);
  }

  // Hamlib da' n/31: ogni tacca torna la sua riga della tabella, anche dove n/31*31 non fa un intero esatto
  Q_SLOT void everyStepMapsToItsRow ()
  {
    for (int n = 0; n != 32; ++n)
      QCOMPARE (ft::poLevelToMilliwatts (static_cast<float> (n) / 0x1F), ft::kPoTableMilliwatts[n]);
  }

  Q_SLOT void outOfRangeStaysInTable ()
  {
    QCOMPARE (ft::poLevelToMilliwatts (-0.5f), 0);
    QCOMPARE (ft::poLevelToMilliwatts (0.f), 0);
    QCOMPARE (ft::poLevelToMilliwatts (1.05f), 120000);
    QCOMPARE (ft::poLevelToMilliwatts (7.f), 120000);
    QCOMPARE (ft::poLevelToMilliwatts (std::numeric_limits<float>::quiet_NaN ()), 0);
    QCOMPARE (ft::poLevelToMilliwatts (std::numeric_limits<float>::infinity ()), 120000);
  }

  // cursore, nascosto o scritta: solo kRfPowerFixedOnRig porta la scritta, ogni altro «non disponibile» nasconde
  Q_SLOT void viewForRfPowerLevel ()
  {
    QCOMPARE (rp::viewFor (true, 75), rp::View::Slider);
    QCOMPARE (rp::viewFor (true, 0), rp::View::Slider);
    QCOMPARE (rp::viewFor (false, 0), rp::View::Hidden);          // nessuna radio, solo PTT, radio chiusa, TCI
    QCOMPARE (rp::viewFor (false, rp::kRfPowerFixedOnRig), rp::View::FixedNote);
    QCOMPARE (rp::viewFor (true, rp::kRfPowerFixedOnRig), rp::View::Slider);
    QCOMPARE (rp::viewFor (false, 50), rp::View::Hidden);
  }
};

QTEST_GUILESS_MAIN (TestNbmFt847Meter);
#include "test_nbm_ft847_meter.moc"
