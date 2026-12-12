// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (7/12, bozzetto approvato, IC8TEM: «puoi copiare il sistema di log di mshv-ic8tem»): la parte pura
// della finestra Log (come HvLogW di MSHV-IC8TEM), sul file ADIF di NBMODES (wsjtx_log.adi), cosi' «gia' lavorato»
// e il resto del programma continuano a leggerlo. Provata da test_nbm_logbook.
#ifndef NBM_LOGBOOK_HPP
#define NBM_LOGBOOK_HPP

#include <QDate>
#include <QHash>
#include <QList>
#include <QMap>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QTime>

#include <algorithm>
#include <functional>

namespace nbm
{
  namespace logbook
  {
    // valore di un campo ADIF (vuoto se manca), nome senza distinzione di maiuscole
    // IC8TEM-Claude (9/12, voce 89): espressione del campo compilata una volta per nome e per thread (prima a
    // ogni chiamata: con 30.000 QSO l'info nominativo bloccava la finestra 1,6-1,8 s). Stesso risultato
    inline QRegularExpression const& fieldRe (QString const& name)
    {
      thread_local QHash<QString, QRegularExpression> cache;
      auto const key = name.toUpper ();
      auto it = cache.find (key);
      if (it == cache.end ())
        it = cache.insert (key, QRegularExpression {QStringLiteral ("<%1:(\\d+)(?::[^>]*)?>").arg (QRegularExpression::escape (name)),
                                                    QRegularExpression::CaseInsensitiveOption});
      return *it;
    }

    inline QString field (QString const& rec, QString const& name)
    {
      auto const& re = fieldRe (name);
      auto const m = re.match (rec);
      return m.hasMatch () ? rec.mid (m.capturedEnd (), m.captured (1).toInt ()) : QString {};
    }

    // cambia (o aggiunge, o toglie se vuoto) un campo; gli altri campi restano come sono
    inline QString setField (QString rec, QString const& name, QString const& value)
    {
      auto const& re = fieldRe (name);
      auto const m = re.match (rec);
      QString const tag = value.isEmpty () ? QString {} : QStringLiteral ("<%1:%2>%3").arg (name.toUpper ()).arg (value.size ()).arg (value);
      if (m.hasMatch ())
        {
          int const len = m.captured (1).toInt ();
          rec.replace (m.capturedStart (), m.capturedEnd () - m.capturedStart () + len, tag);
        }
      else if (!tag.isEmpty ())
        rec = rec.trimmed () + (rec.trimmed ().isEmpty () ? QString {} : QStringLiteral (" ")) + tag;
      return rec.trimmed ();
    }

    struct Book
    {
      QString header;          // tutto fino a <EOH> compreso
      QStringList records;     // un QSO per voce, senza <EOR>
    };

    inline Book parse (QString const& text)
    {
      Book b;
      int pos = 0;
      int const eoh = text.indexOf (QStringLiteral ("<EOH>"), 0, Qt::CaseInsensitive);
      if (eoh >= 0) {b.header = text.left (eoh + 5); pos = eoh + 5;}
      while (true)
        {
          int const end = text.indexOf (QStringLiteral ("<EOR>"), pos, Qt::CaseInsensitive);
          if (end < 0) break;
          auto const rec = text.mid (pos, end - pos).trimmed ();
          pos = end + 5;
          if (!rec.isEmpty ()) b.records << rec;
        }
      return b;
    }

    inline QString serialize (Book const& b)
    {
      QString out = b.header.isEmpty ()
        ? QStringLiteral ("NBMODES-IC8TEM ADIF Export\n<ADIF_VER:5>3.1.4\n<PROGRAMID:14>NBMODES-IC8TEM\n<EOH>")
        : b.header;
      out += QLatin1Char ('\n');
      for (auto const& r : b.records) out += r + QStringLiteral (" <EOR>\n");
      return out;
    }

