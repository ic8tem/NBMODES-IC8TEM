// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 34 seguito, IC8TEM: «scarico dello stato DXCC … avvisi per ATNO, nuova banda»):
// stato DXCC preso da Club Log (lavorato / confermato per entita' e banda), logica PURA senza rete:
//  - lettura della risposta JSON di Club Log (tollerante: la forma esatta non e' documentata in pubblico);
//  - tabella compatta in RAM (due maschere di bit per entita', ~340 entita': pochi KB anche su un PC vecchio);
//  - cache su disco (testo, una riga per entita'), legata al nominativo;
//  - quando scaricare: ogni 6 ore e all'avvio, mai piu' spesso di 30 minuti (riavvii a ripetizione), pause dopo
//    un errore, stop su credenziali rifiutate (Club Log blocca chi insiste);
//  - unione con lo stato del log locale (NbmDxccStatus.hpp): lavorato = log locale OPPURE Club Log. Club Log
//    conta anche le QSL cartacee, il log locale solo LoTW.
// Lo scaricatore con la rete e il portachiavi e' in widgets/NbmClubLogDxccFetch.*; prove in test_nbm_clublog_dxcc.
#ifndef NBM_CLUBLOG_DXCC_HPP
#define NBM_CLUBLOG_DXCC_HPP

#include <algorithm>

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QStringList>
#include <QTextStream>

#include "logbook/NbmDxccAdif.hpp"
#include "logbook/NbmDxccStatus.hpp"

namespace nbm
{
  namespace clublog
  {
    // bande in ordine, una per bit (le maschere sono quint32)
    inline QStringList const& bands ()
    {
      // IC8TEM-Claude (revisione): 136 kHz si chiama «2200m» in WSJT-X e nell'ADIF
      static QStringList const list {"2200M", "630M", "560M", "160M", "80M", "60M", "40M", "30M", "20M", "17M", "15M",
                                     "12M", "10M", "8M", "6M", "5M", "4M", "2M", "1.25M", "70CM", "33CM", "23CM",
                                     "13CM", "9CM", "6CM", "3CM", "1.25CM", "6MM", "4MM", "2.5MM", "2MM", "1MM"};
      return list;
    }

    // banda di Club Log ("20", "20m", "6", "70" = 70 cm, "23" = 23 cm, "13" = 13 cm) -> banda ADIF ("20M")
    inline QString bandKey (QString const& clubLogBand)
    {
      auto b = clubLogBand.trimmed ().toUpper ();
      if (b.isEmpty ()) return {};
      if (b == "2190" || b == "2190M" || b == "2200" || b == "136KHZ") return QStringLiteral ("2200M");
      if (b.endsWith ("CM") || b.endsWith ("MM") || b.endsWith ('M')) return b;
      // non esistono bande di 70, 23 e 13 metri: con Club Log sono i centimetri
      if (b == "70" || b == "23" || b == "13" || b == "33" || b == "9" || b == "3") return b + "CM";
      bool ok = false;
      b.toDouble (&ok);
      return ok ? b + 'M' : QString {};
    }

    inline int bandBit (QString const& adifBand)
    {
      return bands ().indexOf (dxccBandKey (adifBand));
    }

    enum class Cell {None, Worked, Confirmed};

    // valore di una casella: numeri 1 = confermato, 2 = lavorato, 3 = verificato (= confermato), come i colori
    // C / W / V della tabella DXCC del sito; anche lettere, vero/falso e oggetti {"status": …}
    inline Cell cellOf (QJsonValue const& v)
    {
      if (v.isObject ())
        {
          auto const o = v.toObject ();
          for (auto const* k : {"status", "state", "value", "qsl"})
            if (o.contains (k)) return cellOf (o.value (k));
          if (o.value ("confirmed").toBool () || o.value ("verified").toBool ()) return Cell::Confirmed;
          if (o.value ("worked").toBool ()) return Cell::Worked;
          return Cell::None;
        }
      if (v.isBool ()) return v.toBool () ? Cell::Worked : Cell::None;
      if (v.isDouble ())
        {
          int const n = v.toInt ();
          if (n == 1 || n == 3) return Cell::Confirmed;
          if (n == 2) return Cell::Worked;
          return Cell::None;
        }
      if (v.isString ())
        {
          auto const s = v.toString ().trimmed ().toUpper ();
          bool ok = false;
          int const n = s.toInt (&ok);
          if (ok) return cellOf (QJsonValue {n});
          if (s == "C" || s == "V" || s.startsWith ("CONF") || s.startsWith ("VERI")) return Cell::Confirmed;
          if (s == "W" || s.startsWith ("WORK")) return Cell::Worked;
        }
      return Cell::None;
    }

    struct Entry
    {
      quint32 worked {0};      // bit = banda di bands (); un confermato e' anche lavorato
      quint32 confirmed {0};
    };

