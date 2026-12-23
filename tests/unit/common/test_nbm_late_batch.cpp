// IC8TEM-Claude (17/12, voce 484, IC8TEM: «in vista compatta si esaltano le decodifiche tardive false, sul mio pc,
// quindi puoi vedere il mio verboso»; «anche in vista jtdx»): la protezione di riserva della fase tardiva
// (widgets/NbmLateBatch.hpp) sulle righe vere del registro verboso di IC8TEM del 17/12 (solo nominativi in aria) e sui
// conti di tutti i lotti tardivi dal 5 al 17/12.

#include <QtTest>
#include <QSet>

#include "widgets/NbmLateBatch.hpp"

namespace
{
  // RX FT8 del decoder principale, periodo 174130 (67 righe, 17:41:43 UTC)
  QStringList main174130 ()
  {
    return {
      QStringLiteral ("174130  -5  0.1 2868 ~  CQ DJ1SL JO42"),
      QStringLiteral ("174130  -7  0.1 2627 ~  CQ RY7G LN14"),
      QStringLiteral ("174130  -4  0.1  264 ~  MM7LWC EA1AA IN83"),
      QStringLiteral ("174130   0  0.3 1567 ~  CQ 9K2WA LL49"),
      QStringLiteral ("174130  -7  0.1 2244 ~  CQ M0ABG JO02"),
      QStringLiteral ("174130   2  0.1 2737 ~  RD9T DJ1FH JO52"),
      QStringLiteral ("174130  -1  0.8 1984 ~  YT2ZE UR5NNC KN39"),
      QStringLiteral ("174130  -5 -0.9 1079 ~  5B4ALC F4FTV JN15"),
      QStringLiteral ("174130  -3  0.1  592 ~  TA2ERC SQ8BWT KO10"),
      QStringLiteral ("174130  -5  0.3 2386 ~  IK0BRV M7MJW JO01"),
      QStringLiteral ("174130  -8  0.0  657 ~  IU8WPZ LZ2VQ -08"),
      QStringLiteral ("174130  -9  0.1 1168 ~  IK0MIB YO4GOU R-17"),
      QStringLiteral ("174130  -9 -1.1 3002 ~  F6BHK SP1PMS RR73"),
      QStringLiteral ("174130  -7  0.2 1743 ~  TA2ERC SP7AH KO00"),
      QStringLiteral ("174130  -8  0.1  995 ~  <9A670KC> IK1WGX JN44"),
      QStringLiteral ("174130  -7  0.2 1451 ~  PE9JAN YO3CNW -14"),
      QStringLiteral ("174130  -4  0.1  218 ~  OM7LM DL7ARV JO62"),
      QStringLiteral ("174130 -10  0.1 2190 ~  HZ1TT DL1SLB JO53"),
      QStringLiteral ("174130  -5  0.1 1128 ~  SP0LPR F1PWS -24"),
      QStringLiteral ("174130 -17  0.1 1632 ~  PD0WL R6FX R-24"),
      QStringLiteral ("174130  -8  0.1 2937 ~  MM7LWC TA2LE KN41"),
      QStringLiteral ("174130  -6  0.1  501 ~  9A1CCB GJ0KYZ RR73"),
      QStringLiteral ("174130 -14 -2.0 2325 ~  CQ UV5EEO KN78                        a9"),
      QStringLiteral ("174130  -8  0.5 1818 ~  EP2AES SQ1JGB R-07"),
      QStringLiteral ("174130 -13 -0.3  745 ~  CQ RC9WC LO85"),
      QStringLiteral ("174130  -9  0.1 2953 ~  EA8AP I1YTO 73"),
      QStringLiteral ("174130  -6  0.1 2672 ~  HB9HXD EA2BUW -24"),
      QStringLiteral ("174130  -8  0.1 1521 ~  CQ PD4SN JO32"),
      QStringLiteral ("174130  -7  0.4  900 ~  PI4IPA R6DZR -09"),
      QStringLiteral ("174130 -10 -0.1 1781 ~  LY4Q F4JMS -06"),
      QStringLiteral ("174130 -10  0.9 2481 ~  F1MGE RL6MT LN08"),
      QStringLiteral ("174130 -12  0.1 1264 ~  HZ1TT G6MMB -08"),
      QStringLiteral ("174130 -13  0.2 2322 ~  5B4AIF R4DI +05"),
      QStringLiteral ("174130 -12  0.2 1408 ~  BG0GG F5LCM JN06"),
      QStringLiteral ("174130 -10  0.7 2548 ~  EA5GQB/P M8SFC -13"),
      QStringLiteral ("174130  -7 -0.2  521 ~  EA1FUB SQ8V KO01"),
      QStringLiteral ("174130 -14 -0.9 1696 ~  OZ5THY TA3NK R-17"),
      QStringLiteral ("174130 -13  0.3 1231 ~  <9A670KC> RV3X R-15"),
      QStringLiteral ("174130 -11  1.5  623 ~  RD9T RK9S RR73"),
      QStringLiteral ("174130 -17  0.0 2058 ~  OK1BID R85TOO KO84"),
      QStringLiteral ("174130 -11  0.1 1371 ~  HZ1TT F5ASD JN18"),
      QStringLiteral ("174130 -15  0.2  718 ~  E79KO DG1RMY JO62"),
      QStringLiteral ("174130  -8  0.1 2307 ~  CQ UA3PTY KO84"),
      QStringLiteral ("174130 -14  0.3  259 ~  BG0GG OM8GT KN08"),
      QStringLiteral ("174130  -9  0.1 1069 ~  CQ F4PAN JN26"),
      QStringLiteral ("174130 -10  0.1 1435 ~  RU3QR SQ6NDC R+08"),
      QStringLiteral ("174130 -13  0.1  456 ~  YT2ZE TA4INO R+03"),
      QStringLiteral ("174130 -15  0.1 2521 ~  OM7LM SV1EKI KM18"),
      QStringLiteral ("174130  -6  0.3  979 ~  5B4AIF DL2LUS JO53"),
      QStringLiteral ("174130  -6  0.0 1958 ~  IK0MIB PD1ADA JO21"),
      QStringLiteral ("174130 -16  0.2 1398 ~  EA8AP EA5PG -11"),
      QStringLiteral ("174130 -16  0.4 1051 ~  CQ R4ADJ LN28"),
      QStringLiteral ("174130 -18  0.3  550 ~  IT9ACJ EP2ABI LM55"),
      QStringLiteral ("174130 -12  0.3 2178 ~  CQ SV3AUW KM17"),
      QStringLiteral ("174130 -14  0.7 1181 ~  ZL1VAH OM5TA JN97"),
      QStringLiteral ("174130 -13  0.2 1743 ~  OH5KNL EA4HUK R-17"),
      QStringLiteral ("174130 -15  0.1 1710 ~  IW1RBI DH7ZP R-19"),
      QStringLiteral ("174130 -11 -0.2 2625 ~  EP2AES ER5AR KN45"),
      QStringLiteral ("174130 -11  0.1 2260 ~  HB9JOE PD1WMD JO21"),
      QStringLiteral ("174130 -16  0.1 1247 ~  F1IQH EA4CCX -03"),
      QStringLiteral ("174130 -14 -0.6 2189 ~  HZ1TT EA1AYL IN63"),
      QStringLiteral ("174130 -14  0.1 2528 ~  CQ M0OML IO92"),
      QStringLiteral ("174130 -16 -0.1 2219 ~  CQ RA2FCF KO04"),
      QStringLiteral ("174130 -17  0.3 2682 ~  CQ SP9RST JN99"),
      QStringLiteral ("174130 -13  0.1 1116 ~  EP2AES GM3YTS IO86                    a9"),
      QStringLiteral ("174130 -11  0.1  838 ~  IZ7DJY ON4KBU JN29"),
      QStringLiteral ("174130 -18 -0.5 1354 ~  CQ RV3DFC KO95"),
    };
  }

