// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 940): un QSO corretto nella finestra Log. Se aspetta ancora in una coda di invio si corregge li'
// e la versione vecchia non parte; se e' gia' in viaggio si tiene da parte la correzione, che serve solo se l'invio non riesce.
// Solo funzioni pure (test_nbm_qso_fix); le usano NbmLogUpload, NbmLotwAuto e NbmWavelogQueue.
#ifndef NBM_QSO_FIX_HPP
#define NBM_QSO_FIX_HPP

#include <QHash>
#include <QList>
#include <QMap>
#include <QPair>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <functional>

#include "widgets/NbmLogBook.hpp"

namespace nbm
{
  namespace qsofix
  {
    using Pairs = QList<QPair<QString, QString>>;   // QSO com'era, QSO corretto

    // nomi dei campi, in maiuscolo; il testo dentro i campi non si guarda
    inline QStringList names (QString const& record)
    {
      static QRegularExpression const tag {QStringLiteral ("<([A-Za-z_]\\w*):(\\d+)(?::[^>]*)?>")};
      QStringList out;
      int at = 0;
      for (;;)
        {
          auto const m = tag.match (record, at);
          if (!m.hasMatch ()) return out;
          auto const n = m.captured (1).toUpper ();
          if (!out.contains (n)) out << n;
          at = qMin (record.size (), m.capturedEnd () + qMin (m.captured (2).toInt (), record.size ()));
        }
    }

    // la coda ha il record scritto a fine QSO, il file del log puo' averne uno con piu' campi: conta che sia lo stesso collegamento
    inline QString key (QString const& record)
    {
      auto const f = [&record] (char const * name) {return logbook::field (record, QLatin1String (name)).trimmed ().toUpper ();};
      auto const sub = f ("SUBMODE");
      return QStringList {f ("CALL"), f ("QSO_DATE"), f ("TIME_ON").left (4), f ("BAND"), sub.isEmpty () ? f ("MODE") : sub}.join (QLatin1Char ('|'));
    }
    inline bool same (QString const& a, QString const& b) {return key (a) == key (b);}

    // record chiuso da <EOR>: nel file del log manca, ai servizi serve
    inline QString closed (QString const& record)
    {
      auto const r = record.trimmed ();
      return r.endsWith (QLatin1String ("<EOR>"), Qt::CaseInsensitive) ? r : r + QStringLiteral (" <EOR>");
    }

    inline bool changed (QString const& from, QString const& to)
    {
      auto all = names (from);
      for (auto const& n : names (to)) if (!all.contains (n)) all << n;
      return std::any_of (all.begin (), all.end (), [&] (QString const& n) {return logbook::field (from, n) != logbook::field (to, n);});
    }

    // porta in «record» solo i campi cambiati da «from» a «to»: gli altri (per esempio la posizione di eQSL) restano
    inline QString apply (QString record, QString const& from, QString const& to)
    {
      record = record.trimmed ();
      QString end;
      if (record.endsWith (QLatin1String ("<EOR>"), Qt::CaseInsensitive)) {end = QLatin1Char (' ') + record.right (5); record.chop (5);}
      auto all = names (from);
      for (auto const& n : names (to)) if (!all.contains (n)) all << n;
      for (auto const& n : all)
        if (logbook::field (from, n) != logbook::field (to, n)) record = logbook::setField (record, n, logbook::field (to, n));
      return record.trimmed () + end;
    }

    // i primi «count» della coda sono gia' in viaggio: la correzione aspetta l'esito
    struct Flight
    {
      int count {0};
      QHash<int, QString> newer;
    };

    // correzioni per chiave del QSO com'era: con migliaia di QSO insieme (stati USA) la finestra non deve fermarsi
    using Fixes = QHash<QString, QPair<QString, QString>>;
    inline Fixes fixes (Pairs const& pairs)
    {
      Fixes f;
      f.reserve (pairs.size ());
      for (auto const& p : pairs) f.insert (key (p.first), p);
      return f;
    }

    inline QString& textOf (QString& s) {return s;}
    inline QString const& textOf (QString const& s) {return s;}

