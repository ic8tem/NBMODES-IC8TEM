#ifndef NBM_BAND_RULES_HPP_
#define NBM_BAND_RULES_HPP_

// IC8TEM-Claude (7/12, voce 16, IC8TEM: «applicare davvero i modi per banda (warn/restrizione) leggendo questi
// default, e l'export ADIF dell'estratto»). Funzioni pure, provate da test_nbm_band_rules:
//  - ruleBandKey: la chiave NBM/Rules/Modes/<banda> della frequenza (144, 432, 1296; vuota per le altre bande);
//  - ruleAllows: il modo e' fra quelli del regolamento? (regola vuota = modo libero);
//  - adifExtract: i QSO di uno o piu' testi ADIF con QSO_DATE/TIME_ON (UTC) dentro [fromUtc, toUtc], con un'intestazione
//    sola; un QSO gia' uscito da un altro testo (nominativo, banda, modo, data, ora e minuto) non si ripete (voce 595).

#include <QDate>
#include <QDateTime>
#include <QPair>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTime>
#include <QVector>
#include <algorithm>

#include "../logbook/NbmAdifTime.hpp"   // voce 729

namespace nbm
{
  inline QString ruleBandKey (double mhz)
  {
    if (mhz >= 144.0 && mhz <= 146.0) return QStringLiteral ("144");
    if (mhz >= 430.0 && mhz <= 440.0) return QStringLiteral ("432");
    if (mhz >= 1240.0 && mhz <= 1300.0) return QStringLiteral ("1296");
    return {};
  }

  inline bool ruleAllows (QString const& rule, QString const& mode)
  {
    auto const allowed = rule.split (QLatin1Char (','), Qt::SkipEmptyParts);
    if (allowed.isEmpty ()) return true;   // modo libero
    for (auto const& a : allowed)
      if (a.trimmed ().compare (mode.trimmed (), Qt::CaseInsensitive) == 0) return true;
    return false;
  }

  // valore del campo ADIF <name:len> dentro un record (vuoto se manca)
  inline QString adifField (QString const& rec, QString const& name)
  {
    QRegularExpression re {QStringLiteral ("<%1:(\\d+)(?::[^>]*)?>").arg (name), QRegularExpression::CaseInsensitiveOption};
    auto m = re.match (rec);
    if (!m.hasMatch ()) return {};
    return rec.mid (m.capturedEnd (), m.captured (1).toInt ());
  }

  // voce 595: un record senza l'intestazione che puo' avere davanti (il primo del file, o di un file accodato a mano)
  inline QString adifRecordBody (QString const& rec)
  {
    int const eoh = rec.lastIndexOf (QStringLiteral ("<eoh>"), -1, Qt::CaseInsensitive);
    return (eoh < 0 ? rec : rec.mid (eoh + 5)).trimmed ();
  }

  // IC8TEM-Claude (22/12, voce 595): col log diviso della Multi Answer i QSO della serata stanno in piu' file, ognuno con
  // la sua intestazione. Con piu' testi i QSO escono in ordine di ora; con uno solo nell'ordine del file, come prima.
  // Fra testi diversi lo stesso QSO esce una volta (resta quello del primo testo, il log di sempre). Dentro un testo si
  // toglie solo il record identico: due registrazioni dello stesso QSO con dati diversi restano, e' l'operatore a scegliere.
  inline QString adifExtract (QStringList const& sources, QDateTime const& fromUtc, QDateTime const& toUtc, int * count = nullptr)
  {
    if (count) *count = 0;
    QString out = QStringLiteral ("NBMODES-IC8TEM FT8 Activity extract %1 - %2 UTC\n<adif_ver:5>3.1.4\n<programid:14>NBMODES-IC8TEM\n<eoh>\n")
      .arg (fromUtc.toUTC ().toString (QStringLiteral ("yyyy-MM-dd HH:mm")), toUtc.toUTC ().toString (QStringLiteral ("HH:mm")));
    QRegularExpression const eor {QStringLiteral ("<eor>"), QRegularExpression::CaseInsensitiveOption};
    QVector<QPair<QDateTime, QString>> found;
    QSet<QString> seen;      // QSO gia' usciti dai testi di prima
    for (auto const& adif : sources)
      {
        QSet<QString> here;    // QSO di questo testo
        QSet<QString> records; // e i suoi record, per quelli identici
        int pos = 0;
        for (auto it = eor.globalMatch (adif); it.hasNext (); )
          {
            auto const m = it.next ();
            QString const rec = adifRecordBody (adif.mid (pos, m.capturedStart () - pos));
            pos = m.capturedEnd ();
            auto const d = nbm::adiftime::date (adifField (rec, QStringLiteral ("qso_date")));
            auto t = adifField (rec, QStringLiteral ("time_on"));
            if (t.size () == 4) t += QStringLiteral ("00");
            auto const tm = nbm::adiftime::time (t);
            if (!d.isValid () || !tm.isValid ()) continue;
            QDateTime const when {d, tm, Qt::UTC};
            if (when < fromUtc.toUTC () || when > toUtc.toUTC ()) continue;
            auto const call = adifField (rec, QStringLiteral ("call")).trimmed ().toUpper ();
            auto mode = adifField (rec, QStringLiteral ("submode")).trimmed ().toUpper ();
            if (mode.isEmpty ()) mode = adifField (rec, QStringLiteral ("mode")).trimmed ().toUpper ();
            auto const key = QStringList {call, adifField (rec, QStringLiteral ("band")).trimmed ().toUpper (), mode
                                          , when.toString (QStringLiteral ("yyyyMMddHHmm"))}.join ('|');
            if (records.contains (rec) || (!call.isEmpty () && seen.contains (key))) continue;
            records.insert (rec);
            here.insert (key);
            found.append ({when, rec});
          }
        seen.unite (here);
      }
    if (sources.size () > 1)
      std::stable_sort (found.begin (), found.end (), [] (QPair<QDateTime, QString> const& a, QPair<QDateTime, QString> const& b) {
          return a.first < b.first;});
    for (auto const& qso : found) out += qso.second + QStringLiteral (" <eor>\n");
    if (count) *count = found.size ();
    return out;
  }

  inline QString adifExtract (QString const& adif, QDateTime const& fromUtc, QDateTime const& toUtc, int * count = nullptr)
  {
    return adifExtract (QStringList {adif}, fromUtc, toUtc, count);
  }
}

#endif
