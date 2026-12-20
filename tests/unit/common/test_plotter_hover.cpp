// IC8TEM-Claude (19/12, voce 542): con il mouse sulla cascata (disegno sulla CPU) si ridisegnano solo le strisce delle
// linee bianche vecchie e nuove (CPlotter::refreshHover). La prova fa come lo schermo: tiene un'immagine e a ogni
// movimento ci copia sopra solo la regione ridisegnata; alla fine deve essere identica al disegno intero, anche dopo
// che il mouse esce e rientra (leaveEvent non ridisegna: le linee vecchie restano a video e vanno cancellate).
// Misura anche il tempo di un ridisegno intero e di uno delle sole strisce (riga «MISURA» nell'uscita).
#include <QtTest>
#include <QElapsedTimer>
#include <QPainter>
#include <array>

#include "commons.h"
#include "widgets/plotter.h"

namespace {
dec_data_t storage {};
}
dec_data_t& dec_data = storage;
QVector<QColor> g_ColorTbl (256, Qt::black);

class TestPlotterHover final : public QObject
{
  Q_OBJECT

  static void setup (CPlotter& p)
  {
    for (int i = 0; i < 256; ++i) g_ColorTbl[i] = QColor {i, (i * 7) % 256, 255 - i};
    p.setMode ("FT8");
    p.setNsps (15., 6912);
    p.setCurrent (false);
    p.setCumulative (false);
    p.setLinearAvg (false);
    p.setReference (false);
    p.setQ65_Sync (false);
    p.setVHF (false);
    p.setSingleDecode (false);
    p.setFlatten (false, false);
    p.setWaterfallAvg (2);
    p.setBars (true);
    p.setTimestamp (1);
    p.setDiskUTC (123456);
    p.setDataFromDisk (true);
    p.setRxBand ("20m");
    p.setTol (100);
    p.setRxFreq (1500);
    p.setTxFreq (1200);
    p.resize (1600, 400);
    p.setAttribute (Qt::WA_DontShowOnScreen);
    p.show ();
    QCoreApplication::processEvents ();
    // un po' di cascata vera, non tutta nera
    std::array<float, 2048> v {};
    for (int row = 0; row < 120; ++row)
      {
        for (int i = 0; i < int (v.size ()); ++i) v[i] = float ((i * 13 + row * 7) % 97);
        p.draw (v.data (), true, false);
      }
    QCoreApplication::processEvents ();
  }

  static QImage full (CPlotter& p)
  {
    QImage img {p.size (), QImage::Format_ARGB32_Premultiplied};
    img.fill (Qt::magenta);
    p.render (&img);
    return img;
  }

  static void move (CPlotter& p, int x)
  {
    QMouseEvent ev {QEvent::MouseMove, QPointF (x, 200), Qt::NoButton, Qt::NoButton, Qt::NoModifier};
    QCoreApplication::sendEvent (&p, &ev);
  }

  // lo «schermo»: si copia dal disegno intero solo la regione che il plotter ha chiesto di ridisegnare
  static void paintRegion (CPlotter& p, QImage& screen, QRegion const& r)
  {
    auto const now = full (p);   // come paintEvent: paintTo aggiorna anche dove sono le linee
    QPainter q {&screen};
    q.setClipRegion (r);
    q.drawImage (0, 0, now);
  }

private slots:
  void partialEqualsFull ()
  {
    CPlotter p;
    setup (p);
    QImage screen = full (p);
    int const xs[] = {100, 101, 140, 600, 900, 905, 1590, 20, 700};
    for (int x : xs)
      {
        move (p, x);
        auto const r = p.hoverLastRegion ();
        QVERIFY (!r.isEmpty ());
        QVERIFY (r.boundingRect ().width () < p.width ());   // non tutta la cascata
        paintRegion (p, screen, r);
        QCOMPARE (screen, full (p));
      }
    // il mouse esce (nessun ridisegno) e rientra altrove: le linee vecchie si cancellano lo stesso
    QEvent leave {QEvent::Leave};
    QCoreApplication::sendEvent (&p, &leave);
    move (p, 300);
    paintRegion (p, screen, p.hoverLastRegion ());
    QCOMPARE (screen, full (p));
    // due movimenti prima di un solo ridisegno: Qt unisce le regioni chieste
    move (p, 820);
    QRegion both = p.hoverLastRegion ();
    move (p, 1100);
    both += p.hoverLastRegion ();
    paintRegion (p, screen, both);
    QCOMPARE (screen, full (p));
    // revisione: il mouse esce, poi un grab ()/render () fuori schermo rifa' paintTo (senza linee) e lo schermo
    // non cambia; al rientro le linee vecchie a video vanno cancellate lo stesso
    QCoreApplication::sendEvent (&p, &leave);
    full (p);
    move (p, 450);
    paintRegion (p, screen, p.hoverLastRegion ());
    QCOMPARE (screen, full (p));
    // barre spente (setBars ridisegna tutto): il mouse non chiede piu' linee nuove
    p.setBars (false);
    screen = full (p);
    move (p, 400);
    paintRegion (p, screen, p.hoverLastRegion ());
    QCOMPARE (screen, full (p));
  }

  // revisione: dopo l'uscita e un grab () fuori schermo, la striscia delle linee ancora a video e' nella regione
  void grabAfterLeave ()
  {
    CPlotter p;
    setup (p);
    move (p, 640);
    full (p);                      // a video: linee a 640
    QEvent leave {QEvent::Leave};
    QCoreApplication::sendEvent (&p, &leave);
    full (p);                      // grab fuori schermo: paintTo senza linee
    move (p, 1000);
    QVERIFY (p.hoverLastRegion ().contains (QPoint {640, 100}));
    QVERIFY (p.hoverLastRegion ().contains (QPoint {1000, 100}));
  }

  void measure ()
  {
    CPlotter p;
    setup (p);
    move (p, 500);
    full (p);
    int const n = 200;
    QImage img {p.size (), QImage::Format_ARGB32_Premultiplied};
    QElapsedTimer t;
    t.start ();
    for (int i = 0; i < n; ++i)
      {
        move (p, 500 + (i % 50));
        p.render (&img);
      }
    double const all = t.nsecsElapsed () / 1e6 / n;
    t.start ();
    for (int i = 0; i < n; ++i)
      {
        move (p, 500 + (i % 50));
        auto const r = p.hoverLastRegion ();
        p.render (&img, r.boundingRect ().topLeft (), r);
      }
    double const strips = t.nsecsElapsed () / 1e6 / n;
    qInfo ("MISURA voce 542, cascata 1600x400 col mouse: ridisegno intero %.3f ms, solo strisce %.3f ms", all, strips);
    QVERIFY (all > 0.);
  }
};

QTEST_MAIN (TestPlotterHover)
#include "test_plotter_hover.moc"
