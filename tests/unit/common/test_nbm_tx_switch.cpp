// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 0): cambio della TX gia' in aria quando la fase tardiva trova la risposta del DX.
// Decisioni pure di widgets/NbmTxSwitch.hpp sui toni VERI dei messaggi (copiati da ft8code/ft4code 3.3.0).
#include <QtTest>
#include <vector>

#include "widgets/NbmTxSwitch.hpp"

using namespace nbm::txswitch;

namespace
{
  // toni come li stampa ft8code (gruppi separati da spazi) / ft4code (con la rampa 0 in testa e in coda)
  std::vector<int> tones (QString s, bool ft4 = false)
  {
    s.remove (' ');
    if (ft4) s = s.mid (1, s.size () - 2);
    std::vector<int> t;
    for (auto c : s) t.push_back (c.digitValue ());
    return t;
  }

  // FT8, ft8code 3.3.0
  QString const kTx1 = "3140652 03224752360520755201056053754 3140652 41161424601106115422764723663 3140652";   // K1ABC IC8TEM JN70
  QString const kTx2 = "3140652 03224752360520755201746253547 3140652 60175706621200635100263715370 3140652";   // K1ABC IC8TEM -05
  QString const kTx3 = "3140652 03224752360520755202746253626 3140652 73501150604621200630456107750 3140652";   // K1ABC IC8TEM R-05
  QString const kTx4 = "3140652 03224752360520755201745542271 3140652 15376747146626576517421055061 3140652";   // K1ABC IC8TEM RR73
  QString const kTx5 = "3140652 03224752360520755201745602352 3140652 67376404660241340056744730774 3140652";   // K1ABC IC8TEM 73
  QString const kCq  = "3140652 00000000110520755201056053543 3140652 57073525501437143405247452221 3140652";   // CQ IC8TEM JN70
  // FT4, ft4code 3.3.0
  QString const k4Tx2 = "0 0132 10022302133323002213321322111 1023 03301113310101300310210331013 2310 22223233223223013121203011213 3201 0";
  QString const k4Tx3 = "0 0132 10022302133323002213321322111 1023 33301113310310331202002232312 2310 00021210333120002103002130323 3201 0";
  QString const k4Tx4 = "0 0132 10022302133323002213321322111 1023 03301332302213203330200200110 2310 02021102112112232323022012312 3201 0";
  QString const k4Cq  = "0 0132 10331123303131002213321322111 1023 01031133310102012000321011302 2310 12110013130013313000222220112 3201 0";
}

