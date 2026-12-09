// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 10, proposte FSK441 1-4): messaggi IARU, rapporto dai ping e auto-sequenza FSK441 come
// MSHV, provati con righe finte (nessun decoder, nessuna radio, nessuna trasmissione).
#include "widgets/NbmFsk441Seq.hpp"

#include <QtTest>

using namespace nbm::fsk441;

namespace
{
  QString const kMy = QStringLiteral ("IC8TEM");
  QString const kHis = QStringLiteral ("OH5K");
}

class TestNbmFsk441Seq : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void messagesIaru ()
  {
    auto const m = messages (kMy, kHis, QStringLiteral ("27"));
    QCOMPARE (m.tx[1], QStringLiteral ("OH5K IC8TEM"));
    QCOMPARE (m.tx[2], QStringLiteral ("OH5K IC8TEM 27"));
    QCOMPARE (m.tx[3], QStringLiteral ("OH5K IC8TEM R27"));
    QCOMPARE (m.tx[4], QStringLiteral ("RRR"));
    QCOMPARE (m.tx[5], QStringLiteral ("73"));
    QCOMPARE (m.tx[6], QStringLiteral ("CQ IC8TEM"));
  }

  void messagesWithoutDx ()
  {
    auto const m = messages (kMy, {}, QStringLiteral ("26"));
    QVERIFY (m.tx[1].isEmpty () && m.tx[2].isEmpty () && m.tx[3].isEmpty ());
    QCOMPARE (m.tx[6], QStringLiteral ("CQ IC8TEM"));
  }

  void messagesBadReportFallsBackTo26 ()
  {
    QCOMPARE (messages (kMy, kHis, QStringLiteral ("-12")).tx[2], QStringLiteral ("OH5K IC8TEM 26"));
    QCOMPARE (messages (kMy, kHis, QStringLiteral ("19")).tx[3], QStringLiteral ("OH5K IC8TEM R26"));
  }

  void messagesCompoundCall ()
  {
    auto const m = messages (QStringLiteral ("IC8TEM/P"), QStringLiteral ("dl/oh5k"), QStringLiteral ("38"));
    QCOMPARE (m.tx[2], QStringLiteral ("DL/OH5K IC8TEM/P 38"));
  }

  void cleanKeepsOnlyFsk441Characters ()
  {
    QCOMPARE (clean (QStringLiteral ("cq  ic8tem <jn70> +5")), QStringLiteral ("CQ IC8TEM JN70 5"));
    QCOMPARE (clean (QStringLiteral ("A.B,C?D/E#F$")), QStringLiteral ("A.B,C?D/E#F$"));
  }

  void reportFromPings ()
  {
    QCOMPARE (report (0, 30), QStringLiteral ("26"));      // nessun ping misurato
    QCOMPARE (report (120, 3), QStringLiteral ("26"));
    QCOMPARE (report (800, 12), QStringLiteral ("27"));
    QCOMPARE (report (4000, 20), QStringLiteral ("28"));
    QCOMPARE (report (6000, 30), QStringLiteral ("39"));
    QCOMPARE (report (60000, 8), QStringLiteral ("47"));
    QCOMPARE (report (200000, 25), QStringLiteral ("59"));
    QCOMPARE (durationDigit (5000), 2);
    QCOMPARE (durationDigit (5001), 3);
    QCOMPARE (strengthDigit (7), 6);
    QCOMPARE (strengthDigit (8), 7);
  }

  void parseRepeatedAndCut ()
  {
    auto const r = parse (QStringLiteral ("IC8TEM OH5K 27 IC8TEM OH5K 27 IC8T"), kMy, kHis);
    QVERIFY (r.hasMy);
    QVERIFY (r.hasHis);
    QCOMPARE (r.other, QStringLiteral ("OH5K"));
    QCOMPARE (r.report, QStringLiteral ("27"));
    QVERIFY (!r.rReport);
    auto const r2 = parse (QStringLiteral ("R26 R26 RRRR 73"), kMy, kHis);
    QCOMPARE (r2.report, QStringLiteral ("26"));
    QVERIFY (r2.rReport);
    QVERIFY (r2.rrr);
    QVERIFY (r2.s73);
    QVERIFY (!r2.hasMy && !r2.hasHis);
  }

  void parseIgnoresGridAsCall ()
  {
    auto const r = parse (QStringLiteral ("IC8TEM JN70"), kMy, {});
    QVERIFY (r.other.isEmpty ());
  }

  // QSO completo da CQ: io chiamo CQ, OH5K risponde
  void cqQsoComplete ()
  {
    auto s = next (6, QStringLiteral ("IC8TEM OH5K IC8TEM OH5K"), kMy, {});
    QCOMPARE (s.ntx, 2);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    QVERIFY (!s.log);

    s = next (2, QStringLiteral ("IC8TEM OH5K R27 R27"), kMy, kHis);
    QCOMPARE (s.ntx, 4);
    QCOMPARE (s.reportRcvd, QStringLiteral ("27"));
    QVERIFY (!s.log);

    s = next (4, QStringLiteral ("73 73 73"), kMy, kHis);
    QCOMPARE (s.ntx, 0);
    QVERIFY (s.log);
    QVERIFY (s.stopTx);
  }

  // QSO completo da chiamante: io chiamo OH5K che ha fatto CQ
  void callerQsoComplete ()
  {
    auto s = next (1, QStringLiteral ("IC8TEM OH5K 26 IC8TEM OH5K 26"), kMy, kHis);
    QCOMPARE (s.ntx, 3);
    QCOMPARE (s.reportRcvd, QStringLiteral ("26"));

    s = next (3, QStringLiteral ("RRR RRR RR"), kMy, kHis);
    QCOMPARE (s.ntx, 5);
    QVERIFY (s.log);          // IC8TEM: «quando ricevo RRR e mando 73»
    QVERIFY (!s.stopTx);      // il 73 deve ancora partire

    s = next (5, QStringLiteral ("RRR"), kMy, kHis);
    QCOMPARE (s.ntx, 0);
    QVERIFY (!s.log);         // gia' registrato: niente secondo log
  }

  void cqAnswerWithReport ()
  {
    auto s = next (6, QStringLiteral ("IC8TEM OH5K 37"), kMy, {});
    QCOMPARE (s.ntx, 3);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    s = next (0, QStringLiteral ("IC8TEM OH5K R28"), kMy, {});
    QCOMPARE (s.ntx, 4);
  }

  void callerVariants ()
  {
    QCOMPARE (next (1, QStringLiteral ("IC8TEM OH5K"), kMy, kHis).ntx, 2);
    QCOMPARE (next (1, QStringLiteral ("IC8TEM OH5K R27"), kMy, kHis).ntx, 4);
    QCOMPARE (next (1, QStringLiteral ("CQ OH5K"), kMy, kHis).ntx, 0);       // sta ancora chiamando CQ
    QCOMPARE (next (1, QStringLiteral ("27 27"), kMy, kHis).ntx, 0);         // rapporto senza nominativi
  }

  void reportStepVariants ()
  {
    QCOMPARE (next (2, QStringLiteral ("R26"), kMy, kHis).ntx, 4);           // pezzo di ping con la R basta
    QCOMPARE (next (2, QStringLiteral ("IC8TEM OH5K 27"), kMy, kHis).ntx, 3);
    QCOMPARE (next (2, QStringLiteral ("27"), kMy, kHis).ntx, 0);            // rapporto nudo: troppo poco
    auto const s = next (2, QStringLiteral ("RRRR"), kMy, kHis);
    QCOMPARE (s.ntx, 5);
    QVERIFY (s.log);
  }

  void rReportStepVariants ()
  {
    QCOMPARE (next (3, QStringLiteral ("73"), kMy, kHis).ntx, 0);            // 73 nudo dopo R: non basta
    auto const s = next (3, QStringLiteral ("OH5K 73"), kMy, kHis);
    QCOMPARE (s.ntx, 5);
    QVERIFY (s.log);
    QCOMPARE (next (3, QStringLiteral ("IC8TEM OH5K R26"), kMy, kHis).ntx, 4);
    QCOMPARE (next (3, QStringLiteral ("IC8TEM OH5K 26"), kMy, kHis).ntx, 0);   // ripete il rapporto: continuo con R
  }

  void rrrStepVariants ()
  {
    auto const s = next (4, QStringLiteral ("RRR"), kMy, kHis);
    QCOMPARE (s.ntx, 5);
    QVERIFY (s.log);
    QCOMPARE (next (4, QStringLiteral ("R27"), kMy, kHis).ntx, 0);
  }

  void otherStationDuringQsoIgnored ()
  {
    auto const s = next (2, QStringLiteral ("IC8TEM DL5WP R26"), kMy, kHis);
    QCOMPARE (s.ntx, 0);
    QVERIFY (!s.log);
    QVERIFY (s.why.contains (QStringLiteral ("DL5WP")));
    QVERIFY (s.reportRcvd.isEmpty ());
  }

  void cqIgnoresLinesNotForMe ()
  {
    QCOMPARE (next (6, QStringLiteral ("DL5WP OH5K 26"), kMy, {}).ntx, 0);
    QCOMPARE (next (6, QStringLiteral ("CQ OH5K"), kMy, {}).ntx, 0);
    QCOMPARE (next (6, QStringLiteral ("RRR 73"), kMy, {}).ntx, 0);
  }

  void compoundCallsMatchOnBase ()
  {
    auto const s = next (6, QStringLiteral ("IC8TEM/P OH5K/P"), QStringLiteral ("IC8TEM/P"), {});
    QCOMPARE (s.ntx, 2);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K/P"));
    QCOMPARE (next (1, QStringLiteral ("IC8TEM OH5K 26"), QStringLiteral ("IC8TEM/P"), QStringLiteral ("OH5K/P")).ntx, 3);
  }

  void pickOnDoubleClick ()
  {
    auto s = pick (QStringLiteral ("CQ OH5K"), kMy);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    QCOMPARE (s.ntx, 1);
    s = pick (QStringLiteral ("CQ 370 OH5K"), kMy);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    s = pick (QStringLiteral ("DL5WP OH5K 27"), kMy);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    QCOMPARE (s.ntx, 1);
    s = pick (QStringLiteral ("IC8TEM OH5K 26"), kMy);   // per me con rapporto: come la risposta al CQ
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    QCOMPARE (s.ntx, 3);
    s = pick (QStringLiteral ("RRR 73"), kMy);
    QCOMPARE (s.ntx, 0);
    QVERIFY (s.hisCall.isEmpty ());
  }

  // Righe vere dal QSO simulato (seme 2026): il rumore incolla pezzi al nominativo
  void pickOnNoisyRepeatedText ()
  {
    auto s = pick (QStringLiteral ("! Q1OH5K CQ OH5K CQ OH5K CQ OH5K CQ"), kMy);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    QCOMPARE (s.ntx, 1);
    s = pick (QStringLiteral ("Y.Z$?3 $5K CQ OH5K CQ OH5K CQ OH5K CQ OH"), kMy);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    s = pick (QStringLiteral ("XJ8 DL5WP OH5K 27 DL5WP OH5K 27 DL5WP OH"), kMy);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    s = pick (QStringLiteral ("CQ DX OH5K"), kMy);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
  }
};

QTEST_GUILESS_MAIN (TestNbmFsk441Seq)

#include "test_nbm_fsk441_seq.moc"
