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
    // come lo scrive il Fortran: nutc nzhsym totale b8p1 b8p2 b8p3 ldpc sldpc sd s altre
    Sources s;
    QVERIFY (parse (QStringLiteral ("133430  50    23     0     0     0    15     3     2     1     2\n"), &s));
    QCOMPARE (s.nutc, 133430);
    QCOMPARE (s.nzhsym, 50);
    QCOMPARE (s.total, 23);
    QCOMPARE (s.b8Sum (), 0);
    QCOMPARE (s.ldpc, 15);
    QCOMPARE (s.sldpc, 3);
    QCOMPARE (s.sd, 2);
    QCOMPARE (s.s, 1);
    QCOMPARE (s.other, 2);
    QCOMPARE (s.decoder (), QStringLiteral ("multithread"));
  }

  void beta8Passes ()
  {
    Sources s;
    QVERIFY (parse (QStringLiteral ("000015  50    12     9     2     1     0     0     0     0     0"), &s));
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
    QVERIFY (!parse (QStringLiteral ("133430 50 x 0 0 0 0 0 0 0 0"), &s));     // non numerica
    QVERIFY (!parse (QStringLiteral ("133430 50 -1 0 0 0 0 0 0 0 0"), &s));    // negativa
    QVERIFY (!parse (QStringLiteral ("133430 50 1 0 0 0 0 0 0 0 0"), nullptr));
  }

  void emptyPeriod ()
  {
    Sources s;
    QVERIFY (parse (QStringLiteral ("101500  50     0     0     0     0     0     0     0     0     0"), &s));
    QCOMPARE (s.decoder (), QStringLiteral ("-"));
    QCOMPARE (csvHeader ().size (), csvLine ("2026-12-06", "2m", 144.174, "FT8", s).split (';').size ());
  }
};

QTEST_GUILESS_MAIN (TestNbmDecoderBench)
#include "test_nbm_decoder_bench.moc"
