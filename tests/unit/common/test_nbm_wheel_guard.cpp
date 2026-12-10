// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 113 = voce 32 V6): la rotella cambia caselle numeriche e tendine solo dopo un
// clic sul campo, in tutto il programma (widgets/NbmWheelGuard.hpp).
//
// Una pagina che scorre (QScrollArea) con caselle numeriche, una tendina, una tendina scrivibile, una lista e
// un'area che usa la rotella da sola (come il waterfall). Gli eventi della rotella sono mandati «spontanei»,
// cioe' come quelli veri del mouse: Qt da' il fuoco secondo la politica del campo e propaga al genitore
// l'evento rifiutato. La prova «senzaGuardia» mostra che, senza il filtro, la rotella cambia davvero il
// valore di un campo senza fuoco (quindi la prova vede il difetto).
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QTest>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtTest/qtestspontaneevent.h>

#include "widgets/NbmWheelGuard.hpp"

namespace
{
  // come il waterfall / lo spettro: usa la rotella senza bisogno di fuoco
  class WheelSink final : public QWidget
  {
  public:
    int wheels {0};
    WheelSink () {setMinimumSize (200, 80);}
  protected:
    void wheelEvent (QWheelEvent * e) override {++wheels; e->accept ();}
  };

  struct Page
  {
    QScrollArea area;
    QWidget * content {nullptr};
    QSpinBox * spin {nullptr};
    QDoubleSpinBox * dspin {nullptr};
    QComboBox * combo {nullptr};
    QComboBox * editableCombo {nullptr};
    QSpinBox * exempt {nullptr};
    QSpinBox * noFocus {nullptr};
    QListWidget * list {nullptr};
    WheelSink * sink {nullptr};
    QPushButton * start {nullptr};   // tiene il fuoco all apertura (se no lo prende la prima casella)
    bool exposed {false};

    Page ()
    {
      content = new QWidget;
      auto * layout = new QVBoxLayout {content};
      start = new QPushButton {QStringLiteral ("inizio")};
      layout->addWidget (start);
      spin = new QSpinBox;
      spin->setRange (0, 100);
      spin->setValue (50);
      dspin = new QDoubleSpinBox;
      dspin->setRange (0., 10.);
      dspin->setValue (5.);
      combo = new QComboBox;
      editableCombo = new QComboBox;
      editableCombo->setEditable (true);
      for (auto * c : {combo, editableCombo})
        {
          c->addItems ({"uno", "due", "tre", "quattro", "cinque"});
          c->setCurrentIndex (2);
        }
      exempt = new QSpinBox;
      exempt->setRange (0, 100);
      exempt->setValue (50);
      exempt->setProperty (nbm::wheelWithoutClickProperty, true);
      noFocus = new QSpinBox;
      noFocus->setRange (0, 100);
      noFocus->setValue (50);
      noFocus->setFocusPolicy (Qt::NoFocus);
      list = new QListWidget;
      for (int i = 0; i < 100; ++i) list->addItem (QString::number (i));
      list->setFixedHeight (120);
      sink = new WheelSink;
      for (QWidget * w : std::initializer_list<QWidget *> {spin, dspin, combo, editableCombo, exempt, noFocus, list, sink})
        layout->addWidget (w);
      layout->addSpacing (2000);   // la pagina scorre
      area.setWidget (content);
      area.setWidgetResizable (true);
      area.resize (320, 300);
      area.show ();
      area.activateWindow ();
      exposed = QTest::qWaitForWindowExposed (&area);
      start->setFocus (Qt::OtherFocusReason);
      QApplication::processEvents ();
    }

    int scroll () const {return area.verticalScrollBar ()->value ();}

    // un passo di rotella «vero» (spontaneo) al centro del campo, consegnato al figlio sotto il mouse
    // (per le caselle e le tendine scrivibili e' la riga di testo interna, come col mouse vero)
    static void wheel (QWidget * field, int dy = -120)
    {
      QPoint const centre = field->rect ().center ();
      QWidget * leaf = field->childAt (centre);
      if (!leaf) leaf = field;
      QPointF const local = leaf->mapFrom (field, centre);
      QPointF const global = field->mapToGlobal (centre);
      QWheelEvent event {local, global, {}, QPoint {0, dy}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false};
      QSpontaneKeyEvent::setSpontaneous (&event);
      qApp->notify (leaf, &event);   // come QTest: sendEvent azzererebbe il flag spontaneo
      QApplication::processEvents ();
    }
  };
}

class NbmWheelGuardTest : public QObject
{
  Q_OBJECT

  QPointer<QObject> guard_;

private Q_SLOTS:
  void init ()
  {
    guard_ = nbm::createWheelGuard (qApp);
    qApp->installEventFilter (guard_);
  }

  void cleanup ()
  {
    delete guard_;   // toglie anche il filtro
  }

  // il difetto: senza la guardia la rotella su una casella senza fuoco le da' il fuoco e cambia il valore
  void senzaGuardia ()
  {
    delete guard_;
    Page page;
    QVERIFY (page.exposed);
    QVERIFY (!page.spin->hasFocus ());
    Page::wheel (page.spin);
    QVERIFY2 (page.spin->value () != 50, "senza guardia la rotella doveva cambiare la casella");
  }

