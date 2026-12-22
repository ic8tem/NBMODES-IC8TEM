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
#include <QRegularExpression>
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

  // tastiera russa: Qt vede la «Р» (0x0420), Windows il tasto H (0x48). La stessa «Р» da un altro tasto non conta
  Q_SLOT void aCyrillicKeyboardStopsToo ()
  {
#if defined (Q_OS_WIN)
    Window x {true};
    QVERIFY (x.activate ());
    x.call->setFocus ();
    QKeyEvent press {QEvent::KeyPress, 0x0420, Qt::AltModifier, 0x23, 0x48, 0, QString {QChar {0x0440}}};
    QApplication::sendEvent (x.call, &press);
    QCOMPARE (x.halts, 1);
    QVERIFY (x.call->text ().isEmpty ());
    QKeyEvent other {QEvent::KeyPress, 0x0420, Qt::AltModifier, 0x22, 0x47, 0, QString {QChar {0x0440}}};
    QVERIFY (!nbm::HaltKey::matches (other));
    QKeyEvent const plain {QEvent::KeyPress, 0x0420, Qt::NoModifier, 0x23, 0x48, 0, QString {QChar {0x0440}}};
    QVERIFY (!nbm::HaltKey::matches (plain));
    // tastiera azera: il codice 0x48 e' della «N», e Alt+N non ferma la TX
    QKeyEvent const azeri {QEvent::KeyPress, Qt::Key_N, Qt::AltModifier, 0x31, 0x48, 0, QStringLiteral ("n")};
    QVERIFY (!nbm::HaltKey::matches (azeri));
    QKeyEvent const azeriH {QEvent::KeyPress, Qt::Key_H, Qt::AltModifier, 0x23, 0x4e, 0, QStringLiteral ("h")};
    QVERIFY (nbm::HaltKey::matches (azeriH));
#else
    QSKIP ("codice del tasto di Windows");
#endif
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

  // «Log File Error» compare da solo mentre si trasmette e ha solo OK: nessuno usa la H, quindi si ferma la TX
  Q_SLOT void aNoticeWithoutTheLetterStillStops ()
  {
    Window x {true};
    QVERIFY (x.activate ());
    QDialog notice;
    notice.setModal (true);
    auto * ok = new QPushButton {QStringLiteral ("OK"), &notice};
    auto * field = new QLineEdit {&notice};
    int clicks = 0;
    connect (ok, &QPushButton::clicked, [&clicks] {++clicks;});
    notice.show ();
    notice.activateWindow ();
    QVERIFY (QTest::qWaitForWindowActive (&notice));
    ok->setFocus ();
    altH (ok);
    QCOMPARE (x.halts, 1);
    altH (ok, true);             // tenuto premuto
    QCOMPARE (x.halts, 1);
    field->setFocus ();
    altH (field);
    QCOMPARE (x.halts, 2);
    QVERIFY (field->text ().isEmpty ());
    QCOMPARE (clicks, 0);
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
    QRegularExpression const line {R"(^[ \t]*new nbm::HaltKey \{\[this\] \{on_stopTxButton_clicked \(\);\}, this\};)",
        QRegularExpression::MultilineOption};      // dall'inizio della riga: commentata non vale
    QVERIFY (line.match (QString::fromUtf8 (file.readAll ())).hasMatch ());
  }
};

QTEST_MAIN (TestNbmHaltKey);

#include "test_nbm_halt_key.moc"
