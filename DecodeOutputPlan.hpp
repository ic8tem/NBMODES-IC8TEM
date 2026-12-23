#ifndef DECODEOUTPUTPLAN_HPP
#define DECODEOUTPUTPLAN_HPP

#include "Decoder/decodedtext.h"
#include "AutoRespondPolicy.hpp"
#include "SpecialOperatingActivity.hpp"

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>

namespace DecodeOutputPlan
{
  enum class ActionKind
  {
    ShowQsyMessage,
    AccumulateFoxActivity,
    IncrementDecodeCount,
    WriteAll,
    UploadWsprSpot,
    UpdateArrlActivity,
    FlushFoxActivity
  };

  struct Action
  {
    ActionKind kind;
    QString text;
  };

  struct PreparationContext
  {
    QString mode;
    SpecialOperatingActivity specOp {SpecialOperatingActivity::NONE};
    QString myCall;
    bool qsyEnabled {false};
    bool activeStationsAvailable {false};
    bool activeStationsWantedOnly {false};
    bool displayPoints {false};
    bool noOwnCall {false};
    bool diskData {false};
    bool noA7Decodes {false};
    bool multithreadFt8 {false};
    int ft8DecoderStart {0};
    quint64 nominalFrequency {0};
    bool reduceFalseDecodes {false};
    QString earlyDecodes;
  };

  enum class LineDisposition
  {
    Decode,
    Finish,
    Ignore
  };

  struct PreparedLine
  {
    LineDisposition disposition {LineDisposition::Decode};
    QByteArray rawLine;
    QByteArray normalizedLine;
    QString decodedOriginal;
    QString decodedForLogic;
    DecodedText logicMessage {QString {}};
    bool averaged {false};
    int averageCount {0};
    bool haveFrequencySpread {false};
    float frequencySpread {0.0f};
    // Finish-disposition fields parsed from <DecodeFinished>.
    bool batchHasDecodes {false};
    int q65SingleDecodes {0};
    int q65AveragedDecodes {0};
    QString reason;
    QVector<Action> actions;
  };

  struct KeywordFilterContext
  {
    SpecialOperatingActivity specOp {SpecialOperatingActivity::NONE};
    bool alreadyFiltered {false};
    bool filterBySecondWord {false};
    bool alwaysPass {false};
    QStringList passKeywords;
    bool blacklistEnabled {false};
    QStringList blacklistKeywords;
    bool whitelistEnabled {false};
    QStringList whitelistKeywords;
    bool waitAndPounceOnly {false};
    bool bypass {false};
    bool pounce {false};
    AutoRespondPolicy respondPolicy {AutoRespondPolicy::None};
    // IC8TEM-Claude (22/12, voce 616; regola della voce 114: i messaggi per me non si nascondono MAI): la riga e' per me o
    // del DX in corso (nbm::alwaysShown), o e' testo libero durante un QSO («TNX 73 GL»). «nascondi» e «mostra solo» la
    // buttavano via: ne' Frequenza RX, ne' Multi Answer, ne' auto-sequenza. Ora fanno come le scelte «Nascondi»: la tolgono
    // solo da Attivita' di banda
    bool alwaysShown {false};
  };

  struct KeywordFilterDecision
  {
    bool filtered {false};
    bool continueProcessing {true};
    bool alwaysPassed {false};
    bool resetPounceScores {false};
    QString selectedWord;
    QString reason;
  };

  struct VisibilityFilterContext
  {
    bool alreadyFiltered {false};
    bool alwaysPassed {false};
    bool bypass {false};
    bool hideTerritory1 {false};
    bool hideTerritory2 {false};
    bool hideTerritory3 {false};
    bool hideTerritory4 {false};
    QString territory1;
    QString territory2;
    QString territory3;
    QString territory4;
    bool hideWorkedBefore {false};
    bool hideEurope {false};
    bool hideAsia {false};
    bool hideNorthAmerica {false};
    bool hideSouthAmerica {false};
    bool hideAfrica {false};
    bool hideOceania {false};
    bool hideAntarctica {false};
    bool hideIgnored {false};
    QString ignoreList;
    // NBMODES-IC8TEM: nasconde chi non risulta su LoTW (entro i giorni impostati);
    // non nasconde mai i messaggi che cominciano con il proprio nominativo.
    bool hideNonLotw {false};
    QString myCall;
    std::function<bool (QString const& deCall)> isLotwUser;
    // NBMODES-IC8TEM (4/12, filtri come JTDX; solo FT8/FT4, li accende chi chiama): messaggi liberi,
    // messaggi di contest e telemetria. I messaggi che contengono il proprio nominativo restano visibili.
    bool hideFreeText {false};
    bool hideContest {false};
    bool hideTelemetry {false};
    // IC8TEM-Claude (11/12, voce 252, IC8TEM: «da 250 a 255», filtri di JTDX 2.2.160 rc9): nominativo non risolto «<...>»
    // (non si puo' rispondere), DXCC sconosciuto (cty.dat non lo trova: spesso decodifica falsa), solo CQ e chiusure
    // RR73/73 (chi e' libero o sta per esserlo). Non toccano i messaggi col mio nominativo, il DX in corso, «Scavalca».
    bool hideHashCall {false};
    bool hideUnknownDxcc {false};
    bool onlyCqAndEnds {false};
    bool involvesCurrentDx {false};   // la riga contiene il DX in corso (casella DX Call o QSO aperto)
    bool hideWorkedToday {false};
    bool includeYesterday {false};
    QString txLog;
    QString today;
    QString yesterday;
    // Lazy resolvers so expensive logbook lookups run only when a matching
    // hide filter is enabled and the message was not always-passed.
    std::function<QString (QString const& deCall)> countryName;       // nome breve, come a video
    std::function<QString (QString const& deCall)> countryFullName;   // voce 685: nome di cty.dat
    std::function<QString (QString const& deCall)> continent;
    std::function<bool (QString const& deCall, QString const& deGrid)> workedBeforeOnBand;
  };

