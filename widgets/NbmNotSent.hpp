// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 941): QSO non inviati, coi motivi. Stanno in due file accanto alle code: uploads-rifiutati.adi
// («QRZ», «CLUB» o «EQSL», tab, record, tab, motivo) e lotw-saltati.adi (record, e dalla 1.19 tab e motivo). Si leggono anche i file
// gia' scritti dalle versioni di prima. Le righe che non si riconoscono restano dove sono. Prove in test_nbm_not_sent.
#ifndef NBM_NOT_SENT_HPP
#define NBM_NOT_SENT_HPP

#include <QDir>
#include <QFile>
#include <QList>
#include <QRegularExpression>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <functional>

#include "widgets/NbmQsoFix.hpp"

namespace nbm
{
  namespace notsent
  {
    enum class Kind {Qrz, ClubLog, Eqsl, Lotw};   // i primi tre nello stesso ordine di LogUpload::Service
    struct Entry
    {
      Kind kind {Kind::Qrz};
      QString record, reason;   // motivo vuoto: non era scritto
    };
    inline QString key (Kind kind, QString const& qso) {return QString::number (int (kind)) + qso;}   // qso = qsofix::key
    inline QString key (Entry const& e) {return key (e.kind, qsofix::key (e.record));}

    inline QString tag (Kind k) {return k == Kind::Qrz ? QStringLiteral ("QRZ") : k == Kind::ClubLog ? QStringLiteral ("CLUB") : k == Kind::Eqsl ? QStringLiteral ("EQSL") : QString {};}

    inline QString line (Entry const& e)
    {
      // la risposta puo' essere una pagina: senza «<», se no si confonde col record
      auto const reason = QString {e.reason}.remove (QRegularExpression {QStringLiteral ("<[^>]*>")}).remove (QLatin1Char ('<')).simplified ().left (160);
      auto const record = QString {e.record}.replace (QLatin1Char ('\n'), QLatin1Char (' ')).replace (QLatin1Char ('\r'), QLatin1Char (' ')).trimmed ();
      return (e.kind == Kind::Lotw ? QString {} : tag (e.kind) + QLatin1Char ('\t')) + record + (reason.isEmpty () ? QString {} : QLatin1Char ('\t') + reason);
    }

    inline bool parse (QString l, bool lotw, Entry * e)
    {
      e->kind = Kind::Lotw;
      if (!lotw)
        {
          int const at = l.indexOf (QLatin1Char ('\t'));
          auto const t = l.left (at);
          if (at < 0) return false;
          if (t == tag (Kind::Qrz)) e->kind = Kind::Qrz;
          else if (t == tag (Kind::ClubLog)) e->kind = Kind::ClubLog;
          else if (t == tag (Kind::Eqsl)) e->kind = Kind::Eqsl;
          else return false;
          l = l.mid (at + 1);
        }
      int const end = l.indexOf (QLatin1String ("<EOR>\t"), 0, Qt::CaseInsensitive);   // file di prima: il motivo puo' avere «<»
      if (end >= 0)
        {
          e->record = l.left (end + 5).trimmed ();
          e->reason = l.mid (end + 6).trimmed ();
          return !logbook::field (e->record, QStringLiteral ("CALL")).isEmpty ();
        }
      int const at = l.lastIndexOf (QLatin1Char ('\t'));
      // un tab dentro un campo non e' l'inizio del motivo
      bool const reason = at >= 0 && l.indexOf (QLatin1Char ('<'), at) < 0;
      e->record = (reason ? l.left (at) : l).trimmed ();
      e->reason = reason ? l.mid (at + 1).trimmed () : QString {};
      return !logbook::field (e->record, QStringLiteral ("CALL")).isEmpty ();
    }

    class Store
    {
    public:
      explicit Store (QString const& folder) : dir_ {folder} {}
      QString file (bool lotw) const {return dir_.absoluteFilePath (lotw ? QStringLiteral ("lotw-saltati.adi") : QStringLiteral ("uploads-rifiutati.adi"));}