    struct Chart
    {
      QString call;              // nominativo a cui si riferisce (maiuscolo)
      qint64 fetchedMs {0};      // ora dello scarico (ms dal 1970, UTC); 0 = mai
      QHash<int, Entry> entities;

      bool empty () const {return entities.isEmpty ();}
      void clear () {call.clear (); fetchedMs = 0; entities.clear ();}
      int workedCount () const {int n = 0; for (auto const& e : entities) if (e.worked) ++n; return n;}
      int confirmedCount () const {int n = 0; for (auto const& e : entities) if (e.confirmed) ++n; return n;}
    };

    namespace detail
    {
      inline void addCell (Chart& chart, int adif, QString const& band, QJsonValue const& v)
      {
        if (adif <= 0) return;
        auto const bit = bandBit (bandKey (band));
        if (bit < 0) return;   // banda sconosciuta (satellite ecc.): ignorata
        auto const c = cellOf (v);
        if (c == Cell::None) return;
        auto& e = chart.entities[adif];
        e.worked |= 1u << bit;
        if (c == Cell::Confirmed) e.confirmed |= 1u << bit;
      }

      inline int adifOf (QJsonValue const& v)
      {
        if (v.isDouble ()) return v.toInt ();
        bool ok = false;
        int const n = v.toString ().trimmed ().toInt (&ok);
        return ok ? n : 0;
      }

      // un'entita': oggetto banda -> valore, oppure lista di {band, status}
      inline void addEntity (Chart& chart, int adif, QJsonValue const& v)
      {
        if (v.isObject ())
          {
            auto o = v.toObject ();
            if (o.value ("bands").isObject () || o.value ("bands").isArray ()) return addEntity (chart, adif, o.value ("bands"));
            for (auto it = o.constBegin (); it != o.constEnd (); ++it) addCell (chart, adif, it.key (), it.value ());
          }
        else if (v.isArray ())
          for (auto const& x : v.toArray ())
            {
              auto const o = x.toObject ();
              addCell (chart, adif, o.value ("band").toVariant ().toString (), o);
            }
      }
    }

    // risposta di Club Log -> tabella. Forme accettate:
    //  {"248": {"20": 1, "40": 2}, …}                       (json_dxccchart.php)
    //  {"data": {…}} / {"matrix": {…}} / {"dxcc": {…}}        (stessa cosa dentro un involucro)
    //  [{"dxcc": 248, "bands": {"20": 1}}, …] o con "band"/"status" per riga
    // false (e chart intatta) se il JSON non e' valido o non contiene nessuna entita' riconoscibile.
    inline bool parse (QByteArray const& json, Chart& chart, QString * error = nullptr)
    {
      QJsonParseError pe;
      auto const doc = QJsonDocument::fromJson (json, &pe);
      if (pe.error != QJsonParseError::NoError)
        {
          if (error) *error = QStringLiteral ("JSON: %1").arg (pe.errorString ());
          return false;
        }
      Chart out;
      QJsonValue root = doc.isArray () ? QJsonValue {doc.array ()} : QJsonValue {doc.object ()};
      for (int depth = 0; depth < 3 && root.isObject (); ++depth)
        {
          auto const o = root.toObject ();
          bool wrapped = false;
          for (auto const* k : {"data", "matrix", "dxcc", "entities", "result"})
            if (o.value (k).isObject () || o.value (k).isArray ()) {root = o.value (k); wrapped = true; break;}
          if (!wrapped) break;
        }
      bool sawEntity = false;
      if (root.isObject ())
        {
          auto const o = root.toObject ();
          for (auto it = o.constBegin (); it != o.constEnd (); ++it)
            {
              int const adif = detail::adifOf (it.key ());
              if (adif <= 0) continue;
              sawEntity = true;
              detail::addEntity (out, adif, it.value ());
            }
        }
      else if (root.isArray ())
        for (auto const& x : root.toArray ())
          {
            auto const o = x.toObject ();
            QJsonValue id;
            for (auto const* k : {"dxcc", "adif", "entity", "dxcc_id", "id"})
              if (o.contains (k)) {id = o.value (k); break;}
            int const adif = detail::adifOf (id);
            if (adif <= 0) continue;
            sawEntity = true;
            if (o.contains ("bands")) detail::addEntity (out, adif, o.value ("bands"));
            else if (o.contains ("band")) detail::addCell (out, adif, o.value ("band").toVariant ().toString (), o);
          }
      // un log vuoto su Club Log e' una risposta valida ({}): nessuna entita' lavorata
      if (!sawEntity && !(root.isObject () && root.toObject ().isEmpty ()) && !(root.isArray () && root.toArray ().isEmpty ()))
        {
          if (error) *error = QStringLiteral ("no DXCC entity in the reply");
          return false;
        }
      out.call = chart.call;
      out.fetchedMs = chart.fetchedMs;
      chart = out;
      return true;
    }

