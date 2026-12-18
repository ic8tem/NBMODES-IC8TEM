// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 481, IC8TEM: «abbiamo troppa ram consumata»): sorveglianza della memoria con la cascata
// disegnata dalla GPU (OpenGL).
//
// Registro verboso di IK0LYL (1.9.0, Intel UHD Graphics, 8 GB, FT8 30 m, 16-17/12): con la cascata su GPU la memoria
// del programma cresceva di circa 35 MB a periodo (2,3 MB/s) senza fermarsi, fino a 5,8 GB di memoria impegnata
// (picco 10,4 GB) e 2,2 GB di RAM in uso. Solo il cane da guardia della RAM la fermava: con meno di 500 MB liberi nel
// PC passava la cascata alla CPU, la memoria tornava a 150-250 MB e dopo 60 s si tornava alla GPU. Cosi' ogni 10-15
// minuti, per tutta la notte, con il PC sempre a corto di RAM. Sulla Intel HD 630 di IC8TEM la stessa cascata su GPU
// resta piatta (248 MB in uso, 396 impegnata per 6 minuti con decodifiche): dipende dal driver della scheda, non dal
// disegno. Questa guardia non cerca la causa; con la GPU accesa (campioni ogni 10 s) guarda la VELOCITA' della crescita,
// non il totale, cosi' le sessioni lunghe con crescite lente e giuste non la fanno scattare:
//  - crescita: la memoria impegnata e' salita di almeno kGrowMB rispetto al minimo degli ultimi kWindowMs e ci resta
//    per kHoldMs (i picchi di pochi secondi non contano). Le crescite giuste del programma restano sotto: aggiornamento
//    completo di CALL3 (picco ~150 MB per pochi secondi, +80 MB che restano), verifica di CALL3 (picco 125-165 MB),
//    database della fase tardiva (~11 MB), storico dei pannelli (decine di MB in ore);
//  - prova al rilascio: se il cane da guardia della RAM spegne la GPU (pause) e nei kDropWaitMs seguenti la memoria
//    impegnata scende di almeno kDropMB, quella memoria la teneva la cascata su GPU (il driver OpenGL ne costa 30-75 MB).
//    Serve sui PC con poca RAM libera, dove il cane da guardia arriva prima della crescita, e per le perdite piu' lente
//    di 25 MB al minuto, che la crescita non vede: quelle si fermano solo quando la RAM libera del PC scende sotto 500 MB.
//    Limite: un lavoro grosso del programma che finisce nei 40 s dopo lo spegnimento (import di un log molto grande)
//    sembrerebbe una perdita; costa al piu' la cascata alla CPU per la sessione e, in «Auto», per 7 giorni.
// Con la perdita di IK0LYL scatta dopo 230 s, con +400 MB invece di +5 GB. Prova: test_nbm_gpu_leak_guard;
// in --test-mode NBM_TEST_GPU_LEAK simula la perdita (MainWindow::nbmRamWatchdog).
#ifndef NBM_GPU_LEAK_GUARD_HPP
#define NBM_GPU_LEAK_GUARD_HPP

#include <QDate>
#include <QString>
#include <QtGlobal>
#include <deque>
#include <utility>

namespace nbm
{
  class GpuLeakGuard
  {
  public:
    static constexpr qint64 kSettleMs = 60000;     // dopo l'accensione il driver prepara le sue strutture: non si guarda
    static constexpr qint64 kWindowMs = 600000;    // la crescita si misura sugli ultimi 10 minuti
    static constexpr double kGrowMB = 250.;        // cioe' almeno 25 MB al minuto (1,5 GB l'ora)
    static constexpr qint64 kHoldMs = 60000;       // e deve restare per almeno 60 s di fila
    static constexpr double kDropMB = 300.;        // calo dopo lo spegnimento della GPU che prova la perdita
    static constexpr qint64 kDropWaitMs = 40000;

