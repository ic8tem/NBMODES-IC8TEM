#include "MessageFilterRules.hpp"

#include "MessageFilter.hpp"

#include <QStringList>

namespace
{
  using SpecOp = SpecialOperatingActivity;

  bool containsFilterMatch(QString const& filterText, QStringList const& keywords, bool startsWith)
  {
    return startsWith ? MessageFilter::startsWithAny(filterText, keywords)
                      : MessageFilter::containsAny(filterText, keywords);
  }
}

MessageFilterRules::Evaluation MessageFilterRules::evaluateMSK144Text(QString text, QString const& caller,
                                                                      MessageFilterLogic::FilterContext const& ctx)
{
  Evaluation evaluation;
  text = text.replace("<", "").replace(">", "");

  bool const startsWith = ctx.filtersForWord2;
  QString const& filterText = ctx.filtersForWord2 ? caller : text;

  if (SpecOp::NONE == ctx.specOp && ctx.alwaysPass && containsFilterMatch(filterText, ctx.passKeywords, startsWith)) {
    return evaluation;
  }

  evaluation.filtersApplied = true;

  if (SpecOp::NONE == ctx.specOp
      && ((ctx.blacklisted && containsFilterMatch(filterText, ctx.blacklistKeywords, startsWith))
          || (ctx.whitelisted && !containsFilterMatch(filterText, ctx.whitelistKeywords, startsWith)))) {
    if (!ctx.bypass) evaluation.result.filtered = true;
    bool const seesAll = ctx.filtersForWaitAndPounceOnly || ctx.bypass;
    if (!seesAll && !ctx.alwaysShown) {   // voce 616: la riga per me o del DX in corso continua, «filtered»
      evaluation.result.shouldReturn = true;
      return evaluation;
    }
    if (seesAll && ctx.pounce && isScoringAutoRespondPolicy (ctx.respondPolicy)) {
      evaluation.result.resetPoints = true;
    }
  }

  return evaluation;
}
