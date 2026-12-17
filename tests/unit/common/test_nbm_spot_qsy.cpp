// IC8TEM-Claude (17/12, voce 459, IC8TEM: «Cambia e spegni TX»): doppio clic su uno spot con la TX armata
#include <QtTest/QtTest>

#include "widgets/NbmSpotQsy.hpp"

using nbm::spotqsy::Action;
using nbm::spotqsy::Pending;
using nbm::spotqsy::decide;
using nbm::spotqsy::pendingStep;

class TestNbmSpotQsy : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void decisions ()
  {
    QCOMPARE (decide (false, false, false), Action::Qsy);
    QCOMPARE (decide (true, false, false), Action::QsyTxOff);       // il caso della verifica 451: prima si trasmetteva
    QCOMPARE (decide (true, true, false), Action::AfterTx);          // messaggio in aria: finisce il periodo
    QCOMPARE (decide (false, true, false), Action::AfterTx);         // TX senza Abilita TX (Tx subito)
    QCOMPARE (decide (true, true, true), Action::Refuse);            // Tune
    QCOMPARE (decide (false, false, true), Action::Refuse);
  }

  Q_SLOT void afterTheMessage ()
  {
    QCOMPARE (pendingStep (false, false, true, false), Pending::Wait);    // PTT ancora su
    QCOMPARE (pendingStep (false, false, false, false), Pending::Apply);  // fine periodo
    QCOMPARE (pendingStep (true, false, false, false), Pending::Drop);    // Abilita TX riacceso: ha cambiato idea
    QCOMPARE (pendingStep (false, true, false, false), Pending::Drop);    // Tune acceso
    QCOMPARE (pendingStep (false, false, true, true), Pending::Drop);     // TX che non finisce: si lascia stare
  }
};

QTEST_GUILESS_MAIN (TestNbmSpotQsy)
#include "test_nbm_spot_qsy.moc"
