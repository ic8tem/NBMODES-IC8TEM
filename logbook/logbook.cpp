#include "logbook.h"
#include "logbook/NbmAdifState.hpp"   // IC8TEM-Claude (11/12, voce 255)
#include "logbook/NbmUsState.hpp"     // voce 841
#include "BandGroups.hpp"

#include <QDateTime>
#include "Configuration.hpp"
#include "AD1CCty.hpp"
#include "Multiplier.hpp"
#include "logbook/AD1CCty.hpp"
#include "models/CabrilloLog.hpp"
#include "models/FoxLog.hpp"
#include "logbook/AdifQso.hpp"

#include <QMutex>
#include <QMutexLocker>
#include <QSet>
#include "Logger.hpp"
#include "qt_helpers.hpp"   // IC8TEM-Claude (4/12, C16 misura): QString nel log

#include "moc_logbook.cpp"

namespace
{
  // IC8TEM-Claude (4/12, C16 misura): righe "C16 GRUPPO BANDE" nel log verboso, una sola volta per
  // (nominativo, banda) in tutta la sessione. match() puo' girare anche fuori dal thread della GUI: mutex.
  QMutex c16_mutex;
  QSet<QString> c16_logged;

  // vero la prima volta che si vede 'key' (e la si ricorda), falso dopo
  bool c16_first (QString const& key)
  {
    QMutexLocker lock {&c16_mutex};
    if (c16_logged.contains (key)) return false;
    c16_logged.insert (key);
    return true;
  }

  // IC8TEM-Claude (4/12, C16 misura): guardia VHF-up, (nominativo, banda) gia' cercati sulle altre bande del
  // gruppo senza trovarli lavorati. La chiave "resta nuovo" si registra solo quando la riga si scrive davvero;
  // questo insieme limita le ricerche e si svuota quando il log cambia (QSO aggiunto o log ricaricato)
  QSet<QString> c16_checked_none;

  bool c16_checked (QString const& key)
  {
    QMutexLocker lock {&c16_mutex};
    return c16_logged.contains (key) || c16_checked_none.contains (key);
  }

  void c16_mark_none (QString const& key)
  {
    QMutexLocker lock {&c16_mutex};
    c16_checked_none.insert (key);
  }

  void c16_log_changed ()
  {
    QMutexLocker lock {&c16_mutex};
    c16_checked_none.clear ();
  }
}

void LogBook::setCallWorkedByGroup (bool on)
{
  // IC8TEM-Claude (4/12, C16 misura): solo quando lo stato cambia (o la prima volta, dalle impostazioni all'avvio)
  static bool first = true;
  if (first || on != callByGroup_)
    LOG_INFO ("C16 GRUPPO BANDE: opzione " << (on ? "accesa" : "spenta") << (first ? " (all'avvio)" : ""));
  first = false;
  callByGroup_ = on;
}

LogBook::LogBook (Configuration const * configuration)
  : config_ {configuration}
  , worked_before_ {configuration}
{
  Q_ASSERT (configuration);
  connect (&worked_before_, &WorkedBefore::finished_loading, this, &LogBook::finished_loading);
  // IC8TEM-Claude (4/12, C16 misura): log ricaricato, le ricerche "nessun'altra banda" si rifanno
  connect (&worked_before_, &WorkedBefore::finished_loading, this, [] () { c16_log_changed (); });
  connect (&worked_before_, &WorkedBefore::loading_started, this, &LogBook::loading_started);
  connect (&worked_before_, &WorkedBefore::history_file_unavailable, this, &LogBook::history_file_unavailable);   // voce 560
}

LogBook::~LogBook ()
{
}

void LogBook::match (QString const& call, QString const& mode, QString const& grid,
                     AD1CCty::Record const& looked_up,
                     bool& callB4,
                     bool& countryB4,
                     bool& gridB4,
                     bool& continentB4,
                     bool& CQZoneB4,
                     bool& ITUZoneB4,
                     QString const& band) const
{
  // Default every flag so callers reading them after an empty call see defined
  // values: "not worked" for call/grid, and "do not flag" for entity-derived
  // categories (mirroring the unknown-entity policy below).
  callB4 = false;
  gridB4 = false;
  countryB4 = true;
  continentB4 = true;
  CQZoneB4 = true;
  ITUZoneB4 = true;
  if (call.size() > 0)
    {
      auto const& mode_to_check = (config_ && !config_->highlight_by_mode ()) ? QString {} : mode;
      match_exact (call, mode_to_check, grid, looked_up, callB4, countryB4, gridB4, continentB4, CQZoneB4, ITUZoneB4, band);
    }
}

