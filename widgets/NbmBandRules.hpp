#ifndef NBM_BAND_RULES_HPP_
#define NBM_BAND_RULES_HPP_

// IC8TEM-Claude (7/12, voce 16, IC8TEM: «applicare davvero i modi per banda (warn/restrizione) leggendo questi
// default, e l'export ADIF dell'estratto»). Funzioni pure, provate da test_nbm_band_rules:
//  - ruleBandKey: la chiave NBM/Rules/Modes/<banda> della frequenza (144, 432, 1296; vuota per le altre bande);
//  - ruleAllows: il modo e' fra quelli del regolamento? (regola vuota = modo libero);
//  - adifExtract: i QSO di un file ADIF con QSO_DATE/TIME_ON (UTC) dentro [fromUtc, toUtc], con un'intestazione.

#include <QDate>
#include <QDateTime>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QTime>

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

  inline QString adifExtract (QString const& adif, QDateTime const& fromUtc, QDateTime const& toUtc, int * count = nullptr)
  {
    if (count) *count = 0;
    QString body = adif;
    QRegularExpression eoh {QStringLiteral ("<eoh>"), QRegularExpression::CaseInsensitiveOption};
    auto h = eoh.match (body);
    if (h.hasMatch ()) body = body.mid (h.capturedEnd ());
    QString out = QStringLiteral ("NBMODES-IC8TEM FT8 Activity extract %1 - %2 UTC\n<adif_ver:5>3.1.4\n<programid:14>NBMODES-IC8TEM\n<eoh>\n")
      .arg (fromUtc.toUTC ().toString (QStringLiteral ("yyyy-MM-dd HH:mm")), toUtc.toUTC ().toString (QStringLiteral ("HH:mm")));
    QRegularExpression eor {QStringLiteral ("<eor>"), QRegularExpression::CaseInsensitiveOption};
    int pos = 0;
    for (auto it = eor.globalMatch (body); it.hasNext (); )
      {
        auto m = it.next ();
        QString const rec = body.mid (pos, m.capturedStart () - pos).trimmed ();
        pos = m.capturedEnd ();
        auto const d = QDate::fromString (adifField (rec, QStringLiteral ("qso_date")), QStringLiteral ("yyyyMMdd"));
        auto t = adifField (rec, QStringLiteral ("time_on"));
        if (t.size () == 4) t += QStringLiteral ("00");
        auto const tm = QTime::fromString (t, QStringLiteral ("HHmmss"));
        if (!d.isValid () || !tm.isValid ()) continue;
        QDateTime const when {d, tm, Qt::UTC};
        if (when < fromUtc.toUTC () || when > toUtc.toUTC ()) continue;
        out += rec + QStringLiteral (" <eor>\n");
        if (count) ++*count;
      }
    return out;
  }
}

#endif
