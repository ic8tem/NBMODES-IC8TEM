// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: notifiche «nuovo» come la scheda Notifications di JTDX (richiesta IC8TEM 30/11 notte):
// per ogni categoria «per banda», «per modo» e «bip». I colori restano nel DecodeHighlightingModel.
#ifndef NBM_NOTIFY_HPP
#define NBM_NOTIFY_HPP

#include <array>

namespace nbm
{
  enum NotifyCat {NotifyCQZone, NotifyITUZone, NotifyDXCC, NotifyState, NotifyGrid, NotifyPrefix, NotifyCall, NotifyCount};

  struct NotifyRules
  {
    std::array<bool, NotifyCount> perMode {};
    std::array<bool, NotifyCount> beep {};
    bool beepMyCall {false};
    bool beepFirstDecode {false};
    // IC8TEM-Claude (9/12, voce 34): notifica del desktop (senza suono) per un DXCC mai lavorato (ATNO) e per un
    // DXCC nuovo sulla banda; spente di serie (widgets/NbmDxccAlert.*)
    bool desktopAtno {false};
    bool desktopNewBand {false};
    // IC8TEM-Claude (11/12, voce 34 seguito): gli stessi avvisi su Telegram (widgets/NbmTelegram.*), spenti di serie;
    // valgono solo con Telegram acceso e configurato (NBM/Telegram/On, token e chat ID nel portachiavi)
    bool telegramAtno {false};
    bool telegramNewBand {false};
  };

  inline NotifyRules& notifyRules ()
  {
    static NotifyRules rules;
    return rules;
  }
}

#endif
