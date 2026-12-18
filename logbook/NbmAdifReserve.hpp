// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 496, IC8TEM: «File di riserva e riprova»): log ADIF bloccato da un altro programma.
// Prima, se la scrittura del QSO nel log ADIF falliva (file aperto in esclusiva da un altro programma, cartella in sola
// lettura, disco di rete staccato) c'era solo il messaggio «Cannot write to ...» e il QSO non era nel log.
// Ora il QSO va subito in un file di riserva accanto al log (<log>.riserva, stesso formato ADIF con quattro campi
// APP_NBMODES_ per l'indice dei «lavorati»), con un avviso leggero e una riga nel registro. Appena il log torna
// scrivibile (al QSO successivo o al controllo di ogni minuto) i QSO di riserva si aggiungono al log nell'ordine giusto,
// prima del QSO nuovo, e il file si cancella.
// Niente doppioni e niente QSO persi anche dopo un crash a meta': ogni QSO di riserva gia' presente nella coda del log
// (stesso record) si salta; il file di riserva si riscrive (QSaveFile) con i soli QSO non ancora aggiunti e si cancella
// solo quando sono tutti nel log.
// Le funzioni sono qui, senza la finestra, per test_nbm_adif_reserve.
#ifndef NBM_ADIF_RESERVE_HPP
#define NBM_ADIF_RESERVE_HPP

#include <QByteArray>
#include <QFile>
#include <QFileInfo>
#include <QList>
#include <QSaveFile>
#include <QSet>
#include <QString>

#include <functional>

namespace nbm
{
  namespace adifreserve
  {
    struct Entry
    {
      QString call;
      QString grid;
      QString band;     // come la passa la finestra all'indice dei lavorati (bands ()->find), non il BAND dell'ADIF
      QString mode;
      QByteArray record;   // il record come andrebbe nel log, senza <eor>
    };

    inline QString reservePath (QString const& logPath) {return logPath + QStringLiteral (".riserva");}

    // record ADIF confrontabile: spazi e a capo (\n, \r\n) non contano
    inline QByteArray normalized (QByteArray const& record) {return record.simplified ();}

    // revisione: chiave del QSO per riconoscerlo nel log. Il log lo scrive WorkedBefore::add con QTextStream (codifica
    // locale, cp1252 su Windows) e la riserva tiene i byte UTF-8: con un NAME o un COMMENT accentati i due record non
    // sono uguali byte per byte. La chiave usa solo CALL, QSO_DATE, TIME_ON, BAND, MODE e SUBMODE (ASCII); il valore si
    // prende fino al tag dopo, senza fidarsi della lunghezza (che in cp1252 e in UTF-8 non coincide). Senza nominativo,
    // data o ora si torna al record intero
    inline QByteArray recordKey (QByteArray const& record)
    {
      static char const * const names[] = {"call", "qso_date", "time_on", "band", "mode", "submode"};
      auto const lower = record.toLower ();
      QByteArray key;
      for (int k = 0; k < 6; ++k)
        {
          auto const open = QByteArray {"<"} + names[k] + ':';
          int at = lower.indexOf (open);
          // non «<call:» dentro «<app_x_call:»: indexOf cerca proprio «<call:», quindi va bene
          QByteArray value;
          if (at >= 0)
            {
              auto const close = lower.indexOf ('>', at);
              if (close > at)
                {
                  auto const next = lower.indexOf ('<', close);
                  value = lower.mid (close + 1, next < 0 ? -1 : next - close - 1).trimmed ();
                }
            }
          if (k < 3 && value.isEmpty ()) return normalized (record);
          key += value + '|';
        }
      return key;
    }

    namespace detail
    {
      inline QByteArray field (QByteArray const& name, QString const& value)
      {
        auto const v = value.toUtf8 ();
        return '<' + name + ':' + QByteArray::number (v.size ()) + '>' + v + ' ';
      }

