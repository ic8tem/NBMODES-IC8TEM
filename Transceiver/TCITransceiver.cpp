#include "Transceiver/TCITransceiver.hpp"
#include "Transceiver/TCIProtocol.hpp"
#include "Transceiver/NbmCatTiming.hpp"   // IC8TEM-Claude (22/12, voce 556): durata di ogni passaggio dell'apertura
#include "Transceiver/NbmRigPassband.hpp"   // IC8TEM-Claude (11/12, voce 253)
#include "Transceiver/NbmTciOptions.hpp"   // IC8TEM-Claude (11/12, voce 254)
#include "Transceiver/NbmTciPtt.hpp"   // IC8TEM-Claude (18/12, voce 508)
#include "Transceiver/NbmTciStart.hpp"   // IC8TEM-Claude (22/12, voce 521)

#include <QRegularExpression>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QTimer>
#include <QThread>
#include <qmath.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>

#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
#include <QRandomGenerator>
#endif

#include <QString>
#include "widgets/itoneAndicw.h"
#include "Network/NetworkServerLookup.hpp"
#include "moc_TCITransceiver.cpp"

#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QDateTime>
#include <QElapsedTimer>
#include <QMutexLocker>
#include <QTimer>
#include <QVector>

#include "DecDataMutex.hpp"

namespace
{
  char const * const TCI_transceiver_1_name {"TCI-client1"};   // NBMODES-IC8TEM: due configurazioni TCI
  char const * const TCI_transceiver_2_name {"TCI-client2"};
  // Exactly 1 MHz remains within the current band.
  quint64 constexpr band_change_threshold_hz {1000000u};

  bool has_required_args (QStringList const& args, int required)
  {
    return args.size () >= required;
  }

  bool decimal_tenths (QString const& value, int * result)
  {
    auto const parts = value.split ('.');
    bool whole_ok {false};
    bool fractional_ok {false};
    int const whole = parts.value (0).toInt (&whole_ok);
    int const fractional = parts.value (1).toInt (&fractional_ok);
    if (!result || parts.size () < 2 || !whole_ok || !fractional_ok)
      {
        return false;
      }

    *result = 10 * whole + fractional;
    return true;
  }

  QString map_mode (Transceiver::MODE mode)
  {
    switch (mode)
      {
      case Transceiver::AM: return "am";
      case Transceiver::CW: return "cw";
      case Transceiver::USB: return "usb";
      case Transceiver::LSB: return "lsb";
      case Transceiver::DIG_L: return "digl";
      case Transceiver::DIG_U: return "digu";
      case Transceiver::FM: return "wfm";
      case Transceiver::DIG_FM:
        return "nfm";
      default: break;
      }
    return "";
  }
  static const QString SmTZ(";");
  static const QString SmDP(":");
  static const QString SmCM(",");
  static const QString SmTrue("true");
  static const QString SmFalse("false");

  // TCI command names
  static const QString CmdDevice("device");
  static const QString CmdReceiveOnly("receive_only");
  static const QString CmdTrxCount("trx_count");
  static const QString CmdChannelCount("channels_count");
  static const QString CmdVfoLimits("vfo_limits");
  static const QString CmdIfLimits("if_limits");
  static const QString CmdModeList("modulations_list");
  static const QString CmdMode("modulation");
  static const QString CmdReady("ready");
  static const QString CmdStop("stop");
  static const QString CmdStart("start");
  static const QString CmdPreamp("preamp");
  static const QString CmdDds("dds");
  static const QString CmdIf("if");
  static const QString CmdTrx("trx");
  static const QString CmdRxEnable("rx_enable");
  static const QString CmdTxEnable("tx_enable");
  static const QString CmdRxChannelEnable("rx_channel_enable");
  static const QString CmdRitEnable("rit_enable");
  static const QString CmdRitOffset("rit_offset");
  static const QString CmdXitEnable("xit_enable");
  static const QString CmdXitOffset("xit_offset");
  static const QString CmdSplitEnable("split_enable");
  static const QString CmdIqSR("iq_samplerate");
  static const QString CmdIqStart("iq_start");
  static const QString CmdIqStop("iq_stop");
  static const QString CmdCWSpeed("cw_macros_speed");
  static const QString CmdCWDelay("cw_macros_delay");
  static const QString CmdSpot("spot");
  static const QString CmdSpotDelete("spot_delete");
  static const QString CmdFilterBand("rx_filter_band");
  static const QString CmdVFO("vfo");
  static const QString CmdVersion("protocol"); //protocol:esdr,1.2;
  static const QString CmdTune("tune");
  static const QString CmdRxMute("rx_mute");
  static const QString CmdSmeter("rx_smeter");
  static const QString CmdPower("tx_power");
  static const QString CmdSWR("tx_swr");
  static const QString CmdECoderRX("ecoder_switch_rx");
  static const QString CmdECoderVFO("ecoder_switch_channel");
  static const QString CmdAudioSR("audio_samplerate");
  static const QString CmdAudioStart("audio_start");
  static const QString CmdAudioStop("audio_stop");
  static const QString CmdAppFocus("app_focus");
  static const QString CmdVolume("volume");
  static const QString CmdSqlEnable("sql_enable");
  static const QString CmdSqlLevel("sql_level");
  static const QString CmdDrive("drive");
  static const QString CmdTuneDrive("tune_drive");
  static const QString CmdMute("mute");
  static const QString CmdRxSensorsEnable("rx_sensors_enable");
  static const QString CmdTxSensorsEnable("tx_sensors_enable");
  static const QString CmdRxSensors("rx_sensors");
  static const QString CmdTxSensors("tx_sensors");
  static const QString CmdAgcMode("agc_mode");
  static const QString CmdAgcGain("agc_gain");
  static const QString CmdLock("lock");
}

extern "C" {
  void   fil4_state_(qint16*, qint32*, qint16*, qint32*, float*);
}
#include "ReceiveAudio.hpp"
#include "Audio/NbmTciAgc.hpp"

extern float gran();		// Noise generator (for tests only)

#define RAMP_INCREMENT 64  // MUST be an integral factor of 2^16

#if defined (WSJT_SOFT_KEYING)
# define SOFT_KEYING WSJT_SOFT_KEYING
#else
# define SOFT_KEYING 1
#endif

double constexpr TCITransceiver::m_twoPi;

void TCITransceiver::register_transceivers (logger_type *, TransceiverFactory::Transceivers * registry, unsigned id1, unsigned id2)
{
  (*registry)[TCI_transceiver_1_name] = TransceiverFactory::Capabilities {id1, TransceiverFactory::Capabilities::tci, true};
  (*registry)[TCI_transceiver_2_name] = TransceiverFactory::Capabilities {id2, TransceiverFactory::Capabilities::tci, true};
}

TCITransceiver::TCITransceiver (logger_type * logger, std::unique_ptr<TransceiverBase> wrapped,QString const& rignr,
                               QString const& address, bool use_for_ptt,
                               int poll_interval, QObject * parent, UtcClock utc_clock)
  : PollingTransceiver {logger, poll_interval, parent}
  , wrapped_ {std::move (wrapped)}
  , rx_ {rignr}
  , server_ {address}
  , use_for_ptt_ {use_for_ptt}
  , errortable {tr("ConnectionRefused"),
                tr("RemoteHostClosed"),
                tr("HostNotFound"),
                tr("SocketAccess"),
                tr("SocketResource"),
                tr("SocketTimeout"),
                tr("DatagramTooLarge"),
                tr("Network"),
                tr("AddressInUse"),
                tr("SocketAddressNotAvailable"),
                tr("UnsupportedSocketOperation"),
                tr("UnfinishedSocketOperation"),
                tr("ProxyAuthenticationRequired"),
                tr("SslHandshakeFailed"),
                tr("ProxyConnectionRefused"),
                tr("ProxyConnectionClosed"),
                tr("ProxyConnectionTimeout"),
                tr("ProxyNotFound"),
                tr("ProxyProtocol"),
                tr("Operation"),
                tr("SslInternal"),
                tr("SslInvalidUserData"),
                tr("Temporary"),
                tr("UnknownSocket") }
  , error_ {""}
  , do_snr_ {(poll_interval & do__snr) == do__snr}
  , do_pwr_ {(poll_interval & do__pwr) == do__pwr}
  , rig_power_ {(poll_interval & rig__power) == rig__power}
  , rig_power_off_ {(poll_interval & rig__power_off) == rig__power_off}
  , tci_audio_ {(poll_interval & tci__audio) == tci__audio}
  , tci_tx_audio_ {(poll_interval & tci__txaudio) == tci__txaudio}
  , commander_ {nullptr}
  , tci_timer1_ {nullptr}
  , tci_loop1_ {nullptr}
  , tci_timer2_ {nullptr}
  , tci_loop2_ {nullptr}
  , tci_timer3_ {nullptr}
  , tci_loop3_ {nullptr}
  , tci_timer4_ {nullptr}
  , tci_loop4_ {nullptr}
  , tci_timer5_ {nullptr}
  , tci_timer6_ {nullptr}
  , tci_loop6_ {nullptr}
  , tci_timer7_ {nullptr}
  , tci_loop7_ {nullptr}
  , tci_timer8_ {nullptr}
  , tci_loop8_ {nullptr}
  , m_downSampleFactor {4}
  , m_buffer ((m_downSampleFactor > 1) ?
              new short [max_buffer_size * m_downSampleFactor] : nullptr)
  , m_quickClose {false}
  , m_phi {0.0}
  , m_toneSpacing {0.0}
  , m_fSpread {0.0}
  , m_state {Idle}
  , m_jttyDrainTimer {nullptr}
  , m_jttyDrainGuard {24000}
  , m_tciBackendStartSequence {0}
  , m_tciSuccessfullyWrittenFrames {0}
  , m_tciStartMsecs {0}
  , m_tciLastReportMsecs {0}
  , m_tciFinalSnapshotEmitted {false}
  , m_tuning {false}
  , m_cwLevel {false}
  , m_j0 {-1}
  , m_toneFrequency0 {1500.0}
  , wav_file_ {QDir(QStandardPaths::writableLocation (QStandardPaths::DataLocation)).absoluteFilePath ("tx.wav").toStdString()}
{
  utc_clock_ = std::move (utc_clock);
  m_samplesPerFFT = 6912 / 2;
  tci_Ready = false;
  trxA = 0;
  trxB = 0;
  cntIQ = 0;
  bIQ = false;
  inConnected = false;
  audioSampleRate = 48000u;
  mapCmd_[CmdDevice]       = Cmd_Device;
  mapCmd_[CmdReceiveOnly]  = Cmd_ReceiveOnly;
  mapCmd_[CmdTrxCount]     = Cmd_TrxCount;
  mapCmd_[CmdChannelCount] = Cmd_ChannelCount;
  mapCmd_[CmdVfoLimits]    = Cmd_VfoLimits;
  mapCmd_[CmdIfLimits]     = Cmd_IfLimits;
  mapCmd_[CmdModeList]     = Cmd_ModeList;
  mapCmd_[CmdMode]         = Cmd_Mode;
  mapCmd_[CmdReady]        = Cmd_Ready;
  mapCmd_[CmdStop]         = Cmd_Stop;
  mapCmd_[CmdStart]        = Cmd_Start;
  mapCmd_[CmdPreamp]       = Cmd_Preamp;
  mapCmd_[CmdDds]          = Cmd_Dds;
  mapCmd_[CmdIf]           = Cmd_If;
  mapCmd_[CmdTrx]          = Cmd_Trx;
  mapCmd_[CmdRxEnable]     = Cmd_RxEnable;
  mapCmd_[CmdTxEnable]     = Cmd_TxEnable;
  mapCmd_[CmdRxChannelEnable] = Cmd_RxChannelEnable;
  mapCmd_[CmdRitEnable]    = Cmd_RitEnable;
  mapCmd_[CmdRitOffset]    = Cmd_RitOffset;
  mapCmd_[CmdXitEnable]    = Cmd_XitEnable;
  mapCmd_[CmdXitOffset]    = Cmd_XitOffset;
  mapCmd_[CmdSplitEnable]  = Cmd_SplitEnable;
  mapCmd_[CmdIqSR]         = Cmd_IqSR;
  mapCmd_[CmdIqStart]      = Cmd_IqStart;
  mapCmd_[CmdIqStop]       = Cmd_IqStop;
  mapCmd_[CmdCWSpeed]      = Cmd_CWSpeed;
  mapCmd_[CmdCWDelay]      = Cmd_CWDelay;
  mapCmd_[CmdFilterBand]   = Cmd_FilterBand;
  mapCmd_[CmdVFO]          = Cmd_VFO;
  mapCmd_[CmdVersion]      = Cmd_Version;
  mapCmd_[CmdTune]         = Cmd_Tune;
  mapCmd_[CmdRxMute]       = Cmd_RxMute;
  mapCmd_[CmdSmeter]       = Cmd_Smeter;
  mapCmd_[CmdPower]        = Cmd_Power;
  mapCmd_[CmdSWR]          = Cmd_SWR;
  mapCmd_[CmdECoderRX]     = Cmd_ECoderRX;
  mapCmd_[CmdECoderVFO]    = Cmd_ECoderVFO;
  mapCmd_[CmdAudioSR]      = Cmd_AudioSR;
  mapCmd_[CmdAudioStart]   = Cmd_AudioStart;
  mapCmd_[CmdAudioStop]    = Cmd_AudioStop;
  mapCmd_[CmdAppFocus]     = Cmd_AppFocus;
  mapCmd_[CmdVolume]       = Cmd_Volume;
  mapCmd_[CmdSqlEnable]    = Cmd_SqlEnable;
  mapCmd_[CmdSqlLevel]     = Cmd_SqlLevel;
  mapCmd_[CmdDrive]        = Cmd_Drive;
  mapCmd_[CmdTuneDrive]    = Cmd_TuneDrive;
  mapCmd_[CmdMute]         = Cmd_Mute;
  mapCmd_[CmdRxSensorsEnable] = Cmd_RxSensorsEnable;
  mapCmd_[CmdTxSensorsEnable] = Cmd_TxSensorsEnable;
  mapCmd_[CmdRxSensors]    = Cmd_RxSensors;
  mapCmd_[CmdTxSensors]    = Cmd_TxSensors;
  mapCmd_[CmdAgcMode]      = Cmd_AgcMode;
  mapCmd_[CmdAgcGain]      = Cmd_AgcGain;
  mapCmd_[CmdLock]         = Cmd_Lock;

  m_jttyDrainTimer = new QTimer {this};
  m_jttyDrainTimer->setInterval (25);
  connect (m_jttyDrainTimer, &QTimer::timeout, this, &TCITransceiver::poll_jtty_drain);
  liveClock_.start ();   // voce 485: orologio del controllo di vita del collegamento
}

void TCITransceiver::onConnected()
{
  inConnected = true;
  CAT_TRACE ("TCITransceiver entered TCI onConnected and inConnected==true\n");
}

void TCITransceiver::onDisconnected()
{
  if (inConnected) startup_closed_ = true;   // voce 521: conta solo se siamo ancora all'avvio (startup_failure)
  inConnected = false;
  receive_discontinuity (JttyReceiveReason::InputError);
  msgBuffer_.clear ();
  ready_seen_ = false;
  // IC8TEM-Claude (9/12, voce 36): il server TCI (ExpertSDR, Thetis...) e' caduto mentre si lavorava.
  // Niente guasto e niente finestra: si riprova da soli ogni 5 s (link_tick). Se si stava trasmettendo la
  // TX si ferma qui e la finestra lo sa al prossimo giro (resta ferma finche' l'operatore non la riabilita).
  if (tci_Ready)
    {
      bool const transmitting = PTT_ || requested_PTT_ || m_state != Idle;
      reconnect_.lost (QDateTime::currentMSecsSinceEpoch (), transmitting);
      tci_Ready = false;
      _power_ = false;
      stream_audio_ = false;
      PTT_ = false;
      requested_PTT_ = false;
      wanted_ptt_ = false;   // voce 509
      // voce 120: senza collegamento la potenza dell'SDR non e' nota (il cursore si nasconde fino alla rilettura)
      drive_known_ = false;
      Q_EMIT rf_power_level (false, 0);
      if (m_state != Idle)
        {
          m_state = Idle;
          if (m_jttyDrainTimer && m_jttyDrainTimer->isActive ()) m_jttyDrainTimer->stop ();
          Q_EMIT tci_mod_active (false);
        }
      CAT_WARNING ("TCI: collegamento perso" << (transmitting ? " in trasmissione (TX fermata)" : "")
                   << ", nuovo tentativo fra 5 s");
      // IC8TEM-Claude (17/12, voce 485, IC8TEM: «Riconnette da solo»): la finestra lo dice e non trasmette finche' non torna
      foreign_tx_check ();   // voce 509: niente da fermare senza collegamento
      Q_EMIT link_state_changed (false, stale_close_);
      // un timer suo: l'intervallo di poll del TCI porta anche i flag (audio, potenza...) e non serve qui
      if (!linkTimer_)
        {
          linkTimer_ = new QTimer {this};
          connect (linkTimer_, &QTimer::timeout, this, &TCITransceiver::link_tick);
        }
      linkTimer_->start (1000);
    }
  stale_close_ = false;
  CAT_TRACE ("TCITransceiver entered TCI onDisonnected and inConnected==false\n");
}