    // da scrivere sul disco: il QSO in viaggio gia' corretto, cosi' chiudendo il programma prima dell'esito non riparte quello sbagliato
    template<typename Queue> QString onDisk (Queue const& queue, Flight const& flight, int i)
    {
      return i < flight.count ? flight.newer.value (i, textOf (queue[i])) : textOf (queue[i]);
    }

    // QSO in coda e non ancora partiti: rimandarli adesso li farebbe partire due volte. Uno in viaggio non conta, puo' essere la
    // versione di prima. Con all anche quelli in viaggio
    template<typename Queue> QSet<QString> waiting (Queue const& queue, Flight const& flight, bool all = false)
    {
      QSet<QString> keys;
      for (int i = all ? 0 : flight.count; i < queue.size (); ++i) keys << key (textOf (queue[i]));
      return keys;
    }

    // torna le chiavi dei QSO corretti in coda. Gli altri non c'erano (mandati prima, o mai) o sono in viaggio
    template<typename Queue> QSet<QString> replace (Queue& queue, Flight& flight, Fixes const& fixes)
    {
      QSet<QString> done;
      for (int i = 0; i < queue.size (); ++i)
        {
          auto const now = i < flight.count ? flight.newer.value (i, textOf (queue[i])) : textOf (queue[i]);
          auto const f = fixes.constFind (key (now));
          if (f == fixes.constEnd ()) continue;
          auto const fixed = apply (now, f->first, f->second);
          if (i < flight.count) flight.newer.insert (i, fixed);
          else {textOf (queue[i]) = fixed; done << f.key ();}
        }
      return done;
    }

    // l'invio non e' riuscito: in coda resta la versione corretta, una volta sola anche se intanto l'operatore l'ha rimandata.
    // Vero = qualcosa e' cambiato
    template<typename Queue> bool land (Queue& queue, Flight& flight)
    {
      auto keys = flight.newer.keys ();
      std::sort (keys.begin (), keys.end (), std::greater<int> ());
      for (int i : keys)
        {
          if (i >= queue.size ()) continue;
          auto const newer = flight.newer.value (i);
          bool again = false;
          for (int j = flight.count; j < queue.size (); ++j) again = again || same (textOf (queue[j]), newer);
          if (again) {queue.removeAt (i); --flight.count;} else textOf (queue[i]) = newer;
        }
      flight = {};
      return !keys.isEmpty ();
    }

    // le code tenute da parte negli altri profili completi: righe «QRZ\t<record>» o solo il record. where = servizi trovati
    inline QByteArray fixHeld (QByteArray const& text, Fixes const& fixes, QMap<QString, QSet<QString>> * where = nullptr)
    {
      auto lines = QString::fromUtf8 (text).split (QLatin1Char ('\n'));
      bool changed = false;
      for (auto& l : lines)
        {
          int const at = l.indexOf (QLatin1Char ('<'));
          if (at < 0) continue;
          auto const f = fixes.constFind (key (l.mid (at)));
          if (f == fixes.constEnd ()) continue;
          l = l.left (at) + apply (l.mid (at), f->first, f->second);
          changed = true;
          if (where) (*where)[l.left (at).trimmed ()] << f.key ();
        }
      return changed ? lines.join (QLatin1Char ('\n')).toUtf8 () : text;
    }

    // la domanda e' ancora aperta e il QSO si corregge di nuovo: si rimanda l'ultima versione anche se adesso e' in una coda
    inline void refresh (QStringList& pending, Fixes const& fixes)
    {
      for (auto& r : pending)
        {
          auto const f = fixes.constFind (key (r));
          if (f != fixes.constEnd ()) r = apply (r, f->first, f->second);
        }
    }

    // QSO da rimandare in attesa della risposta dell'operatore: una seconda correzione dello stesso prende il posto della prima
    inline void ask (QStringList& pending, Pairs const& pairs)
    {
      QHash<QString, int> at;
      for (int i = 0; i < pending.size (); ++i) at.insert (key (pending[i]), i);
      for (auto const& p : pairs)
        {
          int const i = at.isEmpty () ? -1 : at.value (key (p.first), -1);
          if (i >= 0) pending[i] = p.second; else pending << p.second;
        }
    }
  }
}

#endif
