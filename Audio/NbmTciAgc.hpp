#ifndef NBM_TCI_AGC_HPP_
#define NBM_TCI_AGC_HPP_

// NBMODES-IC8TEM (voce 91, proposta di IZ0JNY): regolatore lento del guadagno di ricezione via TCI
// («Consenti a NBMODES di regolare l'AGC», spenta di serie).
//
// Logica pura, senza Qt né radio: la finestra principale gli passa il livello della barretta
// (dB della scala di WSJT-X, lo stesso m_px dello strumento) e a fine periodo chiede un passo
// in dB; il trasporto TCI lo applica al valore agc_gain letto dalla radio, entro i limiti.
//
//  - agisce solo in ricezione: un periodo con anche solo un istante di TX (o di sintonia) si scarta;
//  - un solo passo ogni N periodi buoni (periodsPerStep), mai più di maxStepDb per volta;
//  - isteresi: comincia a correggere quando la media esce da target ± startDb e smette quando
//    rientra in target ± stopDb (stopDb < startDb), così il guadagno non oscilla attorno al bordo;
//  - sovraccarico (picco >= overloadPeakDb): passo in giù anche dentro la fascia;
//  - limiti: il guadagno resta entro [minGain, maxGain] (TCI: valore iniziale ± rangeDb).

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <string>

namespace nbm
{
  namespace tciagc
  {
    struct Params
    {
      float targetDb {30.f};        // rumore di fondo consigliato (0 dB della barra MS, fascia «OK» 20-45)
      float startDb {6.f};          // fuori da target ± startDb si comincia a correggere
      float stopDb {3.f};           // dentro target ± stopDb si smette
      int maxStepDb {3};            // passo massimo per volta
      int periodsPerStep {2};       // un passo ogni N periodi di sola ricezione
      float overloadPeakDb {85.f};  // picco oltre il quale si scende comunque
      int rangeDb {20};             // escursione massima attorno al guadagno trovato all'avvio
    };

    struct State
    {
      double sum {0.};        // somma dei livelli del periodo in corso
      int samples {0};        // letture nel periodo in corso
      float peak {0.f};       // picco del periodo in corso
      bool txSeen {false};    // nel periodo in corso c'è stata TX: periodo da scartare
      double windowSum {0.};  // medie dei periodi buoni accumulati
      float windowPeak {0.f};
      int periods {0};        // periodi buoni accumulati
      bool correcting {false};  // isteresi: correzione in corso
    };

    // una lettura della barretta (chiamata a ogni mezzo simbolo)
    inline void feed (State & s, float levelDb, float peakDb, bool transmitting)
    {
      if (transmitting) {s.txSeen = true; return;}
      s.sum += levelDb;
      ++s.samples;
      s.peak = std::max (s.peak, peakDb);
    }

    inline void reset (State & s) {s = State {};}

    // fine periodo: ritorna il passo in dB da applicare (0 = nessuno; positivo = più guadagno)
    inline int endPeriod (State & s, Params const& p, bool enabled)
    {
      bool const good = enabled && !s.txSeen && s.samples > 0;
      float const avg = s.samples > 0 ? float (s.sum / s.samples) : 0.f;
      float const peak = s.peak;
      s.sum = 0.; s.samples = 0; s.peak = 0.f;
      bool const tx = s.txSeen;
      s.txSeen = false;
      if (!enabled || tx)
        {
          // spento o TX nel periodo: si ricomincia a contare da capo, niente passo
          s.windowSum = 0.; s.windowPeak = 0.f; s.periods = 0;
          if (!enabled) s.correcting = false;
          return 0;
        }
      if (!good) return 0;
      s.windowSum += avg;
      s.windowPeak = std::max (s.windowPeak, peak);
      if (++s.periods < std::max (1, p.periodsPerStep)) return 0;

      float const mean = float (s.windowSum / s.periods);
      float const wpeak = s.windowPeak;
      s.windowSum = 0.; s.windowPeak = 0.f; s.periods = 0;

      int const maxStep = std::max (1, p.maxStepDb);
      if (wpeak >= p.overloadPeakDb)
        {
          s.correcting = true;
          return -maxStep;
        }
      float const err = p.targetDb - mean;
      float const aerr = std::fabs (err);
      if (s.correcting ? aerr <= p.stopDb : aerr <= p.startDb)
        {
          s.correcting = false;
          return 0;
        }
      s.correcting = true;
      int step = int (std::lround (err));
      if (step == 0) step = err > 0 ? 1 : -1;
      return std::max (-maxStep, std::min (maxStep, step));
    }

    // applica il passo al guadagno attuale, entro i limiti
    inline int applyStep (int currentGain, int stepDb, int minGain, int maxGain)
    {
      if (minGain > maxGain) std::swap (minGain, maxGain);
      long const v = long (currentGain) + stepDb;
      return int (std::max (long (minGain), std::min (long (maxGain), v)));
    }

    // IC8TEM-Claude (11/12, voce 256, IC8TEM: «da 250 a 255, poi anche 256», JTDX 2.2.160 rc4 «AGC value saved and
    // restored per band»): guadagno RX ricordato per banda (solo nella sessione, solo con la regolazione automatica).
    // Al cambio di banda si salva il guadagno della banda lasciata e, se la nuova e' gia' stata visitata, si ritorna
    // il suo (entro i limiti di sempre); altrimenti si resta dove si e' e la regolazione lenta fa il resto.
    struct BandMemory
    {
      std::string band;                    // banda attuale
      std::map<std::string, int> gain;     // guadagno lasciato su ogni banda
    };

    inline std::optional<int> switchBand (BandMemory & m, std::string const& newBand, bool known, bool manual,
                                          int currentGain, int minGain, int maxGain)
    {
      if (newBand == m.band) return std::nullopt;
      if (known && !manual && !m.band.empty ()) m.gain[m.band] = currentGain;
      m.band = newBand;
      if (!known || manual || newBand.empty ()) return std::nullopt;
      auto const it = m.gain.find (newBand);
      if (it == m.gain.end ()) return std::nullopt;
      int const v = applyStep (it->second, 0, minGain, maxGain);
      if (v == currentGain) return std::nullopt;
      return v;
    }
  }
}

#endif
