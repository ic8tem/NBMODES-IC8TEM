#include "DecodeOutputPlan.hpp"
#include "NbmCallLists.hpp"
#include "logbook/NbmTerritory.hpp"
#include "widgets/NbmTxLogIndex.hpp"

#include "MessageFilter.hpp"
#include "qt_helpers.hpp"
#include "Radio.hpp"

#include <QRegularExpression>
#include <QtMath>

#include <algorithm>
#include <cstring>

namespace
{
  using Action = DecodeOutputPlan::Action;
  using ActionKind = DecodeOutputPlan::ActionKind;
  using SpecOp = SpecialOperatingActivity;

  // Matches a standalone signal report token, e.g. " R-10"; shared by right-window
  // routing and the competing-Fox alert so the two rules cannot drift.
  QRegularExpression const fox_report_regexp {" R\\W\\d"};
  // IC8TEM-Claude (22/12, voce 550): espressioni compilate una volta sola (prima 2-4 nuove per ogni riga decodificata)
  QRegularExpression const two_portable_regexp {"(\\w+)/P (\\w+)/P "};
  QRegularExpression const two_rover_regexp {"(\\w+)/R (\\w+)/R "};
  QRegularExpression const hash_call_regexp {"<[^<>]*>"};
  QRegularExpression const eight_letters_regexp {"\\w\\w\\w\\w\\w\\w\\w\\w"};
  QRegularExpression const six_digits_regexp {"\\d\\d\\d \\d\\d\\d"};

  void appendAction(QVector<Action>& actions, ActionKind kind, QString text = QString {})
  {
    actions.append(Action {kind, text});
  }

  bool isFalseDecode(QByteArray const& line, DecodedText const& decoded,
                     QString const& message, DecodeOutputPlan::PreparationContext const& context,
                     QString& reason)
  {
    bool const rejectA7 = (context.noA7Decodes && line.contains("a7") && !context.diskData)
      || (line.contains("a7") && SpecOp::NONE != context.specOp && !context.diskData
          && !(line.contains(" R ") || line.contains("RR73") || line.contains("CQ ")));
    if (rejectA7) {
      reason = "a7 decode rejected";
      return true;
    }

    bool const earlyMode = SpecOp::NONE == context.specOp
      || (context.multithreadFt8 && context.ft8DecoderStart < 2);
    // A blank key would match any accumulator via contains(""), silently
    // swallowing lines shorter than 24 bytes.
    QString const duplicateKey = QString::fromUtf8(line.mid(23, 19));
    bool const duplicate = context.mode == "FT8"
      && ((context.multithreadFt8 && context.ft8DecoderStart < 2)
          || context.nominalFrequency > 45000000)
      && !duplicateKey.trimmed().isEmpty()
      && context.earlyDecodes.contains(duplicateKey);
    // IC8TEM-Claude (12/12, IC8TEM: «poi non ne parliamo del messaggio con doppio call composto»): due
    // nominativi non standard si scambiano il rapporto solo come «<DL50SANTA> <7O73T> -10» (due hash a 22 bit).
    // Sotto -12 dB la riga spariva sempre, anche con i due hash risolti dalla tabella. Un falso con due hash
    // casuali che trovano entrambi un nominativo in tabella (1000 voci su 4 milioni di valori) è praticamente
    // impossibile: scartiamo solo se resta almeno un «<...>».
    bool const suspiciousLowSnr = SpecOp::NONE == context.specOp && decoded.snr() < -12
      && ((message.contains("> <") && message.contains("<...>"))
          || message.contains(two_portable_regexp)
          || message.contains(two_rover_regexp)
          || (message.contains("/R ") && message.contains("?"))
          || (message.contains(";") && message.contains(" R ")));
    if (earlyMode && (duplicate || suspiciousLowSnr)) {
      reason = duplicate ? "early duplicate rejected" : "suspicious low-SNR decode rejected";
      return true;
    }

    // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): con «Riduci le false decodifiche» attivo,
    // «<DL50SANTA> <7O73T> -10» con i due hash risolti spariva ancora per la regola delle 8 lettere di fila:
    // i nominativi composti fra < > sono lunghi per natura. Solo per quella regola togliamo quello che sta
    // fra < > quando ci sono due hash («> <») e nessuno è irrisolto («<...>»).
    // voce 550: la forma serve solo alla regola «Riduci le false decodifiche» in FT8, sotto
    bool const reduceActive = SpecOp::NONE == context.specOp && context.reduceFalseDecodes && context.mode == "FT8";
    if (!reduceActive) return false;
    QString shapeText = message;
    if (message.contains("> <") && !message.contains("<...>"))
      shapeText.remove(hash_call_regexp);
    bool const suspiciousShape = (message.contains("/P ") && message.contains(" R "))
      || (message.contains(";") && message.contains("/R "))
      || (message.contains(";") && message.contains("/P "))
      || (message.contains("<...>") && message.contains(" R "))
      || (message.contains("<...>") && message.contains("/P "))
      || (message.contains("<...>") && message.contains(";"))
      || shapeText.contains(eight_letters_regexp)
      || message.contains(six_digits_regexp)
      || message.contains("3.") || message.contains("2.");
    bool const reduceFalseDecode = ((suspiciousShape && decoded.snr() < -15)
          || ((message.contains("/R ") || message.contains(" R ")) && decoded.snr() < -18)
          || ((message.contains("<...>") || message.contains(";")
               || message.contains("? a") || message.contains("/R ")
               || message.contains(" R ") || decoded.snr() < -20)
              && (message.contains("3.") || message.contains("2."))));
    if (reduceFalseDecode) {
      reason = "reduce-false-decodes rule rejected line";
      return true;
    }
    return false;
  }