  // FASE TARDIVA 174130 (beta8): le 15 righe nuove, nascoste o scartate del registro; venivano dal WAV di un'istanza di
  // prova (stesse righe, stessa frequenza nel suo ALL.TXT). Il registro dice «21 righe, 6 gia' viste» ma non scrive le 6
  // gia' viste: qui sono 6 righe del decoder principale.
  QStringList beta8_174130 ()
  {
    return {
      QStringLiteral ("174130  -1  0.2  960 ~  HL3KPJ RA3LDF KO65"),
      QStringLiteral ("174130  -7  0.1 1869 ~  3D2USU UN7PNF RR73"),
      QStringLiteral ("174130  -8  0.1  912 ~  SV2CWV JA2JBT -16"),
      QStringLiteral ("174130 -10  0.3 2507 ~  OH2DUV JH1XUM 73"),
      QStringLiteral ("174130  -7  0.1 1795 ~  <...> HL3KPJ PM36"),
      QStringLiteral ("174130 -25  0.5 2662 ~  5R8IC JA3PCQ 73"),
      QStringLiteral ("174130 -24  0.2 2752 ~  9A6T UA0LQE PN53"),
      QStringLiteral ("174130 -20  1.2 1049 ~  CQ BG6WFY OM61"),
      QStringLiteral ("174130 -25  0.2 2565 ~  <...> BG2EFX PN26"),
      QStringLiteral ("174130 -25  0.1 1931 ~  <...> JR5JAQ/P"),
      QStringLiteral ("174130 -18  0.2 2251 ~  9A6T BG4UCZ 73"),
      QStringLiteral ("174130 -17  0.2 1248 ~  9A4ZM JA1UPT -14"),
      QStringLiteral ("174130 -21  0.4 2229 ~  <EN35UARL> JH6GSR PM51"),
      QStringLiteral ("174130 -25  0.4 1600 ~  JA2LWA BA6IM OM65"),
      QStringLiteral ("174130 -25  0.3 2458 ~  JF1UKN BH6AJG OM72"),
    };
  }

