// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voci 250-255, da JTDX 2.2.160 rc9): DX non decodificato per N periodi, pausa se il DX lavora
// un altro, CQ direzionali non per me (widgets/NbmJtdxSeq.hpp), filtro RX della radio (253), STATE (255), AGC per banda (256), QSY (260)
#include <QtTest>
#include "widgets/NbmJtdxSeq.hpp"
#include "Transceiver/NbmRigPassband.hpp"
#include "logbook/NbmAdifState.hpp"
#include "Audio/NbmTciAgc.hpp"
#include "widgets/NbmQsyMsg.hpp"
#include "widgets/NbmTwoNonStd.hpp"
#include "widgets/NbmPskMap.hpp"
#include "Transceiver/NbmTciOptions.hpp"
#include <cmath>
#include <vector>

namespace
{
  QString baseOf (QString const& c)
  {
    auto const parts = c.split ('/');
    QString best;
    for (auto const& p : parts) if (p.size () > best.size ()) best = p;
    return best;
  }
  constexpr double T = 15.;           // FT8
  constexpr qint64 P = 15000;         // un periodo in ms
}

class TestNbmJtdxRc9 : public QObject
{
  Q_OBJECT
private slots:
  void sender ()
  {
    using nbm::jtdxseq::sender;
    QCOMPARE (sender ("CQ K1ABC FN42"), QString {"K1ABC"});
    QCOMPARE (sender ("CQ W1AW FN31"), QString {"W1AW"});
    QCOMPARE (sender ("CQ DX K1ABC FN42"), QString {"K1ABC"});
    QCOMPARE (sender ("CQ NA IC8TEM JN70"), QString {"IC8TEM"});
    QCOMPARE (sender ("CQ 145 K1ABC FN42"), QString {"K1ABC"});
    QCOMPARE (sender ("W9XYZ K1ABC -10"), QString {"K1ABC"});
    QCOMPARE (sender ("<PA3XYZ/P> K1ABC RR73"), QString {"K1ABC"});
    QCOMPARE (sender ("W9XYZ <K1ABC/P> R-10"), QString {"K1ABC/P"});
    QCOMPARE (sender ("TNX"), QString {});
    QCOMPARE (sender ("K1ABC RR73; W9XYZ KH7Z -10"), QString {"KH7Z"});   // Fox (le < > gia' tolte da message ())
  }

  void notDecodedStopsAfterN ()
  {
    using namespace nbm::jtdxseq;
    HeardContext c;
    c.maxPeriods = 3; c.txEnabled = true; c.autoSeq = true; c.mode = "FT8"; c.ntx = 2; c.dx = "K1ABC";
    HeardState s;
    qint64 t = 1000000;
    QString const tx {"K1ABC IC8TEM -10"};
    QVERIFY (!onTxStartHeard (c, tx, t, T, s));             // prima TX: non si giudica
    t += 2 * P; QVERIFY (!onTxStartHeard (c, tx, t, T, s));  // 1 periodo senza di lui
    t += 2 * P; QVERIFY (!onTxStartHeard (c, tx, t, T, s));  // 2
    noteDecode (s, "W9XYZ K1ABC -12", "K1ABC", baseOf, t + 5000);   // sentito mentre lavora un altro
    t += 2 * P; QVERIFY (!onTxStartHeard (c, tx, t, T, s));  // conto da capo
    QCOMPARE (s.missed, 0);
    t += 2 * P; QVERIFY (!onTxStartHeard (c, tx, t, T, s));  // 1
    t += 2 * P; QVERIFY (!onTxStartHeard (c, tx, t, T, s));  // 2
    t += 2 * P; QVERIFY (onTxStartHeard (c, tx, t, T, s));   // 3: TX fermata
    QCOMPARE (s.missed, 0);
  }