  struct VisibilityFilterDecision
  {
    bool filtered {false};
    QString reason;
  };

  // voce 252: motivo (vuoto = passa) dei tre filtri di JTDX; chiamata solo se uno e' acceso
  QString moreFiltersReason (DecodedText const& message, QString const& deCall,
                             VisibilityFilterContext const& context);

  struct ExperimentalFilterContext
  {
    QString mode;
    bool multithreadFt8 {false};
    bool reduceFalseDecodes {false};
    // Contents of the shipped ALLCALL7.TXT callsign database.
    QString allCallsigns;
    bool alreadyFiltered {false};
  };

  struct ExperimentalFilterDecision
  {
    bool filtered {false};
    QString reason;
  };

  struct RoutingContext
  {
    QString mode;
    SpecialOperatingActivity specOp {SpecialOperatingActivity::NONE};
    QString myCall;
    QString baseCall;
    QString hisCall;
    int rxFrequency {0};
    int wideGraphRxFrequency {0};
    int q65Tolerance {10};
    bool enableVhfFeatures {false};
    bool includeAveragingVisible {false};
    bool includeAveraging {false};
    bool blockRightDisplay {false};
  };

  struct RoutingDecision
  {
    bool forUs {false};
    bool displayRight {false};
    bool competingFoxReport {false};
  };

  PreparedLine prepareLine(QByteArray const& rawLine, PreparationContext const& context);
  ExperimentalFilterDecision decideExperimentalFilter(DecodedText const& message,
                                                      ExperimentalFilterContext const& context);
  // IC8TEM-Claude (22/12, voce 599): una parola di «passa sempre» e' nella riga? La regola delle parole chiave, da sola:
  // la usa anche la finestra Filtri per paesi, quadrati e continenti, che prima non la guardavano
  bool alwaysPasses(DecodedText const& message, KeywordFilterContext const& context);

  KeywordFilterDecision decideKeywordFilter(DecodedText const& message,
                                            KeywordFilterContext const& context);
  VisibilityFilterDecision decideVisibilityFilter(DecodedText const& message,
                                                  VisibilityFilterContext const& context);
  // NBMODES-IC8TEM (4/12): tipo di messaggio per i filtri come JTDX
  enum class MessageKind {Normal, FreeText, Contest, Telemetry};
  MessageKind classifyMessageKind(DecodedText const& message);
  // IC8TEM-Claude (22/12, voce 561): testo libero che non dice chi parla («TNX 73 GL»). Una riga incerta, col «?» in coda
  // («EA8TST DL1TST R-12   ?»), risulta non standard ma il mittente c'e': qui non conta come testo libero
  bool freeTextWithoutSender(DecodedText const& message);
  // IC8TEM-Claude (22/12, voce 616, revisione): mentre chiamo CQ, chi un filtro nasconde o «Ignora» esclude non ha risposta
  // automatica, in nessun modo. Chi continua il QSO (R-10, RRR, RR73, 73) si': il mio RR73 puo' essersi perso, e la stazione appena
  // messa a registro e' gia' fra le «lavorate prima»
  bool withoutAutomaticAnswer(DecodedText const& message, bool filtered, bool ignored);
  bool shouldDisplayLeft(bool averaged, QString const& mode, SpecialOperatingActivity specOp,
                         bool filtered, bool filtersForWaitAndPounceOnly);
  RoutingDecision decideRouting(DecodedText const& originalMessage, DecodedText const& displayMessage,
                                bool averaged, RoutingContext const& context);
  bool shouldPostPsk(QString const& mode, SpecialOperatingActivity specOp, bool superFox,
                     bool standardMessage, bool bandPostingAllowed);
  QVector<Action> finishBatchActions(QString const& mode, SpecialOperatingActivity specOp,
                                     bool activeStationsAvailable, QString const& accumulatedDecodes);
}

#endif // DECODEOUTPUTPLAN_HPP