    // inizio del QSO in minuti (per ordinare e per i doppioni); -1 se la data non c'e'
    inline qint64 startMinutes (QString const& rec, int * day = nullptr)
    {
      auto const d = QDate::fromString (field (rec, QStringLiteral ("QSO_DATE")).left (8), QStringLiteral ("yyyyMMdd"));
      auto const t = field (rec, QStringLiteral ("TIME_ON"));
      if (!d.isValid ()) {if (day) *day = 0; return -1;}
      if (day) *day = int (d.toJulianDay ());
      return d.toJulianDay () * 1440 + t.mid (0, 2).toInt () * 60 + t.mid (2, 2).toInt ();
    }

    // quanto e' completo un QSO (per tenere il migliore fra i doppi, come MSHV-IC8TEM)
    inline int completeness (QString const& rec)
    {
      int n = 0;
      for (char const * f : {"GRIDSQUARE", "RST_SENT", "RST_RCVD", "COMMENT", "TIME_OFF", "FREQ", "NAME", "PROP_MODE"})
        if (!field (rec, QLatin1String (f)).trimmed ().isEmpty ()) ++n;
      return n;
    }

    // gruppi di doppioni (indici in records): stesso nominativo, banda e modo e
    //   mode 0 stesso orario di inizio, 1 inizio entro «minutes», 2 stesso giorno UTC.
    // In ogni gruppo il primo indice e' quello da tenere (il piu' completo), gli altri si possono togliere.
    inline QList<QList<int>> duplicateGroups (QStringList const& records, int mode, int minutes = 10)
    {
      struct Row {int i; QString key; qint64 t; int day; int score;};
      QList<Row> rows;
      for (int i = 0; i < records.size (); ++i)
        {
          auto const& r = records[i];
          auto mo = field (r, QStringLiteral ("SUBMODE"));
          if (mo.isEmpty ()) mo = field (r, QStringLiteral ("MODE"));
          QString const key = field (r, QStringLiteral ("CALL")).trimmed ().toUpper () + '|'
            + field (r, QStringLiteral ("BAND")).trimmed ().toLower () + '|' + mo.trimmed ().toUpper ();
          int day = 0;
          qint64 const t = startMinutes (r, &day);
          if (t < 0 || key.startsWith ('|')) continue;
          rows << Row {i, key, t, day, completeness (r)};
        }
      std::sort (rows.begin (), rows.end (), [] (Row const& a, Row const& b) {return a.key != b.key ? a.key < b.key : a.t < b.t;});
      QList<QList<int>> groups;
      for (int i = 0; i < rows.size (); )
        {
          int j = i + 1;
          while (j < rows.size () && rows[j].key == rows[i].key)
            {
              auto const& p = rows[j - 1];
              auto const& c = rows[j];
              bool const same = mode == 0 ? c.t == p.t : mode == 1 ? c.t - p.t <= minutes : c.day == rows[i].day;
              if (!same) break;
              ++j;
            }
          if (j - i > 1)
            {
              QList<Row> g;
              for (int k = i; k < j; ++k) g << rows[k];
              std::stable_sort (g.begin (), g.end (), [] (Row const& a, Row const& b) {return a.score > b.score;});
              QList<int> idx;
              for (auto const& r : g) idx << r.i;
              groups << idx;
            }
          i = j;
        }
      return groups;
    }

    // QSO per banda e modo (statistica del log)
    inline QMap<QString, QMap<QString, int>> statistics (QStringList const& records)
    {
      QMap<QString, QMap<QString, int>> s;
      for (auto const& r : records)
        {
          auto mo = field (r, QStringLiteral ("SUBMODE"));
          if (mo.isEmpty ()) mo = field (r, QStringLiteral ("MODE"));
          auto band = field (r, QStringLiteral ("BAND")).toLower ();
          if (band.isEmpty ()) band = QStringLiteral ("?");
          ++s[band][mo.isEmpty () ? QStringLiteral ("?") : mo.toUpper ()];
        }
      return s;
    }

