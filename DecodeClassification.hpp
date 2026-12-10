// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef DECODE_CLASSIFICATION_HPP
#define DECODE_CLASSIFICATION_HPP

#include <functional>
#include <optional>

#include "Decoder/decodedtext.h"
#include "Network/LotWUsers.hpp"
#include "Radio.hpp"
#include "logbook/logbook.h"
#include "models/DecodeHighlightingModel.hpp"
#include "logbook/BandGroups.hpp"
#include "logbook/NbmLists.hpp"
#include "logbook/NbmNotify.hpp"

namespace nbm
{
  // 1/12 (IC8TEM: «se assegni un colore per una condizione, la devi mantenere»): locatore noto di un nominativo
  // quando la riga non lo contiene (prima quelli sentiti in aria in questa sessione, poi CALL3.TXT)
  inline std::function<QString (QString const&)>& knownGridLookup ()
  {
    static std::function<QString (QString const&)> f;
    return f;
  }
}

struct DecodeClassification
{
  struct WorkedBefore
  {
    bool call;
    bool entity;
    bool grid;
    bool continent;
    bool cqZone;
    bool ituZone;
  };

  QString sender;
  QString grid;
  std::optional<AD1CCty::Record> entity;
  std::optional<WorkedBefore> worked;
  std::optional<WorkedBefore> workedOnBand;
  std::optional<WorkedBefore> workedInGroup;   // NBMODES: su una banda del gruppo (HF/VHF/UHF/Up)
  QString prefix;                              // NBMODES: prefisso WPX
  bool newPrefix {false};
  DecodeHighlightingModel::HighlightTypes highlights;
};