  // RX FT8 del decoder principale, periodo 055045 (43 righe): lotto beta8 normale, «42 righe, 41 gia' viste»
  QStringList main055045 ()
  {
    return {
      QStringLiteral ("055045  -5 -0.0 2507 ~  N2LQH UR6II KN88"),
      QStringLiteral ("055045 -10  0.6 2816 ~  WO2E OK2USB JN89"),
      QStringLiteral ("055045  -2  0.1  399 ~  CQ F1PBZ JN26"),
      QStringLiteral ("055045  -1  0.1  676 ~  9A5AND ON5LM JO20"),
      QStringLiteral ("055045  -1  0.1 1617 ~  TA3XEE UA3PAB -24"),
      QStringLiteral ("055045  -8  0.2 2892 ~  PR2PB G7CNF IO81"),
      QStringLiteral ("055045  -6  0.3 1168 ~  CQ LZ1ZF KN22"),
      QStringLiteral ("055045   1  0.1 2612 ~  IK2SAR LZ4DPB 73"),
      QStringLiteral ("055045  -7  0.2 1766 ~  CQ DX IW3GRG JN65"),
      QStringLiteral ("055045 -14  0.2 2725 ~  CQ DX MI7XHT IO64"),
      QStringLiteral ("055045  -2  0.2  859 ~  CQ YO5OHT KN16"),
      QStringLiteral ("055045 -13 -0.1  462 ~  AB9GK F6HUK RR73"),
      QStringLiteral ("055045 -15  0.1 2353 ~  CQ WA2HIP FN54"),
      QStringLiteral ("055045  -3 -0.2  908 ~  RC5Z F5OYA/P -01"),
      QStringLiteral ("055045 -13  0.1 1560 ~  CQ PD5DSL JO22"),
      QStringLiteral ("055045 -12  0.1 2100 ~  R2SL RA6Z KN98"),
      QStringLiteral ("055045 -13  0.1 1854 ~  CQ UD8S LO71"),
      QStringLiteral ("055045 -11  0.1 1942 ~  OK1ZJK UA4FKK -18"),
      QStringLiteral ("055045  -9  0.1 2682 ~  LZ1VVD RC6OX R-03"),
      QStringLiteral ("055045  -5  0.2  970 ~  R2SL F4ELU +07"),
      QStringLiteral ("055045 -12  0.2 2283 ~  9A5AND K3RH FN20"),
      QStringLiteral ("055045 -13  0.1 1235 ~  M0XAN SV5BYP -14"),
      QStringLiteral ("055045 -11  0.1 1454 ~  N2LQH DK6WS +01"),
      QStringLiteral ("055045  -4  0.2  803 ~  R85TOO UA4FKT R-11"),
      QStringLiteral ("055045 -13  0.3 1686 ~  YO9IAB <TC26YOTA> +14"),
      QStringLiteral ("055045 -20  0.1 2201 ~  CQ R4CHN LO31"),
      QStringLiteral ("055045 -10  0.1 1473 ~  CQ R3XBB KO84"),
      QStringLiteral ("055045  -9 -0.4 1028 ~  R85TOO DJ2MS JO30"),
      QStringLiteral ("055045 -17  0.2  384 ~  CQ A61BG LL74"),
      QStringLiteral ("055045 -20  0.1 2147 ~  N2LQH HB9PTF JN36"),
      QStringLiteral ("055045 -11  0.2 1072 ~  <OR82NUTS> IU8UHK JN70"),
      QStringLiteral ("055045 -22  0.2  657 ~  CQ OH3OJ KP20                         a9"),
      QStringLiteral ("055045 -11 -0.2 1085 ~  CQ F4JJA JN09"),
      QStringLiteral ("055045 -13  0.1 1846 ~  CQ OE3PBS JN87"),
      QStringLiteral ("055045 -10  0.1 1176 ~  RU3DNN SV5BYP -12"),
      QStringLiteral ("055045 -15  0.4 1321 ~  HA1BF W8IJW EN82"),
      QStringLiteral ("055045 -11  0.1 1232 ~  <II2ZME/9> SP3HDU JO71"),
      QStringLiteral ("055045 -10 -0.3 1943 ~  N2LQH DF1KBN -06"),
      QStringLiteral ("055045 -10  0.2  970 ~  KC2QII EA5D RR73"),
      QStringLiteral ("055045 -23  0.2 1293 ~  9A5AND DK8HC 73"),
      QStringLiteral ("055045 -20  0.1 1808 ~  CQ EA7DJN IM88"),
      QStringLiteral ("055045 -19  0.1 1676 ~  CQ SV9MBH KM25"),
      QStringLiteral ("055045 -18  0.2 1154 ~  CQ HI3RRR FK49"),
    };
  }

  QSet<QString> knownOf (QStringList const& lines)
  {
    QSet<QString> s;
    for (auto const& l : lines)
      {
        auto const i = l.indexOf ('~');
        s.insert (nbm::late::lateNorm (l.mid (i + 1)));
      }
    return s;
  }
}

class TestNbmLateBatch : public QObject
{
  Q_OBJECT

private slots:
  void lateNormStripsMarks ()
  {
    QCOMPARE (nbm::late::lateNorm ("JA2LWA BA6IM OM65                     (L)"), QStringLiteral ("JA2LWA BA6IM OM65"));
    QCOMPARE (nbm::late::lateNorm ("CQ M9UTD IO82  a1"), QStringLiteral ("CQ M9UTD IO82"));
    QCOMPARE (nbm::late::lateNorm ("<IK3/UY7LA> EI2FS -06"), QStringLiteral ("IK3/UY7LA EI2FS -06"));
  }

  // 17:41:50: il lotto che ha messo in Attivita' di banda SV2CWV JA2JBT, 5R8IC JA3PCQ, 9A4ZM JA1UPT, JA2LWA BA6IM (L)
  void foreignBatchOfThe1741Log ()
  {
    auto const main = main174130 ();
    QCOMPARE (main.size (), 67);
    auto const seen = knownOf (main);
    QStringList batch = beta8_174130 ();
    QCOMPARE (batch.size (), 15);
    batch += main.mid (0, 6);
    auto const c = nbm::late::countBatch (batch, QStringLiteral ("174130"), [&seen] (QString const& m) {return seen.contains (m);});
    QCOMPARE (c.lines, 21);
    QCOMPARE (c.known, 6);
    QVERIFY (nbm::late::foreignBatch (c));
  }

