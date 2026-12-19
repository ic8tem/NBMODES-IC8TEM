// IC8TEM-Claude (18/12, voce 508): PTT del TCI, OFF che arriva durante un ON in attesa e radio andata in TX dopo
// il nostro OFF (registro di IW2DNI 18/12 17:03:00 UTC, SunSDR/ExpertSDR: radio rimasta in TX 36 minuti).
// Prova le due decisioni pure di Transceiver/NbmTciPtt.hpp; la sequenza completa col websocket non e' simulata.
#include <QtTest>
#include "Transceiver/NbmTciPtt.hpp"

namespace tp = nbm::tciptt;

class TestNbmTciPtt : public QObject
{
  Q_OBJECT

  // set annidato o chiusura della radio con PTT spento mentre il PTT-on aspetta la conferma: l'OFF non si perde
  Q_SLOT void off_during_pending_on_is_kept ()
  {
    QVERIFY (tp::deferOff (false, true, true));
  }

  // un ON, un OFF senza comandi in corso, o un OFF mentre e' gia' in corso un OFF seguono la strada normale
  Q_SLOT void normal_requests_are_not_deferred ()
  {
    QVERIFY (!tp::deferOff (true, true, true));
    QVERIFY (!tp::deferOff (false, false, true));
    QVERIFY (!tp::deferOff (false, true, false));
  }

  // conferma tardiva del nostro ON (alle 17:03 dopo 260 ms) arrivata a OFF gia' confermato: si rimanda l'OFF
  Q_SLOT void late_tx_after_our_on_is_corrected ()
  {
    QVERIFY (tp::resendOff (true, false, false, 260, 0));
    QVERIFY (tp::resendOff (true, false, false, tp::kResendWindowMs, tp::kMaxResends - 1));
  }

  // non si litiga con la radio: al massimo kMaxResends volte e solo nella finestra dall'ON
  Q_SLOT void resends_are_bounded ()
  {
    QVERIFY (!tp::resendOff (true, false, false, 260, tp::kMaxResends));
    QVERIFY (!tp::resendOff (true, false, false, tp::kResendWindowMs + 1, 0));
  }

  // revisione: MOX a mano o un altro client TCI subito dopo la fine di una nostra TX FT8 (ON 15 s prima): si lascia;
  // e cosi' senza nessun ON di NBMODES
  Q_SLOT void manual_mox_and_other_clients_are_left_alone ()
  {
    QVERIFY (!tp::resendOff (true, false, false, 15000, 0));
    QVERIFY (!tp::resendOff (true, false, false, -1, 0));
  }

  // durante un comando PTT in corso (il ciclo dell'OFF ripete da se'), con TX voluto o con la radio in RX: nulla
  Q_SLOT void nothing_to_do_otherwise ()
  {
    QVERIFY (!tp::resendOff (true, false, true, 260, 0));
    QVERIFY (!tp::resendOff (true, true, false, 260, 0));
    QVERIFY (!tp::resendOff (false, false, false, 260, 0));
  }
};

QTEST_GUILESS_MAIN (TestNbmTciPtt)
#include "test_nbm_tci_ptt.moc"
