// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 34 / V8, parte senza rete): stato DXCC dal log LOCALE (nessun Club Log online):
// lavorato / confermato LoTW / mai lavorato (ATNO), sulla banda e in totale; decisione dell'avviso
// «ATNO» o «nuovo sulla banda» e freno contro le ripetizioni. Logica pura, provata in test_nbm_dxcc_alert.
// Confermato = LOTW_QSL_RCVD=Y nel log oppure QSL_RCVD=Y nel rapporto LoTW (stessa regola della finestra
// «Locatori e DXCC», WorkedBefore::counts).
#ifndef NBM_DXCC_STATUS_HPP
#define NBM_DXCC_STATUS_HPP

#include <QCoreApplication>
#include <QHash>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>

#include "logbook/WorkedBefore.hpp"

namespace nbm
{
  struct DxccStatus
  {
    QString country;               // nome DXCC (cty.dat); vuoto = paese sconosciuto
    bool worked {false};           // lavorato su una banda qualsiasi
    bool confirmed {false};        // confermato LoTW su una banda qualsiasi
    bool workedBand {false};       // lavorato sulla banda
    bool confirmedBand {false};    // confermato LoTW sulla banda
    QStringList bandsWorked;       // bande ADIF maiuscole (es. "20M"), in ordine
    QStringList bandsConfirmed;
    // IC8TEM-Claude (11/12, voce 34 seguito): stato unito con Club Log (NbmClubLogDxcc.hpp): Club Log conta anche
    // le QSL cartacee, quindi «confermato» non e' piu' solo LoTW
    bool clubLog {false};

    bool known () const {return !country.isEmpty ();}
    bool atno () const {return known () && !worked;}                  // All Time New One
    bool newBand () const {return known () && worked && !workedBand;}  // paese lavorato, ma non su questa banda
  };

  // banda come nel log ADIF: "20m" -> "20M"
  inline QString dxccBandKey (QString const& band) {return band.trimmed ().toUpper ();}

  // dalle tabelle di WorkedBefore::counts (banda -> QSO per FT8, FT4, altri)
  inline DxccStatus dxccStatusFrom (QString const& country, QMap<QString, QVector<int>> const& worked,
                                    QMap<QString, QVector<int>> const& confirmed, QString const& band)
  {
    DxccStatus s;
    s.country = country.trimmed ();
    if (!s.known ()) return s;
    auto const key = dxccBandKey (band);
    auto total = [] (QVector<int> const& v) {int n = 0; for (int x : v) n += x; return n;};
    for (auto it = worked.cbegin (); it != worked.cend (); ++it)
      if (total (it.value ()) > 0)
        {
          s.worked = true;
          s.bandsWorked << dxccBandKey (it.key ());
          if (!key.isEmpty () && dxccBandKey (it.key ()) == key) s.workedBand = true;
        }
    for (auto it = confirmed.cbegin (); it != confirmed.cend (); ++it)
      if (total (it.value ()) > 0)
        {
          s.confirmed = true;
          s.bandsConfirmed << dxccBandKey (it.key ());
          if (!key.isEmpty () && dxccBandKey (it.key ()) == key) s.confirmedBand = true;
        }
    return s;
  }

  // dal log caricato (rispetta il filtro e l'azzeramento fittizio del log: WorkedBefore li applica gia')
  inline DxccStatus dxccStatus (WorkedBefore const& wb, QString const& country, QString const& band)
  {
    if (country.trimmed ().isEmpty ()) return {};
    using K = WorkedBefore::CountKind;
    return dxccStatusFrom (country,
                           wb.counts (K::Dxcc, country, 0, AD1CCty::Continent::UN, false),
                           wb.counts (K::Dxcc, country, 0, AD1CCty::Continent::UN, true), band);
  }

  // totale del log: DXCC diversi lavorati e confermati LoTW (band vuota = tutte le bande)
  inline QPair<int, int> dxccTotals (WorkedBefore const& wb, QString const& band = {})
  {
    using K = WorkedBefore::CountKind;
    auto const w = wb.distinct_counts (K::Dxcc, false);
    auto const c = wb.distinct_counts (K::Dxcc, true);
    auto pick = [&band] (QMap<QString, QVector<int>> const& m) {
        for (auto it = m.cbegin (); it != m.cend (); ++it)
          if (dxccBandKey (it.key ()) == dxccBandKey (band) && it.value ().size () > 3) return it.value ()[3];
        return 0;
      };
    return {pick (w), pick (c)};
  }

  enum class DxccAlertKind {None, Atno, NewBand};

  inline DxccAlertKind dxccAlertKind (DxccStatus const& s, bool alertAtno, bool alertNewBand)
  {
    if (alertAtno && s.atno ()) return DxccAlertKind::Atno;
    if (alertNewBand && s.newBand ()) return DxccAlertKind::NewBand;
    return DxccAlertKind::None;
  }

  // testo dello stato (notifica, barra di stato, registro)
  inline QString dxccStatusText (DxccStatus const& s, QString const& band)
  {
    auto tr = [] (char const * t) {return QCoreApplication::translate ("nbm::DxccAlert", t);};
    if (!s.known ()) return tr ("unknown DXCC");
    if (s.atno ()) return tr ("%1: never worked (ATNO)").arg (s.country);
    auto const b = band.trimmed ().toLower ();
    if (s.newBand ())
      return (s.confirmed ? (s.clubLog ? tr ("%1: new on %2 (worked on %3, confirmed on Club Log)")
                                       : tr ("%1: new on %2 (worked on %3, confirmed on LoTW)"))
                          : tr ("%1: new on %2 (worked on %3, not confirmed)"))
        .arg (s.country, b, s.bandsWorked.join (' ').toLower ());
    if (s.confirmedBand)
      return (s.clubLog ? tr ("%1: confirmed on %2 (Club Log)") : tr ("%1: confirmed on LoTW on %2")).arg (s.country, b);
    return tr ("%1: worked on %2, not confirmed").arg (s.country, b);
  }

  // freno: lo stesso paese sulla stessa banda si annuncia una volta ogni intervallo (di serie 10 minuti)
  class DxccAlertThrottle
  {
  public:
    explicit DxccAlertThrottle (qint64 intervalMs = 10 * 60 * 1000) : interval_ {intervalMs} {}
    bool allow (QString const& country, QString const& band, qint64 nowMs)
    {
      auto const key = country.trimmed ().toUpper () + '|' + dxccBandKey (band);
      auto it = last_.find (key);
      if (it != last_.end () && nowMs - it.value () < interval_) return false;
      last_[key] = nowMs;
      return true;
    }
    // IC8TEM-Claude (9/12, voce 89): solo lettura, stesso criterio di allow (); serve a non contare nel log
    // per un paese e una banda gia' frenati (il risultato era comunque vuoto)
    bool blocked (QString const& country, QString const& band, qint64 nowMs) const
    {
      auto const it = last_.constFind (country.trimmed ().toUpper () + '|' + dxccBandKey (band));
      return it != last_.cend () && nowMs - it.value () < interval_;
    }
    void clear () {last_.clear ();}
  private:
    qint64 interval_;
    QHash<QString, qint64> last_;
  };
}

#endif
