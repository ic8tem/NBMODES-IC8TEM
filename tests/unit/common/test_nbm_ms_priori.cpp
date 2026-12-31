// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 23 = #12): riconoscitore MS a priori. Righe MSK144 e FSK441 vere e false (nominativi
// di fantasia), pezzi di testo completati nell'ordine delle fonti (QSO, PSKReporter, CALL3), gate appreso con un
// orologio finto, salvataggio dei pesi. Niente decoder, rete o finestre.
#include "widgets/NbmMsPriori.hpp"

#include <QtTest>

using namespace nbm;

namespace
{
  MsPrioriInput line (QString const& mode, QString const& msg, int snr = 3, char src = 'W', QString const& utc = "120000")
  {
    MsPrioriInput in;
    in.mode = mode;
    in.message = msg;
    in.snr = snr;
    in.source = src;
    in.utc = utc;
    return in;
  }

  void setup (MsPrioriCore& c)
  {
    c.setMyCall ("IC8TEM");
    c.setQsoCalls ({"IK2XYZ"});
    c.setPskActive ({"S51QQQ", "9A2RRR"});
    c.setCall3 (std::make_shared<MsCall3Index const> (MsCall3Index::fromText ("// commento\nDL5ABC,JO62,,,\nOK1ABC,JO70\nOK1ABD,JO70\nIK2XYA,JN45\nS51QQQ,JN76\n"
                              "EA8/OH2TTT,IL18\nG4WWW/P,IO91\ndl5abc,JO62\n")));
  }
}

