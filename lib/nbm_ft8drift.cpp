// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (D2): recupero del drift FT8 come MadModem (IZ6NNH), lato decoder.
// Chiamato dal Fortran (lib/ft8_decode.f90, decode_drift) dopo i passaggi normali.
#include "nbm_ftdrift.hpp"

#include <vector>
#include <chrono>
#include <cmath>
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
    // IC8TEM-Claude (5/12, D2 drift ampio): il drift massimo arriva dalla GUI (nbm_drift.cfg, NBM/DriftMax);
    // valori fuori misura (file vecchio o rovinato) tornano nei limiti provati in simulazione.
    if (!(maxrate >= 0.5f)) maxrate = 2.0f;
    if (maxrate > 6.0f) maxrate = 6.0f;
    // La griglia cresce con la finestra di frequenza (inizio-fine trasmissione = drift x 12,64 s):
    // il tempo massimo di MadModem (280 ms a +-2 Hz/s) cresce nella stessa proporzione, cosi' anche
    // un PC lento prova gli stessi istanti di inizio. A +-2 Hz/s tutto resta come prima.
    auto const bins = [] (double r) {return std::ceil ((70.0 + r * 12.64) / 1.5625) + 1.0;};
    double const budget = maxrate > 2.0f ? 280.0 * bins (maxrate) / bins (2.0) : 280.0;
    std::vector<double> x (static_cast<size_t> (npts));
    for (int i = 0; i < npts; ++i) x[static_cast<size_t> (i)] = iwave[i];
    auto const t0 = std::chrono::steady_clock::now ();
    g_hyps = HvFtDrift::Search (x.data (), npts, false, marker, maxrate, budget);
    g_n = npts;
    if (std::getenv ("NBM_DRIFT_DEBUG"))
      {
        double const ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - t0).count ();
        std::fprintf (stderr, "drift search marker %.0f rate %.2f: %zu ipotesi in %.1f ms (limite %.0f ms)\n",
                      marker, maxrate, g_hyps.size (), ms, budget);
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
