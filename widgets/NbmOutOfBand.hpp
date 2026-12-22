// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_OUT_OF_BAND_HPP_
#define NBM_OUT_OF_BAND_HPP_
// IC8TEM-Claude (22/12, voce 511, decisione di IC8TEM del 18/12 sera): con la Multi Answer o la Caccia W&P+ accese la
// radio finisce su una frequenza fuori da tutte le bande (per esempio 14,400 MHz) e ci resta. Prima quelle letture erano
// ignorate (voce 499) e NBMODES continuava a chiamare fuori banda. Ora dopo 10 s ferma TX, MA e Caccia, con un avviso.
// Non fermano niente:
//  - i passaggi veloci sul bordo: se prima dei 10 s la radio torna su una banda il conto ricomincia (una banda nuova la
//    tratta la voce 499, nbm::ma::BandKnobGuard);
//  - una lettura isolata sbagliata: servono 10 s, una ricezione di fila abbastanza lunga da rileggere la radio
//    (widgets/NbmCatConfirm.hpp; una TX di 12,6 s cominciata subito dopo la lettura strana non basta) E una seconda
//    lettura ancora fuori: con il CAT che si blocca subito dopo non si ferma. TCI e OmniRig dicono la frequenza solo
//    quando cambia: li' basta il tempo;
//  - frequenza non nota (0), cambio di frequenza ancora in corso, coppia crossband accesa (ha il suo controllo, B2);
//  - radio con transverter di cui NBMODES non ha ancora l'offset: la frequenza letta, con un offset delle Impostazioni,
//    cade nella sua banda.
// La TX dello split e del «Fake It» non c'entra: si guarda la frequenza di ricezione.
// Decisione pura, provata da tests/unit/common/test_nbm_out_of_band.cpp.
#include <QString>
#include <QList>
#include <QPair>

#include "widgets/NbmCatConfirm.hpp"

namespace nbm
{
  namespace oob
  {
    using Offsets = QList<QPair<QString, qint64>>;   // banda e offset del transverter in Hz (Impostazioni, Frequenze)

    // vero = frequenza di ricezione nota e fuori da tutte le bande. bandOf (Hz) = nome della banda, vuoto se nessuna
    template <typename BandOf>
    bool outside (quint64 rx, bool settled, bool crossband, Offsets const& offsets, BandOf const& bandOf)
    {
      if (!rx || !settled || crossband || !bandOf (rx).isEmpty ()) return false;
      for (auto const& o : offsets)
        {
          // radio = banda + offset, quindi banda = radio - offset
          auto const f = qint64 (rx) - o.second;
          if (!o.second || f <= 0) continue;
          auto const band = bandOf (quint64 (f));
          // senza una riga QO-100 vale quella dei 3cm (StationList::offset)
          if (band == o.first || (band == QLatin1String ("QO-100") && o.first == QLatin1String ("3cm"))) return false;
        }
      return true;
    }

    class Guard
    {
    public:
      static constexpr qint64 kStopMs = 10000;
      enum class Act {Nothing, Wait, Stop};

      // a ogni lettura della radio e poi una volta al secondo finche' dice Wait. active = MA o Caccia accese col CAT in
      // linea; outside = fuori da tutte le bande; readings = letture della frequenza arrivate finora; changesOnly = la
      // radio la dice solo quando cambia
      Act check (qint64 now, bool active, bool outside, bool tx, quint64 readings, bool changesOnly)
      {
        if (!active || !outside)
          {
            waiting_ = false;
            return Act::Nothing;
          }
        if (!waiting_)
          {
            waiting_ = true;
            rxEnough_ = false;
            first_ = readings;
            elapsed_.start (now, tx);
            return Act::Wait;
          }
        elapsed_.tick (now, tx);
        if (elapsed_.rx () >= catconfirm::kNeedMs) rxEnough_ = true;
        if (elapsed_.total () < kStopMs || !rxEnough_ || (readings == first_ && !changesOnly)) return Act::Wait;
        waiting_ = false;
        return Act::Stop;
      }

    private:
      catconfirm::Elapsed elapsed_;
      bool waiting_ {false};
      bool rxEnough_ {false};
      quint64 first_ {0};
    };
  }
}
#endif
