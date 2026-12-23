#include <functional>
#include <stdexcept>

#include <QtTest>
#include <QTimer>

#include "Transceiver/TransceiverBase.hpp"
#include "Transceiver/NbmRigStateLog.hpp"
#include "FrequencyAdapter.hpp"
#include "RadioModePolicy.hpp"

namespace
{
  using namespace RigFrequency;
  using State = Transceiver::TransceiverState;

  class FrequencyRig final : public TransceiverBase
  {
  public:
    explicit FrequencyRig (logger_type * logger) : TransceiverBase {logger, nullptr} {}
    // IC8TEM-Claude (12/12): letture in piu' prima del rifiuto, per i comandi rimandati (frequency_resends)
    static constexpr unsigned resend_polls = polls_to_stabilize * frequency_resends;
    static constexpr unsigned resends = frequency_resends;
    // IC8TEM-Claude (19/12, voce 538, DK5EW): letture per giro e attese col PTT ancora letto acceso dopo la fine TX
    static constexpr unsigned stabilize = polls_to_stabilize;
    static constexpr unsigned tail_waits = frequency_ptt_tail_waits;
    void transmitting (bool on) {update_PTT (on);}
    std::function<void (Frequency)> rx_operation;
    std::function<void (Frequency)> tx_operation;
    std::function<void ()> mode_refresh;
    int rx_commands = 0;
    int tx_commands = 0;
    int mode_commands = 0;
    bool readback_expected = false;
    bool mode_readable = false;
    bool readable = true;
    // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): falso come Icom LAN, DXLab e CAT nativo, che in TX non
    // rileggono la frequenza; ptt_on_commands conta i do_ptt(true) per provare l'ordine frequenza TX / PTT
    bool readback_in_tx = true;
    int ptt_on_commands = 0;
    int ptt_off_commands = 0;   // IC8TEM-Claude (19/12, voce 538, DK5EW): PTT spento ripetuto
    int resolution_code = 0;
    // 12/12 (IZ8DSX): radio che si apre gia' in split, VFO B altrove
    Frequency start_tx = 0;
    bool start_split = false;
    // v360 (seconda revisione, 12/12): ultimo valore e modo comandati, per provare i casi 7 e 9
    Frequency last_rx = 0;
    MODE last_rx_mode = UNK;
    MODE last_tx_mode = UNK;
    void observe_rx (Frequency value) {update_rx_frequency (value, Basis::Readback);}
    void observe_tx (Frequency value) {update_other_frequency (value, Basis::Readback);}
    void report_split (bool on) {update_split (on);}
    void defer_rx () {defer_frequency (Path::Rx);}
    void defer_tx () {defer_frequency (Path::Tx);}
    void expire () {fail_pending_frequencies ();}
    void poll_complete () {frequency_poll_complete ();}
    void fail () {offline (QStringLiteral ("CAT disconnected"));}
    void meters () {update_level (42); update_PTT (false); update_complete (true);}
    void report_mode (MODE mode, bool transmitting = false)
    {
      update_PTT (transmitting);
      observe_mode (mode);
      update_complete (true);
    }

  private:
    int do_start () override
    {
      observe_rx (14074000);
      observe_tx (start_tx);
      update_split (start_split);
      return resolution_code;
    }
    void do_stop () override {}
    void do_frequency (Frequency value, MODE mode, bool) override
    {
      ++rx_commands;
      last_rx = value;
      last_rx_mode = mode;
      if (rx_operation) rx_operation (value);
      else update_rx_frequency (value);
    }
    void do_tx_frequency (Frequency value, MODE mode, bool) override
    {
      ++tx_commands;
      last_tx_mode = mode;
      if (tx_operation) tx_operation (value);
      else {update_other_frequency (value); update_split (value != 0);}
    }
    void do_mode (MODE mode) override {++mode_commands; update_mode (mode);}
    void do_ptt (bool value) override {if (value) ++ptt_on_commands; else ++ptt_off_commands; update_PTT (value);}
    bool frequency_readback_expected (Path, Frequency) const override
    {return readback_expected && readable && (readback_in_tx || !state ().ptt ());}
    bool mode_readback_expected () const override {return mode_readable;}
    void refresh_mode_observation () override {if (mode_refresh) mode_refresh ();}
  };

  // IC8TEM-Claude (22/12, voce 660, IC8TEM: QO-100 e RS-44): segna in ordine quello che arriva alla radio
  class SatelliteRig final : public TransceiverBase
  {
  public:
    explicit SatelliteRig (logger_type * logger) : TransceiverBase {logger, nullptr} {}
    using TransceiverBase::satellite_residue;
    static constexpr unsigned retries = satellite_retries;
    QStringList log;
    int refusals = 0;          // quanti cambi di satellite rifiuta ancora
    bool radio_ptt = false;
    void poll ()
    {
      update_PTT (radio_ptt);
      frequency_poll_complete ();
    }

  private:
    static QString name (MODE m) {return QString::fromLatin1 (QMetaEnum::fromType<MODE> ().valueToKey (m));}
    int do_start () override
    {
      update_rx_frequency (14074000, Basis::Readback);
      update_mode (USB);
      return 0;
    }
    void do_stop () override {}
    void do_satellite (Satellite const& now, MODE back) override
    {
      log << (now.active ? "entra " + name (now.rx) + ' ' + name (now.tx) : "esce " + name (back));
      update_rx_frequency (1296000000, Basis::Readback);   // Main e Sub si scambiano da soli
      if (refusals)
        {
          --refusals;
          throw std::runtime_error {"rifiutato"};
        }
      satellite_residue ().tx = now.active ? now.tx : UNK;
    }
    void do_frequency (Frequency value, MODE mode, bool) override
    {
      log << QStringLiteral ("rx %1 %2").arg (value).arg (name (mode));
      update_rx_frequency (value);
      if (UNK != mode) update_mode (mode);
    }
    void do_tx_frequency (Frequency value, MODE mode, bool) override
    {
      log << QStringLiteral ("tx %1 %2").arg (value).arg (name (satellite_tx_mode (mode)));
      update_other_frequency (value);
      update_split (value != 0);
    }
    void do_mode (MODE mode) override
    {
      log << "modo " + name (mode);
      update_mode (mode);
    }
    void do_ptt (bool value) override
    {
      log << (value ? "PTT acceso" : "PTT spento");
      radio_ptt = value;
      update_PTT (value);
    }
  };

  State request (quint64 id, Transceiver::Frequency rx, Transceiver::Frequency tx)
  {
    State state;
    state.online (true);
    state.frequency (rx);
    state.tx_frequency (tx);
    state.frequency_request ({1, id, Path::Rx, rx});
    state.frequency_request ({1, id + 1, Path::Tx, tx});
    return state;
  }
}

class TestTransceiverFrequency : public QObject
{
  Q_OBJECT

  // RS-44: discesa in USB, salita in LSB
  static State rs44 (quint64 id)
  {
    auto state = request (id, 435612000, 145993000);
    state.split (true);
    state.satellite (true);
    state.mode (Transceiver::DIG_U);
    state.tx_mode (Transceiver::DIG_L);
    return state;
  }

