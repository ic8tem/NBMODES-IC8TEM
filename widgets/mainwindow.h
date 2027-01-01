// -*- Mode: C++ -*-
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <vector>
#include "widgets/NbmHunt.hpp"
#include "widgets/NbmLast10.hpp"   // voce 869
#include "widgets/NbmRecentCq.hpp"   // voce 915
#include "widgets/NbmWideUse.hpp"   // voce 829
#include "widgets/NbmLiveTropo.hpp"
#include <QMainWindow>
#include <QCoreApplication>   // voce 396: blocco TX per ROS tenuto nell'applicazione
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QLabel>
#include <QThread>
#include <QProcess>
#include <QProgressBar>
#include <QTimer>
#include <QDateTime>
#include <QElapsedTimer>
#include <QMap>
#include <QRegExp>
#include <QRegularExpression>
#include <QList>
#include <QSharedPointer>
#include <QAudioDeviceInfo>
#include <QStringList>
#include <QScopedPointer>
#include <QDir>
#include <QFile>
#include <QAbstractSocket>
#include <QHostAddress>
#include <QPointer>
#include <QSpinBox>
class QDialog;
class QVBoxLayout;
class QNetworkReply;
class QTableWidget;
class QListWidget;
class QAction;
class QMouseEvent;
#include <QSet>
#include <QHash>
#include <QVector>
#include <QScrollBar>
#include <QTextBlock>
#include <QQueue>
#include <QFuture>
#include <QFutureSynchronizer>
#include <QFutureWatcher>
#include <QDateTime>
#include <array>
#include <initializer_list>
#include <memory>
#include <optional>

class QHBoxLayout;
class QSlider;
class QMenu;
class QToolButton;
class QComboBox;
class QToolButton;
class WaitFeaturesApplicationTestController;
namespace DecoderIpc {class Session;}
namespace nbm {class CallInfo; class GridWindow; class JtdxCompanion; class MshvCompanion; class HuntDialog; class Updater; class LiveTropoData;}
namespace nbm {class Call3Updater; class G7Locator; class TopBars;}
#include "NbmDecodeLoad.hpp"
#include "NbmRadioGuard.hpp"   // voce 810
#include "NbmHoundFreq.hpp"   // voce 817
#include "NbmDecodeBand.hpp"   // voce 490: banda a 3000 Hz quando il PC non ce la fa
#include "widgets/NbmFt8Light.hpp"   // voce 742

#include "DecodedGridHistory.hpp"
#include "MultiGeometryWidget.hpp"
#include "NonInheritingProcess.hpp"
#include "Audio/AudioDevice.hpp"
#include "Audio/TxIdentity.hpp"
#include "Audio/TxPlaybackDiagnostics.hpp"
#include "Audio/TxPlaybackEvidence.hpp"
#include "Audio/TxRequest.hpp"
#include "Audio/WavLoadCoordinator.hpp"
#include "commons.h"
#include "widgets/NbmWheelDial.hpp"   // voce 802
#include "widgets/NbmQsoDone.hpp"   // voci 769 e 770
#include "widgets/NbmCallArm.hpp"   // IC8TEM-Claude (9/12, voce 90)
#include "widgets/NbmWaitCallKeep.hpp"
#include "widgets/NbmWaitPounce.hpp"
#include "lib/qra/q65/q65_limits.h"
#include "FastDecode.hpp"
#include "ReferenceSpectrum.hpp"
#include "Radio.hpp"
#include "widgets/NbmWantedCall.hpp"   // IC8TEM-Claude (9/12, voce 6)
#include "widgets/NbmWantedRows.hpp"   // IC8TEM-Claude (28/12, voce 794)
#include "widgets/NbmMemGuard.hpp"     // IC8TEM-Claude (18/12, voce 497): memoria della x86
#include "widgets/NbmTxSwitch.hpp"  // IC8TEM-Claude (22/12, voce 555): cambio della TX in corsa
#include "widgets/NbmTxDefer.hpp"   // IC8TEM-Claude (22/12, voce 521): TX rimandata da un doppio clic tardivo
#include "widgets/NbmMaLogic.hpp"   // IC8TEM-Claude (10/12, voce 182): andamento dell'SNR (nbm::ma::SnrTrend)
#include "widgets/NbmSwrGuard.hpp"  // IC8TEM-Claude (10/12, voce 184): protezione SWR
#include "widgets/NbmMshvSettings.hpp"   // IC8TEM-Claude (11/12, voce 224)
#include "widgets/NbmLateBatch.hpp"    // voce 516
#include "widgets/NbmWavPrune.hpp"   // voce 566: pulizia dei WAV salvati in sottofondo
#include "widgets/NbmLateCallDb.hpp"   // IC8TEM-Claude (12/12, voce 390 A1)
#include "widgets/NbmLateBatch.hpp"    // voce 522: nbm::late::PeriodLine
#include "widgets/NbmHotSpot.hpp"   // voce 403: punti HOT A/B del meteor scatter per il rotore
#include "widgets/NbmDiversity.hpp"   // IC8TEM-Claude (16/12, voce 450): doppio ascolto misurabile
#include "widgets/NbmTxGap.hpp"     // IC8TEM-Claude (10/12, voce 181): TX nel buco libero
#include "widgets/NbmTxOnDxFreq.hpp"   // IC8TEM-Claude (17/12, voce 482): TX sulla stessa frequenza del DX
#include "widgets/NbmMonitorNoRig.hpp"   // IC8TEM-Claude (22/12, voce 572): Monitor acceso senza radio
#include "widgets/NbmSpotGate.hpp"       // IC8TEM-Claude (22/12, voce 579): spot solo con una frequenza vera
#include "widgets/NbmOutOfBand.hpp"   // IC8TEM-Claude (22/12, voce 511): radio fuori da tutte le bande
#include "widgets/NbmCatPortWatch.hpp"   // IC8TEM-Claude (18/12, voce 499): porta COM del CAT sparita
#include "widgets/NbmIniBackup.hpp"   // IC8TEM-Claude (18/12, voce 499): copia dell'ultimo .ini buono
#include "widgets/NbmPileup.hpp"   // IC8TEM-Claude (18/12, voce 499): misura del pile-up
#include "OperatingFrequency.hpp"
#include "OperatingBand.hpp"
#include "ModeEntry.hpp"
#include "models/Modes.hpp"
#include "models/FrequencyList.hpp"
#include "Configuration.hpp"
#include "JttyN1mmOutput.hpp"
#include "JttyReceiveAudio.hpp"
#include "JttyMmttyHandoff.hpp"
#include "JttyTxLifecycle.hpp"
#include "WSPR/WSPRBandHopping.hpp"
#include "Transceiver/Transceiver.hpp"
#include "DisplayManual.hpp"
#include "Network/PSKReporter.hpp"
#include "Network/Cloudlog.hpp"
#include "logbook/logbook.h"
#include "astro.h"
#include "widgets/nbm_doppler_step.hpp"
#include "widgets/NbmQ65Windows.hpp"   // voce 791: LateWatch
#include "widgets/NbmCpuLoadPage.hpp"   // IC8TEM-Claude (19/12, voce 531, IT9SVJ): Usage della linguetta «CPU LOAD»
#include "widgets/nbm_sdr_status.hpp"   // IC8TEM-Claude (13/12, voce 381): riga SDR del riquadro Stato
#include "qtextbrowser.h"
#include "widgets/QSYMessageCreator.h"
#include "widgets/QSYMessage.h"
#include "widgets/displaytext.h"
#include "widgets/qsymonitor.h"
#include "MessageBox.hpp"
#include "Network/NetworkAccessManager.hpp"
#include "AutoRespondSelectionLatch.hpp"
#include "AutoRespondScoring.hpp"
#include "AutoRespondPeriod.hpp"
#include "HoundTransmissionPolicy.hpp"
#include "HoundAutoTracker.hpp"
#include "JttyLiveEntry.hpp"
#include "JttyMacroSets.hpp"
#include "JttyTransmitEcho.hpp"
#include "JttyTransmitHistory.hpp"
#include "JttyTransmitQueue.hpp"
#include "QsoProgress.hpp"
#include "widgets/NbmMultiAnswer.hpp"
#include "widgets/NbmCloseOrder.hpp"   // voce 696: nbm::closing::UpdateWait
#include "widgets/NbmBandSchedule.hpp"
#include "widgets/NbmRxHop.hpp"
#include "widgets/NbmReconnect.hpp"
#include "widgets/NbmAudioStall.hpp"   // IC8TEM-Claude (18/12, voce 495): audio fermo
#include "widgets/NbmCqNone.hpp"       // voce 921
#include "widgets/NbmAlerts.hpp"       // IC8TEM-Claude (22/12, voce 594): avvisi del riquadro rosso
#include "widgets/NbmMoonEnd.hpp"      // IC8TEM-Claude (31/12, voce 865)
#include "widgets/NbmResume.hpp"       // IC8TEM-Claude (18/12, voce 495): ripresa dopo standby
#include "widgets/NbmPowerEvents.hpp"  // voce 495: nbm::power::uptimeMs, tempo che l'ora di Windows (voce 476) non sposta
#include "widgets/NbmUdpPorts.hpp"     // IC8TEM-Claude (18/12, voce 495): porte UDP di piu' NBMODES
#include "DecodeOperatingContext.hpp"
#include "DecodeOutputPlan.hpp"
#include "BestSPController.hpp"
#include "DecoderBackend.hpp"
#include "Ft8MtdDecodeCoordinator.hpp"
#include "RigFrequencyChangePolicy.hpp"
#include "BeaconTxController.hpp"
#include "FootswitchInput.hpp"

#define NUM_JT4_SYMBOLS 206                //(72+31)*2, embedded sync
#define NUM_JT65_SYMBOLS 126               //63 data + 63 sync
#define NUM_JT9_SYMBOLS 85                 //69 data + 16 sync
#define NUM_WSPR_SYMBOLS 162               //(50+31)*2, embedded sync
#define NUM_MSK144_SYMBOLS 144             //s8 + d48 + s8 + d80
#define NUM_Q65_SYMBOLS 85                 //63 data + 22 sync
#define NUM_FT8_SYMBOLS 79
#define NUM_SUPERFOX_SYMBOLS 153
#define NUM_FT4_SYMBOLS 105
#define NUM_FST4_SYMBOLS 160             //240/2 data + 5*8 sync
#define NUM_CW_SYMBOLS 250
#define MAX_NUM_SYMBOLS 250
#define TX_SAMPLE_RATE 48000
#define NRING 3456000
#define MAX_HOUNDS_IN_QUEUE 10

// extern int volatile itone[MAX_NUM_SYMBOLS];   //Audio tones for all Tx symbols
// extern int volatile icw[NUM_CW_SYMBOLS];	    //Dits for CW ID

//--------------------------------------------------------------- MainWindow
namespace nbm {class PskHeard; class PskValidate; class WsprMemory; class WsprHeard; class RigctlServer; class TciServer; class ClusterClient; struct ClusterSpot; class PingDisplay; class MshvEngine; class WideWatch; class WideFeeds; class KstChat; class KstDialog; struct KstUser; struct KstSettings; struct KstStationRow;}
namespace nbm {namespace livecq {class Sender; class Reader;}}   // voci 811 e 824
class QLocalServer;
namespace nbm {class LotwAuto; class NotSentWindow; class WhoHearsMe; class TropoAlert; class Rotator; class LogUpload; class LogBatchUpload; class DxSummit; class StationWindow; class Map65Window;}
namespace nbm {class ApFilterService; struct ApEntry;}   // IC8TEM-Claude (5/12, filtro a priori)
namespace nbm {namespace listen {class Hub; class Panel;}}   // IC8TEM-Claude (16/12, voce 410)
namespace nbm {class MsPrioriCore; struct MsVerdict;}   // IC8TEM-Claude (8/12, voce 23, riconoscitore MS a priori)
namespace nbm {class NtpCheck; class ClockPopup;}   // IC8TEM-Claude (9/12, voce 2; popup 17/12)
namespace nbm {namespace udplog {struct Qso;}}    // voce 789
namespace nbm {namespace autospot {struct Qso;}}  // voce 838
namespace nbm {namespace wavelog {class Queue;}}   // IC8TEM-Claude (10/12, voce 203)
namespace nbm {namespace fullprof {enum class Busy;}}   // IC8TEM-Claude (22/12, voce 650)
namespace nbm {namespace station {struct Context;}}   // IC8TEM-Claude (10/12, voce 211)
namespace nbm {namespace txlock {class Shared;}}      // IC8TEM-Claude (10/12, voce 212)
namespace nbm {class Qo100View;}   // IC8TEM-Claude (9/12, QO-100)
namespace nbm {class SatStrip;}    // IC8TEM-Claude (22/12, voce 659)
namespace nbm {class MsOtherModes;}   // voce 903
namespace nbm {namespace ft4alert {class Watch;}}   // voce 748
namespace nbm {struct Rs44;}       // IC8TEM-Claude (22/12, voce 660)
namespace nbm {class MissedCqWindow;}   // IC8TEM-Claude (10/12, voce 183)
namespace nbm {namespace dxped {enum class Choice;}}   // IC8TEM-Claude (16/12, voce 402)
namespace nbm {struct PingPeriod;}   // voce 907
namespace nbm {namespace tx1 {struct Facts;}}   // IC8TEM-Claude (22/12, voce 658)
namespace Ui {
class MainWindow;
}

class QWidget;
class QRadioButton;
struct QMapDecodeRecord;
class QFocusFrame;
class QFrame;
class QBoxLayout;
class QGridLayout;
class QButtonGroup;

class QProcessEnvironment;
class QPaintEvent;
class QSharedMemory;
class QLockFile;   // IC8TEM-Claude (18/12, voce 495): porte UDP
class JttyReceiveLine;
class QSplashScreen;
class QSettings;
class QLineEdit;
class QFont;
class QHostInfo;
class EchoGraph;
class FastGraph;
class WideGraph;
class LogQSO;
class Transceiver;
class MessageAveraging;
class ActiveStations;
class FoxLogWindow;
class CabrilloLogWindow;
class ColorHighlighting;
class MessageClient;
class QTime;
class WSPRBandHopping;
class HelpTextWindow;
class WSPRNet;
class AudioOutputSink;
class Modulator;
class AudioInputSource;
class Detector;
class SampleDownloader;
class MultiSettings;

namespace DecodedMessageReaction
{
  enum class ContestHint;
  enum class ReactionDisposition;
  enum class SelectionOrigin;
  enum class WaitDecodeSource;
  struct QsoReactionEffect;
  struct QsoReactionPlan;
  struct QsoReactionSnapshot;
}
class EqualizationToolsDialog;
class DecodedText;
namespace nbm {class LogWindow;}
class Cloudlog;

#include "Audio/TxAudioQueue.hpp"
#include "Modulator/JttyTxStream.hpp"
#include "QsoCompletion.hpp"
#include <deque>
#include "logbook/NbmFilters.hpp"
#include "NbmCrossband.hpp"   // IC8TEM-Claude (5/12, B2)
#include "NbmSatBand.hpp"     // IC8TEM-Claude (22/12, voce 659)
#include "NbmCqReturn.hpp"   // IC8TEM-Claude (11/12, voce 350): pulsante «Rientro CQ»
#include "widgets/NbmFsk441Rx.hpp"
#include "widgets/NbmMskSlow.hpp"   // voce 904   // IC8TEM-Claude (10/12, voce 110)
#include "widgets/NbmClockFix.hpp"   // IC8TEM-Claude (9/12, voce 2)
#include "Audio/NbmTciAgc.hpp"   // IC8TEM-Claude (9/12, voce 91)
#include "widgets/NbmJtdxSeq.hpp"   // IC8TEM-Claude (11/12, voci 250-251, da JTDX rc9)
#include "widgets/NbmDecodiumIdeas.hpp"   // IC8TEM-Claude (11/12, voci 230-237: idee da Decodium 4)

#ifdef WIN32
class MMTTYIF;
#endif

#include "NbmShown.hpp"   // nbm::shown (voci 405 e 420)
#include "NbmAlcGuard.hpp"   // voce 405
#include "NbmGpuLeakGuard.hpp"   // voce 481
#include "NbmAwayLimit.hpp"   // voce 927
#include "NbmWsprdFault.hpp"   // voce 928
#include "Transceiver/NbmTciLink.hpp"   // voce 485: nbm::TciLinkStatus
#include "widgets/NbmDecoderRestart.hpp"   // voce 496: decoder che si chiude da solo
#include "widgets/NbmImport.hpp"   // voce 517: nbm::ImportResult dell'importazione in un thread a parte
#include "widgets/NbmFileAlert.hpp"   // voce 698: guasti di file senza finestre
#include "widgets/NbmTxIdle.hpp"   // voce 699: niente TX a vuoto o inattesa

