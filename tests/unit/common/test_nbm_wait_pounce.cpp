// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 99): Wait and Pounce e Locatori e DXCC in ogni vista e nel menu ☰ (widgets/NbmWaitPounce.hpp).
// Quattro contenitori come le quattro viste (normale, compatta G19, MSHV, JTDX), ognuno coi suoi pulsanti legati
// alla stessa azione, e un menu ☰ riempito come in mainwindow_nbmlayout.cpp. La prova a programma avviato
// (NBM_WP_CHECK) controlla le viste vere.
#include <QApplication>
#include <QHBoxLayout>
#include <QMenu>
#include <QSignalSpy>
#include <QTest>
#include <QToolButton>
#include <QVBoxLayout>
#include "widgets/NbmWaitPounce.hpp"

class NbmWaitPounceTest : public QObject
{
  Q_OBJECT

  struct Views
  {
    QWidget window;
    QAction * wp {nullptr};
    QAction * grid {nullptr};
    QMenu * ham {nullptr};
    QList<QWidget *> views;
    bool pounce {false};
    int clicks {0};

    Views ()
    {
      wp = new QAction {QStringLiteral ("Wait and Pounce"), &window};
      wp->setObjectName (QStringLiteral ("nbmActWaitPounce"));
      wp->setIconText (QStringLiteral ("W&&P"));
      wp->setCheckable (true);
      // come MainWindow: il clic passa dalla logica, poi la spunta torna quella di pounce
      QObject::connect (wp, &QAction::triggered, &window, [this] {
          ++clicks;
          pounce = !pounce;
          nbm::wp::sync (wp, nbm::wp::linkedButtons (&window, wp), pounce, true, true);
        });
      grid = new QAction {QStringLiteral ("Locators and DXCC…"), &window};
      grid->setObjectName (QStringLiteral ("nbmActGridWindow"));
      auto * v = new QVBoxLayout {&window};
      for (auto const& name : {"normal", "compact", "mshv", "jtdx"})
        {
          auto * view = new QWidget {&window};
          view->setObjectName (QString::fromLatin1 (name));
          auto * l = new QHBoxLayout {view};
          l->addWidget (nbm::wp::makeButton (wp, view, QStringLiteral ("wp_") + name));
          l->addWidget (nbm::wp::makeButton (grid, view, QStringLiteral ("grid_") + name));
          v->addWidget (view);
          views << view;
        }
      ham = new QMenu {&window};
      nbm::wp::addOperating (ham, {new QAction {QStringLiteral ("Multi Answer"), ham}, wp, grid});
    }

    void show (int i)
    {
      for (int k = 0; k < views.size (); ++k) views[k]->setVisible (k == i);
      window.show ();
      QCoreApplication::processEvents ();
    }

    QList<QToolButton *> visibleIn (QAction * a)
    {
      QList<QToolButton *> out;
      for (auto * b : nbm::wp::linkedButtons (&window, a)) if (b->isVisible ()) out << b;
      return out;
    }
  };

private Q_SLOTS:
  void modesWithWaitPounce ()
  {
    for (auto const* m : {"FT8", "FT4", "FST4", "Q65", "MSK144", "JT65", "JT9"})
      QVERIFY2 (nbm::wp::modeHasWaitPounce (QString::fromLatin1 (m)), m);
    for (auto const* m : {"WSPR", "FST4W", "Echo", "JT4", "FreqCal", ""})
      QVERIFY2 (!nbm::wp::modeHasWaitPounce (QString::fromLatin1 (m)), m);
  }

  void everyViewHasBothButtons ()
  {
    Views v;
    nbm::wp::sync (v.wp, nbm::wp::linkedButtons (&v.window, v.wp), false, true, true);
    for (int i = 0; i < v.views.size (); ++i)
      {
        v.show (i);
        auto const wps = v.visibleIn (v.wp);
        auto const grids = v.visibleIn (v.grid);
        QVERIFY2 (wps.size () == 1, qPrintable (v.views[i]->objectName ()));
        QVERIFY2 (grids.size () == 1, qPrintable (v.views[i]->objectName ()));
        QCOMPARE (wps.first ()->text (), QStringLiteral ("W&&P"));
        QCOMPARE (wps.first ()->parentWidget (), v.views[i]);
      }
  }