  // ultimo esito della ricezione e della trasmissione
  static QVector<Outcome> outcomes (QVector<Result> const& results)
  {
    QVector<Outcome> last (2, Outcome::Pending);
    for (auto const& r : results) last[r.request.path == Path::Tx] = r.outcome;
    return last;
  }

private Q_SLOTS:
  // IC8TEM-Claude (22/12, voce 660, IC8TEM): entrata prima di frequenze e modi, uscita col modo di ricezione e senza split. I
  // VFO che la radio sposta da sola nel cambio non sono manopole girate dall'operatore
  void satellite_comes_before_frequencies_and_modes ()
  {
    Transceiver::logger_type logger;
    SatelliteRig rig {&logger};
    QSignalSpy failures {&rig, &Transceiver::failure};
    QVector<Result> results;
    connect (&rig, &Transceiver::frequency_result, &rig, [&] (Result const& r) {results.append (r);});
    rig.start (1);
    QSignalSpy observations {&rig, &Transceiver::frequency_observation};
    auto state = rs44 (10);
    rig.set (state, 2);
    QCOMPARE (rig.log, (QStringList {"entra DIG_U DIG_L", "rx 435612000 DIG_U", "tx 145993000 DIG_L"}));
    QCOMPARE (outcomes (results), (QVector<Outcome> {Outcome::Established, Outcome::Established}));
    for (auto const& o : observations)
      QVERIFY (Transceiver::Frequency {1296000000} != qvariant_cast<Evidence> (o.at (0)).value);

    rig.log.clear ();
    state = request (20, 435611990, 145993010);          // Doppler: solo le frequenze
    state.split (true);
    state.satellite (true);
    state.tx_mode (Transceiver::DIG_L);
    rig.set (state, 3);
    QCOMPARE (rig.log, (QStringList {"rx 435611990 UNK", "tx 145993010 DIG_L"}));

    rig.log.clear ();
    observations.clear ();
    State away;                                          // fuori dal satellite, split «Nessuno»
    away.online (true);
    away.frequency (14074000);
    away.mode (Transceiver::DIG_U);
    away.frequency_request ({1, 30, Path::Rx, 14074000});
    rig.set (away, 4);
    QCOMPARE (rig.log, (QStringList {"esce DIG_U", "tx 0 UNK", "rx 14074000 DIG_U"}));
    QVERIFY (!rig.state ().split ());
    QVERIFY (!rig.satellite_residue ().active);
    for (auto const& o : observations)
      QVERIFY (Transceiver::Frequency {1296000000} != qvariant_cast<Evidence> (o.at (0)).value);
    QCOMPARE (failures.size (), 0);
  }

  // Modo «Nessuno»: all'uscita torna il modo che la radio aveva prima del satellite
  void leaving_a_satellite_restores_the_mode_of_the_radio ()
  {
    Transceiver::logger_type logger;
    SatelliteRig rig {&logger};
    rig.start (1);
    rig.set (rs44 (10), 2);
    rig.log.clear ();
    State away;
    away.online (true);
    away.frequency (14074000);
    rig.set (away, 3);
    QCOMPARE (rig.log, (QStringList {"esce USB", "modo USB", "tx 0 UNK", "rx 14074000 UNK"}));
  }

  // Mai mentre la radio trasmette, anche se il PTT acceso lo legge soltanto (coda dell'IC-9700, voce 538)
  void satellite_never_changes_while_transmitting ()
  {
    Transceiver::logger_type logger;
    SatelliteRig rig {&logger};
    QVector<Result> results;
    connect (&rig, &Transceiver::frequency_result, &rig, [&] (Result const& r) {results.append (r);});
    rig.start (1);
    rig.radio_ptt = true;
    rig.poll ();
    rig.set (rs44 (10), 2);
    QVERIFY (rig.log.isEmpty ());
    QCOMPARE (outcomes (results), (QVector<Outcome> {Outcome::Deferred, Outcome::Deferred}));
    rig.poll ();
    QVERIFY (rig.log.isEmpty ());
    rig.radio_ptt = false;
    rig.poll ();
    QCOMPARE (rig.log, (QStringList {"entra DIG_U DIG_L", "modo DIG_U"}));
    results.clear ();
    auto again = rs44 (20);                               // Configuration rimanda le frequenze
    again.mode (Transceiver::UNK);
    rig.set (again, 3);
    QCOMPARE (rig.log.mid (2), (QStringList {"rx 435612000 UNK", "tx 145993000 DIG_L"}));
    QCOMPARE (outcomes (results), (QVector<Outcome> {Outcome::Established, Outcome::Established}));
  }

  // La radio rifiuta: si riprova a ogni lettura e le frequenze aspettano, poi si va avanti. Il CAT non si chiude mai
  void refused_satellite_is_retried_and_never_closes_the_radio_data ()
  {
    QTest::addColumn<int> ("refusals");
    QTest::newRow ("accetta alla terza") << 2;
    QTest::newRow ("non accetta mai") << 1000;
  }
  void refused_satellite_is_retried_and_never_closes_the_radio ()
  {
    QFETCH (int, refusals);
    Transceiver::logger_type logger;
    SatelliteRig rig {&logger};
    QSignalSpy failures {&rig, &Transceiver::failure};
    QVector<Result> results;
    connect (&rig, &Transceiver::frequency_result, &rig, [&] (Result const& r) {results.append (r);});
    rig.start (1);
    rig.refusals = refusals;
    rig.set (rs44 (10), 2);
    QCOMPARE (rig.log, QStringList {"entra DIG_U DIG_L"});
    QCOMPARE (outcomes (results), (QVector<Outcome> {Outcome::Deferred, Outcome::Deferred}));
    for (int i = 0; i < 10; ++i) rig.poll ();
    QCOMPARE (rig.log.count ("entra DIG_U DIG_L"), qMin (refusals + 1, int (SatelliteRig::retries)));
    QCOMPARE (rig.log.last (), QString {"modo DIG_U"});
    results.clear ();
    rig.log.clear ();
    rig.set (rs44 (20), 3);
    QCOMPARE (rig.log, (QStringList {"rx 435612000 DIG_U", "tx 145993000 DIG_L"}));
    QCOMPARE (outcomes (results), (QVector<Outcome> {Outcome::Established, Outcome::Established}));
    QCOMPARE (failures.size (), 0);
  }

  void without_a_satellite_nothing_is_added ()
  {
    Transceiver::logger_type logger;
    SatelliteRig rig {&logger};
    rig.start (1);
    auto state = request (10, 14074000, 14075000);
    state.split (true);
    state.mode (Transceiver::DIG_U);
    state.tx_mode (Transceiver::DIG_L);                  // senza satellite non conta
    rig.set (state, 2);
    rig.poll ();
    QCOMPARE (rig.log, (QStringList {"rx 14074000 DIG_U", "tx 14075000 DIG_U"}));
    QVERIFY (!rig.satellite_residue ().active);
    rig.stop ();
    QVERIFY (rig.log.filter ("esce").isEmpty ());
  }

