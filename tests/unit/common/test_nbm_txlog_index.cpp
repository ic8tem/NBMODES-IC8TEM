// IC8TEM-Claude (11/12, voce 180 = T1 #21): l'indice di wsjtx.log (NbmTxLogIndex.hpp) da' lo stesso risultato della
// regex di prima (data,hh:mm:ss,NOMINATIVO,) su righe vere e su casi limite; il testo nuovo rifa' l'indice.
#include <QtTest>
#include <QRegularExpression>
#include <QTemporaryDir>
#include "widgets/NbmTxLogIndex.hpp"
#include "widgets/NbmMaLogRead.hpp"   // voce 595

class TestNbmTxLogIndex : public QObject
{
  Q_OBJECT
  static bool viaRegex (QString const& log, QString const& date, QString const& call)
  {
    return log.contains (QRegularExpression {date + ",[0-9][0-9]:[0-9][0-9]:[0-9][0-9]," + (call + ",")});
  }
private slots:
  void sameAsRegex ()
  {
    QString const log =
      "2026-12-10,18:01:15,2026-12-10,18:02:30,DL5EAG,JO31,7.074000,FT8,-12,-15,100,,,\n"
      "2026-12-10,23:59:00,2026-12-11,00:00:45,EA8/DL1ABC,IL18,14.074000,FT8,-05,-08,,,,\n"
      "2026-12-11,07:00:00,2026-12-11,07:01:00,K1ABC,FN42,14.074000,FT4\n"     // nominativo come ultimo campo? no
      "2026-07-11,12:34:56,W1AW,FN31\n"                                          // formato delle prove esistenti
      "x2026-12-09,10:00:00,IU8RYQ,JN70\n"                                       // data in coda al campo (regex non ancorata)
      "2026-12-09,1:00:00,IK0NHT,JN61\n"                                         // ora non a 8 caratteri
      "2026-12-09,10:00:00,,JN61\n"                                              // nominativo vuoto
      "2026-12-09,10:00:00,LASTFIELD";                                           // ultimo campo senza virgola dopo
    QStringList const dates {"2026-12-10", "2026-12-11", "2026-07-11", "2026-12-09", "2026-12-08"};
    QStringList const calls {"DL5EAG", "EA8/DL1ABC", "K1ABC", "W1AW", "IU8RYQ", "IK0NHT", "", "LASTFIELD", "FN31",
                             "2026-12-10", "DL5EA", "JO31", "IC8TEM"};
    int checked = 0, worked = 0;
    for (auto const& d : dates)
      for (auto const& c : calls)
        {
          bool const want = viaRegex (log, d, c);
          QCOMPARE (nbm::txLogWorkedOn (log, d, c), want);
          ++checked;
          if (want) ++worked;
        }
    QCOMPARE (checked, 65);
    QVERIFY (worked >= 6);
  }
  void rebuildsWhenTextChanges ()
  {
    QString log = "2026-12-10,18:01:15,2026-12-10,18:02:30,DL5EAG,JO31,\n";
    QVERIFY (!nbm::txLogWorkedOn (log, "2026-12-10", "IC8FAX"));
    log += "2026-12-10,19:00:00,2026-12-10,19:01:00,IC8FAX,JN70,\n";   // QSO nuovo: stesso oggetto, testo cambiato
    QVERIFY (nbm::txLogWorkedOn (log, "2026-12-10", "IC8FAX"));
    log.clear ();                                                       // Cancella il log TX
    QVERIFY (!nbm::txLogWorkedOn (log, "2026-12-10", "IC8FAX"));
    QVERIFY (!nbm::txLogWorkedOn (log, "2026-12-10", "DL5EAG"));
  }
  // IC8TEM-Claude (22/12, voce 595): i QSO del log diviso della Multi Answer non vanno in wsjtx.log, ma contano lo stesso
  // come «lavorate oggi/ieri», anche dopo che wsjtx.log e' stato riletto e dopo un riavvio
  void splitMaQsosCountToday ()
  {
    QDateTime const since {QDate {2026, 12, 21}, QTime {0, 0}, Qt::UTC};
    QString const adif = QStringLiteral (
      "ADIF Export\n<eoh>\n"
      "<call:6>DL3DCW <gridsquare:4>JO40 <mode:3>FT8 <qso_date:8>20261222 <time_on:6>192700 <qso_date_off:8>20261222 <time_off:6>192815 <band:2>2m <eor>\n"
      "<call:5>I0ABC <mode:3>FT8 <qso_date:8>20261221 <time_on:6>235930 <qso_date_off:8>20261222 <time_off:6>000030 <eor>\n"
      "<call:5>I1MAA <mode:3>FT8 <qso_date:8>20261221 <time_on:4>1010 <eor>\n"          // senza ora di fine
      "<call:5>I9OLD <mode:3>FT8 <qso_date:8>20261220 <time_on:6>101000 <eor>\n"        // prima di ieri
      "<call:5>I8BAD <qso_date:3>xyz <eor>\n");
    auto const lines = nbm::malog::txLogLines (adif, since);
    QCOMPARE (lines.count ('\n'), 3);
    QVERIFY (lines.startsWith ("2026-12-22,19:27:00,2026-12-22,19:28:15,DL3DCW,JO40,"));
    QString const file {"2026-12-22,18:01:15,2026-12-22,18:02:30,DL5EAG,JO31,\n"};
    QString log = file;
    QString attached;
    nbm::malog::attachLines (log, attached, lines, true);
    QVERIFY (nbm::txLogWorkedOn (log, "2026-12-22", "DL5EAG"));
    QVERIFY (nbm::txLogWorkedOn (log, "2026-12-22", "DL3DCW"));
    QVERIFY (nbm::txLogWorkedOn (log, "2026-12-22", "I0ABC"));     // la data di fine, come per gli altri QSO
    QVERIFY (nbm::txLogWorkedOn (log, "2026-12-21", "I1MAA"));
    QVERIFY (!nbm::txLogWorkedOn (log, "2026-12-20", "I9OLD"));
    auto const before = log;
    nbm::malog::attachLines (log, attached, lines, false);          // niente di nuovo: stesso testo, indice non rifatto
    QVERIFY (log.isSharedWith (before));
    auto const more = lines + nbm::malog::txLogLines ("<call:5>I2NEW <qso_date:8>20261222 <time_on:6>200000 <eor>", since);
    nbm::malog::attachLines (log, attached, more, false);           // QSO nuovo senza rileggere: niente righe doppie
    QCOMPARE (log, file + more);
    log = file;                                                     // read_txLog rilegge wsjtx.log dopo ogni QSO
    nbm::malog::attachLines (log, attached, more, true);
    QCOMPARE (log, file + more);
    log = "2026-12-22,18:01:15,2026-12-22,18:02:30,DL5EAG,JO31,";   // ultima riga senza a capo
    nbm::malog::attachLines (log, attached, more, true);
    QVERIFY (nbm::txLogWorkedOn (log, "2026-12-22", "DL3DCW"));
    log.clear ();
    attached.clear ();
    nbm::malog::attachLines (log, attached, more, false);           // nessun wsjtx.log
    QCOMPARE (log, more);
  }
  void splitMaFilesOnDisk ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const primary = QDir {dir.path ()}.absoluteFilePath ("wsjtx_log.adi");
    auto const now = QDateTime::currentDateTimeUtc ();
    QVERIFY (nbm::malog::filesSince (primary, now).isEmpty ());      // cartella che non c'e'
    QVERIFY (nbm::malog::earlierTxLogLines (primary, now).isEmpty ());
    QDir const ma {nbm::malog::folder (primary)};
    QVERIFY (QDir {}.mkpath (ma.path ()));
    auto const write = [&ma] (QString const& name, QString const& call, QDateTime const& when, bool old) {
      QFile f {ma.absoluteFilePath (name)};
      if (!f.open (QIODevice::WriteOnly)) return false;
      f.write (QStringLiteral ("ADIF Export\r\n<eoh>\r\n<call:%1>%2 <qso_date:8>%3 <time_on:6>%4 <eor>\r\n").arg (call.size ()).arg (call)
               .arg (when.toString ("yyyyMMdd"), when.toString ("HHmmss")).toUtf8 ());
      f.flush ();
      return !old || f.setFileTime (when, QFileDevice::FileModificationTime);
    };
    QVERIFY (write (nbm::malog::fileName (now), "DL3DCW", now, false));
    QVERIFY (write (nbm::malog::fileName (now.addDays (-9)), "I9OLD", now.addDays (-9), true));
    QVERIFY (write ("altro.adi", "I8XXX", now, false));              // non e' un file della Multi Answer
    QCOMPARE (nbm::malog::filesSince (primary, now.addSecs (-3600)), QStringList {ma.absoluteFilePath (nbm::malog::fileName (now))});
    auto const lines = nbm::malog::earlierTxLogLines (primary, now.addSecs (-3600));
    QVERIFY (nbm::txLogWorkedOn (lines, now.toString ("yyyy-MM-dd"), "DL3DCW"));
    QCOMPARE (lines.count ('\n'), 1);
    // il W&P «distanza massima», «dB» e «DXCC+Dist» salta chi e' nel log da sempre, non solo da ieri: all'avvio tutti i file
    auto const all = nbm::malog::earlierTxLogLines (primary, QDateTime {QDate {1970, 1, 1}, QTime {0, 0}, Qt::UTC});
    QVERIFY (all.contains ("I9OLD"));
    QVERIFY (all.contains ("DL3DCW"));
    QVERIFY (!all.contains ("I8XXX"));
  }
};

QTEST_GUILESS_MAIN (TestNbmTxLogIndex)
#include "test_nbm_txlog_index.moc"
