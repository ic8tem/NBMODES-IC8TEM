// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmFullCopy.hpp"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QSettings>
#include <cstring>

#include "logbook/NbmAdifReserve.hpp"
#include "logbook/NbmMaLogFile.hpp"
#include "widgets/NbmCollaudo.hpp"
#include "widgets/NbmIniBackup.hpp"
#include "widgets/NbmMshvSettings.hpp"

namespace nbm
{
  namespace fullcopy
  {
    namespace
    {
      QString const kIndex {QStringLiteral ("nbmodes-copy.json")};
      QString const kIni {QStringLiteral ("settings.ini")};
      QString const kLogs {QStringLiteral ("other-logs/")};
      qint64 constexpr kMaxFile = 400ll * 1024 * 1024;

      QString tr (char const * text) {return QCoreApplication::translate ("FullCopy", text);}

      quint32 adler32 (QByteArray const& d)
      {
        quint32 a = 1, b = 0;
        int i = 0;
        while (i < d.size ())
          {
            int const end = qMin (d.size (), i + 5552);
            for (; i < end; ++i) {a += quint8 (d[i]); b += a;}
            a %= 65521;
            b %= 65521;
          }
        return (b << 16) | a;
      }

      quint32 get (QByteArray const& b, qint64 at, int n)
      {
        quint32 v = 0;
        if (at < 0 || at + n > b.size ()) return 0;
        for (int i = n - 1; i >= 0; --i) v = (v << 8) | quint8 (b[int (at) + i]);
        return v;
      }

      void bigEndian (QByteArray& b, quint32 v) {for (int s = 24; s >= 0; s -= 8) b.append (char (v >> s));}

      bool adifName (QString const& n) {return n.endsWith (QLatin1String (".adi"), Qt::CaseInsensitive) || n.endsWith (QLatin1String (".adif"), Qt::CaseInsensitive);}
      bool plainName (QString const& n) {return !n.contains ('/') && !n.contains ('\\') && !n.contains (':') && !n.startsWith ('.');}

      QString sha (QByteArray const& d) {return QString::fromLatin1 (QCryptographicHash::hash (d, QCryptographicHash::Sha256).toHex ());}

      bool readAll (QString const& path, QByteArray * out)
      {
        QFile f {path};
        if (!f.open (QIODevice::ReadOnly) || f.size () > kMaxFile) return false;
        *out = f.readAll ();
        return f.error () == QFileDevice::NoError;
      }

      // un log coi QSO della sua riserva (voce 496: scritti mentre il file era bloccato da un altro programma)
      bool readLog (QString const& path, QByteArray * out)
      {
        if (!readAll (path, out)) return false;
        auto const reserve = adifreserve::reservePath (path);
        if (!adifName (path) || !QFileInfo::exists (reserve)) return true;
        QByteArray more, records;
        if (!readAll (reserve, &more)) return false;
        for (auto const& e : adifreserve::parse (more)) records += e.record + " <eor>\n";
        *out = mergeAdif (*out, records);
        return true;
      }

      QString const kMa {QStringLiteral ("MultiAnswer")};   // cartella dei file della Multi Answer col log diviso

      // il file arrivato da una chiavetta o da un CD puo' essere in sola lettura: cosi' si riesce a toglierlo
      bool removeFile (QString const& path)
      {
        if (!QFileInfo::exists (path)) return true;
        QFile::setPermissions (path, QFile::permissions (path) | QFile::WriteOwner | QFile::WriteUser);
        return QFile::remove (path);
      }

      // nome della chiave come lo scrive QSettings nel .ini, con le sottocartelle divise da «\» e i caratteri strani in %XX
      QString keyName (QByteArray const& raw) {return QString::fromUtf8 (QByteArray::fromPercentEncoding (raw)).replace ('\\', '/');}