  void hamburgerHasTheSameActions ()
  {
    Views v;
    QVERIFY (v.ham->actions ().contains (v.wp));
    QVERIFY (v.ham->actions ().contains (v.grid));
    nbm::wp::addOperating (v.ham, {v.wp, nullptr, v.grid});   // ad ogni apertura: niente doppioni
    QCOMPARE (v.ham->actions ().count (v.wp), 1);
    QCOMPARE (v.ham->actions ().count (v.grid), 1);
    QVERIFY (v.ham->actions ().indexOf (v.wp) < v.ham->actions ().indexOf (v.grid));
    QSignalSpy opened {v.grid, &QAction::triggered};
    v.show (1);
    v.visibleIn (v.grid).first ()->click ();   // il pulsante apre la stessa finestra della voce
    QCOMPARE (opened.count (), 1);
  }

  void checksStaySynchronized ()
  {
    Views v;
    nbm::wp::sync (v.wp, nbm::wp::linkedButtons (&v.window, v.wp), false, true, true);
    v.show (2);
    v.visibleIn (v.wp).first ()->click ();   // pulsante della vista MSHV
    QCOMPARE (v.clicks, 1);
    QVERIFY (v.pounce);
    QVERIFY (v.wp->isChecked ());
    for (auto * b : nbm::wp::linkedButtons (&v.window, v.wp)) QVERIFY2 (b->isChecked (), qPrintable (b->objectName ()));
    // la voce del menu ☰ e' la stessa azione: stessa spunta
    QVERIFY (v.ham->actions ()[v.ham->actions ().indexOf (v.wp)]->isChecked ());
    v.wp->trigger ();   // dal menu
    QVERIFY (!v.pounce);
    for (auto * b : nbm::wp::linkedButtons (&v.window, v.wp)) QVERIFY (!b->isChecked ());
    // WSJT-X cambia pounce da solo (timeout, QSO finito): sync aggiorna tutto senza far scattare il clic
    QSignalSpy trig {v.wp, &QAction::triggered};
    nbm::wp::sync (v.wp, nbm::wp::linkedButtons (&v.window, v.wp), true, true, true);
    QCOMPARE (trig.count (), 0);
    for (auto * b : nbm::wp::linkedButtons (&v.window, v.wp)) QVERIFY (b->isChecked ());
    nbm::wp::sync (v.wp, nbm::wp::linkedButtons (&v.window, v.wp), false, true, true);
    for (auto * b : nbm::wp::linkedButtons (&v.window, v.wp)) QVERIFY (!b->isChecked ());
  }

  void hiddenWhereItMakesNoSense ()
  {
    Views v;
    v.show (0);
    nbm::wp::sync (v.wp, nbm::wp::linkedButtons (&v.window, v.wp), false, false, true);   // WSPR, Echo...
    QVERIFY (!v.wp->isVisible ());
    QVERIFY (v.visibleIn (v.wp).isEmpty ());
    QCOMPARE (v.visibleIn (v.grid).size (), 1);   // Locatori resta
    nbm::wp::sync (v.wp, nbm::wp::linkedButtons (&v.window, v.wp), false, true, true);
    QCOMPARE (v.visibleIn (v.wp).size (), 1);
    // doppione nascosto dalla vista: sync non lo rimette
    auto * b = v.visibleIn (v.wp).first ();
    nbm::wp::setViewHidden (b, true);
    nbm::wp::sync (v.wp, nbm::wp::linkedButtons (&v.window, v.wp), false, true, true);
    QVERIFY (!b->isVisible ());
    nbm::wp::setViewHidden (b, false);
    nbm::wp::sync (v.wp, nbm::wp::linkedButtons (&v.window, v.wp), false, true, true);
    QVERIFY (b->isVisible ());
    // funzioni Wait spente: pulsanti e voce disabilitati insieme
    nbm::wp::sync (v.wp, nbm::wp::linkedButtons (&v.window, v.wp), false, true, false);
    QVERIFY (!b->isEnabled ());
  }