class TestNbmMsPriori : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void words ()
  {
    QCOMPARE (msFamilyOf ("MSK144"), MsFamily::Msk);
    QCOMPARE (msFamilyOf ("FSK441"), MsFamily::Text);
    QCOMPARE (msFamilyOf ("ISCAT-B"), MsFamily::Text);
    QCOMPARE (msFamilyOf ("FT8"), MsFamily::None);
    QVERIFY (msLooksLikeCall ("IC8TEM"));
    QVERIFY (msLooksLikeCall ("9A2RRR"));
    QVERIFY (msLooksLikeCall ("EA8/OH2TTT"));
    QVERIFY (msLooksLikeCall ("<IK2XYZ>"));
    QVERIFY (!msLooksLikeCall ("JO62"));
    QVERIFY (!msLooksLikeCall ("RRR"));
    QCOMPARE (msBaseCall ("EA8/OH2TTT"), QStringLiteral ("OH2TTT"));
    QCOMPARE (msBaseCall ("g4www/p"), QStringLiteral ("G4WWW"));
    for (auto const& w : {"CQ", "26", "R27", "2626", "RRR", "73", "R-03", "+05", "JO62", "JN45AB", "RR73"})
      QVERIFY2 (msKnownWord (w), w);
    QVERIFY (!msKnownWord ("QK9"));
  }

  void call3 ()
  {
    auto const l = msParseCall3 ("// x\nDL5ABC,JO62,,,\nEA8/OH2TTT,IL18\n\ndl5abc,JO62\nXYZ,AA00\n");
    QCOMPARE (QSet<QString> (l.begin (), l.end ()), (QSet<QString> {"DL5ABC", "OH2TTT"}));
    auto const x = MsCall3Index::fromCalls ({"ea8/oh2ttt", "DL5ABC", "DL5ABC", "RRR"});
    QCOMPARE (x.size (), 2);
    QVERIFY (x.contains ("OH2TTT"));
    QVERIFY (!x.contains ("OH2TT"));
  }

  void msk144True ()
  {
    MsPrioriCore c;
    setup (c);
    auto const v = c.judge (line ("MSK144", "CQ DL5ABC JO62"), 0);
    QVERIFY (v.judged);
    QVERIFY2 (!v.doubtful, qPrintable (v.reason));
    QCOMPARE (v.tier, MsTier::Call3);
    QVERIFY (v.mark ().isEmpty ());
    // chi chiama me non e' mai grigio, anche se non e' in nessuna fonte
    auto const me = c.judge (line ("MSK144", "IC8TEM K9ZQX R+05", 0), 0);
    QVERIFY2 (!me.doubtful, qPrintable (me.reason));
    QCOMPARE (me.tier, MsTier::Qso);
    // sconosciuto ma forte e letto da tutti e due i motori
    auto const both = c.judge (line ("MSK144", "CQ K9ZQX EN52", 15, 'B'), 0);
    QVERIFY2 (!both.doubtful, qPrintable (both.reason));
  }

  void msk144False ()
  {
    MsPrioriCore c;
    setup (c);
    auto const v = c.judge (line ("MSK144", "K9ZQX OE3PPQ R-03", 0), 0);
    QVERIFY2 (v.doubtful, qPrintable (v.reason));
    QCOMPARE (v.mark (), QStringLiteral ("?"));
    QCOMPARE (v.unknownCalls, (QStringList {"K9ZQX", "OE3PPQ"}));
    // FT8 non e' un modo MS: nessun giudizio
    QVERIFY (!c.judge (line ("FT8", "K9ZQX OE3PPQ R-03"), 0).judged);
  }

  void tierOrder ()
  {
    MsPrioriCore c;
    setup (c);
    QCOMPARE (c.tierOf ("IC8TEM"), MsTier::Qso);
    QCOMPARE (c.tierOf ("IK2XYZ"), MsTier::Qso);
    QCOMPARE (c.tierOf ("S51QQQ"), MsTier::Psk);    // anche in CALL3: PSKReporter viene prima
    QCOMPARE (c.tierOf ("OH2TTT/P"), MsTier::Call3);
    QCOMPARE (c.tierOf ("K9ZQX"), MsTier::None);
    auto const v = c.judge (line ("MSK144", "S51QQQ DL5ABC JN76"), 0);
    QCOMPARE (v.tier, MsTier::Psk);
  }

  void fsk441Fragments ()
  {
    MsPrioriCore c;
    setup (c);
    // ping tagliato col mio nominativo
    auto v = c.judge (line ("FSK441", "C8TEM IK", 1), 0);
    QCOMPARE (v.mark (), QStringLiteral ("?IC8TEM"));
    QVERIFY2 (!v.doubtful, qPrintable (v.reason));
    QCOMPARE (v.guesses.first ().tier, MsTier::Qso);
    // DX del QSO con un carattere sbagliato: vince sul CALL3 (IK2XYA e' a un carattere da IK2XZZ come IK2XYZ? no:
    // IK2XYA ne ha due diversi), e la fonte del QSO viene comunque prima
    v = c.judge (line ("FSK441", "IK2XZZ 26 26"), 0);
    QCOMPARE (v.mark (), QStringLiteral ("?IK2XYZ"));
    // pezzo che sta sia nel DX del QSO sia in CALL3: vince il QSO
    v = c.judge (line ("FSK441", "IK2XY 27"), 0);
    QCOMPARE (v.mark (), QStringLiteral ("?IK2XYZ"));
    // pezzo che sta in un solo nominativo di CALL3
    v = c.judge (line ("FSK441", "DL5AB 26"), 0);
    QCOMPARE (v.mark (), QStringLiteral ("?DL5ABC"));
    QCOMPARE (v.guesses.first ().tier, MsTier::Call3);
    // pezzo di due nominativi di CALL3 ugualmente vicini: nessuna proposta
    QVERIFY (c.complete ("OK1AB").call.isEmpty ());
    // attivo su PSKReporter
    QCOMPARE (c.complete ("9A2RR").call, QStringLiteral ("9A2RRR"));
    // troppo corto per CALL3 (serve almeno 5 caratteri con una cifra)
    QVERIFY (c.complete ("L5AB").call.isEmpty ());
    // banco 8/12: la copia storpiata di un nominativo gia' scritto nella riga va a lui, non a un vicino di CALL3
    // (DL5ABD e' in CALL3 come DL5ABC; «DL5ABD» resta suo, «QL5ABC» e' la copia sbagliata di DL5ABC)
    v = c.judge (line ("FSK441", "DL5ABC 26 QL5ABC 26"), 0);
    QVERIFY2 (v.mark ().isEmpty (), qPrintable (v.mark ()));
    QVERIFY (!v.doubtful);
    // caratteri spuri: separano i pezzi invece di incollarli
    v = c.judge (line ("FSK441", "C8T*EM"), 0);
    QCOMPARE (v.mark (), QStringLiteral ("?IC8TEM"));
    QCOMPARE (v.guesses.first ().fragment, QStringLiteral ("C8T"));
    // nominativo attaccato ad altri caratteri: solo da 5 caratteri e con 2-4 caratteri in piu'
    QCOMPARE (c.complete ("XQDL5ABCZ").call, QStringLiteral ("DL5ABC"));
    QCOMPARE (c.complete ("ZS51QQQZZ").call, QStringLiteral ("S51QQQ"));
    QVERIFY (c.complete ("ZZZZZS51QQQZZ").call.isEmpty ());   // 7 in piu': rumore
    // regola larga solo per QSO/PSKReporter/riga: due caratteri sbagliati ma «2XYZ» di fila
    QCOMPARE (c.complete ("QQ2XYZ").call, QStringLiteral ("IK2XYZ"));
    QCOMPARE (c.complete ("475KC8TEM").call, QStringLiteral ("IC8TEM"));
    QVERIFY (c.complete ("QQ5ABC").call.isEmpty ());   // CALL3 (DL5ABC): troppo largo, nessuna proposta
    // il testo decodificato non cambia: i pezzi vanno solo nel segno
    v = c.judge (line ("FSK441", "DL5AB 26"), 0);
    QCOMPARE (v.guesses.first ().fragment, QStringLiteral ("DL5AB"));
  }

  void fsk441Noise ()
  {
    MsPrioriCore c;
    setup (c);
    auto const v = c.judge (line ("FSK441", "EQT QK 9Z", 1), 0);
    QVERIFY2 (v.doubtful, qPrintable (v.reason));
    QCOMPARE (v.mark (), QStringLiteral ("?"));
    // solo rapporti: plausibile
    QVERIFY (!c.judge (line ("FSK441", "26 26 26", 1), 0).doubtful);
    // nominativo vero completo e rapporto
    QVERIFY (!c.judge (line ("FSK441", "IC8TEM IK2XYZ 26", 1), 0).doubtful);
  }

  // voce 905: righe FSK441 senza niente di riconoscibile, sempre grigie anche coi pesi appresi al massimo
  void fsk441NothingRecognised ()
  {
    QStringList const calls {"IC8TEM", "IK2XYZ/P"};
    for (auto s : {"EQT QK 9Z", "QX 42 ?L", "* !9 ,", "918 K$ ZZ", "W1 QPL"})
      QVERIFY2 (msNothingRecognised (s, calls), s);
    for (auto s : {"QK DL5ABC", "Z R26 Q", "26", "RRR", "K 73", "CQ Q", "?JN70 Q", "Q 8TEM Z", "ZIK2XYZK", "559 Q", "K1ABC/P"})
      QVERIFY2 (!msNothingRecognised (s, calls), s);
    QVERIFY (msNothingRecognised ("Q 8TEM Z"));   // senza QSO il pezzo non dice niente
    QVERIFY (msFskMode ("FSK441") && msFskMode ("fsk315") && !msFskMode ("JT6M") && !msFskMode ("MSK144"));

    MsPrioriCore c;
    setup (c);
    // la stazione ha imparato che le righe a testo sono quasi sempre vere: la costante sale
    MsPrioriGate::Vec const x {{1, 0, 0, 0, 0, 0, 0, 0}};
    for (int i = 0; i < 5000; ++i) c.gate ().learn (MsFamily::Text, x, true);
    QVERIFY (c.gate ().probability (MsFamily::Text, x) > MsPrioriCore::kThreshold);
    auto const v = c.judge (line ("FSK441", "EQT QK 9Z", 25), 0);
    QVERIFY2 (v.doubtful, qPrintable (v.reason));
    QCOMPARE (v.mark (), QStringLiteral ("?"));
    QVERIFY (!c.judge (line ("FSK441", "QK DL5ABC", 25), 0).doubtful);
    QVERIFY (!c.judge (line ("FSK441", "Q 8TEM Z", 25), 0).doubtful);   // pezzo del mio nominativo
    QVERIFY (!c.judge (line ("JT6M", "EQT QK 9Z", 25), 0).doubtful);   // gli altri modi restano ai pesi
  }

  void learning ()
  {
    MsPrioriCore c;
    setup (c);
    auto const w0 = c.gate ().weights (MsFamily::Msk);
    qint64 const t0 = 1000000;
    c.judge (line ("MSK144", "CQ K9ZQX EN52", 0, 'W', "120000"), t0);
    QCOMPARE (c.pendingCount (), 1);
    // stesso periodo: non conferma
    c.judge (line ("MSK144", "CQ K9ZQX EN52", 0, 'M', "120000"), t0 + 500);
    QCOMPARE (c.learnedTrue (), 0);
    // altro periodo entro 10 minuti: le due righe di prima sono vere
    c.judge (line ("MSK144", "IC8TEM K9ZQX R+02", 0, 'W', "120030"), t0 + 30000);
    QCOMPARE (c.learnedTrue (), 2);
    auto const w1 = c.gate ().weights (MsFamily::Msk);
    QVERIFY (w1[0] > w0[0]);   // costante spinta verso «vero»
    // un nominativo che non torna scade dopo 10 minuti come «non confermato»
    c.judge (line ("MSK144", "CQ OE3PPQ JN88", 0, 'W', "120100"), t0 + 60000);
    c.judge (line ("MSK144", "CQ DL5ABC JO62", 5, 'W', "121200"), t0 + 60000 + MsPrioriCore::kConfirmMs + 1);
    QVERIFY (c.learnedFalse () >= 1);
    QCOMPARE (c.gate ().updates (MsFamily::Msk), c.learnedTrue () + c.learnedFalse ());
  }

  void gateBounds ()
  {
    MsPrioriGate g;
    MsPrioriGate::Vec x {{1, 0, 0, 0, 1, 0, 0, 0}};
    for (int i = 0; i < 5000; ++i) g.learn (MsFamily::Text, x, false);
    auto const w = g.weights (MsFamily::Text), w0 = MsPrioriGate::initial (MsFamily::Text);
    for (int i = 0; i < MsPrioriGate::kFeatures; ++i)
      QVERIFY (w[i] >= w0[i] - MsPrioriGate::kSpan - 1e-9 && w[i] <= w0[i] + MsPrioriGate::kSpan + 1e-9);
    QCOMPARE (g.weights (MsFamily::Msk), MsPrioriGate::initial (MsFamily::Msk));   // l'altra famiglia non cambia
  }

  void saveLoad ()
  {
    MsPrioriGate g;
    MsPrioriGate::Vec x {{1, 1, 0, 0, 0, 0.5, 0.2, 1}};
    for (int i = 0; i < 7; ++i) g.learn (MsFamily::Msk, x, i % 2);
    MsPrioriGate h;
    QVERIFY (h.load (g.save ()));
    QCOMPARE (h.updates (MsFamily::Msk), 7);
    for (int i = 0; i < MsPrioriGate::kFeatures; ++i)
      QVERIFY (qAbs (h.weights (MsFamily::Msk)[i] - g.weights (MsFamily::Msk)[i]) < 1e-6);
    MsPrioriGate bad;
    QVERIFY (!bad.load ("niente di valido\nMSK 1 2 3\n"));
    QCOMPARE (bad.weights (MsFamily::Msk), MsPrioriGate::initial (MsFamily::Msk));
  }
};

QTEST_GUILESS_MAIN (TestNbmMsPriori)
#include "test_nbm_ms_priori.moc"