  void notDecodedLateLineCountsNextWindow ()
  {
    // una riga della fase tardiva arriva dopo l'inizio della TX: vale per la finestra dopo, mai una fermata in piu'
    using namespace nbm::jtdxseq;
    HeardContext c;
    c.maxPeriods = 1; c.txEnabled = true; c.autoSeq = true; c.mode = "FT8"; c.ntx = 3; c.dx = "K1ABC";
    HeardState s;
    qint64 t = 1000000;
    QString const tx {"K1ABC IC8TEM R-10"};
    QVERIFY (!onTxStartHeard (c, tx, t, T, s));
    noteDecode (s, "IC8TEM K1ABC -10", "K1ABC", baseOf, t + 2000);   // tardiva del periodo prima
    t += 2 * P; QVERIFY (!onTxStartHeard (c, tx, t, T, s));
  }

  void notDecodedNotApplicable ()
  {
    using namespace nbm::jtdxseq;
    HeardContext c;
    c.maxPeriods = 1; c.txEnabled = true; c.autoSeq = true; c.mode = "FT8"; c.ntx = 2; c.dx = "K1ABC";
    HeardState s;
    qint64 t = 1000000;
    auto twice = [&] (HeardContext const& cc, QString const& m) {
        s = HeardState {};
        bool a = onTxStartHeard (cc, m, t, T, s);
        bool b = onTxStartHeard (cc, m, t + 2 * P, T, s);
        bool d = onTxStartHeard (cc, m, t + 4 * P, T, s);   // N vale almeno 2 (revisione 11/12)
        return a || b || d;
      };
    QVERIFY (twice (c, "K1ABC IC8TEM -10"));
    // N = 1 vale 2: dopo due TX senza il DX non si ferma ancora
    s = HeardState {};
    QVERIFY (!onTxStartHeard (c, "K1ABC IC8TEM -10", t, T, s));
    QVERIFY (!onTxStartHeard (c, "K1ABC IC8TEM -10", t + 2 * P, T, s));
    auto off = c; off.maxPeriods = 0; QVERIFY (!twice (off, "K1ABC IC8TEM -10"));
    auto ma = c; ma.multiAnswer = true; QVERIFY (!twice (ma, "K1ABC IC8TEM -10"));
    auto cq = c; cq.ntx = 6; QVERIFY (!twice (cq, "CQ IC8TEM JN70"));
    auto msk = c; msk.mode = "MSK144"; QVERIFY (!twice (msk, "K1ABC IC8TEM -10"));
    auto arm = c; arm.callArmCalling = true; QVERIFY (!twice (arm, "K1ABC IC8TEM -10"));
    auto nodx = c; nodx.dx.clear (); QVERIFY (!twice (nodx, "K1ABC IC8TEM -10"));
    // pausa lunga fra due TX: si riparte da capo
    s = HeardState {};
    QVERIFY (!onTxStartHeard (c, "K1ABC IC8TEM -10", t, T, s));
    QVERIFY (!onTxStartHeard (c, "K1ABC IC8TEM -10", t + 10 * P, T, s));
  }

