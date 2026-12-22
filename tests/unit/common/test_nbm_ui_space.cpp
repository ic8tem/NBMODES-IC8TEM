// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 554, IC8TEM: «iw1acl segnala su linux e mac troppo spazio perso nella gui principale»):
//  - «MS Shell Dlg 2» fuori da Windows diventa Inter nella misura che occupa lo stesso posto; gli altri caratteri restano;
//  - margini, spazi e barre degli stili del sistema scendono alle misure di Windows e non salgono mai;
//  - la riga «Banda» c'e' solo se ha almeno un pulsante; «Stato» passa in coda ai modi e torna;
//  - le caselle accanto ai parametri del modo e i parametri su una riga, solo se entrano nel minimo della scheda.
#include <QtTest>
#include <QApplication>
#include <QCheckBox>
#include <QFontDatabase>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "qt_helpers.hpp"
#include "widgets/NbmCardNarrow.hpp"
#include "widgets/NbmStrips.hpp"
#include "widgets/NbmTheme.hpp"
#include "widgets/NbmUiMetrics.hpp"

using namespace nbm;

class TestNbmUiSpace final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void fontOnEachSystem ()
  {
    QFont const shell10 {QStringLiteral ("MS Shell Dlg 2"), 10};
    QFont const shell8 {QStringLiteral ("MS Shell Dlg 2"), 8};
    QFont const chosen {QStringLiteral ("Noto Sans"), 11};
    QCOMPARE (portableUiFont (shell10, true, false), shell10);          // Windows: come prima
    auto const linux10 = portableUiFont (shell10, false, false);
    QCOMPARE (linux10.family (), QStringLiteral ("Inter"));
    QCOMPARE (linux10.pointSizeF (), 9.5);
    QCOMPARE (portableUiFont (shell8, false, false).pointSizeF (), 7.5);
    auto const mac10 = portableUiFont (shell10, false, true);
    QCOMPARE (mac10.family (), QStringLiteral ("Inter"));
    QCOMPARE (mac10.pointSizeF (), 10.);                                // 72 dpi: la misura resta
    QCOMPARE (portableUiFont (chosen, false, false), chosen);           // scelto dall'operatore
    QCOMPARE (portableUiFont (linux10, false, false), linux10);         // due volte = una
  }

  // il testo prende la misura dal foglio di stile, non dal QFont: il mezzo punto deve arrivarci
  void halfPointReachesTheStyleSheet ()
  {
    QVERIFY (font_as_stylesheet (portableUiFont (QFont {QStringLiteral ("MS Shell Dlg 2"), 10}, false, false)).contains (QStringLiteral ("font-size: 9.5pt")));
    QVERIFY (font_as_stylesheet (portableUiFont (QFont {QStringLiteral ("MS Shell Dlg 2"), 8}, false, false)).contains (QStringLiteral ("font-size: 7.5pt")));
    QFont f {QStringLiteral ("Inter")};
    f.setPointSizeF (9.75);
    QVERIFY (font_as_stylesheet (f).contains (QStringLiteral ("font-size: 10pt")));   // come prima
    f.setPointSizeF (8.25);
    QVERIFY (font_as_stylesheet (f).contains (QStringLiteral ("font-size: 8pt")));
    f.setPointSize (10);
    QVERIFY (font_as_stylesheet (f).contains (QStringLiteral ("font-size: 10pt")));
  }

  void metricsOnlyShrink ()
  {
    using S = QStyle;
    for (bool mac : {false, true})
      {
        QCOMPARE (uimetrics::compact (S::PM_LayoutLeftMargin, 20, mac), 9);
        QCOMPARE (uimetrics::compact (S::PM_LayoutTopMargin, 4, mac), 4);
        QCOMPARE (uimetrics::compact (S::PM_LayoutVerticalSpacing, -1, mac), 6);
        QCOMPARE (uimetrics::compact (S::PM_LayoutHorizontalSpacing, 0, mac), 0);
      }
    QCOMPARE (uimetrics::compact (S::PM_ScrollBarExtent, 21, false), 17);
    QCOMPARE (uimetrics::compact (S::PM_ScrollBarExtent, 14, false), 14);
    QCOMPARE (uimetrics::compact (S::PM_ScrollBarExtent, 21, true), 21);   // sul Mac le disegna il sistema
    QCOMPARE (uimetrics::compact (S::PM_ButtonMargin, 12, false), 12);     // il resto non si tocca
  }

  void styleReachesTheLayouts ()
  {
    for (auto l : {uimetrics::Like::Linux, uimetrics::Like::Mac})
      {
        QWidget w;
        auto * style = new uimetrics::CompactStyle {QStringLiteral ("fusion"), l == uimetrics::Like::Mac, l, true};
        style->setParent (&w);
        w.setStyle (style);
        QHBoxLayout h {&w};
        QCOMPARE (h.contentsMargins (), QMargins (9, 9, 9, 9));
        QCOMPARE (h.spacing (), 6);
      }
  }

  void bandRowOnlyWithButtons ()
  {
    TopBars bars;
    bars.resize (1200, 80);
    QList<QPushButton *> hf {new QPushButton {QStringLiteral ("40m")}, new QPushButton {QStringLiteral ("20m")}};
    QList<QPushButton *> vhf {new QPushButton {QStringLiteral ("2m")}};
    bars.adoptBandButtons ({hf, vhf});
    auto * strip = bars.findChild<QWidget *> (QStringLiteral ("nbmBandStrip"));
    auto * modes = bars.findChild<QWidget *> (QStringLiteral ("nbmModeStrip"));
    QVERIFY (strip && modes);
    bars.asideButton ()->show ();
    bars.show ();
    QTRY_VERIFY (strip->isVisible ());
    QCOMPARE (bars.asideButton ()->parentWidget (), strip);
    int const with = bars.sizeHint ().height ();

    for (auto * b : hf + vhf) b->hide ();   // Vista › Pulsanti delle bande spento
    QTRY_VERIFY (!strip->isVisible ());
    QCOMPARE (bars.asideButton ()->parentWidget (), modes);
    QVERIFY (bars.asideButton ()->isVisible ());
    QVERIFY (bars.sizeHint ().height () < with);

    hf.first ()->show ();   // uno solo basta
    QTRY_VERIFY (strip->isVisible ());
    QCOMPARE (bars.asideButton ()->parentWidget (), strip);
    QVERIFY (bars.asideButton ()->isVisible ());

    // spenti con le righe nascoste (tendine nella barra blu) e poi righe di nuovo visibili
    bars.setRowsShown (false);
    hf.first ()->hide ();
    QCoreApplication::processEvents ();
    bars.setRowsShown (true);
    QTRY_VERIFY (!strip->isVisible ());
    QCOMPARE (bars.asideButton ()->parentWidget (), modes);

    // riga unica (finestre piccole)
    bars.setOneRow (true);
    auto * combo = bars.findChild<QComboBox *> (QStringLiteral ("nbmOneRowBand"));
    QVERIFY (combo && combo->isHidden ());
    vhf.first ()->show ();
    QTRY_VERIFY (!combo->isHidden ());
    QCOMPARE (combo->count (), 1);
    bars.setOneRow (false);
    QTRY_VERIFY (strip->isVisible ());
    QCOMPARE (bars.asideButton ()->parentWidget (), strip);
  }

  void modeRowsPickFewest ()
  {
    auto same = [] (card::ModeRows a, bool beside, bool two) {return a.beside == beside && a.twoRows == two;};
    QVERIFY (same (card::modeRows (600, 100, 400, 240, 14), true, false));
    QVERIFY (same (card::modeRows (420, 100, 400, 240, 14), true, true));
    QVERIFY (same (card::modeRows (300, 200, 290, 240, 14), false, false));
    QVERIFY (same (card::modeRows (250, 200, 400, 240, 14), false, true));
    QVERIFY (same (card::modeRows (100, 200, 400, 240, 14), false, true));   // non entra niente: come prima
    QVERIFY (same (card::modeRows (400, 0, 400, 240, 14), true, false));     // caselle nascoste: niente stacco
  }

  void formNeedMatchesTheGrid ()
  {
    QWidget w;
    auto * g = new QGridLayout {&w};
    g->setContentsMargins (0, 0, 0, 0);
    g->setHorizontalSpacing (12);
    QList<QPushButton *> all;
    for (int i = 0; i < 8; ++i)
      {
        auto * b = new QPushButton {QString (4 + i * 2, QLatin1Char ('x')), &w};
        g->addWidget (b, 0, i);
        all << b;
      }
    all[1]->hide ();
    all[6]->hide ();
    int const one = card::formNeed (g, false, 5), two = card::formNeed (g, true, 5);
    QCOMPARE (one, g->minimumSize ().width ());
    card::regridForm (g, true, 5);
    g->activate ();
    QCOMPARE (two, g->minimumSize ().width ());
    QCOMPARE (card::formNeed (g, false, 5), one);   // stessa risposta qualunque sia la forma di adesso
    QCOMPARE (card::formNeed (g, true, 5), two);
    QVERIFY (two < one);
  }

  void ignoredButtonStillCounts ()
  {
    QWidget w;
    auto * h = new QHBoxLayout {&w};
    h->setSpacing (8);
    auto * a = new QPushButton {QStringLiteral ("Log QSO"), &w};
    auto * b = new QPushButton {QStringLiteral ("Ignora"), &w};
    b->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Fixed);
    h->addWidget (a);
    h->addWidget (b);
    h->addStretch (1);
    QLayoutItem * volatile item = h;   // il compilatore non deve seguire il tipo: avviso falso di array-bounds (-Werror)
    QCOMPARE (card::itemNeed (item), a->sizeHint ().width () + 8 + b->sizeHint ().width ());
  }
};

QTEST_MAIN (TestNbmUiSpace)
#include "test_nbm_ui_space.moc"