  // IC8TEM-Claude (11/12, revisione del manuale W&P): le righe «Ignora» valgono per la risposta automatica anche in
  // FT8/FT4 (prima solo in MSK144). Risp. B4 della vista JTDX = contrario di ignoreB4.
  void ignoreRowsForAutoAnswer ()
  {
    using nbm::wp::IgnoreFacts;
    using nbm::wp::ignoredForAutoAnswer;
    IgnoreFacts f;
    QVERIFY (!ignoredForAutoAnswer (f));                       // niente acceso: si risponde
    f.workedOnBand = true; f.armedOrTx = true;
    QVERIFY (!ignoredForAutoAnswer (f));                       // gia' lavorato ma «Ignora B4» spento (Risp. B4 acceso)
    f.ignoreB4 = true;
    QVERIFY (ignoredForAutoAnswer (f));                        // «Ignora B4» acceso: il W&P non lo chiama
    f.armedOrTx = false;
    QVERIFY (!ignoredForAutoAnswer (f));                       // come WSJT-X: vale solo con W&P armato o TX accesa
    f.armedOrTx = true; f.bypass = true;
    QVERIFY (!ignoredForAutoAnswer (f));                       // Bypass dei filtri
    f.bypass = false; f.answerAll = true;
    QVERIFY (!ignoredForAutoAnswer (f));                       // voce 133: «rispondi a tutti» chi risponde al mio CQ
    f = IgnoreFacts {};
    f.ignoreToday = true; f.workedToday = true;
    QVERIFY (ignoredForAutoAnswer (f));                        // lavorato oggi
    f.answerAll = true;
    QVERIFY (!ignoredForAutoAnswer (f));
    f = IgnoreFacts {};
    f.ignoreIgnored = true; f.inIgnoreList = true; f.answerAll = true;
    QVERIFY (ignoredForAutoAnswer (f));                        // l'elenco degli ignorati vince anche su «rispondi a tutti»
    f.inIgnoreList = false;
    QVERIFY (!ignoredForAutoAnswer (f));
  }

  // voce 859: resta armato
  Q_SLOT void staysArmed ()
  {
    using S = nbm::wp::StayArmed;
    QString const here {"FT8|20m|15"};
    S s;
    QVERIFY (S::Step::None == s.tick (false, false, false, true, here, 12));   // casella spenta: come prima
    s.txStarted (1); s.qsoDone ("K1ABC"); s.mayRearm ();
    QVERIFY (!s.on && !s.again && s.done.isEmpty ());

    s.arm (here);
    QVERIFY (S::Step::None == s.tick (true, false, false, true, here, 12));    // aspetta
    QVERIFY (S::Step::None == s.tick (true, true, false, true, here, 12));     // ha scelto un CQ
    for (int i = 0; i < 4; ++i) s.txStarted (1);
    QVERIFY (S::Step::None == s.tick (false, true, true, true, here, 12));
    s.mayRearm ();                                                             // ripetizioni finite, o DX con un altro
    QVERIFY (S::Step::None == s.tick (false, false, true, true, here, 12));    // la TX in corso finisce
    QVERIFY (S::Step::Rearm == s.tick (false, false, false, true, here, 12));
    QCOMPARE (s.calls, 4);

    QVERIFY (S::Step::None == s.tick (true, true, false, true, here, 12));     // un'altra stazione, che risponde
    s.txStarted (1); s.txStarted (3); s.txStarted (5);                         // il 73 non e' una chiamata
    QCOMPARE (s.calls, 6);
    s.qsoDone ("K1ABC");
    QCOMPARE (s.calls, 0);
    QVERIFY (s.done.contains ("K1ABC"));
    QVERIFY (S::Step::Rearm == s.tick (false, false, false, true, here, 12));
  }

  Q_SLOT void staysArmedEnds ()
  {
    using S = nbm::wp::StayArmed;
    QString const here {"FT8|20m|15"};
    auto calling = [&here] (int calls) {
        S s;
        s.arm (here);
        s.tick (true, true, false, true, here, 12);
        for (int i = 0; i < calls; ++i) s.txStarted (1);
        return s;
      };
    // chiamate senza QSO fino al tempo del watchdog
    auto s = calling (12);
    s.mayRearm ();
    QVERIFY (S::Step::LimitReached == s.tick (false, false, false, true, here, 12) && !s.on);
    // TX spenta per un motivo che non si conosce: mai riarmarsi
    s = calling (1);
    QVERIFY (S::Step::Ended == s.tick (false, false, false, true, here, 12) && !s.on);
    // il motivo buono di una stazione non vale per quella dopo
    s = calling (1);
    s.qsoDone ("K1ABC");
    s.txStarted (1);
    QVERIFY (S::Step::Ended == s.tick (false, false, false, true, here, 12) && !s.on);
    // spento mentre aspettava (doppio clic, nominativo scritto a mano, «CQ:» cambiato)
    s.arm (here);
    QVERIFY (S::Step::Ended == s.tick (false, false, false, true, here, 12) && !s.on);
    // banda o modo cambiati, o radio non pronta
    s = calling (1);
    QVERIFY (S::Step::Ended == s.tick (false, true, false, true, "FT8|40m|15", 12) && !s.on);
    s = calling (1);
    s.mayRearm ();
    QVERIFY (S::Step::Ended == s.tick (false, false, false, false, here, 12) && !s.on);
  }
};

QTEST_MAIN (NbmWaitPounceTest)
#include "test_nbm_wait_pounce.moc"