  void busyHoldAndResume ()
  {
    using namespace nbm::jtdxseq;
    BusyState s;
    qint64 t = 1000000;
    auto hold = [&] (int ntx, qint64 now) {
        return holdTx (s, true, "K1ABC", ntx, true, true, false, false, "FT8", now, T);
      };
    noteBusy (s, "CQ K1ABC FN42", "K1ABC", "IC8TEM", baseOf, t);
    QVERIFY (!hold (1, t + 1000));
    noteBusy (s, "W9XYZ K1ABC -10", "K1ABC", "IC8TEM", baseOf, t + P);     // lavora W9XYZ
    QVERIFY (hold (1, t + P + 1000));
    QVERIFY (hold (2, t + P + 1000));
    QVERIFY (!hold (3, t + P + 1000));                                     // dal Tx3 il QSO con me e' avviato
    QCOMPARE (s.other, QString {"W9XYZ"});
    QVERIFY (!holdTx (s, false, "K1ABC", 1, true, true, false, false, "FT8", t + P + 1000, T));   // spento
    QVERIFY (!holdTx (s, true, "K1ABC", 1, true, true, true, false, "FT8", t + P + 1000, T));     // Multi Answer
    QVERIFY (!holdTx (s, true, "G4XYZ", 1, true, true, false, false, "FT8", t + P + 1000, T));    // altro DX
    noteBusy (s, "W9XYZ K1ABC RR73", "K1ABC", "IC8TEM", baseOf, t + 3 * P); // ha chiuso
    QVERIFY (!hold (1, t + 3 * P + 1000));
    noteBusy (s, "W9XYZ K1ABC R-05", "K1ABC", "IC8TEM", baseOf, t + 5 * P);
    QVERIFY (hold (2, t + 5 * P + 1000));
    QVERIFY (!hold (2, t + 9 * P + 1000));                                // 4 periodi senza sentirlo con l'altro
    noteBusy (s, "IC8TEM K1ABC -11", "K1ABC", "IC8TEM", baseOf, t + 6 * P); // risponde a me
    QVERIFY (!hold (2, t + 6 * P + 1000));
    noteBusy (s, "W9XYZ <K1ABC/P> -10", "K1ABC", "IC8TEM", baseOf, t + 7 * P); // portatile, fra < >
    QVERIFY (hold (1, t + 7 * P + 1000));
    noteBusy (s, "W9XYZ K1ABC -10", "", "IC8TEM", baseOf, t + 8 * P);        // DX Call vuota
    QVERIFY (!hold (1, t + 8 * P + 1000));
  }

