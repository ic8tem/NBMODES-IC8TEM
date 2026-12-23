#include "wsjtx_config.h"

#include <algorithm>
#include <cstdio>
#include <cmath>
#include <memory>
#include <utility>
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
          if (mode & active->refused_modes) return -RIG_ERJCTED;   // voce 660: radio senza modi dati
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
    rmode_t refused_modes = RIG_MODE_NONE;   // voce 660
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

  auto constexpr data_modes = RIG_MODE_PKTUSB | RIG_MODE_PKTLSB;

  // IC8TEM-Claude (22/12, voce 660, IC8TEM: QO-100 e RS-44): Icom da satellite finta, due ricevitori (Main e Sub) con VFO A e B.
  // I comandi agiscono dove si e'; in modalita' satellite 07 D0 e 07 D1 scelgono Main e Sub e trasmette il Sub
  struct SatelliteRadio
  {
    struct Vfo {freq_t frequency; rmode_t mode;};

    explicit SatelliteRadio (RigFixture& fixture)
    {
      active = this;
      fixture.vfos = RIG_VFO_A | RIG_VFO_B | RIG_VFO_MAIN | RIG_VFO_SUB;
      auto& caps = fixture.caps;
      caps.targetable_vfo = 0;
      caps.has_get_func = caps.has_set_func = RIG_FUNC_SATMODE;
      caps.get_func = [] (RIG *, vfo_t, setting_t, int * status) -> int
        {
          active->satmode_known = true;
          *status = active->satmode;
          return RIG_OK;
        };
      caps.set_func = [] (RIG *, vfo_t, setting_t, int status) -> int
        {
          active->satmode_known = true;
          active->satmode = status;
          ++active->satmode_writes;
          return RIG_OK;
        };
      caps.get_vfo = nullptr;
      caps.set_vfo = [] (RIG *, vfo_t vfo) -> int
        {
          if (RIG_VFO_MAIN == vfo || RIG_VFO_SUB == vfo) active->receiver = RIG_VFO_SUB == vfo;
          else
            {
              active->b = RIG_VFO_B == vfo;
              if (active->satmode) ++active->a_b_in_satmode;
            }
          return RIG_OK;
        };
      caps.set_freq = [] (RIG *, vfo_t, freq_t f) -> int {active->now ().frequency = f; return RIG_OK;};
      caps.get_freq = [] (RIG *, vfo_t, freq_t * f) -> int
        {
          if (active->refused ()) return -RIG_ERJCTED;
          *f = active->now ().frequency;
          return RIG_OK;
        };
      caps.set_mode = [] (RIG *, vfo_t, rmode_t mode, pbwidth_t) -> int
        {
          if (mode & RigFixture::active->refused_modes) return -RIG_ERJCTED;
          active->now ().mode = mode;
          ++active->mode_writes;
          return RIG_OK;
        };
      caps.get_mode = [] (RIG *, vfo_t, rmode_t * mode, pbwidth_t * width) -> int
        {
          if (active->refused ()) return -RIG_ERJCTED;
          *mode = active->now ().mode;
          *width = 2400;
          return RIG_OK;
        };
      caps.set_ptt = [] (RIG * rig, vfo_t vfo, ptt_t ptt) -> int
        {
          if (RIG_PTT_OFF != ptt) active->sent = active->satmode ? active->sub () : active->now ();
          return RigFixture::active->original.set_ptt (rig, vfo, ptt);
        };
    }

    // IC-9700 con Hamlib 4.7.2: in modalita' satellite 25 e 26 sono rifiutati, e Hamlib passa a 03 e 04 solo dopo averla letta
    bool refused () const {return satmode && !satmode_known;}
    Vfo& now () {return radio[receiver][satmode ? 0 : b];}
    Vfo& main () {return radio[0][0];}
    Vfo& sub () {return radio[1][0];}

    static SatelliteRadio * active;
    Vfo radio[2][2] {{{145500000, RIG_MODE_FM}, {145600000, RIG_MODE_FM}}, {{433500000, RIG_MODE_FM}, {433600000, RIG_MODE_FM}}};
    int receiver = 0;
    int b = 0;
    bool satmode = false;
    bool satmode_known = false;       // Hamlib l'ha letta o scritta
    int satmode_writes = 0;
    int a_b_in_satmode = 0;           // VFO A o B scelti in modalita' satellite
    int mode_writes = 0;
    Vfo sent {0, RIG_MODE_NONE};      // com'e' uscita l'ultima trasmissione
  };

  SatelliteRadio * SatelliteRadio::active = nullptr;

  // Kenwood finta (TS-2000): il modo si cambia solo sul VFO scelto con FR, FR e FT dicono chi riceve e chi trasmette. Come in
  // Hamlib 4.7.2, chi chiede i VFO subito dopo uno scambio riceve ancora la risposta di prima (IF tenuta mezzo secondo)
  struct KenwoodRadio
  {
    struct Vfo {freq_t frequency; rmode_t mode;};

    explicit KenwoodRadio (RigFixture& fixture)
    {
      active = this;
      auto& caps = fixture.caps;
      caps.targetable_vfo = RIG_TARGETABLE_FREQ;
      caps.set_split_mode = nullptr;
      caps.get_split_mode = nullptr;
      caps.set_split_freq = nullptr;
      caps.get_split_freq = nullptr;
      caps.set_split_freq_mode = nullptr;
      caps.get_split_freq_mode = nullptr;
      caps.get_vfo = [] (RIG * rig, vfo_t * vfo) -> int
        {
          *vfo = active->old_receives ? RIG_VFO_B : RIG_VFO_A;
          if (!active->old_receives)
            HAMLIB_STATE (rig)->rx_vfo = RIG_VFO_A, HAMLIB_STATE (rig)->tx_vfo = active->old_transmits ? RIG_VFO_B : RIG_VFO_A;
          return RIG_OK;
        };
      caps.set_vfo = [] (RIG * rig, vfo_t vfo) -> int
        {
          active->receives = RIG_VFO_B == vfo;
          active->transmits = active->split ? !active->receives : active->receives;
          HAMLIB_STATE (rig)->current_vfo = vfo;
          return RIG_OK;
        };
      caps.set_split_vfo = [] (RIG * rig, vfo_t vfo, split_t split, vfo_t) -> int
        {
          if (RIG_VFO_CURR == vfo) vfo = HAMLIB_STATE (rig)->current_vfo;
          active->receives = RIG_VFO_B == vfo;
          active->split = RIG_SPLIT_OFF != split;
          active->transmits = active->split ? !active->receives : active->receives;
          return RIG_OK;
        };
      caps.get_split_vfo = [] (RIG *, vfo_t, split_t * split, vfo_t * tx) -> int
        {
          *split = active->old_receives != active->old_transmits ? RIG_SPLIT_ON : RIG_SPLIT_OFF;
          *tx = active->old_transmits ? RIG_VFO_B : RIG_VFO_A;
          return RIG_OK;
        };
      caps.set_freq = [] (RIG *, vfo_t vfo, freq_t f) -> int {active->at (vfo).frequency = f; return RIG_OK;};
      caps.get_freq = [] (RIG *, vfo_t vfo, freq_t * f) -> int {*f = active->at (vfo).frequency; return RIG_OK;};
      caps.set_mode = [] (RIG *, vfo_t, rmode_t mode, pbwidth_t) -> int
        {
          if (mode & (RIG_MODE_PKTUSB | RIG_MODE_PKTLSB)) return -RIG_ERJCTED;
          active->radio[active->receives].mode = mode;
          ++active->mode_writes;
          return RIG_OK;
        };
      caps.get_mode = [] (RIG *, vfo_t, rmode_t * mode, pbwidth_t * width) -> int
        {
          *mode = active->radio[active->receives].mode;
          *width = 2400;
          return RIG_OK;
        };
      caps.set_ptt = [] (RIG * rig, vfo_t vfo, ptt_t ptt) -> int
        {
          if (RIG_PTT_OFF != ptt) active->sent = active->radio[active->transmits];
          return RigFixture::active->original.set_ptt (rig, vfo, ptt);
        };
    }

    Vfo& at (vfo_t vfo) {return radio[RIG_VFO_B == vfo || (RIG_VFO_A != vfo && receives)];}
    void half_a_second () {old_receives = receives; old_transmits = transmits;}

    static KenwoodRadio * active;
    Vfo radio[2] {{145500000, RIG_MODE_USB}, {145600000, RIG_MODE_USB}};   // A e B
    bool receives = false;            // falso = A
    bool transmits = false;
    bool split = false;               // come lo ricorda il driver
    bool old_receives = false;
    bool old_transmits = false;
    int mode_writes = 0;
    Vfo sent {0, RIG_MODE_NONE};
  };

  KenwoodRadio * KenwoodRadio::active = nullptr;

  // RS-44: discesa in USB, salita in LSB
  Transceiver::TransceiverState rs44 ()
  {
    Transceiver::TransceiverState s;
    s.online (true);
    s.satellite (true);
    s.duplex (true);
    s.mode (Transceiver::DIG_U);
    s.tx_mode (Transceiver::DIG_L);
    s.frequency (435612000);
    s.tx_frequency (145993000);
    s.split (true);
    return s;
  }

  Transceiver::TransceiverState terrestrial (Transceiver::Frequency f, Transceiver::MODE mode)
  {
    Transceiver::TransceiverState s;
    s.online (true);
    s.frequency (f);
    s.mode (mode);
    return s;
  }

  // come Configuration: un comando con la sua richiesta per ogni frequenza cambiata, prima la ricezione
  struct Program
  {
    explicit Program (RigFixture& fixture) : rig {*fixture.transceiver} {}

    void set (Transceiver::TransceiverState const& wanted)
    {
      bool sent {false};
      for (auto path : {RigFrequency::Path::Rx, RigFrequency::Path::Tx})
        {
          bool const tx = RigFrequency::Path::Tx == path;
          auto const f = tx ? wanted.tx_frequency () : wanted.frequency ();
          if (f == std::exchange (asked[tx], f) || !f) continue;
          auto command = wanted;
          if (!tx && wanted.tx_frequency ())
            {
              command.tx_frequency (asked[1]);
              command.split (asked[1] != 0);
            }
          command.frequency_request ({1, ++request, path, f});
          rig.set (command, ++sequence);
          sent = true;
        }
      if (!sent) rig.set (wanted, ++sequence);
    }

    Transceiver& rig;
    unsigned sequence {1};
    quint64 request {0};
    Transceiver::Frequency asked[2] {0, 0};
  };

  void poll (RigFixture& fixture, int n = 3)
  {
    while (n--) QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection);
  }

  // letture del modo che RadioModePolicy prenderebbe per un cambio fatto dall'operatore
  int foreign_modes (QSignalSpy const& statuses, Transceiver::MODE expected)
  {
    int n {0};
    for (auto const& arguments : statuses)
      {
        auto const s = qvariant_cast<Transceiver::ModeStatus> (arguments.at (0));
        if (Transceiver::ModeStatusKind::Observed == s.kind && s.mode != expected) ++n;
      }
    return n;
  }

  void no_cache (RigFixture& fixture)
  {
#if HAVE_HAMLIB_CACHING
    rig_set_cache_timeout_ms (fixture.rig, HAMLIB_CACHE_ALL, 0);
#elif HAVE_HAMLIB_OLD_CACHING
    rig_set_cache_timeout_ms (fixture.rig, CACHE_ALL, 0);
#endif
  }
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

  // IC8TEM-Claude (23/12, voce 727, da WSJT-X 85c84d596): SWR e watt al primo giro col PTT gia' su, non al terzo
  Q_SLOT void metersOnTheFirstSettledPoll ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.caps.has_get_level = RIG_LEVEL_SWR | RIG_LEVEL_RFPOWER_METER_WATTS;
    fixture.caps.get_level = [] (RIG * rig, vfo_t vfo, setting_t level, value_t * value) -> int
      {
        if (level == RIG_LEVEL_RFPOWER_METER_WATTS) {value->f = 12.5f; return RIG_OK;}
        if (level == RIG_LEVEL_SWR) {value->f = 3.25f; return RIG_OK;}
        return RigFixture::active->original.get_level (rig, vfo, level, value);
      };
    fixture.start (true);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.establish_split ();
    auto poll = [&] {return QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection);};
    for (int i = 0; i < 3; ++i) QVERIFY (poll ());
    auto command = fixture.state;
    command.ptt (true);
    fixture.transceiver->set (command, 4);
    QVERIFY (poll ());
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QVERIFY (fixture.state.ptt ());
    QCOMPARE (fixture.state.swr (), 325u);
    QCOMPARE (fixture.state.power (), 12500u);
  }

  // la frequenza che non e' ancora quella chiesta si aspetta come prima
  Q_SLOT void waitForUnsettledSplitFrequency ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    fixture.establish_split ();
    auto poll = [&] {return QMetaObject::invokeMethod (fixture.transceiver.get (), "handle_timeout", Qt::DirectConnection);};
    for (int i = 0; i < 3; ++i) QVERIFY (poll ());
    auto const expected = fixture.state.tx_frequency ();
    QCOMPARE (expected, Radio::Frequency {14075000});
    auto command = fixture.state;
    command.ptt (true);
    fixture.transceiver->set (command, 4);
    auto const observed = expected + 1000;
    QCOMPARE (rig_set_freq (fixture.rig, fixture.tx_vfo, observed), RIG_OK);
    for (int i = 0; i < 2; ++i)
      {
        QVERIFY (poll ());
        QCOMPARE (fixture.state.tx_frequency (), expected);
      }
    QVERIFY (poll ());
    QCOMPARE (fixture.state.tx_frequency (), observed);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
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

  // IC8TEM-Claude (22/12, voce 660, IC8TEM: QO-100 e RS-44): IC-9700 e simili in modalita' satellite
  Q_SLOT void satelliteModeUsesMainAndSub_data ()
  {
    QTest::addColumn<bool> ("data");
    QTest::addColumn<bool> ("cache");
    QTest::newRow ("IC-9700, modi dati accettati ma non elencati da Hamlib") << true << false;
    QTest::newRow ("IC-9700, con la memoria di Hamlib") << true << true;
    QTest::newRow ("IC-910H, senza modi dati") << false << false;
  }

  Q_SLOT void satelliteModeUsesMainAndSub ()
  {
    QFETCH (bool, data);
    QFETCH (bool, cache);
    rmode_t const usb = data ? RIG_MODE_PKTUSB : RIG_MODE_USB;
    rmode_t const lsb = data ? RIG_MODE_PKTLSB : RIG_MODE_LSB;
    RigFixture fixture {RIG_VFO_A, false, false, 1, false, RIG_ICOM};
    QVERIFY (fixture.registered);
    SatelliteRadio radio {fixture};
    if (!data) fixture.refused_modes = data_modes;
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    HAMLIB_STATE (fixture.rig)->mode_list &= ~rmode_t {data_modes};
    if (!cache) no_cache (fixture);
    Program rig {fixture};
    rig.set (terrestrial (145500000, Transceiver::FM));
    QCOMPARE (radio.satmode_writes, 0);

    QSignalSpy statuses {fixture.transceiver.get (), &Transceiver::mode_status};
    auto st = rs44 ();
    rig.set (st);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QVERIFY (radio.satmode);
    QCOMPARE (radio.receiver, 0);
    QCOMPARE (radio.main ().frequency, freq_t {435612000});
    QCOMPARE (radio.main ().mode, usb);
    QCOMPARE (radio.sub ().frequency, freq_t {145993000});
    QCOMPARE (radio.sub ().mode, lsb);
    poll (fixture);
    QCOMPARE (fixture.state.frequency (), Transceiver::Frequency {435612000});
    QCOMPARE (fixture.state.tx_frequency (), Transceiver::Frequency {145993000});
    QCOMPARE (fixture.state.mode (), Transceiver::DIG_U);
    QVERIFY (fixture.state.split ());

    radio.mode_writes = 0;                                   // Doppler: solo frequenze
    st.mode (Transceiver::UNK);
    st.frequency (435611900);
    st.tx_frequency (145993030);
    rig.set (st);
    QCOMPARE (radio.main ().frequency, freq_t {435611900});
    QCOMPARE (radio.sub ().frequency, freq_t {145993030});
    QCOMPARE (radio.mode_writes, 0);

    st.mode (Transceiver::DIG_U);
    st.ptt (true);
    rig.set (st);
    QCOMPARE (radio.sent.frequency, freq_t {145993030});
    QCOMPARE (radio.sent.mode, lsb);
    poll (fixture, 3);
    st.mode (Transceiver::UNK);
    st.ptt (false);
    rig.set (st);
    poll (fixture, 3);
    QCOMPARE (radio.receiver, 0);
    QCOMPARE (radio.main ().frequency, freq_t {435611900});
    QCOMPARE (radio.main ().mode, usb);
    QCOMPARE (fixture.state.frequency (), Transceiver::Frequency {435611900});

    radio.receiver = 1;                                      // Sub scelto a mano: non e' la ricezione
    no_cache (fixture);
    poll (fixture, 3);
    QCOMPARE (fixture.state.frequency (), Transceiver::Frequency {435611900});
    QCOMPARE (foreign_modes (statuses, Transceiver::DIG_U), 0);

    rig.set (terrestrial (433500000, data ? Transceiver::DIG_U : Transceiver::USB));   // il modo delle Impostazioni
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QVERIFY (!radio.satmode);
    QCOMPARE (radio.satmode_writes, 2);
    QCOMPARE (radio.receiver, 0);
    QCOMPARE (radio.main ().frequency, freq_t {433500000});
    QCOMPARE (radio.main ().mode, usb);
    QCOMPARE (radio.sub ().mode, usb);                        // il VFO di trasmissione non resta in LSB
    poll (fixture);
    QVERIFY (!fixture.state.split ());
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
  }

  // Fuori dal satellite la modalita' satellite e' sempre spenta, chiunque l'avesse accesa: li' trasmette il Sub, e la TX sui 2 m
  // uscirebbe su un'altra frequenza. Vale anche per la radio trovata cosi' all'apertura (CAT caduto durante un passaggio,
  // programma chiuso male): l'IC-9700 rifiutava le prime letture e il CAT non si riapriva piu'
  Q_SLOT void satelliteModeIsOffOutsideTheSatellite_data ()
  {
    QTest::addColumn<bool> ("found_on");
    QTest::addColumn<bool> ("by_hand");
    QTest::addColumn<bool> ("satellite");
    QTest::addColumn<bool> ("closing");
    QTest::newRow ("accesa dal programma, poi 2 m") << false << false << true << false;
    QTest::newRow ("accesa dal programma, poi chiusa") << false << false << true << true;
    QTest::newRow ("accesa a mano a radio aperta, poi RS-44 e 2 m") << false << true << true << false;
    QTest::newRow ("trovata accesa, di nuovo RS-44, poi 2 m") << true << false << true << false;
    QTest::newRow ("trovata accesa, di nuovo RS-44, poi chiusa") << true << false << true << true;
    QTest::newRow ("trovata accesa, subito 2 m") << true << false << false << false;
    QTest::newRow ("trovata accesa e chiusa") << true << false << false << true;
  }

  Q_SLOT void satelliteModeIsOffOutsideTheSatellite ()
  {
    QFETCH (bool, found_on);
    QFETCH (bool, by_hand);
    QFETCH (bool, satellite);
    QFETCH (bool, closing);
    RigFixture fixture {RIG_VFO_A, false, false, 1, false, RIG_ICOM};
    QVERIFY (fixture.registered);
    SatelliteRadio radio {fixture};
    if (found_on)
      {
        radio.satmode = true;
        radio.main () = {435612000, RIG_MODE_PKTUSB};
        radio.sub () = {145992677, RIG_MODE_PKTLSB};
        radio.receiver = 1;                                    // caduta mentre il programma scriveva la salita
      }
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    if (found_on)
      {
        poll (fixture);
        QCOMPARE (fixture.state.frequency (), Transceiver::Frequency {435612000});   // la ricezione, non la salita
        QCOMPARE (radio.a_b_in_satmode, 0);
        QCOMPARE (radio.satmode_writes, 0);
      }
    if (by_hand) radio.satmode = true;
    Program rig {fixture};
    if (satellite)
      {
        rig.set (rs44 ());
        QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
        QVERIFY (radio.satmode);
        QCOMPARE (radio.satmode_writes, found_on || by_hand ? 0 : 1);
        QCOMPARE (radio.main ().frequency, freq_t {435612000});
        QCOMPARE (radio.sub ().frequency, freq_t {145993000});
        QVERIFY (RIG_MODE_FM != radio.sub ().mode);
      }
    if (closing)
      {
        fixture.transceiver->stop ();
        QVERIFY (!radio.satmode);
        if (!found_on) QCOMPARE (radio.sub ().mode, rmode_t {RIG_MODE_FM});   // com'era la radio prima del satellite
        return;
      }
    auto st = terrestrial (144174000, Transceiver::DIG_U);
    rig.set (st);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QVERIFY (!radio.satmode);
    poll (fixture, 3);
    st.ptt (true);
    rig.set (st);
    QCOMPARE (radio.sent.frequency, freq_t {144174000});
    QCOMPARE (radio.sent.mode, rmode_t {RIG_MODE_PKTUSB});
  }

  // Radio senza modalita' satellite in Hamlib: lo split della radio, ogni VFO nel suo modo
  Q_SLOT void splitVfosHaveTheirOwnModesOnASatellite_data ()
  {
    QTest::addColumn<int> ("receive_vfo");
    QTest::addColumn<bool> ("main_sub");
    QTest::addColumn<bool> ("single");
    QTest::addColumn<bool> ("data");
    QTest::newRow ("A e B, con i modi dati") << int {RIG_VFO_A} << false << false << true;
    QTest::newRow ("TS-2000, senza modi dati") << int {RIG_VFO_A} << false << false << false;
    QTest::newRow ("ricezione su B") << int {RIG_VFO_B} << false << false << true;
    QTest::newRow ("FT-847, Main e Sub, senza modi dati") << int {RIG_VFO_MAIN} << true << false << false;
    QTest::newRow ("un VFO alla volta") << int {RIG_VFO_A} << false << true << false;
  }

  Q_SLOT void splitVfosHaveTheirOwnModesOnASatellite ()
  {
    QFETCH (int, receive_vfo);
    QFETCH (bool, main_sub);
    QFETCH (bool, single);
    QFETCH (bool, data);
    rmode_t const usb = data ? RIG_MODE_PKTUSB : RIG_MODE_USB;
    rmode_t const lsb = data ? RIG_MODE_PKTLSB : RIG_MODE_LSB;
    RigFixture fixture {vfo_t (receive_vfo), main_sub, single};
    QVERIFY (fixture.registered);
    if (!data) fixture.refused_modes = data_modes;
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    if (!data) HAMLIB_STATE (fixture.rig)->mode_list &= ~rmode_t {data_modes};
    no_cache (fixture);
    auto const mode_of = [&] (vfo_t vfo) {
      rmode_t mode {RIG_MODE_NONE};
      pbwidth_t width;
      fixture.original.get_mode (fixture.rig, vfo, &mode, &width);
      return mode;
    };
    Program rig {fixture};
    QSignalSpy statuses {fixture.transceiver.get (), &Transceiver::mode_status};
    auto st = rs44 ();
    rig.set (st);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (mode_of (fixture.rx_vfo), usb);
    if (!single) QCOMPARE (mode_of (fixture.tx_vfo), lsb);    // un VFO alla volta: si scrive al PTT
    poll (fixture);
    QCOMPARE (fixture.state.mode (), Transceiver::DIG_U);
    QCOMPARE (foreign_modes (statuses, Transceiver::DIG_U), 0);

    fixture.mode_targets.clear ();                           // Doppler: niente modi
    st.mode (Transceiver::UNK);
    st.frequency (435611900);
    st.tx_frequency (145993030);
    rig.set (st);
    QVERIFY (fixture.mode_targets.empty ());

    st.mode (Transceiver::DIG_U);                            // al PTT il programma ripete il modo di ricezione
    st.ptt (true);
    rig.set (st);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (fixture.ptt_on_count, 1);
    QCOMPARE (fixture.mode_at_ptt, lsb);
    poll (fixture, 3);
    st.mode (Transceiver::UNK);
    st.ptt (false);
    rig.set (st);
    poll (fixture);
    QCOMPARE (mode_of (fixture.rx_vfo), usb);
    QCOMPARE (mode_of (fixture.tx_vfo), lsb);

    rig.set (terrestrial (14074000, data ? Transceiver::DIG_U : Transceiver::USB));   // il modo delle Impostazioni
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (mode_of (fixture.tx_vfo), usb);
    poll (fixture);
    QVERIFY (!fixture.state.split ());
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
  }

  // TS-2000 con Hamlib 4.7.2: il modo della salita finiva sul VFO di ricezione e i due VFO restavano scambiati
  Q_SLOT void kenwoodVfosAreNotSwappedByTheUplinkMode ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    KenwoodRadio radio {fixture};
    fixture.start ();
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    HAMLIB_STATE (fixture.rig)->mode_list &= ~rmode_t {data_modes};
    no_cache (fixture);
    auto const apart = [&] (freq_t rx, freq_t tx) {
      return !radio.receives && radio.transmits && radio.radio[0].frequency == rx && radio.radio[1].frequency == tx
        && radio.radio[0].mode == RIG_MODE_USB && radio.radio[1].mode == RIG_MODE_LSB;
    };
    Program rig {fixture};
    QSignalSpy statuses {fixture.transceiver.get (), &Transceiver::mode_status};
    auto st = rs44 ();
    rig.set (st);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QVERIFY (apart (435612000, 145993000));
    radio.half_a_second ();
    poll (fixture);
    QCOMPARE (fixture.state.mode (), Transceiver::DIG_U);
    QCOMPARE (foreign_modes (statuses, Transceiver::DIG_U), 0);
    QVERIFY (apart (435612000, 145993000));

    auto const writes = radio.mode_writes;
    st.mode (Transceiver::UNK);
    st.frequency (435611900);
    st.tx_frequency (145993030);
    rig.set (st);
    QVERIFY (apart (435611900, 145993030));
    st.mode (Transceiver::DIG_U);
    st.ptt (true);
    rig.set (st);
    QCOMPARE (radio.sent.frequency, freq_t {145993030});
    QCOMPARE (radio.sent.mode, rmode_t {RIG_MODE_LSB});
    st.mode (Transceiver::UNK);
    st.ptt (false);
    rig.set (st);
    radio.half_a_second ();
    poll (fixture);
    QCOMPARE (radio.mode_writes, writes);                    // a ogni trasmissione niente scambi di VFO per il modo
    QVERIFY (apart (435611900, 145993030));

    rig.set (terrestrial (144174000, Transceiver::USB));
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    QCOMPARE (radio.radio[1].mode, rmode_t {RIG_MODE_USB});
    QVERIFY (!radio.receives && !radio.transmits);
    QCOMPARE (radio.radio[0].frequency, freq_t {144174000});
    QCOMPARE (radio.radio[0].mode, rmode_t {RIG_MODE_USB});
  }

  // Modo «Nessuno»: uscendo dal satellite i due VFO tornano nel modo che la radio aveva prima
  Q_SLOT void leavingASatelliteRestoresTheModeOfTheRadio ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.start ();
    no_cache (fixture);
    QCOMPARE (rig_set_mode (fixture.rig, RIG_VFO_A, RIG_MODE_CW, RIG_PASSBAND_NORMAL), RIG_OK);
    poll (fixture);
    Program rig {fixture};
    rig.set (rs44 ());
    rig.set (terrestrial (14030000, Transceiver::UNK));
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    for (auto vfo : {RIG_VFO_A, RIG_VFO_B})
      {
        rmode_t mode {RIG_MODE_NONE};
        pbwidth_t width;
        QCOMPARE (fixture.original.get_mode (fixture.rig, vfo, &mode, &width), RIG_OK);
        QCOMPARE (mode, rmode_t {RIG_MODE_CW});
      }
  }

  Q_SLOT void withoutASatelliteBothVfosKeepTheSameMode ()
  {
    RigFixture fixture {RIG_VFO_A};
    QVERIFY (fixture.registered);
    fixture.start ();
    Program rig {fixture};
    auto st = rs44 ();
    st.satellite (false);                                    // il modo di trasmissione da solo non conta
    rig.set (st);
    QVERIFY2 (fixture.failure.isEmpty (), qPrintable (fixture.failure));
    st.ptt (true);
    rig.set (st);
    QCOMPARE (fixture.mode_at_ptt, rmode_t {RIG_MODE_PKTUSB});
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
