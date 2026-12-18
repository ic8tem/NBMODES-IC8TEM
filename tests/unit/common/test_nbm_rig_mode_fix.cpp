// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Rimetto io il modo giusto»): radio in un modo che non va per i modi digitali
// con Abilita TX acceso (widgets/NbmRigModeFix.hpp). In fondo un piccolo simulatore di una radio che rifiuta il cambio:
// al massimo 2 tentativi in 10 minuti, poi avviso, niente cicli.
#include <QTest>

#include "widgets/NbmRigModeFix.hpp"

using namespace nbm::rigmode;

namespace
{
  Situation rx (Mode m)
  {
    Situation s;
    s.catControlsMode = true;
    s.enableTx = true;
    s.observed = m;
    return s;
  }
}

class TestNbmRigModeFix : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void goodModesUntouched ()
  {
    QVector<qint64> a;
    QCOMPARE (decide (rx (Mode::Usb), a, 0), Action::None);
    QCOMPARE (decide (rx (Mode::Data), a, 0), Action::None);
    QCOMPARE (decide (rx (Mode::Unknown), a, 0), Action::None);   // modo non letto: non si giudica
  }

  Q_SLOT void wrongModesRestored_data ()
  {
    QTest::addColumn<int> ("mode");
    for (auto m : {Mode::Am, Mode::Fm, Mode::DataFm, Mode::Cw, Mode::CwR, Mode::Lsb, Mode::DataLsb, Mode::Fsk, Mode::FskR})
      QTest::newRow (qPrintable (name (m))) << int (m);
  }
  Q_SLOT void wrongModesRestored ()
  {
    QFETCH (int, mode);
    QVector<qint64> a;
    QCOMPARE (decide (rx (Mode (mode)), a, 0), Action::Restore);
  }

  Q_SLOT void modeNoneNeverTouches ()
  {
    // Impostazioni › Radio › Mode = None: non si tocca niente
    auto s = rx (Mode::Am);
    s.catControlsMode = false;
    QVector<qint64> a;
    QCOMPARE (decide (s, a, 0), Action::None);
  }

  Q_SLOT void enableTxOffNothing ()
  {
    auto s = rx (Mode::Fm);
    s.enableTx = false;
    QVector<qint64> a;
    QCOMPARE (decide (s, a, 0), Action::None);
  }

  Q_SLOT void neverDuringTx ()
  {
    auto s = rx (Mode::Cw);
    s.transmitting = true;
    QVector<qint64> a;
    QCOMPARE (decide (s, a, 0), Action::StopThenRestore);
  }

  Q_SLOT void twoAttemptsThenGiveUp ()
  {
    QVector<qint64> a;
    qint64 t = 1000000;
    QCOMPARE (decide (rx (Mode::Am), a, t), Action::Restore);
    noteAttempt (a, t);
    QCOMPARE (decide (rx (Mode::Am), a, t + 3000), Action::Restore);
    noteAttempt (a, t + 3000);
    QCOMPARE (decide (rx (Mode::Am), a, t + 6000), Action::GiveUp);
    // dopo 10 minuti dal primo tentativo ne resta uno: un altro si puo'
    QCOMPARE (decide (rx (Mode::Am), a, t + kWindowMs + 1), Action::Restore);
    noteAttempt (a, t + kWindowMs + 1);
    QCOMPARE (a.size (), 2);   // quello scaduto e' tolto
  }

  // radio che rifiuta sempre: a ogni rimando la radio torna in AM e il controllo viene ceduto di nuovo
  Q_SLOT void refusingRadioNoLoop ()
  {
    QVector<qint64> a;
    int sent = 0, stops = 0;
    qint64 t = 5000000;
    for (int i = 0; i < 50; ++i, t += 2000)
      {
        auto const act = decide (rx (Mode::Am), a, t);
        if (act == Action::Restore) {++sent; noteAttempt (a, t);}
        else if (act == Action::GiveUp) ++stops;
      }
    QCOMPARE (sent, kMaxAttempts);
    QCOMPARE (stops, 48);   // il chiamante ferma la TX (Abilita TX spento): in realta' l'evento non torna piu'
  }

  Q_SLOT void names ()
  {
    QCOMPARE (name (Mode::Data), QStringLiteral ("DATA"));
    QCOMPARE (name (Mode::Am), QStringLiteral ("AM"));
  }
};

QTEST_GUILESS_MAIN (TestNbmRigModeFix)
#include "test_nbm_rig_mode_fix.moc"
