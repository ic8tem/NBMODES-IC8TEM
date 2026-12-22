// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 210): motore FSK441 «N» nel programma (vedi NbmFsk441NRunner.hpp e NbmFsk441N.hpp)
#include "NbmFsk441NRunner.hpp"
#include "widgets/NbmSafeResult.hpp"   // IC8TEM-Claude (22/12, voce 551)

#include <QElapsedTimer>
#include <QtConcurrent/QtConcurrentRun>
#include "Logger.hpp"
#include "qt_helpers.hpp"   // operator<< di QString per LOG_INFO

namespace nbm
{
  Fsk441NRunner::Fsk441NRunner (QObject * parent) : QObject {parent} {}

  Fsk441NRunner::~Fsk441NRunner ()
  {
    // il thread lavora su una copia dell'audio: si aspetta che finisca prima di togliere chi riceve il risultato
    if (watcher_) nbm::safeWait (*watcher_, "FSK441-N");   // voce 551: un errore gia' segnalato non si rilancia qui
  }

  void Fsk441NRunner::setEnabled (bool on)
  {
    if (on == on_) return;
    on_ = on;
    collecting_ = false;
    queued_ = false;
    waiting_ = false;
    cur_ = Job {};
    wait_ = Job {};
    next_ = Job {};
    LOG_INFO ("FSK441-N: secondo motore FSK441 " << (on ? "acceso" : "spento"));
  }

  void Fsk441NRunner::periodStart (QString const& utc, QVector<short> const& samples, QString const& mshvRunning)
  {
    if (!on_) return;
    // IC8TEM-Claude (11/12, voce 210, prova a vista con 3 WAV di fila): MSHV ancora sul periodo prima. Prima il periodo
    // nuovo prendeva il posto di quello in corso e alla fine di MSHV N partiva sull'audio nuovo senza le sue righe (i
    // doppioni sarebbero usciti come «(N)»). Ora si fa come MshvEngine: uno in decodifica, uno solo in attesa
    // e le righe vanno al periodo con lo stesso orario.
    // Revisione: la fine di MSHV non dice di quale periodo e', e ne puo' arrivare una sola per due periodi o una in
    // anticipo (fine del vecchio letta dopo l'avvio del nuovo): alla fine parte solo il periodo piu' vecchio. Se ne
    // arriva un terzo: se MSHV sta ancora decodificando il piu' vecchio (mshvRunning), MSHV mettera' il nuovo al posto di
    // quello in attesa e cosi' fa N («saltato»); altrimenti MSHV ha gia' finito il piu' vecchio e parte lui. Cosi' N non
    // parte mai prima delle righe di MSHV del suo periodo, al massimo in ritardo (allora solo in Attivita' di banda)
    Job j {utc, samples, {}, impulseReject_};   // QVector condiviso: nessuna copia finche' nessuno lo cambia
    if (!collecting_)
      {
        cur_ = j;
        collecting_ = true;
      }
    else if (!waiting_)
      {
        wait_ = j;
        waiting_ = true;
      }
    else if (!mshvRunning.isEmpty () && mshvRunning.left (6) == cur_.utc.left (6))
      {
        LOG_INFO ("FSK441-N: periodo " << wait_.utc << " saltato (MSHV ancora sul periodo " << cur_.utc << ')');
        wait_ = j;
      }
    else
      {
        enqueue (cur_);
        cur_ = wait_;
        wait_ = j;
      }
  }

  void Fsk441NRunner::mainLine (QString const& utc, double t, int ms, int df, QString const& msg)
  {
    // IC8TEM-Claude (11/12, voce 210, revisione): MSHV lento consegna righe del periodo prima dopo l'inizio del nuovo, e
    // un clic sul display (decodePick) marca come «picked» anche le righe del periodo ancora in viaggio: si guarda il periodo
    if (!on_ || !collecting_) return;
    fsk441n::MainLine const m {t, ms, df, msg.trimmed ().toStdString ()};
    if (utc.left (6) == cur_.utc.left (6)) cur_.main.push_back (m);
    else if (waiting_ && utc.left (6) == wait_.utc.left (6)) wait_.main.push_back (m);
  }

