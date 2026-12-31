// IC8TEM-Claude (1/1, voce 935): la domanda di uscita in TX o a meta' di un QSO: dice con chi, tiene Arresta TX a portata e
// offre «Chiudi a fine QSO»; senza TX e' quella di sempre. Finestre vere, senza schermo (offscreen)
#include <QtTest>
#include <QApplication>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QTimer>

#include "widgets/NbmGpu.hpp"
#include "widgets/NbmHostDialogs.hpp"

// NbmHostDialogs.cpp ha anche il popup di adattamento al computer: qui la scheda grafica non serve
namespace nbm
{
  QString gpuName () {return {};}
  GpuInfo const& detectGpu () {static GpuInfo const none; return none;}
  int gpuLoadPercent () {return -1;}
  bool gpuWaterfallWanted (QSettings *, QString *) {return false;}
}

class TestNbmExitDialog : public QObject
{
  Q_OBJECT

  static QPushButton * button (QDialog * d, char const * text)
  {
    for (auto * b : d->findChildren<QPushButton *> ()) if (b->text () == QLatin1String (text)) return b;
    return nullptr;
  }

  // apre la domanda e ci lavora sopra a finestra aperta
  static nbm::ExitAnswer ask (nbm::ExitQuestion const& q, std::function<void (QDialog *)> act, bool * extra = nullptr)
  {
    QTimer::singleShot (0, [act] {
        auto * d = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
        QVERIFY (d);
        QCOMPARE (d->objectName (), QStringLiteral ("nbmConfirmExit"));   // la cerca nbmAcceptExitPrompt
        act (d);
        if (d->isVisible ()) d->reject ();
      });
    return nbm::confirmExit (nullptr, q, extra);
  }

private Q_SLOTS:
  void quietStationAsksAsBefore ()
  {
    nbm::ExitQuestion q;
    q.state = [] {return nbm::ExitState {};};
    q.haltTx = [] {};
    QCOMPARE (int (ask (q, [] (QDialog * d) {
        QVERIFY (!button (d, "Close at end of QSO")->isVisible ());
        QVERIFY (!button (d, "Halt Tx")->isVisible ());
        QVERIFY (!d->findChild<QLabel *> ("nbmExitNow")->isVisible ());
        QTest::keyClick (d, Qt::Key_Return);
      })), int (nbm::ExitAnswer::Yes));
    QCOMPARE (int (ask (q, [] (QDialog * d) {QTest::keyClick (d, Qt::Key_Escape);})), int (nbm::ExitAnswer::No));
  }

  void inQsoSaysWithWhom ()
  {
    nbm::ExitState s;
    s.calls = QStringList {"K1ABC", "DL1XYZ"};
    s.onAir = s.txOn = true;
    int halts = 0;
    nbm::ExitQuestion q;
    q.extraQuestion = "extra";
    q.state = [&s] {return s;};
    q.haltTx = [&] {++halts; s = nbm::ExitState {};};
    bool extra = false;
    // Invio = a fine QSO, con la casella
    QCOMPARE (int (ask (q, [] (QDialog * d) {
        QVERIFY (d->findChild<QLabel *> ("nbmExitNow")->text ().contains ("K1ABC, DL1XYZ"));
        QVERIFY (button (d, "Halt Tx")->isVisible ());
        QTest::keyClick (d, Qt::Key_Return);
      }, &extra)), int (nbm::ExitAnswer::AtQsoEnd));
    QVERIFY (extra);
    // Windows che si spegne preme «Si'»
    QCOMPARE (int (ask (q, [] (QDialog * d) {d->accept ();})), int (nbm::ExitAnswer::Yes));
    // Arresta TX da qui: la finestra resta, e torna quella di sempre
    QCOMPARE (int (ask (q, [&halts] (QDialog * d) {
        button (d, "Halt Tx")->click ();
        QCOMPARE (halts, 1);
        QVERIFY (d->isVisible ());
        QVERIFY (!button (d, "Halt Tx")->isVisible ());
        QVERIFY (!button (d, "Close at end of QSO")->isVisible ());
        QTest::keyClick (d, Qt::Key_Return);
      })), int (nbm::ExitAnswer::Yes));
  }

  void changesWhileOpen ()
  {
    nbm::ExitState s;
    nbm::ExitQuestion q;
    q.state = [&s] {return s;};
    q.haltTx = [] {};
    QCOMPARE (int (ask (q, [&s] (QDialog * d) {
        s.onAir = s.txOn = true;                            // parte un CQ
        QTRY_VERIFY (button (d, "Halt Tx")->isVisible ());
        QVERIFY (!button (d, "Close at end of QSO")->isVisible ());
        QVERIFY (d->findChild<QLabel *> ("nbmExitNow")->isVisible ());
        s.calls << "K1ABC";                                 // uno risponde
        QTRY_VERIFY (button (d, "Close at end of QSO")->isVisible ());
        button (d, "No")->setFocus ();                      // il fuoco scelto dall'operatore non si sposta
        QTest::qWait (700);
        QVERIFY (button (d, "No")->hasFocus () || !QApplication::focusWidget ());
        s.canWait = false;
        QTRY_VERIFY (!button (d, "Close at end of QSO")->isVisible ());
      })), int (nbm::ExitAnswer::No));
  }

  void pendingWindowCancels ()
  {
    QWidget parent;
    int cancels = 0;
    QPointer<QDialog> w = nbm::exitPendingWindow (&parent, {"K1ABC"}, "12:34 UTC", [&cancels] {++cancels;});
    QVERIFY (!w->isModal ());                               // Arresta TX resta raggiungibile
    auto const text = w->findChild<QLabel *> ()->text ();
    QVERIFY (text.contains ("K1ABC") && text.contains ("12:34 UTC"));
    button (w, "Do not close")->click ();
    QCOMPARE (cancels, 1);
    w = nbm::exitPendingWindow (&parent, {"K1ABC"}, "12:34 UTC", [&cancels] {++cancels;});
    w->close ();
    QCOMPARE (cancels, 2);
    QTRY_VERIFY (!w);
  }
};

QTEST_MAIN (TestNbmExitDialog)
#include "test_nbm_exit_dialog.moc"
