// -*- Mode: C++ -*-
#ifndef NBM_LISTEN_OPTIONS_HPP__
#define NBM_LISTEN_OPTIONS_HPP__

#include <QString>
#include <QStringList>

// IC8TEM-Claude (16/12, voce 410, IC8TEM: «riorganizza la filtrazione: mantieni le opzioni attuali ma riorganizzi per
// tutte le gui la visualizzazione delle questioni di normal deep, nb2, zap etc..»; bozzetto approvato
// docs/bozzetti/Filtri-410-approvato): elenco delle opzioni di ascolto, in tre gruppi, e in quali modi ognuna ha
// effetto. Solo logica: la disposizione e' in NbmListenBlock. Qui si dice solo dove un'opzione FA qualcosa; non si
// toglie mai un'opzione e non si cambia il suo valore
namespace nbm
{
  namespace listen
  {
    enum class Group {Decoding, Cleaning, Rows};

    enum Id
      {
        // decodifica
        Depth, Sensitive, Rc9Jtdx, B8Extra, LatePhase, ApHistory, ApFilter, ReduceFalse, Drift, DriftMax, AdaptLoad, CandThin,
        Fsk441SecondDecoder, MskDecoders, Swl, DualSdr, RigRxFilter,
        // pulizia del segnale
        Nb2, Nb2Pings, Zap, Agcc, NoClicks, Fst4Blanker,
        // righe da mostrare
        Filters, OnlyNew, Bypass, CqOnly, HideWorked, LotwOnly, WorkedByGroup, HideDupes,
        // IC8TEM-Claude (22/12, voce 567, IK0NHT): AP. ApDecode e' il comando a video («Abilita AP», pulsante «AP»): in FT8 e
        // in JT65 comanda ognuno la sua voce di menu (ApFt8, ApJt65), con la sua impostazione
        ApDecode, ApFt8, ApJt65, ApVhf, HideApInfo,
        CleanFsk441,   // voce 907: ZAP e NB2 anche in FSK441
        IdCount
      };

    // i modi in cui l'opzione ha effetto; lista vuota = tutti
    inline QStringList modes (Id id)
    {
      QStringList const ft {"FT8", "FT4"};
      QStringList const ft8 {"FT8"};
      QStringList const msk {"MSK144"};
      QStringList const fsk {"FSK441"};
      // i modi meteor scatter del motore MSHV non leggono la profondita'
      QStringList const depth {"FT8", "FT4", "MSK144", "Q65", "JT65", "JT9", "JT4", "FST4", "FST4W", "WSPR"};
      switch (id)
        {
        case Depth: return depth;
        case Sensitive: case LatePhase: case RigRxFilter: return ft;
        case ApFilter: return {"FT8", "FT4", "Q65", "JT65", "FST4"};   // voce 646: dove il decoder segna a1...a9 e q1...q5
        case Rc9Jtdx: case B8Extra:   // voce 439: solo FT8 multithread
        case ApFt8: case HideApInfo:
        case ApHistory: case ReduceFalse: case Drift: case DriftMax: case CandThin: case Agcc: case HideDupes: return ft8;
        case ApJt65: return {"JT65"};
        case ApVhf: return modes (ApFilter);
        case Fsk441SecondDecoder: case NoClicks: case CleanFsk441: return fsk;
        case MskDecoders: case Swl: case Nb2Pings: case Zap: return msk;
        case Nb2: return {"FT8", "FT4", "Q65"};
        case Fst4Blanker: return {"FST4", "FST4W"};
        case CqOnly: return {"FT8", "FT4", "JT65", "JT9"};
        default: return {};
        }
    }

    // IC8TEM-Claude (30/12, voce 907): «ZAP e NB2 anche in FSK441», spento di serie. Acceso, i due pulsanti valgono anche li'.
    // La finestra principale lo tiene uguale a NBM/MsCleanFsk441
    inline bool& cleanFsk441 () {static bool on {false}; return on;}

    inline bool isMeteorScatter (QString const& mode)
    {
      return mode == "MSK144" || mode == "MSKMS" || mode == "FSK441" || mode == "JTMS" || mode == "ISCAT" || mode == "JT6M";
    }