  // 05:51:03: un lotto beta8 vero (41 righe gia' viste, una nuova nascosta dai filtri) resta
  void normalBatchStays ()
  {
    auto const main = main055045 ();
    auto const seen = knownOf (main);
    QStringList batch = main.mid (0, 41);
    batch << QStringLiteral ("055045 -14  0.1  465 ~  CQ RM6O KN88");
    auto const c = nbm::late::countBatch (batch, QStringLiteral ("055045"), [&seen] (QString const& m) {return seen.contains (m);});
    QCOMPARE (c.lines, 42);
    QCOMPARE (c.known, 41);
    QVERIFY (!nbm::late::foreignBatch (c));
  }

  // revisione: in Hound il principale decodifica solo 200-1000 Hz, il tardivo fino a 4000 Hz. Un lotto vero con il Fox
  // gia' noto e 30 Hound sopra 1000 Hz non e' estraneo se si conta solo nella banda del principale
  void houndBandCountsOnlyMainBand ()
  {
    QSet<QString> const seen {QStringLiteral ("VK9XY IC8TEM -12"), QStringLiteral ("CQ VK9XY OH29"), QStringLiteral ("VK9XY F5ABC RR73")};
    QStringList batch {QStringLiteral ("120015 -12  0.1  450 ~  VK9XY IC8TEM -12"),
                       QStringLiteral ("120015 -10  0.1  510 ~  CQ VK9XY OH29"),
                       QStringLiteral ("120015 -14  0.1  570 ~  VK9XY F5ABC RR73")};
    for (int i = 0; i < 30; ++i)
      batch << QString::asprintf ("120015 -15  0.2 %4d ~  VK9XY IK%dAB%c -10", 1100 + 90 * i, i % 10, char ('A' + i % 26));
    auto const isKnown = [&seen] (QString const& m) {return seen.contains (m);};
    QVERIFY (nbm::late::foreignBatch (nbm::late::countBatch (batch, QStringLiteral ("120015"), isKnown)));
    auto const c = nbm::late::countBatch (batch, QStringLiteral ("120015"), isKnown, 200, 1000);
    QCOMPARE (c.lines, 3);
    QCOMPARE (c.known, 3);
    QVERIFY (!nbm::late::foreignBatch (c));
  }

  // il lotto fantasma del 174130 resta estraneo anche contato solo fra 200 e 3000 Hz
  void foreignBatchInsideBand ()
  {
    auto const main = main174130 ();
    auto const seen = knownOf (main);
    QStringList batch = beta8_174130 ();
    batch += main.mid (0, 6);
    auto const c = nbm::late::countBatch (batch, QStringLiteral ("174130"), [&seen] (QString const& m) {return seen.contains (m);}, 200, 3000);
    QVERIFY (c.lines >= 8);
    QVERIFY (nbm::late::foreignBatch (c));
  }

  // righe di un altro periodo non contano
  void otherPeriodIgnored ()
  {
    QSet<QString> const seen;
    auto const c = nbm::late::countBatch (beta8_174130 (), QStringLiteral ("174145"), [&seen] (QString const& m) {return seen.contains (m);});
    QCOMPARE (c.lines, 0);
    QVERIFY (!nbm::late::foreignBatch (c));
  }

  // conti dei lotti dal registro (righe, gia' viste): tutti i lotti fantasma del 17/12 con righe mostrate
  void ghostBatchesOf17Dec_data ()
  {
    QTest::addColumn<int> ("lines");
    QTest::addColumn<int> ("known");
    int const t[][2] = {{25, 0}, {18, 2}, {15, 1}, {20, 1}, {23, 0}, {25, 0}, {20, 0}, {13, 1}, {21, 2}, {22, 2},
                        {19, 1}, {32, 1}, {24, 0}, {16, 0}, {15, 2}, {22, 2}, {21, 4}, {21, 6}, {20, 3}, {22, 6},
                        {16, 1}, {21, 1}};
    for (auto const& x : t) QTest::newRow (qPrintable (QString {"%1/%2"}.arg (x[1]).arg (x[0]))) << x[0] << x[1];
  }
  void ghostBatchesOf17Dec ()
  {
    QFETCH (int, lines);
    QFETCH (int, known);
    QVERIFY (nbm::late::foreignBatch ({lines, known}));
  }

  // i lotti veri con meno righe gia' viste fra i 55.390 con almeno 8 righe (5-17/12), e una banda quasi vuota
  void realBatchesStay_data ()
  {
    QTest::addColumn<int> ("lines");
    QTest::addColumn<int> ("known");
    int const t[][2] = {{28, 14}, {15, 8}, {17, 10}, {27, 16}, {15, 9}, {10, 6}, {26, 16}, {21, 13}, {7, 0}, {3, 1}, {0, 0}};
    for (auto const& x : t) QTest::newRow (qPrintable (QString {"%1/%2"}.arg (x[1]).arg (x[0]))) << x[0] << x[1];
  }
  void realBatchesStay ()
  {
    QFETCH (int, lines);
    QFETCH (int, known);
    QVERIFY (!nbm::late::foreignBatch ({lines, known}));
  }

