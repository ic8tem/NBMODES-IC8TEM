// IC8TEM-Claude (17/12, voce 483 seguito, IC8TEM: «Decodifica sempre fino a 4000 Hz»): il limite alto della decodifica
// e' almeno 4000 Hz anche con lo spettro di base 0-3000 Hz, e segue il bordo dello spettro quando va oltre
#include <QtTest>

#include "widgets/NbmDecodeBand.hpp"
#include "NbmDecodeLoad.hpp"
#include "widgets/WaterfallScale.hpp"

static_assert (nbm::decodeband::highHz (3000) == 4000, "spettro di base 0-3000 Hz: decodifica fino a 4000 Hz");

class TestNbmDecodeBand : public QObject
{
  Q_OBJECT

  // dopo le due decodifiche iniziali che non contano
  static nbm::decodeband::BandGuard warm ()
  {
    nbm::decodeband::BandGuard g;
    g.observe (1000, 4000, true);
    g.observe (1000, 4000, true);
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

  // le prime due decodifiche dopo l'avvio non contano (prova della 490: 5-17 s anche sull'i7)
  void startupIgnored ()
  {
    using G = nbm::decodeband::BandGuard;
    G g;
    QCOMPARE (g.observe (17483, 4000, true), G::Change::None);
    QCOMPARE (g.observe (9000, 4000, true), G::Change::None);
    for (int i = 0; i < 100; ++i) QCOMPARE (g.observe (1500, 4000, true), G::Change::None);
    QVERIFY (!g.reduced ());
  }

  // la banda e' il primo gradino: si riduce alla prima decodifica oltre il tempo
  void firstLateReduces ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    QCOMPARE (g.observe (4000, 4000, true), G::Change::None);     // proprio al limite: in tempo
    QCOMPARE (g.observe (4001, 4000, true), G::Change::Reduced);
    QVERIFY (g.reduced ());
    QCOMPARE (g.observe (9000, 4000, false), G::Change::None);    // gia' ridotta: il resto lo fa il regolatore
    // anche con il regolatore gia' salito (avvio lento): la banda viene prima di altri cicli e sensibilita'
    G h = warm ();
    QCOMPARE (h.observe (4500, 4000, false), G::Change::Reduced);
  }

