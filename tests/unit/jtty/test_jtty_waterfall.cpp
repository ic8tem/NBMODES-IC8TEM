#include <QtTest>
#include <QMouseEvent>
#include <QSignalSpy>

#include "commons.h"
#include "widgets/plotter.h"

namespace {
dec_data_t storage;
}
dec_data_t& dec_data = storage;
QVector<QColor> g_ColorTbl (256, Qt::black);

class TestablePlotter final : public CPlotter
{
public:
  using CPlotter::mouseDoubleClickEvent;
  using CPlotter::mousePressEvent;
  using CPlotter::mouseReleaseEvent;   // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (clic sulle etichette)

  TestablePlotter ()
  {
    setMode ("JTTY");
    setNsps (0, 6912);
    setCurrent (false);
    setPlot2dGain (0);
    setPlot2dZero (0);
    setCumulative (true);
    setLinearAvg (false);
    setReference (false);
    setQ65_Sync (false);
    setVHF (false);
    setSingleDecode (false);
    setFlatten (false, false);
    setWaterfallAvg (2);
    setBars (false);
    setTimestamp (1);
    setDiskUTC (-1);
    setDataFromDisk (false);
    setTol (100);
    resize (700, 350);
    show ();
    QCoreApplication::processEvents ();
  }

  void push (JttyWaterfallRow const& row)
  {
    std::array<float, 2048> values {};
    if (row.gap) values.fill (1.e30f);
    setJttyRow (row);
    draw (values.data (), true, false);
  }

  void clickRow (int row)
  {
    // G2: scala in basso, il waterfall parte da y = 0
    // IC8TEM-Claude (20/12, voce 544): da WSJT-X 7d57da0 (la riga si conta da waterfallTop (), qui 0)
    QMouseEvent event {QEvent::MouseButtonDblClick, QPointF (100, waterfallTop () + row),
                       Qt::LeftButton, Qt::LeftButton, Qt::NoModifier};
    mouseDoubleClickEvent (&event);
  }
};

class TestJttyWaterfall final : public QObject
{
  Q_OBJECT
private slots:
  void rowIdentitySurvivesAverageResizeAndReplot ()
  {
    TestablePlotter plotter;
    QSignalSpy selected (&plotter, &CPlotter::jttyDecodeAgainAtSample);
    qint64 const start = qint64 (1) << 34;
    plotter.push ({12, start, start + 6912, 180000, false});
    plotter.setWaterfallAvg (11);
    plotter.push ({12, start + 6912, start + 6912 + 38016, 183168, false});
    plotter.resize (1000, 450);
    QCoreApplication::processEvents ();
    plotter.replot ();
    plotter.clickRow (1);
    QCOMPARE (selected.size (), 1);
    QCOMPARE (selected[0][0].toULongLong (), quint64 (12));
    QCOMPARE (selected[0][1].toLongLong (), start + 6912);
    plotter.clickRow (0);
    QCOMPARE (selected.size (), 2);
    QCOMPARE (selected[1][1].toLongLong (), start + 6912 + 38016);
  }

  void gapsAndUnpopulatedRowsDoNotSelectUnrelatedAudio ()
  {
    TestablePlotter plotter;
    QSignalSpy selected (&plotter, &CPlotter::jttyDecodeAgainAtSample);
    plotter.push ({4, 0, 3456, 288, false});
    plotter.push ({4, 3456, 3456, 288, true});
    plotter.push ({5, 0, 3456, 190000, false});
    plotter.clickRow (1);
    plotter.clickRow (10);
    QCOMPARE (selected.size (), 0);
    plotter.clickRow (2);
    QCOMPARE (selected.size (), 1);
    QCOMPARE (selected[0][0].toULongLong (), quint64 (4));
    plotter.clickRow (0);
    QCOMPARE (selected.size (), 2);
    QCOMPARE (selected[1][0].toULongLong (), quint64 (5));
  }

  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (callsign labels), 7d57da0 (striscia sopra lo spettro),
  // 2dfa1ec (fondo solo sotto le etichette), 0d7be09 (jttyCallClicked) e 15de7da (prova indipendente dal font).
  // Geometria adattata a NBMODES: scala delle frequenze in basso, la cascata parte da y = 0 e lo spettro da
  // m_h1 - 30 (paintTo), quindi waterfallTop () e' 0 e la striscia finisce dove comincia lo spettro.
  static WaterfallCalls::Label label (QString const& call, float freq,
                                      WaterfallCalls::Kind kind = WaterfallCalls::Kind::Cq)
  {
    WaterfallCalls::Label l;
    l.call = call;
    l.freq = freq;
    l.width = WaterfallCalls::jttySignalWidth;
    l.kind = kind;
    return l;
  }

