#include "wsjtx_config.h"

#include <algorithm>
#include <cstdio>
#include <cmath>
#include <memory>
#include <vector>

#include <hamlib/rig.h>
#ifndef HAMLIB_STATE
#include <hamlib/rig_state.h>
#endif
#include <QDir>
#include <QFile>
#include <QStringList>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include "Transceiver/HamlibTransceiver.hpp"
#include "Transceiver/NbmCatTiming.hpp"      // voce 556
#include "Transceiver/HamlibMode.hpp"
#include "Transceiver/NbmRfPowerLevel.hpp"   // voce 504
#include "widgets/itoneAndicw.h"

// The transceiver factory links TCI's references to application-owned DSP data.
int volatile itone[MAX_NUM_SYMBOLS] {};
float gran () { return 0.0f; }

namespace
{
  class RigFixture
  {
  public:
    explicit RigFixture (vfo_t receive_vfo, bool main_sub = false, bool single_vfo_addressing = false,
                         int quantum = 1, bool rounded = false, int backend = RIG_DUMMY)   // backend: voce 557
      : rx_vfo {receive_vfo}
      , tx_vfo {main_sub ? RIG_VFO_SUB : receive_vfo == RIG_VFO_A ? RIG_VFO_B : RIG_VFO_A}
      , vfos {main_sub ? RIG_VFO_MAIN | RIG_VFO_SUB : RIG_VFO_A | RIG_VFO_B}
      , quantum {quantum}
      , rounded {rounded}
    {
      active = this;
      auto dummy = std::unique_ptr<RIG, decltype (&rig_cleanup)> {rig_init (RIG_MODEL_DUMMY), rig_cleanup};
      if (!dummy) return;
      std::vector<rig_model_t> occupied_buckets;
      rig_list_foreach ([] (rig_caps const * existing, rig_ptr_t context)
                        {
                          static_cast<std::vector<rig_model_t> *> (context)
                            ->push_back (existing->rig_model % 65535);
                          return 1;
                        }, &occupied_buckets);
      // Empty buckets avoid Hamlib 4.7.2's fatal collisions and remain valid with newer registries.
      for (int index = MAX_MODELS_PER_BACKEND - 1; index > 0; --index)
        {
          auto const candidate = RIG_MAKE_MODEL (backend, index);
          if (std::find (occupied_buckets.begin (), occupied_buckets.end (), candidate % 65535)
              == occupied_buckets.end ())
            {
              model = candidate;
              break;
            }
        }
      if (!model) return;
      original = *dummy->caps;
      caps = original;
      caps.rig_model = model;
      caps.model_name = "WSJT-X split-mode test";
      // The constructor accepts network rigs; Dummy initializes an in-memory port.
      caps.port_type = RIG_PORT_NETWORK;
      caps.rig_init = [] (RIG * rig)
        {
          auto& self = *active;
          auto rc = self.original.rig_init (rig);
          if (RIG_OK != rc) return rc;
          self.rig = rig;
          HAMLIB_STATE (rig)->vfo_list = self.vfos;
          rc = rig_set_conf (rig, rig_token_lookup (rig, "rig_pathname"), "");
          if (RIG_OK != rc) return rc;
          rc = rig_set_conf (rig, rig_token_lookup (rig, "poll_interval"), "0");
          if (RIG_OK != rc) return rc;
          return self.original.set_vfo (rig, self.rx_vfo);
        };
      caps.set_mode = [] (RIG * rig, vfo_t vfo, rmode_t mode, pbwidth_t width)
        {
          active->mode_targets.push_back (vfo);
          if (active->reject_tx_mode && vfo == active->tx_vfo) return -RIG_EIO;
          return active->original.set_mode (rig, vfo, mode, width);
        };
      caps.get_mode = [] (RIG * rig, vfo_t vfo, rmode_t * mode, pbwidth_t * width)
        {
          active->mode_queries.push_back (vfo);
          return active->original.get_mode (rig, vfo, mode, width);
        };
      caps.set_freq = [] (RIG * rig, vfo_t vfo, freq_t frequency)
        {
          active->frequency_targets.push_back (vfo);
          if (active->quantum > 1)
            frequency = std::floor ((frequency + (active->rounded ? active->quantum / 2. : 0.))
                                    / active->quantum) * active->quantum;
          return active->original.set_freq (rig, vfo, frequency);
        };
      caps.get_vfo = [] (RIG * rig, vfo_t * vfo)
        {
          ++active->vfo_queries;
          return active->original.get_vfo (rig, vfo);
        };
      if (single_vfo_addressing) caps.get_vfo = nullptr;
      caps.set_ptt = [] (RIG * rig, vfo_t vfo, ptt_t ptt)
        {
          if (RIG_PTT_OFF != ptt)
            {
              pbwidth_t width;
              active->mode_at_ptt_result = active->original.get_mode (rig, active->tx_vfo,
                                                                     &active->mode_at_ptt, &width);
              ++active->ptt_on_count;
            }
          return active->original.set_ptt (rig, vfo, ptt);
        };
      // voce 413: ogni accensione o spegnimento chiesto alla radio finta
      caps.set_powerstat = [] (RIG * rig, powerstat_t status)
        {
          active->power_writes.push_back (status);
          return active->original.set_powerstat ? active->original.set_powerstat (rig, status) : RIG_OK;
        };
      registered = RIG_OK == rig_register (&caps);
    }