class MainWindow
  : public MultiGeometryWidget<2, QMainWindow>
{
  Q_OBJECT;

public:
  using Frequency = Radio::Frequency;
  using FrequencyDelta = Radio::FrequencyDelta;
  using Mode = Modes::Mode;
  using SpecOp = Configuration::SpecialOperatingActivity;

  enum class JttyTxRejectReason
  {
    Empty,
    EncodingFailed,
    QueueFull,
    BackendRejected,
    Aborted,
    NotAvailable,
    BackendTimedOut
  };
  Q_ENUM(JttyTxRejectReason)

  static QRegExp const message_alphabet;
  static QRegularExpression const grid_regexp;
  static QRegularExpression const non_r_db_regexp;

  explicit MainWindow(QDir const& temp_directory, MultiSettings *,
                      DecoderIpc::Session& decoderSession, unsigned downSampleFactor,
                      QSplashScreen *, QProcessEnvironment const&, bool automated_test,
                      QString base_style_sheet,
                      std::unique_ptr<AudioInputSource> audio_input_source = {},
                      std::unique_ptr<AudioOutputSink> sound_output = {},
                      QString decoder_data_path = {},
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
                      std::unique_ptr<DecoderBackend> decoder_backend = {},
#endif
                      QWidget *parent = nullptr);
  ~MainWindow();

#ifdef WIN32
  void initMMTTY(quint16 port);
#endif

  bool decoderBusy () const
    {return m_fastDecodePending || DecodeOwner::None != m_decodeOwner || m_ft8MtdDecodeCoordinator.hasPending () || jttyReviewBusy();}
  void set_mode_from_command_line(const QString& mode, bool lock_mode = false);
  bool decoderBackendRunning () const;
  bool diskDataActive () const {return m_diskData;}
  bool monitoringActive () const {return m_monitoring;}
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  struct LiveAudioTestFt8TransmitRequest
  {
    qint64 session_id {-1};
    qint64 generation {-1};
  };

  bool liveAudioTestMultithreadedFt8Enabled () const {return m_multithreadFT8;}
  int liveAudioTestFt8ThreadCount () const {return m_ft8threads;}
  int liveAudioTestDecodeDepth () const {return m_ndepth & 7;}
  int liveAudioTestFt8Cycles () const {return m_nFT8Cycles;}
  int liveAudioTestFt8Sensitivity () const {return m_ft8Sensitivity;}
  int liveAudioTestFt8DecoderStart () const {return m_ft8DecoderStart;}
  QString liveAudioTestFt8BackpressureDiagnostics () const;
  static constexpr int liveAudioTestDecodeLowFrequency () {return 200;}
  static constexpr int liveAudioTestDecodeHighFrequency () {return 3000;}
  bool configureLiveAudioTestDecodeRange ();
  bool startWavDecodeTest (QString const& path);
  // Reports the decoder unresponsive, as a backend that watches its own progress would.
  bool liveAudioTestStallDecoder ();
  bool prepareLiveAudioTestFt8InputCompletion ();
  QString completeLiveAudioTestFt8Input (qint64 frames);
  bool configureLiveAudioTestHandoff ();
  quint64 liveAudioTestPublishedDecoderGeneration () const
  {
    return m_automated_test && DecodeOwner::Jt9 == m_decodeOwner
      ? m_decoderBackend->activeRequest () : 0;
  }
  quint64 liveAudioTestDecodeCycleGeneration () const {return m_decodeCycleGeneration;}
  quint64 liveAudioTestReceiveEpoch () const {return m_receiveConsumer.epoch ();}
  bool liveAudioTestReceivingAudio () const {return m_receivingAudio;}
  int liveAudioTestHalfSymbols () const {return m_ihsym;}
  std::optional<QString> pollLiveAudioTestJttyFrequencyChanges();
  bool liveAudioTestJttyRigReady() const
  {
    return m_startup_rig_reported && m_rigState.online() && m_rigState.frequency();
  }
  // IC8TEM-Claude (22/12, dalla revisione della voce 574): la finestra sa che l'audio arriva e che dentro c'e' un suono
  bool liveAudioTestRxAudioSeen () const {return m_nbmLastRxAudioMono > 0 && m_nbmLastRxLoudMono > 0;}
  bool startLiveAudioTestJttyWav(QString const& path);
  QString checkLiveAudioTestJttyMailboxOverflow();
  QString checkLiveAudioTestJttyDrain();
  QString checkLiveAudioTestOutputFaults ();
  QString checkQsoCompletionTest (QString const& requestedProfile);
  bool liveAudioTestJttyStreamActive () const
  {
    return m_jttyTxStream && m_jttyTxStream->isActive ();
  }
  LiveAudioTestFt8TransmitRequest startLiveAudioTestFt8Transmit (
    qint64 targetPeriodStartMs);
#endif

  Q_SIGNALS:
  void decoderBackendStarted () const;
  void decoderBackendFailed (QString reason) const;
  void decodeCycleStarted (quint64 generation) const;
  void decodeCycleCompleted (quint64 generation) const;
  void decodeCycleAborted (quint64 generation) const;
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  void ft8DecoderInvocation (bool multithreaded, int threadCount, int depth,
                             int cycles, bool subpass, int decoderStart,
                             int halfSymbols, int sampleCount,
                             int lowFrequency, int highFrequency) const;
  // The sample pointer is borrowed for synchronous test observation.
  void liveAudioTestFt8RequestPublished (decoder_params_t const& params,
                                        decoder_input_metadata_t const& metadata,
                                        short const * samples, qint64 period) const;
  void liveAudioTestFt8SchedulingPoint (int halfSymbols, bool decoderAvailable) const;
  void liveAudioTestFt8RequestCaptured (decoder_params_t const& params,
                                       decoder_input_metadata_t const& metadata,
                                       short const * samples, qint64 period) const;
  void decoderOutputLine (QByteArray line) const;
  void liveAudioTestJttyFramesConsumed (qint64 frames) const;
  void liveAudioTestReceiveRejected (qint64 notifiedFrames) const;
  void liveAudioTestReceiveRange (quint64 epoch, int start, int end, bool accepted) const;
  void liveAudioTestReceiveBlock (ReceiveAudio block) const;
  void liveAudioTestReceiveCallback (qint64 notifiedFrames,
                                     qint64 currentFrames,
                                     qint16 observedLastSample) const;
  void liveAudioTestFt8TransmitStartDecided (qint64 sessionId,
                                             qint64 generation,
                                             qint64 targetPeriodStartMs,
                                             bool accepted,
                                             qint64 actualStartMs) const;
#endif
  void decodedMessageProcessed (QString message) const;
  void decodedMessageDisplayed (QString message) const;
  void jttyTextAccepted(qint64 requestId) const;
  void jttyTextRejected(qint64 requestId, JttyTxRejectReason reason) const;
  void jttyTextCompleted(qint64 requestId) const;
  void jttySessionDrained(qint64 sessionId) const;

  public slots:
  void showSoundInError(const QString& errorMsg);
  void showSoundOutError(TxEvidence::TxOutputError const& error);
  void showStatusMessage(const QString& statusMsg);
  void showStatusWarning(const QString& statusMsg);
  void showStatusRefusal (QString const& statusMsg);         // voce 581: un rifiuto o un errore, in rosso
  void nbmRefuse (QString const& text, int ms = 0);          // voce 581: lo stesso, con la durata
  void nbmNoticesSetup ();
  void nbmNoticesAddFoot ();                                 // la riga di stato della compatta nasce al primo uso
  void nbmShowNotices ();
  // voce 818: contatore dei QSO e dei quadrati (mainwindow_v818.cpp)
  void nbmQsoCountSetup ();
  void nbmQsoCountAddFoot ();
  void nbmQsoCountShow ();
  void nbmQsoCountWindow ();
  bool nbmQsoCountCheck (QString * where) const;   // prova test_wsjtx_comandi_viste
  // JTTY text submission is asynchronous. The returned request id is completed
  // by accepted/rejected signals; accepted means queued for backend transmit,
  // not finished on RF. Graceful external OFF commands should stop submitting
  // new text and let the JTTY drain path stop TX; use abort_jtty_tx() for hard
  // abort.
  qint64 submitJttyText(QString message);
  void updateJttyDecodeHeadings();
  void dataSink(qint64 frames);
  void fastSink(qint64 frames);
  void tci_mod_active(bool on) {m_tci_mod_active = on;}
  void diskDat();
  void freezeDecode(int n);
  void guiUpdate();
  void doubleClickOnCall (QString const& line, QString const& word, Qt::KeyboardModifiers,
                          QString const& clicked_token);
  void doubleClickOnCall2(QString const& line, QString const& word, Qt::KeyboardModifiers,
                          QString const& clicked_token);
  void doubleClickOnFoxQueue(QString const& line, QString const& word, Qt::KeyboardModifiers);
  void doubleClickOnFoxInProgress(QString const& line, QString const& word, Qt::KeyboardModifiers modifiers);
  void readFromStdout();
  void p1ReadFromStdout();
  void setXIT(int n, Frequency base = 0u);
  void setFreq4(int rxFreq, int txFreq);
  void fastPick(int x0, int x1, int y);
  void skedFreq(double sf);
  void jttyDecodeAgainAtSample(quint64 reception, qint64 sample);

private:
  enum class FrequencyChangeIntent {Observation, NominalRequest, BandSelection};
  void requestModeChange (ModeEntry::Request, std::function<void()> setup = {});
  // IC8TEM-Claude (11/12, voce 270, IC8TEM: «q65 jt65, questi modi restano spenti, e si avvisa con fumetto e popup»):
  // Q65 e JT65 bloccati finche' l'operatore non li sblocca (widgets/NbmExperimentalModes.hpp, mainwindow_expmodes.cpp)
  bool nbmExpModeAllowed (QString const& mode);          // guardia di requestModeChange
  bool nbmExpEnsureUnlocked (QString const& mode);       // popup se bloccato; vero = si puo' passare al modo
  bool nbmExpAskUnlock (QString const& mode);            // popup «Abilita comunque (sperimentale)» / «Annulla»
  void nbmExpRefresh (bool leaveLocked);                 // lucchetti, fumetti, pillole; leaveLocked: torna a FT8
  void nbmExpLoad ();                                    // rilegge MultiSettings/NbmModoSperimentale* dal .ini
  bool nbmExpLocked (QString const& mode) const;
  QString nbmExpLockedTip (QString const& mode) const;
  void nbmExpRecheckCurrentMode ();
  bool m_nbmExpJTTY {false};                             // voce 544: sbloccato (MultiSettings/NbmModoSperimentaleJTTY)
  int m_nbmExpQuiet {0};                                 // >0: richieste di programmi/automatismi, niente popup
  int m_nbmExpBypass {0};                                // >0: cambio di modo fatto dal collaudo automatico, senza blocco
  QString m_nbmExpStartupNote;                           // avvio in FT8 al posto di un modo bloccato
  void scheduleModeRefresh (int, QString const&, std::function<void()>);
  void configureHound (bool, ModeEntry::RetunePolicy);
  void applyRemoteConfiguration (quint32 frequency_tolerance, QString const& submode,
                                 bool fast_mode, quint32 tr_period, quint32 rx_df,
                                 QString const& dx_call, QString const& dx_grid, bool generate_messages);
  bool configureMode (QString const&);
  void completeModeFrequencyChange (ModeEntry::Operation const&);
  std::optional<Frequency> freqCalStartTarget ();
  void resumeModeRetune ();
  void setupFST4 ();
  void setupFST4W ();
  void setupFT4 ();
  void setupFT8 ();
  void setupJT4 ();
  void setupJT9 ();
  void setupJT65 ();
  void setupQ65 ();
  void setupJTTY ();
  bool setupMSK144 ();
  void setupWSPR ();
  void setupEcho ();
  void setupFreqCal ();
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  friend class BestSPApplicationTestController;
  friend class WaitFeaturesApplicationTestController;
  friend class OperatingBandApplicationTestController;
#endif
  enum class DecodeOwner
  {
    None,
    Jt9,
    Wsprd
  };

  enum class DecodeEndState
  {
    Completed,
    Aborted
  };

  enum class DecodePublishResult
  {
    Published,
    Unavailable,
    Failed
  };

  struct ActiveJt9Decode
  {
    DecodeOperatingContext context;
    bool obsolete {false};
    Ft8MtdDecodeCoordinator::Stage ft8Stage {Ft8MtdDecodeCoordinator::Stage::None};
    qint64 ft8Period {-1};
    bool nbmEarlyPass {false};   // IC8TEM-Claude (4/12): passata FT8 anticipata, fissata alla pubblicazione della richiesta
  };

  static constexpr int MaxActiveStationRows = 50;
  static constexpr int MaxQ65PileupCallers = Q65_CALLER_CAPACITY;

  void change_layout (std::size_t) override;
  void keyPressEvent (QKeyEvent *) override;
  void closeEvent(QCloseEvent *) override;
  void paintEvent(QPaintEvent *) override;
  void childEvent(QChildEvent *) override;
  bool eventFilter(QObject *, QEvent *) override;
  void showQSYMessage(QString message);
  void save_wave_file(QString const& name, int samples, Frequency frequency,
                      QString const& dgrd);

private slots:
  void initialize_fonts ();
  void ScrollBarPosition(int n);
  void on_actionUse_Dark_Style_triggered (bool checked);
  void on_actionBand_Buttons_triggered ();
  void on_actionVHF_UHF_Buttons_triggered ();
  void on_pb160_clicked();
  void on_pb80_clicked();
  void on_pb60_clicked();
  void on_pb40_clicked();
  void on_pb30_clicked();
  void on_pb20_clicked();
  void on_pb17_clicked();
  void on_pb15_clicked();
  void on_pb12_clicked();
  void on_pb10_clicked();
  void on_pb8_clicked();
  void on_pb6_clicked();
  void on_pb2_clicked();
  void on_pb70_clicked();
  void on_pb50_clicked();
  void on_pb4_clicked();
  void on_pb144_clicked();
  void on_pb220_clicked();
  void on_pb432_clicked();
  void on_pbRS44_clicked();   // voce 660
  void on_pb902_clicked();
  void on_pb23_clicked();
  void on_pb13_clicked();
  void on_pbQO100_clicked();   // IC8TEM-Claude (9/12, QO-100)
  void on_pb9_clicked();
  void on_pb5G_clicked();
  void on_pb10G_clicked();
  void on_pb24G_clicked();
  void check_button_color();
  void refreshWaitFeatureControls();
  void reset_transmit_controls_after_stop ();
  void stopWRTimeout();
  void stopWCTimeout();
  void bandHoppingTimer();
  void bandHopping(bool user_requested = false);
  // IC8TEM-Claude (4/12, JTDX-2): bande programmate per FT8 (ora UTC -> banda)
  void nbmBandScheduleTick ();
  void nbmBandScheduleSetup ();
  void on_houndButton_clicked(bool checked);
  void on_cbHoldTxFreq_clicked (bool);
  void on_ft8Button_clicked();
  void on_ft4Button_clicked();
  void on_msk144Button_clicked();
  void on_q65Button_clicked();
  void on_jt65Button_clicked();
  void on_jttyButton_clicked();   // voce 544
  void on_echoButton_clicked();
  void on_pb15A_clicked();
  void on_pb15C_clicked();
  void on_pb30B_clicked();
  void on_pb60C_clicked();
  void on_pb60D_clicked();
  void on_pb60E_clicked();
  void on_tx1_editingFinished();
  void on_tx2_editingFinished();
  void on_tx3_editingFinished();
  void on_tx4_editingFinished();
  void on_tx5_currentTextChanged (QString const&);
  void on_tx6_editingFinished();
  void on_actionSettings_triggered();
  void on_monitorButton_clicked (bool);
  void on_actionAbout_triggered();
  void on_autoButton_clicked (bool);
  void on_stopTxButton_clicked();
  void on_stopButton_clicked();
  void on_pbBandHopping_clicked();
  void on_actionRelease_Notes_triggered ();
  void on_actionFT8_DXpedition_Mode_User_Guide_triggered();
  void on_actionSuperFox_User_Guide_triggered();
  void on_actionQSG_FST4_triggered();
  void on_actionQSG_Q65_triggered();
  void on_actionQSG_X250_M3_triggered();
  void on_actionQuick_Start_Guide_to_WSJT_X_2_7_and_QMAP_triggered();
  void on_actionOnline_User_Guide_triggered();
  void on_actionLocal_User_Guide_triggered();
  void on_actionWide_Waterfall_triggered();
  void on_actionOpen_triggered();
  void on_actionOpen_next_in_directory_triggered();
  void on_actionDecode_remaining_files_in_directory_triggered();
  void on_actionDelete_all_wav_files_in_SaveDir_triggered();
  void on_actionOpen_log_directory_triggered ();
  void on_actionOpen_ADIF_log_folder_triggered ();
  void on_actionNone_triggered();
  void on_actionSave_all_triggered();
  void on_actionDefault_event_logging_triggered();
  void on_actionDiagnostic_mode_triggered();
  void on_actionDisable_event_logging_triggered();
  void on_actionDownload_EME_Ephemeris_Chart_triggered();
  void on_actionKeyboard_shortcuts_triggered();
  void on_actionSpecial_mouse_commands_triggered();
  void on_actionSolve_FreqCal_triggered();
  void on_actionCopyright_Notice_triggered();
  void on_actionTrademark_Policy_triggered();
  void on_actionSWL_Mode_triggered (bool checked);
  void on_DecodeButton_clicked (bool);
  void decode();
  void on_EraseButton_clicked();
  void band_activity_cleared ();
  void rx_frequency_activity_cleared ();
  void on_txFirstCheckBox_stateChanged(int arg1);
  void set_dateTimeQSO(int m_ntx);
  void set_ntx(int n);
  void on_txrb1_toggled(bool status);
  void on_txrb1_doubleClicked ();
  void on_txrb2_toggled(bool status);
  void on_txrb3_toggled(bool status);
  void on_txrb4_toggled(bool status);
  void on_txrb4_doubleClicked ();
  void on_txrb5_toggled(bool status);
  void on_txrb5_doubleClicked ();
  void on_txrb6_toggled(bool status);
  void on_txb1_clicked();
  void on_txb1_doubleClicked ();
  void on_txb2_clicked();
  void on_txb3_clicked();
  void on_txb4_clicked();
  void on_txb4_doubleClicked ();
  void on_txb5_clicked();
  void on_txb5_doubleClicked ();
  void on_txb6_clicked();
  void on_lookupButton_clicked();
  void on_addButton_clicked();
  void on_ignoreButton_clicked();
  void on_comboBoxCQ_activated ();
  void on_DX_Call_Button_clicked (bool checked);
  void wheelEvent(QWheelEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void on_dxCallEntry_textChanged (QString const&);
  void on_dxGridEntry_textChanged (QString const&);
  void on_dxCallEntry_editingFinished();
  void on_dxCallEntry_returnPressed ();
  void on_genStdMsgsPushButton_clicked();
  void on_logQSOButton_clicked();
  void read_txLog();
  void nbmMaTxLogAttach (bool fresh);   // voce 595: i QSO del log diviso della MA in fondo a txLog
  void nbmMaTxLogLoad ();               // voce 595: quelli delle sessioni di prima, letti all'avvio in un thread
  void on_actionErase_Tx_Log_triggered();
  void read_ignoreList();
  void addCallsignToignoreList();
  void on_actionErase_Ignore_List_triggered();
  void read_ALLCALL7();
  void remove_old_files(const QString &directoryPath, int daysOld);
  void on_actionJT9_triggered();
  void on_actionJT65_triggered();
  void on_actionJT4_triggered();
  void on_actionFT4_triggered();
  void on_actionFT8_triggered();
  void on_actionFST4_triggered();
  void on_actionFST4W_triggered();
  void on_TxFreqSpinBox_valueChanged(int arg1);
  void on_TxFreqSpinBox_2_valueChanged(int arg1);
  void on_actionSave_decoded_triggered();
  void on_actionQuickDecode_toggled (bool);
  void on_actionMediumDecode_toggled (bool);
  void on_actionDeepestDecode_toggled (bool);

  //ft8md
  void on_actionDecFT8cycles1_triggered();
  void on_actionDecFT8cycles2_triggered();
  void on_actionDecFT8cycles3_triggered();
  void on_actionRXfLow_triggered();
  void on_actionRXfMedium_triggered();
  void on_actionRXfHigh_triggered();
  void on_actionMTAuto_triggered();
  void on_actionMT1_triggered();
  void on_actionMT2_triggered();
  void on_actionMT3_triggered();
  void on_actionMT4_triggered();
  void on_actionMT5_triggered();
  void on_actionMT6_triggered();
  void on_actionMT7_triggered();
  void on_actionMT8_triggered();
  void on_actionMT9_triggered();
  void on_actionMT10_triggered();
  void on_actionMT11_triggered();
  void on_actionMT12_triggered();
  void on_actionFT8SensMin_toggled(bool checked);
  void on_actionlowFT8thresholds_toggled(bool checked);
  void on_actionFT8subpass_toggled(bool checked);
  void on_actionStartTwoStage_toggled(bool checked);
  void on_actionStartThreeStage_toggled(bool checked);
  void on_actionStartEarly_toggled(bool checked);
  void on_actionStartNormal_toggled(bool checked);
  void on_actionStartLate_toggled(bool checked);
  void on_actionFT8WidebandDXCallSearch_toggled(bool checked);
  void on_actionUse_multithreaded_FT8_decoder_triggered(bool checked);

  void bumpFqso(int n);
  void on_actionErase_ALL_TXT_triggered();
  void on_reset_cabrillo_log_action_triggered ();
  void on_actionErase_wsjtx_log_adi_triggered();
  void on_actionErase_WSPR_hashtable_triggered();
  void on_actionErase_list_of_Q65_callers_triggered();
  void on_actionExport_Cabrillo_log_triggered();
  void on_actionExport_EME_Cabrillo_log_triggered();
  bool startTx2();
  void startP1();
  void stopTx();
  void stopTx2();
  int rxAudioBufferFrames () const;
  bool startSoundcardInputStream ();   // IC8TEM-Claude (22/12, voce 551): vero = la scheda scelta e' fra quelle presenti
  void applyRxAudioBufferSize ();
  void on_rptSpinBox_valueChanged(int n);
  void killWaveFile();
  void on_tuneButton_clicked (bool);
  void on_pbR2T_clicked();
  void on_pbR2T_2_clicked();
  void on_pbT2R_clicked();
  void on_pbT2R_2_clicked();
  void acceptQSO (QDateTime const&, QString const& call, QString const& grid
                  , Frequency dial_freq, QString const& mode
                  , QString const& rpt_sent, QString const& rpt_received
                  , QString const& tx_power, QString const& comments
                  , QString const& name, QDateTime const& QSO_date_on, QString const& operator_call
                  , QString const& my_call, QString const& my_grid
                  , QString const& exchange_sent, QString const& exchange_rcvd
                  , QString const& propmode, QString const& satellite
                  , QString const& sat_mode
                  , QString const& freqRx, QByteArray const& ADIF);
  void on_bandComboBox_currentIndexChanged (int index);
  void on_bandComboBox_editTextChanged (QString const& text);
  void on_bandComboBox_activated (int index);
  void on_readFreq_clicked();
  void on_RxFreqSpinBox_valueChanged(int n);
  void on_RxFreqSpinBox_2_valueChanged(int n);
  void on_outAttenuation_valueChanged (int);
  void rigOpen ();
  void handle_transceiver_update (Transceiver::TransceiverState const&);
  void handleRadioModeControl (bool yielded, bool ready);
  void handle_transceiver_closing (bool failed);
  void handle_transceiver_failure (QString const& reason);
  void handle_leavingSettings();
  void on_actionAstronomical_data_toggled (bool);
  void on_actionQSYMessage_Creator_triggered();
  void on_actionQSY_Monitor_triggered();
  void on_actionShort_list_of_add_on_prefixes_and_suffixes_triggered();
  void monitor (bool);
  void applyMonitorEffects (bool checked, bool restored);
  OperatingFrequency::Context operatingFrequencyContext () const;
  void end_tuning ();
  void stop_tuning ();
  void stopTuneATU();
  void applyFootswitchSettings ();
  void footswitchPressed ();
  void footswitchReleased ();
  void stopFootswitchTx ();
  void auto_tx_mode(bool);
  void on_actionMessage_averaging_triggered();
  void on_actionActiveStations_triggered();
  void on_contest_log_action_triggered ();
  void on_fox_log_action_triggered ();
  void on_actionColors_triggered();
  void on_actionInclude_averaging_toggled (bool);
  void on_actionInclude_correlation_toggled (bool);
  void on_actionEnable_AP_DXcall_toggled (bool);
  void on_actionAuto_Clear_Avg_toggled (bool);
  void VHF_features_enabled(bool b);
  void nbmSetAudioTrPeriod ();   // voce 558: periodo a modulatore e detector della scheda audio, ognuno se non va col TCI
  void on_sbSubmode_valueChanged(int n);
  void on_cbSendMsg_toggled(bool b);
  void on_cbShMsgs_toggled(bool b);
  void on_cbSWL_toggled(bool b);
  void on_cbTx6_toggled(bool b);
  void on_cbAutoSeq_toggled(bool b);
  void on_cbLowerCase_toggled(bool);
  void networkError (QString const&);
  void on_ClrAvgButton_clicked();
  void on_actionWSPR_triggered();
  void on_syncSpinBox_valueChanged(int n);
  void on_TxPowerComboBox_currentIndexChanged(int);
  void on_sbTxPercent_valueChanged(int n);
  void on_cbUploadWSPR_Spots_toggled(bool b);
  void WSPR_config(bool b);
  void uploadWSPRSpots (bool direct_post = false, QString const& decode_text = QString {});
  void TxAgain();
  void uploadResponse(QString const& response);
  void on_WSPRfreqSpinBox_valueChanged(int n);
  void on_sbFST4W_RxFreq_valueChanged(int n);
  void on_sbFST4W_FTol_valueChanged(int n);
  void on_pbTxNext_clicked(bool b);
  void on_actionEcho_Graph_triggered();
  void on_actionEcho_triggered();
  void on_actionFast_Graph_triggered();
  void fast_decode_done();
  void on_actionMeasure_reference_spectrum_triggered();
  void on_actionErase_reference_spectrum_triggered();
  void on_actionMeasure_phase_response_triggered();
  void on_sbTR_valueChanged (int);
  void on_sbTR_FST4W_valueChanged (int);
  void on_sbFtol_valueChanged (int);
  void on_sbFtol_2_valueChanged (int);
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X db0c7be, on_comboBoxJttyStyle_currentIndexChanged tolto (tendina
  // sostituita dai pulsanti Run / S&P / Chat, collegati nel costruttore)
  void on_cbFast9_clicked(bool b);
  void on_sbCQTxFreq_valueChanged(int n);
  void on_cbCQTx_toggled(bool b);
  void on_actionMSK144_triggered();
  void on_actionJTTY_triggered();
  void on_actionQ65_triggered();
  void on_actionFreqCal_triggered();
  void splash_done ();
  void on_measure_check_box_stateChanged (int);
  void on_freqcal_range_check_box_toggled (bool);
  void on_sbNlist_valueChanged(int n);
  void on_sbNslots_valueChanged(int n);
  void on_sbF_Low_valueChanged(int n);
  void on_sbF_High_valueChanged(int n);
  void chk_FST4_freq_range();
  void on_pbFoxReset_clicked();
  void on_pbFreeText_clicked();
  void FoxReset(QString reason);
  void on_comboBoxHoundSort_activated (int index);
  void checkMSK144ContestType();
  void on_pbBestSP_toggled (bool checked);
  void on_RoundRobin_currentTextChanged(QString);
  void setTxMsg(int n);
  bool stdCall(QString const& w);
  void remote_configure (QString const& mode, quint32 frequency_tolerance, QString const& submode
                         , bool fast_mode, quint32 tr_period, quint32 rx_df, QString const& dx_call
                         , QString const& dx_grid, bool generate_messages);
  void annotate_callsign (QString const& callsign, bool sort_order_provided, quint32 sort_order);
  void callSandP2(int nline);
  void qmapCallSandP(QMapDecodeRecord const& record, bool doubleClick);
  void refreshHoundQueueDisplay();
  void queueActiveWindowHound2(QString text);
  void update_tx5(const QString &qsy_text);
  void reply_tx5(const QString &qsy_text);
  void setQSYMessageCreatorStatus(const bool &QSYMessageCreatorValue);
  void on_rbFixedTone_toggled(bool b);
  void on_rbEchoMessage_toggled(bool b);
  void on_rbEchoCW_toggled(bool b);
  void on_leEchoMessage_textChanged();
  void on_pbSendMessage_clicked();

  void on_pbF1_clicked();
  void on_pbF2_clicked();
  void on_pbF3_clicked();
  void on_pbF4_clicked();
  void on_pbF5_clicked();
  void on_pbF6_clicked();
  void on_pbF7_clicked();
  void on_pbF8_clicked();
  void on_pbSF1_clicked();
  void on_pbSF2_clicked();
  void on_pbSF3_clicked();
  void on_pbSF4_clicked();
  void on_pbSF5_clicked();
  void on_pbSF6_clicked();
  void on_pbSF7_clicked();
  void on_pbSF8_clicked();
  void on_pbEditJttyMacros_clicked();
#ifdef WIN32
  void logText(const QString &text);
#endif

private:
  enum class FrequencyRequestOrigin
  {
    User,
    Automatic
  };


  struct Q65StationSelection
  {
    QString call;
    QString grid;
    QString submode;
    QString report;
    bool txFirst;
  };

  void applyExperimentalFT8Filter(const DecodedText& dt, bool& filtered);
  void applyQ65StationSelection (Q65StationSelection const& selection);
  void processFoxSignals(const DecodedText& dt);
  void processSFoxVerification(const DecodedText& dt, bool& filtered);
  DecodedMessageReaction::ReactionDisposition processWaitReplyCall(
    DecodedText const& dt, DecodedMessageReaction::WaitDecodeSource source,
    bool * block_right_display = nullptr);
  bool applyFiltering(const DecodedText& dt, bool& filtered, DecodeClassification const * classification = nullptr);
  DecodeOutputPlan::KeywordFilterDecision decodeFilterDecision (
    DecodedText const&, bool initiallyFiltered, DecodeClassification const *) const;
  void setBestSPArmed (bool armed, QString const& feedback = {});
  void cancelAutomaticCQSelection ();
  void selectTx6Message ();
  enum class CompetingCQSelection {None, WaitAndCall, WaitAndPounce};
  CompetingCQSelection competingCQSelection () const;
  void cancelBestSPForCQSelection ();
  void completeBestSP (quint64 backendRequest);
  void applyHighlighting(const DecodedText& dt, DisplayText * decodePane, bool repeatDxHighlight,
                         DecodeClassification const * classification = nullptr);
  void cycleRespondMode();
  // known: classificazione gia' calcolata della stessa riga, modo e banda (voce 89), o nullptr
  void updateRespondTarget(const DecodedText& dt, const QString& text, bool pounce,
                           QDateTime const& decodePeriodStart, bool diskData,
                           DecodeClassification const * known = nullptr);
  QString selectedTxMessage() const;
  AutoRespondPolicy autoRespondPolicy() const;
  bool pendingCqAutoRespondIntent() const;
  void displayDecodedTextLine(const DecodedText& dt, const QByteArray& line_read, const QString& distance,
                              bool haveFSpread, float fSpread, bool bDisplayPoints,
                              DecodeClassification const& classification,
                              bool hiddenByFilters);
  void nbmPeriodSeparator (QDateTime const& start, QString const& band, QString const& mode, QString const& shortBand);
  QString calculateDistanceAndBearing(const DecodedText& dt, int * km = nullptr);   // km: 0 se la riga non ha un locatore
  void processSuperHoundVerification(const DecodedText& dt);

private:
  Q_SIGNAL void initializeAudioOutputStream (QAudioDeviceInfo,
      unsigned channels, unsigned msBuffered) const;
  Q_SIGNAL void startAudioInputStream (QAudioDeviceInfo const&,
      int framesPerBuffer, AudioDevice * sink,
      unsigned downSampleFactor, AudioDevice::Channel) const;
  Q_SIGNAL void suspendAudioInputStream () const;
  Q_SIGNAL void resumeAudioInputStream () const;
  Q_SIGNAL void stopAudioInputStream () const;
  Q_SIGNAL void FFTSize (unsigned) const;
  Q_SIGNAL void finished () const;
  Q_SIGNAL void transmitFrequency (double) const;
  Q_SIGNAL void endTransmitMessage (bool quick = false) const;
  Q_SIGNAL void tune (bool = true) const;
  Q_SIGNAL void sendMessage (TxEvidence::TxRequest, AudioOutputSink *) const;
  Q_SIGNAL void startJttyStream (TxEvidence::TxRequest, AudioOutputSink *);
  Q_SIGNAL void endJttyStream () const;
  Q_SIGNAL void clearJttyStream (TxAudioQueueEpoch epoch) const;
  Q_SIGNAL void enqueueJttyStream (QByteArray const& samples,
                                   TxAudioQueueEpoch epoch,
                                   qint64 enqueueId) const;
  Q_SIGNAL void outAttenuationChanged (qreal) const;
  Q_SIGNAL void reset_audio_input_stream (bool report_dropped_frames) const;

private:
  enum class TxControlOrigin { Automatic, Local };
  enum class TxEnableIntent { Ordinary, DecodedSelection };
  bool canEnableAutoTx (TxControlOrigin, TxEnableIntent = TxEnableIntent::Ordinary) const;
  bool prepareAutoTxEnable (TxControlOrigin, TxEnableIntent = TxEnableIntent::Ordinary);
  bool installAutoTxEnabled (bool);
  bool setAutoTxEnabled (bool, TxControlOrigin, TxEnableIntent = TxEnableIntent::Ordinary);
  bool tryAutomaticSelection (DecodedText const&, bool * block_right_display = nullptr);
  bool applyWaitReactionPlan (DecodedMessageReaction::QsoReactionPlan const&, DecodedText const&,
                              bool * block_right_display);
  void setTuneEnabled (bool, TxControlOrigin);
  void startPendingRigTune ();
  void cancelRigTune ();
  void updateRadioModeStatus ();
  void set_mode (QString const& mode, ModeEntry::RetunePolicy = ModeEntry::RetunePolicy::Working);
  void dispatchTxRequest (TxEvidence::TxRequest const& request);
  void beginTxEvidenceSession ();
  void beginTxEvidenceGeneration (qint64 committedEndSample = -1,
                                  bool targetKnown = false);
  void recordTxSourceCommit (TxEvidence::TxStartSnapshot const& snapshot);
  void recordRawTxPlayout (TxEvidence::TxRawPlayoutSnapshot const& snapshot);
  void noteTxStopReason (TxEvidence::TxStopReason reason);
  void requestTxStop (TxEvidence::TxStopReason reason);
  void noteTxModeChange (QString const& mode);
  void updateModeControlLock ();
  int txStopTailMs (bool tciAudio) const;
  void stopTxEvidence (int tailMs);
  void captureJttyTxEvidenceTotals (qint64 servedSamples, qint64 totalSamples,
                                    QString const& diagnostic);
  void astroUpdate ();
  void auto_sequence (DecodedText const& message, unsigned start_tolerance, unsigned stop_tolerance, bool noAutomaticAnswer = false);
  void trim_view (bool b);
  void foxTest();
  void chkFT4();
  bool elide_tx1_not_allowed () const;
  void toggle_tx1_enabled_preference ();
  // IC8TEM-Claude (22/12, voce 658, CE3SX): Tx1 saltato resta saltato, widgets/mainwindow_v655.cpp
  nbm::tx1::Facts nbmTx1Facts () const;
  void nbmApplyTx1 ();
  void nbmSetTx1Wanted (bool wanted, char const * where);
  void nbmMaSkipTx1 ();
  QAction * nbmSkipTx1Action ();
  // IC8TEM-Claude (22/12, voce 655, CE3SX): «Pulisci DX» in ogni vista
  void nbmBuildDxClear ();   // voce 767: la «×» nella casella del nominativo
  void nbmClearDx (char const * where);
  bool nbmMaReleaseDx (QString const& call);
  // IC8TEM-Claude (5/12, Tx1 dal clic destro): «Chiama con il locatore (Tx1)» / «Chiama col rapporto (Tx2)»
  void nbmInstallCallMenu ();
  void nbmCallWithFirstTx (QString const& line, bool leftPane, int tx);
  void nbmUpdateTx1Tip ();
  bool rr73_tx4_allowed () const;
  bool send_rr73_for_tx4 () const;
  bool nbmQ65Eme () const;    // IC8TEM-Claude (10/12, voce 190): Q65 con «Decode after EME delay»
  bool nbmRepeatTx () const;  // IC8TEM-Claude (10/12, voce 190): «Tx fino al 73», sempre acceso in Q65 EME
  void set_rr73_tx4 (bool enabled);
  void scheduleLogQso (bool automatic = true, bool noDialog = false);   // noDialog: voce 5, log all'RR73
  void showNextLogQso ();
  void nbmShowLogDlgHere ();   // voce 405: finestra Log QSO davanti e sullo schermo di NBMODES
  void processLogRequests ();
  void applyLogCompletionEffects (QsoLogRequest const&);
  bool ownsQsoContact (QsoLogRequest const&) const;
  QsoLogData captureLogQso ();
  nbm::crossband::LogFrequencies nbmLogFrequencies () const;   // voce 624: FREQ/FREQ_RX/SAT del log adesso
  QString nbmLogBandNow () const;                              // voce 624: banda e modo del log adesso
  QString nbmLogModeNow () const;
  std::shared_ptr<QsoCompletion> currentQsoCompletion ();
  bool repeatIsCurrent (std::shared_ptr<QsoCompletion> const&) const;
  bool repeatContextIsCurrent (std::shared_ptr<QsoCompletion> const&) const;
  void recordFinalConfirmation ();
  void applyPendingQsoClear (std::shared_ptr<QsoCompletion> const&);
  bool updateRepeatTransmission (QStringList const& messageParts);
  void endQsoRepeat (QsoRepeatEnd, std::shared_ptr<QsoCompletion> context = {});
  void readWidebandDecodes();
  void refreshQmapActiveStations(QDateTime const& nowUtc);
  void displayQ65ActiveStations();
  QString activeStationsBand() const;
  Frequency qmapBaseHz () const;
  Frequency qmapDialHz (double rfHz) const;   // da chiedere alla radio per una stazione di QMAP (voce 633)
  void showQ65QsoCount();
  void configActiveStations();
  bool sfox_tx();
  void clearSuperFoxPreparedTx();
  void abortSuperFoxTxStart();
  void displayFoxTxMsgs();
  void jtty_tx(QString message);
  void setJttyPttEnabled(bool on, bool finalOver = false);
  void updateJttyPttStateLabel();
  void maybeCommitJttyLiveEntry();
  void maybeTopUpJttyFiller();
  bool jttyPendingIsOnlyFiller() const;
  qint64 jttyQueuedSamples() const;
  void commitJttyLiveEntry();     // deprecated alias, Ctrl+K
  void startJttyLiveStream();     // deprecated alias, Alt+J
  void autoAdvanceJttyLiveEntry();
  void idleFlushJttyLiveEntry();
  bool commitJttyLiveEntryPlan(bool forceFlush, int holdbackWords, bool isFinal);
  void sendJttyFillerPadding();
  void clearJttyLiveEntry();
  void insertJttyLiveEntryText(QString const& text);
  void insertJttyChatOpener();
  void insertJttyChatSignoff();
  void applyJttyLiveEntryFormatting();
  void guardJttyLiveEntryLock();
  void updateJttyLiveEntryFrameLabel();
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 15de7da (revisione di pulsanti ed etichette), prefisso MyCall
  QString withJttyOverPrefix(QString const& expanded, QString const& uncommitted,
                             bool * added = nullptr);
  double jttyRequestSentFraction(qint64 requestId) const;
  int jttyRequestFramesDone(qint64 requestId) const;
  int countJttyTransmitFrames(QString const& preparedMessage) const;
  Q_SLOT void switchToJttyAfterMmttyStartup();
#ifdef WIN32
  void handleMmttyTxString(QString message);
  void handleMmttyStartTx();
  void handleMmttyStopTx();
  void handleMmttyAbortTx();
  void handleMmttyJttyAccepted(qint64 requestId);
  void handleMmttyJttyRejected(qint64 requestId, JttyTxRejectReason reason);
  void handleMmttyJttyCompleted(qint64 requestId);
  void handleMmttyJttySessionDrained(qint64 sessionId);
  void completeMmttyJttyOutput(bool drained = false);
  void startPendingMmttyJttyTx();
  void beginMmttyHandoff();
  void resumeMmttyHandoff();
  void handleMmttyHandoffTimeout();
  void finalizeMmttyExternalAbort();
  bool mmttyNeedsHandoff() const;
  QString jttyRejectReasonText(JttyTxRejectReason reason) const;
#endif
  void execute_jtty_tx(qint64 requestId, QString message, bool isFinal = true);
  void execute_jtty_tones(qint64 requestId, QString const& message,
                          int const itone[], int nsym, int frequency = -1);
  void enqueueJttySegments(qint64 requestId, QVector<Jtty::TransmitSegment> segments);
  void enqueueJttyToneSegment(qint64 requestId, QString const& message,
                              int const tones[], int toneCount);
  void feedJttyTransmitQueue();
  void updateJttyTransmitDisplay(qint64 servedSamples);
  void endJttyTxEcho();
  void recallJttyTransmission(int step);
  void clearJttySentText();
  void zoomJttyFont(int step);
  QFont jttyDisplayFont() const;
  void updateJttySendButton();
  void onJttyBackendProgress(TxAudioQueueProgress progress);
  qint64 jttyTxCommittedSamples() const;
  void completeJttyTxEnqueue(qint64 requestId,
                             TxAudioQueueProgress progress, bool newSession,
                             bool useTciAudio);
  void logJttyQso();
  void jttyEnterSendsMessage();
  void appendJttyReceivedExchange(QString const& word);
  void updateJttySentExchange();
  void updateJttyQsoFieldsVisibility();
  void abort_jtty_tx();
  void interruptJttyTx();
  void rejectPendingJttyMessages(JttyTxRejectReason reason);
  void sync_tci_tx_volume (bool force = false);
  void onJttyBackendDrained(TxAudioQueueDrainState drain);
  void finishJttyDrain(JttyTxLifecycle::Drain const& drain);
  void onJttyBackendEnqueueAccepted(qint64 enqueueId, qint64 sampleCount,
                                    TxAudioQueueProgress progress);
  void onJttyBackendEnqueueFailed(TxAudioQueueEpoch epoch, qint64 enqueueId,
                                  TxAudioQueueEnqueueFailure failure);
  void handleJttyEnqueueTimeout();
  void handleJttyTxWatchdog();
  void startJttyTxWatchdog(int durationMs);
  bool jtty_key_struck(QKeyEvent * e, QObject * receiver);
  void appendJttyTxBoxText(QString const& text);
  void backspaceJttyTxBox();
  void focusJttyDxCall();
  void installJttyWideGraphKeyFilter();
  bool sendJttyFunctionKey(int index);
  void refreshJttyMacroControls();
  struct JttyReceiveState;
  std::shared_ptr<JttyReceiveState> m_jttyReceive;
  void initializeJttyReceive();
  void consumeJttyAudio(JttyReceiveMailboxPtr mailbox);
  void pumpJttyReceive();
  void refreshJttyReceiveLines();
  void cancelJttyReview();
  void finishJttyReception();
  void restartJttyReception();
  void startJttyReview(quint64 reception, qint64 sample, bool picked);
  void decodeJttyDisk(int k);
  void finishJttyDisk();
  void updateJttyReceivePolicy(bool continuous);
  void updateJttyReceiveContext();
  void updateJttySavePolicy();
  void beginJttyDisk();
  bool jttyReviewBusy() const;
  bool jttyDrainInProgress() const;
  bool jttyDiskActive() const;
  void closeAfterJttyDrain();
  bool m_discardJttyWavLoad = false;
  void drainJttyReceive();
  void jtty_again();
  QString jtty_msg_expand(QString msg, int serialNumber = -1);
  int jttySnrForSelectedWord(QString const& word, bool leftPane) const;
  QString specOpLabel() const;
  void initializeFFT(int nsps);
  void initializeFFT(int nsps, int fftSize);
  void setTxButtonsEnabled(bool enabled);
  void setDXInfo(QString const& call, QString const& grid);
  void setDecodeTitles(QString const& lh, QString const& rh);
  void setDecodeHeadings(QString const& lh, QString const& rh);
  void updateDecodeAccessibility();

  bool inSettings = false;

  quint64 m_startup_trace_run {0};
  bool m_startup_paint_reported {false};
  bool m_startup_decoder_reported {false};
  bool m_startup_audio_reported {false};
  bool m_startup_logbook_reported {false};
  bool m_startup_rig_reported {false};
  bool m_event_filter_ready {false};
  QProcessEnvironment const& m_env;
  NetworkAccessManager m_network_manager;
  bool m_valid;
  QSplashScreen * m_splash;
  QString m_revision;
  bool m_automated_test;
  MultiSettings * m_multi_settings;
  QPushButton * m_configurations_button;
  QPushButton * m_catSearchButton {nullptr};   // IC8TEM-Claude (4/12): ricerca automatica del CAT
  QSettings * m_settings;
  QString m_base_style_sheet;
  QScopedPointer<Ui::MainWindow> ui;
  QButtonGroup * m_tx_message_button_group {nullptr};
  QFocusFrame * m_main_window_focus_frame {nullptr};
  QFrame * m_message_selector_focus_frame {nullptr};
  bool m_keyboard_focus_active {false};
  bool m_tx_first_user_enabled {true};
  bool m_tx_first_mode_enabled {true};

#ifdef WIN32
  MMTTYIF * m_mmttyif {nullptr};
#endif

  Configuration m_config;
  QDir m_decoderDataDir;
  LogBook m_logBook;            // must be after Configuration construction
  Cloudlog m_cloudlog;
  WSPRBandHopping m_WSPR_band_hopping;
  BeaconTx::Controller m_beaconTxController;
  MessageBox m_rigErrorMessageBox;
  QScopedPointer<SampleDownloader> m_sampleDownloader;
  QScopedPointer<EqualizationToolsDialog> m_equalizationToolsDialog;

  QScopedPointer<WideGraph> m_wideGraph;
  QScopedPointer<EchoGraph> m_echoGraph;
  QScopedPointer<FastGraph> m_fastGraph;
  QScopedPointer<LogQSO> m_logDlg;
  QScopedPointer<Astro> m_astroWidget;
  QScopedPointer<QSYMessageCreator> m_QSYMessageCreatorWidget;
  QScopedPointer<QSYMessage> m_QSYMessageWidget;
  QScopedPointer<QSYMonitor> m_qsymonitorWidget;
  QScopedPointer<HelpTextWindow> m_shortcuts;
  QScopedPointer<HelpTextWindow> m_prefixes;
  QScopedPointer<HelpTextWindow> m_mouseCmnds;
  QScopedPointer<MessageAveraging> m_msgAvgWidget;
  QScopedPointer<ActiveStations> m_ActiveStationsWidget;
  QScopedPointer<FoxLogWindow> m_foxLogWindow;
  QScopedPointer<CabrilloLogWindow> m_contestLogWindow;
  QScopedPointer<ColorHighlighting> m_colorHighlighting;
  Transceiver::TransceiverState m_rigState;
  QPointer<MessageBox> m_swrWarning;
  OperatingBand::Controller m_operatingBandController;
  ModeEntry::Queue m_modeEntries;
  // Setup callbacks must not publish or apply frequency effects against provisional controls.
  bool m_modeSetupActive {false};
  QString m_modeSetupMode;
  ModeEntry::PendingRetune m_pendingModeRetune;
  QMap<quint64, std::function<void()>> m_modeSetupContinuations;
  std::optional<QString> m_renderedBand;
  QTimer m_bandReportingTimer;
  QTimer m_bandApTimer;
  QTimer m_bandMskTimer;
  QString m_lastCallsign;
  Frequency  m_dialFreqRxWSPR;  // best guess at WSPR QRG
  bool m_QSYMessageCreatorValue = false;
  bool m_qsymonitorValue = false;

  Detector * m_detector;
  unsigned m_FFTSize;
  AudioInputSource * m_soundInput;
  quint64 m_decodeCycleGeneration {0};
  Modulator * m_modulator;
  QScopedPointer<TxAudioQueue> m_jttyTxQueue;
  JttyTxStream * m_jttyTxStream;
  AudioOutputSink * m_soundOutput;
  int m_rx_audio_buffer_frames_override {0};  // WSJT_RX_AUDIO_BUFFER_FRAMES, 0 = unset
  int m_rx_audio_buffer_frames_active {0};    // size the capture stream was last opened with
  bool m_rx_audio_buffer_restart_pending {false};
  int m_tx_audio_buffer_frames;
  // voce 652: nello heap: un filo fermo nel driver della scheda si abbandona, e ~QThread col filo vivo chiuderebbe NBMODES con un errore
  QThread& m_audioThread {*new QThread};

  qint64  m_msErase;
  qint64  m_secBandChanged;
  qint64  m_msDecStarted; //ft8md
  qint64  m_fullFoxCallTime;
  qint64  m_msEchoTxStart=0;

  OperatingFrequency m_operatingFrequency;
  Frequency m_freqNominalPeriod;
  Frequency m_msk144basefreq {0};
  quint64  m_mslastTX;   //ft8md
  qint32  m_nlasttx;     //ft8md
  qint32  m_lapmyc;      //ft8md
  qint64  m_nbmLapmycTxMs {0};   // IC8TEM-Claude (19/12, voce 541): ultima TX FT8, per spegnere m_lapmyc dopo 2-3 minuti
  bool m_reverse_Doppler;

  double  m_tRemaining;
  double  m_TRperiod;
  double  m_fSpread {0.};
  double  m_s6;
  double  m_fDither {0.};
  double  m_fAudioShift {0.};
  int     m_echoAudioOffset {0};   // voce 27: scarto audio della propria eco con CFOM
  nbm::doppler::RxTxHold m_nbmDopplerHold;   // voce 107: correzioni RX/TX date alla radio, senza tremolio
  double  m_skedFreq {1296.065};

  float   m_DTtol;
  float   m_t0;
  float   m_t1;
  float   m_t0Pick;
  float   m_t1Pick;
  float   m_fCPUmskrtd;
  float   m_tEcho=0;

  qint32  m_waterfallAvg;
  qint32  m_ntx;
  bool m_gen_message_is_cq;
  bool m_send_RR73;
  qint32  m_timeout;
  qint32  m_ndepth;
  qint32  m_ncandthin; //ft8md

  //ft8md
  qint32  m_nFT8Cycles;
  qint32  m_nFT8RXfSens;
  qint32  m_ft8threads;
  qint32  m_ft8Sensitivity;
  qint32  m_ft8DecoderStart;
  qint32  m_nsecBandChanged;
  qint32  m_nFT4depth;
  qint32  m_nsym_jtty {0};
  //ft8md

  qint32  m_sec0;
  qint32  m_RxLog;
  qint32  m_nutc0;
  qint32  m_tx;
  quint64  m_mslastMon;
  quint32 m_delay;
  qint32  m_nsps;
  qint32  m_hsymStop;
  qint32  m_inGain;
  qint32  m_ncw;
  qint32  m_secID;
  qint32  m_idleMinutes;
  qint32  m_nSubMode;
  qint32  m_nclearave;
  bool m_jt65ClearAveragesPending {true};
  bool m_q65ClearAveragesPending {true};
  qint32  m_minSync;
  qint32  m_dBm;
  qint32  m_nWSPRdecodes;
  qint32  m_k0;
  qint32  m_kdone;
  qint32  m_nPick;
  FrequencyList_v2_101::const_iterator m_frequency_list_fcal_iter;
  qint32  m_nTx73;
  qint32  m_UTCdisk;
  QDateTime    m_UTCdiskDateTime;
  qint32  m_wait;
  qint32  m_isort;
  qint32  m_max_dB;
  qint32  m_nSortedHounds=0;
  qint32  m_nHoundsCalling=0;
  qint32  m_Nlist=12;
  qint32  m_Nslots=5;
  qint32  m_Nslots0=0;
  qint32  m_tAutoOn;
  qint32  m_tFoxTx=0;
  qint32  m_tFoxTx0=0;
  qint32  m_maxStrikes=3;      //Max # of repeats: 3 strikes and you're out
  qint32  m_maxFoxWait=3;      //Max wait time for expected Hound replies
  qint32  m_foxCQtime=10;      //CQs at least every 5 minutes
  qint32  m_tFoxTxSinceCQ=999; //Fox Tx cycles since most recent CQ
  HoundTransmissionPolicy::State m_houndTransmissionState;
  qint32  m_earlyDecode=41;
  qint32  m_earlyDecode2=47;
  qint32  m_nDecodes=0;
  qint32  m_maxPoints=-1;
  qint32  m_latestDecodeTime=-1;
  qint32  m_points=-99;
  qint32  m_score=0;
  qint32  m_fDop=0;
  qint32  m_echoSec0=0;
  qint32  m_fetched=0;
  QDateTime m_qmapDisplayTime;   // readWidebandDecodes()'s last "now" (file-playback-aware);
                                 // reused by redraw-only Active Stations refreshes
  qint32  m_position;
  qint64  m_decoderDiagSequence=0;
  qint64  m_decoderDiagActiveSequence=0;
  qint32  m_decoderDiagStartIhsym=0;
  qint32  m_decoderDiagStartHsymStop=0;
  qint32  m_decoderDiagStartNzhsym=0;
  qint32  m_decoderDiagStartNewdat=0;
  qint32  m_decoderDiagStartNagain=0;
  qint32  m_decoderDiagStartNdiskdat=0;
  qint32  m_decoderDiagProgressCount=0;
  double  m_decoderDiagStartTRperiod=0.0;
  QElapsedTimer m_decoderDiagElapsedTimer;
  QElapsedTimer m_decoderDiagProgressTimer;
  QString m_decoderDiagStartMode;
  QMap<QString, QDateTime> m_decoderDiagLastSampleUtc;

  bool    m_btxok;		//True if OK to transmit
  bool    m_diskData;
  bool    m_loopall;
  DecodeOwner m_decodeOwner=DecodeOwner::None;
  bool    m_modeLocked = false;
  bool    m_decoderDiagActive=false;
  bool    m_decoderDiagBusyRequestLogged=false;
  bool    m_decoderDiagOverrunLogged=false;
  bool    m_decoderDiagHardHangLogged=false;
  bool    m_decoderDiagAbnormalClear=false;
  bool    m_decoderCompletedSinceStart=false;
  bool    m_closing=false;
  QAction * m_nbmHideNonLotw {nullptr};   // NBMODES-IC8TEM: nascondi chi non usa LoTW
  // IC8TEM-Claude (4/12, da JTDX): nascondi messaggi liberi, di contest, di telemetria (FT8/FT4)
  QAction * m_nbmHideFreeText {nullptr};
  QAction * m_nbmHideContest {nullptr};
  QAction * m_nbmHideTelemetry {nullptr};
  QAction * m_nbmHideHashCall {nullptr};     // voce 252 (JTDX rc9)
  QAction * m_nbmHideUnknownDxcc {nullptr};
  QAction * m_nbmOnlyCqEnds {nullptr};
  // NBMODES: rapporto delle decodifiche nella testata «Attivita' di banda»
  QPointer<QLabel> m_nbmStatLabel;
  // IC8TEM-Claude (9/12, voce 2): correzione dell'ora del programma; dal 17/12 l'avviso e' un popup esterno
  // (widgets/NbmClockPopup.hpp, widgets/mainwindow_orologio.cpp) e non piu' una riga dentro Attivita' di banda
  QPointer<nbm::ClockPopup> m_nbmClockPopup;
  bool m_nbmClockStarted {false};   // primo controllo 4 s dopo l'avvio
  bool m_nbmClockPopupWarn {false};  // il popup mostra un avviso (non una correzione appena fatta)
  // IC8TEM-Claude (11/12, voce 350, IC8TEM: «un bottone per il rientro sulla frequenza di CQ»): dove si chiamava CQ
  nbm::cqret::Memo m_nbmCqMemo;
  QPointer<QToolButton> m_nbmCqReturnBtn;
  QPointer<QComboBox> m_nbmCqDirCombo;   // voce 529: CQ selettivo (objectName nbmCqDirCombo)
  QString m_nbmCqDirChosen;              // voce 529: il CQ messo dalla tendina (si toglie dove la tendina non c'e')
  nbm::cqret::FirstTx m_nbmCqFirstTx;   // prima TX su ogni dial: il CQ automatico dopo lo sked non conta
  QString m_nbmCqReturnKey;             // fumetto rifatto solo quando cambiano stato o memoria
  void nbmCqReturnSetup ();
  bool nbmCqOnlyFilters () const;   // voce 460: «Solo CQ/73» attivo, anche nella vista SWL (nbm::listen::cqOnlyFilters)
  bool nbmCqTxActive () const;   // «Tx CQ nnn» acceso e visibile (casella e frequenza), IZ8DSX 12/12
  nbm::cqret::Now nbmCqReturnNow () const;
  void nbmCqReturnUpdate ();
  void nbmCqReturnMemorize (QString const& message);
  void nbmCqReturnClicked ();
  nbm::NtpCheck * m_nbmNtp {nullptr};
  double m_nbmClockHidden {1e9};       // proposta ignorata con la ✕ (riappare se cambia di oltre 0,2 s)
  double m_nbmClockSuggest {0.};
  void nbmClockFixRefresh ();
  // target: dove porta la correzione a passi (NaN = questo passo e' gia' l'arrivo)
  void nbmClockFixApply (double seconds, QString const& why, bool showPopup = true, double target = std::nan (""));
  void nbmClockQueue (double seconds, double target, QString const& why, bool automatic);   // solo in coda al periodo, mai in TX
  void nbmClockDtLine (DecodedText const& d);   // voce 476: DT delle righe affidabili per l'orologio
  void nbmClockDtDone ();
  nbm::clockfix::DtPeriods m_nbmClockDt;
  QString m_nbmClockDtMode;
  bool m_nbmClockQueued {false};      // una correzione aspetta il momento buono
  bool m_nbmClockQueuedAuto {false};
  bool m_nbmClockTimerOn {false};
  double m_nbmClockQueuedValue {0.};
  double m_nbmClockQueuedTarget {0.};
  QString m_nbmClockQueuedWhy;
  qint64 m_nbmClockLastAutoMs {0};          // ora del PC dell'ultimo passo automatico (uno per periodo)
  bool m_nbmClockShortLogged {false};
  bool m_nbmClockUndoing {false};           // «Togli» in attesa dell'inizio del periodo
  bool m_nbmClockUndoTurnedOffAuto {false};
  QStringList nbmClockPeriodsNow () const;  // periodo appena finito e appena cominciato (hhmmss)
  double m_nbmClockTotal {0.};   // scarto vero dell'orologio (anche oltre i ±3 s che si correggono)
  QString nbmClockWindowsHowTo () const;   // come sistemare l'ora di Windows (IC8TEM: «Avvisa e corregge fino a 3 s»)
  void nbmClockMenu (QWidget * at, QPoint const& pos);   // tasto destro sullo scarto NTP della barra di stato
  void nbmClockStart ();   // popup e collegamenti con NTP, 4 s dopo la disposizione della finestra
  void nbmClockUndo ();    // «Togli»: correzione a 0 e correzione automatica spenta
  QString m_nbmClockSrcText;   // da dove viene la proposta in corso (per il testo del popup dopo la correzione)
  QPointer<QSpinBox> m_nbmWatchdogSpin;
  QPointer<nbm::GridWindow> m_nbmGridWin;
  void nbmGridWindow ();
  // IC8TEM-Claude (9/12, voce 66): Vista › Info nominativo (widgets/mainwindow_nbmcallinfo.cpp)
  QPointer<nbm::CallInfo> m_nbmCallInfo;
  void nbmCallInfoSetup ();
  void nbmCallInfoWindow ();
  void nbmCallInfoSync ();
  QString m_nbmStatKey;          // hhmmss del periodo che sto contando
  int m_nbmStatN {0};
  int m_nbmStatShown {0};
  // Caccia W&P+ (bozzetto approvato 30/11)
  void nbmObserveGrid (DecodedText const& line, QString const& mode);   // voce 840: un locatore dubbio non si ricorda
  bool nbmGridDoubtHolds (DecodedText const& line);   // voce 840: locatore fuori dal paese, niente risposta automatica
  void nbmHuntCollect (DecodedText const&);
  // Multi Answer (M1, M2, M4) e W2 (auto-sequenza che segue chi risponde), mainwindow_multianswer.cpp
  struct NbmMaEntry
  {
    QString call;
    QString line;      // riga decodificata (per rispondere come un doppio clic)
    int snr {-99};
    int hz {0};
    int km {-1};
    QString tag;       // novita' (nuovo DXCC, quadrato...) o vuoto
    int score {0};
    qint64 ms {0};
    int first {-1};    // 4/12: 1 = la stazione trasmette nel 1o periodo (pari), 0 = nel 2o, -1 = non noto
    // 4/12 (revisione): uno slot rimesso in coda dalla tacca conserva rapporti, locatore e R+rapporto
    QString sent, rcvd, grid;
    bool rFirst {false};
    bool tx1 {false};  // 6/12 (IC8TEM): messo in coda dal clic dell'operatore e non mi chiamava: si parte dal Tx1
    bool qso {false};  // 6/12: mi ha mandato R+rapporto o RRR (QSO a meta'): passa davanti nella coda
    int path {0};      // 10/12 (voce 200): tratta aperta 0-100 (nbm::ma::pathScore), solo spareggio; 0 = spento
    int trendAdj {0};  // IC8TEM-Claude (10/12, voce 182): bonus/malus dell'andamento dell'SNR (nbm::ma::SnrTrend)
    bool answered {false};  // 18/12 (voce 499): rimesso in coda dalla tacca dopo avermi gia' risposto
    bool clicked {false};   // voce 694: scelto dall'operatore: valgono le ripetizioni delle Impostazioni, non le prove della MA
    bool calledMe {false};  // voce 695: mi stava chiamando: se un clic gli toglie il posto torna in coda
  };
  // IC8TEM-Claude (9/12, voce 7): Hound automatico con la coda del Fox (mainwindow_houndauto.cpp)
  void nbmHoundAutoSetup ();
  void nbmHoundAutoObserve (DecodedText const&, bool diskData);
  void nbmHoundAutoFeed (QString const& message, int frequency, qint64 period);
  void nbmHoundAutoTick ();
  void nbmHoundAutoApply (HoundAuto::Action, qint64 period);
  void nbmHoundAutoShowQueue (qint64 period);
  void nbmHoundAutoDemo ();
  qint64 nbmHoundAutoPeriod () const;
  HoundAuto::Context nbmHoundAutoContext () const;
  HoundAuto::Tracker m_nbmHoundAuto;
  QAction * m_nbmHoundAutoAct {nullptr};
  QLabel * m_nbmHoundAutoLabel {nullptr};
  QTimer * m_nbmHoundAutoTimer {nullptr};
  qint64 m_nbmHoundAutoLastTick {-1};
  qint64 m_nbmHoundAutoDemoPeriod {-1};   // prova a vista: periodo finto al posto dell'orologio
  qint64 m_nbmHoundAutoQueuePeriod {0};    // voce 89: coda da mostrare dopo la raffica di righe
  bool m_nbmHoundAutoQueuePending {false};
  bool m_nbmHoundAutoBusy {false};        // true mentre e' il Hound automatico a cambiare modo
  struct {int txFreq {0}; int rxFreq {0}; bool hold {false}; bool saved {false};
          bool superFox {false};} m_nbmHoundAutoSaved;   // voce 117: SuperFox di prima, da rimettere al ritorno
  // IC8TEM-Claude (10/12, voce 117): SuperFox riconosciuto anche in FT8 normale (mainwindow_superfox.cpp)
  void nbmSuperFoxSetup ();
  bool nbmSuperFoxProbeWanted () const;
  void nbmSuperFoxProbeRead ();
  bool nbmSuperFoxLineClicked (QString const& line);
  void nbmSuperFoxSetMode (bool superFox);
  // IC8TEM-Claude (16/12, voce 402): una sola scelta Fox/Hound per menu, pulsante in alto e pulsante H
  // (mainwindow_dxped.cpp, widgets/NbmDxped.hpp)
  void nbmDxpedSetup ();
  void nbmDxpedPlaceButtons (QWidget * header, QWidget * compactBar, QWidget * compactAfter);
  void nbmDxpedSync ();
  void nbmDxpedFitStack ();   // vista compatta: piu' alto il riquadro TX col Fox (mainwindow_nbmlayout.cpp)
  void nbmDxpedRequest (nbm::dxped::Choice);
  void nbmDxpedApply (nbm::dxped::Choice);
  void nbmDxpedLeave (QString const& mode = {});   // voce 460: uscendo dall'FT8 Fox e Hound si spengono (senza set_mode)
  void nbmDxpedDemo ();
  nbm::dxped::Choice nbmDxpedCurrent () const;
  bool nbmDxpedOtherActivity () const;
  QMenu * m_nbmDxpedMenu {nullptr};
  QPointer<QToolButton> m_nbmDxpedHeaderBtn;
  QPointer<QToolButton> m_nbmDxpedBarBtn;
  // IC8TEM-Claude (28/12, voce 801, IU1TKT): i pulsanti H e SH, sempre in vista. Una coppia per posto, una sola visibile:
  // barra blu (normale), griglia dei comandi (JTDX), riga dei secondi (compatta, 1024, MSHV, e dove la barra blu non c'e')
  QWidget * nbmDxpedMakePair (QWidget * parent, char const * name);
  void nbmDxpedPairsSync ();      // stato, blocco e colori: tocca i pulsanti solo se cambia qualcosa
  void nbmDxpedPairsPlace ();     // quale coppia si vede
  void nbmDxpedRightClick ();     // tasto destro su H: SuperFox si' o no
  QList<QPointer<QWidget>> m_nbmDxpedPairs;
  QPointer<QWidget> m_nbmDxpedHeaderPair;
  bool m_nbmDxpedShort {false};   // pulsante Fox/Hound corto nella barra blu stretta
  int m_nbmDxpedShown {-1};       // ultima scelta mostrata: un cambio spegne Abilita TX
  bool m_nbmDxpedNoAsk {false};   // solo prova a vista (--test-mode): senza domande di conferma
  // voce 445 (16/12, IC8TEM: «C: MA spenta col Fox»): Multi Answer spenta dal Fox/SuperFox, torna con l'FT8 normale
  bool m_nbmMaOffByFox {false};
  QString m_nbmDxpedMaNote;       // avviso sulla Multi Answer dell'ultimo nbmDxpedSync, per la barra di stato
  bool nbmMaFoxBlocks () const;
  QAction * m_nbmSuperFoxAct {nullptr};
  QString m_nbmSuperFoxHinted;            // Fox gia' segnalato nella barra di stato
  void nbmMaSet (bool on);
  void nbmMaCollect (DecodedText const&, bool stale = false);   // stale (6/12): riga lenta di un periodo superato, solo coda
  void nbmMaServeInPeriod (QString const& linePeriod, QString const& call);   // 6/12: entro 3 s, coda vuota
  int nbmPathScoreNow (QString const& hisGrid) const;   // 10/12 (voce 200): tratta aperta adesso, 0-100
  // 10/12 (voce 201): DXCC confermati su LoTW nel log (maiuscolo), letti alla prima richiesta e tenuti finche'
  // il log non si ricarica; vuoto = il log non ha conferme (il filtro allora non vale)
  QSet<QString> const& nbmLotwConfirmedDxcc ();
  bool nbmDxccUnconfirmed (DecodeClassification const& facts);
  QSet<QString> m_nbmLotwConfirmed;
  bool m_nbmLotwConfirmedValid {false};
  bool nbmMaEnqueueClicked (DecodedText const&);   // clic manuale su un segnale -> in coda MA (come MSHV MAP)
  bool nbmMaReplyTo (NbmMaEntry const& e);           // 6/12: risposta seriale (Tx1 se cliccato e non mi chiamava)
  void nbmMaAnswerNow (int row, QString const& how);   // 6/12: «rispondi subito» (tacca o doppio clic nell'elenco)
  void nbmMaTxCheck (QString const& file);   // voce 843, prova senza schermo (ctest test_wsjtx_ma_tx)
  bool nbmMaComplete ();               // true se ha gia' deciso la prossima trasmissione
  // voci 693-695 (IU1DOF, 22/12): stazione scelta dall'operatore con la Multi Answer accesa
  void nbmMaClickServe (QString const& call, bool txWasOff);
  void nbmMaForgetChosen ();           // il bersaglio non c'e' piu' o l'ha scelto la MA
  bool nbmMaChosenWaits (bool withQso) const;   // in coda c'e' un'altra stazione cliccata (withQso: o un QSO a meta')
  void nbmMaTargetYields (QString const& forCall);   // il bersaglio che non mi ha mai risposto lascia il posto; se mi chiamava torna in coda
  bool nbmMaChosenActive () const;     // il bersaglio e' scelto dall'operatore: contano le ripetizioni delle Impostazioni
  bool nbmMaNextChosen ();             // ripetizioni finite: un'altra stazione cliccata aspetta? si passa a lei
  void nbmMaChosenLeft ();
  int nbmMaRepeatsShown () const;
  QPair<int, int> nbmMaTargetTries () const;           // chiamate gia' contate e limite, da mostrare
  void nbmMaQsoLogged (QString const& call, bool closedBefore = false, bool alone = false);   // voce 538: closedBefore dal contesto del QSO
  void nbmMaQsoClosed (QString const& call, QsoCompletion * context, bool automatic, bool count = true);   // voce 538: QSO chiuso in aria
  // IC8TEM-Claude (22/12, voce 553): log diviso della Multi Answer, file della sessione e avviso a fine sessione
  bool nbmMaSplitWrite (QString const& call, QString const& grid, QString const& band, QString const& mode, QByteArray const& adif);
  void nbmMaSplitSessionEnd (bool closing);
  static QString nbmMaSplitText (int qsos, QString const& nativeFile);   // voce 584
  void nbmMaSplitTellPrevious ();   // voce 584: file delle sessioni finite con una chiusura senza operatore
  QMessageBox * nbmMaSplitBox (QString const& text, QString const& dir);
  void nbmMaPartner73 (QString const& call, QsoCompletion * context);   // voce 677: il 73 del DX ferma l'RRR ripetuto
  void nbmMaPeriodDone (QDateTime const& start);   // voce 677: Q65, periodo senza nessuna riga
  void nbmMaQsoAdvance (QString const& call, bool count = true);  // voce 538: fuori il QSO finito, poi coda o CQ
  void nbmMaFinalAgain ();   // voce 843: RR73/73 ripetuto a un QSO gia' chiuso, il CQ deve ripartire lo stesso
  void nbmMaTxOffNote ();    // voce 843: Multi Answer accesa e TX ferma: la causa nel registro, una riga per stop
  bool m_nbmMaTxOffNoted {true};
  std::string m_nbmTxOffWhy;   // voce 843: chi ha fermato la TX l'ultima volta (solo per il registro)
  void nbmMaDropFromTx (QString const& call);   // tacca/coda: via subito i messaggi per quel nominativo
  void nbmMaRemoveQueued (int row, QString const& how);   // voce 445 (1.2): «togli dalla coda», una sola strada
  void nbmMaTxStarted (qint64 atMs = -1);
  void nbmMaRefresh ();
  bool m_nbmMaOn {false};
  // D9 fase tardiva FT8
  QAction * m_nbmLateAct {nullptr};
  nbm::listen::Hub * m_nbmListen {nullptr};        // voce 410
  QPointer<QObject> m_nbmNotices;                  // voce 581: nbm::notices::Board
  QPointer<QDialog> m_nbmNoticesWindow;
  QPointer<QObject> m_nbmQsoCount;                 // voce 818: nbm::qsocount::Counter
  QString m_nbmDepthMode;                           // voce 567: modo e profondita' dell'ultima decodifica, gia' ridotta
  int m_nbmDepthSent {0};                           //           da «Adatta il decoder»: il pulsante AP dice il vero
  QPointer<nbm::listen::Panel> m_nbmListenPanel;
  QAction * m_nbmRc9Act {nullptr};      // voce 439
  QAction * m_nbmB8Act {nullptr};
  QAction * m_nbmDualAct {nullptr};
  QAction * m_nbmZapAct {nullptr};
  QAction * m_nbmMsNbAct {nullptr};
  QAction * m_nbmFskNAct {nullptr};
  QAction * m_nbmNoClicksAct {nullptr};
  QAction * m_nbmCleanFskAct {nullptr};   // voce 907
  QVector<short> nbmMsAudio (nbm::PingPeriod const& p) const;   // voce 907: l'audio del periodo per i decoder di MSHV e N
  QAction * m_nbmOnlyNewAct {nullptr};
  QAction * m_nbmApfAct {nullptr};
  QAction * m_nbmApVhfAct {nullptr};   // voce 567: filtro a priori anche dai 50 MHz in su
  QVector<short> m_nbmLateBuf;
  QString m_nbmLateUtc;
  // IC8TEM-Claude (17/12, voce 484, revisione): banda audio (nfa, nfb in Hz) decodificata dal principale nei periodi
  // tardivi (utc): la protezione dei lotti conta solo le righe che il principale poteva vedere (Hound 200-1000 Hz,
  // cascata stretta)
  QList<QPair<QString, QPair<int, int>>> m_nbmLateBand;
  int m_nbmDecodeNfa {200};    // voce 483 seguito: banda dell'ultima decodifica del decoder principale
  int m_nbmDecodeNfb {4000};
  QList<QPair<QString, qint64>> m_nbmLateFreq;   // IC8TEM-Claude (6/12, revisione): frequenza dei periodi tardivi (utc, Hz), in ordine di arrivo
  bool m_nbmLatePending {false};
  nbm::RecentCq m_nbmRecentCq;   // voce 915
  bool nbmLateRecentCq (bool wanted, QDir const& dir);
  bool m_nbmLateLine {false};
  // IC8TEM-Claude (6/12, voce 9a): ping MSK144 decodificati (periodo hhmmss, secondi dall'inizio) per i WAV corti
  QList<QPair<QString, double>> m_nbmPingTimes;
  void nbmSavePingWavs (QString const& baseName, QString const& utc, Frequency frequency, QString const& dgrd);
  bool m_nbmLateHideLeft {false};
  qint64 m_nbmLateTxPeriod {-1};    // periodo in cui si e' gia' avvisato della TX non avviata (troppo tardi)
  qint64 m_nbmTxWindowPeriod {-1};  // voce 455: periodo in cui si e' gia' rifiutata la TX con la dial TX lontana dalla RX
  bool nbmTxWindowOk (qint64 period);   // voce 455 (IZ1DNQ): false = dial TX fuori da RX ±3 kHz, TX non avviata
  bool nbmTxTooLate (double fTR) const;
  double nbmTxLateLimitS () const;   // IC8TEM-Claude (6/12): FT8 4,5 s, FT4 1,8 s (decodificabile)
  // IC8TEM-Claude (4/12): banda/frequenza non accettata via CAT: avviso non bloccante e cambio subito
  Frequency m_nbmLastGoodDial {0};          // ultima frequenza accettata o letta dalla radio
  bool m_nbmFreqFailurePending {false};     // il prossimo rigFailure viene da una frequenza rifiutata
  Frequency m_nbmOfflineBand {0};            // voce 479: banda scelta col CAT in riconnessione, da mandare al ritorno
  void nbmApplyOfflineBand (char const * why, int attempt = 0);
  // IC8TEM-Claude (22/12, voce 572, IK0NHT): Monitor acceso anche se la radio non risponde all'avvio
  nbm::monitornorig::Flag m_nbmMonitorNoRig;
  bool m_nbmMonitorNoRigRetry {false};   // riprova fra 10 s gia' in coda (WAV o TX in corso)
  bool m_nbmNoRigTxShown {false};        // «radio non collegata» nel riquadro rosso, da togliere al collegamento
  void nbmMonitorWithoutRig (char const * why);
  bool nbmMonitorForRig () const {return m_nbmMonitorNoRig.forRig (m_monitoring);}   // il Monitor per i comandi alla radio
  bool nbmNoRigTxNote (bool front = true);   // «radio non collegata» nel riquadro rosso; falso se la radio c'e'
  bool wsprGuardBlocksTx (bool byOperator = false);   // voce 726: sotto-banda WSPR dei 30 m, una regola per tutti i modi
  bool nbmNoRigBlocksTx (bool byOperator = false);   // voce 591: radio che non ha ancora dato la sua frequenza, niente TX
  void nbmTciAudioNote (bool on);   // voce 521: «anche l'audio arriva dal TCI» nell'avviso del guasto
  void nbmRxAudioSeen (short const * samples, int count);   // voce 574: un blocco di ricezione e' arrivato
  void nbmSilenceCheck (qint64 now, bool flowing, QString const& source, char const * sourceKind, bool soundcard);
  // IC8TEM-Claude (22/12, voce 579): m_freqNominalPeriod e m_dialFreqRxWSPR erano vere quando sono state prese?
  nbm::spotgate::PeriodWatch m_nbmSpotWatch;
  bool m_nbmWsprDialKnown {false};
  void nbmSpotWatchTick ();                                    // una volta al secondo
  bool nbmRigDialTrue () const;                                // la radio e' davvero sulla frequenza a video
  bool nbmLineDialTrue (DecodeOperatingContext const&) const;   // voce 596: la frequenza di una riga decodificata e' vera?
  bool nbmSdrRadioKnown () const;                               // voce 833
  bool nbmWideDialTrue (bool wholePeriod = true) const;         // voce 596: righe dell'ascolto a banda larga
  bool nbmDialKnown () const;                                  // la dial presa adesso vale per questo periodo
  bool nbmSpotAllowed (DecodeOperatingContext const&) const;   // PSK Reporter
  bool nbmWsprSpotAllowed () const;                            // WSPRnet
  // IC8TEM-Claude (17/12, voce 485): collegamento TCI giu' (ExpertSDR fermo o chiuso), il TCI riprova da solo ogni 5 s
  nbm::TciLinkStatus m_nbmTciLink;
  QTimer m_nbmTciLinkTimer;                 // rinnova l'avviso nella barra ogni 5 s finche' il collegamento e' giu'
  void nbmTciLinkNote ();
  bool nbmTciLinkBlocksTx ();
  bool nbmListenOnlyBlocksTx ();            // voce 485: radio comandata da un altro NBMODES, niente TX
  QString nbmListenOnlyWhy () const;
  void nbmListenOnlyApplyLock ();           // voce 485: Abilita TX, Tune e CQ grigi col motivo
  bool m_nbmListenOnlyLocked {false};
  QList<QPair<bool, QString>> m_nbmListenOnlySaved;
  // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Riconnette da solo»): porta COM del CAT sparita (cavo USB staccato):
  // niente tentativi d'apertura finche' manca, controllo ogni 5 s, CAT riaperto appena torna (mainwindow_v499.cpp)
  nbm::catport::Watch m_nbmCatPort;
  QTimer m_nbmCatPortPoll;                  // ogni 5 s, solo mentre la porta manca
  QTimer m_nbmCatPortSettle;                // messaggio di Windows dei dispositivi cambiati: un controllo solo
  void nbmCatPortSetup ();
  bool nbmCatPortCheck (char const * why, bool failing = false);   // vero se la porta manca
  bool nbmCatPortPresent (QString const& port) const;
  // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Ferma MA e Caccia»): banda cambiata dalla manopola della radio con MA o
  // Caccia accese (regola in nbm::ma::BandKnobGuard)
  nbm::ma::BandKnobGuard m_nbmBandKnob;
  QTimer m_nbmBandKnobTimer;                // conferma della banda nuova dopo kConfirmMs
  qint64 m_nbmBandKnobAskedMs {0};          // ora dell'ultimo cambio di RX mandato davvero alla radio da NBMODES
  void nbmBandKnobObserve (bool nbmodesRequest);
  void nbmBandKnobConfirm ();
  void nbmBandKnobStop (QString const& from, QString const& to);
  // IC8TEM-Claude (22/12, voce 511): radio fuori da tutte le bande per 10 s con MA o Caccia accese (nbm::oob)
  nbm::oob::Guard m_nbmOutOfBand;
  quint64 m_nbmRxReadings {0};              // letture della frequenza RX arrivate dalla radio
  QTimer m_nbmOutOfBandTimer;               // una volta al secondo, solo mentre la radio e' fuori
  void nbmOutOfBandCheck ();
  void nbmMaHuntStop (QString const& huntWhy);
  // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Copia di sicurezza»): copia dell'ultimo .ini buono (nbm::inibackup)
  nbm::inibackup::Watch m_nbmIniWatch;
  void nbmIniBackupSetup ();
  void nbmIniBackupTick ();
  // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Mostro prima le importanti»): misura del lavoro della finestra nel pile-up
  nbm::pileup::Meter m_nbmPileup;
  void nbmPileupPeriodEnd (QString const& mode);
  void nbmPileupTestSetup ();               // solo --test-mode: NBM_PILEUP_WAV decodificato a ripetizione
  bool nbmOfflineBandBlocksTx ();                 // voce 479: finestra e radio su bande diverse -> niente TX   // voce 479: la banda scelta a radio ferma, appena risponde
  bool m_nbmRecoverDispatch {false};        // dopo un rifiuto: invia la frequenza scelta anche a Monitor spento
  bool m_nbmFailedTxPath {false};           // la frequenza rifiutata era quella di trasmissione (split)
  Frequency m_nbmFailedDial {0};
  QPointer<QMessageBox> m_nbmRigBandBox;
  // IC8TEM-Claude (16/12, voce 453, IK3BNO): clic su una pillola di banda, controllo a 5 s e a 20 s che la radio ci sia
  // andata. Il contatore cresce a ogni richiesta di frequenza e a ogni rifiuto della radio: il controllo vale solo se
  // dopo il clic non e' successo altro
  quint64 m_nbmBandPillSeq {0};
  void nbmBandPillCheck (quint64 seq, QString const& wantedBand, QString const& oldBand, Frequency wanted, bool sent,
                         int attempt);
  void nbmRigBandWarning (Frequency failed, bool rejectedBeforeSend, bool txPath = false);
  bool nbmRecoverWithFrequency (Frequency frequency);   // riga tardiva per me nascosta dai filtri: solo finestra a destra
  DecodeOutputPlan::RoutingDecision nbmLateRouting (DecodedText const&) const;
  bool nbmLateShowRight (DecodedText const&) const;
  // voce 701: in Fox il pannello di sinistra e' la coda dei Hound (setHighlightedHoundText), non le decodifiche
  bool nbmFoxQueueLeft () const {return m_mode == "FT8" && SpecOp::FOX == m_specOp;}
  bool nbmRightClosed () const;                         // voce 576: Frequenza RX non scrive (W&P armato, Best S+P in FT4)
  bool nbmMineOnlyLeft (DecodedText const&, bool rightNotUsed = false) const;   // voce 576: per me, e Frequenza RX non la scrive
  QPointer<nbm::MshvEngine> m_nbmLateMshv;
  QTimer * m_nbmLateIdle {nullptr};   // voce 834: decoder di MSHV della fase tardiva liberato dopo 5 minuti senza lavoro
  void nbmLateKeepMshv ();
  void nbmLateFreeMshv ();
  QStringList m_nbmLateMshvLines;
  QString m_nbmLateMshvUtc;
  qint64 m_nbmLateMshvStartMs {0};
  qint64 m_nbmLateSnapMs {0};
  qint64 m_nbmLateStartMs {0};
  QPointer<QProcess> m_nbmLateProc;
  QString m_nbmLateMode {"FT8"};
  nbm::late::LateHour m_nbmLateHour;   // voce 516: avvio del processo tardivo, una riga all'ora
  int m_nbmLateSkip {0};
  int m_nbmLatePeriods {0};
  int m_nbmLateAdded {0};
  int m_nbmLateRejected {0};
  nbm::late::PeriodLine m_nbmLatePeriodLine;   // voce 522: una riga del registro a periodo
  QHash<QString, qint64> m_nbmLateSeen;
  QHash<QString, qint64> m_nbmLateCalls;
  QSet<QString> m_nbmLateDoubts;   // voce 891: «ora messaggio» delle righe con «?» gia' scritte
  nbm::late::CallDb m_nbmLateDb;   // IC8TEM-Claude (12/12, voce 390 A1): hash a 64 bit, non QSet<QString> (-120 MB)
  bool m_nbmLateDbLoaded {false};
  // IC8TEM-Claude (17/12, voce 487): il database si carica in sottofondo (prima fermava la finestra ~3 s all'avvio)
  bool m_nbmLateDbLoading {false};
  QFuture<std::shared_ptr<nbm::late::CallDb>> m_nbmLateDbFuture;
  void nbmLateDbPrefetch ();
  // IC8TEM-Claude (18/12, voce 486, sessione generale): CALL3 viene dall'indice dei locatori (G7Locator::call3Known); se
  // la sua lettura non e' riuscita (o non c'e' G7) CALL3.TXT si legge come prima, in sottofondo, in questa riserva, che
  // si libera appena l'indice torna buono
  std::shared_ptr<nbm::late::CallDb> m_nbmLateCall3Db;
  QFuture<std::shared_ptr<nbm::late::CallDb>> m_nbmLateCall3Future;
  QElapsedTimer m_nbmLateCall3Retry;
  bool m_nbmLateCall3Loading {false};   // un QFuture vuoto risulta gia' iniziato e finito (Qt 5): serve un segno a parte
  void nbmLateCall3Fallback ();
  QFile m_allTxtFile;                 // IC8TEM-Claude (12/12, voce 390 C1): ALL.TXT aperto per la raffica del periodo
  QTimer * m_allTxtClose {nullptr};   // lo chiude 1 s dopo la prima riga
  nbm::MultiAnswerSettings m_nbmMa;
  QList<NbmMaEntry> m_nbmMaQueue;
  QHash<QString, qint64> m_nbmMaRecent;      // W2: chi ho chiamato e quando
  QHash<QString, QString> m_nbmMaToMe;       // W2: nel periodo, chi mi ha risposto (nominativo -> riga)
  QString m_nbmMaPeriod;
  bool m_nbmMaPeriodHasLines {false};  // voce 677: questa decodifica ha dato almeno una riga
  QString m_nbmMaTarget;
  NbmMaEntry m_nbmMaTargetEntry;       // voce 695: com'era in coda il bersaglio seriale
  QString m_nbmMaChosen;               // voce 694: nominativo base dell'ultimo bersaglio scelto dall'operatore (vuoto = no)
  bool m_nbmMaYield {false};           // voce 695: alla prossima decodifica chi non mi ha risposto lascia il posto
  int m_nbmMaTries {0};
  QString m_nbmMaTargetSince;          // 18/12 (voce 499): periodo in cui il bersaglio seriale e' stato preso
  bool m_nbmMaTargetAnswered {false};  // 18/12 (voce 499): il bersaglio seriale mi ha risposto (se no lo lascio dopo 3)
  QString m_nbmMaTriedPeriod;
  QString m_nbmMaTxTo;                       // IC8TEM-Claude (4/12, log IK0NHT): bersaglio dell'ultima TX partita, prova non ancora contata
  qint64 m_nbmMaTxFirstMs {0};               // prima TX verso m_nbmMaTxTo non ancora contata
  qint64 m_nbmMaTxLastMs {0};                // ultima TX verso m_nbmMaTxTo
  QHash<QString, qint64> m_nbmMaLeft;        // IC8TEM-Claude (4/12, log IK0NHT): chi MA ha lasciato e quando (non si riadotta per 10 min)
  int m_nbmMaQsos {0};
  bool m_nbmMaHeardTarget {false};
  qint64 m_nbmMaHoldUntil {0};
  qint64 m_nbmMaWait73Ms {0};   // voce 587: uno slot, da quando si aspetta la partenza del mio 73
  QAction * m_nbmMaAct {nullptr};
  // IC8TEM-Claude (19/12, voce 524, IC8TEM: «multi answer potrebbe anche non vedersi, metti tickbox e menu per farlo
  // sparire e riapparire»): la scheda Multi Answer si nasconde (Vista › Scheda Multi Answer e la casella «Mostra» nella
  // sua testata) senza spegnere la MA; accesa e nascosta, la pillola «MA accesa» nella barra. widgets/mainwindow_v524.cpp
  bool m_nbmMaCardShown {true};
  QPointer<QAction> m_nbmMaCardAct;
  QList<QPointer<QCheckBox>> m_nbmMaCardTicks;
  QPointer<QToolButton> m_nbmMaCardHeaderBtn;
  QPointer<QToolButton> m_nbmMaCardBarBtn;
  void nbmMaCardSetup ();
  void nbmMaCardSet (bool shown, char const * from);
  QCheckBox * nbmMaCardTick (QWidget * parent, bool lists);
  void nbmMaCardPlaceBadges (QWidget * header, QWidget * compactBar, QWidget * compactAfter);
  void nbmMaCardSync ();
  // IC8TEM-Claude (4/12, JTDX-2): bande programmate per FT8
  nbm::BandSchedule m_nbmBandSched;
  QAction * m_nbmBandSchedAct {nullptr};
  int m_nbmBandSchedDoneHour {-1};     // ora UTC già sistemata (cambio fatto o non dovuto)
  int m_nbmBandSchedWarnHour {-1};     // ora UTC per cui ho già scritto «rinviato» nel log
  qint64 m_nbmBandSchedBusyMs {0};     // ultima volta (ms UTC) che ho visto TX abilitato o in corso
  QString m_nbmBandSchedLastQso;        // stato QSO + nominativo DX visti al minuto precedente
  // IC8TEM-Claude (10/12, voce 202, idea di sq5wbw/BANDHOPPER): ascolto a rotazione delle bande, SOLO RX
  // (mainwindow_rxhop.cpp). Acceso = TX bloccata. Non si salva: a ogni avvio parte spento.
  void nbmRxHopSetup ();
  void nbmRxHopSet (bool on);
  void nbmRxHopApplyLock ();
  void nbmRxHopComplete ();
  nbm::rxhop::Settings m_nbmRxHop;
  bool m_nbmRxHopOn {false};
  int m_nbmRxHopPeriods {0};           // periodi ascoltati sulla banda attuale
  int m_nbmRxHopPart {-1};             // parte del giorno vista l'ultima volta (solar::DayPart), -1 = nessuna
  QStringList m_nbmRxHopSkipped;       // bande rifiutate dalla radio o senza frequenza in questa sessione
  QAction * m_nbmRxHopAct {nullptr};
  QList<QPair<bool, QString>> m_nbmRxHopSaved;   // Abilita TX, Tune, CQ: abilitato e suggerimento prima del blocco
  QLabel * m_nbmRxHopLabel {nullptr};  // scritta «TX bloccata» nella barra di stato, creata al primo uso
  QPointer<QListWidget> m_nbmMaList;
  // slot simultanei (come il Fox): uno stato di QSO per slot, un'onda sola con tutti i messaggi
  struct NbmMaSlot
  {
    QString call;
    QString grid;
    QString sent;      // rapporto mandato
    QString rcvd;      // rapporto ricevuto (R-xx)
    int state {0};     // 0 mando il rapporto, 1 mando RR73, 2 RR73 mandato: aspetto un periodo
    int tries {0};
    bool logged {false};
    QString rr73At;    // 4/12: periodo in cui e' stato messo l'RR73 (le passate successive lo rimettono nell'onda)
    bool rFirst {false};   // 4/12: mi ha chiamato col rapporto (senza locatore): rispondo R+rapporto
    bool tx1 {false};      // 6/12 (IC8TEM): cliccato dall'operatore, mando il Tx1 (nominativo e locatore) finche' risponde
    QString since;         // 18/12 (voce 499): periodo in cui l'ho preso dalla coda
    bool answered {false}; // 18/12 (voce 499): mi ha risposto almeno una volta (se no lo lascio dopo 3 prove)
    bool clicked {false};  // voce 694: scelto dall'operatore
    bool bye {false};      // voce 831: ha gia' chiuso lui (RR73 o 73): l'ultimo messaggio e' il 73, non l'RR73
    NbmMaEntry entry;      // voce 695: com'era in coda, per rimettercelo se un clic gli toglie lo slot
  };
  QList<NbmMaSlot> m_nbmMaSlots;
  int nbmMaSlotsAllowed () const;          // voce 884: segnali permessi adesso
  bool nbmMaDraining (int allowed) const;  // voce 884: slot portati a uno, partono ancora gli RR73
  quint64 m_nbmMaMultiDial {0};            // voce 884: frequenza della radio all'ultimo passo a piu' slot
  int nbmMaSlotLimit (NbmMaSlot const& sl) const;   // voce 694: chiamate al massimo, da mostrare
  bool m_nbmMaCqAfterQso {false};   // 4/12 collaudo passo 4: QSO seriale chiuso dalla MA, a coda vuota si torna in CQ con la TX
  quint64 m_nbmMaCqDial {0};         // frequenza della radio a quel QSO: cambiata la banda, niente CQ automatico
  // IC8TEM-Claude (22/12, voce 553): registrazione chiesta da uno slot della MA (non dal pulsante dell'operatore); file
  // ADIF della sessione MA col log diviso (vuoto finche' non c'e' un QSO) e quanti QSO ci sono andati
  bool m_nbmMaSlotLogging {false};
  QString m_nbmMaSplitFile;
  nbm::ma::LogTally m_nbmMaSplitTally;
  QPointer<QMessageBox> m_nbmMaSplitEnd;   // voce 668: la finestra di fine sessione aperta
  QString m_nbmMaTxLines;       // voce 595: QSO divisi della Multi Answer come righe di wsjtx.log
  QString m_nbmMaTxAttached;    // voce 595: quelle gia' in fondo a txLog
  int m_nbmMaTxErased {0};      // voce 595: quante volte «Cancella il log TX» (una lettura partita prima non vale piu')

  QHash<QString, QString> m_nbmMaSlotRx;               // nel periodo: nominativo dello slot -> terza parola
  // IC8TEM-Claude (4/12, log 12:25 G3TKT): ultimo QSO registrato (da qualunque percorso) e quando:
  // uno slot nuovo che parte dall'RR73 non lo registra di nuovo
  QHash<QString, qint64> m_nbmLogGuard;               // IC8TEM-Claude (9/12, V11): nominativo+banda+modo -> ora del log
  bool nbmMaRecentlyLogged (QString const& call) const;
  QList<QPair<QString, int>> m_nbmMaTxMsgs;            // messaggi del prossimo periodo e frequenza audio
  QList<QPair<QString, int>> m_nbmMaWaveMsgs;          // 4/12: messaggi dell'onda MA in aria (si rigenera solo se cambiano)
  QList<QPair<QString, int>> m_nbmMaWaveOnAir;         // 4/12: i messaggi dell'onda MA codificati davvero (eco TX)
  QString m_nbmMaMultiPeriod;
  bool m_nbmMaPrevDriving {false};                     // 4/12: la MA trasmetteva nel periodo prima (passate successive)
  QSet<QString> m_nbmMaIgnored;                        // 4/12: tolti dall'operatore, non tornano in coda (fino a MA spenta)
  int nbmMaSlotsEffective () const;
  // IC8TEM-Claude (22/12, voci 665-667): accesa E in un modo dove lavora (FT8, FT4, Q65 Pile-up). La scelta resta salvata
  // cambiando modo: TX automatica, tempi del Q65 e log diviso guardano questa, non m_nbmMaOn
  bool nbmMaServing () const {return m_nbmMaOn && nbm::ma::modeServed (m_mode, SpecOp::Q65_PILEUP == m_specOp);}
  bool nbmMaMultiStep ();
  bool nbmMaMultiWave (char * msgsent, int * itone);
  bool nbmMaEchoTx ();   // 4/12: una riga TX per slot nella finestra RX/TX e in ALL.TXT
  void nbmMaLogSlot (NbmMaSlot const&);
  // IC8TEM-Claude (8/12, voce 0): cambio della TX gia' in aria quando la fase tardiva trova la risposta del DX
  // (widgets/mainwindow_txswitch.cpp, decisioni in widgets/NbmTxSwitch.hpp)
  bool m_nbmTxSwitchInAir {false};        // il prossimo m_restart viene da un cambio in aria della fase tardiva
  nbm::txswitch::PendingLog m_nbmTxSwitchPending;   // RR73/73 cambiato in aria: si registra a fine periodo di TX
  bool m_nbmTxSwitchSignoffCut {false};   // voce 555: RR73/73 messo in aria troppo tardi: il primo che conta e' quello intero dopo
  qint64 m_nbmTxClickPeriod {-1};         // voce 555: periodo (FT8) in cui l'operatore ha cliccato: la TX parte anche oltre 4,5 s
  bool m_nbmTxStartedCut {false};         // voce 747: TX FT4 partita oltre 1,8 s con la casella: un RR73/73 non chiude il QSO
  bool m_nbmTxStartedLate {false};        // voce 555: questa TX e' partita dal clic oltre il limite: non conta come trasmessa
  void nbmTxNoteClick (char const * what);
  // IC8TEM-Claude (22/12, voce 521): TX rimandata da un doppio clic tardivo, «TX in N s» su Abilita TX (mainwindow_txswitch.cpp)
  nbm::txdefer::Pending m_nbmTxDefer;
  nbm::txdefer::Context nbmTxDeferContext () const;
  void nbmTxDeferClicked (QString const& line, Qt::KeyboardModifiers modifiers);   // dopo un doppio clic accettato
  bool nbmTxDeferRepeated (QString const& line, Qt::KeyboardModifiers modifiers);  // stesso doppio clic: da ignorare
  void nbmTxDeferLate (qint64 period);         // guiUpdate: in questo periodo la TX non parte piu'
  void nbmTxDeferTick ();                      // una volta al secondo
  void nbmTxDeferEnd (char const * why);
  QsoLogData m_nbmTxSwitchData;           // voce 555: dati del QSO in attesa, presi quando il suo RR73/73 entra in aria
  std::shared_ptr<QsoCompletion> m_nbmTxSwitchContext;
  void nbmTxSwitchHoldLog (bool noDialog);   // mette in attesa la registrazione del QSO in corso
  void nbmTxSwitchCancelHeld ();             // il messaggio che lo chiudeva e' stato sostituito in aria
  void nbmTxSwitchAutoCq (bool onAir);       // ritorno AUTOMATICO al CQ: in aria solo finche' si decodifica (onAir false: mai)
  // atConfirmation: dati presi quando lui ha confermato (voce 649): l'ora di fine e' quella
  struct NbmHeldQso {QsoLogData data; std::shared_ptr<QsoCompletion> context; bool atConfirmation {false};};
  nbm::txswitch::OwedLogs<NbmHeldQso> m_nbmTxSwitchOwed;   // QSO col messaggio finale interrotto (regola in NbmTxSwitch.hpp)
  QHash<QString, qint64> m_nbmTxSwitchHeard;    // chi mi ha confermato il QSO (RR73, RRR, 73) e quando
  nbm::txswitch::ConfirmedQso<NbmHeldQso> m_nbmTxSwitchConfirmedQso;   // voce 621: il QSO del campo DX call, coi dati di quando lui ha confermato
  QString nbmTxSwitchPlace () const {return m_mode + '|' + nominalRxBand ();}   // voce 621: dove si fa un QSO, «FT8|20m»
  bool nbmTxSwitchKeepConfirmed (QString const& base, bool signoff, QString const& linePlace);
  bool nbmTxSwitchLogAsked (std::shared_ptr<QsoCompletion> const& context) const;
  void nbmTxSwitchLeftBehind (bool closing = false);   // voce 649: il QSO confermato non aspetta piu' il mio 73? Nel log adesso
  void nbmTxSwitchLogAlone (NbmHeldQso const& qso, nbm::txswitch::LeftBehind why);
  void nbmTxSwitchMyFinal ();                   // voce 649: parte il mio messaggio finale, il QSO confermato non aspetta piu'
  bool nbmTxSwitchAnotherQso (QsoCompletion const& held, QString const& place) const;
  QSet<QString> m_nbmLoggedAlone;               // voce 649: chiavi (NbmLogGuard) dei QSO registrati cosi'
  bool nbmTxSwitchLogElsewhere ();              // voce 621: parte il mio 73, ma la banda e' cambiata dopo la conferma
  NbmHeldQso nbmTxSwitchCaptureDx ();           // voce 621: dati e contesto del QSO in corso, senza cambiarlo
  QHash<QString, NbmHeldQso> m_nbmTxSwitchMaData;   // dati degli slot MA con l'RR73 in attesa di finire
  bool nbmTxSwitchConfirmed (QString const& call) const;
  void nbmTxSwitchHeard (DecodedText const& decode, QString const& linePlace = {});   // ogni riga decodificata: e' la conferma di un mio QSO?
  void nbmTxSwitchOweQso (QString const& call, bool rr73, NbmHeldQso const& qso);
  void nbmNoteLastPlan (DecodedMessageReaction::QsoReactionPlan const& plan);
  void nbmTxSwitchOweConfirmed ();           // voce 587: confermato da lui, ma il mio 73 non e' ancora partito
  void nbmTxSwitchOwe (bool rr73);           // messaggio finale partito tardi o tagliato: il QSO resta in sospeso
  bool nbmTxSwitchOwed () const;             // la stazione del campo DX call ha un QSO in sospeso?
  void nbmTxSwitchSettle ();                 // il messaggio finale parte intero: niente piu' in sospeso per lei
  void nbmLogHeldQsosNow ();        // voce 585: QSO in sospeso, in coda o nella finestra Log QSO nel log adesso, senza finestre
  void nbmTxOffNow ();              // voce 626: PTT, audio e Tune giu' adesso, senza aspettare i timer
  void nbmWindowsSessionEnds ();    // voce 585: Windows si spegne, prima che Qt chiuda le finestre
  static bool nbmAcceptExitPrompt (); // voce 584: risponde «Si'» alla domanda di uscita rimasta a video
  bool m_nbmSwitchByProgram {false}; // voce 584: cambio di configurazione chiesto via UDP, nessuna domanda
  bool m_nbmLogAtClose {false};     // voce 585: li sta registrando la chiusura (nessuna finestra)
  void nbmTxSwitchFlushOwed (QString const& keepCall, qint64 minAgeMs = 0);   // registra i QSO in sospeso gia' confermati
  void nbmTxSwitchLogHeld (NbmHeldQso const& qso, bool automatic, bool noDialog);
  void nbmTxSwitchMaCapture (NbmMaSlot const& slot);
  void nbmTxSwitchMaOwe (NbmMaSlot const& slot, bool sent);   // slot col mio RR73 interrotto (sent) o mai partito
  void nbmTxSwitchMaDrop ();                 // TX ferma: gli RR73 della MA ancora da mandare non partono piu'
  QHash<QString, nbm::txswitch::SentReport> m_nbmTxSwitchSentRpt;   // ultimo rapporto andato in aria, per nominativo base
  void nbmTxSwitchNoteReport (QString const& call);   // m_rptSent e' appena andato in aria per call
  qint64 m_nbmTxSwitchPeriodMs {0};       // inizio del periodo della TX con registrazioni in attesa
  QList<NbmMaSlot> m_nbmTxSwitchMaNext;   // slot MA all'RR73 deciso troppo tardi per questa TX: si registrano quando parte intero
  void nbmTxSwitchMaFreshTx ();           // parte una TX nuova: registra gli slot il cui RR73 va in aria dall'inizio
  void nbmTxSwitchMaNotSent ();           // nuovo passo della MA prima di quella TX: l'RR73 e' ancora da mandare
  bool nbmTxSwitchRr73InWave (QString const& call) const;
  static qint64 nbmPeriodStartMs (qint64 nowMs, double trPeriod);
  bool m_nbmMaOperatorStep {false};       // voce 555: passo della MA chiesto da un clic (cambia in aria a qualunque secondo)
  double m_nbmTxWaveHz {0.0};             // voce 555: frequenza audio dell'ultima onda FT8/FT4 (cambio in corsa con lo split)
  QList<NbmMaSlot> m_nbmTxSwitchMaLogs;   // slot MA passati all'RR73 in aria: si registrano a fine periodo di TX
  int nbmTxTones (QString const& text, int * tones) const;   // toni FT8/FT4 di un messaggio (0 = non codificabile)
  double nbmTxSwitchNowS () const;        // istante (s nel periodo) in cui un'onda rifatta adesso esce davvero
  void nbmTxSwitchLate (QString const& before);   // QSO singolo / MA seriale: dopo auto_sequence di una riga tardiva
  void nbmTxSwitchMaSlot (QString const& call);   // MA a slot: lo slot di call passa all'RR73 nell'onda in aria
  // voce 555: cambio in corsa scelto dall'operatore, in aria subito a qualunque secondo
  nbm::txswitch::Kind nbmTxSwitchInAir (QString const& previous, int const * oldTones, int const * newTones);
  void nbmTxSwitchNewStation (QString const& previousCall, DecodedText const& clicked);
  void nbmTxSwitchMaClicked (QString const& call);
  void nbmTxSwitchTxEnded (bool halted);  // fine del periodo di TX: registra (o annulla dopo Halt) i QSO in attesa
  QPointer<QLabel> m_nbmMaStatus;
  void nbmHuntComplete ();
  void nbmHuntSet (bool on, QString const& why = {});
  void nbmHuntUpdate ();
  void nbmHuntQueueAdd (QString const& call);
  void nbmHuntQsoLogged (QString const& logged);
  // IC8TEM-Claude (9/12, voce 90): aggancio di un nominativo col tasto destro su Abilita TX (mainwindow_nbmcallarm.cpp)
  void nbmCallArmSetup ();
  void nbmCallArmToggle ();
  void nbmCallArmCollect (DecodedText const&);
  void nbmCallArmComplete ();
  void nbmCallArmQsoLogged (QString const& call);
  void nbmCallArmHalt ();
  void nbmCallArmDecorate ();
  nbm::CallArm m_nbmCallArm;
  bool m_nbmCallArmAuto {false};   // IC8TEM-Claude (11/12, IK0NHT): aggancio armato dalla voce 250 («poi attendi il DX»)
  std::vector<DecodedText> m_nbmCallArmLines;
  // IC8TEM-Claude (24/12, voce 745): «Attendi e chiama» resta armato dopo uno stop per QRM (NbmWaitCallKeep.hpp)
  nbm::waitcall::Where nbmWaitCallWhere () const;
  void nbmWaitCallBusyStop ();
  void nbmWaitCallCheck ();
  bool m_nbmWaitCallKeep {false};   // solo mentre si ferma la TX per QRM
  int m_nbmWaitCallTx {0};          // TX fatte da quando il pulsante e' acceso
  // IC8TEM-Claude (31/12, voce 859): W&P che resta armato
  nbm::wp::StayArmed m_nbmWpStay;
  bool m_nbmWpAutoStop {false};     // lo stop in corso viene dall'auto-sequenza, non dall'operatore
  QAction * nbmWpStayAction ();
  QString nbmWpStayPlace () const;
  void nbmWpStayArm ();
  void nbmWpStayEnd (char const * why);
  void nbmWpStayTick ();
  bool nbmWpStaySkips (QString const& message) const;   // riga di CQ a cui vale «gia' lavorati saltati»
  std::optional<nbm::waitcall::Where> m_nbmWaitCallKept;
  QLabel m_nbmCallArmLabel;
  QPointer<QFrame> m_nbmCallArmFrame;   // cornice arancione sopra Abilita TX
  nbm::CallArmTexts m_nbmCallArmTexts;   // voce 89: scritta e fumetto dell aggancio, rifatti solo se cambia lo stato
  nbm::HuntSettings m_nbmHunt;
  bool m_nbmHuntOn {false};
  QPushButton * m_nbmHuntBtn {nullptr};
  QLabel * m_nbmHuntStatus {nullptr};
  QPointer<nbm::HuntDialog> m_nbmHuntDlg;
  std::vector<DecodedText> m_nbmHuntCands;
  std::vector<std::pair<qint64, DecodedText>> m_nbmHuntCallers;   // chi mi chiama, ultimi 4 periodi
  QString m_nbmHuntLastLogged;
  qint64 m_nbmHuntLastLoggedMs {0};
  QString m_nbmHuntPeriod;
  QString m_nbmHuntTarget;
  QString m_nbmHuntReason;
  int m_nbmHuntTries {0};
  QHash<QString, qint64> m_nbmHuntDropped;   // IC8TEM-Claude (4/12): bersagli lasciati dalla Caccia e quando (10 min)
  bool m_nbmMaHalt {false};                  // IC8TEM-Claude (4/12): Halt/Stop/Abilita TX tolta dall'operatore, watchdog, errore: la MA non riaccende
  bool m_nbmHuntTxBlocked {false};           // IC8TEM-Claude (4/12, revisione): stop di sicurezza/operatore dall'ultima Abilita TX: la Caccia non riaccende
  bool m_nbmDecodeFinalPass {true};          // IC8TEM-Claude (4/12, revisione): la decodifica appena finita e' l'ultima del periodo
  int m_nbmHuntCq {0};
  int m_nbmHuntQsos {0};
  int m_nbmHuntListen {0};
  bool m_nbmHuntLastCq {false};
  qint64 m_nbmHuntHoldUntil {0};
  // IC8TEM-Claude (10/12, voci 181-185): idee dal firmware sBITX di VU3EXH, codice riscritto (mainwindow_sbitx.cpp)
  QString m_nbmSnrTrendKey;                  // 11/12, voce 182: banda|modo|periodo dei campioni
  nbm::ma::SnrTrend m_nbmSnrTrend;           // voce 182: andamento dell'SNR per la coda di MA e Caccia
  qint64 nbmTrendPeriodNow () const;
  void nbmSnrTrendNote (DecodedText const&);
  int nbmMaTrendAdj (QString const& call) const;
  void nbmMaTrendRefresh ();
  QPointer<nbm::MissedCqWindow> m_nbmMissedCq;   // voce 183: «CQ persi», creata al primo uso
  void nbmMissedCqOpen ();
  void nbmMissedCqNote (DecodedText const&);
  void nbmMissedCqLogged (QString const& call, QString const& band);
  void nbmSbitxSetup ();
  // IC8TEM-Claude (11/12, voci 220-234, IC8TEM: «ti indico da 220 a 225, poi da 229 a 234»): impostazioni prese da MSHV
  // (widgets/mainwindow_mshvset.cpp, decisioni in NbmMshvSettings.hpp)
  void nbmMshvSetSetup ();
  void nbmMshvApplyStatics ();                       // 220, 221, 231: valori comuni dei motori di MSHV
  int nbmJt65CapBits () const;                       // 233
  bool nbmSkip73AfterRr73 () const;                  // 225
  void nbmMsNoDecodeNote (int hms, bool tx);         // 222: periodo con una riga o in TX
  void nbmMsNoDecodeJudge (QString const& utc);
  void nbmMsPeriodDone (QString const& utc);
  void nbmMsRxTxToDisplay ();                        // 234
  void nbmLogDailyCopy ();                           // 223
  void nbmSettingsExport ();
  // voci 796-798 (mainwindow_v796.cpp)
  void nbmClubLogToken ();
  void nbmLotwInstall (QMenu * menu);
  void nbmLotwSubmit (QString const& adif, QString const& call);
  // voce 940: QSO corretti nella finestra Log (com'erano, come sono), code di invio e domanda per rimandarli
  void nbmQsosCorrected (QList<QPair<QString, QString>> const& pairs, bool group);
  void nbmResend (int target, QStringList const& records);
  // voce 941: QSO non inviati (mainwindow_v940.cpp)
  int nbmNotSentCount () const;
  void nbmNotSentWindow ();
  void nbmNotSentRefresh ();
  QPointer<nbm::NotSentWindow> m_nbmNotSent;
  QPointer<QMessageBox> m_nbmFixBox;
  QMap<int, QStringList> m_nbmFixAsk;
  void nbmLotwSetup ();
  void nbmFullCopyInstall ();
  // voce 869: ultimi 10 minuti di audio (mainwindow_v869.cpp)
  QList<QAction *> nbmLast10Actions ();
  QDir nbmLast10Dir () const;
  QString nbmLast10Key () const;
  void nbmLast10Save (int samples, Frequency frequency);
  void nbmLast10Decode ();
  void nbmLast10Tick ();
  nbm::Last10 m_nbmLast10;
  bool m_nbmLast10On {false};
  bool m_nbmLast10Active {false};
  bool m_nbmLast10Resume {false};
  int m_nbmLast10Idle {0};
  QString m_nbmLast10Path;
  void nbmFullCopyCreate ();
  void nbmFullCopyRestore ();
  void nbmSettingsImport ();
  void nbmPowerWarnFeed (Transceiver::TransceiverState const& s);   // 224
  void nbmDupeWarn (QString const& dxBefore);      // 229
  QStringList m_nbmMsTxUtcs, m_nbmMsLineUtcs;        // 222
  QString m_nbmMsPrevUtc;
  QTimer * m_nbmLogCopyTimer {nullptr};              // 223
  nbm::mshvset::PowerWarn m_nbmPowerWarn;            // 224
  unsigned m_nbmTxPeakMw {0}, m_nbmLastTxPeakMw {0};
  QString m_nbmPowerRefBand;
  nbm::txgap::History m_nbmTxGap;            // voce 181: frequenze delle decodifiche degli ultimi 4 periodi
  QString m_nbmTxGapBand;
  QPushButton * m_nbmTxGapBtn {nullptr};
  QAction * m_nbmTxGapAct {nullptr};
  void nbmTxGapNote (DecodedText const&);
  void nbmTxGapUpdateButton ();
  void nbmTxGapApply ();
  QAction * m_nbmCarrierMaskAct {nullptr};   // voce 185
  QTimer * m_nbmCarrierMaskTimer {nullptr};
  QString m_nbmCarrierMaskSaved;
  void nbmCarrierMaskSet (bool on);
  void nbmCarrierMaskSave (bool log);
  nbm::SwrGuard m_nbmSwrGuard;               // voce 184: SWR sopra soglia per N secondi -> TX fermata
  QTimer * m_nbmSwrTimer {nullptr};
  void nbmSwrGuardArm (int holdMs);
  QMap<QString, int> m_nbmStatBy;
  nbm::JtdxCompanion * m_nbmJtdx {nullptr};
  QAction * m_nbmJtdxAct {nullptr};
  void nbmJtdxParallel (bool on, bool interactive);
  void nbmAddGeneralFilterActions (QMenu * menu, bool withOnlyNew = true);   // 9/12: opzioni generali dei filtri
  // IC8TEM-Claude (16/12, voce 410): blocco di ascolto uguale in tutte le viste (mainwindow_nbmlisten.cpp)
  void nbmListenSetup ();
  void nbmListenRefresh ();
  QString nbmListenMode () const;
  QWidget * nbmListenNewBlock (QWidget * parent, bool captions);
  void nbmListenFillSlots ();   // mainwindow_nbmlayout.cpp: i blocchi della scheda e della riga sopra Abilita TX
  void nbmListenPlace ();
  void nbmListenPlaceG19 (bool inCommands);
  void nbmListenOpenPanel ();
  // IC8TEM-Claude (8/12, osservazione O9): MSHV in parallelo, gemella di JTDX in parallelo
  nbm::MshvCompanion * m_nbmMshvCmp {nullptr};
  QAction * m_nbmMshvAct {nullptr};
  void nbmMshvParallel (bool on, bool interactive);
  void nbmMshvSyncContent ();                      // O9: waterfall o display MS nella disposizione MSHV, secondo il modo
  // voce 406: lo spettro nella finestra MSHV (altezze in pixel) e la sua riga secondo le quote (NbmPercentGrid.hpp)
  struct NbmMshvSpectrum {int now {0}; int min {0}; int max {0}; int share {0};};
  NbmMshvSpectrum nbmMshvSpectrum () const;
  void nbmMshvSetSpectrum (NbmMshvSpectrum const&, int total, int bodyNeed);
  void nbmMshvFreeSpectrum ();   // niente quota: la fascia dello spettro com'era
  int m_nbmMshvSpectrumLogged {0};
  void nbmMshvTighten (QWidget * root, bool on);   // O9: margini e spaziature a zero nella disposizione MSHV
  void nbmMshvMsSide (bool on);                    // voce 95: comandi a destra di Tx1-Tx6 (vista MSHV, modi MS)
  double m_nbmStatDtSum {0.};
  double m_nbmDtCenter {0.};   // IC8TEM-Claude (7/12): DT medio FT8 per pesare i candidati (DT center di JTDX)
  QAction * m_nbmAgcc {nullptr};   // IC8TEM-Claude (7/12): compensazione AGC FT8 di JTDX
  double m_nbmStatDelaySum {0.};
  int m_nbmStatDelayN {0};
  void nbmDecodeStatsLine (DecodedText const&, bool dialTrue);
  void nbmDecodeStatsDone ();
  void nbmFitBandPill (QPushButton *);
  QAction * m_nbmCall3Auto {nullptr};     // NBMODES-IC8TEM: CALL3.TXT e LoTW ogni giorno
  QTimer * m_nbmDaily {nullptr};
  nbm::Call3Updater * m_nbmCall3 {nullptr};
  nbm::G7Locator * m_nbmG7 {nullptr};
  bool m_nbmCall3Interactive {false};
  QElapsedTimer m_nbmCall3NoMemory;   // IC8TEM-Claude (22/12, voce 551): fusione di CALL3.TXT non riuscita per la memoria
  bool nbmIsLotwUser (QString const& call) const;
  void nbmEditIgnoreList ();
  void nbmUpdateCall3 (bool interactive);
  void nbmDailyUpdates ();
  void nbmDailyFiles ();   // voce 566: CALL3.TXT ed elenco LoTW
  bool m_nbmCall3Whole {false};   // voce 566: la prossima fusione di CALL3.TXT si fa anche a fonti uguali
  QAction * m_nbmAdaptLoad {nullptr};      // NBMODES-IC8TEM: adatta il decoder alla potenza del PC
  nbm::DecodeLoadGovernor m_nbmLoad;
  nbm::FloorLateWatch m_nbmFloorLate;        // voce 931: decoder al minimo e ancora in ritardo
  // IC8TEM-Claude (18/12, voce 490, IC8TEM: «Ridurre solo se non ce la fa»): decodifica fino a 3000 Hz invece di 4000
  // sui PC dove il decoder non finisce in tempo (widgets/NbmDecodeBand.hpp)
  nbm::decodeband::BandGuard m_nbmBandGuard;
  int nbmDecodeHighHz () const;   // limite alto della decodifica: almeno 4000 Hz, 3000 se ridotto
  void nbmBandGuardReset (char const * why);
  bool nbmAdaptActive () const;
  bool nbmUsesFt8Mtd () const;
  void nbmObserveDecodeTime (QString const& mode, qint64 elapsedMs, double trPeriod);
  void nbmApplyQ65Preset (QString const& id);       // IC8TEM-Claude (11/12, voce 193): preimpostazioni Q65 per uso
  void nbmQ65CheckSettings (bool always, QString const& head = {});   // voce 193: avvisi su TX, Max Drift, EME e F Tol
  // IC8TEM-Claude (22/12, voce 564): Q65, FTOL multiplo a finestre strette (widgets/NbmQ65Windows.hpp)
  bool nbmQ65MultiFtol () const;             // scelta accesa e in uso: solo in Q65 e senza «Single decode»
  void nbmQ65WindowsView ();                 // scritta della scheda e finestre tratteggiate sulla cascata
  bool nbmQ65WindowsSummary (QByteArray const& line);   // riga di riepilogo del decoder: vero se era quella
  QAction * m_nbmQ65BesselAct {nullptr};     // voce 716: metrica di Bessel
  QAction * m_nbmQ65MultiAct {nullptr};
  nbm::q65win::LateWatch m_nbmQ65Late;       // voce 791: avviso se il PC non ci sta dietro
  int m_nbmQ65LateLimitMs {0};               // voce 791: inizio del periodo dopo, 0 = non tocca a me
  qint64 m_nbmQ65WindowsMs {0};              // tempo speso nelle finestre dalla decodifica in corso
  QTimer * m_nbmRamWatch {nullptr};          // NBMODES-IC8TEM: controllo della RAM libera
  int m_nbmLowRam {0};                        // 0 normale ... 3 massima riduzione
  qint64 m_nbmLowRamChanged {0};
  // IC8TEM-Claude (17/12, voce 481): memoria che cresce senza fermarsi con la cascata su GPU (NbmGpuLeakGuard.hpp)
  nbm::GpuLeakGuard m_nbmGpuLeak;
  bool m_nbmGpuLeakSeen {false};             // scattata in questa sessione: cascata alla CPU fino alla chiusura
  void nbmApplyGpuWaterfall ();
  void nbmRamWatchdog ();
  struct NbmMockup;                           // NBMODES-IC8TEM: finestra principale del bozzetto Main.dc
  NbmMockup * m_nbmMock {nullptr};
  void nbmBuildMockupLayout (nbm::TopBars * bars);
  void nbmRefreshMockup ();
  void nbmRefreshHiddenNote ();   // voce 445: «Attivi e non visibili qui» nelle viste compatta e JTDX
  void nbmShowMsDisplaySoon ();
  void nbmEnsurePingDisplay ();   // crea il display MS senza aprirlo (voce 67)
  void nbmSyncLowerPanel ();
  void nbmShowError (QString const& title, QString const& text);   // riquadro rosso degli errori: risposta a un gesto
  // IC8TEM-Claude (22/12, voce 594): avvisi con la loro precedenza (widgets/NbmAlerts.hpp); la chiave serve a toglierli
  void nbmShowAlert (QString const& key, nbm::alerts::Rank rank, nbm::alerts::Kind kind, QString const& title,
                     QString const& text, qint64 frontMs = 0, bool catLinks = false);
  void nbmShowFreqRefused (QString const& reason);   // la radio ha rifiutato la frequenza
  // il motivo non c'e' piu': si vede l'avviso dopo, se ce n'e' uno. retry: l'operatore riprova, l'esito si dice subito
  void nbmClearAlert (QString const& key, bool retry = false);
  bool nbmHasAlert (QString const& key) const;
  void nbmCloseShownAlert ();                // «chiudi» dell'operatore
  void nbmDropAlerts (bool hold = false);    // solo per le prove: riquadro vuoto; hold: gli avvisi veri restano fuori
  void nbmRefreshAlerts ();
  // voce 494: la TX e' stata fermata dal cane da guardia a finestra ferma; vero = non trasmettere (Halt gia' fatto)
  bool nbmGuiWatchTxHeld ();
  bool m_nbmLowDiskNoted {false};   // voce 494 punto 3: «disco quasi pieno, niente da togliere» gia' detto
  void nbmArrangeMenus ();
  void nbmBuildMainMenu ();     // IC8TEM-Claude (16/12, voce 400): un solo menu ☰ in tutte le viste
  void nbmMenuTree ();          // IC8TEM-Claude (5/12, menu ad albero): menu corti con sottomenu per argomento
  void nbmMenuTestHooks ();     // IC8TEM-Claude (5/12, menu ad albero): NBM_MENU_DUMP / NBM_MENU_GRAB (solo prove)
  // IC8TEM-Claude (9/12, voce 99): Wait and Pounce e Locatori e DXCC in ogni vista e nel menu ☰ (mainwindow_waitpounce.cpp)
  void nbmWaitPounceSetup ();
  void nbmWaitPounceClick ();   // = clic destro su Abilita TX
  void nbmWaitPounceSync ();
  QString m_nbmCqOnlyTip;   // voce 834: ultimo fumetto scritto in cbCQonly
  void nbmWaitPounceTestHook ();
  QAction * nbmWaitPounceAction ();
  QAction * nbmGridAction ();
  // IC8TEM-Claude (10/12, voce 133): al mio CQ si risponde anche ai gia' a log (spunta in Caccia W&P+ ⚙ e nel menu)
  bool nbmAnswerAllCaller (DecodedText const&) const;
  QAction * nbmAnswerAllAction ();
  void nbmAnswerAllSet (bool on);
  QToolButton * nbmWaitPounceButton (QWidget * parent, QString const& name);
  QToolButton * nbmGridButton (QWidget * parent, QString const& name, QString const& text = QString {});
  void nbmArrangeTxGrid ();
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): Attivita' di banda a tutta altezza, Tx1-Tx6 in colonna
  void nbmPlaceTxRows (bool column);                    // Tx1-Tx6 in colonna (true) o in griglia 2x3
  void nbmSetMainArrangement (bool right, bool column); // scheda dei comandi sotto Frequenza RX (right)
  bool nbmApplyNormalFold ();                           // voce 407: colonna Stato e barre sulle finestre piccole
  void nbmFitMainArrangement ();                        // sceglie la disposizione che entra nella larghezza
  void nbmFitMainArrangementSoon ();                    // idem, al giro successivo del ciclo degli eventi
  // IC8TEM-Claude (4/12, layout 1.3.12 corretto): scheda dei comandi piu' stretta (0 come 1.3.11,
  // 1 volumi su una riga propria, 2 anche frequenza/orologio/DX sopra i comandi)
  QList<QWidget *> nbmCmdOrder () const;   // voce 554
  void nbmSetCardCompact (int level);
  void nbmPlaceSideExtra (NbmMockup& mk, bool volsSide);   // voce 111: comandi sotto i volumi (vista normale)
  void nbmApplyTooltips ();
  void nbmApplyLogFilter ();
  bool nbmDialDigitClick (QMouseEvent *, QLabel * lab = nullptr);   // lab: etichetta cliccata (nullptr = labDialFreq)
  double nbmFreqDigitWeightAt (int xInLabel, QLabel const * lab = nullptr) const;  // F1: peso in Hz della cifra sotto la x data (0 = non su una cifra)
  QLabel * nbmDialLabelUnderMouse () const;          // labDialFreq o la frequenza grande della fascia, se il mouse e' sopra
  void nbmWheelTurn (int steps, double weight);      // voce 802: scatti della rotella (o clic sulla cifra mentre si gira)
  void nbmWheelApply ();                             // F1: invia alla radio la frequenza impostata con la rotella
  void nbmActivityLogged (QString const& grid);     // #1: un QSO loggato entra nel tabellone FT8 Activity
  void nbmWantedQsoLogged (QString const& call, QString const& grid);  // IC8TEM-Claude (4/12, JTDX-2): via dai Ricercati dopo il log
  void nbmActivityRefresh ();                        // #1: aggiorna le etichette del tabellone
  void nbmActivityReset ();                          // #1: azzera il tabellone
  void nbmActivityFiltersOff ();                     // #2: spegne LoTW, Filtri e Nascondi gia' lavorati
  void nbmAircraftOptions ();                         // #5/#7: finestra Opzioni Aircraft a linguette (Aircraft/Rotore)
  void nbmActivityOptions ();                         // Opzioni FT8 Activity (orari, modi per regolamento, auto-stop)
  void nbmActivityCheckWindow ();                     // FT8 Activity: stop a fine orario con riassunto
  void nbmApplyDecodeColors (QString const& theme);
  void nbmApplyDefaults ();   // IC8TEM-Claude (7/12): impostazioni di serie
  QString nbmTxSecsText () const;   // IC8TEM-Claude (7/12): «TX 00/30» / «TX 15/45»
  int nbmShownAudioDb () const;   // IC8TEM-Claude (12/12, voce 390): dB della spia audio come nel riquadro Stato
  QPointer<nbm::LogWindow> m_nbmLogWindow;   // IC8TEM-Claude (7/12): finestra Log come MSHV-IC8TEM
  // IC8TEM-Claude (22/12, voce 517): importazione dei QSO in corso (una alla volta) e segno di fermata per la chiusura
  QFutureWatcher<nbm::ImportResult> * m_nbmImportWatch {nullptr};
  std::shared_ptr<std::atomic_bool> m_nbmImportStop;
  void nbmApplyWorkedStyle ();
  nbm::PskHeard * m_nbmPsk {nullptr};
  nbm::livecq::Sender * m_nbmLiveCq {nullptr};   // voce 811: creato alla prima decodifica da mandare
  nbm::livecq::Reader * m_nbmLiveCqReader {nullptr};   // voce 824: creato alla prima apertura della finestra
  nbm::PskValidate * m_nbmPskVal {nullptr};   // #9 validazione su richiesta
  QSlider * m_nbmRxAtten {nullptr};           // AGC-60: attenuazione RX software per banda
  QPointer<QLabel> m_nbmRxAttenValue;         // valore dB dello slider AGC-60, sotto l'etichetta (O4, 9/12)
  nbm::RigctlServer * m_nbmRigctl {nullptr};   // R7
  nbm::TciServer * m_nbmTciServer {nullptr};   // R7
  nbm::DecodeFilter m_nbmFilter;   // G4 popup 13
  nbm::ClusterClient * m_nbmCluster {nullptr};   // G4 popup 5, 10, 11
  nbm::ClusterClient * m_nbmDm4x {nullptr};      // IC8TEM-Claude (8/12): cluster PSKReporter DM4X (sottolineature gialle, CALL3)
  void nbmDm4xApply (bool on);
  QString nbmDm4xLogin () const;
  void nbmChatsFollowCall ();   // voce 875: KST e DM4X rientrano col nominativo nuovo
  nbm::DxSummit * m_nbmDxSummit {nullptr};       // IC8TEM-Claude (4/12, JTDX-2): spot su DXSummit, creato al primo uso

  // 1.1.1 (bozzetto approvato 2/12 10:56): 5 nuove funzioni con interfaccia
  void nbmSetupNewFeatures ();
  bool nbmGridDistAz (QString const& hisGrid, int * km, int * az) const;
  // voce 403 (widgets/mainwindow_nbmhot.cpp): HOT A/B al rotore nei modi MS, opzioni a parte in Strumenti
  nbm::hot::Options nbmHotOptions () const;
  bool nbmHotFor (QString const& hisGrid, nbm::hot::Result * r, nbm::hot::Options const* opt = nullptr) const;
  int nbmRotorTarget (int directAz, QString const& hisGrid, QString * note) const;
  void nbmSetupMsHot ();
  QString nbmHotStatusFields () const;   // IC8TEM 16/12: «Azimut HOT nel file di stato»
  // IC8TEM 17/12 (verifica 451, R5-6): «No, solo a inizio sked»; HOT del DX in corso con il lato fissato all'inizio
  bool nbmHotForDx (nbm::hot::Result * r) const;
  mutable nbm::hot::SkedLatch m_nbmHotSked;
  void nbmWhoHearsMeWindow ();
  void nbmTropoObserve (QString const& call, QString const& grid, QString const& band, int snr);
  QPointer<nbm::WhoHearsMe> m_nbmWho;
  QPointer<QWidget> m_nbmWhoWin;
  // IC8TEM-Claude (18/12, voce 503, IU1DOF): «Chi mi riceve», le stazioni che mi hanno ricevuto secondo PSK Reporter, nella
  // scheda Multi Answer spenta della vista compatta e in una finestra a parte (dati gia' scaricati: nbm_heard_list.hpp)
  void nbmHeardEnrich ();                       // banda e distanza delle ricezioni nuove (una volta per risposta)
  QString nbmHeardCountry (QString const& call) const;   // il paese di chi non ha il locatore, «—» se non e' noto
  void nbmHeardWindow ();
  void nbmRefreshCompactHeard (bool want, bool force);
  QPointer<QWidget> m_nbmHeardWin;
  nbm::TropoAlert * m_nbmTropo {nullptr};
  QPointer<nbm::Rotator> m_nbmRotator;
  QPointer<nbm::LogUpload> m_nbmLogUpload;
  QPointer<nbm::LotwAuto> m_nbmLotwAuto;   // voce 797
  QPointer<nbm::wavelog::Queue> m_nbmWavelogQueue;   // IC8TEM-Claude (10/12, voce 203): QSO a Wavelog in coda
  QPointer<nbm::LogBatchUpload> m_nbmBatchUpload;   // IC8TEM-Claude (7/12, voce 57)
  int m_nbmRotorAz {-1};
  // IC8TEM-Claude (16/12, voce 428): finestra «Stazione» (rotore e wattmetro), creata alla prima apertura
  QPointer<nbm::StationWindow> m_nbmStationWin;
  unsigned m_nbmStationTicks {0};
  void nbmOpenLotwSettings ();    // voce 827: Impostazioni › Registro e LoTW, riquadro degli utenti LoTW (rimando dai Filtri)
  QPushButton * nbmLotwOptionsButton (QWidget * parent, char const * name);   // voce 827: preme la voce di menu nbmActLotwOptions
  void nbmOpenRotorSettings ();   // voce 679: Impostazioni › Varie, riquadro «Rotore» (voci del rotore e finestra Stazione)
  void nbmStationOpen ();
  void nbmStationRefresh ();
  void nbmStationFeed (Transceiver::TransceiverState const& s);
  QPointer<QDialog> m_nbmClusterWin;
  QList<QVariantList> m_nbmSpots;   // UTC, kHz, DX, Loc, commento, spotter
  void nbmSetupCluster ();
  void nbmClusterWindow ();
  void nbmLiveCqWindow ();     // voce 824: mainwindow_v824.cpp
  void nbmTelnetWindow ();     // IC8TEM-Claude (16/12, voce 409): mainwindow_nbm409.cpp
  void nbmAirDataWindow ();    // voce 409: scambio dati con adsb.fi, VHF e Superiori, OpenSky
  void nbmClusterSettings ();   // voce 839: le impostazioni stanno nella finestra Telnet (mainwindow_nbm409.cpp)
  void nbmAutoSpot (nbm::autospot::Qso q);   // voce 838: mainwindow_v838.cpp
  // #8 chat KST (ON4KST)
  nbm::KstChat * m_nbmKst {nullptr};
  QPointer<nbm::KstDialog> m_nbmKstWin;
  QPointer<QAction> m_nbmKstAct;
  void nbmSetupKst ();
  void nbmKstWindow ();
  void nbmKstSettings ();
  void nbmKstApplySettings ();
  nbm::KstSettings nbmKstSettingsNow ();
  QString nbmKstVhfRoom ();            // 4/12: stanza ON4KST scelta dall'operatore (50 MHz e su), numerazione vera
  QString nbmKstRoomForBand ();        // 4/12: stanza per la banda attuale (160/80 m -> Low Band), vuota = chat spenta
  QString m_nbmKstRoom;                // stanza della connessione in corso
  QList<nbm::KstStationRow> nbmKstRows (QList<nbm::KstUser> const& users);
  // #13 EME: chat N0UK in browser esterno (Edge) + finestra Luna/Dgrd locale
  QPointer<QDialog> m_nbmEmeWin;
  QPointer<QTableWidget> m_nbmEmeTable;
  QTimer * m_nbmEmeTimer {nullptr};
  void nbmSetupEme ();
  void nbmEmeWindow ();
  void nbmEmeRefresh ();
  void nbmEmeChat ();
  void nbmRepairEdge ();   // ripara Edge/WebView2 da dentro il programma (Windows), per la chat EME
  void nbmEmeTemps ();
  bool nbmMoonData (QString const& hisgrid, double * azMoon, double * elMoon, double * elDx, double * dgrd, int ahead = 0);
  // voce 865 (mainwindow_v862.cpp): Q65 in EME, avvisi 10, 3 e 1 minuto prima che la Luna tramonti per me o per il DX
  void nbmMoonEndSetup ();
  void nbmMoonEndCheck ();
  void nbmMoonEndStep (QString const& dx, int left);   // left: secondi alla fine, -1 = niente da dire
  nbm::moonend::Warner m_nbmMoonEnd;
  void nbmClusterRefresh ();
  void nbmClusterSpotDialog (QString const& decodedLine, bool dxSummit = false);   // IC8TEM-Claude (4/12, JTDX-2): dxSummit = spot su dxsummit.fi
  // IC8TEM-Claude (4/12, T2): la finestra di conferma dello spot, con i dati gia' pronti (anche dall'ascolto a banda larga)
  void nbmSpotDialog (QString const& call, QString const& grid, QString const& snr, QString const& mode, double kHz, bool dxSummit,
                      bool dialKnown = true);   // voce 579: false = kHz dalla dial ricordata, la radio non risponde
  int m_nbmWidePsk {0};   // IC8TEM-Claude (4/12, T2): spot a PSK Reporter dalla banda larga dall'ultima riga di log
  void nbmApplyClusterSettings ();
  void nbmResourcesWindow ();   // T1: Aiuto › Risorse
  nbm::CpuLoadPage::Usage nbmCpuLoadUsage (bool restart);   // IC8TEM-Claude (19/12, voce 531, IT9SVJ): stessa misura, per la linguetta «CPU LOAD»
  void nbmCpuLoadSetup ();   // voce 531: aggancio delle righe di «CPU LOAD» alle azioni dei menu (widgets/mainwindow_cpuload.cpp)
  void nbmSdrDialog ();          // S1-S7: sorgente SDR
  void nbmSelectMsMode (QString const& mode);   // D5: pillole FSK441/JTMS/ISCAT/JT6M
  void nbmFsk441TrModeChanged (QString const& msMode);   // IC8TEM-Claude (10/12, voce 110): periodo T/R di FSK441
  void nbmDualSameFreqPopup ();                 // G4 popup 7
  void nbmWideWatch ();                         // T2 ascolto a banda larga
  QPointer<nbm::WideWatch> m_nbmWide;
  // IC8TEM-Claude (29/12, voce 829, IK0NHT: linguette nell'ascolto a banda larga): widgets/mainwindow_v829.cpp
  void nbmWideMigrate ();
  double nbmWideSourceLo (qint64 rxDial) const;
  void nbmWideConnect ();
  void nbmWideStart ();
  void nbmWideSdrConfig (QVariantMap& c);       // canali della linguetta aperta, o il motivo per cui non puo' ascoltare
  void nbmWideTick ();
  int nbmWideCentre () const;                   // nbm::wide::CentreBy
  nbm::wide::Situation m_nbmWideNow;
  nbm::wide::Clash m_nbmWideClash {nbm::wide::Clash::None};
  bool m_nbmWideApply {false};                  // configurazione da rifare appena non si trasmette
  bool m_nbmWideRetry {false};                  // l'operatore ha premuto Applica: un ricevitore chiuso si riprova
  bool m_nbmWideIqSending {false};              // MAP65 e QMAP ricevono davvero
  QString m_nbmWideMap65Name;
  double m_nbmWideMap65Hz {0};
  QVariantMap m_nbmWideSent;                    // canali in uso: durante la TX restano questi
  QString m_nbmWideRadioDll;                    // DLL ExtIO che, aperta, ha detto di essere una IC-7610 (il nome del file non lo dice)
  // IC8TEM-Claude (12/12, voce 393): UDP, ALL_WIDE e server cluster per gli altri programmi (NBM/Feeds/*)
  QPointer<nbm::WideFeeds> m_nbmFeeds;
  void nbmApplyFeeds ();
  void nbmSyncMsPills ();
  QMap<QString, QAction *> m_nbmMsPills;
  QPointer<QWidget> m_nbmBars;
  // IC8TEM-Claude (12/12, IC8TEM: «crea dei sottoprofili che si caricano nella GUI per piu' nominativi diversi che non
  // perdano le decodifiche fatte», bozzetto A, tutte le viste; «la configurazione profilo di wsjtx io vorrei fosse
  // unica sempre»): i sottoprofili (nome, nominativo, locatore) stanno nel .ini, in NBM/SubProfiles. Cambiare
  // profilo cambia solo nominativo e locatore, senza ricreare la finestra (widgets/mainwindow_profili.cpp)
  QString m_nbmProfGuardCall;            // nominativo a cui appartengono le guardie dei doppioni in uso
  QHash<QString, QHash<QString, qint64>> m_nbmProfGuards;   // guardie degli altri nominativi
  QString m_nbmQsoMyCall, m_nbmQsoMyGrid;   // nominativo e locatore all'inizio dell'ultimo QSO (registrazione a mano dopo un cambio)
  QPointer<QComboBox> m_nbmProfCombo;       // nella fascia compatta, accanto a DXCC… (compatta e MSHV)
  QPointer<QToolButton> m_nbmProfBtn;        // nella barra dei menu, a sinistra di Apri spettro (JTDX e fasce in colonna): solo «▾»
  void nbmProfSetup ();
  void nbmProfRebuild ();
  void nbmProfRefresh ();
  void nbmProfSwitch (int index);
  void nbmProfEdit (int index);          // -1 = nuovo
  void nbmProfRemove (int index);
  QString nbmProfBusyReason () const;    // vuoto = si puo' cambiare; se no la causa vera, gia' tradotta
  // IC8TEM-Claude (22/12, voce 650, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB (437); IC8TEM: «puoi fare due
  // tipi di profili ... un sistema di profili pesante che cambi impostazioni del programma, radio, audio, etc..»): i profili
  // completi, cioe' le Configurazioni di WSJT-X (MultiSettings), nello stesso menu dei leggeri. Nomi come nel .ini
  void nbmProfFillMenu (QMenu * menu);   // le voci dei due gruppi: pulsante «▾» e ☰ › Profili
  nbm::fullprof::Busy nbmFullBusy (bool byProgram) const;
  // byProgram: chiesto via UDP, nessuna finestra; radioBack: radio da ridare al profilo che si lascia (voce 845)
  void nbmFullSwitch (QString const& name, bool byProgram = false, QVariantMap const& radioBack = {});
  // IC8TEM-Claude (30/12, voce 845, DK5EW: «it says IC-9700, but the CAT settings are still set to the FTDX10»)
  bool nbmProfToRadio (QVariantMap const& radioBefore = {});   // il leggero in uso diventa un profilo completo; falso = niente di fatto
  void nbmProfRadioNotice (QVariantMap const& before);   // OK nelle Impostazioni: radio cambiata con piu' profili leggeri?
  void nbmProfRadioAsk ();
  QVariantMap m_nbmRadioBefore, m_nbmRadioBack;
  QString m_nbmRadioBackTo;
  // nuovo, rinomina, elimina, passa a; create_now = si apre subito «Nuovo» col nome proposto (voce 825)
  void nbmFullDialog (bool create_now = false, QString const& proposed = {});
  void nbmFullTake ();                   // in closeEvent: righe dei pannelli, radio, modo e frequenza alla finestra che nasce
  void nbmFullOpen ();                   // prima di readSettings: stessa radio e stesso modo, resta la frequenza di adesso
  void nbmFullPut ();                    // a finestra nuova pronta: righe rimesse, avviso tolto
  bool m_nbmSettingsDeferred {false};    // Impostazioni in attesa dell'inizio del periodo (4/12)
  bool nbmProfRefuse ();                 // se occupato: avviso visibile con la causa, true
  void nbmProfSwapGuards ();             // nominativo cambiato: guardie dei doppioni e Multi Answer
  void nbmProfApplyStation ();           // dopo un cambio di nominativo o locatore
  void nbmProfFollowSettings ();         // dalle Impostazioni: il profilo attivo segue il nuovo nominativo
  int nbmProfView () const;              // 0 normale, 1 compatta o MSHV, 2 JTDX o fasce in colonna
  void nbmProfPlaceCombos ();            // mette le due tendine nelle barre che ci sono gia' (niente riga nuova)
  // voce 478 (IC8TEM 17/12): righe Modo e Banda mostrate o nascoste (NBM/Layout/ModeBandRows: auto = da 1100 px in su, show, hide); nascoste:
  // le tendine Modo e Banda stanno nella barra blu (widgets/mainwindow_nbmrows.cpp)
  bool nbmApplyModeBandRows ();   // vero se ha cambiato qualcosa
  QPointer<QAction> m_nbmRowsAct;          // Vista › Mostra le righe Modo e Banda
  bool nbmModeBandRowsOn () const;        // la scelta (auto: da 1100 px in su) ora
  void nbmRowsDemo ();                    // prova a vista con clic veri (NBM_V478_DEMO, solo --test-mode)
  bool nbmViewHasModeBandRows () const;   // la vista normale (in alto o a colonna): JTDX, compatta e MSHV non le hanno
  bool nbmJtdxViewOn () const;   // voce 478: vista JTDX (ha la sua barra di stato)
  void nbmModeBandRowsSetup ();
  bool nbmSmallMore () const;             // voce 740: schermo piccolo e «Piu' decodifiche sullo schermo piccolo» acceso
  void nbmQ65Averages (int even, int odd);   // voce 866 (mainwindow_v862.cpp)
  bool nbmHeardByKiwi () const;   // voce 872
  qint64 m_nbmKiwiEnd {-1};       // quando la ricezione principale ha lasciato il KiwiSDR (uptimeMs)
  void nbmSmallMoreSetup ();
  void nbmZoomDecodes (int step);         // voce 863: Ctrl e rotella (+1, -1), Ctrl+0 (0)
  void nbmDecodeFontOnly (QFont const&);
  int m_nbmDecodeZoom {0};                // punti in piu' del carattere delle Impostazioni
  QTimer * m_nbmZoomTimer {nullptr};
  void nbmSmallMoreApply ();              // dopo un cambio della voce di menu
  int nbmCompactRightWidth (int total);   // voce 740: larghezza di serie della colonna destra della compatta (0 = il minimo)
  bool nbmMaCardWanted () const;          // voce 740: la scheda Multi Answer si vuole vedere in questa vista
  void nbmLegendPlace ();                 // legenda in basso e scarto NTP (in basso o nella barra blu)
  void nbmApplyMenuRow ();                 // voce 568
  QPointer<QAction> m_nbmMenuRowAct;       // Vista › Voci del menu in orizzontale
  // operatorRetry (voce 830): l'operatore ha confermato la sorgente, si riprova anche un KiwiSDR che ha rifiutato
  void nbmApplySdrConfig (bool restart, bool operatorRetry = false);
  // voce 392, revisione della sera punto 9: stato di TX alla sorgente SDR appena cambia (-1 = mai mandato)
  void nbmSdrTxNotify ();
  int m_nbmSdrTxSent {-1};
  double m_nbmSdrDial {0};
  double m_nbmSdrShift {0};            // voce 565: radio meno frequenza mostrata (transverter, Doppler), per l'I/Q dell'IC-7610
  Frequency m_nbmIqOutHz {0};          // voce 565: centro dell'I/Q che NBMODES sta mandando a QMAP su questo PC, 0 = nessuna uscita
  double m_nbmSdrStation {0};          // voce 821: la parte di m_nbmSdrShift che e' il transverter delle Impostazioni
  bool m_nbmIqOutSilent {false};       // voce 821: SDR sulla IF e la radio non risponde
  bool m_nbmIfTookSdr {false};         // voce 821: «Ricevi dall'SDR» spento finche' l'SDR e' sulla IF
  Frequency m_nbmIqOutWasHz {0};       // voce 821: ultimo centro conosciuto, e da quanto sono cambiati i MHz
  QElapsedTimer m_nbmIqOutMoved;
  QList<int> m_nbmIqOutTap;            // voce 821: SdrAudioInput::iqOutTap
  double m_nbmIqOutLo {0};             // il suo oscillatore (voce 633)
  QString m_nbmSdrBackend, m_nbmSdrDevice;   // voce 565: ricevitore in uso (NBM/Sdr/*, o quello della finestra MAP65 e QMAP mentre manda l'I/Q)
  QPointer<nbm::Map65Window> m_nbmMap65;   // voce 565: finestra MAP65 e QMAP, creata al primo uso
  void nbmShowMap65Window ();
  void nbmIqOutWatch ();
  bool nbmIqOutMayChange () const;     // voce 634: mai mentre si trasmette
  void nbmIqOutApply ();
  int m_nbmIqApply {0};                // chiesto dalla finestra e non ancora applicato: 1 = configurazione, 2 = anche riaprire
  enum {IqQuietEnough = 5};
  int m_nbmIqQuiet {IqQuietEnough};    // giri di nbmIqOutWatch senza MAP65 ne' QMAP in ascolto
  int m_nbmIqTick {0};
  bool m_nbmIqOutHere {true};          // l'I/Q va a questo PC
  bool m_nbmSdrRadioKnown {false};     // voce 833: detto alla sorgente SDR, la frequenza e' quella vera della radio
  bool m_nbmIqOutWait {false};         // l'I/Q dell'IC-7610 aspetta che la radio dica dov'e'
  void nbmLogResources ();
  // P2: finestre per famiglia di modi, WAV salvati conservati per N giorni
  static QString nbmModeFamily (QString const& mode);
  void nbmSaveFamilyWindows (QString const& family);
  void nbmRestoreFamilyWindows (QString const& family);
  void nbmPruneSavedWav ();
  void nbmWavCapNotice (qint64 totalBytes, QString const& dir);   // voce 932
  QDate nbmWavCapFrom (QString const& dir) const;    // giorno promesso per questa cartella; non valido = mai avvisato
  // IC8TEM-Claude (22/12, voce 566, punto 2): la pulizia gira in un thread suo, una alla volta e mai insieme a quella del
  // disco quasi pieno (voce 494)
  nbm::savedfiles::Pruner m_nbmWavPruner;
  QFutureWatcher<nbm::savedfiles::Pruned> * m_nbmWavPruneWatch {nullptr};
  QDate m_nbmWavCapSaid;                             // voce 932: avviso del tetto gia' dato oggi
  bool m_nbmWavPruneAgain {false};                   // scelta nuova nel menu durante una pulizia: si rifa' con quella
  QFutureWatcherBase * m_nbmLowDiskWatch {nullptr};
  bool configureModeSetup (QString const& mode);
  // G4 popup 1, 2, 4: aircraft scatter
  void nbmSetupAircraft ();
  void nbmAircraftPoll ();
  // IC8TEM-Claude (22/12, voce 603): calcolo degli aerei solo dai 2 m in su e mai su QO-100, in pausa da solo altrove
  bool nbmAircraftActive () const;
  void nbmAircraftBandSync ();
  void nbmAircraftStop ();
  void nbmAircraftMenuText ();
  void nbmLiveTropoOffer ();   // G4 popup 3
  void nbmModeButtonsDialog ();   // pulsanti dei modi (come MSHV)
  void nbmApplyHiddenBands ();   // IC8TEM-Claude (9/12, voce 18): NBM/HiddenBands su pillole e tendina compatta/MSHV
  // IC8TEM-Claude (22/12, voce 656): i pulsanti di banda, dalla tabella di widgets/NbmBandVisibility.hpp
  QVector<QPushButton *> const& nbmBandPills ();
  void nbmRefreshBandPills ();              // quali si vedono e con che colore (da check_button_color)
  QString nbmBandNow () const;              // banda in uso, scritta come sulla sua pillola
  QVector<QPushButton *> m_nbmBandPills;
  struct NbmBandShown;
  std::shared_ptr<NbmBandShown> m_nbmBandShown;
  // rc5: collaudo automatico completo (widgets/mainwindow_autotest.cpp)
  struct NbmAutoTest;
  std::shared_ptr<NbmAutoTest> m_nbmAuto;
  bool m_nbmAutoTestRunning {false};
  void nbmAutoTestStart (bool exitAtEnd);
  void nbmAutoTestNext ();
  void nbmAutoTestLine (QString const& kind, QString const& text);
  void nbmAutoTestDecoders (std::function<void ()> next);
  void nbmAutoTestLiveTropo ();
  void nbmAutoTestUpdater (std::function<void ()> next);
  void nbmAutoTestScreens (std::function<void ()> next);
  void nbmAutoTestShot (QWidget *, QString const& name);
  void nbmAutoTestFinish ();
  void nbmReportProblem ();
  void nbmMaMarkClicked (QString const& key, bool right, QPoint const& globalPos);
  // D9 (1/12 20:20, priorita'): FT8 in tre tempi, fase tardiva sullo stesso audio nel periodo successivo
  void nbmLateSnapshot (int samples = 0);
  void nbmLateMaybeStart ();
  void nbmLateFinished ();
  void nbmLateHourLog (bool closing);
  bool nbmLateAlreadySeen (QString const& msg) const;
  void nbmLateShutdown ();   // voce 559: ferma i decoder tardivi alla chiusura
  void nbmLateNoteDecode (QString const& message);
  static std::array<QRegularExpression, 4> const& nbmDxCallRegex (QString const& call);   // voce 397 C5
  bool nbmLatePlausible (QString const& message, QString * why);
  bool nbmLateRealCountries (QString const& message) const;   // voce 891
  void nbmTakeReport (DecodedText const& line);   // voce 643, revisione
  int nbmLateIngest (QString const& utc, QStringList const& rawLines, QString const& src, qint64 ms);
  // IC8TEM-Claude (5/12, filtro a priori): decodifiche a priori confermate da PSKReporter o dalla ripetizione
  void nbmApFilterSetup ();
  bool nbmApFilterHold (QString const& line, DecodedText const& dt, DecodeOperatingContext const& ctx, bool late);
  void nbmApShowReleased (nbm::ApEntry const& e, QString const& mark);
  nbm::ApFilterService * m_nbmApf {nullptr};
  bool m_nbmAllcall7Warned {false};   // voce 543: avviso ALLCALL7.TXT del decoder detto una volta sola
  // IC8TEM-Claude (8/12, voce 23): riconoscitore MS a priori (widgets/mainwindow_mspriori.cpp)
  nbm::MsVerdict nbmMsPrioriJudge (DecodedText const& dt, QString const& mode, char source);
  bool nbmMsNothingRecognised (QString const& text) const;   // voce 905
  bool m_nbmFskNGuide {false};   // voce 899: riga (N) intera per me dal DX del QSO, guida la sequenza come quelle di MSHV
  std::shared_ptr<nbm::MsPrioriCore> m_nbmMsPriori;
  QDateTime m_nbmMsPrioriCall3Time;
  int m_nbmMsPrioriSaved {0};
  QElapsedTimer m_nbmMsPrioriUsed;            // IC8TEM-Claude (12/12, voce 390 D1): ultima riga MS giudicata
  QTimer * m_nbmMsPrioriFree {nullptr};       // libera l'indice di CALL3.TXT dopo 10 minuti senza righe MS
  // IC8TEM-Claude (11/12, voce 11): reti neurali, apprendimento locale e tetto di CPU (widgets/mainwindow_reti.cpp)
  void nbmNetsSetup ();
  void nbmNetsSave ();
  void nbmNetsReset ();
  void nbmNetsLogCpu ();
  QString nbmNetsState () const;
  QString m_nbmNetsSavedState;
  bool m_nbmNetsDirty {false};
  bool m_nbmNetsReady {false};   // letto all'avvio: solo allora si salva
  // IC8TEM-Claude (9/12, voce 6): chiamata automatica dei Ricercati (widgets/mainwindow_nbmwanted.cpp)
  void nbmWantedCollect (DecodedText const&);
  // IC8TEM-Claude (28/12, voce 794, IK4ICZ): la riga di un Ricercato anche in Frequenza RX, solo a video (NBM/WantedCopyRx)
  void nbmWantedToRight (nbm::WantedCopy, DecodedText const& shown, DecodedText const& logic, DecodeClassification const * = nullptr);
  void nbmRightBandSeparator (bool consume);   // Frequenza RX: riga col nome della banda dopo un cambio di banda
  QString m_nbmRightSepBand;   // banda la cui riga l'ha gia' scritta la copia di un Ricercato
  bool m_nbmWantedCopyRx {false};
  void nbmWantedComplete ();
  void nbmWantedGuiTest ();   // prova a vista (NBM_WANTED_TEST, solo --test-mode)
  nbm::WantedCallState m_nbmWanted;
  std::vector<DecodedText> m_nbmWantedCands;
  void nbmSdrAngelFailed (QStringList const& lines, QString const& logPath);   // G4 popup 9
  QPointer<QDialog> m_nbmAngelDlg;
  // condiviso col thread di lavoro (24/12): qui si usa solo dir (), il resto si legge solo la'
  std::shared_ptr<nbm::LiveTropoData> m_nbmLt;
  // IC8TEM-Claude (22/12, voce 628): domanda sui dati di LIVETROPOVHF gia' fatta in questa sessione, anche se e' ancora aperta
  bool m_nbmLtAskedNow {false};
  void nbmAircraftAlert (QVariant const& window);
  void nbmAircraftKst ();
  void nbmAircraftDrift ();                  // voce 776: deriva di ogni passaggio e Max Drift per il Q65
  void nbmSetQ65MaxDrift (int maxDrift);
  QObject * m_nbmAs {nullptr};
  QPointer<nbm::PingDisplay> m_nbmPing;   // G3
  nbm::MshvEngine * m_nbmMshv {nullptr};   // D5: modi MS di MSHV
  nbm::fsk441rx::PeriodPolicy m_nbmFskTr;   // IC8TEM-Claude (10/12, voce 110): periodo T/R FSK441 (15/30 s)
  void nbmMobileLine (QString const& line, bool picked, bool ap = false);   // voce 828: riga della fase mobile di MSK144, si mostra dopo un'attesa; ap: voce 900, sigla a2
  void nbmFastDecodeLine (QString message, char source = 0, bool mobile = false, bool ap = false);   // source 'W'/'M' = doppia passata MSK144
  bool m_nbmMsk144Dual {false};   // doppia passata MSK144 (WSJT-X + MSHV): sperimentale, spenta di default
  // IC8TEM-Claude (6/12, voce 9c): decoder MSK144 scelti (NBM/Msk144Decoders: auto, both, wsjtx, mshv) e misura
  nbm::MskSlow m_nbmMskTolAdvice;   // voce 904: avviso «MSK144 lento, stringi F Tol»
  bool m_nbmMsk144MshvOnly {false};  // solo MSHV: il decoder in tempo reale di WSJT-X non gira
  int m_nbmMskChoice {0};            // nbm::MskDecoders
  bool m_nbmMskSlow {false};         // PC lento (resta tale per la sessione: niente avanti e indietro)
  double m_nbmMskLoad {0.0};         // frazione del tempo usata da mskrtd (media mobile)
  void nbmApplyMskDecoders (char const * why);
  // IC8TEM-Claude (9/12, voce 97): in MSK144 e FSK441, senza TX, ricezione in un solo periodo a scelta (NBM/RxPeriod/<modo>:
  // 0 entrambi, 1 solo 1o, 2 solo 2o). La decisione e' nbm::rxperiod::shouldDecode (widgets/NbmRxPeriod.hpp)
  QString nbmRxPeriodMode () const;                       // MSK144, FSK441 o vuoto (la scelta non vale)
  int nbmRxPeriodChoice () const;                         // scelta del modo corrente
  bool nbmRxPeriodDecodes (int hhmmss, bool manual) const;   // senza registro: per il display MS
  bool nbmRxPeriodOk (int hhmmss, bool manual, char const * where, bool sink = false);   // con la riga nel registro
  QComboBox * nbmMakeRxPeriodCombo (QWidget * parent);    // il controllo (vista normale e barra compatta/MSHV)
  void nbmSyncRxPeriodCombos ();
  QList<QPointer<QComboBox>> m_nbmRxPeriodCombos;
  QSet<QString> m_nbmRxPeriodLogged;                      // periodo+punto gia' scritti nel registro
  QSet<int> m_nbmRxManualUtc;                             // periodi esclusi aperti da un clic dell'operatore
  // IC8TEM-Claude (7/12, voce 17): pillola EME (solo Q65 e JT65, aircraft scatter spento)
  QPointer<QAction> m_nbmEmeAct;
  bool m_nbmEmeStarting {false};
  QSet<QString> m_nbmRuleWarned;   // IC8TEM-Claude (7/12, voce 16): banda/modo gia' avvisati nella sessione
  QString nbmActivityWriteExtract (QStringList * unread);   // unread: file dei QSO che non si sono letti (voce 595)
  // IC8TEM-Claude (8/12): estratto ADIF della serata: chiede dove salvarlo e lo apre; false se annullato o vuoto
  bool nbmActivityExportExtract ();
  int nbmActivityDay () const;                 // giorno dell'attivita' (1 = lunedi' ... 7 = domenica), di serie 3
  bool nbmActivityWindowUtc (QDateTime * from, QDateTime * to, QDate day) const;   // orario UTC di quel giorno
  // IC8TEM-Claude (7/12, voce 30): errori di rete nella riga Rete del riquadro Stato, mai un popup
  struct NbmNetIssue {QString error; QDateTime when; bool working;};   // working (voce 506): il servizio va, con la riserva
  QMap<QString, NbmNetIssue> m_nbmNetIssues;     // sorgente (UDP host:porta, N1MM, PSK Reporter) -> ultimo errore
  QMap<QString, QDateTime> m_nbmNetOkAt;         // sorgente -> ultimo invio riuscito
  void nbmNetProblem (QString const& source, QString const& error, bool working = false);
  void nbmNetOk (QString const& source);
  void nbmNetReconnect ();
  void nbmSetEmeView (bool on, bool byOperator);
  // doppia passata: fusione a tolleranza. Le righe W/M del periodo si bufferizzano e si fondono per
  // (messaggio, |dT|<=0.6 s) in una riga per ping, marcata (W)/(M)/(WM). 'B' = entrambe.
  struct NbmDualPing {QString utc; int dB; double T; int col4; QString msg; char src; bool mobile {false};};
  QList<NbmDualPing> m_nbmDualShown;   // IC8TEM-Claude (7/12): righe (W) gia' mostrate, per il segno (WM)
  QMenu * m_nbmFt8Menu {nullptr};   // menù «FT8/FT4»: assistenti operativi (FT8 Activity, Multi Answer, W&P)
  QPointer<QWidget> m_nbmPillStrip; // striscia verticale pillole bande/modi a destra (layout alternativo B)
  QAction * m_nbmLayoutSideAct {nullptr};   // Vista: scelta layout «bande e modi a destra» (alternativo a «in alto»)
  // IC8TEM-Claude (9/12, voce 100): Vista › schede Stato / Code e liste / Decodifica in una finestra separata
  QAction * m_nbmAsideWindowAct {nullptr};
  void nbmSetAsideWindow (bool on);
  void nbmApplyLayout ();           // applica il layout scelto: pillole in alto (A) oppure a destra (B)
  // IC8TEM-Claude (6/12, IC8TEM: «finestra minimale»): Vista › Compatta, due istanze affiancate
  void nbmBuildCompact ();
  void nbmApplyCompact (bool on);
  void nbmApplyMshvLayout (bool on);      // IC8TEM-Claude (8/12, voce 67): disposizione MSHV a finestra singola
  void nbmApplyJtdxLayout (bool on);      // IC8TEM-Claude (8/12, bozzetto JTDX-approvato): disposizione JTDX, fase 1
  void nbmSyncViewActions ();
  void nbmFillCompactCombos (bool force);
  void nbmRefreshCompactBar ();
  void nbmFitCompactDigits ();   // IC8TEM-Claude (12/12, voce 390 B1): cifre della fascia mai schiacciate, nome dell'istanza accorciato
  // IC8TEM-Claude (8/12, voce 60, G19): colonna destra, scheda Multi Answer, fascia in basso e colore dell'istanza
  void nbmApplyCompactSide (bool on);
  void nbmRefreshCompactMa ();
  // IC8TEM-Claude (22/12, voce 583): vista compatta con la finestra bassa (conti in NbmCompactLow.hpp)
  void nbmCompactLowFit ();
  void nbmCompactLowFitSoon ();
  void nbmCompactLowReset ();               // tutto com'era (uscita dalla vista, Vista 1024, finestra di nuovo alta)
  int nbmCompactLowDx (bool one, bool apply);
  int nbmCompactLowSnap (int room, int minH) const;
  int nbmG19CommandsMin (int full) const;
  void nbmCompactLowCheck (QString const& file);   // prova senza schermo (ctest test_wsjtx_compact_low_*)
  // IC8TEM-Claude (24/12, voce 748): DX che interessa in FT4 mentre si e' in FT8 (widgets/mainwindow_v748.cpp)
  QString nbmDxCountry (QString const& call, double rfHz, QString const& mode, QString * band, bool * newDxcc, bool * newBand,
                        bool * newMode) const;
  bool nbmDxWanted (QString const& call, QString const& grid) const;
  bool nbmDxExpedition (QString const& call, QString const& grid, QString const& band, QString const& mode) const;
  void nbmDxTune (QString const& source, double rf, int audio, QString const& call, QString const& mode,
                  QString const& grid = QString {});
  void nbmClusterDial (double kHz, char const * mode, double& dialHz, int& audio) const;
  // voce 766: dove va la radio per uno spot nel modo in corso, e la nota RX (0 = resta quella che c'e')
  Frequency nbmSpotDial (double kHz, QString const& mode, int& audio) const;
  // voce 765: vero = lo spot e' dell'altro modo fra FT8 e FT4 e ci pensa nbmDxTune
  bool nbmSpotOtherMode (QString const& source, double kHz, QString const& dx, QString const& grid, QString const& mode);
  int nbmDxFlags (QString const& call, QString const& grid, double rfHz, QString const& mode, QString * band, QString * country) const;
  void nbmFt4Setup ();
  bool nbmFt4Place () const;
  void nbmFt4FromWide (QString utc, double dialHz, int audioHz, int db, QString message, QString mode);
  void nbmFt4FromCluster (nbm::ClusterSpot const& spot);
  void nbmFt4Refresh ();
  void nbmFt4Click ();
  void nbmFt4Check (QString const& file);         // prova senza schermo (ctest test_wsjtx_ft4_alert)
  // voce 766, giro 31: doppio clic su uno spot mentre la radio ci sta ancora andando: si chiama appena conferma
  void nbmSpotCallWhenTuned (Frequency dial, QString const& dx, std::function<void ()> call);
  void nbmSpotCallCancel ();
  bool nbmSpotSettling () const;                   // radio o chiamata in attesa di conferma (solo per le prove)
  void nbmSpotCheck (QString const& file);        // voce 765, prova senza schermo (ctest test_wsjtx_spot_mode)
  // voce 768 (DK5EW, widgets/mainwindow_v768.cpp): chiamo CQ, mi rispondono e la scelta e' «CQ: nessuno»
  void nbmCqNoneNote (DecodedText const& decode, bool diskData);
  bool nbmCqNoneWaits () const;                   // voce 921: chiamo CQ e risponde solo l'operatore
  void nbmCqNoneTick ();                          // voce 921: chi non chiama piu' esce, e l'avviso con lui
  void nbmQ65Check (QString const& file);         // prova senza schermo (ctest test_wsjtx_q65_qso)
  nbm::cqnone::Callers m_nbmCqCallers;            // voce 921
  QString m_nbmCqNoneText;
  // voce 769 (DK5EW, widgets/mainwindow_v769.cpp): QSO finito in Q65, caselle e Tx1-Tx5 si vuotano da soli
  QAction * nbmClearAfterQsoAction ();
  void nbmQsoDoneFinalSent (QStringList const& words);
  void nbmQsoDoneHeard (QString const& message);
  void nbmQsoDoneClear ();
  void nbmQsoDoneTick ();
  nbm::qsodone::Final m_nbmDone;
  QString m_nbmDoneBand;
  // voce 789 (IC8TEM, widgets/mainwindow_v789.cpp): QSO di altri programmi ricevuti via UDP; uscita ADIF con la somma dei log
  struct NbmUdpLog;
  std::shared_ptr<NbmUdpLog> m_nbmUdpLog;   // vuoto finche' l'opzione non si accende
  QTimer * m_nbmUdpLogTimer {nullptr};
  void nbmUdpLogApply ();
  void nbmUdpLogCheck (QString const& file);   // prova senza schermo (ctest test_wsjtx_udp_log)
  void nbmUdpLogRead ();
  bool nbmUdpLogReady ();
  void nbmUdpLogWork (int count);
  void nbmUdpLogClose ();
  void nbmUdpLogOwn (QByteArray const& adif);
  void nbmUdpLogUpload (nbm::udplog::Qso const& q);   // QRZ, Club Log, Cloudlog, eQSL
  void nbmAdifOut (QByteArray const& adif);
  // voce 810 (widgets/mainwindow_v810.cpp): paracadute, la radio che si sposta da sola
  nbm::RadioGuard m_nbmRadioGuard;
  QPointer<QMessageBox> m_nbmRadioGuardBox;
  Frequency m_nbmGuardAsked {0};    // ultima frequenza chiesta alla radio
  Frequency m_nbmGuardBackTo {0};   // ritorno in corso: dove, da dove, quale
  Frequency m_nbmGuardAway {0};
  unsigned m_nbmGuardSeq {0};
  int m_nbmGuardBacks {0};          // ritorni in un minuto, al piu' tre
  qint64 m_nbmGuardBackMs {0};
  bool m_nbmGuardIgnore {false};    // l'operatore non vuole piu' avvisi in questa sessione
  QString m_nbmGuardZip;            // pacchetto preparato, uno per sessione
  void nbmRadioGuardSetup ();
  void nbmRadioGuardRead (qint64 hz, bool tx);
  void nbmRadioGuardAct (nbm::RadioGuard::Event const& e, Frequency back);
  void nbmRadioGuardBack (unsigned seq, int attempt);
  void nbmRadioGuardPackage (QPushButton * report);
  bool m_nbmGuardZipDone {false};
  QString nbmRadioGuardZip ();
  void nbmRadioGuardMail (QString const& what);
  void nbmRadioGuardCheck (QString const& file);   // prova senza schermo (ctest test_wsjtx_radio_guard)
  // voce 820 (widgets/mainwindow_v820.cpp): MSKMAP chiede di andare su una frequenza in MSK144
  QLocalServer * m_nbmQsyServer {nullptr};
  void nbmQsyServerSetup ();
  QString nbmQsyServerName () const;
  // vuoto = fatto, se no perche' no. Con call scrive anche nominativo e locatore del DX, senza accendere la TX (voce 851)
  QString nbmQsyFromMskmap (qint64 hz, QString const& call = {}, QString const& grid = {});
  void nbmHeardByMskmap (qint64 hz, int df, int db, QString const& call, QString const& grid);
  void nbmQsyCheck (QString const& file);        // prova senza schermo (ctest test_wsjtx_mskmap_qsy)
  // voce 817 (widgets/mainwindow_v817.cpp): avviso con l'Hound sulla frequenza di chiamata FT8
  nbm::houndfreq::Watch m_nbmHoundFreq;
  QVector<qint64> m_nbmFt8Calling;
  QPointer<QMessageBox> m_nbmHoundFreqBox;
  QAction * m_nbmHoundFreqAct {nullptr};
  void nbmHoundFreqSetup ();
  void nbmHoundFreqFoxHere ();
  void nbmHoundFreqTick ();
  void nbmHoundFreqOpen ();
  void nbmHoundFreqRefresh (bool onAir);
  void nbmHoundFreqCheck (QString const& file);   // prova senza schermo (ctest test_wsjtx_hound_freq)
  // voce 805 (IZ8ESX, widgets/mainwindow_v805.cpp): i miei QSO nuovi anche in fondo all'ADIF dell'altro programma
  struct NbmOtherAdif;
  std::shared_ptr<NbmOtherAdif> m_nbmOtherAdif;   // vuoto finche' non serve
  QString nbmOtherAdifQueue () const;
  void nbmOtherAdifQso (QByteArray const& adif, QString const& myCall);
  void nbmOtherAdifFlush (QString const& target);
  void nbmOtherAdifStart ();
  void nbmOtherAdifClose ();
  // voce 770 (DK5EW, widgets/mainwindow_v770.cpp): dopo il QSO si torna al CQ, a scelta (spento di serie)
  QAction * nbmCqAfterQsoAction ();
  void nbmQsoDoneCqSent ();
  void nbmQsoDoneStop ();
  void nbmQsoDoneCq (nbm::qsodone::Now n);
  bool m_nbmCqRun {false};        // sto chiamando CQ in Q65
  Frequency m_nbmCqRunDial {0};
  // IC8TEM-Claude (24/12, voce 741): i comandi che mancavano nelle viste (widgets/mainwindow_v741.cpp)
  void nbmV741Jtdx (std::function<QWidget * (QWidget *)> const& borrow, QComboBox * modes);
  void nbmV741Commands (QWidget * in, std::function<QWidget * (QWidget *)> const& take);
  QPushButton * nbmV741TxGap (QWidget * parent, char const * name);
  void nbmV741HuntMenu (QWidget * w);
  void nbmV741ModeMenu (QComboBox * modes);
  void nbmV741WatchdogMenu ();
  void nbmV862Check (QString const& file);         // prova senza schermo (ctest test_wsjtx_finestre_viste)
  void nbmV827Check (QString const& file);         // prova senza schermo (ctest test_wsjtx_lotw_rimandi_*)
  void nbmV741Check (QString const& file);         // prova senza schermo (ctest test_wsjtx_comandi_viste)
  // IC8TEM-Claude (29/12, voce 815): i comandi di una o due viste sole, in tutte (widgets/mainwindow_v815.cpp)
  QWidget * nbmV815Panel (QWidget * parent, int where, char const * name);
  void nbmV815Commands (QWidget * in, QGridLayout * pairs, std::function<QWidget * (QWidget *)> const& take);
  void nbmV815Jtdx (std::function<QWidget * (QWidget *)> const& borrow);
  int nbmV815Extra () const;
  bool nbmV815Forced () const;                     // «Comandi» riaperto con Fox, Pile-up o Multi Answer
  bool nbmV815Want (bool g19, bool rule);
  QPushButton * nbmV815CommandsButton (QWidget * parent);
  void nbmOpenSpotMap ();
  void nbmV815Check (QString const& file);         // prova senza schermo (ctest test_wsjtx_comandi_ovunque)
  void nbmV655Check (QString const& file);         // voci 655-658, prova senza schermo (ctest test_wsjtx_tx1_*)
  void nbmG19BuildCommands (std::function<QWidget * (QWidget *)> const& borrow);   // voce 405, punto 5
  void nbmApplyInstanceLook (bool on);
  void nbmApplyInstanceMark ();   // voce 118: striscia sullo Spettro e icona colorata in tutte le viste (istanze con nome)
  // IC8TEM-Claude (19/12, voce 528, IC8TEM per IK5AEQ: «Variante A»): vista «1024» essenziale FT8 sopra la compatta
  // (widgets/mainwindow_v528.cpp, conti in NbmView1024.hpp); da nbmlayout solo gli agganci
  struct Nbm1024;
  Nbm1024 * m_nbm1024 {nullptr};          // nasce alla prima scelta della vista, figlio della finestra
  bool nbm1024On () const;
  void nbm1024Setup ();                   // voce Vista › Disposizione finestra › Vista 1024
  void nbm1024SyncAction ();              // fine di nbmSyncViewActions
  void nbm1024AfterCompact ();            // fine di nbmApplyCompact (true)
  void nbm1024BeforeCompactOff (bool forget);   // inizio di nbmApplyCompact (false) / nbmApplyCompactSide (false)
  void nbm1024Enter ();
  void nbm1024Arrange (bool force);       // Tx1-Tx6 in colonna o in griglia secondo l'altezza
  void nbm1024Enforce ();                 // fine di nbmRefreshCompactMa / nbmRefreshCompactBar
  void nbm1024Release ();
  void nbm1024FitBar ();                  // voce 562: fascia piena, livello audio e Vol TX sulla riga dei secondi
  void nbm1024BarBelow (bool below);
  bool nbm1024FitDx ();                   // voce 562: azimut e km accanto a DX o, se non ci stanno, sotto (vero = cambiato)
  int nbm1024RightWidth (int total);      // voce 562: colonna destra larga quanto una riga di Frequenza RX (0 = altra vista)
  int nbm1024CommandsHeight (int full) const;   // voce 562: quanto puo' essere alto il riquadro Comandi nella vista 1024
  bool nbm1024CommandsOpen () const;      // voce 562: riquadro Comandi della compatta aperto nella vista 1024
  bool nbm1024CanOpenCommands () const;   // no in Fox e Q65 Pile-up (li' il riquadro non si mostra mai)
  void nbm1024SetCommands (bool on);
  void nbmSplitKeepSeed ();                 // voce 678: prova senza schermo (ctest test_wsjtx_split_keep_*)
  void nbmSplitKeepCheck (QString const& file);
  void nbmPercentCheck (QString const& file);   // voce 819: prova senza schermo di tutte le viste (ctest test_wsjtx_percent_*)
  void nbmJtdxNarrowTop (bool narrow);   // voce 819
  void nbm1024Check (QString const& file);   // voce 562: prova senza schermo (ctest test_wsjtx_view1024_*)
  void nbm1024KeepHeight (int before);    // voce 562: la finestra non cresce cambiando vista
  QMenu * m_nbmAccMenu {nullptr};      // menù «Accessories»: contenitore dei sottomenù accessori (3/12)
  QMenu * m_nbmEmeMenu {nullptr};      // Accessori ▸ EME (dati astronomici, Echo Graph, finestra/chat/temperature EME)
  QMenu * m_nbmAircraftMenu {nullptr}; // Accessori ▸ Aircraft scatter
  QMenu * m_nbmChatMenu {nullptr};     // Accessori ▸ Chat & Cluster (KST, DX cluster)
  QMenu * m_nbmWinMenu {nullptr};      // Accessori ▸ Finestre (Locatori/DXCC, Active Stations, Message averaging, WSPR, log)
  QToolButton * m_nbmMaOptBtn {nullptr};   // pillola ⚙ sulla card: apre le opzioni Multi Answer
  QString m_nbmFastModeLabel;
  Frequency m_nbmFastFreqOverride {0};
  bool m_nbmSecondChannelLine {false};               // frequenza da scrivere in ALL.TXT per il secondo canale
  nbm::WheelDial m_nbmWheel;                         // F1 e voce 802: frequenza in corso di modifica con la rotella
  QTimer * m_nbmWheelTimer {nullptr};                // F1: invio alla radio 150 ms dopo l'ultimo scatto, poi attesa della conferma
  bool m_nbmActActive {false};                       // #19: tabellone FT8 Activity attivo solo se acceso dal menu
  QPointer<QWidget> m_nbmActCard;                     // #19: scheda del tabellone (mostrata solo quando attivo)
  int m_nbmActQso {0};                               // #1: QSO del tabellone FT8 Activity
  QSet<QString> m_nbmActMults;                       // #1: quadrati a 4 lavorati (moltiplicatori)
  QPointer<QLabel> m_nbmActScore;                    // #1: riga QSO/Mult/Punti
  QPointer<QLabel> m_nbmActList;                     // #1: elenco dei moltiplicatori
  QPointer<QCheckBox> m_nbmFilterBox;                // #2: casella «Filtri» (per spegnerla dal tabellone)
  QPointer<nbm::MshvEngine> m_nbmMshv2;
  QPointer<nbm::PingDisplay> m_nbmPing2;             // display MS del secondo canale              // decoder del secondo canale SDR (doppio ascolto)
  QVector<short> m_nbmCh2Buf;
  qint64 m_nbmCh2Period {-1};
  qint64 m_nbmCh2TxSamples {0};                      // voce 396: campioni del periodo arrivati mentre trasmettevamo
  bool m_nbmSdrCh2Line {false};                      // voce 396: riga dell'SDR del doppio ascolto (non della radio)
  // voce 396: TX fermata per ROS, i Reply UDP non la riaccendono finche' l'operatore non preme Abilita TX. Sta
  // nell'applicazione, non nella finestra: un SwitchConfiguration via UDP ricrea MainWindow e non deve toglierlo
  bool nbmSwrTxBlocked () const {return QCoreApplication::instance ()->property ("nbmSwrTxBlocked").toBool ();}
  void nbmSetSwrTxBlocked (bool on) {QCoreApplication::instance ()->setProperty ("nbmSwrTxBlocked", on);}
  void nbmSecondChannel (QVector<short> const& samples, qint64 utcMs);
  void nbmNoteRadioDecode (QString const& utc, QString const& message);  // popup 7: decodifiche della radio del periodo
  QHash<QString, QPair<qint64, int>> m_nbmRadioMsgs;  // chiave -> (ms, secondi del giorno del periodo) dalla radio (voce 396)
  int m_nbmSrBoth {0}, m_nbmSrSdrOnly {0};           // statistiche S+R e solo S
  // IC8TEM-Claude (16/12, voce 450, IV3DXW; IC8TEM: «Strada 1 subito», «Solo per KiwiSDR/remoti»): contatori S+R / solo S /
  // solo R per banda, periodo e blocchi di 15 minuti, segni e WAV a scelta, freno delle righe S lontane (mainwindow_v450.cpp)
  nbm::diversity::Ledger m_nbmDiv;
  nbm::diversity::RemoteGuard m_nbmDivGuard;   // risposte UDP alle righe «solo S» lontane
  bool nbmDivRefuseUdpReply (QString const& hms, QString const& msg);
  bool nbmDivRefuseUdpFreeText (QString const& text);
  bool nbmDivRefuseUdpDxCall (QString const& call);
  bool nbmDivOn () const;
  QString nbmDivBand () const;
  bool nbmDivRemoteSecond () const;
  // IC8TEM-Claude (17/12, voce 457, R2-5): ricevitore lontano del doppio ascolto riletto al massimo ogni 2 s
  bool nbmDivRemoteSecondNow () const;
  void nbmDivRefreshCache () const;
  mutable qint64 m_nbmDivCacheMs {0};
  mutable bool m_nbmDivRemoteCached {false};
  void nbmDivBrakeLog (DecodedText const& d);
  void nbmDivSync ();
  static QString marksHelp ();   // voce 771: che cosa vogliono dire i segni e perche' una riga puo' non averne
  void nbmDivNoteRadio (DecodedText const& d);
  void nbmDivBoth (QString const& utc, int sdrDb, QString const& msg);
  void nbmDivSdrOnly (QString const& utc, int sdrDb, QString const& msg);
  void nbmDivSdrPeriod (QString const& utc, QVector<short> const& samples);
  void nbmDivReport (nbm::diversity::FlushResult const& r);
  void nbmDivMark (QString const& hms, QString const& msg, QString const& mark);
  QString nbmDivStatusText () const;
  QString nbmDivStatusTip () const;
  void nbmDivPopupOptions (QVBoxLayout * v, QDialog * d);
  // IC8TEM-Claude (13/12, voce 381, IC8TEM: «iw2dni è utente sunsdr, ed usa protocollo tci: … come fa ad accorgersi che
  // sta realmente ricevendo la seconda fonte?»): spia del flusso I/Q nella riga «SDR» del riquadro Stato, errori
  // dell'SDR che non toccano la scheda audio, display MS del secondo canale riapribile dal menu Vista
  nbm::sdrstatus::Stats m_nbmSdrStat;                // ultimo stato dalla sorgente SDR (ogni 2 s)
  QString m_nbmSdrError;                             // ultimo errore di apertura dell'SDR (vuoto: nessuno)
  QString m_nbmCh2SkipMode;                          // doppio ascolto fermo in questo modo (non gestito), gia' nel registro
  void nbmShowSdrError (QString const& message);
  void nbmRefreshSdrStatusRow ();
  void nbmEnsurePing2 (QString const& mode);         // crea il display MS del secondo canale (se manca)
  void nbmOpenPing2 ();                              // menu Vista: riapre il display MS del secondo canale
  // revisione della sera (voce 396): righe dell'SDR in attesa della fine della decodifica della radio
  struct NbmSrPending {QString utc; double t; int db; int df; QString msg;};
  QVector<NbmSrPending> m_nbmSrPending;
  QElapsedTimer m_nbmSrPendingAge;          // eta' della prima riga in attesa (tetto di 12 s, orologio monotono)
  void nbmSrSafetyFlush ();
  bool nbmSrRadioHas (QString const& utc, QString const& msg) const;
  void nbmSrFlushPending ();
  void nbmSdrCh2Show (QString const& utc, double t, int db, int df, QString const& msg, bool same);                        // D5: modo da scrivere in ALL.TXT per le righe MSHV
  int nbmMsTxModeId () const;                       // D5: 0 = MSK144, 1..6 modi MSHV
  void nbmGenMsTxWave (char const * message, char * msgsent);
  // IC8TEM-Claude (8/12, voce 10, proposte FSK441 1-4): auto-sequenza IARU, messaggi, rapporto dai ping e log
  bool nbmFsk441Active () const;                    // display MS in FSK441 (radio in MSK144)
  void nbmFsk441GenMsgs ();                         // Tx1..Tx6 FSK441 (nbm::fsk441::messages)
  bool nbmFsk441Decode (QString const& message);    // riga FSK441 del canale della radio: guida la sequenza
  bool nbmFsk441Pick (QString const& message);      // doppio clic su una riga FSK441
  void nbmFsk441Apply (int ntx, QString const& hisCall, QString const& rptRcvd, bool log, bool stopTx,
                       QString const& why, QString const& line);
  QString m_nbmFskRptSent;                          // rapporto inviato, fisso dopo la prima TX con rapporto
  QString m_nbmFskRptCall;                          // corrispondente a cui si riferiscono rapporto e ping
  // IC8TEM-Claude (11/12, voce 148): funzioni VHF accese, o JT65 con sottomodo B/C o messaggi short
  bool nbmJt65Vhf () const;
  int m_nbmFskPingMs {0}, m_nbmFskPingDb {-99};     // ping piu' lungo e piu' forte del corrispondente
  int m_nbmFskLastMs {0}, m_nbmFskLastDb {-99};     // ping della riga in arrivo (dal motore MSHV)
  QString m_nbmFskLogged;                           // corrispondente gia' registrato in questo QSO
  // IC8TEM-Claude (11/12, voce 178): proposte FSK441 5, 7, 8, 9, 14, 15, 17 e periodo al cambio banda
  void nbmFsk441BandChanged (QString const& band);  // periodo FSK441 della banda nuova (tasti di banda)
  void nbmFsk441ModeQsy (QString const& msMode);    // 144,360 <-> 144,370 entrando/uscendo da FSK441
  bool nbmFsk441Qsy (qint64 dialHz, bool temporary, QString const& why);   // QSY via CAT (scritta nel verboso)
  void nbmFsk441Sked (bool on, int minutes, QString const& why);           // sked: 1st/2nd fisso, fine a tempo
  void nbmFsk441SkedTick ();
  void nbmFsk441Spot (DecodedText const& decodedtext);                     // spot FSK441 a PSK Reporter
  bool nbmFsk441KstPropose (QString const& to, QString const& text);       // messaggio pronto in KST (non inviato)
  void nbmFsk441MsWindow ();                                               // finestra DF del waterfall
  nbm::fsk441rx::SkedPolicy m_nbmSked;
  QTimer * m_nbmSkedTimer {nullptr};
  QString m_nbmKstQrvKey;                           // QRV gia' proposto per questa frequenza e periodo
  bool m_nbmFskLastNoSpot {false};                  // riga parziale/mediata/sommata: niente spot
  void nbmPingPick (double t0, double t1, bool wide);
  void nbmRereadLine (QString const& line);   // voce 908
  nbm::MsOtherModes * m_nbmMsOther {nullptr};   // voce 903
  void nbmLoadFilter ();
  void nbmFilterDialog ();
  bool nbmFilterAccepts (DecodedText const&);
  bool nbmFilterPasses (DecodedText const&);              // paesi, quadrati, continenti, «solo nuovi», «passa sempre»
  bool nbmFilterAlwaysShown (DecodedText const&) const;   // per me o del DX in corso
  bool nbmDxQsoOpen () const;                             // voce 803: il QSO col DX della casella e' in corso
  bool nbmFilterAlwaysInView (DecodedText const&) const;  // voce 803: per me o del DX; chi chiama il DX solo a QSO in corso
  bool nbmFreeTextInQso (DecodedText const&) const;       // testo libero con un DX in corso: puo' essere suo
  bool nbmFilterHides (DecodedText const&);               // voce 576: la finestra Filtri toglie la riga dalla vista
  bool nbmCqOnlyHides (DecodedText const&) const;         // «CQ/73» toglie la riga da Attivita' di banda
  bool nbmAlwaysPassWord (DecodedText const&) const;      // voce 599: nella riga c'e' una parola di «passa sempre»
  bool nbmAlwaysPassCall (QString const& call) const;     // voce 599: ... o nel nominativo di uno spot del cluster
  bool nbmFilterSkipsCall (DecodedText const&, char const * who);   // voce 576: ... e da chi si chiama da solo
  nbm::LineView nbmLineView (DecodedText const&);         // voce 576: righe tardive e a priori confermate
  bool nbmRxFrequencyHides (DecodedText const&, bool hiddenByVisibility, bool averaged, bool forUs);   // voce 561
  nbm::WsprMemory * m_nbmWsprMem {nullptr};      // bozzetto WSPR: nuovo quadrato/DXCC/record
  nbm::WsprHeard * m_nbmWsprHeard {nullptr};     // bozzetto WSPR: chi mi ha ricevuto (WSPRnet)
  void nbmBuildWsprPanels ();
  void nbmRefreshWspr ();
  void nbmShowWsprHeard ();
  void nbmWsprTxStarted (QString const& message);
  void nbmWriteDriftConfig ();   // D2
  int nbmDriftMax () const;       // IC8TEM-Claude (5/12, D2 drift ampio): NBM/DriftMax, Hz/s
  bool nbmRc9On () const;         // IC8TEM-Claude (16/12): parte rc9 di JTDX accesa per questa decodifica
  void nbmShowPileup (QStringList const& rows);   // D3
  bool nbmTxLimitsOk ();   // G4 popup 8: true = trasmetti
  // IC8TEM-Claude (5/12, B2): coppia crossband RX/TX (QO-100, RS-44, 160 m Asia), vedi NbmCrossband.hpp
  bool m_nbmXbandOn {false};                 // coppia scelta in Strumenti › Crossband RX/TX
  nbm::crossband::Profile m_nbmXband;
  qint64 m_nbmXbandRxCorr {0};               // correzione RX (deriva LNB), Hz
  QLabel * m_nbmXbandLabel {nullptr};        // «TX ... MHz» sotto la frequenza
  QString m_nbmXbandLastRefusal;             // per non ripetere lo stesso avviso...
  qint64 m_nbmXbandLastRefusalMs {0};        // ...entro pochi secondi
  bool m_nbmXbandWasEngaged {false};         // per riapplicare correzione e TX quando si entra/esce
  bool m_nbmXbandFree {false};               // voce 300 (IT9FTP): split libero, la radio solo per il PTT
  qint64 m_nbmDopplerRx {0}, m_nbmDopplerTx {0};   // correzioni Doppler (Astro) senza quella della coppia
  void nbmCrossbandReload (bool fromDialog, bool goToRx = false);   // rilegge NBM/Crossband/... e riapplica
  bool nbmCrossbandEngaged () const;         // coppia scelta e dial RX nella sua finestra
  bool nbmCrossbandRigModeControlled () const;
  void nbmSatBandAlias ();   // voce 300: alias di banda per gia' lavorati (QO-100 -> 13cm)   // voce 300: il modo va davvero alla radio?
  QString nbmCrossbandRefusal (qint64 tolerance = 0) const;   // "" = la TX puo' partire
  bool nbmCrossbandTxOk (bool starting);     // false = TX rifiutata (registro + avviso)
  // IC8TEM-Claude (10/12, voce 211): Aiuto › Controllo della stazione (widgets/mainwindow_station.cpp, sola lettura)
  void nbmStationCheckSetup ();
  void nbmStationFill (nbm::station::Context& ctx);
  void nbmStationReferenceAtClose ();        // prima chiusura regolare: impronta di riferimento (mai password)
  // IC8TEM-Claude (10/12, voce 212): blocco della TX fra istanze (widgets/mainwindow_txlock.cpp)
  void nbmTxLockSetup ();
  void nbmRigPowerSetup ();   // IC8TEM-Claude (16/12, voce 413): Strumenti › Accensione della radio
  bool nbmRadioSharedWithOthers () const;   // voce 413: server Rigctl o TCI di NBMODES acceso
  bool nbmTxLockOk ();                       // false = TX impedita da un'altra istanza del gruppo (registro + avviso)
  void nbmTxLockTick ();                     // battito durante la TX, rilascio dopo
  void nbmTxLockShutdown ();
  void nbmTxLockDialog ();
  nbm::txlock::Shared * nbmTxLockShared ();
  nbm::txlock::Shared * m_nbmTxLock {nullptr};   // creato solo con l'opzione accesa, al primo avvio della TX
  bool m_nbmTxLockOn {false};
  QString m_nbmTxLockGroup;
  bool m_nbmTxLockHeld {false};
  bool m_nbmTxLockFake {false};              // solo prova a vista in --test-mode: finto «sto trasmettendo»
  // IC8TEM-Claude (11/12, voci 230-237, IC8TEM: «235 236 237 233 234 232 231 230, procedi»): idee da Decodium 4
  // (IU8LMC), widgets/mainwindow_decodium.cpp; logica pura in widgets/NbmDecodiumIdeas.hpp (test_nbm_decodium)
  void nbmDecodiumSetup ();
  void nbmDecodiumApply ();                  // opzioni della scheda «Varie» (avvio e OK delle Impostazioni)
  void nbmPriorityApply ();                  // 232
  void nbmRxAutoFeed (float db, float peakDb);   // 231, da dataSink
  void nbmAlcCalStart ();                    // 230
  void nbmAlcCalFeed (unsigned alcPermille);
  void nbmAlcCalFinish (int result);         // -1 = fermata dall'operatore
  bool nbmWeakRr73Hold (bool firstSignoff, bool rr73, bool txStart);  // 237, TX di un 73/RR73
  void nbmWeakRr73Reset (char const * why);
  void nbmAlcCalProcess ();
  void nbmPriorityLateChild (QProcess * p);
  void nbmWeakRr73Collect (DecodedText const&);
  void nbmWeakRr73PendingClear ();
  void nbmDxcalApply ();                     // 235
  void nbmDxcalDownload (bool manual);
  void nbmDxcalAuto ();
  Q_SIGNAL void nbmDxcalUpdated (QString message);
  QTimer * m_nbmPrioTimer {nullptr};
  bool m_nbmPrioWasOn {false};
  bool m_nbmRxAutoOn {false};
  bool m_nbmRxClipOn {true};
  bool m_nbmRxPeriodTx {false};
  int m_nbmRxAutoIhsym {0};
  nbm::tciagc::State m_nbmRxAuto;
  nbm::rxclip::State m_nbmRxClip;
  QTimer * m_nbmAlcCalTimer {nullptr};
  nbm::alccal::State m_nbmAlcCal;
  nbm::alccal::Params m_nbmAlcCalParams;
  int m_nbmAlcCalTxAtt {0};
  int m_nbmAlcCalTuneAtt {0};
  qint64 m_nbmAlcCalLastStepMs {0};
  int m_nbmAlcCalLatest {-1};
  bool m_nbmAlcCalHaveNew {false};
  qint64 m_nbmRxPeriodEndMs {-1};
  qint64 m_nbmRxClipLastMs {-1};
  QDateTime m_nbmStatDecodedPeriod;   // voce 452: inizio del periodo della decodifica appena finita (conteggio delle righe)   // voce 452: fine dell'ultimo periodo di sola ricezione con l'ingresso saturo (spia AUDIO)
  nbm::weakrr73::Params m_nbmWeakRr73Params;
  nbm::weakrr73::State m_nbmWeakRr73;
  bool m_nbmWeakRr73LastHold {false};
  QStringList m_nbmDxcalCalls;
  QPointer<QNetworkReply> m_nbmDxcalReply;
  // IC8TEM-Claude (11/12, revisione 1.9.0): taratura ALC fermata in ogni modo (anche alla chiusura) -> Vol TX e
  // memoria del Tune di prima; cursore del Vol RX cercato una volta sola; dxcal.ics analizzato solo se cambia
  void nbmAlcCalRestoreTuneMemory ();
  void nbmAlcCalSettle (int finalAtt, int tries);
  void nbmAlcCalAbortNow ();                 // da closeEvent, prima di writeSettings
  QString m_nbmAlcCalBand;
  QVariant m_nbmAlcCalTuneMemBefore;         // non valido = la banda non aveva memoria del Tune
  QPointer<QSlider> m_nbmRxGainSlider;
  QString m_nbmDxcalCacheKey;                // giorno UTC|data di modifica|dimensione di dxcal.ics
  QStringList m_nbmDxcalCacheCalls;
  quint32 m_nbmTxLockLastOwner {0};
  bool m_nbmTxLockLastYield {false};
  qint64 m_nbmTxLockLastWarnMs {0};
  qint64 m_nbmTxLockIdleSinceMs {0};         // fine della TX in decimi monotoni (0 = TX in corso): il gruppo si libera 500 ms dopo
  void nbmCrossbandUpdateLabel ();
  void nbmSetDesiredCorrection (qint64 rx, qint64 tx);   // Doppler + correzione RX della coppia
  // IC8TEM-Claude (22/12, voce 659, IC8TEM: «qo-100 deve essere trattato come una banda»): widgets/mainwindow_satelliti.cpp,
  // regole in NbmSatBand.hpp
  QString m_nbmSatPair;                      // coppia della banda satellite in uso; vuota = quella dell'operatore
  qint64 m_nbmSatPairDial {-1};              // dial RX per cui e' stata scelta
  qint64 m_nbmSatDialSeen {-1};              // dial RX dell'ultimo giro di nbmSatTick
  int m_nbmSdrMain {-1};                     // chi riceve: 1 l'SDR, 0 la radio, -1 non ancora configurato
  bool m_nbmDuplexWas {false};               // full duplex all'ultimo giro
  int m_nbmSatSlow {0};                      // conta i decimi: la riga del satellite si guarda una volta al secondo
  nbm::SatStrip * m_nbmSatStrip {nullptr};   // riga del satellite sopra le decodifiche (widgets/NbmSatStrip.hpp)
  void nbmSatStripUpdate ();
  nbm::satband::TxPeriods m_nbmTxPeriods;    // periodi in cui ho trasmesso in full duplex
  nbm::satband::Sent m_nbmSent;              // messaggi in aria negli ultimi periodi, per riconoscere la mia eco
  nbm::satband::Band nbmSatBand () const;    // banda satellite in uso
  bool nbmFullDuplex () const;               // si riceve anche in TX: voce del menu, o banda satellite in FT8/FT4
  QString nbmSatPairWanted (qint64 rxDial) const;
  void nbmSatPairFor (qint64 rxDial);        // cambia la coppia se il dial entra o esce da una banda satellite
  void nbmCrossbandLoadPair ();
  void nbmPairCorrection (qint64 rxDial);
  qint64 nbmPairRxCorrection (qint64 rxDial) const;
  Frequency nbmRigDialFor (Frequency rxDial) const;   // dove va davvero la radio per questo dial RX
  bool nbmRadioOnUplink (qint64 rxDial) const;        // riceve l'SDR: la radio sta sulla salita
  bool nbmSplitMissing () const;                      // coppia attiva e split spento, dove serve
  bool nbmSdrMainRx (qint64 rxDial) const;   // la ricezione principale viene dall'SDR (acceso, e arriva a questo dial)
  bool nbmSdrMainRx () const;
  bool nbmSdrHears () const {return nbmSdrMainRx () && !m_nbmIfTookSdr;}   // voce 821: e in questo momento la riceve davvero
  double nbmSdrLoHz (qint64 rxDial) const;
  // IC8TEM-Claude (22/12, voce 660, IC8TEM: «introduci una nuova banda RS-44 FT4»)
  double m_nbmSdrMainLo {0.0};               // oscillatore davanti all'SDR nell'ultima configurazione
  bool nbmRs44Enabled () const;
  void nbmRs44BandName ();
  bool nbmRs44Dial (qint64 rxDial) const;
  nbm::satband::RigSetup nbmSatRigSetup (qint64 rxDial) const;
  void nbmSatRigFor (qint64 rxDial);
  // Doppler, passaggi e finestra del satellite: widgets/mainwindow_rs44.cpp
  std::shared_ptr<nbm::Rs44> m_nbmRs44;      // nasce al primo uso di RS-44
  qint64 m_nbmSatDopRx {0}, m_nbmSatDopTx {0};   // Doppler che hanno adesso il dial di ricezione e quello di trasmissione, Hz
  qint64 m_nbmSatRetryMs {0};                // ultimo nuovo invio di una correzione che la radio non ha ancora
  nbm::Rs44& nbmRs44State ();
  bool nbmRs44On () const;
  void nbmRs44Setup ();
  void nbmRs44Orbit ();
  qint64 nbmRs44PeriodMs () const;
  qint64 nbmRs44DataMs () const;
  void nbmRs44Dials (qint64 rxDial, qint64 nowMs, bool gap);
  void nbmRs44Aim (qint64 rxDial);
  void nbmRs44Audio (qint64 rxDial, qint64 nowMs, bool always);
  void nbmRs44Tick ();
  qint64 nbmPairTxCorrection () const;
  void nbmSdrDialSync ();
  bool nbmRs44AutomaticTx () const;
  void nbmRs44SkyCheck ();
  bool nbmRs44TxOk ();
  std::function<double (double)> nbmRs44TxShift () const;
  bool nbmRs44TxWave (float * wave, int samples, std::function<void (float *, float *)> const& complexWave) const;
  QString nbmRs44NextPass () const;
  QString nbmRs44DataAge () const;
  QStringList nbmRs44StripTexts (bool * warn, QString * tip);
  void nbmRs44OpenDialog ();
  void nbmSatPrepare (nbm::satband::Band);   // clic sulla pillola: tutto quello che serve prima di cambiare frequenza
  void nbmSatTick ();
  bool nbmTxPeriodOnly (DecodeOperatingContext const&) const;   // riga di un periodo in cui ho trasmesso: si vede e basta
  bool nbmTxPeriodOnly (DecodedText const&) const;
  bool nbmOwnEcho (DecodedText const&, DecodeOperatingContext const&) const;
  bool nbmOwnEcho (DecodedText const&) const;
  bool nbmOwnEcho (DecodedText const&, bool txPeriod) const;
  QString nbmEchoTag (DecodedText const&) const;
  void nbmShowEcho (DecodedText const&, QString const& band);
  void nbmCrossbandOpenDialog ();            // Strumenti › Crossband RX/TX
  // IC8TEM-Claude (9/12, QO-100, bozzetto QO100-proposta): widgets/mainwindow_qo100.cpp
  bool nbmQo100Enabled () const;
  bool nbmQo100SdrRx () const;
  bool nbmQo100ListsWanted () const;
  void nbmQo100Setup ();
  void nbmQo100Apply (bool fromSettings);
  void nbmQo100SdrConfig (QVariantMap&);
  void nbmQo100Update (QVector<float> spectrumDb, double freq0Rf, double binHz, bool found, double offsetHz,
                       double snrDb, bool locked, bool inBand, double driftApplied);
  void nbmQo100ResetDrift ();
  void nbmQo100OpenView ();
  void nbmQo100Tick ();
  void nbmQo100BuildLists ();
  void nbmQo100Lists (bool on);
  void nbmQo100Audio (ReceiveAudio const&);
  void nbmQo100SwitchMode (QString const& mode);
  void nbmQo100CompanionClicked (QString const& line, QString const& word, Qt::KeyboardModifiers, QString const& token);
  void nbmQo100Answer (QString const& line, QString const& word, Qt::KeyboardModifiers, QString const& token);
  QString nbmQo100TxLine (qint64 uplinkHz) const;
  QPointer<nbm::Qo100View> m_nbmQo100View;
  QVariantMap m_nbmQo100Status;
  qint64 m_nbmQo100LastSeenMs {0};
  qint64 m_nbmQo100SavedMs {0};
  QPointer<nbm::MshvEngine> m_nbmQo100Engine;
  QVector<short> m_nbmQo100Buf;
  qint64 m_nbmQo100Period {-1};
  QString m_nbmQo100MainMode;                // modo della lista principale (motore TX)
  QString m_nbmQo100CompMode;                // modo della lista d'ascolto (decoder di MSHV)
  bool m_nbmQo100ListsOn {false};
  QPointer<QWidget> m_nbmQo100Box;
  QPointer<DisplayText> m_nbmQo100Comp;
  QFrame * m_nbmQo100Col[2] {nullptr, nullptr};
  QLabel * m_nbmQo100Head[2] {nullptr, nullptr};
  QPointer<QBoxLayout> m_nbmQo100Host;
  int m_nbmQo100HostIndex {0};
  int m_nbmQo100HostStretch {0};
  bool m_nbmQo100RhWasHidden {false};
  QString m_nbmQo100PendingLine;
  QString m_nbmQo100PendingWord;
  Qt::KeyboardModifiers m_nbmQo100PendingMods;
  QString m_nbmQo100PendingToken;
  void nbmAlc (Transceiver::TransceiverState const&);   // R4: ALC letto, Vol TX abbassato se l'ALC lavora
  unsigned m_nbmAlc {0};
  int m_nbmPowerW {0};
  nbm::Updater * m_nbmUpdater {nullptr};
  nbm::closing::UpdateWait m_nbmUpdateWait;   // voce 696: stazione, mouse e tastiera fermi da due minuti
  int m_nbmUpdateWaitTold {0};            // voci 631 e 671: che cosa si e' detto a video che si aspetta (nbm::Updater::Wait)
  bool m_nbmUpdateLogTold {false};   // voce 585: detto nel registro che si aspetta la finestra Log QSO

  void nbmSetupUpdater ();
  void nbmSetupCollaudo ();   // IC8TEM-Claude 4/12: solo nella build di collaudo (NBM_COLLAUDO)
  QWidget * m_nbmCollaudoWin {nullptr};
  void nbmUpdaterDialog ();
  bool nbmUpdateIdle () const;      // voce 785: la stazione si puo' riavviare adesso?
  void nbmUpdateInstallNow ();
  void nbmUpdateRestart ();
  unsigned m_nbmSwr {0};
  void nbmRefreshStatusCard ();
  nbm::AlcGuard m_nbmAlcGuard;   // voce 405
  // IC8TEM-Claude (17/12, voce 457): banda della guardia ALC e quanto ha abbassato (NBM/AlcDrop/<banda> nel .ini)
  int m_nbmAlcDropSaved {-1};
  void nbmAlcSyncBand ();
  void nbmAlcSaveDrop ();
  // IC8TEM-Claude (17/12, voce 459, IC8TEM: «Cambia e spegni TX»): QSY da uno spot con la TX armata (NbmSpotQsy.hpp)
  void nbmSpotQsy (QString const& source, QString const& what, std::function<void()> apply);
  std::function<void()> m_nbmSpotPending;
  QString m_nbmSpotPendingWhat;
  QTimer * m_nbmSpotTimer {nullptr};
  qint64 m_nbmSpotPendingSinceMs {0};
  QString nbmWsprSpotLine (QStringList const& rxFields, QString const& rxLine, QColor * bg, QColor * fg, bool * strike, bool * bold);
  void nbmLevel (float db, float peakDb);   // barra di livello MS (0 dB = rumore giusto)
  // IC8TEM-Claude (9/12, voce 91, IZ0JNY): guadagno RX regolato via TCI dal livello della barretta
  void nbmTciAgcFeed (float db, float peakDb);
  nbm::tciagc::State m_nbmTciAgc;
  int m_nbmTciAgcIhsym {0};
  bool nbmIsMsMode () const;
  void nbmCqTxSyncEnabled ();   // voce 405: «Tx CQ» in grigio nei modi MS di MSHV
  // IC8TEM-Claude (19/12, voce 529, IZ8EDJ): CQ selettivo (CQ DX, CQ NA...) in FT8/FT4 fuori dal Fox, tutte le viste
  QComboBox * nbmCqDirCreate (QWidget * parent);   // la tendina, accanto a «Macro» (mainwindow_v529.cpp)
  void nbmCqDirRefresh ();      // visibile solo in FT8/FT4 senza Fox, gare, Hound
  void nbmCqDirSync ();         // la tendina mostra il CQ del Tx6 (m_CQtype)
  void nbmCqDirChosen ();       // scelta dell'operatore: m_CQtype e Tx6
  void nbmSetFt8Activity (bool on, bool ask);   // opzione FT8 Activity del mercoledi'
  QString nbmVerifyCall3 () const;
  QAction * m_nbmFt8Activity {nullptr};        // voce 112: l'unico comando FT8 Activity (guida anche il tabellone)
  QDate m_nbmFt8ActivityOffEvening;              // voce 112: serata chiusa a fine orario (non si riaccende da sola)
  bool m_nbmFt8ActivityByAuto {false};           // voce 112: acceso dall'auto-mercoledi' (non dall'operatore)
  QDateTime nbmFt8ActivityNow () const;          // voce 112: ora UTC (finta in --test-mode con NBM_FT8ACT_NOW)
  QDate nbmFt8ActivityEvening () const;          // voce 112: serata di adesso (non valida = oggi niente)
  void nbmFt8ActivityAuto (bool startup);        // voce 112: auto-mercoledi' sul comando vero
  void nbmFt8ActivityOffForEvening (QDate evening);   // voce 112: spento per la serata, senza salvare
  void nbmRunSelfTest (bool interactive);
  void nbmFirstRun ();                        // popup di primo avvio
  // IC8TEM-Claude (23/12, voce 742): decoder FT8 leggero o pieno, domanda al primo avvio sui PC lenti e dal menu
  void nbmFt8LightSetup (bool firstRunNow, bool testModeWithoutGui);
  void nbmFt8LightWindow ();
  bool nbmFt8LightOffered () const;          // voce 931: in FT8 e non ancora col decoder leggero
  nbm::ft8light::Decoder nbmFt8LightNow () const;
  void nbmImportQsosDialog (int kind);
  // IC8TEM-Claude (22/12, voce 560, IW1DQS): ADIF di un altro programma, dal menu e come proposta a chi parte senza log
  // IC8TEM-Claude (22/12, voce 517): in un thread a parte; done gira nella finestra a importazione finita (anche fallita)
  void nbmImportQsosFrom (int kind, QString const& path, std::function<void ()> done = {});   // kind: nbm::ImportKind
  void nbmLogGuardFromTail ();   // voce 512: guardie dei doppioni dalla coda del log, all'avvio
  void nbmImportNoteInterrupted (QString const& source);   // voce 627: importazione buttata via dalla chiusura
  void nbmImportTellInterrupted ();   // voce 627: detto al prossimo avvio
  void nbmImportStopAndWait ();   // voce 517: alla chiusura, l'importazione smette prima di scrivere
  void nbmOtherAdifWindow (bool proposal, QWidget * over = nullptr);
  void nbmReinitWizard ();   // #18 riconfigurazione guidata a step         // 0 QLog, 1 Log4OM, 2 ADIF   // test di collaudo automatici (log verboso)
  void nbmSyncGridColors (); // colori «quadrato/DXCC nuovo» della finestra Locatori dai colori decodifiche
  qint64 m_nbmLastRxAudioMs {0};              // ultimo blocco audio ricevuto (controllo "nessun audio")
  // IC8TEM-Claude (18/12, voce 495, generale): lo stesso, in ms dall'avvio del PC (nbm::power::uptimeMs): l'ora di
  // Windows la sposta la voce 476 e un salto avanti di 5 s sembrava audio fermo. Lo usa il controllo «nessun audio»
  qint64 m_nbmLastRxAudioMono {0};
  // IC8TEM-Claude (22/12, voce 574): ultimo blocco con un suono dentro (non tutto a zero) e con un suono piu' forte del
  // rumore della scheda (nbm::audiostall::kLoudSpan), stesso orologio
  qint64 m_nbmLastRxSoundMono {0};
  qint64 m_nbmLastRxLoudMono {0};
  // IC8TEM-Claude (9/12, voce 31): riconnessione automatica ogni 5 s, senza finestre, del CAT e della scheda audio
  nbm::Reconnect m_nbmCatReconnect;
  nbm::Reconnect m_nbmAudioReconnect;
  QString m_nbmCatLastError;                  // motivo dell'ultimo guasto CAT (riquadro Stato e registro)
  void nbmReconnectTick ();                   // chiamata dal controllo del riquadro Stato (ogni 500 ms)
  void nbmCatReconnectStart (QString const& reason);
  void nbmCatReconnectDone ();
  // IC8TEM-Claude (18/12, voce 495, IC8TEM: «Avviso dopo 5 s e riprova»): audio fermo da 5 s -> TX fermata e «Abilita TX»
  // spento; restituisce la frase per il riquadro (vuota se la TX era gia' spenta)
  QString nbmAudioStalled (qint64 silentMs);
  qint64 m_nbmAudioCheckMs {0};               // ultimo controllo «nessun audio» (buco dello standby: non conta)
  // IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): standby o ibernazione del PC
  void nbmAnomalySetup ();                    // dal costruttore: avvisi di standby, timer del risveglio, porte UDP
  void nbmPcSuspending ();                    // Windows avvisa che il PC va in standby: TX ferma
  void nbmPcResumed (char const * how);       // risveglio: «Abilita TX» spento, radio e audio riaperti
  void nbmReopenAfterResume ();
  // IC8TEM-Claude (22/12, voci 551, 571 e 593): schede audio cercate per nome, anche quella di trasmissione e quella che
  // mancava all'avvio
  QString nbmCardName (QAudio::Mode mode) const;
  bool nbmRxFromCard () const;
  bool nbmCardNumbersChanged (QAudio::Mode mode);
  void nbmResumeRxAudio ();
  QAudioDeviceInfo nbmPresentDevice (QAudio::Mode mode, bool * present);
  bool nbmReopenTxCard ();
  void nbmCheckTxCard ();                     // sparita o numeri cambiati: si cerca di nuovo (ogni 5 s e subito prima del PTT)
  bool nbmTxAboutToStart () const;
  // IC8TEM-Claude (23/12, voce 699): niente TX a vuoto o inattesa (widgets/NbmTxIdle.hpp)
  void nbmTxOffForStop (char const * why);    // Stop e apertura di un WAV
  bool nbmTxUsesCard (bool jtty) const;
  bool nbmTxCardBlocksTx ();                  // cerca la scheda; se manca la TX si spegne prima del PTT
  bool nbmRadioStuckBlocksTx ();
  bool nbmRadioStuckStopTx ();                // vero = c'era una TX da fermare
  void nbmTxCardWatchStart (bool jtty);
  void nbmTxCardWatchTick (qint64 now);
  nbm::txidle::CardWatch m_nbmTxCardWatch;
  bool m_nbmTxCardLost {false};               // scheda di trasmissione sparita o da ricercare: si cerca ogni 5 s
  bool m_nbmRxByName {false};                 // scheda in errore o assente: la prossima apertura la cerca per nome
  bool m_nbmRxClosed {false};                 // ingresso chiuso perche' la scheda non c'e'
  qint64 m_nbmTxCardCheckMs {0};
  nbm::resume::Detector m_nbmResume;
  qint64 m_nbmSuspendNoticeMs {0};            // avviso di standby gia' gestito (arriva a ogni finestra)
  nbm::power::AwakeHold m_nbmAwakeHold;       // voce 934: PC sveglio col Monitor acceso
  bool m_nbmAwake {false};
  void nbmAwakeUpdate ();
  // IC8TEM-Claude (18/12, voce 495, IC8TEM: «popup con richiesta nuove porte o ricerca altre»): porte UDP gia' usate da
  // un altro NBMODES aperto sullo stesso PC
  QList<nbm::udpports::Use> nbmUdpPortsMine () const;
  void nbmUdpPortsRegister ();                // scrive le porte di questa copia nel file comune
  QList<nbm::udpports::Use> nbmUdpPortsOthers (QStringList * names) const;   // quelle delle altre copie aperte
  void nbmUdpPortsCheck ();                   // all'avvio: popup se una porta e' gia' usata
  QSharedPointer<QLockFile> m_nbmUdpPortsLock;   // tenuto finche' la copia e' aperta
  QString m_nbmUdpPortsKey;
  // IC8TEM-Claude (16/12, voce 448, IC8TEM: «ricorda sempre l'ultima qrg usata quando ti chiudi», IU1MJS): senza
  // CAT si riparte dall'ultima QRG usata (widgets/mainwindow_v448.cpp, regola in NbmQrgNoCat.hpp)
  bool m_nbmQrgNoCatStarted {false};          // la radio e' andata online in questa sessione
  QString m_nbmQrgNoCatMode;                   // modo quando e' partita la ripresa
  void nbmQrgNoCatStart ();
  void nbmQrgNoCatApply (Frequency target, int attempt);
  void nbmQrgNoCatSave ();
  // IC8TEM-Claude (9/12, voce 55, come JTDX): decodifica lo stesso il periodo FT8/FT4 a cui mancano
  // pochi blocchi audio (fino a 6 su 52), riempiendoli di silenzio. Dati del periodo in ricezione:
  bool m_nbmEpochAligned {false};             // cominciato al cambio di periodo dell'orologio
  QString m_nbmEpochMode;                     // modo e periodo T/R con cui e' cominciato
  double m_nbmEpochTRperiod {0.0};
  qint64 m_nbmEpochPeriodIndex {-1};          // numero del periodo (ms dal 1970 / durata del periodo)
  quint64 m_nbmShortDecodedEpoch {0};         // periodo gia' decodificato con blocchi mancanti
  bool m_nbmShortPeriodDecoding {false};      // in corso: niente decodifiche anticipate ne' fase tardiva
  qint64 m_nbmDecodeClockShiftMs {0};         // orologio della decodifica riportato al periodo finito
  bool nbmTryShortPeriodDecode ();
  qint64 nbmDecodeClockMs () const;
  bool    m_nbmExitConfirmed=false;  // NBMODES-IC8TEM: chiusura gia' confermata
  bool    m_nbmExitByProgram=false;  // voce 584: Windows si spegne col popup di uscita aperto (l'operatore non ha risposto)
  bool    m_nbmExtractAtClose=false; // voce 584: estratto dell'FT8 Activity chiesto nel popup, salvato a TX ferma
  nbm::closing::ExitAtEnd m_nbmExitAtEnd;   // voce 935: «Chiudi a fine QSO»
  QStringList m_nbmExitAtEndCalls;
  bool    m_nbmExitAtEndExtract=false;
  QPointer<QDialog> m_nbmExitAtEndWindow;
  bool    m_nbmSequenceStop=false;   // lo stop in corso e' la fine del QSO, non un gesto dell'operatore
  QStringList nbmOpenQsoCalls () const;
  bool    nbmExitAtEndAllows (QString const& call) const;
  void    nbmExitAtEndArm (bool extract);
  void    nbmExitAtEndDrop (char const * why);
  void    nbmExitAtEndTick ();
  bool    m_nbmUserExit=false;       // IC8TEM-Claude (16/12, voce 413): uscita confermata dall'utente nel popup (non crash, aggiornamento, cambio configurazione, UDP)
  bool    m_txFirst;
  bool    m_tx1_enabled_preference {true};   // scelta dell'operatore (falso = Tx1 saltato): cambia solo in nbmSetTx1Wanted
  QString m_nbmTx1Mode;             // voce 658: modo e attivita' speciale dell'ultima nbmApplyTx1
  int     m_nbmTx1SpecOp {-1};
  bool    m_nbmDxClearedInTx {false};   // voce 655: DX tolto a trasmissione partita, il messaggio in aria finisce
  int     m_nbmFirstTxForce {0};   // IC8TEM-Claude (5/12, Tx1 dal clic destro): 0 = nessuna, 1 = Tx1, 2 = Tx2, solo per una scelta manuale
  QString m_nbmRr73Partner;   // IC8TEM-Claude (8/12, O1): DX (base) che ha mandato «R + locatore»: Tx4 = RR73
  QString m_nbmQsoReportFirstCall;   // IC8TEM-Claude (5/12, revisione): DX (base) del QSO aperto con «Chiama col rapporto (Tx2)»
  bool    m_auto;
  bool    m_restart;
  bool    m_generated_message_error;
  bool    m_startAnother;
  ActiveJt9Decode m_activeJt9Decode;
  Ft8MtdDecodeCoordinator m_ft8MtdDecodeCoordinator;
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  qint64 m_liveAudioTestPendingFt8FinalPeriod {-1};
  bool m_liveAudioTestAwaitFt8InputCompletion {false};
  bool m_liveAudioTestFt8InputComplete {false};
#endif

  // start ft8md
  bool    m_FT8WideDxCallSearch; 
  bool    m_skipTx1;
  bool    m_filter;
  bool    m_agcc;
  bool    m_hint;
  bool	  m_multithreadFT8; 
  bool 	  m_houndMode;
  bool    m_commonFT8b;
  bool	  m_manualDecode;   
  bool	  m_modeChanged;   
  bool    m_bMyCallStd;
  bool    m_bHisCallStd;
  bool    m_multInst;
  // end ft8md

  bool    m_saveDecoded;
  bool    m_saveAll;
  bool    m_widebandDecode;
  bool    m_call3Modified;
  bool    m_dataAvailable;
  bool    m_bDecoded;
  bool    m_noSuffix;
  bool    m_sentFirst73;
  bool	  m_tci_mod_active;
  bool    m_tci;
  bool    m_tci_audio;     // receive audio via TCI
  bool    m_tci_tx_audio;  // transmit audio via TCI
  int     m_currentMessageType;
  QString m_currentMessage;
  int     m_lastMessageType;
  QString m_lastMessageSent;
  QString m_tBlankLine;
  bool    m_bShMsgs;
  bool    m_bSWL;
  bool    m_uploadWSPRSpots;
  bool    m_grid6;
  bool    m_bTxTime;
  bool    m_bSimplex; // not using split even if it is available
  bool    m_bEchoTxOK;
  bool    m_bTransmittedEcho;
  bool    m_bEchoTxed;
  bool    m_bFastMode=false;
  bool    m_bFast9;
  bool    m_bFastDecodeCalled;
  bool    m_bDoubleClickAfterCQnnn;
  bool    m_bRefSpec;
  bool    m_bClearRefSpec;
  bool    m_bTrain;
  bool    m_bUseRef;
  bool    m_bFastDone;
  bool    m_bAltV;
  bool    m_bNoMoreFiles;
  bool    m_bDoubleClicked;
  // IC8TEM-Claude (11/12, voce 156): ultimo piano di processMessage (avviso del doppio clic che non accende la TX)
  bool m_nbmLastPlanDx {false};      // il piano ha preso il DX
  bool m_nbmLastPlanAuto {false};    // il piano chiedeva Abilita TX
  bool    m_bCallingCQ;
  bool    m_bAutoReply;
  QString m_lastloggedcall; //ft8md
  bool    m_contestModeHintShown;
  bool    m_bWarnedSplit=false;
  bool    m_bTUmsg;
  BestSPController m_bestSP;
  bool    m_bOK_to_chk=false;
  bool    m_bSentReport=false;
  bool    m_discard_decoded_hounds_this_cycle=false;     // if something changes, like frequency, discard decoded messages that may be in-flight.
  bool    m_houndVerified=false;

  SpecOp  m_specOp;
  QString m_nbmRepeatMsg;      // IC8TEM-Claude (5/12 notte): ultimo messaggio trasmesso e quante volte di fila
  int m_nbmRepeatCount {0};
  qint64 m_nbmRepeatLastMs {0};  // ora dell'ultima TX contata (solo ripetizioni di fila)
  QString m_nbmRepeatText;       // voce 520: testo della casella Tx di quella TX (per decidere lo stop prima del PTT)
  bool m_nbmRepeatLimitStop {false};   // voce 520: lo stop in corso viene dal limite di ripetizioni (solo per il registro)
  void nbmRepeatReset () {m_nbmRepeatMsg.clear (); m_nbmRepeatCount = 0; m_nbmRepeatLastMs = 0; m_nbmRepeatText.clear ();}
  void nbmRepeatLimitStop (QString const& message, int repeats);
  // IC8TEM-Claude (6/12, voce 9b): QSO random nei modi MS, rinuncia dopo N minuti senza ping del corrispondente
  QString m_nbmMsQsoCall;        // nominativo del QSO in corso (base)
  qint64 m_nbmMsQsoStartMs {0};  // prima TX verso di lui
  QString m_nbmMsHeardCall;      // ultimo corrispondente sentito e quando
  qint64 m_nbmMsHeardMs {0};
  void nbmRepeatNoteDecode (QString const& message);
  // IC8TEM-Claude (11/12, voci 250-251, da JTDX rc9): DX non decodificato per N periodi, pausa se il DX lavora un altro,
  // CQ direzionali non per me (regole in widgets/NbmJtdxSeq.hpp)
  nbm::jtdxseq::HeardState m_nbmDxHeard;
  nbm::jtdxseq::BusyState m_nbmDxBusy;
  qint64 m_nbmDxBusyLoggedMs {0};
  // IC8TEM-Claude (11/12, revisione 1.9.0): un periodo di TX saltato per la voce 251 non e' una chiamata (Caccia,
  // Ricercati, timer del W&P): ultima partenza vera della TX, ultima pausa e periodo dell'ultima pausa
  qint64 m_nbmLastTxStartMs {0};
  qint64 m_nbmDxBusyHeldMs {0};
  qint64 m_nbmDxBusyHeldPeriod {-1};
  bool nbmTxHeldByDxBusy (qint64 nowMs) const;
  void nbmJtdxSeqNoteDecode (QString const& message, QString const& periodKey);
  bool nbmDirectedCqNotForMe (QString const& message, bool log = true);

  static constexpr QsoProgress CALLING {QsoProgress::Calling};
  static constexpr QsoProgress REPLYING {QsoProgress::Replying};
  static constexpr QsoProgress REPORT {QsoProgress::Report};
  static constexpr QsoProgress ROGER_REPORT {QsoProgress::RogerReport};
  static constexpr QsoProgress ROGERS {QsoProgress::Rogers};
  static constexpr QsoProgress SIGNOFF {QsoProgress::Signoff};
  QsoProgress m_QSOProgress;

  enum {CALL, GRID, DXCC, MULT};

  int			m_ihsym;
  int			m_nzap;
  int			m_npts8;
  float		m_px;
  float   m_pxmax;
  float		m_df3;
  int			m_iptt0;
  bool		m_btxok0;
  int			m_nsendingsh;
  double	m_onAirFreq0;
  bool		m_first_error;

  char    m_msg[100][80];

  // labels in status bar
  QLabel tx_status_label;
  bool m_radioModeStatusVisible {false};
  bool m_pendingRigTune {false};
  bool m_tx_inhibited {false};
  QLabel config_label;
  QLabel mode_label;
  QLabel last_tx_label;
  QLabel auto_tx_label;
  QLabel band_hopping_label;
  QLabel swr_label;
  QLabel ndecodes_label;
  QProgressBar progressBar;
  QLabel watchdog_label;
  QLabel * m_txFrequencyLabel {};
  QLabel * m_frequencyToleranceLabel {};
  QLabel * m_rxFrequencyLabel {};
  QLabel * m_reportLabel {};
  QLabel * m_trPeriodLabel {};
  QLabel * m_submodeLabel {};
  QLabel * m_maxDriftLabel {};
  QHBoxLayout * m_frequencyToleranceRow {};
  QHBoxLayout * m_modeCheckboxRow {};
  WavLoadCoordinator m_wav_load_coordinator;
  QFutureWatcher<FastDecodeResult> watcher3;
  bool m_fastDecodePending = false;
  ReferenceSpectrumInput m_referenceInput;
  ReceiveAudioConsumer m_receiveConsumer;
  QQueue<ReceiveAudio> m_receiveQueue;
  ReceiveAudio m_activeReceiveAudio;
  bool m_receivingAudio = false;
  QFutureSynchronizer<QString> m_saveWAVSynchronizer;
  QFutureWatcher<QString> m_saveWAVWatcher;

  NonInheritingProcess p1;
  NonInheritingProcess p3;

  QProcess p2;
  QProcess p4;

  WSPRNet *wsprNet;

  QTimer m_guiTimer;
  QTimer stopWRTimer;               //Wait & Reply
  QTimer stopWCTimer;               //Wait & Call
  QTimer m_pounceSelectionTimer;
  struct WaitRetryContext
  {
    QString call;
    QString mode;
    QString band;
    double period {0};
    QDateTime receivedPeriod;
    quint64 generation {0};
    bool acknowledgeReply {true};
  };
  enum class WaitCallTimeoutOwner {None, WaitAndCall, Pounce};
  WaitCallTimeoutOwner m_waitCallTimeoutOwner {WaitCallTimeoutOwner::None};
  std::optional<WaitRetryContext> m_waitReplyAttempt;
  std::optional<WaitRetryContext> m_waitCallAttempt;
  quint64 m_waitRetryGeneration {0};
  QTimer ptt1Timer;                 //StartTx delay
  QTimer ptt0Timer;                 //StopTx delay
  QTimer logQSOTimer;
  QTimer m_repeatDeadline;
  bool m_processingLogRequests {false};
  std::shared_ptr<QsoCompletion> m_qsoCompletion;
  std::deque<QsoLogRequest> m_pendingLogQsos;
  std::optional<QsoLogRequest> m_openLogQso;
  QTimer killFileTimer;
  QTimer tuneButtonTimer;
  QTimer rigTuneTimer;
  QTimer uploadTimer;
  QTimer tuneATU_Timer;
  FootswitchInput m_footswitch;
  bool m_footswitchTune {false}; // current Tune was started by the footswitch
  int m_footswitchRetries {0};
  bool m_footswitchPowerBypass {false}; // Tune power memory untouched by footswitch TX
  QTimer m_footswitchLimitTimer;        // upper limit on one footswitch transmission
  bool m_footswitchLimitReached {false}; // limit message showing until release
  bool m_footswitchPortReleased {false}; // stopped so Settings could test CAT/PTT on its port
  static int constexpr footswitch_tx_limit_ms {3 * 60 * 1000};
  QTimer TxAgainTimer;
  QTimer minuteTimer;
  QTimer splashTimer;
  QTimer p1Timer;
  QTimer m_jttyTxWatchdog;
  QTimer m_jttyEnqueueWatchdog;
  QTimer m_refSpecTimer;
  AutoRespondSelectionLatch m_autoRespondSelectionLatch;
  AutoRespondScores m_autoRespondScores;
  AutoRespondPeriodState m_autoRespondPeriodState;
  int m_refSpecSecondsRemaining = 0;

  QString m_path;
  QString m_baseCall;
  QString m_hisCall;
  QString m_hisGrid;
  QString m_lastStatusFileText;   // voce 134: ultima riga scritta nei file di stato
  int m_jttyHisCallSnr = -10;  // SNR of the decode selected as DX call, for %R; cleared when the DX call changes
  Jtty::MacroLibrary m_jttyMacros;
  Jtty::EnterStep m_jttyEnterStep {Jtty::EnterStep::Idle};
  QString m_appDir;
  QString m_cqStr;
  QString m_palette;
  QString m_dateTime;
  QString m_mode;
  QString m_fnameWE;            // save path without extension
  QString m_rpt;
  QString m_nextRpt;
  QString m_rptSent;
  QString m_rptRcvd;
  nbm::txswitch::ReportOwner m_nbmRptOwner;   // voce 674: di chi sono m_rptSent e m_rptRcvd
  QString m_qsoStart;
  QString m_qsoStop;
  QStringList m_cmndP1;
  QString m_msgSent0;
  QString m_calls;
  QString m_CQtype;
  QString m_houndCallers;        //Sorted list of Hound callers
  QString m_fm1;
  QString m_xSent;               //Contest exchange sent
  QMetaObject::Connection m_statusWarningConnection;
  QString m_statusBarStyleBeforeWarning;
  QString m_xRcvd;               //Contest exchange received
  QString m_currentBandPeriod;
  QString m_nextCall;
  QString m_nextGrid;
  QString m_fileDateTime;
  QString m_inQSOwith;
  QString m_deCall;
  QString m_deGrid;
  QString m_freeTextMsg;
  QString m_freeTextMsg0;
  std::array<QString, MaxActiveStationRows> m_ready2call;
  std::array<QString, MaxQ65PileupCallers> m_callers;
  // Q65 Pileup mode: selected DX call whose last Tx was copied by a decode.
  // The value is consumed by the next matching Q65 Tx message.
  QString m_q65PileupCopiedLastRxCall;
  // Q65 Pileup mode: callers whose latest decode carried the copied flag ('#'); a standing display annotation, cleared only on leaving the Pileup context, not per decode pass.
  QSet<QString> m_q65PileupCopiedCallers;

  QSet<QString> m_pfx;
  QSet<QString> m_sfx;

  struct FoxQSO       //Everything we need to know about QSOs in progress (or recently logged).
  {
    QString grid;       //Hound's declared locator
    QString sent;       //Report sent to Hound
    QString rcvd;       //Report received from Hound
    qint32  ncall;      //Number of times report sent to Hound
    qint32  nRR73;      //Number of times RR73 sent to Hound
    qint32  tFoxRrpt;   //m_tFoxTx (Fox Tx cycle counter) when R+rpt was received from Hound
    qint32  tFoxTxRR73; //m_tFoxTx when RR73 was sent to Hound
  };

  QMap<QString,FoxQSO> m_foxQSO;       //Key = HoundCall, value = parameters for QSO in progress
  QMap<QString,QString> m_loggedByFox; //Key = HoundCall, value = logged band
  QMap<QString,qint32> m_annotated_callsigns;  //Key = HoundCall, value = provided by api call


  struct ActiveCall
  {
    QString grid4;
    QString bands;
    qint32 az;
    qint32 points;
  };
  QMap<QString,ActiveCall> m_activeCall;   //Key = callsign, value = grid4, az, points for ARRL_DIGI

  struct EMECall
  {
    QString grid4;
    double frx;
    double fsked;
    qint32 nsnr;
    QDateTime lastHeard;
    bool worked;
    bool ready2call;
    QString submode;
  };
  QMap<QString,EMECall> m_EMECall;

  DecodedGridHistory m_decodedGridHistory;

  struct RecentCall
  {
    qint64 dialFreq;
    qint32 audioFreq;
    qint32 snr;
    qint32 decodeTime;
    bool   txEven;
    bool   ready2call;
  };
  QMap<QString,RecentCall> m_recentCall;   //Key = callsign, value = snr, dialFreq, audioFreq, decodeTime
  struct ARRL_logged
  {
    QDateTime time;
    QString band;
    qint32 points;
  };
  QList<ARRL_logged> m_arrl_log;

  QQueue<QString> m_houndQueue;        //Selected Hounds available for starting a QSO
  QQueue<QString> m_foxQSOinProgress;  //QSOs in progress: Fox has sent a report

  QDateTime m_dateTimeQSOOn;
  QDateTime m_dateTimeLastTX;
  QDateTime m_dateTimeSentTx3;
  QDateTime m_dateTimeRcvdRR73;
  QDateTime m_dateTimeSeqStart;        //Nominal start time of Rx sequence about to be decoded

  std::unique_ptr<DecoderBackend> m_decoderBackend;
  QString m_QSOText;
  unsigned m_downSampleFactor;
  QThread::Priority m_audioThreadPriority;
  bool m_splitMode;
  bool m_monitoring=false;
  bool m_echoRunning=false;
  bool m_tx_when_ready;
  bool m_transmitting;
  bool m_tune;
  bool m_tx_watchdog;           // true when watchdog triggered
  TxEvidence::TxPlaybackDiagnostics m_txPlaybackDiagnostics;
  TxEvidence::TxSessionId m_txEvidenceSession;
  TxEvidence::TxSessionId m_txEvidenceSourceSession;
  TxEvidence::TxGeneration m_txEvidenceGeneration;
  TxEvidence::TxStopReason m_pendingTxStopReason {TxEvidence::TxStopReason::NormalEnd};
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  qint64 m_liveAudioTestFt8StartWindowOpenMs {-1};
  qint64 m_liveAudioTestFt8StartWindowCloseMs {-1};
  qint64 m_liveAudioTestFt8StartSessionId {-1};
  qint64 m_liveAudioTestFt8StartGeneration {-1};
#endif
  JttyTxLifecycle m_jttyTxLifecycle;
  JttyTxLifecycle::StopContext m_delayedJttyStopContext;
  struct PendingJttyMessage
  {
    TxAudioQueueEpoch epoch;
    qint64 enqueueId;
    qint64 requestId;
    qint64 sampleCount;
    QString message;
    bool newSession;
  };
  QVector<PendingJttyMessage> m_pendingJttyMessages;
  Jtty::TransmitQueue m_jttyTransmitQueue;
  TxAudioQueueProgress m_jttyQueueProgress;
  bool m_feedingJttyTransmitQueue {false};
  // The over being echoed into the QSO Frequency pane, frame by frame.
  Jtty::TransmitEcho m_jttyTxEcho;
  std::shared_ptr<JttyReceiveLine> m_jttyTxEchoLine;
  QDateTime m_jttyTxEchoStart;
  Jtty::TransmitHistory m_jttyTxHistory;
  bool m_jttyRecalling {false};
  int m_jttyFontZoom {0};   // points added to the Decoded Text Font in JTTY
  // Most recently started segment was filler; drives the Diddle/Tx label.
  bool m_jttyDiddling {false};
  QString m_jttyQueueNotice;
  bool m_jttyLiveEntryArmed {false};
  bool m_guardingJttyLiveEntryLock {false};
  bool m_jttyOverPrefixed {false};    // IC8TEM-Claude (20/12, voce 544): da WSJT-X 15de7da; this over's text already got the MyCall prefix
  int m_jttyLiveEntryCommitted {0};   // Tx_Message chars already sent/queued; locked against edits.
  QString m_jttyLiveEntryLockedText;  // cached committed prefix, to detect edits that touch it
  struct PendingLiveEntryCommit { qint64 requestId; int start, end; int totalFrames {0}; };
  // Committed spans not yet confirmed fully transmitted; drives progressive sent/queued coloring and reject-triggered unlocking.
  QVector<PendingLiveEntryCommit> m_jttyLiveEntryPending;
  // Frames from commits that have fully drained since the box was last cleared; the frame-count label adds this to still-pending progress.
  int m_jttyLiveEntryFramesSent {0};
  // Unbroken diddle frames since text last went out; bounds an over the
  // operator has walked away from.
  int m_jttyDiddleFrames {0};
  // Requests whose audio had started when a halt cancelled them. Their text
  // stays committed: it was heard, so reopening it would send it twice.
  QSet<qint64> m_jttyRequestsOnAir;
  // Releases a trailing unterminated word once typing pauses.
  QTimer m_jttyAutoAdvanceIdleTimer;
  qint64 m_jttyTxRequestId;
  qint64 m_jttyEnqueueId;
#ifdef WIN32
  Jtty::N1mmOutput m_mmttyJttyOutput;
  struct PendingMmttyJttyMessage
  {
    qint64 requestId;
    QString message;
    QVector<int> tones;
    bool literal {false};
  };
  QVector<PendingMmttyJttyMessage> m_pendingMmttyJttyMessages;
  Jtty::MmttyHandoff m_mmttyHandoff;
  QTimer m_mmttyHandoffWatchdog;
  bool m_preserveMmttyOutputDuringStop {false};
#endif
  bool m_block_pwr_tooltip;
  bool m_PwrBandSetOK;
  bool m_bDisplayedOnce;
  double m_toneSpacing;
  MessageClient * m_messageClient;
  PSKReporter m_psk_Reporter;
  DisplayManual m_manual;
  QHash<QString, QVariant> m_pwrBandTxMemory; // Remembers power level by band
  QHash<QString, QVariant> m_pwrBandTuneMemory; // Remembers power level by band for tuning
  QVector<double> m_phaseEqCoefficients;
  bool m_block_udp_status_updates;
  bool m_useDarkStyle;

  //---------------------------------------------------- private functions
  void readSettings();
  void configureModeControlsLayout();
  void updateModeControlsLayout();
  void applyApplicationStyle(QFont const&, bool dark);
  void setTrPeriodVisible(bool);
  void set_application_font (QFont const&);
  void updateMainWindowControlSizes();
  void updateFrequencyToleranceRowAlignment();
  void setDecodedTextFont (QFont const&);
  void writeSettings();
  void createStatusBar();
  void handleTxInhibitStatus (bool supported, bool inhibited, QString const& holder,
                              quint32 hold_rx, quint32 release_rx,
                              quint32 expiries, quint32 invalid);
  void startTxAudioAfterPttDelay ();
  void updateRigMeters (Transceiver::TransceiverState const&);
  bool stopForHighSWR (Transceiver::TransceiverState const&, bool fresh = true);   // fresh: voce 184
  void showHighSWRWarning (unsigned swr);
  void updateStatusBar();
  void updateMainWindowAccessibility();
  void registerMainWindowFocusControls();
  std::array<QRadioButton *, 6> txNextButtons() const;
  std::array<QWidget *, 13> focusIndicatorWidgets() const;
  void showMainWindowFocusIndicator(QWidget *widget);
  void hideMainWindowFocusIndicators();
  void updateTxNextFocusPolicies();
  void updateTxFirstEnabledState();
  void setTxFirstModeEnabled(bool enabled);
  bool switchTxNextMessage(QKeyEvent const *key_event);
  bool switchMainWindowTab(QKeyEvent const *key_event);
  void genStdMsgs(QString rpt, bool unconditional = false);
  void genStdMsgsForSelection(QString const& rpt, bool unconditional = false);
  void selectTxNextMessage(int n);
  void genCQMsg();
  // IC8TEM-Claude (16/12, voce 427): macro Tx1-Tx7 come MSHV nelle righe Tx (mainwindow_txmacros.cpp)
  int nbmTxMacroActivity () const;
  QLineEdit * nbmTxLine (int line) const;
  void nbmApplyTxMacros (QString const& rpt);   // Tx1..Tx5, alla fine di genStdMsgs
  void nbmApplyCqMacros ();                     // Tx6, alla fine di genCQMsg
  void nbmRefreshTxMacroMarks ();
  QString nbmTxMacroWhy (int line) const;
  bool nbmTxMacrosConfirm ();                   // prima di accendere la TX: righe fuori formato
  QString nbmTxMacroGuard (int line, QString const& text);   // al momento della TX
  QString m_nbmMacroStd[7];                     // 1..6: il messaggio di serie al posto di quello fuori formato
  QString m_nbmMacroBad[7];                     // 1..6: messaggio fuori formato messo da una macro
  int m_nbmMacroWhy[7] {};
  QSet<QString> m_nbmMacroConfirmed;            // fuori formato gia' confermati dall'operatore
  void clearDX ();
  void lookup();
  QString expandTxMacros(QString const& message) const;
  void ba2msg(QByteArray ba, char* message);
  void msgtype(QString t, QLineEdit* tx);
  void show_generated_message_error ();
  void clear_generated_message_error ();
  void update_generated_message_error ();
  void stub();
  void statusChanged();
  void writeStatusFiles ();   // voce 134: wsjtx_status.txt e nbmodes_status.txt
  void fixStop();
  void finishReferenceSpectrumMeasurement(bool notify);
  void updateReferenceSpectrumCountdown();
  bool shortList(QString callsign) const;
  void transmit (double snr = 99.);
  void rigFailure (QString const& reason);
  void pskSetLocal (QString const& rx_band);
  void pskPost(DecodedText const& decodedtext);
  void nbmLiveCqPost (DecodedText const&, DecodeOperatingContext const&);   // voce 811
  void pskPost(DecodedText const& decodedtext,
               DecodeOperatingContext const& context);
  void displayDialFrequency ();
  Frequency displayedDialFrequency () const;
  QString operatingBand () const;
  QString operatingBandName () const;
  QString nominalRxBand () const;
  QString processedOperatingBand () const;
  OperatingBand::Context operatingBandContext () const;
  void applyOperatingBandPlan (OperatingBand::Plan const&, OperatingBand::State const&,
                               OperatingBand::Context const&);
  void updateBandEditor (bool force = false);
  void synchronizeOperatingBandState (FrequencyChangeIntent = FrequencyChangeIntent::Observation);
  void completeBandReportingTransition (quint64 identity);
  void transmitDisplay (bool);
  void handleDecodeSelection(QString const& line, Qt::KeyboardModifiers modifiers,
                             DecodedMessageReaction::SelectionOrigin selection_origin,
                             QString const& clicked_token);
  void processMessage(DecodedText const& message, Qt::KeyboardModifiers modifiers,
                      DecodedMessageReaction::SelectionOrigin selection_origin);
  void processSyntheticMessage(DecodedText const& message);
  void processSyntheticMessage(DecodedText const& message,
                               DecodedMessageReaction::SelectionOrigin origin);
  DecodedMessageReaction::QsoReactionSnapshot qsoReactionSnapshot(
    Qt::KeyboardModifiers modifiers = Qt::NoModifier) const;
  DecodedMessageReaction::QsoReactionSnapshot qsoReactionSnapshot(
    Qt::KeyboardModifiers modifiers,
    DecodedMessageReaction::SelectionOrigin selection_origin) const;
  bool applyQsoReactionPlan(DecodedMessageReaction::QsoReactionPlan const& plan,
                            DecodedText const& message, bool * block_right_display = nullptr);
  bool applyQsoReactionEffect(DecodedMessageReaction::QsoReactionEffect const& effect,
                              DecodedText const& message, bool * block_right_display);
  void startWaitRetry (bool reply, int milliseconds, QDateTime const& receivedPeriod,
                       bool acknowledge = true,
                       WaitCallTimeoutOwner owner = WaitCallTimeoutOwner::WaitAndCall);
  void cancelWaitRetry (bool reply);
  void dispatchWaitRetryTimeout (bool reply, quint64 generation);
  void acknowledgeWaitReply (DecodedText const&, QDateTime const&);
  void invalidateWaitRetries ();
  void showContestHint(DecodedMessageReaction::ContestHint hint);
  void refreshQsoPane(DecodedText const& message);
  void replyToCQ (QTime, qint32 snr, float delta_time, quint32 delta_frequency, QString const& mode, QString const& message_text, bool low_confidence, quint8 modifiers);
  void locationChange(QString const& location);
  void replayDecodes ();
  void postDecode (bool is_new, QString const& message, bool doubtful = false);
  void postWSPRDecode (bool is_new, QStringList message_parts);
  void enable_DXCC_entity (bool on);
  void switch_mode (Mode);
  bool hasMsk144BaseFrequency () const {return m_msk144basefreq > 0;}
  BeaconTx::RoundRobinPolicy beaconRoundRobinPolicy () const;
  BeaconTx::RoundRobinPolicy configuredRoundRobinPolicy () const;
  void enterBeaconMode ();
  void processBeaconActions (BeaconTx::Controller::Actions actions);
  BeaconTx::ScheduleProposal beaconScheduleProposal ();
  bool applyBeaconBandChange (BeaconTx::HoppingProposal const& proposal);
  void freqCalStep();
  RigFrequencyChangePolicy::Activity rigFrequencyActivity () const;
  RigFrequencyChangePolicy::Decision rigFrequencyChangeDecision (
    RigFrequencyChangePolicy::ChangeKind) const;
  bool nominalFrequencyChangeAllowed (FrequencyRequestOrigin);
  bool requestNominalFrequencyChange (Frequency, FrequencyRequestOrigin);
  bool tryRequestNominalFrequencyChange (Frequency, FrequencyRequestOrigin, bool monitoring);
  bool dispatchNominalFrequency (RigFrequency::Request const&, FrequencyRequestOrigin, bool monitoring);
  bool m_frequencyRetryRequested = false;
  bool requestBandChange (Frequency, FrequencyRequestOrigin);
  bool workingFrequencyAt (int row, Frequency&) const;
  Frequency listSelectionDial (Frequency entry) const;
  FrequencyList_v2_101::const_iterator calibrationEntryForDial (Frequency dial) const;
  bool requestBandButtonFrequency (Frequency lookup_frequency, Frequency fallback_frequency,
                                   double msk144_tr_period = 0.);
  bool requestAlternateBandFrequency (Frequency);
  bool reapplyCurrentRigFrequencyCorrection ();
  void restoreOperatingBandSelection ();
  void WSPR_history(Frequency dialFreq, int ndecodes);
  QString beacon_start_time (int n = 0);
  QString WSPR_message();
  void fast_config(bool b);
  void CQTxFreq();
  void useNextCall();
  void abortQSO();
  void updateRate();
  void write_all(QString txRx, QString message,
                 DecodeOperatingContext const * context = nullptr);

  void hound_reply (int foxFrequency);
  bool nbmHoundLine (DecodedText const& line, DecodedText const& shown, bool late);   // voce 683
  QString sortHoundCalls(QString t, int isort, int max_dB);
  void read_wav_file (QString const& fname);
  void wav_file_loaded ();
  void update_wav_file_actions ();
  void finishDecodeUi ();
  bool subProcessFailed (QString const& program, QStringList const& processArguments,
                         int exit_code, QProcess::ExitStatus, QByteArray const& standardError);
  void subProcessError (QString const& program, QStringList const& processArguments,
                        QString const& detail);
  void statusUpdate () const;
  void update_watchdog_label ();
  bool normalWatchdogWarningActive () const;
  bool isHoundOperation () const;
  bool isSuperHoundOperation () const;
  void updateHoundVerificationStyle ();
  void invalidate_frequencies_filter ();
  void on_the_minute ();
  // IC8TEM-Claude (18/12, voce 497): comportamenti anomali, terzo giro (widgets/mainwindow_v497.cpp)
  void nbmV497Minute ();                                           // ogni minuto, da on_the_minute
  void nbmV497Tip (QString const& text, QWidget * anchor = nullptr); // avviso leggero: barra e fumetto
  void nbmMemGuardCheck ();                                        // x86 oltre 1,5 GB: «Libera e avvisa»
  nbm::memguard::Guard m_nbmMemGuard;
  bool nbmRigModeFix ();                                           // modo sbagliato: «Rimetto io il modo giusto»
  void nbmModeClickRigMode ();                                     // voce 842: clic su un modo, la radio torna in USB/DATA
  void nbmRigModeRestoreAfterTx (int tries);                       // modo rimandato a PTT abbassato
  bool nbmRigBusy () const;                                        // TX in corso, in partenza o in chiusura
  QVector<qint64> m_nbmRigModeAttempts;                            // tentativi (ms), al massimo 2 in 10 minuti
  void nbmAllTxtMonthly (QDateTime const& lineUtc);                                        // ALL.TXT -> ALL-AAAA-MM.TXT a inizio mese
  int m_nbmAllTxtMonth {0};                                        // mese (anno*12+mese, UTC) gia' controllato
  qint64 m_nbmAllTxtRetryMs {0};                                   // ultimo tentativo (dopo un rifiuto: 60 s)
  void nbmQsoDuplicateCheck (QString const& call, QString const& band, QString const& mode);   // QSO doppio
  void add_child_to_event_filter (QObject *);
  void remove_child_from_event_filter (QObject *);
  void setup_status_bar (bool vhf);
  void tx_watchdog (bool triggered);
  enum class ModeUiControl
  {
    TxFirst,
    TxFrequency,
    RxFrequency,
    FrequencyTolerance,
    Report,
    TrPeriod,
    CqTxFrequency,
    ShortMessages,
    Fast9,
    AutoSequence,
    Tx6,
    CopyRxToTx,
    CopyTxToRx,
    HoldTxFrequency,
    Submode,
    Sync,
    WsprControls,
    ClearAverage,
    DecodeDepth,
    IncludeAveraging,
    IncludeCorrelation,
    EchoGraph,
    Swl,
    ApFt8,
    ApJt65,
    ApDxCall,
    Respond,
    Measure,
    FreqCalRange,
    DxpedLabel,
    RxAll,
    CqOnly,
    Fst4wTrPeriod,
    LowFrequency,
    HighFrequency,
    AutoClearAverage,
    MaxDrift,
    FoxQueueTab
  };
  using ModeUiState = std::initializer_list<ModeUiControl>;
  void applyModeUiState(ModeUiState);
  QChar current_submode () const; // returns QChar {0} if submode is not appropriate
  void write_transmit_entry (QString const& file_name);
  void selectHound(QString t, bool bTopQueue);
  void removeHoundFromCallingList(QString callsign);
  void houndCallers();
  void updateFoxQSOsInProgressDisplay();
  void foxRxSequencer(QString msg, QString houndCall, QString rptRcvd);
  bool foxTxSequencer();
  void foxGenWaveform(int i,QString fm);
  void writeFoxQSO (QString const& msg);
  void update_foxLogWindow_rate();
  DecodePublishResult publishDecodeRequest(
      bool copySamples,
      Ft8MtdDecodeCoordinator::Stage ft8Stage = Ft8MtdDecodeCoordinator::Stage::None,
      qint64 ft8Period = -1);
  DecodePublishResult publishPendingFt8Decode ();
  void decode (Ft8MtdDecodeCoordinator::Stage stage, qint64 ft8Period = -1);
  qint64 currentFt8DecodePeriod () const;
  void beginDecoderInput ();
  bool usesFt8MtdFinal () const;
  int configuredFt8MtdEarlyStageCount () const;
  std::unique_ptr<Ft8MtdDecodeCoordinator::PendingMtdDecode>
    capturePendingFt8MtdDecode (qint64 period);
  void cancelPendingFt8Decode (QString const& reason);
  void reportFt8BackpressureDecision (
      Ft8MtdDecodeCoordinator::Decision const& decision, qint64 period);
  void reportFt8BackpressureRecovery (qint64 period);
  void emitFt8DecoderInvocation (decoder_params_t const& params) const;
  bool handleDecoderOutput(DecoderBackend::Output const& output,
                           bool& decodeCompleted);
  void handleDecoderFailure(DecoderBackend::Failure const& failure);
  DecodeOperatingContext currentDecodeOperatingContext() const;
  bool decodeOperatingContextMatchesCurrent(
      DecodeOperatingContext const& context) const;
  bool pendingFt8DecodeOperatingContextMatchesCurrent(
      DecodeOperatingContext const& context) const;
  bool activeDecodeOperatingContextMatchesCurrent() const;
  void failDecoderStartup(QString const& reason);
  void nbmDecoderLostStopTx ();   // IC8TEM-Claude (22/12, voce 604): decoder fuori uso, TX ferma (widgets/mainwindow_v496.cpp)
  bool m_nbmDecoderLost {false};  // voce 604: da li' alla chiusura niente riaccende la TX (canEnableAutoTx, setTuneEnabled)
  // IC8TEM-Claude (22/12, voce 651): messaggi di guasto che bloccano la finestra (NbmTxMessage.hpp, mainwindow_v496.cpp)
  void nbmMessageStopTx (QString const& title);
  bool nbmTxOnOrStarting () const;
  bool nbmTxHeldByMessage () const;
  int m_nbmTxMessages {0};        // quanti ne sono aperti: finche' ce n'e' uno la TX non si accende
  // terza revisione: anche senza messaggio. Un guasto o lo standby ha spento la TX: finche' l'operatore non la riaccende
  // tacciono l'Aggancio, Wait & Reply, lo Sprint NCCC, l'Hound e i Reply via UDP
  void nbmFaultTxHold ();
  void nbmFaultTxHoldEnd ();
  // IC8TEM-Claude (23/12, voce 698): un file che NBMODES scrive da solo non si scrive: riquadro rosso, la TX continua
  void nbmFileProblem (QString const& file, QString const& title, QString const& text);
  void nbmFileOk (QString const& file);
  nbm::FileAlerts m_nbmFileAlerts;
  void nbmFaultTxHeldNote (char const * what);
  bool m_nbmFaultTxHeld {false};
  // IC8TEM-Claude (31/12, voce 927): limite alla TX senza operatore (NbmAwayLimit.hpp, mainwindow_v927.cpp)
  void nbmAwayTick (qint64 now);
  bool nbmAwayInQso () const;
  void nbmAwayStop (int minutes);
  bool nbmAwayRefuses ();
  nbm::away::Guard m_nbmAway;
  QPointer<QObject> m_nbmAwayProbe;   // c'e' solo a limite acceso
  bool m_nbmAwayHeld {false};         // la TX l'ha spenta il limite: solo per dirlo
  bool beginDecode(
      DecodeOwner owner, decoder_params_t const * diagnosticParams = nullptr,
      DecodeOperatingContext const * diagnosticContext = nullptr);
  void endDecode(DecodeOwner owner,
                 DecodeEndState state = DecodeEndState::Completed);
  void updateDecodeControls();
  bool usesJt9Process() const;
  void abortJt9Transaction();
  void recoverDecoderAtBoundary(QString const& reason, bool manual);
  void requestDecoderRestart(QString const& reason);
  qint64 decoderDiagnosticElapsedMs() const;
  qint64 decoderDiagnosticIdleMs() const;
  qint64 decoderRequestDeadlineMs() const;
  bool decoderRequestDeadlineExpired() const;
  void beginDecoderDiagnostic(
      decoder_params_t const * params = nullptr,
      DecodeOperatingContext const * context = nullptr);
  void markDecoderProgress();
  void logDecoderBusyRequest(QString const& reason);
  void logDecoderProgress();
  void logDecoderAbnormalClear(QString const& reason);
  void finishDecoderDiagnostic();
  void clearHungDecoderStatus(QString const& reason);
  void nbmV496Setup ();   // IC8TEM-Claude (18/12, voce 496): collegamenti all'avvio (widgets/mainwindow_v496.cpp)
  void nbmV526Setup ();   // IC8TEM-Claude (20/12, voce 526): menu e Impostazioni allineati (widgets/mainwindow_v526.cpp)
  void nbmFreqListLook ();   // voce 854
  void nbmV526Apply (QStringList const& keys);   // voce 526: dopo l'OK, chiavi NBM/ cambiate nelle linguette
  // IC8TEM-Claude (18/12, voce 496, IC8TEM: «Riavvio da solo»): decoder uscito da solo (widgets/mainwindow_v496.cpp)
  void nbmDecoderExited (DecoderBackend::Failure const& failure);
  void nbmDecoderExitRestart (int tries);
  void nbmDecoderExitWav ();
  bool nbmDecoderReplacementFailed (DecoderBackend::Failure const& failure);
  // IC8TEM-Claude (1/1/2027, voce 929): finite le riprove NBMODES resta aperto, senza decoder e con la TX ferma
  void nbmDecoderStaysDown (DecoderBackend::Failure const& failure, bool withBox);
  void nbmDecoderDownBox (QString const& detail);
  void nbmDecoderRetry ();
  bool nbmDecoderRetryOffered () const {return m_nbmDecoderDown && !m_nbmDecExitPending;}
  bool m_nbmDecoderDown {false};              // finche' il decoder non e' di nuovo pronto la TX non si accende (in MSK144 si')
  QPointer<QMessageBox> m_nbmDecoderDownBox;
  // IC8TEM-Claude (18/12, voce 496 pezzo 4, IC8TEM: «Spiego cosa fare»): decoder che manca (antivirus)
  bool nbmDecoderFileMissing (DecoderBackend::Failure const& failure);
  bool nbmDecoderStartRefused (DecoderBackend::Failure const& failure) const;   // IC8TEM-Claude (22/12, voce 551)
  bool nbmDecoderMissingPopup (QString const& file, bool retry);
  bool nbmProcessFileMissing (QString const& program);
  QString nbmMissingDllText (QString const& exe, int exitCode) const;
  // IC8TEM-Claude (31/12, voce 928): decoder WSPR guasto o mancante, NBMODES resta aperto (mainwindow_v928.cpp)
  void nbmWsprdDone (bool startError, int exitCode, bool crashed);
  void nbmWsprdTick (qint64 now);
  void nbmWsprdAlert (bool txStopped);
  nbm::wsprdfault::Series m_nbmWsprdSeries;
  qint64 m_nbmWsprdStartMs {0};           // partenza dell'ultima decodifica
  QString m_nbmWsprdWhy;                  // motivo nell'avviso (vuoto: nessun avviso)
  int m_nbmWsprdWaits {0};                // secondi ad aspettare che il processo di prima esca
  bool m_nbmWsprdFinished {false};        // <DecodeFinished> arrivato in questa decodifica
  QPointer<QMessageBox> m_nbmWsprdBox;
  QStringList m_nbmMissingShown;
  void nbmDecoderMissingBar (QString const& file);
  QString m_nbmMissingFile;          // file del decoder che manca (vuoto: niente)
  QLabel * m_nbmMissingLabel {nullptr};
  bool m_nbmDecExitPending {false};
  int m_nbmDecStartRetries {0};
  nbm::decrestart::State m_nbmDecExit;
  QElapsedTimer m_nbmDecExitClock;
  // IC8TEM-Claude (18/12, voce 496, IC8TEM: «File di riserva e riprova»): log ADIF bloccato (logbook/NbmAdifReserve.hpp)
  int nbmAdifLog (QString const& call, QString const& grid, QString const& band, QString const& mode,
                  QByteArray const& adif);
  bool nbmAdifReserveFlush (QString const& why);
  void nbmAdifReserveTimer ();
  QTimer * m_nbmAdifReserveTimer {nullptr};
  std::shared_ptr<nbm::ft4alert::Watch> m_nbmFt4;   // voce 748
  QPointer<nbm::SatStrip> m_nbmFt4Strip;
  bool is77BitMode () const;
  void cease_auto_Tx_after_QSO ();
  Q_SLOT void ARRL_Digi_Display();
  void ARRL_Digi_Update(DecodedText dt);
  void activeWorked(QString call, QString band);
  void refreshPileupList();
  void handleVerifyMsg(int status, QDateTime ts, QString callsign, QString code, unsigned int hz, QString const &response);
  void writeFoxTxMsgs();
#ifdef FOX_OTP
  QString foxOTPcode();
#endif
};

extern void getDev(int* numDevices,char hostAPI_DeviceName[][50],
                   int minChan[], int maxChan[],
                   int minSpeed[], int maxSpeed[]);
extern int next_tx_state(int pctx);

#endif // MAINWINDOW_H