    // ---- cache su disco: testo, versione 1 ----
    //   NBMODES clublog-dxcc 1
    //   call IC8TEM
    //   fetched 1796944892873
    //   248 00001f00 00000f00      (numero ADIF, maschera lavorato, maschera confermato, esadecimale)
    inline QByteArray serialize (Chart const& chart)
    {
      QByteArray out;
      QTextStream ts {&out};
      ts << "NBMODES clublog-dxcc 1\n" << "call " << chart.call << '\n' << "fetched " << chart.fetchedMs << '\n';
      auto keys = chart.entities.keys ();
      std::sort (keys.begin (), keys.end ());
      for (int k : keys)
        {
          auto const& e = chart.entities[k];
          ts << k << ' ' << QString::number (e.worked, 16) << ' ' << QString::number (e.confirmed, 16) << '\n';
        }
      ts.flush ();
      return out;
    }

    // false se il file non e' una cache valida o e' di un altro nominativo (allora chart resta vuota)
    inline bool deserialize (QByteArray const& data, QString const& myCall, Chart& chart)
    {
      chart.clear ();
      auto const lines = QString::fromUtf8 (data).split ('\n', Qt::SkipEmptyParts);
      if (lines.size () < 3 || lines[0].trimmed () != "NBMODES clublog-dxcc 1") return false;
      Chart c;
      if (!lines[1].startsWith ("call ") || !lines[2].startsWith ("fetched ")) return false;
      c.call = lines[1].mid (5).trimmed ().toUpper ();
      bool ok = false;
      c.fetchedMs = lines[2].mid (8).trimmed ().toLongLong (&ok);
      if (!ok || c.call.isEmpty () || c.call != myCall.trimmed ().toUpper ()) return false;
      for (int i = 3; i < lines.size (); ++i)
        {
          auto const f = lines[i].split (' ', Qt::SkipEmptyParts);
          if (f.size () != 3) return false;
          bool a = false, b = false, d = false;
          int const adif = f[0].toInt (&a);
          Entry e;
          e.worked = f[1].toUInt (&b, 16);
          e.confirmed = f[2].toUInt (&d, 16);
          if (!a || !b || !d || adif <= 0) return false;
          c.entities.insert (adif, e);
        }
      chart = c;
      return true;
    }

    // ---- quando scaricare ----
    qint64 constexpr kIntervalMs = 6LL * 3600 * 1000;      // ogni 6 ore
    qint64 constexpr kMinGapMs = 30LL * 60 * 1000;         // mai piu' spesso di 30 minuti (anche all'avvio)
    qint64 constexpr kRetryMs = 30LL * 60 * 1000;          // dopo un errore di rete o del server
    qint64 constexpr kManualGapMs = 5LL * 60 * 1000;       // «Scarica ora»: non piu' di una volta ogni 5 minuti

    struct Schedule
    {
      qint64 lastAttemptMs {0};   // ultima richiesta partita (riuscita o no)
      qint64 lastSuccessMs {0};   // ultimo scarico riuscito (= Chart::fetchedMs)
      qint64 notBeforeMs {0};     // pausa imposta da un errore (429 Retry-After, rete giu', …)
      bool stopped {false};       // credenziali rifiutate (401/403) o «non tornare» (444): fino a nuove credenziali
      int failures {0};           // errori di fila: la pausa raddoppia (30 min, 1 h, 2 h … fino a 24 h)
    };

    qint64 constexpr kMaxPauseMs = 24LL * 3600 * 1000;

    // IC8TEM-Claude (revisione): un PC vecchio puo' partire con l'orologio avanti e poi correggerlo; istanti salvati
    // nel futuro (oltre 5 minuti) bloccherebbero gli scarichi fino a quell'ora: si riportano ad adesso
    inline void clampToNow (Schedule& s, qint64 nowMs)
    {
      qint64 const limit = nowMs + 5LL * 60 * 1000;
      if (s.lastAttemptMs > limit) s.lastAttemptMs = nowMs;
      if (s.lastSuccessMs > limit) s.lastSuccessMs = nowMs;
      if (s.notBeforeMs > nowMs + kMaxPauseMs) s.notBeforeMs = nowMs + kMaxPauseMs;
    }

    // ms da aspettare prima del prossimo scarico automatico (0 = adesso; -1 = mai, fermo). startup = primo scarico
    // dopo l'avvio del programma: non aspetta le 6 ore dalla cache, solo i 30 minuti dall'ultima richiesta
    inline qint64 waitBeforeFetch (Schedule const& s, qint64 nowMs, bool startup = false)
    {
      if (s.stopped) return -1;
      qint64 due = (s.lastSuccessMs > 0 && !startup) ? s.lastSuccessMs + kIntervalMs : 0;
      if (s.lastAttemptMs > 0) due = qMax (due, s.lastAttemptMs + kMinGapMs);
      due = qMax (due, s.notBeforeMs);
      return qMax<qint64> (0, due - nowMs);
    }

