// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (N1): segmenti del periodo MS sopra il rumore e loro caratteristiche, per la
// rete neurale che riconosce meteora, aereo, scintilla, portante (stesso calcolo nel programma
// e nello strumento di addestramento: niente differenze tra addestramento e uso).
#ifndef NBM_PINGFEATURES_HPP
#define NBM_PINGFEATURES_HPP

#include <vector>
#include "lib/nbm_pingcolumn.hpp"

namespace nbm
{
  struct PingSegment
  {
    double t0 {0}, t1 {0}, tPeak {0};
    double peakDb {0};
    double freqHz {0};
    static constexpr int kFeatures = 12;
    float f[kFeatures] {};
  };

  // samples a 12000 Hz; minDb = soglia sopra il rumore
  std::vector<PingSegment> pingSegments (short const * samples, int n, double minDb = 4.0);

  // voce 160: PingColumn e pingColumnCount in nbm_pingcolumn.hpp (a parte: l'enum PingClass qui sotto ha un valore
  // Aircraft che si scontra con nbm::Aircraft di NbmAircraft.hpp, e il display MS deve includere solo le colonne)
  // x: kPingColumnFft campioni
  PingColumn pingColumn (short const * x);
  std::vector<PingSegment> pingSegmentsFromColumns (PingColumn const * columns, int cols, double minDb);

  // N1: classi della rete
  enum PingClass {Meteor = 0, Aircraft = 1, Spark = 2, Carrier = 3, Noise = 4, kPingClasses = 5};
  // probabilita' delle classi con i pesi addestrati (nbm_pingnet_weights.hpp)
  void pingClassify (PingSegment const&, float prob[kPingClasses]);
  // N1 seconda rete (30/11): probabilita' che la zona si decodifichi (usa anche la classe trovata)
  float pingDecodability (PingSegment const&, float const prob[kPingClasses]);
}

#endif