    // EDI (REG1TEST) per i contest VHF/UHF: una banda per file. myCall, myGrid (6 caratteri), band come in ADIF.
    inline QString edi (QStringList const& records, QString const& myCall, QString const& myGrid, QString const& bandName,
                        QString const& contest, std::function<int (QString const&)> distanceKm)
    {
      QStringList lines;
      lines << QStringLiteral ("[REG1TEST;1]") << QStringLiteral ("TName=%1").arg (contest)
            << QStringLiteral ("PCall=%1").arg (myCall.toUpper ()) << QStringLiteral ("PWWLo=%1").arg (myGrid.left (6).toUpper ())
            << QStringLiteral ("PBand=%1").arg (bandName);
      QStringList qsos;
      int total = 0;
      for (auto const& r : records)
        {
          if (field (r, QStringLiteral ("BAND")).compare (bandName, Qt::CaseInsensitive) != 0) continue;
          auto const date = field (r, QStringLiteral ("QSO_DATE")).mid (2, 6);            // YYMMDD
          auto const time = field (r, QStringLiteral ("TIME_ON")).left (4);               // HHMM
          auto const grid = field (r, QStringLiteral ("GRIDSQUARE")).left (6).toUpper ();
          int const km = grid.size () >= 4 && distanceKm ? distanceKm (grid) : 0;
          total += km;
          // data;ora;nominativo;modo(1=SSB,2=CW,6=altro);rst inv;nr inv;rst ric;nr ric;scambio;locatore;km;;;;
          qsos << QStringLiteral ("%1;%2;%3;6;%4;%5;%6;%7;;%8;%9;;;;")
                  .arg (date, time, field (r, QStringLiteral ("CALL")).toUpper (),
                        field (r, QStringLiteral ("RST_SENT")), field (r, QStringLiteral ("STX")),
                        field (r, QStringLiteral ("RST_RCVD")), field (r, QStringLiteral ("SRX")), grid)
                  .arg (km);
        }
      lines << QStringLiteral ("CQSOs=%1;1").arg (qsos.size ()) << QStringLiteral ("CQSOP=%1").arg (total)
            << QStringLiteral ("[QSORecords;%1]").arg (qsos.size ());
      lines << qsos;
      return lines.join (QStringLiteral ("\r\n")) + QStringLiteral ("\r\n");
    }

    // Cabrillo 3.0 essenziale (QSO: freq mo data ora mio rst nr suo rst nr)
    inline QString cabrillo (QStringList const& records, QString const& myCall, QString const& contest)
    {
      QStringList l;
      l << QStringLiteral ("START-OF-LOG: 3.0") << QStringLiteral ("CREATED-BY: NBMODES-IC8TEM")
        << QStringLiteral ("CONTEST: %1").arg (contest) << QStringLiteral ("CALLSIGN: %1").arg (myCall.toUpper ());
      for (auto const& r : records)
        {
          auto const f = field (r, QStringLiteral ("FREQ")).toDouble ();
          auto const d = QDate::fromString (field (r, QStringLiteral ("QSO_DATE")).left (8), QStringLiteral ("yyyyMMdd"));
          l << QStringLiteral ("QSO: %1 DG %2 %3 %4 %5 %6 %7 %8 %9")
               .arg (qRound (f * 1000), 5).arg (d.toString (Qt::ISODate), field (r, QStringLiteral ("TIME_ON")).left (4),
                                                myCall.toUpper (), field (r, QStringLiteral ("RST_SENT")),
                                                field (r, QStringLiteral ("STX")), field (r, QStringLiteral ("CALL")).toUpper (),
                                                field (r, QStringLiteral ("RST_RCVD")), field (r, QStringLiteral ("SRX")))
               .simplified ();
        }
      l << QStringLiteral ("END-OF-LOG:");
      return l.join (QStringLiteral ("\r\n")) + QStringLiteral ("\r\n");
    }