  void parseAveragingInfo(QByteArray const& line, QString const& mode, bool& averaged, int& count)
  {
    if (mode != "JT4" && mode != "JT65" && mode != "Q65") return;

    // Decoder suffixes f/d/a/q carry pass-specific averaging counts;
    // '*' represents ten or more contributing decodes.
    int const nf = line.indexOf("f");
    if (nf > 0) {
      count = line.mid(nf + 1, 1).toInt();
      if (line.indexOf("f*") > 0) count = 10;
    }
    int nd = -1;
    if (nf < 0) nd = line.indexOf("d");
    if (nd > 0) {
      count = line.mid(nd + 2, 1).toInt();
      if (line.mid(nd + 2, 1) == "*") count = 10;
    }
    int na = -1;
    if (nf < 0 && nd < 0) na = line.indexOf("a");
    if (na > 0) {
      count = line.mid(na + 2, 1).toInt();
      if (line.mid(na + 2, 1) == "*") count = 10;
    }
    int nq = -1;
    if (nf < 0 && nd < 0 && na < 0) nq = line.indexOf("q");
    if (nq > 0) {
      count = line.mid(nq + 2, 1).toInt();
      if (line.mid(nq + 2, 1) == "*") count = 10;
    }
    averaged = count >= 2;
  }

