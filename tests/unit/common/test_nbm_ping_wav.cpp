// IC8TEM-Claude (6/12, voce 9a): spezzoni WAV dei ping MSK144 decodificati.
#include <QtTest>
#include "widgets/NbmPingWav.hpp"

class TestNbmPingWav : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void one_ping_is_five_seconds ()
  {
    auto const s = nbm::pingSlices ({7.3}, 12000, 30 * 12000);
    QCOMPARE (s.size (), 1);
    QCOMPARE (s[0].first, int (std::floor (6.3 * 12000)));   // voce 148: 1 s prima, 4 s dopo
    QCOMPARE (s[0].first + s[0].count, int (std::ceil (11.3 * 12000)));
    QCOMPARE (s[0].t, 7.3);
  }

  void close_decodes_share_one_file ()
  {
    // due righe dello stesso ping (W e M della doppia passata) e un ping lontano, in ordine sparso
    auto const s = nbm::pingSlices ({20.0, 7.3, 7.6}, 12000, 30 * 12000);
    QCOMPARE (s.size (), 2);
    QCOMPARE (s[0].t, 7.3);
    QCOMPARE (s[0].first + s[0].count, int (std::ceil (11.6 * 12000)));
    QCOMPARE (s[1].t, 20.0);
  }

  void clipped_at_the_edges ()
  {
    auto const s = nbm::pingSlices ({0.1, 29.5}, 12000, 30 * 12000);
    QCOMPARE (s.size (), 2);
    QCOMPARE (s[0].first, 0);
    QCOMPARE (s[1].first + s[1].count, 30 * 12000);
    QCOMPARE (s[0].count, 5 * 12000);   // voce 148: al bordo restano 5 s (JT6M vuole almeno 3,9 s)
    QCOMPARE (s[1].count, 5 * 12000);
  }

  void nothing_to_save ()
  {
    QVERIFY (nbm::pingSlices ({}, 12000, 360000).isEmpty ());
    QVERIFY (nbm::pingSlices ({-1.0}, 12000, 360000).isEmpty ());
    QVERIFY (nbm::pingSlices ({40.0}, 12000, 360000).isEmpty ());   // oltre l'audio disponibile
    QVERIFY (nbm::pingSlices ({5.0}, 12000, 0).isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmPingWav)
#include "test_nbm_ping_wav.moc"