  // IC8TEM-Claude (11/12, revisione 1.9.0): DX a slot multipli (Multi Answer di MSHV): l'SMSG «A RR73; B <DX> -nn»
  // non mette in pausa (prima la riga di chiusura faceva risultare il DX occupato proprio con A)
  void busyMultiSlotSmsg ()
  {
    using namespace nbm::jtdxseq;
    BusyState s;
    qint64 t = 1000000;
    auto hold = [&] (qint64 now) {return holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", now, T);};
    noteBusy (s, "K1AA RR73; W9BB K1ABC -12", "K1ABC", "IC8TEM", baseOf, t, "120000");
    QVERIFY (!hold (t + 1000));
    QVERIFY (multiSlot (s, t + 1000, T));
    noteBusy (s, "K1AA RR73; W9BB <K1ABC> -12", "K1ABC", "IC8TEM", baseOf, t + 2 * P, "120030");   // con le < >
    QVERIFY (!hold (t + 2 * P + 1000));
    // periodo dopo con una riga sola: e' sempre un DX a slot, niente pausa per kMultiSlotPeriods periodi
    noteBusy (s, "W9BB K1ABC R-05", "K1ABC", "IC8TEM", baseOf, t + 4 * P, "120100");
    QVERIFY (!hold (t + 4 * P + 1000));
    // senza periodo (chiave sconosciuta) l'SMSG basta lo stesso
    BusyState u;
    noteBusy (u, "K1AA RR73; W9BB K1ABC -12", "K1ABC", "IC8TEM", baseOf, t);
    QVERIFY (!holdTx (u, true, "K1ABC", 1, true, true, false, false, "FT8", t + 1000, T));
    // passati kMultiSlotPeriods periodi senza segni di slot multipli la pausa torna
    qint64 const later = t + 2 * P + kMultiSlotPeriods * P + 1000;
    noteBusy (s, "W9BB K1ABC -10", "K1ABC", "IC8TEM", baseOf, later, "120500");
    QVERIFY (hold (later + 1000));
  }

  // due righe del DX a stazioni diverse nello stesso periodo, in tutti e due gli ordini
  void busyMultiSlotSamePeriod ()
  {
    using namespace nbm::jtdxseq;
    qint64 t = 1000000;
    {
      BusyState s;   // prima la chiusura, poi il rapporto all'altro
      noteBusy (s, "K1AA K1ABC RR73", "K1ABC", "IC8TEM", baseOf, t, "120000");
      noteBusy (s, "W9BB K1ABC -12", "K1ABC", "IC8TEM", baseOf, t + 200, "120000");
      QVERIFY (!holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", t + 1000, T));
      QVERIFY (multiSlot (s, t + 1000, T));
      noteBusy (s, "W7CC K1ABC -08", "K1ABC", "IC8TEM", baseOf, t + 2 * P, "120030");
      QVERIFY (!holdTx (s, true, "K1ABC", 2, true, true, false, false, "FT8", t + 2 * P + 1000, T));
    }
    {
      BusyState s;   // prima il rapporto all'altro (pausa), poi la chiusura: niente pausa
      noteBusy (s, "W9BB K1ABC -12", "K1ABC", "IC8TEM", baseOf, t, "120000");
      QVERIFY (holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", t + 100, T));
      noteBusy (s, "K1AA K1ABC RR73", "K1ABC", "IC8TEM", baseOf, t + 200, "120000");
      QVERIFY (!holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", t + 1000, T));
      QVERIFY (multiSlot (s, t + 1000, T));
    }
    {
      BusyState s;   // due rapporti a stazioni diverse
      noteBusy (s, "W9BB K1ABC -12", "K1ABC", "IC8TEM", baseOf, t, "120000");
      noteBusy (s, "K1AA K1ABC -07", "K1ABC", "IC8TEM", baseOf, t + 200, "120000");
      QVERIFY (!holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", t + 1000, T));
    }
    {
      BusyState s;   // la stessa riga due volte (normale e tardiva): un solo destinatario, pausa
      noteBusy (s, "W9BB K1ABC -12", "K1ABC", "IC8TEM", baseOf, t, "120000");
      noteBusy (s, "W9BB K1ABC -12", "K1ABC", "IC8TEM", baseOf, t + 3000, "120000");
      QVERIFY (holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", t + 4000, T));
      QVERIFY (!multiSlot (s, t + 4000, T));
    }
    {
      BusyState s;   // periodi diversi: QSO uno alla volta, la pausa resta
      noteBusy (s, "K1AA K1ABC RR73", "K1ABC", "IC8TEM", baseOf, t, "120000");
      noteBusy (s, "W9BB K1ABC -12", "K1ABC", "IC8TEM", baseOf, t + 2 * P, "120030");
      QVERIFY (holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", t + 2 * P + 1000, T));
    }
  }

  // una riga tardiva di un periodo gia' superato non riaccende «DX occupato» dopo il suo RR73
  void busyStaleLateLine ()
  {
    using namespace nbm::jtdxseq;
    BusyState s;
    qint64 t = 1000000;
    noteBusy (s, "W9BB K1ABC -10", "K1ABC", "IC8TEM", baseOf, t, "120000");
    QVERIFY (holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", t + 1000, T));
    noteBusy (s, "W9BB K1ABC RR73", "K1ABC", "IC8TEM", baseOf, t + 2 * P, "120030");
    QVERIFY (!holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", t + 2 * P + 1000, T));
    noteBusy (s, "Y1YY K1ABC -10", "K1ABC", "IC8TEM", baseOf, t + 2 * P + 3000, "120000");   // tardiva di N-2
    QVERIFY (!holdTx (s, true, "K1ABC", 1, true, true, false, false, "FT8", t + 3 * P, T));
    QVERIFY (!multiSlot (s, t + 3 * P, T));   // non conta neanche come secondo destinatario
    // a cavallo della mezzanotte
    QVERIFY (periodOlder (periodSeconds ("235945"), periodSeconds ("000000")));
    QVERIFY (!periodOlder (periodSeconds ("000000"), periodSeconds ("235945")));
    QVERIFY (!periodOlder (periodSeconds ("120000"), periodSeconds ("120000")));
    QVERIFY (!periodOlder (periodSeconds ("abc"), periodSeconds ("120000")));
    QCOMPARE (periodSeconds ("1200"), 12 * 3600);
  }

  // voce 250: gli RR73 (Tx4, anche quelli in piu' della voce 237) senza il DX decodificato non fermano la TX
  void notDecodedSkipsRr73 ()
  {
    using namespace nbm::jtdxseq;
    HeardContext c;
    c.maxPeriods = 2; c.txEnabled = true; c.autoSeq = true; c.mode = "FT8"; c.ntx = 4; c.dx = "K1ABC";
    HeardState s;
    qint64 t = 1000000;
    QString const tx {"K1ABC IC8TEM RR73"};
    for (int i = 0; i < 6; ++i) QVERIFY (!onTxStartHeard (c, tx, t + i * 2 * P, T, s));
    QCOMPARE (s.missed, 0);
  }

  void directedCq ()
  {
    using nbm::jtdxseq::directedCqNotForMe;
    QVERIFY (!directedCqNotForMe ("CQ K1ABC FN42", "EU", "NA"));
    QVERIFY (directedCqNotForMe ("CQ NA K1ABC FN42", "EU", "NA"));
    QVERIFY (!directedCqNotForMe ("CQ EU K1ABC FN42", "EU", "NA"));
    QVERIFY (directedCqNotForMe ("CQ DX DL1ABC JO62", "EU", "EU"));
    QVERIFY (!directedCqNotForMe ("CQ DX K1ABC FN42", "EU", "NA"));
    QVERIFY (directedCqNotForMe ("CQ 145 DL1ABC JO62", "EU", "EU"));
    QVERIFY (!directedCqNotForMe ("CQ POTA K1ABC FN42", "EU", "NA"));
    QVERIFY (!directedCqNotForMe ("CQ TEST K1ABC FN42", "EU", "NA"));
    QVERIFY (!directedCqNotForMe ("CQ NA K1ABC FN42", "", "NA"));         // il mio continente non si sa
    QVERIFY (!directedCqNotForMe ("CQ DX K1ABC FN42", "NA", ""));
    QVERIFY (!directedCqNotForMe ("K1ABC IC8TEM -10", "EU", "NA"));
  }

  void rigPassband ()   // voce 253
  {
    using nbm::rigpassband::clamp;
    int a = 200, b = 4000;
    clamp (a, b, 100, 2500);                 // filtro SSB 2,4 kHz
    QCOMPARE (a, 200); QCOMPARE (b, 2600);
    a = 200; b = 4000;
    clamp (a, b, 0, 0);                      // non si sa: come prima
    QCOMPARE (a, 200); QCOMPARE (b, 4000);
    a = 200; b = 4000;
    clamp (a, b, 1400, 1600);                // filtro CW 200 Hz: resterebbero meno di 500 Hz, non si tocca
    QCOMPARE (a, 200); QCOMPARE (b, 4000);
    a = 200; b = 4000;
    clamp (a, b, 300, 5000);                 // filtro piu' largo della cascata: niente da cambiare
    QCOMPARE (a, 200); QCOMPARE (b, 4000);
    a = 500; b = 3000;
    clamp (a, b, 1000, 2800);
    QCOMPARE (a, 900); QCOMPARE (b, 2900);
    nbm::rigpassband::set (100, 50);         // valori strani: si azzera
    QCOMPARE (int (nbm::rigpassband::highHz), 0);
    nbm::rigpassband::set (-2800, -100);     // LSB: non si usa
    QCOMPARE (int (nbm::rigpassband::highHz), 0);
    nbm::rigpassband::set (100, 3100);
    QCOMPARE (int (nbm::rigpassband::lowHz), 100);
    QCOMPARE (int (nbm::rigpassband::highHz), 3100);
    nbm::rigpassband::clear ();
  }

  void adifUsState ()   // voce 255
  {
    QByteArray const rec {"<call:5>K1ABC <gridsquare:4>FN42"};
    QCOMPARE (nbm::adifWithUsState (rec, "K", "MA"), QByteArray {"<call:5>K1ABC <gridsquare:4>FN42 <state:2>MA"});
    QCOMPARE (nbm::adifWithUsState (rec, "KL", "AK"), QByteArray {rec + " <state:2>AK"});
    QCOMPARE (nbm::adifWithUsState (rec, "I", "MA"), rec);          // non USA
    QCOMPARE (nbm::adifWithUsState (rec, "K", "KS-MO"), rec);       // quadrato a cavallo: non si sa
    QCOMPARE (nbm::adifWithUsState (rec, "K", "**"), rec);
    QCOMPARE (nbm::adifWithUsState (rec, "K", ""), rec);
    QByteArray const rtty {"<call:5>K1ABC <STATE:2>CT"};
    QCOMPARE (nbm::adifWithUsState (rtty, "K", "MA"), rtty);        // gia' scritto dal contest
  }

  void agcBandMemory ()   // voce 256
  {
    using namespace nbm::tciagc;
    BandMemory m;
    QVERIFY (!switchBand (m, "20m", true, false, 10, -10, 30));    // prima banda: niente da rimettere
    QVERIFY (!switchBand (m, "40m", true, false, 14, -10, 30));    // 20m = 14, 40m mai vista
    auto v = switchBand (m, "20m", true, false, 5, -10, 30);       // 40m = 5, torna il 14 dei 20m
    QVERIFY (v && *v == 14);
    v = switchBand (m, "40m", true, false, 14, -10, 30);
    QVERIFY (v && *v == 5);
    QVERIFY (!switchBand (m, "40m", true, false, 5, -10, 30));     // stessa banda
    QVERIFY (!switchBand (m, "20m", true, true, 5, -10, 30));      // a mano: NBMODES non tocca
    m = BandMemory {};
    switchBand (m, "6m", true, false, 0, -10, 50);
    switchBand (m, "2m", true, false, 40, -10, 50);                  // 6m lasciata a 40
    v = switchBand (m, "6m", true, false, 0, -10, 30);             // limiti cambiati: si resta dentro
    QVERIFY (v && *v == 30);
    QVERIFY (!switchBand (m, "2m", false, false, 0, -10, 30));     // guadagno non ancora letto
  }

  void qsyMessage ()   // voce 260
  {
    using nbm::qsymsg::compose;
    QCOMPARE (compose (14080., "FT4"), QString {"QSY 14080 FT4"});
    QCOMPARE (compose (7056., "ft8"), QString {"QSY 7056 FT8"});
    QCOMPARE (compose (14080., ""), QString {"QSY 14080"});
    QCOMPARE (compose (144174., "FT8"), QString {"QSY 144174"});      // il modo non ci sta: via
    QCOMPARE (compose (50313.5, ""), QString {"QSY 50313.5"});
    QCOMPARE (compose (10368100.5, "FT8"), QString {"QSY 10368101"});  // 13 caratteri: decimali via
    QCOMPARE (compose (0., "FT8"), QString {});
  }

  void twoNonStd ()   // voce 261, regola di MSHV (noQSO 0..7)
  {
    using nbm::twononstd::plan;
    struct C {char const* my; char const* his; int kind; char const* tx1; char const* rpt; char const* end;};
    C const cases[] = {
      {"YW18FIFA", "LZ2020HV", 7, "<LZ2020HV> YW18FIFA", "<LZ2020HV> <YW18FIFA>", "LZ2020HV <YW18FIFA>"},
      {"IC8TEM/P", "IK0NHT/QRP", 2, "<IK0NHT/QRP> IC8TEM/P", "<IK0NHT/QRP> IC8TEM", "IK0NHT/QRP <IC8TEM/P>"},
      {"IC8TEM/P", "YW18FIFA", 1, "<YW18FIFA> IC8TEM/P", "<YW18FIFA> IC8TEM", "YW18FIFA <IC8TEM/P>"},
      {"YW18FIFA", "IK0NHT/P", 3, "<IK0NHT/P> YW18FIFA", "IK0NHT <YW18FIFA>", "<IK0NHT/P> YW18FIFA"},
      {"LZ2HV/MM", "IC8TEM/P", 4, "<IC8TEM/P> LZ2HV/MM", "IC8TEM <LZ2HV/MM>", "<IC8TEM/P> LZ2HV/MM"},
      {"YW18FIFA", "LZ2HV/MM", 5, "<LZ2HV/MM> YW18FIFA", "LZ2HV <YW18FIFA>", "LZ2HV/MM <YW18FIFA>"},
      {"LZ2HV/MM", "YW18FIFA", 6, "<YW18FIFA> LZ2HV/MM", "<YW18FIFA> LZ2HV", "YW18FIFA <LZ2HV/MM>"},
      {"OE/IC8TEM", "EA8/IK0NHT", 0, "<EA8/IK0NHT> OE/IC8TEM", "<EA8/IK0NHT> IC8TEM", "EA8/IK0NHT <OE/IC8TEM>"},
      {"IC8TEM/P", "IK0NHT/R", 0, "<IK0NHT/R> IC8TEM/P", "<IK0NHT/R> IC8TEM", "IK0NHT/R <IC8TEM/P>"},
    };
    for (auto const& c : cases)
      {
        auto const p = plan (c.my, c.his);
        QVERIFY2 (p.active, c.his);
        QCOMPARE (p.kind, c.kind);
        QCOMPARE (p.tx1, QString {c.tx1});
        QCOMPARE (p.rptCalls, QString {c.rpt});
        QCOMPARE (p.endCalls, QString {c.end});
      }
    // qui basta la regola di WSJT-X (un solo non standard, o due standard compatibili)
    QVERIFY (!plan ("IC8TEM", "IK0NHT").active);
    QVERIFY (!plan ("IC8TEM", "YW18FIFA").active);
    QVERIFY (!plan ("YW18FIFA", "IK0NHT").active);
    QVERIFY (!plan ("IC8TEM/P", "IK0NHT/P").active);
    QVERIFY (!plan ("IC8TEM", "").active);
    QVERIFY (plan ("ic8tem/p", "yw18fifa").active);
    // limite del protocollo (revisione): caso 7 con una barra, il rapporto con due hash non si codifica; la forma resta
    // quella di MSHV, il QSO si ferma al rapporto come prima
    QCOMPARE (plan ("YW18FIFA/P", "LZ2020HV").kind, 7);
    QCOMPARE (plan ("YW18FIFA/P", "LZ2020HV").rptCalls, QString {"<LZ2020HV> <YW18FIFA/P>"});
  }

  void pskMap ()   // voce 262
  {
    using nbm::pskmap::url;
    QCOMPARE (url ("ic8tem", "FT8", 14074000).toString (),
              QString {"https://pskreporter.info/pskmap.html?preset&callsign=IC8TEM&txrx=tx&mode=FT8&band=14000000-14350000&timerange=900"});
    // fuori banda: tutte le bande; senza modo: tutti i modi
    QCOMPARE (url ("IC8TEM/P", "", 0).toString (),
              QString {"https://pskreporter.info/pskmap.html?preset&callsign=IC8TEM/P&txrx=tx&timerange=900"});
    QCOMPARE (url ("IC8TEM", "MSK144", 50280000).toString (),
              QString {"https://pskreporter.info/pskmap.html?preset&callsign=IC8TEM&txrx=tx&mode=MSK144&band=50000000-54000000&timerange=900"});
    QVERIFY (url ("  ", "FT8", 14074000).isEmpty ());
  }

  void tciAudio12k ()   // audio TCI a 12000 Hz (JTDX rc8)
  {
    using namespace nbm::tciopt;
    QCOMPARE (factorFor (12000u), 4u);
    QCOMPARE (factorFor (48000u), 1u);
    QCOMPARE (factorFor (24000u), 0u);
    QCOMPARE (factorFor (0u), 0u);
    // un tono a 1500 Hz generato a 48000 e tenuto un campione su 4 e' lo stesso tono campionato a 12000
    double const twoPi = 2. * M_PI;
    std::vector<float> w48 (4 * 600);
    for (std::size_t i = 0; i < w48.size (); ++i) w48[i] = float (std::sin (twoPi * 1500. * i / 48000.));
    std::vector<float> out (2 * 600);
    decimate (w48.data (), 600, 4u, 2u, out.data ());
    for (int i = 0; i < 600; ++i)
      {
        float const expected = float (std::sin (twoPi * 1500. * i / 12000.));
        QVERIFY (std::fabs (out[2 * i] - expected) < 1e-5f);
        QCOMPARE (out[2 * i + 1], out[2 * i]);   // due canali uguali
      }
    std::vector<float> mono (600);
    decimate (w48.data (), 600, 1u, 1u, mono.data ());   // 48000: copia
    QCOMPARE (mono[17], w48[17]);
  }

  // revisione della sessione generale (12/12): togliendo la spunta l'SDR deve tornare a 48000
  void tciAudio12kBackTo48k ()
  {
    using namespace nbm::tciopt;
    std::atomic<bool> sent {false};
    QCOMPARE (rateOnStart (sent, false), 0u);        // mai usata: nessun comando nuovo
    QCOMPARE (rateOnStop (sent, true), 0u);
    QCOMPARE (rateOnStart (sent, true), 12000u);     // opzione accesa
    QVERIFY (sent.load ());
    QCOMPARE (rateOnStop (sent, true), 48000u);            // chiusura normale: l'SDR torna a 48000
    QVERIFY (!sent.load ());
    QCOMPARE (rateOnStart (sent, false), 0u);        // poi, opzione spenta: niente da riportare
    // chiusura brusca: NBM/TciAudio12kSent rimasta vera, opzione tolta -> al primo avvio 48000, poi piu' niente
    std::atomic<bool> fromSettings {true};
    QCOMPARE (rateOnStart (fromSettings, false), 48000u);
    QVERIFY (!fromSettings.load ());
    QCOMPARE (rateOnStart (fromSettings, false), 0u);
    QCOMPARE (rateOnStop (fromSettings, true), 0u);
    // opzione accesa a ogni avvio: 12000 ogni volta (l'SDR puo' essere stato riportato a 48000 da un altro)
    std::atomic<bool> on {false};
    QCOMPARE (rateOnStart (on, true), 12000u);
    QCOMPARE (rateOnStart (on, true), 12000u);
    // revisione 2: Impostazioni riaperte dopo rateOnStop (la chiave salvata e' ancora vera): nessun 48000
    bool loaded = false;
    std::atomic<bool> s2 {false};
    QVERIFY (loadSentOnce (loaded, s2, true, false));            // avvio con l'opzione accesa
    QCOMPARE (rateOnStart (s2, true), 12000u);
    QCOMPARE (rateOnStop (s2, true), 48000u);                    // chiusura della radio
    QVERIFY (!loadSentOnce (loaded, s2, false, true));           // Impostazioni riaperte (o Annulla), spunta tolta
    QVERIFY (!s2.load ());
    QCOMPARE (rateOnStart (s2, false), 0u);                      // riapertura della radio: niente
    // revisione 2: audio TCI non avviato (TCI solo per il CAT) e chiusura: nessun comando, il segno resta
    std::atomic<bool> catOnly {true};
    QCOMPARE (rateOnStop (catOnly, false), 0u);
    QVERIFY (catOnly.load ());
    QCOMPARE (rateOnStart (catOnly, false), 48000u);             // primo avvio vero dell'audio, spunta spenta
  }
};

QTEST_GUILESS_MAIN (TestNbmJtdxRc9)
#include "test_nbm_jtdx_rc9.moc"