void TCITransceiver::onError(QAbstractSocket::SocketError err)
{
  receive_discontinuity (JttyReceiveReason::InputError);
  qDebug() << "WebInThread::onError";
  CAT_TRACE ("TCITransceiver entered TCI onError and ErrorNumber is " + QString::number(err) + '\n');
  auto const error_index = static_cast<int> (err);
  auto const error_name = error_index >= 0 && error_index < errortable.size ()
    ? errortable.at (error_index)
    : tr ("UnknownSocketError");
  // IC8TEM-Claude (9/12, voce 36): durante il lavoro (o mentre si riprova) un errore della connessione non e'
  // un guasto: lo segue la disconnessione, che fa partire i tentativi ogni 5 s. All'avvio resta un errore.
  if (tci_Ready || reconnect_.retrying ())
    {
      CAT_WARNING ("TCI websocket: " << error_name);
      return;
    }
  if (err == QAbstractSocket::RemoteHostClosedError) startup_closed_ = true;   // voce 521
  error_ = tr ("TCI websocket error: %1").arg (error_name);
}

// IC8TEM-Claude (22/12, voce 521): testo del guasto all'avvio. Al terzo collegamento di fila chiuso subito dal server si
// dice dove guardare; gli altri testi restano
QString TCITransceiver::startup_failure (QString const& text, bool closed_by_server)
{
  if (!closed_by_server)
    {
      nbm::tcistart::openings ().other ();
      return text;
    }
  auto const address = QStringLiteral ("%1:%2").arg (url_.host ()).arg (url_.port ());
  if (!nbm::tcistart::openings ().closed (address)) return text;
  return tr ("The TCI server at %1 accepts the connection and closes it at once: check the TCI port in ExpertSDR/Thetis, "
             "or whether another program is using it").arg (address);
}

// IC8TEM-Claude (22/12, voce 509): vedi nbm::tciptt::ForeignTx. Chiamata a ogni «trx» della radio, a ogni PTT di NBMODES e
// alla scadenza del suo timer: niente lavoro quando la radio e' in RX
void TCITransceiver::foreign_tx_check ()
{
  using Action = nbm::tciptt::ForeignTx::Action;
  qint64 const now = liveClock_.elapsed ();
  bool const own = nbm::tciptt::ownTx ({use_for_ptt_, requested_PTT_ || wanted_ptt_, busy_PTT_, m_state != Idle, m_tuning});
  auto const action = foreign_tx_.update (now, tci_Ready && inConnected && PTT_, own);
  switch (action)
    {
    case Action::Warn:
      CAT_WARNING ("TCI (voce 509): la radio e' in TX da " << foreign_tx_.elapsedMs (now) / 1000
                   << " s ma NBMODES non trasmette: avviso a schermo");
      foreign_shown_ = true;
      Q_EMIT foreign_tx (ForeignTxPhase::Warned);
      break;
    case Action::Stop:
      CAT_WARNING ("TCI (voce 509): la radio e' in TX da " << foreign_tx_.elapsedMs (now) / 1000
                   << " s senza richiesta di NBMODES: mando lo stop (" << foreign_tx_.stops () << "/"
                   << nbm::tciptt::kForeignStops << ")");
      // senza «,tci»: la TX non viene dall'audio di NBMODES
      foreign_stop_sent_.start ();
      sendTextMessage (CmdTrx + SmDP + rx_ + SmCM + "false" + SmTZ);
      if (foreign_tx_.stops () == 1) Q_EMIT foreign_tx (ForeignTxPhase::Stopped);
      break;
    case Action::GiveUp:
      CAT_WARNING ("TCI (voce 509): la radio resta in TX dopo " << nbm::tciptt::kForeignStops << " stop di NBMODES");
      Q_EMIT foreign_tx (ForeignTxPhase::NotStopped);
      break;
    case Action::None:
      break;
    }
  if (!foreign_tx_.active () && foreign_shown_)
    {
      foreign_shown_ = false;
      Q_EMIT foreign_tx (ForeignTxPhase::Ended);
    }
  auto const wait = foreign_tx_.waitMs (now);
  if (wait < 0)
    {
      if (foreignTimer_) foreignTimer_->stop ();
      return;
    }
  if (!foreignTimer_)
    {
      foreignTimer_ = new QTimer {this};
      foreignTimer_->setSingleShot (true);
      connect (foreignTimer_, &QTimer::timeout, this, &TCITransceiver::foreign_tx_check);
    }
  foreignTimer_->start (int (wait) + 1);
}

int TCITransceiver::do_start ()
{
  if (tci_audio_) QThread::currentThread()->setPriority(QThread::HighPriority);
  CAT_TRACE ("TCITransceiver entered TCI do_start and tci_Ready is " + QString::number(tci_Ready) + '\n');
  qDebug () << "qDebug says do_start tci_Ready is: " << tci_Ready;
  if (wrapped_) wrapped_->start (0);
  // NBMODES-IC8TEM: "host:porta#N" sceglie il ricevitore N (1, 2...) dell'SDR; senza #N vale
  // RX1 per TCI-client1 e RX2 per TCI-client2, come prima.
  {
    auto const hash = server_.lastIndexOf ('#');
    if (hash >= 0)
      {
        bool ok = false;
        auto const n = server_.mid (hash + 1).trimmed ().toInt (&ok);
        if (ok && n >= 1) rx_ = QString::number (n - 1);
        server_ = server_.left (hash).trimmed ();
      }
  }
  url_.setUrl("ws://" + server_);
  if (url_.host() == "") url_.setHost("localhost");
  if (url_.port() == -1) url_.setPort(40001);

  if (!commander_) {
    commander_ = new QWebSocket {};
    CAT_TRACE ("TCITransceiver entered TCI do_start and commander created\n");
    connect(commander_,SIGNAL(connected()),this,SLOT(onConnected()));
    connect(commander_,SIGNAL(disconnected()),this,SLOT(onDisconnected()));
    connect(commander_,SIGNAL(binaryMessageReceived(QByteArray)),this,SLOT(onBinaryReceived(QByteArray)));
    connect(commander_,SIGNAL(textMessageReceived(QString)),this,SLOT(onMessageReceived(QString)));
    connect(commander_,SIGNAL(error(QAbstractSocket::SocketError)),this,SLOT(onError(QAbstractSocket::SocketError)));
    // IC8TEM-Claude (17/12, voce 485): il pong del server dimostra che il collegamento e' vivo (liveness_check)
    connect (commander_, &QWebSocket::pong, this, [this] (quint64, QByteArray const&) {liveness_.pong (liveClock_.elapsed ());});
  }
  if (!tci_loop1_) {
    tci_loop1_ = new QEventLoop  {this};
  }
  if (!tci_timer1_) {
    tci_timer1_ = new QTimer {this};
    tci_timer1_ -> setSingleShot(true);
    connect( tci_timer1_, &QTimer::timeout, tci_loop1_, &QEventLoop::quit);
    connect( this, &TCITransceiver::tci_done1, tci_loop1_, &QEventLoop::quit);
  }
  if (!tci_loop2_) {
    tci_loop2_ = new QEventLoop  {this};
  }
  if (!tci_timer2_) {
    tci_timer2_ = new QTimer {this};
    tci_timer2_ -> setSingleShot(true);
    connect( tci_timer2_, &QTimer::timeout, tci_loop2_, &QEventLoop::quit);
    connect( this, &TCITransceiver::tci_done2, tci_loop2_, &QEventLoop::quit);
  }
  if (!tci_loop3_) {
    tci_loop3_ = new QEventLoop  {this};
  }
  if (!tci_timer3_) {
    tci_timer3_ = new QTimer {this};
    tci_timer3_ -> setSingleShot(true);
    connect( tci_timer3_, &QTimer::timeout, tci_loop3_, &QEventLoop::quit);
    connect( this, &TCITransceiver::tci_done3, tci_loop3_, &QEventLoop::quit);
  }
  if (!tci_loop4_) {
    tci_loop4_ = new QEventLoop  {this};
  }
  if (!tci_timer4_) {
    tci_timer4_ = new QTimer {this};
    tci_timer4_ -> setSingleShot(true);
    connect( tci_timer4_, &QTimer::timeout, tci_loop4_, &QEventLoop::quit);
    connect( this, &TCITransceiver::tci_done4, tci_loop4_, &QEventLoop::quit);
  }
  if (!tci_timer5_) {
    tci_timer5_ = new QTimer {this};
    tci_timer5_ -> setSingleShot(true);
    // IC8TEM-Claude (22/12, voce 515): a pausa finita lo split che la radio non ha riacceso si richiede una volta ancora
    connect (tci_timer5_, &QTimer::timeout, this, [this] {
        if (tci_Ready && inConnected && !busy_split_ && requested_split_ && !split_) correct_split ();
      });
  }
  if (!tci_loop6_) {
    tci_loop6_ = new QEventLoop  {this};
  }
  if (!tci_timer6_) {
    tci_timer6_ = new QTimer {this};
    tci_timer6_ -> setSingleShot(true);
    connect( tci_timer6_, &QTimer::timeout, tci_loop6_, &QEventLoop::quit);
    connect( this, &TCITransceiver::tci_done6, tci_loop6_, &QEventLoop::quit);
  }
  if (!tci_loop7_) {
      tci_loop7_ = new QEventLoop  {this};
  }
  if (!tci_timer7_) {
      tci_timer7_ = new QTimer {this};
      tci_timer7_ -> setSingleShot(true);
      connect( tci_timer7_, &QTimer::timeout, tci_loop7_, &QEventLoop::quit);
      connect( this, &TCITransceiver::tci_done7, tci_loop7_, &QEventLoop::quit);
  }
  if (!tci_loop8_) {
      tci_loop8_ = new QEventLoop  {this};
  }
  if (!tci_timer8_) {
      tci_timer8_ = new QTimer {this};
      tci_timer8_ -> setSingleShot(true);
      connect( tci_timer8_, &QTimer::timeout, tci_loop8_, &QEventLoop::quit);
      connect( this, &TCITransceiver::tci_done8, tci_loop8_, &QEventLoop::quit);
  }

  tx_fifo = 0; tx_top_ = true;
  tci_Ready = false;
  reconnect_.reset ();
  if (linkTimer_) linkTimer_->stop ();
  msgBuffer_.clear ();
  ready_seen_ = false;
  ESDR3 = false;
  HPSDR = false;
  stream_channels_supported_ = false;
  band_change = false;
  startup_closed_ = false;   // voce 521
  split_corrections_ = 0;    // voce 515
  trxA = 0;
  trxB = 0;
  busy_rx_frequency_ = false;
  busy_mode_ = false;
  busy_other_frequency_ = false;
  busy_split_ = false;
  busy_drive_ = false;
  busy_PTT_ = false;
  busy_rx2_ = false;
  pending_ptt_off_ = false;   // voce 508
  ptt_on_sent_.invalidate ();
  ptt_off_resends_ = 0;
  mox_warned_ = false;
  wanted_ptt_ = false;   // voce 509
  foreign_stop_sent_.invalidate ();
  rx2_ = false;
  requested_rx2_ = false;
  started_rx2_ = false;
  split_ = false;
  requested_split_ = false;
  started_split_ = false;
  PTT_ = false;
  requested_PTT_ = false;
  mode_ = "";
  requested_mode_ = "";
  requested_rx_frequency_ = "";
  rx_frequency_ = "";
  requested_other_frequency_ = "";
  other_frequency_ = "";
  requested_drive_ = "";
  drive_ = "";
  drive_known_ = false;
  level_ = -54;
  txAtten = 45;
  power_ = 0;
  swr_ = 0;
  m_bufferPos = 0;
  m_downSampleFactor =4;
  m_ns = 999;
  audio_ = false;
  requested_stream_audio_ = false;
  stream_audio_ = false;
  _power_ = false;
  CAT_TRACE ("TCITransceiver entered TCI do_start and url " + url_.toString() + " rig_power:" + QString::number(rig_power_) + " rig_power_off:" + QString::number(rig_power_off_) + " tci_audio:" + QString::number(tci_audio_) + " do_snr:" + QString::number(do_snr_) + " do_pwr:" + QString::number(do_pwr_) + '\n');
  QElapsedTimer startup_elapsed;
  startup_elapsed.start ();
  nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::Server);   // voce 556
  commander_->open (url_);
  mysleep7(2000);
  send_split (false);   // voce 515: col numero del ricevitore (senza, ExpertSDR non lo riconosce)
  // IC8TEM-Claude (22/12, voce 521, revisione): chiuso dal server quando aveva gia' detto «acceso»: la radio risultava
  // collegata senza collegamento
  if (error_.isEmpty () && !inConnected && startup_closed_)
    throw error {startup_failure (tr ("TCI connection closed during startup"), true)};
  if (error_.isEmpty()) {
    tci_Ready = true;
    // voce 413: «Accendi la radio all'avvio» vale per il primo avvio di questo collegamento, non per le
    // riconnessioni automatiche (tci_resume): chi ha fermato l'SDR lo ritrova fermo
    bool const power_now = rig_power_;
    rig_power_ = false;
    nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::Answer);   // voce 556
    if (!_power_) {
      qint64 power_deadline_ms = 2000;
      if (power_now) {
        rig_power(true);
        power_deadline_ms = startup_elapsed.elapsed () + 1000;
      }
      // Readiness can precede power state in a later WebSocket message.
      while (!_power_ && inConnected && error_.isEmpty ()) {
        auto const remaining_ms = power_deadline_ms - startup_elapsed.elapsed ();
        if (remaining_ms <= 0) break;
        mysleep7 (static_cast<int> (remaining_ms));
      }
      if (!inConnected || !error_.isEmpty ()) {
        tci_Ready = false;
        throw error {error_.isEmpty ()
          ? startup_failure (tr ("TCI connection closed during startup"), startup_closed_)
          : startup_failure (error_, startup_closed_)};
      }
      if (!_power_) {
        tci_Ready = false;
        // IC8TEM-Claude (17/12, voce 460, verifica 451 R1-6): rig_power_ e' gia' stato azzerato sopra, quindi il
        // testo diceva sempre «non acceso» anche dopo un tentativo di accensione: conta power_now
        // IC8TEM-Claude (22/12, voce 521): la stessa frase di do_ptt, che dice che cosa premere
        throw error {startup_failure (power_now
          ? tr ("TCI: the SDR program could not be started (press Start/Power in ExpertSDR/Thetis)")
          : tr ("TCI: the SDR program is not started (press Start/Power in ExpertSDR/Thetis)"), false)};
      }
    }
    tci_Ready = true;
    if (rx_ == "1" && !rx2_) {
      rx2_enable (true);
      if (!rx2_) {
        tci_Ready = false;
        throw error {tr ("TCI RX2 could not be enabled")};
      }
    }
    if (tci_audio_) {
      nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::Audio);   // voce 556
      stream_audio (true);
      mysleep7(500);
      if (!stream_audio_) {
        tci_Ready = false;
        if (!inConnected) throw error {startup_failure (tr ("TCI connection closed during startup"), startup_closed_)};   // voce 521
        throw error {tr ("TCI Audio could not be switched on")};
      }
    }
    if (ESDR3) {
      const QString cmd = CmdRxSensorsEnable + SmDP + (do_snr_ ? "true" : "false") + SmCM + "500" +  SmTZ;
      sendTextMessage(cmd);
    } else if (do_snr_) {
      const QString cmd = CmdSmeter + SmDP + rx_ + SmCM + "0" +  SmTZ;
      sendTextMessage(cmd);
    }
    liveness_.connected (liveClock_.elapsed ());   // voce 485: da qui si controlla che il server sia vivo
    if (inConnected) nbm::tcistart::openings ().other ();   // voce 521
    // IC8TEM-Claude (22/12, voce 515): split trovato acceso e non ancora spento dalla radio (Fake It e Nessuno non lo
    // chiedono mai: la TX uscirebbe sul VFO B)
    if (split_) rig_split ();
    foreign_tx_check ();   // voce 509: radio trovata gia' in TX
    nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::FirstRead);   // voce 556
    do_poll ();
    if (ESDR3) {
      const QString cmd = CmdTxSensorsEnable + SmDP + (do_pwr_ ? "true" : "false") + SmCM + "500" +  SmTZ;
      sendTextMessage(cmd);
    }
    if (stream_audio_) do_audio(true);

    CAT_TRACE ("TCITransceiver started\n");
    return 0;
  } else {
    CAT_TRACE("TCITransceiver not started with error " + error_ + '\n');

    throw error {startup_failure (error_, startup_closed_)};
  }
}

