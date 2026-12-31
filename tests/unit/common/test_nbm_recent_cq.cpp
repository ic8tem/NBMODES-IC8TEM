// NBMODES-IC8TEM (31/12, voce 915): elenco di chi ha chiamato CQ da poco (widgets/NbmRecentCq.hpp)
#include <QtTest>
#include "widgets/NbmRecentCq.hpp"
#include "widgets/NbmLateBatch.hpp"

class TestNbmRecentCq : public QObject
{
  Q_OBJECT
  static constexpr qint64 k20 = 14074000;
  static QString line (QString const& utc, int hz, QString const& msg, QString const& tail = {}, char const * dt = " 0.1")
  {
    return utc + " -12 " + dt + QString::number (hz).rightJustified (5) + " ~  " + (tail.isEmpty () ? msg : msg.leftJustified (37) + tail);
  }

private slots:
  void keepsTheLastCqWhereTheStationIsNow ()
  {
    nbm::RecentCq r;
    r.note (line ("101500", 1200, "CQ IK0NHT JN61"), k20);
    r.note (line ("101500", 900, "CQ DX F5SJF JN08"), k20);
    r.note (line ("101500", 700, "K1ABC DL1ABC JO31"), k20);           // risponde soltanto: non c'e'
    QCOMPARE (r.list ("101530"), QByteArray ("900 0.1 CQ DX F5SJF JN08\n1200 0.1 CQ IK0NHT JN61\n"));
    r.note (line ("101530", 1204, "DL1ABC IK0NHT -10", {}, "-0.3"), k20);   // in QSO: resta il CQ, cambia il posto
    QCOMPARE (r.list ("101530"), QByteArray ("900 0.1 CQ DX F5SJF JN08\n"));   // gia' letto in questo periodo
    QCOMPARE (r.list ("101600"), QByteArray ("900 0.1 CQ DX F5SJF JN08\n1204 -0.3 CQ IK0NHT JN61\n"));
    r.note (line ("101600", 900, "CQ F5SJF JN08"), k20);               // l'ultimo CQ vale
    QCOMPARE (r.list ("101630").split ('\n').first (), QByteArray ("900 0.1 CQ F5SJF JN08"));
  }

  void onlySureLines ()
  {
    nbm::RecentCq r;
    for (auto const& tail : {"a7", "a1", "a7 (L)", "?", "? a7 (L)", "? (L)", "d", "a2 d"})
      r.note (line ("101500", 1200, "CQ IK0NHT JN61", tail), k20);
    r.note (line ("101500", 1200, QString {"CQ IK0NHT JN61"}.leftJustified (36) + "?"), k20);
    for (auto const& m : {"CQ JMSZJ", "CQ <...> JN61", "CQ IK0NHT JX61", "CQ 250 W1AW", "IK0NHT RR73; K1ABC <A33AA> -18", "TNX 73 GL", "CQ"})
      r.note (line ("101500", 1200, m), k20);
    QCOMPARE (r.size (), 0);
    r.note (line ("101500", 1200, "CQ IK0NHT JN61"), k20);
    r.note (line ("101500", 1300, "CQ PJ4/K1ABC"), k20);
    QCOMPARE (r.size (), 2);
  }

  // la riga trovata con questo aiuto non allunga la vita della stazione nell'elenco
  void ownHelpNeverFeedsItself ()
  {
    nbm::RecentCq r;
    r.note (line ("101500", 1200, "CQ IK0NHT JN61"), k20);
    r.note (line ("101900", 1200, "CQ IK0NHT JN61", "a7"), k20, true);
    QVERIFY (!r.list ("102000").isEmpty ());                           // 300 s
    QVERIFY (r.list ("102030").isEmpty ());                            // 330 s
  }

  void periodsAndMidnight ()
  {
    nbm::RecentCq r;
    r.note (line ("235945", 1200, "CQ IK0NHT JN61"), k20);
    QVERIFY (r.list ("000000").isEmpty ());                            // l'altro periodo: ascolta
    QVERIFY (!r.list ("000015").isEmpty ());
    QVERIFY (r.list ("235945").isEmpty ());
    r.note (line ("000015", 1500, "CQ IK0NHT JN61"), k20);
    r.note (line ("235945", 1100, "CQ IK0NHT JN61"), k20, true);       // arrivata tardi, piu' vecchia
    QCOMPARE (r.list ("000045"), QByteArray ("1500 0.1 CQ IK0NHT JN61\n"));
  }

  void emptiedWhenTheRadioMoves ()
  {
    nbm::RecentCq r;
    r.note (line ("101500", 1200, "CQ IK0NHT JN61"), k20);
    r.note (line ("101500", 1300, "CQ F5SJF JN08"), 7074000, true);    // tardiva di un'altra banda: ignorata
    QCOMPARE (r.size (), 1);
    r.note (line ("101530", 1300, "CQ F5SJF JN08"), 7074000);
    QCOMPARE (r.list ("101600"), QByteArray ("1300 0.1 CQ F5SJF JN08\n"));
    r.note (line ("101530", 1400, "CQ K1ABC FN42"), 7076000);          // stessa banda, altra frequenza
    QCOMPARE (r.size (), 1);
  }

  void limits ()
  {
    nbm::RecentCq r;
    for (int i = 0; i < 1000; ++i)
      r.note (line ("101500", 200 + i, QStringLiteral ("CQ K%1%2%3 FN42").arg (i / 100).arg (QChar ('A' + i % 10)).arg (QChar ('A' + i / 10 % 10))), k20);
    QCOMPARE (r.size (), int (nbm::RecentCq::kMaxKept));
    QCOMPARE (r.list ("101530").count ('\n'), int (nbm::RecentCq::kMaxSent));
    r.note (line ("103000", 1200, "CQ IK0NHT JN61"), k20);             // quelle vecchie lasciano il posto
    QCOMPARE (r.size (), 1);
  }

  // la riga al limite del confronto e' come quelle della voce 910: grigia, mai nel QSO ne' a PSK Reporter
  void limitLineIsOnlyToLookAt ()
  {
    using nbm::late::atLimit;
    auto const m = QString {"CQ IK0NHT JN61"}.leftJustified (36);
    QVERIFY (atLimit (line ("101500", 1200, m + "? a7")));
    QVERIFY (atLimit (line ("101500", 1200, m + "? a7 (L)")));
    QVERIFY (!atLimit (line ("101500", 1200, m + "  a7 (L)")));
    QVERIFY (!atLimit (line ("101500", 1200, m + "? a8 (L)")));
  }
};

QTEST_APPLESS_MAIN (TestNbmRecentCq)
#include "test_nbm_recent_cq.moc"
