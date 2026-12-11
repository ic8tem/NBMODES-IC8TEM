// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: una colonna di pingSegments (lib/nbm_pingfeatures.cpp), tenuta in memoria dal display MS.
#ifndef NBM_PINGCOLUMN_HPP
#define NBM_PINGCOLUMN_HPP

namespace nbm
{
  // IC8TEM-Claude (10/12, voce 160, IC8TEM: «una nuova ottimizzazione delle risorse cpu e ram»): pingSegments rifaceva
  // la FFT di tutto il periodo a ogni chiamata (91 ms sull'i7, 17-21% della CPU in MSK144, piu' volte al secondo dal
  // display MS). Ora una colonna (512 campioni, passo 120) si calcola una volta sola: pingColumn ne fa una, il display
  // le tiene in memoria e pingSegmentsFromColumns trova i segmenti. pingSegments usa le stesse due funzioni: stessi bit.
  // Della colonna servono solo quattro numeri (24 byte, non i 111 bin dello spettro): 72 KB per un periodo di 30 s.
  struct PingColumn
  {
    float pw;      // potenza 200-2800 Hz in dB
    int nb;        // bin sopra un decimo del massimo (banda al picco)
    double ce;     // somma di i * potenza del bin i (centroide)
    double to;     // somma delle potenze
  };
  constexpr int kPingColumnFft = 512, kPingColumnHop = 120;
  inline int pingColumnCount (int n) {return n >= kPingColumnFft ? (n - kPingColumnFft) / kPingColumnHop + 1 : 0;}
}

#endif
