// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 583): ordine in cui cedono i pezzi della vista compatta con la finestra bassa (NbmCompactLow.hpp)
#include <QtTest>
#include "widgets/NbmCompactLow.hpp"

namespace low = nbm::compactlow;

namespace
{
  // misure prese dalle foto del 22/12 (FT8, Multi Answer spenta, carattere di serie)
  low::In ft8 (int colH)
  {
    low::In in;
    in.colH = colH; in.foot = 40; in.fixed = 80 + 46 + 56 + 14 * 2 + 12; in.dxTwo = 64; in.dxOne = 20;
    in.heard = 38; in.ma = 44; in.cmd = 124; in.cmdMin = 60;
    return in;
  }
}

class TestNbmCompactLow final : public QObject
{
  Q_OBJECT
private slots:
  void tallWindowChangesNothing ()
  {
    QCOMPARE (low::plan (0, ft8 (842)), 0);                 // 1920x1000
    QVERIFY (low::commandsRoom (0, ft8 (842)) > 187);       // il riquadro Comandi resta alto com'era
  }

  void orderIsFixed ()
  {
    int last = 0;
    for (int h = 900; h >= 300; --h)
      {
        int const s = low::plan (0, ft8 (h));
        QVERIFY2 (s >= last, "scendendo di altezza lo scalino non torna indietro");
        last = s;
      }
    QCOMPARE (last, low::lastStep);
  }

  // con ogni scalino scelto (tranne l'ultimo) tutto ci sta e Frequenza RX ha le sue righe
  void everythingFits ()
  {
    for (int h = 900; h >= 420; --h)
      {
        auto const in = ft8 (h);
        int const s = low::plan (0, in);
        QVERIFY2 (low::need (s, in) <= low::avail (s, in), qPrintable (QString::number (h)));
        QVERIFY (low::needNoCommands (s, in) + low::commandsRoom (s, in) <= low::avail (s, in));
      }
  }

  void multiAnswerOnKeepsItsCard ()
  {
    auto in = ft8 (420);
    in.maOn = true; in.heard = 0; in.cmd = in.cmdMin = 0; in.listen = 50; in.ma = 150; in.rxRows = 3;
    QCOMPARE (low::needNoCommands (2, in) - low::needNoCommands (3, in), 50);   // cede l'ascolto, non la scheda
  }

  // Fox e Pile-up: niente scheda ne' riquadro Comandi, l'ascolto sta nella colonna e cede allo scalino 3
  void foxListenYieldsAndIsNotCounted ()
  {
    auto in = ft8 (420);
    in.ma = in.heard = in.cmd = in.cmdMin = 0; in.listen = 50;
    QCOMPARE (low::needNoCommands (2, in) - low::needNoCommands (3, in), 50);
  }

  void noFlicker ()
  {
    // al confine: chi e' gia' allo scalino sotto ci resta finche' non ci sono 8 px in piu'
    auto in = ft8 (900);
    int const edge = low::need (0, in);
    QCOMPARE (low::plan (0, ft8 (edge)), 0);
    QCOMPARE (low::plan (0, ft8 (edge - 1)), 1);
    QCOMPARE (low::plan (1, ft8 (edge + 7)), 1);
    QCOMPARE (low::plan (1, ft8 (edge + 8)), 0);
  }
};

QTEST_APPLESS_MAIN (TestNbmCompactLow)
#include "test_nbm_compact_low.moc"
