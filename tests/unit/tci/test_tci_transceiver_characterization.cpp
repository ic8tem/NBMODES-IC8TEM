#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>

#include <boost/log/keywords/channel.hpp>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QScopedValueRollback>
#include <QTest>
#include <QSignalSpy>
#include <QThread>
#include <QTimer>
#include <QPointer>
#include <QVector>

#include "commons.h"
#include "TciSimScript.hpp"
#include "TciSimServer.hpp"
#include "Transceiver/TCITransceiver.hpp"
#include "Transceiver/NbmTciStart.hpp"
#include "Transceiver/EmulateSplitTransceiver.hpp"
#include "widgets/itoneAndicw.h"

namespace
{
  dec_data_t test_dec_data {};

  using Direction = TciSimServer::Direction;
  using Message = TciSimServer::Message;
  using State = Transceiver::TransceiverState;
  using Frequency = Transceiver::Frequency;
  using CommandHandler = std::function<bool (QString const&, QStringList const&, int)>;

  Frequency constexpr initial_frequency {14074000};

  using RigFactory = std::function<std::unique_ptr<Transceiver> (
    Transceiver::logger_type *, QString const&)>;

  RigFactory legacy_rig_factory (int poll_interval = 0)
  {
    return [poll_interval] (Transceiver::logger_type * logger, QString const& address)
      {
        return std::unique_ptr<Transceiver> {
          new TCITransceiver {logger, {}, QStringLiteral ("0"), address,
                              true, poll_interval}};
      };
  }

  int message_index (
    TciSimServer const& server, int start, Direction direction,
    QString const& verb,
    std::function<bool (Message const&)> const& predicate = {})
  {
    auto const& transcript = server.transcript ();
    for (int i = qMax (0, start); i < transcript.size (); ++i)
      {
        auto const& message = transcript.at (i);
        if (message.direction == direction && message.verb == verb
            && (!predicate || predicate (message)))
          {
            return i;
          }
      }
    return -1;
  }

  bool has_args (Message const& message, QStringList const& args)
  {
    return message.args == args;
  }

  class RigHarness
  {
  public:
    using StatePredicate = std::function<bool (State const&)>;

    explicit RigHarness (RigFactory factory = legacy_rig_factory ())
      : logger_ {boost::log::keywords::channel = "TCI_CHARACTERIZATION"}
      , factory_ {std::move (factory)}
    {
      QObject::connect (&server_, &TciSimServer::client_arrived, &server_,
                        [this] (int)
                        {
                          if (startup_handler_) startup_handler_ (server_);
                          else server_.send_text (startup_greeting ());
                        });
      QObject::connect (&server_, &TciSimServer::text_received, &server_,
                        [this] (QString const& text, int generation)
                        {
                          handle_client_text (text, generation);
                        });
    }

    ~RigHarness ()
    {
      tearing_down_ = true;
      command_handler_ = {};
      destroy_rig ();
      server_.close ();
    }

    bool listen ()
    {
      if (!server_.listen ()) return false;
      create_rig ();
      return true;
    }

    bool start (unsigned sequence_number = 1)
    {
      auto const update_cursor = observations_.size ();
      auto const failure_cursor = failures_.size ();
      auto const previous_generation = server_.connection_generation ();
      auto * rig = rig_.get ();
      QTimer::singleShot (0, rig,
                          [rig, sequence_number]
                          {
                            rig->start (sequence_number);
                          });
      auto const completed = server_.wait_for (
        [this, update_cursor, failure_cursor, previous_generation, sequence_number]
        {
          return failures_.size () > failure_cursor
            || (server_.client_connected ()
            && server_.connection_generation () > previous_generation
            && observed_state_since (
              update_cursor, sequence_number,
              [] (State const& state) {return state.online ();}));
        }, 7000);
      return completed && failures_.size () == failure_cursor
        && server_.client_connected ()
        && server_.connection_generation () > previous_generation
        && observed_state_since (
          update_cursor, sequence_number,
          [] (State const& state) {return state.online ();});
    }

    bool restart (unsigned sequence_number)
    {
      return start (sequence_number);
    }

    bool stop ()
    {
      auto const completed = std::make_shared<bool> (false);
      auto * rig = rig_.get ();
      QTimer::singleShot (0, rig,
                          [rig, completed]
                          {
                            rig->stop ();
                            *completed = true;
                          });
      return server_.wait_for (
        [this, completed]
        {
          return *completed && server_.client_disconnected ();
        }, 7000);
    }

    // voce 413: chiusura di NBMODES con lo spegnimento chiesto (power_off e subito stop, come Configuration)
    bool power_off_and_stop ()
    {
      auto const completed = std::make_shared<bool> (false);
      auto * rig = rig_.get ();
      QTimer::singleShot (0, rig,
                          [rig, completed]
                          {
                            rig->power_off ();
                            rig->stop ();
                            *completed = true;
                          });
      return server_.wait_for (
        [this, completed]
        {
          return *completed && server_.client_disconnected ();
        }, 7000);
    }

    int set (State state, unsigned sequence_number)
    {
      auto const update_cursor = observations_.size ();
      auto * rig = rig_.get ();
      QTimer::singleShot (0, rig,
                          [rig, state, sequence_number]
                          {
                            rig->set (state, sequence_number);
                          });
      return update_cursor;
    }

    void set_now (State const& state, unsigned sequence_number)
    {
      rig_->set (state, sequence_number);
    }

    void schedule_set (State state, unsigned sequence_number)
    {
      QTimer::singleShot (0, &server_,
                          [this, state, sequence_number]
                          {
                            if (!tearing_down_ && rig_)
                              {
                                rig_->set (state, sequence_number);
                              }
                          });
    }

    void set_command_handler (CommandHandler handler)
    {
      command_handler_ = std::move (handler);
    }

    void set_startup_handler (std::function<void (TciSimServer&)> handler)
    {
      startup_handler_ = std::move (handler);
    }

    TciSimServer& server () {return server_;}
    Transceiver& rig () {return *rig_;}
    State const& state () const {return state_;}
    int observation_count () const {return observations_.size ();}
    int failure_count () const {return failures_.size ();}

    bool observed_state_since (
      int cursor, StatePredicate const& predicate) const
    {
      for (int i = qMax (0, cursor); i < observations_.size (); ++i)
        {
          if (predicate (observations_.at (i).state)) return true;
        }
      return false;
    }

    bool observed_state_since (
      int cursor, unsigned sequence_number,
      StatePredicate const& predicate) const
    {
      for (int i = qMax (0, cursor); i < observations_.size (); ++i)
        {
          auto const& observation = observations_.at (i);
          if (observation.sequence_number == sequence_number
              && predicate (observation.state))
            {
              return true;
            }
        }
      return false;
    }

    bool wait_for_state (
      int cursor, unsigned sequence_number,
      StatePredicate predicate, int timeout_ms = 6000)
    {
      auto const failure_cursor = failures_.size ();
      auto const completed = server_.wait_for (
        [this, cursor, sequence_number, &predicate, failure_cursor]
        {
          return failures_.size () > failure_cursor
            || observed_state_since (cursor, sequence_number, predicate);
        }, timeout_ms);
      return completed && failures_.size () == failure_cursor
        && observed_state_since (cursor, sequence_number, predicate);
    }

    bool wait_for_current_state (StatePredicate predicate, int timeout_ms = 1000)
    {
      return server_.wait_for ([this, &predicate] {return predicate (state_);},
                               timeout_ms);
    }

    bool wait_for_failure (int cursor, int timeout_ms = 6000)
    {
      return server_.wait_for ([this, cursor] {return failures_.size () > cursor;},
                               timeout_ms);
    }

    QString diagnostics () const
    {
      auto const sequence = observations_.isEmpty ()
        ? 0u : observations_.last ().sequence_number;
      auto const failure = failures_.isEmpty ()
        ? QStringLiteral ("none") : failures_.last ();
      return QStringLiteral (
        "connected=%1 generation=%2 updates=%3 sequence=%4 online=%5 "
        "rx=%6 tx=%7 split=%8 ptt=%9 failure=%10\n%11")
        .arg (server_.client_connected ())
        .arg (server_.connection_generation ())
        .arg (observations_.size ())
        .arg (sequence)
        .arg (state_.online ())
        .arg (state_.frequency ())
        .arg (state_.tx_frequency ())
        .arg (state_.split ())
        .arg (state_.ptt ())
        .arg (failure, server_.transcript_text ());
    }

  private:
    struct StateObservation
    {
      State state;
      unsigned sequence_number;
    };

    static QString startup_greeting ()
    {
      return TciSimScript::greeting_messages (TciSimGreeting::Thetis).join (';')
        + ';';
    }

    void create_rig ()
    {
      auto const address = QStringLiteral ("127.0.0.1:%1").arg (server_.port ());
      rig_ = factory_ (&logger_, address);
      QObject::connect (
        rig_.get (), &Transceiver::update, &server_,
        [this] (State const& state, unsigned sequence_number)
        {
          state_ = state;
          observations_.append ({state, sequence_number});
        });
      QObject::connect (
        rig_.get (), &Transceiver::failure, &server_,
        [this] (QString const& reason) {failures_.append (reason);});
    }

    void destroy_rig ()
    {
      if (!rig_) return;

      bool client_gone = !server_.client_connected ();
      auto const connection = QObject::connect (
        &server_, &TciSimServer::client_gone, &server_,
        [&client_gone] (int) {client_gone = true;});
      rig_->stop ();
      if (!client_gone)
        {
          server_.wait_for ([&client_gone] {return client_gone;}, 1000);
        }
      QObject::disconnect (connection);
      rig_.reset ();
      QCoreApplication::processEvents (QEventLoop::AllEvents, 20);
    }

    void handle_client_text (QString const& text, int generation)
    {
      auto const commands = text.split (';', Qt::SkipEmptyParts);
      for (auto const& command : commands)
        {
          auto const separator = command.indexOf (':');
          auto const verb = separator < 0
            ? command.trimmed () : command.left (separator).trimmed ();
          auto const args = separator < 0
            ? QStringList {} : command.mid (separator + 1).split (',', Qt::KeepEmptyParts);
          if (command_handler_ && command_handler_ (verb, args, generation)) continue;
          acknowledge (verb, args);
        }
    }

    void acknowledge (QString const& verb, QStringList const& args)
    {
      if (verb == QStringLiteral ("vfo") && args.size () >= 3)
        {
          server_.send_text (QStringLiteral ("vfo:%1,%2,%3")
                             .arg (args.at (0), args.at (1), args.at (2)));
        }
      else if (verb == QStringLiteral ("modulation") && args.size () >= 2)
        {
          server_.send_text (QStringLiteral ("modulation:%1,%2")
                             .arg (args.at (0), args.at (1)));
        }
      else if (verb == QStringLiteral ("split_enable"))
        {
          auto const enabled = args.size () >= 2 ? args.at (1) : args.value (0);
          server_.send_text (QStringLiteral ("split_enable:0,%1").arg (enabled));
        }
      else if (verb == QStringLiteral ("trx") && args.size () >= 2)
        {
          server_.send_text (QStringLiteral ("trx:%1,%2")
                             .arg (args.at (0), args.at (1)));
        }
      else if (verb == QStringLiteral ("rx_enable") && args.size () >= 2)
        {
          server_.send_text (QStringLiteral ("rx_enable:%1,%2")
                             .arg (args.at (0), args.at (1)));
        }
      else if (verb == QStringLiteral ("start") || verb == QStringLiteral ("stop"))
        {
          server_.send_text (verb);
        }
    }

    TciSimServer server_;
    Transceiver::logger_type logger_;
    RigFactory factory_;
    std::unique_ptr<Transceiver> rig_;
    CommandHandler command_handler_;
    std::function<void (TciSimServer&)> startup_handler_;
    QVector<StateObservation> observations_;
    QStringList failures_;
    State state_;
    bool tearing_down_ {false};
  };

  State state_from (RigHarness const& harness)
  {
    auto state = harness.state ();
    state.online (true);
    return state;
  }

  RigFactory clocked_rig_factory (qint64& now)
  {
    return [&now] (Transceiver::logger_type * logger, QString const& address)
      {
        return std::unique_ptr<Transceiver> {
          new TCITransceiver {logger, {}, QStringLiteral ("0"), address,
                              true, 0, nullptr, [&now] {return now;}}};
      };
  }

  TxEvidence::TxRequest tune_request ()
  {
    TxEvidence::TxRequest request;
    request.mode = "JTTY";
    request.frames_per_symbol = 384;
    request.tone_spacing = 0;
    request.synchronize = false;
    request.tuning = true;
    return request;
  }

  class AudioProbe : public QObject
  {
  public:
    explicit AudioProbe (RigHarness& harness)
      : harness_ {harness}, requested {state_from (harness)}
    {
      connect (&harness.rig (), &Transceiver::tci_mod_active, this,
               [this] (bool value) {active = value;});
      connect (&harness.rig (), &Transceiver::txSourceCommitted, this,
               [this] (TxEvidence::TxStartSnapshot const& value) {commitment = value;});
      connect (&harness.rig (), &Transceiver::rawTxPlayoutSnapshot, this,
               [this] (TxEvidence::TxRawPlayoutSnapshot const& value) {playout = value;});
      connect (qobject_cast<TCITransceiver *> (&harness.rig ()),
               &TCITransceiver::txChronoDiagnostic, this,
               [this] (QString const& stage, qint64 bytes, qint64 expected)
               {
                 record_trace (stage, bytes, expected);
               });
      connect (&harness.server (), &TciSimServer::binary_received, this,
               [this] (QByteArray const& data, int generation)
               {
                 if (tracing_)
                   record_trace (QStringLiteral ("simulator received reply on generation %1")
                                 .arg (generation), data.size ());
                 if (generation != harness_.server ().connection_generation ()) return;
                 packet = data;
                 ++packets;
               });
      harness.server ().send_text (QStringLiteral ("protocol:Thetis,1.9"));
    }

