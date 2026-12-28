// IC8TEM-Claude (16/12, voce 402): una sola scelta Fox/Hound per menu, pulsante in alto, pulsante H e Impostazioni
// (widgets/NbmDxped.hpp): che cosa corrisponde alle Impostazioni, quando si avvisa o si rifiuta, una sola voce segnata.

#include <QtTest>
#include <QHBoxLayout>
#include <QMenu>
#include <QProgressBar>
#include <QPushButton>
#include <QToolButton>

#include "widgets/NbmDxped.hpp"

using namespace nbm::dxped;

class TestNbmDxped : public QObject
{
  Q_OBJECT

  static QList<int> checked (QMenu const& menu)
  {
    QList<int> out;
    for (auto * a : menu.actions ())
      if (a->property ("nbmDxped").isValid () && a->isChecked ()) out << a->property ("nbmDxped").toInt ();
    return out;
  }

private Q_SLOTS:
  // voce 460 (verifica 451 R3-2, IC8TEM: «Sì, spegni il Fox»): fuori dall'FT8 si spengono tutti e quattro
  void offOutsideFt8AllFour ()
  {
    for (auto c : {Choice::Hound, Choice::SuperHound, Choice::Fox, Choice::SuperFox})
      {
        QVERIFY (offOutsideFt8 (c, "FT4"));
        QVERIFY (offOutsideFt8 (c, "MSK144"));
        QVERIFY (offOutsideFt8 (c, "Q65"));
        QVERIFY (!offOutsideFt8 (c, "FT8"));
      }
    QVERIFY (!offOutsideFt8 (Choice::Off, "FT4"));
  }

  void choiceFollowsSettings ()
  {
    QVERIFY (choiceOf (false, false, false) == Choice::Off);
    QVERIFY (choiceOf (false, false, true) == Choice::Off);   // casella SuperFox accesa di serie, ma niente Fox/Hound
    QVERIFY (choiceOf (false, true, false) == Choice::Hound);
    QVERIFY (choiceOf (false, true, true) == Choice::SuperHound);
    QVERIFY (choiceOf (true, false, false) == Choice::Fox);
    QVERIFY (choiceOf (true, false, true) == Choice::SuperFox);
    QCOMPARE (name (Choice::SuperHound), QStringLiteral ("SuperHound"));
    QVERIFY (name (Choice::Off).isEmpty ());
  }

  void sameChoiceDoesNothing ()
  {
    Situation s;
    s.current = s.wanted = Choice::Hound;
    QVERIFY (plan (s).nothing);
    s.ft8 = false;                       // Hound scelto ma si e' in un altro modo: si torna in FT8
    QVERIFY (!plan (s).nothing);
    s.current = s.wanted = Choice::Off;
    QVERIFY (plan (s).nothing);
    s.otherActivity = true;              // «Spento (FT8 normale)» con un contest acceso lo spegne
    QVERIFY (!plan (s).nothing);
  }

  void neverWhileTransmitting ()
  {
    Situation s;
    s.wanted = Choice::Fox;
    s.onAir = true;
    s.qsoRunning = true;
    auto const p = plan (s);
    QVERIFY (p.refused);
    QVERIFY (!p.ask ());
  }

  void warnings ()
  {
    Situation s;
    s.wanted = Choice::Hound;
    QVERIFY (!plan (s).ask ());
    s.qsoRunning = true;
    QVERIFY (plan (s).askQso);
    s.qsoRunning = false;
    s.wanted = Choice::Fox;
    QVERIFY (plan (s).askFox && !plan (s).askSuperFox);
    s.wanted = Choice::SuperFox;
    QVERIFY (plan (s).askSuperFox && !plan (s).askFox);
    s.current = Choice::Fox;             // da Fox a SuperFox: si avvisa di nuovo
    QVERIFY (plan (s).askSuperFox);
    s.current = Choice::SuperFox;        // da SuperFox a Fox no
    s.wanted = Choice::Fox;
    QVERIFY (!plan (s).ask ());
  }