  void callStripSitsOnTheDividerAboveTheSpectrum ()
  {
    TestablePlotter plotter;
    plotter.resize (1500, 400);
    plotter.SetPercent2DScreen (30);               // WSJT-X's default: spectrum = 30 %
    QCoreApplication::processEvents ();
    QCOMPARE (plotter.waterfallTop (), 0);         // NBMODES: the waterfall starts at the top
    // NBMODES: spectrum 120 px, waterfall area m_h1 = 280, the spectrum is drawn from m_h1 - 30
    int const spectrumTop = (400 - 400 * 30 / 100) - 30;
    QCOMPARE (plotter.callStripTop () + CPlotter::callStripHeight, spectrumTop);
    plotter.SetPercent2DScreen (0);                // no spectrum (1 px): just above the frequency scale
    QCoreApplication::processEvents ();
    QCOMPARE (plotter.callStripTop () + CPlotter::callStripHeight, 400 - 1 - 30);
  }

  void aDoubleClickOnALabelDoesNotDecodeTheRowUnderIt ()
  {
    TestablePlotter plotter;
    plotter.setMode ("JTTY");
    plotter.resize (1500, 400);
    QCoreApplication::processEvents ();
    plotter.setCallLabels ({label ("K1ABC", 500)});
    QSignalSpy again (&plotter, &CPlotter::jttyDecodeAgainAtSample);
    auto const rect = plotter.callLabelRect ("K1ABC");
    QVERIFY (plotter.isOnCallLabel (rect.center ()));
    QMouseEvent twice {QEvent::MouseButtonDblClick, QPointF (rect.center ()),
                       Qt::LeftButton, Qt::LeftButton, Qt::NoModifier};
    plotter.mouseDoubleClickEvent (&twice);
    QCOMPARE (again.size (), 0);
  }

  void theStripBetweenLabelsIsNotACoveredArea ()
  {
    TestablePlotter plotter;
    plotter.setMode ("JTTY");
    plotter.resize (1500, 400);
    QCoreApplication::processEvents ();
    plotter.setCallLabels ({label ("K1ABC", 500)});
    auto const rect = plotter.callLabelRect ("K1ABC");
    // same height as the label, but well to the side of it: the waterfall is
    // visible there and a double click works as anywhere else on it
    QPoint const beside {rect.right () + 60, rect.center ().y ()};
    QVERIFY (!plotter.isOnCallLabel (beside));
    plotter.setCallLabels ({});
    QVERIFY (!plotter.isOnCallLabel (rect.center ()));   // no label: no covered area
  }

  void labelsAreShownInTheStripAndClickSelectsTheirSignal ()
  {
    TestablePlotter plotter;
    plotter.setMode ("JTTY");
    plotter.resize (1500, 400);
    QCoreApplication::processEvents ();
    plotter.setCallLabels ({label ("DL3WDG", 200), label ("K1ABC", 500),
                            label ("K2DEF", 800)});
    // Which labels fit depends on the font's metrics (they differ between
    // platforms), so only what is placed is checked here; the placement rules
    // are tested with fixed widths in test_jtty_waterfall_calls.
    auto const shown = plotter.shownCallLabels ();
    QVERIFY (!shown.isEmpty ());
    for (auto const& call : shown) {
      auto const rect = plotter.callLabelRect (call);
      QVERIFY (rect.top () >= plotter.callStripTop ());
      QVERIFY (rect.bottom () < plotter.callStripTop () + CPlotter::callStripHeight);
    }
    QHash<QString, int> const freqOf {{"DL3WDG", 200}, {"K1ABC", 500}, {"K2DEF", 800}};
    auto const call = shown.first ();
    QVERIFY (freqOf.contains (call));
    QSignalSpy freq (&plotter, &CPlotter::setFreq1);
    QSignalSpy clicked (&plotter, &CPlotter::jttyCallClicked);
    auto const rect = plotter.callLabelRect (call);
    QMouseEvent click {QEvent::MouseButtonRelease, QPointF (rect.center ()),
                       Qt::LeftButton, Qt::LeftButton, Qt::NoModifier};
    plotter.mouseReleaseEvent (&click);
    QCOMPARE (freq.size (), 1);
    QCOMPARE (freq[0][0].toInt (), freqOf[call]); // that signal's frequency, not the pixel
    QCOMPARE (clicked.size (), 1);                 // the call goes with it, for DX Call
    QCOMPARE (clicked[0][0].toString (), call);
    QCOMPARE (clicked[0][1].toInt (), freqOf[call]);
    plotter.setCallLabels ({});
    QVERIFY (plotter.shownCallLabels ().isEmpty ());
  }

