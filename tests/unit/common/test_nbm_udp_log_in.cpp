// IC8TEM-Claude (25/12, voce 789, IC8TEM: «l'ingresso di stringhe udp per messa a log… una uscita di udp, che è somma dei log»)
#include <QtTest>
#include "widgets/NbmUdpLogIn.hpp"

using namespace nbm::udplog;

namespace
{
  QByteArray field (char const * name, QByteArray const& v) {return QByteArray {"<"} + name + ':' + QByteArray::number (v.size ()) + '>' + v + ' ';}
  QByteArray qso (QByteArray const& call = "DK5EW", QByteArray const& time = "101500", QByteArray const& band = "20m", QByteArray const& mode = "FT8")
  {
    return field ("call", call) + field ("gridsquare", "JN48") + field ("mode", mode) + field ("qso_date", "20261225")
      + field ("time_on", time) + field ("band", band) + field ("freq", "14.075500");
  }
  QByteArray u32 (quint32 v) {QByteArray b (4, '\0'); qToBigEndian (v, reinterpret_cast<uchar *> (b.data ())); return b;}
  QByteArray wsjtx (quint32 type, QByteArray const& payload)
  {
    return u32 (0xadbccbda) + u32 (2) + u32 (type) + u32 (6) + "WSJT-X" + payload;
  }
}

