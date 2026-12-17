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

  // a fine periodo non si aspetta: da periodS - kEndS la decisione e' subito
  void endOfPeriod ()
  {
    QCOMPARE (choose (false, 27.9, 28.4, 28.3, 28.6, 30.0, {}), Choice::Wait);
    QCOMPARE (choose (false, 28.4, 29.1, 29.0, 30.0 - kEndS, 30.0, {}), Choice::Decode);
    QCOMPARE (choose (false, 14.0, 14.7, 14.6, 15.0 - kEndS, 15.0, {14.5}), Choice::Skip);
  }

  // controllo della sessione generale: l'attesa non fa perdere il ping a fine periodo quando parte il periodo dopo.
  // Si simulano le chiamate di runLive (blocchi audio di 3584 campioni, una chiamata quando sono passate 100 colonne,
  // cioe' 1 s): ogni ping che prima della voce 473 si decideva (finito almeno 0,3 s prima di una chiamata del periodo)
  // si decide anche ora entro l'ultima chiamata del periodo
  void noPingLostAtPeriodEnd ()
  {
    for (double const T : {15.0, 30.0})
      {
        std::vector<double> calls;
        double last = 0;
        for (int n = 1; n * 3584 / 12000.0 <= T + 1e-9; ++n)
          {
            double const now = n * 3584 / 12000.0;
            if (now - last >= 1.0 - 1e-9) {calls.push_back (now); last = now;}
          }
        for (double e = 0.5; e <= T; e += 0.01)
          {
            bool before = false, decided = false;
            for (double c : calls)
              if (e <= c - 0.3)
                {
                  before = true;
                  if (choose (false, e - 0.5, e + 0.1, e, c, T, {}) != Choice::Wait) {decided = true; break;}
                }
            if (before && !decided) QFAIL (qPrintable (QString {"ping finito a %1 s di %2 s mai deciso"}.arg (e).arg (T)));
          }
      }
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