  bool hiddenByGeographyOrWorkedBefore(
    DecodeOutputPlan::VisibilityFilterContext const& context,
    QString const& deCall, QString const& deGrid)
  {
    if (context.bypass) return false;
    bool const usesTerritory = (context.hideTerritory1 && !context.territory1.isEmpty())
      || (context.hideTerritory2 && !context.territory2.isEmpty())
      || (context.hideTerritory3 && !context.territory3.isEmpty())
      || (context.hideTerritory4 && !context.territory4.isEmpty());
    if (usesTerritory && context.countryName) {
      auto const countryName = context.countryName(deCall);
      auto const fullName = context.countryFullName ? context.countryFullName(deCall) : QString {};
      if (context.hideTerritory1 && !context.territory1.isEmpty()
          && nbm::territoryMatches (context.territory1, countryName, fullName)) return true;
      if (context.hideTerritory2 && !context.territory2.isEmpty()
          && nbm::territoryMatches (context.territory2, countryName, fullName)) return true;
      if (context.hideTerritory3 && !context.territory3.isEmpty()
          && nbm::territoryMatches (context.territory3, countryName, fullName)) return true;
      if (context.hideTerritory4 && !context.territory4.isEmpty()
          && nbm::territoryMatches (context.territory4, countryName, fullName)) return true;
    }
    if (context.hideWorkedBefore && context.workedBeforeOnBand
        && context.workedBeforeOnBand(deCall, deGrid)) return true;
    bool const usesContinent = context.hideEurope || context.hideAsia
      || context.hideNorthAmerica || context.hideSouthAmerica || context.hideAfrica
      || context.hideOceania || context.hideAntarctica;
    if (usesContinent && context.continent) {
      auto const continent = context.continent(deCall);
      if (context.hideEurope && continent == "EU") return true;
      if (context.hideAsia && continent == "AS") return true;
      if (context.hideNorthAmerica && continent == "NA") return true;
      if (context.hideSouthAmerica && continent == "SA") return true;
      if (context.hideAfrica && continent == "AF") return true;
      if (context.hideOceania && continent == "OC") return true;
      if (context.hideAntarctica && continent == "AN") return true;
    }
    return false;
  }
}

namespace DecodeOutputPlan
{
  PreparedLine prepareLine(QByteArray const& rawLine, PreparationContext const& context)
  {
    PreparedLine result;
    result.rawLine = rawLine;
    result.normalizedLine = rawLine;

    if (context.qsyEnabled) appendAction(result.actions, ActionKind::ShowQsyMessage,
                                         QString {rawLine});
    if (context.mode == "FT8" && context.specOp == SpecOp::FOX
        && context.activeStationsAvailable
        && (!context.activeStationsWantedOnly
            || rawLine.contains(" " + context.myCall.toLocal8Bit() + " ")
            || rawLine.contains(" <" + context.myCall.toLocal8Bit() + "> "))) {
      appendAction(result.actions, ActionKind::AccumulateFoxActivity, QString {rawLine});
    }

    if (auto p = std::strpbrk(result.normalizedLine.constData(), "\n\r")) {
      result.normalizedLine = result.normalizedLine.left(p - result.normalizedLine.constData());
    }
    if (context.displayPoints) result.normalizedLine.replace("a7", "  ");

    if (context.mode.startsWith("FST4")) {
      auto const spreadText = result.normalizedLine.mid(64, 6).trimmed();
      if (!spreadText.isEmpty()) {
        result.frequencySpread = spreadText.toFloat(&result.haveFrequencySpread);
        result.normalizedLine = result.normalizedLine.left(64);
      }
      auto const ownCall = context.myCall.toLocal8Bit();
      if (context.mode == "FST4W" && context.noOwnCall
          && (result.normalizedLine.contains(" " + ownCall + " ")
              || result.normalizedLine.contains("<" + ownCall + ">"))) {
        result.disposition = LineDisposition::Ignore;
        result.reason = "FST4W own-call decode ignored";
        return result;
      }
    }

    // Classify batch completion before false-decode rejection so it can never
    // be swallowed by a coincidental early-duplicate substring match.
    if (result.normalizedLine.indexOf("<DecodeFinished>") >= 0) {
      result.disposition = LineDisposition::Finish;
      // decoder.f90 emits nsynced, ndecoded, and navg0 after the marker;
      // Q65 packs single/averaged counts as 1000*n0+n1.
      result.batchHasDecodes = result.normalizedLine.mid(20, 4).toInt() > 0;
      int const length = result.normalizedLine.trimmed().size();
      int const packedCounts = result.normalizedLine.trimmed().mid(length - 7).toInt();
      result.q65SingleDecodes = packedCounts / 1000;
      result.q65AveragedDecodes = packedCounts % 1000;
      return result;
    }

    result.decodedOriginal = QString::fromUtf8(result.normalizedLine.constData());
    result.decodedForLogic = result.decodedOriginal;
    result.decodedForLogic.remove("TU; ");
    result.logicMessage = DecodedText {result.decodedForLogic};
    if (isFalseDecode(result.normalizedLine, result.logicMessage, result.decodedOriginal,
                      context, result.reason)) {
      result.disposition = LineDisposition::Ignore;
      return result;
    }

    if (context.mode != "FT8" && context.mode != "FT4" && !context.mode.startsWith("FST4")
        && context.mode != "Q65") {
      // Expand legacy 22-character payloads to the 37-character display layout.
      result.normalizedLine = result.normalizedLine.left(44) + "              "
        + result.normalizedLine.mid(44);
    }
    QString const actionLine = QString::fromUtf8(result.normalizedLine.constData());

    parseAveragingInfo(result.normalizedLine, context.mode, result.averaged, result.averageCount);
    appendAction(result.actions, ActionKind::IncrementDecodeCount);
    appendAction(result.actions, ActionKind::WriteAll, actionLine.trimmed());
    if (context.mode == "FST4W") {
      appendAction(result.actions, ActionKind::UploadWsprSpot, actionLine);
    }
    if (!result.averaged && !(context.mode == "FT8" && context.specOp == SpecOp::FOX)
        && (context.mode == "FT4" || context.mode == "FT8") && context.displayPoints
        && DecodedText {actionLine}.isStandardMessage()) {
      appendAction(result.actions, ActionKind::UpdateArrlActivity);
    }
    return result;
  }

