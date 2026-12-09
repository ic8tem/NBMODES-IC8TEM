// IC8TEM-Claude (9/12, voce 55): decodifica lo stesso con pochi blocchi audio mancanti (come JTDX).
#include <QtTest>

#include "Audio/ShortPeriodDecodePolicy.hpp"

namespace P = ShortPeriodDecodePolicy;

class TestShortPeriodDecodePolicy : public QObject
{
  Q_OBJECT

private:
  static constexpr int step = 3456;   // FT8/FT4: m_FFTSize = 6912 / 2, 0,288 s

  Q_SLOT void blocks_per_period ()
  {
    QCOMPARE (P::periodBlocks (15000, step), 52);
    QCOMPARE (P::periodBlocks (7500, step), 26);
    QCOMPARE (P::periodBlocks (15000, 0), 0);
    QCOMPARE (P::maxMissing (52), 6);
    QCOMPARE (P::maxMissing (26), 3);
  }

  Q_SLOT void ft8_decodes_with_46_of_52 ()
  {
    for (int stop : {48, 49, 50})
      {
        QCOMPARE (P::minimumBlocks (52, stop), 46);
        QVERIFY (P::decodeAnyway (46, stop, 52));
        QVERIFY (P::decodeAnyway (stop - 1, stop, 52));
        QVERIFY (!P::decodeAnyway (45, stop, 52));     // 7 mancanti: periodo perso, solo l'avviso
        QVERIFY (!P::decodeAnyway (stop, stop, 52));   // passo raggiunto: decodifica normale
      }
    QVERIFY (!P::decodeAnyway (20, 50, 52));            // Monitor acceso a meta' periodo
  }

  Q_SLOT void ft4_tolerates_one_block_before_its_stop ()
  {
    QCOMPARE (P::minimumBlocks (26, 21), 20);
    QVERIFY (P::decodeAnyway (20, 21, 26));
    QVERIFY (!P::decodeAnyway (19, 21, 26));
    QVERIFY (!P::decodeAnyway (21, 21, 26));
  }

  Q_SLOT void degenerate_inputs_never_decode ()
  {
    QVERIFY (!P::decodeAnyway (0, 0, 52));
    QVERIFY (!P::decodeAnyway (0, 1, 52));
    QVERIFY (!P::decodeAnyway (46, 50, 0));
    QVERIFY (!P::decodeAnyway (0, 2, 2));
  }

  Q_SLOT void is_usable_at_compile_time ()
  {
    static_assert (P::decodeAnyway (46, 50, P::periodBlocks (15000, step)), "");
    static_assert (!P::decodeAnyway (45, 50, P::periodBlocks (15000, step)), "");
  }
};

QTEST_GUILESS_MAIN (TestShortPeriodDecodePolicy)

#include "test_short_period_decode_policy.moc"
