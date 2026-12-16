// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 413, IZ0BTV): regole per accendere e spegnere la radio via CAT
// (Transceiver/NbmRigPower.hpp). Le prove sui motori sono in test_hamlib_transceiver, test_nbm_native_cat e
// test_tci_transceiver_characterization.
#include <QtTest>

#include "Transceiver/NbmRigPower.hpp"

namespace rp = nbm::rigpower;
using Port = TransceiverFactory::Capabilities;

class TestNbmRigPower final : public QObject
{
  Q_OBJECT

private slots:
  void enginesThatCanDoIt ()
  {
    QVERIFY (rp::canPowerOn (Port::serial, false));      // Hamlib seriale, CAT nativo
    QVERIFY (rp::canPowerOn (Port::usb, false));         // Hamlib USB
    QVERIFY (rp::canPowerOn (Port::tci, false));         // TCI: «start;» al primo avvio
    QVERIFY (!rp::canPowerOn (Port::network, false));    // rigctld, flrig, Icom LAN, DX Lab, HRD: radio condivisa
    QVERIFY (!rp::canPowerOn (Port::none, false));       // OmniRig
    QVERIFY (!rp::canPowerOn (Port::serial, true));      // «None»: niente CAT
    QVERIFY (rp::canPowerOff (Port::serial, false));
    QVERIFY (rp::canPowerOff (Port::usb, false));
    QVERIFY (!rp::canPowerOff (Port::tci, false));       // l'SDR puo' servire altri client: mai «stop;»
    QVERIFY (!rp::canPowerOff (Port::network, false));
    QVERIFY (!rp::canPowerOff (Port::none, false));
    QVERIFY (!rp::canPowerOff (Port::serial, true));
  }

  void powerOffOnlyWhenEverythingIsSafe ()
  {
    using D = rp::OffDecision;
    //                          voluto connesso  TX     condivisa motore
    QCOMPARE (rp::offDecision (true,  true,  false, false, true),  D::PowerOff);
    QCOMPARE (rp::offDecision (false, true,  false, false, true),  D::NotWanted);     // casella spenta (di serie)
    QCOMPARE (rp::offDecision (true,  false, false, false, true),  D::NotConnected);  // errore CAT, seconda istanza
    QCOMPARE (rp::offDecision (true,  true,  true,  false, true),  D::Transmitting);  // TX, Tune, TX abilitata
    QCOMPARE (rp::offDecision (true,  true,  false, true,  true),  D::Shared);        // server Rigctl o TCI acceso
    QCOMPARE (rp::offDecision (true,  true,  false, false, false), D::Engine);        // OmniRig, rete...
    // la TX vince su tutto il resto: mai spegnere una radio in trasmissione
    QCOMPARE (rp::offDecision (true,  true,  true,  true,  false), D::Transmitting);
  }
};

QTEST_GUILESS_MAIN (TestNbmRigPower)
#include "test_nbm_rig_power.moc"