  // voce 541: la fase tardiva passava a jt9 -x/-g ma non -f, quindi la a8 cercava il QSO a 1500 Hz
  void beta8ArgsCarryRxFrequency ()
  {
    auto const a = nbm::late::beta8Args (false, "IC8TEM", "JN70ab", " K1ABC ", "FN42xx", 1234, "D", "T", "w.wav");
    auto const f = a.indexOf ("-f");
    QVERIFY (f >= 0);
    QCOMPARE (a.at (f + 1), QStringLiteral ("1234"));
    QCOMPARE (a.at (a.indexOf ("-x") + 1), QStringLiteral ("K1ABC"));
    QCOMPARE (a.at (a.indexOf ("-g") + 1), QStringLiteral ("FN42"));
    QCOMPARE (a.at (a.indexOf ("-G") + 1), QStringLiteral ("JN70"));
    QCOMPARE (a.mid (0, 5), (QStringList {"-8", "-p", "15", "-d", "3"}));
    QCOMPARE (a.last (), QStringLiteral ("w.wav"));   // il file resta l'ultimo argomento
    auto const ft4 = nbm::late::beta8Args (true, "IC8TEM", "JN70", "", "", 800, "D", "T", "w.wav");
    QCOMPARE (ft4.mid (0, 3), (QStringList {"-5", "-p", "7.5"}));
    QCOMPARE (ft4.at (ft4.indexOf ("-f") + 1), QStringLiteral ("800"));
    QVERIFY (!ft4.contains ("-x"));
    // frequenza fuori scala: niente -f, jt9 tiene i suoi 1500 Hz
    QVERIFY (!nbm::late::beta8Args (false, "IC8TEM", "JN70", "", "", 0, "D", "T", "w.wav").contains ("-f"));
  }

  // voce 516: Decodium solo quando serve
  void decodiumOnCrowdedBand ()
  {
    for (qint64 i = 0; i < 40; ++i)
      {
        QVERIFY (nbm::late::decodiumDue (10, i));
        QVERIFY (nbm::late::decodiumDue (67, i));
      }
  }

  void decodiumOnQuietBand ()
  {
    // 29 dicembre 2026 circa, periodi FT8 di fila: uno per ogni gruppo di quattro, con 0 come con 9 righe
    qint64 const first = Q_INT64_C (1798500000000) / 15000 / 4 * 4;
    for (int const lines : {0, 1, 9})
      for (qint64 g = first; g < first + 400; g += 4)
        {
          int n = 0;
          for (int k = 0; k < 4; ++k) n += nbm::late::decodiumDue (lines, g + k);
          QCOMPARE (n, 1);
        }
  }

  // chi trasmette nei periodi pari si sente solo nei dispari e viceversa: il periodo su 4 deve toccare tutti e due
  void decodiumQuietReachesBothSequences ()
  {
    int even = 0, odd = 0, longest = 0, gap = 0;
    for (qint64 i = 0; i < 1600; ++i)
      if (nbm::late::decodiumDue (3, i)) {++(i % 2 ? odd : even); longest = qMax (longest, gap); gap = 0;}
      else ++gap;
    QCOMPARE (even, 200);
    QCOMPARE (odd, 200);
    QVERIFY (longest <= 6);   // mai piu' di 6 periodi FT8 di fila (un minuto e mezzo) senza Decodium
  }

  // 6 metri, QO-100: banda quasi vuota e la riga tardiva e' la risposta del DX. Con un QSO o un DX parte sempre
  void decodiumAlwaysInQso ()
  {
    for (int const lines : {0, 1, 5, 9, 10, 40})
      for (qint64 i = 0; i < 16; ++i) QVERIFY (nbm::late::decodiumDue (lines, i, true));
  }

  // il conto delle righe puo' essere del periodo prima (nessuna riga in questo) o a meta' (finale ancora in coda)
  void mainLinesOfThisPeriod ()
  {
    using nbm::late::mainLines;
    auto const p = QStringLiteral ("174130");
    QCOMPARE (mainLines (p, p, 67, true), 67);
    QCOMPARE (mainLines (QStringLiteral ("174115"), p, 67, true), 0);
    QCOMPARE (mainLines (QString {}, p, 0, true), 0);
    QCOMPARE (mainLines (p, QString {}, 12, true), 12);      // periodo sconosciuto: il conto com'e'
    QCOMPARE (mainLines (p, p, 8, false), nbm::late::kLinesUnknown);
    for (qint64 i = 0; i < 16; ++i)                          // PC lento, 8 righe anticipate e la finale in coda: parte
      QVERIFY (nbm::late::decodiumDue (mainLines (p, p, 8, false), i));
  }

  void unresolvedCallAlreadyShown ()
  {
    using nbm::late::lateNorm;
    auto const same = [] (char const * late, char const * shown) {
        return nbm::late::sameUnresolved (lateNorm (QString::fromLatin1 (late)), lateNorm (QString::fromLatin1 (shown)));
      };
    // righe del decoder principale, periodo 174130
    QVERIFY (same ("<...> IK1WGX JN44", "<9A670KC> IK1WGX JN44"));
    QVERIFY (same ("<...> RV3X R-15                       a2", "<9A670KC> RV3X R-15"));
    QVERIFY (same ("YO9IAB <...> +14", "YO9IAB <TC26YOTA> +14"));
    QVERIFY (same ("CQ <...>", "CQ <EN35UARL>"));
    // altra stazione, altro rapporto, piu' parole: restano da filtrare come prima
    QVERIFY (!same ("<...> HL3KPJ PM36", "<9A670KC> IK1WGX JN44"));
    QVERIFY (!same ("<...> RV3X R-14", "<9A670KC> RV3X R-15"));
    QVERIFY (!same ("<...> JR5JAQ/P", "CQ JR5JAQ/P"));          // CQ non e' un nominativo
    QVERIFY (!same ("<...> JR5JAQ/P", "9A6T K1ABC JR5JAQ/P"));  // due parole al posto di una
    QVERIFY (!same ("<...> <...> RR73", "9A670KC RV3X RR73"));   // troppo poco per dire che e' la stessa
    QVERIFY (!same ("<...>", "9A670KC"));
    QVERIFY (!same ("9A670KC RV3X R-15", "9A670KC RV3X R-15"));  // risolta: vale il confronto di sempre
    QVERIFY (!same ("<...> RV3X R-15", ""));
    QVERIFY (!same ("9A6T K1ABC <...>", "9A6T K1ABC"));
  }

