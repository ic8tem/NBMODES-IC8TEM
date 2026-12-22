// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 658, IC8TEM per Felipe CE3SX: «al momento se lui preme esc dopo che si sia cliccato su tx1 (per
// superare e partire con tx2), in realtà ritorna l'uso di tx1. questo è il comportamento di jtdx che serve introdurre»).
//  - la scelta dell'operatore vale sempre, tranne dove Tx1 non si puo' scegliere (Hound, nominativo composto, contest), e
//    finita l'eccezione torna lei;
//  - Tx1 saltato si vede in ogni tema, chiaro, scuro e «WSJT-X classico»: prima, coi temi NBMODES, era uguale a uno acceso.
// Le viste e i tasti (Esc, F4, Hound, Multi Answer) li prova test_wsjtx_tx1_skip nel programma vero.
#include <QtTest>
#include <QApplication>
#include <QGridLayout>
#include <QImage>
#include <QLineEdit>
#include <QPushButton>
#include <cmath>

#include "qt_helpers.hpp"
#include "widgets/NbmTheme.hpp"
#include "widgets/NbmTx1Choice.hpp"

namespace
{
  double luminance (QColor const& c)
  {
    auto const lin = [] (double v) {return v <= .03928 ? v / 12.92 : std::pow ((v + .055) / 1.055, 2.4);};
    return .2126 * lin (c.redF ()) + .7152 * lin (c.greenF ()) + .0722 * lin (c.blueF ());
  }
  double contrast (QColor const& a, QColor const& b)
  {
    double const x = luminance (a), y = luminance (b);
    return (qMax (x, y) + .05) / (qMin (x, y) + .05);
  }
  QColor over (QColor const& top, QColor const& bottom)   // colore a meta' trasparenza sopra il fondo
  {
    double const a = top.alphaF ();
    return QColor::fromRgbF (top.redF () * a + bottom.redF () * (1. - a), top.greenF () * a + bottom.greenF () * (1. - a),
                             top.blueF () * a + bottom.blueF () * (1. - a));
  }
  int differentPixels (QImage const& a, QImage const& b)
  {
    if (a.size () != b.size ()) return a.width () * a.height ();
    int n = 0;
    for (int y = 0; y < a.height (); ++y)
      for (int x = 0; x < a.width (); ++x)
        if (a.pixel (x, y) != b.pixel (x, y)) ++n;
    return n;
  }
}

