// SPDX-License-Identifier: GPL-3.0-or-later
// Provenienza (voce 467): ZAP dall'idea dello ZAP del vecchio WSJT (K1JT e WSJT Development Group); NB2 dall'idea del NB2 di WDSP
// (Warren Pratt, NR0V). Codice scritto per NBMODES, vedi nbm_mscleaner.hpp e docs/PROVENIENZA.md.
#include "nbm_mscleaner.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

namespace
{
  constexpr double kFs = 12000.0;
  constexpr int kFft = 2048;        // 5,9 Hz per bin
  constexpr int kMaxCarriers = 4;

  struct Biquad
  {
    double b0 {1}, b1 {0}, b2 {0}, a1 {0}, a2 {0}, z1 {0}, z2 {0};
    double f {0};
    void notch (double hz, double q)
    {
      f = hz;
      double const w = 2 * M_PI * hz / kFs, alpha = std::sin (w) / (2 * q), c = std::cos (w), a0 = 1 + alpha;
      b0 = 1 / a0; b1 = -2 * c / a0; b2 = 1 / a0; a1 = -2 * c / a0; a2 = (1 - alpha) / a0;
    }
    double run (double x)
    {
      double const y = b0 * x + z1;
      z1 = b1 * x - a1 * y + z2;
      z2 = b2 * x - a2 * y;
      return y;
    }
  };

  void fft (std::vector<std::complex<double>> & a)
  {
    int const n = int (a.size ());
    for (int i = 1, j = 0; i < n; ++i)
      {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
      }
    for (int len = 2; len <= n; len <<= 1)
      {
        double const ang = -2 * M_PI / len;
        std::complex<double> const wl {std::cos (ang), std::sin (ang)};
        for (int i = 0; i < n; i += len)
          {
            std::complex<double> w {1, 0};
            for (int j = 0; j < len / 2; ++j)
              {
                auto const u = a[i + j], v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wl;
              }
          }
      }
  }

  struct State
  {
    std::vector<double> avg = std::vector<double> (kFft / 2, 0.0);
    std::vector<int> persist = std::vector<int> (kFft / 2, 0);   // da quanti spettri il bin e' alto
    int frames {0};
    std::vector<short> pending;      // campioni per la prossima FFT
    std::vector<Biquad> notches;
    int lastCarriers {0};
    int blanked {0};
  } st;

  void updateCarriers ()
  {
    // bin persistenti: almeno 18 dB sopra la mediana dello spettro medio, 200-2800 Hz
    int const lo = int (200 / (kFs / kFft)), hi = int (2800 / (kFs / kFft));
    std::vector<double> band (st.avg.begin () + lo, st.avg.begin () + hi);
    std::vector<double> sorted = band;
    std::nth_element (sorted.begin (), sorted.begin () + sorted.size () / 2, sorted.end ());
    double const med = sorted[sorted.size () / 2] + 1e-12;
    std::vector<std::pair<double, int>> peaks;
    for (int i = lo + 1; i < hi - 1; ++i)
      if (st.avg[i] > 63.0 * med && st.avg[i] >= st.avg[i - 1] && st.avg[i] >= st.avg[i + 1]
          && std::max ({st.persist[i - 1], st.persist[i], st.persist[i + 1]}) >= 12)   // fissa da ~2 s: non un ping
        peaks.push_back ({st.avg[i], i});
    std::sort (peaks.rbegin (), peaks.rend ());
    std::vector<double> freqs;
    for (auto const& p : peaks)
      {
        // interpolazione parabolica della frequenza
        int const i = p.second;
        double const a = st.avg[i - 1], b = st.avg[i], c = st.avg[i + 1];
        double const d = (a - c) / (2 * (a - 2 * b + c) + 1e-12);
        double const f = (i + std::max (-0.5, std::min (0.5, d))) * kFs / kFft;
        bool near = false;
        for (double g : freqs) near = near || std::fabs (g - f) < 30;
        if (!near) freqs.push_back (f);
        if (int (freqs.size ()) >= kMaxCarriers) break;
      }
    // tiene lo stato dei notch che restano (niente transitori), crea i nuovi
    std::vector<Biquad> next;
    for (double f : freqs)
      {
        Biquad n;
        bool kept = false;
        for (auto const& o : st.notches) if (std::fabs (o.f - f) < 3) {n = o; kept = true;}
        if (!kept) n.notch (f, 40.0);
        next.push_back (n);
      }
    st.notches = next;
    st.lastCarriers = int (freqs.size ());
  }

