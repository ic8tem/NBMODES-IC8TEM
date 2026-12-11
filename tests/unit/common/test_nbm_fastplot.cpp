// IC8TEM-Claude (11/12, voce 160): la Fast Graph (widgets/fastplot.cpp) a finestra nascosta non disegna piu': track ()
// aggiorna solo lo stato (ore scritte, inizio del periodo, ultima colonna) e alla riapertura redraw () la ridisegna
// tutta. Qui due FPlotter ricevono la stessa sequenza di blocchi (due periodi da file, ore fisse): A con draw () a ogni
// blocco come prima, B con track (). Poi:
//  - redraw () di A e di B danno pixel identici: track lascia lo stesso stato di draw;
//  - B riaperto (redraw) contro A disegnato a pezzi: le uniche differenze sono pixel verdi della riga 119 del disegno,
//    il fondo dove si appoggia la curva verde quando il segnale e' debole, che il codice di WSJT-X a inizio periodo non
//    azzera (azzera le righe 0-118 e 120-219): a pezzi resta la riga del periodo prima. Si controlla che siano solo verdi
//    e meno dello 0,5% dei pixel.
#include <QtTest>
#include <QApplication>
#include <cmath>
#include <cstring>
#include <random>
#include "widgets/fastplot.h"

float fast_green[703];
float fast_green2[703];
float fast_s[44992];
float fast_s2[44992];
int fast_jh {0};
int fast_jh2 {0};
QVector<QColor> g_ColorTbl;

class TestNbmFastPlot : public QObject
{
  Q_OBJECT

  static void newPeriod ()   // come fastSink a inizio periodo
  {
    std::memcpy (fast_green2, fast_green, sizeof fast_green);
    std::memcpy (fast_s2, fast_s, sizeof fast_s);
    fast_jh2 = fast_jh;
    fast_jh = 0;
  }

  static void block (std::mt19937 & rng, int columns)
  {
    std::normal_distribution<float> g {0.f, 1.f};
    for (int c = 0; c < columns && fast_jh < 702; ++c)
      {
        for (int i = 0; i < 64; ++i) fast_s[64 * fast_jh + i] = 20000.f * std::fabs (g (rng)) + (i == 30 ? 30000.f : 0.f);
        fast_green[fast_jh] = 4.f + 3.f * g (rng);
        ++fast_jh;
      }
  }

private Q_SLOTS:
  void initTestCase ()
  {
    for (int i = 0; i < 256; ++i) g_ColorTbl.append (QColor {i, 255 - i, (i * 7) % 256});
  }

  void hidden_then_reopened ()
  {
    std::memset (fast_s, 0, sizeof fast_s);
    std::memset (fast_s2, 0, sizeof fast_s2);
    std::memset (fast_green, 0, sizeof fast_green);
    std::memset (fast_green2, 0, sizeof fast_green2);
    fast_jh = fast_jh2 = 0;
    FPlotter a, b;
    for (auto * p : {&a, &b})
      {
        p->resize (703, 220);
        p->m_diskData = true;
        p->setPlotZero (0);
        p->setPlotGain (0);
        p->setTRperiod (30.0);
      }
    std::mt19937 rng {7};
    int checks = 0;
    for (int period = 0; period < 3; ++period)
      {
        if (period) newPeriod ();
        int const utc = 120000 + 30 * period;
        for (int n = 0; n < 100 && fast_jh < 702; ++n)
          {
            block (rng, 7);   // 3584 campioni a 512 per colonna
            a.m_UTCdisk = b.m_UTCdisk = utc;
            a.draw ();
            b.track ();
          }
        // riapertura a meta' di ogni periodo e alla fine: B ridisegnato contro A disegnato a pezzi
        QImage const pa = a.grab ().toImage ();
        b.redraw ();
        QImage const pb = b.grab ().toImage ();
        QCOMPARE (pa.size (), pb.size ());
        int diff = 0, other = 0, ya = 1 << 30, yb = -1;
        for (int y = 0; y < pa.height (); ++y)
          for (int x = 0; x < pa.width (); ++x)
            if (pa.pixel (x, y) != pb.pixel (x, y))
              {
                ++diff;
                ya = std::min (ya, y);
                yb = std::max (yb, y);
                QRgb const c = pb.pixel (x, y), d = pa.pixel (x, y);
                bool const green = c == qRgb (0, 255, 0) || d == qRgb (0, 255, 0);
                if (!green) ++other;
              }
        qInfo () << "periodo" << period << "pixel diversi (curva verde)" << diff << "altri" << other << "righe" << ya << "-" << yb;
        QCOMPARE (other, 0);
        QVERIFY2 (diff < pa.width () * pa.height () / 200, "troppi pixel diversi");
        // lo stato di B dopo track e' quello di A: ridisegnati tutti e due sono identici
        a.redraw ();
        QCOMPARE (a.grab ().toImage (), b.grab ().toImage ());
        ++checks;
      }
    QCOMPARE (checks, 3);
  }
};

QTEST_MAIN (TestNbmFastPlot)
#include "test_nbm_fastplot.moc"
