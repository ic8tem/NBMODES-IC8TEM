// IC8TEM-Claude (16/12, voce 400, IC8TEM: «tutte le viste, unico menu»): i menu della barra dentro «☰», Automatismi in
// testa, nessuna voce persa o doppia, scorciatoie dei sottomenu che scattano ancora (widgets/NbmMainMenu.hpp).

#include <QtTest>
#include <QHash>
#include <QMainWindow>
#include <QToolButton>

#include "widgets/NbmMainMenu.hpp"

namespace
{
  // quante volte ogni voce (non separatore, non titolo di menu) si raggiunge partendo dalle voci date
  void count (QList<QAction *> const& actions, QHash<QAction *, int>& seen)
  {
    for (auto * a : actions)
      {
        if (a->isSeparator ()) continue;
        if (a->menu ()) count (a->menu ()->actions (), seen);
        else ++seen[a];
      }
  }

  struct Window
  {
    QMainWindow w;
    QMenu * automation {new QMenu {QStringLiteral ("Automatismi"), &w}};
    QStringList titles {"File", "Vista", "Decodifica", "Accessori", "Strumenti", "Profili", "Aiuto"};
    QList<QAction *> entries;
    QAction * nested {nullptr};
    QAction * direct {nullptr};

    Window ()
    {
      for (auto const& t : titles)
        {
          auto * m = w.menuBar ()->addMenu (t);
          entries << m->addAction (t + " 1") << m->addAction (t + " 2");
        }
      auto * file = w.menuBar ()->actions ().first ()->menu ();
      direct = entries.first ();
      direct->setShortcut (QKeySequence {"Ctrl+O"});
      auto * save = file->addMenu ("Salva");
      nested = save->addAction ("Salva tutto");
      nested->setShortcut (QKeySequence {"Ctrl+T"});
      entries << nested << automation->addAction ("Multi Answer") << automation->addAction ("Wait and Pounce");
    }

    bool activate ()
    {
      w.show ();
      w.activateWindow ();
      w.setFocus ();
      return QTest::qWaitForWindowActive (&w);
    }
  };
}

class TestNbmMainMenu final
  : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void oneMenuInTheBar ()
  {
    Window x;
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QCOMPARE (x.w.menuBar ()->actions ().size (), 1);
    QCOMPARE (x.w.menuBar ()->actions ().first (), root->menuAction ());
    QCOMPARE (root->objectName (), QString {"nbmMenuMain"});

    // Automatismi, una riga, poi i menu di prima nello stesso ordine
    auto const acts = root->actions ();
    QCOMPARE (acts.size (), 2 + x.titles.size ());
    QCOMPARE (acts.at (0), x.automation->menuAction ());
    QVERIFY (acts.at (1)->isSeparator ());
    for (int i = 0; i < x.titles.size (); ++i) QCOMPARE (acts.at (2 + i)->text (), x.titles.at (i));
  }

  Q_SLOT void nothingLostNothingTwice ()
  {
    Window x;
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QHash<QAction *, int> seen;
    count (root->actions (), seen);
    QCOMPARE (seen.size (), x.entries.size ());
    for (auto * a : x.entries) QCOMPARE (seen.value (a), 1);
  }

  Q_SLOT void sameMenuFromTheButton ()
  {
    Window x;
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QToolButton button;
    button.setMenu (root);
    QCOMPARE (button.menu (), root);
  }

  Q_SLOT void altLetterOfTheOldTitlesStillOpensThem ()
  {
    Window x;
    auto * view = x.w.menuBar ()->actions ().at (1);
    view->setText ("&Vista");
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QVERIFY (x.activate ());

    QTest::keyClick (&x.w, Qt::Key_V, Qt::AltModifier);
    QTRY_VERIFY (root->isVisible ());
    QCOMPARE (root->activeAction (), view);
    view->menu ()->hide ();
    root->hide ();

    // con la barra nascosta (viste compatta e MSHV) non faceva niente e non fa niente
    x.w.menuBar ()->hide ();
    QTest::keyClick (&x.w, Qt::Key_V, Qt::AltModifier);
    QTest::qWait (50);
    QVERIFY (!root->isVisible ());
  }

  Q_SLOT void shortcutsInSubmenusStillWork ()
  {
    Window x;
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QVERIFY (x.activate ());
    QSignalSpy direct {x.direct, &QAction::triggered};
    QSignalSpy nested {x.nested, &QAction::triggered};

    nbm::mainmenu::bindShortcuts (&x.w, root);
    nbm::mainmenu::bindShortcuts (&x.w, root);   // due volte: nessun doppione (se no Qt la dice ambigua e non scatta)
    QTest::keyClick (&x.w, Qt::Key_O, Qt::ControlModifier);
    QTest::keyClick (&x.w, Qt::Key_T, Qt::ControlModifier);
    QCOMPARE (direct.size (), 1);
    QCOMPARE (nested.size (), 1);

    // anche con la barra nascosta (viste compatta e MSHV)
    x.w.menuBar ()->hide ();
    QTest::keyClick (&x.w, Qt::Key_O, Qt::ControlModifier);
    QTest::keyClick (&x.w, Qt::Key_T, Qt::ControlModifier);
    QCOMPARE (direct.size (), 2);
    QCOMPARE (nested.size (), 2);
  }
};

QTEST_MAIN (TestNbmMainMenu);

#include "test_nbm_main_menu.moc"
