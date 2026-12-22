#include <algorithm>
#include <functional>
#include <memory>

#include <QtTest>

#include "Transceiver/EmulateSplitTransceiver.hpp"
#include "Transceiver/TransceiverBase.hpp"
#include "Transceiver/PollingTransceiver.hpp"
#include "OperatingFrequency.hpp"

class ReadbackTransceiver final : public TransceiverBase
{
public:
  explicit ReadbackTransceiver (logger_type * logger) : TransceiverBase {logger, nullptr} {}
  bool delayed = false;
  Frequency commanded = 0;
  int commands = 0;
  int starts = 0;
  void readback (Frequency value) { update_rx_frequency (value, RigFrequency::Basis::Readback); }
  void polled (Frequency value) { readback (value); update_complete (true); }   // v360: lettura e update, come un poll

private:
  int do_start () override { ++starts; readback (14074000); return 0; }
  void do_stop () override {}
  void do_frequency (Frequency value, MODE, bool) override
  {
    commanded = value;
    ++commands;
    if (!delayed) readback (value);
  }
  void do_tx_frequency (Frequency, MODE, bool) override {}
  void do_mode (MODE mode) override { update_mode (mode); }
  void do_ptt (bool value) override { update_PTT (value); }
  bool frequency_readback_expected (RigFrequency::Path, Frequency) const override { return true; }
};

// v360 (terza revisione, difetto 3): radio interrogata come Hamlib. do_poll legge prima la frequenza e poi il PTT,
// PollingTransceiver trattiene gli update dopo un set; do_ptt e do_frequency scrivono il valore in anticipo, anche se
// il comando si perde (rientro di RF)
class PolledRig final : public PollingTransceiver
{
public:
  explicit PolledRig (logger_type * logger) : PollingTransceiver {logger, 60, nullptr} {}
  Frequency radio_frequency = 14074000;
  bool radio_ptt = false;
  bool lose_frequency = false;
  bool lose_ptt = false;
  // IC8TEM-Claude (19/12, voce 538, DK5EW): IC-9700 su Hamlib. Dopo il PTT spento la radio legge ancora il PTT
  // acceso per ptt_release_polls letture (~1,2 s nel registro); con frequency_ignored_in_tx il comando di frequenza
  // mandato mentre la radio trasmette ancora non si esegue. commands_in_tx conta i comandi di frequenza a radio in TX
  int ptt_release_polls = 0;
  bool frequency_ignored_in_tx = false;
  int commands_in_tx = 0;
  int commands = 0;
  Frequency commanded = 0;
  void poll () { QMetaObject::invokeMethod (this, "handle_timeout", Qt::DirectConnection); }

private:
  int releasing_ = 0;   // voce 538: letture che mancano perche' la radio lasci davvero la TX
  int do_start () override { update_rx_frequency (radio_frequency, RigFrequency::Basis::Readback); return 0; }
  void do_stop () override {}
  void do_poll () override
  {
    update_rx_frequency (radio_frequency, RigFrequency::Basis::Readback);
    update_PTT (radio_ptt);
    if (releasing_ && !--releasing_) radio_ptt = false;   // voce 538
  }
  void do_frequency (Frequency value, MODE, bool) override
  {
    ++commands;
    commanded = value;
    if (radio_ptt) ++commands_in_tx;
    if (!lose_frequency && !(frequency_ignored_in_tx && radio_ptt)) radio_frequency = value;
    update_rx_frequency (value);
  }
  void do_tx_frequency (Frequency, MODE, bool) override {}
  void do_mode (MODE mode) override { update_mode (mode); }
  void do_ptt (bool value) override
  {
    if (!lose_ptt)
      {
        // voce 538: col PTT spento la radio lascia la TX solo dopo ptt_release_polls letture
        if (!value && radio_ptt && ptt_release_polls) { if (!releasing_) releasing_ = ptt_release_polls; }
        else { radio_ptt = value; releasing_ = 0; }
      }
    update_PTT (value);
  }
  bool frequency_readback_expected (RigFrequency::Path, Frequency) const override { return true; }
};

// IC8TEM-Claude (22/12, voce 660, IC8TEM: RS-44): radio interrogata che rilegge anche il modo. lose = comandi CAT persi
class TwoModeRig final : public PollingTransceiver
{
public:
  explicit TwoModeRig (logger_type * logger) : PollingTransceiver {logger, 60, nullptr} {}
  Frequency radio_frequency = 435000000;
  MODE radio_mode = USB;
  bool radio_ptt = false;
  bool lose = false;
  Frequency sent_frequency = 0;       // com'era la radio all'ultimo PTT acceso
  MODE sent_mode = UNK;
  int mode_commands = 0;
  void poll (int n = 6)
  {
    while (n--)
      {
        QMetaObject::invokeMethod (this, "handle_timeout", Qt::DirectConnection);
        QCoreApplication::processEvents ();
      }
  }

private:
  int do_start () override
  {
    update_rx_frequency (radio_frequency, RigFrequency::Basis::Readback);
    update_mode (radio_mode);
    return 0;
  }
  void do_stop () override {}
  void do_poll () override
  {
    update_rx_frequency (radio_frequency, RigFrequency::Basis::Readback);
    observe_mode (radio_mode);
    update_PTT (radio_ptt);
  }
  void do_frequency (Frequency value, MODE mode, bool) override
  {
    if (!lose) radio_frequency = value;
    update_rx_frequency (value);
    if (UNK != mode) do_mode (mode);
  }
  void do_tx_frequency (Frequency, MODE, bool) override {}
  void do_mode (MODE mode) override
  {
    ++mode_commands;
    if (!lose) radio_mode = mode;
    update_mode (mode);
  }
  void do_ptt (bool on) override
  {
    radio_ptt = on;
    if (on)
      {
        sent_frequency = radio_frequency;
        sent_mode = radio_mode;
      }
    update_PTT (on);
  }
  bool frequency_readback_expected (RigFrequency::Path, Frequency) const override { return true; }
};

