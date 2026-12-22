#ifndef NBM_CLOCK_FIX_HPP
#define NBM_CLOCK_FIX_HPP

// IC8TEM-Claude (9/12, COMMIT-MANCANTI voce 2 «Orologio/DT: popup e correzione»).
// Avviso nel riquadro Attivita' di banda quando l'orologio del PC e' fuori (scarto NTP o DT medio delle
// decodifiche oltre ±0,5 s) e correzione dell'ora usata da NBMODES: l'orologio di Windows non si tocca,
// si sposta solo l'istante in cui il programma fa cominciare i periodi in ricezione (Detector),
// in trasmissione (Modulator, guiUpdate) e l'ora UTC data al decoder.
//
// Segno: correzione positiva = PC avanti, l'ora corretta e' «ora del PC - correzione».
// Lo scarto NTP (NtpCheck::offsetSeconds) e il DT medio delle decodifiche hanno lo stesso segno:
// col PC avanti di x secondi i periodi cominciano x secondi prima e i segnali arrivano con DT +x.
//
// Solo intestazione: la usano wsjt_qt (Detector, Modulator), la finestra e la prova test_nbm_clockfix.

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

#include <algorithm>
#include <atomic>
#include <cmath>

namespace nbm
{
  namespace clockfix
  {
    constexpr double kWarnSeconds = 0.5;     // FT8/FT4 vogliono l'orologio entro ±0,5 s (manuale, cap. Stato)
    constexpr double kNtpAlways = 1.0;       // oltre 1 s di NTP si avvisa anche se il DT sembra buono
    constexpr double kNtpMaxDelay = 0.5;     // misura NTP buona solo con ritardo di rete sotto 0,5 s
    constexpr double kMaxCorrection = 3.0;   // la correzione non va oltre ±3 s (oltre: sistemare Windows)
    constexpr int kMinDecodes = 3;           // un periodo conta per il DT solo con almeno 3 decodifiche
    constexpr int kMinPeriods = 3;           // e il DT e' pronto dopo 3 periodi buoni
    constexpr int kKeepPeriods = 8;          // mediana sugli ultimi 8 periodi

    // correzione in millisecondi, letta dal thread dell'audio (Detector, Modulator) e scritta dalla finestra
    inline std::atomic<qint64>& correctionMs ()
    {
      static std::atomic<qint64> v {0};
      return v;
    }
    inline double correctionSeconds () {return correctionMs ().load (std::memory_order_relaxed) / 1000.;}
    inline qint64 fromPc (qint64 pcMs) {return pcMs - correctionMs ().load (std::memory_order_relaxed);}
    inline qint64 nowMs () {return fromPc (QDateTime::currentMSecsSinceEpoch ());}
    inline QDateTime nowUtc () {return QDateTime::fromMSecsSinceEpoch (nowMs (), Qt::UTC);}

    // IC8TEM-Claude (22/12, voce 590, controllo incrociato della 1.13): «hhmmss» d'inizio del periodo che contiene
    // clockMs. Si passa l'ora corretta (nowMs, nbmDecodeClockMs), mai quella di Windows: col PC avanti di 1 s la fine
    // della ricezione, a 14,4 s, per Windows e' gia' nel periodo dopo.
    inline QString periodUtc (qint64 clockMs, double trPeriodS)
    {
      qint64 const per = trPeriodS > 0. ? qRound64 (trPeriodS * 1000.) : 15000;
      return QDateTime::fromMSecsSinceEpoch (clockMs / per * per, Qt::UTC).toString (QStringLiteral ("hhmmss"));
    }
    // «yyMMdd» del periodo utc («hhmmss») appena finito quando l'ora e' clockMs: a cavallo della mezzanotte e' ieri
    inline QString periodDate (qint64 clockMs, QString const& utc)
    {
      auto const t = QDateTime::fromMSecsSinceEpoch (clockMs, Qt::UTC);
      return t.date ().addDays (utc > t.toString (QStringLiteral ("hhmmss")) ? -1 : 0).toString (QStringLiteral ("yyMMdd"));
    }

