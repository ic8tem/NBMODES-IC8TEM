#include "NbmImport.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStandardPaths>
#include <QStringList>
#include <QTextStream>
#include <QUuid>

#include "Logger.hpp"

namespace
{
  QString adifField (QString const& name, QString const& value)
  {
    if (value.isEmpty ()) return {};
    auto const bytes = value.toUtf8 ();
    return QStringLiteral ("<%1:%2>%3").arg (name).arg (bytes.size ()).arg (value);
  }

  // primo campo presente (senza distinzione tra maiuscole e minuscole) fra i nomi possibili
  int column (QSqlRecord const& rec, QStringList const& names)
  {
    for (auto const& n : names)
      for (int i = 0; i < rec.count (); ++i)
        if (rec.fieldName (i).compare (n, Qt::CaseInsensitive) == 0) return i;
    return -1;
  }

  QDateTime parseWhen (QVariant const& v)
  {
    QDateTime t;
    if (v.type () == QVariant::DateTime) {t = v.toDateTime (); if (t.isValid ()) return t.toUTC ();}
    auto const s = v.toString ().trimmed ();   // i log salvano l'ora in UTC
    for (auto const& f : {"yyyy-MM-ddTHH:mm:ss.zzzZ", "yyyy-MM-ddTHH:mm:ssZ", "yyyy-MM-dd HH:mm:ss",
                          "yyyy-MM-ddTHH:mm:ss", "yyyyMMdd HHmmss", "yyyyMMddHHmmss"})
      {
        t = QDateTime::fromString (s, QString::fromLatin1 (f));
        if (t.isValid ()) {t.setTimeSpec (Qt::UTC); return t;}
      }
    t = QDateTime::fromString (s, Qt::ISODateWithMs);
    if (t.isValid ()) return t.toUTC ();
    return {};
  }
}

QString nbm::defaultQLogDatabase ()
{
  // QLog usa AppLocalDataLocation con organizzazione "hamradio" e applicazione "QLog"
  auto base = QStandardPaths::writableLocation (QStandardPaths::GenericDataLocation);
  return QDir {base}.absoluteFilePath ("hamradio/QLog/qlog.db");
}

