// IC8TEM-Claude (16/12, voce 410): il blocco di ascolto. La tabella dei modi, lo stato che resta nelle caselle e nelle
// azioni di sempre, il pulsante NB2 unico, il conto di «Altro» e la forma a una o due righe
#include <QActionGroup>
#include <QCheckBox>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QtTest/QtTest>

#include "widgets/NbmBypass.hpp"
#include "widgets/NbmListenBlock.hpp"

using namespace nbm::listen;

class TestNbmListen : public QObject
{
  Q_OBJECT

  static QToolButton * button (Block& b, char const * name)
  {
    return b.findChild<QToolButton *> (QString::fromLatin1 (name));
  }
  static QString state (Block& b, char const * name) {return button (b, name)->property ("nbmState").toString ();}

private slots:
  void table_says_where_each_option_works ()
  {
    QVERIFY (applies (Zap, "MSK144") && !applies (Zap, "FT8") && !applies (Zap, "FSK441"));
    QVERIFY (applies (Agcc, "FT8") && !applies (Agcc, "FT4"));
    QVERIFY (applies (Nb2, "Q65") && !applies (Nb2, "MSK144"));
    QVERIFY (applies (Depth, "MSK144") && !applies (Depth, "FSK441") && !applies (Depth, "JT6M"));
    QVERIFY (applies (Filters, "MSK144") && !applies (Filters, "FSK441") && !applies (Filters, "JT6M"));
    QVERIFY (applies (CqOnly, "JT65") && !applies (CqOnly, "Q65"));
    QVERIFY (applies (Bypass, "JT6M") && applies (WorkedByGroup, "FSK441"));
    QVERIFY (!applies (HideWorked, "ISCAT") && applies (HideWorked, "FT4"));
    QVERIFY (applies (Rc9Jtdx, "FT8") && !applies (Rc9Jtdx, "FT4") && !applies (B8Extra, "MSK144"));
    // voce 646: le righe a priori ci sono anche in Q65 (q1...q5), JT65 e FST4: li' la riga era grigia per sbaglio
    for (auto const& mode : {"FT8", "FT4", "Q65", "JT65", "FST4"}) QVERIFY2 (applies (ApFilter, mode), mode);
    for (auto const& mode : {"MSK144", "FSK441", "JT9", "WSPR"}) QVERIFY2 (!applies (ApFilter, mode), mode);
    QCOMPARE (blockNb2 ("MSK144"), Nb2Pings);
    QCOMPARE (blockNb2 ("FT8"), Nb2);
    // voce 907: «ZAP e NB2 anche in FSK441», spento di serie
    QVERIFY (!cleanFsk441 () && applies (CleanFsk441, "FSK441") && !applies (CleanFsk441, "MSK144"));
    QCOMPARE (blockNb2 ("FSK441"), Nb2);
    cleanFsk441 () = true;
    QVERIFY (applies (Zap, "FSK441") && applies (Nb2Pings, "FSK441") && !applies (Zap, "JT6M"));
    QCOMPARE (blockNb2 ("FSK441"), Nb2Pings);
    cleanFsk441 () = false;
    QVERIFY (!applies (Zap, "FSK441"));
  }

  // voce 460 (verifica 451 R3-9, IC8TEM: «Filtrare davvero»): nella vista SWL la casella e' nascosta ma CQ/73 filtra
  void cq_only_filters_also_in_swl_view ()
  {
    QVERIFY (cqOnlyFilters (true, true, false, "FT8"));        // vista normale, casella visibile
    QVERIFY (!cqOnlyFilters (false, true, false, "FT8"));      // spenta
    QVERIFY (!cqOnlyFilters (true, false, false, "FT8"));      // nascosta dal modo fuori dalla vista SWL: come prima
    QVERIFY (cqOnlyFilters (true, false, true, "FT8"));        // vista SWL: scheda nascosta, filtra lo stesso
    QVERIFY (cqOnlyFilters (true, false, true, "JT65"));
    QVERIFY (!cqOnlyFilters (true, false, true, "Q65"));       // vista SWL ma modo dove non vale
    QVERIFY (!cqOnlyFilters (true, false, true, "MSK144"));
    QVERIFY (!cqOnlyFilters (false, false, true, "FT8"));
  }

