// NBMODES-IC8TEM - preimpostazioni Q65 per uso e avvisi sulle impostazioni (GPLv3)
// IC8TEM-Claude (10/12, voce 193 = proposta Q1 di studi/PROPOSTE-Q65.md, IC8TEM: «Q1 Q2 Q5 Q7 sono d'accordo»):
// il Q65 rende al massimo solo con periodo, sottomodo, F Tol e Max Drift giusti per la propagazione. Valori dai
// documenti raccolti da IC8TEM: Quick-Start Guide (K1JT e altri, p.2 sottomodi consigliati, p.4 media e Auto Clear),
// Aircraft scatter a 10 GHz (VK7MO/W3SZ, p.6: 15B, Tx 1000 Hz, Max Drift 50, F Tol 200), Primer per l'EME a
// microonde (p.10 F Tol 100, p.23 60D/60E a 10/24 GHz, p.24 Tx 700 Hz per 15C/30D/60E e 15 s inadatto all'EME),
// guida W7GJ per le DXpedition EME (60A). Funzioni pure: le prova test_nbm_q65_presets.
#ifndef NBM_Q65_PRESETS_HPP
#define NBM_Q65_PRESETS_HPP

#include <QCoreApplication>
#include <QString>
#include <QStringList>
#include <QVector>
#include <cmath>

namespace nbm
{
  namespace q65preset
  {
    // IC8TEM-Claude (22/12, voce 558): sottomodo piu' largo di ogni periodo (0 = A ... 5 = F), come in WSJT-X
    inline int maxSubmode (int period)
    {
      switch (period)
        {
        case 15: return 2;
        case 30: return 3;
        case 120: return 5;
        default: return 4;
        }
    }

    struct Preset
    {
      char const * id;       // chiave fissa (registro, prove)
      char const * label;    // testo del menu, tradotto con il contesto «NbmQ65Presets»
      int period;            // s
      int submode;           // 0 = A ... 4 = E
      int ftol;              // Hz
      int maxDrift;          // 0..50
      int txHz;              // frequenza TX audio
      bool emeDelay;         // «Decode after EME delay»
      bool averaging;        // media fra periodi
      bool autoClear;        // Auto Clear Avg dopo una decodifica
    };

    // Tx 700 Hz per i sottomodi piu' larghi (Primer p.24), altrimenti 1000 Hz (Aircraft scatter p.6, Primer p.24)
    inline QVector<Preset> const& all ()
    {
      static QVector<Preset> const t {
        {"iono6",   QT_TRANSLATE_NOOP ("NbmQ65Presets", "6 m ionoscatter (30A)"),            30, 0, 100,  0, 1000, false, true, true},
        {"tep6",    QT_TRANSLATE_NOOP ("NbmQ65Presets", "6 m TEP (30C)"),                     30, 2, 100,  0, 1000, false, true, true},
        {"qrp6",    QT_TRANSLATE_NOOP ("NbmQ65Presets", "6 m QRP ionoscatter (120E)"),       120, 4, 100,  0, 1000, false, true, true},
        {"iono2",   QT_TRANSLATE_NOOP ("NbmQ65Presets", "2 m ionoscatter (60C)"),             60, 2, 100,  0, 1000, false, true, true},
        {"eme6",    QT_TRANSLATE_NOOP ("NbmQ65Presets", "EME 6 m and 2 m (60A)"),             60, 0, 100,  0, 1000, true,  true, true},
        {"eme70",   QT_TRANSLATE_NOOP ("NbmQ65Presets", "EME 70 cm (60B)"),                   60, 1, 100,  0, 1000, true,  true, true},
        {"eme23",   QT_TRANSLATE_NOOP ("NbmQ65Presets", "EME 23 cm (60C)"),                   60, 2, 100,  0, 1000, true,  true, true},
        {"eme3",    QT_TRANSLATE_NOOP ("NbmQ65Presets", "EME 3 cm (60D)"),                    60, 3, 100,  0, 1000, true,  true, true},
        {"eme125",  QT_TRANSLATE_NOOP ("NbmQ65Presets", "EME 1.25 cm (60E)"),                 60, 4, 100,  0,  700, true,  true, true},
        {"tropo3",  QT_TRANSLATE_NOOP ("NbmQ65Presets", "10 GHz tropo and rain scatter (60D)"), 60, 3, 100, 0, 1000, false, true, true},
        {"air",     QT_TRANSLATE_NOOP ("NbmQ65Presets", "Aircraft scatter (15B, Max Drift 50)"), 15, 1, 200, 50, 1000, false, true, true},
      };
      return t;
    }