    void apply () {harness_.set_now (requested, ++sequence_);}

    void start (TxEvidence::TxRequest const& request, double period = 120)
    {
      requested.period (period);
      requested.audio (true);
      requested.tx_request (request);
      apply ();
      requested.ptt (true);
      apply ();
      requested.tune (request.tuning);
      apply ();
      requested.tx_audio (true);
      apply ();
    }

    void stop ()
    {
      requested.tune (false);
      apply ();
      requested.tx_audio (false);
      apply ();
    }

    bool pull (quint32 frames = 4096, quint32 channels = 2)
    {
      ++pulls_;
      diagnostics_.clear ();
      trace_.clear ();
      QScopedValueRollback<bool> const tracing {tracing_, true};
      elapsed_.start ();
      auto const previous = packets;
      auto const failure_cursor = harness_.failure_count ();
      auto const scalar_count = quint64 (frames) * channels;
      bool accepted {false};
      auto const fail = [&] (QString const& stage) {
        auto const * response = packets > previous ? TciStream::header (packet) : nullptr;
        auto const framing = response
          ? QString {"type=%1 receiver=%2 rate=%3 format=%4 codec=%5 channels=%6 length=%7 bytes=%8"}
              .arg (response->type).arg (response->receiver).arg (response->sampleRate).arg (response->format)
              .arg (response->codec).arg (response->channels).arg (response->length).arg (packet.size ())
          : QString {"no response header; bytes=%1"}.arg (packets > previous ? packet.size () : 0);
        diagnostics_ = QString {"%1: pull=%2 frames=%3 channels=%4 sendAccepted=%5 elapsedMs=%6 "
                                "responses=%7 active=%8 writtenFrames=%9 servedFrames=%10 "
                                "totalFrames=%11 playoutState=%12 playoutElapsedUs=%13\n%14\n"
                                "Audio pull trace: %15\n%16"}
          .arg (stage).arg (pulls_).arg (frames).arg (channels).arg (accepted).arg (elapsed_.elapsed ())
          .arg (packets - previous).arg (active).arg (playout.successfully_written_frames)
          .arg (playout.source_served_frames).arg (playout.source_total_frames)
          .arg (int (playout.state)).arg (playout.elapsed_usecs)
          .arg (framing, trace_.isEmpty () ? QStringLiteral ("none") : trace_.join (QStringLiteral ("; ")),
                harness_.diagnostics ());
        return false;
      };
      if ((channels != 1u && channels != 2u) || scalar_count > TciStream::MaxFloatSamples)
        return fail (QStringLiteral ("invalid audio request"));
      QByteArray chrono (int (TciStream::HeaderSize), '\0');
      auto * header = TciStream::header (&chrono);
      header->sampleRate = 48000;
      header->format = TciStream::Float32Format;
      header->type = TciStream::TxChrono;
      header->length = frames * channels;
      header->channels = channels;
      auto const generation = harness_.server ().connection_generation ();
      qint64 sent;
      accepted = harness_.server ().send_binary (chrono, &sent);
      record_trace (QStringLiteral ("simulator request send on generation %1").arg (generation),
                    sent, chrono.size ());
      if (!accepted) return fail (QStringLiteral ("request send rejected"));
      if (!harness_.server ().wait_for ([&] {
            return packets > previous || harness_.failure_count () > failure_cursor
              || !harness_.server ().client_connected ();
          }, 10000)) return fail (QStringLiteral ("response watchdog expired"));
      if (harness_.failure_count () != failure_cursor)
        return fail (QStringLiteral ("transceiver failed while awaiting response"));
      if (!harness_.server ().client_connected ())
        return fail (QStringLiteral ("connection lost while awaiting response"));
      if (packets != previous + 1) return fail (QStringLiteral ("unexpected response count"));
      auto const * response = TciStream::header (packet);
      if (!response) return fail (QStringLiteral ("short response header"));
      if (response->type != TciStream::TxAudioStream || response->receiver != header->receiver
          || response->sampleRate != header->sampleRate || response->format != TciStream::Float32Format
          || response->codec != TciStream::UncompressedCodec
          || response->channels != channels || response->length != scalar_count
          || packet.size () != int (TciStream::HeaderSize + scalar_count * sizeof (float)))
        return fail (QStringLiteral ("invalid response framing"));
      return true;
    }

    QString diagnostics () const {return diagnostics_;}

    float sample (int frame, int channel = 0) const
    {
      return TciStream::float_payload (packet)[frame * TciStream::header (packet)->channels + channel];
    }

    double rms (int first = 0, int count = -1) const
    {
      auto const * header = TciStream::header (packet);
      if (count < 0) count = int (header->length / header->channels) - first;
      double energy {0};
      for (int i = first; i < first + count; ++i) energy += sample (i) * sample (i);
      return std::sqrt (energy / count);
    }

  private:
    void record_trace (QString const& stage, qint64 bytes, qint64 expected = -1)
    {
      if (!tracing_ || trace_.size () >= 8) return;
      auto entry = QStringLiteral ("%1 ms %2 bytes=%3").arg (elapsed_.elapsed ()).arg (stage).arg (bytes);
      if (expected >= 0) entry += QStringLiteral ("/%1").arg (expected);
      trace_.append (entry);
    }

    RigHarness& harness_;
    unsigned sequence_ {100};
    int pulls_ {0};
    QString diagnostics_;
    QStringList trace_;
    QElapsedTimer elapsed_;
    bool tracing_ {false};

  public:
    State requested;
    bool active {false};
    TxEvidence::TxStartSnapshot commitment;
    TxEvidence::TxRawPlayoutSnapshot playout;
    QByteArray packet;
    int packets {0};
  };
}

// The TCI object references application-owned DSP globals through wsjt_qt.
dec_data_t& dec_data = test_dec_data;
int volatile itone[MAX_NUM_SYMBOLS] {};
int volatile icw[NUM_CW_SYMBOLS] {};

float gran ()
{
  return 0.0f;
}

