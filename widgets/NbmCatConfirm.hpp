// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_CAT_CONFIRM_HPP_
#define NBM_CAT_CONFIRM_HPP_
// IC8TEM-Claude (22/12, voci 510 e 511): una lettura sbagliata del CAT non deve mai fermare un QSO buono. Il
// modo arriva solo quando cambia: una lettura strana vale quindi solo se la radio ha avuto il tempo di essere riletta e
// non ha detto altro. In trasmissione la radio non si rilegge: conta solo la ricezione, senza interruzioni.
// Provata da test_nbm_rig_mode_fix e test_nbm_out_of_band.
#include <QtGlobal>

namespace nbm
{
  namespace catconfirm
  {
    // ricezione di fila che basta per una nuova lettura: NBMODES legge sempre ogni mezzo secondo
    // (PollingTransceiver::do_post_start, qualunque sia l'intervallo delle Impostazioni); largo per le radio lente
    constexpr qint64 kNeedMs = 3000;

    // tempo passato da una lettura strana. Ogni passo conta al massimo kMaxStepMs: finestra ferma, PC sospeso od
    // orologio corretto non fanno sembrare vecchia una lettura appena arrivata
    class Elapsed
    {
    public:
      static constexpr qint64 kMaxStepMs = 1500;

      void start (qint64 now, bool tx) {last_ = now; lastTx_ = tx; total_ = rx_ = 0;}

      void tick (qint64 now, bool tx)
      {
        auto const step = qBound<qint64> (0, now - last_, kMaxStepMs);
        total_ += step;
        rx_ = tx || lastTx_ ? 0 : rx_ + step;
        last_ = now;
        lastTx_ = tx;
      }

      qint64 total () const {return total_;}
      qint64 rx () const {return rx_;}         // ricezione di fila fino ad adesso

    private:
      qint64 last_ {0};
      qint64 total_ {0};
      qint64 rx_ {0};
      bool lastTx_ {false};
    };
  }
}
#endif
