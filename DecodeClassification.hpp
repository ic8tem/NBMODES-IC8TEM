// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef DECODE_CLASSIFICATION_HPP
#define DECODE_CLASSIFICATION_HPP

#include <optional>

#include "Decoder/decodedtext.h"
#include "Network/LotWUsers.hpp"
#include "Radio.hpp"
#include "logbook/logbook.h"
#include "models/DecodeHighlightingModel.hpp"
#include "logbook/BandGroups.hpp"
#include "logbook/NbmLists.hpp"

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
  result.entity = logbook.countries ()->lookup (result.sender);
  auto match = [&] (QString const& onBand) {
    DecodeClassification::WorkedBefore facts;
    logbook.match (result.sender, mode, result.grid, *result.entity,
                    facts.call, facts.entity, facts.grid, facts.continent,
                    facts.cqZone, facts.ituZone, onBand);
    if (result.grid.isEmpty ()) facts.grid = true;
    return facts;
  };
  result.worked = match ({});
  if (!band.isEmpty ()) result.workedOnBand = match (band);
  using Highlight = DecodeHighlightingModel::Highlight;
  auto add = [&] (bool worked, Highlight type) {
    if (!worked) result.highlights.push_back (type);
  };
  add (result.worked->entity, Highlight::DXCC);
  add (result.worked->grid, Highlight::Grid);
  add (result.worked->call, Highlight::Call);
  add (result.worked->continent, Highlight::Continent);
  add (result.worked->cqZone, Highlight::CQZone);
  add (result.worked->ituZone, Highlight::ITUZone);
  if (result.workedOnBand)
    {
      add (result.workedOnBand->entity, Highlight::DXCCBand);
      add (result.workedOnBand->grid, Highlight::GridBand);
      add (result.workedOnBand->call, Highlight::CallBand);
      add (result.workedOnBand->continent, Highlight::ContinentBand);
      add (result.workedOnBand->cqZone, Highlight::CQZoneBand);
      add (result.workedOnBand->ituZone, Highlight::ITUZoneBand);
    }
  // NBMODES: nuovo nel gruppo di bande e nuovo prefisso (C5, C6, C12)
  auto const group = nbm::bandGroup (band);
  if (group != nbm::BandGroup::None)
    {
      DecodeClassification::WorkedBefore g {true, true, true, true, true, true};
      logbook.match_group (result.sender, mode, result.grid, *result.entity, g.call, g.entity, g.grid,
                           nbm::bandsIn (group));
      result.workedInGroup = g;
      add (g.entity, Highlight::DXCCGroup);
      add (g.grid, Highlight::GridGroup);
      add (g.call, Highlight::CallGroup);
    }
  result.prefix = nbm::wpxPrefix (result.sender);
  if (!result.prefix.isEmpty () && !logbook.prefix_worked (result.prefix, mode))
    {
      result.newPrefix = true;
      result.highlights.push_back (Highlight::NewPrefix);
    }
  // NBMODES (C7): Ricercato, DXpedition, decodifica incerta
  {
    auto const entityName = result.entity ? result.entity->dxcc.name : QString {};
    if (nbm::wantedList ().matches (result.sender, entityName)) result.highlights.push_back (Highlight::Wanted);
    if (nbm::dxpeditionList ().matches (result.sender, entityName)) result.highlights.push_back (Highlight::DXpedition);
    if (decoded.isLowConfidence ()) result.highlights.push_back (Highlight::Uncertain);
  }
  if (lotw && lotw->user (result.sender)) result.highlights.push_back (Highlight::LotW);
  result.highlights.push_back (Highlight::CQ);
  return result;
}

#endif
