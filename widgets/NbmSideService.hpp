// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 807; IK0LYL, 1.16.0: fascia rossa «Rete: DM4X: chiuso dal server…» e «Cos'è la rete DMAX»):
// avvisi di un servizio di rete secondario che si ricollega da solo (DM4X). La riga Rete del riquadro Stato c'e' sempre
// mentre e' fermo; qui si decide solo quando scrivere anche l'avviso breve e se e' un'informazione o un problema (rosso).
// Senza rete ne' timer: si prova con test_nbm_cluster_retry.
#ifndef NBM_SIDE_SERVICE_HPP
#define NBM_SIDE_SERVICE_HPP

#include <QtGlobal>

namespace nbm
{
  class SideService final
  {
  public:
    enum class Notice {None, Info, Problem};
    static int constexpr kTellAfter = 2;                  // una caduta breve (torna al primo tentativo) non fa avvisi
    static qint64 constexpr kQuietMs = 60 * 60 * 1000;    // lo stesso avviso al massimo una volta l'ora

    // un tentativo fallito o un collegamento finito. needsOperator: da solo non si risolve (nominativo usato da un altro programma)
    Notice failed (bool needsOperator, qint64 nowMs)
    {
      ++failures_;
      if (needsOperator) return tell (problem_, nowMs) ? Notice::Problem : Notice::None;
      return failures_ >= kTellAfter && tell (info_, nowMs) ? Notice::Info : Notice::None;
    }
    void healthy () {failures_ = 0; info_.told = problem_.told = false;}
    bool firstFailure () const {return failures_ == 1;}

  private:
    struct Told
    {
      bool told {false};     // in questo guasto
      bool ever {false};
      qint64 atMs {0};
    };
    static bool tell (Told & t, qint64 nowMs)
    {
      if (t.told || (t.ever && nowMs - t.atMs < kQuietMs)) return false;
      t = {true, true, nowMs};
      return true;
    }
    int failures_ {0};
    Told info_;
    Told problem_;
  };
}

#endif
