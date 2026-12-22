// IC8TEM-Claude (22/12, voce 659, IC8TEM: «qo-100 deve essere trattato come una banda»): full duplex automatico sulle bande
// satellite, eco propria riconosciuta, periodi trasmessi fuori dai conti delle funzioni automatiche, SDR o radio in
// ricezione (NbmSatBand.hpp)
#include <QtTest>

#include "NbmSatBand.hpp"

using namespace nbm::satband;

class TestNbmSatBand
  : public QObject
{
  Q_OBJECT

private slots:
  void band ()
  {
    QCOMPARE (int (bandOf (true, "QO-100", 10489540000LL)), int (Band::Qo100));
    QCOMPARE (int (bandOf (true, "RS-44", 435612000LL)), int (Band::Rs44));
    // coppie che non sono satelliti
    QCOMPARE (int (bandOf (true, "", 1908000LL)), int (Band::None));
    QCOMPARE (int (bandOf (true, "AO-91", 145960000LL)), int (Band::None));
    // senza coppia: il QO-100 anche dal dial, discesa o salita (radio usata solo per trasmettere)
    QCOMPARE (int (bandOf (false, "", 10489540000LL)), int (Band::Qo100));
    QCOMPARE (int (bandOf (false, "", 2400040000LL)), int (Band::Qo100));
    QCOMPARE (int (bandOf (false, "", 10368200000LL)), int (Band::None));
    QCOMPARE (int (bandOf (false, "", 2304065000LL)), int (Band::None));
    // RS-44 no: 435,6 MHz serve anche ad altro
    QCOMPARE (int (bandOf (false, "", 435612000LL)), int (Band::None));
    QCOMPARE (int (bandOf (false, "", 14074000LL)), int (Band::None));
  }

  // voce 660: riga dell'elenco delle frequenze scelta a mano (vista JTDX), discesa di un satellite o no
  void downlinkOfTheList ()
  {
    QCOMPARE (int (bandOfDownlink (435612000)), int (Band::Rs44));
    QCOMPARE (int (bandOfDownlink (435610000)), int (Band::Rs44));
    QCOMPARE (int (bandOfDownlink (435670000)), int (Band::Rs44));
    QCOMPARE (int (bandOfDownlink (435609999)), int (Band::None));
    QCOMPARE (int (bandOfDownlink (432174000)), int (Band::None));
    QCOMPARE (int (bandOfDownlink (145993000)), int (Band::None));       // la salita non e' una riga da ascoltare
    QCOMPARE (int (bandOfDownlink (10489540000LL)), int (Band::Qo100));
    QCOMPARE (int (bandOfDownlink (2400040000LL)), int (Band::None));
    QCOMPARE (int (bandOfDownlink (10368200000LL)), int (Band::None));
    QCOMPARE (int (bandOfDownlink (0)), int (Band::None));
  }

  // riga del satellite: una sola, la piu' lunga che entra; nella finestra piu' stretta resta la piu' corta
  void strip ()
  {
    QVector<int> const w {520, 410, 150};
    QCOMPARE (variantFor (w, 900), 0);
    QCOMPARE (variantFor (w, 520), 0);
    QCOMPARE (variantFor (w, 519), 1);
    QCOMPARE (variantFor (w, 200), 2);
    QCOMPARE (variantFor (w, 60), 2);
  }

  void duplex ()
  {
    // sulle bande satellite da solo, in FT8 e FT4
    QVERIFY (fullDuplex (false, Band::Qo100, "FT8"));
    QVERIFY (fullDuplex (false, Band::Qo100, "FT4"));
    QVERIFY (fullDuplex (false, Band::Rs44, "FT4"));
    QVERIFY (!fullDuplex (false, Band::Qo100, "Q65"));
    QVERIFY (!fullDuplex (false, Band::Qo100, "MSK144"));
    // altrove decide solo la voce del menu
    QVERIFY (!fullDuplex (false, Band::None, "FT8"));
    QVERIFY (fullDuplex (true, Band::None, "FT8"));
    QVERIFY (fullDuplex (true, Band::None, "MSK144"));
    QVERIFY (fullDuplex (true, Band::Qo100, "Q65"));
  }

  void echo ()
  {
    Sent const sent {{"CQ IZ0AAA JN61", 1500, 1}};
    QVERIFY (ownEcho (true, "IZ0AAA", "IZ0AAA", "CQ IZ0AAA JN61", sent));
    // basta il mittente: il messaggio puo' essere quello del periodo prima, o di uno slot della Multi Answer
    QVERIFY (ownEcho (true, "IZ0AAA", "IZ0AAA", "K1ABC IZ0AAA -10", sent));
    QVERIFY (!ownEcho (true, "K1ABC", "IZ0AAA", "IZ0AAA K1ABC FN42", sent));
    QVERIFY (!ownEcho (true, "K1ABC", "IZ0AAA", "CQ K1ABC FN42", sent));
    // testo libero e nominativi in hash: niente mittente, si riconosce dal messaggio
    Sent const freeText {{"TNX 73 GL", 1500, 1}};
    QVERIFY (ownEcho (true, "", "IZ0AAA", "TNX 73 GL", freeText));
    QVERIFY (!ownEcho (true, "", "IZ0AAA", "TNX 73", freeText));
    QVERIFY (ownEcho (true, "", "IZ0AAA", "<...> PJ4/K1ABC RR73", {{"<...>  PJ4/K1ABC RR73", 900, 1}}));
    QVERIFY (!ownEcho (true, "", "IZ0AAA", "", sent));
    QVERIFY (!ownEcho (true, "", "", "", {{"", 0, 1}}));
    QVERIFY (!ownEcho (true, "", "IZ0AAA", "TNX 73 GL", {}));   // stesso testo in un periodo di ascolto: e' del corrispondente
    QVERIFY (!ownEcho (true, "", "", "CQ K1ABC FN42", {}));
    // fuori dal full duplex mai
    QVERIFY (!ownEcho (false, "IZ0AAA", "IZ0AAA", "CQ IZ0AAA JN61", sent));
  }

  void echoShift ()
  {
    int d = 99;
    QVERIFY (echoOffset ("CQ IZ0AAA JN61", 1512, {{"CQ IZ0AAA JN61", 1500, 1}}, &d));
    QCOMPARE (d, 12);
    // due slot: conta il messaggio, non la vicinanza
    Sent const two {{"K1ABC IZ0AAA -10", 1000, 1}, {"W9XYZ IZ0AAA RR73", 1060, 1}};
    QVERIFY (echoOffset ("W9XYZ IZ0AAA RR73", 1020, two, &d));
    QCOMPARE (d, -40);
    QVERIFY (echoOffset ("K1ABC <IZ0AAA> -10", 1055, two, &d));
    QCOMPARE (d, 55);
    // messaggio diverso (cambiato in corsa): il piu' vicino
    QVERIFY (echoOffset ("CQ IZ0AAA JN61", 1058, two, &d));
    QCOMPARE (d, -2);
    QVERIFY (!echoOffset ("CQ IZ0AAA JN61", 1058, {}, &d));
  }

  void sentMessages ()
  {
    Sent sent;
    for (int t = 0; t < 13000; t += 100) noteSent (sent, "CQ IZ0AAA JN61", 1500, 1000000 + t, 45000);
    QCOMPARE (sent.size (), 1);                    // un giro ogni 100 ms, una voce sola
    noteSent (sent, "K1ABC IZ0AAA -10", 1500, 1020000, 45000);
    noteSent (sent, "", 1500, 1020100, 45000);
    QCOMPARE (sent.size (), 2);
    noteSent (sent, "K1ABC IZ0AAA RR73", 1500, 1060000, 45000);
    QCOMPARE (sent.size (), 2);                    // il CQ di 47 s prima non serve piu'
    QCOMPARE (sent[0].text, QString {"K1ABC IZ0AAA -10"});
  }

  void lineTime ()
  {
    qint64 const day = 1766361600000LL;   // 22/12/2025 00:00:00 UTC
    QCOMPARE (day % 86400000LL, qint64 (0));
    QCOMPARE (lineMs ("120015", day + 43230000LL), day + 43215000LL);
    // righe delle 23:59:45 lette dopo la mezzanotte, e il contrario (orologio appena corretto)
    QCOMPARE (lineMs ("235945", day + 5000LL), day - 15000LL);
    QCOMPARE (lineMs ("000000", day - 2000LL), day);
    QCOMPARE (lineMs ("1200", day), qint64 (-1));
    QCOMPARE (lineMs ("250000", day), qint64 (-1));
    QCOMPARE (lineMs ("12a015", day), qint64 (-1));
  }

  // un periodo in cui ho trasmesso si decodifica, ma le funzioni automatiche non lo contano
  void txPeriods_data ()
  {
    QTest::addColumn<double> ("tr");
    QTest::newRow ("FT8") << 15.0;
    QTest::newRow ("FT4") << 7.5;
  }

  void txPeriods ()
  {
    QFETCH (double, tr);
    qint64 const per = qint64 (tr * 1000), t0 = 1766361600000LL;
    TxPeriods p;
    QVERIFY (!p.contains (t0, tr));
    // TX nei periodi pari, un giro ogni 100 ms per la durata della trasmissione
    for (int k = 0; k < 8; k += 2)
      for (qint64 t = 0; t < per - 1000; t += 100) p.transmitting (t0 + k * per + t, tr);
    for (int k = 4; k < 8; ++k)
      {
        qint64 const start = t0 + k * per;
        QCOMPARE (p.contains (start, tr), k % 2 == 0);
        // l'ora scritta nella riga ha i secondi interi: 7,5 diventa 7 (o 8)
        QCOMPARE (p.contains (start / 1000 * 1000, tr), k % 2 == 0);
        QCOMPARE (p.contains ((start + 999) / 1000 * 1000, tr), k % 2 == 0);
      }
    // si ricordano solo gli ultimi due
    QVERIFY (!p.contains (t0, tr));
    QVERIFY (!p.contains (0, tr));
    p.clear ();
    QVERIFY (!p.contains (t0 + 6 * per, tr));
    p.transmitting (t0 + 3000, 0);
    QVERIFY (!p.contains (t0, tr));
    // PTT che cade tardi: 1,5 s nel periodo dopo. E' un periodo di ascolto: la risposta che arriva li' deve valere
    for (qint64 t = 0; t < per + 1500; t += 100) p.transmitting (t0 + t, tr);
    QVERIFY (p.contains (t0, tr));
    QVERIFY (!p.contains (t0 + per, tr));
    // partenza tardiva, a meta' periodo: e' mio; negli ultimi 2 s no
    p.clear ();
    p.transmitting (t0 + per / 2, tr);
    QVERIFY (p.contains (t0, tr));
    p.clear ();
    p.transmitting (t0 + per - 1500, tr);
    QVERIFY (!p.contains (t0, tr));
  }

  void whoReceives ()
  {
    double const lnb = 9750.0e6;
    QVERIFY (sdrReaches (10489.54e6, lnb));
    QVERIFY (!sdrReaches (14.074e6, lnb));       // in HF l'SDR della parabola non sente niente: riceve la radio
    QVERIFY (!sdrReaches (435.612e6, lnb));
    QVERIFY (sdrReaches (14.074e6, 0));          // SDR diretto: come sempre
    QVERIFY (sdrReaches (14.074e6, -125.0e6));   // convertitore in su
    QVERIFY (sdrReaches (0, lnb));               // frequenza non ancora nota
  }

  // voce 660: modi e split della radio, per ogni tipo di stazione
  void rigOnTheBand ()
  {
    auto const same = [] (RigSetup const& r, bool active, Side rx, Side tx, bool split, bool duplex) {
        return r.active == active && r.rx == rx && r.tx == tx && r.split == split && r.duplex == duplex;
      };
    auto const S = Side::Settings, U = Side::Usb, L = Side::Lsb;
    for (bool split : {false, true})
      for (bool sets : {false, true})
        {
          // fuori dalle bande satellite, e sul QO-100 con l'SDR in ricezione: tutto dalle Impostazioni
          for (bool two : {false, true})
            {
              for (bool sdr : {false, true})
                QVERIFY (same (rigSetup (Band::None, true, sdr, split, sets, two), false, S, S, false, false));
              QVERIFY (same (rigSetup (Band::Qo100, false, true, split, sets, two), false, S, S, false, false));
              // QO-100 con una radio sola: split anche se nelle Impostazioni non c'e'; Main e Sub insieme solo su due bande
              QVERIFY (same (rigSetup (Band::Qo100, false, false, split, sets, two), true, S, S, true, two));
              // RS-44, SDR in ricezione: la radio sta sulla salita, tutta in LSB
              QVERIFY (same (rigSetup (Band::Rs44, true, true, split, sets, two), true, L, L, split, false));
            }
        }
    // RS-44 con una radio sola: USB in ricezione e LSB in trasmissione, se il CAT lo sa fare
    QVERIFY (same (rigSetup (Band::Rs44, true, false, false, true, true), true, U, L, true, true));
    QVERIFY (same (rigSetup (Band::Rs44, true, false, false, false, true), true, S, S, true, true));
    // le bande della radio, non quelle in aria: RS-44 diretto; QO-100 con LNB e up-converter a 432, o a 144 e 432
    QVERIFY (twoBands (435612000, 145993000));
    QVERIFY (!twoBands (432540000, 432040000));
    QVERIFY (twoBands (144540000, 432040000));
  }

  void uplinkDial ()
  {
    for (auto const& p : nbm::crossband::builtIn ())
      {
        if (p.satName.isEmpty ()) continue;
        // ricevendo con l'SDR la radio sta sulla salita, qualunque sia il dial di ricezione
        for (qint64 rx = p.rxLow; rx <= p.rxHigh; rx += 1000)
          QCOMPARE (rx + radioOnUplink (p, rx), nbm::crossband::txDial (p, rx, 0));
        if (p.satName == "QO-100") QCOMPARE (radioOnUplink (p, p.rxDial), qint64 (-8089500000LL));
      }
  }
};

QTEST_MAIN (TestNbmSatBand)

#include "test_nbm_sat_band.moc"