  // IC8TEM-Claude (23/12, voce 726, da WSJT-X eaef134b2): fuori dalla parte visibile niente etichetta sul bordo
  void labelsOutsideTheVisibleSpanAreDropped ()
  {
    TestablePlotter plotter;
    plotter.setMode ("JTTY");
    plotter.setBinsPerPixel (4);
    plotter.setStartFreq (200);
    plotter.resize (1200, 400);
    QCoreApplication::processEvents ();
    plotter.setCallLabels ({label ("K1ABC", 500), label ("W1AW", 1000), label ("K2DEF", 2400), label ("N3GHI", 2800)});
    QCOMPARE (plotter.shownCallLabels (), (QStringList {"K1ABC", "W1AW", "K2DEF", "N3GHI"}));
    plotter.resize (500, 400);
    QCoreApplication::processEvents ();
    QCOMPARE (plotter.shownCallLabels (), (QStringList {"K1ABC", "W1AW"}));
    plotter.setStartFreq (700);
    QCoreApplication::processEvents ();
    QCOMPARE (plotter.shownCallLabels (), (QStringList {"W1AW"}));
  }

  void noStripLabelsOutsideJtty ()
  {
    TestablePlotter plotter;
    plotter.resize (1500, 400);
    QCoreApplication::processEvents ();
    plotter.setCallLabels ({label ("DL3WDG", 1000)});
    QCOMPARE (plotter.shownCallLabels ().size (), 1);
    plotter.setMode ("FT8");
    // in any other mode nothing is shown and nothing is a label to click
    QVERIFY (plotter.shownCallLabels ().isEmpty ());
    QVERIFY (!plotter.isOnCallLabel (plotter.callLabelRect ("DL3WDG").center ()));
    plotter.setMode ("JTTY");                       // and they are back in JTTY
    QCOMPARE (plotter.shownCallLabels ().size (), 1);
  }

  // IC8TEM-Claude (23/12, voce 737): in FT8 e FT4 solo se accese; clic semplice come sempre, doppio clic = la riga
  static WaterfallCalls::Label decoded (QString const& call, float freq)
  {
    auto l = label (call, freq);
    l.width = WaterfallCalls::ft8SignalWidth;
    l.line = "120000 -10  0.1 " + QString::number (int (freq)) + " ~  CQ " + call + " FN42";
    return l;
  }

  void ft8LabelsOnlyWhenTurnedOn ()
  {
    TestablePlotter plotter;
    plotter.setMode ("FT8");
    plotter.resize (1500, 400);
    QCoreApplication::processEvents ();
    plotter.setCallLabels ({decoded ("K1ABC", 1000)});
    auto const picture = [&plotter] {
        QImage img {plotter.size (), QImage::Format_RGB32};
        plotter.render (&img);
        return img;
      };
    auto const off = picture ();
    QVERIFY (plotter.shownCallLabels ().isEmpty ());
    plotter.setNbmDecodeCalls (true);
    QCOMPARE (plotter.shownCallLabels (), (QStringList {"K1ABC"}));
    QVERIFY (picture () != off);
    plotter.setMode ("FT4");
    QCOMPARE (plotter.shownCallLabels ().size (), 1);
    plotter.setMode ("Q65");
    QVERIFY (plotter.shownCallLabels ().isEmpty ());
    plotter.setMode ("FT8");
    plotter.setNbmDecodeCalls (false);
    QCOMPARE (picture (), off);                     // spente: lo Spettro di prima, pixel per pixel
  }