void LogBook::match_exact (QString const& call, QString const& mode_to_check, QString const& grid,
                           AD1CCty::Record const& looked_up,
                           bool& callB4, bool& countryB4, bool& gridB4,
                           bool& continentB4, bool& CQZoneB4, bool& ITUZoneB4,
                           QString const& requestedBand) const
{
  // IC8TEM-Claude (5/12, V9): banda di salita se c'e' una coppia crossband attiva (alias vuoto: la stessa)
  auto const& band = alert_band (requestedBand);
  callB4 = false;
  gridB4 = false;
  countryB4 = true;
  continentB4 = true;
  CQZoneB4 = true;
  ITUZoneB4 = true;
  if (call.size() > 0)
    {
      callB4 = worked_before_.call_worked (call, mode_to_check, band);
      gridB4 = worked_before_.grid_worked(grid, mode_to_check, band);
      auto const view = entity_view ();
      auto const& countryName = looked_up.identity (view).name;
      if (countryName.size ())
        {
          countryB4 = worked_before_.country_worked (countryName, mode_to_check, band, view);
          continentB4 = worked_before_.continent_worked (looked_up.continent, mode_to_check, band);
          CQZoneB4 = worked_before_.CQ_zone_worked (looked_up.CQ_zone, mode_to_check, band);
          ITUZoneB4 = worked_before_.ITU_zone_worked (looked_up.ITU_zone, mode_to_check, band);
        }
      else
        {
          countryB4 = true;  // we don't want to flag unknown entities
          continentB4 = true;
          CQZoneB4 = true;
          ITUZoneB4 = true;
        }
      // 1.1.0: gia' lavorato per gruppi di bande (HF / VHF-up). Richiesta del 2/12 09:56: sulle bande VHF e su
      // il criterio del gruppo non si sovrappone a DXCC e quadrati: se la stazione e' un DXCC nuovo o un
      // quadrato nuovo su questa banda resta «non lavorata» (si vede, si chiama e ha i colori del nuovo)
      if (!callB4 && callByGroup_ && band.size ())
        {
          auto const& group = nbm::workedGroupBands (band);
          bool const vhfUp = group.contains (QStringLiteral ("2M"));
          bool const newHere = !countryB4 || (!grid.isEmpty () && !gridB4);
          if (!(vhfUp && newHere))
            {
              for (auto const& b : group)
                if (worked_before_.call_worked (call, mode_to_check, b))
                  {
                    callB4 = true;
                    // IC8TEM-Claude (4/12, C16 misura): una volta per (nominativo, banda) nella sessione
                    if (c16_first ("W|" + call + '|' + band.toUpper ()))
                      LOG_INFO ("C16 GRUPPO BANDE: " << call << " lavorato su " << b << " conta come lavorato su "
                                << band.toUpper () << " (gruppo " << (vhfUp ? "VHF-up" : "HF") << ")");
                    break;
                  }
            }
          else
            {
              // IC8TEM-Claude (4/12, C16 misura): la guardia VHF-up lo tiene nuovo. Le ricerche sulle altre bande
              // si fanno una volta per (nominativo, banda) finche' il log non cambia; la riga si scrive una volta
              // sola nella sessione e la sua chiave si registra solo quando la riga c'e' davvero
              QString const key {"N|" + call + '|' + band.toUpper ()};
              if (!c16_checked (key))
                {
                  bool found = false;
                  for (auto const& b : group)
                    if (b != band.toUpper () && worked_before_.call_worked (call, mode_to_check, b))
                      {
                        found = true;
                        if (c16_first (key))
                          LOG_INFO ("C16 GRUPPO BANDE: " << call << " resta nuovo su " << band.toUpper () << " ("
                                    << (!countryB4 ? "DXCC nuovo" : "quadrato nuovo") << ") anche se lavorato su " << b);
                        break;
                      }
                  if (!found) c16_mark_none (key);
                }
            }
        }
    }
}

bool LogBook::add (QString const& call
                   , QString const& grid
                   , QString const& band
                   , QString const& mode
                   , QByteArray const& ADIF_record
                   , QString const& file)
{
  c16_log_changed ();   // IC8TEM-Claude (4/12, C16 misura): nuovo QSO, le ricerche "nessun'altra banda" si rifanno
  return worked_before_.add (call, grid, band, mode, ADIF_record, file);
}