    // la correzione si limita a ±3 s e si arrotonda ai 10 ms
    inline double clampCorrection (double s)
    {
      s = qBound (-kMaxCorrection, s, kMaxCorrection);
      return std::round (s * 100.) / 100.;
    }
    inline void setCorrectionSeconds (double s) {correctionMs ().store (qRound64 (clampCorrection (s) * 1000.));}

    // Posizione nel periodo per il Modulator: un avvio negli ultimi secondi del periodo e' un avvio in anticipo
    // sul periodo che sta per cominciare (succede con la correzione: la TX parte col PC, il periodo corretto no).
    // Ritorna i ms da aggiungere di silenzio (>0) o da saltare (<0) rispetto al ritardo nominale delayMs.
    // earlyMs = quanto prima della fine del periodo si considera anticipo (0 senza correzione: come WSJT-X).
    inline qint64 earlyWindowMs () {qint64 const c = correctionMs ().load (std::memory_order_relaxed); return c ? qAbs (c) + 500 : 0;}
    inline qint64 startShiftMs (qint64 msIntoPeriod, qint64 periodMs, qint64 delayMs, qint64 earlyMs)
    {
      if (earlyMs > 0 && periodMs > 2 * earlyMs && msIntoPeriod > periodMs - earlyMs)
        return delayMs + (periodMs - msIntoPeriod);   // in anticipo: silenzio fino al ritardo nominale
      return delayMs - msIntoPeriod;                    // >0 silenzio, <0 in ritardo: si salta l'inizio
    }

    // DT medio dei periodi: mediana degli ultimi periodi con almeno 3 decodifiche (un periodo con una stazione
    // sola e fuori tempo non sposta niente). Va svuotato quando cambia la correzione o il modo.
    class DtTracker
    {
    public:
      void addPeriod (double meanDt, int decodes)
      {
        if (decodes < kMinDecodes || !std::isfinite (meanDt)) return;
        dts_.append (meanDt);
        if (dts_.size () > kKeepPeriods) dts_.removeFirst ();
      }
      void clear () {dts_.clear ();}
      int periods () const {return dts_.size ();}
      bool ready () const {return dts_.size () >= kMinPeriods;}
      double median () const
      {
        if (dts_.isEmpty ()) return 0.;
        auto v = dts_;
        std::sort (v.begin (), v.end ());
        int const n = v.size ();
        return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.;
      }
    private:
      QVector<double> dts_;
    };

    enum class Source {None, Ntp, Dt};

    struct Measures
    {
      bool ntpValid {false};
      double ntpOffset {0.};      // s, positivo = PC avanti, misurato sull'orologio del PC (senza correzione)
      double ntpDelay {0.};       // s, ritardo di rete della misura
      bool dtReady {false};
      double dtMedian {0.};       // s, DT medio misurato con la correzione in uso
      double correction {0.};     // s, correzione in uso
    };

    struct Advice
    {
      bool warn {false};
      Source source {Source::None};
      double error {0.};          // s, quanto e' ancora fuori l'ora usata (positivo = avanti)
      double suggested {0.};      // s, correzione totale proposta
      bool canFix {false};        // la correzione proposta cambia qualcosa (non e' gia' al limite di ±3 s)
    };

    inline bool ntpUsable (Measures const& m) {return m.ntpValid && m.ntpDelay >= 0. && m.ntpDelay < kNtpMaxDelay;}

    // Regole:
    // - il DT e' quello che conta per decodificare: DT pronto e oltre ±0,5 s -> avviso; si propone la correzione
    //   NTP se anche NTP e' fuori (e' l'orologio), altrimenti quella dal DT (ritardo dell'audio o NTP assente);
    // - DT non ancora pronto (pochi segnali): avviso se NTP e' fuori di oltre 0,5 s;
    // - NTP fuori di oltre 1 s: avviso sempre (in TX gli altri ci sentono fuori tempo anche se noi decodifichiamo).
    inline Advice advise (Measures const& m, double warnAt = kWarnSeconds)
    {
      Advice a;
      bool const ntp = ntpUsable (m);
      double const ntpErr = m.ntpOffset - m.correction;
      auto fromNtp = [&] {a.warn = true; a.source = Source::Ntp; a.error = ntpErr; a.suggested = clampCorrection (m.ntpOffset);};
      auto fromDt = [&] {a.warn = true; a.source = Source::Dt; a.error = m.dtMedian; a.suggested = clampCorrection (m.correction + m.dtMedian);};
      if (m.dtReady && std::fabs (m.dtMedian) > warnAt)
        {
          if (ntp && std::fabs (ntpErr) > warnAt) fromNtp (); else fromDt ();
        }
      else if (ntp && std::fabs (ntpErr) > (m.dtReady ? kNtpAlways : warnAt)) fromNtp ();
      // una correzione che non cambia niente (gia' al limite di ±3 s) non si propone, l'avviso resta
      a.canFix = a.warn && std::fabs (a.suggested - m.correction) >= 0.01;
      return a;
    }