  void aDoubleClickOnAnFt8LabelIsTheLine ()
  {
    TestablePlotter plotter;
    plotter.setMode ("FT8");
    plotter.setNbmDecodeCalls (true);
    plotter.resize (1500, 400);
    QCoreApplication::processEvents ();
    auto const k1 = decoded ("K1ABC", 1000);
    plotter.setCallLabels ({k1});
    QSignalSpy freq (&plotter, &CPlotter::setFreq1), chosen (&plotter, &CPlotter::nbmCallActivated);
    QSignalSpy again (&plotter, &CPlotter::freezeDecode1), jtty (&plotter, &CPlotter::jttyCallClicked);
    auto const at = QPointF (plotter.callLabelRect ("K1ABC").center ());
    auto const send = [&plotter, at] (QEvent::Type type) {
        QMouseEvent e {type, at, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier};
        if (type == QEvent::MouseButtonPress) plotter.mousePressEvent (&e);
        else if (type == QEvent::MouseButtonRelease) plotter.mouseReleaseEvent (&e);
        else plotter.mouseDoubleClickEvent (&e);
      };
    send (QEvent::MouseButtonPress);
    send (QEvent::MouseButtonRelease);
    QCOMPARE (freq.size (), 1);                     // il clic semplice sceglie la frequenza, come sempre
    QCOMPARE (jtty.size (), 0);
    QCOMPARE (chosen.size (), 0);
    again.clear ();
    send (QEvent::MouseButtonDblClick);
    send (QEvent::MouseButtonRelease);
    QCOMPARE (chosen.size (), 1);
    QCOMPARE (chosen[0][0].toString (), k1.line);
    QCOMPARE (chosen[0][1].toString (), QString {"K1ABC"});
    QCOMPARE (freq.size (), 1);                     // il secondo rilascio non sposta la frequenza del QSO
    QCOMPARE (again.size (), 0);
    send (QEvent::MouseButtonPress);
    send (QEvent::MouseButtonRelease);
    QCOMPARE (freq.size (), 2);                     // e il clic dopo funziona di nuovo
    // fra i due clic li' e' arrivata un'altra stazione: non si chiama quella
    plotter.setCallLabels ({decoded ("K2DEF", 1000)});
    send (QEvent::MouseButtonDblClick);
    QCOMPARE (chosen.size (), 1);
    QCOMPARE (again.last ()[0].toInt (), 2);        // resta «decodifica qui», come altrove nella cascata
  }

  // PC vecchi: anche con la banda piena il disegno resta leggero
  void aFullBandIsCheapToDraw ()
  {
    TestablePlotter plotter;
    plotter.setMode ("FT8");
    plotter.resize (1500, 400);
    QCoreApplication::processEvents ();
    QVector<WaterfallCalls::Label> many;
    for (int i = 0; i < 80; ++i) many << decoded (QString {"K%1ABC"}.arg (i), 200 + 35 * i);
    plotter.setCallLabels (many);
    QImage img {plotter.size (), QImage::Format_RGB32};
    auto const cost = [&] {
        QPainter p {&img};
        QElapsedTimer t;
        t.start ();
        for (int i = 0; i < 100; ++i) plotter.paintTo (p);
        return t.nsecsElapsed () / 1e5;             // microsecondi per disegno
      };
    cost ();
    double const off = cost ();
    plotter.setNbmDecodeCalls (true);
    cost ();
    double const on = cost ();
    qInfo ("disegno: spente %.0f us, accese %.0f us, %d scritte", off, on, plotter.shownCallLabels ().size ());
    QVERIFY (on - off < 5000);
    // la striscia pronta segue scala e scritte
    auto const before = img;
    plotter.setStartFreq (700);
    cost ();
    QVERIFY (img != before);
    plotter.setStartFreq (0);
  }
};

QTEST_MAIN (TestJttyWaterfall)
#include "test_jtty_waterfall.moc"
