// NBMODES-IC8TEM - ripresa dopo standby o ibernazione (GPLv3)
// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): al risveglio del PC la radio (porta
// USB/seriale o TCI) e la scheda audio USB sono spesso ripartite da capo, ma NBMODES non lo sapeva: «Abilita TX»
// restava acceso e al periodo dopo partiva una TX con CAT e audio morti. Ora al risveglio «Abilita TX» si spegne,
// un'eventuale TX si ferma, radio e audio si riaprono e il registro lo dice.
// Il risveglio si vede in due modi: il messaggio di Windows (WM_POWERBROADCAST, PBT_APMRESUMEAUTOMATIC o
// PBT_APMRESUMESUSPEND, da Windows 2000: va bene per Windows 7) e, come riserva e fuori da Windows, un buco nel
// giro del timer di 1 s (orologio monotono o orologio del PC fermi o saltati di oltre kGapMs). I due segni dello
// stesso risveglio arrivano a pochi secondi l'uno dall'altro: conta il primo (kQuietMs).
// Funzioni pure, senza widget: le prova test_nbm_resume.
#ifndef NBM_RESUME_HPP
#define NBM_RESUME_HPP

#include <QtGlobal>

namespace nbm
{
  namespace resume
  {
    static constexpr qint64 kGapMs = 60000;     // buco nel giro di 1 s che vale come standby (un blocco della finestra
                                                // di un minuto e' gia' un guasto: spegnere la TX e' prudente)
    static constexpr qint64 kQuietMs = 120000;  // segni dello stesso risveglio: uno solo
    static constexpr qint64 kReopenDelayMs = 5000;   // radio e audio si riaprono dopo 5 s: le porte USB ripartono

    class Detector
    {
    public:
      // giro del timer: mono = orologio monotono (ms), wall = orologio del PC (ms). true = risveglio da gestire.
      // revisione: useWall falso su Windows (li' c'e' l'avviso del sistema): una sincronizzazione che sposta l'orologio
      // del PC di oltre un minuto (PC vecchio con la pila scarica) non deve chiudere e riaprire la radio
      bool tick (qint64 mono, qint64 wall, bool useWall = true)
      {
        bool gap = false;
        if (armed_)
          {
            qint64 const dm = mono - lastMono_;
            qint64 const dw = wall - lastWall_;   // all'indietro (orologio corretto): non conta
            gap = dm > kGapMs || (useWall && dw > kGapMs);
          }
        armed_ = true;
        lastMono_ = mono;
        lastWall_ = wall;
        return gap && fire (mono);
      }

      // messaggio di risveglio del sistema (Windows). true = risveglio da gestire
      bool event (qint64 mono) {return fire (mono);}

      // revisione: avviso di standby. Il risveglio che segue conta sempre, anche a meno di kQuietMs dal precedente
      // (coperchio richiuso subito, risveglio automatico che Windows riaddormenta)
      void suspending () {fired_ = false;}

    private:
      bool fire (qint64 mono)
      {
        if (fired_ && mono - lastFire_ >= 0 && mono - lastFire_ < kQuietMs) return false;
        fired_ = true;
        lastFire_ = mono;
        return true;
      }

      bool armed_ {false};
      bool fired_ {false};
      qint64 lastMono_ {0};
      qint64 lastWall_ {0};
      qint64 lastFire_ {0};
    };
  }
}

#endif