      template<typename F> QByteArray eachLine (QByteArray const& ini, F change)
      {
        QByteArray out;
        out.reserve (ini.size ());
        QString section;
        int from = 0;
        while (from < ini.size ())
          {
            int nl = ini.indexOf ('\n', from);
            if (nl < 0) nl = ini.size () - 1;
            QByteArray line = ini.mid (from, nl - from + 1);
            from = nl + 1;
            auto const t = line.trimmed ();
            if (t.startsWith ('[') && t.endsWith (']')) section = keyName (t.mid (1, t.size () - 2)) + '/';
            else
              {
                int const eq = t.startsWith (';') ? -1 : line.indexOf ('=');
                if (eq > 0 && !change (section + keyName (line.left (eq).trimmed ()), line, eq)) continue;
              }
            out += line;
          }
        return out;
      }
    }

    bool isCopied (QString const& name)
    {
      if (!plainName (name)) return false;
      if (name.endsWith (QLatin1String (".adi"), Qt::CaseInsensitive))
        return !name.contains (QLatin1String ("in-coda")) && name != QLatin1String ("uploads-rifiutati.adi")
          && name != QLatin1String ("lotw-saltati.adi");
      static QStringList const names {
        "wsjtx.log", "ignore.list", "comments.txt", "CALL3.TXT", "CALL3-imparati.txt", "CALL3-in-attesa.txt", "C15-rete-locatori.txt",
        "MS-priori-appreso.txt", "Reti-apprese.txt", "nbm_hashcalls.txt", "nbm_wspr_heard.txt", "FoxQSO.txt", "wsjtx_log_config.ini",
        "db.sqlite"};
      return names.contains (name);
    }

    QStringList dataFiles (QString const& dataDir)
    {
      QStringList out;
      for (auto const& n : QDir {dataDir}.entryList (QDir::Files, QDir::Name)) if (isCopied (n)) out << n;
      return out;
    }

    QStringList waitingQueues (QString const& dataDir)
    {
      QStringList out;
      for (auto const& fi : QDir {dataDir}.entryInfoList ({QStringLiteral ("*in-coda.adi")}, QDir::Files)) if (fi.size () > 0) out << fi.fileName ();
      return out;
    }

    QByteArray withoutSecrets (QByteArray const& ini)
    {
      return eachLine (ini, [] (QString const& key, QByteArray&, int) {return !mshvset::isSecretKey (key) && !inibackup::isHeldQso (key);});
    }

    // cartella dell'utente o dei dati con un altro nome sul PC nuovo. I valori @... (binari, con la lunghezza dentro) non si toccano.
    // Una passata sola, vince la prima coppia che combacia: «Anna» -> «Anna.PC» non si traduce due volte
    QByteArray movePaths (QByteArray const& ini, QList<QPair<QString, QString>> const& moves)
    {
      // come QSettings scrive le lettere accentate nel .ini senza codec: \xNN, senza zeri davanti
      auto const escaped = [] (QByteArray const& text) {
          QByteArray out;
          for (QChar const c : QString::fromUtf8 (text))
            if (c.unicode () < 0x7f) out += char (c.unicode ());
            else out += "\\x" + QByteArray::number (c.unicode (), 16);
          return out;
        };
      QList<QPair<QByteArray, QByteArray>> pairs;
      for (auto const& m : moves)
        {
          if (m.first.isEmpty () || m.second.isEmpty () || m.first == m.second) continue;
          auto const a = QDir::fromNativeSeparators (m.first).toUtf8 (), b = QDir::fromNativeSeparators (m.second).toUtf8 ();
          auto const a2 = QByteArray {a}.replace ("/", "\\\\"), b2 = QByteArray {b}.replace ("/", "\\\\");
          // anche il testo UTF-8 com'e': un .ini scritto a mano. Il nuovo si scrive sempre come lo rilegge QSettings
          for (auto const& f : {a, escaped (a)}) pairs << qMakePair (f, escaped (b));
          for (auto const& f : {a2, escaped (a2)}) pairs << qMakePair (f, escaped (b2));
        }
      return eachLine (ini, [&] (QString const&, QByteArray& line, int eq) {
          auto const value = line.mid (eq + 1);
          if (value.startsWith ('@') || value.startsWith ("\"@")) return true;
          QByteArray out;
          for (int at = 0; at < value.size ();)
            {
              bool done = false;
              for (auto const& p : pairs)
                {
                  if (value.mid (at, p.first.size ()) != p.first) continue;
                  // il nome della cartella deve finire li': non «Annalisa», non «Anna.PC», non «Anna\xf2»
                  auto const rest = value.mid (at + p.first.size (), 2);
                  if (!rest.isEmpty () && !strchr ("/\r\n\",;", rest[0]) && rest != "\\\\") continue;
                  out += p.second;
                  at += p.first.size ();
                  done = true;
                  break;
                }
              if (!done) out += value[at++];
            }
          line = line.left (eq + 1) + out;
          return true;
        });
    }

