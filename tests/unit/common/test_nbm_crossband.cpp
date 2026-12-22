// IC8TEM-Claude (5/12, B2/V9): calcoli della coppia crossband (NbmCrossband.hpp) e campi ADIF
// del QSO via satellite come li vuole LoTW (FREQ/BAND salita, FREQ_RX/BAND_RX discesa).

#include <QtTest>
#include <QDateTime>

#include "NbmCrossband.hpp"
#include "NbmSatMode.hpp"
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

  // voce 300 (IT9FTP, 11/12): split libero, la radio fa solo il PTT. Niente split richiesto, niente confronto
  // col dial TX (la radio e' regolata a mano: prima ogni scarto di lettura rifiutava la TX a meta' QSO);
  // resta il controllo della salita dentro il trasponder
  Q_SLOT void free_split_refusal ()
  {
    auto const p = byId ("qo100-ft8");
    qint64 const rx = 10489540000LL;
    // radio «Nessuna»: split spento, dial TX del programma uguale alla RX
    QVERIFY (txRefusal (p, false, rx, 0, rx, 1500, 0, false, true).isEmpty ());
    QVERIFY (!txRefusal (p, false, rx, 0, rx, 1500, 0, false, false).isEmpty ());   // senza split libero: rifiutata
    // dial TX qualsiasi (anche 0 o di un'altra banda): non conta
    QVERIFY (txRefusal (p, false, rx, 0, 0, 1500, 0, false, true).isEmpty ());
    QVERIFY (txRefusal (p, false, rx, 0, 432040000LL, 1500, 0, false, true).isEmpty ());
    // revisione 11/12: split libero con lo split acceso (Rig o Fake It): il programma muoverebbe ancora il
    // VFO di TX (con Fake It sulla media frequenza di discesa): rifiutata, qualunque sia il dial TX
    QVERIFY (!txRefusal (p, true, rx, 0, 0, 1500, 0, false, true).isEmpty ());
    QVERIFY (!txRefusal (p, true, rx, 0, txDial (p, rx, 0), 1500, 0, false, true).isEmpty ());
    QVERIFY (txRefusal (p, true, 14074000LL, 0, 14074000LL, 1500, 0, false, true).isEmpty ());   // fuori finestra
    // salita fuori trasponder: rifiutata anche in split libero
    qint64 const rxEdge = 10490000000LL;
    QVERIFY (!txRefusal (p, false, rxEdge, 0, rxEdge, 1500, 0, false, true).isEmpty ());
    // fuori finestra (es. 20 m): normale
    QVERIFY (txRefusal (p, false, 14074000LL, 0, 14074000LL, 1500, 0, false, true).isEmpty ());
    // invertente: salita in LSB; se il modo va alla radio (USB) rifiutata anche in split libero
    auto const rs = byId ("rs44");
    QVERIFY (txRefusal (rs, false, rs.rxDial, 0, rs.rxDial, 1500, 0, false, true).isEmpty ());
    QVERIFY (!txRefusal (rs, false, rs.rxDial, 0, rs.rxDial, 1500, 0, true, true).isEmpty ());
    // la stessa coppia in split libero da' la stessa salita della coppia comandata
    for (int audio : {200, 1500, 2900})
      QCOMPARE (uplink (p, rx, audio), 2400040000LL + audio);
  }

  // revisione di rel1100 (11/12): split libero con una radio via CAT (non «None»). Il programma spegne lo split
  // della radio (sync_transceiver -> do_tx_frequency (0) -> RIG_SPLIT_OFF) e la TX andrebbe sul VFO di RX, fuori
  // trasponder: rifiutata sempre, anche con split spento, salita giusta e qualunque dial TX
  Q_SLOT void free_split_cat_rig ()
  {
    auto const p = byId ("qo100-ft8");
    qint64 const rx = 10489540000LL;
    QVERIFY (txRefusal (p, false, rx, 0, rx, 1500, 0, false, true, false).isEmpty ());    // radio «None»: va
    auto const why = txRefusal (p, false, rx, 0, rx, 1500, 0, false, true, true);
    QVERIFY (!why.isEmpty ());
    QVERIFY2 (why.contains ("None"), qPrintable (why));
    QVERIFY (!txRefusal (p, false, rx, 0, 2400041500LL, 1500, 0, false, true, true).isEmpty ());
    QVERIFY (!txRefusal (p, true, rx, 0, txDial (p, rx, 0), 1500, 0, false, true, true).isEmpty ());
    // senza split libero la radio CAT resta quella della coppia comandata (split Rig/Fake It): nulla cambia
    QVERIFY (txRefusal (p, true, rx, 0, txDial (p, rx, 0), 1500, 0, false, false, true).isEmpty ());
    // fuori finestra (es. 20 m): normale anche con la radio CAT
    QVERIFY (txRefusal (p, false, 14074000LL, 0, 14074000LL, 1500, 0, false, true, true).isEmpty ());
  }

  // IC8TEM-Claude (22/12, voce 659, IC8TEM: «qo-100 deve essere trattato come una banda»): riceve l'SDR e la radio sta sulla
  // salita: lo split non serve, ma il dial della radio deve essere proprio quello della salita
  Q_SLOT void radio_on_uplink ()
  {
    auto const p = byId ("qo100-ft8");
    qint64 const rx = 10489540000LL, up = 2400040000LL;
    QVERIFY (!txRefusal (p, false, rx, 0, up, 1500, 0, false, false, true, false).isEmpty ());   // riceve la radio: split
    QVERIFY (txRefusal (p, false, rx, 0, up, 1500, 0, false, false, true, true).isEmpty ());
    // a split spento il XIT non conta: la radio trasmette dal suo dial
    QVERIFY (txRefusal (p, false, rx, 500, up, 2100, 0, false, false, true, true).isEmpty ());
    QVERIFY (!txRefusal (p, false, rx, 500, up + 500, 2100, 0, false, false, true, true).isEmpty ());
    // radio ancora sulla discesa o altrove: rifiutata
    QVERIFY (!txRefusal (p, false, rx, 0, rx, 1500, 0, false, false, true, true).isEmpty ());
    // con lo split acceso conta il dial TX, come sempre
    QVERIFY (txRefusal (p, true, rx, 500, up + 500, 2100, 0, false, false, true, true).isEmpty ());
    QVERIFY (!txRefusal (p, true, rx, 500, up, 2100, 0, false, false, true, true).isEmpty ());
    // salita fuori dal trasponder: rifiutata comunque
    qint64 const edge = 10490000000LL;
    QVERIFY (!txRefusal (p, false, edge, 0, map (p, edge), 1500, 0, false, false, true, true).isEmpty ());
    // invertente: la radio sulla salita segue il dial RX al contrario
    auto const rs = byId ("rs44");
    for (qint64 dial = 435620000LL; dial <= 435660000LL; dial += 5000)
      QVERIFY (txRefusal (rs, false, dial, 0, 581605000LL - dial, 1500, 0, false, false, true, true).isEmpty ());
  }

  // voce 300 (IT9FTP: «mi manda a log un collegamento a 70cm piuttosto che a 13cm dei 2400»): frequenze del log
  Q_SLOT void log_frequencies ()
  {
    auto const qo = byId ("qo100-ft8");
    // coppia attiva: salita in FREQ, discesa in FREQ_RX, satellite
    auto a = logFrequencies (&qo, 10489540000LL, 1500);
    QCOMPARE (a.freq, 2400041500LL);
    QCOMPARE (a.freqRx, 10489541500LL);
    QCOMPARE (a.satName, QStringLiteral ("QO-100"));
    // coppia spenta ma dial sulla discesa QO-100 (prima: 3cm senza salita ne' SAT)
    auto b = logFrequencies (nullptr, 10489540000LL, 1500);
    QCOMPARE (b.freq, 2400041500LL);
    QCOMPARE (b.freqRx, 10489541500LL);
    QCOMPARE (b.satName, QStringLiteral ("QO-100"));
    // coppia spenta e dial sulla salita (solo l'offset TX del transverter, prima: 13cm senza discesa)
    auto c = logFrequencies (nullptr, 2400040000LL, 1500);
    QCOMPARE (c.freq, 2400041500LL);
    QCOMPARE (c.freqRx, 10489541500LL);
    QCOMPARE (c.satName, QStringLiteral ("QO-100"));
    // coppia FT4 attiva: stessa conversione
    auto const ft4 = byId ("qo100-ft4");
    auto g = logFrequencies (&ft4, ft4.rxDial, 1000);
    QCOMPARE (g.freq, 2400045000LL);
    QCOMPARE (g.freqRx, 10489545000LL);
    QCOMPARE (g.satName, QStringLiteral ("QO-100"));
    // bordo alto con l'audio: il log scrive la salita vera anche se esce dal trasponder (la TX li' e' rifiutata)
    QCOMPARE (logFrequencies (nullptr, 10490000000LL, 1500).freq, 2400501500LL);
    // bordi del trasponder
    QCOMPARE (logFrequencies (nullptr, 10489500000LL, 0).satName, QStringLiteral ("QO-100"));
    QCOMPARE (logFrequencies (nullptr, 10490000000LL, 0).satName, QStringLiteral ("QO-100"));
    QCOMPARE (logFrequencies (nullptr, 2400000000LL, 0).satName, QStringLiteral ("QO-100"));
    QCOMPARE (logFrequencies (nullptr, 2400500000LL, 0).satName, QStringLiteral ("QO-100"));
    QCOMPARE (logFrequencies (nullptr, 2400500001LL, 0).freqRx, 0LL);
    QCOMPARE (logFrequencies (nullptr, 10489499999LL, 0).freqRx, 0LL);
    // QSO normali: niente campi satellite. La radio a 432 senza offset resta 70cm: per il programma e' 432
    // (serve la coppia in split libero o l'offset del transverter)
    for (qint64 dial : {14074000LL, 144174000LL, 432174000LL, 432040000LL, 2320174000LL, 10368174000LL})
      {
        auto const n = logFrequencies (nullptr, dial, 1200);
        QCOMPARE (n.freq, dial + 1200);
        QCOMPARE (n.freqRx, 0LL);
        QVERIFY (n.satName.isEmpty ());
      }
    QCOMPARE (logFrequencies (nullptr, 0, 1500).freqRx, 0LL);
    // RS-44 invertente: salita = somma - (dial + audio)
    auto const rs = byId ("rs44");
    auto d = logFrequencies (&rs, 435640000LL, 1500);
    QCOMPARE (d.freq, 581605000LL - 435641500LL);
    QCOMPARE (d.freqRx, 435641500LL);
    QCOMPARE (d.satName, QStringLiteral ("RS-44"));
    // 160 m Asia: FREQ_RX si', satellite no
    auto const asia = byId ("160asia");
    auto e = logFrequencies (&asia, 1908000LL, 1000);
    QCOMPARE (e.freq, 1841000LL);
    QCOMPARE (e.freqRx, 1909000LL);
    QVERIFY (e.satName.isEmpty ());
    // coppia personale con valore impossibile: QSO normale, niente salita negativa nel log
    auto const inv = custom (Kind::Inverting, 435000000LL, 100000000LL, 0, 0, {});
    auto f = logFrequencies (&inv, 435000000LL, 1500);
    QCOMPARE (f.freq, 435001500LL);
    QCOMPARE (f.freqRx, 0LL);
  }

  // voce 443 (16/12, idea di PA1HD): FREQ_RX con l'audio RX, FREQ con l'audio TX
  Q_SLOT void log_frequencies_rx_audio ()
  {
    auto const qo = byId ("qo100-ft8");
    // coppia attiva, RX 1200 e TX 1500 (Hold Tx Freq)
    auto a = logFrequencies (&qo, 10489540000LL, 1500, 1200);
    QCOMPARE (a.freq, 2400041500LL);
    QCOMPARE (a.freqRx, 10489541200LL);
    QCOMPARE (a.satName, QStringLiteral ("QO-100"));
    // coppia spenta, dial sulla discesa
    auto b = logFrequencies (nullptr, 10489540000LL, 1500, 1200);
    QCOMPARE (b.freq, 2400041500LL);
    QCOMPARE (b.freqRx, 10489541200LL);
    // coppia spenta, dial sulla salita: discesa = dial + audio RX + 8089,5 MHz
    auto c = logFrequencies (nullptr, 2400040000LL, 1500, 1200);
    QCOMPARE (c.freq, 2400041500LL);
    QCOMPARE (c.freqRx, 10489541200LL);
    // RS-44 invertente: la discesa e' dove si riceve (dial + audio RX), la salita resta dall'audio TX
    auto const rs = byId ("rs44");
    auto d = logFrequencies (&rs, 435640000LL, 1500, 900);
    QCOMPARE (d.freq, 581605000LL - 435641500LL);
    QCOMPARE (d.freqRx, 435640900LL);
    // 160 m Asia
    auto const asia = byId ("160asia");
    QCOMPARE (logFrequencies (&asia, 1908000LL, 1000, 2000).freqRx, 1910000LL);
    QCOMPARE (logFrequencies (&asia, 1908000LL, 1000, 2000).freq, 1841000LL);
    // audio RX sconosciuto (-1, slot della Multi Answer) = come prima, audio TX
    QCOMPARE (logFrequencies (&qo, 10489540000LL, 1500, -1).freqRx, 10489541500LL);
    QCOMPARE (logFrequencies (nullptr, 2400040000LL, 1500, -1).freqRx, 10489541500LL);
    // audio RX uguale al TX: identico alla chiamata di prima
    auto const same = logFrequencies (nullptr, 10489540000LL, 1500, 1500);
    auto const old = logFrequencies (nullptr, 10489540000LL, 1500);
    QCOMPARE (same.freq, old.freq);
    QCOMPARE (same.freqRx, old.freqRx);
    // QSO normali: l'audio RX non aggiunge campi satellite
    auto const n = logFrequencies (nullptr, 14074000LL, 1500, 1200);
    QCOMPARE (n.freq, 14075500LL);
    QCOMPARE (n.freqRx, 0LL);
    // coppia personale impossibile: resta QSO normale anche con l'audio RX
    auto const inv = custom (Kind::Inverting, 435000000LL, 100000000LL, 0, 0, {});
    QCOMPARE (logFrequencies (&inv, 435000000LL, 1500, 1200).freqRx, 0LL);
  }

  // IC8TEM-Claude (22/12, voce 553, DK5EW: «RX FT8 QRG 144.174 - logging 144.176.2. Better allways log 144.174»)
  Q_SLOT void log_dial_frequency_option ()
  {
    // opzione spenta (di serie): come prima, dial + audio TX
    QCOMPARE (dialOnly (logFrequencies (nullptr, 144174000LL, 2200), 144174000LL, false).freq, 144176200LL);
    // opzione accesa: la dial RX, 144,174 (ADIF, UDP e log in rete partono tutti da qui)
    auto const n = dialOnly (logFrequencies (nullptr, 144174000LL, 2200, 1500), 144174000LL, true);
    QCOMPARE (n.freq, 144174000LL);
    QCOMPARE (n.freqRx, 0LL);
    QVERIFY (n.satName.isEmpty ());
    QCOMPARE (dialOnly (logFrequencies (nullptr, 14074000LL, 1200), 14074000LL, true).freq, 14074000LL);
    // satellite e crossband: FREQ resta la salita (LoTW), anche con l'opzione accesa
    auto const qo = byId ("qo100-ft8");
    auto s = dialOnly (logFrequencies (&qo, 10489540000LL, 1500), 10489540000LL, true);
    QCOMPARE (s.freq, 2400041500LL);
    QCOMPARE (s.freqRx, 10489541500LL);
    QCOMPARE (dialOnly (logFrequencies (nullptr, 2400040000LL, 1500), 2400040000LL, true).freq, 2400041500LL);
    auto const asia = byId ("160asia");
    QCOMPARE (dialOnly (logFrequencies (&asia, 1908000LL, 1000), 1908000LL, true).freq, 1841000LL);
    // senza dial (radio non collegata): niente FREQ inventata
    QCOMPARE (dialOnly (logFrequencies (nullptr, 0, 1500), 0, true).freq, 1500LL);
  }

  // voce 660 (IV3DXW): SAT_MODE dalle due frequenze del QSO, con le sigle dell'elenco della finestra Log QSO (quelle di eQSL)
  Q_SLOT void satellite_mode ()
  {
    for (auto const& p : builtIn ())
      {
        auto const f = logFrequencies (&p, p.rxDial, 1500);
        QCOMPARE (nbm::satmode::code (f.freq, f.freqRx),
                  p.satName == "RS-44" ? QString {"VU"} : p.satName == "QO-100" ? QString {"SX"} : QString {});
      }
    qint64 const m15 = 21200000LL, m10 = 29450000LL, m2 = 145950000LL, cm70 = 435100000LL, cm23 = 1269000000LL,
      cm13 = 2400040000LL, cm3 = 10489540000LL;
    struct {qint64 up; qint64 down; char const * code;} const pairs[] {
      {m2, cm70, "VU"}, {cm70, m2, "UV"}, {m2, cm13, "VS"}, {cm70, cm13, "US"}, {cm23, cm70, "LU"}, {cm23, cm13, "LS"},
      {cm23, cm3, "LX"}, {cm13, cm3, "SX"}, {m2, m10, "A"}, {m15, m10, "K"}, {m15, m2, "T"}};
    for (auto const& p : pairs) QCOMPARE (nbm::satmode::code (p.up, p.down), QString::fromLatin1 (p.code));
    // coppie di bande senza sigla, stessa banda, frequenze mancanti
    for (auto const& p : {qMakePair (cm3, cm13), qMakePair (m2, m2), qMakePair (14074000LL, 14074000LL), qMakePair (0LL, cm70),
                          qMakePair (m2, 0LL), qMakePair (-1LL, -1LL)})
      QVERIFY (nbm::satmode::code (p.first, p.second).isEmpty ());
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