void LogBook::rescan ()
{
  worked_before_.reload ();
}

QString const LogBook::cty_version() const
{
  return worked_before_.cty_version();
}

QByteArray LogBook::QSOToADIF (QString const& hisCall, QString const& hisGrid, QString const& mode,
                               QString const& rptSent, QString const& rptRcvd, QDateTime const& dateTimeOn,
                               QDateTime const& dateTimeOff, QString const& band, QString const& comments,
                               QString const& name, QString const& strDialFreq, QString const& myCall,
                               QString const& myGrid, QString const& txPower, QString const& operator_call,
                               QString const& xSent, QString const& xRcvd, QString const& propmode,
                               QString const& satellite, QString const& satmode, QString const& freqRx,
                               SpecialOperatingActivity activity, QString const& bandRx)
{
  auto contest = AdifQso::Contest::None;
  switch (activity)
    {
    case Configuration::SpecialOperatingActivity::FIELD_DAY:
      contest = AdifQso::Contest::FieldDay;
      break;
    case Configuration::SpecialOperatingActivity::RTTY:
      contest = AdifQso::Contest::Rtty;
      break;
    default:
      break;
    }
  auto record = AdifQso::to_adif (hisCall, hisGrid, mode, rptSent, rptRcvd, dateTimeOn, dateTimeOff,
                                  band, comments, name, strDialFreq, myCall, myGrid, txPower, operator_call,
                                  xSent, xRcvd, propmode, satellite, satmode, freqRx, contest, bandRx);
  // IC8TEM-Claude (11/12, voce 255, JTDX rc4): stato USA dal locatore nel campo STATE
  if (hisGrid.size () >= 4 && countries ())
    record = nbm::adifWithUsState (record, countries ()->lookup (hisCall).dxcc.primary_prefix,
                                   nbm::usState (*countries (), hisCall, hisGrid));   // voce 841: anche da CALL3
  return record;
}

CabrilloLog * LogBook::contest_log ()
{
  // lazy create of Cabrillo log object instance
  if (!contest_log_)
    {
      contest_log_.reset (new CabrilloLog {config_});
      if (!multiplier_)
        {
          multiplier_.reset (new Multiplier {countries ()});
        }
      connect (contest_log_.data (), &CabrilloLog::data_changed, [this] () {
          multiplier_->reload (contest_log_.data ());
        });
    }
  return contest_log_.data ();
}

Multiplier const * LogBook::multiplier () const
{
  // lazy create of Multiplier object instance
  if (!multiplier_)
    {
      multiplier_.reset (new Multiplier {countries ()});
    }
  return multiplier_.data ();
}

FoxLog * LogBook::fox_log ()
{
  // lazy create of Fox log object instance
  if (!fox_log_)
    {
      fox_log_.reset (new FoxLog {config_});
    }
  return fox_log_.data ();
}

AD1CCty::EntityView LogBook::entity_view () const
{
  return config_ && config_->include_WAE_entities () ? AD1CCty::EntityView::WAE : AD1CCty::EntityView::DXCC;
}

void LogBook::match_group (QString const& call, QString const& mode, QString const& grid,
                           AD1CCty::Record const& looked_up, bool& callB4, bool& countryB4, bool& gridB4,
                           QStringList const& bands) const
{
  callB4 = gridB4 = countryB4 = true;   // gruppo vuoto o sconosciuto: niente da segnalare
  if (call.isEmpty () || bands.isEmpty ()) return;
  auto const& mode_to_check = (config_ && !config_->highlight_by_mode ()) ? QString {} : mode;
  auto const view = entity_view ();
  auto const& countryName = looked_up.identity (view).name;
  callB4 = gridB4 = false;
  countryB4 = countryName.isEmpty ();
  for (auto const& b : bands)
    {
      auto const band = b.toLower ();
      if (!callB4) callB4 = worked_before_.call_worked (call, mode_to_check, band);
      if (!gridB4) gridB4 = grid.isEmpty () || worked_before_.grid_worked (grid, mode_to_check, band);
      if (!countryB4) countryB4 = worked_before_.country_worked (countryName, mode_to_check, band, view);
      if (callB4 && gridB4 && countryB4) break;
    }
}

bool LogBook::prefix_worked (QString const& prefix, QString const& mode, QStringList const& bands) const
{
  auto const& mode_to_check = (config_ && !config_->highlight_by_mode ()) ? QString {} : mode;
  return worked_before_.prefix_worked (prefix, mode_to_check, bands);
}
