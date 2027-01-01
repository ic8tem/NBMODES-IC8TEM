// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 927): limite alla TX senza operatore (widgets/NbmAwayLimit.hpp)
#include <QtTest>
#include <QFile>
#include <QWidget>

#include "widgets/NbmAwayLimit.hpp"

using nbm::away::Guard;
using nbm::away::Now;
using nbm::away::Step;

namespace
{
  constexpr qint64 kMin = 60000;

  Now at (qint64 ms, bool armed = true, bool inQso = false, bool onAir = false)
  {
    Now n;
    n.ms = ms;
    n.limitMin = 10;
    n.armed = armed;
    n.inQso = inQso;
    n.onAir = onAir;
    return n;
  }

  // il QSO e la TX non finiscono mai: a che ora si ferma, con un giro ogni 500 ms come nel programma
  qint64 stopTime (Guard& g, Now n, qint64 from, qint64 to)
  {
    for (qint64 t = from; t <= to; t += 500)
      {
        n.ms = t;
        if (g.step (n) == Step::Stop) return t;
      }
    return -1;
  }

  QString source (char const * name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR) + QLatin1Char ('/') + QLatin1String (name)};
    return f.open (QIODevice::ReadOnly) ? QString::fromUtf8 (f.readAll ()).remove (QLatin1Char ('\r')) : QString {};
  }

  struct Probe : QObject
  {
    QPoint last {-1, -1};
    int touches {0};
    bool eventFilter (QObject * o, QEvent * e) override
    {
      if (o->isWidgetType () && nbm::away::isTouch (e, last)) ++touches;
      return false;
    }
  };
}

class TestNbmAwayLimit : public QObject
{
  Q_OBJECT

private slots:
  void spentoNonFaNiente ()
  {
    Guard g;
    auto n = at (0);
    n.limitMin = 0;
    for (qint64 t = 0; t < 1000 * kMin; t += kMin) {n.ms = t; QCOMPARE (g.step (n), Step::None);}
    QVERIFY (!g.stopped () && !g.finishing ());
    // acceso adesso: conta da adesso, non dall'avvio
    QCOMPARE (g.step (at (1000 * kMin)), Step::None);
    QCOMPARE (g.step (at (1010 * kMin - 1)), Step::None);
    QCOMPARE (g.step (at (1010 * kMin)), Step::Stop);
  }

  void ilTempoRiparteAOgniTocco ()
  {
    Guard g;
    g.step (at (0));
    g.touch (9 * kMin);
    QCOMPARE (g.step (at (18 * kMin)), Step::None);
    QCOMPARE (g.step (at (19 * kMin)), Step::Stop);
    QCOMPARE (g.step (at (20 * kMin)), Step::None);   // una volta sola
    QVERIFY (g.stopped ());
  }

  void finisceIlQso ()
  {
    Guard g;
    g.step (at (0));
    QCOMPARE (g.step (at (10 * kMin, true, true, true)), Step::Finish);
    QVERIFY (g.finishing () && !g.stopped ());
    QCOMPARE (g.step (at (10 * kMin + 500, true, true, false)), Step::None);
    QCOMPARE (g.step (at (10 * kMin + 30000, true, false, true)), Step::None);   // il 73 in aria non si taglia
    QCOMPARE (g.step (at (10 * kMin + 43000, true, false, false)), Step::Stop);
  }

  void ilCqInAriaFinisceIlMessaggio ()
  {
    Guard g;
    g.step (at (0));
    QCOMPARE (g.step (at (10 * kMin, true, false, true)), Step::Finish);
    QCOMPARE (g.step (at (10 * kMin + 9000, true, false, false)), Step::Stop);
  }

  void iltettoPerChiRipete ()
  {
    QCOMPARE (nbm::away::finishCapMs (7.5), qint64 (180000));
    QCOMPARE (nbm::away::finishCapMs (15.), qint64 (180000));
    QCOMPARE (nbm::away::finishCapMs (60.), qint64 (480000));
    QCOMPARE (nbm::away::finishCapMs (1800.), qint64 (900000));
    {
      Guard g;   // il QSO non finisce mai, fra un messaggio e l'altro la TX tace
      g.step (at (0));
      QCOMPARE (stopTime (g, at (0, true, true, false), 10 * kMin, 60 * kMin), 13 * kMin);
    }
    {
      Guard g;   // in aria senza fine: un periodo in piu' e basta
      g.step (at (0));
      QCOMPARE (stopTime (g, at (0, true, true, true), 10 * kMin, 60 * kMin), 13 * kMin + 15000);
    }
  }