  ExperimentalFilterDecision decideExperimentalFilter(DecodedText const& message,
                                                      ExperimentalFilterContext const& context)
  {
    ExperimentalFilterDecision decision;
    decision.filtered = context.alreadyFiltered;
    if (context.mode != "FT8" || context.multithreadFt8 || !context.reduceFalseDecodes
        || message.snr() >= -20) return decision;

    QString deCall;
    QString deGrid;
    message.deCallAndGrid(deCall, deGrid);
    QStringList const words = message.string().mid(24).replace("<", "").replace(">", "")
      .replace("/P", "").replace("/R", "").replace("/QRP", "").replace("/5W", "")
      .split(" ", SkipEmptyParts);

    bool notInAllCallsigns = deCall != "TNX" && deCall != "73" && deCall != "GL"
      && deCall != "HNY" && deCall != "TU" && !deCall.left(4).contains("/")
      && !message.string().contains("<...>") && !context.allCallsigns.contains(deCall);
    if (!words.isEmpty() && !context.allCallsigns.contains(words[0])
        && !(message.string().contains(" CQ ") || message.string().contains("TNX")
             || message.string().contains("...") || message.string().contains("HNY")
             || message.string().contains("QSY") || message.string().contains("73 ")
             || message.string().contains("GL ") || message.string().contains("PSE")
             || message.string().contains("/") || message.string().contains("<...>"))) {
      notInAllCallsigns = true;
    }
    if (!notInAllCallsigns) return decision;

    deCall = deCall.replace("<", "").replace(">", "").replace("/P", "").replace("/R", "")
      .replace("/QRP", "").replace("/5W", "");
    auto const plausiblePrefix = [] (QString const& word) {
      return word.left(3).contains(QRegularExpression {"\\w\\d\\w"})
        || word.left(3).contains(QRegularExpression {"\\d\\w\\d"})
        || word.left(3).contains(QRegularExpression {"\\w\\w\\d"});
    };
    // voce 844: «CQ JN61», «IZ0DZX RR73»: senza mittente perche' la seconda parola e' un locatore. La riga resta, come prima
    bool const locatorOnly = deCall.isEmpty() && std::any_of(words.begin(), words.end(), isLocatorWord);
    if (!locatorOnly && deCall != "TNX" && deCall != "73" && deCall != "GL" && deCall != "HNY"
        && !(plausiblePrefix(deCall) || deCall.left(4).contains("/")
             || message.string().contains("<...>"))) {
      decision.filtered = true;
      decision.reason = "experimental FT8 callsign filter";
    }
    if (!words.isEmpty() && words[0] != "CQ" && words[0] != "TNX" && words[0] != "73 "
        && words[0] != "HNY" && words[0] != "QSY" && words[0] != "PSE"
        && !(plausiblePrefix(words[0]) || message.string().contains("/")
             || message.string().contains("<...>"))) {
      decision.filtered = true;
      decision.reason = "experimental FT8 payload filter";
    }
    return decision;
  }

