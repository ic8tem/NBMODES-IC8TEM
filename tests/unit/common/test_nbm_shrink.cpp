// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 819): pulsante che si stringe con la scritta intera e riga di comandi che va a capo
#include <QtTest>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QVBoxLayout>
#include "widgets/NbmElideLabel.hpp"
#include "widgets/NbmShrinkButton.hpp"
#include "widgets/NbmWrapRow.hpp"

class TestNbmShrink final : public QObject
{
  Q_OBJECT

  static bool inked (QImage const& im, int x0, int x1)
  {
    QRgb const back = im.pixel (im.width () / 2, 3);
    for (int x = x0; x < x1; ++x)
      for (int y = 4; y < im.height () - 4; ++y)
        if (im.pixel (x, y) != back) return true;
    return false;
  }

private Q_SLOTS:
  void minimumIsTheWholeTextAtEightPoints ()
  {
    QPushButton b {"Sendung aktivieren"};
    QFont f = b.font ();
    f.setPointSizeF (10);
    b.setFont (f);
    nbm::shrink::install (&b);
    QCOMPARE (b.minimumWidth (), int (nbm::shrink::textWidth (f, b.text ()) * .8 + .999) + 6);
    f.setPointSizeF (8);   // gia' al carattere minimo: cedono solo i margini
    b.setFont (f);
    nbm::shrink::install (&b);
    QCOMPARE (b.minimumWidth (), nbm::shrink::textWidth (f, b.text ()) + 6);
  }