class TestNbmUdpLogIn : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void plainAdif ()
  {
    auto const r = parse (qso () + "<eor>");
    QCOMPARE (r.bad, 0);
    QCOMPARE (r.qsos.size (), 1);
    auto const& q = r.qsos.at (0);
    QCOMPARE (q.call, QStringLiteral ("DK5EW"));
    QCOMPARE (q.grid, QStringLiteral ("JN48"));
    QCOMPARE (q.band, QStringLiteral ("20m"));
    QCOMPARE (q.mode, QStringLiteral ("FT8"));
    QCOMPARE (q.on, QDateTime (QDate {2026, 12, 25}, QTime {10, 15}, Qt::UTC));
    QVERIFY (!q.record.toLower ().contains ("<eor>"));
    QCOMPARE (parse (q.record).qsos.at (0).record, q.record);   // riletto resta uguale
    QCOMPARE (parse (qso ()).qsos.size (), 1);                  // anche senza <eor>
    QCOMPARE (parse (qso ().toUpper () + "<EOR>").qsos.size (), 1);
  }

  void manyRecordsAndHeader ()
  {
    auto const r = parse ("ADIF Export <adif_ver:5>3.1.0 <programid:3>Log <eoh>\r\n" + qso () + "<eor>\r\n" + qso ("IK0NHT/P") + "<EOR>\r\n");
    QCOMPARE (r.bad, 0);
    QCOMPARE (r.qsos.size (), 2);
    QCOMPARE (r.qsos.at (1).call, QStringLiteral ("IK0NHT/P"));
    QVERIFY (!r.qsos.at (0).record.contains ("programid"));
  }

  void wsjtxMessages ()
  {
    auto const adif = "\n<adif_ver:5>3.1.0\n<programid:6>WSJT-X\n<EOH>\n" + qso ("K1ABC") + "<EOR>";
    auto const r = parse (wsjtx (12, u32 (quint32 (adif.size ())) + adif));
    QCOMPARE (r.qsos.size (), 1);
    QCOMPARE (r.qsos.at (0).call, QStringLiteral ("K1ABC"));
    // gli altri messaggi (Status, Decode) si ignorano in silenzio, anche se dentro c'e' un testo
    QCOMPARE (parse (wsjtx (2, qso () + "<eor>")).qsos.size (), 0);
    QCOMPARE (parse (wsjtx (2, qso () + "<eor>")).bad, 0);
    // lunghezze bugiarde: niente lettura fuori dal pacchetto
    QCOMPARE (parse (wsjtx (12, u32 (0x7fffffff) + adif)).qsos.size (), 0);
    QCOMPARE (parse (u32 (0xadbccbda) + u32 (2) + u32 (12) + u32 (0xfffffff0)).qsos.size (), 0);
    QCOMPARE (parse (u32 (0xadbccbda)).qsos.size (), 0);
  }

  void modesAndBands ()
  {
    auto q = parse (qso ("DK5EW", "1015", "20M", "MFSK") + field ("submode", "ft4") + "<eor>").qsos;
    QCOMPARE (q.size (), 1);                                    // HHMM e banda maiuscola
    QCOMPARE (q.at (0).mode, QStringLiteral ("FT4"));
    QCOMPARE (q.at (0).band, QStringLiteral ("20m"));
    auto const noBand = field ("call", "DK5EW") + field ("mode", "FT8") + field ("qso_date", "20261225") + field ("time_on", "101500") + field ("freq", "14.0755");
    q = parse (noBand, [] (double mhz) {return mhz > 14 && mhz < 14.4 ? QStringLiteral ("20m") : QString {};}).qsos;
    QCOMPARE (q.size (), 1);
    QVERIFY (q.at (0).record.contains ("<band:3>20m"));         // la banda finisce anche nel log
    QCOMPARE (parse (noBand).bad, 1);
  }

  void rejectsBrokenRecords ()
  {
    QCOMPARE (parse ("ciao").qsos.size (), 0);
    QCOMPARE (parse (QByteArray {}).qsos.size (), 0);
    QCOMPARE (parse (qso ("DK5EW", "") + "<eor>").bad, 1);      // senza ora
    QCOMPARE (parse (qso ("DK 5EW") + "<eor>").bad, 1);
    QCOMPARE (parse (qso ("HELLO") + "<eor>").bad, 1);
    auto const cut = parse (qso ().left (qso ().size () - 4));   // pacchetto tagliato a meta' della frequenza
    QCOMPARE (cut.qsos.size (), 0);
    QCOMPARE (cut.bad, 1);
    QCOMPARE (parse ("<call:-5>DK5EW<eor>").qsos.size (), 0);
  }

  void cleansTheRecord ()
  {
    // accenti, a capo e «<» in un commento non devono rompere il log ADIF
    auto const name = QString::fromUtf8 ("Jos\xc3\xa9").toUtf8 ();
    auto q = parse (qso () + field ("name", name) + field ("comment", "a\r\n<eor> b") + "<eor>").qsos;
    QCOMPARE (q.size (), 1);
    QVERIFY (q.at (0).record.contains ("<name:4>Jose"));
    QVERIFY (!q.at (0).record.toLower ().contains ("<eor>"));
    QVERIFY (!q.at (0).record.contains ('\n'));
    // programma che conta i caratteri: «José» lungo 4 e non 5
    q = parse (qso () + "<name:4>" + name + " <comment:2>ok <eor>").qsos;
    QCOMPARE (q.size (), 1);
    QVERIFY (q.at (0).record.contains ("<name:4>Jose"));
    QVERIFY (q.at (0).record.contains ("<comment:2>ok"));
  }

  void manyRecordsInOneDatagram ()
  {
    QByteArray d;
    for (int i = 0; i < 350; ++i) d += qso (QByteArray {"K1A"} + QByteArray::number (i)) + "<eor>";
    QCOMPARE (parse (d).qsos.size (), 350);      // nessuno perso in silenzio
  }

  void duplicates ()
  {
    QTemporaryDir dir;
    auto const path = dir.filePath ("log.adi");
    auto one = [] (QByteArray const& r) {return parse (r).qsos.at (0);};
    auto year = [] (QByteArray r, QByteArray const& y) {return r.replace ("2026", y);};
    QFile f {path};
    Seen seen;
    qint64 size = -1;
    QVERIFY (readLog (path, 0, seen, size));      // log che non c'e' ancora
    QCOMPARE (size, qint64 (0));
    // log lungo, letto a pezzi piccoli: i record a cavallo di due pezzi non si perdono
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write ("ADIF Export\n<adif_ver:5>3.1.8\n<eoh>\n");
    for (int y = 2010; y <= 2026; ++y) f.write (year (qso (), QByteArray::number (y)) + " <eor>\r\n");
    f.close ();
    QVERIFY (readLog (path, 0, seen, size, 100));
    QCOMPARE (size, f.size ());
    QCOMPARE (int (seen.size ()), 17);
    for (int y = 2010; y <= 2026; ++y) QVERIFY (seen.has (one (year (qso (), QByteArray::number (y)))));
    // revisione: un QSO vecchio che manca non deve far riscrivere quelli di mezzo
    auto const old = one (year (qso ("K1ABC"), "2005"));
    QVERIFY (!seen.has (old));
    seen.add (old);
    QVERIFY (seen.has (old));
    QVERIFY (seen.has (one (year (qso (), "2015"))));
    QVERIFY (seen.has (one (qso ("DK5EW", "1015"))));           // rimandato con l'ora senza secondi
    QVERIFY (seen.has (one (qso ("DK5EW/P", "102459"))));
    QVERIFY (seen.has (one (qso ("DK5EW", "100501"))));
    QVERIFY (!seen.has (one (qso ("DK5EW", "102500"))));        // dieci minuti dopo e' un altro QSO
    QVERIFY (!seen.has (one (qso ("DK5EW", "100500"))));
    QVERIFY (!seen.has (one (qso ("DK5EW", "101500", "40m"))));
    QVERIFY (!seen.has (one (qso ("DK5EW", "101500", "20m", "Q65"))));
    // solo il pezzo aggiunto
    QVERIFY (f.open (QIODevice::Append));
    f.write (qso ("IK0NHT") + " <eor>\r\n");
    f.close ();
    QVERIFY (readLog (path, size, seen, size));
    QCOMPARE (size, f.size ());
    QVERIFY (seen.has (one (qso ("IK0NHT"))));
    QCOMPARE (int (seen.size ()), 19);
    QVERIFY (!readLog (dir.path (), 0, seen, size));            // una cartella non si legge
  }

  void manyInMemory ()
  {
    Seen seen;
    Qso q;
    q.band = "20m";
    q.mode = "FT8";
    auto const start = QDateTime (QDate {2010, 1, 1}, QTime {0, 0}, Qt::UTC);
    for (int i = 0; i < 20000; ++i) {q.call = QStringLiteral ("K%1ABC").arg (i); q.on = start.addSecs (i * 3600); seen.add (q);}
    int found = 0;
    for (int i = 0; i < 20000; ++i) {q.call = QStringLiteral ("K%1ABC").arg (i); q.on = start.addSecs (i * 3600 + 599); found += seen.has (q);}
    QCOMPARE (found, 20000);
    q.on = q.on.addSecs (1);
    QVERIFY (!seen.has (q));
  }
};

QTEST_GUILESS_MAIN (TestNbmUdpLogIn)
#include "test_nbm_udp_log_in.moc"
