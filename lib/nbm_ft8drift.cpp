// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (D2): recupero del drift FT8 come MadModem (IZ6NNH), lato decoder.
// Chiamato dal Fortran (lib/ft8_decode.f90, decode_drift) dopo i passaggi normali.
#include "nbm_ftdrift.hpp"

#include <vector>
#include <cstdio>
#include <cstdlib>

namespace
{
  std::vector<HvFtDrift::cplx> g_analytic;
  std::vector<HvFtDrift::Hypothesis> g_hyps;
  int g_n {0};
}

extern "C"
{
  // Cerca fino a 12 ipotesi (inizio s, frequenza Hz a meta' trasmissione, drift Hz/s) attorno a marker.
  int nbm_ft8_drift_search (short const * iwave, int npts, float marker, float maxrate, float * hyp)
  {
    if (!iwave || npts <= 0) return 0;
    std::vector<double> x (static_cast<size_t> (npts));
    for (int i = 0; i < npts; ++i) x[static_cast<size_t> (i)] = iwave[i];
    g_hyps = HvFtDrift::Search (x.data (), npts, false, marker, maxrate, 280.0);
    g_n = npts;
    if (std::getenv ("NBM_DRIFT_DEBUG"))
      {
        std::fprintf (stderr, "drift search marker %.0f rate %.2f: %zu ipotesi\n", marker, maxrate, g_hyps.size ());
        for (auto const& h : g_hyps)
          std::fprintf (stderr, "  start %.3f f %.2f drift %.2f score %.3f\n", h.start, h.frequency, h.drift, h.score);
      }
    if (g_hyps.empty ()) return 0;
    HvFtDrift::Analytic (x.data (), npts, g_analytic);
    int const n = static_cast<int> (std::min<size_t> (g_hyps.size (), 12));
    for (int i = 0; i < n; ++i)
      {
        hyp[3 * i + 0] = static_cast<float> (g_hyps[static_cast<size_t> (i)].start);
        hyp[3 * i + 1] = static_cast<float> (g_hyps[static_cast<size_t> (i)].frequency);
        hyp[3 * i + 2] = static_cast<float> (g_hyps[static_cast<size_t> (i)].drift);
      }
    return n;
  }

  // Audio corretto per l'ipotesi ih (0..n-1): il drift lineare diventa frequenza costante.
  void nbm_ft8_drift_dechirp (int ih, float * out)
  {
    if (ih < 0 || static_cast<size_t> (ih) >= g_hyps.size () || g_n <= 0 || g_analytic.empty ()) return;
    std::vector<double> y (static_cast<size_t> (g_n));
    HvFtDrift::Dechirp (g_analytic, g_n, g_hyps[static_cast<size_t> (ih)], false, y.data ());
    for (int i = 0; i < g_n; ++i) out[i] = static_cast<float> (y[static_cast<size_t> (i)]);
  }
}