  void onlyOneCheckedAndRefusalRestores ()
  {
    QMenu menu;
    Choice state {Choice::Off};
    bool accept {true};
    auto refresh = [&] {setMenuChoice (&menu, state, false);};
    fillMenu (&menu, QStringLiteral ("Spento"), [&] (Choice c) {if (accept) state = c;}, refresh);
    refresh ();
    QCOMPARE (menu.actions ().size (), 5);
    QCOMPARE (checked (menu), QList<int> {0});
    for (auto * a : menu.actions ())
      {
        a->trigger ();
        QCOMPARE (checked (menu), QList<int> {static_cast<int> (state)});
        QCOMPARE (static_cast<int> (state), a->property ("nbmDxped").toInt ());
      }
    accept = false;                      // cambio rifiutato o annullato: la spunta resta su quello che e' acceso
    menu.actions ().at (1)->trigger ();
    QCOMPARE (checked (menu), QList<int> {static_cast<int> (Choice::SuperFox)});
    menu.actions ().at (4)->trigger ();  // clic sulla voce gia' segnata: non si toglie la spunta
    QCOMPARE (checked (menu), QList<int> {static_cast<int> (Choice::SuperFox)});
    setMenuChoice (&menu, Choice::Off, true);   // contest acceso: nessuna delle cinque
    QVERIFY (checked (menu).isEmpty ());
  }

  void buttonsSayWhatIsOn ()
  {
    QToolButton header;
    QToolButton bar;
    header.show ();   // il pulsante in alto resta sempre com'e': la riga delle viste compatte invece si nasconde
    setButtonChoice (&header, Choice::Off, false);
    setButtonChoice (&bar, Choice::Off, true);
    QCOMPARE (header.text (), QStringLiteral ("Fox/Hound"));
    QVERIFY (!header.isHidden ());
    QVERIFY (bar.isHidden ());
    QVERIFY (header.styleSheet ().isEmpty ());
    setButtonChoice (&header, Choice::SuperHound, false);
    setButtonChoice (&bar, Choice::SuperHound, true);
    QCOMPARE (header.text (), QStringLiteral ("SuperHound"));
    QCOMPARE (bar.text (), QStringLiteral ("SuperHound"));
    QVERIFY (!bar.isHidden ());
    QVERIFY (!header.styleSheet ().isEmpty ());
    setButtonChoice (&bar, Choice::Off, true);
    QVERIFY (bar.isHidden ());
  }

  // IC8TEM-Claude (28/12, voce 801, IU1TKT): H e SH sempre in vista; un clic accende, un altro spegne
  void pairAsksAndTellsTheTruth ()
  {
    Choice state {Choice::Off};
    bool accept {true};
    int right {0};
    QList<Choice> asked;
    Pair pair {nullptr, [&] (Choice c) {asked << c; if (accept) state = c;}, [&] {++right;}};
    auto refresh = [&] {pair.setState (state, true, true);};
    refresh ();
    QCOMPARE (pair.hound ()->text (), QStringLiteral ("H"));
    QCOMPARE (pair.superHound ()->text (), QStringLiteral ("SH"));
    QCOMPARE (pair.hound ()->accessibleName (), QStringLiteral ("Hound"));
    QCOMPARE (pair.superHound ()->accessibleName (), QStringLiteral ("SuperHound"));
    auto is = [&] (bool h, bool sh) {return pair.hound ()->isChecked () == h && pair.superHound ()->isChecked () == sh;};
    QVERIFY (is (false, false));
    auto const idle = pair.hound ()->styleSheet ();
    pair.hound ()->click (); refresh ();
    QVERIFY (state == Choice::Hound && is (true, false));
    QVERIFY (pair.hound ()->styleSheet () != idle && pair.superHound ()->styleSheet () == idle);
    pair.superHound ()->click (); refresh ();        // da Hound a SuperHound senza passare da spento
    QVERIFY (state == Choice::SuperHound && is (false, true));
    pair.superHound ()->click (); refresh ();
    QVERIFY (state == Choice::Off && is (false, false));
    accept = false;                                  // rifiutato (TX in corso): il pulsante non resta girato
    pair.hound ()->click ();
    QVERIFY (is (false, false));
    QCOMPARE (asked.size (), 4);
    for (auto c : {Choice::Fox, Choice::SuperFox})   // col Fox nessuno dei due e' acceso
      {
        pair.setState (c, true, true);
        QVERIFY (is (false, false));
      }
    pair.setState (Choice::Hound, false, true);      // TX: grigi, ma si vede che cosa e' acceso
    QVERIFY (is (true, false) && !pair.hound ()->isEnabled () && !pair.superHound ()->isEnabled ());
    pair.hound ()->click ();
    QCOMPARE (asked.size (), 4);
    auto const red = pair.hound ()->styleSheet ();
    pair.setState (Choice::Hound, true, false);      // colori dei pulsanti spenti: acceso si distingue lo stesso
    QVERIFY (pair.hound ()->styleSheet () != idle && pair.hound ()->styleSheet () != red);
    Q_EMIT pair.hound ()->customContextMenuRequested ({});
    QCOMPARE (right, 1);
  }