    // IC8TEM-Claude (17/12, IC8TEM: «potresti anche fare direttamente l'applicazione della correzione ntp? ...
    // se non trovi ntp funzionante, puoi anche verificare con il DT medio dalle decodifiche ed applicare le
    // correzioni»): la correzione automatica parte da NTP quando un server risponde; dal DT medio solo quando
    // NTP non ha nessuna misura buona (nessun server risponde da oltre 30 minuti, o non ha mai risposto). Con NTP che
    // risponde, anche lento (ritardo di rete oltre 0,5 s: misura poco sicura), il DT non corregge da solo: avvisa.
    // Con NTP buono e DT fuori l'orologio e' a posto (ritardo dell'audio della scheda o della radio): spostare anche
    // la TX la manderebbe fuori tempo, quindi si avvisa e la correzione resta un clic dell'operatore.
    inline bool autoApplies (Measures const& m, Advice const& a)
    {
      if (!a.warn || !a.canFix) return false;
      if (a.source == Source::Ntp) return true;
      return !m.ntpValid;
    }

    // Voce 476, paletti della generale: un passo automatico ha un limite, diverso nei due versi (revisione 17/12).
    // La correzione cambia all'inizio del periodo (safeMoment). Correzione che sale (PC avanti): l'ora del programma
    // torna indietro e il periodo appena cominciato riparte da capo al confine nuovo, senza perdere niente: fino a 1 s.
    // Correzione che scende (PC indietro): l'ora salta avanti, il periodo in corso comincia in ritardo e finisce prima
    // (meno campioni per la passata finale): fino a 0,5 s, che FT8 e FT4 reggono. La correzione chiesta a mano no.
    constexpr double kMaxStepUp = 1.0;
    constexpr double kMaxStepDown = 0.5;
    inline double stepToward (double current, double target)
    {
      return clampCorrection (current + qBound (-kMaxStepDown, target - current, kMaxStepUp));
    }

    // Momento in cui la correzione puo' cambiare: mai in TX, Accorda o PTT e mai a meta' periodo, ma subito dopo il
    // confine del periodo (da 50 a 400 ms): la decodifica del periodo prima ha gia' tutti i suoi campioni, quello nuovo
    // ne ha ancora pochi e i segnali FT8/FT4 cominciano a 0,5 s. Se l'ora torna prima del confine il Detector riapre
    // il periodo una volta sola, al confine giusto; se resta dopo il confine il periodo va avanti (voce 580).
    // Periodi sotto 2 s (nessun modo in uso): mai.
    constexpr qint64 kSafeFromMs = 50;
    constexpr qint64 kSafeUntilMs = 400;
    constexpr qint64 kMinPeriodMs = 2000;
    inline bool safeMoment (qint64 msIntoPeriod, qint64 periodMs, bool transmitting)
    {
      if (transmitting || periodMs < kMinPeriodMs) return false;
      return msIntoPeriod >= kSafeFromMs && msIntoPeriod <= kSafeUntilMs;
    }
    // ms da aspettare per il prossimo momento buono (100 ms dentro la finestra)
    inline qint64 msToSafe (qint64 msIntoPeriod, qint64 periodMs)
    {
      qint64 const start = kSafeFromMs + 100;
      return msIntoPeriod <= start ? start - msIntoPeriod : periodMs - msIntoPeriod + start;
    }