    // IC8TEM-Claude (12/12, IZ7NLJ via IC8TEM: «chiede anche l'estratto di log per stazioni che vengono collegate in
    // ft8/ft4 o altri modi per fare oqrs sui siti diversi da clublog»): i QSO con una stazione, in ogni modo, da copiare
    // nel modulo OQRS del sito della stazione (o del suo QSL manager) o da salvare in ADIF/CSV per caricarli.

    // nominativo senza prefisso o suffisso («EA8/OZ7UV/P» -> OZ7UV). Revisione (sessione generale): la parte piu' lunga
    // con una cifra sceglieva il prefisso quando era lungo quanto il nominativo (VP2E/W1AW -> VP2E, KH6/K1A -> KH6).
    // Ora, fra le parti con una cifra: prima quelle che non sembrano un prefisso (la piu' lunga); poi quelle a forma di
    // prefisso che finiscono con una lettera (nominativi corti come K1A, G4A: la piu' corta, a parita' l'ultima);
    // per ultime quelle che finiscono con una cifra (KH6, /4)
    inline QString baseCall (QString const& call)
    {
      QString const c = call.trimmed ().toUpper ();
      static QRegularExpression const prefixLike {QStringLiteral ("^[A-Z0-9]{1,3}[0-9][A-Z]?$")};
      QString best;
      int bestTier = 99;
      for (auto const& p : c.split (QLatin1Char ('/'), Qt::SkipEmptyParts))
        {
          if (!std::any_of (p.begin (), p.end (), [] (QChar ch) {return ch.isDigit ();})) continue;
          int const tier = p.back ().isDigit () ? 2 : (prefixLike.match (p).hasMatch () ? 1 : 0);
          bool better = tier < bestTier;
          if (tier == bestTier)
            better = tier == 0 ? p.size () > best.size () : tier == 1 ? p.size () <= best.size () : p.size () > best.size ();
          if (better) {best = p; bestTier = tier;}
        }
      return best.isEmpty () ? c : best;
    }

    // chiave della stazione per l'estratto: senza /P /M /MM /AM /QRP. Revisione (sessione generale): chi chiede EA8/OZ7UV
    // riceveva anche OZ7UV da casa, un altro DXCC con un altro OQRS. Con un altro prefisso o suffisso la chiave e' il
    // nominativo intero (senza i suffissi di portatile), altrimenti il nominativo da solo
    inline QString stationKey (QString const& call)
    {
      static QStringList const portable {QStringLiteral ("P"), QStringLiteral ("M"), QStringLiteral ("MM"),
                                         QStringLiteral ("AM"), QStringLiteral ("QRP")};
      QStringList parts = call.trimmed ().toUpper ().split (QLatin1Char ('/'), Qt::SkipEmptyParts);
      parts.erase (std::remove_if (parts.begin (), parts.end (), [] (QString const& p) {return portable.contains (p);}), parts.end ());
      return parts.join (QLatin1Char ('/'));
    }

    // indici dei QSO con quella stazione (anche /P, /M, /QRP), dal piu' vecchio
    inline QList<int> stationQsos (QStringList const& records, QString const& call)
    {
      QString const want = stationKey (call);
      QList<int> out;
      if (want.isEmpty ()) return out;
      for (int i = 0; i < records.size (); ++i)
        if (stationKey (field (records[i], QStringLiteral ("CALL"))) == want) out << i;
      auto const when = [&records] (int i) {
          return field (records[i], QStringLiteral ("QSO_DATE")).left (8)
              + field (records[i], QStringLiteral ("TIME_ON")).leftJustified (6, QLatin1Char ('0'));
        };
      std::stable_sort (out.begin (), out.end (), [&when] (int a, int b) {return when (a) < when (b);});
      return out;
    }