class FakeTransceiver final
  : public Transceiver
{
  Q_OBJECT

public:
  FakeTransceiver ()
    : Transceiver {nullptr, nullptr}
  {
  }

  void set (TransceiverState const& state, unsigned sequence_number) noexcept override
  {
    last_state = state;
    last_sequence_number = sequence_number;
    ++sets;
    if (during_set) during_set ();   // v360: ciclo di eventi annidato come in TCITransceiver
  }

  void start (unsigned sequence_number) noexcept override
  {
    last_sequence_number = sequence_number;
  }

  void stop () noexcept override {}

  void send_update (TransceiverState const& state, unsigned sequence_number)
  {
    Q_EMIT update (state, sequence_number);
  }

  void send_receive_audio (ReceiveAudio audio) { Q_EMIT receiveAudio (audio); }
  void send_failure (QString const& reason) { Q_EMIT failure (reason); }
  void send_resolution (int code) { Q_EMIT resolution (code); }
  void send_result (RigFrequency::Result const& result) { Q_EMIT frequency_result (result); }
  void send_observation (RigFrequency::Evidence const& evidence)
  { Q_EMIT frequency_observation (evidence); }
  void send_mode (ModeStatus const& status, unsigned sequence)
  { Q_EMIT mode_status (status, sequence); }

  TransceiverState last_state;
  unsigned last_sequence_number {0};
  int sets {0};
  std::function<void ()> during_set;
};

// v360: conta le chiamate in coda (QMetaCallEvent) consegnate a un oggetto
class MetaCallCounter final : public QObject
{
public:
  int calls {0};
  bool eventFilter (QObject *, QEvent * e) override
  {
    if (e->type () == QEvent::MetaCall) ++calls;
    return false;
  }
};

