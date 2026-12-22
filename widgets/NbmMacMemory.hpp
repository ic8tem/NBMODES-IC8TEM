// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 551, IC8TEM: «sembra che più programmi aperti sul mac mandino in crisi nbmodes, e non va
// bene»; IK0LYL: «quando il Mac usa più memoria NBMODES cade»): memoria sul Mac.
//
// Il caso: le guardie della memoria (voce 481) sul Mac erano spente. availableRamMB () leggeva /proc/meminfo, che sul
// Mac non c'e' (-1: il cane da guardia della RAM usciva subito), e ownCommitMB () rispondeva solo su Windows (-1: la
// guardia della cascata su GPU non partiva mai). Con un browser che riempie la memoria NBMODES non reagiva.
// Sul Mac i «MB liberi» non servono (macOS riempie la RAM di cache e comprime): conta il livello di pressione che il
// sistema stesso calcola (kern.memorystatus_vm_pressure_level: 1 normale, 2 avviso, 4 critico; leggibile senza
// privilegi) e, per la memoria del programma, phys_footprint (la cifra di Monitoraggio Attivita').
// La decisione e' pura (qui, provata su ogni sistema); le letture vere sono in NbmResources.cpp (test_nbm_mac_memory
// le prova sul Mac del workflow dei pacchetti, nbmodes-macos.yml), cosi' <mach/mach.h> non entra in mainwindow.cpp.
#ifndef NBM_MAC_MEMORY_HPP
#define NBM_MAC_MEMORY_HPP

#include <QtGlobal>

namespace nbm
{
  namespace macmem
  {
    enum : int {kUnknown = 0, kNormal = 1, kWarning = 2, kCritical = 4};

    // livello di pressione della memoria di macOS; kUnknown fuori dal Mac o se la lettura non riesce
    int pressureLevel ();
    // memoria del programma in MB (phys_footprint, come Monitoraggio Attivita'); -1 fuori dal Mac o se non si legge
    double footprintMB ();

    // gradino delle riduzioni per poca memoria (0 niente, 1 cascata con la CPU, 2 anche FT8 a un thread, 3 anche
    // G7VRD in pausa) dal livello di pressione. Critico: un gradino in piu' a ogni controllo. Avviso (frequente su un
    // Mac da 8 GB con un browser aperto): al massimo il primo gradino, che non toglie niente alla decodifica; se un
    // picco critico aveva portato piu' su, si scende di un gradino ogni 60 s fino al primo. Normale da piu' di 60 s
    // dall'ultimo cambio: un gradino in meno. Pura.
    inline int stepForPressure (int level, int step, qint64 msSinceChange)
    {
      if (level == kCritical) return step < 3 ? step + 1 : 3;
      if (level == kWarning) return step < 1 ? 1 : step > 1 && msSinceChange > 60000 ? step - 1 : step;
      if (level == kNormal && step > 0 && msSinceChange > 60000) return step - 1;
      return step;
    }

    // seconda revisione: gradino da dire all'operatore. Il primo ferma solo la cascata su GPU, che sul Mac e' gia' alla
    // CPU se non la si e' scelta: li' e' «tutto come prima». Cosi' l'ultimo messaggio dopo un picco di memoria dice che
    // la decodifica e' tornata intera, non che la cascata e' «disegnata dalla CPU». Pura
    inline int stepToSay (int step, bool gpuWaterfall)
    {
      return gpuWaterfall || step >= 2 ? step : 0;
    }
  }
}

#endif