    ~RigFixture ()
    {
      // Hamlib workers must finish before their capabilities and callback context die.
      if (transceiver) transceiver->stop ();
      transceiver.reset ();
      if (registered) rig_unregister (model);
      active = nullptr;
    }

    void start (bool read_meters = false, int extra_bits = 0)
    {
      TransceiverFactory::ParameterPack parameters {};
      parameters.ptt_type = TransceiverFactory::PTT_method_CAT;
      parameters.split_mode = TransceiverFactory::split_mode_rig;
      if (read_meters) parameters.poll_interval |= do__pwr;
      parameters.poll_interval |= extra_bits;   // voce 413: rig__power
      transceiver.reset (new HamlibTransceiver {&logger, model, parameters});
      QObject::connect (transceiver.get (), &Transceiver::failure,
                        [&] (QString const& message) { failure = message; });
      QObject::connect (transceiver.get (), &Transceiver::update,
                        [&] (Transceiver::TransceiverState const& value, unsigned) { state = value; });
      QObject::connect (transceiver.get (), &Transceiver::resolution,
                        [&] (int value) { negotiated_resolution = value; });
      transceiver->start (1);
    }

    void establish_split ()
    {
      state.online (true);
      state.frequency (14074000);
      state.mode (Transceiver::USB);
      transceiver->set (state, 2);
      state.tx_frequency (14075000);
      state.split (true);
      transceiver->set (state, 3);
      mode_targets.clear ();
      vfo_queries = 0;
    }

    static RigFixture * active;
    rig_model_t model = 0;
    vfo_t rx_vfo;
    vfo_t tx_vfo;
    vfo_t vfos;
    int quantum;
    bool rounded;
    int negotiated_resolution = 0;
    bool reject_tx_mode = false;
    bool registered = false;
    RIG * rig = nullptr;
    rig_caps original {};
    rig_caps caps {};
    Transceiver::logger_type logger;
    std::unique_ptr<HamlibTransceiver> transceiver;
    Transceiver::TransceiverState state;
    QString failure;
    std::vector<vfo_t> mode_targets;
    std::vector<vfo_t> mode_queries;
    std::vector<vfo_t> frequency_targets;
    std::vector<setting_t> level_queries;
    int wattmeter_result = RIG_OK;
    float rf_power = 0.75f;               // voce 47: RIG_LEVEL_RFPOWER della radio finta
    std::vector<float> rf_power_writes;   // voce 47: ogni rig_set_level RFPOWER ricevuto
    std::vector<powerstat_t> power_writes;   // voce 413: ogni rig_set_powerstat ricevuto
    std::vector<float> agc_times;         // voce 557
    int vfo_queries = 0;
    int ptt_on_count = 0;
    int mode_at_ptt_result = -RIG_EIO;
    rmode_t mode_at_ptt = RIG_MODE_NONE;
  };

  RigFixture * RigFixture::active = nullptr;
}

class TestHamlibTransceiver : public QObject
{
  Q_OBJECT

private:
  QTemporaryDir directory_;
  QString previous_directory_;

  Q_SLOT void initTestCase ()
  {
    QVERIFY (directory_.isValid ());
    previous_directory_ = QDir::currentPath ();
    QVERIFY (QDir::setCurrent (directory_.path ()));
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X tests");
    QCoreApplication::setApplicationName (QDir {directory_.path ()}.dirName ());
    rig_set_debug (RIG_DEBUG_NONE);
  }

  Q_SLOT void cleanupTestCase ()
  {
    QVERIFY (QDir::setCurrent (previous_directory_));
  }

  Q_SLOT void transmitPowerRequiresWattmeter_data ()
  {
    QTest::addColumn<bool> ("wattmeter");
    QTest::addColumn<bool> ("read_meters");
    QTest::newRow ("power-setting-only") << false << true;
    QTest::newRow ("wattmeter") << true << true;
    QTest::newRow ("meters-disabled") << true << false;
  }

