// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 656, IC8TEM: «se io clicco su una pillola delle bande, essa non si spegne del tutto, e rimane
// visibile»). Nella finestra «Pulsanti di modi e bande» la pillola appena spenta prendeva il fuoco, diventava il pulsante del
// tasto Invio e il tema la lasciava blu come quelle accese. Con ogni tema, chiaro e scuro:
//  - spenta col mouse, col fuoco e il mouse ancora sopra, ha lo stesso colore di una pillola spenta mai toccata;
//  - quel colore non e' quello delle pillole accese;
//  - Invio preme «Applica», non la pillola.
// E la tendina Banda dice la banda in uso anche quando la sua pillola e' stata tolta.
#include <QtTest>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QImage>
#include <QPushButton>
#include <QVBoxLayout>

#include "widgets/NbmChoicePill.hpp"
#include "widgets/NbmTheme.hpp"

namespace
{
  // il colore del fondo, lontano dal testo e dagli angoli tondi
  QColor fill (QPushButton * b)
  {
    auto const img = b->grab ().toImage ();
    return img.pixelColor (img.width () / 2, qMax (2, int (4 * img.devicePixelRatio ())));
  }

  int distance (QColor const& a, QColor const& b)
  {
    return qAbs (a.red () - b.red ()) + qAbs (a.green () - b.green ()) + qAbs (a.blue () - b.blue ());
  }

  void hover (QPushButton * b)   // il mouse resta sopra la pillola appena cliccata
  {
    b->setAttribute (Qt::WA_UnderMouse, true);
    QEvent e {QEvent::Enter};
    QCoreApplication::sendEvent (b, &e);
    b->update ();
  }
}

class TestNbmChoicePill final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cleanup () {qApp->setStyleSheet ({});}

  void offLooksOff_data ()
  {
    QTest::addColumn<QString> ("theme");
    for (auto const& t : nbm::themeNames ()) QTest::newRow (qPrintable (t)) << t;
  }
  void offLooksOff ()
  {
    QFETCH (QString, theme);
    qApp->setStyleSheet (nbm::themeStyleSheet (theme));
    QDialog dlg;
    auto * v = new QVBoxLayout {&dlg};
    auto * clicked = nbm::choicePill (QStringLiteral ("QO-100"), &dlg, true);
    auto * off = nbm::choicePill (QStringLiteral ("QO-100"), &dlg, false);
    auto * on = nbm::choicePill (QStringLiteral ("QO-100"), &dlg, true);
    for (auto * b : {clicked, off, on}) v->addWidget (b);
    auto * box = new QDialogButtonBox {QDialogButtonBox::Apply | QDialogButtonBox::Cancel, &dlg};
    auto * apply = box->button (QDialogButtonBox::Apply);
    apply->setDefault (true);
    v->addWidget (box);
    int applied = 0;
    connect (apply, &QPushButton::clicked, &dlg, [&] {++applied;});
    dlg.show ();
    dlg.activateWindow ();
    QVERIFY (QTest::qWaitForWindowActive (&dlg));

    auto const lit = fill (on), unlit = fill (off);
    QVERIFY2 (distance (lit, unlit) > 12, qPrintable (theme + ": accesa " + lit.name () + ", spenta " + unlit.name ()));

    QTest::mouseClick (clicked, Qt::LeftButton);
    QVERIFY (!clicked->isChecked ());
    hover (clicked);
    auto const now = fill (clicked);
    QVERIFY2 (distance (now, unlit) <= 6,
              qPrintable (theme + ": appena spenta " + now.name () + ", spenta " + unlit.name () + ", accesa " + lit.name ()));
    QVERIFY2 (!clicked->isDefault () && apply->isDefault (), qPrintable (theme));

    QTest::keyClick (clicked, Qt::Key_Return);   // Invio con la pillola appena cliccata
    QVERIFY (!clicked->isChecked ());
    QCOMPARE (applied, 1);

    QTest::mouseClick (clicked, Qt::LeftButton);   // e si riaccende
    QVERIFY (clicked->isChecked ());
    QVERIFY2 (distance (fill (clicked), lit) <= 6, qPrintable (theme));
  }

  void closedComboSaysWhereYouAre ()
  {
    QComboBox c;
    c.addItems ({QStringLiteral ("40 m"), QStringLiteral ("20 m")});
    c.setCurrentIndex (-1);
    nbm::showBandNow (&c, QStringLiteral ("QO-100"));
    QCOMPARE (c.count (), 2);                     // non torna nell'elenco
    QCOMPARE (c.currentText (), QString {});
    QCOMPARE (c.placeholderText (), QStringLiteral ("QO-100"));
    QVERIFY (c.minimumSizeHint ().width () >= c.fontMetrics ().horizontalAdvance (QStringLiteral ("QO-100")));
    c.setCurrentIndex (1);
    nbm::showBandNow (&c, {});
    QCOMPARE (c.placeholderText (), QString {});
    QCOMPARE (c.minimumContentsLength (), 0);
  }
};

QTEST_MAIN (TestNbmChoicePill)
#include "test_nbm_choice_pill.moc"
