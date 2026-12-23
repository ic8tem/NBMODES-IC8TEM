// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 511, decisione di IC8TEM): radio fuori da tutte le bande per 10 s con la Multi Answer o la
// Caccia W&P+ accese (widgets/NbmOutOfBand.hpp). Bande vere (models/Bands.cpp) e un piccolo simulatore della finestra:
// controllo a ogni lettura e una volta al secondo, mai una lettura in trasmissione.
#include <QtTest>

#include "models/Bands.hpp"
#include "widgets/NbmMaLogic.hpp"
#include "widgets/NbmOutOfBand.hpp"

using namespace nbm::oob;

class TestNbmOutOfBand : public QObject
{
  Q_OBJECT

  using Act = Guard::Act;
  Bands bands;

  bool isOut (quint64 f, Offsets const& offsets = {}, bool settled = true, bool crossband = false) const
  {
    return outside (f, settled, crossband, offsets, [this] (quint64 x) {return bands.find (Radio::Frequency (x));});
  }

  // la finestra: letture della radio (ogni mezzo secondo, mai in TX) e controllo a ogni lettura e ogni secondo
  struct Sim
  {
    TestNbmOutOfBand const& t;
    Guard guard {};
    nbm::ma::BandKnobGuard knob {};
    qint64 now {1000000};
    quint64 readings {0};
    bool changesOnly {false};    // TCI e OmniRig
    bool catAnswers {true};
    quint64 dial {14074000};
    bool on {true};         // Multi Answer o Caccia
    bool tx {false};
    bool waiting {false};
    int stops {0};
    // voce 629: come nbmOutOfBandCheck in FreqCal. halted = la MA non riaccende la TX, solo l'operatore
    bool freqCal {false};
    bool halted {false};
    bool pending {false};        // cambio di frequenza chiesto e non ancora confermato dalla radio
    int txStops {0};
    qint64 stoppedAt {0};

    void check ()
    {
      auto const act = guard.check (now, on, t.isOut (dial, {}, settled (pending, false, freqCal)), tx, readings, changesOnly, freqCal);
      waiting = act == Act::Wait || act == Act::StopTx;
      if (act == Act::StopTx) {++txStops; halted = true; tx = false;}
      if (act == Act::Stop) {++stops; stoppedAt = now; on = false; tx = false;}
    }
    void read (quint64 f) {dial = f; ++readings; check ();}
    void run (int ms)
    {
      for (int i = 0; i < ms; i += 100)
        {
          now += 100;
          if (!changesOnly && catAnswers && !tx && now % 500 == 0) read (dial);
          else if (waiting && now % 1000 == 0) check ();
        }
    }
  };

private:
  Q_SLOT void whatIsOutside_data ()
  {
    QTest::addColumn<qulonglong> ("hz");
    QTest::addColumn<bool> ("out");
    QTest::newRow ("14,074") << 14074000ull << false;
    QTest::newRow ("14,350, bordo") << 14350000ull << false;
    QTest::newRow ("14,400") << 14400000ull << true;
    QTest::newRow ("7,350") << 7350000ull << true;
    QTest::newRow ("27,265, CB") << 27265000ull << true;
    QTest::newRow ("40,680, 8 m") << 40680000ull << false;
    QTest::newRow ("QO-100") << 10489540000ull << false;
    QTest::newRow ("2,4 GHz") << 2400040000ull << false;
    QTest::newRow ("frequenza non nota") << 0ull << false;
  }
  Q_SLOT void whatIsOutside ()
  {
    QFETCH (qulonglong, hz);
    QFETCH (bool, out);
    QCOMPARE (isOut (hz), out);
    QVERIFY (!isOut (hz, {}, false));        // cambio di frequenza in corso o radio da recuperare
    QVERIFY (!isOut (hz, {}, true, true));   // coppia crossband accesa
  }

