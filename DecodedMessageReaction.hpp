#ifndef DECODEDMESSAGEREACTION_HPP
#define DECODEDMESSAGEREACTION_HPP

#include "QsoProgress.hpp"
#include "QsoCompletionPhase.hpp"
#include "Radio.hpp"
#include "SpecialOperatingActivity.hpp"
#include "AutoRespondPolicy.hpp"

#include <functional>
#include <QString>
#include <QVector>

class DecodedText;

namespace DecodedMessageReaction
{
  enum class ReactionDisposition
  {
    NoReaction,
    Reacted,
    IgnoreDecode
  };

  enum class WaitDecodeSource
  {
    SlowDecoder,
    Msk144FastDecoder
  };

  enum class AutoSequencePhase
  {
    StandardDecode,
    LegacyShortMessage
  };

  enum class ContestHint
  {
    EuVhf,
    FieldDay,
    Rtty
  };

  enum class SelectionOrigin
  {
    None,
    ManualLeftPane,
    ManualRightPane,
    Synthetic,
    AutomaticSelection,
    Udp
  };

  struct KeyboardModifiers
  {
    bool shift {false};
    bool ctrl {false};
    bool alt {false};
  };

  struct QsoCompletionSnapshot
  {
    QsoCompletionPhase phase {QsoCompletionPhase::Ordinary};
    bool logRequested {false};
    QString call {};
    bool confirmed {false};
  };

  struct QsoReactionSnapshot
  {
    QString mode;
    SpecialOperatingActivity specOp {SpecialOperatingActivity::NONE};
    QString myCall;
    QString baseCall;
    QString dxCall;
    QString hisCall;
    QString hisGrid;
    AutoRespondPolicy respondPolicy {AutoRespondPolicy::None};
    double trPeriod {60.0};
    Radio::Frequency nominalFrequency {0u};
    int rxFrequency {0};
    int txFrequency {0};

    QsoProgress qsoProgress {QsoProgress::Calling};
    int selectedTxMessage {0};
    int currentMessageType {0};
    bool sentReport {false};
    bool shortMessages {false};
    bool sendRr73 {false};
    // IC8TEM-Claude (11/12, voce 225, come MSHV): «Invia 73 dopo RR73» spento dall'operatore (solo FT8/FT4/FT2/Q65, senza
    // attivita' speciali e senza Multi Answer): all'RR73 del DX, dopo il mio R+rapporto, si registra, Abilita TX si spegne
    // (e la TX gia' in aria si ferma) e si torna a Tx6 senza trasmettere il 73
    bool skip73AfterRr73 {false};
    bool transmitting {false};
    bool tuning {false};
    bool transmittingSignoff {false};

    bool doubleClicked {false};
    bool doubleClickAfterCqFrequency {false};
    SelectionOrigin selectionOrigin {SelectionOrigin::None};
    KeyboardModifiers modifiers;

    bool fastMode {false};
    bool transceiverOnline {false};
    bool nominalQsyAllowed {false};
    bool enableVhfFeatures {false};
    bool holdTxFrequency {false};
    // IC8TEM-Claude (17/12, voce 482, IK0NHT): «Permetti la TX sulla stessa frequenza del DX» (NBM/AllowTxOnDxFreq,
    // accesa di serie in MainWindow). Qui falso, cosi' il piano puro resta quello di WSJT-X se nessuno lo accende.
    bool allowTxOnDxFrequency {false};
    bool rxFrequencyEnabled {true};
    bool tx1Enabled {true};

    bool autoEnabled {false};
    bool autoButtonChecked {false};
    bool autoReply {false};
    bool callingCq {false};
    bool sentFirst73 {false};
    bool autoSequenceEnabled {false};
    bool autoSequenceChecked {false};
    bool quickCall {false};
    bool repeatTx {false};

    bool loggingEnabled {false};
    bool contestHintShown {false};
    bool ncccSprint {false};
    int tx73Count {0};
    QsoCompletionSnapshot completion;

    bool waitFeaturesEnabled {false};
    bool waitStationIgnored {false};
    bool waitAndCall {false};
    bool noWaitAndCall {false};
    bool waitAndCallControlChecked {false};
    bool fullDuplexEnabled {false};
    bool txing {false};
    // IC8TEM-Claude (22/12, voce 651): un guasto o lo standby ha spento la TX e l'operatore non l'ha ancora riaccesa: non lo
    // fanno nemmeno Wait & Reply e i programmi che rispondono via UDP
    bool automaticReplyHeld {false};

  };

