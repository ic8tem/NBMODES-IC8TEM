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
#include "models/Bands.hpp"

namespace
{
  // IC8TEM-Claude (22/12, voce 517): chiavi dei QSO (nbm::qsoKey) dei record ADIF in un pezzo di log
  void collectKeys (QString const& text, int pos, QSet<QString>& seen, std::atomic_bool const * stop = nullptr)
  {
    // revisione: anche qui si guarda lo stop (log enormi: la chiusura non deve aspettare minuti)
    for (int n = 0; ; ++n)
      {
        auto const end = text.indexOf ("<EOR>", pos, Qt::CaseInsensitive);
        if (end < 0 || (stop && !(n & 1023) && stop->load ())) break;
        auto const k = nbm::qsoKey (text.mid (pos, end - pos));
        if (!k.isEmpty ()) seen.insert (k);
        pos = end + 5;
      }
  }

  // posizione (in byte) subito dopo l'ultimo <eor> del log: da li' si rilegge quello che altri hanno aggiunto
  qint64 afterLastEor (QByteArray const& bytes)
  {
    auto const a = bytes.lastIndexOf ("<eor>");
    auto const b = bytes.lastIndexOf ("<EOR>");
    auto const c = bytes.lastIndexOf ("<Eor>");
    auto const last = qMax (a, qMax (b, c));
    return last < 0 ? 0 : last + 5;
  }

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

  // IC8TEM-Claude (30/12, voce 846): data e ora di un QSO. I log scrivono in UTC: senza fuso («2026-12-30 12:34», coi secondi o coi
  // millesimi, con lo spazio o con la T) e' UTC, col fuso (Z, +01:00) si rispetta. Mai passando dall'ora locale: in Italia un QSO
  // finiva un'ora o due prima, la data senza ora slittava al giorno prima, e fra le 02:00 e le 03:00 del giorno in cui comincia
  // l'ora legale (ore che da noi non esistono) si perdeva. Senza ora: le 00:00, poi si guarda la colonna dell'ora
  QDateTime parseWhen (QVariant const& v)
  {
    if (v.type () == QVariant::DateTime)
      {
        auto const t = v.toDateTime ();
        if (t.isValid ()) return t.timeSpec () == Qt::LocalTime ? QDateTime {t.date (), t.time (), Qt::UTC} : t.toUTC ();
      }
    // una volta per thread: si legge per ogni QSO (PC vecchi, log da centinaia di migliaia)
    static thread_local QRegularExpression const re {QStringLiteral (
        "^(\\d{4})([-/.]?)(\\d{2})\\2(\\d{2})"
        "(?:[T ]*(\\d{2}):?(\\d{2})(?::?(\\d{2})(?:[.,](\\d+))?)?\\s*(?:(Z|UTC)|([+-])(\\d{2}):?(\\d{2})?)?)?$"),
        QRegularExpression::CaseInsensitiveOption};
    auto const s = v.toString ().trimmed ();
    auto const m = re.match (s);
    if (m.hasMatch ())
      {
        QDate const date {m.captured (1).toInt (), m.captured (3).toInt (), m.captured (4).toInt ()};
        QTime const time {m.captured (5).toInt (), m.captured (6).toInt (), m.captured (7).toInt ()
                          , m.captured (8).leftJustified (3, '0', true).toInt ()};
        if (date.isValid () && time.isValid ())
          {
            int const shift = (m.captured (11).toInt () * 60 + m.captured (12).toInt ()) * 60;
            return QDateTime {date, time, Qt::UTC}.addSecs (m.captured (10) == QLatin1String ("-") ? shift : -shift);
          }
      }
    auto const t = QDateTime::fromString (s, Qt::ISODateWithMs);   // le altre forme ISO (24:00:00)
    if (!t.isValid ()) return {};
    return t.timeSpec () == Qt::LocalTime ? QDateTime {t.date (), t.time (), Qt::UTC} : t.toUTC ();
  }

  // IC8TEM-Claude (30/12, voce 846): ora in una colonna a parte: «hhmm», «hhmmss» e anche «h:mm», «hh:mm», «hh:mm:ss» (CQRLOG
  // scrive «12:34»: con i due punti non si leggeva e il QSO finiva alle 00:00)
  QTime parseTime (QVariant const& v)
  {
    auto s = v.toString ().trimmed ();
    if (s.contains (':'))
      {
        QString digits;
        for (auto const& part : s.split (':')) digits += part.left (2).rightJustified (2, '0');
        s = digits;
      }
    else if (s.size () == 3 || s.size () == 5) s.prepend ('0');   // colonna numerica: «105» e' 01:05, non 10:50
    return QTime::fromString (s.left (6).leftJustified (6, '0'), "hhmmss");
  }