inline DecodeClassification classifyDecode (DecodedText const& decoded, QString const& mode,
                                             QString const& band, LogBook const& logbook,
                                             LotWUsers const * lotw = nullptr)
{
  DecodeClassification result;
  decoded.deCallAndGrid (result.sender, result.grid);
  if (!Radio::is_callsign (result.sender))
    {
      result.sender.clear ();
      result.grid.clear ();
      return result;
    }
  if (!result.grid.contains (Radio::decoded_grid_pattern ())) result.grid.clear ();
  if (result.grid.isEmpty () && nbm::knownGridLookup ())
    {
      auto const g = nbm::knownGridLookup () (result.sender).left (4).toUpper ();
      if (g.size () == 4 && g.contains (Radio::decoded_grid_pattern ())) result.grid = g;
    }
  result.entity = logbook.countries ()->lookup (result.sender);
  // NBMODES: notifiche come JTDX: «per modo» scelto categoria per categoria
  auto const& rules = nbm::notifyRules ();
  bool anyPerMode = false;
  for (bool b : rules.perMode) anyPerMode = anyPerMode || b;
  auto match = [&] (QString const& modeToCheck, QString const& onBand) {
    DecodeClassification::WorkedBefore facts;
    logbook.match_exact (result.sender, modeToCheck, result.grid, *result.entity,
                         facts.call, facts.entity, facts.grid, facts.continent,
                         facts.cqZone, facts.ituZone, onBand);
    if (result.grid.isEmpty ()) facts.grid = true;
    return facts;
  };
  auto const anyAll = match ({}, {});
  auto const modeAll = anyPerMode ? match (mode, {}) : anyAll;
  std::optional<DecodeClassification::WorkedBefore> anyBand, modeBand;
  if (!band.isEmpty ())
    {
      anyBand = match ({}, band);
      modeBand = anyPerMode ? match (mode, band) : anyBand;
    }
  // gia' lavorato (barrato / nascosto): segue il «per modo» della riga dei nominativi
  result.worked = rules.perMode[nbm::NotifyCall] ? modeAll : anyAll;
  result.workedOnBand = rules.perMode[nbm::NotifyCall] ? modeBand : anyBand;
  using Highlight = DecodeHighlightingModel::Highlight;
  auto add = [&] (bool worked, Highlight type) {
    if (!worked) result.highlights.push_back (type);
  };
  auto pick = [&] (nbm::NotifyCat c, bool onBand) -> DecodeClassification::WorkedBefore const& {
    if (onBand) return rules.perMode[c] ? *modeBand : *anyBand;
    return rules.perMode[c] ? modeAll : anyAll;
  };
  add (pick (nbm::NotifyDXCC, false).entity, Highlight::DXCC);
  add (pick (nbm::NotifyGrid, false).grid, Highlight::Grid);
  add (pick (nbm::NotifyCall, false).call, Highlight::Call);
  add (anyAll.continent, Highlight::Continent);
  add (pick (nbm::NotifyCQZone, false).cqZone, Highlight::CQZone);
  add (pick (nbm::NotifyITUZone, false).ituZone, Highlight::ITUZone);
  if (anyBand)
    {
      add (pick (nbm::NotifyDXCC, true).entity, Highlight::DXCCBand);
      add (pick (nbm::NotifyGrid, true).grid, Highlight::GridBand);
      add (pick (nbm::NotifyCall, true).call, Highlight::CallBand);
      add (anyBand->continent, Highlight::ContinentBand);
      add (pick (nbm::NotifyCQZone, true).cqZone, Highlight::CQZoneBand);
      add (pick (nbm::NotifyITUZone, true).ituZone, Highlight::ITUZoneBand);
    }
  // stato dal locatore (tabella di JTDX); i colori per gruppo di bande sono tolti (30/11)
  if (!result.grid.isEmpty ())
    {
      auto const state = logbook.countries ()->findState (result.grid);
      if (!state.isEmpty ())
        {
          auto const& wb = logbook.worked_before ();
          QString const m = rules.perMode[nbm::NotifyState] ? mode : QString {};
          add (wb.state_worked (state, m, {}), Highlight::State);
          // IC8TEM-Claude (5/12, V9): banda di salita se c'e' una coppia crossband attiva
          if (!band.isEmpty ()) add (wb.state_worked (state, m, QString {logbook.alert_band (band)}), Highlight::StateBand);
        }
    }
  result.prefix = nbm::wpxPrefix (result.sender);
  if (!result.prefix.isEmpty ())
    {
      auto const& wb = logbook.worked_before ();
      QString const m = rules.perMode[nbm::NotifyPrefix] ? mode : QString {};
      if (!wb.prefix_worked (result.prefix, m, {}))
        {
          result.newPrefix = true;
          result.highlights.push_back (Highlight::NewPrefix);
        }
      if (!band.isEmpty () && !wb.prefix_worked (result.prefix, m, {QString {logbook.alert_band (band)}})) result.highlights.push_back (Highlight::PrefixBand);   // V9: salita
    }
  // NBMODES (C7): Ricercato, DXpedition, decodifica incerta
  {
    auto const entityName = result.entity ? result.entity->dxcc.name : QString {};
    // IC8TEM-Claude (10/12, voce 116): anche l'entita' WAE fra virgolette («"African Italy"» per IH9/IG9, «"Sicily"»)
    auto const waeName = result.entity && result.entity->wae.name != entityName ? result.entity->wae.name : QString {};
    auto listed = [&] (nbm::CallList const& list) {
      return list.matches (result.sender, entityName, result.grid)
        || (!waeName.isEmpty () && list.matches (result.sender, waeName, result.grid));
    };
    // IC8TEM-Claude (4/12, JTDX-2): anche le voci locatore (JN70), in entrambi gli elenchi come dice l'aiuto
    if (listed (nbm::wantedList ())) result.highlights.push_back (Highlight::Wanted);
    if (listed (nbm::dxpeditionList ())) result.highlights.push_back (Highlight::DXpedition);
    if (decoded.isLowConfidence ()) result.highlights.push_back (Highlight::Uncertain);
  }
  if (lotw && lotw->user (result.sender)) result.highlights.push_back (Highlight::LotW);
  result.highlights.push_back (Highlight::CQ);
  return result;
}

#endif