  Q_SLOT void transmitPowerRequiresWattmeter ()
  {
    QFETCH (bool, wattmeter);
    QFETCH (bool, read_meters);
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.caps.has_get_level = RIG_LEVEL_RFPOWER | RIG_LEVEL_SWR
      | (wattmeter ? RIG_LEVEL_RFPOWER_METER_WATTS : 0);
    fixture.caps.get_level = [] (RIG * rig, vfo_t vfo, setting_t level, value_t * value) -> int
      {
        auto& self = *RigFixture::active;
        self.level_queries.push_back (level);
        if (level == RIG_LEVEL_RFPOWER)
          {
            value->f = 0.75f;
            return RIG_OK;
          }
        if (level == RIG_LEVEL_RFPOWER_METER_WATTS)
          {
            value->f = 12.5f;
            return self.wattmeter_result;
          }
        if (level == RIG_LEVEL_SWR)
          {
            value->f = 1.25f;
            return RIG_OK;
          }
        return self.original.get_level (rig, vfo, level, value);
      };
    fixture.start (read_meters);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.establish_split ();
    fixture.state.ptt (true);
    fixture.transceiver->set (fixture.state, 4);
    for (int poll = 0; poll != 3; ++poll)
      QVERIFY (QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection));
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.state.power (), wattmeter && read_meters ? 12500u : 0u);
    QCOMPARE (fixture.state.swr (), read_meters ? 125u : 0u);
    QVERIFY (std::find (fixture.level_queries.begin (), fixture.level_queries.end (), RIG_LEVEL_RFPOWER)
             == fixture.level_queries.end ());
    QCOMPARE (std::find (fixture.level_queries.begin (), fixture.level_queries.end (), RIG_LEVEL_RFPOWER_METER_WATTS)
              != fixture.level_queries.end (), wattmeter && read_meters);

    fixture.wattmeter_result = -RIG_EIO;
    for (int poll = 0; poll != 3; ++poll)
      QVERIFY (QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection));
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.state.power (), 0u);
    QCOMPARE (fixture.state.swr (), read_meters ? 125u : 0u);
    QVERIFY (std::find (fixture.level_queries.begin (), fixture.level_queries.end (), RIG_LEVEL_RFPOWER)
             == fixture.level_queries.end ());

    fixture.state.ptt (false);
    fixture.transceiver->set (fixture.state, 5);
    for (int poll = 0; poll != 3; ++poll)
      QVERIFY (QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection));
    QCOMPARE (fixture.state.power (), 0u);
    QCOMPARE (fixture.state.swr (), 0u);
  }

  // NBMODES (voce 47): potenza RF via CAT con la radio finta di Hamlib (nessuna radio vera, nessun PTT).
  // Si legge solo su richiesta, si scrive solo con set_rf_power; senza RIG_LEVEL_RFPOWER il cursore sparisce.
  Q_SLOT void rfPowerIsReadAndWrittenOnlyOnRequest_data ()
  {
    QTest::addColumn<bool> ("settable");
    QTest::newRow ("rfpower") << true;
    QTest::newRow ("no-rfpower-set") << false;
  }

  Q_SLOT void rfPowerIsReadAndWrittenOnlyOnRequest ()
  {
    QFETCH (bool, settable);
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.caps.has_get_level = RIG_LEVEL_RFPOWER;
    fixture.caps.has_set_level = settable ? RIG_LEVEL_RFPOWER : RIG_LEVEL_NONE;
    fixture.caps.get_level = [] (RIG * rig, vfo_t vfo, setting_t level, value_t * value) -> int
      {
        auto& self = *RigFixture::active;
        self.level_queries.push_back (level);
        if (level == RIG_LEVEL_RFPOWER)
          {
            value->f = self.rf_power;
            return RIG_OK;
          }
        return self.original.get_level (rig, vfo, level, value);
      };
    fixture.caps.set_level = [] (RIG * rig, vfo_t vfo, setting_t level, value_t value) -> int
      {
        auto& self = *RigFixture::active;
        if (level == RIG_LEVEL_RFPOWER)
          {
            self.rf_power_writes.push_back (value.f);
            self.rf_power = value.f;
            return RIG_OK;
          }
        return self.original.set_level (rig, vfo, level, value);
      };
    QVector<QPair<bool, int>> levels;
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QObject::connect (fixture.transceiver.get (), &Transceiver::rf_power_level,
                      [&] (bool available, int percent) { levels.append ({available, percent}); });
    fixture.establish_split ();
    for (int poll = 0; poll != 3; ++poll)
      QVERIFY (QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection));
    // aprire la radio e interrogarla non tocca mai la potenza
    QVERIFY (fixture.rf_power_writes.empty ());
    QVERIFY (std::find (fixture.level_queries.begin (), fixture.level_queries.end (), RIG_LEVEL_RFPOWER)
             == fixture.level_queries.end ());
    QVERIFY (levels.isEmpty ());

    static_cast<Transceiver *> (fixture.transceiver.get ())->query_rf_power ();
    QCOMPARE (levels.size (), 1);
    QCOMPARE (levels.last ().first, settable);
    // IC8TEM-Claude (18/12, voce 504): radio aperta senza set RFPOWER = scritta «Potenza: dalla radio» (non 0)
    QCOMPARE (levels.last ().second, settable ? 75 : nbm::rfpower::kRfPowerFixedOnRig);
    QVERIFY (fixture.rf_power_writes.empty ());

    static_cast<Transceiver *> (fixture.transceiver.get ())->set_rf_power (40);
    QCOMPARE (levels.last ().first, settable);
    if (settable)
      {
        QCOMPARE (fixture.rf_power_writes.size (), std::size_t {1});
        QCOMPARE (fixture.rf_power_writes.front (), 0.40f);
        QCOMPARE (levels.last ().second, 40);
        static_cast<Transceiver *> (fixture.transceiver.get ())->set_rf_power (250);   // fuori scala: si ferma a 100 %
        QCOMPARE (fixture.rf_power_writes.back (), 1.0f);
        QCOMPARE (levels.last ().second, 100);
      }
    else
      QVERIFY (fixture.rf_power_writes.empty ());
    QCOMPARE (fixture.ptt_on_count, 0);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
  }

  Q_SLOT void quantizedReadbackUsesNegotiatedResolution_data ()
  {
    QTest::addColumn<int> ("quantum");
    QTest::addColumn<bool> ("rounded");
    QTest::addColumn<int> ("code");
    QTest::newRow ("resolution0") << 1 << false << 0;
    for (auto quantum : {10, 20, 100})
      for (auto rounded : {false, true})
        {
          auto const code = (quantum == 10 ? 1 : quantum == 20 ? 2 : 3) * (rounded ? 1 : -1);
          QTest::newRow (qPrintable (QString {"resolution%1"}.arg (code))) << quantum << rounded << code;
        }
  }

  Q_SLOT void quantizedReadbackUsesNegotiatedResolution ()
  {
    QFETCH (int, quantum);
    QFETCH (bool, rounded);
    QFETCH (int, code);
    RigFixture fixture {RIG_VFO_A, false, false, quantum, rounded};
    QVERIFY (fixture.registered);
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.negotiated_resolution, code);
    fixture.establish_split ();