  void chiTornaMentreFinisce ()
  {
    Guard g;
    g.step (at (0));
    QCOMPARE (g.step (at (10 * kMin, true, true, true)), Step::Finish);
    g.touch (10 * kMin + 1000);
    QVERIFY (!g.finishing ());
    QCOMPARE (g.step (at (10 * kMin + 1200, true, true, true)), Step::Resume);
    QCOMPARE (g.step (at (10 * kMin + 1700, true, true, true)), Step::None);
    QCOMPARE (g.step (at (20 * kMin, true, false, false)), Step::None);
    QCOMPARE (g.step (at (20 * kMin + 1000, true, false, false)), Step::Stop);
  }

  // niente in funzione: nessun avviso, ma niente accende la TX finche' manca l'operatore; il suo clic vale subito
  void soloAscolto ()
  {
    Guard g;
    g.step (at (0, false));
    QCOMPARE (g.step (at (10 * kMin, false)), Step::None);
    QVERIFY (g.stopped ());
    g.touch (11 * kMin);
    QVERIFY (!g.stopped ());
    QCOMPARE (g.step (at (11 * kMin + 100, false)), Step::Resume);
  }

  void spentaDaSolaMentreFinisce ()
  {
    Guard g;
    g.step (at (0));
    QCOMPARE (g.step (at (10 * kMin, true, true, true)), Step::Finish);
    QCOMPARE (g.step (at (10 * kMin + 20000, false, false, false)), Step::Stop);   // l'avviso si da' lo stesso
  }

  void wsprEsclusa ()
  {
    Guard g;
    auto n = at (0);
    n.beacon = true;
    for (qint64 t = 0; t < 100 * kMin; t += kMin) {n.ms = t; QCOMPARE (g.step (n), Step::None);}
    g.touch (100 * kMin);                              // l'operatore torna in FT8 col mouse: il conto parte adesso
    QCOMPARE (g.step (at (100 * kMin)), Step::None);
    QCOMPARE (g.step (at (110 * kMin)), Step::Stop);
  }

  // un programma che via UDP passa dal WSPR non fa da operatore
  void wsprNonAzzera ()
  {
    Guard g;
    g.step (at (0));
    QCOMPARE (g.step (at (10 * kMin)), Step::Stop);
    QVERIFY (g.stopped ());
    auto n = at (11 * kMin);
    n.beacon = true;
    QCOMPARE (g.step (n), Step::None);
    QVERIFY (!g.stopped ());                           // il beacon no
    QCOMPARE (g.step (at (12 * kMin)), Step::None);
    QVERIFY (g.stopped ());
  }

  void minutiAlzati ()
  {
    Guard g;
    g.step (at (0));
    QCOMPARE (g.step (at (10 * kMin)), Step::Stop);
    auto n = at (11 * kMin);
    n.limitMin = 60;
    QCOMPARE (g.step (n), Step::Resume);
    QVERIFY (!g.stopped ());
  }

