// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 767, IC8TEM: «in tutte le gui serve un pulsante di cancella il call dalla casella preposta»): la «×»
// dentro la casella del nominativo. In ogni tema, chiaro o scuro, e a ogni misura sta tutta nella casella, si distingue dallo
// sfondo, il testo non ci finisce sotto e la casella non diventa piu' alta. Le viste vere le prova test_wsjtx_clear_dx_*.
#include <QtTest>
#include <QApplication>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMainWindow>

#include "qt_helpers.hpp"
#include "widgets/NbmBoxClear.hpp"
#include "widgets/NbmTheme.hpp"

class TestNbmBoxClear final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cleanup () {qApp->setStyleSheet ({});}

  void everyTheme_data ()
  {
    QTest::addColumn<QString> ("theme");
    QTest::addColumn<bool> ("small");
    for (bool const small : {false, true})
      for (auto const& t : nbm::themeNames ()) QTest::newRow (qPrintable (t + (small ? " piccolo" : ""))) << t << small;
  }
  void everyTheme ()
  {
    QFETCH (QString, theme);
    QFETCH (bool, small);
    qputenv ("NBM_SMALL_SCREEN", small ? "1" : "0");
    qApp->setStyleSheet (nbm::applyThemeTo (main_window_style_sheet ({}, {}, false, QFont {"Arial", 10}), theme));
    QMainWindow window;
    auto * block = new QWidget;
    window.setCentralWidget (block);
    auto * row = new QHBoxLayout {block};
    auto * plain = new QLineEdit {block}, * box = new QLineEdit {block};
    auto * x = new nbm::BoxClear {box};
    row->addWidget (plain);
    row->addWidget (box);
    // col cursore dentro alcuni temi fanno il bordo piu' spesso: si confrontano tutte e due senza
    plain->setFocusPolicy (Qt::NoFocus);
    box->setFocusPolicy (Qt::NoFocus);
    window.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&window));
    QCOMPARE (box->sizeHint ().height (), plain->sizeHint ().height ());

    for (int const w : {90, 130, 240})
      for (int const h : {17, 20, 30})
        {
          box->setFixedSize (w, h);
          box->setText (QStringLiteral ("IK0NHT/PM"));
          QCoreApplication::processEvents ();
          auto const where = QString {"%1, casella %2x%3, pulsante %4,%5 %6x%7"}.arg (theme).arg (w).arg (h)
                               .arg (x->x ()).arg (x->y ()).arg (x->width ()).arg (x->height ());
          QVERIFY2 (box->rect ().adjusted (1, 1, -1, -1).contains (x->geometry ()), qPrintable (where));
          QVERIFY2 (x->width () == x->height () && x->width () >= 12, qPrintable (where));
          // il cursore in fondo a un testo troppo lungo resta a sinistra della «×»
          box->setText (QString (60, QLatin1Char {'W'}));
          box->end (false);
          box->grab ();   // QLineEdit scorre il testo fino al cursore solo quando si disegna
          QVERIFY2 (box->inputMethodQuery (Qt::ImCursorRectangle).toRect ().center ().x () < x->x (), qPrintable (where));
          // si distingue dallo sfondo: pulsante contro casella e segno contro pulsante
          box->clear ();
          auto const im = box->grab ().toImage ().convertToFormat (QImage::Format_RGB32);
          qreal const dpr = im.devicePixelRatio ();
          auto at = [&im, dpr] (QPoint p) {return qGray (im.pixel ((QPointF {p} * dpr).toPoint ()));};
          QPoint const inside {x->x () + x->width () / 2, x->y () + 2}, outside {x->x () - 6, x->geometry ().center ().y ()};
          QVERIFY2 (qAbs (at (inside) - at (outside)) > 30, qPrintable (where + QString {", grigi %1 e %2"}.arg (at (inside)).arg (at (outside))));
          QVERIFY2 (at (x->geometry ().center ()) - at (inside) > 60, qPrintable (where + ", segno poco visibile"));
        }
  }

  // il clic va al pulsante e non toglie il cursore dalla casella
  void click ()
  {
    QLineEdit box;
    nbm::BoxClear x {&box};
    int clicks = 0;
    connect (&x, &QAbstractButton::clicked, &box, [&clicks] {++clicks;});
    box.resize (120, 22);
    box.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&box));
    box.setFocus ();
    QTest::mouseClick (box.childAt (x.geometry ().center ()), Qt::LeftButton);
    QCOMPARE (clicks, 1);
    QCOMPARE (x.focusPolicy (), Qt::NoFocus);
    QTest::mouseClick (&box, Qt::LeftButton, {}, QPoint {10, 11});
    QCOMPARE (clicks, 1);
  }

  void station_data ()
  {
    QTest::addColumn<QString> ("message");
    QTest::addColumn<bool> ("names");
    QTest::newRow ("73") << "EA7ALL DK5EW 73" << true;
    QTest::newRow ("fra parentesi") << "<EA7ALL/P> DK5EW RR73" << true;
    QTest::newRow ("minuscolo") << "ea7all dk5ew 73" << true;
    QTest::newRow ("testo libero") << "TNX ERWIN 73" << false;
    QTest::newRow ("un altro") << "EA7AL DK5EW 73" << false;
    QTest::newRow ("vuoto") << "" << false;
  }
  void station ()
  {
    QFETCH (QString, message);
    QFETCH (bool, names);
    QCOMPARE (nbm::box::callsStation (message, QStringLiteral ("EA7ALL")), names);
    QVERIFY (!nbm::box::callsStation (message, QString {}));
  }
};

QTEST_MAIN (TestNbmBoxClear)
#include "test_nbm_box_clear.moc"