    QByteArray mergeAdif (QByteArray const& copy, QByteArray const& mine, int * added)
    {
      if (added) *added = 0;
      auto const records = [] (QByteArray const& text) {
          QList<QByteArray> out;
          auto const low = text.toLower ();
          int from = low.indexOf ("<eoh>");
          from = from < 0 ? 0 : from + 5;
          for (int at; (at = low.indexOf ("<eor>", from)) >= 0; from = at + 5) out << text.mid (from, at + 5 - from).trimmed ();
          return out;
        };
      auto const id = [] (QByteArray const& record) {
          static QRegularExpression const re {QStringLiteral ("<(call|qso_date|time_on|band|mode|submode):\\d+(?::[a-z])?>([^<]*)"),
                                              QRegularExpression::CaseInsensitiveOption};
          QMap<QString, QString> f;
          for (auto it = re.globalMatch (QString::fromUtf8 (record)); it.hasNext ();)
            {
              auto const m = it.next ();
              f[m.captured (1).toLower ()] = m.captured (2).trimmed ().toUpper ();
            }
          if (f.value ("call").isEmpty () || f.value ("qso_date").isEmpty ()) return QString::fromUtf8 (record);
          return f.value ("call") + '|' + f.value ("qso_date") + '|' + f.value ("time_on").left (4) + '|' + f.value ("band") + '|'
            + f.value ("mode") + '|' + f.value ("submode");
        };
      QSet<QString> have;
      for (auto const& r : records (copy)) have.insert (id (r));
      QByteArray out = copy;
      for (auto const& r : records (mine))
        {
          auto const k = id (r);
          if (have.contains (k)) continue;
          have.insert (k);
          if (!out.isEmpty () && !out.endsWith ('\n')) out += '\n';
          out += r + '\n';
          if (added) ++*added;
        }
      return out;
    }

    QByteArray mergeLines (QByteArray const& copy, QByteArray const& mine)
    {
      QSet<QByteArray> have;
      for (auto const& l : copy.split ('\n')) have.insert (l.trimmed ());
      QByteArray out = copy;
      for (auto const& l : mine.split ('\n'))
        {
          auto const t = l.trimmed ();
          if (t.isEmpty () || have.contains (t)) continue;
          have.insert (t);
          if (!out.isEmpty () && !out.endsWith ('\n')) out += '\n';
          out += t + '\n';
        }
      return out;
    }