  struct QsoReactionEffect
  {
    enum class Kind
    {
      SetRxFrequency,
      SetTxFrequency,
      DisarmAutoRespondSelection,
      ApplyFastCqQsy,
      RejectNominalQsy,
      SetTxFirst,
      // Keep setTxMsg(), raw index assignment, checked-state changes, and clicks distinct;
      // each has different synchronous signal behavior in MainWindow.
      SetTxMessage,
      SetTxMessageIndex,
      CheckTxMessage,
      ClickTxMessage,
      SetQsoProgress,
      SetDxCall,
      ClearDxGrid,
      SetDxGrid,
      SetReport,
      SetReceivedExchange,
      SetCallingCq,
      SetMaxPoints,
      SetRestart,
      SetDoubleClicked,
      SetDoubleClickAfterCqFrequency,
      SetTuMessage,
      SetNextCall,
      SetNoLogging,
      SetNoWaitAndCall,
      SetBlockRightDisplay,
      SetAutoEnabled,
      RefreshQsoPaneIfChanged,
      LookupDecodedGrid,
      Lookup,
      CaptureHisGrid,
      ExtractReceivedReport,
      GenerateStandardMessages,
      RecordRr73Received,
      ForceRr73ForPartner,   // IC8TEM-Claude (8/12, O1): «R + locatore» ricevuto -> Tx4 RR73 per questo DX
      RecordFinalConfirmation,
      RequestLogQso,
      RequestLogQsoUnlessSuppressed,
      CeaseAutoTx,
      ScheduleRepeatFinish,
      FinishRepeat,
      StopTx,
      ClickStopTx,
      LogStopped,
      StartTxAgainTimer,
      ResetWatchdog,
      StopWaitCallTimer,
      DisableWaitAndCallControl,
      StartWaitReplyTimer,
      StartWaitCallTimer,
      ScheduleStopTx,
      ScheduleNcccAutoReset,
      ScheduleNoLoggingReset,
      ScheduleAutoFlagOff,
      QueueContestHint,
      ProcessSyntheticMessageNow,
      ProcessAutomaticSelectionNow
    };

    Kind kind;
    int intValue {0};
    Radio::Frequency frequency {0u};
    QString text;
    bool boolValue {false};
    bool userInitiated {false};
    QsoProgress progress {QsoProgress::Calling};
    ContestHint contestHint {ContestHint::EuVhf};
  };

  struct QsoReactionPlan
  {
    // Plans are deterministic for their inputs, but are one-shot ordered imperative scripts.
    // Effects must never be reordered, replayed, or batched. ProcessSyntheticMessageNow takes
    // a fresh live snapshot after every preceding effect has been applied.
    ReactionDisposition disposition {ReactionDisposition::NoReaction};
    QString reason;
    QVector<QsoReactionEffect> effects;
    // IC8TEM-Claude (17/12, voce 482): la regola di WSJT-X «il DX risponde a un altro sulla mia frequenza TX, fermo la
    // TX» sarebbe scattata ma la scelta dell'operatore la salta: MainWindow lo scrive nel registro verboso
    bool txOnDxFrequencyKept {false};
    bool waitCallKept {false};   // voce 745: il DX chiude con un altro e «Attendi e chiama» e' armato, niente stop per QRM
    // voce 651: qui la TX si sarebbe accesa, l'ha tenuta spenta automaticReplyHeld: MainWindow lo dice all'operatore
    bool heldAfterFault {false};
  };

  // IC8TEM-Claude (22/12, voce 575): riga col «?» senza sigla (Motore sensibile): il «?» resta nel testo e il messaggio non
  // risulta standard. Quelle a priori («? a3») sono standard e si seguono come in WSJT-X.
  bool isDoubtfulText(DecodedText const& message);
  // la stessa riga riletta senza il «?», come se fosse sicura
  DecodedText withoutDoubtMark(DecodedText const& message);
  // 73, RR73 o RRR di una riga dubbia che non e' del mio DX per me (di terzi, di un altro per me, testo libero): non chiude e
  // non registra. Con tutti e due i nominativi giusti vale come una riga normale: bloccarla perderebbe i QSO deboli
  bool isDoubtfulForeignSignoff(DecodedText const& message, QString const& myCall, QString const& dxCall);

  bool shouldDeferAutoTxStopAfterRrr(QString const& mode, bool repeatTx, bool sendRr73);
  void applyAutoTxStopAfterLogging(QString const& mode, bool repeatTx, bool sendRr73,
                                   std::function<void()> stopAutoTx);

  QsoReactionPlan planProcessMessage(DecodedText const& message, QsoReactionSnapshot const& snapshot);
  QsoReactionPlan planAutoSequence(DecodedText const& message, QsoReactionSnapshot const& snapshot,
                                   AutoSequencePhase phase, unsigned startTolerance,
                                   unsigned stopTolerance);
  QsoReactionPlan planWaitReplyCall(DecodedText const& message, QsoReactionSnapshot const& snapshot,
                                    WaitDecodeSource source);
}

#endif // DECODEDMESSAGEREACTION_HPP
