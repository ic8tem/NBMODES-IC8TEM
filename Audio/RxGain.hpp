#ifndef NBM_RX_GAIN_HPP_
#define NBM_RX_GAIN_HPP_

// NBMODES-IC8TEM: volume di ricezione della finestra principale.
//
// Guadagno digitale applicato ai campioni in ingresso prima della decodifica, dello spettro e
// dello strumento di livello. Vale sia per la scheda audio (Detector) sia per l'audio TCI.
// Il cursore va da -60 a +20 dB (IC8TEM 9/12, O4: fino a -60 in tutti i modi); 0 dB = nessuna modifica.

#include <atomic>
#include <cmath>
#include <QtGlobal>

namespace nbm
{
  inline std::atomic<float> g_rx_gain {1.0f};
  // NBMODES (AGC -60 dB ripiego): attenuazione RX in software, indipendente dal volume, per
  // quando l'AGC della radio non si abbassa via CAT. Si somma al volume. 0 dB = nessuna.
  inline std::atomic<float> g_rx_atten {1.0f};
  // IC8TEM-Claude (11/12, voce 231, idea da Decodium 4 di IU8LMC): campioni a fondo scala della scheda audio PRIMA
  // del volume RX (saturazione che il cursore non puo' riparare). Azzerato dalla finestra principale a fine periodo.
  inline std::atomic<int> g_rx_clip {0};

  inline void setRxGainDb (int db)
  {
    db = qBound (-60, db, 20);
    g_rx_gain.store (static_cast<float> (std::pow (10.0, db / 20.0)), std::memory_order_relaxed);
  }

  inline void setRxAttenDb (int db)
  {
    db = qBound (-80, db, 0);
    g_rx_atten.store (static_cast<float> (std::pow (10.0, db / 20.0)), std::memory_order_relaxed);
  }

  // guadagno complessivo applicato ai campioni: volume x attenuazione
  inline float rxGain ()
  {
    return g_rx_gain.load (std::memory_order_relaxed) * g_rx_atten.load (std::memory_order_relaxed);
  }

  inline qint16 applyRxGain (qint16 sample, float gain)
  {
    if (gain == 1.0f) return sample;
    float const v = gain * static_cast<float> (sample);
    return static_cast<qint16> (v > 32767.f ? 32767.f : v < -32768.f ? -32768.f : v);
  }
}

#endif
