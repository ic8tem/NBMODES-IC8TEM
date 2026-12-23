#include "MessageFilterLogic.hpp"

#include "MessageFilterRules.hpp"
#include "Decoder/decodedtext.h"
#include "logbook/logbook.h"
#include "logbook/NbmTerritory.hpp"
#include "logbook/AD1CCty.hpp"

MessageFilterLogic::FilterResult MessageFilterLogic::evaluateMSK144(const DecodedText& decodedtext, const FilterContext& ctx, LogBook* logbook)
{
    // voce 617: il mittente letto da DecodedText, come nelle altre righe (DecodeOutputPlan, callerWord)
    QString caller;
    QString callerGrid;
    if (ctx.filtersForWord2) decodedtext.deCallAndGrid(caller, callerGrid);
    auto evaluation = MessageFilterRules::evaluateMSK144Text(decodedtext.string(), caller, ctx);
    auto result = evaluation.result;

    if (result.shouldReturn || !evaluation.filtersApplied) return result;

    if (ctx.hideTerritory1 || ctx.hideTerritory2 || ctx.hideTerritory3 || ctx.hideTerritory4 ||
        ctx.hideB4 || ctx.hideEU || ctx.hideAS || ctx.hideNA || ctx.hideSA || ctx.hideAF ||
        ctx.hideOC || ctx.hideAN) {

        QString deCall;
        QString deGrid;
        decodedtext.deCallAndGrid(deCall, deGrid);

        if (ctx.hideTerritory1 || ctx.hideTerritory2 || ctx.hideTerritory3 || ctx.hideTerritory4) {
            auto const& looked_up = logbook->countries()->lookup(deCall);
            auto const& country = looked_up.identity(ctx.entityView);
            if (ctx.hideTerritory1 && nbm::territoryMatches (ctx.territory1, country.abbreviated_name, country.name) && !ctx.territory1.isEmpty() && !ctx.bypass) result.filtered = true;
            if (ctx.hideTerritory2 && nbm::territoryMatches (ctx.territory2, country.abbreviated_name, country.name) && !ctx.territory2.isEmpty() && !ctx.bypass) result.filtered = true;
            if (ctx.hideTerritory3 && nbm::territoryMatches (ctx.territory3, country.abbreviated_name, country.name) && !ctx.territory3.isEmpty() && !ctx.bypass) result.filtered = true;
            if (ctx.hideTerritory4 && nbm::territoryMatches (ctx.territory4, country.abbreviated_name, country.name) && !ctx.territory4.isEmpty() && !ctx.bypass) result.filtered = true;
        }

        if (ctx.hideB4) {
            bool callB4onBand, countryB4onBand, gridB4onBand, continentB4onBand, CQZoneB4onBand, ITUZoneB4onBand;
            auto const& looked_up = logbook->countries()->lookup(deCall);
            logbook->match(deCall, ctx.mode, deGrid, looked_up, callB4onBand, countryB4onBand, gridB4onBand,
                           continentB4onBand, CQZoneB4onBand, ITUZoneB4onBand, ctx.currentBand);
            if (callB4onBand && !ctx.bypass) result.filtered = true;
        }

        if (ctx.hideEU || ctx.hideAS || ctx.hideNA || ctx.hideSA || ctx.hideAF || ctx.hideOC || ctx.hideAN) {
            auto const& looked_up = logbook->countries()->lookup(deCall);
            QString continent = AD1CCty::continent(looked_up.continent);
            if (ctx.hideEU && continent == "EU" && !ctx.bypass) result.filtered = true;
            if (ctx.hideAS && continent == "AS" && !ctx.bypass) result.filtered = true;
            if (ctx.hideNA && continent == "NA" && !ctx.bypass) result.filtered = true;
            if (ctx.hideSA && continent == "SA" && !ctx.bypass) result.filtered = true;
            if (ctx.hideAF && continent == "AF" && !ctx.bypass) result.filtered = true;
            if (ctx.hideOC && continent == "OC" && !ctx.bypass) result.filtered = true;
            if (ctx.hideAN && continent == "AN" && !ctx.bypass) result.filtered = true;
        }
    }

    return result;
}
