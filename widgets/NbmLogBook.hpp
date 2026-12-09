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
  }
}

#endif
