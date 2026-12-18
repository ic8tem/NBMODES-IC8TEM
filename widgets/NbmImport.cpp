#include "NbmImport.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLockFile>
#include <QRegularExpression>
#include <QSet>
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
#include "NbmGuiWatch.hpp"   // IC8TEM-Claude (17/12, voce 487): pausa del cane da guardia della finestra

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

QString nbm::defaultKLogDatabase ()
{
  // KLog salva il database SQLite in GenericData/KLog/logbook.dat
  auto base = QStandardPaths::writableLocation (QStandardPaths::GenericDataLocation);
  return QDir {base}.absoluteFilePath ("KLog/logbook.dat");
}

namespace
{
  // candidati di nome tabella per ogni logbook (vuoto = la si trova da un campo nominativo)
  QStringList tableCandidates (nbm::ImportKind kind)
  {
    using K = nbm::ImportKind;
    switch (kind)
      {
      case K::QLog:    return {"contacts"};
      case K::Log4OM:  return {"Log", "log", "QSO", "qso"};
      case K::KLog:    return {"log", "log_1"};
      case K::Cqrlog:  return {"cqrlog_main"};
      default:         return {};   // PyQSO / SqliteOther: tabella trovata dal campo nominativo
      }
  }

  // legge la tabella dei QSO da un database gia' aperto e accoda i record ADIF
  void readQsoTable (QSqlDatabase & db, QStringList const& candidates,
                     nbm::ImportResult & r, QStringList & records)
  {
    QString table;
    for (auto const& t : candidates) if (db.tables ().contains (t, Qt::CaseInsensitive)) {table = t; break;}
    if (table.isEmpty ())
      for (auto const& t : db.tables ())
        if (column (db.record (t), {"callsign", "call"}) >= 0) {table = t; break;}
    if (table.isEmpty ())
      {
        r.error = QCoreApplication::translate ("NbmImport", "No QSO table found in the database");
        return;
      }
    r.source += QStringLiteral (" · ") + table;
    QSqlQuery q {db};
    q.setForwardOnly (true);
    if (!q.exec (QStringLiteral ("SELECT * FROM \"%1\"").arg (table)))
      {
        r.error = q.lastError ().text ();
        return;
      }
    auto const rec = q.record ();
    int const cCall = column (rec, {"callsign", "call"});
    int const cStart = column (rec, {"start_time", "qsodate", "qso_date", "datetime", "date"});
    int const cTime = column (rec, {"time_on", "qsotime", "time"});
    int const cBand = column (rec, {"band"});
    int const cMode = column (rec, {"mode"});
    int const cSub = column (rec, {"submode"});
    int const cGrid = column (rec, {"gridsquare", "grid", "locator", "loc", "qth_loc"});
    int const cFreq = column (rec, {"freq", "frequency"});
    int const cRstS = column (rec, {"rst_sent", "rstsent", "rst_s"});
    int const cRstR = column (rec, {"rst_rcvd", "rstrcvd", "rst_r"});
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

QString nbm::qsoKey (QString const& rec)
{
  auto field = [&rec] (char const * name) -> QString {
      QRegularExpression const re {QStringLiteral ("<%1:(\\d+)(?::[^>]*)?>").arg (QLatin1String (name)), QRegularExpression::CaseInsensitiveOption};
      auto const m = re.match (rec);
      return m.hasMatch () ? rec.mid (m.capturedEnd (), m.captured (1).toInt ()).trimmed ().toUpper () : QString {};
    };
  auto const call = field ("CALL");
  auto const date = field ("QSO_DATE");
  if (call.isEmpty () || date.isEmpty ()) return {};
  auto band = field ("BAND").toLower ();
  if (band.isEmpty ())
    {
      double const f = field ("FREQ").toDouble ();
      if (f > 0) band = QString::number (qRound (f * 10) / 10.0, 'f', 1);   // senza banda: la frequenza a 100 kHz
    }
  auto mode = field ("SUBMODE");
  if (mode.isEmpty ()) mode = field ("MODE");
  auto const time = field ("TIME_ON").left (4);   // al minuto, come MSHV
  return call + '|' + band + '|' + mode + '|' + date + '|' + time;
}

nbm::ImportResult nbm::importQsos (ImportKind kind, QString const& sourcePath, QString const& nbmLogPath)
{
  // IC8TEM-Claude (17/12, voce 487): un import grande su un PC vecchio tiene la finestra a lungo, non e' un blocco
  nbm::guiwatch::Pause const watchPause;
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
        QSqlDatabase db;
        if (kind == ImportKind::Cqrlog)
          {
            if (!QSqlDatabase::isDriverAvailable ("QMYSQL"))
              {
                r.error = QCoreApplication::translate ("NbmImport",
                  "The Qt MySQL driver (QMYSQL) is not available, so CQRLOG's embedded database "
                  "cannot be read here. In CQRLOG use File → Export → ADIF and import the .adi file.");
              }
            else
              {
                db = QSqlDatabase::addDatabase ("QMYSQL", name);
                db.setDatabaseName ("cqrlog001");
                db.setUserName ("cqrlog");
                auto const sp = sourcePath.trimmed ();   // "host:porta", un UNIX socket, o vuoto
                if (sp.isEmpty ())
                  db.setConnectOptions (QStringLiteral ("UNIX_SOCKET=%1/.config/cqrlog/database/sock").arg (QDir::homePath ()));
                else if (sp.contains ('/') || sp.contains ('\\'))
                  db.setConnectOptions (QStringLiteral ("UNIX_SOCKET=%1").arg (sp));
                else
                  {
                    db.setHostName (sp.section (':', 0, 0));
                    bool ok = false; int const port = sp.section (':', 1, 1).toInt (&ok);
                    if (ok && port > 0) db.setPort (port);
                  }
                r.source = QStringLiteral ("CQRLOG (cqrlog001)");
              }
          }
        else
          {
            db = QSqlDatabase::addDatabase ("QSQLITE", name);
            db.setDatabaseName (sourcePath);
            db.setConnectOptions ("QSQLITE_OPEN_READONLY");
            r.source = QDir::toNativeSeparators (sourcePath);
          }
        if (r.error.isEmpty ())
          {
            if (!db.open ())
              {
                r.error = db.lastError ().text ();
                if (kind == ImportKind::Cqrlog)
                  r.error += QStringLiteral ("\n") + QCoreApplication::translate ("NbmImport",
                    "(CQRLOG must be open, or export to ADIF and import the .adi instead.)");
              }
            else
              {
                readQsoTable (db, tableCandidates (kind), r, records);
                db.close ();
              }
          }
      }
      if (QSqlDatabase::contains (name)) QSqlDatabase::removeDatabase (name);
    }