class TestEmulateSplitTransceiver : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void forwards_mode_status_without_changing_its_sequence ()
  {
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    QSignalSpy statuses {&transceiver, &Transceiver::mode_status};
    fake->send_mode ({Transceiver::CW, Transceiver::ModeStatusKind::Observed}, 17);
    QCOMPARE (statuses.size (), 1);
    auto const status = qvariant_cast<Transceiver::ModeStatus> (statuses.first ().at (0));
    QCOMPARE (status.mode, Transceiver::CW);
    QCOMPARE (status.kind, Transceiver::ModeStatusKind::Observed);
    QCOMPARE (statuses.first ().at (1).toUInt (), 17u);
  }

  Q_SLOT void legacyRxRestorationRequiresEvidence_data ()
  {
    QTest::addColumn<int> ("resolution");
    QTest::addColumn<int> ("delta");
    QTest::newRow ("exact") << 0 << 0;
    QTest::newRow ("rounded-up") << 1 << 9;
    QTest::newRow ("rounded-down") << -1 << -9;
  }

  Q_SLOT void legacyRxRestorationRequiresEvidence ()
  {
    using namespace RigFrequency;
    QFETCH (int, resolution);
    QFETCH (int, delta);
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    QVector<Evidence> observations;
    connect (&transceiver, &Transceiver::frequency_observation, this,
             [&] (Evidence const& report) { observations.append (report); });
    fake->send_resolution (resolution);
    Transceiver::TransceiverState state;
    state.online (true);
    state.frequency (14076000);
    state.tx_frequency (14074500);
    state.split (true);
    Request const tx {1, 2, Path::Tx, state.tx_frequency ()};
    state.frequency_request (tx);
    state.ptt (true);
    transceiver.set (state, 1);
    fake->send_result ({tx, Outcome::Established, Basis::Readback, tx.target});
    auto const restored = Radio::Frequency (Radio::FrequencyDelta (state.frequency ()) + delta);
    fake->send_observation ({1, 1, Path::Rx, restored, Basis::Readback, {}});
    QCOMPARE (observations.last ().path, Path::Tx);

    state.frequency_request (Path::Tx, {});
    state.ptt (false);
    transceiver.set (state, 2);
    QVERIFY (!fake->last_state.frequency_request (Path::Rx));
    fake->send_observation ({1, 2, Path::Rx, restored, Basis::Retained, {}});
    QCOMPARE (observations.last ().path, Path::Tx);
    fake->send_observation ({1, 3, Path::Rx, tx.target, Basis::Readback, {}});
    QCOMPARE (observations.last ().path, Path::Tx);
    // Operation-associated evidence retains the backend's logical path.
    fake->send_observation ({1, 4, Path::Tx, tx.target, Basis::Readback, tx});
    QCOMPARE (observations.last ().path, Path::Tx);
    fake->send_observation ({1, 5, Path::Rx, restored, Basis::Readback, {}});
    QCOMPARE (observations.last ().path, Path::Rx);
    fake->send_result ({tx, Outcome::Established, Basis::Readback, tx.target});
    fake->send_observation ({1, 6, Path::Tx, tx.target, Basis::Readback, tx});
    QCOMPARE (observations.last ().path, Path::Tx);
    fake->send_observation ({1, 7, Path::Rx, state.frequency () + 1000, Basis::Readback, {}});
    QCOMPARE (observations.last ().path, Path::Rx);
  }

  Q_SLOT void manualQsyAcrossTransmitCycle_data ()
  {
    QTest::addColumn<bool> ("delayed");
    QTest::addColumn<bool> ("sameFrequency");
    QTest::newRow ("synchronous-readback") << false << false;
    QTest::newRow ("delayed-readback") << true << false;
    QTest::newRow ("same-frequency-synchronous") << false << true;
    QTest::newRow ("same-frequency-delayed") << true << true;
  }

  Q_SLOT void manualQsyAcrossTransmitCycle ()
  {
    using namespace RigFrequency;
    QFETCH (bool, delayed);
    QFETCH (bool, sameFrequency);
    auto const txFrequency = Radio::Frequency {sameFrequency ? 14076000u : 14074500u};
    Transceiver::logger_type logger;
    auto * rig = new ReadbackTransceiver {&logger};
    rig->delayed = delayed;
    EmulateSplitTransceiver transceiver {&logger, std::unique_ptr<Transceiver> {rig}};
    OperatingFrequency frequency;
    frequency.setConnectionGeneration (1);
    OperatingFrequency::Context context {true, true, true, false, false, false, true};
    QVector<Evidence> observations;
    connect (&transceiver, &Transceiver::frequency_result, this,
             [&] (Result const& result) { frequency.handleResult (result); });
    connect (&transceiver, &Transceiver::frequency_observation, this,
             [&] (Evidence const& report) {
               observations.append (report);
               frequency.observe (report, context);
             });
    transceiver.start (1);
    Transceiver::TransceiverState state;
    state.online (true);
    state.split (true);
    unsigned sequence = 1;
    int requests = 0;
    auto dispatch = [&] (Request const& request) {
      ++requests;
      if (request.path == Path::Rx) state.frequency (request.target);
      else state.tx_frequency (request.target);
      state.frequency_request (request);
      transceiver.set (state, ++sequence);
      state.frequency_request (request.path, {});
      return true;
    };
    QVERIFY (frequency.requestNominal (14075000, dispatch));
    if (delayed) rig->readback (rig->commanded);
    QVERIFY (!frequency.snapshot ().pendingRx);

    rig->readback (14076000);
    QCOMPARE (frequency.rx (), Radio::Frequency {14076000});
    state.frequency (frequency.correctedRx ());
    QVERIFY (frequency.requestTx (txFrequency, dispatch));
    auto const requestsBefore = requests;
    QVERIFY (frequency.applyCorrection (Path::Rx, {}, false, dispatch));
    QCOMPARE (requests, requestsBefore);

    context.transmitting = true;
    state.ptt (true);
    transceiver.set (state, ++sequence);
    if (delayed && !sameFrequency) rig->readback (rig->commanded);
    rig->readback (txFrequency);
    QCOMPARE (observations.last ().path, Path::Tx);
    QCOMPARE (frequency.rx (), Radio::Frequency {14076000});

    context.transmitting = false;
    state.ptt (false);
    transceiver.set (state, ++sequence);
    if (!sameFrequency) QCOMPARE (rig->commanded, Radio::Frequency {14076000});
    if (delayed && !sameFrequency)
      {
        rig->readback (txFrequency);
        QCOMPARE (observations.last ().path, Path::Tx);
        QCOMPARE (frequency.rx (), Radio::Frequency {14076000});
      }
    rig->readback (14076000);
    QVERIFY (!observations.last ().operation);
    QCOMPARE (observations.last ().path, Path::Rx);
    auto const commandsBefore = rig->commands;
    QVERIFY (frequency.applyCorrection (Path::Rx, {}, false, dispatch));
    QCOMPARE (rig->commands, commandsBefore);

    rig->readback (14077000);
    QCOMPARE (frequency.rx (), Radio::Frequency {14077000});
    QCOMPARE (frequency.remembered (), frequency.rx ());
    rig->readback (txFrequency);
    QCOMPARE (observations.last ().path, Path::Rx);
    QCOMPARE (frequency.rx (), txFrequency);
    rig->readback (14078000);
    QCOMPARE (frequency.rx (), Radio::Frequency {14078000});
    QVERIFY (!frequency.recoveryRequired ());
  }

  Q_SLOT void logicalFrequencyEvidenceFollowsPhysicalPath ()
  {
    using namespace RigFrequency;
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    QVector<Result> results;
    QVector<Evidence> observations;
    connect (&transceiver, &Transceiver::frequency_result, this,
             [&] (Result const& result) { results.append (result); });
    connect (&transceiver, &Transceiver::frequency_observation, this,
             [&] (Evidence const& report) { observations.append (report); });
    Transceiver::TransceiverState state;
    state.online (true);
    state.frequency (144200100);
    state.tx_frequency (144199900);
    state.split (true);
    Request const rx {7, 1, Path::Rx, state.frequency ()};
    Request const tx {7, 2, Path::Tx, state.tx_frequency ()};
    state.frequency_request (rx);
    state.frequency_request (tx);
    transceiver.set (state, 1);
    QCOMPARE (results.size (), 1);
    QCOMPARE (results.last ().request.path, Path::Tx);
    QCOMPARE (results.last ().basis, Basis::Emulated);
    QVERIFY (!fake->last_state.frequency_request (Path::Tx));
    fake->send_result ({rx, Outcome::Established, Basis::Readback, rx.target});
    state.frequency_request (Path::Rx, {});
    state.frequency_request (Path::Tx, {});
    state.ptt (true);
    transceiver.set (state, 2);
    auto const physical = fake->last_state.frequency_request (Path::Rx);
    QVERIFY (same_operation (physical, tx));
    QCOMPARE (physical.target, tx.target);
    QCOMPARE (results.last ().request.path, Path::Rx);
    fake->send_result ({tx, Outcome::Established, Basis::Readback, tx.target});
    fake->send_observation ({7, 1, Path::Rx, tx.target, Basis::Readback, {}});
    QCOMPARE (observations.last ().path, Path::Tx);
    QCOMPARE (observations.last ().value, tx.target);
    state.ptt (false);
    transceiver.set (state, 3);
    fake->send_result ({rx, Outcome::Established, Basis::Readback, rx.target});
    fake->send_observation ({7, 2, Path::Rx, rx.target + 1000, Basis::Readback, {}});
    QCOMPARE (observations.last ().path, Path::Rx);
    QCOMPARE (observations.last ().value, rx.target + 1000);
    // A delayed command result retains the operation's logical path.
    fake->send_result ({tx, Outcome::Established, Basis::Readback, tx.target});
    QCOMPARE (results.last ().request.id, tx.id);
    QCOMPARE (results.last ().request.path, Path::Tx);
    fake->send_observation ({7, 3, Path::Rx, rx.target + 2000, Basis::Readback, {}});
    QCOMPARE (observations.last ().path, Path::Rx);
  }

  Q_SLOT void forwardsReceiveAudio ()
  {
    auto * raw_fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {raw_fake}};
    ReceiveAudio observed;
    connect (&transceiver, &Transceiver::receiveAudio,
             this, [&observed] (ReceiveAudio audio) { observed = std::move (audio); });
    auto block = std::make_shared<ReceiveAudioBlock> ();

    raw_fake->send_receive_audio (block);

    QCOMPARE (observed, ReceiveAudio {block});
  }

  Q_SLOT void fakeSplitDoesNotPublishTransientTxDialAsRxDial ()
  {
    auto * raw_fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {raw_fake}};
    QSignalSpy updates {&transceiver, &Transceiver::update};

    Transceiver::TransceiverState requested;
    requested.online (true);
    requested.frequency (7074000);
    requested.tx_frequency (7072500);
    requested.split (true);
    requested.ptt (true);

    transceiver.set (requested, 17);

    QCOMPARE (raw_fake->last_state.frequency (), requested.tx_frequency ());
    QCOMPARE (raw_fake->last_state.tx_frequency (), Transceiver::Frequency {0});
    QVERIFY (!raw_fake->last_state.split ());

    Transceiver::TransceiverState wrapped_update;
    wrapped_update.online (true);
    wrapped_update.frequency (requested.tx_frequency ());
    wrapped_update.split (false);
    wrapped_update.ptt (false);

    raw_fake->send_update (wrapped_update, 17);

    QCOMPARE (updates.size (), 1);
    auto const published = qvariant_cast<Transceiver::TransceiverState> (updates.takeFirst ().at (0));
    QCOMPARE (published.frequency (), requested.frequency ());
    QCOMPARE (published.tx_frequency (), requested.tx_frequency ());
    QVERIFY (published.split ());
    QVERIFY (!published.ptt ());
  }

  Q_SLOT void receiveModeStillFollowsManualRigQsy ()
  {
    auto * raw_fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {raw_fake}};
    QSignalSpy updates {&transceiver, &Transceiver::update};

    Transceiver::TransceiverState requested;
    requested.online (true);
    requested.frequency (7074000);
    requested.tx_frequency (7072500);
    requested.split (true);
    requested.ptt (false);

    transceiver.set (requested, 18);

    Transceiver::TransceiverState wrapped_update;
    wrapped_update.online (true);
    wrapped_update.frequency (14074000);
    wrapped_update.split (false);
    wrapped_update.ptt (false);

    raw_fake->send_update (wrapped_update, 18);

    QCOMPARE (updates.size (), 1);
    auto const published = qvariant_cast<Transceiver::TransceiverState> (updates.takeFirst ().at (0));
    QCOMPARE (published.frequency (), wrapped_update.frequency ());
    QCOMPARE (published.tx_frequency (), requested.tx_frequency ());
    QVERIFY (published.split ());
    QVERIFY (!published.ptt ());
  }

  // IC8TEM-Claude (12/12, IC8TEM: «se è attivo fake it ... se non torna indietro la frequenza che si è spostata,
  // rimetti tu a posto la frequenza»): a fine TX la radio letta ancora sulla frequenza di TX viene rimessa in RX,
  // al massimo 3 volte; se torna in RX (o l'operatore la sposta altrove) non si tocca piu'
  static Transceiver::TransceiverState fakeItState (bool ptt)
  {
    Transceiver::TransceiverState s;
    s.online (true);
    s.frequency (3573000);
    s.tx_frequency (3571500);
    s.split (true);
    s.ptt (ptt);
    return s;
  }
  static Transceiver::TransceiverState rigReads (Transceiver::Frequency f)
  {
    Transceiver::TransceiverState s;
    s.online (true);
    s.frequency (f);
    s.split (false);
    s.ptt (false);
    return s;
  }

  // lettura vera della radio: l'update del trasmettitore avvolto e la frequenza letta (base Readback, senza operazione)
  static void radioReads (FakeTransceiver * fake, Transceiver::Frequency f)
  {
    static quint64 serial = 100;
    // v360: ordine del poll vero, prima la frequenza letta e poi l'update (che porta anche il PTT letto)
    fake->send_observation ({1, ++serial, RigFrequency::Path::Rx, f, RigFrequency::Basis::Readback, {}});
    fake->send_update (rigReads (f), 0);
  }

  // revisione: una frequenza «scritta in anticipo» (base BackendOperation o con un'operazione in attesa) non conta
  // IC8TEM-Claude (16/12, voce 455, IZ1DNQ log 19:01:30, HRD 6.10): la radio avvolta lavora in simplex; la sua lettura
  // del VFO B (14,020 MHz, rimasto dal CW) non e' la TX e non deve uscire come osservazione del percorso TX. Prima
  // passava, diventava la TX in cache e il PTT portava la radio su 14,020 ascoltando su 14,074 (anche sui 30 m)
  Q_SLOT void fakeItDropsWrappedVfoBReading ()
  {
    using namespace RigFrequency;
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    QVector<Evidence> observations;
    connect (&transceiver, &Transceiver::frequency_observation, this,
             [&] (Evidence const& report) { observations.append (report); });
    Transceiver::TransceiverState state;
    state.online (true);
    state.frequency (14074000);
    state.tx_frequency (14074000);
    state.split (true);
    transceiver.set (state, 1);
    fake->send_observation ({1, 1, Path::Tx, 14020000, Basis::Readback, {}});   // VFO B letto da HRD
    QVERIFY (observations.isEmpty ());
    fake->send_observation ({1, 2, Path::Rx, 14074000, Basis::Readback, {}});   // la dial RX passa ancora
    QCOMPARE (observations.size (), 1);
    QCOMPARE (observations.last ().path, Path::Rx);
    QCOMPARE (observations.last ().value, Radio::Frequency {14074000});
    // anche in TX (la dial e' sulla TX del programma) il VFO B non arriva
    state.ptt (true);
    transceiver.set (state, 2);
    fake->send_observation ({1, 3, Path::Tx, 14020000, Basis::Readback, {}});
    QCOMPARE (observations.size (), 1);
    // l'update riporta sempre la TX chiesta dal programma, non quella della radio
    QVector<Transceiver::TransceiverState> updates;
    connect (&transceiver, &Transceiver::update, this,
             [&] (Transceiver::TransceiverState const& s, unsigned) { updates.append (s); });
    auto read = state;
    read.split (false);
    read.tx_frequency (14020000);
    fake->send_update (read, 2);
    QCOMPARE (updates.size (), 1);
    QCOMPARE (updates.last ().tx_frequency (), Radio::Frequency {14074000});
  }

  Q_SLOT void fakeItIgnoresNonReadbackEvidence ()
  {
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    transceiver.set (fakeItState (true), 1);
    transceiver.set (fakeItState (false), 2);
    fake->send_update (rigReads (3573000), 2);   // update con la RX voluta, non letta
    fake->send_observation ({1, 1, RigFrequency::Path::Rx, 3573000, RigFrequency::Basis::BackendOperation, {}});
    radioReads (fake, 3571500);                   // la lettura vera dice TX: si rimette
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 3);
    RigFrequency::Request const pending {1, 7, RigFrequency::Path::Rx, 3573000};
    fake->send_observation ({1, 2, RigFrequency::Path::Rx, 3571500, RigFrequency::Basis::Readback, pending});
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 3);                     // con una richiesta in attesa ci pensa TransceiverBase
  }

  Q_SLOT void fakeItRestoresRxWhenRigStaysOnTx ()
  {
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    QSignalSpy updates {&transceiver, &Transceiver::update};
    transceiver.set (fakeItState (true), 1);
    QCOMPARE (fake->last_state.frequency (), Transceiver::Frequency {3571500});
    transceiver.set (fakeItState (false), 2);
    QCOMPARE (fake->sets, 2);
    QCOMPARE (fake->last_state.frequency (), Transceiver::Frequency {3573000});
    // comando perso: la radio resta sulla TX
    for (int i = 1; i <= EmulateSplitTransceiver::restore_max_tries; ++i)
      {
        radioReads (fake, 3571500);
        QCoreApplication::processEvents ();
        QCOMPARE (fake->sets, 2 + i);
        QCOMPARE (fake->last_state.frequency (), Transceiver::Frequency {3573000});
        QVERIFY (!fake->last_state.ptt ());
        QVERIFY (!fake->last_state.frequency_request (RigFrequency::Path::Rx));
        // l'interfaccia continua a vedere la RX
        auto const published = qvariant_cast<Transceiver::TransceiverState> (updates.last ().at (0));
        QCOMPARE (published.frequency (), Transceiver::Frequency {3573000});
      }
    // dopo 3 tentativi si lascia stare
    radioReads (fake, 3571500);
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 2 + EmulateSplitTransceiver::restore_max_tries);
  }

  Q_SLOT void fakeItDoesNotFightOperatorAfterRxReturned ()
  {
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    transceiver.set (fakeItState (true), 1);
    transceiver.set (fakeItState (false), 2);
    radioReads (fake, 3573000);   // tornata in RX
    QCoreApplication::processEvents ();
    radioReads (fake, 3571500);   // poi l'operatore gira la manopola proprio li'
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 2);
    // una nuova TX e la sua fine riarmano il controllo
    transceiver.set (fakeItState (true), 3);
    transceiver.set (fakeItState (false), 4);
    radioReads (fake, 3571500);
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 5);
    // durante una nuova TX niente ripristino in coda
    radioReads (fake, 3571500);
    transceiver.set (fakeItState (true), 5);
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 6);
    QVERIFY (fake->last_state.ptt ());
  }

  // v360 (seconda revisione del 12/12, caso 3): radio letta in TX (PTT-off perso, MOX o TUNE dal pannello): nessun
  // comando di frequenza, sia se il PTT arriva prima della lettura sia se arriva dopo, con restore_rx gia' in coda
  Q_SLOT void fakeItNeverRestoresWhileRigReadsPtt ()
  {
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    transceiver.set (fakeItState (true), 1);
    transceiver.set (fakeItState (false), 2);
    auto keyed = rigReads (3571500);
    keyed.ptt (true);
    fake->send_observation ({1, 900, RigFrequency::Path::Rx, 3571500, RigFrequency::Basis::Readback, {}});
    fake->send_update (keyed, 0);
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 2);
    // di nuovo, PTT letto dopo la frequenza (ordine del poll di Hamlib): il restore_rx in coda si annulla
    transceiver.set (fakeItState (true), 3);
    transceiver.set (fakeItState (false), 4);
    radioReads (fake, 3571500);
    fake->send_update (keyed, 0);
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 4);
    radioReads (fake, 3571500);   // disarmato: anche col PTT tornato spento non si manda niente
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 4);
  }

  // v360 (casi 5 e 6): restore_rx in coda non parte dopo stop(), start() o un guasto della radio avvolta
  Q_SLOT void fakeItQueuedRestoreCancelledByStopOrFailure_data ()
  {
    QTest::addColumn<int> ("how");
    QTest::newRow ("stop") << 0;
    QTest::newRow ("start") << 1;
    QTest::newRow ("failure") << 2;
  }
  Q_SLOT void fakeItQueuedRestoreCancelledByStopOrFailure ()
  {
    QFETCH (int, how);
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    QSignalSpy failures {&transceiver, &Transceiver::failure};
    transceiver.set (fakeItState (true), 1);
    transceiver.set (fakeItState (false), 2);
    radioReads (fake, 3571500);   // restore_rx in coda
    if (how == 0) transceiver.stop ();
    else if (how == 1) transceiver.start (7);
    else fake->send_failure (QStringLiteral ("CAT"));
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 2);
    QCOMPARE (failures.size (), how == 2 ? 1 : 0);
  }

  // v360 (caso 8): restore_rx consegnato dentro un set (ciclo annidato del TCI) non si rimette in coda a ogni giro
  // (100% di CPU) ma si rifa' una volta sola all'uscita dal set
  Q_SLOT void fakeItRestoreInsideNestedSetDoesNotSpin ()
  {
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    transceiver.set (fakeItState (true), 1);
    transceiver.set (fakeItState (false), 2);
    radioReads (fake, 3571500);   // restore_rx in coda
    MetaCallCounter counter;
    transceiver.installEventFilter (&counter);
    fake->during_set = [] { for (int i = 0; i < 50; ++i) QCoreApplication::processEvents (); };
    transceiver.set (fakeItState (false), 3);
    fake->during_set = {};
    QVERIFY2 (counter.calls <= 2, qPrintable (QString::number (counter.calls)));
    QCOMPARE (fake->sets, 3);
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 4);   // il ripristino arriva dopo il set
    QCOMPARE (fake->last_state.frequency (), Transceiver::Frequency {3573000});
    transceiver.removeEventFilter (&counter);
  }

  // v360 (caso 9): col TransceiverBase vero il ripristino rimanda davvero la RX, e dopo stop() non riapre la radio
  Q_SLOT void fakeItRestoreWithRealTransceiverBase ()
  {
    Transceiver::logger_type logger;
    auto * rig = new ReadbackTransceiver {&logger};
    rig->delayed = true;   // i comandi non si rileggono da soli: la radio dice solo cio' che diciamo noi
    EmulateSplitTransceiver transceiver {&logger, std::unique_ptr<Transceiver> {rig}};
    transceiver.start (1);
    QCOMPARE (rig->starts, 1);
    transceiver.set (fakeItState (true), 2);
    QCOMPARE (rig->commanded, Transceiver::Frequency {3571500});
    rig->readback (3571500);
    transceiver.set (fakeItState (false), 3);
    auto const commands = rig->commands;
    QCOMPARE (rig->commanded, Transceiver::Frequency {3573000});
    rig->polled (3571500);   // comando perso: la radio e' rimasta sulla TX
    QCoreApplication::processEvents ();
    QCOMPARE (rig->commands, commands + 1);
    QCOMPARE (rig->commanded, Transceiver::Frequency {3573000});
    rig->polled (3571500);   // perso di nuovo, ma la radio si ferma prima del ripristino
    transceiver.stop ();
    QCoreApplication::processEvents ();
    QCOMPARE (rig->commands, commands + 1);
    QCOMPARE (rig->starts, 1);
  }

  // v360 (terza revisione, difetto 3): col PollingTransceiver vero il PTT letto arriva dopo la frequenza e l'update
  // e' trattenuto dopo il set. PTT-off e QSY persi: nessun comando di frequenza; solo QSY persa: si rimette la RX
  Q_SLOT void fakeItWithPolledRig_data ()
  {
    QTest::addColumn<bool> ("losePtt");
    QTest::newRow ("ptt-off perso") << true;
    QTest::newRow ("solo qsy persa") << false;
  }
  Q_SLOT void fakeItWithPolledRig ()
  {
    QFETCH (bool, losePtt);
    Transceiver::logger_type logger;
    auto * rig = new PolledRig {&logger};
    EmulateSplitTransceiver transceiver {&logger, std::unique_ptr<Transceiver> {rig}};
    transceiver.start (1);
    transceiver.set (fakeItState (true), 2);
    QCOMPARE (rig->radio_frequency, Transceiver::Frequency {3571500});
    QVERIFY (rig->radio_ptt);
    for (int i = 0; i < 4; ++i) { rig->poll (); QCoreApplication::processEvents (); }
    rig->lose_frequency = true;
    rig->lose_ptt = losePtt;
    transceiver.set (fakeItState (false), 3);
    auto const commands = rig->commands;
    rig->lose_frequency = false;
    rig->lose_ptt = false;
    for (int i = 0; i < 6; ++i) { rig->poll (); QCoreApplication::processEvents (); }
    if (losePtt)
      {
        QCOMPARE (rig->commands, commands);   // mai una frequenza a una radio in trasmissione
        QCOMPARE (rig->radio_frequency, Transceiver::Frequency {3571500});
      }
    else
      {
        QCOMPARE (rig->commands, commands + 1);
        QCOMPARE (rig->radio_frequency, Transceiver::Frequency {3573000});
      }
  }

  // IC8TEM-Claude (19/12, voce 538, DK5EW): IC-9700, Hamlib 4.7.2, «Fake It», PTT via CAT, FT8 su 144,174 MHz. Una
  // richiesta RX nuova (stessa frequenza, nuovo id) arriva durante la TX: il Fake It la tiene (logical_rx_) e la passa
  // al PTT spento. La radio legge ancora il PTT acceso per 3 letture e intanto non esegue la RX mandata dal set: prima
  // alla terza lettura la RX era «non confermata dalla radio in TX: rifiutata» (radio chiusa, TX ferma con RIG failure).
  // Ora PTT spento ripetuto e attesa, poi la RX rimandata a radio in ricezione: Established, nessun Failed, nessun
  // comando di frequenza a una radio che legge il PTT acceso dopo quello del set. Riga «ptt subito»: la sola
  // richiesta nuova in TX (ipotesi di partenza) non bastava a far fallire nemmeno prima
  Q_SLOT void fakeItNewRxRequestDuringTxWithSlowPttRelease_data ()
  {
    QTest::addColumn<bool> ("slowPtt");
    QTest::newRow ("ptt lento (IC-9700)") << true;
    QTest::newRow ("ptt subito") << false;
  }
  Q_SLOT void fakeItNewRxRequestDuringTxWithSlowPttRelease ()
  {
    using namespace RigFrequency;
    QFETCH (bool, slowPtt);
    Transceiver::logger_type logger;
    auto * rig = new PolledRig {&logger};
    EmulateSplitTransceiver transceiver {&logger, std::unique_ptr<Transceiver> {rig}};
    QVector<Result> results;
    connect (&transceiver, &Transceiver::frequency_result, this,
             [&] (Result const& result) { results.append (result); });
    QSignalSpy failures {&transceiver, &Transceiver::failure};
    auto poll = [rig] { rig->poll (); QCoreApplication::processEvents (); };
    transceiver.start (1);
    // ricezione: RX e TX chieste dal programma, la RX si rilegge
    Request const rx1 {1, 10, Path::Rx, 3573000};
    Request const tx1 {1, 11, Path::Tx, 3571500};
    auto state = fakeItState (false);
    state.frequency_request (rx1);
    state.frequency_request (tx1);
    transceiver.set (state, 2);
    poll ();
    QCOMPARE (rig->radio_frequency, Transceiver::Frequency {3573000});
    // TX: la radio va sulla frequenza di TX
    transceiver.set (fakeItState (true), 3);
    QVERIFY (rig->radio_ptt);
    for (int i = 0; i < 3; ++i) poll ();
    QCOMPARE (rig->radio_frequency, Transceiver::Frequency {3571500});
    // richiesta RX nuova durante la TX (Configuration la ripete in TX con «TxQSYAllowed»): il Fake It la rimanda
    Request const rx2 {1, 12, Path::Rx, 3573000};
    auto during = fakeItState (true);
    during.frequency_request (rx2);
    transceiver.set (during, 4);
    QVERIFY (std::any_of (results.cbegin (), results.cend (), [&] (Result const& r) {
          return same_operation (r.request, rx2) && r.outcome == Outcome::Deferred;
        }));
    poll ();
    // fine TX: Configuration ha gia' tolto la richiesta (esito Deferred), il Fake It manda la sua
    rig->ptt_release_polls = slowPtt ? 3 : 0;
    rig->frequency_ignored_in_tx = slowPtt;
    transceiver.set (fakeItState (false), 5);
    auto const commandsInTx = rig->commands_in_tx;
    for (int i = 0; i < 12; ++i) poll ();
    QVERIFY (!rig->radio_ptt);
    QCOMPARE (rig->radio_frequency, Transceiver::Frequency {3573000});
    QCOMPARE (rig->commands_in_tx, commandsInTx);   // nessun comando di frequenza a radio letta in TX
    QVERIFY (failures.isEmpty ());
    for (auto const& result : results) QVERIFY (result.outcome != Outcome::Failed);
    QCOMPARE (results.last ().request.id, rx2.id);
    QCOMPARE (results.last ().outcome, Outcome::Established);
  }

  // IC8TEM-Claude (22/12, voce 660, IC8TEM: RS-44, discesa 435,612 USB e salita 145,993 LSB): col Fake It cambia anche il
  // modo. In TX quello di salita, alla fine quello di discesa, anche se la finestra al PTT spento non manda il modo
  static Transceiver::TransceiverState satelliteState (bool ptt, Transceiver::MODE mode)
  {
    Transceiver::TransceiverState s;
    s.online (true);
    s.satellite (true);
    s.mode (mode);
    s.tx_mode (Transceiver::DIG_L);
    s.frequency (435612000);
    s.tx_frequency (145993000);
    s.split (true);
    s.ptt (ptt);
    return s;
  }
  static int observedModes (QSignalSpy const& statuses, Transceiver::MODE mode)
  {
    int n {0};
    for (auto const& e : statuses)
      {
        auto const s = qvariant_cast<Transceiver::ModeStatus> (e.at (0));
        if (Transceiver::ModeStatusKind::Observed == s.kind && mode == s.mode) ++n;
      }
    return n;
  }

  Q_SLOT void fakeItSwitchesTheModeOnASatellite_data ()
  {
    QTest::addColumn<Transceiver::MODE> ("asked");
    QTest::addColumn<bool> ("lose");
    QTest::newRow ("modo del programma") << Transceiver::DIG_U << false;
    QTest::newRow ("modo Nessuno, quello letto") << Transceiver::UNK << false;
    QTest::newRow ("comandi persi a fine TX") << Transceiver::DIG_U << true;
    QTest::newRow ("modo Nessuno, comandi persi") << Transceiver::UNK << true;
  }
  Q_SLOT void fakeItSwitchesTheModeOnASatellite ()
  {
    QFETCH (Transceiver::MODE, asked);
    QFETCH (bool, lose);
    auto const rx_mode = Transceiver::UNK == asked ? Transceiver::USB : asked;
    Transceiver::logger_type logger;
    auto * rig = new TwoModeRig {&logger};
    EmulateSplitTransceiver transceiver {&logger, std::unique_ptr<Transceiver> {rig}};
    QSignalSpy failures {&transceiver, &Transceiver::failure};
    QSignalSpy updates {&transceiver, &Transceiver::update};
    QSignalSpy statuses {&transceiver, &Transceiver::mode_status};
    transceiver.start (1);
    transceiver.set (satelliteState (false, asked), 2);
    rig->poll ();
    QCOMPARE (rig->radio_frequency, Transceiver::Frequency {435612000});
    QCOMPARE (rig->radio_mode, rx_mode);

    transceiver.set (satelliteState (true, asked), 3);
    QCOMPARE (rig->sent_frequency, Transceiver::Frequency {145993000});
    QCOMPARE (rig->sent_mode, Transceiver::DIG_L);
    rig->poll ();
    auto const published = qvariant_cast<Transceiver::TransceiverState> (updates.last ().at (0));
    QCOMPARE (published.mode (), rx_mode);              // per il programma il modo e' quello di ricezione
    QCOMPARE (published.frequency (), Transceiver::Frequency {435612000});

    rig->lose = lose;
    transceiver.set (satelliteState (false, Transceiver::UNK), 4);
    rig->lose = false;
    rig->poll ();
    QCOMPARE (rig->radio_frequency, Transceiver::Frequency {435612000});
    QCOMPARE (rig->radio_mode, rx_mode);
    QCOMPARE (observedModes (statuses, Transceiver::DIG_L), 0);   // RadioModePolicy la crederebbe una scelta dell'operatore
    QCOMPARE (failures.size (), 0);
    auto const commands = rig->mode_commands;
    transceiver.set (satelliteState (false, Transceiver::UNK), 5);
    rig->poll ();
    QCOMPARE (rig->mode_commands, commands);            // niente modi ripetuti
  }

  // Senza satellite il modo resta quello chiesto, anche se nello stato c'e' un modo di trasmissione
  Q_SLOT void fakeItWithoutSatelliteKeepsTheAskedMode ()
  {
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    auto on = fakeItState (true);
    on.mode (Transceiver::DIG_U);
    on.tx_mode (Transceiver::DIG_L);
    transceiver.set (on, 1);
    QCOMPARE (fake->last_state.mode (), Transceiver::DIG_U);
    transceiver.set (fakeItState (false), 2);
    QCOMPARE (fake->last_state.mode (), Transceiver::UNK);
    QVERIFY (!fake->last_state.satellite ());
  }

  // CAT nativo con lo split «Nessuno»: il Fake It lavora solo con una banda satellite, per il resto passa tutto com'e'
  Q_SLOT void nativeRigWithoutSplitIsWrappedOnlyForSatellites ()
  {
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    transceiver.native_split (true, false);
    QSignalSpy failures {&transceiver, &Transceiver::failure};
    QSignalSpy updates {&transceiver, &Transceiver::update};
    auto state = fakeItState (true);
    transceiver.set (state, 1);
    QVERIFY (fake->last_state == state);
    auto split = rigReads (3573000);
    split.tx_frequency (3571500);
    split.split (true);                                 // tasto SPLIT sulla radio: come oggi, nessun guasto
    fake->send_update (split, 1);
    QCOMPARE (failures.size (), 0);
    QVERIFY (qvariant_cast<Transceiver::TransceiverState> (updates.last ().at (0)) == split);

    transceiver.set (satelliteState (true, Transceiver::DIG_U), 2);
    QCOMPARE (fake->last_state.frequency (), Transceiver::Frequency {145993000});
    QCOMPARE (fake->last_state.mode (), Transceiver::DIG_L);
    QVERIFY (!fake->last_state.split ());
    transceiver.set (satelliteState (false, Transceiver::UNK), 3);
    QCOMPARE (fake->last_state.frequency (), Transceiver::Frequency {435612000});
    QCOMPARE (fake->last_state.mode (), Transceiver::DIG_U);

    state = rigReads (14074000);
    transceiver.set (state, 4);
    QVERIFY (fake->last_state == state);
  }

  Q_SLOT void fakeItWithoutDialShiftNeverRestores ()
  {
    auto * fake = new FakeTransceiver;
    EmulateSplitTransceiver transceiver {nullptr, std::unique_ptr<Transceiver> {fake}};
    auto on = fakeItState (true);
    on.tx_frequency (on.frequency ());   // audio TX nella banda: la radio non si sposta
    auto off = on;
    off.ptt (false);
    transceiver.set (on, 1);
    transceiver.set (off, 2);
    radioReads (fake, 3573000);
    QCoreApplication::processEvents ();
    QCOMPARE (fake->sets, 2);
  }
};

QTEST_MAIN (TestEmulateSplitTransceiver)
#include "test_emulate_split_transceiver.moc"
