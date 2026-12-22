// IC8TEM-Claude (18/12, voce 508): PTT del TCI, OFF che arriva durante un ON in attesa e radio andata in TX dopo
// il nostro OFF (registro di IW2DNI 18/12 17:03:00 UTC, SunSDR/ExpertSDR: radio rimasta in TX 36 minuti).
// Prova le due decisioni pure di Transceiver/NbmTciPtt.hpp; la sequenza completa col websocket non e' simulata.
#include <QtTest>
#include "Transceiver/NbmTciPtt.hpp"
#include "Transceiver/NbmTciStart.hpp"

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

  // IC8TEM-Claude (22/12, voce 509): avviso a 10 s, stop a 20 s, ripetuto al massimo tre volte
  Q_SLOT void foreign_tx_warns_at_10_s_and_stops_at_20_s ()
  {
    using A = tp::ForeignTx::Action;
    tp::ForeignTx f;
    QCOMPARE (f.update (1000, true, false), A::None);
    QCOMPARE (f.waitMs (1000), qint64 {10000});
    QCOMPARE (f.update (10999, true, false), A::None);
    QCOMPARE (f.update (11000, true, false), A::Warn);
    QCOMPARE (f.update (11001, true, false), A::None);
    QCOMPARE (f.update (20999, true, false), A::None);
    QCOMPARE (f.update (21000, true, false), A::Stop);
    QCOMPARE (f.update (21500, true, false), A::None);
    QCOMPARE (f.update (23000, true, false), A::Stop);
    QCOMPARE (f.update (25000, true, false), A::Stop);
    QCOMPARE (f.update (27000, true, false), A::GiveUp);
    QCOMPARE (f.waitMs (27000), qint64 {-1});
    QCOMPARE (f.update (99000, true, false), A::None);
  }

  // PC in standby con la radio in TX: al risveglio prima l'avviso, lo stop dopo altri 10 s
  Q_SLOT void a_late_warning_still_leaves_time_before_the_stop ()
  {
    using A = tp::ForeignTx::Action;
    tp::ForeignTx f;
    f.update (0, true, false);
    QCOMPARE (f.update (60000, true, false), A::Warn);
    QCOMPARE (f.update (69999, true, false), A::None);
    QCOMPARE (f.update (70000, true, false), A::Stop);
  }

  Q_SLOT void a_new_episode_starts_from_zero ()
  {
    using A = tp::ForeignTx::Action;
    tp::ForeignTx f;
    f.update (0, true, false);
    QCOMPARE (f.update (9000, false, false), A::None);
    QVERIFY (!f.active ());
    f.update (9500, true, false);
    QCOMPARE (f.update (19000, true, false), A::None);
    QCOMPARE (f.update (19500, true, false), A::Warn);
  }

  // una TX di NBMODES chiude l'episodio, qualunque sia il motivo per cui e' sua
  Q_SLOT void nbmodes_tx_is_never_foreign_data ()
  {
    QTest::addColumn<bool> ("viaCat");
    QTest::addColumn<bool> ("requested");
    QTest::addColumn<bool> ("busy");
    QTest::addColumn<bool> ("modulating");
    QTest::addColumn<bool> ("tuning");
    QTest::newRow ("PTT chiesto (messaggio, Multi Answer, CW, JTTY)") << true << true << false << false << false;
    QTest::newRow ("PTT in corso") << true << false << true << false << false;
    QTest::newRow ("modulatore attivo") << true << false << false << true << false;
    QTest::newRow ("Tune") << true << false << false << false << true;
    QTest::newRow ("PTT non via CAT") << false << false << false << false << false;
  }

  Q_SLOT void nbmodes_tx_is_never_foreign ()
  {
    QFETCH (bool, viaCat);
    QFETCH (bool, requested);
    QFETCH (bool, busy);
    QFETCH (bool, modulating);
    QFETCH (bool, tuning);
    bool const own = tp::ownTx ({viaCat, requested, busy, modulating, tuning});
    QVERIFY (own);
    tp::ForeignTx f;
    f.update (0, true, false);
    f.update (10000, true, false);
    for (qint64 t = 10001; t < 200000; t += 500) QCOMPARE (f.update (t, true, own), tp::ForeignTx::Action::None);
    QVERIFY (!f.active ());
  }

  Q_SLOT void nothing_requested_is_foreign () {QVERIFY (!tp::ownTx ({}));}

  // voce 521: il testo con l'indirizzo al terzo collegamento di fila chiuso dal server, sullo stesso indirizzo
  Q_SLOT void third_closed_opening_in_a_row ()
  {
    nbm::tcistart::Openings o;
    QVERIFY (!o.closed ("localhost:40001"));
    QVERIFY (!o.closed ("localhost:40001"));
    QVERIFY (o.closed ("localhost:40001"));
    QVERIFY (o.closed ("localhost:40001"));
    QVERIFY (!o.closed ("localhost:50001"));
    QVERIFY (!o.closed ("localhost:50001"));
    o.other ();
    QVERIFY (!o.closed ("localhost:50001"));
  }
};

QTEST_GUILESS_MAIN (TestNbmTciPtt)
#include "test_nbm_tci_ptt.moc"
