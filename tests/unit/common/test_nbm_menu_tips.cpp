// IC8TEM-Claude (17/12, voce 412): fumetti dei menu: quale testo, dove sta, tabella in ordine
#include <QtTest>

#include <QAction>
#include <QComboBox>
#include <QElapsedTimer>
#include <QHelpEvent>
#include <QMenu>
#include <QSet>
#include <QToolTip>

#include "widgets/NbmMenuTips.hpp"
#include "widgets/NbmToolTipWrap.hpp"

class TestNbmMenuTips final
  : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void tableIsSound ()
  {
    QSet<QString> seen;
    for (auto const& t : nbm::menuTipTable ())
      {
        QString const key = QLatin1String {t.key};
        QVERIFY2 (!key.isEmpty () && !seen.contains (key), t.key);
        seen.insert (key);
        QVERIFY2 (t.text && qstrlen (t.text) > 5, t.key);
        QVERIFY2 (qstrlen (t.text) <= 150, t.key);   // una o due righe
      }
    QVERIFY (seen.size () > 250);
  }

  Q_SLOT void whichText ()
  {
    QMenu menu;
    auto * known = menu.addAction (QStringLiteral ("Open"));
    known->setObjectName (QStringLiteral ("actionOpen"));
    QVERIFY (nbm::menuTipText (known, &menu).startsWith (QStringLiteral ("Opens a recorded WAV")));
    // il fumetto proprio vince; uguale al nome (anche con & e puntini) non conta
    known->setToolTip (QStringLiteral ("Testo suo"));
    QCOMPARE (nbm::menuTipText (known, &menu), QStringLiteral ("Testo suo"));
    auto * same = menu.addAction (QStringLiteral ("&Classic..."));
    same->setToolTip (QStringLiteral ("Classic"));
    QVERIFY (nbm::ownMenuTip (same).isEmpty ());
    // voce sconosciuta: niente fumetto
    auto * unknown = menu.addAction (QStringLiteral ("Boh"));
    QVERIFY (nbm::menuTipText (unknown, &menu).isEmpty ());
  }

  Q_SLOT void valuesTakeTheSubmenuText ()
  {
    QMenu parent;
    auto * values = parent.addMenu (QStringLiteral ("Largest drift searched"));
    values->setObjectName (QStringLiteral ("nbmMenuDriftMax"));
    auto * two = values->addAction (QStringLiteral ("2"));
    QString const text = nbm::menuTipText (two, values);
    QVERIFY (!text.isEmpty ());
    QCOMPARE (text, nbm::menuTipText (values->menuAction (), &parent));
    // grigia: in coda il perche' (quello del sottomenu dei valori)
    two->setEnabled (false);
    QVERIFY (nbm::menuTipText (two, values).endsWith (QStringLiteral ("Turn on Drift recovery first.")));
    two->setProperty ("nbmWhyDisabled", QStringLiteral ("Motivo"));
    QVERIFY (nbm::menuTipText (two, values).endsWith (QStringLiteral ("\nMotivo")));
    // un sottomenu che non e' di soli valori non passa il testo alle voci
    auto * other = parent.addMenu (QStringLiteral ("Save"));
    other->setObjectName (QStringLiteral ("menuSave"));
    QVERIFY (nbm::menuTipText (other->addAction (QStringLiteral ("X")), other).isEmpty ());
  }

  Q_SLOT void position ()
  {
    QRect const screen {0, 0, 1024, 728};
    QSize const tip {300, 40};
    QRect const entry {110, 200, 180, 20};
    QRect const menu {100, 100, 200, 400};
    // a destra del menu, all'altezza della voce
    QCOMPARE (nbm::menuTipPosition (menu, entry, tip, screen, {}), QPoint (300, 200));
    // a destra c'e' il sottomenu aperto: a sinistra non ci sta, allora sotto
    QCOMPARE (nbm::menuTipPosition (menu, entry, tip, screen, {QRect {300, 180, 250, 300}}), QPoint (110, 500));
    // menu contro il bordo destro: a sinistra
    QRect const right {824, 100, 200, 400};
    QCOMPARE (nbm::menuTipPosition (right, QRect {834, 200, 180, 20}, tip, screen, {}), QPoint (524, 200));
    // menu che occupa tutto (finestra piccola): sopra la voce, per non coprire la successiva
    QRect const all {0, 0, 1024, 728};
    QPoint const p = nbm::menuTipPosition (all, entry, tip, screen, {});
    QVERIFY (!QRect (p, tip).intersects (entry));
    QVERIFY (screen.contains (QRect (p, tip)));
    QCOMPARE (p.y () + tip.height (), entry.top ());
    // in cima allo schermo non c'e' posto sopra: sotto la voce
    QRect const high {110, 4, 180, 20};
    QCOMPARE (nbm::menuTipPosition (all, high, tip, screen, {}).y (), high.bottom () + 1);
  }

  // costo all'apertura di un menu, prima e dopo il filtro (i numeri si leggono nel registro della prova)
  static qint64 openingCost ()
  {
    QMenu menu;
    for (int i = 0; i < 60; ++i) menu.addAction (QStringLiteral ("voce %1").arg (i));
    QElapsedTimer timer;
    timer.start ();
    for (int i = 0; i < 300; ++i)
      {
        menu.popup (QPoint {20, 20});
        QApplication::processEvents ();
        menu.hide ();
        QApplication::processEvents ();
      }
    return timer.nsecsElapsed () / 300 / 1000;   // microsecondi per apertura
  }

  Q_SLOT void shownByTheApplicationFilter ()
  {
    openingCost ();   // riscaldamento (caratteri, stile)
    qint64 const before = openingCost ();
    nbm::installToolTipWrap (qApp);
    qint64 const after = openingCost ();
    qWarning ("apertura menu di 60 voci: senza filtro %lld us, col filtro %lld us", static_cast<long long> (before),
           static_cast<long long> (after));
    QMenu menu;   // creato dopo il filtro, senza setToolTipsVisible: e' il caso di ogni menu del programma
    auto * open = menu.addAction (QStringLiteral ("Open"));
    open->setObjectName (QStringLiteral ("actionOpen"));
    menu.popup (QPoint {20, 20});
    QVERIFY (QTest::qWaitForWindowExposed (&menu));
    QPoint const at = menu.actionGeometry (open).center ();
    QHelpEvent help {QEvent::ToolTip, at, menu.mapToGlobal (at)};
    QApplication::sendEvent (&menu, &help);
    QVERIFY (QToolTip::isVisible ());
    QVERIFY2 (QToolTip::text ().contains (QStringLiteral ("Opens a recorded")), qPrintable (QToolTip::text ()));
    // di fianco, non sopra il menu
    QWidget * tip = nullptr;
    for (auto * w : QApplication::topLevelWidgets ())
      if (w->inherits ("QTipLabel") && w->isVisible ()) tip = w;
    QVERIFY (tip);
    QVERIFY (!tip->geometry ().intersects (menu.geometry ()));
    // spenti: niente fumetto
    QToolTip::hideText ();
    QTRY_VERIFY (!QToolTip::isVisible ());
    nbm::setMenuTipsEnabled (false);
    QApplication::sendEvent (&menu, &help);
    QVERIFY (!QToolTip::isVisible ());
    nbm::setMenuTipsEnabled (true);
  }

  Q_SLOT void comboItems ()
  {
    QWidget root;
    auto * combo = new QComboBox {&root};
    combo->setObjectName (QStringLiteral ("comboBoxHoundSort"));
    combo->addItems ({"Random", "Call"});
    nbm::applyComboTips (&root);
    QVERIFY (!combo->itemData (1, Qt::ToolTipRole).toString ().isEmpty ());
  }
};

QTEST_MAIN (TestNbmMenuTips)
#include "test_nbm_menu_tips.moc"
