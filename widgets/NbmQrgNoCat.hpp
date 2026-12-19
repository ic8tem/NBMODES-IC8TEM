// -*- Mode: C++ -*-
// IC8TEM-Claude (16/12, voce 448, IC8TEM: «se non viene individuata la radio come CAT, quindi sia al primo avvio,
// sia per il futuro, ricorda sempre l'ultima qrg usata quando ti chiudi», IU1MJS): chi usa NBMODES senza CAT
// (radio «None») perdeva la frequenza a ogni riavvio. La radio finta di Hamlib parte da 145,000 MHz, il programma
// la portava sulla frequenza standard del modo in 2 m (144,174 in FT8) e alla chiusura salvava quella: la QRG
// usata (es. 14,080) era persa. Prova del 16/12 con la 1.10.0+ (laytest-v448, radio None): DialFreq 14080000
// prima dell'avvio, 144174000 dopo la chiusura.
//
// Regola (pura, provata in tests/unit/common/test_nbm_qrg_no_cat.cpp):
//  - con una radio in CAT non si cambia niente: la frequenza la decide la radio, come prima;
//  - senza CAT si riparte dall'ultima frequenza salvata alla chiusura (NBM/QrgNoCat/*); se manca (primo avvio
//    dopo l'aggiornamento) si usa la vecchia Common/DialFreq con Common/Mode;
//  - se la frequenza manca, e' fuori da ogni banda o non e' plausibile, non si tocca niente (come prima);
//  - se il modo di adesso non e' quello salvato, si va sulla frequenza standard del modo nella stessa banda;
//    se in quella banda il modo non ha una frequenza standard si resta sulla frequenza salvata;
//  - FreqCal ha la sua sequenza di frequenze e Echo non riprende mai la QRG (come WSJT-X): non si toccano.
// Ogni istanza (--rig-name) ha il suo .ini, quindi il suo valore.
#ifndef NBM_QRG_NO_CAT_HPP
#define NBM_QRG_NO_CAT_HPP

#include <functional>
#include <QString>
#include <QtGlobal>

namespace nbm
{
  namespace qrgnocat
  {
    using Hz = qint64;

    // limiti di plausibilita': sotto 8 kHz o sopra 300 GHz e' un valore rovinato, non una QRG
    constexpr Hz minPlausible = 8000;
    constexpr Hz maxPlausible = Hz (300000000000LL);

    enum class Cause
    {
      CatRig,          // radio in CAT: decide la radio
      Calibration,     // FreqCal (sequenza sua) o Echo (WSJT-X non riprende mai la QRG in Echo)
      Restored,        // ripresa la QRG salvata alla chiusura
      RestoredOldKey,  // primo avvio dopo l'aggiornamento: ripresa Common/DialFreq
      Missing,         // nessuna frequenza salvata
      Implausible,     // valore rovinato
      OutOfBand,       // frequenza fuori da ogni banda conosciuta
      ModeChanged,     // modo diverso da quello salvato: frequenza standard del modo nella stessa banda
      ModeChangedKept  // modo diverso ma senza frequenza standard in quella banda: resta la salvata
    };

    struct Saved
    {
      Hz freq = 0;
      QString mode;
    };

    struct Input
    {
      bool catRig = false;   // radio configurata in CAT (non «None»)
      Saved saved;           // NBM/QrgNoCat/Freq e NBM/QrgNoCat/Mode (dalla voce 448)
      Saved legacy;          // Common/DialFreq e Common/Mode (versioni precedenti)
      QString mode;          // modo di adesso
    };

    struct Lookup
    {
      std::function<bool (Hz)> inBand;                    // la frequenza sta in una banda conosciuta
      std::function<Hz (Hz, QString const&)> standard;    // frequenza standard del modo nella banda (0 = nessuna)
    };

    struct Choice
    {
      Hz target = 0;   // 0 = non toccare la frequenza
      Cause cause = Cause::Missing;
      Hz from = 0;     // frequenza salvata letta
      bool oldKey = false;
    };

    inline Choice decide (Input const& in, Lookup const& look)
    {
      Choice c;
      if (in.catRig) { c.cause = Cause::CatRig; return c; }
      if (in.mode == QLatin1String ("FreqCal") || in.mode == QLatin1String ("Echo")) { c.cause = Cause::Calibration; return c; }
      Saved s = in.saved;
      if (s.freq <= 0) { s = in.legacy; c.oldKey = true; }
      c.from = s.freq;
      if (s.freq <= 0) { c.cause = Cause::Missing; return c; }
      if (s.freq < minPlausible || s.freq > maxPlausible) { c.cause = Cause::Implausible; return c; }
      if (!look.inBand || !look.inBand (s.freq)) { c.cause = Cause::OutOfBand; return c; }
      if (!s.mode.isEmpty () && !in.mode.isEmpty () && s.mode != in.mode)
        {
          Hz const stdFreq = look.standard ? look.standard (s.freq, in.mode) : 0;
          if (stdFreq > 0) { c.target = stdFreq; c.cause = Cause::ModeChanged; return c; }
          c.target = s.freq;
          c.cause = Cause::ModeChangedKept;
          return c;
        }
      c.target = s.freq;
      c.cause = c.oldKey ? Cause::RestoredOldKey : Cause::Restored;
      return c;
    }

    // causa per il registro verboso
    inline QString causeText (Cause cause)
    {
      switch (cause)
        {
        case Cause::CatRig: return QStringLiteral ("radio in CAT, decide la radio");
        case Cause::Calibration: return QStringLiteral ("FreqCal o Echo, non si tocca");
        case Cause::Restored: return QStringLiteral ("senza CAT, ultima QRG salvata alla chiusura");
        case Cause::RestoredOldKey: return QStringLiteral ("senza CAT, primo avvio dopo l'aggiornamento (Common/DialFreq)");
        case Cause::Missing: return QStringLiteral ("senza CAT, nessuna QRG salvata");
        case Cause::Implausible: return QStringLiteral ("senza CAT, QRG salvata non valida");
        case Cause::OutOfBand: return QStringLiteral ("senza CAT, QRG salvata fuori dalle bande");
        case Cause::ModeChanged: return QStringLiteral ("senza CAT, modo cambiato: frequenza standard nella stessa banda");
        case Cause::ModeChangedKept: return QStringLiteral ("senza CAT, modo cambiato senza frequenza standard: resta la salvata");
        }
      return QString ();
    }

    // Alla chiusura: quale frequenza salvare. In MSK144 dopo un QSY (Ctrl+clic) il dial e' quello del
    // corrispondente: si salva la frequenza di chiamata (mskBase), come gia' fa Common/DialFreq.
    inline Hz frequencyToSave (Hz rx, QString const& mode, Hz mskBase)
    {
      return mode == QLatin1String ("MSK144") && mskBase > 0 ? mskBase : rx;
    }

    // Alla chiusura si salva solo una frequenza vera e solo se la radio (anche quella finta) e' andata online
    // in questa sessione. Revisione 16/12: con la radio mai collegata il programma puo' avere comunque una
    // frequenza (Monitor acceso a radio spenta: riprende Common/DialFreq senza mandarla), che non e' l'ultima
    // QRG usata e cancellerebbe quella salvata.
    inline bool shouldSave (Hz freq, bool rigSeenOnline)
    {
      return rigSeenOnline && freq >= minPlausible && freq <= maxPlausible;
    }
  }
}

#endif
