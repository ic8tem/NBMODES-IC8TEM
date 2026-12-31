#ifndef WORKWED_BEFORE_HPP_
#define WORKWED_BEFORE_HPP_

#include <QObject>
#include <QDateTime>
#include <QStringList>
#include <QSet>
#include <QMap>
#include <QVector>
#include <QDate>
#include "AD1CCty.hpp"
#include "HistoryFolder.hpp"
#include "NbmQsoCount.hpp"
#include "pimpl_h.hpp"

class Configuration;
class CountryDat;
class QString;
class QByteArray;

// NBMODES-IC8TEM: annullamento fittizio del log (serata FT8 Activity): QSO precedenti ignorati
namespace nbm
{
  void setWorkedCutoffUtc (QDateTime const&);   // non valida = nessun annullamento
  QDateTime workedCutoffUtc ();
  // filtro del log come JTDX: solo il nominativo attuale (vuoto = tutti) e QSO da una data/ora (non valida = tutti).
  // Restituisce true se e' cambiato (serve rileggere il log)
  bool setWorkedFilter (QString const& call, QDateTime const& from);
  QString workedFilterCall ();
  QDateTime workedFilterFrom ();
  // IC8TEM-Claude (9/12, voce 56): data/ora UTC scritta come AAAAMMGG[hh[mm[ss]]]; separatori ammessi (si tengono
  // solo le cifre), meno di 8 cifre o data impossibile = non valida (nessun filtro, ne' nella vista ne' nel
  // «gia' lavorato»: prima la vista confrontava il testo e il «gia' lavorato» lo scartava)
  QDateTime parseLogResetUtc (QString const& text);
  // data da cui contano i QSO: la piu' recente fra il filtro di Impostazioni › Generale e l'azzeramento
  // fittizio della finestra Log, se acceso
  QDateTime logResetFrom (QString const& filterFrom, bool fictOn, QString const& fictWhen);
}

class WorkedBefore final
  : public QObject
{
  Q_OBJECT

public:
  using Continent = AD1CCty::Continent;

  explicit WorkedBefore (Configuration const *);
  ~WorkedBefore ();

  Q_SLOT void reload ();
  // How often the log and history source files are checked for changes made by
  // other programs or other WSJT-X instances; zero or less disables the check.
  // Tests use this to make the check quick or to turn it off.
  void set_source_poll_interval (int milliseconds);
  // IC8TEM-Claude (22/12, voce 553): file non vuoto = il record va in quel file ADIF (log diviso della Multi Answer, con
  // la sua intestazione e lo stesso blocco) e non nel log; il QSO conta lo stesso come lavorato
  Q_SLOT bool add (QString const& call
                   , QString const& grid
                   , QString const& band
                   , QString const& mode
                   , QByteArray const& ADIF_record
                   , QString const& file = QString {});

  // Remove the log file (under the same lock as appends) and rescan.
  bool erase_log ();

  QString const& path () const;
  QString const& load_status () const;
  QString const& load_errors () const;
  static QStringList normalize_history_files (QStringList const&, QString const& primary_path);
  static HistoryFolders normalize_history_folders (HistoryFolders const&);
  AD1CCty const * countries () const;
  bool country_worked (QString const& country, QString const& mode, QString const& band,
                       AD1CCty::EntityView view) const;
  bool grid_worked (QString const& grid, QString const& mode, QString const& band) const;
  bool call_worked (QString const& call, QString const& mode, QString const& band) const;
  // NBMODES: prefisso WPX gia' lavorato (bands vuoto = qualunque banda)
  bool prefix_worked (QString const& prefix, QString const& mode, QStringList const& bands) const;
  // NBMODES: stato (USA, Canada, Russia, Giappone... tabella di JTDX) gia' lavorato
  bool state_worked (QString const& state, QString const& mode, QString const& band) const;
  // As call_worked, counting only QSOs made on one of days (their QSO_DATE,
  // UTC); an empty set counts every QSO.
  bool call_worked_on_days (QString const& call, QString const& mode, QString const& band,
                            QSet<QDate> const& days) const;
  // Number of different calls worked on band (any band if empty), any mode,
  // counting only QSOs made on one of days when the set is not empty.
  int calls_worked_on_days (QString const& band, QSet<QDate> const& days) const;
  bool continent_worked (Continent continent, QString const& mode, QString const& band) const;
  bool CQ_zone_worked (int CQ_zone, QString const& mode, QString const& band) const;
  bool ITU_zone_worked (int ITU_zone, QString const& mode, QString const& band) const;
  QString cty_version () const;

  // NBMODES-IC8TEM: QSO per banda (chiave BAND ADIF maiuscola, es. "40M") divisi in FT8, FT4, altri,
  // per un locatore, un DXCC (nome), un nominativo, una zona CQ/ITU (number) o un continente
  enum class CountKind {Grid, Dxcc, Call, CQZone, ITUZone, Continent};
  QMap<QString, QVector<int>> counts (CountKind, QString const& value, int number, Continent continent,
                                      bool confirmed_only) const;
  // quanti elementi diversi (locatori, DXCC...) per banda: FT8, FT4, altri, tutti; chiave "" = tutte le bande
  QMap<QString, QVector<int>> distinct_counts (CountKind, bool confirmed_only) const;
  bool has_confirmations () const;   // almeno un QSO confermato su LoTW nel log o nel rapporto LoTW
  // IC8TEM-Claude (10/12, voce 201): nomi DXCC (cty.dat, in maiuscolo) con almeno un QSO confermato su LoTW,
  // su una banda qualsiasi; una scansione sola del log (il chiamante la tiene finche' il log non si ricarica)
  QSet<QString> confirmed_dxcc () const;

  Q_SIGNAL void finished_loading (int worked_before_record_count, QString const, QString const& error) const;
  Q_SIGNAL void loading_started () const;
  // IC8TEM-Claude (29/12, voce 818): QSO e quadrati del log di NBMODES (e dei file della Multi Answer), da una partenza scelta;
  // modo vuoto = tutti. Non gli ADIF di altri programmi. Il segnale parte a ogni QSO e a ogni lettura
  nbm::qsocount::Count qso_count (QString const& mode = QString {}) const;
  bool qso_count_ready () const;   // il log e' stato letto almeno una volta
  void set_qso_count_start (quint32 seconds);   // nbm::qsocount::startSeconds, 0 = tutto il log
  Q_SIGNAL void qso_count_changed () const;
  // IC8TEM-Claude (22/12, voce 560): un file aggiuntivo (l'ADIF di un altro programma) non si legge: manca, e' su una
  // chiavetta staccata, e' chiuso da un altro programma o dentro non c'e' un log. Un avviso solo per file.
  enum HistoryFileIssue
  {
    HistoryFileGone,          // c'era e non c'e' piu': i suoi QSO gia' letti restano validi
    HistoryFileUnreadable,    // non si legge: si riprova da soli
    HistoryFileWithoutQsos    // si legge, ma non ci sono QSO
  };
  Q_SIGNAL void history_file_unavailable (QString const& path, int issue) const;

private:
  Q_SLOT void handle_loader_finished ();

  class impl;
  pimpl<impl> m_;
};

#endif
