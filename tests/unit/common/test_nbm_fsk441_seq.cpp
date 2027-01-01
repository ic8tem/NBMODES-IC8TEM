// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 10, proposte FSK441 1-4): messaggi IARU, rapporto dai ping e auto-sequenza FSK441 come
// MSHV, provati con righe finte (nessun decoder, nessuna radio, nessuna trasmissione).
#include "widgets/NbmFsk441Seq.hpp"
#include "widgets/NbmJt6mLevel.hpp"
#include "widgets/NbmFsk441Rx.hpp"

#include <QSettings>
#include <QTemporaryDir>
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

  // IC8TEM-Claude (10/12, voce 148): JT6M. La durata e' la larghezza del ping di MSHV (colonna 2, in secondi; prima
  // letta come 0 e il rapporto restava «26»); la forza sulla scala dei dB di MSHV, soglie 5/11/15 del suo rapporto FSK441
  void reportJt6m ()
  {
    QCOMPARE (report (14160, 32, Scale::Jt6m), QStringLiteral ("39"));  // ALL.TXT di MSHV 10/12 20:06:30, 14.16 s 32 dB
    QCOMPARE (report (3990, 13, Scale::Jt6m), QStringLiteral ("28"));   // pezzo da 3.99 s a 13 dB
    QCOMPARE (report (0, 18, Scale::Jt6m), QStringLiteral ("26"));   // senza durata resta 26 (il difetto della voce 146)
    QCOMPARE (report (1, 18, Scale::Jt6m), QStringLiteral ("29"));   // anche un ping brevissimo misurato conta
    QCOMPARE (report (1, 18), QStringLiteral ("28"));         // la stessa riga sulla scala FSK441
    QCOMPARE (report (300, 2, Scale::Jt6m), QStringLiteral ("26"));
    QCOMPARE (report (300, 5, Scale::Jt6m), QStringLiteral ("27"));
    QCOMPARE (report (300, 10, Scale::Jt6m), QStringLiteral ("27"));
    QCOMPARE (report (300, 11, Scale::Jt6m), QStringLiteral ("28"));
    QCOMPARE (report (300, 14, Scale::Jt6m), QStringLiteral ("28"));
    QCOMPARE (report (300, 15, Scale::Jt6m), QStringLiteral ("29"));
    QCOMPARE (report (300, 20, Scale::Jt6m), QStringLiteral ("29"));
    QCOMPARE (report (300, 20), QStringLiteral ("28"));         // con le soglie FSK441 il 9 non arrivava mai
    QCOMPARE (report (6000, 12, Scale::Jt6m), QStringLiteral ("38"));
    QCOMPARE (report (300, -99, Scale::Jt6m), QStringLiteral ("26"));  // forza non misurata
    QCOMPARE (messages (kMy, QStringLiteral ("IV3KKW"), report (400, 16, Scale::Jt6m)).tx[2], QStringLiteral ("IV3KKW IC8TEM 29"));
  }

  // IC8TEM-Claude (10/12, voce 148, IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»). MSKMS: rapporti che
  // MSHV stesso scrive in colonna 4 (banco nbm_ms_txgen_prova, ping di 0.6 e 0.8 s: 580 ms 0 dB -> 36, 640 ms 8 dB ->
  // 37, 640 ms 20 dB -> 39, uguali col guadagno dell'audio da 0.1 a 30)
  void reportMskms ()
  {
    QCOMPARE (scaleFor (QStringLiteral ("MSKMS")), Scale::Mskms);
    QCOMPARE (report (580, 0, Scale::Mskms), QStringLiteral ("36"));
    QCOMPARE (report (640, 8, Scale::Mskms), QStringLiteral ("37"));
    QCOMPARE (report (640, 20, Scale::Mskms), QStringLiteral ("39"));
    QCOMPARE (report (640, 20), QStringLiteral ("28"));          // con la scala FSK441 sarebbe stato 28
    QCOMPARE (report (499, 20, Scale::Mskms), QStringLiteral ("29"));
    QCOMPARE (report (1000, 20, Scale::Mskms), QStringLiteral ("49"));
    QCOMPARE (report (5000, 20, Scale::Mskms), QStringLiteral ("59"));
    QCOMPARE (report (0, 20, Scale::Mskms), QStringLiteral ("26"));   // senza durata misurata
    QCOMPARE (cleanTx (QStringLiteral ("IV3KKW IC8TEM +02"), QStringLiteral ("MSKMS")), QStringLiteral ("IV3KKW IC8TEM +02"));
    QCOMPARE (adifMode (QStringLiteral ("MSKMS")), QStringLiteral ("MSK144"));
  }

  // ISCAT: dB = segnale mediato del decoder ISCAT di MSHV (colonna 2), indipendente dal livello; durata = tempo
  // analizzato (colonna 10). Banco nbm_ms_gen ISCAT-B, rumore 300: ampiezza 300 -> -7 dB, 1000 -> -3/-2, 3000 -> -1/0,
  // 10000 -> +1/+2
  void reportIscat ()
  {
    QCOMPARE (scaleFor (QStringLiteral ("ISCAT-B")), Scale::Iscat);
    QCOMPARE (scaleFor (QStringLiteral ("ISCAT-A")), Scale::Iscat);
    QCOMPARE (scaleFor (QStringLiteral ("FSK441")), Scale::Fsk441);
    QCOMPARE (scaleFor (QStringLiteral ("JT6M")), Scale::Jt6m);
    QCOMPARE (report (1100, -7, Scale::Iscat), QStringLiteral ("26"));
    QCOMPARE (report (2200, -3, Scale::Iscat), QStringLiteral ("27"));
    QCOMPARE (report (4500, 0, Scale::Iscat), QStringLiteral ("28"));
    QCOMPARE (report (14500, 2, Scale::Iscat), QStringLiteral ("39"));
    QCOMPARE (report (14500, 2), QStringLiteral ("36"));          // con la scala FSK441 sarebbe stato 36
    QCOMPARE (report (0, 2, Scale::Iscat), QStringLiteral ("26"));
    // geniscat: 0-9 A-Z spazio / . ? -; il resto andava in aria come spazio
    QCOMPARE (cleanTx (QStringLiteral ("iv3kkw ic8tem +02"), QStringLiteral ("ISCAT-B")), QStringLiteral ("IV3KKW IC8TEM 02"));
    QCOMPARE (cleanTx (QStringLiteral ("CQ IC8TEM/P JN70-1?"), QStringLiteral ("ISCAT-A")), QStringLiteral ("CQ IC8TEM/P JN70-1?"));
    QCOMPARE (cleanTx (QStringLiteral ("A,B#C$"), QStringLiteral ("ISCAT-B")), QStringLiteral ("A B C"));
    QCOMPARE (cleanTx (QStringLiteral ("A,B#C$-"), QStringLiteral ("JT6M")), QStringLiteral ("A,B#C$"));
    QCOMPARE (cleanTx (QStringLiteral ("A-B"), QStringLiteral ("FSK441")), QStringLiteral ("A-B"));
    QCOMPARE (adifMode (QStringLiteral ("ISCAT-B")), QStringLiteral ("ISCAT"));
    QCOMPARE (adifMode (QStringLiteral ("JT6M")), QStringLiteral ("JT6M"));
    QCOMPARE (adifMode (QStringLiteral ("FSK441")), QStringLiteral ("FSK441"));
  }

  // IC8TEM-Claude (10/12, voce 148): livello fisso dell'audio JT6M prima di decoder6m (NbmJt6mLevel.hpp). Il rumore si
  // misura nei blocchi piu' bassi: un ping forte in mezzo non cambia il guadagno
  void jt6mLevel ()
  {
    std::vector<int> x (11025 * 15);
    unsigned r = 12345;
    for (auto & v : x)
      {
        r = r * 1103515245u + 12345u;
        v = int ((r >> 16) % 601) - 300;   // rumore uniforme +-300, RMS circa 173
      }
    std::vector<int> y = x;
    for (size_t i = 11025 * 5; i < size_t (11025 * 6); ++i) y[i] += (i % 10 < 5 ? 20000 : -20000);   // ping di 1 s
    double const n = nbm::jt6m::noiseRms (x);
    QVERIFY (n > 150 && n < 200);
    QVERIFY (std::abs (nbm::jt6m::noiseRms (y) - n) < 0.05 * n);
    nbm::jt6m::normalize (y);
    double const m = nbm::jt6m::noiseRms (y);
    QVERIFY (std::abs (m - nbm::jt6m::kNoiseTarget) < 0.01 * nbm::jt6m::kNoiseTarget);
    std::vector<int> mezzo = x;
    std::fill (mezzo.begin (), mezzo.begin () + long (mezzo.size () / 2), 0);   // primo mezzo periodo senza audio
    QVERIFY (std::abs (nbm::jt6m::noiseRms (mezzo) - n) < 0.05 * n);
    std::vector<int> corto (1000, 50), muto (11025 * 15, 0);
    QCOMPARE (nbm::jt6m::normalize (corto), 1.0);   // troppo corto: invariato
    QCOMPARE (nbm::jt6m::normalize (muto), 1.0);    // muto: invariato
    QCOMPARE (corto[0], 50);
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

  // voce 899: una riga (N) guida la sequenza solo se e' intera e coi due nominativi giusti
  void wholeLineForMe ()
  {
    for (auto s : {"IC8TEM OH5K 26", "IC8TEM OH5K 26 26 IC8TEM OH5K 26 26 IC8T", "EM OH5K R27 IC8TEM OH5K R27 IC",
                   "IC8TEM OH5K IC8TEM OH5K", "OH5K IC8TEM OH5K IC8", "26 IC8TEM OH5K R26 IC8TEM", "IC8TEM OH5K RRR",
                   "OH5K RRRR IC8TEM OH5K RRR", "IC8TEM OH5K 73", "Q IC8TEM OH5K 26 Z?", "IC8TEM/P OH5K 26"})
      QVERIFY2 (wholeForMe (s, kMy, kHis), s);
    for (auto s : {"", "RRR", "73", "R26 R26", "IC8TEM OH5K", "IC8TEM OH5K 2", "OH5K 26 IC8TEM", "IC8TEM OH5K I",
                   "IC8TEM K1ABC 26", "IC8TEM OH5K 26 IC8TEM K1ABC", "IC8TEM OH5K 26 36", "IC8TEM OH5K 26 IC8TEM OH5K 36",
                   "IC8TEM OH5K 26 IC8TEM OH5K R26", "IC8TEM QZ OH5K 26", "IC8TEM OH5K QZ 26", "IC8TEN OH5K 26",
                   "IC8TEM OH5X 26", "OH5K IC8TEM 26", "CQ OH5K OH5K", "K1ABC OH5K 26", "IC8TEM OH5K 26 K1ABC"})
      QVERIFY2 (!wholeForMe (s, kMy, kHis), s);
    QVERIFY (!wholeForMe ("IC8TEM OH5K 26", kMy, {}));      // chiamo CQ: il DX non c'e' ancora
    QVERIFY (!wholeForMe ("IC8TEM OH5K JN70", kMy, kHis));
    QVERIFY (wholeForMe ("IC8TEM OH5K JN70", kMy, kHis, MacroGrid));
  }

  void freshPeriodOnly ()
  {
    int const t = 12 * 3600;
    QVERIFY (freshPeriod (120000, t + 31, 30));
    QVERIFY (freshPeriod (120000, t + 59, 30));
    QVERIFY (!freshPeriod (120000, t + 60, 30));
    QVERIFY (!freshPeriod (120000, t + 31, 15));
    QVERIFY (freshPeriod (235930, 5, 30));      // a cavallo della mezzanotte
    QVERIFY (!freshPeriod (120000, t - 10, 30));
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

  // IC8TEM-Claude (11/12, voce 148, IC8TEM: «per i modi MSKMS JT6M ISCAT JTMS prendi da MSHV il sistema delle
  // macro»): macro di serie di MSHV (hvmakros.cpp), espansione come DecodeMacros di MSHV, sequenza coi loro messaggi
  void macroDefaultsAsMshv ()
  {
    QCOMPARE (defaultMacrosA (0, MacroReport), (QStringList {"%T %M", "%T %M %R %R", "%T %M R%R R%R", "RRRR RRRR %M",
                                                             "73 %M", "CQ %M", "CQ %QRG %M"}));
    QCOMPARE (defaultMacrosA (1, MacroReport).value (2), QStringLiteral ("R%R"));
    QCOMPARE (defaultMacrosA (2, MacroReport).value (3), QStringLiteral ("RRR"));
    QCOMPARE (defaultMacrosA (0, MacroGrid).value (2), QStringLiteral ("%T %M RR %G4"));
    QCOMPARE (defaultMacrosA (1, MacroGrid).value (2), QStringLiteral ("RR %G4"));
    QCOMPARE (defaultMacrosA (2, MacroContest).value (1), QStringLiteral ("%T %M %R %N %G6"));
    QCOMPARE (defaultMacrosB ().value (3), QStringLiteral ("%T %M RR73"));
    QVERIFY (macroGroupA (QStringLiteral ("JTMS")));
    QVERIFY (macroGroupA (QStringLiteral ("ISCAT-B")));
    QVERIFY (!macroGroupA (QStringLiteral ("MSKMS")));
    // senza impostazioni: Regione 1, rapporto, RSQ 599, numero 1, QRG dalla radio
    auto const m = loadMacros (nullptr);
    QCOMPARE (m.a, defaultMacrosA (0, MacroReport));
    QCOMPARE (m.b, defaultMacrosB ());
    QCOMPARE (m.rsq, QStringLiteral ("599"));
    QCOMPARE (m.serial, 1);
    QVERIFY (m.qrg.isEmpty ());
  }

  void macroExpand ()
  {
    MacroFields f;
    f.myCall = kMy;
    f.hisCall = QStringLiteral ("lz2hv/p");
    f.report = QStringLiteral ("27");
    f.myGrid = QStringLiteral ("JN70CN");
    f.qrg = QStringLiteral ("370");
    f.serial = QStringLiteral ("001");
    QCOMPARE (expandMacro (QStringLiteral ("%T %M %R %R"), f), QStringLiteral ("LZ2HV/P IC8TEM 27 27"));
    QCOMPARE (expandMacro (QStringLiteral ("%T %M R%R R%R"), f), QStringLiteral ("LZ2HV/P IC8TEM R27 R27"));
    QCOMPARE (expandMacro (QStringLiteral ("RRRR RRRR %M"), f), QStringLiteral ("RRRR RRRR IC8TEM"));
    QCOMPARE (expandMacro (QStringLiteral ("CQ %QRG %M"), f), QStringLiteral ("CQ 370 IC8TEM"));
    QCOMPARE (expandMacro (QStringLiteral ("%T %M %G4"), f), QStringLiteral ("LZ2HV/P IC8TEM JN70"));
    QCOMPARE (expandMacro (QStringLiteral ("%T %M %R %N %G6"), f), QStringLiteral ("LZ2HV/P IC8TEM 27 001 JN70CN"));
    // suffissi come DetectCallSufix di MSHV
    QCOMPARE (expandMacro (QStringLiteral ("%O %SO %H %SH"), f), QStringLiteral ("TEM 8TEM HV/P 2HV/P"));
    f.hisCall = QStringLiteral ("OE/LZ2HV");
    QCOMPARE (expandMacro (QStringLiteral ("%H"), f), QStringLiteral ("HV"));
    // gruppo B: %G6 tagliato a 4 come MSHV
    f.grid6 = false;
    QCOMPARE (expandMacro (QStringLiteral ("%G6"), f), QStringLiteral ("JN70"));
    // senza corrispondente le macro col suo nominativo restano vuote, le altre no
    f.hisCall.clear ();
    QVERIFY (expandMacro (QStringLiteral ("%T %M"), f).isEmpty ());
    QVERIFY (expandMacro (QStringLiteral ("%SH"), f).isEmpty ());
    QCOMPARE (expandMacro (QStringLiteral ("CQ %M"), f), QStringLiteral ("CQ IC8TEM"));
    auto const tx = messagesFromMacros (defaultMacrosA (0, MacroReport), f);
    QVERIFY (tx.tx[1].isEmpty ());
    QCOMPARE (tx.tx[4], QStringLiteral ("RRRR RRRR IC8TEM"));
    QCOMPARE (tx.tx[7], QStringLiteral ("CQ 370 IC8TEM"));
  }

  void macroFieldsByKind ()
  {
    Macros m;
    m.a = defaultMacrosA (0, MacroContest);
    m.b = defaultMacrosB ();
    m.kind = MacroContest;
    m.rsq = QStringLiteral ("559");
    m.serial = 7;
    auto f = macroFields (m, QStringLiteral ("FSK441"), kMy, kHis, QStringLiteral ("JN70CN"), QStringLiteral ("27"),
                          144370000);
    QCOMPARE (f.report, QStringLiteral ("559"));   // RSQ al posto del rapporto dai ping
    QCOMPARE (f.serial, QStringLiteral ("007"));
    QCOMPARE (f.qrg, QStringLiteral ("370"));       // dalle cifre dei kHz della radio
    QCOMPARE (messagesFromMacros (m.a, f).tx[2], QStringLiteral ("OH5K IC8TEM 559 007 JN70CN"));
    // MSKMS (gruppo B): sempre il rapporto dai ping, niente RSQ
    f = macroFields (m, QStringLiteral ("MSKMS"), kMy, kHis, QStringLiteral ("JN70CN"), QStringLiteral ("27"), 0);
    QCOMPARE (f.report, QStringLiteral ("27"));
    QVERIFY (f.qrg.isEmpty ());
    QVERIFY (!f.grid6);
    m.qrg = QStringLiteral ("215");
    QCOMPARE (macroFields (m, QStringLiteral ("JT6M"), kMy, kHis, {}, {}, 50230000).qrg, QStringLiteral ("215"));
    QVERIFY (scaleFor (QStringLiteral ("JTMS")) == Scale::Mskms);
    QCOMPARE (exchangeFor (m, QStringLiteral ("ISCAT-A")), int (MacroContest));
    QCOMPARE (exchangeFor (m, QStringLiteral ("MSKMS")), int (MacroReport));   // JTMS: rapporto con le soglie di MSHV
    QCOMPARE (cleanTx (QStringLiteral ("K1ABC IC8TEM +26"), QStringLiteral ("JTMS")), QStringLiteral ("K1ABC IC8TEM 26"));
  }

  // QSO con le macro di serie della Regione 1 (rapporto doppio, RRRR RRRR, 73 col nominativo)
  void macroRegion1QsoFollows ()
  {
    auto s = next (6, QStringLiteral ("IC8TEM OH5K IC8TEM OH5K"), kMy, {});
    QCOMPARE (s.ntx, 2);
    s = next (2, QStringLiteral ("IC8TEM OH5K R27 R27"), kMy, kHis);
    QCOMPARE (s.ntx, 4);
    s = next (4, QStringLiteral ("73 OH5K 73 OH5K"), kMy, kHis);
    QVERIFY (s.log);
    QVERIFY (s.stopTx);
    s = next (3, QStringLiteral ("RRRR RRRR OH5K"), kMy, kHis);
    QCOMPARE (s.ntx, 5);
    QVERIFY (s.log);
  }

  // macro col locatore: il locatore fa da rapporto, «RR <locatore>» da R+rapporto
  void macroGridQsoFollows ()
  {
    auto s = next (1, QStringLiteral ("IC8TEM OH5K KP20"), kMy, kHis, MacroGrid);
    QCOMPARE (s.ntx, 3);
    QVERIFY (s.reportRcvd.isEmpty ());              // un locatore non e' un rapporto per il log
    s = next (2, QStringLiteral ("IC8TEM OH5K RR KP20"), kMy, kHis, MacroGrid);
    QCOMPARE (s.ntx, 4);
    s = next (2, QStringLiteral ("RR KP20 RR KP20"), kMy, kHis, MacroGrid);   // Regioni 2 e 3: «RR %G4» senza nominativi
    QCOMPARE (s.ntx, 4);
    s = next (6, QStringLiteral ("IC8TEM OH5K KP20"), kMy, {}, MacroGrid);
    QCOMPARE (s.ntx, 3);
    QCOMPARE (s.hisCall, QStringLiteral ("OH5K"));
    // un CQ col locatore non e' una risposta; RR73 non e' un locatore
    s = next (1, QStringLiteral ("CQ OH5K KP20"), kMy, kHis, MacroGrid);
    QCOMPARE (s.ntx, 0);
    QVERIFY (parse (QStringLiteral ("IC8TEM OH5K RR73"), kMy, kHis, MacroGrid).grid.isEmpty ());
    // revisione: senza le macro del locatore (gruppo B di MSKMS: Tx1 «%T %M %G4») il locatore della chiamata non e'
    // un rapporto: alla chiamata si risponde col rapporto (Tx2), non con R+rapporto
    s = next (6, QStringLiteral ("IC8TEM OH5K KP20"), kMy, {});
    QCOMPARE (s.ntx, 2);
    s = next (1, QStringLiteral ("IC8TEM OH5K KP20"), kMy, kHis);
    QCOMPARE (s.ntx, 2);
    // nominativi speciali con la forma di un locatore (DL75AB) restano nominativi
    auto const r = parse (QStringLiteral ("IC8TEM DL75AB JN58"), kMy, QStringLiteral ("DL75AB"), MacroGrid);
    QVERIFY (r.hasHis);
    QCOMPARE (r.grid, QStringLiteral ("JN58"));
  }

  // macro dei contest: RSQ a 3 cifre e numero progressivo
  void macroContestQsoFollows ()
  {
    auto s = next (1, QStringLiteral ("IC8TEM OH5K 559 012 KP20AB"), kMy, kHis, MacroContest);
    QCOMPARE (s.ntx, 3);
    QCOMPARE (s.reportRcvd, QStringLiteral ("559"));
    s = next (2, QStringLiteral ("IC8TEM OH5K R559 012 KP20AB"), kMy, kHis, MacroContest);
    QCOMPARE (s.ntx, 4);
    QCOMPARE (s.reportRcvd, QStringLiteral ("559"));
    // «CQ 155 OH5K»: 155 e' la QRG, non un RSQ
    QVERIFY (parse (QStringLiteral ("CQ 155 OH5K"), kMy, {}, MacroContest).report.isEmpty ());
    // revisione: senza il tipo contest tre cifre (rumore che incolla «26» e «6») non sono un RSQ
    QVERIFY (parse (QStringLiteral ("IC8TEM OH5K 266"), kMy, kHis).report.isEmpty ());
  }

  // macro di serie di MSKMS (gruppo B): RR73 vale RRR + 73
  void macroMskmsRr73 ()
  {
    auto s = next (3, QStringLiteral ("IC8TEM OH5K RR73"), kMy, kHis);
    QCOMPARE (s.ntx, 5);
    QVERIFY (s.log);
    s = next (4, QStringLiteral ("IC8TEM OH5K RR73"), kMy, kHis);
    QVERIFY (s.log);
    QVERIFY (s.stopTx);
    s = next (4, QStringLiteral ("IC8TEM OH5K 73"), kMy, kHis);
    QVERIFY (s.stopTx);
  }

  // IC8TEM-Claude (11/12, revisione 1.9.0): a ogni riga MS decodificata le macro vengono dalla cache; l'ini si
  // rilegge solo dopo saveMacros (finestra Macro MS, numero progressivo) o invalidateMacrosCache
  void macroCacheFollowsSave ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QSettings ini {dir.filePath (QStringLiteral ("m.ini")), QSettings::IniFormat};
    invalidateMacrosCache ();
    QCOMPARE (cachedMacros (&ini).kind, int (MacroReport));
    // scritta a mano (non da saveMacros): la cache resta quella di prima, come voluto
    ini.setValue (QStringLiteral ("NBM/MsMacros/Kind"), int (MacroGrid));
    QCOMPARE (cachedMacros (&ini).kind, int (MacroReport));
    invalidateMacrosCache ();
    QCOMPARE (cachedMacros (&ini).kind, int (MacroGrid));
    // saveMacros svuota la cache: numero progressivo dopo un QSO registrato
    auto m = loadMacros (&ini);
    m.kind = MacroContest;
    m.serial = 12;
    saveMacros (&ini, m);
    QCOMPARE (cachedMacros (&ini).kind, int (MacroContest));
    QCOMPARE (cachedMacros (&ini).serial, 12);
    // altre impostazioni (o nessuna): si rilegge
    QCOMPARE (cachedMacros (nullptr).kind, int (MacroReport));
    QCOMPARE (cachedMacros (&ini).serial, 12);
    // RSQ e QRG fuori regola con le regex static: come prima
    ini.setValue (QStringLiteral ("NBM/MsMacros/Rsq"), QStringLiteral ("609"));
    ini.setValue (QStringLiteral ("NBM/MsMacros/Qrg"), QStringLiteral ("37"));
    QCOMPARE (loadMacros (&ini).rsq, QStringLiteral ("599"));
    QVERIFY (loadMacros (&ini).qrg.isEmpty ());
    ini.setValue (QStringLiteral ("NBM/MsMacros/Rsq"), QStringLiteral ("579"));
    ini.setValue (QStringLiteral ("NBM/MsMacros/Qrg"), QStringLiteral ("370"));
    QCOMPARE (loadMacros (&ini).rsq, QStringLiteral ("579"));
    QCOMPARE (loadMacros (&ini).qrg, QStringLiteral ("370"));
    invalidateMacrosCache ();
  }
};

