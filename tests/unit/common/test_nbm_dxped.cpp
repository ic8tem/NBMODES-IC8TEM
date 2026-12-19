// IC8TEM-Claude (16/12, voce 402): una sola scelta Fox/Hound per menu, pulsante in alto, pulsante H e Impostazioni
// (widgets/NbmDxped.hpp): che cosa corrisponde alle Impostazioni, quando si avvisa o si rifiuta, una sola voce segnata.

#include <QtTest>
#include <QMenu>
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
};

QTEST_MAIN (TestNbmDxped);

#include "test_nbm_dxped.moc"