  // la parola che decide con «guarda solo il nominativo di chi chiama». IC8TEM-Claude (22/12, voce 617): il mittente lo legge
  // DecodedText, come nel resto del programma. Prima qui si contavano colonne e parole, e usciva «POTA» da «CQ POTA W1AW FN31»,
  // il locatore dai CQ in Q65 e FST4 da 60 s in su (ora di 4 cifre: il messaggio comincia due colonne prima) e «579» da
  // «TU; K1ABC W9XYZ 579 PA». Da un testo libero puo' uscire una parola qualunque («73» da «TNX 73 GL»), come prima
  static QString callerWord(DecodedText const& message)
  {
    QString call;
    QString grid;
    message.deCallAndGrid(call, grid);
    return call;
  }

  bool alwaysPasses(DecodedText const& message, KeywordFilterContext const& context)
  {
    if (!context.alwaysPass || context.specOp != SpecOp::NONE) return false;
    QString const text = message.string().replace("<", "").replace(">", "");
    return context.filterBySecondWord
      ? MessageFilter::startsWithAny(callerWord(message), context.passKeywords)
      : MessageFilter::containsAny(text, context.passKeywords);
  }

  KeywordFilterDecision decideKeywordFilter(DecodedText const& message,
                                            KeywordFilterContext const& context)
  {
    KeywordFilterDecision decision;
    decision.filtered = context.alreadyFiltered;
    QString const text = message.string().replace("<", "").replace(">", "");

    QString selectedWord;
    bool blacklistMatch = false;
    bool whitelistMiss = false;
    if (context.filterBySecondWord) {
      selectedWord = callerWord(message);
      blacklistMatch = MessageFilter::startsWithAny(selectedWord, context.blacklistKeywords);
      whitelistMiss = !MessageFilter::startsWithAny(selectedWord, context.whitelistKeywords);
    } else {
      blacklistMatch = MessageFilter::containsAny(text, context.blacklistKeywords);
      whitelistMiss = !MessageFilter::containsAny(text, context.whitelistKeywords);
    }
    decision.selectedWord = selectedWord;

    decision.alwaysPassed = alwaysPasses(message, context);
    if (decision.alwaysPassed) return decision;

    bool rejectedByList = false;
    if ((context.specOp == SpecOp::NONE || context.specOp == SpecOp::HOUND)
        && context.blacklistEnabled && blacklistMatch) {
      rejectedByList = true;
      decision.reason = "blacklist matched";
    } else if ((context.specOp == SpecOp::NONE || context.specOp == SpecOp::HOUND)
               && context.whitelistEnabled && whitelistMiss) {
      rejectedByList = true;
      decision.reason = "whitelist did not match";
    }
    if (rejectedByList) {
      if (!context.bypass) decision.filtered = true;
      // voce 684: qui si azzeravano i punteggi del W&P («CQ: Max Dist»...) e vinceva una stazione peggiore di quella gia'
      // trovata. Non serve: col Bypass la parola chiave non conta, senza la riga e' «filtered» e il W&P non la sceglie
      bool const seesAll = context.waitAndPounceOnly || context.bypass;
      if (!seesAll && !context.alwaysShown) {   // voce 616: la riga per me o del DX in corso continua, «filtered»
        decision.continueProcessing = false;
        return decision;
      }
    }
    return decision;
  }