  // IC8TEM-Claude (31/12, voce 881): nome ADIF della banda che contiene questa frequenza, vuoto se e' fuori da tutte
  QString bandAt (double mhz)
  {
    static thread_local Bands const bands;   // solo una tabella: una per thread, si legge per ogni QSO
    return mhz > 0 && mhz < 1e6 ? Bands::adif (bands.find (Radio::Frequency (qRound64 (mhz * 1e6)))) : QString {};
  }

  // IC8TEM-Claude (30/12, voce 846): MHz da un database di Log4OM, che scrive in kHz. Un programma esterno puo' averci messo MHz o
  // Hz: se la banda («20m», «70cm», «6mm») dice chiaro che e' cosi' si crede alla banda, altrimenti sono kHz
  double log4omMhz (double f, QString const& band)
  {
    static QRegularExpression const re {QStringLiteral ("^([0-9.]+) *(mm|cm|m)$"), QRegularExpression::CaseInsensitiveOption};
    auto const m = re.match (band);
    double const length = m.captured (1).toDouble ();
    if (length > 0)
      {
        auto const unit = m.captured (2).toLower ();
        double const middle = 300. / (length * (unit == QLatin1String ("mm") ? 1e-3 : unit == QLatin1String ("cm") ? 1e-2 : 1.));
        for (double const scale : {1e-3, 1., 1e-6})
          if (f * scale > middle / 1.3 && f * scale < middle * 1.3) return f * scale;
      }
    // voce 881: senza banda vale l'unita' che cade in una banda. Gli Hz per primi: 144174000 sono i 2 m, non 144 GHz
    else for (double const scale : {1e-6, 1e-3, 1.}) if (!bandAt (f * scale).isEmpty ()) return f * scale;
    return f * 1e-3;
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
      // IC8TEM-Claude (30/12, voce 846): i file .cqrlog della 4.0 si aprono come «altro SQLite»
      case K::SqliteOther: return {"cqrlog_main"};
      default:         return {};   // PyQSO: tabella trovata dal campo nominativo
      }
  }

  // legge la tabella dei QSO da un database gia' aperto e accoda i record ADIF
  void readQsoTable (QSqlDatabase & db, nbm::ImportKind kind,
                     nbm::ImportResult & r, QStringList & records, std::atomic_bool const * stop)
  {
    QStringList const calls {"callsign", "call"};
    QStringList const dates {"start_time", "qsodate", "qso_date", "datetime", "date"};
    QString table;
    for (auto const& t : tableCandidates (kind)) if (db.tables ().contains (t, Qt::CaseInsensitive)) {table = t; break;}
    // IC8TEM-Claude (30/12, voce 846): prima una tabella che abbia anche la data: CQRLOG 4 ha «qslmgr» (nominativo e manager)
    // prima dei QSO, e si leggeva quella saltando tutto
    for (bool const dated : {true, false})
      if (table.isEmpty ())
        for (auto const& t : db.tables ())
          {
            auto const fields = db.record (t);
            if (column (fields, calls) >= 0 && (!dated || column (fields, dates) >= 0)) {table = t; break;}
          }
    if (table.isEmpty ())
      {
        r.error = QCoreApplication::translate ("NbmImport", "No QSO table found in the database");
        return;
      }
    r.source += QStringLiteral (" · ") + table;
    QSqlQuery q {db};
    q.setForwardOnly (true);
    // IC8TEM-Claude (30/12, voce 846): per MySQL fra virgolette doppie c'e' un testo, non una tabella: da CQRLOG non si leggeva niente
    if (!q.exec ((kind == nbm::ImportKind::Cqrlog ? QStringLiteral ("SELECT * FROM `%1`") : QStringLiteral ("SELECT * FROM \"%1\"")).arg (table)))
      {
        r.error = q.lastError ().text ();
        return;
      }
    auto const rec = q.record ();
    int const cCall = column (rec, calls);
    int const cStart = column (rec, dates);
    int const cTime = column (rec, {"time_on", "qsotime", "time", "timeon"});
    int const cBand = column (rec, {"band"});
    int const cMode = column (rec, {"mode"});
    int const cSub = column (rec, {"submode"});
    int const cGrid = column (rec, {"gridsquare", "grid", "locator", "loc", "qth_loc"});
    int const cFreq = column (rec, {"freq", "frequency"});
    int const cRstS = column (rec, {"rst_sent", "rstsent", "rst_s"});
    int const cRstR = column (rec, {"rst_rcvd", "rstrcvd", "rst_r"});
    // IC8TEM-Claude (30/12, voce 846): Log4OM si riconosce anche se il file si apre come «altro SQLite»
    bool const log4om = kind == nbm::ImportKind::Log4OM || (column (rec, {"qsoid"}) >= 0 && column (rec, {"qsodate"}) >= 0);
    while (q.next ())
      {
        if (stop && stop->load ()) return;   // voce 517: il programma si chiude, il chiamante dice «interrotta»
        ++r.read;
        auto const call = cCall >= 0 ? q.value (cCall).toString ().trimmed ().toUpper () : QString {};
        auto when = cStart >= 0 ? parseWhen (q.value (cStart)) : QDateTime {};
        if (when.isValid () && cTime >= 0)
          {
            auto const t = parseTime (q.value (cTime));
            if (t.isValid () && when.time () == QTime {0, 0}) when.setTime (t);
          }
        if (call.isEmpty () || !when.isValid ()) {++r.skipped; continue;}
        QString line;
        line += adifField ("CALL", call);
        line += adifField ("QSO_DATE", when.toString ("yyyyMMdd"));
        line += adifField ("TIME_ON", when.toString ("HHmmss"));
        auto band = cBand >= 0 ? q.value (cBand).toString ().trimmed () : QString {};
        double f = cFreq >= 0 ? q.value (cFreq).toDouble () : 0.;
        // IC8TEM-Claude (30/12, voce 846): 14074 kHz finiva nel log come 14074 MHz
        if (log4om) f = log4omMhz (f, band);
        else if (f > 1e5) f /= 1e6;   // alcuni log salvano Hz, ADIF vuole MHz
        // IC8TEM-Claude (31/12, voce 881, IC8TEM: «si ricava dalla frequenza; senza frequenza il QSO si salta e si conta»): senza banda
        // il «già lavorato» non sapeva dove metterlo
        if (band.isEmpty ()) band = bandAt (f);
        if (log4om && band.isEmpty () && !(f > 0)) {++r.noBand; continue;}
        line += adifField ("BAND", band);
        if (cMode >= 0) line += adifField ("MODE", q.value (cMode).toString ().trimmed ().toUpper ());
        if (cSub >= 0) line += adifField ("SUBMODE", q.value (cSub).toString ().trimmed ().toUpper ());
        if (cGrid >= 0) line += adifField ("GRIDSQUARE", q.value (cGrid).toString ().trimmed ().toUpper ());
        if (f > 0) line += adifField ("FREQ", QString::number (f, 'f', 6));
        if (cRstS >= 0) line += adifField ("RST_SENT", q.value (cRstS).toString ().trimmed ());
        if (cRstR >= 0) line += adifField ("RST_RCVD", q.value (cRstR).toString ().trimmed ());
        records << line + "<EOR>";
      }
  }
}

