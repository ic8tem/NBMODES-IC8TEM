// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 428, richiesta di IZ0JNY, bozzetto docs/bozzetti/voce-428-stazione.html approvato da
// IC8TEM il 16/12): conti della finestra «Stazione», senza widget. Si prova in tests/unit/common/test_nbm_station_window.cpp.
// Potenza in milliwatt e ROS in centesimi, come Transceiver::TransceiverState; ALC in millesimi (0 = non letto).
#ifndef NBM_STATION_LOGIC_HPP
#define NBM_STATION_LOGIC_HPP

#include <QString>
#include <QtGlobal>

namespace nbm
{
  namespace stationwin   // non nbm::station: quello e' del Controllo della stazione (voce 211)
  {
    // azimut del percorso lungo
    inline int longPath (int az) {return az < 0 ? -1 : ((az % 360) + 180) % 360;}

    // fondo scala della barra della potenza: il primo gradino che contiene la potenza letta
    inline unsigned fullScaleW (unsigned watts)
    {
      for (unsigned s : {10u, 25u, 50u, 100u, 200u, 500u, 1000u, 1500u, 2000u}) if (watts <= s) return s;
      return 5000u;
    }

    inline int powerPercent (unsigned watts, unsigned fullScale)
    {
      if (!fullScale) return 0;
      return int (qMin (100u, watts * 100u / fullScale));
    }

    // ROS 1,0 -> 0 %, 3,0 o piu' -> 100 %; 0 = non letto
    inline int swrPercent (unsigned swr100)
    {
      if (swr100 <= 100) return 0;
      return int (qMin (100u, (swr100 - 100u) * 100u / 200u));
    }

    // stesse soglie dell'etichetta «SWR» della barra di stato (MainWindow::updateRigMeters)
    enum class Level {Ok, Warn, Bad};
    inline Level swrLevel (unsigned swr100) {return swr100 > 200 ? Level::Bad : swr100 > 150 ? Level::Warn : Level::Ok;}

    inline QString swrText (unsigned swr100)
    {
      if (!swr100) return QStringLiteral ("—");
      return QString::number (swr100 / 100., 'f', swr100 < 1000 ? 2 : 1);
    }

    inline QString wattText (unsigned milliwatts)
    {
      if (!milliwatts) return QStringLiteral ("—");
      return QString::number (qRound (milliwatts / 1000.)) + QStringLiteral (" W");
    }

    // ALC in millesimi: oltre il 60 % la radio comprime (stessa idea dell'avviso ALC, voce 224)
    inline int alcPercent (unsigned alc) {return int (qMin (100u, alc / 10u));}
    inline Level alcLevel (unsigned alc) {return alc > 800 ? Level::Bad : alc > 600 ? Level::Warn : Level::Ok;}
  }
}

#endif