#if HAVE_HAMLIB_CACHING
    QCOMPARE (rig_set_cache_timeout_ms (fixture.rig, HAMLIB_CACHE_ALL, 0), RIG_OK);
#elif HAVE_HAMLIB_OLD_CACHING
    QCOMPARE (rig_set_cache_timeout_ms (fixture.rig, CACHE_ALL, 0), RIG_OK);
#endif
    auto const target = Radio::Frequency {144200003};
    fixture.state.frequency (target);
    fixture.state.frequency_request ({1, 101, RigFrequency::Path::Rx, target});
    QSignalSpy results {fixture.transceiver.get (), &Transceiver::frequency_result};
    fixture.transceiver->set (fixture.state, 4);
    QVERIFY (!results.isEmpty ());
    QCOMPARE (qvariant_cast<RigFrequency::Result> (results.last ().at (0)).outcome,
              RigFrequency::Outcome::Pending);
    auto const applied = quantum == 1 ? target : Radio::Frequency {144200000};
    for (int i = 0; i < 3; ++i)
      QVERIFY (QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection));
    bool established = false;
    for (auto const& arguments : results)
      {
        auto const result = qvariant_cast<RigFrequency::Result> (arguments.at (0));
        if (result.request.id != 101) continue;
        QVERIFY (result.outcome != RigFrequency::Outcome::Failed);
        QCOMPARE (result.request.target, target);
        if (result.outcome == RigFrequency::Outcome::Established)
          {
            QCOMPARE (result.basis, RigFrequency::Basis::Readback);
            QCOMPARE (result.applied, applied);
            established = true;
          }
      }
    QVERIFY (established);
    QCOMPARE (fixture.state.frequency (), applied);
  }

  // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): col Sub scelto sul frontale si leggono e si scrivono frequenza e modo
  // del Main, la banda che trasmette
  Q_SLOT void icomMainIsReadWithTheSubSelected ()
  {
    RigFixture fixture {RIG_VFO_MAIN, true, false, 1, false, RIG_ICOM};
    QVERIFY (fixture.registered);
    fixture.caps.targetable_vfo = RIG_TARGETABLE_FREQ | RIG_TARGETABLE_MODE;
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.state.online (true);
    fixture.state.frequency (14074000);
    fixture.state.mode (Transceiver::USB);
    fixture.transceiver->set (fixture.state, 2);
    QCOMPARE (rig_set_vfo (fixture.rig, RIG_VFO_SUB), RIG_OK);
    QCOMPARE (rig_set_freq (fixture.rig, RIG_VFO_SUB, 7100000), RIG_OK);
    for (int poll = 0; poll != 3; ++poll)
      QVERIFY (QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection));
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.state.frequency (), Transceiver::Frequency {14074000});
    fixture.frequency_targets.clear ();
    fixture.state.frequency (14080000);
    fixture.state.mode (Transceiver::DIG_U);      // col cambio di modo la frequenza si scrive due volte
    fixture.transceiver->set (fixture.state, 3);
    for (int poll = 0; poll != 6; ++poll)
      QVERIFY (QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection));
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QVERIFY (fixture.frequency_targets.size () >= 2);
    for (auto vfo : fixture.frequency_targets) QCOMPARE (int (vfo), int {RIG_VFO_MAIN});
    freq_t sub {0};
    QCOMPARE (rig_get_freq (fixture.rig, RIG_VFO_SUB, &sub), RIG_OK);
    QCOMPARE (sub, freq_t {7100000});
  }

  // voce 557: filtro largo tornando in DATA da CW o RTTY, solo sull'IC-7610
  Q_SLOT void ic7610TakesTheWideFilterComingFromCw ()
  {
    QCOMPARE (HamlibMode::data_width (RIG_MODEL_IC7610, RIG_MODE_PKTUSB, RIG_MODE_CW), pbwidth_t {1});
    QCOMPARE (HamlibMode::data_width (RIG_MODEL_IC7610, RIG_MODE_PKTUSB, RIG_MODE_USB), pbwidth_t {RIG_PASSBAND_NOCHANGE});
    QCOMPARE (HamlibMode::data_width (RIG_MODEL_IC7610, RIG_MODE_USB, RIG_MODE_CW), pbwidth_t {RIG_PASSBAND_NOCHANGE});
    QCOMPARE (HamlibMode::data_width (RIG_MODEL_IC9700, RIG_MODE_PKTUSB, RIG_MODE_CW), pbwidth_t {RIG_PASSBAND_NOCHANGE});
    QCOMPARE (HamlibMode::data_width (RIG_MODEL_FTDX10, RIG_MODE_PKTUSB, RIG_MODE_CW), pbwidth_t {RIG_PASSBAND_NOCHANGE});
  }

  // voce 557: AGC spento anche se la radio non ha OFF fra i livelli di AGC (IC-7610). L'#ifdef sta dentro: attorno allo
  // slot, moc senza le intestazioni di Hamlib lo toglieva e la prova saltava in silenzio
  Q_SLOT void agcOffFallsBackToTheTimeConstant ()
  {
#ifdef RIG_LEVEL_AGC_TIME
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.caps.has_set_level = RIG_LEVEL_AGC | RIG_LEVEL_AGC_TIME;
    fixture.caps.set_level = [] (RIG *, vfo_t, setting_t level, value_t value) -> int
      {
        if (RIG_LEVEL_AGC == level) return RIG_AGC_OFF == value.i ? -RIG_EINVAL : RIG_OK;
        if (RIG_LEVEL_AGC_TIME == level) RigFixture::active->agc_times.push_back (value.f);
        return RIG_OK;
      };
    fixture.start ();
    static_cast<Transceiver &> (*fixture.transceiver).set_agc_off ();   // come la chiama Configuration
    QCOMPARE (fixture.agc_times.size (), std::size_t {1});
    QCOMPARE (fixture.agc_times.front (), 0.f);
#else
    QSKIP ("Hamlib without RIG_LEVEL_AGC_TIME");
#endif
  }

  Q_SLOT void splitModeIsEstablishedBeforePtt_data ()
  {
    QTest::addColumn<int> ("receive_vfo");
    QTest::addColumn<bool> ("main_sub");
    QTest::newRow ("A-receives-B-transmits") << int {RIG_VFO_A} << false;
    QTest::newRow ("B-receives-A-transmits") << int {RIG_VFO_B} << false;
    QTest::newRow ("MAIN-receives-SUB-transmits") << int {RIG_VFO_MAIN} << true;
  }

  Q_SLOT void splitModeIsEstablishedBeforePtt ()
  {
    QFETCH (int, receive_vfo);
    QFETCH (bool, main_sub);
    RigFixture fixture {vfo_t (receive_vfo), main_sub};
    QVERIFY (fixture.registered);
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.establish_split ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QVERIFY (fixture.state.split ());

    fixture.state.mode (Transceiver::DIG_U);
    fixture.state.ptt (true);
    fixture.transceiver->set (fixture.state, 4);

    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.ptt_on_count, 1);
    QCOMPARE (fixture.mode_at_ptt_result, RIG_OK);
    QCOMPARE (fixture.mode_at_ptt, rmode_t {RIG_MODE_PKTUSB});
    QVERIFY (std::find (fixture.mode_targets.begin (), fixture.mode_targets.end (), fixture.tx_vfo)
             != fixture.mode_targets.end ());
  }

  Q_SLOT void receiveVfoChangeRefreshesRolesBeforePtt ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.start ();
    fixture.establish_split ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (rig_set_vfo (fixture.rig, RIG_VFO_B), RIG_OK);
    QCOMPARE (rig_set_split_vfo (fixture.rig, RIG_VFO_B, RIG_SPLIT_ON, RIG_VFO_A), RIG_OK);
    fixture.tx_vfo = RIG_VFO_A;

    fixture.state.mode (Transceiver::DIG_U);
    fixture.state.ptt (true);
    fixture.transceiver->set (fixture.state, 4);

    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.ptt_on_count, 1);
    QCOMPARE (fixture.mode_at_ptt_result, RIG_OK);
    QCOMPARE (fixture.mode_at_ptt, rmode_t {RIG_MODE_PKTUSB});
  }

  Q_SLOT void splitTransmitKeepsEstablishedRoles ()
  {
    RigFixture fixture {RIG_VFO_B};
    QVERIFY (fixture.registered);
    fixture.start ();
    fixture.establish_split ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.state.ptt (true);
    fixture.transceiver->set (fixture.state, 4);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    // Radios may report the active transmit VFO while keyed.
    QCOMPARE (rig_set_vfo (fixture.rig, RIG_VFO_A), RIG_OK);
#if HAVE_HAMLIB_CACHING
    QCOMPARE (rig_set_cache_timeout_ms (fixture.rig, HAMLIB_CACHE_ALL, 0), RIG_OK);
#elif HAVE_HAMLIB_OLD_CACHING
    QCOMPARE (rig_set_cache_timeout_ms (fixture.rig, CACHE_ALL, 0), RIG_OK);
#endif
    fixture.vfo_queries = 0;
    fixture.mode_queries.clear ();

    fixture.state.frequency (fixture.state.frequency () + 10);
    fixture.state.mode (Transceiver::DIG_U);
    fixture.transceiver->set (fixture.state, 5);

    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.vfo_queries, 0);
    QVERIFY (!fixture.mode_queries.empty ());
    QVERIFY (std::find (fixture.mode_queries.begin (), fixture.mode_queries.end (), RIG_VFO_B)
             == fixture.mode_queries.end ());
  }

  Q_SLOT void singleVfoRigIgnoresReceiveChangesDuringSplitTransmit ()
  {
    RigFixture fixture {RIG_VFO_A, false, true};
    QVERIFY (fixture.registered);
    fixture.start ();
    fixture.establish_split ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.state.ptt (true);
    fixture.transceiver->set (fixture.state, 4);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.ptt_on_count, 1);
    fixture.vfo_queries = 0;
    fixture.mode_queries.clear ();
    fixture.mode_targets.clear ();
    fixture.frequency_targets.clear ();

    fixture.state.frequency (fixture.state.frequency () + 10);
    fixture.state.mode (Transceiver::DIG_U);
    fixture.transceiver->set (fixture.state, 5);

    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.vfo_queries, 0);
    QVERIFY (fixture.mode_queries.empty ());
    QVERIFY (fixture.mode_targets.empty ());
    QVERIFY (fixture.frequency_targets.empty ());
  }

  Q_SLOT void transmitModeCorrectionRemainsBestEffort ()
  {
    RigFixture fixture {RIG_VFO_B};
    QVERIFY (fixture.registered);
    fixture.start ();
    fixture.establish_split ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.reject_tx_mode = true;

    fixture.state.mode (Transceiver::DIG_U);
    fixture.state.ptt (true);
    fixture.transceiver->set (fixture.state, 4);

    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QVERIFY (std::find (fixture.mode_targets.begin (), fixture.mode_targets.end (), fixture.tx_vfo)
             != fixture.mode_targets.end ());
    QCOMPARE (fixture.ptt_on_count, 1);
    QCOMPARE (fixture.mode_at_ptt_result, RIG_OK);
    QCOMPARE (fixture.mode_at_ptt, rmode_t {RIG_MODE_USB});
  }

  Q_SLOT void optionalAndCompatibleModesArePreserved_data ()
  {
    QTest::addColumn<rmode_t> ("backend_mode");
    QTest::addColumn<Transceiver::MODE> ("requested_mode");
    QTest::newRow ("mode-None") << rmode_t {RIG_MODE_USB} << Transceiver::UNK;
    QTest::newRow ("DATA1") << rmode_t {RIG_MODE_USBD1} << Transceiver::DIG_U;
    QTest::newRow ("DATA2") << rmode_t {RIG_MODE_USBD2} << Transceiver::DIG_U;
    QTest::newRow ("DATA3") << rmode_t {RIG_MODE_USBD3} << Transceiver::DIG_U;
  }

  Q_SLOT void receiveModeObservationAddsNoQueriesOrCorrectiveWrites ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
