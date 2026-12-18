// IC8TEM-Claude (17/12, voce 483 seguito, IC8TEM: «Decodifica sempre fino a 4000 Hz»): il limite alto della decodifica
// e' almeno 4000 Hz anche con lo spettro di base 0-3000 Hz, e segue il bordo dello spettro quando va oltre
#include <QtTest>

#include "widgets/NbmDecodeBand.hpp"
#include "widgets/WaterfallScale.hpp"

static_assert (nbm::decodeband::highHz (3000) == 4000, "spettro di base 0-3000 Hz: decodifica fino a 4000 Hz");

class TestNbmDecodeBand : public QObject
{
  Q_OBJECT

  // dopo le due decodifiche iniziali che non contano
  static nbm::decodeband::BandGuard warm ()
  {
    nbm::decodeband::BandGuard g;
    g.observe (1000, 4000);
    g.observe (1000, 4000);
    return g;
  }

private Q_SLOTS:
  void atLeast4000 ()
  {
    using nbm::decodeband::highHz;
    QCOMPARE (highHz (3000), 4000);   // spettro di base della voce 483
    QCOMPARE (highHz (2636), 4000);
    QCOMPARE (highHz (3516), 4000);   // FT8, 800 px a 6 Bins/Pixel
    QCOMPARE (highHz (3999), 4000);
    QCOMPARE (highHz (0), 4000);      // spettro non ancora pronto
    QCOMPARE (highHz (-1), 4000);
  }

  void spectrumWiderWins ()
  {
    using nbm::decodeband::highHz;
    QCOMPARE (highHz (4000), 4000);
    QCOMPARE (highHz (4001), 4001);
    QCOMPARE (highHz (4500), 4500);
    QCOMPARE (highHz (5000), 5000);   // WideGraph::Fmax () non va oltre
  }

  // la cascata di base (FT8, 1024 px, Bins/Pixel scelti per 0-3000 Hz) finisce sotto 4000 Hz: la decodifica no
  void defaultWaterfallStillDecodesTo4000 ()
  {
    double const ft8BinHz = 1500.0 / 2048.0;
    int const bpp = WaterfallScale::binsPerPixelForSpanHz (3000.0, 1024, ft8BinHz);
    QCOMPARE (bpp, 4);
    int const spectrumHigh = int (1024 * bpp * ft8BinHz);
    QVERIFY (spectrumHigh < 4000);
    QCOMPARE (nbm::decodeband::highHz (spectrumHigh), 4000);
  }
  // voce 490, IC8TEM: «Ridurre solo se non ce la fa»: con la riduzione il minimo e' 3000 Hz
  void reducedFloor ()
  {
    using nbm::decodeband::highHz;
    QCOMPARE (highHz (3000, false), 4000);
    QCOMPARE (highHz (3000, true), 3000);
    QCOMPARE (highHz (2636, true), 3000);
    QCOMPARE (highHz (3516, true), 3516);   // spettro tra 3000 e 4000: si segue lo spettro, come prima della 483
    QCOMPARE (highHz (4500, true), 4500);   // spettro piu' largo scelto dall'operatore: vince sempre
    QCOMPARE (highHz (0, true), 3000);
    QVERIFY (nbm::decodeband::isHighHz (4000, 3000));
    QVERIFY (nbm::decodeband::isHighHz (3000, 3000));
    QVERIFY (!nbm::decodeband::isHighHz (3500, 3000));
    QVERIFY (nbm::decodeband::isHighHz (4500, 4500));
  }

  // le prime due decodifiche dopo l'avvio non contano (prova della 490: 7-17 s anche sull'i7)
  void startupIgnored ()
  {
    using G = nbm::decodeband::BandGuard;
    G g;
    QCOMPARE (g.observe (17483, 4000), G::Change::None);
    QCOMPARE (g.observe (9000, 4000), G::Change::None);
    for (int i = 0; i < 100; ++i) QCOMPARE (g.observe (1500, 4000), G::Change::None);
    QVERIFY (!g.reduced ());
  }

