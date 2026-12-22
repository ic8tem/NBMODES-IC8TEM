// NBMODES-IC8TEM - ripresa dopo standby o ibernazione (GPLv3)
// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): al risveglio del PC la radio (porta
// USB/seriale o TCI) e la scheda audio USB sono spesso ripartite da capo, ma NBMODES non lo sapeva: «Abilita TX»
// restava acceso e al periodo dopo partiva una TX con CAT e audio morti. Ora al risveglio «Abilita TX» si spegne,
// un'eventuale TX si ferma, radio e audio si riaprono e il registro lo dice.
// Il risveglio si vede in due modi: il messaggio di Windows (WM_POWERBROADCAST, PBT_APMRESUMEAUTOMATIC o
// PBT_APMRESUMESUSPEND, da Windows 2000: va bene per Windows 7) e, come riserva e fuori da Windows, un buco nel
// giro del timer di 1 s (orologio dall'avvio del PC, standby compreso, saltato di oltre kGapMs; l'ora di Windows no). I due segni dello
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
    static constexpr qint64 kClockJumpMs = 2000;     // ora di Windows spostata: oltre 2 s si scrive nel registro

    class Detector
    {
    public:
      // giro del timer: mono = millisecondi dall'avvio del PC, standby compreso (nbm::power::uptimeMs), wall = ora
      // di Windows (ms). true = risveglio da gestire.
      // IC8TEM-Claude (18/12, voce 495, generale: «un salto dell'ora dovuto alla correzione non deve sembrare uno
      // standby»): decide solo mono. L'ora di Windows la sposta anche NBMODES (voce 476, NTP o DT medio): un suo salto
      // non e' uno standby, e clockJumpMs () lo riporta per il registro.
      bool tick (qint64 mono, qint64 wall)
      {
        bool gap = false;
        clockJump_ = 0;
        if (armed_)
          {
            qint64 const dm = mono - lastMono_;
            gap = dm > kGapMs;
            qint64 const jump = (wall - lastWall_) - dm;   // quanto l'ora di Windows e' andata oltre il tempo vero
            if (!gap && (jump > kClockJumpMs || jump < -kClockJumpMs)) clockJump_ = jump;
          }
        armed_ = true;
        lastMono_ = mono;
        lastWall_ = wall;
        return gap && !awaitingEvent_ && fire (mono);
      }

      // ultimo giro: ora di Windows spostata di questi ms (avanti > 0, indietro < 0) senza standby; 0 = niente
      qint64 clockJumpMs () const {return clockJump_;}

      // messaggio di risveglio del sistema (Windows). true = risveglio da gestire
      bool event (qint64 mono) {awaitingEvent_ = false; return fire (mono);}

      // revisione: avviso di standby. Il risveglio che segue conta sempre, anche a meno di kQuietMs dal precedente
      // (coperchio richiuso subito, risveglio automatico che Windows riaddormenta)
      // IC8TEM-Claude (22/12, voce 551, revisione avversaria): eventWillFollow = il sistema dira' lui quando il
      // risveglio e' vero (Mac con IOKit). Fino ad allora il buco nel timer non conta: nei risvegli a schermo spento
      // (Power Nap) riapriva radio e audio a coperchio chiuso, e il risveglio vero poteva sembrare un doppione
      void suspending (bool eventWillFollow = false)
      {
        fired_ = false;
        awaitingEvent_ = eventWillFollow;
        if (eventWillFollow) ++announcedSleeps_;
      }

      // seconda revisione: quanti stop annunciati dal sistema finora. La riapertura in attesa (kReopenDelayMs) di un
      // risveglio vale solo se nel frattempo il Mac non si e' riaddormentato (coperchio aperto e richiuso in 5 s)
      int announcedSleeps () const {return announcedSleeps_;}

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
      bool awaitingEvent_ {false};
      int announcedSleeps_ {0};
      qint64 lastMono_ {0};
      qint64 lastWall_ {0};
      qint64 lastFire_ {0};
      qint64 clockJump_ {0};
    };

    // IC8TEM-Claude (22/12, voce 551, seconda revisione; IK0LYL: errore sulla porta USB dopo uno stop del Mac): regole
    // del risveglio riviste per Mac e Linux. Su Windows tutto come prima: li' i messaggi dei dispositivi
    // (WM_DEVICECHANGE, voce 499) avvisano da soli quando la porta torna
    inline constexpr bool revisedRules ()
    {
#ifdef Q_OS_WIN
      return false;
#else
      return true;
#endif
    }

    // che cosa fare della radio kReopenDelayMs dopo il risveglio (e che cosa scrivere nel registro)
    enum class Rig
    {
      None,           // nessuna radio scelta
      SettingsOpen,   // Impostazioni aperte: le riapplica l'operatore
      Retrying,       // la serie automatica della voce 31 e' gia' in corso
      PortMissing,    // la porta USB non e' ancora tornata: la riapre il controllo delle porte (voce 499)
      Reopen
    };

    inline Rig rigAction (bool haveRig, bool settingsOpen, bool retrying, bool portMissing)
    {
      if (!haveRig) return Rig::None;
      if (settingsOpen) return Rig::SettingsOpen;
      if (retrying) return Rig::Retrying;
      if (portMissing) return Rig::PortMissing;
      return Rig::Reopen;
    }
  }
}

#endif