#if HAVE_HAMLIB_CACHING
    QCOMPARE (rig_set_cache_timeout_ms (fixture.rig, HAMLIB_CACHE_ALL, 0), RIG_OK);
#elif HAVE_HAMLIB_OLD_CACHING
    QCOMPARE (rig_set_cache_timeout_ms (fixture.rig, CACHE_ALL, 0), RIG_OK);
#endif
    QCOMPARE (fixture.original.set_mode (fixture.rig, fixture.rx_vfo,
                                         RIG_MODE_CW, RIG_PASSBAND_NORMAL), RIG_OK);
    fixture.mode_queries.clear ();
    fixture.mode_targets.clear ();
    fixture.vfo_queries = 0;
    QSignalSpy statuses {fixture.transceiver.get (), &Transceiver::mode_status};
    for (int poll = 0; poll != 3; ++poll)
      QVERIFY (QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout",
                                          Qt::DirectConnection));
    QCOMPARE (fixture.mode_queries.size (), std::size_t {3});
    QCOMPARE (fixture.vfo_queries, 3);
    QVERIFY (fixture.mode_targets.empty ());
    QCOMPARE (statuses.size (), 1);
    auto const observed = qvariant_cast<Transceiver::ModeStatus> (statuses.first ().at (0));
    QCOMPARE (observed.kind, Transceiver::ModeStatusKind::Observed);
    QCOMPARE (observed.mode, Transceiver::CW);

    auto correction = fixture.state;
    correction.frequency (correction.frequency () + 1);
    correction.mode (Transceiver::UNK);
    fixture.transceiver->set (correction, 2);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QVERIFY (fixture.mode_targets.empty ());
    QCOMPARE (fixture.mode_queries.size (), std::size_t {3});
    rmode_t mode;
    pbwidth_t width;
    QCOMPARE (fixture.original.get_mode (fixture.rig, fixture.rx_vfo, &mode, &width), RIG_OK);
    QCOMPARE (mode, rmode_t {RIG_MODE_CW});
  }

  Q_SLOT void pttPreparesTransmitModeAfterModePreservingCorrection ()
  {
    RigFixture fixture {RIG_VFO_B};
    QVERIFY (fixture.registered);
    fixture.start ();
    fixture.state.frequency (14074000);
    fixture.state.mode (Transceiver::DIG_U);
    fixture.transceiver->set (fixture.state, 2);
    fixture.state.tx_frequency (14075000);
    fixture.state.mode (Transceiver::UNK);
    fixture.transceiver->set (fixture.state, 3);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (rig_set_mode (fixture.rig, fixture.rx_vfo, RIG_MODE_USBD2, 1800), RIG_OK);
    QCOMPARE (rig_set_mode (fixture.rig, fixture.tx_vfo, RIG_MODE_CW, 500), RIG_OK);
    fixture.mode_targets.clear ();
    QSignalSpy statuses {fixture.transceiver.get (), &Transceiver::mode_status};
    fixture.state.mode (Transceiver::DIG_U);
    fixture.state.ptt (true);
    fixture.transceiver->set (fixture.state, 4);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.ptt_on_count, 1);
    QCOMPARE (fixture.mode_at_ptt_result, RIG_OK);
    QCOMPARE (fixture.mode_at_ptt, rmode_t {RIG_MODE_PKTUSB});
    rmode_t receive_mode;
    pbwidth_t width;
    QCOMPARE (fixture.original.get_mode (fixture.rig, fixture.rx_vfo, &receive_mode, &width), RIG_OK);
    QCOMPARE (receive_mode, rmode_t {RIG_MODE_USBD2});
    QCOMPARE (width, pbwidth_t {1800});
    for (auto const& arguments : statuses)
      QVERIFY (qvariant_cast<Transceiver::ModeStatus> (arguments.at (0)).kind
               != Transceiver::ModeStatusKind::Preparing);
  }

  Q_SLOT void optionalAndCompatibleModesArePreserved ()
  {
    QFETCH (rmode_t, backend_mode);
    QFETCH (Transceiver::MODE, requested_mode);
    RigFixture fixture {RIG_VFO_B};
    QVERIFY (fixture.registered);
    fixture.start ();
    fixture.establish_split ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (rig_set_mode (fixture.rig, fixture.rx_vfo, backend_mode, 1800), RIG_OK);
    QCOMPARE (rig_set_mode (fixture.rig, fixture.tx_vfo, backend_mode, 1800), RIG_OK);
    fixture.mode_targets.clear ();

    fixture.state.frequency (fixture.state.frequency () + 10);
    fixture.state.mode (requested_mode);
    fixture.state.ptt (true);
    fixture.transceiver->set (fixture.state, 4);

    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.ptt_on_count, 1);
    QCOMPARE (fixture.mode_at_ptt_result, RIG_OK);
    QCOMPARE (fixture.mode_at_ptt, backend_mode);
    QVERIFY (fixture.mode_targets.empty ());
    rmode_t mode;
    pbwidth_t width;
    QCOMPARE (fixture.original.get_mode (fixture.rig, fixture.tx_vfo, &mode, &width), RIG_OK);
    QCOMPARE (width, pbwidth_t {1800});
  }

  // IC8TEM-Claude (16/12, voce 413, IZ0BTV): accensione e spegnimento via Hamlib, radio finta
  // IC8TEM-Claude (22/12, trovato dalla 557): senza Q_SLOT queste quattro prove non giravano mai
  Q_SLOT void powerOnAtStartupOnlyWhenAsked ()
  {
    // IC8TEM-Claude (22/12, voce 413): prima volta che gira (mancava Q_SLOT). Hamlib 4.7.2 in rig_open rimette a 0
    // auto_power_on se la radio risponde di essere gia' accesa, e la radio finta risponde cosi': qui all'apertura e'
    // spenta, come nel caso vero, e dopo e' accesa
    static int asked;
    auto const off_then_on = [] (RIG *, powerstat_t * status) -> int
      {
        *status = asked++ ? RIG_POWER_ON : RIG_POWER_OFF;
        return RIG_OK;
      };
    {
      asked = 0;
      RigFixture fixture {RIG_VFO_A};
      QVERIFY (fixture.registered);
      fixture.caps.get_powerstat = off_then_on;
      fixture.start ();
      QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
      QCOMPARE (HAMLIB_STATE (fixture.rig)->auto_power_on, 0);
      QVERIFY (asked > 0);
    }
    asked = 0;
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.caps.get_powerstat = off_then_on;
    fixture.start (false, rig__power);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (HAMLIB_STATE (fixture.rig)->auto_power_on, 1);
    QCOMPARE (HAMLIB_STATE (fixture.rig)->auto_power_off, 0);   // mai: rig_close c'e' a ogni riavvio
  }

  Q_SLOT void powerOffNeverOnStopOrError ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.start (false, rig__power);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.establish_split ();
    fixture.transceiver->stop ();                // riavvio del CAT, errore, chiusura senza la casella
    QVERIFY (std::find (fixture.power_writes.begin (), fixture.power_writes.end (), RIG_POWER_OFF)
             == fixture.power_writes.end ());
    static_cast<Transceiver *> (fixture.transceiver.get ())->power_off ();   // dopo lo stop: radio scollegata
    QVERIFY (std::find (fixture.power_writes.begin (), fixture.power_writes.end (), RIG_POWER_OFF)
             == fixture.power_writes.end ());
  }

  Q_SLOT void powerOffWhenAskedAndReceiving ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.establish_split ();
    static_cast<Transceiver *> (fixture.transceiver.get ())->power_off ();
    QVERIFY (fixture.power_writes.empty ());     // power_off arma soltanto
    fixture.transceiver->stop ();                // la chiusura: prima il ritorno in ricezione, poi lo spegnimento
    QCOMPARE (fixture.power_writes.size (), std::size_t {1});
    QCOMPARE (fixture.power_writes.front (), RIG_POWER_OFF);
  }

  Q_SLOT void powerOffNeverDuringTransmit ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.establish_split ();
    fixture.state.ptt (true);
    fixture.transceiver->set (fixture.state, 4);
    QCOMPARE (fixture.ptt_on_count, 1);
    static_cast<Transceiver *> (fixture.transceiver.get ())->power_off ();
    fixture.transceiver->stop ();
    QVERIFY (fixture.power_writes.empty ());
  }

  // IC8TEM-Claude (22/12, voce 556, IZ1KGY): i passaggi dell'apertura arrivano al registro, nell'ordine e una volta sola
  Q_SLOT void openingStepsAreTimed ()
  {
    using Step = nbm::cat::OpenTiming::Step;
    auto& timing = nbm::cat::openTiming ();
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    timing.begin ();
    timing.queued (1);                           // il numero che usa fixture.start ()
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    auto const report = timing.finish (true);
    QVERIFY (report.valid);
    QList<int> steps;
    for (auto const& e : report.steps) steps << int (e.step);
    QCOMPARE (steps, (QList<int> {int (Step::Prepare), int (Step::Queue), int (Step::Start), int (Step::Port), int (Step::Vfo),
                                  int (Step::Resolution), int (Step::FirstRead), int (Step::Deliver)}));
    QCOMPARE (int (report.last), int (Step::Deliver));
  }

  Q_SLOT void failedOpeningTellsWhereItStopped ()
  {
    using Step = nbm::cat::OpenTiming::Step;
    auto& timing = nbm::cat::openTiming ();
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.caps.rig_open = [] (RIG *) {return static_cast<int> (-RIG_EIO);};
    timing.begin ();
    timing.queued (1);
    fixture.start ();
    QVERIFY (!fixture.failure.isEmpty ());
    auto const report = timing.finish (false);
    QVERIFY (report.valid);
    QCOMPARE (int (report.last), int (Step::Port));
  }
};