void TCITransceiver::do_stop ()
{
  nbm::rigpassband::clear ();   // IC8TEM-Claude (11/12, voce 253, revisione): radio chiusa, niente limite vecchio
  bool const endingContinuous = m_receivePolicy == ReceivePolicy::ContinuousJtty;
  if (m_receivePolicy == ReceivePolicy::ContinuousJtty) audio_ = false;
  receive_discontinuity (JttyReceiveReason::SourceChanged);
  m_receivePolicy = ReceivePolicy::Timed;
  m_receiveContext = 0;
  m_jttyPublisher.setContext (0);
  if (endingContinuous) Q_EMIT continuousReceptionStopped (m_jttyPublisher.mailbox ());
  CAT_TRACE ("TCITransceiver TCI close\n");
  if (!commander_) return;
  // IC8TEM-Claude (18/12, voce 508, revisione): radio chiusa durante o subito dopo una TX (anche dentro l'attesa
  // della conferma del PTT-on): l'OFF parte prima di chiudere il collegamento, un OFF in piu' non fa danni
  pending_ptt_off_ = false;
  if (inConnected && (PTT_ || requested_PTT_))
    {
      CAT_WARNING ("TCI: chiusura con la radio in TX o con un PTT in corso: mando l'OFF");
      sendTextMessage (trx_command (false));
      // IC8TEM-Claude (22/12, voce 515, revisione): il margine per l'OFF lo dava l'attesa dello split, che ora finisce
      // subito se lo split e' gia' spento
      if (tci_Ready)
        {
          QElapsedTimer margin;
          margin.start ();
          while (inConnected && PTT_ && margin.elapsed () < 300)
            {
              QEventLoop loop;
              QTimer::singleShot (50, &loop, &QEventLoop::quit);
              ++wait_depth_;
              loop.exec ();
              --wait_depth_;
              if (!commander_) return;   // chiusa intanto da un altro stop
            }
        }
    }
  wanted_ptt_ = false;   // voce 509
  if (tci_Ready && inConnected) rx_gain_restore ();   // voce 91: il guadagno RX torna com'era
  agc_gain_known_ = false;      // alla riapertura si rilegge il valore della radio
  agc_gain_manual_ = false;
  // IC8TEM-Claude (12/12, revisione della sessione generale): chiudendo la radio l'SDR lasciato a 12000 torna a 48000
  if (tci_Ready && inConnected)
    if (auto const rate = nbm::tciopt::rateOnStop (nbm::tciopt::sent12k, stream_audio_ || requested_stream_audio_))
      sendTextMessage (CmdAudioSR + SmDP + QString::number (rate) + SmTZ);
  if (stream_audio_ && tci_Ready && inConnected && _power_) {
    stream_audio (false);
    mysleep7(500);
    CAT_TRACE ("TCI audio closed\n");
  }
  if (tci_Ready && inConnected && _power_) {
    requested_other_frequency_ = "";
    requested_split_ = false;
    // voce 515: col numero del ricevitore; dentro un'altra attesa dello split il comando parte senza aspettare
    if (busy_split_) send_split (false);
    else rig_split();
    if (!started_rx2_ && rx2_) {
      rx2_enable (false);
    }
  }
  // IC8TEM-Claude (16/12, voce 413): niente spegnimento dell'SDR qui (do_stop c'e' anche a ogni riavvio del
  // CAT) ne' altrove: l'SDR TCI puo' servire altri client (altre istanze, JTDX, logger), uno stop li fermerebbe tutti.
  tci_Ready = false;
  foreign_tx_check ();   // voce 509: radio chiusa, avviso tolto
  reconnect_.reset ();
  if (linkTimer_) linkTimer_->stop ();
  if (commander_)
  {
    if (inConnected) commander_->close(QWebSocketProtocol::CloseCodeNormal,"end");
    inConnected = false;
    delete commander_, commander_ = nullptr;
    CAT_TRACE ("deleted commander & closed websocket & deleted:");
  }
  // The wait helpers are parent-owned and reused when the adapter restarts.
  if (tci_timer1_)
  {
    if (tci_timer1_->isActive()) tci_timer1_->stop();
    CAT_TRACE ("timer1 ");
  }
  if (tci_loop1_)
  {
    tci_loop1_->quit();
    CAT_TRACE ("loop1 ");
  }
  if (tci_timer2_)
  {
    if (tci_timer2_->isActive()) tci_timer2_->stop();
    CAT_TRACE ("timer2 ");
  }
  if (tci_loop2_)
  {
    tci_loop2_->quit();
    CAT_TRACE ("loop2 ");
  }
  if (tci_timer3_)
  {
    if (tci_timer3_->isActive()) tci_timer3_->stop();
    CAT_TRACE ("timer3 ");
  }
  if (tci_loop3_)
  {
    tci_loop3_->quit();
    CAT_TRACE ("loop3 ");
  }
  if (tci_timer4_)
  {
    if (tci_timer4_->isActive()) tci_timer4_->stop();
    CAT_TRACE ("timer4 ");
  }
  if (tci_loop4_)
  {
    tci_loop4_->quit();
    CAT_TRACE ("loop4 ");
  }
  if (tci_timer5_)
  {
    if (tci_timer5_->isActive()) tci_timer5_->stop();
    CAT_TRACE ("timer5 ");
  }
  Q_EMIT tci_done5 ();   // voce 515: un'attesa dello split in corso finisce qui
  if (tci_timer6_)
  {
    if (tci_timer6_->isActive()) tci_timer6_->stop();
    CAT_TRACE ("timer6 ");
  }
  if (tci_loop6_)
  {
    tci_loop6_->quit();
    CAT_TRACE ("loop6 ");
  }
  if (tci_timer7_)
  {
      if (tci_timer7_->isActive()) tci_timer7_->stop();
      CAT_TRACE ("timer7 ");
  }
  if (tci_loop7_)
  {
      tci_loop7_->quit();
      CAT_TRACE ("loop7 ");
  }
  if (tci_timer8_)
  {
      if (tci_timer8_->isActive()) tci_timer8_->stop();
      CAT_TRACE ("timer8 ");
  }
  if (tci_loop8_)
  {
      tci_loop8_->quit();
      CAT_TRACE ("loop8 ");
  }

  if (wrapped_) wrapped_->stop ();
  CAT_TRACE ("& closed TCITransceiver\n");
}

void TCITransceiver::onMessageReceived(const QString &str)
{
  liveness_.heard (liveClock_.elapsed ());   // voce 485
  // IC8TEM-Claude (9/12, voce 36): un comando puo' arrivare spezzato in due messaggi WebSocket; i pezzi si
  // riuniscono. Un pezzo finale senza «;» passa appena arriva il comando dopo, o comunque dopo 50 ms.
  auto const parts = msgBuffer_.feed (str, [this] (QString const& head) {return mapCmd_.contains (head);});
  if (!parts.isEmpty ()) processMessage (parts.join (';'));
  if (msgBuffer_.hasPending ())
    {
      if (!msgFlushTimer_)
        {
          msgFlushTimer_ = new QTimer {this};
          msgFlushTimer_->setSingleShot (true);
          connect (msgFlushTimer_, &QTimer::timeout, this, &TCITransceiver::flushPendingMessage);
        }
      msgFlushTimer_->start (50);
    }
  else if (msgFlushTimer_) msgFlushTimer_->stop ();
}

void TCITransceiver::flushPendingMessage ()
{
  auto const parts = msgBuffer_.flush ();
  if (!parts.isEmpty ()) processMessage (parts.join (';'));
}

