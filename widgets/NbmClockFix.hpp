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
  }
}

#endif
