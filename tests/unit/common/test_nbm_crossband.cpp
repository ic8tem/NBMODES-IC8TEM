// IC8TEM-Claude (5/12, B2/V9): calcoli della coppia crossband (NbmCrossband.hpp) e campi ADIF
// del QSO via satellite come li vuole LoTW (FREQ/BAND salita, FREQ_RX/BAND_RX discesa).

#include <QtTest>
#include <QDateTime>

#include "NbmCrossband.hpp"
#include "logbook/AdifQso.hpp"

using namespace nbm::crossband;

namespace
{
  Profile byId (QString const& id)
  {
    for (auto const& p : builtIn ()) if (p.id == id) return p;
    return {};
  }

  QByteArray adif (QString const& band, QString const& freq, QString const& prop, QString const& sat,
                   QString const& freqRx, QString const& bandRx)
  {
    return AdifQso::to_adif ("DL1ABC", "JO62", "FT8", "-10", "-12",
                             QDateTime (QDate (2026, 12, 5), QTime (10, 0, 0), Qt::UTC),
                             QDateTime (QDate (2026, 12, 5), QTime (10, 1, 0), Qt::UTC),
                             band, {}, {}, freq, "IC8TEM", "JN70", {}, {}, {}, {}, prop, sat, {},
                             freqRx, AdifQso::Contest::None, bandRx);
  }
}