  // in coda alla barra dei secondi: la riga non si alza e non si allarga, cede la barra
  void pairFitsInTheSecondsRow ()
  {
    for (int h : {16, 20})
      {
        QWidget row;
        auto * l = new QHBoxLayout {&row};
        l->setContentsMargins (0, 0, 0, 0);
        l->setSpacing (4);
        auto * bar = new QProgressBar {&row};
        bar->setMinimumHeight (16);
        bar->setMaximumHeight (h);
        auto * pair = new Pair {&row, [] (Choice) {}, [] {}};
        l->addWidget (bar, 1);
        l->addStretch (0);
        l->addWidget (pair);
        QVERIFY (row.sizeHint ().height () <= h);
        row.resize (400, row.sizeHint ().height ());
        row.show ();
        QCoreApplication::processEvents ();
        for (auto * b : {pair->hound (), pair->superHound ()})
          {
            QVERIFY (b->width () >= b->fontMetrics ().horizontalAdvance (b->text ()) + 4);
            QVERIFY (row.rect ().contains (QRect {b->mapTo (&row, QPoint {}), b->size ()}));
            QVERIFY (b->height () >= 16);
          }
        QVERIFY (bar->width () + pair->width () >= 390);   // la barra prende il resto
        int const w = pair->width ();
        pair->setState (Choice::SuperHound, true, true);
        QCOMPARE (pair->sizeHint ().width (), w);          // acceso o spento la larghezza non cambia
        pair->setState (Choice::SuperHound, true, false);
        QCOMPARE (pair->sizeHint ().width (), w);
        bar->hide ();                                      // barra dei menu nascosta: solo H e SH, a destra
        QCoreApplication::processEvents ();
        QCOMPARE (pair->geometry ().right (), row.rect ().right ());
      }
  }

  // barra blu stretta: il pulsante Fox/Hound corto lascia a H e SH il posto che occupava intero
  void shortHeaderButton ()
  {
    QToolButton b;
    setHeaderChoice (&b, Choice::SuperHound, false);
    QCOMPARE (b.text (), QStringLiteral ("SuperHound"));
    int const full = headerWidth (&b, false), small = headerWidth (&b, true);
    Pair pair {nullptr, [] (Choice) {}, [] {}};
    qInfo () << "intero" << full << "corto" << small << "H e SH" << pair.sizeHint ().width ();
    QVERIFY (small + pair.sizeHint ().width () + 8 <= full);
    setHeaderChoice (&b, Choice::SuperHound, true);     // Hound e SuperHound li dicono i due pulsanti accanto
    QCOMPARE (b.text (), QStringLiteral ("Fox"));
    QCOMPARE (b.minimumWidth (), small);
    auto const idle = b.styleSheet ();
    setHeaderChoice (&b, Choice::SuperFox, true);
    QCOMPARE (b.text (), QStringLiteral ("SFox"));
    QVERIFY (b.styleSheet () != idle);
    setHeaderChoice (&b, Choice::Off, false);
    QCOMPARE (b.text (), QStringLiteral ("Fox/Hound"));
    QCOMPARE (b.minimumWidth (), full);
    QVERIFY (b.maximumWidth () > 10000 && b.styleSheet ().isEmpty ());
  }
};

QTEST_MAIN (TestNbmDxped);

#include "test_nbm_dxped.moc"
