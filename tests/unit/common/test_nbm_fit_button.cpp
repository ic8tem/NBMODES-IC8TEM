// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 655, Felipe CE3SX: «Clear dx ? Only with esc keyboard? Need a button for that please»; IC8TEM: «tutto
// deve essere visibile in tutte le gui»): «Pulisci DX» sopra il campo del locatore, accanto a «Locatore». Dove il nome non ci
// sta il pulsante scrive «× DX» o «×»: mai una scritta tagliata, mai sopra l'etichetta, mai la riga piu' alta di prima, in ogni
// tema, col carattere normale e con quello degli schermi piccoli, e in ogni lingua. Le viste vere le prova test_wsjtx_clear_dx_*.
#include <QtTest>
#include <QApplication>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QStyleOptionButton>

#include "qt_helpers.hpp"
#include "widgets/NbmFitButton.hpp"
#include "widgets/NbmTheme.hpp"

namespace
{
  QStringList forms (QString const& name) {return {name, QStringLiteral ("× DX"), QStringLiteral ("×")};}

  // posto per la scritta dentro il pulsante, secondo lo stile che lo disegna
  int textRoom (QPushButton const * b)
  {
    QStyleOptionButton o;
    o.initFrom (b);
    o.text = b->text ();
    return b->style ()->subElementRect (QStyle::SE_PushButtonContents, &o, b).width ();
  }
}

class TestNbmFitButton final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cleanup () {qApp->setStyleSheet ({});}

  void everyWidth_data ()
  {
    QTest::addColumn<bool> ("small");
    QTest::addColumn<QString> ("theme");
    QTest::addColumn<QString> ("name");
    QTest::addColumn<QString> ("label");
    for (bool const small : {false, true})
      for (auto const& t : nbm::themeNames ())
        {
          auto const where = t + (small ? " piccolo " : " ");
          QTest::newRow (qPrintable (where + "it")) << small << t << QStringLiteral ("Pulisci DX") << QStringLiteral ("Locatore");
          QTest::newRow (qPrintable (where + "de")) << small << t << QStringLiteral ("DX löschen") << QStringLiteral ("Locator");
          QTest::newRow (qPrintable (where + "ru")) << small << t << QStringLiteral ("Очистить DX") << QStringLiteral ("Локатор");
          QTest::newRow (qPrintable (where + "el")) << small << t << QStringLiteral ("Εκκαθάριση DX") << QStringLiteral ("Locator");
        }
  }
  // il blocco del DX come nella finestra: DX e campo a sinistra, etichetta con «Pulisci DX» e campo a destra
  void everyWidth ()
  {
    QFETCH (bool, small);
    QFETCH (QString, theme);
    QFETCH (QString, name);
    QFETCH (QString, label);
    qputenv ("NBM_SMALL_SCREEN", small ? "1" : "0");
    bool const classic = nbm::themeStyleSheet (theme).isEmpty ();
    auto style = [&theme] (int points) {
        qApp->setStyleSheet (nbm::applyThemeTo (main_window_style_sheet ({}, {}, false, QFont {"Arial", points}), theme));
      };
    style (10);
    QMainWindow window;   // le regole dei pulsanti piccoli valgono nella finestra principale
    auto * block = new QWidget;
    window.setCentralWidget (block);
    auto * g = new QGridLayout {block};
    g->setContentsMargins (0, 0, 0, 0);
    auto * dx = new QPushButton {QStringLiteral ("Nominativo DX"), block};
    dx->setProperty ("nbmFieldLabel", true);
    auto * call = new QLineEdit {block}, * grid = new QLineEdit {block};
    auto * head = new QWidget {block};
    auto * row = new QHBoxLayout {head};
    row->setContentsMargins (0, 0, 0, 0);
    row->setSpacing (0);
    auto * loc = new QLabel {label, head};
    loc->setProperty ("nbmFieldLabel", true);
    loc->setMargin (5);
    loc->setIndent (2);
    auto * clear = new nbm::FitButton {forms (name), head};
    clear->setObjectName (QStringLiteral ("nbmClearDx"));
    row->addWidget (loc);
    row->addStretch (1);
    row->addWidget (clear);
    g->addWidget (dx, 0, 0);
    g->addWidget (head, 0, 1);
    g->addWidget (call, 1, 0);
    g->addWidget (grid, 1, 1);
    g->setColumnStretch (0, 3);
    g->setColumnStretch (1, 2);
    window.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&window));
    QCOMPARE (clear->accessibleName (), name);

    // la scritta si sceglie dal posto: tutte e tre le forme, dalla piu' corta alla piu' lunga
    QStringList seen;
    int const wide = 6 * clear->sizeHint ().width ();
    for (int w = block->minimumSizeHint ().width (); w <= wide; w += 3)
      {
        window.resize (w, 80);
        QCoreApplication::sendPostedEvents (nullptr, QEvent::LayoutRequest);
        QCoreApplication::processEvents ();
        auto const where = QString {"%1, blocco di %2 px: «%3» in %4 px"}.arg (theme).arg (block->width ()).arg (clear->text ()).arg (clear->width ());
        QVERIFY2 (clear->fontMetrics ().horizontalAdvance (clear->text ()) + 14 <= clear->width (), qPrintable (where + ", tagliato"));
        if (!classic)
          QVERIFY2 (clear->fontMetrics ().horizontalAdvance (clear->text ()) <= textRoom (clear),
                    qPrintable (where + QString {", posto per la scritta %1"}.arg (textRoom (clear))));
        QVERIFY2 (loc->geometry ().right () < clear->x (), qPrintable (where + ", sopra l'etichetta"));
        QVERIFY2 (loc->width () >= loc->minimumSizeHint ().width (), qPrintable (where + ", etichetta tagliata"));
        QVERIFY2 (head->rect ().contains (clear->geometry ()), qPrintable (where + ", fuori dal suo posto"));
        if (seen.isEmpty () || seen.last () != clear->text ()) seen << clear->text ();
      }
    QCOMPARE (seen, (QStringList {QStringLiteral ("×"), QStringLiteral ("× DX"), name}));

    // la riga delle etichette resta alta com'era: la decidono ancora «Nominativo DX» e «Locatore»
    auto high = [] (QWidget * w) {return qMax (w->sizeHint ().height (), w->minimumHeight ());};
    QVERIFY2 (high (head) <= qMax (high (dx), high (loc)),
              qPrintable (QString {"%1: riga di %2 px, «Nominativo DX» %3, «%4» %5"}.arg (theme).arg (high (head)).arg (high (dx)).arg (label).arg (high (loc))));

    // cambiando il carattere la scritta si sceglie di nuovo (sugli schermi piccoli il carattere dei pulsanti e' fisso)
    if (small && !classic) return;
    int const before = clear->widthFor (name);
    style (18);
    QCoreApplication::sendPostedEvents (nullptr, QEvent::LayoutRequest);
    QCoreApplication::processEvents ();
    QVERIFY (clear->widthFor (name) > before);
    for (int w = wide; w >= block->minimumSizeHint ().width (); w -= 40)
      {
        window.resize (w, 80);
        QCoreApplication::processEvents ();
        QVERIFY2 (clear->widthFor (clear->text ()) <= clear->width (),
                  qPrintable (QString {"%1, carattere grande: «%2» in %3 px"}.arg (theme, clear->text ()).arg (clear->width ())));
      }
  }
};

QTEST_MAIN (TestNbmFitButton)
#include "test_nbm_fit_button.moc"