  void politicaDelFuoco ()
  {
    Page page;
    QVERIFY (page.exposed);
    for (QWidget * w : std::initializer_list<QWidget *> {page.spin, page.dspin, page.combo, page.editableCombo})
      {
        QVERIFY2 (!(w->focusPolicy () & (Qt::WheelFocus & ~Qt::StrongFocus)), w->metaObject ()->className ());
        QVERIFY (w->focusPolicy () & Qt::ClickFocus);   // il clic e il Tab danno ancora il fuoco
        QVERIFY (w->focusPolicy () & Qt::TabFocus);
      }
    QCOMPARE (page.noFocus->focusPolicy (), Qt::NoFocus);
  }

  void caselleSenzaFuocoScorronoLaPagina ()
  {
    Page page;
    QVERIFY (page.exposed);
    page.area.verticalScrollBar ()->setValue (0);
    for (QWidget * w : std::initializer_list<QWidget *> {page.spin, page.dspin})
      {
        int const before = page.scroll ();
        Page::wheel (w);
        QVERIFY2 (page.scroll () > before, w->metaObject ()->className ());
        QVERIFY (!w->hasFocus ());
        page.area.verticalScrollBar ()->setValue (0);
      }
    QCOMPARE (page.spin->value (), 50);
    QCOMPARE (page.dspin->value (), 5.);
  }

  void tendineSenzaFuocoScorronoLaPagina ()
  {
    Page page;
    QVERIFY (page.exposed);
    for (QComboBox * c : {page.combo, page.editableCombo})
      {
        page.area.verticalScrollBar ()->setValue (0);
        Page::wheel (c);
        QVERIFY2 (page.scroll () > 0, c->isEditable () ? "scrivibile" : "semplice");
        QCOMPARE (c->currentIndex (), 2);
        QVERIFY (!c->hasFocus ());
      }
  }

  void dopoIlClicLaRotellaCambiaIlValore ()
  {
    Page page;
    QVERIFY (page.exposed);
    page.area.verticalScrollBar ()->setValue (0);
    QTest::mouseClick (page.spin, Qt::LeftButton, Qt::NoModifier, page.spin->rect ().center () - QPoint {20, 0});
    QApplication::processEvents ();
    QVERIFY (page.spin->hasFocus () || page.area.focusWidget () == page.spin);
    int const before = page.scroll ();
    Page::wheel (page.spin, -120);
    QVERIFY2 (page.spin->value () < 50, qPrintable (QString::number (page.spin->value ())));
    QCOMPARE (page.scroll (), before);   // la pagina non scorre

    // tendina: il fuoco col Tab (un clic aprirebbe l'elenco)
    page.combo->setFocus (Qt::TabFocusReason);
    QApplication::processEvents ();
    Page::wheel (page.combo, -120);
    QCOMPARE (page.combo->currentIndex (), 3);
    QCOMPARE (page.scroll (), before);

    page.editableCombo->setFocus (Qt::TabFocusReason);
    QApplication::processEvents ();
    Page::wheel (page.editableCombo, 120);
    QCOMPARE (page.editableCombo->currentIndex (), 1);
  }

  void ilFuocoPassaAUnAltroCampo ()
  {
    Page page;
    QVERIFY (page.exposed);
    page.spin->setFocus (Qt::TabFocusReason);
    page.dspin->setFocus (Qt::TabFocusReason);   // ora il fuoco e' sulla seconda casella
    QApplication::processEvents ();
    page.area.verticalScrollBar ()->setValue (0);
    Page::wheel (page.spin);
    QCOMPARE (page.spin->value (), 50);
    QVERIFY (page.scroll () > 0);
  }

  void eccezioni ()
  {
    Page page;
    QVERIFY (page.exposed);
    Page::wheel (page.exempt);
    QVERIFY (page.exempt->value () != 50);   // proprieta' nbmWheelWithoutClick
    Page::wheel (page.noFocus);
    QVERIFY (page.noFocus->value () != 50);  // senza fuoco possibile: la rotella resta com'era
  }

  void listeEWaterfallNonCambiano ()
  {
    Page page;
    QVERIFY (page.exposed);
    page.area.verticalScrollBar ()->setValue (0);
    page.area.ensureWidgetVisible (page.list);
    QApplication::processEvents ();
    int const pageScroll = page.scroll ();
    QCOMPARE (page.list->verticalScrollBar ()->value (), 0);
    Page::wheel (page.list->viewport ());
    QVERIFY (page.list->verticalScrollBar ()->value () > 0);   // la lista scorre lei, senza clic
    QCOMPARE (page.scroll (), pageScroll);

    page.area.ensureWidgetVisible (page.sink);
    QApplication::processEvents ();
    int const before = page.scroll ();
    Page::wheel (page.sink);
    QCOMPARE (page.sink->wheels, 1);   // il waterfall riceve la rotella come prima
    QCOMPARE (page.scroll (), before);
  }

  void campoInUnMenuACompara ()
  {
    QWidget popup {nullptr, Qt::Popup};
    auto * spin = new QSpinBox {&popup};
    spin->setRange (0, 100);
    spin->setValue (50);
    QVERIFY (!nbm::wheelGuardApplies (spin));
    QWidget normal;
    auto * spin2 = new QSpinBox {&normal};
    QVERIFY (nbm::wheelGuardApplies (spin2));
    QVERIFY (!nbm::wheelGuardApplies (new QLineEdit {&normal}));
  }
};

QTEST_MAIN (NbmWheelGuardTest)
#include "test_nbm_wheel_guard.moc"