  void analyse (short const * x, int n)
  {
    st.pending.insert (st.pending.end (), x, x + n);
    std::vector<std::complex<double>> buf (kFft);
    while (int (st.pending.size ()) >= kFft)
      {
        for (int i = 0; i < kFft; ++i)
          buf[i] = st.pending[i] * (0.5 - 0.5 * std::cos (2 * M_PI * i / (kFft - 1)));
        fft (buf);
        double const k = st.frames < 8 ? 1.0 / (st.frames + 1) : 0.08;   // ~ media sugli ultimi 2-3 s
        std::vector<double> pw (kFft / 2);
        for (int i = 0; i < kFft / 2; ++i)
          {
            pw[i] = std::norm (buf[i]);
            st.avg[i] += k * (pw[i] - st.avg[i]);
          }
        {
          std::vector<double> sorted (pw.begin () + 34, pw.begin () + 477);   // 200-2800 Hz
          std::nth_element (sorted.begin (), sorted.begin () + sorted.size () / 2, sorted.end ());
          double const med = sorted[sorted.size () / 2] + 1e-12;
          for (int i = 0; i < kFft / 2; ++i)
            st.persist[i] = pw[i] > 63.0 * med ? std::min (st.persist[i] + 1, 16) : std::max (st.persist[i] - 2, 0);
        }
        ++st.frames;
        st.pending.erase (st.pending.begin (), st.pending.begin () + kFft);
        if (st.frames >= 4) updateCarriers ();
      }
  }

  // NB2: blocchi da 16 campioni (1,3 ms); azzera le corse sopra 8x la mediana lunghe al massimo
  // 6 blocchi (8 ms), con un blocco di margine per parte
  int blank (short * y, int n)
  {
    int const B = 16, nb = n / B;
    if (nb < 8) return 0;
    std::vector<double> rms (nb);
    for (int b = 0; b < nb; ++b)
      {
        double s = 0;
        for (int i = 0; i < B; ++i) s += double (y[b * B + i]) * y[b * B + i];
        rms[b] = std::sqrt (s / B);
      }
    std::vector<double> sorted = rms;
    std::nth_element (sorted.begin (), sorted.begin () + nb / 2, sorted.end ());
    double const thr = 8.0 * (sorted[nb / 2] + 1.0);
    int zeroed = 0;
    for (int b = 0; b < nb;)
      {
        if (rms[b] <= thr) {++b; continue;}
        int e = b;
        while (e < nb && rms[e] > thr) ++e;
        if (e - b <= 6)
          {
            int const from = std::max (0, (b - 1) * B), to = std::min (n, (e + 1) * B);
            std::fill (y + from, y + to, short {0});
            zeroed += to - from;
          }
        b = e;
      }
    return zeroed;
  }
}

extern "C" void nbm_mscleaner_reset (void)
{
  st = State {};
}

extern "C" int nbm_mscleaner_process (short const * in, short * out, int n, int zap, int nb)
{
  if (n <= 0) return 0;
  if (in != out) std::copy (in, in + n, out);
  // prima lo ZAP (le portanti alzerebbero la soglia del NB), poi il NB
  if (zap)
    {
      analyse (out, n);
      if (!st.notches.empty ())
        for (int i = 0; i < n; ++i)
          {
            double v = out[i];
            for (auto & q : st.notches) v = q.run (v);
            out[i] = short (std::max (-32767.0, std::min (32767.0, std::round (v))));
          }
    }
  st.blanked = nb ? blank (out, n) : 0;
  return (zap ? st.lastCarriers : 0) | (st.blanked << 8);
}

extern "C" int nbm_mscleaner_process_once (short const * in, short * out, int n, int zap, int nb)
{
  // stato separato: non disturba la pulizia in tempo reale
  State saved = st;
  st = State {};
  int r = 0;
  for (int i = 0; i < n; i += 3584)
    {
      int const m = std::min (3584, n - i);
      r = nbm_mscleaner_process (in + i, out + i, m, zap, nb);
    }
  st = saved;
  return r;
}

extern "C" void nbm_mscleaner_process_ (short const * in, short * out, int * n, int * zap, int * nb, int * result)
{
  *result = nbm_mscleaner_process (in, out, *n, *zap, *nb);
}

extern "C" void nbm_mscleaner_reset_ (void) {nbm_mscleaner_reset ();}