    inline bool manualAllowed (Schedule const& s, qint64 nowMs)
    {
      return !s.stopped && nowMs >= s.notBeforeMs && (s.lastAttemptMs == 0 || nowMs - s.lastAttemptMs >= kManualGapMs);
    }

    enum class Outcome {Ok, Retry, Stop};

    // esito di una risposta HTTP: pausa da aggiungere in s
    inline Outcome applyReply (Schedule& s, int http, bool networkError, qint64 nowMs, qint64 retryAfterS = 0)
    {
      if (!networkError && http == 200) {s.lastSuccessMs = nowMs; s.notBeforeMs = 0; s.failures = 0; return Outcome::Ok;}
      if (http == 401 || http == 403 || http == 444) {s.stopped = true; return Outcome::Stop;}
      // IC8TEM-Claude (revisione): la pausa raddoppia a ogni errore di fila; gli errori che non guariscono da soli
      // (redirezione, richiesta sbagliata, nominativo non trovato) aspettano subito 24 ore
      qint64 pause = kRetryMs << qMin (s.failures, 6);
      ++s.failures;
      if (http == 429 && retryAfterS > 0) pause = qMax<qint64> (pause, retryAfterS * 1000);
      if (http == 503) pause = qMax<qint64> (pause, 60LL * 60 * 1000);   // manutenzione: almeno un'ora
      if ((http >= 300 && http < 400) || http == 400 || http == 404 || http == 410) pause = kMaxPauseMs;
      s.notBeforeMs = nowMs + qMin (pause, kMaxPauseMs);
      return Outcome::Retry;
    }

    // IC8TEM-Claude (revisione, CPU): decisione SENZA contare nel log locale. L'unione non toglie mai il «lavorato»:
    // se Club Log dice lavorato sulla banda, non c'e' avviso qualunque cosa dica il log; se lavorato altrove e il
    // «nuovo sulla banda» e' spento, nemmeno. true = nessun avviso possibile, si salta il conteggio nel log.
    inline bool rulesOutAlert (Chart const& chart, int adif, QString const& band, bool newBandOn)
    {
      if (adif <= 0) return false;
      auto const it = chart.entities.constFind (adif);
      if (it == chart.entities.cend () || !it.value ().worked) return false;
      auto const bit = bandBit (band);
      if (bit >= 0 && (it.value ().worked & (1u << bit))) return true;
      return !newBandOn;
    }

    // ---- unione con lo stato del log locale ----
    inline DxccStatus merge (DxccStatus s, Chart const& chart, int adif, QString const& band)
    {
      if (!s.known () || adif <= 0) return s;
      auto const it = chart.entities.constFind (adif);
      if (it == chart.entities.cend ()) return s;
      auto const& e = it.value ();
      auto const bit = bandBit (band);
      auto const& names = bands ();
      bool any = false;
      for (int i = 0; i < names.size (); ++i)
        {
          if (e.worked & (1u << i))
            {
              any = true;
              if (!s.bandsWorked.contains (names[i])) s.bandsWorked << names[i];
            }
          if ((e.confirmed & (1u << i)) && !s.bandsConfirmed.contains (names[i])) s.bandsConfirmed << names[i];
        }
      if (!any) return s;
      // clubLog = la conferma viene da Club Log (non gia' dal LoTW del log locale): cambia solo il testo
      bool const localConf = s.confirmed, localConfBand = s.confirmedBand;
      s.worked = true;
      if (e.confirmed) s.confirmed = true;
      if (bit >= 0 && (e.worked & (1u << bit))) s.workedBand = true;
      if (bit >= 0 && (e.confirmed & (1u << bit))) s.confirmedBand = true;
      s.clubLog = (s.confirmed && !localConf) || (s.confirmedBand && !localConfBand);
      // ordine delle bande come nella tabella (dalla piu' lunga): stesso testo a ogni avviso
      auto order = [&names] (QStringList& l) {
          std::sort (l.begin (), l.end (), [&names] (QString const& a, QString const& b) {
              auto ia = names.indexOf (a), ib = names.indexOf (b);
              if (ia < 0) ia = names.size ();
              if (ib < 0) ib = names.size ();
              return ia < ib;
            });
        };
      order (s.bandsWorked);
      order (s.bandsConfirmed);
      return s;
    }

    // tabella in memoria condivisa fra lo scaricatore (eseguibile) e l'avviso (libreria): solo thread della GUI
    inline Chart& current ()
    {
      static Chart chart;
      return chart;
    }
  }
}

#endif
