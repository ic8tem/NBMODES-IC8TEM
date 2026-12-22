// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (T1): misura delle risorse sul PC dell'operatore. RAM e tempo CPU del
// programma e dei suoi processi figli (decoder), righe RISORSE nel log verboso ogni 5 minuti
// e finestra Aiuto › Risorse. Serve per lo snellimento: misure prima/dopo sul PC vero.
#ifndef NBM_RESOURCES_HPP
#define NBM_RESOURCES_HPP

#include <QList>
#include <QString>
#include <QStringList>

class QProcess;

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
    // IC8TEM-Claude (4/12, risorse): istante di creazione (Windows: FILETIME in 100 ns; Linux: tick dall'avvio
    // del sistema) per riconoscere un pid riusato; età in secondi (-1 = non nota); processo nel Job Object
    // dei decoder (la sua CPU è già nel totale del Job Object)
    quint64 created {0};
    double ageSeconds {-1};
    bool inJob {false};
  };

  // il programma (per primo) e i suoi processi figli
  // IC8TEM-Claude (4/12, risorse): figli = solo gli aiutanti di NBMODES (nbmodes-decoder, nbmodes-decodium,
  // nbmodes-wsprd, jt9, wsprd) o i processi nel Job Object dei decoder, e solo se nati dopo NBMODES (un pid
  // riusato di un processo più vecchio non conta). Restano fuori i programmi aperti con startDetached
  // (browser, powershell...), il cmd di user_hardware e SDRangel: non sono lavoro dei decoder di NBMODES
  QList<ProcessUsage> measureProcesses ();
  // IC8TEM-Claude (12/12, voce 397 C8): per l'allarme ogni 10 s: fotografia completa al massimo ogni 60 s (o se nel
  // Job Object entra un processo nuovo), in mezzo solo NBMODES e i figli gia' noti. Stessa forma della lista
  QList<ProcessUsage> measureProcessesLight ();
  int cpuCount ();
  // IC8TEM-Claude (4/12, risorse): la RAM fisica totale del PC è nbm::totalRamMB () di NbmHostDialogs.hpp

  // IC8TEM-Claude (4/12, risorse): orologio monotono in ms per gli intervalli (non salta quando un programma
  // di sincronizzazione sposta l'ora del PC)
  qint64 monoMs ();
  // IC8TEM-Claude (17/12, voce 481): memoria impegnata del solo programma in MB (Windows); -1 se non nota
  double ownCommitMB ();

  // IC8TEM-Claude (22/12, voce 522, dal registro di IW2DNI del 19/12): 245 MB in piu' poco dopo un LOG QSO e nessuna riga
  // che dicesse chi li aveva presi. «MEMORIA: +N MB in <fase>» alla fine della fase, solo da 50 MB in su; dove la misura
  // non c'e' (Linux) non si scrive niente. Una chiamata a Windows all'inizio, una alla fine e una per sample (). E' la
  // memoria di tutto il programma: va messa dove gli altri thread di solito non ne prendono (non all'avvio)
  QString memoryStepText (double beforeMB, double peakMB, double afterMB, QString const& phase);
  class MemoryStep
  {
  public:
    explicit MemoryStep (char const * phase);
    ~MemoryStep ();
    MemoryStep (MemoryStep const&) = delete;
    MemoryStep& operator = (MemoryStep const&) = delete;
    void sample ();           // nel punto piu' pesante: alla fine la memoria di solito e' gia' stata resa
    QString text () const;
  private:
    char const * phase_;
    double before_;
    double peak_;
  };

  // IC8TEM-Claude (4/12, risorse): mette ogni processo avviato da 'p' (a ogni start) nel Job Object dei decoder
  // (Windows; senza limiti e senza chiusura dei figli alla fine), così la CPU dei decoder che vivono pochi
  // secondi per periodo si misura anche dopo la loro fine. Su Windows 7 non va se NBMODES è già in un Job
  // Object (Windows 7 non li annida): si torna alla fotografia dei processi, con una riga RISORSE nel verboso
  void trackChildProcess (QProcess * p);
  // tempo CPU (s, utente + sistema) di tutti i processi passati dal Job Object, anche finiti; < 0 = non disponibile
  double jobCpuSeconds ();

  // Quota del PC usata da NBMODES e dai suoi decoder: RAM in % della RAM fisica, CPU in % di tutti i
  // nuclei insieme (cpuPct < 0 = non ancora misurata: serve una seconda lettura)
  struct ResourceShare
  {
    double ramPct {0};
    double cpuPct {-1};
  };

  // Allarme quando RAM o CPU arrivano al 30% del PC; si riarma solo sotto il 25%, così una misura che
  // oscilla attorno alla soglia non riempie il verboso
  // IC8TEM-Claude (4/12, risorse): decide sulla media delle ultime kWindow misure (6 x 10 s = 60 s), non su
  // una sola: il carico dei decoder va a periodi di 15 s e una misura sola accendeva e spegneva l'allarme
  class ResourceAlarm
  {
  public:
    static constexpr double kOn {30.};
    static constexpr double kOff {25.};
    static constexpr int kWindow {6};
    // righe per il verboso, una per ogni cambio di stato (allarme acceso o rientrato)
    QStringList update (ResourceShare const& s);
    bool ramOn () const {return ram_;}
    bool cpuOn () const {return cpu_;}
    // medie sulla finestra (cpuPct < 0 = non ancora nota)
    ResourceShare average () const;
  private:
    QList<ResourceShare> window_;
    bool ram_ {false};
    bool cpu_ {false};
  };
}

#endif
