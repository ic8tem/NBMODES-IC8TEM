// IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
// grandezza delle scritte»): misure del display MS in finestra a parte e passo delle etichette della scala dei secondi
// (funzioni pure di widgets/NbmPingSize.hpp). Il carattere non cambia: cambia solo quante etichette stanno sulla scala.
#include <QtTest>
#include "widgets/NbmPingSize.hpp"

namespace ps = nbm::pingsize;

class TestNbmPingSize : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // la misura di partenza e' piu' piccola di almeno il 33% in larghezza e in altezza
  void default_size_is_33_percent_smaller ()
  {
    QVERIFY (ps::shrinkPercent (ps::kOldWidth, ps::kDefaultWidth) >= 33);
    QVERIFY (ps::shrinkPercent (ps::kOldHeight, ps::kDefaultHeight) >= 33);
    QCOMPARE (ps::shrinkPercent (1240, 820), 33);
    QCOMPARE (ps::shrinkPercent (880, 570), 35);
    QCOMPARE (ps::shrinkPercent (100, 100), 0);
    QCOMPARE (ps::shrinkPercent (0, 50), 0);   // misura vecchia nulla: niente divisioni per zero
  }

  // margini e altezze dei pannelli: piu' stretti di prima, mai a zero
  void panel_measures_shrink ()
  {
    QVERIFY (ps::kPanelLeft < ps::kOldPanelLeft && ps::kPanelLeft > 0);
    QVERIFY (ps::kPanelRight > 0);
    QVERIFY (ps::kPanelMinHeight < ps::kOldPanelMinHeight);
    // la cascata guadagna almeno 30 px di larghezza a parita' di finestra
    QVERIFY (ps::kOldPanelLeft - ps::kPanelLeft >= 30);
    // due pannelli al loro minimo stanno largamente dentro l'altezza di partenza
    QVERIFY (2 * ps::kPanelMinHeight < ps::kDefaultHeight / 2);
  }

  // con tanto posto: un'etichetta al secondo, come prima della voce 464
  void wide_plot_labels_every_second ()
  {
    QCOMPARE (ps::axisLabelStep (30.0, 1500 - 58, 14), 1.0);   // la foto di IC8TEM: circa 1500 px di finestra
    QCOMPARE (ps::axisLabelStep (30.0, 820 - 28, 14), 1.0);   // la misura di partenza: 26 px al secondo per un'etichetta di 14
    QCOMPARE (ps::axisLabelStep (15.0, 400, 14), 1.0);        // periodo da 15 s
  }

  // finestra stretta: le etichette si diradano (ogni 2, poi 5 s) invece di sovrapporsi
  void narrow_plot_labels_thin_out ()
  {
    QCOMPARE (ps::axisLabelStep (30.0, 500, 14), 2.0);   // 16,7 px/s: ogni secondo non ci sta (14+6), ogni 2 s si'
    QCOMPARE (ps::axisLabelStep (30.0, 300, 14), 2.0);   // 10 px/s: 20 px ogni 2 s
    QCOMPARE (ps::axisLabelStep (30.0, 200, 14), 5.0);   // 6,7 px/s: 33 px ogni 5 s
    QCOMPARE (ps::axisLabelStep (30.0, 90, 14), 10.0);
    QCOMPARE (ps::axisLabelStep (30.0, 45, 14), 15.0);
  }

  // per qualunque larghezza e qualunque etichetta due etichette vicine non si toccano (a meno del passo piu' lungo)
  void labels_never_overlap_and_step_is_monotonic ()
  {
    static double const allowed[] {1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0};
    for (double const T : {15.0, 30.0})
      for (int labelPx : {8, 14, 22, 30})
        {
          double previous = 0;
          for (int width = 2000; width >= 20; width -= 10)
            {
              double const s = ps::axisLabelStep (T, width, labelPx);
              QVERIFY2 (std::find (std::begin (allowed), std::end (allowed), s) != std::end (allowed), "passo fuori serie");
              if (s < allowed[6])
                QVERIFY2 (s * width / T >= labelPx + 6 - 1e-9, qPrintable (QString ("etichette sovrapposte: T %1, larghezza %2, etichetta %3, passo %4").arg (T).arg (width).arg (labelPx).arg (s)));
              QVERIFY2 (s >= previous, "restringendo la cascata il passo non puo' diminuire");
              previous = s;
            }
        }
  }

  // casi senza senso: passo piu' lungo, mai zero ne' divisioni per zero
  void degenerate_inputs ()
  {
    QCOMPARE (ps::axisLabelStep (0.0, 500, 14), 60.0);
    QCOMPARE (ps::axisLabelStep (30.0, 0, 14), 60.0);
    QCOMPARE (ps::axisLabelStep (30.0, -5, 14), 60.0);
  }

  // quali tacche hanno l'etichetta
  void label_positions ()
  {
    for (double t : {0.0, 2.0, 4.0, 10.0, 30.0}) QVERIFY (ps::axisLabelAt (t, 2.0));
    for (double t : {1.0, 3.0, 29.0, 0.5}) QVERIFY (!ps::axisLabelAt (t, 2.0));
    for (double t : {0.0, 5.0, 15.0, 30.0}) QVERIFY (ps::axisLabelAt (t, 5.0));
    for (double t : {1.0, 2.0, 4.0, 29.0}) QVERIFY (!ps::axisLabelAt (t, 5.0));
    QVERIFY (ps::axisLabelAt (0.1 * 30, 1.0));   // 3,0000000000000004 e' ancora il secondo 3
    QVERIFY (!ps::axisLabelAt (1.0, 0.0));       // passo nullo (ingrandimento nascosto): nessuna etichetta da questa funzione
    // le etichette di una scala 0-30 s con passo 5: sette (0, 5, 10, 15, 20, 25, 30)
    int n = 0;
    for (double t = 0; t <= 30 + 1e-6; t += 1.0) n += ps::axisLabelAt (t, 5.0) ? 1 : 0;
    QCOMPARE (n, 7);
  }
};

QTEST_GUILESS_MAIN (TestNbmPingSize)
#include "test_nbm_ping_size.moc"