class TestNbmTx1Choice final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cleanup () {qApp->setStyleSheet ({});}

  void rule_data ()
  {
    QTest::addColumn<bool> ("wanted");
    QTest::addColumn<bool> ("required");
    QTest::addColumn<bool> ("contestReport");
    QTest::addColumn<bool> ("contestLocator");
    QTest::addColumn<bool> ("used");
    QTest::addColumn<bool> ("choose");
    QTest::newRow ("di serie") << true << false << false << false << true << true;
    QTest::newRow ("saltato") << false << false << false << false << false << true;
    QTest::newRow ("saltato, ma Hound o nominativo composto") << false << true << false << false << true << false;
    QTest::newRow ("saltato, ma EU VHF") << false << false << false << true << true << false;
    QTest::newRow ("contest dal rapporto") << true << false << true << false << false << false;
    QTest::newRow ("contest dal rapporto, nominativo composto") << true << true << true << false << false << false;
  }
  void rule ()
  {
    QFETCH (bool, wanted);
    QFETCH (bool, required);
    QFETCH (bool, contestReport);
    QFETCH (bool, contestLocator);
    nbm::tx1::Facts f;
    f.wanted = wanted;
    f.required = required;
    f.contestReport = contestReport;
    f.contestLocator = contestLocator;
    QTEST (nbm::tx1::used (f), "used");
    QTEST (nbm::tx1::canChoose (f), "choose");
    // finita l'eccezione vale di nuovo la scelta dell'operatore
    f.required = f.contestReport = f.contestLocator = false;
    QCOMPARE (nbm::tx1::used (f), wanted);
  }

  void seenInEveryTheme_data ()
  {
    QTest::addColumn<QString> ("theme");
    for (auto const& t : nbm::themeNames ()) QTest::newRow (qPrintable (t)) << t;
  }
  void seenInEveryTheme ()
  {
    QFETCH (QString, theme);
    bool const classic = nbm::themeStyleSheet (theme).isEmpty ();
    // come nel programma (MainWindow::applyApplicationStyle)
    qApp->setStyleSheet (nbm::applyThemeTo (main_window_style_sheet ({}, {}, false, QFont {"Arial", 10}), theme));
    QWidget window;
    auto * g = new QGridLayout {&window};
    QPushButton * b[2];
    QLineEdit * m[2];
    for (int i = 0; i < 2; ++i)
      {
        b[i] = new QPushButton {QString {"Tx&%1"}.arg (i + 1), &window};
        b[i]->setObjectName (QString {"txb%1"}.arg (i + 1));
        m[i] = new QLineEdit {QStringLiteral ("SP9ABC CE3SX FF46"), &window};
        m[i]->setObjectName (QString {"tx%1"}.arg (i + 1));
        b[i]->setMaximumHeight (21);   // misura fissata dalla vista (Vista 1024)
        m[i]->setMaximumHeight (21);
        g->addWidget (b[i], i, 0);
        g->addWidget (m[i], i, 1);
      }
    window.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&window));
    auto const word = QStringLiteral ("saltato");
    auto const button = b[0]->grab ().toImage (), field = m[0]->grab ().toImage ();
    auto const size = b[0]->size ();
    QVERIFY (!b[0]->font ().strikeOut ());

    // saltato: come fa il programma, campo spento e segno
    m[0]->setEnabled (false);
    nbm::tx1::show (b[0], m[0], true, word);
    QCoreApplication::processEvents ();
    QVERIFY2 (b[0]->font ().strikeOut () && !b[1]->font ().strikeOut (), qPrintable (theme));
    QVERIFY2 (differentPixels (button, b[0]->grab ().toImage ()) >= 12, qPrintable (theme + ": «Tx1» saltato uguale a quello usato"));
    QVERIFY2 (differentPixels (field, m[0]->grab ().toImage ()) >= 60, qPrintable (theme + ": messaggio saltato uguale a quello usato"));
    QCOMPARE (b[0]->size (), size);
    QCOMPARE (b[0]->maximumHeight (), 21);
    QCOMPARE (m[0]->maximumHeight (), 21);

    // dopo Esc il campo e' vuoto: la parola «saltato» si legge
    m[0]->clear ();
    QCOMPARE (m[0]->placeholderText (), word);
    if (!classic)
      {
        QColor const back {nbm::themeColor (theme, "panel")};
        auto const seen = over (m[0]->palette ().color (QPalette::Disabled, QPalette::PlaceholderText), back);
        QVERIFY2 (contrast (seen, back) >= 3., qPrintable (QString {"%1: contrasto %2"}.arg (theme).arg (contrast (seen, back))));
        // «Chiama con il locatore (Tx1)»: saltato di regola, ma il prossimo messaggio e' lui: resta il riquadro del tema
        update_dynamic_property (m[0], "nbmNext", true);
        auto const next = m[0]->grab ().toImage ();
        QCOMPARE (next.pixelColor (next.width () / 2, 0).name (), QColor {nbm::themeColor (theme, "accent")}.name ());
        update_dynamic_property (m[0], "nbmNext", false);
      }

    // e rimesso torna com'era
    m[0]->setText (QStringLiteral ("SP9ABC CE3SX FF46"));
    m[0]->setEnabled (true);
    nbm::tx1::show (b[0], m[0], false, word);
    QCoreApplication::processEvents ();
    QVERIFY2 (!b[0]->font ().strikeOut (), qPrintable (theme));
    QCOMPARE (m[0]->placeholderText (), QString {});
    QCOMPARE (differentPixels (button, b[0]->grab ().toImage ()), 0);
    QCOMPARE (differentPixels (field, m[0]->grab ().toImage ()), 0);
  }
};

QTEST_MAIN (TestNbmTx1Choice)
#include "test_nbm_tx1_choice.moc"
