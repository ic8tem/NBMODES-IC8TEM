// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_MEM_GUARD_HPP_
#define NBM_MEM_GUARD_HPP_
// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Libera e avvisa»): la versione a 32 bit (x86) ha 2 GB di spazio per il
// programma (4 GB su Windows a 64 bit con LARGEADDRESSAWARE): oltre circa 1,5 GB di memoria impegnata un'allocazione
// grande (pannelli, CALL3, cascata) puo' fallire e il programma cade. Ogni minuto si guarda la memoria impegnata del
// solo programma (GetProcessMemoryInfo, PrivateUsage: va su Windows 7) e, sopra la soglia, si libera quello che si
// puo' ricostruire (storico dei pannelli, cache della fase tardiva), una riga nel registro e un avviso leggero.
// Una volta sola: di nuovo solo se la memoria torna a salire (128 MB sopra il livello dell'ultima volta) oppure se,
// scesa sotto la soglia (con 128 MB di margine), la ripassa. Nella x64 il controllo non si fa (kBuild32Bit).
// Decisione pura, provata da tests/unit/common/test_nbm_mem_guard.cpp.
#include <QtGlobal>

namespace nbm
{
  namespace memguard
  {
    constexpr qint64 kLimitMB = 1536;   // «circa 1,5 GB»
    constexpr qint64 kStepMB = 128;     // quanto deve risalire per liberare di nuovo; anche margine per il riarmo

    struct Guard
    {
      bool fired {false};    // gia' liberato e non ancora riarmato
      qint64 nextMB {0};     // da qui in su si libera di nuovo
      int times {0};         // quante volte in questa sessione (per il registro)
    };

    // true = liberare adesso. usedMB <= 0: misura non riuscita, niente
    inline bool check (Guard& g, qint64 usedMB, qint64 limitMB = kLimitMB, qint64 stepMB = kStepMB)
    {
      if (usedMB <= 0) return false;
      if (g.fired && usedMB < limitMB - stepMB) g.fired = false;   // scesa bene sotto la soglia: riarmo
      if (usedMB < limitMB) return false;
      if (g.fired && usedMB < g.nextMB) return false;                // gia' fatto e non e' risalita
      g.fired = true;
      g.nextMB = usedMB + stepMB;
      ++g.times;
      return true;
    }
  }
}
#endif