  // 30/12: la scheda dei comandi cambiava forma secondo la lunghezza del nome della radio
  void longNameDoesNotWidenTheColumn ()
  {
    QWidget column;
    auto * v = new QVBoxLayout {&column};
    auto * field = new QLineEdit;
    field->setMinimumWidth (120);
    v->addWidget (field);
    auto * name = new nbm::ElideLabel {"IC"};
    name->setStyleSheet ("QLabel {background: #ffffff; color: #ff0000;}");
    v->addWidget (name);
    QSize const minimum = v->minimumSize (), hint = v->sizeHint ();
    QString const full = QString {"Instance: "} + QString (60, 'M');
    name->setText (full);
    v->invalidate ();
    QCOMPARE (v->minimumSize (), minimum);
    QCOMPARE (v->sizeHint (), hint);
    column.resize (minimum);
    column.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&column));
    QCOMPARE (name->width (), field->width ());
    QVERIFY (name->shown () != full);
    QVERIFY2 (name->shown ().startsWith ("Ins"), qPrintable (name->shown ()));   // finisce con «…», o con tre punti se il carattere non lo ha
    QCOMPARE (name->text (), full);
    auto const im = name->grab ().toImage ();   // accorciata, coi colori del tema
    int red = 0;
    for (int x = 0; x < im.width (); ++x)
      for (int y = 0; y < im.height (); ++y)
        {
          QColor const c {im.pixel (x, y)};
          if (c.red () > 200 && c.green () < 100 && c.blue () < 100) ++red;
        }
    QVERIFY (red > 20);
  }

  void installTwiceKeepsOnePainter ()
  {
    QPushButton b {"Monitor"};
    nbm::shrink::install (&b);
    int const n = b.children ().size ();
    b.setText ("Monitoraggio");
    nbm::shrink::install (&b);
    QCOMPARE (b.children ().size (), n);
    QVERIFY (b.minimumWidth () > nbm::shrink::minWidth (&b, "Monitor"));
  }

  void hintDoesNotChangeWhenNarrow ()
  {
    QPushButton b {"Halt TX"};
    nbm::shrink::install (&b);
    QSize const hint = b.sizeHint ();
    b.resize (b.minimumWidth (), 22);
    b.grab ();
    QCOMPARE (b.sizeHint (), hint);
  }

  void narrowTextStaysInsideTheButton ()
  {
    QPushButton b {"MMMMMMMMMM"};
    b.setStyleSheet ("QPushButton {background: #ffffff; color: #000000; border: 0; padding: 0px 8px;}");
    b.ensurePolished ();
    nbm::shrink::install (&b);
    b.resize (b.minimumWidth (), 24);
    auto const im = b.grab ().toImage ();
    QVERIFY (inked (im, 0, im.width ()));
    QVERIFY (!inked (im, 0, 1));
    QVERIFY (!inked (im, im.width () - 1, im.width ()));
  }

  // 31/12 (foto della 1.18): acceso il pulsante diventa grassetto e alla misura piena la scritta era tagliata dai margini
  void checkedBoldTextIsWholeAtFullSize ()
  {
    auto ink = [] (QImage const& im) {
        int first = im.width (), last = -1;
        for (int x = 0; x < im.width (); ++x) if (inked (im, x, x + 1)) {first = std::min (first, x); last = x;}
        return last - first + 1;
      };
    QPushButton b {"MonitorMonitorMonitor"};
    b.setCheckable (true);
    b.setChecked (true);
    b.setStyleSheet ("QPushButton {background: #ffffff; color: #000000; border: 0; padding: 1px 7px;} QPushButton:checked {font-weight: 700;}");
    b.ensurePolished ();
    nbm::shrink::install (&b);
    b.resize (300, 24);
    int const whole = ink (b.grab ().toImage ());   // con tutto lo spazio
    b.resize (b.sizeHint ().width (), 24);
    int const room = b.width () - 2 * nbm::shrink::kSide, now = ink (b.grab ().toImage ());
    QVERIFY2 (now >= std::min (whole, room) - 4, qPrintable (QString {"%1 px su %2, spazio %3"}.arg (now).arg (whole).arg (room)));
    QVERIFY (now <= b.width () - 2);
  }

  void rowsWrapOnlyWhenMinimumsDoNotFit ()
  {
    QCOMPARE (nbm::wrapRows ({50, 40, 60}, 6, 162), (QVector<int> {3}));
    QCOMPARE (nbm::wrapRows ({50, 40, 60}, 6, 161), (QVector<int> {2, 1}));
    QCOMPARE (nbm::wrapRows ({50, 40, 60}, 6, 30), (QVector<int> {1, 1, 1}));
  }

  void rowWidthsNeverOverflow ()
  {
    QVector<int> const min {50, 40, 60}, hint {120, 45, 90};
    for (int w = 162; w < 320; ++w)
      {
        auto const got = nbm::wrapWidths (min, hint, 6, w);
        int sum = 12;
        for (int i = 0; i < 3; ++i) {QVERIFY (got[i] >= min[i] && got[i] <= hint[i]); sum += got[i];}
        QCOMPARE (sum, std::min (w, 267));
      }
  }

  void sameWidthSameRowsAndNothingOverlaps ()
  {
    QWidget w;
    auto * v = new QVBoxLayout {&w};
    v->setContentsMargins (0, 0, 0, 0);
    auto * row = new nbm::WrapRow;
    row->setSpacing (6);
    v->addLayout (row);
    QVector<QPushButton *> bs;
    for (auto const * t : {"Generate standard messages", "Macro", "CQ", "SkipTx1", "Wait and Pounce"})
      {
        auto * b = new QPushButton {t};
        nbm::shrink::install (b);
        row->addWidget (b);
        bs << b;
      }
    v->addStretch (1);
    w.show ();
    QMap<int, QVector<QRect>> seen;
    for (int const width : {900, 500, 260, 200, 260, 500, 900})
      {
        w.resize (width, 300);
        QTest::qWait (30);
        QVector<QRect> now;
        for (auto * b : bs) now << b->geometry ();
        for (int i = 0; i < now.size (); ++i)
          {
            QVERIFY (now[i].width () >= bs[i]->minimumWidth ());
            QVERIFY (now[i].right () < std::max (width, w.width ()));
            for (int k = 0; k < i; ++k) QVERIFY (!now[i].intersects (now[k]));
          }
        if (seen.contains (width)) QCOMPARE (now, seen[width]);
        seen[width] = now;
      }
  }
};

QTEST_MAIN (TestNbmShrink)
#include "test_nbm_shrink.moc"
