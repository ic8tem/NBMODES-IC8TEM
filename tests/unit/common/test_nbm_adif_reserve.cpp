// IC8TEM-Claude (18/12, voce 496, IC8TEM: «File di riserva e riprova»): log ADIF bloccato da un altro programma
// (logbook/NbmAdifReserve.hpp): ordine, niente doppioni, niente QSO persi anche dopo un crash a meta'
#include <QtTest>
#include <QTemporaryDir>

#include "logbook/NbmAdifReserve.hpp"

using namespace nbm::adifreserve;

namespace
{
  Entry qso (QString const& call, QString const& time)
  {
    Entry e;
    e.call = call;
    e.grid = QStringLiteral ("JN70");
    e.band = QStringLiteral ("20m");
    e.mode = QStringLiteral ("FT8");
    e.record = QStringLiteral ("<call:%1>%2 <gridsquare:4>JN70 <mode:3>FT8 <qso_date:8>20261218 <time_on:6>%3 <band:3>20m")
      .arg (call.size ()).arg (call).arg (time).toLatin1 ();
    return e;
  }

  QByteArray header ()
  {
    return "ADIF Export\r\n<adif_ver:5>3.1.8\r\n<programid:6>WSJT-X\r\n<eoh>\r\n";
  }

  // log finto: come WorkedBefore::add (record + " <eor>" + CRLF), con un interruttore «bloccato»
  struct FakeLog
  {
    QString path;
    bool locked {false};
    int writes {0};
    int failAfter {-1};   // dopo n scritture riuscite si «blocca» (crash o altro programma a meta' del giro)
    bool add (Entry const& e)
    {
      if (locked || (failAfter >= 0 && writes >= failAfter)) return false;
      QFile f {path};
      if (!f.open (QIODevice::WriteOnly | QIODevice::Append)) return false;
      if (f.size () == 0) f.write (header ());
      f.write (e.record + " <eor>\r\n");
      ++writes;
      return true;
    }
    QStringList calls () const
    {
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly)) return {};
      QStringList out;
      QRegularExpression re {"<call:\\d+>(\\S+)", QRegularExpression::CaseInsensitiveOption};
      auto it = re.globalMatch (QString::fromLatin1 (f.readAll ()));
      while (it.hasNext ()) out << it.next ().captured (1);
      return out;
    }
  };
}