  void fastPcNeverReduces ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    for (int i = 0; i < 1000; ++i) QCOMPARE (g.observe (i % 7 ? 1500 : 3900, 4000, true), G::Change::None);
    QVERIFY (!g.reduced ());
  }

  // ritorno a 4000 dopo 20 decodifiche di fila sotto il 60%; una sopra azzera il conto
  void restoreAfterFastRun ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    QCOMPARE (g.observe (5000, 4000, true), G::Change::Reduced);
    for (int i = 0; i < 19; ++i) QCOMPARE (g.observe (2400, 4000, true), G::Change::None);   // 60%: conta
    QCOMPARE (g.observe (2401, 4000, true), G::Change::None);   // poco sopra il 60%: si ricomincia
    QCOMPARE (g.fastRun (), 0);
    for (int i = 0; i < 19; ++i) QCOMPARE (g.observe (1000, 4000, true), G::Change::None);
    QCOMPARE (g.observe (1000, 4000, true), G::Change::Restored);
    QVERIFY (!g.reduced ());
  }

  // la banda torna per ultima: finche' il regolatore non e' a zero le decodifiche veloci non contano
  void restoreWaitsForGovernor ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    g.observe (5000, 4000, true);
    for (int i = 0; i < 100; ++i) QCOMPARE (g.observe (1000, 4000, false), G::Change::None);
    QCOMPARE (g.fastRun (), 0);
    for (int i = 0; i < 10; ++i) g.observe (1000, 4000, true);
    QCOMPARE (g.observe (1000, 4000, false), G::Change::None);   // il regolatore risale: si ricomincia
    QCOMPARE (g.fastRun (), 0);
    for (int i = 0; i < 19; ++i) QCOMPARE (g.observe (1000, 4000, true), G::Change::None);
    QCOMPARE (g.observe (1000, 4000, true), G::Change::Restored);
  }

  // PC al confine: ogni ricaduta subito dopo il ritorno raddoppia l'attesa, fino a 160
  void relapseDoublesWait ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    int expected = G::kRestoreBase;
    for (int round = 0; round < 6; ++round)
      {
        QCOMPARE (g.observe (5000, 4000, true), G::Change::Reduced);
        QCOMPARE (g.need (), expected);
        for (int i = 1; i < g.need (); ++i) QCOMPARE (g.observe (1000, 4000, true), G::Change::None);
        QCOMPARE (g.observe (1000, 4000, true), G::Change::Restored);
        expected = std::min (G::kRestoreMax, expected * 2);
      }
    QCOMPARE (g.need (), G::kRestoreMax);
  }

  // una ricaduta lontana dal ritorno non raddoppia
  void lateRelapseKeepsWait ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    g.observe (5000, 4000, true);
    for (int i = 0; i < G::kRestoreBase; ++i) g.observe (1000, 4000, true);
    QVERIFY (!g.reduced ());
    for (int i = 0; i < G::kRelapsePeriods; ++i) g.observe (3000, 4000, true);   // 40 decodifiche in tempo
    QCOMPARE (g.observe (5000, 4000, true), G::Change::Reduced);
    QCOMPARE (g.need (), G::kRestoreBase);
  }

  // nuovo modo o impostazioni: di nuovo 4000 Hz e attesa da capo (revisione: l'attesa dell'FT4 non vale per l'FT8)
  void resetBackTo4000 ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    g.observe (5000, 4000, true);
    for (int i = 0; i < G::kRestoreBase; ++i) g.observe (1000, 4000, true);
    g.observe (5000, 4000, true);
    QCOMPARE (g.need (), 2 * G::kRestoreBase);
    g.reset ();
    QVERIFY (!g.reduced ());
    QVERIFY (g.skipping ());
    QCOMPARE (g.need (), G::kRestoreBase);
    QCOMPARE (g.observe (5000, 4000, true), G::Change::None);   // le prime due dopo il reset non contano
    QCOMPARE (g.observe (5000, 4000, true), G::Change::None);
    QCOMPARE (g.observe (5000, 4000, true), G::Change::Reduced);
  }

  void invalidInputIgnored ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    QCOMPARE (g.observe (-1, 4000, true), G::Change::None);
    QCOMPARE (g.observe (5000, 0, true), G::Change::None);
    QVERIFY (!g.reduced ());
    QCOMPARE (g.observe (5000, 4000, true), G::Change::Reduced);
  }

  // revisione: un PC veloce con un picco ogni tanto non resta a 160 per sempre: 160 decodifiche in tempo dimezzano
  void calmHalvesWait ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    for (int round = 0; round < 4; ++round)
      {
        g.observe (5000, 4000, true);
        for (int i = 0; i < g.need (); ++i) g.observe (1000, 4000, true);
      }
    QCOMPARE (g.need (), 8 * G::kRestoreBase);
    for (int i = 0; i < G::kCalmPeriods - 1; ++i) g.observe (2000, 4000, true);
    QCOMPARE (g.need (), 8 * G::kRestoreBase);
    g.observe (2000, 4000, true);
    QCOMPARE (g.need (), 4 * G::kRestoreBase);
    for (int i = 0; i < 10 * G::kCalmPeriods; ++i) g.observe (2000, 4000, true);
    QCOMPARE (g.need (), G::kRestoreBase);   // mai sotto la base
  }

  // revisione: con lo spettro oltre 4000 Hz la riduzione non cambia il limite: non si segna e non resta in memoria
  void notEffectiveNotRemembered ()
  {
    using G = nbm::decodeband::BandGuard;
    G g = warm ();
    QCOMPARE (g.observe (5000, 4000, true, false), G::Change::None);
    QVERIFY (!g.reduced ());
    QCOMPARE (g.observe (5000, 4000, true), G::Change::Reduced);   // spettro di nuovo stretto: si riduce ora
    QCOMPARE (g.observe (5000, 4000, false, false), G::Change::None);   // spettro allargato mentre era ridotta
    QVERIFY (g.reduced ());   // revisione: resta ridotta, se no tornava a 4000 con il regolatore sopra lo 0
    for (int i = 0; i < 40; ++i) QCOMPARE (g.observe (1000, 4000, true, false), G::Change::None);   // spettro largo: non si conta
    QVERIFY (g.reduced ());
    for (int i = 1; i < G::kRestoreBase; ++i) QCOMPARE (g.observe (1000, 4000, true), G::Change::None);
    QCOMPARE (g.observe (1000, 4000, true), G::Change::Restored);   // di nuovo stretto: 20 veloci, poi 4000
  }

  void spareOnlyWhenLimitChanges ()
  {
    using G = nbm::decodeband::BandGuard;
    using nbm::decodeband::governorSpare;
    QCOMPARE (governorSpare (G::Change::Reduced, true), 1);
    QCOMPARE (governorSpare (G::Change::Reduced, false), 0);   // spettro oltre 4000 Hz: il regolatore sale come prima
    QCOMPARE (governorSpare (G::Change::None, true), 0);
    QCOMPARE (governorSpare (G::Change::Restored, true), 0);
  }

  // banda e regolatore insieme, come in MainWindow::nbmObserveDecodeTime: prima la banda, poi cicli e sensibilita';
  // al ritorno prima il regolatore torna a zero, poi la banda
  void bandFirstThenGovernor ()
  {
    using G = nbm::decodeband::BandGuard;
    G band;
    nbm::DecodeLoadGovernor gov;
    auto step = [&] (qint64 ms) {
      bool const skip = band.skipping ();
      auto const c = band.observe (ms, 4000, gov.level () == 0);
      if (!skip) gov.observe (ms, 4000, 7, nbm::kThinSteps, nbm::decodeband::governorSpare (c, true));
      return c;
    };
    // revisione: avvio lento (prova della 490 sull'i7): non conta per nessuno dei due
    QCOMPARE (step (17483), G::Change::None);
    QCOMPARE (step (9000), G::Change::None);
    QCOMPARE (gov.level (), 0);
    QVERIFY (!band.reduced ());
    QCOMPARE (step (4500), G::Change::Reduced);
    QCOMPARE (gov.level (), 0);                 // la prima in ritardo toglie solo la banda
    QCOMPARE (step (4500), G::Change::None);
    QCOMPARE (gov.level (), 1);                 // la seconda il primo gradino del regolatore
    int toZero = 0;
    while (gov.level () > 0) {QCOMPARE (step (1000), G::Change::None); ++toZero;}
    QCOMPARE (toZero, 6);
    QVERIFY (band.reduced ());                  // regolatore a zero, banda ancora a 3000
    for (int i = 1; i < G::kRestoreBase; ++i) QCOMPARE (step (1000), G::Change::None);
    QCOMPARE (step (1000), G::Change::Restored);
    // «Prima i 3000 Hz»: anche molto oltre il tempo (oltre il 175%) la prima in ritardo toglie solo la banda; il
    // regolatore sale solo con le decodifiche dopo, a 3000 Hz, ancora in ritardo
    G b2 = warm ();
    nbm::DecodeLoadGovernor g2;
    auto const c = b2.observe (7100, 4000, true);
    QCOMPARE (c, G::Change::Reduced);
    QVERIFY (!g2.observe (7100, 4000, 7, nbm::kThinSteps, nbm::decodeband::governorSpare (c, true)));
    QCOMPARE (g2.level (), 0);
    auto const c2 = b2.observe (5400, 4000, true);
    QVERIFY (g2.observe (5400, 4000, 7, nbm::kThinSteps, nbm::decodeband::governorSpare (c2, true)));
    QCOMPARE (g2.level (), 1);                  // la prima a 3000 Hz in ritardo: un gradino, non il salto
    auto const c3 = b2.observe (5400, 4000, true);
    g2.observe (5400, 4000, 7, nbm::kThinSteps, nbm::decodeband::governorSpare (c3, true));
    QCOMPARE (g2.level (), nbm::kThinSteps);    // la seconda a 3000 Hz oltre il 125%: salto ai candidati come prima
  }
};

QTEST_GUILESS_MAIN (TestNbmDecodeBand)

#include "test_nbm_decode_band.moc"