    // cascata passata alla GPU: si riparte da capo (anche dopo una pausa)
    void start (qint64 nowMs) {state_ = On; t0_ = nowMs; hist_.clear (); aboveSince_ = -1; grownMB_ = 0.; released_ = false;}
    // cascata alla CPU per altri motivi (scelta, avvio, scatto): non si guarda piu'
    void stop () {state_ = Off; hist_.clear ();}
    // cascata alla CPU per poca RAM libera: si guarda se la memoria scende (prova al rilascio). commitMB va letto PRIMA
    // di distruggere la vista OpenGL; per sicurezza vale il piu' alto fra quello e l'ultimo campione (al piu' 10 s fa)
    void pause (qint64 nowMs, double commitMB)
    {
      if (state_ != On) return;
      if (!hist_.empty () && hist_.back ().second > commitMB) commitMB = hist_.back ().second;
      state_ = commitMB >= 0. ? Paused : Off;
      pauseAt_ = nowMs;
      pauseMB_ = commitMB;
      hist_.clear ();
    }
    bool running () const {return state_ == On;}
    bool watching () const {return state_ != Off;}

    // un campione della memoria impegnata del programma (MB; < 0 = non nota). true = la memoria la prende la cascata
    // su GPU: va passata alla CPU. Dopo un true la guardia si ferma (start per ripartire).
    bool sample (qint64 nowMs, double commitMB)
    {
      if (state_ == Off || commitMB < 0.) return false;
      if (state_ == Paused)
        {
          if (nowMs - pauseAt_ > kDropWaitMs) {state_ = Off; return false;}
          if (commitMB > pauseMB_ - kDropMB) return false;
          grownMB_ = pauseMB_ - commitMB;
          released_ = true;
          state_ = Off;
          return true;
        }
      if (nowMs - t0_ < kSettleMs) return false;
      hist_.emplace_back (nowMs, commitMB);
      while (!hist_.empty () && nowMs - hist_.front ().first > kWindowMs) hist_.pop_front ();
      double lo = commitMB;
      for (auto const& h : hist_) if (h.second < lo) lo = h.second;
      if (commitMB < lo + kGrowMB) {aboveSince_ = -1; return false;}
      if (aboveSince_ < 0) aboveSince_ = nowMs;
      if (nowMs - aboveSince_ < kHoldMs) return false;
      grownMB_ = commitMB - lo;
      state_ = Off;
      return true;
    }
    // dopo un true: MB cresciuti nella finestra (o scesi dopo lo spegnimento) e se e' stata la prova al rilascio
    double grownMB () const {return grownMB_;}
    bool byRelease () const {return released_;}

  private:
    enum State {Off, On, Paused};
    State state_ {Off};
    qint64 t0_ {0};
    std::deque<std::pair<qint64, double>> hist_;
    qint64 aboveSince_ {-1};
    qint64 pauseAt_ {-1};
    double pauseMB_ {-1.};
    double grownMB_ {0.};
    bool released_ {false};
  };

  // IC8TEM-Claude (18/12, voce 481, IC8TEM: la scheda resta sul processore per 7 giorni, non 30): ricordo della scheda
  // che perdeva memoria, in «Auto». Valore di NBM/GpuLeakCard: «scheda|aaaa-mm-gg». Dopo 7 giorni si riprova la GPU
  // (un driver nuovo puo' averla corretta); un'altra scheda o una data rotta non contano.
  constexpr int kLeakMemoDays = 7;
  inline bool gpuLeakMemoActive (QString const& memo, QString const& card, QDate const& today)
  {
    auto const bar = memo.lastIndexOf ('|');
    if (bar <= 0 || memo.left (bar) != card) return false;
    auto const day = QDate::fromString (memo.mid (bar + 1), Qt::ISODate);
    if (!day.isValid ()) return false;
    auto const age = day.daysTo (today);
    return age >= 0 && age < kLeakMemoDays;
  }
}

#endif
