// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - QSO di altri programmi ricevuti via UDP e messi a log (GPLv3)
// IC8TEM-Claude (25/12, voce 789, IC8TEM: «aggiungi su prossima versione l'ingresso di stringhe udp per messa a log. questo
// poi deve riguardare una uscita di udp, che è somma dei log, magari sulla udp secondaria (tipicamente la 2333)»).
// Si accettano: record ADIF in chiaro (uno o piu' per pacchetto, come quelli che NBMODES manda sulla 2333) e il messaggio
// LoggedADIF (tipo 12) di WSJT-X e derivati. Gli altri messaggi di WSJT-X si ignorano in silenzio.
// Il record si riscrive pulito (solo ASCII, lunghezze giuste): un pacchetto rotto non deve rovinare il log ADIF.
// Doppio = stesso nominativo (base), banda e modo a meno di 10 minuti, come la guardia V11: cosi' il QSO nostro che il
// programma di log rimanda indietro non si registra due volte e due NBMODES che si parlano non fanno un giro infinito.
// Funzioni pure, senza finestra ne' rete: le prova test_nbm_udp_log_in.
#ifndef NBM_UDP_LOG_IN_HPP
#define NBM_UDP_LOG_IN_HPP

#include <QByteArray>
#include <QDateTime>
#include <QFile>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QtEndian>

#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

namespace nbm
{
  namespace udplog
  {
    constexpr quint16 kDefaultPort = 2334;    // non 2333: li' ascolta di solito il programma di log
    constexpr qint64 kSameQsoSecs = 600;      // nbm::logguard::kWindowMs

    struct Qso
    {
      QString call;
      QString grid;
      QString band;        // come BAND dell'ADIF, minuscolo («20m»)
      QString mode;        // FT8, FT4 (anche da MODE MFSK + SUBMODE FT4)
      QDateTime on;        // UTC
      QString sent;        // rapporto dato (RST_SENT) e commento, per eQSL
      QString comment;
      QByteArray record;   // record ADIF pulito, senza <eor>
    };

    struct Result
    {
      QList<Qso> qsos;
      int bad {0};         // record con dentro qualcosa, ma senza i dati per il log
      QString why;         // perche' (l'ultimo), per il registro verboso
    };

    // banda dalla frequenza in MHz, per i record senza BAND
    using BandOf = std::function<QString (double)>;

    namespace detail
    {
      // solo ASCII stampabile, come AdifQso::to_adif; le lettere accentate perdono l'accento invece di diventare «?»
      inline QByteArray ascii (QString const& text)
      {
        QByteArray out;
        for (QChar const ch : text.normalized (QString::NormalizationForm_D))
          {
            if (ch.isMark () || ch.isLowSurrogate ()) continue;
            ushort const u = ch.unicode ();
            if (u == '<' || u == '>' || u < 0x20) out += ' ';
            else out += u <= 0x7e ? char (u) : '?';
          }
        return out;
      }

      inline QString decode (QByteArray const& bytes)
      {
        auto const text = QString::fromUtf8 (bytes);
        return text.contains (QChar::ReplacementCharacter) ? QString::fromLatin1 (bytes) : text;
      }

      using Fields = QList<QPair<QByteArray, QByteArray>>;   // nome minuscolo, valore ASCII

      inline QByteArray value (Fields const& f, char const * name)
      {
        for (auto const& p : f) if (p.first == name) return p.second.trimmed ();
        return {};
      }

