// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 604, IC8TEM: «i riscontri avuti da ik0lyl sono preoccupanti perché nbmodes non parte»):
// quando si legge la chiave API di Wavelog dal portachiavi del sistema (voce 203). Sul Mac e su Linux ogni lettura e' un
// processo («security», «secret-tool») che la finestra aspetta prima di comparire, fino a 10 s se il portachiavi e'
// bloccato; si faceva a ogni avvio, anche per chi Wavelog non l'ha mai configurato. La chiave serve solo insieme
// all'indirizzo (Network/Cloudlog.cpp): se manca si legge alla prima apertura delle Impostazioni, per la sua casella.
#ifndef NBM_WAVELOG_KEY_HPP
#define NBM_WAVELOG_KEY_HPP

#include <QString>

namespace nbm
{
  class WavelogKey
  {
  public:
    // vero: da leggere adesso, all'avvio
    bool atStart (QString const& url)
    {
      m_unread = url.trimmed ().isEmpty ();
      return !m_unread;
    }

    // vero: da leggere adesso, all'apertura delle Impostazioni (una volta sola)
    bool atSettings ()
    {
      bool const read = m_unread;
      m_unread = false;
      return read;
    }

  private:
    bool m_unread {false};
  };
}

#endif