class TestNbmAdifReserve : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void vociAvantiEIndietro ()
  {
    auto const a = qso ("IK0NHT", "101500");
    auto const bytes = entryBytes (a);
    QVERIFY (bytes.endsWith ("<eor>\r\n"));
    bool broken = true;
    auto const back = parse (bytes + entryBytes (qso ("IZ7NLJ", "101530")), &broken);
    QVERIFY (!broken);
    QCOMPARE (back.size (), 2);
    QCOMPARE (back[0].call, QStringLiteral ("IK0NHT"));
    QCOMPARE (back[0].grid, QStringLiteral ("JN70"));
    QCOMPARE (back[0].band, QStringLiteral ("20m"));
    QCOMPARE (back[0].mode, QStringLiteral ("FT8"));
    QCOMPARE (back[0].record, a.record);   // i campi APP_NBMODES_ non finiscono nel log
    QCOMPARE (back[1].call, QStringLiteral ("IZ7NLJ"));
  }

  void pezzoRottoInFondo ()
  {
    bool broken = false;
    auto const data = entryBytes (qso ("IK0NHT", "101500")) + "<APP_NBMODES_CALL:6>IW2DNI <call:6>IW2";
    auto const back = parse (data, &broken);
    QVERIFY (broken);
    QCOMPARE (back.size (), 1);
  }

  void codaDelLog ()
  {
    auto const log = header () + qso ("A1AA", "1").record + " <eor>\r\n" + qso ("B1BB", "2").record + " <EOR>\r\n";
    auto const all = logRecords (log, true);
    QCOMPARE (all.size (), 2);
    QVERIFY (all.contains (recordKey (qso ("A1AA", "1").record)));
    // coda tagliata a meta' del primo record: il primo pezzo non conta
    auto const part = log.mid (log.indexOf ("<gridsquare"));
    auto const tail = logRecords (part, false);
    QCOMPARE (tail.size (), 1);
    QVERIFY (tail.contains (recordKey (qso ("B1BB", "2").record)));
  }

  void logBloccatoPoiLibero ()
  {
    QTemporaryDir dir;
    FakeLog log {dir.filePath ("wsjtx_log.adi")};
    auto const reserve = reservePath (log.path);
    QVERIFY (log.add (qso ("A1AA", "100000")));
    log.locked = true;
    // tre QSO con il log bloccato: in riserva, nell'ordine
    for (auto const& c : {"B1BB", "C1CC", "D1DD"}) QVERIFY (append (reserve, qso (c, "100100"), nullptr));
    auto add = [&log] (Entry const& e) {return log.add (e);};
    auto r = flush (reserve, log.path, add);
    QVERIFY (!r.done);
    QCOMPARE (r.added, 0);
    QCOMPARE (r.left, 3);
    QVERIFY (QFileInfo::exists (reserve));
    // il log si libera: tutti nel log, nell'ordine, il file di riserva sparisce
    log.locked = false;
    r = flush (reserve, log.path, add);
    QVERIFY (r.done);
    QCOMPARE (r.added, 3);
    QCOMPARE (r.left, 0);
    QVERIFY (!QFileInfo::exists (reserve));
    QCOMPARE (log.calls (), (QStringList {"A1AA", "B1BB", "C1CC", "D1DD"}));
    // nessun file: subito fatto, niente scritture
    r = flush (reserve, log.path, add);
    QVERIFY (r.done);
    QCOMPARE (r.added, 0);
  }

  void bloccatoAMetaGiro ()
  {
    QTemporaryDir dir;
    FakeLog log {dir.filePath ("wsjtx_log.adi")};
    auto const reserve = reservePath (log.path);
    for (auto const& c : {"B1BB", "C1CC", "D1DD"}) QVERIFY (append (reserve, qso (c, "100100"), nullptr));
    log.failAfter = 1;   // solo il primo passa
    auto add = [&log] (Entry const& e) {return log.add (e);};
    auto r = flush (reserve, log.path, add);
    QVERIFY (!r.done);
    QCOMPARE (r.added, 1);
    QCOMPARE (r.left, 2);
    QCOMPARE (parse ([&] {QFile f {reserve}; f.open (QIODevice::ReadOnly); return f.readAll ();} ()).size (), 2);
    log.failAfter = -1;
    r = flush (reserve, log.path, add);
    QVERIFY (r.done);
    QCOMPARE (r.added, 2);
    QCOMPARE (log.calls (), (QStringList {"B1BB", "C1CC", "D1DD"}));
  }

  void crashFraLogERiserva ()
  {
    // crash dopo aver scritto due QSO nel log ma prima di riscrivere il file di riserva: al giro dopo i due QSO si
    // saltano (gia' nel log), niente doppioni
    QTemporaryDir dir;
    FakeLog log {dir.filePath ("wsjtx_log.adi")};
    auto const reserve = reservePath (log.path);
    for (auto const& c : {"B1BB", "C1CC", "D1DD"}) QVERIFY (append (reserve, qso (c, "100100"), nullptr));
    QVERIFY (log.add (qso ("B1BB", "100100")));
    QVERIFY (log.add (qso ("C1CC", "100100")));
    auto add = [&log] (Entry const& e) {return log.add (e);};
    auto const r = flush (reserve, log.path, add);
    QVERIFY (r.done);
    QCOMPARE (r.skipped, 2);
    QCOMPARE (r.added, 1);
    QCOMPARE (log.calls (), (QStringList {"B1BB", "C1CC", "D1DD"}));
  }

  void stessoNominativoAltraOra ()
  {
    // stesso nominativo in un altro momento (altro record): non e' un doppione
    QTemporaryDir dir;
    FakeLog log {dir.filePath ("wsjtx_log.adi")};
    auto const reserve = reservePath (log.path);
    QVERIFY (log.add (qso ("B1BB", "090000")));
    QVERIFY (append (reserve, qso ("B1BB", "100100"), nullptr));
    auto const r = flush (reserve, log.path, [&log] (Entry const& e) {return log.add (e);});
    QVERIFY (r.done);
    QCOMPARE (r.added, 1);
    QCOMPARE (log.calls (), (QStringList {"B1BB", "B1BB"}));
  }

  void crashDuranteLaRiserva ()
  {
    // un pezzo di voce senza <eor> (crash mentre si scriveva la riserva): si toglie prima della voce nuova
    QTemporaryDir dir;
    auto const logPath = dir.filePath ("wsjtx_log.adi");
    auto const reserve = reservePath (logPath);
    QVERIFY (append (reserve, qso ("B1BB", "100100"), nullptr));
    {
      QFile f {reserve};
      QVERIFY (f.open (QIODevice::Append));
      f.write ("<APP_NBMODES_CALL:4>C1CC <call:4>C1");
    }
    qint64 dropped = 0;
    QVERIFY (append (reserve, qso ("D1DD", "100200"), nullptr, &dropped));
    QVERIFY (dropped > 0);
    QFile f {reserve};
    QVERIFY (f.open (QIODevice::ReadOnly));
    bool broken = true;
    auto const back = parse (f.readAll (), &broken);
    QVERIFY (!broken);
    QCOMPARE (back.size (), 2);
    QCOMPARE (back[0].call, QStringLiteral ("B1BB"));
    QCOMPARE (back[1].call, QStringLiteral ("D1DD"));
  }

  void accentiInCodificheDiverse ()
  {
    // revisione: il log (QTextStream, cp1252) e la riserva (UTF-8) hanno byte diversi per «Nicolò»; stessa chiave
    QTemporaryDir dir;
    auto const logPath = dir.filePath ("wsjtx_log.adi");
    auto const reserve = reservePath (logPath);
    auto e = qso ("B1BB", "100100");
    e.record += " <name:6>" + QStringLiteral ("Nicol\u00f2").toUtf8 ();
    QVERIFY (append (reserve, e, nullptr));
    {
      QFile f {logPath};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (header () + qso ("B1BB", "100100").record + " <name:6>Nicol\xf2 <eor>\r\n");   // crash dopo il log
    }
    int writes = 0;
    auto const r = flush (reserve, logPath, [&writes] (Entry const&) {++writes; return true;});
    QVERIFY (r.done);
    QCOMPARE (r.skipped, 1);
    QCOMPARE (writes, 0);
    // chiavi: altra ora o altra banda = altro QSO
    QVERIFY (recordKey (qso ("B1BB", "100100").record) != recordKey (qso ("B1BB", "100130").record));
    QVERIFY (recordKey ("<CALL:4>B1BB <QSO_DATE:8>20261218 <TIME_ON:6>100100 <BAND:3>20m <MODE:3>FT8")
             == recordKey ("<call:4>B1BB <band:3>20m <mode:3>FT8 <qso_date:8>20261218 <time_on:6>100100 <app_nbmodes_call:4>X1XX"));
  }

  void logGrandeSoloLaCoda ()
  {
    // log da piu' di 256 kB: si legge solo la coda, e basta per riconoscere i QSO di riserva appena scritti
    QTemporaryDir dir;
    FakeLog log {dir.filePath ("wsjtx_log.adi")};
    auto const reserve = reservePath (log.path);
    for (int i = 0; i < 3000; ++i) QVERIFY (log.add (qso (QStringLiteral ("K%1A").arg (i), "080000")));
    QVERIFY (QFileInfo {log.path}.size () > tailBytes (0));
    QVERIFY (append (reserve, qso ("B1BB", "100100"), nullptr));
    QVERIFY (log.add (qso ("B1BB", "100100")));   // crash dopo la scrittura nel log
    auto const r = flush (reserve, log.path, [&log] (Entry const& e) {return log.add (e);});
    QVERIFY (r.done);
    QCOMPARE (r.skipped, 1);
    QCOMPARE (r.added, 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmAdifReserve)

#include "test_nbm_adif_reserve.moc"
