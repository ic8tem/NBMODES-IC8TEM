// IC8TEM-Claude (23/12, voce 726, da WSJT-X 8f09a3807, beta 14): sotto-banda WSPR dei 30 m, regola unica per tutti i
// modi. JTTY non guarda m_bTxTime: prima vedeva l'avviso ma trasmetteva lo stesso.
#ifndef NBM_WSPR_GUARD_HPP__
#define NBM_WSPR_GUARD_HPP__

#include <QString>
#include <QtGlobal>

namespace nbm
{
  // onAirHz: frequenza in aria (radio + tono audio)
  inline bool wsprGuard30m (QString const& mode, quint64 onAirHz)
  {
    return onAirHz > 10139900u && onAirHz < 10140320u
      && mode != QLatin1String ("WSPR") && mode != QLatin1String ("FST4W");
  }
}

#endif