      // toglie dall'inizio di chunk il campo <name:n>valore (se c'e'), restituisce il valore
      inline QString take (QByteArray& chunk, QByteArray const& name)
      {
        auto const open = '<' + name.toLower () + ':';
        auto const at = chunk.toLower ().indexOf (open);
        if (at < 0) return {};
        auto const close = chunk.indexOf ('>', at);
        if (close < 0) return {};
        bool ok = false;
        auto const n = chunk.mid (at + open.size (), close - at - open.size ()).toInt (&ok);
        if (!ok || n < 0 || close + 1 + n > chunk.size ()) return {};
        auto const value = QString::fromUtf8 (chunk.mid (close + 1, n));
        chunk.remove (at, close + 1 + n - at);
        return value;
      }

      // pezzi fra un <eor> e l'altro (maiuscole o minuscole); in tail cio' che segue l'ultimo <eor>
      inline QList<QByteArray> split (QByteArray const& data, QByteArray * tail)
      {
        QList<QByteArray> out;
        auto const lower = data.toLower ();
        int from = 0;
        for (;;)
          {
            auto const at = lower.indexOf ("<eor>", from);
            if (at < 0) break;
            out << data.mid (from, at - from);
            from = at + 5;
          }
        if (tail) *tail = data.mid (from);
        return out;
      }
    }

    // una voce del file di riserva: i quattro campi per l'indice, poi il record, poi <eor> e a capo (CRLF come il log)
    inline QByteArray entryBytes (Entry const& e)
    {
      return detail::field ("APP_NBMODES_CALL", e.call) + detail::field ("APP_NBMODES_GRID", e.grid)
        + detail::field ("APP_NBMODES_BAND", e.band) + detail::field ("APP_NBMODES_MODE", e.mode)
        + e.record + " <eor>\r\n";
    }

    // voci del file di riserva, nell'ordine. broken: vero se in fondo c'e' un pezzo senza <eor> (scrittura interrotta)
    inline QList<Entry> parse (QByteArray const& data, bool * broken = nullptr)
    {
      QByteArray tail;
      QList<Entry> out;
      for (auto chunk : detail::split (data, &tail))
        {
          Entry e;
          e.call = detail::take (chunk, "APP_NBMODES_CALL");
          e.grid = detail::take (chunk, "APP_NBMODES_GRID");
          e.band = detail::take (chunk, "APP_NBMODES_BAND");
          e.mode = detail::take (chunk, "APP_NBMODES_MODE");
          e.record = chunk.trimmed ();
          if (!e.record.isEmpty ()) out << e;
        }
      if (broken) *broken = !tail.trimmed ().isEmpty ();
      return out;
    }

    // chiavi (recordKey) dei record gia' presenti in un pezzo di log (la coda): il primo pezzo puo' essere tagliato a meta' o essere
    // l'intestazione, e non conta; con fromStart vero il log e' letto da capo e conta tutto tranne l'intestazione
    inline QSet<QByteArray> logRecords (QByteArray const& logPart, bool fromStart)
    {
      QSet<QByteArray> out;
      auto parts = detail::split (logPart, nullptr);
      for (int i = 0; i < parts.size (); ++i)
        {
          auto chunk = parts[i];
          auto const eoh = chunk.toLower ().indexOf ("<eoh>");
          if (eoh >= 0) chunk = chunk.mid (eoh + 5);
          else if (i == 0 && !fromStart) continue;
          if (!normalized (chunk).isEmpty ()) out.insert (recordKey (chunk));
        }
      return out;
    }

    // coda del log da confrontare con le voci di riserva: almeno 256 kB, piu' il doppio del file di riserva
    inline qint64 tailBytes (qint64 reserveSize) {return 256 * 1024 + 2 * reserveSize;}

    // ---- lettura e scrittura dei file (niente finestra) ----

