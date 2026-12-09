// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 89): nbm::runWhileChecked (widgets/NbmTimerGate.hpp), usato per «chi mi chiama» sotto
// il riquadro TX (voce 40). Prova che con la voce spenta il timer non gira e che il risultato visibile e' lo
// stesso di prima (timer sempre acceso, aggiornamento che con la voce spenta svuota): stesso stato a ogni passo.
#include <QtTest>
#include <QAction>
#include <QElapsedTimer>

#include "widgets/NbmTimerGate.hpp"

namespace
{
  void spin (int ms)
  {
    QElapsedTimer t;
    t.start ();
    while (t.elapsed () < ms) QCoreApplication::processEvents (QEventLoop::AllEvents, 5);
  }

  // stato visibile finto: con la voce accesa mostra le righe, spenta svuota
  struct View
  {
    QAction * act;
    QStringList const * lines;
    QStringList shown;
    int runs {0};
    void update () {++runs; shown = act->isChecked () ? *lines : QStringList {};}
  };
}

class TestNbmTimerGate : public QObject
{
  Q_OBJECT
private slots:
  void sameStateAsAlwaysRunning ()
  {
    QStringList lines {"riga 1"};
    for (bool startOn : {false, true})
      {
        QAction actOld, actNew;
        actOld.setCheckable (true);
        actNew.setCheckable (true);
        actOld.setChecked (startOn);
        actNew.setChecked (startOn);
        View oldV {&actOld, &lines, {}, 0}, newV {&actNew, &lines, {}, 0};
        // prima: timer sempre acceso
        QTimer oldT;
        oldT.setInterval (20);
        QObject::connect (&oldT, &QTimer::timeout, [&oldV] {oldV.update ();});
        oldT.start ();
        // ora: timer solo con la voce accesa
        QTimer newT;
        newT.setInterval (20);
        nbm::runWhileChecked (&actNew, &newT, [&newV] {newV.update ();});
        QCOMPARE (newT.isActive (), startOn);
        for (int step = 0; step < 6; ++step)
          {
            bool const on = step % 3 != 2;
            actOld.setChecked (on);
            actNew.setChecked (on);
            lines = QStringList {QStringLiteral ("riga %1").arg (step)};
            int const before = newV.runs;
            spin (120);
            QCOMPARE (newV.shown, oldV.shown);              // stesso stato visibile
            QCOMPARE (newT.isActive (), on);
            if (!on) QCOMPARE (newV.runs, before);          // spenta: nessun giro (l'ultimo e' allo spegnimento)
          }
        actOld.setChecked (false);
        actNew.setChecked (false);
        int const runs = newV.runs;
        spin (200);
        QCOMPARE (newV.runs, runs);
        QVERIFY (newV.shown.isEmpty ());
        QVERIFY (oldV.runs > newV.runs);
        qInfo ("partenza %s: giri prima %d, ora %d", startOn ? "accesa" : "spenta", oldV.runs, newV.runs);
      }
  }
};

QTEST_MAIN (TestNbmTimerGate)
#include "test_nbm_timer_gate.moc"
