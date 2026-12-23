// -*- Mode: C++ -*-
#ifndef NBM_WAV_PRUNE_HPP
#define NBM_WAV_PRUNE_HPP

#include <atomic>
#include <memory>

#include <QDateTime>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QFuture>
#include <QPair>
#include <QString>
#include <QThread>
#include <QThreadPool>
#include <QVector>
#include <QtConcurrent/QtConcurrentRun>

#include "NbmSavedFiles.hpp"

// IC8TEM-Claude (22/12, voce 566, punto 2): la pulizia P2 dei WAV salvati (voci 474 e 514) girava nel thread della
// finestra: con migliaia di file la finestra restava ferma 3-4 s su un PC veloce, 6-30 s su uno vecchio. Ora gira in
// un thread suo, a gruppi di 10 file con una pausa, cosi' disco e processore restano liberi per la ricezione. Priorita'
// normale: con quella bassa, su un PC saturo, Windows lo lasciava fermo circa 4 s a ogni pausa (misurato: oltre 100 s per
// 1.500 file), e un thread fermo puo' tenere un blocco che serve alla finestra. Le regole
// su che cosa si cancella sono quelle di prima (removableAutomatic): cambia solo dove e quando.
namespace nbm
{
  namespace savedfiles
  {
    struct Pruned
    {
      int removed {0};
      int kept {0};          // vecchi, ma con un nome non del programma
      qint64 bytes {0};
      bool stopped {false};  // fermata prima della fine: il resto alla prossima volta
      QString dir;
      int days {0};
    };

    using StopFlag = std::shared_ptr<std::atomic<bool>>;

    // nel thread di sottofondo: solo file, mai finestra ne' impostazioni. Prima i nomi, poi le cancellazioni: togliere
    // file mentre si scorre la cartella farebbe dipendere l'elenco dal file system
    inline Pruned pruneSaved (QString const& dir, int days, QDateTime const& now, StopFlag const& stop = {},
                              int group = 10, unsigned long pauseMs = 20)
    {
      Pruned r;
      r.dir = dir;
      r.days = days;
      if (days <= 0 || dir.isEmpty () || !now.isValid ()) return r;
      auto const stopping = [&stop] {return stop && stop->load ();};
      auto const limit = now.addDays (-days);
      QVector<QPair<QString, qint64>> old;
      QDirIterator it {dir, {QStringLiteral ("*.wav"), QStringLiteral ("*.c2")},
                       QDir::Files | QDir::Writable | QDir::NoSymLinks};
      while (it.hasNext ())
        {
          if (stopping ()) {r.stopped = true; return r;}
          it.next ();
          auto const fi = it.fileInfo ();
          auto const modified = fi.lastModified ();
          if (!modified.isValid () || !(modified < limit)) continue;
          if (!removableAutomatic (fi.fileName (), modified, now, days)) {++r.kept; continue;}
          old << qMakePair (fi.absoluteFilePath (), fi.size ());
        }
      int n = 0;
      for (auto const& f : old)
        {
          if (stopping ()) {r.stopped = true; break;}
          // fra l'elenco e adesso passano secondi: un file rimesso nel frattempo (piu' recente) non si tocca
          auto const modified = QFileInfo {f.first}.lastModified ();
          if (!modified.isValid () || !(modified < limit)) continue;
          if (QFile::remove (f.first)) {++r.removed; r.bytes += f.second;}
          if (group > 0 && 0 == ++n % group) QThread::msleep (pauseMs);
        }
      return r;
    }

    // una pulizia alla volta, in un thread suo (non il pool comune, che serve anche alla decodifica veloce e alla fase
    // tardiva). La prossima fermata vale solo per la pulizia avviata per ultima
    class Pruner
    {
    public:
      Pruner () {pool_.setMaxThreadCount (1);}
      ~Pruner () {stop ();}   // poi ~QThreadPool aspetta: al massimo il file in corso piu' una pausa
      Pruner (Pruner const&) = delete;
      Pruner& operator = (Pruner const&) = delete;

      QFuture<Pruned> start (QString const& dir, int days, QDateTime const& now, int group = 10)
      {
        stop ();
        auto const flag = std::make_shared<std::atomic<bool>> (false);
        stop_ = flag;
        return QtConcurrent::run (&pool_, [dir, days, now, flag, group] {
            return pruneSaved (dir, days, now, flag, group);
          });
      }

      void stop () {if (stop_) stop_->store (true);}

    private:
      QThreadPool pool_;
      StopFlag stop_;
    };
  }
}

#endif