void TCITransceiver::processMessage(const QString &str)
{
  qDebug() << "From WEB" << str;
  QStringList cmd_list = str.split(";", SkipEmptyParts);
  for (QString cmds : cmd_list){
    QStringList cmd = cmds.split(":", SkipEmptyParts);
    if (cmd.isEmpty ()) continue;
    QStringList args = cmd.last().split(",", SkipEmptyParts);
    Tci_Cmd const idCmd = mapCmd_.value (cmd.first (), Cmd_Unknown);   // voce 728: [] aggiungeva i nomi sconosciuti
    if (idCmd != Cmd_Power && idCmd != Cmd_SWR && idCmd != Cmd_Smeter && idCmd != Cmd_AppFocus && idCmd != Cmd_RxSensors && idCmd != Cmd_TxSensors) { CAT_DEBUG ("TCI received: " + cmds); printf("%s TCI message received:|%s| ",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),str.toStdString().c_str()); printf("idCmd : %d args : %s\n",idCmd,args.join("|").toStdString().c_str());}
    qDebug() << cmds << idCmd;
    if (idCmd <=0) continue;

    switch (idCmd) {
      case Cmd_Smeter:
        if (!has_required_args (args, 3)) break;
        if(args.at(0)==rx_ && args.at(1) == "0") level_ = args.at(2).toInt() + 73;
        break;
      case Cmd_FilterBand:
        // IC8TEM-Claude (11/12, voce 253, JTDX «Use Rig Rx bw info»): rx_filter_band:trx,basso,alto in Hz
        if (!has_required_args (args, 3)) break;
        if (args.at (0) == rx_) nbm::rigpassband::set (args.at (1).toInt (), args.at (2).toInt ());
        break;
      case Cmd_RxSensors:
        if (!has_required_args (args, 2)) break;
        if(args.at(0)==rx_) level_ = args.at(1).split(".")[0].toInt() + 73;
        printf("Smeter=%d\n",level_);
        break;
      case Cmd_TxSensors:
        if (!has_required_args (args, 5)) break;
        if(args.at(0)==rx_) {
          int power;
          int swr;
          if (!decimal_tenths (args.at (3), &power) ||
              !decimal_tenths (args.at (4), &swr)) break;
          power_ = power;
          swr_ = swr;
          printf("Power=%d SWR=%d\n",power_,swr_);
        }
        break;
      case Cmd_SWR:
        if (!has_required_args (args, 1)) break;
        printf("%s Cmd_SWR : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        {
          int swr;
          if (!decimal_tenths (args.at (0), &swr)) break;
          swr_ = swr;
        }
        break;
      case Cmd_Power:
        if (!has_required_args (args, 1)) break;
        {
          int power;
          if (!decimal_tenths (args.at (0), &power)) break;
          power_ = power;
        }
        printf("%s Cmd_Power : %s %d\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str(),power_);
        break;
      case Cmd_VFO:
      {
        printf("%s Cmd_VFO : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        printf("band_change:%d busy_other_frequency_:%d timer1_remaining:%d timer2_remaining:%d",band_change,busy_other_frequency_,tci_timer7_->remainingTime(),tci_timer2_->remainingTime());
        if (!has_required_args (args, 1) || args.at (0) != rx_) break;
        if (!has_required_args (args, 3)
            || (args.at (1) != "0" && args.at (1) != "1"))
          {
            error_ = tr ("TCI sent an invalid VFO frequency");
            CAT_TRACE (error_);
            break;
          }
        Frequency received_frequency;
        if (!TciProtocol::parse_frequency (args.at (2), &received_frequency))
          {
            error_ = tr ("TCI sent an invalid VFO frequency");
            CAT_TRACE (error_ + ": " + args.at (2));
            break;
          }
        auto const received_frequency_text = QString::number (received_frequency);
        if(args.at(1) == "0") {
          rx_frequency_ = received_frequency_text;
          update_rx_frequency (received_frequency, RigFrequency::Basis::Readback);
          CAT_TRACE("Rx VFO Frequency from SDR is :");
          CAT_TRACE(rx_frequency_);
          if (!tci_Ready && requested_rx_frequency_.isEmpty()) requested_rx_frequency_ = rx_frequency_;
          if (busy_rx_frequency_ && rx_frequency_ == requested_rx_frequency_) {
            printf (" cmdvfo0 done1");
            tci_done7();
          } else if (!tci_timer2_->isActive() && split_) {
            printf (" cmdvfo0 timer2 start 210");
            tci_timer2_->start(210);
          }
        }
        else {
          other_frequency_ = received_frequency_text;
          if (split_ || busy_other_frequency_)
            update_other_frequency (received_frequency, RigFrequency::Basis::Readback);
          CAT_TRACE("Tx VFO (other) Frequency from SDR is :");
          CAT_TRACE(other_frequency_);
          if (!tci_Ready && requested_other_frequency_.isEmpty()) requested_other_frequency_ = other_frequency_;
          if (band_change && tci_timer7_->isActive()) {
            printf (" cmdvfo1 done1");
            band_change = false;
            tci_timer2_->start(210);
          } else if (busy_other_frequency_ && other_frequency_ == requested_other_frequency_) {
            printf (" cmdvfo1 done2");
            tci_done2();
          } else if (tci_timer2_->isActive() && !busy_other_frequency_) {
            printf (" cmdvfo1 timer2 reset 210");
            tci_timer2_->start(210);
          } else if (other_frequency_ != requested_other_frequency_ && tci_Ready && split_
                     && !busy_other_frequency_ && !tci_timer2_->isActive()) {
            printf (" cmdvfo1 timer2 start 210");
            tci_timer2_->start(210);
          }
        }
        break;
      }
      case Cmd_Mode:
        printf("%s Cmd_Mode : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if (!has_required_args (args, 2)) break;
        if(args.at(0)==rx_) {
          if (ESDR3 || HPSDR) {
            if (args.at(1) == "0" ) {
              if (!has_required_args (args, 3)) break;
              mode_ = args.at(2).toLower();
            } else {
              mode_ = args.at(1).toLower();
            }
          } else mode_ = args.at(1);
          observe_mode (get_mode ());
          if (busy_mode_) {
            if (requested_mode_.isEmpty() || requested_mode_ == mode_) tci_done8();
            return;
          }
        }
        break;
      case Cmd_SplitEnable:
        printf("%s Cmd_SplitEnable : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if (!has_required_args (args, 2)) break;
        if(args.at(0)==rx_) {
          // NBMODES-IC8TEM: ExpertSDR accende lo split da solo (cambio banda, VFO B). Se NBMODES
          // non lo ha chiesto (per esempio con "Fake It"), lo si rispegne subito senza segnalarlo
          // come stato della radio: altrimenti la trasmissione esce sul VFO B e il "Fake It"
          // fallisce con "Emulated split mode requires rig to be in simplex mode".
          if (args.at(1) == "true" && tci_Ready && !requested_split_) {
            CAT_DEBUG ("TCI: split enabled by the SDR itself, switching it off (NBMODES did not request split)");
            const QString off = CmdSplitEnable + SmDP + rx_ + SmCM + "false" + SmTZ;
            sendTextMessage (off);
            break;
          }
          if (args.at(1) == "false") split_ = false;
          else if (args.at(1) == "true") split_ = true;
          if (!tci_Ready) {started_split_ = split_;}
          // IC8TEM-Claude (10/12, voce 120): rig_split aspetta la SUA risposta. Prima qualunque split_enable
          // (per esempio la conferma in ritardo dello «split_enable:false» mandato all'avvio) chiudeva
          // l'attesa e lo split risultava non acceso: «TCI failed to enable split» sotto carico (prova
          // split_and_tx_vfo_settle_before_ptt instabile). Un'altra risposta lascia correre l'attesa.
          else if (busy_split_) {if (split_ == requested_split_) tci_done5();}
          else if (requested_split_ == split_) {}   // confermato
          // IC8TEM-Claude (22/12, voce 515, IW2DNI: split «Rig» spento da ExpertSDR al cambio di banda): qui si manda
          // solo il comando. Aspettare la risposta non si puo' (siamo dentro la lettura del websocket: un messaggio
          // nuovo non arriva finche' non si esce); la conferma la controlla il timer e, prima della TX, rig_split
          else if (!tci_timer5_->isActive()) correct_split ();
        }
        break;
      case Cmd_Drive:
        printf("%s Cmd_Drive : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if ((!ESDR3 && !HPSDR && !has_required_args (args, 1)) || ((ESDR3 || HPSDR) && !has_required_args (args, 2))) break;
        if((!ESDR3 && !HPSDR) || args.at(0)==rx_) {
          if (ESDR3 || HPSDR) drive_ = args.at(1); else drive_ = args.at(0);
          if (requested_drive_.isEmpty()) requested_drive_ = drive_;
          busy_drive_ = false;
          // IC8TEM-Claude (10/12, voce 120): la potenza del programma SDR (drive, 0-100 %) va al cursore
          // Potenza della finestra (voce 47), sia come risposta alla lettura sia quando l'operatore la
          // cambia in ExpertSDR/Thetis. NBMODES la scrive solo quando l'operatore muove il cursore.
          bool ok {false};
          double const value = drive_.toDouble (&ok);
          if (ok && std::isfinite (value))
            {
              drive_known_ = true;
              Q_EMIT rf_power_level (true, qBound (0, int (std::lround (value)), 100));
            }
        }
        break;
      case Cmd_Volume:
        break;
      case Cmd_AgcGain:
        // IC8TEM-Claude (voce 91): agc_gain:<rx>,<dB>; risposta, eco del nostro comando o manopola dell operatore
        if (!has_required_args (args, 2) || args.at (0) != rx_) break;
        {
          bool ok {false};
          double const g = args.at (1).toDouble (&ok);
          if (!ok) break;
          int const gain = int (std::lround (g));
          bool const echo = agc_gain_await_echo_;
          agc_gain_await_echo_ = false;
          if (!agc_gain_known_)
            {
              agc_gain_base_ = gain;          // prima lettura: centro dei limiti
              agc_gain_changed_ = false;
            }
          else if (gain != agc_gain_ && !echo)
            {
              // cambio fatto dall operatore (manopola o ExpertSDR): il suo valore resta e NBMODES smette di regolare
              if (!agc_gain_manual_)
                CAT_INFO ("TCI (voce 91): agc_gain messo a mano a " << gain << " dB, regolazione automatica ferma");
              agc_gain_base_ = gain;
              agc_gain_changed_ = false;
              agc_gain_manual_ = true;
              agc_gain_pending_ = 0;
            }
          agc_gain_ = gain;
          bool const first = !agc_gain_known_;
          agc_gain_known_ = true;
          if (first && agc_gain_pending_)
            {
              int const step = agc_gain_pending_;
              agc_gain_pending_ = 0;
              rx_gain_step (step);
            }
        }
        break;
      case Cmd_Trx:
        printf("%s Cmd_Trx : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if (!has_required_args (args, 2)) break;
        if(args.at(0)==rx_) {
          if (args.at(1) == "false") PTT_ = false;
          else if (args.at(1) == "true") PTT_ = true;
          foreign_tx_check ();   // voce 509
          if (tci_Ready && requested_PTT_ == PTT_) tci_done3();
          // voce 509: il «false» in ritardo di uno stop alla TX estranea non annulla il PTT-on che NBMODES sta chiedendo
          else if (tci_Ready && !PTT_ && busy_PTT_ && requested_PTT_
                   && foreign_stop_sent_.isValid () && foreign_stop_sent_.elapsed () < 3000) {}
          else if (tci_Ready && !PTT_) {
            requested_PTT_ = PTT_;
            update_PTT(PTT_);
            power_ = 0; if (do_pwr_) update_power (0);
            swr_ = 0; if (do_pwr_) update_swr (0);
          }
          // IC8TEM-Claude (18/12, voce 508): la radio dice TX ma NBMODES ha chiesto RX. Entro 2 s dal NOSTRO PTT-on
          // e' la coda di quell'ON (il «true» tardivo delle 17:03 di IW2DNI): si rimanda l'OFF (al massimo 3 volte).
          // Revisione: misurata dall'OFF la finestra spegneva anche il MOX dato a mano o la TX di un altro client TCI
          // nei 5 s dopo la fine della nostra TX; dall'ON (una TX FT8 dura 13 s) non succede. Il resto si lascia
          // e l'avviso nel registro si scrive una volta per episodio
          // voce 509: non vale se la TX la vuole ancora NBMODES (la radio ha detto RX e di nuovo TX a meta' trasmissione)
          else if (tci_Ready && PTT_ && !requested_PTT_ && !wanted_ptt_) {
            qint64 const sinceOn = ptt_on_sent_.isValid () ? ptt_on_sent_.elapsed () : -1;
            if (nbm::tciptt::resendOff (PTT_, requested_PTT_, busy_PTT_, sinceOn, ptt_off_resends_)) {
              ++ptt_off_resends_;
              CAT_WARNING ("TCI: la radio e' andata in TX " << sinceOn << " ms dopo il PTT-on di NBMODES, gia' spento: OFF ripetuto ("
                           << ptt_off_resends_ << "/" << nbm::tciptt::kMaxResends << ")");
              sendTextMessage (trx_command (false));
            } else if (!busy_PTT_ && !mox_warned_) {
              mox_warned_ = true;
              CAT_WARNING ("TCI: la radio e' in TX senza richiesta di NBMODES (MOX dall'SDR o un altro programma?): avviso dopo "
                           << nbm::tciptt::kForeignWarnMs / 1000 << " s, stop dopo " << nbm::tciptt::kForeignStopMs / 1000 << " s");
            }
          }
        }
        break;
      case Cmd_AudioStart:
        printf("%s Cmd_AudioStart : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if (!has_required_args (args, 1)) break;
        if(args.at(0)==rx_) {
          stream_audio_ = true;
          if (tci_Ready) {
            printf ("cmdaudiostart done1\n");
            tci_done7();
          }
        }
        break;
      case Cmd_RxEnable:
        printf("%s Cmd_RxEnable : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if (!has_required_args (args, 2)) break;
        if(args.at(0)=="1") {
          if (args.at(1) == "false") rx2_ = false;
          else if (args.at(1) == "true") rx2_ = true;
          if(!tci_Ready) {requested_rx2_ = rx2_; started_rx2_ = rx2_;}
          else if (tci_Ready && busy_rx2_ && requested_rx2_ == rx2_) {
            tci_done4();
          }
        }
        break;
      case Cmd_AudioStop:
        printf("%s CmdAudioStop : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if (!has_required_args (args, 1)) break;
        if(args.at(0)==rx_) {
          stream_audio_ = false;
          if (tci_Ready) {
            printf ("cmdaudiostop done1\n");
            tci_done7();
          }
        }
        break;
      case Cmd_Start:
        printf("%s CmdStart : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        _power_ = true;
        printf ("cmdstart done1\n");
        if (tci_Ready) {
          tci_done7();
        }
        break;
      case Cmd_Stop:
        printf("%s CmdStop : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if (tci_Ready && PTT_) {
          PTT_ = false;
          requested_PTT_ = PTT_;
          update_PTT(PTT_);
          power_ = 0; if (do_pwr_) update_power (0);
          swr_ = 0; if (do_pwr_) update_swr (0);
          m_state = Idle;
          if (m_jttyDrainTimer && m_jttyDrainTimer->isActive ()) m_jttyDrainTimer->stop ();
          Q_EMIT tci_mod_active(m_state != Idle);
        }
        _power_ = false;
        foreign_tx_check ();   // voce 509
        if (tci_timer1_->isActive()) {
          printf ("cmdstop done1\n");
          tci_done1();
        } else {
          tci_Ready = false;
        }
        break;
      case Cmd_Version:
        printf("%s CmdVersion : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if (!has_required_args (args, 1)) break;
        if(args.at(0)=="ExpertSDR3") ESDR3 = true;
        else if (args.at(0)=="Thetis") HPSDR = true;
        stream_channels_supported_ = has_required_args (args, 2)
          && TciStream::protocol_has_channels (args.at (1));
        break;
      case Cmd_Device:
        printf("%s CmdDevice : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        if (!has_required_args (args, 1)) break;
        if((args.at(0)=="SunSDR2DX" || args.at(0)=="SunSDR2PRO") && !ESDR3) tx_top_ = false;
        printf ("tx_top_:%d\n",tx_top_);
        break;
      case Cmd_Ready:
        printf("%s CmdReady : %s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),args.join("|").toStdString().c_str());
        ready_seen_ = true;
        tci_done7();
        break;

      default:
        break;
    }
  }
}

void TCITransceiver::sendTextMessage(const QString &message)
{
  if (inConnected) {
    commander_->sendTextMessage(message);
    CAT_DEBUG ("TCI sent: " + message);
  } else {
    CAT_DEBUG ("TCI command NOT sent (not connected): " + message);
  }
}

void TCITransceiver::onBinaryReceived(const QByteArray &data)
{
  auto const * pStream = TciStream::header (data);
  if (!pStream) {
    liveness_.heard (liveClock_.elapsed ());   // voce 485
    return;
  }
  // IC8TEM-Claude (17/12, voce 485): ogni pacchetto e' un segno di vita; l'audio RX del nostro ricevitore conta anche
  // come audio arrivato (prima del controllo di audio_: il flusso c'e' anche col Monitor spento)
  if (pStream->type == TciStream::RxAudioStream && pStream->receiver == rx_.toUInt ()) liveness_.audio (liveClock_.elapsed ());
  else liveness_.heard (liveClock_.elapsed ());

  if (pStream->type != last_type) {
    last_type = pStream->type;
  }
  if (pStream->type == TciStream::IqStream){
    if (!TciStream::has_complete_float_payload (data, pStream->length)) {
      return;
    }
    bool tx = false;
    if (pStream->receiver == 0){
      tx = trxA == 0;
      trxA = 1;
    }
    if (pStream->receiver == 1) {
      tx = trxB == 0;
      trxB = 1;
    }
    printf("sendIqData\n");
    emit sendIqData(pStream->receiver,pStream->length,
                    const_cast<float *> (TciStream::float_payload (data)),tx);
    qDebug() << "IQ" << data.size() << pStream->length;
  } else if (pStream->type == TciStream::RxAudioStream && audio_  && pStream->receiver == rx_.toUInt()) {
    if (!TciStream::has_complete_float_payload (data, pStream->length)) {
      receive_discontinuity (JttyReceiveReason::InputError);
      return;
    }
    // IC8TEM-Claude (12/12, JTDX rc8): flusso a 12000 Hz -> niente decimazione (fattore 1), a 48000 -> fattore 4.
    // Altre frequenze (o 0 in un'intestazione incompleta): resta il fattore di prima (all'avvio 4, cioe' 48000).
    if (auto const f = nbm::tciopt::factorFor (pStream->sampleRate); f)
      {
        unsigned const down = f == 4u ? 1u : 4u;
        if (down != m_downSampleFactor)
          {
            CAT_INFO ("TCI: audio RX a " << pStream->sampleRate << " Hz (decimazione " << down << ")");
            receive_discontinuity (JttyReceiveReason::SourceChanged);   // revisione: il blocco a meta' va chiuso
            QMutexLocker lock {&dec_data_mutex ()};
            m_downSampleFactor = down;
            m_bufferPos = 0;
            m_downsampleState.fill (0);
          }
      }
    writeAudioData(const_cast<float *> (TciStream::float_payload (data)),pStream->length);
  } else if (pStream->type == TciStream::TxChrono) {
    Q_EMIT txChronoDiagnostic (QStringLiteral ("transceiver received request"),
                               data.size (), TciStream::HeaderSize);
    if (pStream->receiver != rx_.toUInt()) {
      Q_EMIT txChronoDiagnostic (QStringLiteral ("transceiver rejected receiver %1 (expected %2)")
                                 .arg (pStream->receiver).arg (rx_.toUInt ()),
                                 data.size (), TciStream::HeaderSize);
      return;
    }
    quint32 channels;
    // IC8TEM-Claude (12/12, JTDX rc8): il TX_CHRONO a 12000 Hz si accetta; il generatore resta a 48000 (audioSampleRate)
    // e si manda un campione ogni 4 (txFactor), cosi' simboli, rampe e CW ID restano quelli provati
    unsigned const txFactor = pStream->sampleRate == 12000u ? 4u : 1u;
    if (!TciStream::valid_tx_chrono (*pStream, stream_channels_supported_,
                                     txFactor == 4u ? 12000u : audioSampleRate, &channels)) {
      Q_EMIT txChronoDiagnostic (QStringLiteral ("transceiver rejected request header "
                                                "(rate=%1/%2 format=%3 codec=%4 length=%5 channels=%6 channelField=%7)")
                                 .arg (pStream->sampleRate).arg (txFactor == 4u ? 12000u : audioSampleRate).arg (pStream->format)
                                 .arg (pStream->codec).arg (pStream->length).arg (pStream->channels)
                                 .arg (stream_channels_supported_),
                                 data.size (), TciStream::HeaderSize);
      return;
    }
    Q_EMIT txChronoDiagnostic (QStringLiteral ("transceiver validated request"),
                               data.size (), TciStream::HeaderSize);

    qint64 generatedScalars {0};
    {
      std::unique_lock<std::mutex> lock {mtx_};
      tx_fifo += 1; tx_fifo &= 7;
      if (!TciStream::prepare_tx_audio_frame (&m_tx1[tx_fifo], *pStream, channels)) {
        lock.unlock ();
        Q_EMIT txChronoDiagnostic (QStringLiteral ("transceiver could not frame reply"), 0,
                                   TciStream::HeaderSize + pStream->length * sizeof (float));
        return;
      }

      auto * response = TciStream::header (&m_tx1[tx_fifo]);
      auto * payload = TciStream::float_payload (&m_tx1[tx_fifo]);
      if (txFactor == 1u) {
        auto generated = readAudioData (payload, response->length, channels, txAtten);
        generatedScalars = generated;
        if (generated < response->length) {
          generatedScalars += readAudioData (payload + generated,
                                             response->length - generated,
                                             channels, txAtten);
        }
      } else {
        // 12000 Hz: frames <= MaxFloatSamples, quindi l'onda a 48000 (4 volte) sta nei 16 bit di readAudioData
        qint64 const frames = response->length / channels;
        qint32 const frames48 = qint32 (frames * txFactor);
        m_txScratch.assign (std::size_t (frames48), 0.f);
        qint32 generated48 = readAudioData (m_txScratch.data (), frames48, 1u, txAtten);
        if (generated48 < frames48)
          generated48 += readAudioData (m_txScratch.data () + generated48, frames48 - generated48, 1u, txAtten);
        nbm::tciopt::decimate (m_txScratch.data (), frames, txFactor, channels, payload);
        generatedScalars = qint64 (generated48 / qint32 (txFactor)) * channels;
      }
      tx_fifo2 = tx_fifo;
    }

    auto const& reply = m_tx1[tx_fifo2];
    auto const reply_size = reply.size ();
    if (!inConnected) {
      Q_EMIT txChronoDiagnostic (QStringLiteral ("transceiver disconnected before reply"),
                                 0, reply_size);
      return;
    }
    auto const sent = commander_->sendBinaryMessage (reply);
    Q_EMIT txChronoDiagnostic (QStringLiteral ("transceiver reply send"), sent, reply_size);
    if (sent != reply_size) {
      return;
    }

    // A generated source frame is committed only when its containing WebSocket
    // response is sent completely; protocol padding past the source extent is
    // not evidence that omitted source audio reached the radio.
    qint64 const frames = TxEvidence::interleavedFrameCount (generatedScalars,
                                                             int (channels));
    m_tciSuccessfullyWrittenFrames += frames * txFactor;   // conteggi a 48000 Hz, come m_ic e sample_rate_hz
    emit_tci_playout_snapshot (false, m_state == Idle);
  }
}

void TCITransceiver::enqueue_jtty_pcm (QByteArray const& samples,
                                       TxAudioQueueEpoch epoch,
                                       qint64 enqueueId) noexcept
{
  if (samples.isEmpty () || samples.size () % int (sizeof (qint16)))
    {
      Q_EMIT jtty_enqueue_failed (
        epoch, enqueueId, TxAudioQueueEnqueueFailure::Capacity);
      return;
    }

  qint64 const count = samples.size () / int (sizeof (qint16));
  qint16 const * pcm = reinterpret_cast<qint16 const *> (samples.constData ());
  auto const result = m_txAudioQueue.enqueue (pcm, count, epoch);
  if (!result.accepted)
    {
      if (epoch == result.progress.epoch)
        {
          CAT_WARNING ("JTTY TCI transmit FIFO overflow; rejecting PCM enqueue\n");
        }
      else
        {
          CAT_DEBUG ("JTTY TCI transmit queue epoch changed; rejecting stale PCM enqueue\n");
        }
      Q_EMIT jtty_enqueue_failed (epoch, enqueueId, result.failure);
      return;
    }
  Q_EMIT jtty_enqueue_accepted (enqueueId, count, result.progress);
}

void TCITransceiver::clear_jtty_pcm (TxAudioQueueEpoch epoch) noexcept
{
  m_txAudioQueue.clear (epoch);
  // PCM enqueue and TxChrono consumption both run on this rig thread.
  m_txAudioQueue.applyPendingReset ();
}

void TCITransceiver::poll_jtty_drain ()
{
  // TCI audio is pulled while responding to TxChrono packets. Emitting the
  // completion signal here keeps Qt work out of that packet/audio path.
  if (m_state == Idle || m_tuning || m_txMode != "JTTY") return;
  auto const current = m_txAudioQueue.progress ();
  if (current.epoch.isValid ()
      && (current.epoch != m_jttyLastProgress.epoch
          || current.served_samples != m_jttyLastProgress.served_samples
          || current.total_samples != m_jttyLastProgress.total_samples))
    {
      m_jttyLastProgress = current;
      Q_EMIT jtty_progress (current);
    }
  auto const drain = m_txAudioQueue.takeDrainReady ();
  if (drain.ready)
    {
      Q_EMIT jtty_drained (drain);
    }
}

void TCITransceiver::clear ()
{
  m_receiveAudioProducer.reset (m_period);
  m_bufferPos = 0;
}

quint32 TCITransceiver::writeAudioData (float * data, qint32 maxSize)
{
  if (dec_data_input_blocked ())
    {
      receive_discontinuity (JttyReceiveReason::Replay);
      return maxSize;
    }

  QVector<qint64> frame_counts;
  QVector<ReceiveAudio> audio;
  bool continuousNotify = false;
  bool const continuous = m_receivePolicy == ReceivePolicy::ContinuousJtty;
  qint64 const now = utc_msecs ();
  qint64 const packetFrames = maxSize / static_cast<qint32> (rxChannels);
  // IC8TEM-Claude (12/12): a 12000 Hz (decimazione 1) il pacchetto dura 4 volte di piu' a parita' di campioni
  quint32 const rxRate = m_downSampleFactor == 1u ? 12000u : audioSampleRate;
  qint64 const packetDurationMs = rxRate
    ? qRound64 (1000.0 * packetFrames / rxRate) : 0;
  qint64 const packetStartUtc = now - packetDurationMs;
  qint64 ms0 = now % 86400000;
  unsigned mstr = continuous ? 0 : ms0 % int(1000.0*m_period);

  if(data == NULL) {
    QMutexLocker lock {&dec_data_mutex ()};
    if (dec_data_input_blocked ()) return maxSize;
    if(!continuous && mstr < m_lastPeriodOffsetMs/2) { //When mstr has wrapped around to 0, restart the buffer
      clear ();
    }
    m_lastPeriodOffsetMs=mstr;
    return maxSize;    // we drop any data past the end of the buffer on
    // the floor until the next period starts
  }

  double const receiveGain = std::pow (10.0, 0.05 * rxAtten);

  {
    QMutexLocker lock {&dec_data_mutex ()};
    auto& producer = m_receiveAudioProducer.data ();
    if (dec_data_input_blocked ()) {
      receive_discontinuity (JttyReceiveReason::Replay);
      return maxSize;
    }

    if(!continuous && mstr < m_lastPeriodOffsetMs/2) { //When mstr has wrapped around to 0, restart the buffer
      clear ();
    }
    m_lastPeriodOffsetMs=mstr;
    if (continuous) continuousNotify = m_jttyPublisher.begin (packetStartUtc);

    // no torn frames
    Q_ASSERT (!(maxSize % static_cast<qint32> (rxChannels)));

    // these are in terms of input frames (not down sampled)
    size_t framesAcceptable (continuous ? maxSize / rxChannels : (sizeof producer.d2 /
                                 sizeof producer.d2[0] - m_receiveAudioProducer.frames ()) * m_downSampleFactor);
    size_t framesAccepted (qMin (static_cast<size_t> (maxSize /
                                                      rxChannels), framesAcceptable));

    if (framesAccepted < static_cast<size_t> (maxSize / rxChannels)) {
      qDebug () << "dropped " << maxSize / rxChannels - framesAccepted
               << " frames of data on the floor!"
               << m_receiveAudioProducer.frames () << mstr;
    }

    for (unsigned remaining = framesAccepted; remaining; ) {
      size_t numFramesProcessed (qMin (m_samplesPerFFT *
                                       m_downSampleFactor - m_bufferPos, remaining));

      if(m_downSampleFactor > 1) {
        store (&data[(framesAccepted - remaining) * rxChannels],
              numFramesProcessed, &m_buffer[m_bufferPos], receiveGain);
        m_bufferPos += numFramesProcessed;

        if(m_bufferPos==m_samplesPerFFT*m_downSampleFactor) {
          qint32 framesToProcess (m_samplesPerFFT * m_downSampleFactor);
          qint32 framesAfterDownSample (m_samplesPerFFT);
          if (continuous) {
            fil4_state_ (m_buffer.data (), &framesToProcess, m_jttyOutput.data (),
                         &framesAfterDownSample, m_downsampleState.data ());
            continuousNotify = m_jttyPublisher.append (m_jttyOutput.data (), framesAfterDownSample)
              || continuousNotify;
          } else if(m_downSampleFactor > 1 && m_receiveAudioProducer.frames ()>=0 &&
              m_receiveAudioProducer.frames () < (NTMAX*12000 - framesAfterDownSample)) {
            fil4_state_(&m_buffer[0], &framesToProcess,
                  &producer.d2[m_receiveAudioProducer.frames ()],
                  &framesAfterDownSample, m_downsampleState.data ());
            m_receiveAudioProducer.setFrames (m_receiveAudioProducer.frames () + framesAfterDownSample);
          } else {
            qDebug() << "framesToProcess     = " << framesToProcess;
            qDebug() << "receive audio frames = " << m_receiveAudioProducer.frames ();
            qDebug() << "framesAfterDownSample" << framesAfterDownSample;
          }
          if (!continuous) {
            frame_counts << m_receiveAudioProducer.frames ();
            audio << m_receiveAudioProducer.capture (m_receiveAudioProducer.frames (), m_period);
          }
          m_bufferPos = 0;
        }

      } else {
        store (&data[(framesAccepted - remaining) * rxChannels],
              numFramesProcessed, continuous ? m_jttyOutput.data () + m_bufferPos
                : &producer.d2[m_receiveAudioProducer.frames ()], receiveGain);
        m_bufferPos += numFramesProcessed;
        if (!continuous) m_receiveAudioProducer.setFrames (m_receiveAudioProducer.frames () + numFramesProcessed);
        if (m_bufferPos == static_cast<unsigned> (m_samplesPerFFT)) {
          if (continuous) {
            continuousNotify = m_jttyPublisher.append (m_jttyOutput.data (), m_bufferPos)
              || continuousNotify;
          } else {
            frame_counts << m_receiveAudioProducer.frames ();
            audio << m_receiveAudioProducer.capture (m_receiveAudioProducer.frames (), m_period);
          }
          m_bufferPos = 0;
        }
      }
      remaining -= numFramesProcessed;
    }
  }

  for (auto frames : frame_counts) {
    Q_EMIT tciframeswritten (frames);
  }
  for (auto const& block : audio) Q_EMIT receiveAudio (block);
  if (continuousNotify) Q_EMIT continuousAudioAvailable (m_jttyPublisher.mailbox ());

  return maxSize;    // we drop any data past the end of the buffer on
  // the floor until the next period starts
}

void TCITransceiver::rx2_enable (bool on)
{
  printf("%s TCI rx2_enable:%d->%d busy:%d\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),rx2_,on,busy_rx2_);
  if (busy_rx2_) return;
  requested_rx2_ = on;
  busy_rx2_ = true;
  const QString cmd = CmdRxEnable + SmDP + "1" + SmCM + (requested_rx2_ ? "true" : "false") + SmTZ;
  sendTextMessage(cmd);
  mysleep4(1000);
  busy_rx2_ = false;
}

void TCITransceiver::rig_split ()
{
  printf("%s TCI rig_split:%d->%d busy:%d\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),split_,requested_split_,busy_split_);
  if (busy_split_) return;
  // IC8TEM-Claude (22/12, voce 515, registro di IW2DNI, IC8TEM: «Sì, segnale»): al cambio di banda ExpertSDR spegne lo
  // split da solo e il gestore del messaggio aveva appena acceso tci_timer5_ (210 ms fra due correzioni). La vecchia
  // attesa mysleep5 tornava subito con quel timer attivo: la radio non aveva il tempo di rispondere e do_tx_frequency
  // chiudeva tutto con «TCI failed to enable split». Ora l'attesa ha un ciclo suo e il comando si ripete una volta.
  tci_timer5_->stop ();
  busy_split_ = true;
  for (int a = 0; a < kSplitAttempts; ++a)
    {
      if (a) CAT_WARNING ("TCI: split " << (requested_split_ ? "acceso" : "spento") << " non confermato dalla radio entro "
                          << kSplitWaitMs << " ms, comando ripetuto");
      send_split (requested_split_);
      if (wait_split () || !inConnected || !tci_Ready) break;
    }
  busy_split_ = false;
  if (requested_split_ == split_)
    {
      split_corrections_ = 0;
      update_split (split_);
    }
}

void TCITransceiver::send_split (bool on)
{
  sendTextMessage (CmdSplitEnable + SmDP + rx_ + SmCM + (on ? "true" : "false") + SmTZ);
}

// voce 515: server caduto mentre si aspettava lo split: come per la frequenza RX (voce 36) si rifa' dopo la riconnessione
bool TCITransceiver::split_off_line ()
{
  if (split_ == requested_split_ || inConnected || !reconnect_.retrying ()) return false;
  defer_frequency (RigFrequency::Path::Tx);
  return true;
}

// Un comando senza attesa, al massimo kSplitAttempts di fila: si ricomincia dopo kSplitQuietMs senza correzioni. La sola
// conferma della radio non basta: un altro client che lo rispegne ogni volta farebbe andare avanti senza fine
void TCITransceiver::correct_split ()
{
  if (split_corrected_.isValid () && split_corrected_.elapsed () > kSplitQuietMs) split_corrections_ = 0;
  if (split_corrections_ >= kSplitAttempts) return;
  ++split_corrections_;
  split_corrected_.start ();
  CAT_WARNING ("TCI: split cambiato dall'SDR (cambio di banda?): lo riporto " << (requested_split_ ? "acceso" : "spento"));
  tci_timer5_->start (kSplitPauseMs);
  send_split (requested_split_);
}

bool TCITransceiver::wait_split ()
{
  QEventLoop loop;
  QTimer limit;
  limit.setSingleShot (true);
  connect (&limit, &QTimer::timeout, &loop, &QEventLoop::quit);
  connect (this, &TCITransceiver::tci_done5, &loop, &QEventLoop::quit);
  connect (commander_, &QWebSocket::disconnected, &loop, &QEventLoop::quit);
  limit.start (kSplitWaitMs);
  while (split_ != requested_split_ && limit.isActive () && inConnected && commander_)
    {
      ++wait_depth_;   // voce 485
      auto const rc = loop.exec ();
      --wait_depth_;
      // IC8TEM-Claude (23/12, voce 728, da WSJT-X 41c3f7e60): filo del CAT gia' chiuso, exec() non entra e il limite non scatta
      if (-1 == rc) break;
      if (!busy_split_ || !tci_Ready) break;   // radio chiusa durante l'attesa
    }
  return split_ == requested_split_;
}

void TCITransceiver::rig_power (bool on)
{
  TRACE_CAT ("TCITransceiver", on << state ());
  printf("%s TCI rig_power:%d _power_:%d\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),on,_power_);
  if (on != _power_) {
    if (on) {
      const QString cmd = CmdStart + SmTZ;
      sendTextMessage(cmd);
    } else {
      const QString cmd = CmdStop + SmTZ;
      sendTextMessage(cmd);
    }
  }
}

void TCITransceiver::stream_audio (bool on)
{
  TRACE_CAT ("TCITransceiver", on << state ());
  if (on != stream_audio_ && tci_Ready) {
    requested_stream_audio_ = on;
    if (on) {
      // IC8TEM-Claude (11/12, voce 254, JTDX rc4): ritardo dell'audio TX, solo se scelto nelle Impostazioni
      if (int const buf = nbm::tciopt::txBufferMs; buf > 0)
        sendTextMessage (QStringLiteral ("tx_stream_audio_buffering") + SmDP + QString::number (buf) + SmTZ);
      // IC8TEM-Claude (12/12, JTDX rc8): audio a 12000 Hz solo se scelto; se l'SDR non lo accetta resta a 48000 e
      // RX e TX si regolano da soli sull'intestazione dei pacchetti (NbmTciOptions.hpp)
      // revisione: togliendo la spunta l'SDR non tornerebbe da solo a 48000, glielo si chiede se era rimasto a 12000
      // (anche da una sessione chiusa male: NBM/TciAudio12kSent); a chi non ha mai usato l'opzione non si manda niente
      if (auto const rate = nbm::tciopt::rateOnStart (nbm::tciopt::sent12k, nbm::tciopt::audio12k))
        sendTextMessage (CmdAudioSR + SmDP + QString::number (rate) + SmTZ);
      const QString cmd = CmdAudioStart + SmDP + rx_ + SmTZ;
      sendTextMessage(cmd);
    } else {
      const QString cmd = CmdAudioStop + SmDP + rx_ + SmTZ;
      sendTextMessage(cmd);
    }
  }
}

void TCITransceiver::do_audio (bool on)
{
  TRACE_CAT ("TCITransceiver", on << state ());
  receive_discontinuity (on ? JttyReceiveReason::SourceChanged : m_inputStopReason);
  if (on) {
    QMutexLocker lock {&dec_data_mutex ()};
    m_bufferPos = 0;
    if (!dec_data_input_blocked ()) clear ();
  }
  audio_ = on;
  if (!on)
    {
      m_inputStopReason = JttyReceiveReason::MonitorStopped;
      if (m_receivePolicy == ReceivePolicy::ContinuousJtty)
        Q_EMIT continuousReceptionStopped (m_jttyPublisher.mailbox ());
    }
}

void TCITransceiver::do_period (double period)
{
  TRACE_CAT ("TCITransceiver", period << state ());
  if (m_period != period)
    {
      QMutexLocker lock {&dec_data_mutex ()};
      m_period = period;
      if (m_receivePolicy == ReceivePolicy::Timed && !dec_data_input_blocked ()) clear ();
    }
}

void TCITransceiver::do_receive_policy (ReceivePolicy policy)
{
  if (policy == m_receivePolicy) return;
  bool const endingContinuous = m_receivePolicy == ReceivePolicy::ContinuousJtty;
  receive_discontinuity (JttyReceiveReason::ModeChanged);
  m_receivePolicy = policy;
  m_downsampleState.fill (0);
  QMutexLocker lock {&dec_data_mutex ()};
  clear ();
  if (endingContinuous) Q_EMIT continuousReceptionStopped (m_jttyPublisher.mailbox ());
}

void TCITransceiver::do_receive_context (quint64 context)
{
  if (context == m_receiveContext) return;
  receive_discontinuity (JttyReceiveReason::SourceChanged);
  m_receiveContext = context;
  m_jttyPublisher.setContext (context);
}

void TCITransceiver::receive_discontinuity (JttyReceiveReason reason)
{
  if (m_receivePolicy != ReceivePolicy::ContinuousJtty) return;
  bool notify = false;
  if (m_jttyPublisher.active () && m_bufferPos)
    {
      qint32 inputFrames = m_bufferPos - m_bufferPos % m_downSampleFactor;
      qint32 outputFrames = inputFrames / m_downSampleFactor;
      if (m_downSampleFactor > 1 && inputFrames)
        fil4_state_ (m_buffer.data (), &inputFrames, m_jttyOutput.data (),
                     &outputFrames, m_downsampleState.data ());
      notify = m_jttyPublisher.append (m_jttyOutput.data (), outputFrames);
    }
  notify = m_jttyPublisher.end (reason) || notify;
  m_bufferPos = 0;
  m_downsampleState.fill (0);
  if (notify) Q_EMIT continuousAudioAvailable (m_jttyPublisher.mailbox ());
}

void TCITransceiver::do_volume (qreal volume)
{
  rxAtten = volume;
}


void TCITransceiver::do_txvolume (qreal txvolume)
{
  txAtten = txvolume;
}

void TCITransceiver::do_blocksize (qint32 blocksize)
{
  TRACE_CAT ("TCITransceiver", blocksize << state ());
  if (blocksize <= 0 || size_t (blocksize) > max_buffer_size
      || blocksize == m_samplesPerFFT) return;
  // Finish partial continuous audio before changing the block's write boundary.
  receive_discontinuity (JttyReceiveReason::SourceChanged);
  m_bufferPos = 0;
  m_samplesPerFFT = blocksize;
}

// IC8TEM-Claude (1/1/2027, voce 926): un client nuovo saluta il server, legge se il ricevitore e' ancora in TX e solo allora manda
// lo spento, senza «,tci» come per la TX estranea (voce 509)
bool TCITransceiver::ptt_guard_plan (nbm::pttguard::Plan& plan) const
{
  using namespace nbm::pttguard;
  auto const host = url_.host ().toLatin1 ();
  if (!use_for_ptt_ || host.isEmpty () || url_.port () <= 0) return false;
  auto const hello = "GET / HTTP/1.1\r\nHost: " + host + ':' + QByteArray::number (url_.port ())
    + "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: TkJNT0RFUy1ndWFyZGlhbg==\r\n"
      "Sec-WebSocket-Version: 13\r\n\r\n";
  auto const idle = "trx:" + rx_.toLatin1 () + ",false", busy = "trx:" + rx_.toLatin1 () + ",true";
  auto const text = idle + ';';
  // un messaggio di testo intero, con la maschera obbligatoria per i client (RFC 6455)
  QByteArray const mask {"NBM6", 4};
  QByteArray frame;
  frame.append (char (0x81)).append (char (0x80 | text.size ())).append (mask);
  for (int i = 0; i < text.size (); ++i) frame.append (char (text[i] ^ mask[i % 4]));
  plan.route = Route::tcp;
  plan.tcpPort = url_.port ();
  plan.repeatFrom = 2;
  plan.sendAtLeast = 1;
  return text.size () < 126 && put (plan.host, sizeof plan.host, host.constData (), host.size ())
    && put (plan.idle, sizeof plan.idle, idle.constData (), idle.size ())
    && put (plan.busy, sizeof plan.busy, busy.constData (), busy.size ())
    && addStep (plan, hello.constData (), hello.size (), " 101 ", 5, 2000, true)
    && addStep (plan, nullptr, 0, "ready;", 6, 2000, false)
    && addStep (plan, frame.constData (), frame.size (), idle.constData (), idle.size (), 1000, true);
}

void TCITransceiver::do_ptt (bool on)
{
  TRACE_CAT ("TCITransceiver", on << state ());
  if (use_for_ptt_) {
    mox_warned_ = false;
    // IC8TEM-Claude (18/12, voce 508, registro di IW2DNI 17:03:00 UTC, vedi NbmTciPtt.hpp): un PTT-off arrivato
    // mentre il PTT-on aspetta la conferma della radio (set annidato o chiusura della radio) prima si perdeva e la
    // radio restava in TX. Ora l'OFF parte subito (il websocket e' ordinato: la radio esegue l'ON e poi l'OFF) e il
    // PTT-on, finita l'attesa, lo ripete finche' la radio non conferma
    wanted_ptt_ = on;   // voce 509: resta finche' NBMODES non chiede l'OFF, qualunque cosa dica la radio
    // voce 509: stop alla TX estranea gia' mandato e non ancora eseguito: «radio gia' in TX» non basta, l'ON va mandato
    bool const stopping = on && PTT_ && !busy_PTT_ && foreign_tx_.active () && foreign_tx_.stops () > 0;
    if (nbm::tciptt::deferOff (on, busy_PTT_, requested_PTT_))
      {
        pending_ptt_off_ = true;
        CAT_WARNING ("TCI PTT: OFF chiesto mentre il PTT-on aspetta la conferma della radio: mandato subito, confermato dopo");
        if (inConnected) sendTextMessage (trx_command (false));
        return;
      }
    if (on != PTT_ || stopping) {
      CAT_DEBUG ("TCI PTT request " << (on ? "ON" : "OFF") << " rx=" << rx_.toStdString ()
                 << " connected=" << inConnected << " ready=" << tci_Ready
                 << " power=" << _power_ << " busy=" << busy_PTT_ << " ESDR3=" << ESDR3
                 << " tci_audio=" << tci_audio_);
      if (!inConnected && !error_.isEmpty()) throw error {error_};
      // NBMODES-IC8TEM: subito dopo una riconnessione il TCI non e' ancora "ready": si aspetta
      // fino a 3 s invece di rifiutare la trasmissione (log del collaudo 5b, 20:30:44).
      if (on && !busy_PTT_ && (!inConnected || !tci_Ready || !_power_))
        {
          CAT_DEBUG ("TCI PTT: waiting up to 3 s for the TCI server to be ready");
          QElapsedTimer waited;
          waited.start ();
          while ((!inConnected || !tci_Ready || !_power_) && waited.elapsed () < 3000)
            {
              QEventLoop loop;
              QTimer::singleShot (50, &loop, &QEventLoop::quit);
              ++wait_depth_;   // voce 485
              loop.exec ();
              --wait_depth_;
            }
          CAT_DEBUG ("TCI PTT: after " << waited.elapsed () << " ms connected=" << inConnected
                     << " ready=" << tci_Ready << " power=" << _power_);
        }
      // IC8TEM-Claude (10/12, voce 120): l'SDR ha rifiutato l'ultima frequenza RX (con Fake It e' quella di
      // trasmissione): non si trasmette su una frequenza diversa da quella chiesta.
      if (on && frequency_refused_)
        throw error {tr ("TCI: the SDR did not accept the frequency, transmission not started")};
      if (busy_PTT_ || !tci_Ready || !_power_) {
        // NBMODES-IC8TEM: prima questo ritorno era silenzioso; ora resta nel log verboso.
        CAT_DEBUG ("TCI PTT ignored: " << (busy_PTT_ ? "previous PTT command still running " : "")
                   << (!tci_Ready ? "TCI not ready " : "") << (!_power_ ? "SDR not started (power off) " : ""));
        // NBMODES-IC8TEM: a TX request that cannot be honoured is shown to the user.
        if (on && !busy_PTT_) {
          throw error {!inConnected ? tr ("TCI: not connected to the TCI server (ExpertSDR/Thetis): check the address and that TCI is enabled")
                       : !_power_ ? tr ("TCI: the SDR program is not started (press Start/Power in ExpertSDR/Thetis)")
                                  : tr ("TCI: the SDR program is not ready yet")};
        }
        return;
      }
      else busy_PTT_ = true;
      requested_PTT_ = on;
      ptt_off_resends_ = 0;
      if (on) ptt_on_sent_.start ();
      // voce 508: un PTT-off non confermato entro 1 s si ripete (fino a 3 volte) prima di darlo per fallito.
      // Revisione: con la radio chiusa nel frattempo (stop dentro l'attesa) non si apre un'altra attesa
      int const attempts = on ? 1 : nbm::tciptt::kOffAttempts;
      for (int a = 0; a < attempts; ++a)
        {
          if (!tci_Ready || !inConnected) break;
          if (a) CAT_WARNING ("TCI PTT: OFF non confermato dalla radio entro 1 s, ripetuto (" << a + 1 << "/" << attempts << ")");
          sendTextMessage (trx_command (on));
          mysleep3 (1000);
          if (requested_PTT_ == PTT_) break;
        }
      busy_PTT_ = false;
      // voce 508: il PTT-off chiesto durante questo PTT-on si manda adesso, anche se la radio non ha ancora
      // confermato il TX (alle 17:03 la conferma e' arrivata dopo l'OFF)
      if (pending_ptt_off_)
        {
          pending_ptt_off_ = false;
          // revisione: dopo una chiusura della radio (tci_Ready falso) niente altre attese: l'OFF l'ha gia' mandato
          // do_stop, e un'attesa nuova qui poteva far distruggere l'oggetto mentre e' ancora in uso
          if (on && tci_Ready && inConnected)
            {
              CAT_WARNING ("TCI PTT: confermo l'OFF chiesto durante il PTT-on (radio " << (PTT_ ? "in TX" : "non ancora in TX") << ")");
              busy_PTT_ = true;
              requested_PTT_ = false;
              for (int a = 0; a < nbm::tciptt::kOffAttempts; ++a)
                {
                  if (!tci_Ready || !inConnected) break;
                  sendTextMessage (trx_command (false));
                  mysleep3 (1000);
                  if (!PTT_) break;
                }
              busy_PTT_ = false;
            }
        }
      if (requested_PTT_ == PTT_) {
        update_PTT(PTT_);
        if (PTT_ && do_snr_) {
          update_level (-54);
        } else {
          power_ = 0;
          if (do_pwr_) update_power (0);
          swr_ = 0;
          if (do_pwr_) update_swr (0);
        }
      } else {
        printf("%s TCI failed set ptt %d->%d\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),PTT_,requested_PTT_);
        // IC8TEM-Claude (18/12, voce 508, revisione): PTT-on non confermato entro 1 s. Prima la radio si chiudeva e,
        // se la conferma arrivava dopo (SDR lento), restava in TX senza che nessuno mandasse l'OFF: ora l'OFF parte
        // prima di chiudere (la radio, ordinata, esegue l'ON tardivo e poi l'OFF)
        if (requested_PTT_ && !PTT_ && inConnected)
          {
            CAT_WARNING ("TCI PTT: ON non confermato dalla radio entro 1 s: mando l'OFF prima di chiudere");
            sendTextMessage (trx_command (false));
          }
        error_ = tr ("TCI failed to set ptt");
        tci_Ready = false;
        throw error {tr ("TCI failed to set ptt")};
      }
    } else {
      // IC8TEM-Claude (22/12, voce 509): TX chiesta con la radio gia' in TX (MOX, altro programma): da qui e' di NBMODES
      if (!busy_PTT_) requested_PTT_ = on;
      update_PTT(on);
    }
    foreign_tx_check ();
  }
  else
  {
    CAT_DEBUG ("TCI PTT request but PTT method is not CAT");
    TRACE_CAT ("TCITransceiver", "TCI should use PTT via CAT");
    throw error {tr ("TCI should use PTT via CAT")};
  }
}

// NBMODES: ",tci" asks ExpertSDR to transmit the TCI audio stream; without it the SDR uses
// its own TX source (e.g. a virtual audio cable fed by NBMODES' sound-card output).
QString TCITransceiver::trx_command (bool on) const
{
  if (ESDR3 && tci_tx_audio_) return CmdTrx + SmDP + rx_ + SmCM + (on ? "true" : "false") + SmCM + "tci" + SmTZ;
  return CmdTrx + SmDP + rx_ + SmCM + (on ? "true" : "false") + SmTZ;
}

void TCITransceiver::do_frequency (Frequency f, MODE m, bool no_ignore)
{
  qDebug() << no_ignore;
  TRACE_CAT ("TCITransceiver", f << state ());
  auto f_string = frequency_to_string (f);
  if (busy_rx_frequency_) {
    defer_frequency (RigFrequency::Path::Rx);
    return;
  } else {
    requested_rx_frequency_ = f_string;
    if (m != UNK) requested_mode_ = map_mode (m);
  }
  if (tci_Ready && _power_) {
    if ((rx_frequency_ != requested_rx_frequency_)) {
      busy_rx_frequency_ = true;
      band_change = TciProtocol::frequency_difference_exceeds (
        string_to_frequency (rx_frequency_), f, band_change_threshold_hz);
      const QString cmd = CmdVFO + SmDP + rx_ + SmCM + "0" + SmCM + requested_rx_frequency_ + SmTZ;
      if(f > 100000 && f< 250000000000) sendTextMessage(cmd);
      QElapsedTimer deadline;
      deadline.start ();
      while (string_to_frequency (rx_frequency_) != f && inConnected
             && error_.isEmpty ()) {
        // IC8TEM-Claude (23/12, voce 728, da WSJT-X e3a44e4b1): il tempo si legge una volta sola. Con due letture il
        // resto poteva uscire 0, e mysleep con 0 aspetta senza limite
        auto const remaining = 2000 - deadline.elapsed ();
        if (remaining <= 0) break;
        mysleep7 (static_cast<int> (remaining));
      }
      band_change2 = string_to_frequency (rx_frequency_) != f;
      if (!band_change2) update_rx_frequency (f, RigFrequency::Basis::Readback);
      else if (!inConnected && reconnect_.retrying ()) {
        // IC8TEM-Claude (9/12, voce 36): il server e' caduto durante il cambio: si rifa' dopo la riconnessione
        busy_rx_frequency_ = false;
        defer_frequency (RigFrequency::Path::Rx);
        return;
      }
      else {
        printf("%s TCI failed set rxfreq:%s->%s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),rx_frequency_.toStdString().c_str(),requested_rx_frequency_.toStdString().c_str());
        error_ = tr ("TCI failed set rxfreq");
        CAT_TRACE("TCI failed set rxfreq.  Rx freq is:");
        CAT_TRACE(rx_frequency_);
        CAT_TRACE("TCI failed set rxfreq.  Requested Rx freq is:");
        CAT_TRACE(requested_rx_frequency_);
        printf("rx_frequency is %s and requested_rx_frequency is %s\n",rx_frequency_.toStdString().c_str(),requested_rx_frequency_.toStdString().c_str());
        // IC8TEM-Claude (9/12, voce 36): una frequenza rifiutata dall'SDR non rovina il collegamento TCI
        // (prima error_ e tci_Ready lo rendevano inutilizzabile fino al riavvio): si torna alla frequenza
        // che l'SDR ha davvero e l'avviso resta quello non bloccante della frequenza non accettata.
        error_.clear ();
        requested_rx_frequency_ = rx_frequency_;
        busy_rx_frequency_ = false;
        // IC8TEM-Claude (10/12, voce 120): niente eccezione, che chiudeva la radio e faceva cadere il
        // collegamento TCI. L'operazione finisce «rifiutata» con la frequenza che l'SDR ha davvero; la
        // finestra da' l'avviso non bloccante e il collegamento resta aperto. Niente comando di modo
        // dopo il rifiuto. Una TX su questa frequenza non parte (do_ptt).
        frequency_refused_ = true;
        auto const actual = string_to_frequency (rx_frequency_);
        CAT_WARNING ("TCI: l'SDR non ha accettato la frequenza RX " << f << " Hz, resta su " << actual
                     << " Hz; il collegamento resta aperto");
        if (actual) update_rx_frequency (actual, RigFrequency::Basis::Readback);
        refuse_frequency (RigFrequency::Path::Rx, actual);
        return;
      }
      frequency_refused_ = false;
      busy_rx_frequency_ = false;
    } else {
      frequency_refused_ = false;
      update_rx_frequency (string_to_frequency (rx_frequency_), RigFrequency::Basis::Readback);
    }

    if (m != UNK && !requested_mode_.isEmpty() && requested_mode_ != mode_ && !busy_mode_) {
      busy_mode_ = true;
      sendTextMessage(mode_to_command(requested_mode_));
      mysleep8(1000);
      if (requested_mode_.isEmpty() || requested_mode_ == mode_) update_mode (m);
      else {
        printf("%s TCI failed set mode %s->%s",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),mode_.toStdString().c_str(),requested_mode_.toStdString().c_str());
        CAT_WARNING ("mode preparation did not reach " << requested_mode_);
      }
      busy_mode_ = false;
    }
  } else {
    defer_frequency (RigFrequency::Path::Rx);
  }
}

void TCITransceiver::do_tx_frequency (Frequency tx, MODE mode, bool no_ignore)
{
  TRACE_CAT ("%s TCITransceiver", tx << state ());
  auto f_string = frequency_to_string (tx);
  if (tci_Ready && busy_other_frequency_ && no_ignore) {
      CAT_TRACE("TCI do_txfrequency critical no_ignore set tx vfo will be missed\n");
    printf("%s TCI do_txfrequency critical no_ignore set tx vfo will be missed\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str());
  }
  if (busy_other_frequency_ || busy_split_) { defer_frequency (RigFrequency::Path::Tx); return; }
  requested_other_frequency_ = f_string;
  if (mode != UNK) requested_mode_ = map_mode (mode);
  if (tx) {
    requested_split_ = true;
    if (tci_Ready && _power_) {
      if (band_change && !tci_timer2_->isActive()) {
        if (!HPSDR) {
          mysleep2(210);
        } else {
          mysleep2(2000);
        }
      } else {
        if (tci_timer2_->isActive()) mysleep2(0);
      }
      if (requested_split_ != split_) rig_split();
      else update_split (split_);
      if (split_off_line ()) return;
      if (!split_) throw error {tr ("TCI failed to enable split")};
      if (other_frequency_ != requested_other_frequency_) {
        busy_other_frequency_ = true;
        printf("%s TCI VFO1 command sent\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str());
        const QString cmd = CmdVFO + SmDP + rx_ + SmCM + "1" + SmCM + requested_other_frequency_ + SmTZ;
        if(tx > 100000 && tx < 250000000000) sendTextMessage(cmd);
        QElapsedTimer deadline;
        deadline.start ();
        while (string_to_frequency (other_frequency_) != tx && inConnected
               && error_.isEmpty ()) {
          auto const remaining = 1000 - deadline.elapsed ();   // voce 728
          if (remaining <= 0) break;
          mysleep2 (static_cast<int> (remaining));
        }
        other_band_change = string_to_frequency (other_frequency_) != tx;
        if (!other_band_change) update_other_frequency (tx, RigFrequency::Basis::Readback);
        else {
          printf("%s TCI failed set txfreq:%s->%s\n",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),other_frequency_.toStdString().c_str(),requested_other_frequency_.toStdString().c_str());
          CAT_TRACE("TCI failed set txfreq");
          busy_other_frequency_ = false;
          throw error {tr ("TCI failed set txfreq")};
        }
        busy_other_frequency_ = false;
      } else update_other_frequency (string_to_frequency (other_frequency_), RigFrequency::Basis::Readback);

    } else {
      defer_frequency (RigFrequency::Path::Tx);
    }
  }
  else {
    requested_split_ = false;
    requested_other_frequency_ = "";
    if (tci_Ready && _power_) {
      if (band_change) {
        mysleep2(2000);
        if (!HPSDR) mysleep2(200);
      }
      if (tci_timer2_->isActive()) mysleep2(0);
      if (requested_split_ != split_) rig_split();
      else update_split (split_);
      if (split_off_line ()) return;
      if (split_) throw error {tr ("TCI failed to disable split")};
      update_other_frequency (tx);
    } else {
      defer_frequency (RigFrequency::Path::Tx);
    }
  }
}

void TCITransceiver::do_mode (MODE m)
{
  TRACE_CAT ("TCITransceiver", m << state ());
  if (m == UNK) return;
  auto m_string = map_mode (m);
  if (requested_mode_ != m_string) requested_mode_ = m_string;
  if (!requested_mode_.isEmpty() && mode_ != requested_mode_ && !busy_mode_) {
    busy_mode_ = true;
    sendTextMessage(mode_to_command(requested_mode_));
        mysleep8(1000);
    if (requested_mode_ == mode_) update_mode (m);
    else {
      printf("%s TCI failed set mode %s->%s",QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.zzz").toStdString().c_str(),mode_.toStdString().c_str(),requested_mode_.toStdString().c_str());
      CAT_WARNING ("mode preparation did not reach " << requested_mode_);
    }
    busy_mode_ = false;
  }
}

void TCITransceiver::do_poll ()
{
  if (reconnect_.retrying ()) {tci_link_poll (); return;}
  if (!error_.isEmpty()) {tci_Ready = false; throw error {error_};}
  else if (!tci_Ready) throw error {tr ("TCI could not be opened")};
  if (liveness_check ()) return;   // voce 485: collegamento appeso appena chiuso, riprova la voce 36
  update_split(split_);
  observe_mode (get_mode());
  if (do_pwr_ && PTT_) {update_power (power_ * 100); update_swr (swr_*10);}
  if (do_snr_ && !PTT_) {
    update_level (level_);
    if(!ESDR3) {
      const QString cmd = CmdSmeter + SmDP + rx_ + SmCM + "0" +  SmTZ;
      sendTextMessage(cmd);
    }
  }
}

// IC8TEM-Claude (17/12, voce 485, tester IW2DNI, SunSDR + ExpertSDR3 in TCI, IC8TEM: «iw2dni con expertsdr3 sunsdr lamenta
// blocchi di funzionamento di nbmodes, legati a blocchi di funzionamento del collegamento alla radio»): la riconnessione
// della voce 36 parte solo se il server chiude il collegamento. Con ExpertSDR fermo e il collegamento aperto NBMODES
// restava «collegato» per sempre: niente audio TCI (niente decodifiche), cambi di banda rifiutati dopo 2 s, TX che
// fallisce. Ogni mezzo secondo (do_poll): dopo 5 s di silenzio un ping WebSocket; con l'audio fermo e il collegamento
// vivo si richiede «audio_start» (ogni 30 s al piu'); dopo 20 s senza nessun segno di vita, se il server su questo
// collegamento rispondeva ai ping o mandava l'audio, il collegamento si chiude e partono i tentativi ogni 5 s, senza
// finestre (onDisconnected). Mai dentro un comando in corso (le sue attese girano su loop annidati: revisione, anche
// quelle senza flag busy_, contate da wait_depth_) ne' in TX.
bool TCITransceiver::liveness_check ()
{
  if (!commander_) return false;
  qint64 const now = liveClock_.elapsed ();
  if (wait_depth_ > 0 || link_polling_ || busy_rx_frequency_ || busy_other_frequency_ || busy_split_
      || busy_mode_ || busy_PTT_ || busy_rx2_)
    {
      liveness_.skipped (now);   // revisione: giro saltato ma thread vivo (non un buco da standby)
      return false;
    }
  bool const transmitting = PTT_ || requested_PTT_ || m_state != Idle;
  // revisione: l'audio si aspetta (e si richiede) solo da chi ha scelto l'audio RX via TCI, non da chi riceve un
  // «audio_start» che non ha chiesto (altro client dello stesso SDR)
  switch (liveness_.tick (now, inConnected && tci_Ready, tci_audio_ && _power_, transmitting))
    {
    case nbm::TciLiveness::Action::Ping:
      commander_->ping ();
      break;
    case nbm::TciLiveness::Action::RestartAudio:
      if (nbm::TciReconnect::shouldLog (liveness_.audioRequests ()))   // i primi 5, poi uno ogni 12 (6 minuti)
        CAT_WARNING ("TCI: il collegamento risponde ma l'audio RX non arriva da " << liveness_.audioQuietMs (now) / 1000
                     << " s: richiedo di nuovo audio_start (" << liveness_.audioRequests () << ")");
      sendTextMessage (CmdAudioStart + SmDP + rx_ + SmTZ);
      break;
    case nbm::TciLiveness::Action::Stale:
      CAT_WARNING ("TCI: nessun messaggio dal server da " << liveness_.quietMs (now) / 1000 << " s, "
                   << (liveness_.answersPing () ? "nemmeno la risposta ai ping (prima rispondeva)"
                                                : "nemmeno l'audio, che prima arrivava")
                   << ": programma SDR fermo con il collegamento aperto. Lo chiudo, nuovo tentativo fra 5 s");
      stale_close_ = true;
      commander_->abort ();
      if (inConnected) onDisconnected ();   // se Qt non ha gia' segnalato la chiusura dentro abort ()
      return true;
    case nbm::TciLiveness::Action::None:
      break;
    }
  return false;
}

auto TCITransceiver::get_mode (bool requested) -> MODE
{
  MODE m {UNK};
  if (requested) {
    if ("am" == requested_mode_)
    {
      m = AM;
    }
    else if ("cw" == requested_mode_)
    {
      m = CW;
    }
    else if ("wfm" == requested_mode_)
    {
      m = FM;
    }
    else if ("nfm" == requested_mode_)
    {
      m = DIG_FM;
    }
    else if ("lsb" == requested_mode_)
    {
      m = LSB;
    }
    else if ("usb" == requested_mode_)
    {
      m = USB;
    }
    else if ("digl" == requested_mode_)
    {
      m = DIG_L;
    }
    else if ("digu" == requested_mode_)
    {
      m = DIG_U;
    }
  } else {
    if ("am" == mode_)
    {
      m = AM;
    }
    else if ("cw" == mode_)
    {
      m = CW;
    }
    else if ("wfm" == mode_)
    {
      m = FM;
    }
    else if ("nfm" == mode_)
    {
      m = DIG_FM;
    }
    else if ("lsb" == mode_)
    {
      m = LSB;
    }
    else if ("usb" == mode_)
    {
      m = USB;
    }
    else if ("digl" == mode_)
    {
      m = DIG_L;
    }
    else if ("digu" == mode_)
    {
      m = DIG_U;
    }
  }
  return m;
}

QString TCITransceiver::mode_to_command (QString m_string) const
{
  const QString cmd = CmdMode + SmDP + rx_ + SmCM + m_string + SmTZ;
  return cmd;
}

QString TCITransceiver::frequency_to_string (Frequency f) const
{
  // Frequency is an integer number of hertz, so decimal conversion is locale-independent.
  auto f_string = QString {}.setNum(f);
  printf ("frequency_to_string3 |%s|\n",f_string.toStdString().c_str());
  return f_string;
}

auto TCITransceiver::string_to_frequency (QString const& s) const -> Frequency
{
  Frequency frequency;
  if (!TciProtocol::parse_frequency (s, &frequency))
    {
      throw error {tr ("TCI sent an invalid VFO frequency")};
    }
  return frequency;
}

void TCITransceiver::mysleep2 (int ms)
{
  if (ms) tci_timer2_->start(ms);
  {++wait_depth_; tci_loop2_->exec(); --wait_depth_;}   // voce 485
  if (tci_timer2_->isActive()) tci_timer2_->stop();
}
void TCITransceiver::mysleep3 (int ms)
{
  if (ms) tci_timer3_->start(ms);
  {++wait_depth_; tci_loop3_->exec(); --wait_depth_;}   // voce 485
  if (tci_timer3_->isActive()) tci_timer3_->stop();
}
void TCITransceiver::mysleep4 (int ms)
{
  if (ms) tci_timer4_->start(ms);
  {++wait_depth_; tci_loop4_->exec(); --wait_depth_;}   // voce 485
  if (tci_timer4_->isActive()) tci_timer4_->stop();
}
void TCITransceiver::mysleep7 (int ms)
{
    if (ms) tci_timer7_->start(ms);
    {++wait_depth_; tci_loop7_->exec(); --wait_depth_;}   // voce 485
    if (tci_timer7_->isActive()) tci_timer7_->stop();
}
void TCITransceiver::mysleep8 (int ms)
{
    if (ms) tci_timer8_->start(ms);
    {++wait_depth_; tci_loop8_->exec(); --wait_depth_;}   // voce 485
    if (tci_timer8_->isActive()) tci_timer8_->stop();
}
// Modulator part

void TCITransceiver::do_modulator_start (TxEvidence::TxRequest const& request)
{
  qDebug() << "ModStart" << QDateTime::QDateTime::currentDateTimeUtc().toString("hh:mm:ss.sss");
  if (m_state != Idle) {
    throw error {tr ("TCI modulator not Idle")};
  }
  m_quickClose = false;
  m_txMode = request.mode;
  m_jttyLastProgress = {};
  m_symbolsLength = request.symbols_length;
  m_isym0 = std::numeric_limits<unsigned>::max (); // big number
  m_frequency0 = 0.;
  m_phi = 0.;
  m_addNoise = request.snr_db < 0.;
  m_nsps = request.frames_per_symbol;
  m_trfrequency = request.frequency_hz;
  m_amp = std::numeric_limits<qint16>::max ();
  m_toneSpacing = request.tone_spacing;
  m_bFastMode=request.fast_mode;
  m_TRperiod=request.tr_period_s;
  m_tuning=request.tuning;
  m_silent=request.silent;
  m_cwId=request.cw_id;
  unsigned delay_ms=1000;

  if((request.mode=="FT8" and m_nsps==1920) or (request.mode=="FST4" and m_nsps==720)) delay_ms=500;  //FT8, FST4-15
  if((request.mode=="FT8" and m_nsps==1024)) delay_ms=400;            //SuperFox Qary Polar Code transmission
  if(request.mode=="Q65" and m_nsps<=3600) delay_ms=500;              //Q65-15 and Q65-30
  if(request.mode=="FT4") delay_ms=300;                               //FT4

  // noise generator parameters
  if (m_addNoise) {
    m_snr = qPow (10.0, 0.05 * (request.snr_db - 6.0));
    m_fac = 3000.0;
    if (m_snr > 1.0) m_fac = 3000.0 / m_snr;
  }

  m_ic = 0;
  m_silentFrames = 0;
  m_state = Active;
  if (!m_tuning)
    {
      qint64 const ms0 = utc_msecs () % 86400000;
      unsigned const mstr = ms0 % int (1000.0 * m_period);
      if (mstr > delay_ms)
        m_ic = qint64 (mstr - delay_ms) * (audioSampleRate / 1000);
      if (m_ic == 0 && request.synchronize)
        m_silentFrames = audioSampleRate / (1000 / delay_ms) - (mstr * (audioSampleRate / 1000));
      if (m_silentFrames) m_state = Synchronizing;
    }
  m_txStartSnapshot.session_id = request.session_id;
  m_txStartSnapshot.generation = request.generation;
  m_txStartSnapshot.mode = m_txMode;
  m_txStartSnapshot.sample_rate_hz = int (audioSampleRate);
  m_txStartSnapshot.committed_end_sample = bounded_source_frames (request.tuning);
  m_txStartSnapshot.target_known = m_txStartSnapshot.committed_end_sample >= 0;
  m_txStartSnapshot.diagnostic = tr ("TCI source commitment; playout evidence is protocol-send dead reckoning, not DAC confirmation");
  ++m_tciBackendStartSequence;
  m_tciSuccessfullyWrittenFrames = 0;
  m_tciStartMsecs = utc_msecs ();
  m_tciLastReportMsecs = m_tciStartMsecs;
  m_tciFinalSnapshotEmitted = false;
  printf ("%s TCI modulator mode=%s period=%.3f startdelay_ms=%u ASR=%u m_ic=%lld s_Frames=%lld synchronize=%d m_tuning=%d State=%d\n",
          QDateTime::fromMSecsSinceEpoch (m_tciStartMsecs, Qt::UTC).toString ("hh:mm:ss.zzz").toStdString ().c_str (),
          m_txMode.toStdString ().c_str (), m_period, delay_ms, audioSampleRate,
          static_cast<long long> (m_ic), static_cast<long long> (m_silentFrames),
          request.synchronize, m_tuning, m_state);
  if (m_txMode == "JTTY" && !m_tuning && !m_jttyDrainTimer->isActive ()) m_jttyDrainTimer->start ();
  Q_EMIT tci_mod_active(m_state != Idle);
  Q_EMIT txSourceCommitted (m_txStartSnapshot);
  emit_tci_playout_snapshot (true, true);
}

void TCITransceiver::do_tune (bool newState)
{
  if (!newState) do_modulator_stop (true);
  m_tuning = newState;
}

void TCITransceiver::do_modulator_stop (bool quick)
{
  m_quickClose = quick;
  if(m_state != Idle) {
    m_state = Idle;
    Q_EMIT tci_mod_active(m_state != Idle);
  }
  if (m_jttyDrainTimer->isActive ()) m_jttyDrainTimer->stop ();
  emit_tci_playout_snapshot (false, true);
  tx_audio_ = false;
}

qint64 TCITransceiver::bounded_source_frames (bool tuning) const
{
  if (tuning || m_txMode == "JTTY" || m_txMode == "CW" || !m_cwId.isEmpty ()) return -1;

  qint64 i1 = qint64 (m_symbolsLength * 4.0 * m_nsps);
  if (m_bFastMode)
    {
      i1 = qint64 (m_TRperiod * 48000.0 - 24000.0);
    }
  return TxEvidence::boundedCommittedEndSample (m_silentFrames, m_ic, i1);
}

qint64 TCITransceiver::utc_msecs () const
{
  return utc_clock_ ? utc_clock_ () : QDateTime::currentMSecsSinceEpoch ();
}

void TCITransceiver::emit_tci_playout_snapshot (bool start_event, bool force)
{
  qint64 const now = utc_msecs ();
  bool const final = m_state == Idle;
  if (!start_event && !force && now - m_tciLastReportMsecs < 1000) return;
  if (final && m_tciFinalSnapshotEmitted) return;

  TxEvidence::TxRawPlayoutSnapshot snapshot;
  snapshot.context = {m_txStartSnapshot.session_id, m_txStartSnapshot.generation};
  snapshot.tier = TxEvidence::TxPlayoutTier::DeadReckoning;
  snapshot.backend_start_sequence = m_tciBackendStartSequence;
  snapshot.start_event = start_event;
  snapshot.available = inConnected;
  snapshot.state = final ? TxEvidence::TxBackendState::Idle : TxEvidence::TxBackendState::Active;
  snapshot.elapsed_usecs = (now - m_tciStartMsecs) * 1000;
  snapshot.successfully_written_frames = m_tciSuccessfullyWrittenFrames;
  snapshot.sample_rate_hz = int (audioSampleRate);
  snapshot.report_interval_ms = int (now - m_tciLastReportMsecs);
  snapshot.diagnostic = tr ("TCI WebSocket send progress; no radio DAC or RF playback confirmation");
  if (m_txMode == "JTTY" && !m_tuning)
    {
      auto const progress = m_txAudioQueue.progress ();
      snapshot.source_served_frames = progress.served_samples;
      snapshot.source_total_frames = progress.total_samples;
    }
  Q_EMIT rawTxPlayoutSnapshot (snapshot);
  m_tciLastReportMsecs = now;
  if (final) m_tciFinalSnapshotEmitted = true;
}

quint16 TCITransceiver::readAudioData (float * data, qint32 maxSize, quint32 channels, qreal txAtten)
{
  Q_ASSERT (channels == 1u || channels == 2u);
  Q_ASSERT (maxSize >= 0 && !(static_cast<quint32> (maxSize) % channels));

  double toneFrequency=1500.0;
  if(m_nsps==6) {
    toneFrequency=1000.0;
    m_trfrequency=1000.0;
    m_frequency0=1000.0;
  }
  if(maxSize==0) return 0;

  qreal newVolume = pow(2.22222 * (45 - txAtten) * 0.01,2);

  qint64 numFrames (maxSize/channels);
  float * samples (reinterpret_cast<float *> (data));
  float * end (samples + numFrames * channels);
  qint64 framesGenerated (0);

  switch (m_state)
  {
    case Synchronizing:
    {
      if (m_silentFrames)	{  // send silence up to first second
        framesGenerated = qMin (m_silentFrames, numFrames);
        for ( ; samples != end; samples = load (0, channels, samples)) { // silence
        }
        m_silentFrames -= framesGenerated;
        return framesGenerated * channels;
      }
      m_state = Active;
      Q_EMIT tci_mod_active(m_state != Idle);
      m_cwLevel = false;
      m_ramp = 0;		// prepare for CW wave shaping
    }
      // fall through

    case Active:
    {
      if (m_txMode == "JTTY" && !m_tuning)
        {
          return readJttyAudioData (data, maxSize, channels, txAtten);
        }

      unsigned int isym=0;
      qint16 sample=0;
      if(!m_tuning) isym=m_ic/(4.0*m_nsps);          // Actual fsample=48000
      bool slowCwId=(!m_tuning && (isym >= m_symbolsLength) && !m_cwId.isEmpty ());
      m_nspd=2560;                 // 22.5 WPM

      if(m_TRperiod > 16.0 && slowCwId) {     // Transmit CW ID?
        m_dphi = m_twoPi*m_trfrequency/audioSampleRate;
        qint64 const ic0 = m_symbolsLength * 4 * m_nsps;
        qint64 j(0);

        while (samples != end) {
          j = (m_ic - ic0)/m_nspd + 1; // symbol of this sample
          if (j <= 0 || j > m_cwId.size ())
            {
              m_state = Idle;
              Q_EMIT tci_mod_active(m_state != Idle);
              return framesGenerated * channels;
            }
          bool level {bool (m_cwId.at (int (j - 1)))};
          m_phi += m_dphi;
          if (m_phi > m_twoPi) m_phi -= m_twoPi;
          sample=0;
          float amp=32767.0;
          float x=0.0;
          if(m_ramp!=0) {
            x=qSin(float(m_phi));
            if(SOFT_KEYING) {
              amp=qAbs(qint32(m_ramp));
              if(amp>32767.0) amp=32767.0;
            }
            sample=round(newVolume * amp * x);
          }
          samples = load (postProcessSample (sample), channels, samples);
          ++framesGenerated;
          ++m_ic;

          // adjust ramp
          if ((m_ramp != 0 && m_ramp != std::numeric_limits<qint16>::min ()) || level != m_cwLevel) {
            // either ramp has terminated at max/min or direction has changed
            m_ramp += RAMP_INCREMENT; // ramp
          }
          m_cwLevel = level;
        }
        return framesGenerated * channels;
      } //End of code for CW ID

      double const baud (12000.0 / m_nsps);
      // fade out parameters (no fade out for tuning)
      unsigned int i0=0,i1=0;
      if(!m_tuning) {
        i0=(m_symbolsLength - 0.017) * 4.0 * m_nsps;
        i1= m_symbolsLength * 4.0 * m_nsps;
      }
      if(m_bFastMode and !m_tuning) {
        i1=m_TRperiod*48000.0 - 24000.0;
        i0=i1-816;
      }

      sample=0;
      for (unsigned i = 0; i < numFrames && (m_tuning || m_ic <= i1); ++i) {
        isym=0;
        if(!m_tuning and m_TRperiod!=3.0) isym=m_ic/(4.0*m_nsps);   //Actual fsample=48000
        if(m_bFastMode && !m_tuning) isym=isym%m_symbolsLength;
        if (isym != m_isym0 || m_trfrequency != m_frequency0) {
          if(itone[0]>=100) {
            m_toneFrequency0=itone[0];
          } else {
            if(m_toneSpacing==0.0) {
              m_toneFrequency0=m_trfrequency + itone[isym]*baud;
            } else {
              m_toneFrequency0=m_trfrequency + itone[isym]*m_toneSpacing;
            }
          }
          m_dphi = m_twoPi * m_toneFrequency0 / audioSampleRate;
          m_isym0 = isym;
          m_frequency0 = m_trfrequency;         //???
        }

        qint64 const j=m_ic/480;
        if(m_fSpread>0.0 and j!=m_j0) {
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
          float x1=QRandomGenerator::global ()->generateDouble ();
          float x2=QRandomGenerator::global ()->generateDouble ();
#else
          float x1=(float)qrand()/RAND_MAX;
          float x2=(float)qrand()/RAND_MAX;
#endif
          toneFrequency = m_toneFrequency0 + 0.5*m_fSpread*(x1+x2-1.0);
          m_dphi = m_twoPi * toneFrequency / audioSampleRate;
          m_j0=j;
        }

        m_phi += m_dphi;
        if (m_phi > m_twoPi) m_phi -= m_twoPi;
        //ramp for first tone
        if (m_ic==0) m_amp = m_amp * 0.008144735;
        if (m_ic > 0 and  m_ic < 191) m_amp = m_amp / 0.975;
        //ramp for last tone
        if (!m_tuning && m_ic > i0) m_amp = 0.99 * m_amp;
        if (!m_tuning && m_ic > i1) m_amp = 0.0;
        sample=qRound(newVolume * m_amp*qSin(m_phi));

        //transmit from a precomputed FT8 wave[] array:
        if(!m_tuning and (m_toneSpacing < 0.0)) {
          m_amp=32767.0;
          sample=qRound(newVolume * m_amp*nbm_foxwave ()[m_ic]);
        }
        samples = load (postProcessSample (sample), channels, samples);
        ++framesGenerated;
        ++m_ic;
      }

      if (!m_tuning && m_amp == 0.0) { // TODO G4WJS: compare double with zero might not be wise
        if (m_cwId.isEmpty ()) {
          // no CW ID to send
          m_state = Idle;
          Q_EMIT tci_mod_active(m_state != Idle);
          return framesGenerated * channels;
        }
        m_phi = 0.0;
      }

      m_frequency0 = m_trfrequency;
      // done for this chunk - continue on next call
      if (samples != end && framesGenerated) {
      }
      while (samples != end) { // pad block with silence
        samples = load (0, channels, samples);
        ++framesGenerated;
      }
      return framesGenerated * channels;
    }
      // fall through

    case Idle:
      while (samples != end) samples = load (0, channels, samples);
  }

  Q_ASSERT (Idle == m_state);
  return 0;
}

quint16 TCITransceiver::readJttyAudioData (float * data, qint32 maxSize, quint32 channels, qreal txAtten)
{
  Q_ASSERT (channels == 1u || channels == 2u);
  Q_ASSERT (maxSize >= 0 && !(static_cast<quint32> (maxSize) % channels));

  if(maxSize==0) return 0;

  qreal const newVolume = pow(2.22222 * (45 - txAtten) * 0.01,2);
  qint64 const numFrames (maxSize/channels);
  float * samples (reinterpret_cast<float *> (data));
  qint64 framesGenerated (0);

  // JTTY is pre-rendered mono PCM shared with the soundcard path. When the FIFO
  // runs dry we keep sending silence until the drain guard proves the last real
  // sample has cleared the backend.
  for (qint64 i = 0; i < numFrames; ++i)
    {
      qint32 sample = qRound (newVolume * m_txAudioQueue.pullSample (m_jttyDrainGuard));
      if (sample > std::numeric_limits<qint16>::max ()) sample = std::numeric_limits<qint16>::max ();
      if (sample < std::numeric_limits<qint16>::min ()) sample = std::numeric_limits<qint16>::min ();
      samples = load (postProcessSample (qint16 (sample)), channels, samples);
      ++framesGenerated;
    }

  return framesGenerated * channels;
}

qint16 TCITransceiver::postProcessSample (qint16 sample) const
{
  if (m_silent) return 0;       // footswitch TX: operator supplies the modulation
  if (m_addNoise) {  // Test frame, we'll add noise
    qint32 s = m_fac * (gran () + sample * m_snr / 32768.0);
    if (s > std::numeric_limits<qint16>::max ()) {
      s = std::numeric_limits<qint16>::max ();
    }
    if (s < std::numeric_limits<qint16>::min ()) {
      s = std::numeric_limits<qint16>::min ();
    }
    sample = s;
  }
  return sample;
}

// IC8TEM-Claude (9/12, voce 36 «V12 TCI robusto come JTDX-VU»): il server TCI e' caduto. Ogni 5 s si riapre la
// connessione (mai una finestra); quando risponde di nuovo si rifa' l'avvio di do_start (split spento, RX2,
// audio, sensori) e si rimette la frequenza dell'operatore. Se la caduta era in trasmissione la finestra
// riceve un solo guasto, che ferma la TX e la lascia ferma finche' l'operatore non la riabilita.
// IC8TEM-Claude (voce 91, proposta di IZ0JNY): guadagno RX regolato da NBMODES. Solo con il TCI pronto
// e mai in TX; il passo arriva già deciso (nbm::tciagc::endPeriod), qui si applica entro il valore
// trovato all'avvio ± rangeDb. Senza ancora una lettura si chiede agc_gain:<rx>; e il passo si
// applica alla risposta.
void TCITransceiver::rx_gain_step (int step_db)
{
  if (!commander_ || !inConnected || !tci_Ready || !_power_ || PTT_ || requested_PTT_) return;
  if (agc_gain_manual_) return;   // l operatore ha deciso lui: niente più passi
  int const range = nbm::tciagc::Params {}.rangeDb;
  if (!agc_gain_known_)
    {
      agc_gain_pending_ = qBound (-range, agc_gain_pending_ + step_db, range);
      sendTextMessage (CmdAgcGain + SmDP + rx_ + SmTZ);
      return;
    }
  if (!step_db) return;
  int const v = nbm::tciagc::applyStep (agc_gain_, step_db, agc_gain_base_ - range, agc_gain_base_ + range);
  if (v == agc_gain_) return;
  CAT_INFO ("TCI (voce 91): agc_gain " << agc_gain_ << " -> " << v << " dB (avvio " << agc_gain_base_ << ")");
  agc_gain_ = v;
  agc_gain_changed_ = true;
  agc_gain_await_echo_ = true;
  sendTextMessage (CmdAgcGain + SmDP + rx_ + SmCM + QString::number (v) + SmTZ);
}

// IC8TEM-Claude (11/12, voce 256, JTDX rc4): al cambio di banda il guadagno lasciato su quella banda (se gia' visitata)
void TCITransceiver::rx_gain_band (QString const& band)
{
  int const range = nbm::tciagc::Params {}.rangeDb;
  bool const ready = commander_ && inConnected && tci_Ready && _power_ && !PTT_ && !requested_PTT_;
  auto const v = nbm::tciagc::switchBand (agc_band_memory_, band.toStdString (), agc_gain_known_ && ready,
                                          agc_gain_manual_, agc_gain_, agc_gain_base_ - range, agc_gain_base_ + range);
  if (!v) return;
  CAT_INFO ("TCI (voce 256): banda " << band << ", agc_gain " << agc_gain_ << " -> " << *v << " dB (ultimo usato qui)");
  agc_gain_ = *v;
  agc_gain_changed_ = true;
  agc_gain_await_echo_ = true;
  sendTextMessage (CmdAgcGain + SmDP + rx_ + SmCM + QString::number (*v) + SmTZ);
}

void TCITransceiver::rx_gain_restore ()
{
  // IC8TEM-Claude (11/12, voce 256, revisione): regolazione spenta -> la memoria per banda riparte da capo (con la
  // regolazione spenta i cambi di banda non arrivano qui e la banda ricordata sarebbe vecchia)
  agc_band_memory_ = nbm::tciagc::BandMemory {};
  agc_gain_pending_ = 0;
  agc_gain_manual_ = false;       // spunta spenta o radio chiusa: alla prossima accensione si riparte
  if (!agc_gain_known_ || !agc_gain_changed_ || !commander_ || !inConnected) return;
  agc_gain_changed_ = false;
  if (agc_gain_ == agc_gain_base_) return;
  CAT_INFO ("TCI (voce 91): agc_gain rimesso a " << agc_gain_base_ << " dB");
  agc_gain_ = agc_gain_base_;
  agc_gain_await_echo_ = true;
  sendTextMessage (CmdAgcGain + SmDP + rx_ + SmCM + QString::number (agc_gain_base_) + SmTZ);
}

// IC8TEM-Claude (10/12, voce 120): potenza dell'SDR via TCI (comando drive), stesso contratto della
// potenza via CAT (voce 47): query_rf_power legge, set_rf_power scrive solo su richiesta dell'operatore.
// La risposta (o il cambio fatto nel programma SDR) arriva in processMessage (Cmd_Drive).
QString TCITransceiver::drive_command (QString const& value) const
{
  QString cmd = CmdDrive;
  if (ESDR3 || HPSDR) cmd += SmDP + rx_ + (value.isEmpty () ? QString {} : SmCM + value);
  else if (!value.isEmpty ()) cmd += SmDP + value;
  return cmd + SmTZ;
}

void TCITransceiver::query_rf_power ()
{
  if (!commander_ || !inConnected || !tci_Ready)
    {
      Q_EMIT rf_power_level (false, 0);
      return;
    }
  if (drive_known_)
    {
      bool ok {false};
      double const value = drive_.toDouble (&ok);
      if (ok) Q_EMIT rf_power_level (true, qBound (0, int (std::lround (value)), 100));
    }
  sendTextMessage (drive_command ({}));
}

void TCITransceiver::set_rf_power (int percent)
{
  if (!commander_ || !inConnected || !tci_Ready)
    {
      CAT_WARNING ("TCI: potenza non impostata, collegamento TCI non pronto");
      Q_EMIT rf_power_level (false, 0);
      return;
    }
  percent = qBound (0, percent, 100);
  CAT_INFO ("TCI: potenza dell'SDR impostata dall'operatore: " << percent << "%");
  requested_drive_ = QString::number (percent);
  sendTextMessage (drive_command (requested_drive_));
}

void TCITransceiver::link_tick ()
{
  // mai dentro un comando in corso (le attese dei comandi girano su loop annidati)
  if (busy_rx_frequency_ || busy_other_frequency_ || busy_split_ || busy_mode_ || busy_PTT_ || busy_rx2_) return;
  if (link_polling_) return;
  try
    {
      tci_link_poll ();
    }
  catch (std::exception const& e)
    {
      if (linkTimer_) linkTimer_->stop ();
      offline (QString::fromUtf8 (e.what ()));
      return;
    }
  if (!reconnect_.retrying () && linkTimer_) linkTimer_->stop ();
}

void TCITransceiver::tci_link_poll ()
{
  // una sola esecuzione per volta: tci_resume attende su loop annidati e nel frattempo
  // possono scattare sia link_tick sia do_poll
  if (link_polling_) return;
  struct Guard {bool& f; explicit Guard (bool& b) : f (b) {f = true;} ~Guard () {f = false;}} guard {link_polling_};
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  if (reconnect_.takeTxStopped ())
    throw error {tr ("TCI connection lost during transmission: transmission stopped")};
  if (inConnected)
    {
      if (tci_resume ())
        {
          reconnect_.restored (QDateTime::currentMSecsSinceEpoch ());
          liveness_.connected (liveClock_.elapsed ());   // voce 485
          Q_EMIT link_state_changed (true, false);
          CAT_WARNING ("TCI: collegamento ripristinato dopo " << reconnect_.lastDownMs () / 1000 << " s");
        }
      return;
    }
  if (!reconnect_.due (now) || !commander_) return;
  int const n = reconnect_.attempt (now);
  if (nbm::TciReconnect::shouldLog (n))
    CAT_WARNING ("TCI: tentativo di riconnessione " << n << " a " << url_.toString ());
  error_.clear ();
  commander_->abort ();
  commander_->open (url_);
}

bool TCITransceiver::tci_resume ()
{
  if (!ready_seen_) mysleep7 (2000);              // il server manda il saluto e poi «ready»
  if (!inConnected) return false;
  error_.clear ();
  send_split (false);   // voce 515
  split_ = false;
  split_corrections_ = 0;
  tci_Ready = true;
  if (!_power_)
    {
      if (rig_power_) rig_power (true);
      QElapsedTimer waited;
      waited.start ();
      while (!_power_ && inConnected)
        {
          auto const remaining = 2000 - waited.elapsed ();   // voce 728
          if (remaining <= 0) break;
          mysleep7 (static_cast<int> (remaining));
        }
      if (!_power_ || !inConnected)
        {
          // SDR acceso ma non avviato: si riprova al prossimo tentativo, senza guasto
          tci_Ready = false;
          if (inConnected) commander_->abort ();
          return false;
        }
    }
  if (rx_ == "1" && !rx2_) rx2_enable (true);
  if (tci_audio_)
    {
      stream_audio (true);
      mysleep7 (500);
    }
  if (ESDR3)
    sendTextMessage (CmdRxSensorsEnable + SmDP + (do_snr_ ? "true" : "false") + SmCM + "500" + SmTZ);
  if (ESDR3)
    sendTextMessage (CmdTxSensorsEnable + SmDP + (do_pwr_ ? "true" : "false") + SmCM + "500" + SmTZ);
  // la frequenza dell'operatore (l'SDR riavviato puo' essere altrove)
  if (!requested_rx_frequency_.isEmpty () && requested_rx_frequency_ != rx_frequency_)
    sendTextMessage (CmdVFO + SmDP + rx_ + SmCM + "0" + SmCM + requested_rx_frequency_ + SmTZ);
  sendTextMessage (drive_command ({}));   // voce 120: rilegge la potenza dell'SDR per il cursore
  if (stream_audio_) do_audio (true);
  foreign_tx_check ();   // voce 509: radio ritrovata in TX
  return inConnected && tci_Ready;
}