      // un record: vuoto se va bene, altrimenti il motivo
      inline QString build (Fields fields, BandOf const& bandOf, Qso& q)
      {
        q.call = QString::fromLatin1 (value (fields, "call")).toUpper ();
        bool letter = false, digit = false, ok = q.call.size () >= 3 && q.call.size () <= 20;
        for (QChar const ch : q.call)
          {
            if (ch >= QChar {'A'} && ch <= QChar {'Z'}) letter = true;
            else if (ch >= QChar {'0'} && ch <= QChar {'9'}) digit = true;
            else if (ch != QChar {'/'}) ok = false;
          }
        if (!ok || !letter || !digit) return QStringLiteral ("nominativo mancante o sbagliato");
        auto const date = QDate::fromString (QString::fromLatin1 (value (fields, "qso_date")), QStringLiteral ("yyyyMMdd"));
        auto const hms = QString::fromLatin1 (value (fields, "time_on"));
        auto const time = QTime::fromString (hms.size () == 4 ? hms + QStringLiteral ("00") : hms, QStringLiteral ("hhmmss"));
        if (!date.isValid () || !time.isValid ()) return QStringLiteral ("data o ora mancante");
        q.on = QDateTime {date, time, Qt::UTC};
        q.mode = QString::fromLatin1 (value (fields, "mode")).toUpper ();
        if (q.mode.isEmpty () || q.mode == QLatin1String ("MFSK"))
          {
            auto const sub = QString::fromLatin1 (value (fields, "submode")).toUpper ();
            if (!sub.isEmpty ()) q.mode = sub;
          }
        if (q.mode.isEmpty ()) return QStringLiteral ("modo mancante");
        q.band = QString::fromLatin1 (value (fields, "band")).toLower ();
        if (q.band.isEmpty ())
          {
            bool number = false;
            double const mhz = value (fields, "freq").toDouble (&number);
            if (number && mhz > 0 && bandOf) q.band = bandOf (mhz);
            if (q.band.isEmpty ()) return QStringLiteral ("banda mancante");
            fields.append (qMakePair (QByteArray {"band"}, q.band.toLatin1 ()));
          }
        q.grid = QString::fromLatin1 (value (fields, "gridsquare")).toUpper ();
        q.sent = QString::fromLatin1 (value (fields, "rst_sent"));
        q.comment = QString::fromLatin1 (value (fields, "comment"));
        q.record.clear ();
        for (auto const& p : fields)
          {
            if (!q.record.isEmpty ()) q.record += ' ';
            q.record += '<' + p.first + ':' + QByteArray::number (p.second.size ()) + '>' + p.second;
          }
        return {};
      }

      // messaggio di WSJT-X: vero se il pacchetto lo e'; adif pieno solo per LoggedADIF
      inline bool wsjtx (QByteArray const& d, QByteArray * adif)
      {
        auto const u32 = [&d] (int at) {return qFromBigEndian<quint32> (reinterpret_cast<uchar const *> (d.constData () + at));};
        if (d.size () < 4 || u32 (0) != 0xadbccbdau) return false;
        if (d.size () < 16 || u32 (8) != 12) return true;
        quint32 const id = u32 (12);
        qint64 const at = 16 + (id == 0xffffffffu ? 0 : qint64 (id));
        if (at + 4 > d.size ()) return true;
        quint32 const n = u32 (int (at));
        if (n == 0xffffffffu || at + 4 + qint64 (n) > d.size ()) return true;
        *adif = d.mid (int (at) + 4, int (n));
        return true;
      }
    }

    inline Result parse (QByteArray const& datagram, BandOf const& bandOf = {})
    {
      Result r;
      QByteArray text;
      if (!detail::wsjtx (datagram, &text)) text = datagram;
      detail::Fields fields;
      auto close = [&] {
          if (fields.isEmpty ()) return;
          Qso q;
          auto const why = detail::build (fields, bandOf, q);
          fields.clear ();
          if (why.isEmpty ()) r.qsos << q;
          else {++r.bad; r.why = why;}
        };
      int at = 0;
      while ((at = text.indexOf ('<', at)) >= 0)
        {
          int const end = text.indexOf ('>', at);
          if (end < 0) break;
          auto const tag = text.mid (at + 1, end - at - 1).trimmed ().toLower ();
          at = end + 1;
          if (tag == "eoh") {fields.clear (); continue;}
          if (tag == "eor") {close (); continue;}
          auto const parts = tag.split (':');
          bool number = false;
          int const n = parts.size () >= 2 ? parts.at (1).trimmed ().toInt (&number) : -1;
          auto const name = parts.at (0).trimmed ();
          bool clean = !name.isEmpty () && name.size () <= 40;
          for (char const c : name) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) clean = false;
          if (!number || n < 0 || !clean) continue;
          // valore tagliato: il pacchetto e' rotto, meglio niente che un QSO con dati a meta'
          if (n > text.size () - at) {fields.clear (); ++r.bad; r.why = QStringLiteral ("pacchetto tagliato"); return r;}
          auto bytes = text.mid (at, n);
          at += n;
          // qualche programma conta i caratteri e non i byte: la coda di un valore UTF-8 sta prima del campo dopo
          int const next = text.indexOf ('<', at);
          auto const whole = bytes + text.mid (at, next < 0 ? -1 : next - at);
          auto const wide = QString::fromUtf8 (whole);
          if (whole.size () != wide.size () && !wide.contains (QChar::ReplacementCharacter)
              && QString::fromUtf8 (whole.trimmed ()).size () == n) bytes = whole.trimmed ();
          auto const v = detail::ascii (detail::decode (bytes));
          if (!v.trimmed ().isEmpty ()) fields.append (qMakePair (name, v));
        }
      close ();   // record senza <eor> in fondo
      return r;
    }