    // aggiunge una voce in fondo al file di riserva, in una sola scrittura. Un pezzo rotto in fondo (crash durante una
    // scrittura di prima) si toglie prima, cosi' non si attacca alla voce nuova; in dropped quanti byte tolti
    inline bool append (QString const& path, Entry const& e, QString * error, qint64 * dropped = nullptr)
    {
      if (dropped) *dropped = 0;
      QFile f {path};
      if (!f.open (QIODevice::ReadWrite)) {if (error) *error = f.errorString (); return false;}
      auto const data = f.readAll ();
      bool broken = false;
      parse (data, &broken);
      QByteArray bytes;
      if (broken)
        {
          auto const keep = data.toLower ().lastIndexOf ("<eor>");
          qint64 const good = keep < 0 ? 0 : keep + 5;
          if (dropped) *dropped = data.size () - good;
          if (!f.resize (good)) {if (error) *error = f.errorString (); return false;}
          if (good > 0) bytes = "\r\n";
        }
      if (!f.seek (f.size ())) {if (error) *error = f.errorString (); return false;}
      bytes += entryBytes (e);
      if (f.write (bytes) != bytes.size () || !f.flush ()) {if (error) *error = f.errorString (); return false;}
      return true;
    }

    struct FlushResult
    {
      bool done {true};     // vero se il file di riserva non c'e' piu' (o non c'era): il log e' di nuovo in uso
      int added {0};        // voci aggiunte al log
      int skipped {0};      // voci gia' nel log (crash a meta' di un giro precedente)
      int left {0};         // voci rimaste in riserva
      qint64 dropped {0};   // byte di un pezzo rotto in fondo al file di riserva, scartati
      QString error;
    };

    // aggiunge al log le voci di riserva, nell'ordine; add scrive una voce nel log (LogBook::add) e dice se c'e'
    // riuscito. Le voci gia' nella coda del log (stesso record) non si riscrivono. Alla prima voce non scritta ci si
    // ferma: il file di riserva si riscrive con le voci rimaste. Tutte scritte: il file si cancella.
    inline FlushResult flush (QString const& reservePathName, QString const& logPath,
                              std::function<bool (Entry const&)> const& add)
    {
      FlushResult r;
      QFile f {reservePathName};
      if (!f.exists ()) return r;
      if (!f.open (QIODevice::ReadOnly)) {r.done = false; r.error = f.errorString (); return r;}
      auto const data = f.readAll ();
      f.close ();
      bool broken = false;
      auto const entries = parse (data, &broken);
      if (broken)
        {
          auto const keep = data.toLower ().lastIndexOf ("<eor>");
          r.dropped = data.size () - (keep < 0 ? 0 : keep + 5);
        }
      // coda del log: se non si riesce a leggere, il log e' ancora bloccato e non si scrive niente
      QSet<QByteArray> inLog;
      {
        QFile log {logPath};
        if (log.exists ())
          {
            if (!log.open (QIODevice::ReadOnly)) {r.done = false; r.left = entries.size (); r.error = log.errorString (); return r;}
            auto const want = tailBytes (data.size ());
            bool const fromStart = log.size () <= want;
            if (!fromStart) log.seek (log.size () - want);
            inLog = logRecords (log.readAll (), fromStart);
          }
      }
      int i = 0;
      for (; i < entries.size (); ++i)
        {
          auto const n = recordKey (entries[i].record);
          if (inLog.contains (n)) {++r.skipped; continue;}
          if (!add (entries[i])) break;
          inLog.insert (n);
          ++r.added;
        }
      r.left = entries.size () - i;
      if (r.left == 0)
        {
          if (!QFile::remove (reservePathName) && QFileInfo::exists (reservePathName))
            {
              // non si cancella (raro): si svuota, cosi' le voci non si ripassano
              QSaveFile empty {reservePathName};
              if (!empty.open (QIODevice::WriteOnly) || !empty.commit ()) {r.done = false; r.error = empty.errorString ();}
            }
          return r;
        }
      r.done = false;
      if (r.added + r.skipped > 0 || broken)
        {
          QSaveFile out {reservePathName};
          QByteArray bytes;
          for (int k = i; k < entries.size (); ++k) bytes += entryBytes (entries[k]);
          if (!out.open (QIODevice::WriteOnly) || out.write (bytes) != bytes.size () || !out.commit ())
            r.error = out.errorString ();   // resta il file di prima: le voci gia' scritte si salteranno la prossima volta
        }
      return r;
    }
  }
}

#endif