// IC8TEM-Claude (7/12, IC8TEM: «cerco prima la causa vera»): la CI Windows non mostra l'uscita standard di QtTest
// e il test risultava «Failed» senza spiegazione; il rapporto va anche in un file e viene ristampato su stderr.
// Cosi' si e' trovata la prova che falliva (transmitPowerRequiresWattmeter: potenza non azzerata dopo una
// lettura fallita, corretta in HamlibTransceiver::poll).
int main (int argc, char * argv[])
{
  int rc = -1;
  {
    QCoreApplication app {argc, argv};
    TestHamlibTransceiver tc;
    QTEST_SET_MAIN_SOURCE_PATH
    // la CI non mostra l'uscita standard di QtTest (neanche senza buffer): il rapporto va in un file e poi su stderr
    auto const report = QDir::temp ().absoluteFilePath (QStringLiteral ("nbm_test_hamlib_transceiver.txt"));
    QStringList args;
    for (int i = 0; i < argc; ++i) args << QString::fromLocal8Bit (argv[i]);
    args << QStringLiteral ("-o") << report + QStringLiteral (",txt") << QStringLiteral ("-o") << QStringLiteral ("-,txt");
    rc = QTest::qExec (&tc, args);
    QFile file {report};
    if (file.open (QIODevice::ReadOnly))
      {
        auto const text = file.readAll ();
        std::fprintf (stderr, "Rapporto QtTest\n%s\n", text.constData ());
      }
    else
      std::fprintf (stderr, "Rapporto QtTest non trovato (%s)\n", qPrintable (report));
    std::fflush (stderr);
  }
  return rc;
}
#include "test_hamlib_transceiver.moc"