    // la parte piu' lunga fra le barre: IK0ABC, IK0ABC/P e EA8/IK0ABC sono la stessa stazione
    inline QString base (QString const& call)
    {
      QString best;
      for (auto const& p : call.trimmed ().toUpper ().split (QChar {'/'})) if (p.size () > best.size ()) best = p;
      return best;
    }

    // QSO gia' nel log. IC8TEM-Claude (25/12, revisione della 789): prima si leggeva solo la coda del log e per i QSO piu'
    // vecchi si guardava l'indice dei lavorati: un programma di log che rimanda tutto l'archivio lo riscriveva doppio.
    // Ora si tiene tutto il log, ma solo 16 byte per QSO (impronta di nominativo base, banda e modo, piu' l'ora).
    class Seen
    {
    public:
      void clear () {sorted_.clear (); fresh_.clear ();}
      std::size_t size () const {return sorted_.size () + fresh_.size ();}
      void add (Qso const& q)
      {
        fresh_.push_back ({key (q), q.on.toSecsSinceEpoch ()});
        if (fresh_.size () >= 4096) merge ();
      }
      // stesso nominativo (base), banda e modo a meno di 10 minuti
      bool has (Qso const& q) const
      {
        quint64 const k = key (q);
        qint64 const t = q.on.toSecsSinceEpoch ();
        for (auto const& e : fresh_) if (e.first == k && qAbs (e.second - t) < kSameQsoSecs) return true;
        auto const it = std::lower_bound (sorted_.cbegin (), sorted_.cend (), Entry {k, t - kSameQsoSecs + 1});
        return it != sorted_.cend () && it->first == k && it->second < t + kSameQsoSecs;
      }
      void merge ()
      {
        std::sort (fresh_.begin (), fresh_.end ());
        auto const middle = sorted_.size ();
        sorted_.insert (sorted_.end (), fresh_.begin (), fresh_.end ());
        std::inplace_merge (sorted_.begin (), sorted_.begin () + std::ptrdiff_t (middle), sorted_.end ());
        fresh_.clear ();
      }
    private:
      using Entry = std::pair<quint64, qint64>;
      static quint64 key (Qso const& q)   // FNV-1a a 64 bit
      {
        quint64 h = Q_UINT64_C (14695981039346656037);
        for (char const c : (base (q.call) + QChar {'|'} + q.band + QChar {'|'} + q.mode).toLatin1 ())
          h = (h ^ quint8 (c)) * Q_UINT64_C (1099511628211);
        return h;
      }
      std::vector<Entry> sorted_;
      std::vector<Entry> fresh_;
    };

    // Legge il log da «from» alla fine, un pezzo per volta (un log grande non deve occupare la RAM di un PC da 4 GB). Un pezzo
    // di record in testa non da' un QSO e non fa danni. size = fin dove si e' letto. Falso se il log non si apre
    inline bool readLog (QString const& path, qint64 from, Seen& seen, qint64& size, int chunk = 1 << 20)
    {
      QFile f {path};
      if (!f.exists ()) {size = 0; return true;}
      if (!f.open (QIODevice::ReadOnly) || !f.seek (from)) return false;
      QByteArray data;
      size = from;
      for (;;)
        {
          auto const more = f.read (chunk);
          if (more.isEmpty ()) break;
          size += more.size ();
          data += more;
          auto const lower = data.toLower ();
          int start = 0;
          for (int at; (at = lower.indexOf ("<eor>", start)) >= 0; start = at + 5)
            for (auto const& q : parse (data.mid (start, at + 5 - start)).qsos) seen.add (q);
          data.remove (0, start);
          if (data.size () > 4 * chunk) data.clear ();   // non e' un ADIF
        }
      seen.merge ();
      return f.error () == QFileDevice::NoError;
    }
  }
}

#endif