// IC8TEM-Claude (11/12, voce 178): proposte FSK441 5, 7, 8, 9, 14, 15, 17 e difetto del periodo al cambio banda
class TestNbmFsk441Voce178 : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cwIdOnlyAfter73 ()   // proposta 5
  {
    QVERIFY (endsQso (QStringLiteral ("73")));
    QVERIFY (endsQso (QStringLiteral ("TNX 73")));
    QVERIFY (!endsQso (QStringLiteral ("RRR")));
    QVERIFY (!endsQso (QStringLiteral ("OH5K IC8TEM R27")));
    QVERIFY (!endsQso (QStringLiteral ("CQ 73 IC8TEM")));
    QVERIFY (!endsQso (QStringLiteral ("OH5K IC8TEM 273")));   // a parola intera
  }

  void cqQsy ()   // proposta 7
  {
    QCOMPARE (cqQsyKHz (QStringLiteral ("CQ 375 OH5K CQ 375 OH5K")), 375);
    QCOMPARE (cqQsyKHz (QStringLiteral ("CQ OH5K")), -1);
    QCOMPARE (cqQsyKHz (QStringLiteral ("CQ 375")), -1);          // pezzo di riga senza nominativo
    QCOMPARE (cqQsyKHz (QStringLiteral ("OH5K IC8TEM 26")), -1);
    QCOMPARE (qsyDialHz (144360000, 375), qint64 (144375000));
    QCOMPARE (qsyDialHz (50260000, 230), qint64 (50230000));
    QCOMPARE (qsyDialHz (144360000, 1000), qint64 (0));
    QCOMPARE (randomDialHz (144360000, true), qint64 (144370000));
    QCOMPARE (randomDialHz (144360200, true), qint64 (144370000));
    QCOMPARE (randomDialHz (144370000, false), qint64 (144360000));
    QCOMPARE (randomDialHz (144380000, true), qint64 (0));      // frequenza dell'operatore: resta
    QCOMPARE (randomDialHz (50260000, true), qint64 (0));
    QCOMPARE (randomDialHz (144370000, true), qint64 (0));      // gia' li'
  }

  void spotOnlyReliableCalls ()   // proposta 14
  {
    QCOMPARE (spot (QStringLiteral ("CQ OH5K KP30"), kMy).call, QStringLiteral ("OH5K"));
    QCOMPARE (spot (QStringLiteral ("CQ OH5K KP30"), kMy).grid, QStringLiteral ("KP30"));
    QCOMPARE (spot (QStringLiteral ("CQ 375 OH5K"), kMy).call, QStringLiteral ("OH5K"));
    QCOMPARE (spot (QStringLiteral ("G4XYZ OH5K 27"), kMy).call, QStringLiteral ("OH5K"));
    QCOMPARE (spot (QStringLiteral ("IC8TEM OH5K R26"), kMy).call, QStringLiteral ("OH5K"));
    QCOMPARE (spot (QStringLiteral ("Q1IC8TEM CQ OH5K CQ OH5K C"), kMy).call, QStringLiteral ("OH5K"));   // ripetuto
    QVERIFY (spot (QStringLiteral ("Q1IC8TEM CQ OH5K X3"), kMy).call.isEmpty ());   // una copia in mezzo al rumore
    QVERIFY (spot (QStringLiteral ("OH5K IC8TEM"), kMy).call.isEmpty ());           // trasmetto io
    QVERIFY (spot (QStringLiteral ("CQ IC8TEM CQ IC8TEM"), kMy).call.isEmpty ());   // mai me stesso
    QVERIFY (spot (QStringLiteral ("RRR RRR"), kMy).call.isEmpty ());
    QVERIFY (spot (QStringLiteral ("73"), kMy).call.isEmpty ());
  }

  void kstSkedParse ()   // proposta 17
  {
    auto k = parseKstSked (QStringLiteral ("sked 144.370 FSK441 1st?"), 144360000);
    QVERIFY (k.ok);
    QCOMPARE (k.dialHz, qint64 (144370000));
    QCOMPARE (k.mode, QStringLiteral ("FSK441"));
    QCOMPARE (k.myFirst, 0);   // lui 1st, io 2nd
    k = parseKstSked (QStringLiteral ("pse sked 375 fsk u 1st"), 144360000);
    QVERIFY (k.ok);
    QCOMPARE (k.dialHz, qint64 (144375000));
    QCOMPARE (k.myFirst, 1);
    k = parseKstSked (QStringLiteral ("QRV FSK441 144370 I go 2nd"), 0);
    QVERIFY (k.ok);
    QCOMPARE (k.dialHz, qint64 (144370000));
    QCOMPARE (k.myFirst, 1);
    k = parseKstSked (QStringLiteral ("sked? 144 370 441"), 144360000);
    QVERIFY (k.ok);
    QCOMPARE (k.dialHz, qint64 (144370000));
    QCOMPARE (k.mode, QStringLiteral ("FSK441"));   // «441» e' il modo, non i kHz
    QCOMPARE (k.myFirst, -1);
    QVERIFY (!parseKstSked (QStringLiteral ("tnx QSO 73"), 144360000).ok);
    QVERIFY (!parseKstSked (QStringLiteral ("sked?"), 144360000).ok);   // niente frequenza, modo o periodo
    QCOMPARE (kstQrvText (QStringLiteral ("FSK441"), 144370000, true), QStringLiteral ("QRV FSK441 144.370 1st"));
    QCOMPARE (kstQrvText (QStringLiteral ("FSK441"), 144370000, false), QStringLiteral ("QRV FSK441 144.370 2nd"));
    QCOMPARE (kstTnxText (QStringLiteral ("FSK441")), QStringLiteral ("TNX QSO FSK441 73"));
  }

  void periodAfterBandButton ()   // difetto della voce 110: tasti di banda
  {
    using nbm::fsk441rx::PeriodPolicy;
    PeriodPolicy p;
    p.setSaved ("2m", 15);   // l'operatore ha scelto 15 s su 2 m
    p.setSaved ("6m", 30);   // e 30 s su 6 m
    QCOMPARE (p.enter ("2m"), 15);
    // tasto 6 m: la casella passa al periodo MSK144 di 6 m (15) mentre la frequenza e' ancora su 2 m
    QCOMPARE (p.onValue (15, "2m", false), 15);
    // la frequenza arriva su 6 m: prima restava 15 (il ripristino MSK144 a 15 non cambia il valore), ora 30
    QCOMPARE (p.onBand ("6m"), 30);
    // il ripristino MSK144 dopo 750 ms (15) torna al periodo FSK441 di 6 m
    QCOMPARE (p.onValue (15, "6m", false), 30);
    // e la prima scelta dell'operatore su 6 m vale (prima band_ era rimasto 2 m e la scelta si perdeva)
    QCOMPARE (p.onValue (15, "6m", true), 15);
    QCOMPARE (p.saved ("6m"), 15);
    QCOMPARE (p.saved ("2m"), 15);
    p.leave ();
    QCOMPARE (p.onBand ("2m"), 0);   // fuori da FSK441 non si tocca niente
  }

  void skedLocksPeriodAndEnds ()   // proposta 8
  {
    using nbm::fsk441rx::SkedPolicy;
    SkedPolicy s;
    QVERIFY (!s.active ());
    QCOMPARE (s.lockTxFirst (false), false);   // senza sked la casella e' libera
    s.start (true, 1000, 60);
    QVERIFY (s.active ());
    QCOMPARE (s.lockTxFirst (false), true);    // durante lo sked resta 1st
    QCOMPARE (s.minutesLeft (1000), 60);
    QCOMPARE (s.minutesLeft (1000 + 59 * 60000 + 1), 1);
    QVERIFY (!s.expired (1000 + 60 * 60000 - 1));
    QVERIFY (s.expired (1000 + 60 * 60000));
    QCOMPARE (s.minutesLeft (1000 + 61 * 60000), 0);
    s.stop ();
    QVERIFY (!s.expired (1000 + 61 * 60000));
    s.start (false, 0, 0);   // minuti non validi: quelli di serie
    QCOMPARE (s.minutes (), nbm::fsk441rx::kSkedMinDefault);
  }

  void pingKindAndWindow ()   // proposte 9 e 15
  {
    QVERIFY (!nbm::fsk441rx::longPing (240));
    QVERIFY (nbm::fsk441rx::longPing (1000));
    auto const w = nbm::fsk441rx::dfWindow (nbm::fsk441rx::kDfTolMax);
    QCOMPARE (w.lowHz, 482);
    QCOMPARE (w.highHz, 2605);
    QCOMPARE (nbm::fsk441rx::kCenterHz, 1544);
  }
};

int main (int argc, char ** argv)
{
  QCoreApplication app {argc, argv};
  int rc = 0;
  {
    TestNbmFsk441Seq t;
    rc |= QTest::qExec (&t, argc, argv);
  }
  {
    TestNbmFsk441Voce178 t;
    rc |= QTest::qExec (&t, argc, argv);
  }
  return rc;
}

#include "test_nbm_fsk441_seq.moc"