  // voci 642 e 643 (IK0NHT): i nominativi che il filtro anti-falsi cerca negli elenchi; le altre parole della riga al loro
  // posto non lo sono. Righe vere dei registri di IK0NHT e di IC8TEM, tranne quelle dei contest
  void callsignsToCheck_data ()
  {
    QTest::addColumn<QStringList> ("calls");
    auto const row = [] (char const * message, QStringList const& calls) {QTest::newRow (message) << calls;};
    row ("CQ DX MI7XHT IO64", {"MI7XHT"});
    row ("CQ RU IK5AFJ JN53", {"IK5AFJ"});
    row ("CQ CERT LU4OC FG75", {"LU4OC"});
    row ("CQ ASIA K3RA FM19", {"K3RA"});
    row ("CQ DX AM150H", {"AM150H"});
    row ("CQ WWFF JL1IOC/P QM08", {"JL1IOC/P"});
    row ("SP2LQR RR73; SP9IML <...> -06", {"SP2LQR", "SP9IML"});
    row ("IU0XBI RR73; S54E <4S7KKG> -14", {"IU0XBI", "S54E"});
    row ("SV1AVT RR73; F4IOE <EM35UARL> -04     a7", {"SV1AVT", "F4IOE"});
    row ("K1ABC W9XYZ 3A EMA", {"K1ABC", "W9XYZ"});              // Field Day
    row ("K1ABC W9XYZ R 17B EMA", {"K1ABC", "W9XYZ"});
    row ("TU; K1ABC W9XYZ 579 PA", {"K1ABC", "W9XYZ"});          // RTTY Roundup
    row ("K1ABC W9XYZ 589 0013", {"K1ABC", "W9XYZ"});
    row ("<G4ABC> <PA9XYZ> 570007 JO22DB", {"G4ABC", "PA9XYZ"}); // VHF europei
    // come prima
    row ("CQ RA9UFJ NO33", {"RA9UFJ"});
    row ("QRZ IK0NHT", {"IK0NHT"});
    row ("DE IK0NHT JN61", {"IK0NHT"});
    row ("SV2CWV JA2JBT -16", {"SV2CWV", "JA2JBT"});
    row ("9A1CCB GJ0KYZ RR73", {"9A1CCB", "GJ0KYZ"});
    row ("IK1WGX JR5JAQ JN44", {"IK1WGX", "JR5JAQ"});
    row ("EA5GQB/P M8SFC R-13", {"EA5GQB/P", "M8SFC"});
    // dopo la direzione e dopo «RR73;» deve esserci un nominativo: la parola resta da cercare, e lì la riga si scarta
    row ("CQ DX RR73", {"RR73"});
    row ("CQ DX", {"DX"});
    row ("SP2LQR RR73;", {"SP2LQR", "RR73;"});
    row ("SP2LQR RR73; JN61", {"SP2LQR", "JN61"});
    row ("TU; K1ABC 579", {"K1ABC", "579"});
    row ("CQ 253 TI8AGV JK77", {"253", "TI8AGV"});               // con un numero: falsa
    row ("CQ ZL4DXX/7 AB12", {"ZL4DXX/7"});
    row ("TNX 73 GL", {"TNX", "73"});
  }

  void callsignsToCheck ()
  {
    QFETCH (QStringList, calls);
    auto const w = nbm::late::lateNorm (QString::fromUtf8 (QTest::currentDataTag ())).split (' ');
    QStringList got;
    for (int i = 0; i < w.size (); ++i) if (!nbm::late::notACallsign (w, i)) got << w[i];
    QCOMPARE (got, calls);
  }

  void hourlyLine ()
  {
    nbm::late::LateHour h;
    QVERIFY (h.take (1000).isEmpty ());
    h.decodiumRun = 60;
    h.decodiumSkipped = 180;
    h.beta8.add (10);
    h.beta8.add (40);
    QVERIFY (h.take (3600 * 1000).isEmpty ());      // manca un secondo
    auto const l = h.take (3601 * 1000);
    QVERIFY (l.contains (QStringLiteral ("ultimi 60 minuti")));
    QVERIFY (l.contains (QStringLiteral ("avviato in 60 periodi, saltato in 180")));
    QVERIFY (l.contains (QStringLiteral ("beta8 2 avvii, media 25 ms, massimo 40 ms")));
    QVERIFY (l.contains (QStringLiteral ("Decodium nessun avvio")));
    QVERIFY (h.take (2 * 3601 * 1000).isEmpty ());  // conto ripartito e niente di nuovo
    h.decodiumSkipped = 3;
    QVERIFY (h.take (2 * 3601 * 1000 + 60000).isEmpty ());
    QVERIFY (h.take (2 * 3601 * 1000 + 120000, true).contains (QStringLiteral ("ultimi 2 minuti")));   // chiusura
    QVERIFY (h.take (2 * 3601 * 1000 + 120000, true).isEmpty ());   // chiamata due volte: una riga sola
  }
  void decodiumChoiceFromSettings ()
  {
    using nbm::late::DecodiumChoice;
    using nbm::late::decodiumChoice;
    QCOMPARE (int (decodiumChoice (true, false)), int (DecodiumChoice::Automatic));   // di serie
    QCOMPARE (int (decodiumChoice (true, true)), int (DecodiumChoice::Always));
    QCOMPARE (int (decodiumChoice (false, false)), int (DecodiumChoice::Never));      // .ini di prima con false
    QCOMPARE (int (decodiumChoice (false, true)), int (DecodiumChoice::Never));       // casella delle Impostazioni spenta
  }

