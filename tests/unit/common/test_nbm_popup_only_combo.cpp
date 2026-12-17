// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 407, verifica notturna 451 punto 3): le tendine Modo/Banda della riga unica cambiano
// solo scegliendo dall'elenco aperto
#include <QtTest>
#include <QComboBox>
#include <QKeyEvent>
#include <QWheelEvent>
#include "widgets/NbmPopupOnlyCombo.hpp"

class TestNbmPopupOnlyCombo final : public QObject
{
  Q_OBJECT

  static QComboBox * make (QWidget * parent)
  {
    auto * c = new QComboBox {parent};
    c->addItems ({"20m", "40m", "80m"});
    c->setFocusPolicy (Qt::StrongFocus);
    c->setCurrentIndex (1);
    new nbm::PopupOnlyCombo {c};
    return c;
  }

private Q_SLOTS:
  void wheelWithFocusDoesNotChange ()
  {
    QWidget w;
    auto * c = make (&w);
    w.show ();
    c->setFocus ();
    QSignalSpy spy {c, QOverload<int>::of (&QComboBox::activated)};
    QWheelEvent e {QPointF {5, 5}, QPointF {5, 5}, QPoint {}, QPoint {0, -120}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false};
    QApplication::sendEvent (c, &e);
    QCOMPARE (c->currentIndex (), 1);
    QCOMPARE (spy.count (), 0);
    QVERIFY (!e.isAccepted ());   // passa al genitore
  }

  void arrowsAndLettersDoNotChange ()
  {
    QWidget w;
    auto * c = make (&w);
    w.show ();
    c->setFocus ();
    QSignalSpy spy {c, QOverload<int>::of (&QComboBox::activated)};
    for (int k : {Qt::Key_Down, Qt::Key_Up, Qt::Key_PageDown, Qt::Key_PageUp, Qt::Key_End, Qt::Key_Home})
      QTest::keyClick (c, static_cast<Qt::Key> (k));
    QTest::keyClicks (c, "80m");
    QCOMPARE (c->currentIndex (), 1);
    QCOMPARE (spy.count (), 0);
  }

  void altDownIsLeftForOpeningTheList ()
  {
    QKeyEvent e {QEvent::KeyPress, Qt::Key_Down, Qt::AltModifier};
    QVERIFY (!nbm::PopupOnlyCombo::changesCurrent (&e));
    QKeyEvent space {QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier, " "};
    QVERIFY (!nbm::PopupOnlyCombo::changesCurrent (&space));
    QKeyEvent tab {QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier};
    QVERIFY (!nbm::PopupOnlyCombo::changesCurrent (&tab));
    QKeyEvent down {QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier};
    QVERIFY (nbm::PopupOnlyCombo::changesCurrent (&down));
    QKeyEvent altUp {QEvent::KeyPress, Qt::Key_Up, Qt::AltModifier};
    QVERIFY (nbm::PopupOnlyCombo::changesCurrent (&altUp));   // Alt+su non apre l'elenco: cambierebbe la voce
    QKeyEvent alt2 {QEvent::KeyPress, Qt::Key_2, Qt::AltModifier, "2"};
    QVERIFY (nbm::PopupOnlyCombo::changesCurrent (&alt2));    // la ricerca per lettera con Alt
  }

};

QTEST_MAIN (TestNbmPopupOnlyCombo)
#include "test_nbm_popup_only_combo.moc"