  // eventi veri di Qt: contano quelli del sistema, non quelli che il programma si manda da solo
  void cheCosaEUnTocco ()
  {
    QWidget w;
    w.resize (100, 100);
    Probe p;
    qApp->installEventFilter (&p);
    QTest::mouseClick (&w, Qt::LeftButton);
    QVERIFY (p.touches >= 1);
    p.touches = 0;
    QTest::keyClick (&w, Qt::Key_A);
    QVERIFY (p.touches >= 1);
    p.touches = 0;
    QKeyEvent ownKey {QEvent::KeyPress, Qt::Key_A, Qt::NoModifier};
    QApplication::sendEvent (&w, &ownKey);
    QMouseEvent ownClick {QEvent::MouseButtonPress, QPointF {5, 5}, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier};
    QApplication::sendEvent (&w, &ownClick);
    QMouseEvent ownMove {QEvent::MouseMove, QPointF {5, 5}, QPointF {5, 5}, QPointF {500, 500}, Qt::NoButton, Qt::NoButton, Qt::NoModifier};
    QApplication::sendEvent (&w, &ownMove);
    QCOMPARE (p.touches, 0);
    qApp->removeEventFilter (&p);

    // movimento a mouse fermo (Windows, finestra cambiata sotto il puntatore), tasto tenuto giu'
    QPoint last {50, 50};
    auto const move = [&last] (int x, int y) {
        QMouseEvent e {QEvent::MouseMove, QPointF {1, 1}, QPointF {1, 1}, QPointF (x, y), Qt::NoButton, Qt::NoButton, Qt::NoModifier};
        QSpontaneKeyEvent::setSpontaneous (&e);
        return nbm::away::isTouch (&e, last);
      };
    QVERIFY (!move (50, 50));
    QVERIFY (move (51, 50));
    QVERIFY (!move (51, 50));
    QKeyEvent held {QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, QStringLiteral ("a"), true};
    QSpontaneKeyEvent::setSpontaneous (&held);
    QVERIFY (!nbm::away::isTouch (&held, last));
    QKeyEvent shortcut {QEvent::ShortcutOverride, Qt::Key_F4, Qt::NoModifier};
    QSpontaneKeyEvent::setSpontaneous (&shortcut);
    QVERIFY (nbm::away::isTouch (&shortcut, last));
  }

  // i collegamenti: senza uno di questi il limite c'e' ma non ferma qualcosa
  void iCollegamenti ()
  {
    auto const slots_ = source ("widgets/mainwindow_slots.cpp");
    QVERIFY (slots_.contains ("origin == TxControlOrigin::Automatic && m_nbmAway.stopped ()"));
    QVERIFY (slots_.contains ("origin == TxControlOrigin::Automatic && nbmAwayRefuses ()"));
    QVERIFY (source ("widgets/mainwindow_nbmlayout.cpp").contains ("nbmAwayTick (now);"));
    // la Multi Answer non prende nessuno mentre si chiude il QSO: coda in fila, slot, CQ nello slot libero
    auto const ma = source ("widgets/mainwindow_multianswer.cpp");
    QCOMPARE (ma.count ("m_nbmAway.finishing ()"), 2);
    QVERIFY (ma.contains ("while (!draining && !finishing &&"));
    QVERIFY (ma.contains ("m_nbmMa.cqFreeSlot && !m_nbmExitAtEnd.waiting () && !finishing &&"));
    QVERIFY (ma.contains ("if (wasDriving && finishing)"));   // e non torna in CQ
    auto const window = source ("widgets/mainwindow.cpp");      // Fox e SuperFox: nessun Hound nuovo
    QVERIFY (window.contains ("while(!m_nbmExitAtEnd.waiting () && !m_nbmAway.finishing () && !m_houndQueue.isEmpty())"));
    QVERIFY (window.contains ("if (!m_nbmExitAtEnd.waiting () && !m_nbmAway.finishing ()) for (auto const& line : m_houndQueue)"));
    auto const own = source ("widgets/mainwindow_v927.cpp");
    int const stop = own.indexOf ("void MainWindow::nbmAwayStop");
    QVERIFY (stop > 0 && own.indexOf ("nbmFaultTxHold ();", stop) > stop && own.indexOf ("requestTxStop (", stop) > stop);
    for (auto what : {"nbmMaServing ()", "m_nbmHuntOn", "DX_Call_Button", "m_nbmCallArm", "m_nbmWpStay.on", "|| pounce", "cancelAutomaticCQSelection ()",
                      "ui->DX_Call_Button->click ()"})
      QVERIFY2 (own.contains (what), what);
    // spento di serie, in lettura e nelle Impostazioni; i comandi UDP non toccano il conto
    QVERIFY (own.contains ("\"NBM/AwayLimitMin\", 0)"));
    QVERIFY (source ("Configuration.cpp").contains ("\"NBM/AwayLimitMin\", 0)"));
    QVERIFY (!source ("widgets/mainwindow.cpp").contains ("m_nbmAway.touch"));
    // il watchdog di sempre resta quello
    QVERIFY (!own.contains ("m_idleMinutes =") && !own.contains ("tx_watchdog ("));
  }
};

QTEST_MAIN (TestNbmAwayLimit)

#include "test_nbm_away_limit.moc"