class TestTciTransceiverCharacterization final
  : public QObject
{
  Q_OBJECT

  using Phase = Transceiver::ForeignTxPhase;

  // voce 509: tempi accorciati per la prova; restituisce le fasi segnalate alla finestra
  static std::shared_ptr<QVector<Phase>> watch_foreign_tx (RigHarness& harness, qint64 warnMs, qint64 stopMs,
                                                             qint64 repeatMs = 2000)
  {
    auto phases = std::make_shared<QVector<Phase>> ();
    auto * tci = qobject_cast<TCITransceiver *> (&harness.rig ());
    tci->foreign_tx_ = nbm::tciptt::ForeignTx {{warnMs, stopMs, repeatMs}};
    connect (tci, &Transceiver::foreign_tx, tci, [phases] (Phase phase) {phases->append (phase);});
    return phases;
  }

private slots:
  void initTestCase ()
  {
    Logger::disable ();
    qRegisterMetaType<Transceiver::TransceiverState> ();
  }

  void init ()
  {
    std::fill_n (itone, MAX_NUM_SYMBOLS, 0);
  }

  void tune_starts_independently_of_period_data ()
  {
    QTest::addColumn<qint64> ("now");
    QTest::addColumn<double> ("period");
    QTest::newRow ("cold-jtty-late") << qint64 (90000) << 120.0;
    QTest::newRow ("cold-jtty-early") << qint64 (100) << 120.0;
    QTest::newRow ("inherited-ft8-period") << qint64 (90000) << 15.0;
  }

  void tune_starts_independently_of_period ()
  {
    QFETCH (qint64, now);
    QFETCH (double, period);
    RigHarness harness {clocked_rig_factory (now)};
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    AudioProbe audio {harness};
    audio.start (tune_request (), period);
    QVERIFY2 (harness.state ().ptt (), qPrintable (harness.diagnostics ()));
    QVERIFY (audio.active);
    QCOMPARE (audio.commitment.committed_end_sample, qint64 (-1));
    QVERIFY (!audio.commitment.target_known);
    QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
    QVERIFY2 (audio.rms (256) > 0.6, "Tune must produce audio even late in a 120-second cycle");
    QVERIFY (audio.rms (0, 32) < 0.03);
    QVERIFY (audio.active);
  }

  void tune_continues_beyond_message_limit ()
  {
    qint64 now {100};
    RigHarness harness {clocked_rig_factory (now)};
    QVERIFY (harness.listen ());
    QVERIFY (harness.start ());
    AudioProbe audio {harness};
    audio.start (tune_request ());
    qint64 frames {0};
    while (frames < 9999 * 384 + 48000)
      {
        now += 1000;
        QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
        frames += 4096;
        QVERIFY (audio.rms (256) > 0.69);
        QVERIFY (audio.rms (256) < 0.72);
        QVERIFY (audio.active);
        QCOMPARE (audio.playout.successfully_written_frames, frames);
        QCOMPARE (audio.playout.elapsed_usecs, (now - 100) * 1000);
        QCOMPARE (audio.playout.source_total_frames, qint64 (-1));
      }
    QCOMPARE (audio.commitment.committed_end_sample, qint64 (-1));
  }

  void tune_metadata_and_channels_data ()
  {
    QTest::addColumn<int> ("channels");
    QTest::addColumn<bool> ("synchronize");
    QTest::addColumn<bool> ("fast");
    QTest::addColumn<double> ("spacing");
    QTest::newRow ("mono-unsynchronized") << 1 << false << false << 0.0;
    QTest::newRow ("stereo-synchronized") << 2 << true << false << 0.0;
    QTest::newRow ("mono-fast-negative-spacing") << 1 << true << true << -3.0;
    QTest::newRow ("stereo-fast-negative-spacing") << 2 << false << true << -3.0;
  }

  void tune_metadata_and_channels ()
  {
    QFETCH (int, channels);
    QFETCH (bool, synchronize);
    QFETCH (bool, fast);
    QFETCH (double, spacing);
    qint64 now {90000};
    RigHarness harness {clocked_rig_factory (now)};
    QVERIFY (harness.listen ());
    QVERIFY (harness.start ());
    AudioProbe audio {harness};
    auto request = tune_request ();
    request.symbols_length = 0;
    request.cw_id = {1, 0, 1};
    request.fast_mode = fast;
    request.synchronize = synchronize;
    request.tone_spacing = spacing;
    itone[0] = 2;
    std::fill_n (nbm_foxwave (), 4096, 0.0f);
    audio.start (request);
    QVERIFY2 (audio.pull (1024, channels), qPrintable (audio.diagnostics ()));
    QVERIFY (audio.rms (0, 32) < 0.03);
    double constexpr two_pi = 6.2831853071795864769;
    double const frequency = request.frequency_hz
      + 2 * (spacing == 0 ? 12000.0 / request.frames_per_symbol : spacing);
    for (int i = 256; i < 1024; ++i)
      {
        auto const expected = 0.999 * std::sin (two_pi * frequency * (i + 1) / 48000);
        QVERIFY (std::abs (audio.sample (i) - expected) < 0.0001);
        if (channels == 2) QCOMPARE (audio.sample (i, 1), audio.sample (i));
      }
    audio.requested.trfrequency (1800);
    audio.requested.txvolume (9);
    audio.apply ();
    QVERIFY2 (audio.pull (1024, channels), qPrintable (audio.diagnostics ()));
    for (int i = 0; i < 1024; ++i)
      {
        auto const phase = two_pi * (frequency * 1024 + (frequency + 300) * (i + 1)) / 48000;
        QVERIFY (std::abs (audio.sample (i) - 0.999 * 0.64 * std::sin (phase)) < 0.0001);
      }
    QVERIFY (audio.active);
    QCOMPARE (audio.commitment.committed_end_sample, qint64 (-1));
  }

  void tune_stop_restart_preserves_jtty_queue ()
  {
    qint64 now {90000};
    RigHarness harness {clocked_rig_factory (now)};
    QVERIFY (harness.listen ());
    QVERIFY (harness.start ());
    AudioProbe audio {harness};
    int progress_count {0};
    int drain_count {0};
    TxAudioQueueProgress progress;
    connect (&harness.rig (), &Transceiver::jtty_progress, &audio,
             [&] (TxAudioQueueProgress const& value) {progress = value; ++progress_count;});
    connect (&harness.rig (), &Transceiver::jtty_drained, &audio,
             [&] (TxAudioQueueDrainState const&) {++drain_count;});
    QVector<qint16> pcm {12000, -12000, 6000, -6000};
    TxAudioQueueEpoch const epoch {1};
    harness.rig ().clear_jtty_pcm (epoch);
    harness.rig ().enqueue_jtty_pcm (
      QByteArray (reinterpret_cast<char const *> (pcm.constData ()), pcm.size () * sizeof (qint16)), epoch, 1);
    audio.start (tune_request ());
    for (int i = 0; i < 8; ++i)
      {
        now += 1000;
        QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
        QVERIFY (audio.rms (256) > 0.6);
        QVERIFY (QMetaObject::invokeMethod (&harness.rig (), "poll_jtty_drain", Qt::DirectConnection));
        QCOMPARE (audio.playout.source_total_frames, qint64 (-1));
      }
    QCOMPARE (progress_count, 0);
    QCOMPARE (drain_count, 0);
    audio.requested.tune (false);
    audio.apply ();
    QVERIFY (!audio.active);
    QCOMPARE (audio.playout.state, TxEvidence::TxBackendState::Idle);
    QCOMPARE (audio.playout.source_total_frames, qint64 (-1));
    QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
    QCOMPARE (audio.rms (), 0.0);
    audio.requested.tx_audio (false);
    audio.apply ();
    audio.start (tune_request ());
    QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
    QVERIFY (audio.rms (256) > 0.6);
    audio.requested.tx_audio (false);
    audio.apply ();
    QVERIFY (!audio.active);
    QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
    QCOMPARE (audio.rms (), 0.0);
    audio.stop ();

    auto request = tune_request ();
    request.tuning = false;
    audio.start (request);
    now += 1000;
    QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
    for (int i = 0; i < pcm.size (); ++i)
      QVERIFY (std::abs (audio.sample (i) - 0.999 * pcm[i] / 32767) < 0.00004);
    QCOMPARE (audio.rms (pcm.size ()), 0.0);
    QCOMPARE (audio.playout.source_served_frames, qint64 (pcm.size ()));
    QCOMPARE (audio.playout.source_total_frames, qint64 (pcm.size ()));
    for (int i = 0; i < 6; ++i) QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
    QVERIFY (QMetaObject::invokeMethod (&harness.rig (), "poll_jtty_drain", Qt::DirectConnection));
    QCOMPARE (drain_count, 1);
    QVERIFY (progress_count > 0);
    QCOMPARE (progress.served_samples, qint64 (pcm.size ()));
    audio.stop ();
    audio.start (tune_request ());
    QVERIFY (audio.active);
    harness.server ().send_text (QStringLiteral ("stop"));
    QVERIFY (harness.server ().wait_for ([&] {return !audio.active;}, 1000));
    QVERIFY (!audio.active);
  }

  void tune_preserves_pending_jtty_drain ()
  {
    qint64 now {100};
    RigHarness harness {clocked_rig_factory (now)};
    QVERIFY (harness.listen ());
    QVERIFY (harness.start ());
    AudioProbe audio {harness};
    int drain_count {0};
    TxAudioQueueDrainState drain;
    connect (&harness.rig (), &Transceiver::jtty_drained, &audio,
             [&] (TxAudioQueueDrainState const& value) {drain = value; ++drain_count;});
    TxAudioQueueEpoch const epoch {7};
    qint16 const pcm {12000};
    harness.rig ().clear_jtty_pcm (epoch);
    harness.rig ().enqueue_jtty_pcm (
      QByteArray (reinterpret_cast<char const *> (&pcm), sizeof (pcm)), epoch, 1);
    auto request = tune_request ();
    request.tuning = false;
    audio.start (request);

    QByteArray chrono (int (TciStream::HeaderSize), '\0');
    auto * header = TciStream::header (&chrono);
    header->sampleRate = 48000;
    header->format = TciStream::Float32Format;
    header->type = TciStream::TxChrono;
    header->length = 8192;
    header->channels = 2;
    // Keep the drain ready without dispatching the timer that delivers it.
    for (int i = 0; i < 6; ++i)
      QVERIFY (QMetaObject::invokeMethod (&harness.rig (), "onBinaryReceived",
                                          Qt::DirectConnection, Q_ARG (QByteArray, chrono)));
    audio.stop ();
    audio.start (tune_request ());
    QVERIFY (QMetaObject::invokeMethod (&harness.rig (), "poll_jtty_drain", Qt::DirectConnection));
    QCOMPARE (drain_count, 0);
    audio.stop ();
    audio.start (request);
    QVERIFY (QMetaObject::invokeMethod (&harness.rig (), "poll_jtty_drain", Qt::DirectConnection));
    QCOMPARE (drain_count, 1);
    QCOMPARE (drain.epoch.value (), epoch.value ());
    QCOMPARE (drain.total_at_drain, qint64 (1));
    QVERIFY (QMetaObject::invokeMethod (&harness.rig (), "poll_jtty_drain", Qt::DirectConnection));
    QCOMPARE (drain_count, 1);
  }

  void timed_ft8_retains_start_offset_and_finite_waveform_data ()
  {
    QTest::addColumn<qint64> ("now");
    QTest::addColumn<bool> ("synchronize");
    QTest::addColumn<int> ("silent");
    QTest::addColumn<int> ("offset");
    QTest::newRow ("early-synchronized") << qint64 (100) << true << 19200 << 0;
    QTest::newRow ("late-synchronized") << qint64 (1000) << true << 0 << 24000;
    QTest::newRow ("late-unsynchronized") << qint64 (1000) << false << 0 << 24000;
    QTest::newRow ("early-unsynchronized") << qint64 (100) << false << 0 << 0;
  }

  void timed_ft8_retains_start_offset_and_finite_waveform ()
  {
    QFETCH (qint64, now);
    QFETCH (bool, synchronize);
    QFETCH (int, silent);
    QFETCH (int, offset);
    qint64 constexpr endpoint = 79 * 4 * 1920;
    for (int i = 0; i <= endpoint; ++i) nbm_foxwave ()[i] = 0.2f + 0.1f * (i % 17) / 16;
    RigHarness harness {clocked_rig_factory (now)};
    QVERIFY (harness.listen ());
    QVERIFY (harness.start ());
    AudioProbe audio {harness};
    TxEvidence::TxRequest request;
    request.synchronize = synchronize;
    audio.start (request, 15);
    QCOMPARE (audio.commitment.committed_end_sample, silent + endpoint - offset);
    QVERIFY (audio.commitment.target_known);
    qint64 position {0};
    while (position < silent + endpoint - offset + 8192)
      {
        QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
        for (int i = 0; i < 4096; ++i)
          {
            qint64 const source = position + i - silent + offset;
            double const expected = position + i < silent || source > endpoint
              ? 0 : 0.999 * nbm_foxwave ()[source];
            QVERIFY (std::abs (audio.sample (i) - expected) < 0.00004);
          }
        position += 4096;
      }
    QCOMPARE (audio.rms (), 0.0);
    audio.stop ();
    QVERIFY (!audio.active);
  }

  void fast_message_retains_fade_and_finite_ending ()
  {
    qint64 now {0};
    RigHarness harness {clocked_rig_factory (now)};
    QVERIFY (harness.listen ());
    QVERIFY (harness.start ());
    AudioProbe audio {harness};
    TxEvidence::TxRequest request;
    request.mode = "MSK144";
    request.frames_per_symbol = 6;
    request.symbols_length = 144;
    request.tone_spacing = 0;
    request.fast_mode = true;
    request.tr_period_s = 3;
    request.synchronize = false;
    audio.start (request, 15);
    QCOMPARE (audio.commitment.committed_end_sample, qint64 (120000));
    for (int i = 0; i < 29; ++i) QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
    QVERIFY (audio.rms () > 0.69);
    QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
    QVERIFY (audio.rms (0, 256) > 0.69);
    QVERIFY (audio.rms (960, 256) < 0.01);
    QCOMPARE (audio.rms (1217), 0.0);
    QVERIFY2 (audio.pull (), qPrintable (audio.diagnostics ()));
    QCOMPARE (audio.rms (), 0.0);
  }

  void message_cw_continuation_finishes ()
  {
    qint64 now {999};
    RigHarness harness {clocked_rig_factory (now)};
    QVERIFY (harness.listen ());
    QVERIFY (harness.start ());
    AudioProbe audio {harness};
    TxEvidence::TxRequest request;
    request.mode = "JT9";
    request.frames_per_symbol = 384;
    request.symbols_length = 1;
    request.tone_spacing = 0;
    request.cw_id = {1, 1};
    audio.start (request);
    QCOMPARE (audio.commitment.committed_end_sample, qint64 (-1));
    QVERIFY2 (audio.pull (48), qPrintable (audio.diagnostics ()));
    QCOMPARE (audio.rms (), 0.0);
    QVERIFY2 (audio.pull (1537), qPrintable (audio.diagnostics ()));
    QVERIFY (audio.rms (256) > 0.6);
    QVERIFY2 (audio.pull (4096), qPrintable (audio.diagnostics ()));
    QVERIFY (audio.rms (2048) > 0.6);
    QVERIFY (audio.active);
    QVERIFY2 (audio.pull (2048), qPrintable (audio.diagnostics ()));
    QVERIFY (!audio.active);
    QCOMPARE (audio.playout.state, TxEvidence::TxBackendState::Idle);
    QCOMPARE (audio.rms (1023), 0.0);
  }

  void startup_waits_for_power_after_ready_data ()
  {
    QTest::addColumn<QString> ("greeting_end");
    QTest::addColumn<int> ("start_delay_ms");
    QTest::addColumn<QString> ("interim_message");
    QTest::newRow ("start-before-ready") << QStringLiteral ("start;ready;") << -1 << QString {};
    QTest::newRow ("ready-before-start-same-frame") << QStringLiteral ("ready;start;") << -1 << QString {};
    QTest::newRow ("ready-before-start-separate-frames") << QStringLiteral ("ready;") << 50 << QString {};
    QTest::newRow ("repeated-ready-before-start") << QStringLiteral ("ready;") << 50 << QStringLiteral ("ready;");
    QTest::newRow ("stop-before-start") << QStringLiteral ("ready;") << 50 << QStringLiteral ("stop;");
    QTest::newRow ("start-without-ready") << QStringLiteral ("start;") << -1 << QString {};
  }

  void startup_waits_for_power_after_ready ()
  {
    QFETCH (QString, greeting_end);
    QFETCH (int, start_delay_ms);
    QFETCH (QString, interim_message);
    auto greeting = TciSimScript::greeting_messages (TciSimGreeting::Thetis);
    greeting.removeAll (QStringLiteral ("start"));
    greeting.removeAll (QStringLiteral ("ready"));
    auto const initial_frame = greeting.join (';') + ';' + greeting_end;
    RigHarness harness;
    harness.set_startup_handler (
      [initial_frame, start_delay_ms, interim_message] (TciSimServer& server)
      {
        server.send_text (initial_frame);
        if (!interim_message.isEmpty ())
          server.send_text_later (interim_message, 10);
        if (start_delay_ms >= 0)
          server.send_text_later (QStringLiteral ("start;"), start_delay_ms);
      });
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    QVERIFY (harness.state ().online ());
    QCOMPARE (harness.failure_count (), 0);
  }

  void startup_without_power_remains_offline ()
  {
    RigHarness harness;
    harness.set_startup_handler ([] (TciSimServer& server)
      {
        server.send_text (QStringLiteral ("protocol:Thetis,1.6;ready;"));
        server.send_text_later (QStringLiteral ("ready;"), 20);
      });
    QVERIFY (harness.listen ());
    QElapsedTimer elapsed;
    elapsed.start ();
    QVERIFY (!harness.start ());
    QVERIFY2 (harness.diagnostics ().contains ("failure=TCI: the SDR program is not started (press Start/Power"),
              qPrintable (harness.diagnostics ()));
    QVERIFY (!harness.state ().online ());
    QCOMPARE (harness.server ().count (Direction::ClientToServer, "start"), 0);
    QVERIFY (elapsed.elapsed () < 4000);
  }

  void startup_can_request_power_after_ready ()
  {
    RigHarness harness {legacy_rig_factory (rig__power)};
    harness.set_startup_handler ([] (TciSimServer& server)
      {
        auto greeting = TciSimScript::greeting_messages (TciSimGreeting::Thetis);
        greeting.removeAll (QStringLiteral ("start"));
        server.send_text (greeting.join (';') + ';');
      });
    harness.set_command_handler ([&harness] (QString const& verb, QStringList const&, int)
      {
        if (verb != "start") return false;
        harness.server ().send_text (QStringLiteral ("ready;"));
        harness.server ().send_text_later (QStringLiteral ("start;"), 50);
        return true;
      });
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    QVERIFY (harness.state ().online ());
    QCOMPARE (harness.failure_count (), 0);
    QCOMPARE (harness.server ().count (Direction::ClientToServer, "start"), 1);
  }

  // IC8TEM-Claude (17/12, voce 460, verifica 451 R1-6): accensione chiesta ma l'SDR non parte: il testo deve dire
  // «non si e' potuto accendere», non «non e' acceso» (prima rig_power_ era gia' azzerato)
  void startup_power_request_failure_says_could_not ()
  {
    RigHarness harness {legacy_rig_factory (rig__power)};
    harness.set_startup_handler ([] (TciSimServer& server)
      {
        auto greeting = TciSimScript::greeting_messages (TciSimGreeting::Thetis);
        greeting.removeAll (QStringLiteral ("start"));
        server.send_text (greeting.join (';') + ';');
      });
    harness.set_command_handler ([] (QString const& verb, QStringList const&, int)
      {
        return verb == "start";                     // la richiesta arriva, l'SDR resta spento
      });
    QVERIFY (harness.listen ());
    QVERIFY (!harness.start ());
    QVERIFY2 (harness.diagnostics ().contains ("failure=TCI: the SDR program could not be started (press Start/Power"),
              qPrintable (harness.diagnostics ()));
    QVERIFY (!harness.state ().online ());
    QCOMPARE (harness.server ().count (Direction::ClientToServer, "start"), 1);
  }

  // IC8TEM-Claude (16/12, voce 413): NBMODES non spegne mai l'SDR TCI (puo' servire altri client): ne' lo stop
  // (riavvio del CAT, errore), nemmeno con il vecchio bit rig__power_off di JTDX, ne' power_off alla chiusura
  void stop_never_powers_the_sdr_off ()
  {
    RigHarness harness {legacy_rig_factory (rig__power_off)};
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    QVERIFY (harness.stop ());
    QCOMPARE (harness.server ().count (Direction::ClientToServer, "stop"), 0);
  }

  void power_off_at_close_leaves_the_sdr_on ()
  {
    RigHarness harness {legacy_rig_factory (rig__power_off)};
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    QVERIFY (harness.power_off_and_stop ());
    QCOMPARE (harness.server ().count (Direction::ClientToServer, "stop"), 0);
  }

  void startup_disconnect_before_power_remains_offline ()
  {
    RigHarness harness;
    harness.set_startup_handler ([] (TciSimServer& server)
      {
        server.send_text (QStringLiteral ("protocol:Thetis,1.6;ready;"));
        QTimer::singleShot (20, &server, [&server] {server.close_client ();});
      });
    QVERIFY (harness.listen ());
    QVERIFY (!harness.start ());
    QVERIFY (!harness.state ().online ());
    QCOMPARE (harness.failure_count (), 1);
    auto const diagnostics = harness.diagnostics ();
    QVERIFY2 (diagnostics.contains ("failure=TCI connection closed during startup")
              || diagnostics.contains ("failure=TCI websocket error: RemoteHostClosed"),
              qPrintable (diagnostics));
  }

  // IC8TEM-Claude (22/12, voce 521): al terzo collegamento di fila chiuso subito dal server il testo dice dove guardare
  void third_startup_closed_by_the_server_says_where_to_look ()
  {
    nbm::tcistart::openings ().other ();
    RigHarness harness;
    harness.set_startup_handler ([] (TciSimServer& server)
      {
        server.send_text (QStringLiteral ("protocol:Thetis,1.6;ready;"));
        QTimer::singleShot (20, &server, [&server] {server.close_client ();});
      });
    QVERIFY (harness.listen ());
    auto const address = QStringLiteral ("127.0.0.1:%1").arg (harness.server ().port ());
    for (unsigned attempt = 1; attempt <= 3; ++attempt)
      {
        QVERIFY (!harness.start (attempt));
        auto const text = harness.diagnostics ();
        QCOMPARE (text.contains ("failure=The TCI server at " + address + " accepts the connection and closes it at once"),
                  attempt == 3);
      }
    nbm::tcistart::openings ().other ();
  }

  void startup_adopts_greeting_and_preserves_framing ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));

    auto const& server = harness.server ();
    QCOMPARE (server.connection_count (), 1);
    QCOMPARE (harness.state ().frequency (), initial_frequency);
    QCOMPARE (harness.state ().tx_frequency (), Frequency {0});
    QCOMPARE (harness.state ().mode (), Transceiver::DIG_U);
    QVERIFY (!harness.state ().split ());

    auto const& frames = server.frames ();
    QVERIFY (!frames.isEmpty ());
    QCOMPARE (frames.first ().raw,
              TciSimScript::greeting_messages (TciSimGreeting::Thetis).join (';')
                + ';');

    auto const device = message_index (server, 0, Direction::ServerToClient,
                                       QStringLiteral ("device"));
    auto const rx_vfo = message_index (server, device + 1, Direction::ServerToClient,
                                       QStringLiteral ("vfo"));
    auto const mode = message_index (server, rx_vfo + 1, Direction::ServerToClient,
                                     QStringLiteral ("modulation"));
    auto const ready = message_index (server, mode + 1, Direction::ServerToClient,
                                      QStringLiteral ("ready"));
    QVERIFY2 (device >= 0 && rx_vfo > device && mode > rx_vfo
              && ready > mode,
              qPrintable (harness.diagnostics ()));
  }

  void queued_playout_snapshots_preserve_source_identity_across_restarts ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));

    QVector<TxEvidence::TxStartSnapshot> commitments;
    QVector<TxEvidence::TxRawPlayoutSnapshot> snapshots;
    QObject receiver;
    qRegisterMetaType<TxEvidence::TxRawPlayoutSnapshot> ();
    connect (&harness.rig (), &Transceiver::txSourceCommitted, &receiver,
             [&] (TxEvidence::TxStartSnapshot const& snapshot) {
               commitments.append (snapshot);
             });
    connect (&harness.rig (), &Transceiver::rawTxPlayoutSnapshot, &receiver,
             [&] (TxEvidence::TxRawPlayoutSnapshot const& snapshot) {
               snapshots.append (snapshot);
             }, Qt::QueuedConnection);

    auto requested = state_from (harness);
    requested.period (15.0);
    requested.synchronize (false);
    requested.tx_session_id (TxEvidence::TxSessionId {101});
    requested.tx_generation (TxEvidence::TxGeneration {201});
    requested.tx_audio (true);
    harness.set_now (requested, 80);
    requested.tx_audio (false);
    requested.quick (true);
    harness.set_now (requested, 81);
    requested.tx_session_id (TxEvidence::TxSessionId {102});
    requested.tx_generation (TxEvidence::TxGeneration {202});
    requested.tx_audio (true);
    harness.set_now (requested, 82);
    requested.tx_audio (false);
    harness.set_now (requested, 83);

    QCOMPARE (commitments.size (), 2);
    QVERIFY (harness.server ().wait_for ([&] {return snapshots.size () >= 4;}, 1000));
    QCOMPARE (snapshots.size (), 4);
    for (int index = 0; index != 4; ++index)
      {
        auto const& snapshot = snapshots.at (index);
        auto const& commitment = commitments.at (index / 2);
        QCOMPARE (snapshot.context.session_id, commitment.session_id);
        QCOMPARE (snapshot.context.generation, commitment.generation);
        QVERIFY (snapshot.context.isValid ());
        QCOMPARE (snapshot.start_event, index % 2 == 0);
        QCOMPARE (snapshot.state, index % 2 == 0
                  ? TxEvidence::TxBackendState::Active : TxEvidence::TxBackendState::Idle);
        QCOMPARE (snapshot.tier, TxEvidence::TxPlayoutTier::DeadReckoning);
      }
    QCOMPARE (snapshots.at (0).context.session_id, TxEvidence::TxSessionId {101});
    QCOMPARE (snapshots.at (2).context.session_id, TxEvidence::TxSessionId {102});
    QCOMPARE (snapshots.at (0).backend_start_sequence, snapshots.at (1).backend_start_sequence);
    QCOMPARE (snapshots.at (2).backend_start_sequence, snapshots.at (3).backend_start_sequence);
    QVERIFY (snapshots.at (2).backend_start_sequence > snapshots.at (0).backend_start_sequence);
    QCOMPARE (harness.failure_count (), 0);
  }

  void rx_vfo_acknowledgement_precedes_dependent_mode ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));

    Frequency constexpr target {14074100};
    auto const operation_start = harness.server ().transcript ().size ();
    harness.set_command_handler (
      [&harness] (QString const& verb, QStringList const& args, int)
      {
        if (verb == QStringLiteral ("vfo") && args == QStringList {"0", "0", "14074100"})
          {
            harness.server ().send_text_later (
              QStringLiteral ("unexpected:payload;vfo:1,0,14074100"), 5);
            harness.server ().send_text_later (QStringLiteral ("vfo:0,0,14074100"), 30);
            return true;
          }
        return false;
      });

    auto requested = state_from (harness);
    requested.frequency (target);
    requested.mode (Transceiver::USB);
    auto const update_cursor = harness.set (requested, 10);
    QVERIFY2 (harness.wait_for_state (
      update_cursor, 10,
      [] (State const& state)
      {
        return state.frequency () == target && state.mode () == Transceiver::USB;
      }), qPrintable (harness.diagnostics ()));

    auto const& server = harness.server ();
    auto const vfo_command = message_index (
      server, operation_start, Direction::ClientToServer, QStringLiteral ("vfo"),
      [] (Message const& message) {return has_args (message, {"0", "0", "14074100"});});
    auto const vfo_ack = message_index (
      server, vfo_command + 1, Direction::ServerToClient, QStringLiteral ("vfo"),
      [] (Message const& message) {return has_args (message, {"0", "0", "14074100"});});
    auto const mode_command = message_index (
      server, operation_start, Direction::ClientToServer, QStringLiteral ("modulation"),
      [] (Message const& message) {return has_args (message, {"0", "usb"});});
    QVERIFY2 (vfo_command >= 0 && vfo_ack > vfo_command && mode_command > vfo_ack,
              qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.state ().frequency (), target);
    QCOMPARE (harness.state ().mode (), Transceiver::USB);

    auto const vfo_count = server.count (Direction::ClientToServer,
                                         QStringLiteral ("vfo"));
    auto const mode_count = server.count (Direction::ClientToServer,
                                          QStringLiteral ("modulation"));
    QTest::qWait (75);
    QCOMPARE (server.count (Direction::ClientToServer, QStringLiteral ("vfo")),
              vfo_count);
    QCOMPARE (server.count (Direction::ClientToServer,
                            QStringLiteral ("modulation")), mode_count);
  }

  void unsolicited_mode_survives_frequency_maintenance_until_explicit_restore ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto digital = state_from (harness);
    digital.mode (Transceiver::DIG_U);
    auto cursor = harness.set (digital, 10);
    QVERIFY2 (harness.wait_for_state (cursor, 10, [] (State const& state) {
      return state.mode () == Transceiver::DIG_U;
    }), qPrintable (harness.diagnostics ()));
    QTest::qWait (1600);
    auto& server = harness.server ();
    auto const mode_commands = server.count (Direction::ClientToServer, "modulation");
    QSignalSpy statuses {&harness.rig (), &Transceiver::mode_status};
    server.send_text ("modulation:0,cw");
    QVERIFY2 (harness.wait_for_current_state ([] (State const& state) {
      return state.mode () == Transceiver::CW;
    }, 2000), qPrintable (harness.diagnostics ()));
    QCOMPARE (server.count (Direction::ClientToServer, "modulation"), mode_commands);
    QVERIFY (!statuses.isEmpty ());
    auto const observed = qvariant_cast<Transceiver::ModeStatus> (statuses.last ().at (0));
    QCOMPARE (observed.kind, Transceiver::ModeStatusKind::Observed);
    QCOMPARE (observed.mode, Transceiver::CW);

    auto correction = state_from (harness);
    correction.frequency (correction.frequency () + 1);
    correction.mode (Transceiver::UNK);
    cursor = harness.set (correction, 11);
    QVERIFY2 (harness.wait_for_state (cursor, 11, [&] (State const& state) {
      return state.frequency () == correction.frequency () && state.mode () == Transceiver::CW;
    }), qPrintable (harness.diagnostics ()));
    QCOMPARE (server.count (Direction::ClientToServer, "modulation"), mode_commands);

    digital = state_from (harness);
    digital.mode (Transceiver::DIG_U);
    cursor = harness.set (digital, 12);
    QVERIFY2 (harness.wait_for_state (cursor, 12, [] (State const& state) {
      return state.mode () == Transceiver::DIG_U;
    }), qPrintable (harness.diagnostics ()));
    QCOMPARE (server.count (Direction::ClientToServer, "modulation"), mode_commands + 1);
    QCOMPARE (harness.failure_count (), 0);
  }

  void mode_preparation_conflict_keeps_connection_available_for_recovery ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto& server = harness.server ();
    server.send_text ("modulation:0,cw");
    QVERIFY2 (harness.wait_for_current_state ([] (State const& state) {
      return state.mode () == Transceiver::CW;
    }, 2000), qPrintable (harness.diagnostics ()));
    QSignalSpy statuses {&harness.rig (), &Transceiver::mode_status};
    harness.set_command_handler ([&server] (QString const& verb, QStringList const&, int) {
      if (verb != "modulation") return false;
      server.send_text_later ("modulation:0,cw", 10);
      return true;
    });
    auto digital = state_from (harness);
    digital.mode (Transceiver::DIG_U);
    auto const command_start = server.count (Direction::ClientToServer, "modulation");
    harness.set (digital, 10);
    QVERIFY2 (server.wait_for ([&statuses] {
      if (statuses.isEmpty ()) return false;
      auto const status = qvariant_cast<Transceiver::ModeStatus> (statuses.last ().at (0));
      return status.kind == Transceiver::ModeStatusKind::Observed && status.mode == Transceiver::CW;
    }, 3000), qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.failure_count (), 0);
    QVERIFY (harness.state ().online ());
    QCOMPARE (server.count (Direction::ClientToServer, "modulation"), command_start + 1);
    QTest::qWait (600);
    QCOMPARE (server.count (Direction::ClientToServer, "modulation"), command_start + 1);
    QCOMPARE (harness.failure_count (), 0);

    harness.set_command_handler ({});
    digital = state_from (harness);
    digital.mode (Transceiver::DIG_U);
    auto const cursor = harness.set (digital, 11);
    QVERIFY2 (harness.wait_for_state (cursor, 11, [] (State const& state) {
      return state.mode () == Transceiver::DIG_U;
    }), qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.failure_count (), 0);
    QVERIFY (harness.state ().online ());
  }

  // IC8TEM-Claude (10/12, voce 120): prima una frequenza RX non confermata dall'SDR era un guasto che
  // chiudeva la radio (e il collegamento TCI). Ora l'operazione e' rifiutata entro 2 s, senza guasto,
  // senza comandi di modo dopo, sullo stesso collegamento, che resta buono per la frequenza dopo.
  void unacknowledged_rx_vfo_is_refused_boundedly_and_connection_stays_open ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();

    Frequency constexpr target {7074125};
    auto const operation_start = harness.server ().transcript ().size ();
    harness.set_command_handler (
      [] (QString const& verb, QStringList const& args, int)
      {
        return verb == QStringLiteral ("vfo")
          && args == QStringList {"0", "0", "7074125"};
      });
    auto requested = state_from (harness);
    requested.frequency (target);
    requested.mode (Transceiver::USB);

    QElapsedTimer deadline;
    deadline.start ();
    auto const refused_cursor = harness.set (requested, 20);
    QVERIFY2 (harness.wait_for_state (refused_cursor, 20, [] (State const& state) {
      return state.frequency () == initial_frequency;
    }), qPrintable (harness.diagnostics ()));

    auto const& server = harness.server ();
    auto const attempts = server.messages (Direction::ClientToServer,
                                           QStringLiteral ("vfo"));
    int matching_attempts {0};
    for (auto const& attempt : attempts)
      {
        if (attempt.ordinal < static_cast<quint64> (operation_start)) continue;
        QVERIFY2 (has_args (attempt, {"0", "0", "7074125"}),
                  qPrintable (harness.diagnostics ()));
        ++matching_attempts;
      }
    QVERIFY2 (matching_attempts >= 1, qPrintable (harness.diagnostics ()));
    QCOMPARE (message_index (server, operation_start, Direction::ClientToServer,
                             QStringLiteral ("modulation")), -1);
    QVERIFY (deadline.elapsed () < 6000);
    QCOMPARE (harness.failure_count (), failure_cursor);
    QVERIFY (harness.state ().online ());
    QCOMPARE (harness.state ().frequency (), initial_frequency);
    QVERIFY (server.client_connected ());
    QCOMPARE (server.connection_count (), 1);

    auto const attempts_after_failure = matching_attempts;
    QTest::qWait (50);
    int attempts_after_wait {0};
    for (auto const& attempt : server.messages (Direction::ClientToServer,
                                                QStringLiteral ("vfo")))
      {
        if (attempt.ordinal >= static_cast<quint64> (operation_start)
            && has_args (attempt, {"0", "0", "7074125"}))
          {
            ++attempts_after_wait;
          }
      }
    QCOMPARE (attempts_after_wait, attempts_after_failure);

    // la frequenza dopo passa sullo stesso collegamento
    harness.set_command_handler ({});
    auto next = state_from (harness);
    next.frequency (14074125);
    auto const next_cursor = harness.set (next, 21);
    QVERIFY2 (harness.wait_for_state (next_cursor, 21, [] (State const& state) {
      return state.frequency () == 14074125;
    }), qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.failure_count (), failure_cursor);
    QCOMPARE (server.connection_count (), 1);
  }

  // IC8TEM-Claude (10/12, voce 120): con la richiesta di frequenza (percorso di Configuration) il rifiuto
  // arriva come «Failed» con la frequenza letta (base Readback: Configuration non chiude la radio) e dopo
  // un rifiuto la TX non parte su quella frequenza (nessun trx:0,true verso l'SDR).
  void refused_frequency_request_reports_readback_and_blocks_tx ()
  {
    using namespace RigFrequency;
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();
    QSignalSpy results {&harness.rig (), &Transceiver::frequency_result};
    harness.set_command_handler ([] (QString const& verb, QStringList const& args, int) {
      return verb == QStringLiteral ("vfo") && args == QStringList {"0", "0", "144174000"};
    });
    auto state = state_from (harness);
    state.frequency (144174000);
    state.mode (Transceiver::USB);
    state.frequency_request ({11, 600, Path::Rx, 144174000});
    auto const operation_start = harness.server ().transcript ().size ();
    harness.set_now (state, 90);
    QVERIFY (results.size () >= 2);
    auto const result = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (result.request.id, quint64 {600});
    QCOMPARE (result.outcome, Outcome::Failed);
    QCOMPARE (result.basis, Basis::Readback);
    QCOMPARE (result.applied, initial_frequency);
    QCOMPARE (harness.failure_count (), failure_cursor);
    QVERIFY (harness.server ().client_connected ());
    QCOMPARE (message_index (harness.server (), operation_start, Direction::ClientToServer,
                             QStringLiteral ("modulation")), -1);

    auto tx = state_from (harness);
    tx.frequency (144174000);
    tx.ptt (true);
    auto const failure_before_tx = harness.failure_count ();
    harness.set (tx, 91);
    QVERIFY2 (harness.wait_for_failure (failure_before_tx), qPrintable (harness.diagnostics ()));
    QVERIFY2 (harness.diagnostics ().contains ("did not accept the frequency"), qPrintable (harness.diagnostics ()));
    QCOMPARE (message_index (harness.server (), operation_start, Direction::ClientToServer,
                             QStringLiteral ("trx"),
                             [] (Message const& message) {return message.args.value (1) == "true";}), -1);
  }

  // IC8TEM-Claude (10/12, voce 120): Split «Fake It» sopra il TCI. L'SDR rimanda la frequenza di TX
  // all'inizio della TX e una seconda volta in ritardo, dopo che la RX e' stata rimessa: la finestra non
  // deve mai vederla come frequenza RX (ne' nello stato ne' come lettura sul percorso RX).
  void fake_it_tx_echo_is_not_adopted_as_rx_frequency ()
  {
    Frequency constexpr rx_dial {14074000};
    Frequency constexpr tx_dial {14075500};
    RigHarness harness {[] (Transceiver::logger_type * logger, QString const& address) {
      return std::unique_ptr<Transceiver> {new EmulateSplitTransceiver {logger,
        std::unique_ptr<Transceiver> {new TCITransceiver {logger, {}, QStringLiteral ("0"), address, true, 0}}}};
    }};
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();
    QVector<RigFrequency::Evidence> reports;
    QObject receiver;
    connect (&harness.rig (), &Transceiver::frequency_observation, &receiver,
             [&reports] (RigFrequency::Evidence const& report) {reports.append (report);});
    auto& server = harness.server ();
    int reports_at_restore {-1};
    bool tx_ended {false};
    harness.set_command_handler ([&] (QString const& verb, QStringList const& args, int) {
      if (verb == QStringLiteral ("trx") && args.value (1) == QStringLiteral ("true"))
        {
          server.send_text (QStringLiteral ("trx:0,true"));
          server.send_text (QStringLiteral ("vfo:0,0,%1").arg (tx_dial));   // eco all'inizio della TX
          return true;
        }
      if (verb == QStringLiteral ("trx") && args.value (1) == QStringLiteral ("false")) tx_ended = true;
      if (verb == QStringLiteral ("vfo") && args == QStringList {"0", "0", QString::number (rx_dial)}
          && reports_at_restore < 0 && tx_ended)
        {
          reports_at_restore = reports.size ();
          server.send_text (QStringLiteral ("vfo:0,0,%1").arg (rx_dial));
          server.send_text_later (QStringLiteral ("vfo:0,0,%1").arg (tx_dial), 20);   // eco in ritardo
          return true;
        }
      return false;
    });

    auto requested = state_from (harness);
    requested.frequency (rx_dial);
    requested.tx_frequency (tx_dial);
    requested.split (true);
    requested.ptt (false);
    auto cursor = harness.set (requested, 80);
    QVERIFY2 (harness.wait_for_state (cursor, 80, [] (State const& state) {return state.split ();}),
              qPrintable (harness.diagnostics ()));
    auto const watch_cursor = harness.observation_count ();
    reports.clear ();
    requested.ptt (true);
    cursor = harness.set (requested, 81);
    QVERIFY2 (harness.wait_for_state (cursor, 81, [] (State const& state) {return state.ptt ();}),
              qPrintable (harness.diagnostics ()));
    QVERIFY2 (message_index (server, 0, Direction::ClientToServer, QStringLiteral ("vfo"),
                             [] (Message const& m) {return has_args (m, {"0", "0", QString::number (tx_dial)});}) >= 0,
              qPrintable (harness.diagnostics ()));
    requested.ptt (false);
    cursor = harness.set (requested, 82);
    QVERIFY2 (harness.wait_for_state (cursor, 82, [] (State const& state) {return !state.ptt ();}),
              qPrintable (harness.diagnostics ()));
    // si aspetta che l'eco in ritardo (20 ms dopo la conferma della RX) sia stata letta dal TCI
    QVERIFY2 (server.wait_for ([&] {
        if (reports_at_restore < 0) return false;
        for (int i = reports_at_restore; i < reports.size (); ++i)
          if (reports.at (i).value == tx_dial) return true;
        return false;
      }, 2000), qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.failure_count (), failure_cursor);
    for (auto const& report : reports)
      if (report.value == tx_dial && !report.operation)
        QVERIFY2 (report.path == RigFrequency::Path::Tx, "TX echo reported as an RX dial reading");
    QVERIFY2 (!harness.observed_state_since (watch_cursor, [] (State const& state) {
        return !state.ptt () && state.frequency () == tx_dial;
      }), qPrintable (harness.diagnostics ()));
    QVERIFY (harness.wait_for_current_state ([] (State const& state) {
        return state.frequency () == rx_dial && state.tx_frequency () == tx_dial && state.split ();
      }));
  }

  // IC8TEM-Claude (10/12, voce 120): potenza del programma SDR (drive) sul cursore Potenza (voce 47).
  // Lettura su richiesta, cambio fatto nel programma SDR, scrittura solo con set_rf_power; caduta = nascosto.
  void sdr_drive_reaches_power_slider_and_is_written_only_on_request ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto& server = harness.server ();
    QSignalSpy levels {&harness.rig (), &Transceiver::rf_power_level};
    harness.set_command_handler ([&server] (QString const& verb, QStringList const& args, int) {
      if (verb != QStringLiteral ("drive")) return false;
      if (args == QStringList {"0"}) server.send_text (QStringLiteral ("drive:0,37"));
      else if (args.size () == 2) server.send_text (QStringLiteral ("drive:0,%1").arg (args.at (1)));
      return true;
    });
    auto const level_is = [&levels] (bool available, int percent) {
      return !levels.isEmpty () && levels.last ().at (0).toBool () == available
        && levels.last ().at (1).toInt () == percent;
    };
    QVERIFY (QMetaObject::invokeMethod (&harness.rig (), "query_rf_power", Qt::QueuedConnection));
    QVERIFY2 (server.wait_for ([&] {return level_is (true, 37);}, 2000), qPrintable (harness.diagnostics ()));
    server.send_text (QStringLiteral ("drive:0,55"));   // l'operatore la cambia in ExpertSDR/Thetis
    QVERIFY2 (server.wait_for ([&] {return level_is (true, 55);}, 2000), qPrintable (harness.diagnostics ()));
    auto const writes = [&server] {
      int n {0};
      for (auto const& m : server.messages (Direction::ClientToServer, QStringLiteral ("drive")))
        if (m.args.size () == 2) ++n;
      return n;
    };
    QCOMPARE (writes (), 0);
    QVERIFY (QMetaObject::invokeMethod (&harness.rig (), "set_rf_power", Qt::QueuedConnection, Q_ARG (int, 80)));
    QVERIFY2 (server.wait_for ([&] {return level_is (true, 80);}, 2000), qPrintable (harness.diagnostics ()));
    QCOMPARE (writes (), 1);
    QCOMPARE (message_index (server, 0, Direction::ClientToServer, QStringLiteral ("drive"),
                             [] (Message const& m) {return has_args (m, {"0", "80"});}) >= 0, true);
    server.close_client ();
    QVERIFY2 (server.wait_for ([&] {return level_is (false, 0);}, 2000), qPrintable (harness.diagnostics ()));
    QCOMPARE (writes (), 1);
  }

  // IC8TEM-Claude (17/12, voce 485, IW2DNI con ExpertSDR3): il collegamento resta aperto e il server risponde ai ping,
  // ma l'audio RX smette di arrivare. Prima NBMODES restava sordo per sempre; ora dopo 10 s richiede «audio_start»,
  // senza chiudere il collegamento e senza guasti. Il server muto (nemmeno i pong) non si puo' fare con
  // QWebSocketServer, che risponde ai ping da solo: quel caso lo prova test_nbm_tci_link (TciLiveness).
  void stopped_rx_audio_is_requested_again_without_reconnecting ()
  {
    // rig con «Audio RX via TCI» scelto (tci__audio), come IW2DNI
    RigHarness harness {[] (Transceiver::logger_type * logger, QString const& address) {
        return std::unique_ptr<Transceiver> {new TCITransceiver {logger, {}, QStringLiteral ("0"), address, true, tci__audio}};
      }};
    QVERIFY (harness.listen ());
    auto& server = harness.server ();
    harness.set_command_handler ([&server] (QString const& verb, QStringList const& args, int) {
        if (verb != QStringLiteral ("audio_start")) return false;
        server.send_text (QStringLiteral ("audio_start:%1").arg (args.value (0)));
        return true;
      });
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();
    auto const generation = server.connection_generation ();
    auto const requests = [&server, generation] {
        int n {0};
        for (auto const& m : server.messages (Direction::ClientToServer, QStringLiteral ("audio_start")))
          if (m.connection_generation == generation) ++n;
        return n;
      };
    QCOMPARE (requests (), 1);   // quella dell'avvio
    auto const audio_packet = [&server] {
        QByteArray bytes;
        if (!TciStream::prepare_float_frame (&bytes, 2 * 256)) return false;
        auto * header = TciStream::header (&bytes);
        header->receiver = 0;
        header->sampleRate = 48000;
        header->format = TciStream::Float32Format;
        header->type = TciStream::RxAudioStream;
        header->length = 2 * 256;
        header->channels = 2;
        return server.send_binary (bytes);
      };
    // revisione: 12 s di audio (piu' dei 10 s della soglia) senza nessuna richiesta, cosi' la prova fallisce se
    // l'audio arrivato non venisse contato
    QElapsedTimer streaming;
    streaming.start ();
    while (streaming.elapsed () < 12000)
      {
        QVERIFY (audio_packet ());
        QTest::qWait (40);
      }
    QCOMPARE (requests (), 1);
    QElapsedTimer quiet;
    quiet.start ();
    // poi l'audio si ferma: nessun messaggio dal server, solo i pong automatici ai ping di NBMODES
    QVERIFY2 (server.wait_for ([&] {return requests () > 1;}, 14000), qPrintable (harness.diagnostics ()));
    QVERIFY2 (quiet.elapsed () >= 9000, qPrintable (QString::number (quiet.elapsed ())));
    QCOMPARE (server.connection_generation (), generation);   // il collegamento vivo non si chiude
    QVERIFY (server.client_connected ());
    QCOMPARE (harness.failure_count (), failure_cursor);
  }

  void split_and_tx_vfo_settle_before_ptt ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));

    Frequency constexpr tx_frequency {14076000};
    auto const operation_start = harness.server ().transcript ().size ();
    struct AcknowledgementState
    {
      bool split_scheduled {false};
      bool split_sent {false};
      bool tx_vfo_scheduled {false};
      bool tx_vfo_sent {false};
      bool ptt_before_prerequisites {false};
    };
    auto const acknowledgements = std::make_shared<AcknowledgementState> ();
    harness.set_command_handler (
      [&harness, acknowledgements] (QString const& verb,
                                   QStringList const& args, int)
      {
        if (verb == QStringLiteral ("split_enable")
            && args == QStringList {"0", "true"})
          {
            if (!acknowledgements->split_scheduled
                && !acknowledgements->split_sent)
              {
                acknowledgements->split_scheduled = true;
                QTimer::singleShot (
                  25, &harness.server (),
                  [&harness, acknowledgements]
                  {
                    acknowledgements->split_sent = true;
                    harness.server ().send_text (
                      QStringLiteral ("split_enable:0,true"));
                  });
              }
            return !acknowledgements->split_sent;
          }
        if (verb == QStringLiteral ("vfo")
            && args == QStringList {"0", "1", "14076000"})
          {
            if (!acknowledgements->tx_vfo_scheduled
                && !acknowledgements->tx_vfo_sent)
              {
                acknowledgements->tx_vfo_scheduled = true;
                QTimer::singleShot (
                  25, &harness.server (),
                  [&harness, acknowledgements]
                  {
                    acknowledgements->tx_vfo_sent = true;
                    harness.server ().send_text (
                      QStringLiteral ("vfo:0,1,14076000"));
                  });
              }
            return !acknowledgements->tx_vfo_sent;
          }
        if (verb == QStringLiteral ("trx")
            && args == QStringList {"0", "true"})
          {
            acknowledgements->ptt_before_prerequisites =
              acknowledgements->ptt_before_prerequisites
              || !acknowledgements->split_sent
              || !acknowledgements->tx_vfo_sent;
          }
        return false;
      });
    auto requested = state_from (harness);
    requested.tx_frequency (tx_frequency);
    requested.split (true);
    requested.ptt (true);
    auto const update_cursor = harness.set (requested, 30);
    QVERIFY2 (harness.wait_for_state (
      update_cursor, 30,
      [] (State const& state)
      {
        return state.split () && state.tx_frequency () == tx_frequency
          && state.ptt ();
      }), qPrintable (harness.diagnostics ()));

    auto const& server = harness.server ();
    auto const split_command = message_index (
      server, operation_start, Direction::ClientToServer,
      QStringLiteral ("split_enable"),
      [] (Message const& message) {return has_args (message, {"0", "true"});});
    auto const split_ack = message_index (
      server, operation_start, Direction::ServerToClient, QStringLiteral ("split_enable"),
      [] (Message const& message) {return has_args (message, {"0", "true"});});
    auto const tx_vfo_command = message_index (
      server, operation_start, Direction::ClientToServer, QStringLiteral ("vfo"),
      [] (Message const& message)
      {
        return has_args (message, {"0", "1", "14076000"});
      });
    auto const tx_vfo_ack = message_index (
      server, operation_start, Direction::ServerToClient, QStringLiteral ("vfo"),
      [] (Message const& message) {return has_args (message, {"0", "1", "14076000"});});
    auto const ptt_command = message_index (
      server, operation_start, Direction::ClientToServer, QStringLiteral ("trx"),
      [] (Message const& message) {return message.args.size () >= 2
                                         && message.args.at (0) == "0"
                                         && message.args.at (1) == "true";});
    QVERIFY2 (!acknowledgements->ptt_before_prerequisites && split_command >= 0
              && split_ack > split_command && tx_vfo_command >= 0
              && tx_vfo_ack > tx_vfo_command && ptt_command > split_ack
              && ptt_command > tx_vfo_ack,
              qPrintable (harness.diagnostics ()));
    QVERIFY (harness.state ().split ());
    QCOMPARE (harness.state ().tx_frequency (), tx_frequency);
    QVERIFY (harness.state ().ptt ());
  }

  // IC8TEM-Claude (10/12, voce 120): causa dell'instabilita' di split_and_tx_vfo_settle_before_ptt (circa 1
  // volta su 9 sotto carico). La conferma dello «split_enable:false» dell'avvio arrivava in ritardo, mentre
  // rig_split aspettava la risposta al suo «split_enable:0,true», e chiudeva l'attesa: «TCI failed to
  // enable split». Qui il server la rimanda apposta fino al comando di split, in modo deterministico.
  void late_startup_split_acknowledgement_does_not_end_split_wait ()
  {
    RigHarness harness;
    auto& server = harness.server ();
    bool startup_ack_held {false};
    bool split_ack_sent {false};
    harness.set_command_handler ([&] (QString const& verb, QStringList const& args, int) {
      if (verb != QStringLiteral ("split_enable")) return false;
      if (args == QStringList {"0", "false"} && !startup_ack_held)
        {
          startup_ack_held = true;   // conferma dell'avvio trattenuta
          return true;
        }
      if (args == QStringList {"0", "true"} && !split_ack_sent)
        {
          split_ack_sent = true;
          server.send_text (QStringLiteral ("split_enable:0,false"));   // la conferma vecchia, adesso
          server.send_text_later (QStringLiteral ("split_enable:0,true"), 25);
          return true;
        }
      return false;
    });
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    QVERIFY2 (server.wait_for ([&startup_ack_held] {return startup_ack_held;}, 2000),
              qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();
    auto requested = state_from (harness);
    requested.tx_frequency (14076000);
    requested.split (true);
    auto const cursor = harness.set (requested, 31);
    QVERIFY2 (harness.wait_for_state (cursor, 31, [] (State const& state) {
        return state.split () && state.tx_frequency () == 14076000;
      }), qPrintable (harness.diagnostics ()));
    QVERIFY (split_ack_sent);
    QCOMPARE (harness.failure_count (), failure_cursor);
  }

  void unsolicited_split_divergence_converges_without_ptt ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));

    auto requested = state_from (harness);
    requested.tx_frequency (14076050);
    requested.split (true);
    auto const setup_cursor = harness.set (requested, 35);
    QVERIFY2 (harness.wait_for_state (
      setup_cursor, 35,
      [] (State const& state) {return state.split ();}),
      qPrintable (harness.diagnostics ()));
    QVERIFY (harness.state ().split ());

    auto const operation_start = harness.server ().transcript ().size ();
    auto const observation_cursor = harness.observation_count ();
    harness.server ().send_text (QStringLiteral ("split_enable:0,false"));

    QVERIFY (harness.server ().wait_for (
      [&harness, operation_start, observation_cursor]
      {
        return message_index (
          harness.server (), operation_start, Direction::ClientToServer,
          QStringLiteral ("split_enable"),
          [] (Message const& message) {return has_args (message, {"0", "true"});})
            >= 0
          || harness.observed_state_since (
            observation_cursor,
            [] (State const& state) {return !state.split ();});
      }, 1000));

    auto const correction = message_index (
      harness.server (), operation_start, Direction::ClientToServer,
      QStringLiteral ("split_enable"),
      [] (Message const& message) {return has_args (message, {"0", "true"});});
    if (correction >= 0)
      {
        QVERIFY (harness.server ().wait_for (
          [&harness] {return harness.state ().split ();}, 1000));
      }
    else
      {
        QVERIFY2 (!harness.state ().split (),
                  qPrintable (harness.diagnostics ()));
      }
    QCOMPARE (message_index (harness.server (), operation_start,
                             Direction::ClientToServer,
                             QStringLiteral ("trx")), -1);
  }

  // NBMODES-IC8TEM (log del collaudo 5b): ExpertSDR accende lo split da solo al cambio banda.
  // Con lo split non richiesto (Fake It), il client lo rispegne e lo stato resta "simplex".
  void unsolicited_split_on_is_switched_off_when_simplex_requested ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto requested = state_from (harness);
    requested.split (false);
    auto const cursor = harness.set (requested, 36);
    QVERIFY2 (harness.wait_for_state (cursor, 36, [] (State const& s) {return !s.split ();}),
              qPrintable (harness.diagnostics ()));

    auto const operation_start = harness.server ().transcript ().size ();
    auto const observation_cursor = harness.observation_count ();
    harness.server ().send_text (QStringLiteral ("split_enable:0,true"));
    QVERIFY2 (harness.server ().wait_for (
      [&harness, operation_start]
      {
        return message_index (
          harness.server (), operation_start, Direction::ClientToServer,
          QStringLiteral ("split_enable"),
          [] (Message const& message) {return has_args (message, {"0", "false"});}) >= 0;
      }, 1000), qPrintable (harness.diagnostics ()));
    QVERIFY2 (!harness.observed_state_since (observation_cursor, [] (State const& s) {return s.split ();}),
              qPrintable (harness.diagnostics ()));
    QVERIFY (!harness.state ().split ());
  }

  // IC8TEM-Claude (22/12, voce 515, registro di IW2DNI, ExpertSDR con split «Rig»): al cambio di banda l'SDR spegne lo
  // split da solo e conferma quello di NBMODES in ritardo. Prima l'attesa finiva subito (tci_timer5_ gia' attivo) e la
  // radio si chiudeva con «TCI failed to enable split»
  // Con Thetis fra la frequenza RX e lo split passano 2 s, con ExpertSDR 210 ms: il guasto c'era solo con ExpertSDR
  void split_dropped_by_the_sdr_at_a_band_change_is_awaited ()
  {
    RigHarness harness;
    harness.set_startup_handler ([] (TciSimServer& server)
      {
        auto greeting = TciSimScript::greeting_messages (TciSimGreeting::Thetis);
        greeting.replaceInStrings (QStringLiteral ("protocol:Thetis,1.6"), QStringLiteral ("protocol:ExpertSDR3,1.9"));
        server.send_text (greeting.join (';') + ';');
      });
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto requested = state_from (harness);
    requested.tx_frequency (14075000);
    requested.split (true);
    auto cursor = harness.set (requested, 40);
    QVERIFY2 (harness.wait_for_state (cursor, 40, [] (State const& s) {return s.split ();}),
              qPrintable (harness.diagnostics ()));

    harness.set_command_handler ([&harness] (QString const& verb, QStringList const& args, int)
      {
        if (verb == "vfo" && args == QStringList {"0", "0", "7074000"})
          {
            harness.server ().send_text (QStringLiteral ("vfo:0,0,7074000"));
            harness.server ().send_text_later (QStringLiteral ("split_enable:0,false"), 120);
            return true;
          }
        if (verb == "split_enable" && args == QStringList {"0", "true"})
          {
            harness.server ().send_text_later (QStringLiteral ("split_enable:0,true"), 150);
            return true;
          }
        return false;
      });
    requested.frequency (7074000);
    requested.tx_frequency (7075000);
    requested.frequency_request ({1, 900, RigFrequency::Path::Rx, 7074000});
    requested.frequency_request ({1, 901, RigFrequency::Path::Tx, 7075000});
    cursor = harness.set (requested, 41);
    QVERIFY2 (harness.wait_for_state (cursor, 41, [] (State const& s)
      {return s.split () && s.frequency () == 7074000 && s.tx_frequency () == 7075000;}),
      qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.failure_count (), 0);
    QVERIFY (harness.server ().client_connected ());
  }

  // voce 515: un «split_enable:0,true» senza risposta si ripete una volta, poi il guasto resta
  void unanswered_split_command_is_repeated_once_data ()
  {
    QTest::addColumn<int> ("ignored");
    QTest::addColumn<bool> ("succeeds");
    QTest::newRow ("second-answered") << 1 << true;
    QTest::newRow ("never-answered") << 100 << false;
  }

  void unanswered_split_command_is_repeated_once ()
  {
    QFETCH (int, ignored);
    QFETCH (bool, succeeds);
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    int asked {0};
    harness.set_command_handler ([&] (QString const& verb, QStringList const& args, int)
      {return verb == "split_enable" && args == QStringList {"0", "true"} && ++asked <= ignored;});
    auto requested = state_from (harness);
    requested.tx_frequency (14075000);
    requested.split (true);
    auto const cursor = harness.set (requested, 42);
    QVERIFY (harness.server ().wait_for ([&] {return harness.failure_count () > 0
      || harness.observed_state_since (cursor, 42, [] (State const& s) {return s.split ();});}, 4000));
    QCOMPARE (harness.failure_count (), succeeds ? 0 : 1);
    QCOMPARE (asked, 2);
  }

  // IC8TEM-Claude (23/12, voce 728, da WSJT-X 41c3f7e60): se il filo del CAT si chiude mentre si aspetta lo split, exec()
  // non entra piu' e il limite di tempo non scatta: l'attesa girava a vuoto e la chiusura non finiva
  void thread_quit_during_split_confirmation ()
  {
    bool interrupted {false};
    bool stopped {false};
    std::unique_ptr<QThread> worker {QThread::create ([&] {
      RigHarness harness;
      if (!harness.listen () || !harness.start ()) return;
      auto requested = state_from (harness);
      requested.tx_frequency (14075000);
      requested.split (true);
      auto const cursor = harness.set (requested, 42);
      if (!harness.wait_for_state (cursor, 42, [] (State const& s) {return s.split ();})) return;
      harness.set_command_handler ([&] (QString const& verb, QStringList const& args, int)
        {
          if (verb != "split_enable" || args != QStringList {"0", "false"}) return false;
          interrupted = true;
          QThread::currentThread ()->quit ();
          return true;
        });
      harness.rig ().stop ();
      stopped = true;
    })};
    worker->start ();
    if (!worker->wait (15000)) qFatal ("il filo TCI non finisce dopo quit() durante l'attesa dello split");
    QVERIFY (interrupted);
    QVERIFY (stopped);
  }

  // voce 728, da WSJT-X dfafa5c65: un comando sconosciuto non si aggiunge alla tabella
  void unknown_commands_are_not_retained ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto& rig = static_cast<TCITransceiver&> (harness.rig ());
    auto const before = rig.mapCmd_.size ();
    harness.server ().send_text (QStringLiteral ("comando_ignoto:1;altro_ignoto:2;vfo:0,0,14076000;"));
    QVERIFY (harness.server ().wait_for ([&] {return rig.rx_frequency_ == "14076000";}, 4000));
    QCOMPARE (rig.mapCmd_.size (), before);
    QVERIFY (!rig.mapCmd_.contains ("comando_ignoto"));
  }

  // voce 515: lo split spento da solo in ricezione si riaccende senza attesa; se la radio non risponde, un solo altro giro
  void split_dropped_while_receiving_is_corrected_at_most_twice ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto requested = state_from (harness);
    requested.tx_frequency (14075000);
    requested.split (true);
    auto const cursor = harness.set (requested, 43);
    QVERIFY2 (harness.wait_for_state (cursor, 43, [] (State const& s) {return s.split ();}),
              qPrintable (harness.diagnostics ()));
    int asked {0};
    harness.set_command_handler ([&asked] (QString const& verb, QStringList const& args, int)
      {return verb == "split_enable" && args == QStringList {"0", "true"} && ++asked > 0;});
    harness.server ().send_text (QStringLiteral ("split_enable:0,false"));
    harness.server ().wait_for ([] {return false;}, 1000);
    QCOMPARE (asked, 2);
    QCOMPARE (harness.failure_count (), 0);
  }

  // voce 515: split trovato acceso con Fake It o Nessuno. ExpertSDR vuole il numero del ricevitore: senza, il comando non vale
  void split_left_on_is_switched_off_with_the_receiver_number ()
  {
    RigHarness harness;
    bool split {true};
    int offs {0};
    harness.set_startup_handler ([] (TciSimServer& server)
      {
        auto greeting = TciSimScript::greeting_messages (TciSimGreeting::Thetis);
        greeting.replaceInStrings (QStringLiteral ("split_enable:0,false"), QStringLiteral ("split_enable:0,true"));
        server.send_text (greeting.join (';') + ';');
      });
    harness.set_command_handler ([&] (QString const& verb, QStringList const& args, int)
      {
        if (verb != "split_enable") return false;
        // quello mandato subito dopo il collegamento si perde: lo ripete la fine dell'avvio
        if (args.size () >= 2 && ++offs > 1)
          {
            split = args.at (1) == "true";
            harness.server ().send_text (QStringLiteral ("split_enable:0,%1").arg (args.at (1)));
          }
        return true;
      });
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    QVERIFY (!split);
    QVERIFY (!harness.state ().split ());
    QVERIFY (harness.stop ());
    for (auto const& m : harness.server ().messages (Direction::ClientToServer, QStringLiteral ("split_enable")))
      QCOMPARE (m.args, (QStringList {"0", "false"}));
  }

  // IC8TEM-Claude (22/12, voce 509): radio in TX senza richiesta di NBMODES, avviso e poi stop (tempi accorciati)
  void foreign_tx_is_reported_then_stopped ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto phases = watch_foreign_tx (harness, 300, 700);
    harness.server ().send_text (QStringLiteral ("trx:0,true"));
    QVERIFY (harness.server ().wait_for ([&] {return !phases->isEmpty ();}, 2000));
    QCOMPARE (*phases, QVector<Phase> {Phase::Warned});
    QCOMPARE (harness.server ().count (Direction::ClientToServer, "trx"), 0);
    QVERIFY (harness.server ().wait_for ([&] {return phases->size () == 3;}, 2000));
    QCOMPARE (*phases, (QVector<Phase> {Phase::Warned, Phase::Stopped, Phase::Ended}));
    auto const sent = harness.server ().messages (Direction::ClientToServer, QStringLiteral ("trx"));
    QCOMPARE (sent.size (), 1);
    QCOMPARE (sent.first ().args, (QStringList {"0", "false"}));
    QCOMPARE (harness.failure_count (), 0);
  }

  void short_manual_mox_is_left_alone ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto phases = watch_foreign_tx (harness, 800, 1200);
    for (int i = 0; i < 8; ++i)          // otto passaggi brevi: i tempi non si sommano
      {
        harness.server ().send_text (QStringLiteral ("trx:0,true"));
        harness.server ().wait_for ([] {return false;}, 180);
        harness.server ().send_text (QStringLiteral ("trx:0,false"));
        harness.server ().wait_for ([] {return false;}, 60);
      }
    QVERIFY (phases->isEmpty ());
    QCOMPARE (harness.server ().count (Direction::ClientToServer, "trx"), 0);
  }

  void a_radio_that_ignores_the_stop_is_not_flooded ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto phases = watch_foreign_tx (harness, 60, 120, 100);
    harness.set_command_handler ([] (QString const& verb, QStringList const&, int) {return verb == "trx";});
    harness.server ().send_text (QStringLiteral ("trx:0,true"));
    harness.server ().wait_for ([] {return false;}, 900);
    QCOMPARE (*phases, (QVector<Phase> {Phase::Warned, Phase::Stopped, Phase::NotStopped}));
    QCOMPARE (harness.server ().count (Direction::ClientToServer, "trx"), nbm::tciptt::kForeignStops);
  }

  // voce 509 (revisione): stop gia' mandato ma non ancora eseguito, e NBMODES chiede la TX: l'ON parte davvero e la
  // risposta in ritardo allo stop non lo annulla
  void ptt_requested_while_the_foreign_stop_is_pending ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto phases = watch_foreign_tx (harness, 100, 200);
    harness.set_command_handler ([&harness] (QString const& verb, QStringList const& args, int)
      {
        if (verb != "trx") return false;
        // l'SDR esegue in ordine, con ritardo
        harness.server ().send_text_later (QStringLiteral ("trx:0,%1").arg (args.value (1)), 250);
        return true;
      });
    harness.server ().send_text (QStringLiteral ("trx:0,true"));
    QVERIFY (harness.server ().wait_for ([&] {return phases->contains (Phase::Stopped);}, 3000));
    auto requested = state_from (harness);
    requested.ptt (true);
    auto const cursor = harness.set (requested, 50);
    QVERIFY2 (harness.wait_for_state (cursor, 50, [] (State const& s) {return s.ptt ();}), qPrintable (harness.diagnostics ()));
    harness.server ().wait_for ([] {return false;}, 600);
    QVERIFY (harness.state ().ptt ());
    QCOMPARE (harness.failure_count (), 0);
    QCOMPARE (harness.server ().messages (Direction::ClientToServer, QStringLiteral ("trx")).last ().args.value (1), QString {"true"});
  }

  // voce 509: mai fermare una TX di NBMODES, anche lunga e anche se la radio era gia' in TX quando e' stata chiesta
  void nbmodes_transmissions_are_never_stopped_data ()
  {
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<bool> ("tuning");
    QTest::addColumn<bool> ("cw");
    QTest::addColumn<bool> ("alreadyTx");
    QTest::addColumn<bool> ("tciAudio");    // falso: audio dalla scheda audio, il modulatore TCI resta fermo
    QTest::addColumn<bool> ("glitch");      // la radio dice RX e di nuovo TX a meta' trasmissione
    QTest::newRow ("messaggio e Multi Answer") << QString {"FT8"} << false << false << false << true << false;
    QTest::newRow ("Tune") << QString {"FT8"} << true << false << false << true << false;
    QTest::newRow ("CW") << QString {"CW"} << false << true << false << true << false;
    QTest::newRow ("JTTY") << QString {"JTTY"} << false << false << false << true << false;
    QTest::newRow ("messaggio con MOX gia' acceso") << QString {"FT8"} << false << false << true << true << false;
    QTest::newRow ("scheda audio: messaggio, CW, JTTY, Tune") << QString {"FT8"} << false << false << false << false << false;
    QTest::newRow ("scheda audio con MOX gia' acceso") << QString {"FT8"} << false << false << true << false << false;
    QTest::newRow ("scheda audio, RX e TX a meta'") << QString {"JTTY"} << false << false << false << false << true;
  }

  void nbmodes_transmissions_are_never_stopped ()
  {
    QFETCH (QString, mode);
    QFETCH (bool, tuning);
    QFETCH (bool, cw);
    QFETCH (bool, alreadyTx);
    QFETCH (bool, tciAudio);
    QFETCH (bool, glitch);
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto phases = watch_foreign_tx (harness, 500, 900);
    if (alreadyTx)
      {
        harness.server ().send_text (QStringLiteral ("trx:0,true"));
        harness.server ().wait_for ([] {return false;}, 80);
      }
    AudioProbe audio {harness};
    TxEvidence::TxRequest request;
    request.mode = mode;
    request.tuning = tuning;
    request.synchronize = false;
    if (cw) request.cw_id = {1, 1};
    if (tciAudio) audio.start (request);
    else
      {
        audio.requested.ptt (true);
        audio.apply ();
      }
    if (glitch)
      {
        harness.server ().wait_for ([] {return false;}, 100);
        harness.server ().send_text (QStringLiteral ("trx:0,false"));
        harness.server ().send_text (QStringLiteral ("trx:0,true"));
      }
    harness.server ().wait_for ([] {return false;}, 1800);
    QVERIFY (phases->isEmpty ());
    for (auto const& m : harness.server ().messages (Direction::ClientToServer, QStringLiteral ("trx")))
      QVERIFY (m.args.value (1) != "false");
    // a TX finita lo spegne NBMODES, come sempre
    if (tciAudio) audio.stop ();
    audio.requested.ptt (false);
    audio.apply ();
    QVERIFY (harness.server ().wait_for ([&harness] {return !harness.state ().ptt ();}, 3000));
    QVERIFY (phases->isEmpty ());
    QCOMPARE (harness.failure_count (), 0);
  }

  void explicit_stop_can_restart_on_a_new_connection_generation ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const first_generation = harness.server ().connection_generation ();

    QVERIFY2 (harness.stop (), qPrintable (harness.diagnostics ()));
    QVERIFY2 (harness.restart (41), qPrintable (harness.diagnostics ()));

    QVERIFY (harness.server ().connection_generation () > first_generation);
    auto const second_generation = harness.server ().connection_generation ();
    QVERIFY (harness.state ().online ());
    QCOMPARE (harness.state ().frequency (), initial_frequency);

    auto requested = state_from (harness);
    requested.frequency (14074125);
    auto const update_cursor = harness.set (requested, 42);
    QVERIFY2 (harness.wait_for_state (
      update_cursor, 42,
      [] (State const& state) {return state.frequency () == 14074125;}),
      qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.state ().frequency (), Frequency {14074125});
    auto const fresh_command = message_index (
      harness.server (), 0, Direction::ClientToServer, QStringLiteral ("vfo"),
      [second_generation] (Message const& message)
      {
        return message.connection_generation == second_generation
          && has_args (message, {"0", "0", "14074125"});
      });
    QVERIFY2 (fresh_command >= 0, qPrintable (harness.diagnostics ()));
  }

  // IC8TEM-Claude (9/12, voce 36): il server TCI cade in ricezione e torna: nessun guasto, nuovo
  // collegamento dopo circa 5 s, avvio rifatto (split spento) e frequenze di nuovo applicate.
  void server_drop_in_receive_reconnects_without_failure ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();
    auto const first_generation = harness.server ().connection_generation ();
    // IC8TEM-Claude (17/12, voce 485, IC8TEM: «Riconnette da solo»): la finestra sa che il collegamento e' giu' (avviso,
    // niente TX) e quando torna
    QSignalSpy link {&harness.rig (), &Transceiver::link_state_changed};

    QElapsedTimer elapsed;
    elapsed.start ();
    harness.server ().close_client ();
    QVERIFY (harness.server ().wait_for (
      [&harness, first_generation] {return harness.server ().connection_generation () > first_generation;},
      9000));
    QVERIFY2 (elapsed.elapsed () >= 4000, qPrintable (QString::number (elapsed.elapsed ())));
    auto const second_generation = harness.server ().connection_generation ();
    QVERIFY (harness.server ().wait_for (
      [&harness, second_generation]
      {
        for (auto const& m : harness.server ().messages (Direction::ClientToServer, QStringLiteral ("split_enable")))
          if (m.connection_generation == second_generation) return true;
        return false;
      }, 4000));
    QCOMPARE (harness.failure_count (), failure_cursor);
    QVERIFY2 (harness.server ().wait_for ([&link] {return link.size () >= 2;}, 4000), qPrintable (harness.diagnostics ()));
    QCOMPARE (link.size (), 2);
    QCOMPARE (link.at (0).at (0).toBool (), false);   // giu'
    QCOMPARE (link.at (0).at (1).toBool (), false);   // chiuso dal server, non per silenzio
    QCOMPARE (link.at (1).at (0).toBool (), true);    // tornato

    auto requested = state_from (harness);
    requested.frequency (14074125);
    auto const update_cursor = harness.set (requested, 52);
    QVERIFY2 (harness.wait_for_state (
      update_cursor, 52,
      [] (State const& state) {return state.frequency () == 14074125;}),
      qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.failure_count (), failure_cursor);
  }

  // IC8TEM-Claude (10/12, voce 120): il server TCI si chiude del tutto (programma SDR riavviato): il primo
  // tentativo dopo 5 s trova la porta chiusa, senza guasto; quando la porta riapre il collegamento torna
  // da solo, con l'avvio rifatto e la frequenza dell'operatore.
  void server_restart_reconnects_after_refused_attempts ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();
    auto& server = harness.server ();
    auto const port = server.port ();
    auto const first_generation = server.connection_generation ();
    auto requested = state_from (harness);
    requested.frequency (14074175);
    auto cursor = harness.set (requested, 53);
    QVERIFY2 (harness.wait_for_state (cursor, 53, [] (State const& state) {return state.frequency () == 14074175;}),
              qPrintable (harness.diagnostics ()));

    QElapsedTimer down;
    down.start ();
    server.close ();   // client chiuso e porta chiusa
    QVERIFY (!server.wait_for ([&server, first_generation] {
        return server.connection_generation () > first_generation;}, 6500));
    QCOMPARE (harness.failure_count (), failure_cursor);
    QVERIFY (server.listen (port));
    QVERIFY2 (server.wait_for ([&server, first_generation] {
        return server.connection_generation () > first_generation;}, 7000),
              qPrintable (harness.diagnostics ()));
    // primo tentativo dopo 5 s (su Windows un tentativo verso la porta chiusa resta in corso ~2 s: puo'
    // riuscire appena la porta riapre, oppure riesce il tentativo dopo).
    // IC8TEM-Claude (10/12, voce 120): non «>= 6500». L'attesa di wait_for usa un QTimer «coarse» che su
    // Windows puo' scadere fino al 5 % prima (~6175 ms): sotto carico la prova falliva 1 volta su 24
    // (3 copie x 8). Qui conta che il collegamento non torni prima dell'intervallo di 5 s.
    QVERIFY2 (down.elapsed () >= 5000, qPrintable (QString::number (down.elapsed ())));
    auto const second_generation = server.connection_generation ();
    QVERIFY2 (server.wait_for ([&server, second_generation] {
        for (auto const& m : server.messages (Direction::ClientToServer, QStringLiteral ("vfo")))
          if (m.connection_generation == second_generation && has_args (m, {"0", "0", "14074175"})) return true;
        return false;
      }, 4000), qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.failure_count (), failure_cursor);

    requested = state_from (harness);
    requested.frequency (14074225);
    cursor = harness.set (requested, 54);
    QVERIFY2 (harness.wait_for_state (cursor, 54, [] (State const& state) {return state.frequency () == 14074225;}),
              qPrintable (harness.diagnostics ()));
    QCOMPARE (harness.failure_count (), failure_cursor);
  }

  void in_flight_disconnect_is_bounded ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();

    harness.set_command_handler (
      [&harness] (QString const& verb, QStringList const& args, int)
      {
        if (verb != QStringLiteral ("vfo")
            || args != QStringList {"0", "0", "14074150"}) return false;
        QTimer::singleShot (0, &harness.server (),
                            [&harness] {harness.server ().close_client ();});
        return true;
      });
    auto requested = state_from (harness);
    requested.frequency (14074150);

    QElapsedTimer deadline;
    deadline.start ();
    harness.set (requested, 42);
    QVERIFY (harness.server ().wait_for (
      [&harness] {return harness.server ().client_disconnected ();}, 1000));

    harness.set_command_handler ({});
    QVERIFY2 (harness.stop (), qPrintable (harness.diagnostics ()));
    QVERIFY (deadline.elapsed () < 8000);
    QVERIFY (harness.failure_count () - failure_cursor <= 1);
  }

  void unexpected_stale_and_duplicate_messages_leave_coherent_state ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();

    Frequency constexpr target {14074200};
    auto const operation_start = harness.server ().transcript ().size ();
    bool injected {false};
    harness.set_command_handler (
      [&harness, &injected] (QString const& verb, QStringList const& args, int)
      {
        if (injected || verb != QStringLiteral ("vfo")
            || args != QStringList {"0", "0", "14074200"}) return false;
        injected = true;
        harness.server ().send_text (
          QStringLiteral ("unexpected:payload;vfo:1,0,not-a-frequency"));
        harness.server ().send_text_later (QStringLiteral ("vfo:0,0,14074199"), 10);
        harness.server ().send_text_later (
          QStringLiteral ("vfo:0,0,14074200;vfo:0,0,14074200"), 25);
        return true;
      });
    auto requested = state_from (harness);
    requested.frequency (target);
    harness.set (requested, 50);

    QVERIFY (harness.server ().wait_for (
      [&harness]
      {
        int correct_acks {0};
        for (auto const& message : harness.server ().messages (
               Direction::ServerToClient, QStringLiteral ("vfo")))
          {
            if (has_args (message, {"0", "0", "14074200"})) ++correct_acks;
          }
        return correct_acks == 2;
      }, 1000));
    QCOMPARE (harness.failure_count (), failure_cursor);
    QVERIFY (harness.wait_for_current_state (
      [] (State const& state) {return state.frequency () == target;}));
    QCOMPARE (harness.state ().frequency (), target);

    int requested_attempts {0};
    for (auto const& message : harness.server ().messages (
           Direction::ClientToServer, QStringLiteral ("vfo")))
      {
        if (message.ordinal >= static_cast<quint64> (operation_start)
            && has_args (message, {"0", "0", "14074200"}))
          {
            ++requested_attempts;
          }
      }
    QVERIFY (requested_attempts >= 1);
  }

  void reentrant_duplicate_request_is_bounded_and_coherent ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();

    Frequency constexpr target {14074250};
    auto requested = state_from (harness);
    requested.frequency (target);
    bool reentered {false};
    harness.set_command_handler (
      [&harness, &reentered, requested] (QString const& verb,
                                        QStringList const& args, int)
      {
        if (reentered || verb != QStringLiteral ("vfo")
            || args != QStringList {"0", "0", "14074250"}) return false;
        reentered = true;
        harness.schedule_set (requested, 61);
        harness.server ().send_text_later (QStringLiteral ("vfo:0,0,14074250"), 25);
        return true;
      });

    auto const reentrant_cursor = harness.observation_count ();
    harness.set_now (requested, 60);
    QCOMPARE (harness.failure_count (), failure_cursor);
    QCOMPARE (harness.state ().frequency (), target);
    QVERIFY (reentered);
    QVERIFY2 (harness.observed_state_since (
      reentrant_cursor, 61,
      [] (State const& state) {return state.frequency () == target;}),
      qPrintable (harness.diagnostics ()));
  }

  void reentrant_superseding_request_remains_recoverable ()
  {
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    auto const failure_cursor = harness.failure_count ();

    Frequency constexpr first_target {14074300};
    Frequency constexpr latest_target {14074350};
    auto first = state_from (harness);
    first.frequency (first_target);
    auto latest = first;
    latest.frequency (latest_target);
    bool reentered {false};
    harness.set_command_handler (
      [&harness, &reentered, latest] (QString const& verb,
                                     QStringList const& args, int)
      {
        if (reentered || verb != QStringLiteral ("vfo")
            || args != QStringList {"0", "0", "14074300"}) return false;
        reentered = true;
        harness.schedule_set (latest, 71);
        harness.server ().send_text_later (QStringLiteral ("vfo:0,0,14074300"), 25);
        return true;
      });

    auto const reentrant_cursor = harness.observation_count ();
    harness.set_now (first, 70);
    auto const settled = harness.state ().frequency ();
    QVERIFY (settled == first_target || settled == latest_target);
    QCOMPARE (harness.failure_count (), failure_cursor);
    QVERIFY2 (harness.observed_state_since (
      reentrant_cursor, 71,
      [] (State const&) {return true;}),
      qPrintable (harness.diagnostics ()));

    harness.set_now (latest, 72);
    QCOMPARE (harness.failure_count (), failure_cursor);
    QCOMPARE (harness.state ().frequency (), latest_target);
    QVERIFY (reentered);
  }

  void frequency_contract_requires_matching_vfo_evidence ()
  {
    using namespace RigFrequency;
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    QSignalSpy results {&harness.rig (), &Transceiver::frequency_result};
    QSignalSpy evidence {&harness.rig (), &Transceiver::frequency_observation};
    harness.set_command_handler (
      [&harness] (QString const& verb, QStringList const& args, int)
      {
        if (verb != QStringLiteral ("vfo")
            || args != QStringList {"0", "0", "14074400"}) return false;
        harness.server ().send_text (QStringLiteral ("vfo:0,0,14074399"));
        harness.server ().send_text_later (QStringLiteral ("vfo:0,0,14074400"), 10);
        return true;
      });
    auto state = state_from (harness);
    state.frequency (14074400);
    state.frequency_request ({7, 500, Path::Rx, 14074400});
    harness.set_now (state, 25);
    QVERIFY (results.size () >= 2);
    auto result = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (result.request.generation, quint64 {7});
    QCOMPARE (result.request.id, quint64 {500});
    QCOMPARE (result.outcome, Outcome::Established);
    QCOMPARE (result.basis, Basis::Readback);
    QCOMPARE (result.applied, Frequency {14074400});
    QVERIFY (evidence.size () >= 2);
    for (auto const& arguments : results)
      {
        result = qvariant_cast<Result> (arguments.at (0));
        if (result.outcome == Outcome::Established)
          QCOMPARE (result.applied, Frequency {14074400});
      }
  }

  void nearby_unacknowledged_frequency_is_a_failed_operation ()
  {
    using namespace RigFrequency;
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    QSignalSpy results {&harness.rig (), &Transceiver::frequency_result};
    harness.set_command_handler (
      [&harness] (QString const& verb, QStringList const& args, int)
      {
        if (verb != QStringLiteral ("vfo")
            || args != QStringList {"0", "0", "14074450"}) return false;
        harness.server ().send_text (QStringLiteral ("vfo:0,0,14074449"));
        return true;
      });
    auto state = state_from (harness);
    state.frequency (14074450);
    state.frequency_request ({8, 501, Path::Rx, 14074450});
    harness.set_now (state, 26);
    QVERIFY (results.size () >= 2);
    auto const result = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (result.request.id, quint64 {501});
    QCOMPARE (result.outcome, Outcome::Failed);
    for (auto const& arguments : results)
      QVERIFY (qvariant_cast<Result> (arguments.at (0)).outcome != Outcome::Established);
  }

  void repeated_mismatched_tx_reports_cannot_extend_the_deadline ()
  {
    using namespace RigFrequency;
    RigHarness harness;
    QVERIFY (harness.listen ());
    QVERIFY2 (harness.start (), qPrintable (harness.diagnostics ()));
    QSignalSpy results {&harness.rig (), &Transceiver::frequency_result};
    struct WaitObservation
    {
      bool first_timeout {false};
      bool completed {false};
      bool observed {false};
      bool within_remaining_budget {false};
    };
    auto const wait = std::make_shared<WaitObservation> ();
    connect (&harness.rig (), &Transceiver::frequency_result, &harness.server (),
      [wait] (Result const& result)
      {
        if (result.request.id == 502 && result.outcome == Outcome::Failed)
          wait->completed = true;
      });
    int mismatches_processed = 0;
    bool initial_wait_within_budget = false;
    harness.set_command_handler (
      [&harness, &mismatches_processed, &initial_wait_within_budget, wait] (QString const& verb, QStringList const& args, int)
      {
        if (verb != QStringLiteral ("vfo")
            || args != QStringList {"0", "1", "14074500"}) return false;
        auto& rig = static_cast<TCITransceiver&> (harness.rig ());
        auto * timer = rig.tci_timer2_;
        initial_wait_within_budget = timer->isActive ()
          && timer->interval () > 0 && timer->interval () <= 1000;
        if (!initial_wait_within_budget) return true;
        // An early wakeup must retain the operation's absolute deadline.
        timer->setInterval (250);
        auto * context = &harness.server ();
        connect (timer, &QTimer::timeout, context,
          [wait, context, timer = QPointer<QTimer> {timer}]
          {
            if (wait->first_timeout) return;
            wait->first_timeout = true;
            QTimer::singleShot (0, context, [wait, timer]
              {
                // Observe after the nested wait has either rearmed or completed.
                wait->within_remaining_budget = wait->completed
                  || (timer && timer->isActive () && timer->interval () > 0
                      && timer->interval () <= 900);
                wait->observed = true;
              });
          });
        auto const timer_id = timer->timerId ();
        auto const interval = timer->interval ();
        for (int i = 0; i < 30; ++i)
          {
            if (!QMetaObject::invokeMethod (&rig, "onMessageReceived", Qt::DirectConnection,
                  Q_ARG (QString, QStringLiteral ("vfo:0,1,14074499")))) return true;
            if (!timer->isActive () || timer->timerId () != timer_id
                || timer->interval () != interval) return true;
            ++mismatches_processed;
          }
        return true;
      });
    auto state = state_from (harness);
    state.tx_frequency (14074500);
    state.split (true);
    state.frequency_request ({9, 502, Path::Tx, 14074500});
    harness.set_now (state, 27);
    QVERIFY (initial_wait_within_budget);
    QCOMPARE (mismatches_processed, 30);
    QTRY_VERIFY_WITH_TIMEOUT (wait->observed, 10000);
    QVERIFY (wait->within_remaining_budget);
    QVERIFY (results.size () >= 2);
    auto const result = qvariant_cast<Result> (results.last ().at (0));
    QCOMPARE (result.request.id, quint64 {502});
    QCOMPARE (result.outcome, Outcome::Failed);
  }
};

QTEST_GUILESS_MAIN (TestTciTransceiverCharacterization)

#include "test_tci_transceiver_characterization.moc"
