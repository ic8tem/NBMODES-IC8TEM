#include <algorithm>
// IC8TEM-Claude (6/12, benchmark dei decoder FT8): lettura del riepilogo scritto dal decoder
// (lib/nbm_srcstat.f90, formato i6.6,1x,i3,9(1x,i5)) e riga del CSV.
#include <QtTest>
#include "widgets/NbmDecoderBench.hpp"

using namespace nbm::decoderBench;

class TestNbmDecoderBench : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void parsesDecoderFile ()
  {
    // come lo scrive il Fortran: nutc nzhsym totale b8p1 b8p2 b8p3 ldpc sd s altre
    Sources s;
    QVERIFY (parse (QStringLiteral ("133430  50    23     0     0     0    18     2     1     2\n"), &s));
    QCOMPARE (s.nutc, 133430);
    QCOMPARE (s.nzhsym, 50);
    QCOMPARE (s.total, 23);
    QCOMPARE (s.b8Sum (), 0);
    QCOMPARE (s.ldpc, 18);
    QCOMPARE (s.sd, 2);
    QCOMPARE (s.s, 1);
    QCOMPARE (s.other, 2);
    QCOMPARE (s.decoder (), QStringLiteral ("multithread"));
  }

  void beta8Passes ()
  {
    Sources s;
    QVERIFY (parse (QStringLiteral ("000015  50    12     9     2     1     0     0     0     0"), &s));
    QCOMPARE (s.nutc, 15);
    QCOMPARE (s.b8Sum (), 12);
    QCOMPARE (s.decoder (), QStringLiteral ("beta8"));
    QCOMPARE (csvLine ("2026-12-06", "20m", 14.074, "FT8", s),
              QStringLiteral ("2026-12-06;00:00:15;20m;14.074000;FT8;beta8;12;9;2;1;12;0;0;0;0;0"));
  }

  void rejectsBadLines ()
  {
    Sources s;
    QVERIFY (!parse (QString {}, &s));
    QVERIFY (!parse (QStringLiteral ("133430 50 23"), &s));                    // troppo corta
    QVERIFY (!parse (QStringLiteral ("133430 50 x 0 0 0 0 0 0 0"), &s));     // non numerica
    QVERIFY (!parse (QStringLiteral ("133430 50 -1 0 0 0 0 0 0 0"), &s));    // negativa
    QVERIFY (!parse (QStringLiteral ("133430 50 1 0 0 0 0 0 0 0"), nullptr));
  }

  // IC8TEM-Claude (7/12): colonne piene a sinistra nell'ordine dei decoder, vuote a destra
  void columnOrder ()
  {
    auto const multi = displayOrder (false);
    auto const b8 = displayOrder (true);
    QCOMPARE (multi.size (), int (ColumnCount) - 1);   // senza superldpc (voce 757)
    QCOMPARE (b8.size (), int (ColumnCount) - 1);   // senza superldpc (voce 757)
    QCOMPARE (multi.mid (7, 4), (QVector<int> {LdpcCol, SdCol, Ft8sCol, OtherCol}));
    QCOMPARE (b8.mid (7, 5), (QVector<int> {B8P1, B8P2, B8P3, B8Sum, OtherCol}));
    QCOMPARE (multi.last (), int (B8Sum));
    QCOMPARE (b8.last (), int (Ft8sCol));
    QVERIFY (notInDecoder (B8P1, "multithread"));
    QVERIFY (!notInDecoder (SdCol, "multithread"));
    QVERIFY (notInDecoder (LdpcCol, "beta8"));
    QVERIFY (!notInDecoder (OtherCol, "beta8"));
    QVERIFY (!notInDecoder (B8P2, "-"));
    // IC8TEM-Claude (16/12): multithread con b8 in aggiunta: tutte le colonne hanno un numero
    QVERIFY (!notInDecoder (B8P1, "multithread+b8"));
    QVERIFY (!notInDecoder (SdCol, "multithread+b8"));
    QCOMPARE (origin (LdpcCol, false), QStringLiteral ("1° JTDX"));
    QCOMPARE (origin (SdCol, false), QStringLiteral ("2° MSHV"));
    QCOMPARE (origin (B8P3, true), QStringLiteral ("3° WSJT-X b8"));
    QVERIFY (origin (TotalCol, false).isEmpty ());
    // l'ordine mostrato e il CSV restano coerenti: ogni colonna una volta sola
    auto sorted = multi; std::sort (sorted.begin (), sorted.end ());
    for (int c = 0; c < sorted.size (); ++c) QCOMPARE (sorted[c], c < SldpcCol ? c : c + 1);   // SldpcCol non si mostra (voce 757)
    QCOMPARE (int (ColumnCount), csvHeader ().size ());
  }

  void emptyPeriod ()
  {
    Sources s;
    QVERIFY (parse (QStringLiteral ("101500  50     0     0     0     0     0     0     0     0     0"), &s));
    QCOMPARE (s.decoder (), QStringLiteral ("-"));
    Sources both;
    QVERIFY (parse (QStringLiteral ("101515  49    30     2     1     0    20     3     2     1     1"), &both));
    QCOMPARE (both.decoder (), QStringLiteral ("multithread+b8"));
    QCOMPARE (csvHeader ().size (), csvLine ("2026-12-06", "2m", 144.174, "FT8", s).split (';').size ());
  }
};

QTEST_GUILESS_MAIN (TestNbmDecoderBench)
#include "test_nbm_decoder_bench.moc"
