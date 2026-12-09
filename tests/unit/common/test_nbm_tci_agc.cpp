// IC8TEM-Claude (9/12, voce 91): regolatore lento del guadagno RX via TCI (Audio/NbmTciAgc.hpp)
#include <QtTest>
#include "Audio/NbmTciAgc.hpp"

using namespace nbm::tciagc;

class TestNbmTciAgc : public QObject
{
  Q_OBJECT

  // un periodo intero di letture costanti, poi il passo deciso a fine periodo
  static int period (State & s, Params const& p, float db, float peak = 0.f, bool tx = false, bool enabled = true)
  {
    for (int i = 0; i < 40; ++i) feed (s, db, peak > 0.f ? peak : db + 10.f, tx && i == 20);
    return endPeriod (s, p, enabled);
  }

private slots:
  void spenta_nessun_passo ()
  {
    State s; Params p;
    for (int i = 0; i < 6; ++i) QCOMPARE (period (s, p, 5.f, 0.f, false, false), 0);
  }

  void un_passo_ogni_n_periodi ()
  {
    State s; Params p;
    p.periodsPerStep = 3;
    QCOMPARE (period (s, p, 10.f), 0);
    QCOMPARE (period (s, p, 10.f), 0);
    QCOMPARE (period (s, p, 10.f), p.maxStepDb);   // troppo basso: su, al massimo maxStepDb
    QCOMPARE (period (s, p, 10.f), 0);
  }

  void verso_il_basso_se_alto ()
  {
    State s; Params p;
    QCOMPARE (period (s, p, 50.f), 0);
    QCOMPARE (period (s, p, 50.f), -p.maxStepDb);
  }

  void passo_piccolo_vicino_al_bersaglio ()
  {
    State s; Params p;
    p.periodsPerStep = 1;
    QCOMPARE (period (s, p, 22.f), 3);    // 8 dB sotto: passo massimo 3
    s = State {};
    s.correcting = true;                  // già in correzione: corregge anche 2 dB
    QCOMPARE (period (s, p, 26.f), 3);    // 4 dB sotto, fuori da stopDb
    QCOMPARE (period (s, p, 28.5f), 0);   // dentro ± stopDb: smette
  }

  void isteresi ()
  {
    State s; Params p;
    p.periodsPerStep = 1;
    // fermo: 5 dB di scarto sono dentro ± startDb (6), nessun passo
    QCOMPARE (period (s, p, 25.f), 0);
    QCOMPARE (period (s, p, 35.f), 0);
    // fuori: comincia, e continua finché non rientra entro ± stopDb (3)
    QCOMPARE (period (s, p, 37.f), -3);
    QCOMPARE (period (s, p, 34.5f), -3);  // 4,5 dB: ancora fuori da stopDb
    QCOMPARE (period (s, p, 32.f), 0);    // dentro stopDb: si ferma
    QCOMPARE (period (s, p, 35.f), 0);    // 5 dB: di nuovo fermo (soglia di partenza 6)
  }

  void tx_scarta_il_periodo ()
  {
    State s; Params p;
    QCOMPARE (period (s, p, 10.f), 0);
    QCOMPARE (period (s, p, 10.f, 0.f, true), 0);   // TX nel periodo: scartato e si ricomincia a contare
    QCOMPARE (period (s, p, 10.f), 0);
    QCOMPARE (period (s, p, 10.f), 3);
  }

  void solo_tx_nessun_passo ()
  {
    State s; Params p;
    p.periodsPerStep = 1;
    for (int k = 0; k < 4; ++k)
      {
        for (int i = 0; i < 40; ++i) feed (s, 5.f, 90.f, true);
        QCOMPARE (endPeriod (s, p, true), 0);
      }
  }

  void sovraccarico_scende_anche_in_fascia ()
  {
    State s; Params p;
    p.periodsPerStep = 1;
    QCOMPARE (period (s, p, 30.f, 90.f), -p.maxStepDb);
  }

  void limiti ()
  {
    QCOMPARE (applyStep (10, 3, -10, 30), 13);
    QCOMPARE (applyStep (29, 3, -10, 30), 30);
    QCOMPARE (applyStep (30, 3, -10, 30), 30);
    QCOMPARE (applyStep (-9, -3, -10, 30), -10);
    QCOMPARE (applyStep (0, -3, 5, -5), -3);   // limiti scambiati: si raddrizzano
  }

  void converge_senza_oscillare ()
  {
    // radio finta: livello = 30 + (guadagno - 12); parte da guadagno 0 (livello 18 dB)
    State s; Params p;
    int gain = 0, steps = 0, last = 0, flips = 0;
    for (int i = 0; i < 60; ++i)
      {
        int const st = period (s, p, 30.f + float (gain - 12));
        if (st) {++steps; if (last && (st > 0) != (last > 0)) ++flips; last = st;}
        gain = applyStep (gain, st, -20, 20);
      }
    QVERIFY (std::abs (gain - 12) <= int (p.stopDb));
    QCOMPARE (flips, 0);
    QVERIFY (steps <= 5);
  }
};

QTEST_GUILESS_MAIN (TestNbmTciAgc)
#include "test_nbm_tci_agc.moc"