  // LNB del QO-100 (oscillatore a 9750 MHz): finche' NBMODES non conosce l'offset legge 739,54 MHz, fuori dalle bande
  Q_SLOT void transverterNotOutside ()
  {
    QCOMPARE (isOut (739540000ull), true);
    QCOMPARE (isOut (739540000ull, {{QStringLiteral ("QO-100"), -9750000000ll}}), false);
    // solo la riga dei 3cm: vale anche per il QO-100, come in StationList::offset
    QCOMPARE (isOut (739540000ull, {{QStringLiteral ("3cm"), -9750000000ll}}), false);
    // voce 660: con RS-44 accesa il transverter dei 70cm (435,612 letti a 31,612 MHz) vale lo stesso
    for (bool on : {false, true})
      {
        Bands::rs44 (on);
        QCOMPARE (isOut (31612000ull, {{QStringLiteral ("70cm"), -404000000ll}}), false);
      }
    Bands::rs44 (false);
    // offset di un'altra banda o riga senza offset (solo l'antenna): 14,400 resta fuori
    QCOMPARE (isOut (14400000ull, {{QStringLiteral ("2m"), -116000000ll}, {QStringLiteral ("20m"), 0ll}}), true);
  }

  Q_SLOT void stopsAfterTenSeconds ()
  {
    Sim s {*this};
    s.read (14400000);
    s.run (9900);
    QCOMPARE (s.stops, 0);
    s.run (1200);
    QCOMPARE (s.stops, 1);
    s.run (60000);
    QCOMPARE (s.stops, 1);     // una volta sola
  }

  // niente MA ne' Caccia (o CAT non in linea): non si tocca niente
  Q_SLOT void nothingWhenOff ()
  {
    Sim s {*this};
    s.on = false;
    s.read (14400000);
    s.run (60000);
    QCOMPARE (s.stops, 0);
    // accese con la radio gia' fuori: il conto comincia da li'
    s.on = true;
    s.check ();
    s.run (9000);
    QCOMPARE (s.stops, 0);
    s.run (2000);
    QCOMPARE (s.stops, 1);
  }

  // passaggi veloci sul bordo: sempre meno di 10 s fuori
  Q_SLOT void quickEdgeCrossings ()
  {
    Sim s {*this};
    for (int i = 0; i < 20; ++i)
      {
        s.read (14351000);
        s.run (9000);
        s.read (14349000);
        s.run (500);
      }
    QCOMPARE (s.stops, 0);
    QVERIFY (s.on);
  }

  // una sola lettura strana, in ricezione e subito prima di una TX di FT8: il QSO va avanti
  Q_SLOT void singleOddReading_data ()
  {
    QTest::addColumn<int> ("rxBefore");
    QTest::newRow ("a inizio TX") << 0;
    QTest::newRow ("1 s prima della TX") << 1000;
    QTest::newRow ("2 s prima della TX") << 2000;
  }
  Q_SLOT void singleOddReading ()
  {
    QFETCH (int, rxBefore);
    Sim s {*this};
    for (int i = 0; i < 30; ++i)
      {
        s.read (14400000);
        s.run (rxBefore);
        s.tx = true;
        s.run (12600);
        s.tx = false;
        s.run (1000);
        s.read (14074000);    // prima lettura dopo la TX
        s.run (16400 - rxBefore);
        QCOMPARE (s.stops, 0);
      }
    // in ricezione: la lettura dopo la corregge
    s.read (14400000);
    s.run (1000);
    s.read (14074000);
    s.run (60000);
    QCOMPARE (s.stops, 0);
    QVERIFY (s.on);
  }

  // davvero fuori banda con la MA che trasmette un periodo si' e uno no: si ferma, anche a meta' della TX
  Q_SLOT void reallyOutsideWhileCalling ()
  {
    Sim s {*this};
    s.read (14400000);
    s.run (4000);
    s.tx = true;
    s.run (12600);
    QCOMPARE (s.stops, 1);
    QVERIFY (s.stoppedAt - 1000000 <= 11000);
    // fuori da 1 s soltanto quando parte la TX: non basta a rileggere la radio, si ferma nella ricezione dopo
    Sim late {*this};
    late.read (14400000);
    late.run (1000);
    late.tx = true;
    late.run (12600);
    QCOMPARE (late.stops, 0);
    late.tx = false;
    late.run (5000);
    QCOMPARE (late.stops, 1);
  }