  void mode_preparation_is_not_lost_when_audio_changes ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    auto state = rig.state ();
    state.mode (Transceiver::DIG_U);
    state.audio (true);
    QSignalSpy statuses {&rig, &Transceiver::mode_status};
    rig.set (state, 2);
    QCOMPARE (rig.mode_commands, 1);
    QCOMPARE (statuses.size (), 2);
    QCOMPARE (qvariant_cast<Transceiver::ModeStatus> (statuses.last ().at (0)).kind,
              Transceiver::ModeStatusKind::Applied);
  }

  void unchanged_mode_preparation_uses_existing_backend_observation ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.mode_readable = true;
    rig.report_mode (Transceiver::DIG_U);
    auto state = rig.state ();
    state.mode (Transceiver::DIG_U);
    rig.mode_refresh = [&] {rig.report_mode (Transceiver::DIG_U);};
    QSignalSpy statuses {&rig, &Transceiver::mode_status};
    rig.set (state, 2);
    QCOMPARE (rig.rx_commands, 0);
    QCOMPARE (rig.mode_commands, 0);
    QCOMPARE (statuses.size (), 2);
    auto const result = qvariant_cast<Transceiver::ModeStatus> (statuses.last ().at (0));
    QCOMPARE (result.kind, Transceiver::ModeStatusKind::Observed);
    QCOMPARE (result.mode, Transceiver::DIG_U);
  }

  void frequency_mode_preparation_requires_observation_when_readable ()
  {
    using Kind = Transceiver::ModeStatusKind;
    using Status = Transceiver::ModeStatus;
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.mode_readable = true;
    QSignalSpy statuses {&rig, &Transceiver::mode_status};
    auto state = request (10, 14074000, 0);
    state.mode (Transceiver::DIG_U);
    rig.set (state, 2);
    QCOMPARE (statuses.size (), 1);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).kind, Kind::Preparing);
    rig.report_mode (Transceiver::CW);
    QCOMPARE (statuses.size (), 1);
    rig.report_mode (Transceiver::DIG_U);
    QCOMPARE (statuses.size (), 2);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).kind, Kind::Observed);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).mode, Transceiver::DIG_U);
    QCOMPARE (statuses.last ().at (1).toUInt (), 2u);
  }

  void frequency_mode_preparation_uses_completion_without_readback ()
  {
    using Kind = Transceiver::ModeStatusKind;
    using Status = Transceiver::ModeStatus;
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    QSignalSpy statuses {&rig, &Transceiver::mode_status};
    auto state = request (10, 14074000, 0);
    state.mode (Transceiver::DIG_U);
    rig.set (state, 2);
    QCOMPARE (statuses.size (), 2);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).kind, Kind::Applied);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).mode, Transceiver::DIG_U);
  }

  void repeated_frequency_commands_do_not_extend_mode_settlement ()
  {
    using Kind = Transceiver::ModeStatusKind;
    using Status = Transceiver::ModeStatus;
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    qint64 now = 0;
    rig.mode_now_ = [&] {return now;};
    rig.start (1);
    rig.mode_readable = true;
    QSignalSpy statuses {&rig, &Transceiver::mode_status};
    auto state = request (10, 14074000, 0);
    state.mode (Transceiver::DIG_U);
    rig.set (state, 2);
    rig.report_mode (Transceiver::CW);
    auto const started = rig.mode_settling_started_;
    QVERIFY (rig.mode_timer_->isActive ());
    QCOMPARE (rig.mode_timer_->interval (), 1500);
    rig.mode_timer_->setInterval (1200);
    now = 900;
    rig.set (state, 3);
    rig.report_mode (Transceiver::CW);
    QVERIFY (rig.mode_settling_started_ == started);
    QCOMPARE (rig.mode_timer_->interval (), 1200);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).kind, Kind::Preparing);
    QVERIFY (rig.mode_timer_->isActive ());
    rig.mode_timer_->stop ();
    QVERIFY (QMetaObject::invokeMethod (rig.mode_timer_, "timeout", Qt::DirectConnection));
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).kind, Kind::Observed);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).mode, Transceiver::CW);
    QCOMPARE (statuses.last ().at (1).toUInt (), 3u);
  }

  void mode_confirmation_waits_for_slow_command_completion_data ()
  {
    QTest::addColumn<bool> ("replace_frequency");
    QTest::addColumn<bool> ("replace_mode");
    QTest::addColumn<bool> ("slow_refresh");
    QTest::newRow ("initial-frequency-command") << false << false << false;
    QTest::newRow ("replacement-frequency") << true << false << false;
    QTest::newRow ("replacement-mode") << false << true << false;
    QTest::newRow ("initial-mode-refresh") << false << false << true;
  }

  void mode_confirmation_waits_for_slow_command_completion ()
  {
    using Kind = Transceiver::ModeStatusKind;
    using Status = Transceiver::ModeStatus;
    QFETCH (bool, replace_frequency);
    QFETCH (bool, replace_mode);
    QFETCH (bool, slow_refresh);
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    qint64 now = 0;
    rig.mode_now_ = [&] {return now;};
    rig.start (1);
    rig.mode_readable = true;
    RadioModePolicy policy;
    policy.configure (Transceiver::DIG_U);
    connect (&rig, &Transceiver::mode_status, &rig,
      [&] (Status const& status, unsigned sequence) {policy.observe (status, sequence);});
    QSignalSpy statuses {&rig, &Transceiver::mode_status};
    auto state = request (10, 7074000, 0);
    state.mode (Transceiver::DIG_U);
    unsigned sequence = 2;
    if (replace_frequency || replace_mode)
      {
        rig.set (state, sequence++);
        QCOMPARE (policy.state (), RadioModePolicy::State::Preparing);
        state = request (20, replace_frequency ? 10136000 : 7074000, 0);
        state.mode (replace_mode ? Transceiver::USB : Transceiver::DIG_U);
        policy.configure (state.mode ());
      }
    int completed_operations = 0;
    auto slow_operation = [&] {
      now += 1600;
      ++completed_operations;
    };
    if (slow_refresh) rig.mode_refresh = slow_operation;
    else rig.rx_operation = [&] (Transceiver::Frequency value) {
      slow_operation ();
      rig.observe_rx (value);
    };

    rig.set (state, sequence);
    QCOMPARE (completed_operations, 1);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).kind, Kind::Preparing);
    QCOMPARE (policy.state (), RadioModePolicy::State::Preparing);
    QVERIFY (!policy.preparation_failed ());

    rig.report_mode (state.mode ());
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).kind, Kind::Observed);
    QCOMPARE (statuses.last ().at (1).toUInt (), sequence);
    QVERIFY (policy.ready ());
    QVERIFY (!policy.preparation_failed ());
  }

  void slow_repeated_mode_preparation_keeps_original_deadline ()
  {
    using Kind = Transceiver::ModeStatusKind;
    using Status = Transceiver::ModeStatus;
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    qint64 now = 0;
    rig.mode_now_ = [&] {return now;};
    rig.start (1);
    rig.mode_readable = true;
    RadioModePolicy policy;
    policy.configure (Transceiver::DIG_U);
    connect (&rig, &Transceiver::mode_status, &rig,
      [&] (Status const& status, unsigned sequence) {policy.observe (status, sequence);});
    QSignalSpy statuses {&rig, &Transceiver::mode_status};
    auto state = request (10, 7074000, 0);
    state.mode (Transceiver::DIG_U);
    rig.set (state, 2);
    QCOMPARE (policy.state (), RadioModePolicy::State::Preparing);

    bool refresh_completed = false;
    rig.mode_refresh = [&] {
      now += 1600;
      refresh_completed = true;
    };
    rig.set (state, 3);
    QVERIFY (refresh_completed);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).kind, Kind::Unavailable);
    QCOMPARE (statuses.last ().at (1).toUInt (), 3u);
    QVERIFY (policy.yielded ());
    QVERIFY (policy.preparation_failed ());
    rig.report_mode (Transceiver::DIG_U);
    QVERIFY (policy.yielded ());
  }

  void unknown_or_transmitting_mode_is_not_an_override ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    QSignalSpy statuses {&rig, &Transceiver::mode_status};
    rig.report_mode (Transceiver::UNK);
    rig.report_mode (Transceiver::CW, true);
    rig.meters ();
    QVERIFY (statuses.isEmpty ());
    rig.report_mode (Transceiver::CW);
    QCOMPARE (statuses.size (), 1);
    rig.report_mode (Transceiver::CW);
    QCOMPARE (statuses.size (), 1);
  }

  void unreadable_mode_during_preparation_reports_unavailable ()
  {
    using Kind = Transceiver::ModeStatusKind;
    using Status = Transceiver::ModeStatus;
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.mode_readable = true;
    QSignalSpy statuses {&rig, &Transceiver::mode_status};
    auto state = request (10, 14074000, 0);
    state.mode (Transceiver::DIG_U);
    rig.set (state, 2);
    rig.report_mode (Transceiver::UNK);
    QTRY_COMPARE_WITH_TIMEOUT (qvariant_cast<Status> (statuses.last ().at (0)).kind,
                              Kind::Unavailable, 10000);
    QCOMPARE (qvariant_cast<Status> (statuses.last ().at (0)).mode, Transceiver::UNK);
  }

  void quantized_readback_completes_only_within_negotiated_resolution_data ()
  {
    QTest::addColumn<int> ("code");
    QTest::addColumn<int> ("delta");
    QTest::addColumn<bool> ("tx");
    QTest::addColumn<bool> ("established");
    for (auto code : {0, -1, 1, -2, 2, -3, 3})
      {
        auto const hz = code == 0 ? 1 : std::abs (code) == 1 ? 10 : std::abs (code) == 2 ? 20 : 100;
        QList<int> const deltas = code ? QList<int> {0, hz - 1, -(hz - 1), hz, -hz, hz + 1, -(hz + 1)}
                                      : QList<int> {0, 1, -1, 2, -2};
        for (auto tx : {false, true})
          for (auto delta : deltas)
            {
              auto name = QString {"code%1-%2-delta%3"}.arg (code).arg (tx ? "TX" : "RX").arg (delta);
              QTest::newRow (qPrintable (name)) << code << delta << tx << (std::abs (delta) < hz);
            }
      }
  }

  void quantized_readback_completes_only_within_negotiated_resolution ()
  {
    QFETCH (int, code);
    QFETCH (int, delta);
    QFETCH (bool, tx);
    QFETCH (bool, established);
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.resolution_code = code;
    rig.start (1);
    rig.readback_expected = true;
    auto const target = Radio::Frequency {144200003};
    auto state = request (10, target, target);
    state.frequency_request (tx ? Path::Rx : Path::Tx, {});
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (state, 2);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Pending);
    auto const observed = static_cast<Radio::Frequency> (static_cast<Radio::FrequencyDelta> (target) + delta);
    if (tx) rig.observe_tx (observed);
    else rig.observe_rx (observed);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome,
              established ? Outcome::Established : Outcome::Pending);
    rig.readable = false;
    for (int i = 0; i < 10; ++i) rig.poll_complete ();
    rig.readable = true;
    for (int i = 0; i < 2; ++i)
      {
        rig.poll_complete ();
        QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome,
                  established ? Outcome::Established : Outcome::Pending);
      }
    for (unsigned i = 0; i <= FrequencyRig::resend_polls; ++i) rig.poll_complete ();
    auto const result = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (result.outcome, established ? Outcome::Established : Outcome::Failed);
    QCOMPARE (result.request.generation, quint64 {1});
    QCOMPARE (result.request.id, quint64 {tx ? 11u : 10u});
    QCOMPARE (result.request.path, tx ? Path::Tx : Path::Rx);
    QCOMPARE (result.request.target, target);
    if (established)
      {
        QCOMPARE (result.basis, Basis::Readback);
        QCOMPARE (result.applied, observed);
      }
  }

  void calibrated_quantized_readback_preserves_nominal_mapping_data ()
  {
    QTest::addColumn<int> ("code");
    QTest::addColumn<bool> ("tx");
    QTest::addColumn<double> ("intercept");
    for (auto code : {-1, 1, -2, 2, -3, 3})
      for (auto tx : {false, true})
        for (auto intercept : {-3., 3.})
          {
            auto name = QString {"code%1-%2-intercept%3"}.arg (code).arg (tx ? "TX" : "RX").arg (intercept);
            QTest::newRow (qPrintable (name)) << code << tx << intercept;
          }
  }

  void calibrated_quantized_readback_preserves_nominal_mapping ()
  {
    QFETCH (int, code);
    QFETCH (bool, tx);
    QFETCH (double, intercept);
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.resolution_code = code;
    rig.readback_expected = true;
    FrequencyAdapter adapter;
    adapter.new_connection ();
    std::optional<Result> completion;
    std::optional<Evidence> observation;
    connect (&rig, &Transceiver::resolution, [&] (int value) {
      adapter.resolution (FrequencyAdapter::resolution_hz (value));
    });
    connect (&rig, &Transceiver::frequency_observation, [&] (Evidence const& evidence) {
      if (auto translated = adapter.observe (evidence)) observation = *translated;
    });
    connect (&rig, &Transceiver::frequency_result, [&] (Result const& result) {
      if (auto translated = adapter.complete (result)) completion = *translated;
    });
    rig.start (1);
    FrequencyAdapter::Projection projection;
    projection.intercept = intercept;
    auto const nominal = Radio::Frequency {144200000};
    auto const path = tx ? Path::Tx : Path::Rx;
    Request intent {adapter.generation (), 10, path, nominal};
    QVERIFY (adapter.submit (intent, projection));
    auto command = adapter.take_dispatch (path);
    QVERIFY (command);
    QCOMPARE (command->target, static_cast<Radio::Frequency> (nominal + intercept));
    auto state = request (10, command->target, command->target);
    state.frequency_request (tx ? Path::Rx : Path::Tx, {});
    state.frequency_request (path, *command);
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (state, 2);
    QVERIFY (completion);
    QCOMPARE (completion->outcome, Outcome::Pending);
    QVERIFY (!observation);
    if (tx) rig.observe_tx (nominal);
    else rig.observe_rx (nominal);
    QVERIFY (observation);
    QCOMPARE (observation->value, nominal);
    QVERIFY (same_operation (observation->operation, intent));
    QCOMPARE (observation->operation.target, intent.target);
    for (int i = 0; i < 3; ++i) rig.poll_complete ();
    auto const physical = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (physical.outcome, Outcome::Established);
    QCOMPARE (physical.basis, Basis::Readback);
    QCOMPARE (physical.applied, nominal);
    QVERIFY (same_operation (physical.request, *command));
    QCOMPARE (physical.request.target, command->target);
    QCOMPARE (completion->outcome, Outcome::Established);
    QCOMPARE (completion->applied, nominal);
    QCOMPARE (completion->request.target, intent.target);
    QCOMPARE (adapter.decode (path, nominal), nominal);
    QVERIFY (!adapter.snapshot (path).pending);
    QVERIFY (!adapter.snapshot (tx ? Path::Rx : Path::Tx).established);
  }

  void quantized_paths_complete_independently ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.resolution_code = -1;
    rig.readback_expected = true;
    rig.start (1);
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    auto const state = request (10, 144200003, 144201003);
    rig.set (state, 2);
    rig.observe_rx (144200000);
    auto const rx = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (rx.request.id, quint64 {10});
    QCOMPARE (rx.request.path, Path::Rx);
    QCOMPARE (rx.outcome, Outcome::Established);
    rig.observe_tx (144201013);
    for (int i = 0; i < 2; ++i) rig.poll_complete ();
    for (auto const& arguments : results)
      {
        auto const result = qvariant_cast<Result> (arguments.at (0));
        if (result.request.path == Path::Tx) QCOMPARE (result.outcome, Outcome::Pending);
      }
    for (unsigned i = 0; i <= FrequencyRig::resend_polls; ++i) rig.poll_complete ();
    auto const tx = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (tx.request.id, quint64 {11});
    QCOMPARE (tx.request.path, Path::Tx);
    QCOMPARE (tx.request.target, state.tx_frequency ());
    QCOMPARE (tx.outcome, Outcome::Failed);
  }

  void restart_renegotiates_readback_resolution ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.resolution_code = -3;
    rig.readback_expected = true;
    rig.start (1);
    auto state = request (10, 144200003, 0);
    state.frequency_request (Path::Tx, {});
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (state, 2);
    rig.observe_rx (144199904);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Established);
    rig.resolution_code = 0;
    rig.start (3);
    rig.set (state, 4);
    rig.observe_rx (144200002);
    for (int i = 0; i < 2; ++i) rig.poll_complete ();
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Pending);
    for (unsigned i = 0; i <= FrequencyRig::resend_polls; ++i) rig.poll_complete ();
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Failed);
  }

  // IC8TEM-Claude (12/12, IC8TEM: «pure con split rig correggi la qrg se c'è rientro o perdita dei pacchetti»):
  // la frequenza TX (split Rig) non confermata dalle letture si rimanda, e se il secondo invio arriva non c'e'
  // nessun rifiuto (prima: radio chiusa con «La radio non ha accettato via CAT la frequenza di trasmissione»)
  void lost_split_command_is_resent_before_failing ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.readback_expected = true;
    rig.start (1);
    bool lose = true;
    Radio::Frequency radio_tx = 0;
    rig.tx_operation = [&] (Radio::Frequency value) { if (!lose) radio_tx = value; };   // il primo comando si perde
    auto state = request (10, 3573000, 3571500);
    state.frequency_request (Path::Rx, {});
    state.mode (Transceiver::DIG_U);
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (state, 2);
    QCOMPARE (rig.tx_commands, 1);
    rig.last_tx_mode = Transceiver::UNK;
    for (unsigned i = 0; i < 3; ++i)
      {
        rig.observe_tx (radio_tx);
        rig.poll_complete ();
      }
    QCOMPARE (rig.tx_commands, 2);   // rimandato, nessun rifiuto
    QCOMPARE (rig.last_tx_mode, Transceiver::DIG_U);   // v360 (caso 9): il rinvio porta il modo dell'operazione
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Pending);
    lose = false;
    // il secondo e' andato perso anche lui: si rimanda ancora; il terzo arriva
    for (unsigned i = 0; i < 3; ++i)
      {
        rig.observe_tx (radio_tx);
        rig.poll_complete ();
      }
    QCOMPARE (rig.tx_commands, 3);
    rig.observe_tx (radio_tx);
    QCOMPARE (radio_tx, Radio::Frequency {3571500});
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Established);
    for (int i = 0; i < 20; ++i) rig.poll_complete ();
    QCOMPARE (rig.tx_commands, 3);
  }

  // v360 (seconda revisione del 12/12, caso 2): radio letta in TX senza che la TX sia voluta (PTT-off perso col
  // rientro di RF). Niente rinvio della frequenza a una radio in TX e niente TX senza limite: alla fine Failed, cosi'
  // close_rig e shutdown rimandano do_ptt(false).
  // IC8TEM-Claude (19/12, voce 538, DK5EW): prima del Failed si ripete il PTT spento e si aspettano altre
  // polls_to_stabilize letture, al massimo frequency_ptt_tail_waits volte (l'IC-9700 legge il PTT acceso per ~1,2 s
  // dopo il PTT spento); qui la radio resta in TX: Failed dopo le attese, mai un comando di frequenza in piu'
  void unconfirmed_frequency_fails_when_rig_reads_ptt ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.readback_expected = true;
    rig.start (1);
    rig.rx_operation = [] (Radio::Frequency) {};   // la radio non cambia mai
    auto state = request (10, 7074000, 0);
    state.frequency_request (Path::Tx, {});
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (state, 2);
    auto const offs = rig.ptt_off_commands;
    auto poll = [&rig] {rig.transmitting (true); rig.poll_complete ();};   // ogni lettura dice ancora PTT acceso
    for (unsigned i = 0; i < 2; ++i) poll ();
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Pending);
    poll ();   // terza lettura: prima attesa, PTT spento ripetuto
    QCOMPARE (rig.ptt_off_commands, offs + 1);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Pending);
    for (unsigned wait = 2; wait <= FrequencyRig::tail_waits; ++wait)
      {
        for (unsigned i = 0; i < FrequencyRig::stabilize; ++i) poll ();
        QCOMPARE (rig.ptt_off_commands, offs + int (wait));
        QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Pending);
      }
    for (unsigned i = 1; i < FrequencyRig::stabilize; ++i) poll ();
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Pending);
    poll ();
    QCOMPARE (rig.rx_commands, 1);   // nessun comando di frequenza a una radio in TX
    QCOMPARE (rig.ptt_off_commands, offs + int (FrequencyRig::tail_waits));
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Failed);
  }

  // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): split Rig con un backend che in TX non rilegge la
  // frequenza (Icom LAN, DXLab, CAT nativo). Il comando TX si perde e la richiesta resta in attesa (rinvii); la TX
  // parte con la stessa richiesta: il comando di frequenza TX va rimandato prima del PTT, altrimenti tutta la TX
  // esce sul VFO split vecchio (in TX le letture non contano e il Failed non arriva mai)
  void pending_split_frequency_is_resent_before_ptt_on ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.readback_expected = true;
    rig.readback_in_tx = false;
    rig.start (1);
    bool lose = true;
    int tx_before_ptt = 0;
    rig.tx_operation = [&] (Radio::Frequency value) {
      if (!rig.ptt_on_commands) ++tx_before_ptt;
      if (!lose) rig.observe_tx (value);
    };
    auto state = request (10, 3573000, 3571500);
    state.frequency_request (Path::Rx, {});
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (state, 2);
    QCOMPARE (rig.tx_commands, 1);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Pending);
    lose = false;
    state.ptt (true);
    rig.set (state, 3);
    QCOMPARE (rig.tx_commands, 2);      // rimandato al PTT-on
    QCOMPARE (tx_before_ptt, 2);        // e prima del do_ptt(true)
    QCOMPARE (rig.ptt_on_commands, 1);
    auto const last = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (last.request.path, Path::Tx);
    QCOMPARE (last.outcome, Outcome::Established);
  }

  // v360 (caso 1): split Rig, la frequenza TX dello split non arriva (comando perso al cambio banda) e la TX parte:
  // PTT voluto ma non riletto (rigctl). Alla terza lettura Failed, quindi la radio si chiude e il PTT si spegne invece
  // di trasmettere tutto il periodo sul VFO split vecchio
  void unconfirmed_split_frequency_fails_while_transmitting ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.readback_expected = true;
    rig.start (1);
    rig.tx_operation = [] (Radio::Frequency) {};   // il VFO TX resta sulla banda vecchia
    auto state = request (10, 3573000, 3571500);
    state.frequency_request (Path::Rx, {});
    state.ptt (true);
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (state, 2);
    QCOMPARE (rig.tx_commands, 1);
    rig.transmitting (false);   // rigctl: il PTT riletto resta spento anche in TX, conta il PTT voluto
    for (unsigned i = 0; i < 2; ++i) rig.poll_complete ();
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Pending);
    rig.poll_complete ();
    QCOMPARE (rig.tx_commands, 1);
    auto const last = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (last.request.path, Path::Tx);
    QCOMPARE (last.outcome, Outcome::Failed);
  }

  // v360 (caso 4): la richiesta TX che il Fake It mette sullo slot RX durante la TX non si rimanda in ricezione
  void resend_skips_request_of_another_path ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.readback_expected = true;
    rig.start (1);
    rig.rx_operation = [] (Radio::Frequency) {};
    State state;
    state.online (true);
    state.frequency (3571500);
    state.frequency_request (Path::Rx, {1, 10, Path::Tx, 3571500});
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (state, 2);
    QCOMPARE (rig.rx_commands, 1);
    for (unsigned i = 0; i < 3 * (FrequencyRig::resends + 1); ++i) rig.poll_complete ();
    QCOMPARE (rig.rx_commands, 1);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Failed);
  }

  // v360 (caso 7): una richiesta superata da un set senza richiesta su un'altra frequenza non si rimanda
  void superseded_request_is_not_resent ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.readback_expected = true;
    rig.start (1);
    rig.rx_operation = [] (Radio::Frequency) {};
    auto state = request (10, 7074000, 0);
    state.frequency_request (Path::Tx, {});
    rig.set (state, 2);
    QCOMPARE (rig.last_rx, Radio::Frequency {7074000});
    State later;
    later.online (true);
    later.frequency (7076000);
    rig.set (later, 3);
    auto const commands = rig.rx_commands;
    for (unsigned i = 0; i < 3 * (FrequencyRig::resends + 1); ++i) rig.poll_complete ();
    QCOMPARE (rig.rx_commands, commands);
    QVERIFY (rig.last_rx != Radio::Frequency {7074000});
  }

  // v360 (caso 9): in ricezione il rinvio porta anche il modo dell'operazione
  void resend_in_receive_keeps_mode ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.readback_expected = true;
    rig.start (1);
    rig.rx_operation = [] (Radio::Frequency) {};
    auto state = request (10, 7074000, 0);
    state.frequency_request (Path::Tx, {});
    state.mode (Transceiver::DIG_U);
    rig.set (state, 2);
    rig.last_rx_mode = Transceiver::UNK;
    for (unsigned i = 0; i < 3; ++i) rig.poll_complete ();
    QCOMPARE (rig.rx_commands, 2);
    QCOMPARE (rig.last_rx, Radio::Frequency {7074000});
    QCOMPARE (rig.last_rx_mode, Transceiver::DIG_U);
  }

  void both_paths_have_independent_results ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (request (10, 14074100, 14075200), 2);
    QCOMPARE (rig.rx_commands, 1);
    QCOMPARE (rig.tx_commands, 1);
    QCOMPARE (results.size (), 4);
    auto rx = qvariant_cast<Result> (results.at (1).at (0));
    auto tx = qvariant_cast<Result> (results.at (3).at (0));
    QCOMPARE (rx.request.path, Path::Rx);
    QCOMPARE (tx.request.path, Path::Tx);
    QCOMPARE (rx.outcome, Outcome::Established);
    QCOMPARE (tx.outcome, Outcome::Established);
    QCOMPARE (rx.basis, Basis::BackendOperation);
    QCOMPARE (tx.applied, Radio::Frequency {14075200});
  }

  void retained_reports_and_duplicate_commands_do_not_make_evidence ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    auto state = request (10, 14074100, 14075200);
    rig.set (state, 2);
    QSignalSpy observations {&rig, &Transceiver::frequency_observation};
    rig.meters ();
    rig.set (state, 3);
    QCOMPARE (observations.size (), 0);
    QCOMPARE (rig.rx_commands, 1);
    QCOMPARE (rig.tx_commands, 1);
  }

  void partial_application_and_transmit_deferral ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.tx_operation = [&] (Radio::Frequency) {rig.defer_tx ();};
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    auto state = request (10, 14074100, 14075200);
    rig.set (state, 2);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Deferred);
    QCOMPARE (rig.state ().frequency (), Radio::Frequency {14074100});
    QCOMPARE (rig.state ().tx_frequency (), Radio::Frequency {0});
    rig.tx_operation = {};
    rig.set (state, 3);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Established);
    QCOMPARE (rig.state ().tx_frequency (), Radio::Frequency {14075200});
    QCOMPARE (rig.rx_commands, 1);
  }

  void pending_readback_and_terminal_failure_are_distinct ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.rx_operation = [] (Radio::Frequency) {};
    rig.tx_operation = [] (Radio::Frequency) {};
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (request (10, 14074100, 14075200), 2);
    rig.observe_rx (14074100);
    auto const established = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (established.outcome, Outcome::Established);
    QCOMPARE (established.basis, Basis::Readback);
    rig.expire ();
    auto const failed = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (failed.request.path, Path::Tx);
    QCOMPARE (failed.outcome, Outcome::Failed);
  }

  void tx_can_establish_while_rx_is_deferred ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.rx_operation = [&] (Radio::Frequency) {rig.defer_rx ();};
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (request (10, 14074100, 14075200), 2);
    QCOMPARE (qvariant_cast<Result> (results.at (1).at (0)).outcome, Outcome::Deferred);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Established);
    QCOMPARE (rig.state ().frequency (), Radio::Frequency {14074000});
    QCOMPARE (rig.state ().tx_frequency (), Radio::Frequency {14075200});
  }

  void failed_tx_does_not_revoke_established_rx ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.tx_operation = [] (Radio::Frequency) {throw std::runtime_error {"TX unavailable"};};
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (request (10, 14074100, 14075200), 2);
    QCOMPARE (qvariant_cast<Result> (results.at (1).at (0)).outcome, Outcome::Established);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).outcome, Outcome::Failed);
    QCOMPARE (qvariant_cast<Result> (results.last ().at (0)).request.path, Path::Tx);
  }

  void unchanged_frequency_still_applies_a_mode_change ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    auto state = request (10, 14074100, 14075200);
    state.mode (Transceiver::USB);
    rig.set (state, 2);
    state.mode (Transceiver::LSB);
    rig.set (state, 3);
    QCOMPARE (rig.state ().mode (), Transceiver::LSB);
    QCOMPARE (rig.mode_commands, 2);
  }

  void nested_requests_keep_their_immutable_identity ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    auto first = request (10, 14074100, 0);
    auto second = request (20, 14074200, 0);
    bool nested = false;
    rig.rx_operation = [&] (Radio::Frequency value)
      {
        if (!nested)
          {
            nested = true;
            rig.set (second, 99);
            rig.observe_rx (value);
          }
        else rig.defer_rx ();
      };
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (first, 2);
    bool first_established = false;
    bool second_deferred = false;
    for (auto const& arguments : results)
      {
        auto const result = qvariant_cast<Result> (arguments.at (0));
        first_established |= result.request.id == 10 && result.outcome == Outcome::Established;
        second_deferred |= result.request.id == 20 && result.outcome == Outcome::Deferred;
      }
    QVERIFY (first_established);
    QVERIFY (second_deferred);
  }

  void logical_tx_provenance_survives_physical_rx_and_restore ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    auto rx = request (10, 14074100, 0);
    rig.set (rx, 2);
    auto tx = rx;
    tx.frequency (14075200);
    tx.frequency_request (Path::Rx, {1, 20, Path::Tx, 14075200});
    QSignalSpy observations {&rig, &Transceiver::frequency_observation};
    rig.set (tx, 3);
    auto evidence = qvariant_cast<Evidence> (observations.last ().at (0));
    QCOMPARE (evidence.path, Path::Tx);
    QCOMPARE (evidence.operation.id, quint64 {20});
    rig.set (rx, 4);
    QCOMPARE (rig.state ().frequency (), Radio::Frequency {14074100});
    QCOMPARE (rig.rx_commands, 3);
  }

  void readable_path_waits_for_actual_application_after_command_acceptance ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.readback_expected = true;
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    QSignalSpy evidence {&rig, &Transceiver::frequency_observation};
    auto state = request (10, 14074100, 0);
    rig.set (state, 2);
    QCOMPARE (qvariant_cast<Result> (results.at (1).at (0)).outcome, Outcome::Pending);
    QCOMPARE (evidence.size (), 0);
    rig.set (state, 3);
    QCOMPARE (rig.rx_commands, 1);
    rig.observe_rx (14074000);
    rig.poll_complete ();
    auto const old = qvariant_cast<Evidence> (evidence.last ().at (0));
    QCOMPARE (old.operation.id, quint64 {10});
    QCOMPARE (old.value, Radio::Frequency {14074000});
    for (auto const& arguments : results)
      {
        auto const result = qvariant_cast<Result> (arguments.at (0));
        if (result.request.path == Path::Rx) QVERIFY (result.outcome != Outcome::Established);
      }
    rig.observe_rx (14074100);
    auto const established = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (established.request.id, quint64 {10});
    QCOMPARE (established.outcome, Outcome::Established);
    QCOMPARE (established.basis, Basis::Readback);
  }

  void readable_path_mismatch_expires_after_three_eligible_polls ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.readback_expected = true;
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (request (10, 14074100, 0), 2);
    rig.readable = false;
    for (int i = 0; i < 10; ++i) rig.poll_complete ();
    for (int i = 0; i < 2; ++i)
      {
        rig.readable = true;
        rig.observe_rx (14074000);
        rig.poll_complete ();
        for (auto const& arguments : results)
          QVERIFY (qvariant_cast<Result> (arguments.at (0)).outcome != Outcome::Failed);
      }
    // IC8TEM-Claude (12/12): alla terza lettura il comando RX si rimanda (frequency_resends) invece di fallire;
    // il rifiuto arriva dopo gli altri tentativi, sempre con letture che non tornano
    rig.observe_rx (14074000);
    rig.poll_complete ();
    for (auto const& arguments : results)
      QVERIFY (qvariant_cast<Result> (arguments.at (0)).outcome != Outcome::Failed
               || qvariant_cast<Result> (arguments.at (0)).request.path != Path::Rx);
    for (unsigned i = 0; i < FrequencyRig::resend_polls; ++i)
      {
        rig.observe_rx (14074000);
        rig.poll_complete ();
      }
    bool rx_failed = false;
    for (auto const& arguments : results)
      {
        auto const result = qvariant_cast<Result> (arguments.at (0));
        if (result.request.path == Path::Rx && result.outcome == Outcome::Failed)
          {
            QCOMPARE (result.request.id, quint64 {10});
            rx_failed = true;
          }
      }
    QVERIFY (rx_failed);
  }

  void optimistic_current_value_does_not_establish_a_new_request ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    rig.readback_expected = true;
    rig.set (request (10, 14074100, 0), 2);
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (request (20, 14074100, 0), 3);
    QCOMPARE (rig.rx_commands, 2);
    for (auto const& arguments : results)
      {
        auto const result = qvariant_cast<Result> (arguments.at (0));
        if (result.request.path == Path::Rx) QCOMPARE (result.outcome, Outcome::Pending);
      }
  }

  void physical_rx_restore_defers_its_pending_logical_tx ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    auto rx = request (10, 14074100, 0);
    rig.set (rx, 2);
    rig.readback_expected = true;
    auto tx = rx;
    tx.frequency (14075200);
    tx.frequency_request (Path::Rx, {1, 20, Path::Tx, 14075200});
    rig.set (tx, 3);
    QSignalSpy results {&rig, &Transceiver::frequency_result};
    rig.set (rx, 4);
    QVERIFY (!results.isEmpty ());
    auto const deferred = qvariant_cast<Result> (results.first ().at (0));
    QCOMPARE (deferred.request.id, quint64 {20});
    QCOMPARE (deferred.request.path, Path::Tx);
    QCOMPARE (deferred.outcome, Outcome::Deferred);
    rig.observe_rx (14074100);
    auto const restored = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (restored.request.id, quint64 {10});
    QCOMPARE (restored.request.path, Path::Rx);
    QCOMPARE (restored.outcome, Outcome::Established);
  }

  void repeated_nested_failure_is_reported_once_per_connection ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    QSignalSpy failures {&rig, &Transceiver::failure};
    rig.fail ();
    rig.fail ();
    QCOMPARE (failures.size (), 1);
    rig.start (2);
    rig.fail ();
    QCOMPARE (failures.size (), 2);
  }

  // IZ8DSX (12/12, IC-9700, Split operation «None»): la radio si apre in split col VFO B su un'altra frequenza;
  // al PTT senza frequenza TX lo split si spegne prima di trasmettere
  void transmit_without_split_turns_off_a_split_left_on ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start_tx = 14077000;
    rig.start_split = true;
    rig.start (1);
    QVERIFY (rig.state ().split ());
    State state;
    state.online (true);
    state.frequency (14074000);
    state.ptt (true);
    int tx_before_ptt = -1;
    rig.tx_operation = [&] (Radio::Frequency value) {
      tx_before_ptt = rig.ptt_on_commands;
      rig.observe_tx (value);
      rig.report_split (value != 0);
    };
    rig.set (state, 2);
    QCOMPARE (rig.tx_commands, 1);
    QCOMPARE (tx_before_ptt, 0);   // split spento prima del PTT
    QVERIFY (!rig.state ().split ());
    QCOMPARE (rig.ptt_on_commands, 1);
  }

  // revisione della sessione generale: PTT con una richiesta RX ancora in attesa (subito dopo un QSY)
  void transmit_without_split_turns_off_split_with_rx_request_pending ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start_tx = 14077000;
    rig.start_split = true;
    rig.start (1);
    rig.rx_operation = [] (Radio::Frequency) {};   // la radio non ha ancora riletto la RX
    int tx_before_ptt = -1;
    rig.tx_operation = [&] (Radio::Frequency value) {
      tx_before_ptt = rig.ptt_on_commands;
      rig.observe_tx (value);
      rig.report_split (value != 0);
    };
    State state;
    state.online (true);
    state.frequency (14074100);
    state.frequency_request ({1, 10, Path::Rx, 14074100});
    state.ptt (true);
    rig.set (state, 2);
    QCOMPARE (rig.tx_commands, 1);
    QCOMPARE (tx_before_ptt, 0);
    QVERIFY (!rig.state ().split ());
    QCOMPARE (rig.ptt_on_commands, 1);
  }

  void transmit_without_split_leaves_a_simplex_rig_alone ()
  {
    Transceiver::logger_type logger;
    FrequencyRig rig {&logger};
    rig.start (1);
    State state;
    state.online (true);
    state.frequency (14074000);
    state.ptt (true);
    rig.set (state, 2);
    QCOMPARE (rig.tx_commands, 0);
    QCOMPARE (rig.ptt_on_commands, 1);
  }

  // IC8TEM-Claude (22/12, voce 522, dal registro di IW2DNI del 19/12): la riga dello stato della radio nel registro
  // verboso, a ogni cambio vero e non a ogni lettura degli strumenti
  void state_line_only_when_something_changes ()
  {
    nbm::RigStateLog log;
    State s;
    s.online (true);
    s.frequency (14074000);
    s.mode (Transceiver::DIG_U);
    QVERIFY (log.worthALine (s, 1, false));    // la prima sempre
    QVERIFY (!log.worthALine (s, 1, false));   // uguale
    s.level (-73);
    QVERIFY (!log.worthALine (s, 1, false));   // S-meter
    QVERIFY (log.worthALine (s, 2, false));    // un comando ha risposto
    std::function<void ()> const changes[] {
      [&s] {s.frequency (14074100);}, [&s] {s.tx_frequency (14075000);}, [&s] {s.split (true);},
      [&s] {s.mode (Transceiver::USB);}, [&s] {s.tune (true);}, [&s] {s.tune (false);}, [&s] {s.ptt (true);},
      [&s] {s.ptt (false);}, [&s] {s.online (false);}, [&s] {s.online (true);}};
    int n = 0;
    for (auto const& change : changes)
      {
        change ();
        QVERIFY2 (log.worthALine (s, 2, true), qPrintable (QString::number (n)));
        QVERIFY2 (!log.worthALine (s, 2, true), qPrintable (QString::number (n)));
        ++n;
      }
  }

  void meters_go_in_one_line_when_the_transmission_ends ()
  {
    nbm::RigStateLog log;
    State s;
    s.online (true);
    // radio che non da' misure: niente riga a fine TX
    s.ptt (true);
    QVERIFY (log.worthALine (s, 1, true));
    s.ptt (false);
    QVERIFY (log.worthALine (s, 1, false));
    QCOMPARE (log.finishedTx (), QString {});

    s.ptt (true);
    QVERIFY (log.worthALine (s, 1, true));
    QCOMPARE (log.finishedTx (), QString {});
    // potenza (mW), ROS (centesimi), ALC (millesimi): dalle letture vere, con la portante che sale e scende
    unsigned const readings[][3] {{40000, 110, 200}, {98000, 130, 400}, {96000, 120, 300}, {0, 0, 0}};
    for (auto const& r : readings)
      {
        s.power (r[0]);
        s.swr (r[1]);
        s.alc (r[2]);
        QCOMPARE (log.worthALine (s, 1, true), !r[0]);   // potenza caduta a zero: riga con l'ora
        QCOMPARE (log.finishedTx (), QString {});
      }
    s.ptt (false);
    QVERIFY (log.worthALine (s, 1, false));
    QCOMPARE (log.finishedTx (), QStringLiteral ("TX finita: potenza media 78.0 W, massima 98.0 W; ROS medio 1.20, massimo 1.30; "
                                                 "ALC medio 30%, massimo 40%; 5 letture"));
    QCOMPARE (log.finishedTx (), QString {});   // una volta sola

    // PTT letto acceso dopo la fine (IC-9700) o premuto a mano: niente misure, non e' una TX a 0 W
    s.ptt (true);
    QVERIFY (log.worthALine (s, 1, false));
    s.ptt (false);
    QVERIFY (log.worthALine (s, 1, false));
    QCOMPARE (log.finishedTx (), QString {});

    // TX fermata prima della prima lettura: c'e' solo l'eco del PTT, della potenza non si sa niente
    s.ptt (true);
    QVERIFY (log.worthALine (s, 1, true));
    s.ptt (false);
    QVERIFY (log.worthALine (s, 1, false));
    QCOMPARE (log.finishedTx (), QString {});

    // la TX dopo riparte da zero; la radio le misure le da', quindi una TX chiesta e uscita a 0 W si vede
    s.ptt (true);
    QVERIFY (log.worthALine (s, 1, true));
    QVERIFY (!log.worthALine (s, 1, true));
    s.ptt (false);
    QVERIFY (log.worthALine (s, 1, false));
    QCOMPARE (log.finishedTx (), QStringLiteral ("TX finita: potenza media 0.0 W, massima 0.0 W; 2 letture"));
  }

  // il CAT cade in TX (rientro di RF): lo stato col PTT spento non arriva mai, le misure prima del guasto si scrivono li'
  void meters_are_kept_when_the_radio_drops ()
  {
    nbm::RigStateLog log;
    State s;
    s.online (true);
    s.ptt (true);
    s.power (50000);
    s.swr (290);
    log.worthALine (s, 1, true);
    QCOMPARE (log.closed (), QStringLiteral ("TX finita: potenza media 50.0 W, massima 50.0 W; ROS medio 2.90, massimo 2.90; 1 letture"));
    QCOMPARE (log.closed (), QString {});
    // radio riaperta, o un'altra che non da' misure: si riparte da capo
    State other;
    other.online (true);
    QVERIFY (log.worthALine (other, 1, false));
    QCOMPARE (log.finishedTx (), QString {});
    other.ptt (true);
    log.worthALine (other, 1, true);
    other.ptt (false);
    log.worthALine (other, 1, false);
    QCOMPARE (log.finishedTx (), QString {});
  }
};

QTEST_GUILESS_MAIN (TestTransceiverFrequency)
#include "test_transceiver_frequency.moc"
