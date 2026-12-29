// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_HOUND_FREQ_HPP_
#define NBM_HOUND_FREQ_HPP_

// IC8TEM-Claude (29/12, voce 817, IC8TEM: «nella 1.18 inserisci un popup per avviso hound o superhound sulla freq di chiamata»):
// quando avvisare. Accendere l'Hound in FT8 non sposta la radio (ModeEntry::policyFor): chi lo accende su 14,074 ci resta, e li'
// in HF e in 6 m un Fox di WSJT-X non trasmette (FoxGuardBands: a meno di 3 kHz dalla frequenza di chiamata si ferma).
// Qui solo le decisioni (prova: test_nbm_hound_freq); il popup e' in widgets/mainwindow_v817.cpp.

#include <QPoint>
#include <QRect>
#include <QSize>
#include <QVector>

namespace nbm
{
  namespace houndfreq
  {
    constexpr qint64 tolerance {3000};   // Hz, la stessa di FoxGuardBands: piu' lontano un Fox puo' stare
    constexpr qint64 settleMs {2000};    // radio ferma da tanto: girando la manopola attraverso 14,074 non si avvisa

    // la frequenza di chiamata su cui sta la radio, 0 se nessuna
    inline qint64 callingAt (qint64 dial, QVector<qint64> const& calling)
    {
      for (auto f : calling) if (dial > 0 && qAbs (dial - f) < tolerance) return f;
      return 0;
    }

    // la frequenza per DXpedition della stessa banda, 0 se non ce n'e' una: quelle col commento «DXpedition» in
    // models/FrequencyList.cpp (il commento non e' un dato; la prova controlla che ci siano ancora)
    inline qint64 dxpeditionFor (qint64 calling)
    {
      static constexpr struct {qint64 calling, dxpedition;} pairs[] {
        {3573000, 3567000}, {7074000, 7056000}, {10136000, 10131000}, {14074000, 14090000},
        {18100000, 18095000}, {21074000, 21091000}, {24915000, 24911000}, {28074000, 28091000}};
      for (auto const& p : pairs) if (p.calling == calling) return p.dxpedition;
      return 0;
    }

    // dove aprire il popup: al centro della finestra, ma mai sopra «avoid» (Halt TX) se nello schermo c'e' posto altrove
    inline QPoint place (QRect const& window, QRect const& screen, QSize const& box, QRect const& avoid)
    {
      auto inside = [&] (QPoint p) {
          return QPoint {qMax (screen.left (), qMin (p.x (), screen.right () + 1 - box.width ())),
                         qMax (screen.top (), qMin (p.y (), screen.bottom () + 1 - box.height ()))};
        };
      QPoint const centre = inside (window.center () - QPoint {box.width () / 2, box.height () / 2});
      if (avoid.isEmpty ()) return centre;
      int const gap {8};
      for (auto const& p : {centre,
                            QPoint {centre.x (), avoid.top () - gap - box.height ()}, QPoint {centre.x (), avoid.bottom () + 1 + gap},
                            QPoint {avoid.left () - gap - box.width (), centre.y ()}, QPoint {avoid.right () + 1 + gap, centre.y ()}})
        if (!QRect {inside (p), box}.intersects (avoid)) return inside (p);
      return centre;
    }

    struct State
    {
      bool hound {false};       // Hound o SuperHound acceso, in FT8
      bool enabled {true};      // «Non avvisare più» non segnato
      bool dialKnown {false};   // la radio e' davvero li': nessun cambio in attesa di conferma, CAT che risponde
      bool busy {false};        // in trasmissione, o con un'altra finestra o un menu aperti: si aspetta
      qint64 dial {0};
    };

    // Una volta al secondo. Un avviso per ogni ingresso: la stessa frequenza vale finche' non si spegne l'Hound o non ci si sposta
    class Watch
    {
    public:
      enum class Action {None, Open, Close};

      Action step (qint64 now, State const& s, QVector<qint64> const& calling)
      {
        if (!s.dialKnown || s.dial != dial_)
          {
            dial_ = s.dial;
            since_ = now;
          }
        // a Hound acceso si aspetta che la radio sia ferma; spento, la situazione e' finita comunque
        if (s.hound && (!s.dialKnown || now - since_ < settleMs)) return Action::None;
        qint64 const where = s.hound ? callingAt (s.dial, calling) : 0;
        if (seen_ && where != seen_)
          {
            seen_ = 0;
            if (open_)
              {
                open_ = false;
                return Action::Close;
              }
          }
        if (!where || seen_ || !s.enabled || s.busy) return Action::None;
        seen_ = where;
        open_ = true;
        return Action::Open;
      }

      // l'Hound si accende perche' un Fox si sente proprio li' (Hound automatico, doppio clic su un SuperFox): l'avviso sarebbe
      // falso. Vale come gia' dato per questa frequenza; su un'altra si avvisa
      void foxHere (qint64 dial, QVector<qint64> const& calling) {seen_ = callingAt (dial, calling);}

      qint64 calling () const {return seen_;}

    private:
      qint64 dial_ {-1};
      qint64 since_ {0};
      qint64 seen_ {0};     // la frequenza di chiamata per cui si e' gia' avvisato
      bool open_ {false};   // per quella si e' aperto il popup
    };
  }
}

#endif