QString nbm::qsoKey (QString const& rec)
{
  // IC8TEM-Claude (22/12, voce 517, revisione): le espressioni si costruivano a ogni campo di ogni QSO (7 per record): con
  // un log da centinaia di migliaia di QSO erano decine di secondi su un PC vecchio. Una volta per thread
  static thread_local QHash<QByteArray, QRegularExpression> cache;
  auto field = [&rec] (char const * name) -> QString {
      auto it = cache.find (name);
      if (it == cache.end ())
        it = cache.insert (name, QRegularExpression {QStringLiteral ("<%1:(\\d+)(?::[^>]*)?>").arg (QLatin1String (name)),
                                                      QRegularExpression::CaseInsensitiveOption});
      auto const m = it->match (rec);
      return m.hasMatch () ? rec.mid (m.capturedEnd (), m.captured (1).toInt ()).trimmed ().toUpper () : QString {};
    };
  auto const call = field ("CALL");
  auto const date = field ("QSO_DATE");
  if (call.isEmpty () || date.isEmpty ()) return {};
  auto band = field ("BAND").toLower ();
  if (band.isEmpty ())
    {
      double const f = field ("FREQ").toDouble ();
      band = bandAt (f).toLower ();   // voce 881: lo stesso QSO, scritto prima senza banda e adesso con, e' un doppione
      if (band.isEmpty () && f > 0) band = QString::number (qRound (f * 10) / 10.0, 'f', 1);   // fuori banda: la frequenza a 100 kHz
    }
  auto mode = field ("SUBMODE");
  if (mode.isEmpty ()) mode = field ("MODE");
  auto const time = field ("TIME_ON").left (4);   // al minuto, come MSHV
  return call + '|' + band + '|' + mode + '|' + date + '|' + time;
}