  // la radio cambia banda passando fuori: lo ferma la voce 499 per il cambio di banda, non questa
  Q_SLOT void rigChangesBand ()
  {
    using Knob = nbm::ma::BandKnobGuard::Act;
    Sim s {*this};
    auto const band = [this] (quint64 f) {return bands.find (Radio::Frequency (f));};
    s.knob.observe (s.now, band (14074000), band (14074000), true);
    for (auto f : {14360000ull, 15000000ull, 16500000ull, 17900000ull})
      {
        s.read (f);
        QCOMPARE (s.knob.observe (s.now, band (f), QStringLiteral ("20m"), true), Knob::Nothing);
        s.run (1500);
      }
    s.read (18100000);
    QVERIFY (!s.waiting);
    QCOMPARE (s.knob.observe (s.now, band (18100000), QStringLiteral ("20m"), true), Knob::Wait);
    s.run (1600);
    QCOMPARE (s.knob.confirm (s.now, band (18100000), true), Knob::Stop);
    QCOMPARE (s.stops, 0);
  }

  // IC-7610 di IK0NHT: cambio di banda con i tasti (nessuna lettura fuori), VFO fuori dai 20 m
  Q_SLOT void ic7610OfIk0nht ()
  {
    Sim s {*this};
    for (auto f : {14074000ull, 7074000ull, 50313000ull, 14090000ull})
      {
        s.read (f);
        QVERIFY (!s.waiting);
        s.run (20000);
      }
    QCOMPARE (s.stops, 0);
    // lettura sbagliata 2 s prima della TX, corretta dalla prima dopo
    s.read (14400000);
    s.run (2000);
    s.tx = true;
    s.run (12600);
    s.tx = false;
    s.read (14090000);
    QCOMPARE (s.stops, 0);
    s.read (14400000);
    s.run (11000);
    QCOMPARE (s.stops, 1);
  }

  // finestra ferma o PC sospeso per 30 s subito dopo la lettura strana; orologio che torna indietro
  Q_SLOT void frozenWindow ()
  {
    Guard g;
    QCOMPARE (g.check (1000, true, true, false, 1, false, false), Act::Wait);
    QCOMPARE (g.check (31000, true, true, false, 2, false, false), Act::Wait);
    QCOMPARE (g.check (5000, true, true, false, 3, false, false), Act::Wait);
    QCOMPARE (g.check (5500, true, false, false, 4, false, false), Act::Nothing);
  }

  // il CAT si blocca subito dopo una lettura sbagliata: senza una seconda lettura non si ferma niente. TCI e OmniRig
  // invece dicono la frequenza una volta sola
  Q_SLOT void catStallsAfterTheOddReading ()
  {
    Sim s {*this};
    s.catAnswers = false;
    s.read (14400000);
    s.run (40000);
    QCOMPARE (s.stops, 0);
    s.catAnswers = true;
    s.read (14074000);
    s.run (20000);
    QCOMPARE (s.stops, 0);
    Sim tci {*this};
    tci.changesOnly = true;
    tci.read (14400000);
    tci.run (11000);
    QCOMPARE (tci.stops, 1);
  }

  // voce 629: FreqCal porta la radio fuori banda di proposito. Si ferma la TX, MA e Caccia restano accese
  Q_SLOT void freqCalKeepsMaAndHunt_data ()
  {
    QTest::addColumn<bool> ("changesOnly");
    QTest::newRow ("CAT") << false;
    QTest::newRow ("TCI e OmniRig") << true;
  }
  Q_SLOT void freqCalKeepsMaAndHunt ()
  {
    QFETCH (bool, changesOnly);
    Sim s {*this};
    s.changesOnly = changesOnly;
    s.freqCal = true;
    s.read (198000 - 1500);      // primo riferimento della Regione 1
    s.run (4000);
    s.tx = true;                 // Abilita TX era rimasta accesa
    s.run (7000);
    QVERIFY (!s.tx);
    QVERIFY (s.halted);
    QCOMPARE (s.txStops, 1);
    s.run (300000);
    QVERIFY (s.on);
    QCOMPARE (s.stops, 0);
    // la TX accesa a mano in FreqCal si ferma ogni volta
    s.halted = false;
    s.tx = true;
    s.run (25000);
    QVERIFY (!s.tx);
    QVERIFY (s.halted);
    // di nuovo in FT8 su una banda: MA e Caccia ancora accese, la TX aspetta l'operatore
    s.freqCal = false;
    s.read (14074000);
    s.run (60000);
    QVERIFY (s.on);
    QVERIFY (s.halted);
    QCOMPARE (s.stops, 0);
    // e fuori banda in FT8 e' tutto come prima
    int const txStops = s.txStops;
    s.read (14400000);
    s.run (11000);
    QCOMPARE (s.stops, 1);
    QCOMPARE (s.txStops, txStops);
    QVERIFY (!s.on);
  }