  bool freeTextWithoutSender(DecodedText const& message)
  {
    if (classifyMessageKind (message) != MessageKind::FreeText) return false;
    // il testo libero non puo' contenere «<»: «<PA9XYZ> DL1TST/P R-12» non e' standard, ma dice chi parla
    if (message.message0 ().contains ('<')) return false;
    if (!message.isLowConfidence ()) return true;
    // il «?» della colonna 37 resta nel testo e basta lui a renderlo non standard: si rilegge la riga senza. Non si
    // guarda la forma delle parole, perche' anche «100W» e «2M» somigliano a un nominativo («TNX 100W 73»)
    QString line = message.string ();
    line.replace (line.lastIndexOf ('?'), 1, ' ');
    return classifyMessageKind (DecodedText {line}) == MessageKind::FreeText;
  }

  bool withoutAutomaticAnswer(DecodedText const& message, bool filtered, bool ignored)
  {
    if (!filtered && !ignored) return false;
    static QRegularExpression const continuesQso {QStringLiteral ("^(?:R|RO|R[-+]\\d+|RRR|RR73|73)$")};
    return !continuesQso.match (parseDecodedMessage (message.message ()).exchange).hasMatch ();
  }

  MessageKind classifyMessageKind(DecodedText const& message)
  {
    auto const words = message.message ().split (' ', SkipEmptyParts);
    if (words.isEmpty ()) return MessageKind::Normal;
    if (!message.isStandardMessage ())
      {
        // i CQ e i QRZ non standard (es. «CQ K1ABC/QRP») restano visibili: sono chiamate a cui si risponde
        return words.front ().startsWith ("CQ") || words.front () == "QRZ" ? MessageKind::Normal
                                                                          : MessageKind::FreeText;
      }
    // telemetria FT8 (i3=0 n3=5): una sola parola di cifre esadecimali
    static QRegularExpression const hex {"^[0-9A-F]{1,18}$"};
    if (words.size () == 1 && hex.match (words.front ()).hasMatch ()) return MessageKind::Telemetry;
    // CQ di contest: CQ FD, CQ RU, CQ TEST
    if (words.size () >= 2 && words[0] == "CQ"
        && (words[1] == "FD" || words[1] == "RU" || words[1] == "TEST"))
      return MessageKind::Contest;
    // scambi di contest: RST 5x9 (RTTY Roundup), rapporto RS + numero progressivo a 4 cifre (VHF
    // europeo, es. 590003) o classe del Field Day (1A..32F); i rapporti normali sono -10, R+05 e simili
    static QRegularExpression const rst {"^5[1-9]9$|^5[1-9][0-9]{4}$"};
    static QRegularExpression const fdClass {"^[0-9]{1,2}[A-F]$"};
    for (int i = 1; i < words.size (); ++i)
      if (rst.match (words[i]).hasMatch () || fdClass.match (words[i]).hasMatch ())
        return MessageKind::Contest;
    return MessageKind::Normal;
  }

  QString moreFiltersReason (DecodedText const& message, QString const& deCall,
                             VisibilityFilterContext const& context)
  {
    auto const words = message.message ().split (' ', SkipEmptyParts);
    if (words.isEmpty ()) return {};
    // revisione 11/12: message () ha gia' tolto le < >, «<...>» resta solo nella riga intera
    if (context.hideHashCall && message.clean_string ().contains (QLatin1String ("<...>")))
      return QStringLiteral ("unresolved-hash filter");
    if (context.onlyCqAndEnds)
      {
        bool const cq = words.front () == QLatin1String ("CQ") || words.front () == QLatin1String ("QRZ");
        auto const& last = words.back ();
        bool const end = message.isStandardMessage ()
          && (last == QLatin1String ("RR73") || last == QLatin1String ("73"));
        if (!cq && !end) return QStringLiteral ("CQ/RR73/73-only filter");
      }
    if (context.hideUnknownDxcc && context.countryName && !deCall.isEmpty ()
        && !deCall.startsWith ('<') && !deCall.contains (QLatin1String ("..."))
        && context.countryName (deCall).isEmpty ())
      return QStringLiteral ("unknown-DXCC filter");
    return {};
  }