    bool create (QString const& zip, Source const& from, QString * error)
    {
      QString const part = zip + QStringLiteral (".part");
      QJsonArray index;
      bool good = true;
      {
        ZipWriter w {part};
        good = w.isOpen ();
        auto add = [&] (QString const& name, QByteArray const& data, QString const& origin) {
            if (!good) return;
            index << QJsonObject {{"name", name}, {"size", data.size ()}, {"adler", double (adler32 (data))}, {"sha256", sha (data)}, {"origin", origin}};
            good = w.add (name, data);
          };
        QByteArray data;
        if (!readAll (from.ini, &data) || inibackup::checkBytes (data) != inibackup::Health::Good)
          {
            *error = tr ("the settings file cannot be read");
            good = false;
          }
        add (kIni, withoutSecrets (data), {});
        for (auto const& n : dataFiles (from.dataDir))
          {
            if (!good) break;
            if (!readLog (QDir {from.dataDir}.absoluteFilePath (n), &data)) {*error = tr ("%1 cannot be read").arg (n); good = false; break;}
            add (n, data, {});
          }
        // accanto a ogni log, i file della Multi Answer col log diviso
        auto logs = from.customLogs;
        QStringList folders {malog::folder (QDir {from.dataDir}.absoluteFilePath ("x.adi"))};
        for (auto const& p : from.customLogs) if (!folders.contains (malog::folder (p))) folders << malog::folder (p);
        for (auto const& f : folders)
          for (auto const& fi : QDir {f}.entryInfoList ({QStringLiteral ("*.adi")}, QDir::Files, QDir::Name))
            if (!logs.contains (fi.absoluteFilePath ())) logs << fi.absoluteFilePath ();
        int i = 0;
        for (auto const& p : logs)
          {
            if (!good) break;
            if (!readLog (p, &data)) {*error = tr ("%1 cannot be read").arg (QDir::toNativeSeparators (p)); good = false; break;}
            auto const n = QFileInfo {p}.fileName ();
            add (kLogs + QString::number (++i) + '-' + (adifName (n) ? n : n + QStringLiteral (".adi")), data, QDir::fromNativeSeparators (p));
          }
        if (good)
          good = w.add (kIndex, QJsonDocument {QJsonObject {{"format", 1}, {"created", QDateTime::currentDateTimeUtc ().toString (Qt::ISODate)},
                                                            {"dataDir", from.dataDir}, {"home", from.home}, {"files", index}}}.toJson (), true);
        good = w.close () && good;
      }
      // si rilegge prima di dire che e' fatta: una copia rovinata si scoprirebbe sul PC nuovo, quando il vecchio non c'e' piu'
      if (good)
        {
          auto const back = read (part);
          good = back.ok;
          if (!good) *error = back.error;
        }
      if (good) good = (!QFile::exists (zip) || QFile::remove (zip)) && QFile::rename (part, zip);
      if (!good)
        {
          QFile::remove (part);
          if (error->isEmpty ()) *error = tr ("the file cannot be written");
        }
      return good;
    }