  void Fsk441NRunner::mainFinished (bool mshvIdle)
  {
    if (!on_ || !collecting_) return;
    // parte il periodo piu' vecchio; quello in attesa (righe gia' raccolte per orario) aspetta la fine dopo, a meno
    // che il thread di MSHV sia gia' fermo: allora ha finito anche lui (una sola fine per due periodi) e parte subito,
    // senza restare un periodo indietro per sempre
    enqueue (cur_);
    cur_ = Job {};
    if (waiting_ && mshvIdle)
      {
        enqueue (wait_);
        wait_ = Job {};
        waiting_ = false;
        collecting_ = false;
      }
    else if (waiting_)
      {
        cur_ = wait_;
        wait_ = Job {};
        waiting_ = false;
      }
    else collecting_ = false;
  }

  void Fsk441NRunner::enqueue (Job const& job)
  {
    if (running_)
      {
        // PC lento: il periodo prima e' ancora in corso; si tiene solo l'ultimo in attesa
        if (queued_) LOG_INFO ("FSK441-N: periodo " << next_.utc << " saltato (motore N ancora occupato)");
        next_ = job;
        queued_ = true;
      }
    else start (job);
  }

  void Fsk441NRunner::cancel ()
  {
    collecting_ = false;
    waiting_ = false;
    cur_ = Job {};
    wait_ = Job {};
  }

  void Fsk441NRunner::start (Job const& job)
  {
    running_ = true;
    if (!watcher_)
      {
        watcher_ = new QFutureWatcher<Result> {this};
        connect (watcher_, &QFutureWatcher<Result>::finished, this, &Fsk441NRunner::done);
      }
    watcher_->setFuture (QtConcurrent::run ([job] {
        Result r;
        r.job = job;
        QElapsedTimer t;
        t.start ();
        // revisione: un'eccezione (memoria finita sui PC da 4 GB) rilanciata da result () chiuderebbe il programma
        fsk441n::Params p;
        p.impulseReject = job.impulseReject;
        try {r.lines = fsk441n::decode (job.samples.constData (), job.samples.size (), p, &r.stats);}
        catch (...) {r.lines.clear (); r.failed = true;}
        r.ms = t.nsecsElapsed () / 1e6;
        return r;
      }));
  }

  void Fsk441NRunner::done ()
  {
    running_ = false;
    auto const r = nbm::safeResult (*watcher_, decltype (watcher_->result ()) {}, "FSK441-N");   // voce 551
    int fresh = 0, dup = 0;
    if (on_)
      for (auto const& l : r.lines)
        {
          bool const d = fsk441n::duplicateOf (l, r.job.main);
          QString const msg = QString::fromStdString (l.text);
          LOG_INFO ("FSK441-N " << r.job.utc << ' ' << QString::number (l.t, 'f', 1) << " s " << l.db << " dB " << l.ms
                    << " ms DF " << l.df << " fiducia " << QString::number (l.conf, 'f', 2) << ' ' << msg
                    << (l.shorthand ? " (tono singolo)" : "") << (d ? " -- gia' data da MSHV" : " -- nuova (N)"));
          if (d) ++dup;
          else
            {
              ++fresh;
              Q_EMIT decoded (r.job.utc, l.t, l.ms, l.db, l.df, msg);
            }
        }
    if (on_)
      for (size_t i = 0; i < r.stats.clicks.size () && i < 5; ++i)   // i primi 5; il totale nel riepilogo
        {
          auto const& c = r.stats.clicks[i];
          LOG_INFO ("IMPULSO SCARTATO " << r.job.utc << ' ' << QString::number (c.t, 'f', 2) << " s, "
                    << QString::number (c.ms, 'f', 0) << " ms, " << c.db << " dB (N)");
        }
    if (r.failed) LOG_WARN ("FSK441-N periodo " << r.job.utc << ": decodifica fallita (memoria?)");
    if (on_) LOG_INFO ("FSK441-N periodo " << r.job.utc << ": righe MSHV " << int (r.job.main.size ()) << ", righe N "
              << int (r.lines.size ()) << " (nuove " << fresh << ", doppioni " << dup << "); ping " << r.stats.runs
              << ", impulsi scartati " << r.stats.impulses << ", simboli incerti " << r.stats.lowConf << ", testo senza senso "
              << r.stats.implausible << ", portanti/CW " << r.stats.carriers << ", impulsi corti " << int (r.stats.clicks.size ()) << (r.stats.uniform ? ", periodo tutto entro 6 dB" : "") << "; "
              << QString::number (r.ms, 'f', 1) << " ms");
    if (queued_ && on_)
      {
        queued_ = false;
        Job const j = next_;
        next_ = Job {};
        start (j);
      }
  }
}
