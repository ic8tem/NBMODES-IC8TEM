// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 940): un QSO corretto nella finestra Log. Se aspetta ancora in una coda di invio si corregge li'
// e la versione vecchia non parte; se e' gia' in viaggio si tiene da parte la correzione, che serve solo se l'invio non riesce.
// Solo funzioni pure (test_nbm_qso_fix); le usano NbmLogUpload, NbmLotwAuto e NbmWavelogQueue.
#ifndef NBM_QSO_FIX_HPP
#define NBM_QSO_FIX_HPP

#include <QHash>
#include <QList>
#include <QPair>
#include <QRegularExpression>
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
    inline bool same (QString const& a, QString const& b)
    {
      auto const f = [] (QString const& r, char const * name) {return logbook::field (r, QLatin1String (name)).trimmed ().toUpper ();};
      auto const mode = [&f] (QString const& r) {auto const s = f (r, "SUBMODE"); return s.isEmpty () ? f (r, "MODE") : s;};
      return f (a, "CALL") == f (b, "CALL") && f (a, "QSO_DATE") == f (b, "QSO_DATE") && f (a, "TIME_ON").left (4) == f (b, "TIME_ON").left (4)
        && f (a, "BAND") == f (b, "BAND") && mode (a) == mode (b);
    }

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

    inline QString& textOf (QString& s) {return s;}

    // vero = la coda ha gia' la correzione. Falso = il QSO non c'era (mandato prima, o mai) o e' in viaggio
    template<typename Queue> bool replace (Queue& queue, Flight& flight, QString const& from, QString const& to)
    {
      bool queued = false;
      for (int i = 0; i < queue.size (); ++i)
        {
          auto const now = i < flight.count ? flight.newer.value (i, textOf (queue[i])) : textOf (queue[i]);
          if (!same (now, from)) continue;
          if (i < flight.count) flight.newer.insert (i, apply (now, from, to));
          else {textOf (queue[i]) = apply (now, from, to); queued = true;}
        }
      return queued;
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
          if (again) queue.removeAt (i); else textOf (queue[i]) = newer;
        }
      flight = {};
      return !keys.isEmpty ();
    }

    // le code tenute da parte negli altri profili completi: righe «QRZ\t<record>» o solo il record. where = servizi trovati
    inline QByteArray fixHeld (QByteArray const& text, Pairs const& pairs, QStringList * where = nullptr)
    {
      auto lines = QString::fromUtf8 (text).split (QLatin1Char ('\n'));
      bool changed = false;
      for (auto& l : lines)
        {
          int const at = l.indexOf (QLatin1Char ('<'));
          if (at < 0) continue;
          for (auto const& p : pairs)
            if (same (l.mid (at), p.first))
              {
                l = l.left (at) + apply (l.mid (at), p.first, p.second);
                changed = true;
                if (where) *where << l.left (at).trimmed ();
              }
        }
      return changed ? lines.join (QLatin1Char ('\n')).toUtf8 () : text;
    }

    // QSO da rimandare in attesa della risposta dell'operatore: una seconda correzione dello stesso prende il posto della prima
    inline void ask (QStringList& pending, Pairs const& pairs)
    {
      int const before = pending.size ();
      for (auto const& p : pairs)
        {
          bool there = false;
          for (int i = 0; i < before && !there; ++i) if (same (pending[i], p.first)) {pending[i] = p.second; there = true;}
          if (!there) pending << p.second;
        }
    }
  }
}

#endif
