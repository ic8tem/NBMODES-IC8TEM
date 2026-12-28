// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 810, IC8TEM: «non tollero un comportamento del genere, ho bisogno di una routine che eventualmente
// blocchi questo comportamento, apra un popup di segnalazione dell'accaduto e provveda alla segnalazione - insomma un paracadute
// ulteriore»; registro di IK0NHT, 22:23-22:31): la radio che si sposta da sola. Qui solo la decisione, senza finestre ne' radio
// (prova: test_nbm_radio_guard, col registro vero); chi ferma, avvisa e segnala e' widgets/mainwindow_v810.cpp.
// Le frequenze sono quelle vere della radio (senza transverter ne' correzioni). Mai toccare la manopola dell'operatore: si interviene
// solo su quello che una mano non puo' fare.
#ifndef NBM_RADIO_GUARD_HPP
#define NBM_RADIO_GUARD_HPP

#include <QtGlobal>

#include <algorithm>
#include <deque>

namespace nbm
{
  class RadioGuard
  {
  public:
    enum class Kind
    {
      None,
      SdrMoved,   // la radio e' andata dove NBMODES aveva mandato l'SDR: colpa nostra, si blocca al primo colpo
      Alone       // si sposta da sola e non si sa perche' (un altro programma, la radio): si ferma la TX e si avvisa
    };
    struct Event
    {
      Kind kind {Kind::None};
      qint64 from {0};
      qint64 to {0};
      explicit operator bool () const {return kind != Kind::None;}
    };

    static constexpr qint64 kSameHz = 50;          // stessa frequenza (passo e arrotondamenti della radio)
    static constexpr qint64 kAskedHz = 200;        // una frequenza chiesta, con la correzione in ppm
    static constexpr qint64 kJumpHz = 3000;
    static constexpr qint64 kSdrMs = 15000;        // la DLL puo' ubbidire in ritardo
    static constexpr qint64 kKnobMs = 3000;        // manopola in movimento
    static constexpr qint64 kAfterTxMs = 5000;     // la radio puo' dire ancora la frequenza di TX
    static constexpr qint64 kLeaveMs = 5000;       // via da sola entro 5 s dal comando
    static constexpr qint64 kLeaveWindowMs = 180000;
    static constexpr int kLeaves = 3;
    static constexpr qint64 kBounceHz = 100000;    // rimbalzo da una banda all'altra
    static constexpr qint64 kBounceMs = 30000;
    static constexpr int kBounces = 6;         // due colpi avanti e indietro col tasto A/B li fa anche una mano

    // NBMODES ha mandato alla radio questa frequenza di ricezione (banda, Doppler...)
    void commanded (qint64 now, qint64 hz)
    {
      if (hz <= 0) return;
      asked_.push_back ({now, hz});
      while (asked_.size () > 2 && (asked_.size () > 64 || now - asked_.front ().ms > 30000)) asked_.pop_front ();
      left_ = false;
    }

    // e questa di trasmissione, con la ricezione su rx. Lo split la rimanda dietro a ogni lettura, a pochi kHz: fuori dalla TX
    // vale solo se e' un'altra banda (satelliti, crossband), se no ogni fuga sembrerebbe chiesta da noi
    void commandedTx (qint64 now, qint64 hz, qint64 rx)
    {
      if (hz <= 0) return;
      askedTx_.push_back ({now, hz, std::llabs (hz - rx) >= kBounceHz});
      while (askedTx_.size () > 2 && (askedTx_.size () > 64 || now - askedTx_.front ().ms > 30000)) askedTx_.pop_front ();
    }

    // NBMODES ha chiesto questo centro al ricevitore SDR, che non dovrebbe muovere la radio
    void sdrAsked (qint64 now, qint64 hz)
    {
      if (hz <= 0 || (last_ && std::llabs (hz - last_) <= kAskedHz)) return;   // la radio e' gia' li': non dice niente
      sdr_.push_back ({now, hz});
      while (sdr_.size () > 32 || (!sdr_.empty () && now - sdr_.front ().ms > kSdrMs)) sdr_.pop_front ();
    }

    // radio chiusa o scollegata: la prossima lettura non si confronta con quella di prima
    void offline ()
    {
      last_ = 0;
      leaves_.clear ();
      bounces_.clear ();
    }

    // frequenza letta dalla radio. tx: in trasmissione le letture dello split non contano per le regole incerte
    Event reading (qint64 now, qint64 hz, bool tx)
    {
      if (hz <= 0) return {};
      if (tx) txMs_ = now;
      bool const nearTx = tx || (txMs_ && now - txMs_ <= kAfterTxMs);
      qint64 const before = last_;
      last_ = hz;
      if (!before || std::llabs (hz - before) <= kSameHz) return {};
      // chiesta da noi, anche se la radio ci arriva tardi o dice ancora quella di un momento prima
      for (auto const& a : asked_) if (std::llabs (hz - a.hz) <= kAskedHz) return {};
      for (auto const& a : askedTx_) if ((nearTx || a.apart) && std::llabs (hz - a.hz) <= kAskedHz) return {};

      Event e {Kind::None, before, hz};
      for (auto const& s : sdr_)
        if (now - s.ms <= kSdrMs && std::llabs (hz - s.hz) <= kSameHz && std::llabs (hz - before) >= kJumpHz
            && (!knobMs_ || now - knobMs_ > kKnobMs))   // la manopola puo' passare proprio di li'
          {
            e.kind = Kind::SdrMoved;
            leaves_.clear ();
            bounces_.clear ();
            return e;
          }
      knobMs_ = now;
      if (tx) return {};

      // tre comandi, tre volte via con lo stesso identico salto: una mano non ci riesce
      if (!asked_.empty () && !left_)
        {
          left_ = true;
          auto const& a = asked_.back ();
          qint64 const off = hz - a.hz;
          if (std::llabs (before - a.hz) <= kAskedHz && now - a.ms <= kLeaveMs && std::llabs (off) >= kJumpHz)
            leaves_.push_back ({now, off});
        }
      while (!leaves_.empty () && now - leaves_.front ().ms > kLeaveWindowMs) leaves_.pop_front ();
      if (!leaves_.empty ()
          && std::count_if (leaves_.begin (), leaves_.end (), [this] (Mark const& m) {
                 return std::llabs (m.hz - leaves_.back ().hz) <= kSameHz;
               }) >= kLeaves)
        return alone (e);

      // avanti e indietro fra due bande, a direzioni alterne
      qint64 const step = hz - before;
      if (std::llabs (step) < kBounceHz || (!bounces_.empty () && (bounces_.back ().hz > 0) == (step > 0))) bounces_.clear ();
      if (std::llabs (step) >= kBounceHz) bounces_.push_back ({now, step});
      while (!bounces_.empty () && now - bounces_.front ().ms > kBounceMs) bounces_.pop_front ();
      if (int (bounces_.size ()) >= kBounces) return alone (e);
      return {};
    }

  private:
    struct Mark {qint64 ms; qint64 hz;};
    struct TxMark {qint64 ms; qint64 hz; bool apart;};

    Event alone (Event e)
    {
      e.kind = Kind::Alone;
      leaves_.clear ();
      bounces_.clear ();
      return e;
    }

    std::deque<Mark> asked_, sdr_, leaves_, bounces_;
    std::deque<TxMark> askedTx_;
    qint64 last_ {0};
    qint64 txMs_ {0};
    qint64 knobMs_ {0};
    bool left_ {true};     // gia' andata via dopo l'ultimo comando
  };
}

#endif