  VisibilityFilterDecision decideVisibilityFilter(DecodedText const& message,
                                                  VisibilityFilterContext const& context)
  {
    VisibilityFilterDecision decision;
    decision.filtered = context.alreadyFiltered;

    QString deCall;
    QString deGrid;
    message.deCallAndGrid(deCall, deGrid);

    if (!context.alwaysPassed && hiddenByGeographyOrWorkedBefore(context, deCall, deGrid)) {
      decision.filtered = true;
      decision.reason = "geography or worked-before filter";
    }
    if (!context.bypass && context.hideIgnored && nbm_ignore_has(context.ignoreList, deCall)) {
      decision.filtered = true;
      if (decision.reason.isEmpty()) decision.reason = "ignore-list filter";
    }
    if (!context.bypass && context.hideNonLotw && context.isLotwUser
        && !deCall.isEmpty () && !deCall.startsWith ('<')
        // IC8TEM-Claude (4/12, «multi answer deve rispondere anche a chi non e' lotw»): chi chiama me resta sempre,
        // anche come <IC8TEM> o col nominativo base di uno composto (prima solo se il messaggio iniziava con «IC8TEM »)
        && !(context.myCall.size ()
             && (' ' + message.message ().remove ('<').remove ('>') + ' ').contains (' ' + context.myCall + ' '))
        && !(context.myCall.contains ('/')
             && (' ' + message.message ().remove ('<').remove ('>') + ' ').contains (' ' + Radio::base_callsign (context.myCall) + ' '))
        && !context.isLotwUser (deCall)) {
      decision.filtered = true;
      if (decision.reason.isEmpty()) decision.reason = "non-LoTW filter";
    }
    if (!context.bypass && (context.hideFreeText || context.hideContest || context.hideTelemetry)
        && !(context.myCall.size ()
             && (' ' + message.message () + ' ').contains (' ' + context.myCall + ' ')))
      {
        auto const kind = classifyMessageKind (message);
        if ((kind == MessageKind::FreeText && context.hideFreeText)
            || (kind == MessageKind::Contest && context.hideContest)
            || (kind == MessageKind::Telemetry && context.hideTelemetry))
          {
            decision.filtered = true;
            if (decision.reason.isEmpty()) decision.reason = "message-kind filter";
          }
      }
    // voce 252 (JTDX rc9: HideMsgsWith2ndCallAsHash, HideMsgsWithUnknownDXCC, ShowCQRRR73MsgsOnly)
    if (!context.bypass && !context.alwaysPassed && !context.involvesCurrentDx
        && (context.hideHashCall || context.hideUnknownDxcc || context.onlyCqAndEnds)
        && !(context.myCall.size ()
             && (' ' + message.message ().remove ('<').remove ('>') + ' ').contains (' ' + context.myCall + ' '))
        && !(context.myCall.contains ('/')
             && (' ' + message.message ().remove ('<').remove ('>') + ' ').contains (' ' + Radio::base_callsign (context.myCall) + ' ')))
      {
        auto const why = moreFiltersReason (message, deCall, context);
        if (!why.isEmpty ())
          {
            decision.filtered = true;
            if (decision.reason.isEmpty ()) decision.reason = why;
          }
      }
    if (!context.bypass && context.hideWorkedToday) {
      // IC8TEM-Claude (11/12, voce 180 = T1 #21): indice di wsjtx.log (NbmTxLogIndex.hpp) al posto di due regex
      // compilate e cercate in tutto il log per ogni riga decodificata
      if (nbm::txLogWorkedOn (context.txLog, context.today, deCall)
          || (context.includeYesterday && nbm::txLogWorkedOn (context.txLog, context.yesterday, deCall))) {
        decision.filtered = true;
        if (decision.reason.isEmpty()) decision.reason = "recently-worked filter";
      }
    }
    return decision;
  }

  bool shouldDisplayLeft(bool averaged, QString const& mode, SpecOp specOp, bool filtered,
                         bool filtersForWaitAndPounceOnly)
  {
    return !averaged && !(mode == "FT8" && specOp == SpecOp::FOX)
      && (!filtered || filtersForWaitAndPounceOnly);
  }