    // DT delle decodifiche per l'orologio (voce 476): solo righe affidabili (non incerte «?», non a priori, non tardive),
    // SNR da -18 dB in su, |DT| fino a 2,5 s (oltre: EME o ritardi che non sono l'orologio), una riga per stazione;
    // un periodo conta con almeno 3 stazioni diverse e vale la MEDIANA dei loro DT; il DT dell'orologio e' la mediana
    // degli ultimi 8 periodi buoni (pronto dopo 3). Le passate successive del decoder sullo stesso periodo aggiungono
    // stazioni e aggiornano lo stesso periodo invece di contarlo due volte.
    constexpr int kMinSnr = -18;
    constexpr double kMaxLineDt = 2.5;
    constexpr int kMinStations = 3;

    inline double medianOf (QVector<double> v)
    {
      if (v.isEmpty ()) return 0.;
      std::sort (v.begin (), v.end ());
      int const n = v.size ();
      return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.;
    }

    class DtPeriods
    {
    public:
      bool addLine (QString const& period, QString const& call, double dt, int snr, bool reliable)
      {
        if (!reliable || period.isEmpty () || call.isEmpty () || snr < kMinSnr || !std::isfinite (dt)
            || std::fabs (dt) > kMaxLineDt || skip_.contains (period)) return false;
        auto & p = slot (period);
        for (auto const& s : p.calls) if (s == call) return false;   // una riga per stazione
        p.calls.append (call);
        p.dts.append (dt);
        return true;
      }
      void periodDone (QString const& period)
      {
        for (auto & p : list_)
          if (p.key == period && p.dts.size () >= kMinStations) {p.counted = true; p.value = medianOf (p.dts);}
      }
      void clear () {list_.clear (); skip_.clear ();}
      // dopo un cambio della correzione: si ricomincia e le righe dei periodi indicati (misurati, anche solo in parte,
      // con la correzione di prima: il periodo appena finito e quello appena cominciato) non contano
      void restart (QStringList const& skip) {list_.clear (); skip_ = skip;}
      int periods () const {int n = 0; for (auto const& p : list_) n += p.counted; return n;}
      bool ready () const {return periods () >= kMinPeriods;}
      double median () const
      {
        QVector<double> v;
        for (auto const& p : list_) if (p.counted) v.append (p.value);
        return medianOf (v);
      }
    private:
      struct P {QString key; QVector<QString> calls; QVector<double> dts; bool counted {false}; double value {0.};};
      P & slot (QString const& key)
      {
        for (auto & p : list_) if (p.key == key) return p;
        list_.append (P {key, {}, {}, false, 0.});
        // ultimi 8 periodi in ordine di arrivo (le chiavi hhmmss ripartono a mezzanotte: niente ordinamento per chiave)
        while (list_.size () > kKeepPeriods) list_.removeFirst ();
        return list_.last ();
      }
      QVector<P> list_;
      QStringList skip_;
    };

    // IC8TEM (17/12, voce 476): «Avvisa e corregge fino a 3 s». Oltre ±3 s la correzione resta a ±3 s e il popup
    // chiede di sistemare l'ora di Windows. Scarto totale dell'orologio = correzione in uso + quanto resta fuori.
    inline double totalOffset (Measures const& m, Advice const& a) {return m.correction + a.error;}
    inline bool atLimit (Measures const& m, Advice const& a)
    {
      return a.warn && !a.canFix && std::fabs (m.correction) >= kMaxCorrection - 0.005
        && std::fabs (totalOffset (m, a)) > kMaxCorrection;
    }

    // Cosa mostra il popup esterno (non piu' la riga dentro Attivita' di banda)
    enum class Popup {None, Applied, Warn};
    // applied = in questo giro e' appena partita una correzione automatica; hiddenAt = proposta chiusa con la ✕
    // (si ripresenta solo se la proposta cambia di oltre 0,2 s)
    inline Popup popupFor (Advice const& a, bool applied, double hiddenAt)
    {
      if (applied) return Popup::Applied;
      if (!a.warn) return Popup::None;
      if (std::fabs (a.suggested - hiddenAt) < 0.2) return Popup::None;
      return Popup::Warn;
    }
  }
}

#endif