nbm::ImportResult nbm::importQsos (ImportKind kind, QString const& sourcePath, QString const& nbmLogPath)
{
  ImportResult r;
  QStringList records;

  if (kind == ImportKind::Adif)
    {
      QFile in {sourcePath};
      if (!in.open (QIODevice::ReadOnly)) {r.error = in.errorString (); return r;}
      auto const text = QString::fromUtf8 (in.readAll ());
      auto start = text.indexOf ("<EOH>", 0, Qt::CaseInsensitive);
      start = start < 0 ? 0 : start + 5;
      int pos = start;
      while (true)
        {
          auto const end = text.indexOf ("<EOR>", pos, Qt::CaseInsensitive);
          if (end < 0) break;
          auto rec = text.mid (pos, end - pos).trimmed ();
          pos = end + 5;
          ++r.read;
          if (!rec.contains ("<CALL:", Qt::CaseInsensitive)) {++r.skipped; continue;}
          records << rec + "<EOR>";
        }
      r.source = QDir::toNativeSeparators (sourcePath);
    }
  else
    {
      auto const name = QStringLiteral ("nbm-import-") + QUuid::createUuid ().toString (QUuid::WithoutBraces);
      {
        auto db = QSqlDatabase::addDatabase ("QSQLITE", name);
        db.setDatabaseName (sourcePath);
        db.setConnectOptions ("QSQLITE_OPEN_READONLY");
        if (!db.open ())
          {
            r.error = db.lastError ().text ();
          }
        else
          {
            // QLog: tabella contacts. Log4OM 2: tabella Log (o la prima con un campo nominativo)
            QStringList candidates = kind == ImportKind::QLog ? QStringList {"contacts"} : QStringList {"Log", "log", "QSO", "qso"};
            QString table;
            for (auto const& t : candidates) if (db.tables ().contains (t, Qt::CaseInsensitive)) {table = t; break;}
            if (table.isEmpty ())
              for (auto const& t : db.tables ())
                if (column (db.record (t), {"callsign", "call"}) >= 0) {table = t; break;}
            if (table.isEmpty ())
              {
                r.error = QCoreApplication::translate ("NbmImport", "Nessuna tabella di QSO trovata nel database");
              }
            else
              {
                r.source = QDir::toNativeSeparators (sourcePath) + " · " + table;
                QSqlQuery q {db};
                q.setForwardOnly (true);
                if (!q.exec (QStringLiteral ("SELECT * FROM \"%1\"").arg (table)))
                  {
                    r.error = q.lastError ().text ();
                  }
                else
                  {
                    auto const rec = q.record ();
                    int const cCall = column (rec, {"callsign", "call"});
                    int const cStart = column (rec, {"start_time", "qsodate", "qso_date", "datetime", "date"});
                    int const cTime = column (rec, {"time_on", "qsotime", "time"});
                    int const cBand = column (rec, {"band"});
                    int const cMode = column (rec, {"mode"});
                    int const cSub = column (rec, {"submode"});
                    int const cGrid = column (rec, {"gridsquare", "grid", "locator"});
                    int const cFreq = column (rec, {"freq", "frequency"});
                    int const cRstS = column (rec, {"rst_sent", "rstsent"});
                    int const cRstR = column (rec, {"rst_rcvd", "rstrcvd"});
                    while (q.next ())
                      {
                        ++r.read;
                        auto const call = cCall >= 0 ? q.value (cCall).toString ().trimmed ().toUpper () : QString {};
                        auto when = cStart >= 0 ? parseWhen (q.value (cStart)) : QDateTime {};
                        if (when.isValid () && cTime >= 0)
                          {
                            auto const t = QTime::fromString (q.value (cTime).toString ().left (6).leftJustified (6, '0'), "hhmmss");
                            if (t.isValid () && when.time () == QTime {0, 0}) when.setTime (t);
                          }
                        if (call.isEmpty () || !when.isValid ()) {++r.skipped; continue;}
                        QString line;
                        line += adifField ("CALL", call);
                        line += adifField ("QSO_DATE", when.toString ("yyyyMMdd"));
                        line += adifField ("TIME_ON", when.toString ("HHmmss"));
                        if (cBand >= 0) line += adifField ("BAND", q.value (cBand).toString ().trimmed ());
                        if (cMode >= 0) line += adifField ("MODE", q.value (cMode).toString ().trimmed ().toUpper ());
                        if (cSub >= 0) line += adifField ("SUBMODE", q.value (cSub).toString ().trimmed ().toUpper ());
                        if (cGrid >= 0) line += adifField ("GRIDSQUARE", q.value (cGrid).toString ().trimmed ().toUpper ());
                        if (cFreq >= 0)
                          {
                            double f = q.value (cFreq).toDouble ();
                            if (f > 1e5) f /= 1e6;   // alcuni log salvano Hz, ADIF vuole MHz
                            if (f > 0) line += adifField ("FREQ", QString::number (f, 'f', 6));
                          }
                        if (cRstS >= 0) line += adifField ("RST_SENT", q.value (cRstS).toString ().trimmed ());
                        if (cRstR >= 0) line += adifField ("RST_RCVD", q.value (cRstR).toString ().trimmed ());
                        records << line + "<EOR>";
                      }
                  }
              }
            db.close ();
          }
      }
      QSqlDatabase::removeDatabase (name);
    }

  if (!r.error.isEmpty ())
    {
      LOG_ERROR ("Importazione QSO non riuscita da " << sourcePath.toStdString () << ": " << r.error.toStdString ());
      return r;
    }

  // aggiunta in coda al log di NBMODES (che si crea con l'intestazione se non c'e')
  QFile out {nbmLogPath};
  bool const fresh = !out.exists () || out.size () == 0;
  if (!out.open (QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
      r.error = out.errorString ();
      return r;
    }
  QTextStream ts {&out};
  ts.setCodec ("UTF-8");
  if (fresh) ts << "NBMODES-IC8TEM ADIF Export\n<ADIF_VER:5>3.1.4\n<PROGRAMID:14>NBMODES-IC8TEM\n<EOH>\n";
  for (auto const& rec : records) ts << rec << '\n';
  r.written = records.size ();
  LOG_INFO ("Importazione QSO: " << r.written << " scritti, " << r.skipped << " saltati, letti " << r.read
            << " da " << r.source.toStdString ());
  return r;
}
