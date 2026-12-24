// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 0, IC8TEM: «Cambiare la TX in aria»; domande dell'8/12 sera: «Finche' si decodifica»,
// registrazione «A fine periodo di TX», Multi Answer «puoi cambiare entro 4,4 sec in ft8 e 2,1 sec in ft4 se non hai
// attivi SMSG per quella stazione», CQ -> risposta entro 3 s: «Si', stessa regola»).
//
// Cambio del messaggio di una TX FT8/FT4 gia' in aria. Il Modulator non riparte: continua dal campione in corso con
// l'onda nuova, quindi chi ascolta riceve i simboli VECCHI fino al punto del cambio e i NUOVI dopo. I simboli uguali
// nei due messaggi non fanno danno: nello stesso QSO (-05, R-05, RR73, 73) i primi 58 bit sono i due nominativi e
// in FT8 i primi 19 simboli dati coincidono (diverso dal simbolo 26, 4,66 s dall'inizio del periodo); in FT4 coincide
// tutto il primo blocco dati (diverso dal simbolo 37, 2,12 s). Prima di li' il messaggio in aria e' ESATTAMENTE quello
// nuovo. Dopo, i simboli dati gia' andati sono SBAGLIATI (non mancanti come in una partenza tardiva): il codice LDPC ne
// regge pochi, misurati con ft8sim/ft4sim (docs/TX-IN-ARIA-MISURE.md).
//
// 22/12, voce 555 (IC8TEM: «mi serve cambio in corsa e togliere la regola dei 4,4sec a questo punto»): il tetto di 4,4 s
// (FT4 2,1 s) non c'e' piu'. La scelta dell'operatore va SEMPRE in aria subito, a qualunque secondo; se e' troppo
// tardi perche' chi ascolta la decodifichi, il messaggio intero parte al periodo dopo (Kind::Late). Per i soli cambi
// AUTOMATICI (fase tardiva, Multi Answer) resta il limite piu' largo che si decodifica ancora.
//
// Solo decisioni pure (niente Qt GUI, niente Fortran): i toni li calcola il chiamante (genft8_/genft4_).
#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace nbm
{
  namespace txswitch
  {
    // disposizione dei simboli in aria: inizio del primo simbolo dall'inizio del periodo (Modulator: FT8 500 ms,
    // FT4 300 ms piu' un simbolo di rampa), durata del simbolo, numero di toni (senza rampa)
    struct Layout
    {
      int nsym {0};
      double t0 {0.0};
      double tsym {1.0};
      int ramp {0};
    };

    inline Layout layout (QString const& mode)
    {
      if (mode == QLatin1String ("FT8")) return {79, 0.5, 0.16, 0};
      if (mode == QLatin1String ("FT4")) return {103, 0.3, 0.048, 1};
      return {};
    }

    // simboli di sincronismo (Costas): uguali in tutti i messaggi, non contano mai come sbagliati
    inline bool isSync (QString const& mode, int k)
    {
      if (mode == QLatin1String ("FT8")) return k < 7 || (k >= 36 && k < 43) || k >= 72;
      if (mode == QLatin1String ("FT4")) return k < 4 || (k >= 33 && k < 37) || (k >= 66 && k < 70) || k >= 99;
      return false;
    }

    inline int firstDataSymbol (QString const& mode) {return mode == QLatin1String ("FT4") ? 4 : 7;}

    inline double symbolStartS (Layout const& l, int k) {return l.t0 + (k + l.ramp) * l.tsym;}

    // simbolo in aria all'istante t (secondi dall'inizio del periodo); negativo prima dell'inizio
    inline int symbolAt (Layout const& l, double t)
    {
      return int (std::floor ((t - l.t0) / l.tsym)) - l.ramp;
    }

    inline int firstDiff (int const * a, int const * b, int n)
    {
      for (int k = 0; k < n; ++k)
        if (a[k] != b[k]) return k;
      return n;
    }

    // il filtro gaussiano (GFSK) allunga ogni simbolo di circa un simbolo per parte: il cambio e' esatto se arriva
    // almeno un simbolo e mezzo prima del primo simbolo diverso (FT8 simbolo 26 -> 4,42 s; FT4 simbolo 37 -> 2,05 s)
    double constexpr kGfskMarginSymbols = 1.5;

    inline double exactLimitS (QString const& mode, int diff)
    {
      auto const l = layout (mode);
      return symbolStartS (l, diff) - kGfskMarginSymbols * l.tsym;
    }

    // simboli dati gia' andati con il messaggio vecchio (dal primo diverso a quello in aria, piu' quello che il
    // filtro gaussiano mescola): sono quelli che il decoder riceve sbagliati
    inline int wrongDataSymbols (QString const& mode, int diff, double t)
    {
      auto const l = layout (mode);
      if (l.nsym <= 0) return 0;
      int const last = std::min (l.nsym - 1, symbolAt (l, t) + 1);
      int n = 0;
      for (int k = std::max (0, diff); k <= last; ++k)
        if (!isSync (mode, k)) ++n;
      return n;
    }

    // simboli dati gia' andati che nei due messaggi sono davvero diversi (gli uguali non fanno danno)
    inline int differingDataSymbols (QString const& mode, int const * a, int const * b, double t)
    {
      auto const l = layout (mode);
      if (l.nsym <= 0) return 0;
      int const last = std::min (l.nsym - 1, symbolAt (l, t) + 1);
      int n = 0;
      for (int k = 0; k <= last; ++k)
        if (!isSync (mode, k) && a[k] != b[k]) ++n;
      return n;
    }

    // i due messaggi hanno gli stessi nominativi (stesso QSO): diversi solo dal simbolo 26 in FT8, 37 in FT4
    inline bool sameCalls (QString const& mode, int diff)
    {
      return diff >= (mode == QLatin1String ("FT4") ? 37 : 26);
    }

    // Limiti MISURATI per i cambi automatici (docs/TX-IN-ARIA-MISURE.md: ft8sim/ft4sim, decoder di NBMODES e jt9 di
    // WSJT-X 2.7; 8/12 e 22/12): l'ultimo istante in cui la stazione a cui e' diretto decodifica ancora il messaggio
    // nuovo con tutti e due (usa il proprio nominativo come aiuto, «a2»; un terzo si ferma prima). L'8/12 si contava anche il decoder di MSHV, piu' severo coi segnali deboli (solo cambio esatto): dal 22/12
    // (voce 555) vale il criterio piu' largo.
    //  - stesso QSO: FT8 5,0 s, FT4 2,5 s (mai prima del cambio esatto, che per l'RR73 arriva a 4,90 / 2,29 s);
    //  - nominativi diversi (CQ -> risposta): FT8 4,0 s, FT4 2,0 s.
    inline double measuredLimitS (QString const& mode, int diff)
    {
      bool const ft4 = mode == QLatin1String ("FT4");
      if (sameCalls (mode, diff)) return ft4 ? 2.5 : 5.0;
      return ft4 ? 2.0 : 4.0;
    }

    // rapporto mandato a una stazione: se l'operatore ci torna entro 10 minuti e chiude con RR73 (che non
    // porta il rapporto) nel registro deve restare quello vero
    struct SentReport
    {
      QString call;        // nominativo base
      QString report;
      qint64 atMs {0};
      QString place;       // voce 621: modo e banda di allora, «FT8|20m»
      QString forCall (QString const& base, qint64 nowMs) const
      {
        return !base.isEmpty () && base == call && nowMs >= atMs && nowMs - atMs < 600000 ? report : QString {};
      }
      // voce 621: il QSO e' ancora dove l'ho fatto? Se nessun rapporto e' andato in aria (contest) non si sa: si dice di si'
      bool samePlace (QString const& base, QString const& placeNow, qint64 nowMs) const
      {
        return forCall (base, nowMs).isEmpty () || place.isEmpty () || place == placeNow;
      }
    };

    // chi ha deciso il cambio
    enum class Who
    {
      Operator,    // clic su un'altra stazione o su un altro messaggio: va in aria comunque
      Automatic    // fase tardiva, Multi Answer: solo se chi ascolta lo decodifica ancora
    };

    enum class Kind
    {
      Same,      // stesso messaggio: niente da cambiare
      Exact,     // in aria va esattamente il messaggio nuovo
      Mixed,     // qualche simbolo dati sbagliato, entro quanto il decoder regge
      Late,      // operatore: in aria va subito, ma chi ascolta non lo decodifica; intero al periodo dopo
      TooLate    // automatico: il vecchio finisce intero, il nuovo parte al periodo dopo
    };

    struct Decision
    {
      Kind kind {Kind::TooLate};
      int diff {0};          // primo simbolo diverso
      int wrong {0};         // simboli dati sbagliati se si cambia adesso
      double limitS {0.0};   // ultimo istante utile per questo cambio
    };

    // t = istante (s dall'inizio del periodo) in cui i campioni nuovi escono davvero dalla scheda audio
    // (ora + buffer audio non ancora suonato, vedi latencyS). smsg: messaggio composto della Multi Answer per quella
    // stazione, che un cambio automatico non tocca mai (IC8TEM 8/12: «se non hai attivi SMSG per quella stazione»).
    inline Decision decide (QString const& mode, int const * oldTones, int const * newTones, double t, Who who,
                            bool smsg = false)
    {
      Decision d;
      auto const l = layout (mode);
      if (l.nsym <= 0) return d;
      d.diff = firstDiff (oldTones, newTones, l.nsym);
      if (d.diff >= l.nsym)
        {
          d.kind = Kind::Same;
          d.limitS = 1e9;
          return d;
        }
      double const exact = exactLimitS (mode, d.diff);
      d.wrong = t < exact ? 0 : std::max (1, differingDataSymbols (mode, oldTones, newTones, t));
      d.limitS = std::max (exact, measuredLimitS (mode, d.diff));
      if (who == Who::Automatic && smsg) d.limitS = 0.0;
      if (t > d.limitS) d.kind = who == Who::Operator ? Kind::Late : Kind::TooLate;
      else d.kind = t <= exact ? Kind::Exact : Kind::Mixed;
      return d;
    }

    // CQ -> risposta della Multi Answer (automatico): i nominativi cambiano dal primo simbolo dati, vale il limite
    // misurato per i nominativi diversi
    inline double crossLimitS (QString const& mode) {return measuredLimitS (mode, firstDataSymbol (mode));}

    // Voce 555: un RR73/73 messo in aria troppo tardi non si decodifica: il QSO non e' finito, la TX resta accesa e
    // l'RR73/73 intero (il primo che conta, anche per il registro) parte al periodo dopo
    inline bool signoffCut (Kind k, bool signoff) {return signoff && k == Kind::Late;}

    // ritardo fra il ricalcolo dell'onda e l'uscita dei campioni nuovi: un giro di guiUpdate (100 ms) piu' il buffer
    // audio gia' riempito dal Modulator. Il buffer lo sceglie Qt (WSJT_TX_AUDIO_BUFFER_FRAMES lo forza) e vive nel
    // thread audio: non lo si interroga da qui, si conta per prudenza 0,4 s (con WASAPI di solito 0,1-0,3 s)
    double constexpr kAssumedTxBufferS = 0.4;

    inline double latencyS (double bufferS = kAssumedTxBufferS)
    {
      return qBound (0.1, 0.1 + bufferS, 1.0);
    }

    // Voce 747 (IC8TEM: «Decide l'operatore»): fino a che secondo una TX ferma puo' ancora partire nel suo periodo. In FT4 di
    // serie 1,8 s come prima; con la casella «FT4: rispondi subito anche alle decodifiche tardive» fino a dove chi ascolta
    // decodifica ancora il messaggio senza l'inizio (misure in docs/STUDIO-745-747.md). kFt4LateAudioS e' quando esce l'audio:
    // si toglie il giro di guiUpdate e il ritardo TX. Il buffer audio sposta il segnale (DT), non ne taglia altro
    double constexpr kFt4LateAudioS = 2.6;

    inline double lateStartLimitS (QString const& mode, double periodS, bool ft4ReplyLate, double txDelayS)
    {
      double limit = mode == QLatin1String ("FT4") ? 1.8 : 4.5;
      if (ft4ReplyLate && mode == QLatin1String ("FT4"))
        limit = std::max (limit, kFt4LateAudioS - 0.1 - std::max (0.0, txDelayS));   // mai meno di prima
      return std::min (limit, (periodS > 0. ? periodS : 15.) / 2.);
    }

    // Partita oltre il limite di serie grazie alla casella: un DX debole puo' non decodificarla. Il messaggio conta come
    // trasmesso, ma un RR73/73 no (signoffCutNow): al periodo dopo riparte intero e solo allora chiude il QSO
    inline bool startedCut (QString const& mode, double t, double periodS)
    {
      return mode == QLatin1String ("FT4") && t > lateStartLimitS (mode, periodS, false, 0.);
    }

    // Voce 555 (seguito), IC8TEM 22/12: partenza a TX FERMA dal clic dell'operatore in FT8, limite dei 4,5 s «Toglierlo del
    // tutto» (sostituisce per il clic la decisione del 6/12). Le partenze automatiche (sequenza, Multi Answer, W2, Caccia)
    // e FT4 restano col loro limite (limitS = nbmTxLateLimitS).
    enum class Start
    {
      Normal,      // entro il limite: parte come sempre
      LateClick,   // clic dell'operatore oltre il limite: parte subito, ma questo giro non conta come trasmesso
      Wait,        // automatica oltre il limite: al prossimo periodo di TX
      NoTime       // clic dell'operatore, ma non resta il tempo per un simbolo utile: al prossimo periodo di TX
    };

    // ultimo istante (s) in cui partire serve ancora: deve uscire almeno un simbolo dati intero prima del Costas finale
    // (FT8: simbolo 71, in aria a 11,86 s), dopo la commutazione della radio (switchS: ritardo TX e buffer audio)
    inline double lastUsefulStartS (QString const& mode, double switchS)
    {
      auto const l = layout (mode);
      int k = l.nsym - 1;
      while (k > 0 && isSync (mode, k)) --k;
      return symbolStartS (l, k) - std::max (0.0, switchS);
    }

    inline Start startDecision (QString const& mode, double t, double limitS, bool operatorClick, double switchS)
    {
      if (t <= limitS) return Start::Normal;
      if (mode != QLatin1String ("FT8") || !operatorClick) return Start::Wait;
      return t <= lastUsefulStartS (mode, switchS) ? Start::LateClick : Start::NoTime;
    }

    // Un RR73/73 che in questo giro non puo' essere arrivato intero: cambiato in aria troppo tardi, oppure in una TX
    // partita troppo tardi, oppure onda rifatta uguale (cambio di frequenza) dopo uno dei due casi (wasCut)
    inline bool signoffCutNow (bool signoff, bool inAir, Kind k, bool startedLate, bool wasCut)
    {
      return signoffCut (k, signoff) || (signoff && (startedLate || (inAir && k == Kind::Same && wasCut)));
    }

    // Voce 588: una riga della fase tardiva dice a chi e' in sospeso che la conferma e' arrivata. La fase tardiva accende
    // sempre anche il segno del secondo canale: da solo quel segno e' il secondo ricevitore SDR, che non guida il QSO
    inline bool lateLineConfirms (bool lateLine, bool secondChannel, bool msDoubt)
    {
      (void) secondChannel;
      return lateLine && !msDoubt;
    }

    // Voce 586: a fine TX il QSO si registra come quello in corso solo se il DX e' ancora lui e la Multi Answer e' accesa (o
    // spenta) come quando i dati si sono presi, e la banda la stessa (sameDx, voce 621); se no coi dati di allora (log diviso, registrazione automatica della MA)
    inline bool logAsCurrentQso (bool sameDx, bool maThen, bool maNow) {return sameDx && maThen == maNow;}

    // Voce 587: lui ha gia' chiuso (RR73, RRR, 73) e il mio 73 non e' ancora partito: il QSO si mette in sospeso adesso?
    struct Before73
    {
      bool my73Due {false};      // Tx5 scelto, stato SIGNOFF
      bool confirmed {false};    // la sua conferma e' arrivata
      bool logging {false};      // qualche registrazione e' accesa
      bool logAsked {false};     // log gia' chiesto, fatto o rifiutato, o QSO gia' chiuso dalla Multi Answer
      bool owed {false};         // gia' in sospeso
    };
    inline bool oweBefore73 (Before73 const& s)
    {
      return s.my73Due && s.confirmed && s.logging && !s.logAsked && !s.owed;
    }

    // quanto si aspetta il mio 73 dopo la conferma del corrispondente
    qint64 constexpr kConfirmedMs = 120000;

    // Voce 649 (IC8TEM, regola del 22/12: se l'altra stazione ha confermato il QSO si registra anche se il mio 73 non parte):
    // perche' il QSO confermato non aspetta piu' il mio 73. No = lo aspetta ancora, o lo registra gia' qualcun altro
    enum class LeftBehind {No, Expired, CqChosen, DxCleared, OtherDx, Replaced, Closing};

    struct Waiting73
    {
      QString base;             // stazione che ha confermato
      QString dxBase;           // campo DX call di adesso
      bool cq {false};          // scelto il CQ (Tx6)
      bool covered {false};     // gia' in sospeso (OwedLogs) o col 73 in aria: lo registrano loro
      bool closing {false};     // il programma si chiude
      qint64 ageMs {0};         // dall'ultima conferma
    };

    inline LeftBehind leftBehind (Waiting73 const& s)
    {
      if (s.covered && !s.closing) return LeftBehind::No;
      if (s.dxBase.isEmpty ()) return LeftBehind::DxCleared;
      if (s.dxBase != s.base) return LeftBehind::OtherDx;
      if (s.cq) return LeftBehind::CqChosen;
      if (s.closing) return LeftBehind::Closing;
      return s.ageMs >= kConfirmedMs ? LeftBehind::Expired : LeftBehind::No;
    }

    inline char const * leftBehindName (LeftBehind w)
    {
      switch (w)
        {
        case LeftBehind::Expired: return "passati 2 minuti";
        case LeftBehind::CqChosen: return "scelto il CQ";
        case LeftBehind::DxCleared: return "DX call cancellato";
        case LeftBehind::OtherDx: return "scelta un'altra stazione";
        case LeftBehind::Replaced: return "altra conferma con una banda, un modo o una stazione diversi";
        case LeftBehind::Closing: return "il programma si chiude";
        default: return "in attesa";
        }
    }

    // Voce 621: il QSO del campo DX call gia' confermato da lui, coi dati presi ALL'ARRIVO della conferma. Chi lo registra piu'
    // tardi (clic su un altro, chiusura del programma) usa questi: intanto la banda o il modo possono essere cambiati
    template <class Data>
    class ConfirmedQso
    {
    public:
      // e' arrivata una conferma. signoff = la sequenza era gia' al mio 73: e' una ripetizione, valgono i dati della prima.
      // samePlace falso = banda o modo gia' cambiati (riga decodificata in ritardo): i dati di adesso sarebbero sbagliati.
      // Falso se il QSO non si puo' tenere
      template <class Capture>
      bool heard (QString const& base, qint64 nowMs, bool signoff, bool samePlace, Capture capture)
      {
        if (signoff && of (base, nowMs))
          {
            m_atMs = nowMs;
            return true;
          }
        m_data.reset ();
        m_base = base;
        m_atMs = nowMs;
        if (samePlace) m_data = capture ();
        m_waiting = samePlace;
        return samePlace;
      }

      Data const * of (QString const& base, qint64 nowMs, qint64 maxAgeMs = kConfirmedMs) const
      {
        return m_data && !base.isEmpty () && base == m_base && nowMs - m_atMs < maxAgeMs ? &*m_data : nullptr;
      }

      // Voce 649: il QSO che aspetta ancora il mio 73, a qualunque eta' (nullptr = nessuno, o gia' sistemato)
      Data const * waiting () const {return m_data && m_waiting ? &*m_data : nullptr;}
      // il mio 73 e' partito, o il log e' stato chiesto: non c'e' piu' niente da salvare. I dati restano (voce 621)
      void settle () {m_waiting = false;}
      QString const& base () const {return m_base;}
      qint64 ageMs (qint64 nowMs) const {return nowMs - m_atMs;}

    private:
      bool m_waiting {false};
      QString m_base;
      qint64 m_atMs {0};
      std::optional<Data> m_data;
    };

    // Voce 621: il mio 73 parte adesso in place; il QSO confermato era in heldPlace. Vero = e' quello di prima, rimasto indietro
    // col cambio di banda: va nel log coi dati di allora. Se qui ho gia' mandato un rapporto e' un QSO nuovo
    inline bool closesElsewhere (QString const& heldPlace, QString const& place, QString const& reportPlace)
    {
      return !heldPlace.isEmpty () && heldPlace != place && reportPlace != place;
    }

    // Voce 649: con la stessa stazione, il QSO di adesso (place) e' un altro da quello confermato in heldPlace? Si', se qui le ho
    // gia' mandato un rapporto: tutti e due vanno nel log
    inline bool anotherQsoHere (QString const& heldPlace, QString const& place, QString const& reportPlace)
    {
      return !heldPlace.isEmpty () && heldPlace != place && reportPlace == place;
    }

    // Voce 555: registrazione in attesa della fine del periodo di TX (RR73/73 entrato in aria a periodo iniziato).
    // Se il messaggio in aria cambia ancora l'attesa si annulla (nbmTxSwitchInAir): quell'RR73 non e' mai finito. Se
    // cambia solo il campo DX call l'RR73 finisce lo stesso: si registra coi dati presi quando l'attesa e' nata, mai
    // con quelli della stazione nuova.
    struct PendingLog
    {
      QString call;              // vuoto = niente in attesa
      bool automatic {false};    // argomenti di scheduleLogQso
      bool noDialog {false};
      bool active () const {return !call.isEmpty ();}
    };

    // La riga e' una conferma di fine QSO (RR73, RRR, 73)? to e from come sono scritti, senza <>. Nel messaggio composto
    // «IC8TEM RR73; JA1XYZ <K1ABC> -08» l'RR73 e' per il primo e lo manda chi sta fra <>. from vuoto = non lo e'.
    struct Confirmation
    {
      QString to;
      QString from;
    };

    inline Confirmation confirmation (QString msg)
    {
      msg.remove ('<').remove ('>');
      auto const semi = msg.indexOf (QLatin1String ("; "));
      if (semi >= 0)
        {
          auto const a = msg.left (semi).split (' ', Qt::SkipEmptyParts), b = msg.mid (semi + 2).split (' ', Qt::SkipEmptyParts);
          if (a.size () != 2 || a[1] != QLatin1String ("RR73") || b.size () < 2 || b[1] == QLatin1String ("...")) return {};
          return {a[0], b[1]};
        }
      auto const w = msg.split (' ', Qt::SkipEmptyParts);
      if (w.size () < 3 || w[1] == QLatin1String ("...")
          || (w[2] != QLatin1String ("RR73") && w[2] != QLatin1String ("RRR") && w[2] != QLatin1String ("73"))) return {};
      return {w[0], w[1]};
    }

    // QSO il cui messaggio finale (il mio RR73 o 73) si e' interrotto o e' partito troppo tardi. Regola del 22/12, come la
    // voce 225 (il QSO e' completo all'RR73 ricevuto dopo il mio R+rapporto, anche senza il mio 73):
    //  1. confermato da lui (RR73, RRR o 73 a me): si registra lo stesso;
    //  2. senza la sua conferma resta fuori dal registro; se arriva dopo, si registra in quel momento;
    //  3. una volta sola, coi dati presi allora (Data), mai quelli della stazione cliccata dopo.
    // Ogni voce esce dall'elenco quando si registra. base = nominativo base.
    template <class Data>
    class OwedLogs
    {
    public:
      struct Entry
      {
        QString base;
        bool noDialog {false};    // era il mio RR73 (voce 5: senza finestra di conferma)
        bool confirmed {false};
        qint64 atMs {0};
        Data data;
        bool is73 {false};        // l'ultimo messaggio finale era il mio 73, non l'RR73
      };

      void add (Entry e)
      {
        if (e.base.isEmpty ()) return;
        if (auto const old = take (e.base))
          {
            e.noDialog = e.noDialog || old->noDialog;
            e.confirmed = e.confirmed || old->confirmed;
          }
        m_list << std::move (e);
      }

      std::optional<Entry> take (QString const& base)
      {
        for (int i = 0; i < m_list.size (); ++i)
          if (m_list[i].base == base) return m_list.takeAt (i);
        return {};
      }

      bool contains (QString const& base) const
      {
        return std::any_of (m_list.cbegin (), m_list.cend (), [&base] (Entry const& e) {return e.base == base;});
      }

      // chi e' in sospeso (voce 588: il filtro a priori non deve trattenere la sua conferma)
      QStringList bases () const
      {
        QStringList out;
        for (auto const& e : m_list) out << e.base;
        return out;
      }

      // e' arrivata la sua conferma: la voce da registrare adesso, se c'e' (non oltre 10 minuti dopo). stillSending = la TX
      // e' accesa verso di lui: il mio 73 tagliato sta per ripartire intero e lo registra quello (registrare adesso
      // spegnerebbe la TX), la voce resta segnata come confermata
      std::optional<Entry> heard (QString const& base, qint64 nowMs, bool stillSending = false)
      {
        if (stillSending)
          for (auto& x : m_list)
            if (x.base == base && x.is73) {x.confirmed = true; return {};}
        auto e = take (base);
        if (e && nowMs - e->atMs >= 600000) return {};
        return e;
      }

      // le voci gia' confermate, da registrare senza aspettare altro; keep = stazione a cui il messaggio finale si sta
      // ancora mandando (il 73 intero la registrera'), minAgeMs = solo quelle ferme da tanto
      QList<Entry> ready (QString const& keep, qint64 nowMs, qint64 minAgeMs = 0)
      {
        QList<Entry> out;
        for (int i = m_list.size () - 1; i >= 0; --i)
          if (m_list[i].confirmed && (keep.isEmpty () || m_list[i].base != keep) && nowMs - m_list[i].atMs >= minAgeMs)
            out.prepend (m_list.takeAt (i));
        return out;
      }

      // voce 585: chi resta in sospeso (alla chiusura si scrive nel registro verboso, non si perde in silenzio)
      QStringList waiting () const
      {
        QStringList out;
        for (auto const& e : m_list) out << e.base;
        return out;
      }

    private:
      QList<Entry> m_list;
    };

    // la TX e' arrivata almeno in fondo ai simboli dati? endS = secondi dall'inizio del SUO periodo (anche
    // oltre la durata del periodo, se la finestra era ferma e la fine si legge tardi). Tx 1° cambiato a mano, watchdog o clic su chi trasmette nel mio periodo la
    // tagliano prima: l'RR73 non e' arrivato
    inline bool txComplete (QString const& mode, double endS)
    {
      return endS >= lastUsefulStartS (mode, 0.0) + (mode == QLatin1String ("FT4") ? 0.048 : 0.16) + latencyS ();
    }

    inline bool logAtTxEnd (PendingLog const& p, bool halted, bool complete)
    {
      return p.active () && !halted && complete;
    }

    // Voce 555: rapporto che la riga cliccata portava a ME («IC8TEM K1ABC -12», «... R-12»), vuoto se non c'e'. Al
    // cambio di stazione in corsa il QSO nuovo parte da questo, non dal rapporto ricevuto dalla stazione di prima.
    inline QString reportToMe (QString const& message, QString const& myCall, QString const& myBase)
    {
      auto msg = message;
      auto const semi = msg.indexOf (QLatin1String ("; "));   // messaggio composto: vale la seconda parte
      if (semi >= 0) msg = msg.mid (semi + 2);
      auto const w = msg.remove ('<').remove ('>').split (' ', Qt::SkipEmptyParts);
      if (w.size () < 3 || (w[0] != myCall && w[0] != myBase)) return {};
      auto r = w[2];
      if (r.startsWith ('R')) r.remove (0, 1);
      if (r.size () != 3 || (r[0] != '+' && r[0] != '-') || !r[1].isDigit () || !r[2].isDigit ()) return {};
      return r;
    }

    // IC8TEM-Claude (22/12, voce 643, revisione): il rapporto ricevuto del QSO in corso: quello di reportToMe, solo se la riga viene
    // dal mio DX (dxBase; vuoto = nessun QSO). DecodedText::report lo prende anche dalla riga del mio DX per un'altra stazione:
    // il 15/12 A33AA mi aveva dato +11, poi la riga tardiva «R6NA A33AA +12 (L)» e nel log c'e' +12
    inline QString reportFromDx (QString const& message, QString const& myCall, QString const& myBase, QString const& dxBase)
    {
      // la base puo' stare anche in mezzo: SV8/LB9CJ/P
      auto const is = [] (QString const& call, QString const& base) {return !base.isEmpty () && call.split ('/').contains (base);};
      auto msg = message.mid (message.indexOf (QLatin1String ("; ")) + 1);   // messaggio composto: vale la seconda parte
      auto const w = msg.remove ('<').remove ('>').split (' ', Qt::SkipEmptyParts);
      if (!dxBase.isEmpty () && !is (w.value (1), dxBase)) return {};
      // modi a 72 bit: un DX composto mi risponde con «DE PJ4/K1ABC R-10», come nella decodifica normale
      bool const mine = is (w.value (0), myBase) || (!dxBase.isEmpty () && w.value (0) == QLatin1String ("DE"));
      return reportToMe (message, mine ? w.value (0) : myCall, myBase);
    }

    // IC8TEM-Claude (23/12, voce 674): di chi sono i rapporti del QSO in corso. Dove il QSO passa senza rapporti numerici (JT65
    // con OOO/RO, Q65 Pile-up) nessuno li riscrive, e nel log della stazione nuova finivano quelli della stazione di prima.
    // Vero quando il campo DX call passa a un'altra stazione, o si svuota: i rapporti non valgono piu'. Non da vuoto a un
    // nominativo: il rapporto di chi mi chiama puo' essere arrivato prima. Scrivere o cancellare una lettera alla volta in
    // fondo al nominativo non e' un'altra stazione finche' quello che si legge ne resta l'inizio (o viceversa)
    class ReportOwner
    {
    public:
      // call = testo del campo, base = il suo nominativo base
      bool changed (QString const& call, QString const& base)
      {
        auto const now = call.trimmed ().toUpper ();
        auto const nowBase = base.trimmed ().toUpper ();
        auto const last = last_;
        last_ = now;
        if (owner_.isEmpty () || now.isEmpty ())
          {
            bool const left = !owner_.isEmpty ();
            owner_ = now;
            ownerBase_ = nowBase;
            return left;
          }
        bool const same = nowBase == ownerBase_;
        bool const typing = qAbs (now.size () - last.size ()) == 1 && (now.startsWith (last) || last.startsWith (now))
          && (now.startsWith (owner_) || owner_.startsWith (now));
        if (same || now.size () > owner_.size () || !typing)   // cancellando resta il nominativo intero di prima
          {
            owner_ = now;
            ownerBase_ = nowBase;
          }
        return !same && !typing;
      }

    private:
      QString owner_;       // stazione dei rapporti
      QString ownerBase_;
      QString last_;        // testo di prima
    };

    // Voce 555: frequenza audio dell'onda rifatta a TX in corso. Con lo split («Rig» o «Fake It») il programma tiene
    // l'audio fra 1500 e 2000 Hz spostando il dial, ma a meta' trasmissione il dial non si muove: con «Hold Tx Freq»
    // spento la frequenza della stazione nuova puo' cadere fuori dalla banda passante del trasmettitore. In quel caso
    // per questo periodo si resta sulla frequenza gia' in aria; al periodo dopo dial e audio sono quelli giusti.
    double constexpr kTxAudioMinHz = 300.0;
    double constexpr kTxAudioMaxHz = 2700.0;

    inline double audioForSwitch (double wantedHz, double inAirHz, bool split)
    {
      if (!split || inAirHz <= 0.0) return wantedHz;
      return wantedHz >= kTxAudioMinHz && wantedHz <= kTxAudioMaxHz ? wantedHz : inAirHz;
    }

    inline char const * kindName (Kind k)
    {
      switch (k)
        {
        case Kind::Same: return "uguale";
        case Kind::Exact: return "esatto";
        case Kind::Mixed: return "misto";
        case Kind::Late: return "tardi, intero al periodo dopo";
        default: return "troppo tardi";
        }
    }
  }
}