  // voce 460 (IC8TEM: «Filtrare davvero»): anche la riga AP confermata e mostrata nella finestra di sinistra passa
  // da «Solo CQ/73» (mainwindow_apfilter.cpp chiamava displayDecodedText col valore di serie false)
  void ap_released_line_follows_cq_only ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow_apfilter.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly | QIODevice::Text));
    QString const src = QString::fromUtf8 (f.readAll ());
    int const start = src.indexOf (QStringLiteral ("void MainWindow::nbmApShowReleased"));
    QVERIFY (start >= 0);
    int const at = src.indexOf (QStringLiteral ("ui->decodedTextBrowser->displayDecodedText"), start);
    QVERIFY (at > start);
    int const end = src.indexOf (';', at);
    QVERIFY (src.mid (at, end - at).contains (QStringLiteral ("nbmCqOnlyFilters ()")));
  }

  // voce 561: la regola di CQ/73 e' una sola, per Attivita' di banda e (se scelto) per Frequenza RX
  void cq_only_keeps_cq_and_73 ()
  {
    auto const kept = [] (QString const& msg, bool highlight73) {
        QStringList words = msg.split (' ');
        words.prepend (msg);   // DecodedText::messageWords: prima il messaggio intero, poi le parole
        return keptByCqOnly ("180100 -10  0.3 1549 ~  " + msg, words, highlight73);
      };
    QVERIFY (kept ("CQ PA0TST JO21", false));
    QVERIFY (kept ("CQ DX PA0TST JO21", false));
    QVERIFY (kept ("CQDX PA0TST JO21", false));
    QVERIFY (kept ("QRZ PA0TST", false));
    QVERIFY (!kept ("IU1TST PA0TST JO21", true));
    QVERIFY (!kept ("IU1TST PA0TST R-10", true));
    QVERIFY (kept ("IU1TST PA0TST 73", true) && kept ("IU1TST PA0TST RR73", true));
    QVERIFY (!kept ("IU1TST PA0TST 73", false) && !kept ("IU1TST PA0TST RR73", false));
    QVERIFY (!kept ("IU1TST PA0TST RRR", true));
    QVERIFY (!kept ("IU1TST PA73TST JO21", true));   // il 73 dentro un nominativo non conta
  }

  void buttons_drive_the_existing_holders ()
  {
    Hub hub;
    QCheckBox nb, filters;
    QAction pings {nullptr}, zap {nullptr}, agcc {nullptr};
    for (auto * a : {&pings, &zap, &agcc}) a->setCheckable (true);
    hub.bind (Nb2, &nb, false);
    hub.bind (Nb2Pings, &pings, false);
    hub.bind (Zap, &zap, false);
    hub.bind (Agcc, &agcc, false);
    hub.bind (Filters, &filters, false);
    hub.setMode ("FT8");
    Block block {&hub, {}, true};
    int triggered = 0;
    connect (&agcc, &QAction::triggered, [&triggered] {++triggered;});   // come le azioni di WSJT-X

    button (block, "nbmListenNb2")->click ();
    QVERIFY (nb.isChecked () && !pings.isChecked ());
    QCOMPARE (state (block, "nbmListenNb2"), QString {"on"});
    button (block, "nbmListenAgcc")->click ();
    QCOMPARE (triggered, 1);
    QVERIFY (agcc.isChecked ());

    // in MSK144 lo stesso pulsante comanda l'altro NB2; il primo resta com'era
    hub.setMode ("MSK144");
    QCOMPARE (state (block, "nbmListenNb2"), QString {"off"});
    button (block, "nbmListenNb2")->click ();
    QVERIFY (pings.isChecked () && nb.isChecked ());
    // acceso ma senza effetto: grigio con la spunta, e il fumetto lo dice
    QCOMPARE (state (block, "nbmListenAgcc"), QString {"greyon"});
    QVERIFY (button (block, "nbmListenAgcc")->text ().startsWith (QChar (0x2713)));
    QVERIFY (button (block, "nbmListenAgcc")->toolTip ().contains ("MSK144"));
    // grigio ma cliccabile
    QCOMPARE (state (block, "nbmListenZap"), QString {"off"});
    hub.setMode ("FT8");
    QCOMPARE (state (block, "nbmListenZap"), QString {"grey"});
    button (block, "nbmListenZap")->click ();
    QVERIFY (zap.isChecked ());

    // cambiando il valore da un'altra parte (menu) il pulsante segue
    filters.setChecked (true);
    QCOMPARE (state (block, "nbmListenFilters"), QString {"on"});
    QVERIFY (button (block, "nbmListenFilters")->isChecked ());
  }

  void bypass_and_filters_stay_exclusive ()
  {
    Hub hub;
    QCheckBox bypass, filters, cq;
    nbm::bypass::exclusive (&bypass, {&filters, &cq});
    hub.bind (Bypass, &bypass, false);
    hub.bind (Filters, &filters, false);
    hub.bind (CqOnly, &cq, false);
    hub.setMode ("FT8");
    Block block {&hub, {}, true};
    button (block, "nbmListenFilters")->click ();
    button (block, "nbmListenBypass")->click ();
    QVERIFY (bypass.isChecked () && !filters.isChecked ());
    QVERIFY (!button (block, "nbmListenFilters")->isChecked ());
    button (block, "nbmListenCq")->click ();
    QVERIFY (cq.isChecked () && !bypass.isChecked ());
    QVERIFY (!button (block, "nbmListenBypass")->isChecked ());
  }

  // prima la casella era nascosta: accenderla li' spegnerebbe Bypass o toglierebbe «Sh»
  void cq_and_swl_only_switch_off_outside_their_mode ()
  {
    Hub hub;
    QCheckBox bypass, cq, swl;
    nbm::bypass::exclusive (&bypass, {&cq});
    hub.bind (Bypass, &bypass, false);
    hub.bind (CqOnly, &cq, false);
    hub.bind (Swl, &swl, false);
    hub.setMode ("MSK144");
    Block block {&hub, {}, true};
    bypass.setChecked (true);
    button (block, "nbmListenCq")->click ();
    QVERIFY (!cq.isChecked () && bypass.isChecked ());
    QVERIFY (!button (block, "nbmListenCq")->isChecked ());
    hub.setMode ("JT65");
    hub.set (Swl, true);
    QVERIFY (!swl.isChecked ());
    swl.setChecked (true);
    hub.set (Swl, false);   // spegnere si puo' sempre
    QVERIFY (!swl.isChecked ());
  }

  void depth_uses_the_menu_actions ()
  {
    Hub hub;
    QActionGroup group {nullptr};
    QList<QAction *> depth;
    for (auto const * n : {"Fast", "Normal", "Deep"})
      {
        auto * a = new QAction {QString {n}, &group};
        a->setCheckable (true);
        depth << a;
      }
    depth[2]->setChecked (true);
    hub.setMode ("FT8");
    Block block {&hub, depth, false};
    QVERIFY (button (block, "nbmListenDepth")->text ().startsWith ("Deep "));
    depth[0]->trigger ();
    QVERIFY (button (block, "nbmListenDepth")->text ().startsWith ("Fast "));
    hub.setMode ("FSK441");
    QCOMPARE (state (block, "nbmListenDepth"), QString {"grey"});
  }

  void more_counts_only_what_the_block_does_not_show ()
  {
    Hub hub;
    QCheckBox lotw, filters, late;
    late.setChecked (true);
    bool drift = false;
    hub.bind (LotwOnly, &lotw, false);
    hub.bind (LatePhase, &late, true);
    hub.bind (Filters, &filters, false);
    hub.bindChoice (DriftMax, [&drift] {return drift;});
    QCOMPARE (hub.othersChanged (), 0);
    filters.setChecked (true);   // e' nel blocco: non conta
    QCOMPARE (hub.othersChanged (), 0);
    lotw.setChecked (true);
    late.setChecked (false);
    drift = true;
    QCOMPARE (hub.othersChanged (), 3);
    Block block {&hub, {}, true};
    QCOMPARE (button (block, "nbmListenMore")->text (), QString {"More (3)"});
  }

  void one_row_when_wide_two_when_narrow ()
  {
    Hub hub;
    QWidget window;   // come nel programma, il blocco sta dentro un'altra finestra
    window.resize (1600, 200);
    Block block {&hub, {}, true, &window};
    QVERIFY (block.twoRows ());   // parte stretto: non allarga la colonna che lo ospita
    block.resize (1500, 60);
    window.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&window));
    QTRY_VERIFY (!block.twoRows ());
    int const two = block.minimumSizeHint ().width ();
    QVERIFY (two < block.sizeHint ().width ());
    block.resize (two, 80);
    QTRY_VERIFY (block.twoRows ());
    for (auto * b : block.findChildren<QToolButton *> ())
      QVERIFY (b->geometry ().right () < block.width ());
  }

  // IC8TEM-Claude (23/12, voce 567): a 1024x768 nella vista normale «AP» portava il blocco su due righe e toglieva due righe a
  // Frequenza RX. Prima delle due righe si stringono i margini; la forma dipende solo dalla larghezza, non da quella di prima
  void one_row_with_tight_margins_before_two ()
  {
    Hub hub;
    QWidget window;
    window.resize (1600, 200);
    Block block {&hub, {}, true, &window};
    window.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&window));
    auto const buttons = block.findChildren<QToolButton *> ();
    QCOMPARE (buttons.size (), 9);
    auto tight = [&] {return buttons.first ()->property ("nbmTight").toBool ();};
    QHash<int, int> seen;
    int narrow = 0, height = 0;
    auto sweep = [&] (int width) {
        block.resize (width, 60);
        block.sync ();
        int const now = (block.twoRows () ? 2 : 0) + (tight () ? 1 : 0);
        if (seen.contains (width)) return seen[width] == now;
        seen[width] = now;
        if (now == 0) height = block.sizeHint ().height ();
        if (now == 1) ++narrow;
        bool good = now != 1 || block.sizeHint ().height () == height;   // stretta, ma alta come una riga
        for (auto * b : buttons)
          if (b->isVisibleTo (&block)) good = good && b->geometry ().right () < width && b->width () >= b->sizeHint ().width ();
        return good;
      };
    int const from = block.captionedWidth () * 3, to = block.minimumSizeHint ().width ();
    for (int w = from; w >= to; --w) QVERIFY2 (sweep (w), qPrintable (QString::number (w)));
    for (int w = to; w <= from; ++w) QVERIFY2 (sweep (w), qPrintable (QString::number (w)));
    QCOMPARE (narrow, 9 * 6);   // 3 px per lato e per pulsante
  }

  // IC8TEM-Claude (19/12, voce 536, IK0NHT: «le opzioni di ascolto si possono anche allungare verso il basso»): nella colonna Stato
  // il blocco va a capo e cresce in altezza invece di chiedere larghezza; i pulsanti restano interi
  void wraps_down_instead_of_asking_width ()
  {
    Hub hub;
    QWidget window;
    window.resize (1000, 400);
    Block block {&hub, {}, true, &window};
    QVERIFY (!block.hasHeightForWidth ());   // di serie come prima (MSHV, JTDX, compatta)
    int const two = block.minimumSizeHint ().width ();
    block.setWrap (true);
    QVERIFY (block.hasHeightForWidth ());
    QCOMPARE (block.unwrappedWidth (), two);
    int const least = block.minimumSizeHint ().width ();
    QVERIFY (least < two);   // il minimo non e' piu' quello delle due righe
    QVERIFY (block.heightForWidth (least) > block.heightForWidth (two));
    QCOMPARE (block.heightForWidth (two), block.heightForWidth (two + 1));
    window.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&window));
    auto inside = [&block] {
        for (auto * b : block.findChildren<QToolButton *> ())
          if (b->isVisibleTo (&block) && (b->geometry ().right () >= block.width () || b->width () < b->sizeHint ().width ()))
            return false;
        return true;
      };
    block.resize (two, block.heightForWidth (two));
    QTRY_VERIFY (block.twoRows ());
    QVERIFY (inside ());
    block.resize (two - 1, block.heightForWidth (two - 1));
    QTRY_VERIFY (block.lines () > 2);
    QVERIFY (inside ());
    block.resize (least, block.heightForWidth (least));
    QTRY_COMPARE (block.lines (), 11);   // un pulsante per riga, con le scritte sopra (voce 567: nove pulsanti)
    QVERIFY (inside ());
    // a capo e di nuovo largo: torna su due righe
    block.resize (two, block.heightForWidth (two));
    QTRY_VERIFY (block.twoRows ());
  }

  // IC8TEM-Claude (22/12, voce 562): riquadro Comandi della vista 1024 al 125%: due righe senza le scritte prima di andare a
  // capo, e poi di nuovo com'era
  void tight_drops_captions_before_wrapping ()
  {
    Hub hub;
    QWidget window;
    window.resize (1000, 400);
    Block block {&hub, {}, true, &window};
    int const two = block.captionedWidth (), least = block.minimumSizeHint ().width ();
    QVERIFY (least < two);   // voce 567: senza le scritte prima di chiedere larghezza
    window.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&window));
    block.setTight (true);
    int const bare = block.unwrappedWidth ();
    QVERIFY (bare < two);
    QCOMPARE (block.captionedWidth (), two);   // chi decide se stringere vede sempre la stessa misura
    QVERIFY (block.minimumSizeHint ().width () <= bare);
    block.resize (bare, block.heightForWidth (bare));
    QTRY_VERIFY (block.twoRows ());
    for (auto * l : block.findChildren<QLabel *> ())
      QVERIFY (!l->isVisibleTo (&block));
    for (auto * b : block.findChildren<QToolButton *> ())
      if (b->isVisibleTo (&block))
        QVERIFY (b->geometry ().right () < block.width () && b->width () >= b->sizeHint ().width ());
    block.setTight (false);
    QCOMPARE (block.minimumSizeHint ().width (), least);
    QVERIFY (!block.hasHeightForWidth ());
    block.resize (two, 80);
    QTRY_VERIFY (block.twoRows ());
    for (auto * l : block.findChildren<QLabel *> ())
      QVERIFY (l->isVisibleTo (&block));
  }

  // IC8TEM-Claude (22/12, voce 567, IK0NHT: «attivare e disattivare la priori con un click»)
  void ap_says_what_the_decoder_does ()
  {
    auto const none = ApSpecial::None, fox = ApSpecial::Fox, hound = ApSpecial::Hound;
    QVERIFY (apUse ("FT8", none, true, false, true, false) == ApUse::Switch);
    QVERIFY (apUse ("FT8", hound, false, false, false, false) == ApUse::AlwaysOn);   // ft8b.f90: Hounds always use AP
    QVERIFY (apUse ("FT8", fox, false, false, true, false) == ApUse::AlwaysOn);
    QVERIFY (apUse ("FT8", fox, false, false, false, false) == ApUse::Off);          // decoder standard: ncontest 6 no
    QVERIFY (apUse ("FT4", none, false, false, true, false) == ApUse::AlwaysOn);
    QVERIFY (apUse ("FT4", none, false, false, true, true) == ApUse::Off);           // Veloce
    QVERIFY (apUse ("JT65", none, false, true, true, false) == ApUse::Switch);
    QVERIFY (apUse ("JT65", none, false, false, true, false) == ApUse::Off);
    QVERIFY (apUse ("Q65", none, false, false, true, false) == ApUse::NoSwitch);
    for (auto const * mode : {"FT8", "FT4", "JT65", "Q65"})
      for (auto const use : {ApUse::Switch, ApUse::AlwaysOn, ApUse::Off, ApUse::NoSwitch})
        QCOMPARE (whyAp (use, mode).isEmpty (), use == ApUse::Switch);
  }

  void ap_button_drives_the_action_of_the_mode ()
  {
    Hub hub;
    QAction ft8 {nullptr}, jt65 {nullptr};
    for (auto * a : {&ft8, &jt65}) a->setCheckable (true);
    ft8.setChecked (true);
    auto use = ApUse::Switch;
    hub.bind (ApFt8, &ft8, true);
    hub.bind (ApJt65, &jt65, false);
    hub.bindAp ([&use] {return use;});
    hub.setMode ("FT8");
    Block block {&hub, {}, true};
    QCOMPARE (state (block, "nbmListenAp"), QString {"on"});
    button (block, "nbmListenAp")->click ();
    QVERIFY (!ft8.isChecked () && !jt65.isChecked ());
    QCOMPARE (state (block, "nbmListenAp"), QString {"off"});
    ft8.setChecked (true);   // dal menu: il pulsante segue
    QCOMPARE (state (block, "nbmListenAp"), QString {"on"});
    hub.setMode ("JT65");
    QCOMPARE (state (block, "nbmListenAp"), QString {"off"});
    button (block, "nbmListenAp")->click ();
    QVERIFY (jt65.isChecked () && ft8.isChecked ());
    // acceso senza interruttore: grigio con la spunta, e il clic non cambia l'impostazione salvata
    ft8.setChecked (false);
    use = ApUse::AlwaysOn;
    hub.setMode ("FT4");
    QCOMPARE (state (block, "nbmListenAp"), QString {"greyon"});
    QVERIFY (button (block, "nbmListenAp")->toolTip ().contains ("FT4"));
    button (block, "nbmListenAp")->click ();
    QVERIFY (!ft8.isChecked () && button (block, "nbmListenAp")->isChecked ());
    use = ApUse::NoSwitch;
    hub.setMode ("Q65");
    QCOMPARE (state (block, "nbmListenAp"), QString {"grey"});
    button (block, "nbmListenAp")->click ();
    QVERIFY (!ft8.isChecked () && jt65.isChecked () && !button (block, "nbmListenAp")->isChecked ());
    QCOMPARE (hub.othersChanged (), 0);   // sta nel blocco: non conta in «Altro (n)»
    // la riga di «Altro…» e' lo stesso comando
    use = ApUse::Switch;
    hub.setMode ("FT8");
    Panel panel {&hub, {{Group::Decoding, ApDecode, "Enable AP", "FT8, JT65", "", true}}, {}};
    auto * row = panel.findChild<QCheckBox *> (QStringLiteral ("nbmListenRow%1").arg (int (ApDecode)));
    row->click ();
    QVERIFY (row->isChecked () && ft8.isChecked ());
    QCOMPARE (state (block, "nbmListenAp"), QString {"on"});
  }

  void ap_right_click_asks_for_its_menu ()
  {
    Hub hub;
    Block block {&hub, {}, true};
    QSignalSpy ap {&block, &Block::apMenuRequested}, filters {&block, &Block::filtersMenuRequested};
    Q_EMIT button (block, "nbmListenAp")->customContextMenuRequested (QPoint {1, 1});
    QCOMPARE (ap.count (), 1);
    QCOMPARE (filters.count (), 0);
  }

  void panel_shows_and_sets_the_same_state ()
  {
    Hub hub;
    QCheckBox lotw, zapBox;
    hub.bind (LotwOnly, &lotw, false);
    hub.bind (Zap, &zapBox, false);
    hub.setMode ("FT8");
    Panel panel {&hub, {{Group::Rows, LotwOnly, "LoTW", "", "", true}, {Group::Cleaning, Zap, "ZAP", "MSK144", "", true}},
                 {new QPushButton {"Filters window"}}};
    panel.show ();
    auto * row = panel.findChild<QCheckBox *> (QStringLiteral ("nbmListenRow%1").arg (int (LotwOnly)));
    QVERIFY (row);
    row->click ();
    QVERIFY (lotw.isChecked ());
    lotw.setChecked (false);
    QVERIFY (!row->isChecked ());
    auto * zap = panel.findChild<QCheckBox *> (QStringLiteral ("nbmListenRow%1").arg (int (Zap)));
    QVERIFY (zap->toolTip ().contains ("FT8") && zap->isEnabled ());
  }

  // voce 819: tre colonne se ci stanno, se no due e il pannello e' piu' stretto; le righe restano le stesse
  void panel_folds_when_the_screen_is_narrow ()
  {
    Hub hub;
    QCheckBox a, b, c;
    hub.bind (ApDecode, &a, false);
    hub.bind (Zap, &b, false);
    hub.bind (LotwOnly, &c, false);
    hub.setMode ("FT8");
    QString const text {QStringLiteral ("Una riga abbastanza lunga per tre colonne")};
    Panel panel {&hub, {{Group::Decoding, ApDecode, text, "", "", true}, {Group::Cleaning, Zap, text, "MSK144", "", true},
                        {Group::Rows, LotwOnly, text, "", "", true}}, {new QPushButton {"Filters window"}}};
    QCOMPARE (panel.columns (), 3);
    int const wide = panel.sizeHint ().width ();
    panel.fitTo (wide - 1);
    QCOMPARE (panel.columns (), 2);
    QVERIFY (panel.sizeHint ().width () < wide * 4 / 5);
    QCOMPARE (panel.findChildren<QCheckBox *> ().size (), 3);
    panel.fitTo (wide);
    QCOMPARE (panel.columns (), 3);
    QCOMPARE (panel.sizeHint ().width (), wide);
  }

  // voce 646: dai 50 MHz in su «Trattieni le AP deboli» di serie non fa niente anche in FT8: la riga e' grigia e dice perche'
  void a_row_can_be_grey_for_another_reason ()
  {
    Hub hub;
    QCheckBox ap;
    hub.bind (ApFilter, &ap, true);
    bool vhf = false;
    hub.bindReason (ApFilter, [&vhf] {return vhf ? QStringLiteral ("dai 50 MHz") : QString {};});
    hub.setMode ("FT8");
    Panel panel {&hub, {{Group::Decoding, ApFilter, "AP", "", "aiuto", true}}, {}};
    panel.show ();
    auto * row = panel.findChild<QCheckBox *> (QStringLiteral ("nbmListenRow%1").arg (int (ApFilter)));
    QVERIFY (row);
    QCOMPARE (row->toolTip (), QString {"aiuto"});
    QVERIFY (row->styleSheet ().isEmpty ());
    vhf = true;
    hub.refresh ();
    QCOMPARE (row->toolTip (), QString {"dai 50 MHz\n\naiuto"});
    QVERIFY (!row->styleSheet ().isEmpty () && row->isEnabled ());
    vhf = false;
    hub.refresh ();
    QVERIFY (row->styleSheet ().isEmpty ());
    hub.setMode ("MSK144");                                    // il modo vince: dice dove vale
    QVERIFY (row->toolTip ().contains ("Q65"));

    // la soglia e' la stessa della finestra Benchmark: prima qui andava da -24 a 0
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow_nbmlisten.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    QVERIFY (f.readAll ().contains ("spin->setRange (nbm::kApHoldMinDb, nbm::kApHoldMaxDb);"));
  }
};

QTEST_MAIN (TestNbmListen)

#include "test_nbm_listen.moc"