    // 'mode' e' il modo in ricezione: m_mode, oppure quello del display MS (FSK441...) quando m_mode e' MSK144
    inline bool applies (Id id, QString const& mode)
    {
      switch (id)
        {
        // i filtri delle righe non tolgono niente in FSK441 e JT6M; «solo nuovi», «gia' lavorati» e LoTW mai nei MS
        case Filters: return mode != "FSK441" && mode != "JT6M";
        case OnlyNew: case HideWorked: case LotwOnly: return !isMeteorScatter (mode);
        case Zap: case Nb2Pings: if (mode == "FSK441" && cleanFsk441 ()) return true; break;   // voce 907
        default: break;
        }
      auto const where = modes (id);
      return where.isEmpty () || where.contains (mode);
    }

    // IC8TEM-Claude (17/12, voce 460, verifica 451 R3-9, IC8TEM: «Filtrare davvero»): «Solo CQ/73» filtra se la
    // casella e' visibile per il modo (nbm::shown). La vista SWL nasconde la scheda che la contiene, ma il pulsante
    // CQ/73 del blocco Ascolto resta acceso e visibile: li' filtra anche lui, solo nei modi dove vale
    inline bool cqOnlyFilters (bool checked, bool boxShown, bool swlView, QString const& mode)
    {
      return checked && (boxShown || (swlView && applies (CqOnly, mode)));
    }

    // IC8TEM-Claude (22/12, voce 561): le righe che «CQ/73» lascia: CQ, CQDX, QRZ e, se i 73 si evidenziano, 73 e RR73.
    // Regola unica per Attivita' di banda (displaytext.cpp) e per Frequenza RX, quando i filtri valgono anche li'.
    // words = DecodedText::messageWords ()
    inline bool keptByCqOnly (QString const& line, QStringList const& words, bool highlight73)
    {
      return line.contains (QLatin1String (" CQ ")) || line.contains (QLatin1String (" CQDX "))
          || line.contains (QLatin1String (" QRZ "))
          || (highlight73 && (words.contains (QLatin1String ("73")) || words.contains (QLatin1String ("RR73"))));
    }

    // il pulsante «NB2» del blocco e' uno solo: in MSK144 comanda l'NB2 che risparmia i ping, se no quello con e senza
    inline Id blockNb2 (QString const& mode) {return mode == "MSK144" || (mode == "FSK441" && cleanFsk441 ()) ? Nb2Pings : Nb2;}

    // IC8TEM-Claude (22/12, voce 567, IK0NHT: «attivare e disattivare la priori con un click»): che cosa fa l'AP adesso.
    // Switch: lo decide l'operatore. AlwaysOn: acceso, senza interruttore. Off: qui il decoder non lo usa. NoSwitch: il
    // modo non ha un interruttore. Letto nei decoder: ft8_engine_kernel.f90 (Fox e Hound: sempre acceso nel multithread),
    // ft8b.f90 (decoder standard: solo Hound), ft4_decode.f90 (Veloce, Fox e Hound: solo i passaggi senza AP)
    enum class ApUse {Switch, AlwaysOn, Off, NoSwitch};
    enum class ApSpecial {None, Fox, Hound};

    // ft8Switch, jt65Switch: la voce «Abilita AP» di quel modo si vede (se no il programma non la legge)
    inline ApUse apUse (QString const& mode, ApSpecial special, bool ft8Switch, bool jt65Switch, bool multithread, bool fastDepth)
    {
      if (mode == "FT8")
        {
          if (special == ApSpecial::Hound || (special == ApSpecial::Fox && multithread)) return ApUse::AlwaysOn;
          return ft8Switch ? ApUse::Switch : ApUse::Off;
        }
      if (mode == "FT4") return fastDepth || special != ApSpecial::None ? ApUse::Off : ApUse::AlwaysOn;
      if (mode == "JT65") return jt65Switch ? ApUse::Switch : ApUse::Off;
      return ApUse::NoSwitch;
    }

    inline Id apHolder (QString const& mode) {return mode == "JT65" ? ApJt65 : ApFt8;}

    // le opzioni che il blocco mostra da se': il numero accanto ad «Altro» conta solo le altre
    inline bool inBlock (Id id)
    {
      return id == Depth || id == Nb2 || id == Nb2Pings || id == Zap || id == Agcc || id == Filters || id == Bypass
          || id == CqOnly || id == ApDecode || id == ApFt8 || id == ApJt65;
    }
  }
}

#endif