class TestNbmTxSwitch : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void layoutMatchesModulator ()
  {
    QCOMPARE (tones (kTx2).size (), size_t (79));
    QCOMPARE (tones (k4Tx2, true).size (), size_t (103));
    // FT8: primo simbolo a 0,5 s, 0,16 s l'uno; FT4: rampa a 0,3 s, primo Costas a 0,348 s
    QCOMPARE (symbolStartS (layout ("FT8"), 0), 0.5);
    QVERIFY (qAbs (symbolStartS (layout ("FT4"), 0) - 0.348) < 1e-9);
    QCOMPARE (symbolAt (layout ("FT8"), 4.70), 26);
    QVERIFY (symbolAt (layout ("FT8"), 0.2) < 0);
  }

  // stesso QSO: i due nominativi (58 bit) sono uguali, il primo simbolo diverso e' il 26 (Tx1->Tx2, Tx2->Tx3) o
  // poco dopo (RR73, 73): prima di 4,4 s il messaggio in aria e' esattamente il nuovo
  void sameQsoSharesTheCallsigns ()
  {
    auto const t1 = tones (kTx1), t2 = tones (kTx2), t3 = tones (kTx3), t4 = tones (kTx4), t5 = tones (kTx5);
    QCOMPARE (firstDiff (t1.data (), t3.data (), 79), 26);
    QCOMPARE (firstDiff (t2.data (), t3.data (), 79), 26);
    QCOMPARE (firstDiff (t2.data (), t4.data (), 79), 29);
    QCOMPARE (firstDiff (t4.data (), t5.data (), 79), 30);
    QVERIFY (qAbs (exactLimitS ("FT8", 26) - 4.42) < 1e-9);
    auto const d = decide ("FT8", t2.data (), t3.data (), 4.3, false);
    QCOMPARE (d.kind, Kind::Exact);
    QCOMPARE (d.wrong, 0);
    QCOMPARE (decide ("FT8", t2.data (), t2.data (), 9.0, false).kind, Kind::Same);
  }

  void crossMessageDiffersFromTheStart ()
  {
    auto const cq = tones (kCq), t2 = tones (kTx2);
    QCOMPARE (firstDiff (cq.data (), t2.data (), 79), 8);
    // a 1 s e' in aria il simbolo 3 (sincronismo): niente di sbagliato ancora, cambio esatto
    QCOMPARE (decide ("FT8", cq.data (), t2.data (), 1.0, false).kind, Kind::Exact);
    // CQ -> risposta: limite misurato 2,0 s (MSHV a -17 dB: 15/15 a 2 s, 6/15 a 3 s); a 2 s 3 simboli dati diversi,
    // a 3 s 9
    QCOMPARE (crossLimitS ("FT8"), 2.0);
    QCOMPARE (crossLimitS ("FT4"), 1.5);
    auto const at2 = decide ("FT8", cq.data (), t2.data (), 2.0, false);
    QCOMPARE (at2.kind, Kind::Mixed);
    QCOMPARE (at2.wrong, 3);
    QCOMPARE (differingDataSymbols ("FT8", cq.data (), t2.data (), 3.0), 9);
    QCOMPARE (decide ("FT8", cq.data (), t2.data (), 2.1, false).kind, Kind::TooLate);
  }

  // senza Multi Answer, stesso QSO: solo il cambio esatto (MSHV con segnali deboli perde gia' poco dopo)
  void singleQsoExactOnly ()
  {
    auto const t2 = tones (kTx2), t3 = tones (kTx3), t4 = tones (kTx4);
    double const exact = exactLimitS ("FT8", 29);
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), exact - 0.05, false).kind, Kind::Exact);
    auto const late = decide ("FT8", t2.data (), t4.data (), exact + 0.05, false);
    QCOMPARE (late.kind, Kind::TooLate);
    QCOMPARE (late.wrong, 1);
    QCOMPARE (late.limitS, exact);
    // a 5,5 s gia' 4 simboli dati diversi (29-32): jt9 di WSJT-X a -20 dB decodifica 7 su 15
    QCOMPARE (differingDataSymbols ("FT8", t2.data (), t4.data (), 5.5), 4);
    // -05 -> R-05: esatto fino a 4,42 s
    QCOMPARE (decide ("FT8", t2.data (), t3.data (), 4.4, false).kind, Kind::Exact);
    QCOMPARE (decide ("FT8", t2.data (), t3.data (), 4.8, false).kind, Kind::TooLate);
    // a meta' periodo (7,5 s) mai
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), 7.5, false).kind, Kind::TooLate);
  }

  // Multi Answer (IC8TEM 8/12): solo esatto, mai oltre 4,4 s (FT4 2,1 s), mai con SMSG per quella stazione
  void multiAnswerExactOnly ()
  {
    auto const t2 = tones (kTx2), t4 = tones (kTx4);
    // -05 -> RR73: esatto fino a 4,90 s, ma la MA si ferma a 4,4 s
    QVERIFY (exactLimitS ("FT8", 29) > 4.8);
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), 4.35, true).kind, Kind::Exact);
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), 4.6, true).kind, Kind::TooLate);
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), 4.6, false).kind, Kind::Exact);
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), 1.0, true, true).kind, Kind::TooLate);   // SMSG
    QCOMPARE (maCapS ("FT8"), 4.4);
    QCOMPARE (maCapS ("FT4"), 2.1);
  }

  void ft4SecondDataBlock ()
  {
    auto const a = tones (k4Tx2, true), b = tones (k4Tx3, true), c = tones (k4Tx4, true), cq = tones (k4Cq, true);
    QCOMPARE (firstDiff (a.data (), b.data (), 103), 37);
    QCOMPARE (firstDiff (a.data (), c.data (), 103), 42);
    QVERIFY (firstDiff (cq.data (), a.data (), 103) < 8);
    QVERIFY (qAbs (exactLimitS ("FT4", 37) - 2.052) < 1e-9);
    QCOMPARE (decide ("FT4", a.data (), c.data (), 2.0, true).kind, Kind::Exact);
    QCOMPARE (decide ("FT4", a.data (), c.data (), 2.15, true).kind, Kind::TooLate);
    QVERIFY (crossLimitS ("FT4") < 3.0);
  }

  void syncSymbolsNeverCountAsWrong ()
  {
    // dal simbolo 30 al 45 in aria: dati 30-35 (6), Costas 36-42 (0), dati 43-46 (4, compreso quello che segue)
    double const t = symbolStartS (layout ("FT8"), 45);
    QCOMPARE (wrongDataSymbols ("FT8", 30, t), 10);
    QCOMPARE (wrongDataSymbols ("FT8", 36, symbolStartS (layout ("FT8"), 40)), 0);
  }

  void latencyIsBounded ()
  {
    QVERIFY (qAbs (latencyS () - 0.5) < 1e-9);
    QCOMPARE (latencyS (0.0), 0.1);
    QCOMPARE (latencyS (5.0), 1.0);
  }
};

QTEST_GUILESS_MAIN (TestNbmTxSwitch)
#include "test_nbm_tx_switch.moc"
