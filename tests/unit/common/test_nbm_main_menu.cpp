// IC8TEM-Claude (16/12, voce 400, IC8TEM: «tutte le viste, unico menu»): i menu della barra dentro «☰», Automatismi in
// testa, nessuna voce persa o doppia, scorciatoie dei sottomenu che scattano ancora (widgets/NbmMainMenu.hpp).

#include <QtTest>
#include <QFile>
#include <QHash>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QRegularExpression>
#include <QToolButton>
#include <QVBoxLayout>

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

  // voce 578: una finestra che, come quella di NBMODES, usa da se' alcune lettere Alt+ (keyPressEvent), con un campo, il
  // pulsante «&Stop» e una voce con la scorciatoia Alt+X
  struct LetterWindow final
    : QMainWindow
  {
    QString mode {"FT8"};
    QStringList keys;
    QLineEdit * field {new QLineEdit {"K1ABC"}};
    QPushButton * stop {new QPushButton {"&Stop"}};
    QMenu * root {nullptr};
    QAction * decodeAll {nullptr};

    explicit LetterWindow (QStringList const& titles)
    {
      auto * page = new QWidget;
      auto * box = new QVBoxLayout {page};
      box->addWidget (field);
      box->addWidget (stop);
      setCentralWidget (page);
      for (auto const& title : titles) menuBar ()->addMenu (title)->addAction (title + " 1");
      decodeAll = menuBar ()->actions ().first ()->menu ()->addAction ("Decode all");
      decodeAll->setShortcut (QKeySequence {"Alt+X"});
      root = nbm::mainmenu::collapse (menuBar (), nullptr, "☰ Menu",
                                      [this] (int key) {return nbm::mainmenu::windowUses (key, mode);});
      nbm::mainmenu::bindShortcuts (this, root);
    }

    bool activate ()
    {
      show ();
      activateWindow ();
      field->setFocus ();
      return QTest::qWaitForWindowActive (this);
    }

    // titolo del menu aperto da Alt+lettera, vuoto se non si apre niente; poi lo chiude
    QString opened (Qt::Key key)
    {
      QTest::keyClick (field, key, Qt::AltModifier);
      QTest::qWait (20);
      auto const title = root->isVisible () && root->activeAction () ? root->activeAction ()->text () : QString {};
      if (root->activeAction () && root->activeAction ()->menu ()) root->activeAction ()->menu ()->hide ();
      root->hide ();
      field->setFocus ();
      return title;
    }

    void keyPressEvent (QKeyEvent * e) override
    {
      if (Qt::AltModifier == e->modifiers () && Qt::Key_Alt != e->key ()) keys << QKeySequence {e->key ()}.toString ();
      QMainWindow::keyPressEvent (e);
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

  // voce 578: in tedesco «&Zubehör» prendeva Alt+Z (riavvio del decoder fermo), in olandese «&Bestand» Alt+B (Best S+P,
  // solo in FT4), in italiano «&Accessori» Alt+A (stazioni attive, solo in Q65)
  Q_SLOT void aCommandOfTheWindowKeepsItsLetter ()
  {
    LetterWindow x {{"&Zubehör", "&Bestand", "&Accessori", "&Kiegészítők", "&Vista"}};
    QVERIFY (x.activate ());
    QCOMPARE (x.opened (Qt::Key_Z), QString {});
    QCOMPARE (x.keys, QStringList {"Z"});
    QCOMPARE (x.opened (Qt::Key_B), QString {"&Bestand"});
    QCOMPARE (x.opened (Qt::Key_A), QString {"&Accessori"});
    QCOMPARE (x.opened (Qt::Key_K), QString {"&Kiegészítők"});
    x.mode = "FT4";
    QCOMPARE (x.opened (Qt::Key_B), QString {});
    x.mode = "Q65";
    QCOMPARE (x.opened (Qt::Key_A), QString {});
    x.mode = "JTTY";
    QCOMPARE (x.opened (Qt::Key_K), QString {});
    QCOMPARE (x.keys, (QStringList {"Z", "B", "A", "K"}));
    QCOMPARE (x.opened (Qt::Key_V), QString {"&Vista"});
    QCOMPARE (x.field->text (), QString {"K1ABC"});
  }

  Q_SLOT void aButtonOrAnEntryKeepsItsLetter ()
  {
    LetterWindow x {{"&File", "&Strumenti", "E&xtras", "&Help"}};
    QVERIFY (x.activate ());
    QSignalSpy stopped {x.stop, &QPushButton::clicked};
    QSignalSpy decoded {x.decodeAll, &QAction::triggered};
    QCOMPARE (x.opened (Qt::Key_S), QString {});
    QTRY_COMPARE (stopped.size (), 1);
    QCOMPARE (x.opened (Qt::Key_X), QString {});
    QCOMPARE (decoded.size (), 1);
    QCOMPARE (x.opened (Qt::Key_H), QString {});
    QCOMPARE (x.opened (Qt::Key_F), QString {"&File"});
  }

  // in italiano «&Accessori» e «&Aiuto»: dalla voce 400 Alt+A non apriva nessuno dei due
  Q_SLOT void twoMenusWithTheSameLetterTakeTurns ()
  {
    LetterWindow x {{"&File", "&Accessori", "&Aiuto"}};
    QVERIFY (x.activate ());
    QCOMPARE (x.opened (Qt::Key_A), QString {"&Accessori"});
    QCOMPARE (x.opened (Qt::Key_A), QString {"&Aiuto"});
    QCOMPARE (x.opened (Qt::Key_A), QString {"&Accessori"});
  }

  // windowUses deve conoscere tutte le lettere Alt+ di MainWindow::keyPressEvent: chi ne aggiunge una la scriva anche li'
  Q_SLOT void theLettersOfTheMainWindowAreAllKnown ()
  {
    QFile file {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow.cpp")};
    QVERIFY (file.open (QIODevice::ReadOnly));
    auto const source = QString::fromUtf8 (file.readAll ());
    auto const from = source.indexOf ("switch(e->key())", source.indexOf ("void MainWindow::keyPressEvent"));
    auto const to = source.indexOf ("QMainWindow::keyPressEvent (e);", from);
    QVERIFY (from > 0 && to > from);
    QStringList letters;
    for (auto const& part : source.mid (from, to - from).split ("case Qt::Key_"))
      {
        if (part.size () < 2 || ':' != part.at (1) || !part.contains ("Qt::AltModifier")) continue;
        letters << part.left (1);
        auto const mode = QRegularExpression {R"re(m_mode=="(\w+)" && e->modifiers\(\) & Qt::AltModifier)re"}.match (part).captured (1);
        int const key = part.at (0).unicode ();
        if (Qt::Key_H == key || Qt::Key_X == key) continue;   // Alt+H: NbmHaltKey.hpp; Alt+X: una voce di menu
        QVERIFY2 (nbm::mainmenu::windowUses (key, mode.isEmpty () ? QString {"FT8"} : mode), qPrintable (part.left (1)));
        QCOMPARE (nbm::mainmenu::windowUses (key, "FT8"), mode.isEmpty ());
      }
    QCOMPARE (letters.join (""), QString {"ABCGHORXZ"});
  }
};

QTEST_MAIN (TestNbmMainMenu);

#include "test_nbm_main_menu.moc"
