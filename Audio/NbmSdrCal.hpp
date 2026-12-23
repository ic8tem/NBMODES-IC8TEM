// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 392, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA): conti puri della sorgente SDR,
// senza Qt ne' MainWindow, cosi' si provano in tests/unit/common/test_nbm_sdr_cal.cpp.
//  - correzione in ppm dell'oscillatore dell'SDR (F2 dello studio memoria/studio-jtskimmer-funzioni.md): idea presa dal
//    dialogo «Frequency calibration» di JTSkimmer, conti riscritti da noi;
//  - pausa delle decodifiche SDR durante la propria TX (F20), con una coda dopo la fine della TX.
#ifndef NBM_SDR_CAL_HPP
#define NBM_SDR_CAL_HPP

#include <cmath>

namespace nbm
{
  namespace sdrcal
  {
    // Nell'SDR l'oscillatore locale e il campionamento vengono dallo stesso quarzo: se il quarzo corre di ppm parti per
    // milione, un segnale vero a S Hz (in FI) compare nell'I/Q come S/(1+ppm*1e-6). Per ascoltare S il canale va quindi
    // messo a S/(1+ppm*1e-6). Con ppm = 0 non cambia nulla.
    inline double correctIf (double ifHz, double ppm)
    {
      return ifHz / (1.0 + ppm * 1e-6);
    }

    // Calibrazione da un segnale noto (es. una stazione FT8 la cui nota vera e' nota, o una portante): dial in FI
    // (RF meno il LO del transverter o del convertitore, Hz: la correzione vale sulla FI, revisione), nota mostrata
    // dalla decodifica dell'SDR e nota vera. Con il ppm in uso ppmOld la frequenza mostrata e'
    // (dial + nota mostrata), quella vera (dial + nota vera): il nuovo ppm le fa coincidere.
    // Ritorna ppmOld se i dati non hanno senso (dial o frequenze non positive).
    inline double calibratePpm (double ppmOld, double dialHz, double shownAudioHz, double trueAudioHz)
    {
      double const shown = dialHz + shownAudioHz;
      double const real = dialHz + trueAudioHz;
      if (dialHz <= 0 || shown <= 0 || real <= 0) return ppmOld;
      return ((1.0 + ppmOld * 1e-6) * real / shown - 1.0) * 1e6;
    }

    // Pausa in TX: i canali SDR (banda larga, secondo canale) ricevono zeri mentre si trasmette e per tailMs dopo
    // (il relè e l'AGC dell'SDR tornano a posto). txEndMs = fine dell'ultima TX (0 = mai).
    inline bool txPaused (bool enabled, bool transmitting, long long nowMs, long long txEndMs, long long tailMs = 500)
    {
      if (!enabled) return false;
      if (transmitting) return true;
      return txEndMs > 0 && nowMs >= txEndMs && nowMs - txEndMs < tailMs;
    }

    // IC8TEM-Claude (12/12, voce 392, revisione): la pausa vale solo per i canali sulla banda della radio. Con l'SDR
    // sull'HF e la TX in 6 m o 2 m l'ascolto continua (prima si perdeva meta' dei periodi di un QSO). «Stessa banda» =
    // entro 1 MHz o il 5% della frequenza della radio (14,074 e 14,350 si', 14 e 18 MHz no; 144,360 e 144,370 si').
    inline bool sameBand (double channelRfHz, double radioRfHz)
    {
      if (radioRfHz <= 0 || channelRfHz <= 0) return true;   // frequenza della radio non nota: prudenza, si ferma
      double const tol = radioRfHz * 0.05 > 1e6 ? radioRfHz * 0.05 : 1e6;
      return std::abs (channelRfHz - radioRfHz) < tol;
    }

    // IC8TEM-Claude (22/12, voce 635): la propria TX cade nell'uscita I/Q? Si', se la radio sta sulla banda dell'uscita, o se col
    // transverter scritto solo nella finestra MAP65 e QMAP sta sulla frequenza intermedia che il ricevitore ascolta (28 MHz per i
    // 144): dentro i 96 kHz del flusso, non in tutti i 10 m, dove si puo' trasmettere anche senza transverter
    inline bool txInOutput (double outRfHz, double outLoHz, double shownHz, double radioHz)
    {
      return sameBand (outRfHz, shownHz) || std::abs (outRfHz - outLoHz - radioHz) < 50000.0;
    }

    // IC8TEM-Claude (22/12, voci 633 e 638): la frequenza da chiedere alla radio per una stazione che MAP65 o QMAP sente a rfHz.
    // Col transverter scritto solo nella loro finestra (oscillatore loHz) NBMODES sta sulla frequenza intermedia: chiedendo i
    // 144 MHz veri la radio, che non li ha, rifiutava. shownHz: la frequenza mostrata adesso, che dice dove sta NBMODES
    inline double dialFor (double rfHz, double loHz, double shownHz)
    {
      double const dial = rfHz - loHz;
      return shownHz > 0 && dial > 0 && !sameBand (rfHz, shownHz) && sameBand (dial, shownHz) ? dial : rfHz;
    }

    // IC8TEM-Claude (12/12, voce 392, revisione della sera 1.10.0 punto 9): lo stato di TX va alla sorgente SDR solo
    // quando cambia rispetto all'ultimo mandato (sent: -1 = mai, 0 = RX, 1 = TX). Chiamata a ogni cambio di
    // m_transmitting e ogni 500 ms: la seconda chiamata con lo stesso stato non manda niente.
    inline bool txNotifyNeeded (int& sent, bool transmitting)
    {
      if (int (transmitting) == sent) return false;
      sent = int (transmitting);
      return true;
    }
  }
}

#endif