  void trialTurnsOffBelowThreePercent ()
  {
    nbm::late::DecodiumTrial t;
    auto const u = [] (int i) {return QStringLiteral ("%1").arg (i, 6, 10, QLatin1Char {'0'});};
    // registro di IC8TEM: 30 righe a periodo, una sola in piu' in 10 periodi (0,3%)
    for (int i = 0; i < 9; ++i)
      {
        t.begin (u (i), 30);
        QVERIFY (!t.pass (u (i), i == 3 ? 1 : 0));
      }
    QCOMPARE (t.passes, 9);
    QVERIFY (!t.off);
    t.begin (u (9), 30);
    QVERIFY (t.pass (u (9), 0));
    QVERIFY (t.off);
    QCOMPARE (t.own, 1);
    QCOMPARE (t.lines, 301);
    t.begin (u (10), 30);
    QVERIFY (!t.pass (u (10), 30));   // gia' spento: lo si dice una volta sola e il conto resta fermo
    QCOMPARE (t.passes, 10);
  }

  void trialKeepsAUsefulDecodium ()
  {
    nbm::late::DecodiumTrial t;
    auto const u = [] (int i) {return QStringLiteral ("%1").arg (i, 6, 10, QLatin1Char {'0'});};
    // 3 righe su 100 giuste giuste: non e' «sotto il 3%»
    for (int i = 0; i < 10; ++i)
      {
        t.begin (u (i), i < 3 ? 9 : 10);
        QVERIFY (!t.pass (u (i), i < 3 ? 1 : 0));
      }
    QCOMPARE (t.lines, 100);
    QCOMPARE (t.percent (), 3.);
    QVERIFY (!t.off);
    t.begin (u (11), 10);             // il giudizio continua: un passaggio a vuoto e scende sotto
    QVERIFY (t.pass (u (11), 0));
  }

  void startPauseOnSlowPcs ()
  {
    using nbm::late::decodiumStartPause;
    QCOMPARE (decodiumStartPause (true, 3000), 4);      // 2 core o 4 GB
    QCOMPARE (decodiumStartPause (false, 24768), 4);    // registro di IC8TEM: finestra dopo 25 s
    QCOMPARE (decodiumStartPause (false, 8791), 0);     // la mediana
    QCOMPARE (decodiumStartPause (false, 15000), 0);
    QCOMPARE (decodiumStartPause (false, 0), 0);        // non misurato
  }

  void trialCountsOnlyRealPasses ()
  {
    nbm::late::DecodiumTrial t;
    auto const a = QStringLiteral ("174130");
    auto const b = QStringLiteral ("174145");
    for (int i = 0; i < 50; ++i)      // banda vuota: mai un passaggio, mai spento
      {
        t.begin (a, 0);
        QVERIFY (!t.pass (a, 0));
      }
    QCOMPARE (t.passes, 0);
    t.begin (a, 20);
    QVERIFY (!t.pass (b, 1));         // altro periodo
    QVERIFY (!t.pass (a, -1));        // lotto scartato
    QCOMPARE (t.passes, 0);
    t.other (a, 2);
    t.other (b, 5);
    t.pass (a, 1);
    QCOMPARE (t.passes, 1);
    QCOMPARE (t.lines, 23);           // 20 del principale, 2 delle altre fonti, 1 sua
    t.pass (a, 1);                    // lo stesso periodo due volte: una sola
    QCOMPARE (t.passes, 1);
    t.begin (b, nbm::late::kLinesUnknown);
    t.pass (b, 1);                    // quante righe c'erano non si sa
    QCOMPARE (t.passes, 1);
    t.begin (b, nbm::late::kLinesUnknown);
    t.pass (b, 1, 9);                 // la finale e' arrivata nel frattempo
    QCOMPARE (t.passes, 2);
    QCOMPARE (t.lines, 33);
    t.begin (b, nbm::late::kLinesUnknown);   // PC lento: Decodium finisce quando il principale conta gia' il periodo dopo
    t.mainDone (a, 40);
    t.mainDone (b, 12);
    t.mainDone (b, 99);                      // vale il primo, quello intero
    t.pass (b, 0);
    QCOMPARE (t.passes, 3);
    QCOMPARE (t.lines, 45);
    t.begin (b, 10);
    t.mainDone (b, 99);                      // conto gia' noto alla partenza
    t.pass (b, 0);
    QCOMPARE (t.lines, 55);
  }