  // una sola decodifica lenta (antivirus) non riduce; due nelle ultime tre si'
  void reduceTwoOfThree ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    QCOMPARE (g.observe (4001, 4000), G::Change::None);
    QCOMPARE (g.observe (1500, 4000), G::Change::None);
    QCOMPARE (g.observe (1500, 4000), G::Change::None);    // la lenta e' uscita dalle ultime tre
    QCOMPARE (g.observe (4000, 4000), G::Change::None);    // proprio al limite: in tempo
    QVERIFY (!g.reduced ());
    QCOMPARE (g.observe (4500, 4000), G::Change::None);
    QCOMPARE (g.observe (6000, 4000), G::Change::Reduced); // due di fila
    QVERIFY (g.reduced ());
    QCOMPARE (g.observe (9000, 4000), G::Change::None);    // gia' ridotta: niente altro
  }

  // PC a cavallo del limite (in ritardo, in tempo, in ritardo): «2 di fila» non scattava mai (revisione)
  void alternatingLateReduces ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    QCOMPARE (g.observe (4200, 4000), G::Change::None);
    QCOMPARE (g.observe (3800, 4000), G::Change::None);
    QCOMPARE (g.observe (4200, 4000), G::Change::Reduced);
  }

  // il PC dell'operatore che ce la fa: mai ridotta
  void fastPcNeverReduces ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    for (int i = 0; i < 1000; ++i) QCOMPARE (g.observe (i % 7 ? 1500 : 3900, 4000), G::Change::None);
    QVERIFY (!g.reduced ());
  }

  // ritorno a 4000 dopo 20 decodifiche di fila sotto il 60%; una sopra azzera il conto
  void restoreAfterFastRun ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    g.observe (5000, 4000);
    g.observe (5000, 4000);
    QVERIFY (g.reduced ());
    for (int i = 0; i < 19; ++i) QCOMPARE (g.observe (2400, 4000), G::Change::None);   // 60%: conta
    QCOMPARE (g.observe (2401, 4000), G::Change::None);   // poco sopra il 60%: si ricomincia
    QCOMPARE (g.fastRun (), 0);
    for (int i = 0; i < 19; ++i) QCOMPARE (g.observe (1000, 4000), G::Change::None);
    QCOMPARE (g.observe (1000, 4000), G::Change::Restored);
    QVERIFY (!g.reduced ());
  }

  // PC al confine: ogni ricaduta subito dopo il ritorno raddoppia l'attesa, fino a 160
  void relapseDoublesWait ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    int expected = G::kRestoreBase;
    for (int round = 0; round < 6; ++round)
      {
        g.observe (5000, 4000);
        QCOMPARE (g.observe (5000, 4000), G::Change::Reduced);
        QCOMPARE (g.need (), expected);
        for (int i = 1; i < g.need (); ++i) QCOMPARE (g.observe (1000, 4000), G::Change::None);
        QCOMPARE (g.observe (1000, 4000), G::Change::Restored);
        expected = std::min (G::kRestoreMax, expected * 2);
      }
    QCOMPARE (g.need (), G::kRestoreMax);
  }

  // una ricaduta lontana dal ritorno non raddoppia
  void lateRelapseKeepsWait ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    g.observe (5000, 4000);
    g.observe (5000, 4000);
    for (int i = 0; i < G::kRestoreBase; ++i) g.observe (1000, 4000);
    QVERIFY (!g.reduced ());
    for (int i = 0; i < G::kRelapsePeriods; ++i) g.observe (3000, 4000);   // 40 decodifiche in tempo
    g.observe (5000, 4000);
    QCOMPARE (g.observe (5000, 4000), G::Change::Reduced);
    QCOMPARE (g.need (), G::kRestoreBase);
  }

  // nuovo modo o impostazioni: di nuovo 4000 Hz; il raddoppio resta
  void resetBackTo4000 ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    g.observe (5000, 4000);
    g.observe (5000, 4000);
    for (int i = 0; i < G::kRestoreBase; ++i) g.observe (1000, 4000);
    g.observe (5000, 4000);
    g.observe (5000, 4000);
    QCOMPARE (g.need (), 2 * G::kRestoreBase);
    g.reset ();
    QVERIFY (!g.reduced ());
    QCOMPARE (g.need (), 2 * G::kRestoreBase);
    QCOMPARE (g.observe (5000, 4000), G::Change::None);   // le prime due dopo il reset non contano
    QCOMPARE (g.observe (5000, 4000), G::Change::None);
    QCOMPARE (g.observe (5000, 4000), G::Change::None);   // una sola contata
    QCOMPARE (g.observe (5000, 4000), G::Change::Reduced);
  }

  void invalidInputIgnored ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    QCOMPARE (g.observe (-1, 4000), G::Change::None);
    QCOMPARE (g.observe (5000, 0), G::Change::None);
    QCOMPARE (g.observe (5000, 4000), G::Change::None);
    QCOMPARE (g.observe (-1, 4000), G::Change::None);    // non interrompe e non conta
    QCOMPARE (g.observe (5000, 4000), G::Change::Reduced);
  }
};

QTEST_GUILESS_MAIN (TestNbmDecodeBand)

#include "test_nbm_decode_band.moc"