    // modo come lo chiedono i moduli OQRS: FT4 e Q65 stanno in SUBMODE (MODE MFSK), PSK31 in SUBMODE di PSK.
    // Revisione: solo per MFSK e PSK (prima USB/LSB al posto di SSB, JT65B al posto di JT65)
    inline QString shownMode (QString const& rec)
    {
      auto const m = field (rec, QStringLiteral ("MODE"));
      auto const s = field (rec, QStringLiteral ("SUBMODE"));
      bool const useSub = !s.isEmpty () && (m.compare (QLatin1String ("MFSK"), Qt::CaseInsensitive) == 0
                                            || m.compare (QLatin1String ("PSK"), Qt::CaseInsensitive) == 0);
      return useSub ? s : m;
    }

    // righe a colonne fisse da copiare: data, ora UTC, nominativo, banda, frequenza in MHz, modo, rapporti
    inline QString oqrsText (QStringList const& records)
    {
      auto row = [] (QString const& d, QString const& t, QString const& c, QString const& b, QString const& f,
                     QString const& m, QString const& s, QString const& r) {
          return QStringLiteral ("%1  %2  %3 %4 %5  %6 %7 %8").arg (d, -10).arg (t, -5).arg (c, -13).arg (b, -6).arg (f, 11)
              .arg (m, -7).arg (s, -5).arg (r).trimmed ();
        };
      QStringList l {row (QStringLiteral ("Date"), QStringLiteral ("UTC"), QStringLiteral ("Call"), QStringLiteral ("Band"),
                          QStringLiteral ("MHz"), QStringLiteral ("Mode"), QStringLiteral ("Sent"), QStringLiteral ("Rcvd"))};
      for (auto const& r : records)
        {
          auto const d = QDate::fromString (field (r, QStringLiteral ("QSO_DATE")).left (8), QStringLiteral ("yyyyMMdd"));
          auto const t = field (r, QStringLiteral ("TIME_ON"));
          double const mhz = field (r, QStringLiteral ("FREQ")).toDouble ();
          l << row (d.isValid () ? d.toString (Qt::ISODate) : field (r, QStringLiteral ("QSO_DATE")),
                    t.size () >= 4 ? t.left (2) + QLatin1Char (':') + t.mid (2, 2) : t,
                    field (r, QStringLiteral ("CALL")).toUpper (), field (r, QStringLiteral ("BAND")).toLower (),
                    mhz > 0 ? QString::number (mhz, 'f', 3) : QString {}, shownMode (r),
                    field (r, QStringLiteral ("RST_SENT")), field (r, QStringLiteral ("RST_RCVD")));
        }
      return l.join (QLatin1Char ('\n')) + QLatin1Char ('\n');
    }

    // CSV (campi ADIF come intestazione) per i siti che lo accettano
    inline QString oqrsCsv (QStringList const& records)
    {
      QStringList const names {QStringLiteral ("CALL"), QStringLiteral ("QSO_DATE"), QStringLiteral ("TIME_ON"),
                               QStringLiteral ("BAND"), QStringLiteral ("FREQ"), QStringLiteral ("MODE"),
                               QStringLiteral ("SUBMODE"), QStringLiteral ("RST_SENT"), QStringLiteral ("RST_RCVD")};
      auto quote = [] (QString v) {
          if (!v.contains (QLatin1Char (',')) && !v.contains (QLatin1Char ('"')) && !v.contains (QLatin1Char ('\n'))) return v;
          return QLatin1Char ('"') + v.replace (QLatin1Char ('"'), QStringLiteral ("\"\"")) + QLatin1Char ('"');
        };
      QStringList l {names.join (QLatin1Char (','))};
      for (auto const& r : records)
        {
          QStringList v;
          for (auto const& n : names) v << quote (field (r, n));
          l << v.join (QLatin1Char (','));
        }
      return l.join (QStringLiteral ("\r\n")) + QStringLiteral ("\r\n");
    }
  }
}

#endif
