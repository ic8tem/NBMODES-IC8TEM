// -*- Mode: C++ -*-
/*
 * From an ADIF file and cty.dat, get a call's DXCC entity and its worked before status
 */

#ifndef LOG_BOOK_H_
#define LOG_BOOK_H_

#include <QObject>
#include <QString>
#include <QScopedPointer>

#include "WorkedBefore.hpp"
#include "SpecialOperatingActivity.hpp"

class Configuration;
class QByteArray;
class QDateTime;
class CabrilloLog;
class Multiplier;
class FoxLog;

class LogBook final
  : public QObject
{
  Q_OBJECT

private:
  static inline bool callByGroup_ {false};
public:
  LogBook (Configuration const *);
  ~LogBook ();
  QString const& path () const {return worked_before_.path ();}
  QString const& load_status () const {return worked_before_.load_status ();}
  QString const& load_errors () const {return worked_before_.load_errors ();}
  bool add (QString const& call
            , QString const& grid
            , QString const& band
            , QString const& mode
            , QByteArray const& ADIF_record
            , QString const& file = QString {});   // voce 553: file = log diviso della Multi Answer
  AD1CCty const * countries () const {return worked_before_.countries ();}
  // IC8TEM-Claude (10/12, voce 116): entita' usata per «paese gia' lavorato» (WAE se in Impostazioni sono
  // accese le entita' WAE, altrimenti DXCC); chi mostra il paese accanto al «nuovo» deve usare la stessa
  AD1CCty::EntityView entity_view () const;
  WorkedBefore const& worked_before () const {return worked_before_;}
  void set_qso_count_start (quint32 seconds) {worked_before_.set_qso_count_start (seconds);}   // voce 818
  // Call worked on band (any mode; any band if band is empty), counting only
  // QSOs made on one of days (UTC) when the set is not empty.
  bool call_worked_on_band (QString const& call, QString const& band, QSet<QDate> const& days) const
  {
    return worked_before_.call_worked_on_days (call, QString {}, alert_band (band), days);
  }
  // Number of different calls worked on band (any mode), as above.
  int calls_worked_on_band (QString const& band, QSet<QDate> const& days) const
  {
    return worked_before_.calls_worked_on_days (alert_band (band), days);
  }
  // IC8TEM-Claude (5/12, V9): con una coppia crossband attiva i QSO si registrano sulla banda di
  // salita (13cm per QO-100): gia' lavorato, nuova banda e colori si cercano li', non sulla banda
  // di ricezione (3cm). from vuoto = nessuna sostituzione (sempre, senza crossband).
  void set_band_alias (QString const& from, QString const& to)
  {
    alias_from_ = to.isEmpty () ? QString {} : from;
    alias_to_ = to;
  }
  QString const& alert_band (QString const& band) const
  {
    return !alias_from_.isEmpty () && band == alias_from_ ? alias_to_ : band;
  }
  void rescan ();
  // 1.1.0: «gia' lavorato» per gruppi di bande (HF 1,8-28 MHz, VHF-up da 50 MHz): un nominativo lavorato su una
  // banda del gruppo conta come lavorato su tutte le bande del gruppo (filtri, «ignora», colori del nominativo)
  // IC8TEM-Claude (4/12, C16 misura): definita in logbook.cpp, scrive "C16 GRUPPO BANDE: opzione ..." nel verboso
  static void setCallWorkedByGroup (bool on);
  static bool callWorkedByGroup () {return callByGroup_;}
  bool erase_log () {return worked_before_.erase_log ();}
  void match (QString const& call, QString const& mode, QString const& grid,
              AD1CCty::Record const&, bool& callB4, bool& countryB4,
              bool &gridB4, bool &continentB4, bool& CQZoneB4, bool& ITUZoneB4,
              QString const& currentBand = QString {}) const;
  // NBMODES: come match, ma il modo da controllare e' quello passato (vuoto = qualunque modo),
  // per le notifiche «per modo» scelte categoria per categoria
  void match_exact (QString const& call, QString const& mode_to_check, QString const& grid,
                    AD1CCty::Record const&, bool& callB4, bool& countryB4,
                    bool &gridB4, bool &continentB4, bool& CQZoneB4, bool& ITUZoneB4,
                    QString const& band) const;
  // NBMODES: gia' lavorato su una qualunque banda del gruppo (HF/VHF/UHF/Up)
  void match_group (QString const& call, QString const& mode, QString const& grid,
                    AD1CCty::Record const&, bool& callB4, bool& countryB4, bool& gridB4,
                    QStringList const& bands) const;
  // NBMODES: prefisso WPX gia' lavorato (bands vuoto = tutte le bande)
  bool prefix_worked (QString const& prefix, QString const& mode, QStringList const& bands = {}) const;
  QByteArray QSOToADIF (QString const& hisCall, QString const& hisGrid, QString const& mode,
                        QString const& rptSent, QString const& rptRcvd, QDateTime const& dateTimeOn,
                        QDateTime const& dateTimeOff, QString const& band, QString const& comments,
                        QString const& name, QString const& strDialFreq, QString const& myCall,
                        QString const& m_myGrid, QString const& m_txPower, QString const& operator_call,
                        QString const& xSent, QString const& xRcvd, QString const& propmode,
                        QString const& satellite, QString const& satmode, QString const& freqRx,
                        SpecialOperatingActivity activity,
                        QString const& bandRx = QString {});   // IC8TEM-Claude (5/12, V9): BAND_RX

  QString const cty_version() const;

  Q_SIGNAL void finished_loading (int worked_before_record_count, QString const cty_version, QString const& error) const;
  Q_SIGNAL void loading_started () const;
  Q_SIGNAL void history_file_unavailable (QString const& path, int issue) const;   // voce 560: WorkedBefore::HistoryFileIssue

  CabrilloLog * contest_log ();
  Multiplier const * multiplier () const;
  FoxLog * fox_log ();

private:
  Configuration const * config_;
  WorkedBefore worked_before_;
  QScopedPointer<CabrilloLog> contest_log_;
  QScopedPointer<Multiplier> mutable multiplier_;
  QScopedPointer<FoxLog> fox_log_;
  QString alias_from_;   // V9: banda di ricezione della coppia crossband
  QString alias_to_;     // V9: banda di salita
};

#endif