// IC8TEM-Claude (22/12, voce 517, IW2DNI 19/12, IC8TEM: «Sì, segnale»): adesso gira in un thread a parte (MainWindow::
// nbmImportQsosFrom), quindi niente pausa del cane da guardia della finestra (voce 487): coprirebbe un blocco vero.
// Niente oggetti della finestra qui dentro; la connessione al database si crea e si chiude in questo thread
nbm::ImportResult nbm::importQsos (ImportKind kind, QString const& sourcePath, QString const& nbmLogPath,
                                   std::atomic_bool const * stop, std::function<void ()> const& beforeWrite)
{
  ImportResult r;
  QStringList records;
  auto const stopped = [stop] {return stop && stop->load ();};

  if (kind == ImportKind::Adif)
    {
      QFile in {sourcePath};
      if (!in.open (QIODevice::ReadOnly)) {r.error = in.errorString (); return r;}
      auto const text = QString::fromUtf8 (in.readAll ());
      auto start = text.indexOf ("<EOH>", 0, Qt::CaseInsensitive);
      start = start < 0 ? 0 : start + 5;
      int pos = start;
      while (!stopped ())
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
                readQsoTable (db, kind, r, records, stop);
                db.close ();
              }
          }
      }
      if (QSqlDatabase::contains (name)) QSqlDatabase::removeDatabase (name);
    }

  if (r.error.isEmpty () && stopped ())
    {
      r.stopped = true;
      r.error = QCoreApplication::translate ("NbmImport", "Import stopped because NBMODES is closing: nothing was written.");
    }
  if (!r.error.isEmpty ())
    {
      LOG_ERROR ("Importazione QSO non riuscita da " << sourcePath.toStdString () << ": " << r.error.toStdString ());
      return r;
    }

  // IC8TEM-Claude (7/12): si somma al log che c'e', senza i QSO gia' presenti ne' quelli ripetuti nella sorgente.
  // IC8TEM-Claude (22/12, voce 517): la lettura del log (centinaia di MB su un PC vecchio: anche molti secondi) si fa SENZA
  // il lucchetto. Prima lo teneva per tutta la lettura: un QSO registrato intanto (WorkedBefore::add aspetta 2 s, poi scrive
  // lo stesso) finiva nel log mentre questa funzione apriva il file, e su Windows la scrittura dell'importazione poteva
  // finirgli sopra; a disco pieno il «torna com'era» lo cancellava. Ora il lucchetto si prende solo per scrivere: si
  // rilegge quello che e' stato aggiunto dopo la lettura (i suoi QSO contano come gia' nel log), si scrive in fondo
  QSet<QString> seen;
  qint64 readUpTo = 0;
  {
    QFile old {nbmLogPath};
    if (old.open (QIODevice::ReadOnly))
      {
        auto bytes = old.readAll ();
        old.close ();
        readUpTo = afterLastEor (bytes);
        auto const text = QString::fromUtf8 (bytes);
        bytes = QByteArray {};   // PC da 4 GB: non tenere due copie del log
        collectKeys (text, qMax (0, text.indexOf ("<EOH>", 0, Qt::CaseInsensitive)), seen, stop);
      }
    else if (old.exists ())   // senza leggerlo non si sa che cosa c'e' gia': niente doppioni a migliaia
      {
        r.error = old.errorString ();
        return r;
      }
  }
  auto const dropKnown = [&r, &seen, &stopped] (QStringList const& in) {
      QStringList fresh;
      int n = 0;
      for (auto const& rec : in)
        {
          if (!(++n & 1023) && stopped ()) break;   // revisione: chiusura, si esce subito sotto (niente si scrive)
          auto const k = qsoKey (rec);
          if (!k.isEmpty () && seen.contains (k)) {++r.duplicates; continue;}
          if (!k.isEmpty ()) seen.insert (k);
          fresh << rec;
        }
      return fresh;
    };
  records = dropKnown (records);
  if (beforeWrite) beforeWrite ();   // solo per le prove: un QSO registrato a meta' importazione
  if (stopped ())
    {
      r.stopped = true;
      r.error = QCoreApplication::translate ("NbmImport", "Import stopped because NBMODES is closing: nothing was written.");
      LOG_WARN ("Importazione QSO interrotta prima di scrivere (chiusura): log non toccato");
      return r;
    }
  if (records.isEmpty ())
    {
      LOG_INFO ("Importazione QSO: niente di nuovo, " << r.duplicates << " gia' nel log, " << r.skipped + r.noBand << " saltati (" << r.noBand << " senza banda ne' frequenza), letti "
                << r.read << " da " << r.source.toStdString ());
      return r;
    }

  // 13/12 (revisione): lo stesso lucchetto di WorkedBefore::add
  QLockFile lock {nbmLogPath + QStringLiteral (".lock")};
  lock.setStaleLockTime (30000);
  // IC8TEM-Claude (22/12, voce 517, revisione): l'importazione non e' urgente: senza il lucchetto non scrive. Prima scriveva
  // dopo 3 s: un salvataggio lungo della finestra Log (QSaveFile) avrebbe poi rinominato il suo file sopra i QSO importati.
  // Fino a 60 s, guardando lo stop; poi «log occupato»
  bool locked = false;
  for (int i = 0; i < 60 && !locked && !stopped (); ++i) locked = lock.tryLock (1000);
  if (!locked)
    {
      r.stopped = stopped ();
      r.error = r.stopped
        ? QCoreApplication::translate ("NbmImport", "Import stopped because NBMODES is closing: nothing was written.")
        : QCoreApplication::translate ("NbmImport", "The NBMODES log is in use by another program: nothing was written, try again.");
      LOG_WARN ("Importazione QSO: log occupato (lucchetto non preso), niente scritto");
      return r;
    }
  {
    QFile grown {nbmLogPath};
    // revisione: un file piu' corto di prima e' stato riscritto (finestra Log): si rileggono tutte le chiavi
    if (grown.open (QIODevice::ReadOnly) && grown.size () != readUpTo && grown.seek (grown.size () < readUpTo ? 0 : readUpTo))
      {
        QSet<QString> added;
        collectKeys (QString::fromUtf8 (grown.readAll ()), 0, added);
        grown.close ();
        if (!added.isEmpty ())
          {
            LOG_INFO ("Importazione QSO: " << added.size () << " QSO aggiunti al log durante la lettura, si tengono");
            QStringList kept;
            for (auto const& rec : records)
              {
                auto const k = qsoKey (rec);
                if (!k.isEmpty () && added.contains (k)) {++r.duplicates; continue;}
                kept << rec;
              }
            records = kept;
          }
      }
  }

  // aggiunta in coda al log di NBMODES (che si crea con l'intestazione se non c'e')
  // IC8TEM-Claude (13/12, revisione): una scrittura sola e controllata; se non riesce (disco pieno) il log torna com'era.
  // Prima diceva «aggiunti N» anche a disco pieno e lasciava un QSO a meta', che si fondeva col successivo fatto in aria
  QFile out {nbmLogPath};
  if (!out.open (QIODevice::WriteOnly | QIODevice::Append))
    {
      r.error = out.errorString ();
      return r;
    }
  qint64 const sizeBefore = out.size ();
  bool const fresh = sizeBefore == 0;
  QByteArray bytes;
  if (fresh) bytes += "NBMODES-IC8TEM ADIF Export\n<ADIF_VER:5>3.1.4\n<PROGRAMID:14>NBMODES-IC8TEM\n<EOH>\n";
  for (auto const& rec : records) {bytes += rec.toUtf8 (); bytes += '\n';}
#ifdef Q_OS_WIN
  bytes.replace ("\r\n", "\n");
  bytes.replace ("\n", "\r\n");
#endif
  out.seek (out.size ());   // voce 517: come WorkedBefore::add, su Windows l'aggiunta in fondo si fissa all'apertura
  if (out.write (bytes) != bytes.size () || !out.flush ())
    {
      r.error = out.errorString ();
      out.resize (sizeBefore);   // col lucchetto preso nessuno ha aggiunto altro
      LOG_ERROR ("Importazione QSO non riuscita, il log torna com'era: " << r.error.toStdString ());
      return r;
    }
  out.close ();
  r.written = records.size ();
  LOG_INFO ("Importazione QSO: " << r.written << " scritti, " << r.duplicates << " gia' nel log, " << r.skipped + r.noBand << " saltati (" << r.noBand << " senza banda ne' frequenza), letti " << r.read
            << " da " << r.source.toStdString ());
  return r;
}
