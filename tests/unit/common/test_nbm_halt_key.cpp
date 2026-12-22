// IC8TEM-Claude (22/12, voce 578): Alt+H ferma sempre la trasmissione (widgets/NbmHaltKey.hpp), qualunque cosa nella
// finestra abbia la stessa lettera: il menu «&Help», un pulsante tradotto («&Hangolás» = Tune), un campo col cursore.

#include <memory>

#include <QtTest>
#include <QDialog>
#include <QFile>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenuBar>
#include <QPushButton>
#include <QShortcut>
#include <QSpinBox>
#include <QTextEdit>
#include <QVBoxLayout>

#include "widgets/NbmHaltKey.hpp"
#include "widgets/NbmMainMenu.hpp"

namespace
{
  struct Window
  {
    QMainWindow w;
    QLineEdit * call {new QLineEdit};
    QSpinBox * hz {new QSpinBox};
    QTextEdit * lines {new QTextEdit};
    QPushButton * tune {new QPushButton {QStringLiteral ("&Hangolás")}};
    QMenu * root {nullptr};
    int halts {0};
    int tunes {0};
    std::unique_ptr<nbm::HaltKey> key;

    explicit Window (bool withKey)
    {
      auto * page = new QWidget;
      auto * box = new QVBoxLayout {page};
      lines->setReadOnly (true);
      for (QWidget * child : {static_cast<QWidget *> (call), static_cast<QWidget *> (hz), static_cast<QWidget *> (lines),
                              static_cast<QWidget *> (tune)}) box->addWidget (child);
      w.setCentralWidget (page);
      for (auto const * title : {"&File", "&Help"}) w.menuBar ()->addMenu (QString::fromLatin1 (title))->addAction ("x");
      root = nbm::mainmenu::collapse (w.menuBar (), nullptr, QStringLiteral ("☰ Menu"));
      QObject::connect (tune, &QPushButton::clicked, [this] {++tunes;});
      if (withKey) key.reset (new nbm::HaltKey {[this] {++halts;}});
    }

    bool activate ()
    {
      w.show ();
      w.activateWindow ();
      return QTest::qWaitForWindowActive (&w);
    }
  };

  void altH (QWidget * target, bool autoRepeat = false)
  {
    if (!autoRepeat) {QTest::keyClick (target, Qt::Key_H, Qt::AltModifier); return;}
    QKeyEvent again {QEvent::KeyPress, Qt::Key_H, Qt::AltModifier, QStringLiteral ("h"), true};
    QApplication::sendEvent (target, &again);
  }
}