  RoutingDecision decideRouting(DecodedText const& originalMessage, DecodedText const& displayMessage,
                                bool averaged, RoutingContext const& context)
  {
    RoutingDecision decision;
    bool displayRight = averaged;
    int const audioFrequency = displayMessage.frequencyOffset();
    if (context.mode == "FT8" || context.mode == "FT4" || context.mode == "FST4"
        || context.mode == "Q65") {
      int const tolerance = context.mode == "Q65" ? context.q65Tolerance : 10;
      auto const parts = QString {displayMessage.string()}.remove("<").remove(">")
        .split(" ", SkipEmptyParts);
      if (parts.size() > 6) {
        decision.forUs = parts[5].contains(context.baseCall)
          || (parts[5] == "DE" && qAbs(context.rxFrequency - audioFrequency) <= tolerance);
        if (context.baseCall == context.myCall) {
          if (context.baseCall != parts[5]) decision.forUs = false;
        } else if (context.myCall != parts[5]) {
          // A shared base call does not make another prefix/suffix ours, as can
          // happen with multi-station special events.
          decision.forUs = false;
        }
        // Compound Hounds address the Fox using DE plus their full callsign.
        if (context.specOp == SpecOp::FOX && displayMessage.string().contains(" DE ")) {
          decision.forUs = true;
        }
        if (context.specOp == SpecOp::FOX && decision.forUs
            && displayMessage.string().contains(fox_report_regexp)) {
          displayRight = true;
        }
        if (context.specOp != SpecOp::FOX
            && (decision.forUs || qAbs(audioFrequency - context.wideGraphRxFrequency) <= 10)) {
          displayRight = true;
        }
        if (context.specOp == SpecOp::HOUND && !decision.forUs) displayRight = false;
        decision.competingFoxReport = context.specOp == SpecOp::FOX && audioFrequency < 1000
          && !decision.forUs && displayMessage.string().contains(fox_report_regexp);
      }
    } else if (qAbs(audioFrequency - context.wideGraphRxFrequency) <= 10
               && !context.enableVhfFeatures) {
      displayRight = true;
    }
    if (context.mode == "Q65" && !averaged
        && !displayMessage.string().contains(context.baseCall)) displayRight = false;
    if ((context.mode == "JT4" || context.mode == "Q65" || context.mode == "JT65")
        && displayMessage.string().contains(context.baseCall) && context.includeAveragingVisible
        && !context.includeAveraging) displayRight = true;
    QString unwrappedOriginal = originalMessage.string();
    unwrappedOriginal.replace("<", "").replace(">", "");
    // Keep messages involving our base call and current QSO partner in the Rx
    // Frequency pane even when they are outside the passband.
    if ((context.mode == "FT8" || context.mode == "FT4") && context.specOp != SpecOp::FOX
        && !context.baseCall.isEmpty() && !context.hisCall.isEmpty()
        && unwrappedOriginal.contains(context.baseCall + " " + context.hisCall)) {
      displayRight = true;
    }

    decision.displayRight = displayRight && !context.blockRightDisplay;
    return decision;
  }

  bool shouldPostPsk(QString const& mode, SpecOp specOp, bool superFox,
                     bool standardMessage, bool bandPostingAllowed)
  {
    bool const modeAllowed = mode != "FT8" || specOp != SpecOp::HOUND || superFox;
    return modeAllowed && bandPostingAllowed && (mode == "FST4W" || standardMessage);
  }

  QVector<Action> finishBatchActions(QString const& mode, SpecOp specOp,
                                     bool activeStationsAvailable, QString const& accumulatedDecodes)
  {
    QVector<Action> actions;
    if (mode == "FT8" && specOp == SpecOp::FOX && activeStationsAvailable) {
      appendAction(actions, ActionKind::FlushFoxActivity, accumulatedDecodes);
    }
    return actions;
  }
}
