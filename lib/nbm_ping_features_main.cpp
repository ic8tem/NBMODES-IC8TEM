// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (N1): caratteristiche dei segmenti MS di uno o piu' WAV (12000 Hz, 16 bit mono),
// per addestrare e verificare la rete. Uscita CSV: file,t0,t1,tpeak,peakdb,freq,f0..f8[,classe]
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
#include "nbm_pingfeatures.hpp"

int main (int argc, char ** argv)
{
  bool classify = false;
  double minDb = 4.0;
  for (int a = 1; a < argc; ++a)
    {
      std::string const name {argv[a]};
      if (name == "--classify") {classify = true; continue;}
      if (name.rfind ("--min-db=", 0) == 0) {minDb = std::stod (name.substr (9)); continue;}
      std::ifstream f {name, std::ios::binary};
      if (!f) continue;
      std::vector<char> raw ((std::istreambuf_iterator<char> (f)), std::istreambuf_iterator<char> ());
      if (raw.size () < 46) continue;
      int const n = int ((raw.size () - 44) / 2);
      auto const * x = reinterpret_cast<short const *> (raw.data () + 44);
      for (auto const& s : nbm::pingSegments (x, n, minDb))
        {
          std::printf ("%s,%.3f,%.3f,%.3f,%.1f,%.0f", name.c_str (), s.t0, s.t1, s.tPeak, s.peakDb, s.freqHz);
          for (float v : s.f) std::printf (",%.4f", v);
          if (classify)
            {
              float p[nbm::kPingClasses];
              nbm::pingClassify (s, p);
              int best = 0;
              for (int i = 1; i < nbm::kPingClasses; ++i) if (p[i] > p[best]) best = i;
              std::printf (",%d,%.2f", best, p[best]);
            }
          std::printf ("\n");
        }
    }
  return 0;
}