    inline Preset const * find (QString const& id)
    {
      for (auto const& p : all ()) if (id == QLatin1String (p.id)) return &p;
      return nullptr;
    }

    // larghezza occupata (Hz) dal segnale: 65 toni; sottomodo A da Quick-Start p.1, ogni lettera raddoppia (p.2)
    inline double bandwidthHz (int period, int submode)
    {
      double a = 0.;
      switch (period)
        {
        case 15: a = 433.; break;
        case 30: a = 217.; break;
        case 60: a = 108.; break;
        case 120: a = 49.; break;
        case 300: a = 19.; break;
        default: return 0.;
        }
      return a * double (1 << qBound (0, submode, 5));
    }

    // IC8TEM-Claude (24/12, voce 776, IC8TEM: «in q65 permetti pure la valutazione delle derive per airscatter»):
    // la casella Max Drift non e' in Hz/s: conta di quante volte la velocita' di simbolo si sposta il segnale in una
    // trasmissione (85 simboli). Q65-15: 1 = 6,7 Hz in 12,75 s = 0,52 Hz/s
    inline double symbolSeconds (int period)
    {
      switch (period)
        {
        case 15: return 0.15;
        case 30: return 0.3;
        case 60: return 0.6;
        case 120: return 16000. / 12000.;
        case 300: return 41472. / 12000.;
        default: return 0.;
        }
    }

    // spostamento (Hz) in una trasmissione, con la deriva in Hz/s
    inline double shiftHz (double driftHzS, int period) {return driftHzS * 85. * symbolSeconds (period);}

    // Max Drift da usare per una deriva prevista: 0 oppure 50. Misurato col simulatore (Q65-15B, 40 trasmissioni a caso):
    // sotto 2 passi (1 Hz/s in Q65-15) lo 0 legge di piu', 84 contro 63 a -20 dB fra 0 e 0,8 Hz/s; sopra serve la ricerca, e
    // col nominativo del DX noto aiuta solo il 50, che ha una ricerca sua (5 Hz/s, -23 dB: 0 con 0-10, 10 con 50)
    inline int maxDriftFor (double driftHzS, int period)
    {
      double const steps = std::fabs (shiftHz (driftHzS, period)) * symbolSeconds (period);
      return steps < 2. ? 0 : 50;
    }

    struct State
    {
      double dialHz {0.};
      int period {60};
      int submode {0};
      int txHz {1000};
      int ftol {100};
      int maxDrift {0};
      bool emeDelay {false};
      bool slowPc {false};    // 2 core o meno
    };

    constexpr int filterTopHz {2700};   // filtro SSB tipico della radio

    inline QString tr (char const * s) {return QCoreApplication::translate ("NbmQ65Presets", s);}

    // avvisi da mostrare all'operatore (vuoto = tutto a posto)
    inline QStringList warnings (State const& s)
    {
      QStringList w;
      int const top = int (s.txHz + bandwidthHz (s.period, s.submode) + 0.5);
      if (top > filterTopHz)
        w << tr ("TX signal reaches %1 Hz: above ~%2 Hz the radio's SSB filter cuts the upper tones, lower Tx Hz")
               .arg (top).arg (filterTopHz);
      if (s.dialHz >= 5.0e9 && s.period == 15 && s.maxDrift == 0)
        w << tr ("Max Drift 0 with 15 s above 5 GHz: aircraft scatter Doppler needs Max Drift 50");
      if (s.emeDelay && s.period == 15)
        w << tr ("15 s periods are not recommended on EME: use 60 s");
      if (s.slowPc && s.ftol > 200)
        w << tr ("F Tol %1 Hz is wide for this PC: decoding takes longer, 100-200 Hz is usually enough").arg (s.ftol);
      return w;
    }
  }
}

#endif
