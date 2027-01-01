// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 926, IC8TEM: «Sì, nella 1.19»): lato NBMODES del guardiano del PTT (nbm-ptt-guard.exe).
#ifndef NBM_PTT_GUARD_HPP
#define NBM_PTT_GUARD_HPP

#include <memory>

#include <QString>

#include "Transceiver/NbmPttGuardPlan.hpp"

namespace nbm
{
  namespace pttguard
  {
    // chiave della radio, uguale per tutte le copie di NBMODES che la aprono con gli stessi dati; vuota = nessuna radio.
    // Seriale e TCI come il blocco della voce 485; in rete il nome della radio e l'indirizzo
    QString radioKey (QString const& rigName, bool tci, QString const& tciAddress, bool serialCat, QString const& serialPort,
                      bool network, QString const& networkAddress);

    // guardiano vero, solo Windows; altrove nullo. Vive nel thread della radio; si distrugge dopo che quel thread e' finito:
    // e' la chiusura normale, e il guardiano finisce senza toccare la radio.
    // exe: vuoto = nbm-ptt-guard.exe accanto a nbmodes.exe; log: vuoto = NBMODES-ptt-guard.log nella cartella dei dati
    std::unique_ptr<Keeper> makeKeeper (QString const& exe = QString {}, QString const& log = QString {});
  }
}

#endif