    Contents read (QString const& zip)
    {
      Contents c;
      c.error = tr ("this is not a full copy made by NBMODES, or it is damaged");
      QByteArray z;
      if (!readAll (zip, &z)) {c.error = tr ("the file cannot be read"); return c;}
      int const end = z.lastIndexOf (QByteArray::fromHex ("504b0506"));
      if (end < 0) return c;
      struct Raw {int method; qint64 at; quint32 csize;};
      QMap<QString, Raw> raw;
      qint64 cd = get (z, end + 16, 4);
      for (int i = 0, n = int (get (z, end + 10, 2)); i < n; ++i)
        {
          if (get (z, cd, 4) != 0x02014b50u) return c;
          qint64 const local = get (z, cd + 42, 4);
          int const len = int (get (z, cd + 28, 2));
          if (get (z, local, 4) != 0x04034b50u) return c;
          Raw const r {int (get (z, cd + 10, 2)), local + 30 + get (z, local + 26, 2) + get (z, local + 28, 2), get (z, cd + 20, 4)};
          if (r.at + r.csize > z.size ()) return c;
          raw.insert (QString::fromUtf8 (z.mid (int (cd) + 46, len)), r);
          cd += 46 + len + get (z, cd + 30, 2) + get (z, cd + 32, 2);
        }
      // qUncompress vuole la lunghezza davanti e il controllo Adler-32 in fondo: nello zip non ci sono, li tiene l'indice
      auto const extract = [&z] (Raw const& r, quint32 size, quint32 adler) {
          auto const body = z.mid (int (r.at), int (r.csize));
          if (r.method == 0) return body;
          if (r.method != 8 || size > kMaxFile) return QByteArray {};
          QByteArray s;
          s.reserve (body.size () + 10);
          bigEndian (s, size);
          s.append ('\x78').append ('\x9c').append (body);
          bigEndian (s, adler);
          return qUncompress (s);
        };
      if (!raw.contains (kIndex)) return c;
      // l'indice e' scritto senza compressione: il suo Adler-32 non lo tiene nessuno
      if (raw.value (kIndex).method != 0) return c;
      auto const index = QJsonDocument::fromJson (extract (raw.value (kIndex), 0, 0)).object ();
      if (index.value ("format").toInt () != 1) return c;
      c.dataDir = index.value ("dataDir").toString ();
      c.home = index.value ("home").toString ();
      c.created = QDateTime::fromString (index.value ("created").toString (), Qt::ISODate);
      for (auto const& v : index.value ("files").toArray ())
        {
          auto const o = v.toObject ();
          auto const name = o.value ("name").toString ();
          bool const log = name.startsWith (kLogs) && plainName (name.mid (kLogs.size ())) && adifName (name);
          if ((!log && name != kIni && !isCopied (name)) || !raw.contains (name)) return c;
          auto const data = extract (raw.value (name), quint32 (o.value ("size").toDouble ()), quint32 (o.value ("adler").toDouble ()));
          if (data.size () != o.value ("size").toInt () || sha (data) != o.value ("sha256").toString ()) return c;
          c.files.insert (name, Entry {data, o.value ("origin").toString ()});
        }
      if (inibackup::checkBytes (c.files.value (kIni).data) != inibackup::Health::Good) return c;
      c.ok = true;
      c.error.clear ();
      return c;
    }

    QString pendingPath (QString const& dataDir) {return QDir {dataDir}.absoluteFilePath (QStringLiteral ("copia-da-rimettere.zip"));}

    bool request (QString const& zip, QString const& dataDir)
    {
      auto const to = pendingPath (dataDir);
      if (!forget (dataDir)) return false;
      if (QFile::copy (zip, to))
        {
          QFile::setPermissions (to, QFile::permissions (to) | QFile::WriteOwner | QFile::WriteUser);
          return true;
        }
      removeFile (to);
      return false;
    }

    bool forget (QString const& dataDir)
    {
      auto const pending = pendingPath (dataDir);
      return removeFile (pending) && removeFile (pending + QStringLiteral (".fatta"));
    }

    Result& lastResult () {static Result r; return r;}