      QList<Entry> load () const
      {
        QList<Entry> out;
        QSet<QString> seen;
        for (bool lotw : {false, true})
          {
            QStringList lines;
            read (lotw, &lines);
            Entry e;
            for (auto const& l : lines)
              if (parse (l, lotw, &e) && !seen.contains (key (e))) {seen << key (e); out << e;}
          }
        return out;
      }

      // un QSO sta nell'elenco una volta sola, col motivo piu' recente. Se il file non si legge o non si sostituisce si accoda e basta. Falso: non e'
      // scritto da nessuna parte, chi chiama deve tenerlo
      bool add (QList<Entry> const& entries)
      {
        bool ok = true;
        for (bool lotw : {false, true})
          {
            QStringList fresh, lines;
            QList<Entry> mine;
            for (auto const& e : entries) if ((e.kind == Kind::Lotw) == lotw) {mine << e; fresh << line (e);}
            if (mine.isEmpty ()) continue;
            bool saved = false;
            if (read (lotw, &lines))
              {
                drop (&lines, lotw, mine);
                saved = write (lotw, lines + fresh);
              }
            if (!saved)
              {
                QFile f {file (lotw)};
                auto const text = (fresh.join (QLatin1Char ('\n')) + QLatin1Char ('\n')).toUtf8 ();
                ok = f.open (QIODevice::Append) && f.write (text) == text.size () && f.flush () && ok;
              }
          }
        return ok;
      }

      bool remove (QList<Entry> const& entries)
      {
        return edit ([&] (QStringList * lines, bool lotw) {return drop (lines, lotw, entries);});
      }

      // voce 940: il QSO corretto nel log si corregge anche qui
      bool correct (qsofix::Fixes const& fixes)
      {
        return edit ([&] (QStringList * lines, bool lotw) {
            bool changed = false;
            Entry e;
            for (auto& l : *lines)
              {
                if (!parse (l, lotw, &e)) continue;
                auto const f = fixes.constFind (qsofix::key (e.record));
                if (f == fixes.constEnd ()) continue;
                e.record = qsofix::apply (e.record, f->first, f->second);
                l = line (e);
                changed = true;
              }
            return changed;
          });
      }

    private:
      bool read (bool lotw, QStringList * lines) const
      {
        QFile f {file (lotw)};
        if (!f.exists ()) return true;
        if (!f.open (QIODevice::ReadOnly)) return false;
        for (auto l : QString::fromUtf8 (f.readAll ()).split (QLatin1Char ('\n'), Qt::SkipEmptyParts))
          {
            if (l.endsWith (QLatin1Char ('\r'))) l.chop (1);
            if (!l.trimmed ().isEmpty ()) *lines << l;
          }
        return true;
      }
      bool write (bool lotw, QStringList const& lines)
      {
        if (lines.isEmpty ()) return !QFile::exists (file (lotw)) || QFile::remove (file (lotw));
        QSaveFile f {file (lotw)};
        auto const text = (lines.join (QLatin1Char ('\n')) + QLatin1Char ('\n')).toUtf8 ();
        return f.open (QIODevice::WriteOnly) && f.write (text) == text.size () && f.commit ();
      }
      static bool drop (QStringList * lines, bool lotw, QList<Entry> const& entries)
      {
        QSet<QString> keys;
        for (auto const& e : entries) if ((e.kind == Kind::Lotw) == lotw) keys << key (e);
        if (keys.isEmpty ()) return false;
        auto const gone = std::remove_if (lines->begin (), lines->end (), [&] (QString const& l) {
            Entry e;
            return parse (l, lotw, &e) && keys.contains (key (e));
          });
        bool const changed = gone != lines->end ();
        lines->erase (gone, lines->end ());
        return changed;
      }
      bool edit (std::function<bool (QStringList *, bool)> const& change)
      {
        bool ok = true;
        for (bool lotw : {false, true})
          {
            QStringList lines;
            if (!read (lotw, &lines)) {ok = false; continue;}
            if (!lines.isEmpty () && change (&lines, lotw)) ok = write (lotw, lines) && ok;
          }
        return ok;
      }
      QDir dir_;
    };
  }
}

#endif
