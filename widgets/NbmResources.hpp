// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (T1): misura delle risorse sul PC dell'operatore. RAM e tempo CPU del
// programma e dei suoi processi figli (decoder), righe RISORSE nel log verboso ogni 5 minuti
// e finestra Aiuto › Risorse. Serve per lo snellimento: misure prima/dopo sul PC vero.
#ifndef NBM_RESOURCES_HPP
#define NBM_RESOURCES_HPP

#include <QList>
#include <QString>

namespace nbm
{
  struct ProcessUsage
  {
    qint64 pid {0};
    QString name;
    double ramMB {0};        // memoria fisica in uso (working set / RSS)
    double commitMB {0};     // memoria impegnata (Windows) o virtuale (altri)
    double cpuSeconds {0};   // tempo CPU totale (utente + sistema)
    int threads {0};
    // IC8TEM-Claude (4/12, T1 misura): picchi dall'avvio del processo, per misurare T1
    // (Windows: PeakWorkingSetSize / PeakPagefileUsage; Linux: VmHWM / VmPeak; altrove 0)
    double peakRamMB {0};
    double peakCommitMB {0};
  };

  // il programma (per primo) e i suoi processi figli
  QList<ProcessUsage> measureProcesses ();
  int cpuCount ();
}

#endif