    Result applyPending (QString const& dataDir, QString const& ini, QString const& home, QDateTime const& now)
    {
      Result r;
      auto const pending = pendingPath (dataDir);
      if (!QFileInfo::exists (pending)) return r;
      // gia' rimessa, ma il file non si era lasciato togliere (antivirus): non si rimette a ogni avvio
      auto const mark = pending + QStringLiteral (".fatta");
      if (QFileInfo::exists (mark)) {if (removeFile (pending)) removeFile (mark); return r;}
      r.asked = true;
      auto const c = read (pending);
      if (!c.ok)
        {
          // non si riprova a ogni avvio: resta da parte col nome cambiato
          r.error = c.error;
          removeFile (pending + QStringLiteral (".rovinata"));
          if (!QFile::rename (pending, pending + QStringLiteral (".rovinata"))) inibackup::writeWhole (mark, "1");
          return r;
        }
      // dove va ogni file; i log fuori dalla cartella dei dati tornano al loro posto se la cartella c'e' anche qui, se no fra i dati
      QList<QPair<QString, QString>> moves;
      QMap<QString, QByteArray> targets;
      QDir const data {dataDir};
      for (auto it = c.files.cbegin (); it != c.files.cend (); ++it)
        {
          if (it.key () == kIni) continue;
          if (!it.key ().startsWith (kLogs)) {targets.insert (data.absoluteFilePath (it.key ()), it.value ().data); continue;}
          auto const& origin = it.value ().origin;
          auto moved = origin;
          if (!c.dataDir.isEmpty () && moved.startsWith (c.dataDir + '/')) moved = dataDir + moved.mid (c.dataDir.size ());
          else if (!c.home.isEmpty () && moved.startsWith (c.home + '/')) moved = home + moved.mid (c.home.size ());
          QFileInfo const there {moved};
          bool const ma = there.dir ().dirName () == kMa;   // questa cartella si crea, se c'e' quella del log
          auto const folder = ma ? QFileInfo {there.absolutePath ()}.dir () : there.dir ();
          if (!there.isAbsolute () || !folder.exists () || !adifName (moved))
            {
              // il log finisce fra i dati, e i suoi file della Multi Answer gli restano accanto
              moved = data.absoluteFilePath ((ma ? kMa + '/' : QString {}) + it.key ().mid (kLogs.size ()));
              if (!ma) moves << qMakePair (origin, moved);
            }
          targets.insert (moved, it.value ().data);
        }
      moves << qMakePair (c.dataDir, dataDir) << qMakePair (c.home, home);
      auto const settings = movePaths (c.files.value (kIni).data, moves);
      auto const kept = data.absoluteFilePath (QStringLiteral ("prima-della-copia-") + now.toString (QStringLiteral ("yyyyMMdd-HHmmss")));
      // prima la copia di tutto quello che c'e': se una non riesce non si tocca niente
      QMap<QString, QString> saved;
      int n = 0;
      for (auto it = targets.cbegin (); it != targets.cend (); ++it)
        {
          if (!QFileInfo::exists (it.key ())) continue;
          auto const to = kept + '/' + QString::number (++n) + '-' + QFileInfo {it.key ()}.fileName ();
          if (!QDir {}.mkpath (kept) || !QFile::copy (it.key (), to)) {r.error = tr ("%1 cannot be copied").arg (QDir::toNativeSeparators (it.key ())); return r;}
          saved.insert (it.key (), to);
        }
      r.keptIn = saved.isEmpty () ? QString {} : kept;
      QStringList written;
      auto const undo = [&] {
          for (auto const& p : written)
            {
              QFile::remove (p);
              if (saved.contains (p)) QFile::copy (saved.value (p), p);
            }
        };
      for (auto it = targets.cbegin (); it != targets.cend (); ++it)
        {
          auto out = it.value ();
          QByteArray mine;
          if (saved.contains (it.key ()) && !readAll (it.key (), &mine)) {r.error = tr ("%1 cannot be read").arg (it.key ()); undo (); return r;}
          if (!mine.isEmpty ())
            {
              int added = 0;
              if (adifName (it.key ())) {out = mergeAdif (out, mine, &added); r.qsosKept += added;}
              else if (QFileInfo {it.key ()}.fileName () == QLatin1String ("wsjtx.log")) out = mergeLines (out, mine);
            }
          written << it.key ();
          if (!QDir {}.mkpath (QFileInfo {it.key ()}.absolutePath ()) || !inibackup::writeWhole (it.key (), out))
            {
              r.error = tr ("%1 cannot be written").arg (QDir::toNativeSeparators (it.key ()));
              undo ();
              return r;
            }
          ++r.files;
        }
      auto const waiting = inibackup::pendingPath (ini);
      if (!inibackup::writeWhole (waiting, settings)) {r.error = tr ("the settings cannot be written"); undo (); return r;}
      if (inibackup::checkFile (ini) == inibackup::Health::Good)
        {
          // password e chiavi non sono nella copia: restano quelle di questo PC
          QSettings const mine {ini, QSettings::IniFormat};
          QSettings to {waiting, QSettings::IniFormat};
          for (auto const& k : mine.allKeys ()) if (mshvset::isSecretKey (k) && !to.contains (k)) to.setValue (k, mine.value (k));
        }
      if (!removeFile (pending)) inibackup::writeWhole (mark, "1");
      r.restored = true;
      return r;
    }
  }
}
