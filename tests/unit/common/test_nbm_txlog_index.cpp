// IC8TEM-Claude (11/12, voce 180 = T1 #21): l'indice di wsjtx.log (NbmTxLogIndex.hpp) da' lo stesso risultato della
// regex di prima (data,hh:mm:ss,NOMINATIVO,) su righe vere e su casi limite; il testo nuovo rifa' l'indice.
#include <QtTest>
#include <QRegularExpression>
#include "widgets/NbmTxLogIndex.hpp"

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
};

QTEST_GUILESS_MAIN (TestNbmTxLogIndex)
#include "test_nbm_txlog_index.moc"
