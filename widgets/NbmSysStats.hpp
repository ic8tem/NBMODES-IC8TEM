#ifndef NBM_SYS_STATS_HPP
#define NBM_SYS_STATS_HPP

// NBMODES-IC8TEM: misure di CPU e RAM per il registro dettagliato (richiesta del 30/11, T1):
// caratteristiche del PC all'avvio e consumo del programma e del decoder a ogni decodifica.

#include <QString>
#include <QList>

namespace nbm
{
  struct ProcStat
  {
    double cpuSeconds {0.};   // tempo di CPU usato dall'avvio del processo (utente + sistema)
    qint64 ramKb {0};         // memoria in uso (working set / RSS)
  };

  QString systemSpecs ();                                // CPU, nuclei, RAM, dischi, GPU, sistema operativo
  bool processStat (qint64 pid, ProcStat& out);          // pid 0 = questo processo
  qint64 childProcessNamed (QString const& exeName);     // pid del figlio con quel nome (0 se non c'e')
}

#endif
