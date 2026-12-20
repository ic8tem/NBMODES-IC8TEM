// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 524, IC8TEM: «multi answer potrebbe anche non vedersi, metti tickbox e menu per farlo
// sparire e riapparire»): quando si vede la scheda Multi Answer, il riquadro Comandi e la pillola «MA accesa»
// (widgets/NbmMaCardShow.hpp).
#include <QtTest>
#include "widgets/NbmMaCardShow.hpp"

using namespace nbm::macardshow;

class TestNbmMaCardShow : public QObject
{
  Q_OBJECT

private slots:
  // di serie la scheda si vede come prima della voce 524 (chiave dell'.ini con valore vero di serie)
  void default_as_before ()
  {
    QCOMPARE (QString::fromLatin1 (settingsKey ()), QStringLiteral ("NBM/Layout/MaCard"));
    QVERIFY (compactCard (true, false, false, true, true));
    QVERIFY (asideLists (false, false, false, true));
    QVERIFY (narrowLists (false, false, true, true));
    QVERIFY (!badge (true, true, false, false));
  }

  // vista compatta: nascosta sparisce sia a MA spenta sia accesa; fuori da FT8/FT4, con Fox o Pile-up non c'era gia'
  void compact_card ()
  {
    QVERIFY (!compactCard (true, false, false, true, false));
    QVERIFY (!compactCard (false, false, false, true, true));   // senza la colonna G19
    QVERIFY (!compactCard (true, true, false, true, true));     // Fox
    QVERIFY (!compactCard (true, false, true, true, true));     // Pile-up Q65
    QVERIFY (!compactCard (true, false, false, false, true));   // MSK144, WSPR...
  }

  // il riquadro Comandi della compatta: prima spariva sempre con la MA accesa (la scheda prendeva lo spazio); con la
  // scheda nascosta torna, cosi' sotto i comandi non resta un buco
  void compact_commands_fill_the_space ()
  {
    QVERIFY (compactCommands (true, true, false, false, true, false, true));    // MA spenta: come prima
    QVERIFY (!compactCommands (true, true, false, false, true, true, true));    // MA accesa, scheda visibile: come prima
    QVERIFY (compactCommands (true, true, false, false, true, true, false));    // MA accesa, scheda nascosta: torna
    QVERIFY (compactCommands (true, true, false, false, false, true, true));    // fuori da FT8/FT4 la MA non conta
    QVERIFY (!compactCommands (true, false, false, false, true, false, false)); // riquadro non ancora costruito
    QVERIFY (!compactCommands (false, true, false, false, true, false, false)); // non in compatta
    QVERIFY (!compactCommands (true, true, true, false, true, false, false));   // Fox
    QVERIFY (!compactCommands (true, true, false, true, true, false, false));   // Pile-up Q65
  }

  // MSHV e JTDX: la scheda c'e' solo con qualcosa da mostrare; nascosta conta solo la Multi Answer
  void narrow_views ()
  {
    QVERIFY (!narrowLists (false, false, true, false));
    QVERIFY (narrowLists (true, false, false, false));    // coda Fox: non e' la Multi Answer, resta
    QVERIFY (narrowLists (false, true, false, false));    // Pile-up Q65: resta
    QVERIFY (!narrowLists (false, false, false, true));   // niente da mostrare, come prima
  }

  // vista normale: «Code e liste» nascosta anche a MA spenta (c'era solo la spiegazione), ma Fox e Pile-up restano
  void normal_view ()
  {
    QVERIFY (!asideLists (false, false, false, false));
    QVERIFY (asideLists (false, true, false, false));
    QVERIFY (asideLists (false, false, true, false));
    QVERIFY (!asideLists (true, false, false, true));     // WSPR: la colonna e' quella di WSPR
    QVERIFY (!asideLists (true, true, true, true));
  }

  // la casella «Mostra» di «Code e liste» quando la scheda parla della Multi Answer
  void lists_tick ()
  {
    QVERIFY (listsTick (false, false));
    QVERIFY (!listsTick (true, false));
    QVERIFY (!listsTick (false, true));
  }

  // pillola: solo Multi Answer accesa con la scheda nascosta
  void badge_only_when_on_and_hidden ()
  {
    QVERIFY (badge (true, false, false, false));
    QVERIFY (!badge (false, false, false, false));   // MA spenta: niente da segnalare
    QVERIFY (!badge (true, true, false, false));     // scheda visibile: si vede gia'
    QVERIFY (!badge (true, false, true, false));     // Fox
    QVERIFY (!badge (true, false, false, true));     // Pile-up Q65
  }
};

QTEST_GUILESS_MAIN (TestNbmMaCardShow)
#include "test_nbm_ma_card_show.moc"