class TestNbmCrossband
  : public QObject
{
  Q_OBJECT

private:
  // QO-100 FT8: RX 10489,540 -> TX 2400,040 (offset -8089,500 MHz), non invertente
  Q_SLOT void qo100_non_inverting ()
  {
    auto const p = byId ("qo100-ft8");
    QCOMPARE (p.kind, Kind::Offset);
    QCOMPARE (txDial (p, 10489540000LL, 0), 2400040000LL);
    // XIT di WSJT-X (audio 1700 -> XIT 0; audio 2100 -> XIT +500): il dial TX la segue
    QCOMPARE (txDial (p, 10489540000LL, 500), 2400040500LL);
    // salita e discesa si muovono insieme con l'audio
    QCOMPARE (uplink (p, 10489540000LL, 1500), 2400041500LL);
    QCOMPARE (uplink (p, 10489540000LL, 1600) - uplink (p, 10489540000LL, 1500), 100LL);
    QCOMPARE (downlink (10489540000LL, 1500), 10489541500LL);
    QVERIFY (engaged (p, 10489540000LL));
    QVERIFY (!engaged (p, 14074000LL));            // su 20 m la coppia non conta
    QVERIFY (uplinkInRange (p, 2400041500LL));
    QVERIFY (!uplinkInRange (p, 2400600000LL));
    auto const ft4 = byId ("qo100-ft4");
    QCOMPARE (txDial (ft4, ft4.rxDial, 0), 2400044000LL);
  }

  // RS-44 invertente: somma 581,605 MHz; con TX in LSB il segnale scende a dial RX + audio
  Q_SLOT void rs44_inverting ()
  {
    auto const p = byId ("rs44");
    QCOMPARE (p.kind, Kind::Inverting);
    QCOMPARE (p.value, 581605000LL);
    // bordi del trasponder: 145,935 <-> 435,670 e 145,995 <-> 435,610
    QCOMPARE (map (p, 435670000LL), 145935000LL);
    QCOMPARE (map (p, 435610000LL), 145995000LL);
    qint64 const rx = 435640000LL;
    // audio in su -> salita in giu' (stesso passo)
    QCOMPARE (uplink (p, rx, 1600) - uplink (p, rx, 1500), -100LL);
    // dial TX con XIT: f(rx + xit); audio inviato = audio - xit, in LSB RF = dial - audio inviato
    for (int audio : {700, 1500, 2300})
      {
        qint64 const xit = (audio / 500) * 500 - 1500;
        qint64 const dial = txDial (p, rx, xit);
        qint64 const rf = dial - (audio - xit);                 // LSB
        QCOMPARE (rf, uplink (p, rx, audio));
        QCOMPARE (p.value - rf, downlink (rx, audio));          // discesa invertita = dove ascolto
      }
    QVERIFY (uplinkInRange (p, uplink (p, rx, 1500)));
    QVERIFY (!uplinkInRange (p, 145935020LL));                  // in LSB i 50 Hz cadono sotto il bordo
    // salita in USB (Modo USB o Data/Pkt via CAT anche sul VFO di TX): toni capovolti, TX rifiutata
    auto const dial = txDial (p, rx, 0);
    QVERIFY (txRefusal (p, true, rx, 0, dial, 1500, 0, false).isEmpty ());
    QVERIFY (!txRefusal (p, true, rx, 0, dial, 1500, 0, true).isEmpty ());
    // il non invertente non ha questo vincolo
    auto const qo = byId ("qo100-ft8");
    QVERIFY (txRefusal (qo, true, qo.rxDial, 0, txDial (qo, qo.rxDial, 0), 1500, 0, true).isEmpty ());
  }

  // 160 m Asia: RX 1908, TX 1840 kHz
  Q_SLOT void asia_160m_split ()
  {
    auto const p = byId ("160asia");
    QCOMPARE (txDial (p, 1908000LL, 0), 1840000LL);
    QCOMPARE (uplink (p, 1908000LL, 1200), 1841200LL);
    QVERIFY (engaged (p, 1908000LL));
    QVERIFY (!engaged (p, 1840000LL));                          // FT8 europeo su 1840: tutto normale
    QVERIFY (p.satName.isEmpty ());
  }

  // la TX si rifiuta senza split, con la radio non sul dial TX calcolato o fuori trasponder
  Q_SLOT void tx_refusal ()
  {
    auto const p = byId ("qo100-ft8");
    qint64 const rx = 10489540000LL;
    QVERIFY (txRefusal (p, true, rx, 0, 2400040000LL, 1500).isEmpty ());
    QVERIFY (!txRefusal (p, false, rx, 0, 2400040000LL, 1500).isEmpty ());
    QVERIFY (!txRefusal (p, true, rx, 0, rx, 1500).isEmpty ());            // TX ancora sulla discesa
    QVERIFY (!txRefusal (p, true, rx, 0, 2400040010LL, 1500).isEmpty ());  // all'avvio: esatto
    QVERIFY (txRefusal (p, true, rx, 0, 2400040010LL, 1500, 1000).isEmpty ()); // in TX: qualche Hz va bene
    QVERIFY (!txRefusal (p, true, rx, 0, 2400040000LL - 2000000LL, 1500, 1000).isEmpty ());
    qint64 const rxHigh = 10489990000LL;   // salita 2400,4915 + 50 Hz: dentro
    QVERIFY (txRefusal (p, true, rxHigh, 0, txDial (p, rxHigh, 0), 1500).isEmpty ());
    qint64 const rxEdge = 10490000000LL;   // ancora nella finestra, ma salita 2400,5015: fuori
    QVERIFY (!txRefusal (p, true, rxEdge, 0, txDial (p, rxEdge, 0), 1500).isEmpty ());
    QVERIFY (txRefusal (p, false, 14074000LL, 0, 14074000LL, 1500).isEmpty ()); // fuori finestra: normale
  }

  // coppia personale: finestra di +-250 kHz, nome del satellite in maiuscolo, valori impossibili
  Q_SLOT void custom_profile ()
  {
    auto const c = custom (Kind::Offset, 432174000LL, 1968000000LL - 432000000LL, 0, 0, " ao-x ");
    QCOMPARE (c.satName, QStringLiteral ("AO-X"));
    QVERIFY (engaged (c, 432174000LL + 200000));
    QVERIFY (!engaged (c, 432174000LL + 300000));
    QVERIFY (uplinkInRange (c, 1968174000LL));                  // nessun limite impostato
    QVERIFY (!uplinkInRange (c, -5));
    auto const inv = custom (Kind::Inverting, 435000000LL, 100000000LL, 0, 0, {});
    QVERIFY (txDial (inv, 435000000LL, 0) <= 0);                // valore impossibile: rifiutata
    QVERIFY (!txRefusal (inv, true, 435000000LL, 0, 0, 1500).isEmpty ());
  }

  // V9: QO-100 nel log come lo vuole LoTW
  Q_SLOT void adif_qo100_for_lotw ()
  {
    auto const p = byId ("qo100-ft8");
    auto const up = uplink (p, 10489540000LL, 1500);
    auto const rec = adif ("13cm", QString::number (up / 1e6, 'f', 6), "SAT", p.satName,
                           QString::number (downlink (10489540000LL, 1500) / 1e6, 'f', 6), "3cm");
    QVERIFY2 (rec.contains ("<band:4>13cm"), rec.constData ());
    QVERIFY2 (rec.contains ("<freq:11>2400.041500"), rec.constData ());
    QVERIFY2 (rec.contains ("<freq_rx:12>10489.541500"), rec.constData ());
    QVERIFY2 (rec.contains ("<band_rx:3>3cm"), rec.constData ());
    QVERIFY2 (rec.contains ("<prop_mode:3>SAT"), rec.constData ());
    QVERIFY2 (rec.contains ("<sat_name:6>QO-100"), rec.constData ());
  }

  Q_SLOT void adif_without_crossband_unchanged ()
  {
    auto const rec = adif ("20m", "14.075500", {}, {}, {}, {});
    QVERIFY (!rec.contains ("band_rx"));
    QVERIFY (!rec.contains ("freq_rx"));
    QVERIFY (!rec.contains ("prop_mode"));
  }
};

QTEST_GUILESS_MAIN (TestNbmCrossband);

#include "test_nbm_crossband.moc"
