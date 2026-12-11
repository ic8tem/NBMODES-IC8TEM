// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_FSK441N_RUNNER_HPP
#define NBM_FSK441N_RUNNER_HPP

// IC8TEM-Claude (11/12, voce 210): il motore FSK441 «N» (NbmFsk441N) dentro il programma. Tiene l'audio del periodo
// passato al decoder di MSHV, raccoglie le righe che MSHV ne tira fuori e, a fine passata di MSHV, decodifica lo stesso
// audio in un thread a parte (dopo MSHV, non insieme: sui PC a 2 core non si contendono la CPU). Le righe che MSHV ha
// gia' dato non si ripetono; quelle nuove escono con decoded (la finestra le marca «(N)»). Tutte, nuove e doppioni,
// vanno nel registro verboso con «FSK441-N» per confrontare i due motori. Spento di serie: nessun costo.

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QVector>
#include <vector>
#include "NbmFsk441N.hpp"

namespace nbm
{
  class Fsk441NRunner final : public QObject
  {
    Q_OBJECT

  public:
    explicit Fsk441NRunner (QObject * parent = nullptr);
    ~Fsk441NRunner () override;

    void setEnabled (bool on);
    bool enabled () const {return on_;}
    // IC8TEM-Claude (11/12, voce 210): scarto degli impulsi corti a larga banda (stessa opzione del decoder di MSHV)
    void setImpulseReject (bool on) {impulseReject_ = on;}

    // periodo FSK441 appena passato a MSHV (audio a 12000 Hz)
    void periodStart (QString const& utc, QVector<short> const& samples, QString const& mshvRunning);   // mshvRunning: MshvEngine::runningUtc ()
    // riga di MSHV di quel periodo (anche dal clic sul display: e' lo stesso audio); le righe di altri periodi no
    void mainLine (QString const& utc, double t, int ms, int df, QString const& msg);
    // fine della passata di MSHV: parte il motore N
    void mainFinished (bool mshvIdle);   // mshvIdle: il thread di MSHV e' fermo (nessun periodo in decodifica)
    // MSHV e' passato a un altro modo: l'audio raccolto non si decodifica
    void cancel ();

    Q_SIGNAL void decoded (QString const& utc, double t, int ms, int db, int df, QString const& msg);

  private:
    struct Job
    {
      QString utc;
      QVector<short> samples;
      std::vector<fsk441n::MainLine> main;
      bool impulseReject {false};
    };
    struct Result
    {
      Job job;
      std::vector<fsk441n::Line> lines;
      fsk441n::Stats stats;
      double ms {0};
      bool failed {false};
    };
    void start (Job const& job);
    void enqueue (Job const& job);
    void done ();

    bool on_ {false};
    bool impulseReject_ {false};
    bool collecting_ {false};
    bool running_ {false};
    bool queued_ {false};
    Job cur_;            // periodo che MSHV sta decodificando (ne raccoglie le righe)
    Job wait_;           // periodo arrivato mentre MSHV lavorava ancora: come in MSHV, il piu' nuovo sostituisce
    bool waiting_ {false};
    Job next_;
    QFutureWatcher<Result> * watcher_ {nullptr};
  };
}

#endif