  if (!r.error.isEmpty ())
    {
      LOG_ERROR ("Importazione QSO non riuscita da " << sourcePath.toStdString () << ": " << r.error.toStdString ());
      return r;
    }

  // 13/12 (revisione): lo stesso blocco di WorkedBefore::add, dalla lettura dei doppioni alla scrittura
  QLockFile lock {nbmLogPath + QStringLiteral (".lock")};
  lock.setStaleLockTime (30000);
  if (!lock.tryLock (3000)) LOG_WARN ("Importazione QSO: log occupato da un'altra istanza, si prosegue");
  // IC8TEM-Claude (7/12): si somma al log che c'e', senza i QSO gia' presenti ne' quelli ripetuti nella sorgente
  {
    QSet<QString> seen;
    QFile old {nbmLogPath};
    if (old.open (QIODevice::ReadOnly))
      {
        auto const text = QString::fromUtf8 (old.readAll ());
        old.close ();
        int pos = qMax (0, text.indexOf ("<EOH>", 0, Qt::CaseInsensitive));
        while (true)
          {
            auto const end = text.indexOf ("<EOR>", pos, Qt::CaseInsensitive);
            if (end < 0) break;
            auto const k = qsoKey (text.mid (pos, end - pos));
            if (!k.isEmpty ()) seen.insert (k);
            pos = end + 5;
          }
      }
    else if (old.exists ())   // senza leggerlo non si sa che cosa c'e' gia': niente doppioni a migliaia
      {
        r.error = old.errorString ();
        return r;
      }
    QStringList fresh;
    for (auto const& rec : records)
      {
        auto const k = qsoKey (rec);
        if (!k.isEmpty () && seen.contains (k)) {++r.duplicates; continue;}
        if (!k.isEmpty ()) seen.insert (k);
        fresh << rec;
      }
    records = fresh;
  }

  // aggiunta in coda al log di NBMODES (che si crea con l'intestazione se non c'e')
  // IC8TEM-Claude (13/12, revisione): una scrittura sola e controllata; se non riesce (disco pieno) il log torna com'era.
  // Prima diceva «aggiunti N» anche a disco pieno e lasciava un QSO a meta', che si fondeva col successivo fatto in aria
  QFile out {nbmLogPath};
  bool const fresh = !out.exists () || out.size () == 0;
  if (!out.open (QIODevice::WriteOnly | QIODevice::Append))
    {
      r.error = out.errorString ();
      return r;
    }
  qint64 const sizeBefore = out.size ();
  QByteArray bytes;
  if (fresh) bytes += "NBMODES-IC8TEM ADIF Export\n<ADIF_VER:5>3.1.4\n<PROGRAMID:14>NBMODES-IC8TEM\n<EOH>\n";
  for (auto const& rec : records) {bytes += rec.toUtf8 (); bytes += '\n';}
#ifdef Q_OS_WIN
  bytes.replace ("\r\n", "\n");
  bytes.replace ("\n", "\r\n");
#endif
  if (out.write (bytes) != bytes.size () || !out.flush ())
    {
      r.error = out.errorString ();
      out.resize (sizeBefore);
      LOG_ERROR ("Importazione QSO non riuscita, il log torna com'era: " << r.error.toStdString ());
      return r;
    }
  out.close ();
  r.written = records.size ();
  LOG_INFO ("Importazione QSO: " << r.written << " scritti, " << r.duplicates << " gia' nel log, " << r.skipped << " saltati, letti " << r.read
            << " da " << r.source.toStdString ());
  return r;
}
