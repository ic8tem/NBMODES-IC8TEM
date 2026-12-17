// IC8TEM-Claude (17/12, voce 473): MSK144, il ping si decodifica una volta sola (nbm::pingonce::choose)
#include <QtTest>
#include "widgets/NbmPingOnce.hpp"

using namespace nbm::pingonce;

class TestNbmPingOnce : public QObject
{
  Q_OBJECT

private slots:
  // ping gia' decodificato da mskrtd: niente decodifica automatica, ne' stretta ne' doppia
  void alreadyDecoded ()
  {
    std::vector<double> const rt {4.7};
    QCOMPARE (choose (false, 4.2, 5.2, 5.0, 6.0, 30.0, rt), Choice::Skip);
    // caso del registro della voce 462: finestra doppia 0-4,15 s, riga di mskrtd a 4,7 s
    QCOMPARE (choose (false, 0.0, 4.15, 0.9, 4.2, 30.0, rt), Choice::Skip);
    // riga poco prima del tratto
    QCOMPARE (choose (false, 5.0, 6.0, 5.8, 7.0, 30.0, rt), Choice::Skip);
  }

  // ping che mskrtd non ha decodificato: la decodifica automatica parte
  void emptyPing ()
  {
    QCOMPARE (choose (false, 0.0, 1.03, 0.9, 2.0, 30.0, {}), Choice::Decode);
    // righe lontane dal tratto non contano
    QCOMPARE (choose (false, 10.0, 11.0, 10.8, 12.0, 30.0, {4.7, 20.3}), Choice::Decode);
    // confini del margine: fuori di poco da una parte e dall'altra
    QCOMPARE (choose (false, 0.0, 4.15, 0.9, 4.2, 30.0, {4.15 + kMarginS + 0.01}), Choice::Decode);
    QCOMPARE (choose (false, 10.0, 11.0, 10.8, 12.0, 30.0, {10.0 - kMarginS - 0.01}), Choice::Decode);
    // con «solo MSHV» mskrtd non gira: nessuna riga in tempo reale, si decodifica come prima
    QCOMPARE (choose (false, 4.2, 5.2, 5.0, 6.0, 30.0, {}), Choice::Decode);
  }

  // il ping si giudica solo dopo che mskrtd ha visto l'audio dopo la sua fine
  void waitsForRealTime ()
  {
    QCOMPARE (choose (false, 0.0, 1.03, 0.9, 1.2, 30.0, {}), Choice::Wait);
    QCOMPARE (choose (false, 0.0, 1.03, 0.9, 0.9 + kRtLagS, 30.0, {}), Choice::Decode);
  }

  // finestra doppia che taglia un ping lungo ancora in corso (prova della voce 473: ping 4-7 s, riga di mskrtd a 4,7 s
  // arrivata a ping finito): si aspetta la fine di quel ping, poi la riga di mskrtd fa saltare la decodifica
  void waitsForLongPingInWindow ()
  {
    QCOMPARE (choose (false, 0.0, 4.13, 7.0, 4.3, 30.0, {}), Choice::Wait);
    QCOMPARE (choose (false, 0.0, 4.13, 7.0, 7.7, 30.0, {4.7}), Choice::Skip);
  }

  // a fine periodo l'audio si ferma: il ping finito negli ultimi istanti non aspetta oltre periodS - kEndS
  void endOfPeriod ()
  {
    QCOMPARE (choose (false, 29.0, 29.6, 29.5, 29.6, 30.0, {}), Choice::Wait);
    QCOMPARE (choose (false, 29.0, 29.7, 29.5, 30.0 - kEndS, 30.0, {}), Choice::Decode);
    QCOMPARE (choose (false, 14.0, 14.7, 14.6, 15.0 - kEndS, 15.0, {14.5}), Choice::Skip);
  }

  // il clic dell'operatore decodifica sempre, anche un ping gia' decodificato o appena finito
  void manualClickAlways ()
  {
    QCOMPARE (choose (true, 4.2, 5.2, 5.0, 6.0, 30.0, {4.7}), Choice::Decode);
    QCOMPARE (choose (true, 0.0, 1.03, 0.9, 0.95, 30.0, {}), Choice::Decode);
  }
};

QTEST_GUILESS_MAIN (TestNbmPingOnce)
#include "test_nbm_ping_once.moc"
