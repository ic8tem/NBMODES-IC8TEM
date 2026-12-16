// IC8TEM-Claude (16/12, voce 62 / T3, IC8TEM: «T3: la segnalazione DX multimodo… questo ci vorrebbe»): prove della
// scheda «Segnalazioni DX» dell'ascolto a banda larga (widgets/NbmDxAlertLogic.hpp), senza GUI.
#include <QtTest>
#include "widgets/NbmDxAlertLogic.hpp"

using namespace nbm::dx;

class TestNbmDxAlert : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void workedFlagsOrder ()
  {
    QCOMPARE (workedFlags (true, false, false, false), int (NewDxcc));
    QCOMPARE (workedFlags (true, true, false, false), int (NewBand));
    QCOMPARE (workedFlags (true, true, true, false), int (NewMode));
    QCOMPARE (workedFlags (true, true, true, true), 0);
    QCOMPARE (workedFlags (false, false, false, false), 0);   // entita' sconosciuta: niente
    // revisione: FT2/MSK144 (modi non lavorati dalla finestra principale) non sono mai «modo nuovo»
    QCOMPARE (workedFlags (true, true, true, false, false), 0);
    QCOMPARE (workedFlags (true, true, false, false, false), int (NewBand));
  }

  void rankOrder ()
  {
    QVERIFY (rank (NewDxcc) > rank (NewBand));
    QVERIFY (rank (NewBand) > rank (NewMode));
    QVERIFY (rank (NewMode) > rank (Dxpedition));
    QVERIFY (rank (Dxpedition) > rank (Wanted));
    QVERIFY (rank (Wanted) > rank (0));
    QCOMPARE (rank (Wanted | NewDxcc), rank (NewDxcc));
  }

  void sureLines ()
  {
    QVERIFY (sureLine ("CQ 3Y0J JD15"));
    QVERIFY (sureLine ("IC8TEM 3Y0J RR73"));
    QVERIFY (!sureLine ("CQ 3Y0J JD15 ?"));
    QVERIFY (!sureLine ("CQ 3Y0J JD15 a2"));
    QVERIFY (!sureLine ("CQ 3Y0J JD15 a1 "));
  }

  void nothingToSignal ()
  {
    Board b;
    QVERIFY (!b.add ("K1ABC", "United States", "FN42", "20m", "FT8", 14074000, 1200, -10, "120000", 1000, 0, true));
    QVERIFY (!b.add ("", "X", "", "20m", "FT8", 14074000, 1200, -10, "120000", 1000, NewDxcc, true));
    QVERIFY (!b.add ("3Y0J", "Bouvet", "", "", "FT8", 14074000, 1200, -10, "120000", 1000, NewDxcc, true));
    QCOMPARE (b.size (), 0);
  }

  // un rigo per DX: lo stesso DX su due bande e due modi resta uno, con tutti gli ascolti, il piu' recente primo
  void oneRowPerDx ()
  {
    Board b;
    QVERIFY (b.add ("3Y0J", "Bouvet", "JD15", "20m", "FT8", 14090000, 1500, -12, "120000", 1000, NewDxcc, true));
    QVERIFY (b.add ("3Y0J", "Bouvet", "", "17m", "FT4", 18095000, 900, -8, "120030", 31000, NewDxcc, false));
    QVERIFY (b.add ("3Y0J", "Bouvet", "", "20m", "FT8", 14090000, 1510, -15, "120100", 61000, NewDxcc, true));
    QCOMPARE (b.size (), 1);
    auto const * e = b.find ("3Y0J");
    QVERIFY (e);
    QCOMPARE (e->spots.size (), 2);
    QCOMPARE (e->where (), QString {"20m FT8, 17m FT4"});
    QCOMPARE (e->grid, QString {"JD15"});         // il locatore non si perde con una riga senza
    QCOMPARE (e->bestDb (), -8);
    QCOMPARE (e->spots.front ().audio, 1510);
    QVERIFY (e->cq ());
    QCOMPARE (e->lastMs (), qint64 (61000));
  }

  // revisione: dentro lo stesso grado l'ordine e' quello del primo ascolto, cosi' le righe non saltano a ogni periodo
  void sortedByImportanceThenFirstHeard ()
  {
    Board b;
    b.add ("W1AW", "United States", "", "20m", "FT8", 14074000, 1000, -5, "120000", 5000, Wanted, true);
    b.add ("VP8XYZ", "Falkland Is.", "", "20m", "FT4", 14080000, 1000, -5, "120000", 1000, NewBand, true);
    b.add ("JA1ABC", "Japan", "", "20m", "FT8", 14074000, 1000, -5, "120000", 3000, NewMode, true);
    b.add ("ZL1ABC", "New Zealand", "", "17m", "FT8", 18100000, 1000, -5, "120000", 4000, NewBand, true);
    b.add ("TX5A", "Austral Is.", "", "15m", "FT8", 21091000, 1000, -5, "120000", 2000, Dxpedition | Wanted, true);
    auto const v = b.sorted ();
    QStringList calls;
    for (auto const * e : v) calls << e->call;
    QCOMPARE (calls, (QStringList {"VP8XYZ", "ZL1ABC", "JA1ABC", "TX5A", "W1AW"}));
    b.add ("VP8XYZ", "Falkland Is.", "", "20m", "FT4", 14080000, 1000, -5, "120100", 9000, NewBand, true);   // sentito ancora
    QCOMPARE (b.sorted ().front ()->call, QString {"VP8XYZ"});
  }

  void expireAfterQuarterHour ()
  {
    Board b {300, 15 * 60000};
    b.add ("3Y0J", "Bouvet", "", "20m", "FT8", 14090000, 1500, -12, "120000", 0, NewDxcc, true);
    b.add ("3Y0J", "Bouvet", "", "17m", "FT4", 18095000, 900, -8, "121000", 10 * 60000, NewDxcc, true);
    QCOMPARE (b.expire (15 * 60000), 0);
    QCOMPARE (b.expire (16 * 60000), 1);          // il 20m e' vecchio, il 17m resta
    QCOMPARE (b.find ("3Y0J")->where (), QString {"17m FT4"});
    QCOMPARE (b.expire (26 * 60000), 1);
    QCOMPARE (b.size (), 0);
  }

  // tetto (revisione): escono prima i «modo nuovo», poi banda nuova; Ricercati, spedizioni e DXCC nuovi restano anche
  // con un 20 m pieno di stazioni FT4 di paesi lavorati solo in FT8
  void capKeepsTheImportantOnes ()
  {
    Board b {4, 15 * 60000};
    b.add ("A1", "X", "", "20m", "FT8", 1, 1, 0, "", 100, NewDxcc, false);
    b.add ("A2", "X", "", "20m", "FT8", 1, 1, 0, "", 200, Wanted, false);
    b.add ("A3", "X", "", "20m", "FT8", 1, 1, 0, "", 300, Dxpedition, false);
    b.add ("A4", "X", "", "20m", "FT8", 1, 1, 0, "", 400, NewBand, false);
    for (int i = 0; i < 50; ++i)
      b.add (QString ("M%1").arg (i), "X", "", "20m", "FT4", 1, 1, 0, "", 1000 + i, NewMode, false);
    QCOMPARE (b.size (), 4);
    QVERIFY (b.find ("A1"));
    QVERIFY (b.find ("A2"));
    QVERIFY (b.find ("A3"));
    QVERIFY (b.find ("A4"));
    b.add ("A5", "X", "", "20m", "FT8", 1, 1, 0, "", 5000, Wanted, false);
    QVERIFY (!b.find ("A4"));                      // esce la banda nuova, non un Ricercato
    QVERIFY (b.find ("A2"));
    QVERIFY (b.find ("A5"));
  }

  // revisione: il doppio clic va sull'ascolto piu' importante, non sull'ultimo
  void bestSpotForDoubleClick ()
  {
    Board b;
    b.add ("W1AW", "United States", "", "17m", "FT4", 18100000, 900, -9, "120000", 1000, NewBand | Wanted, true);
    b.add ("W1AW", "United States", "", "20m", "FT8", 14074000, 1200, -5, "120100", 2000, Wanted, true);
    auto const * s = b.find ("W1AW")->bestSpot ();
    QVERIFY (s);
    QCOMPARE (s->band, QString {"17m"});
    QCOMPARE (s->mode, QString {"FT4"});
    QCOMPARE (s->audio, 900);
  }

  // dopo il QSO a log: il DXCC non e' piu' nuovo su quella banda -> l'ascolto esce, gli altri restano
  void reclassifyAfterLog ()
  {
    Board b;
    b.add ("3Y0J", "Bouvet", "", "20m", "FT8", 14090000, 1500, -12, "120000", 1000, NewDxcc, true);
    b.add ("3Y0J", "Bouvet", "", "17m", "FT4", 18095000, 900, -8, "120030", 2000, NewDxcc, true);
    b.add ("W1AW", "United States", "", "20m", "FT8", 14074000, 1000, -5, "120000", 3000, Wanted, true);
    int const changed = b.reclassify ([] (Entry const& e, Spot const& s) {
        if (e.call != "3Y0J") return s.flags;
        return s.band == "20m" ? 0 : int (NewBand);
      });
    QCOMPARE (changed, 2);
    QCOMPARE (b.find ("3Y0J")->where (), QString {"17m FT4"});
    QCOMPARE (b.find ("3Y0J")->flags (), int (NewBand));
    QVERIFY (b.find ("W1AW"));
  }
};

QTEST_GUILESS_MAIN (TestNbmDxAlert)
#include "test_nbm_dx_alert.moc"
