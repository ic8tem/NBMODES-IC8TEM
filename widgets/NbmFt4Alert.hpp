// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 748, IC8TEM: «Avvisa, cambio con un clic»): un DX che interessa sentito in FT4 mentre si e' in
// FT8. Una riga sopra le decodifiche lo dice in ogni vista; un clic cambia insieme frequenza e modo. Mai la TX: «Abilita TX»
// non si accende mai da qui. I DX arrivano dall'ascolto a banda larga (SDR) e dal DX cluster.
// Qui solo le regole, senza finestra (tests/unit/common/test_nbm_ft4_alert.cpp); il resto in widgets/mainwindow_v748.cpp.
// Che cosa interessa lo decide gia' la scheda «Segnalazioni DX» (NbmDxAlertLogic.hpp): qui si toglie il solo «modo nuovo»,
// perche' chi lavora poco in FT4 avrebbe un avviso per ogni paese.
#ifndef NBM_FT4_ALERT_HPP
#define NBM_FT4_ALERT_HPP

#include <cmath>

#include <QHash>
#include <QList>
#include <QString>

#include "widgets/NbmDxAlertLogic.hpp"

namespace nbm
{
  namespace ft4alert
  {
    constexpr qint64 kDecodeMs = 5 * 60000;     // sentito dall'SDR: vale 5 minuti dall'ultimo ascolto
    constexpr qint64 kClusterMs = 10 * 60000;   // spot del cluster: 10 minuti dall'ora dello spot
    constexpr qint64 kQuietMs = 30 * 60000;     // tolto col tasto destro, o gia' preso: non torna per mezz'ora
    constexpr int kMax {40};

    inline bool interesting (int flags) {return (flags & ~dx::NewMode) != 0;}

    struct Dx
    {
      QString call, country, grid, band;
      QString spotter;          // vuoto = sentito dall'ascolto a banda larga
      double dialHz {0};
      int audio {0};            // 0 = non si sa
      int flags {0};
      qint64 atMs {0};
      QString key () const {return call + '|' + band;}
      bool fresh (qint64 now) const {return now - atMs <= (spotter.isEmpty () ? kDecodeMs : kClusterMs);}
    };

    // Un cluster da' la frequenza vera (14081,2 kHz), alla radio serve la dial (14080) e la nota (1200). dials = frequenze di
    // lavoro FT4; fuori da tutte si va sulla frequenza dello spot, senza nota
    inline void splitRf (double rfHz, QList<double> const& dials, double& dialHz, int& audio)
    {
      dialHz = rfHz;
      audio = 0;
      double best = 3000.;
      for (double d : dials)
        if (rfHz - d >= 0. && rfHz - d < best)
          {
            best = rfHz - d;
            dialHz = d;
          }
      if (dialHz != rfHz) audio = qRound (rfHz - dialHz);
      if (audio < 200) audio = 0;   // sotto i 200 Hz la nota non e' buona: resta quella di prima
    }

    // IC8TEM-Claude (24/12, voce 766): come splitRf, ma il DX resta udibile anche fuori dalle frequenze di lavoro (spedizioni,
    // frequenze a voce). Li' non si sa se lo spot dice il segnale o la dial:
    //  - a kHz tondo (14095,0) e' quasi sempre la dial annunciata: si va proprio li', nota com'era, come si e' sempre fatto;
    //  - se no e' il segnale. Se la dial di adesso (nowHz) lo fa gia' sentire la radio non si muove; se no dial al kHz sotto,
    //    con la nota fra 300 e 1299 Hz. A mezzo kHz (14090,5) la nota e' 500: se era una dial il DX si sente lo stesso
    inline void spotDial (double rfHz, QList<double> const& dials, double nowHz, double& dialHz, int& audio)
    {
      splitRf (rfHz, dials, dialHz, audio);
      if (dialHz != rfHz || dials.contains (rfHz)) return;
      double const over = rfHz - std::floor (rfHz / 1000.) * 1000.;
      if (over < 1. || over > 999.) return;
      if (rfHz - nowHz >= 200. && rfHz - nowHz <= 2700.) dialHz = nowHz;
      else dialHz = rfHz - over - (over < 300. ? 1000. : 0.);
      audio = qRound (rfHz - dialHz);
    }

    // IC8TEM-Claude (24/12, voce 765): uno spot preso dall'operatore (tabella del cluster, POTA, Telnet). Fra FT8 e FT4 si
    // cambia anche il modo; con un altro modo si va solo sulla frequenza e la TX non si accende: partirebbe nel modo sbagliato
    enum class Take {SameMode, ChangeMode, FrequencyOnly};
    inline Take take (QString const& spotMode, QString const& mode)
    {
      // FSK441 e' una pillola di MSK144: il modo del programma resta MSK144
      if (spotMode == mode || (spotMode == QLatin1String ("FSK441") && mode == QLatin1String ("MSK144"))) return Take::SameMode;
      auto const ft = [] (QString const& m) {return m == QLatin1String ("FT8") || m == QLatin1String ("FT4");};
      return ft (spotMode) && ft (mode) ? Take::ChangeMode : Take::FrequencyOnly;
    }

