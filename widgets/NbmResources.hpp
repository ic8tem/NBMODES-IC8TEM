// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (T1): misura delle risorse sul PC dell'operatore. RAM e tempo CPU del
// programma e dei suoi processi figli (decoder), righe RISORSE nel log verboso ogni 5 minuti
// e finestra Aiuto › Risorse. Serve per lo snellimento: misure prima/dopo sul PC vero.
#ifndef NBM_RESOURCES_HPP
#define NBM_RESOURCES_HPP

#include <QList>
#include <QString>
#include <QStringList>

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

  // IC8TEM-Claude (4/12, risorse in percentuale): RAM fisica totale del PC in MB (0 se non nota)
  double totalRamMB ();

  // Quota del PC usata da NBMODES e dai suoi decoder: RAM in % della RAM fisica, CPU in % di tutti i
  // nuclei insieme (cpuPct < 0 = non ancora misurata: serve una seconda lettura)
  struct ResourceShare
  {
    double ramPct {0};
    double cpuPct {-1};
  };

  // Allarme quando RAM o CPU arrivano al 30% del PC; si riarma solo sotto il 25%, così una misura che
  // oscilla attorno alla soglia non riempie il verboso
  class ResourceAlarm
  {
  public:
    static constexpr double kOn {30.};
    static constexpr double kOff {25.};
    // righe per il verboso, una per ogni cambio di stato (allarme acceso o rientrato)
    QStringList update (ResourceShare const& s);
    bool ramOn () const {return ram_;}
    bool cpuOn () const {return cpu_;}
  private:
    bool ram_ {false};
    bool cpu_ {false};
  };
}

#endif