class TestNbmHaltKey final
  : public QObject
{
  Q_OBJECT

private:
  // com'era: la lettera del pulsante vince (qui parte il Tune), e senza un'altra scorciatoia la «h» finisce nel campo
  Q_SLOT void withoutTheFilterOthersTakeIt ()
  {
    Window x {false};
    QVERIFY (x.activate ());
    x.call->setFocus ();
    altH (x.call);
    QTRY_COMPARE (x.tunes, 1);
    x.tune->setText ("Tune");
    altH (x.call);
    QCOMPARE (x.call->text (), QString {"h"});
  }

  Q_SLOT void stopsWhereverTheCursorIs_data ()
  {
    QTest::addColumn<QString> ("where");
    for (auto const * where : {"call", "hz", "lines", "tune", "window", "menu"}) QTest::newRow (where) << QString {where};
  }

  Q_SLOT void stopsWhereverTheCursorIs ()
  {
    QFETCH (QString, where);
    Window x {true};
    // una seconda scorciatoia Alt+H, come quella che il menu unico dava a «&Help»
    int others = 0;
    QShortcut other {QKeySequence {QStringLiteral ("Alt+H")}, &x.w};
    connect (&other, &QShortcut::activated, [&others] {++others;});
    connect (&other, &QShortcut::activatedAmbiguously, [&others] {++others;});
    x.call->setText ("K1ABC");
    QVERIFY (x.activate ());
    QWidget * target = where == "call" ? x.call : where == "hz" ? static_cast<QWidget *> (x.hz)
      : where == "lines" ? static_cast<QWidget *> (x.lines) : where == "tune" ? static_cast<QWidget *> (x.tune) : &x.w;
    if (where == "menu")
      {
        x.root->popup (x.w.mapToGlobal (QPoint {0, 0}));
        QTRY_VERIFY (x.root->isVisible ());
        target = x.root;
      }
    else target->setFocus ();
    altH (target);
    QCOMPARE (x.halts, 1);
    altH (target);
    QCOMPARE (x.halts, 2);
    QTest::qWait (150);          // il clic di una lettera Alt+ arriva 100 ms dopo
    QCOMPARE (x.tunes, 0);
    QCOMPARE (others, 0);
    QCOMPARE (x.call->text (), QString {"K1ABC"});
    x.root->hide ();
  }

  // la cascata, il display MS, il log: finestre a parte, senza genitore
  Q_SLOT void stopsFromAnotherWindow ()
  {
    Window x {true};
    QVERIFY (x.activate ());
    QLineEdit apart;
    apart.show ();
    apart.activateWindow ();
    QVERIFY (QTest::qWaitForWindowActive (&apart));
    altH (&apart);
    QCOMPARE (x.halts, 1);
    QVERIFY (apart.text ().isEmpty ());
  }

  Q_SLOT void holdingTheKeyStopsOnce ()
  {
    Window x {true};
    QVERIFY (x.activate ());
    x.call->setFocus ();
    altH (x.call);
    for (int i = 0; i < 5; ++i) altH (x.call, true);
    QCOMPARE (x.halts, 1);
    QVERIFY (x.call->text ().isEmpty ());
  }

  Q_SLOT void otherKeysAreUntouched ()
  {
    Window x {true};
    int files = 0;
    QShortcut other {QKeySequence {QStringLiteral ("Alt+G")}, &x.w};
    connect (&other, &QShortcut::activated, [&files] {++files;});
    QVERIFY (x.activate ());
    x.call->setFocus ();
    QTest::keyClicks (x.call, "hH");
    QCOMPARE (x.call->text (), QString {"hH"});
    QTest::keyClick (x.call, Qt::Key_G, Qt::AltModifier);
    QCOMPARE (files, 1);
    QKeyEvent const altGr {QEvent::KeyPress, Qt::Key_H, Qt::ControlModifier | Qt::AltModifier};
    QVERIFY (!nbm::HaltKey::matches (altGr));
    QKeyEvent const shifted {QEvent::KeyPress, Qt::Key_H, Qt::ShiftModifier | Qt::AltModifier};
    QVERIFY (nbm::HaltKey::matches (shifted));
    QTest::keyClick (x.call, Qt::Key_H, Qt::ControlModifier);
    QCOMPARE (x.halts, 0);
  }

  // Impostazioni e' una finestra che blocca il programma: «&Hardware» resta sua
  Q_SLOT void aModalDialogKeepsItsLetters ()
  {
    Window x {true};
    QVERIFY (x.activate ());
    QDialog settings;            // senza genitore: offscreen non attiva una finestra figlia di un'altra
    settings.setModal (true);
    auto * hardware = new QPushButton {QStringLiteral ("&Hardware"), &settings};
    int clicks = 0;
    connect (hardware, &QPushButton::clicked, [&clicks] {++clicks;});
    settings.show ();
    settings.activateWindow ();
    QVERIFY (QTest::qWaitForWindowActive (&settings));
    altH (&settings);
    QTRY_COMPARE (clicks, 1);
    QCOMPARE (x.halts, 0);
    settings.hide ();
    altH (&x.w);
    QCOMPARE (x.halts, 1);
  }

  // il menu unico non registra piu' Alt+H; le altre lettere restano
  Q_SLOT void theSingleMenuLeavesTheLetterFree ()
  {
    Window x {false};
    QStringList keys;
    for (auto * s : x.w.menuBar ()->findChildren<QShortcut *> ()) keys << s->key ().toString ();
    QCOMPARE (keys, QStringList {"Alt+F"});
  }

  Q_SLOT void theMainWindowUsesIt ()
  {
    QFile file {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow.cpp")};
    QVERIFY (file.open (QIODevice::ReadOnly));
    QVERIFY (QString::fromUtf8 (file.readAll ()).contains ("new nbm::HaltKey {[this] {on_stopTxButton_clicked ();}, this};"));
  }
};

QTEST_MAIN (TestNbmHaltKey);

#include "test_nbm_halt_key.moc"