    // Quando la riga si puo' vedere: solo in FT8, mai in Fox/Hound (il modo non si cambia) ne' con la radio di un altro
    // NBMODES o la riga di un satellite
    struct Place {QString mode; bool foxHound {false}, listenOnly {false}, satellite {false}, on {true};};
    inline bool canShow (Place const& p)
    {
      return p.on && p.mode == QLatin1String ("FT8") && !p.foxHound && !p.listenOnly && !p.satellite;
    }

    // Il clic. A meta' QSO non si cambia niente: prima si finisce. Col Tune o un messaggio in aria decide nbmSpotQsy (voce
    // 459): niente col Tune, a fine periodo con un messaggio in aria
    enum class Click {Go, InQso, Gone};
    struct Qso {bool pastCall {false}; bool txOn {false}; bool hasDx {false}; bool multiAnswer {false};};
    inline bool inQso (Qso const& q) {return q.txOn && ((q.pastCall && q.hasDx) || q.multiAnswer);}
    inline Click click (bool shown, bool placeOk, Qso const& q)
    {
      if (!shown || !placeOk) return Click::Gone;
      return inQso (q) ? Click::InQso : Click::Go;
    }

    class Watch
    {
    public:
      void offer (Dx const& d, qint64 now)
      {
        if (d.call.isEmpty () || d.band.isEmpty () || !interesting (d.flags) || !d.fresh (now)) return;
        if (now < quiet_.value (d.key (), 0)) return;
        for (auto& o : list_)
          if (o.key () == d.key ())
            {
              // quello sentito qui vale piu' di uno spot; fra uguali il piu' recente
              if (o.fresh (now) && o.spotter.isEmpty () && !d.spotter.isEmpty ()) return;
              if (d.atMs >= o.atMs || (d.spotter.isEmpty () && !o.spotter.isEmpty ())) o = d;
              return;
            }
        list_ << d;
        if (list_.size () > kMax) list_.removeAt (worst (now));
      }

      // Il DX della riga. Resta fermo finche' vale: cambia da solo solo per uno piu' importante, e mai col mouse sopra
      // (hold), se no il clic prenderebbe un altro DX
      Dx const * pick (qint64 now, bool hold)
      {
        int const at = indexOf (shown_);
        if (hold && at >= 0) return &list_.at (at);
        for (int i = list_.size () - 1; i >= 0; --i)
          if (!list_.at (i).fresh (now)) list_.removeAt (i);
        int best = indexOf (shown_);
        for (int i = 0; i < list_.size (); ++i)
          if (best < 0 || dx::rank (list_.at (i).flags) > dx::rank (list_.at (best).flags)) best = i;
        shown_ = best < 0 ? QString {} : list_.at (best).key ();
        return best < 0 ? nullptr : &list_.at (best);
      }

      Dx const * shown () const {int const at = indexOf (shown_); return at < 0 ? nullptr : &list_.at (at);}
      int waiting () const {return list_.size ();}

      // tolto dall'operatore o preso col clic
      void quiet (QString const& key, qint64 now)
      {
        for (auto it = quiet_.begin (); it != quiet_.end ();) {if (it.value () <= now) it = quiet_.erase (it); else ++it;}
        quiet_.insert (key, now + kQuietMs);
        remove (key);
      }

      // dopo un QSO a log il DX puo' non interessare piu'
      void setFlags (QString const& key, int flags)
      {
        int const at = indexOf (key);
        if (at < 0) return;
        if (interesting (flags)) list_[at].flags = flags; else remove (key);
      }

      void clear () {list_.clear (); shown_.clear ();}

    private:
      void remove (QString const& key)
      {
        int const at = indexOf (key);
        if (at >= 0) list_.removeAt (at);
        if (shown_ == key) shown_.clear ();
      }
      int indexOf (QString const& key) const
      {
        for (int i = 0; i < list_.size (); ++i) if (list_.at (i).key () == key) return i;
        return -1;
      }
      int worst (qint64 now) const
      {
        int w = 0;
        auto const value = [&] (int i) {return !list_.at (i).fresh (now) ? -1 : list_.at (i).key () == shown_ ? 99 : dx::rank (list_.at (i).flags);};
        for (int i = 1; i < list_.size (); ++i)
          if (value (i) < value (w) || (value (i) == value (w) && list_.at (i).atMs < list_.at (w).atMs)) w = i;
        return w;
      }

      QList<Dx> list_;
      QString shown_;
      QHash<QString, qint64> quiet_;
    };
  }
}

#endif
