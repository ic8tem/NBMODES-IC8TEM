// IC8TEM-Claude (10/12, voce 190 = proposta Q7 di studi/PROPOSTE-Q65.md): Q65 in EME, chiusura RRR e «Tx fino al 73».
// Guida W7GJ per le DXpedition EME in Q65-60A, p.2: RRR e mai RR73; l'RRR si ripete finche' arriva il 73.
#include <QtTest>
#include "widgets/NbmQ65Eme.hpp"

class TestNbmQ65Eme : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void active_only_in_q65_with_eme_delay ()
  {
    using nbm::q65eme::active;
    QVERIFY (active ("Q65", true, true));
    QVERIFY (!active ("Q65", true, false));     // Q65 terrestre (ionoscatter, tropo, aircraft): nulla cambia
    QVERIFY (!active ("Q65", false, true));     // senza funzioni VHF la casella EME non si vede
    QVERIFY (!active ("JT65", true, true));     // JT65 ha i suoi messaggi brevi: non si tocca
    QVERIFY (!active ("FT8", true, true));
    QVERIFY (!active ("MSK144", true, true));
  }

  void eme_always_rrr ()
  {
    using nbm::q65eme::sendRr73;
    QVERIFY (!sendRr73 (true, true));           // RR73 scelto (o partner voce 81): in EME resta RRR
    QVERIFY (!sendRr73 (true, false));
    QVERIFY (sendRr73 (false, true));           // fuori dall'EME la scelta dell'operatore vale come prima
    QVERIFY (!sendRr73 (false, false));
  }

  void eme_always_repeats ()
  {
    using nbm::q65eme::repeatTx;
    QVERIFY (repeatTx (true, false));           // «Tx fino al 73» spento: in EME si ripete lo stesso
    QVERIFY (repeatTx (true, true));
    QVERIFY (repeatTx (false, true));
    QVERIFY (!repeatTx (false, false));         // fuori dall'EME niente cambia
  }

  void disable_on_73_wins_over_eme ()
  {
    using nbm::q65eme::repeatAfter73;
    QVERIFY (!repeatAfter73 (true, false, true));   // EME, operatore: Tx spenta dopo il 73 -> un solo 73
    QVERIFY (repeatAfter73 (true, false, false));
    QVERIFY (repeatAfter73 (true, true, true));     // «Tx fino al 73» scelto dall'operatore: come prima
    QVERIFY (repeatAfter73 (false, true, true));
    QVERIFY (!repeatAfter73 (false, false, false));
  }

  void tx4_double_click_toggles_saved_choice ()
  {
    using nbm::q65eme::rr73Toggled;
    QVERIFY (rr73Toggled (true, false, false));     // EME: RR73 salvato spento -> acceso
    QVERIFY (!rr73Toggled (true, true, false));     // EME: secondo doppio clic -> di nuovo spento
    QVERIFY (rr73Toggled (false, false, false));    // fuori dall'EME come prima
    QVERIFY (!rr73Toggled (false, true, true));
  }
};

QTEST_GUILESS_MAIN (TestNbmQ65Eme)
#include "test_nbm_q65_eme.moc"
