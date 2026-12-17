// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 478): cosa sta nella barra blu in alto, secondo la larghezza
#include <QtTest>
#include "widgets/NbmHeaderFit.hpp"

using namespace nbm::headerfit;

class TestNbmHeaderFit final : public QObject
{
  Q_OBJECT

  // misure tipiche della vista normale: titolo, sottotitolo, ☰ Menu, Fox/Hound + due pulsanti, profilo, tendine
  static Widths typical ()
  {
    Widths w;
    w.title = 190;
    w.subtitle = 210;
    w.menus = 80;
    w.buttons = 340;
    w.profile = 130;
    w.combos = 230;
    return w;
  }

private Q_SLOTS:
  void nothingToAddLeavesTheBarAlone ()
  {
    // senza profilo e con le righe visibili la barra e' quella di sempre, anche stretta
    for (int available : {300, 700, 1024, 1800})
      {
        auto const p = plan (available, typical (), false, false);
        QVERIFY (p.subtitle);
        QVERIFY (!p.profile);
        QVERIFY (!p.combos);
      }
  }

  void wideBarHasEverything ()
  {
    auto const p = plan (1800, typical (), true, true);
    QVERIFY (p.subtitle);
    QVERIFY (p.profile);
    QVERIFY (p.combos);
  }

  void subtitleGoesFirst ()
  {
    // senza sottotitolo ci stanno profilo e tendine, con il sottotitolo no
    auto const w = typical ();
    int const withoutSubtitle = w.title + w.menus + w.buttons + w.profile + w.combos;
    auto const p = plan (withoutSubtitle, w, true, true);
    QVERIFY (!p.subtitle);
    QVERIFY (p.profile);
    QVERIFY (p.combos);
    // un pixel in piu' e il sottotitolo torna
    QVERIFY (!plan (withoutSubtitle + w.subtitle - 1, w, true, true).subtitle);
    QVERIFY (plan (withoutSubtitle + w.subtitle, w, true, true).subtitle);
  }

  void profileGivesWayBeforeTheCombos ()
  {
    auto const w = typical ();
    int const noProfile = w.title + w.menus + w.buttons + w.combos;
    auto const p = plan (noProfile, w, true, true);
    QVERIFY (!p.subtitle);
    QVERIFY (!p.profile);   // la pillola cede: resta ☰ › Profili e il pulsante della barra di stato
    QVERIFY (p.combos);
  }

  void combosNeverGiveWay ()
  {
    auto const p = plan (100, typical (), true, true);
    QVERIFY (!p.subtitle);
    QVERIFY (!p.profile);
    QVERIFY (p.combos);   // sono l'unico modo di scegliere modo e banda dalla finestra
  }

  void profileAloneKeepsItsRoomWhenRowsAreShown ()
  {
    auto const w = typical ();
    int const need = w.title + w.subtitle + w.menus + w.buttons + w.profile;
    QVERIFY (plan (need, w, true, false).profile);
    QVERIFY (plan (need, w, true, false).subtitle);
    auto const tight = plan (need - 1, w, true, false);
    QVERIFY (!tight.subtitle);
    QVERIFY (tight.profile);
    QVERIFY (!tight.combos);   // righe visibili: le tendine non ci sono
  }

  void combosOnlyWhenRowsAreHidden ()
  {
    QVERIFY (!plan (1800, typical (), true, false).combos);
    QVERIFY (plan (1800, typical (), false, true).combos);
  }

  void noFlickerAtTheEdge ()
  {
    // stesse misure, stessa risposta: la barra non cambia da sola se la larghezza non cambia
    auto const w = typical ();
    for (int available = 600; available < 1400; available += 7)
      {
        auto const a = plan (available, w, true, true);
        auto const b = plan (available, w, true, true);
        QCOMPARE (a.subtitle, b.subtitle);
        QCOMPARE (a.profile, b.profile);
        QCOMPARE (a.combos, b.combos);
      }
  }

  void widerNeverLosesAPiece ()
  {
    auto const w = typical ();
    auto prev = plan (0, w, true, true);
    for (int available = 0; available <= 1600; ++available)
      {
        auto const p = plan (available, w, true, true);
        QVERIFY (p.subtitle >= prev.subtitle);   // allargando, un pezzo che c'era non sparisce
        QVERIFY (p.profile >= prev.profile);
        prev = p;
      }
  }

  void labelsGoBeforeTheProfile ()
  {
    auto w = typical ();
    w.labels = 60;   // di cui 60 px di etichette «Modo» e «Banda»
    int const noLabels = w.title + w.menus + w.buttons + w.profile + (w.combos - w.labels);   // 910
    auto const a = plan (noLabels, w, true, true);
    QVERIFY (!a.subtitle);
    QVERIFY (!a.labels);
    QVERIFY (a.profile);
    QVERIFY (a.combos);
    // un pixel in meno: cede anche la pillola, le tendine restano (senza etichette)
    auto const b = plan (noLabels - 1, w, true, true);
    QVERIFY (!b.labels);
    QVERIFY (!b.profile);
    QVERIFY (b.combos);
    // senza sottotitolo ma con le etichette: ci sta con 970 px
    auto const c = plan (w.title + w.menus + w.buttons + w.profile + w.combos, w, true, true);
    QVERIFY (!c.subtitle);
    QVERIFY (c.labels);
    QVERIFY (c.profile);
  }

  void rowsAutomaticHideBelow1100 ()
  {
    using rows::Choice;
    QVERIFY (!rows::shown (Choice::Automatic, 1024));
    QVERIFY (!rows::shown (Choice::Automatic, 1099));
    QVERIFY (rows::shown (Choice::Automatic, 1100));
    QVERIFY (rows::shown (Choice::Automatic, 1366));
    QVERIFY (rows::shown (Choice::Automatic, 1800));
  }

  void rowsOperatorChoiceWinsAtEveryWidth ()
  {
    using rows::Choice;
    for (int w : {640, 1024, 1099, 1100, 1366, 1920})
      {
        QVERIFY (rows::shown (Choice::Show, w));
        QVERIFY (!rows::shown (Choice::Hide, w));
      }
  }

  void rowsChoiceText ()
  {
    using rows::Choice;
    QCOMPARE (rows::choiceFrom (QString {}), Choice::Automatic);   // chiave assente
    QCOMPARE (rows::choiceFrom (QStringLiteral ("auto")), Choice::Automatic);
    QCOMPARE (rows::choiceFrom (QStringLiteral ("rubbish")), Choice::Automatic);
    QCOMPARE (rows::choiceFrom (QStringLiteral ("show")), Choice::Show);
    QCOMPARE (rows::choiceFrom (QStringLiteral (" HIDE ")), Choice::Hide);
    QCOMPARE (rows::choiceFrom (QStringLiteral ("true")), Choice::Show);     // vecchio valore booleano
    QCOMPARE (rows::choiceFrom (QStringLiteral ("false")), Choice::Hide);
    for (auto c : {Choice::Automatic, Choice::Show, Choice::Hide})
      QCOMPARE (rows::choiceFrom (rows::textOf (c)), c);
  }
};

QTEST_APPLESS_MAIN (TestNbmHeaderFit)
#include "test_nbm_header_fit.moc"