  // da FreqCal a FT8 con la radio che resta fuori banda: 10 s interi, poi la regola intera. Anche senza altre letture (TCI)
  Q_SLOT void leavingFreqCalOutside_data ()
  {
    QTest::addColumn<bool> ("changesOnly");
    QTest::addColumn<int> ("inFreqCal");
    for (int ms : {10500, 14000, 19500, 61000})
      {
        QTest::newRow (qPrintable (QStringLiteral ("CAT, %1 ms").arg (ms))) << false << ms;
        QTest::newRow (qPrintable (QStringLiteral ("TCI, %1 ms").arg (ms))) << true << ms;
      }
  }
  Q_SLOT void leavingFreqCalOutside ()
  {
    QFETCH (bool, changesOnly);
    QFETCH (int, inFreqCal);
    Sim s {*this};
    s.changesOnly = changesOnly;
    s.freqCal = true;
    s.read (9994500);
    s.run (inFreqCal);
    QVERIFY (s.txStops >= 1);
    s.freqCal = false;
    s.run (9900);
    QCOMPARE (s.stops, 0);
    s.run (2200);
    QCOMPARE (s.stops, 1);
    QVERIFY (!s.on);
  }

  // ciclo di taratura: un riferimento nuovo a ogni periodo, confermato dalla radio dopo un secondo e mezzo. La TX si ferma
  // lo stesso, e uscendo in un momento qualunque restano 10 s interi per tornare su una banda
  Q_SLOT void freqCalCycle_data ()
  {
    QTest::addColumn<int> ("period");
    QTest::addColumn<int> ("leave");
    for (int period : {5000, 10000, 15000, 30000})
      for (int leave : {0, 500, 2000, 4500})
        QTest::newRow (qPrintable (QStringLiteral ("%1 s, uscita dopo %2 ms").arg (period / 1000).arg (leave)))
          << period << leave;
  }
  Q_SLOT void freqCalCycle ()
  {
    QFETCH (int, period);
    QFETCH (int, leave);
    Sim s {*this};
    auto const step = [&s] (quint64 f, int ms) {
      s.pending = true;
      s.dial = f;
      s.check ();                // la risposta «in corso» della radio passa di qui
      int const wait = qMin (ms, 1500);
      s.now += wait;
      if (ms <= 1500) return;
      s.pending = false;
      s.read (f);
      s.run (ms - wait);
    };
    s.freqCal = true;
    s.tx = false;
    quint64 const refs[] {196500, 658500, 2498500, 4998500, 9998500, 14998500};
    for (int i = 0; i < 12; ++i) step (refs[i % 6], period);
    QVERIFY (s.txStops >= 1);
    QVERIFY (s.halted);
    QCOMPARE (s.stops, 0);
    step (refs[0], leave);
    s.freqCal = false;
    s.check ();
    s.pending = false;
    s.read (refs[0]);
    s.run (9800);
    QCOMPARE (s.stops, 0);
    s.run (2500);
    QCOMPARE (s.stops, 1);
  }

  // in FT8 un cambio di frequenza in corso fa ricominciare il conto, come prima
  Q_SLOT void pendingChangeOutsideFreqCal ()
  {
    QVERIFY (settled (false, false, false));
    QVERIFY (!settled (true, false, false));
    QVERIFY (settled (true, false, true));
    QVERIFY (!settled (false, true, false));
    QVERIFY (!settled (false, true, true));
  }

  // in FreqCal solo per poco, TX non ancora fermata: il conto non ricomincia, mai piu' di 10 s fuori banda con la TX libera
  Q_SLOT void shortFreqCalDoesNotRestart ()
  {
    Sim s {*this};
    s.read (14400000);
    s.run (3000);
    s.freqCal = true;
    s.run (4000);
    QVERIFY (!s.halted);
    s.freqCal = false;
    s.run (4000);
    QCOMPARE (s.txStops, 0);
    QCOMPARE (s.stops, 1);
  }
};

QTEST_GUILESS_MAIN (TestNbmOutOfBand)
#include "test_nbm_out_of_band.moc"
