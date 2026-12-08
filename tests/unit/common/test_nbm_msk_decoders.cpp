// IC8TEM-Claude (6/12, voce 9c): decoder MSK144 automatici (tutti e due sui PC veloci, solo MSHV sui lenti).
#include <QtTest>
#include "widgets/NbmMskDecoders.hpp"

using nbm::MskDecoders;

class TestNbmMskDecoders : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void automatic_follows_the_pc ()
  {
    QCOMPARE (nbm::mskEffective (MskDecoders::Auto, false), MskDecoders::Both);
    QCOMPARE (nbm::mskEffective (MskDecoders::Auto, true), MskDecoders::Both);   // 8/12: sempre tutti e due
  }

  void manual_choice_wins ()
  {
    for (bool slow : {false, true})
      {
        QCOMPARE (nbm::mskEffective (MskDecoders::Both, slow), MskDecoders::Both);
        QCOMPARE (nbm::mskEffective (MskDecoders::Wsjtx, slow), MskDecoders::Wsjtx);
        QCOMPARE (nbm::mskEffective (MskDecoders::Mshv, slow), MskDecoders::Mshv);
      }
  }

  void slow_pc ()
  {
    QVERIFY (nbm::mskSlowPc (2, 0.0));     // il PC vecchio di riferimento
    QVERIFY (nbm::mskSlowPc (1, 0.0));
    QVERIFY (!nbm::mskSlowPc (4, 0.10));
    QVERIFY (nbm::mskSlowPc (8, 0.50));    // tanti core ma il decoder non sta dietro
    QVERIFY (!nbm::mskSlowPc (0, 0.0));    // numero di core sconosciuto: decide la misura
  }

  void keys_round_trip ()
  {
    for (auto d : {MskDecoders::Auto, MskDecoders::Both, MskDecoders::Wsjtx, MskDecoders::Mshv})
      QCOMPARE (nbm::mskDecodersFromKey (nbm::mskDecodersKey (d)), d);
    QCOMPARE (nbm::mskDecodersFromKey ({}), MskDecoders::Auto);
    QCOMPARE (nbm::mskDecodersFromKey ("boh"), MskDecoders::Auto);
  }
};

QTEST_GUILESS_MAIN (TestNbmMskDecoders)
#include "test_nbm_msk_decoders.moc"