  // IC8TEM-Claude (22/12, voce 522, dal registro di IW2DNI del 19/12): niente di nuovo = una riga sola a periodo, scritta
  // alla partenza (se il programma si chiude di colpo si vede che la fase tardiva era partita), con l'esito di quello prima
  void oneLineForAQuietPeriod ()
  {
    nbm::late::PeriodLine p;
    QCOMPARE (p.begin ("080515", "finale in 2858 ms, 11 righe note", {"MSHV", "Decodium", "beta8"}),
              QStringLiteral ("FASE TARDIVA 080515: avviata (finale in 2858 ms, 11 righe note; MSHV, Decodium, beta8)"));
    QCOMPARE (p.done ("080515", "MSHV", "3721 ms, 9 righe"), QString {});
    QCOMPARE (p.done ("080515", "beta8", "5590 ms, 11 righe"), QString {});
    QCOMPARE (p.done ("080515", "Decodium", "8832 ms, 10 righe"), QString {});
    QCOMPARE (p.begin ("080530", "finale in 1900 ms, 14 righe note", {"beta8"}),
              QStringLiteral ("FASE TARDIVA 080530: avviata (finale in 1900 ms, 14 righe note; beta8); prima, 080515: niente di "
                              "nuovo da MSHV (3721 ms, 9 righe), beta8 (5590 ms, 11 righe), Decodium (8832 ms, 10 righe)"));
  }

  // voce 753: uscita vera del Decodium interno su un periodo delle 00:00:00 UTC (benchmark 750), a capo di Windows compresi
  void midnightLinesGetTheirTimeBack ()
  {
    using nbm::late::withMidnightUtc;
    QStringList const out {"[superldpc] CPU=x86 AVX2=1\r", "  -1  0.4 2403 ~  CQ 4I1FCI PK04                          \r",
                           " -19 -0.0  340 ~  UA3TFF N0K -24                          \r",
                           " -10 -0.4  377 +  IC8TEM R0SA OO06                        \r", "<DecodeFinished>   0  37        0\r", ""};
    auto const known = [] (QString const& m) {return m == "CQ 4I1FCI PK04";};
    QCOMPARE (nbm::late::countBatch (out, "000000", known).lines, 0);   // com'era: tutte perse
    auto const fixed = withMidnightUtc (out, "000000");
    QCOMPARE (fixed.at (1).left (30), QStringLiteral ("000000  -1  0.4 2403 ~  CQ 4I1"));   // stesse colonne delle altre ore
    QCOMPARE (fixed.at (0), out.at (0));
    QCOMPARE (fixed.at (4), out.at (4));
    auto const c = nbm::late::countBatch (fixed, "000000", known);
    QCOMPARE (c.lines, 3);
    QCOMPARE (c.known, 1);
    QCOMPARE (withMidnightUtc (out, "000015"), out);            // solo a mezzanotte
    QStringList const whole {"000000  -1  0.4 2403 ~  CQ 4I1FCI PK04"};
    QCOMPARE (withMidnightUtc (whole, "000000"), whole);        // le altre fonti l'ora ce l'hanno gia'
  }

  // voce 754: errore in chiusura dopo «<DecodeFinished>» = decodifica completa; prima (stack overflow, 4/12) no
  void aCrashAfterTheEndIsNotAFailure ()
  {
    using nbm::late::decodeCompleted;
    QVERIFY (decodeCompleted ({"000015  -1  0.4 2403 ~  CQ 4I1FCI PK04\r", "<DecodeFinished>   0  37        0\r", ""}));
    QVERIFY (decodeCompleted ({"<DecodeFinished>   0   0        0\r"}));   // banda vuota, 0 righe
    QVERIFY (!decodeCompleted ({"000015  -1  0.4 2403 ~  CQ 4I1FCI PK04\r"}));
    QVERIFY (!decodeCompleted ({}));
  }

  void newsKeepTheirOwnLine ()
  {
    nbm::late::PeriodLine p;
    p.begin ("134345", "finale in 2144 ms, 41 righe note", {"MSHV", "beta8"});
    QCOMPARE (p.done ("134345", "beta8", {}), QString {});   // ha gia' scritto la sua riga
    p.done ("134345", "MSHV", "2698 ms, 29 righe");
    QCOMPARE (p.begin ("134400", "finale in 2000 ms, 50 righe note", {"beta8"}),
              QStringLiteral ("FASE TARDIVA 134400: avviata (finale in 2000 ms, 50 righe note; beta8); prima, 134345: niente di "
                              "nuovo da MSHV (2698 ms, 29 righe)"));
    p.done ("134400", "beta8", {});   // novita' da tutte: niente da aggiungere
    QCOMPARE (p.outcome (), QString {});
  }

  void aSourceThatNeverEndsIsNamed ()
  {
    nbm::late::PeriodLine p;
    p.begin ("220845", "finale in 2144 ms, 41 righe note", {"MSHV", "Decodium", "beta8"});
    p.done ("220845", "beta8", "3327 ms, 40 righe");
    QVERIFY (p.begin ("220900", "finale in 2200 ms, 43 righe note", {"MSHV", "beta8"})
             .endsWith ("; prima, 220845: niente di nuovo da beta8 (3327 ms, 40 righe); senza esito MSHV, Decodium"));
    // quella di prima arriva adesso: una riga sua, e il periodo in corso non ne risente
    QCOMPARE (p.done ("220845", "Decodium", "16000 ms, 40 righe"),
              QStringLiteral ("FASE TARDIVA 220845 (Decodium): 16000 ms, 40 righe, niente di nuovo"));
    QCOMPARE (p.done ("220845", "MSHV", {}), QString {});
    // chiusura o periodo saltato: l'esito esce lo stesso, una volta sola
    QCOMPARE (p.outcome (), QStringLiteral ("; prima, 220900: senza esito MSHV, beta8"));
    QCOMPARE (p.outcome (), QString {});
  }
};

QTEST_GUILESS_MAIN (TestNbmLateBatch)
#include "test_nbm_late_batch.moc"
