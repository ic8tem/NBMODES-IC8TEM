// SPDX-License-Identifier: GPL-3.0-or-later
#include "nbm_pingfeatures.hpp"

#include <algorithm>
#include <cmath>
#include <complex>

namespace nbm
{
  namespace
  {
    constexpr int kFft = 512, kHop = 120, kLo = 9, kHi = 119;   // 200-2800 Hz, 23,4 Hz per bin
    constexpr int kBins = kHi - kLo + 1;
    static_assert (kFft == kPingColumnFft && kHop == kPingColumnHop, "colonne di pingSegments");
    void fft (std::complex<float> * a, int n)
    {
      for (int i = 1, j = 0; i < n; ++i)
        {
          int bit = n >> 1;
          for (; j & bit; bit >>= 1) j ^= bit;
          j ^= bit;
          if (i < j) std::swap (a[i], a[j]);
        }
      for (int len = 2; len <= n; len <<= 1)
        {
          float const ang = -2.f * float (M_PI) / len;
          std::complex<float> const wl {std::cos (ang), std::sin (ang)};
          for (int i = 0; i < n; i += len)
            {
              std::complex<float> w {1.f, 0.f};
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
  }

  // voce 160: una colonna, con lo stesso calcolo di prima (finestra di Hann, FFT, potenza 200-2800 Hz) e le somme che
  // prima pingSegments faceva sullo spettro della colonna (stesse operazioni nello stesso ordine: stessi bit)
  PingColumn pingColumn (short const * x)
  {
    static float const * const win = [] {
        static float w[kFft];
        for (int i = 0; i < kFft; ++i) w[i] = 0.5f - 0.5f * std::cos (2 * float (M_PI) * i / (kFft - 1));
        return w;
      } ();
    std::complex<float> buf[kFft];
    for (int i = 0; i < kFft; ++i) buf[i] = {x[i] * win[i], 0.f};
    fft (buf, kFft);
    float spec[kBins];
    double s = 0;
    for (int b = kLo; b <= kHi; ++b)
      {
        float const p = std::norm (buf[b]) + 1e-3f;
        spec[b - kLo] = p;
        s += p;
      }
    PingColumn col;
    col.pw = float (10 * std::log10 (s));
    float const mx = *std::max_element (spec, spec + kBins);
    col.nb = 0;
    col.ce = 0;
    col.to = 0;
    for (int i = 0; i < kBins; ++i)
      {
        if (spec[i] > mx / 10) ++col.nb;
        col.ce += i * spec[i];
        col.to += spec[i];
      }
    return col;
  }

  std::vector<PingSegment> pingSegments (short const * x, int n, double minDb)
  {
    int const cols = pingColumnCount (n);
    if (cols < 10) return {};
    std::vector<PingColumn> col (cols);
    for (int c = 0; c < cols; ++c) col[c] = pingColumn (x + c * kHop);
    return pingSegmentsFromColumns (col.data (), cols, minDb);
  }

  std::vector<PingSegment> pingSegmentsFromColumns (PingColumn const * col, int cols, double minDb)
  {
    std::vector<PingSegment> out;
    if (cols < 10) return out;
    std::vector<float> pw (cols);
    for (int c = 0; c < cols; ++c) pw[c] = col[c].pw;
    std::vector<float> sorted = pw;
    std::nth_element (sorted.begin (), sorted.begin () + cols / 2, sorted.end ());
    float const noise = sorted[cols / 2];
    // segmenti: sopra rumore + minDb, buchi fino a 3 colonne (30 ms) uniti
    std::vector<std::pair<int, int>> segs;
    for (int c = 0; c < cols;)
      {
        if (pw[c] < noise + minDb) {++c; continue;}
        int e = c;
        while (true)
          {
            while (e < cols && pw[e] >= noise + minDb) ++e;
            int g = e;
            while (g < cols && g < e + 4 && pw[g] < noise + minDb) ++g;
            if (g < cols && g < e + 4) e = g; else break;
          }
        segs.push_back ({c, e});
        c = e;
      }
    for (auto const& sg : segs)
      {
        int const a = sg.first, b = sg.second;   // [a, b)
        int peak = a;
        for (int c = a; c < b; ++c) if (pw[c] > pw[peak]) peak = c;
        PingSegment s;
        s.t0 = (a * kHop + kFft / 2) / 12000.0;
        s.t1 = (b * kHop + kFft / 2) / 12000.0;
        s.tPeak = (peak * kHop + kFft / 2) / 12000.0;
        s.peakDb = pw[peak] - noise;
        // banda al picco: bin entro 10 dB dal bin massimo
        int const nb = col[peak].nb;
        double const cen = col[peak].ce, tot = col[peak].to;
        s.freqHz = (kLo + cen / tot) * 12000.0 / kFft;
        // pendenza della frequenza (Hz/s): centroide delle colonne alte, regressione lineare
        double sx = 0, sy = 0, sxx = 0, sxy = 0, m = 0, sdev = 0, mean = 0;
        int high = 0;
        for (int c = a; c < b; ++c)
          {
            double const ce = col[c].ce, to = col[c].to;
            double const t = c * kHop / 12000.0, f = (kLo + ce / to) * 12000.0 / kFft;
            double const w = std::max (0.0, double (pw[c] - noise));
            sx += w * t; sy += w * f; sxx += w * t * t; sxy += w * t * f; m += w;
            mean += pw[c];
            if (pw[c] > pw[peak] - 6) ++high;
          }
        mean /= (b - a);
        for (int c = a; c < b; ++c) sdev += (pw[c] - mean) * (pw[c] - mean);
        sdev = std::sqrt (sdev / (b - a));
        double const den = m * sxx - sx * sx;
        double const slope = (b - a) > 3 && den > 1e-9 ? (m * sxy - sx * sy) / den : 0.0;
        double const dur = (b - a) * kHop / 12000.0;
        s.f[0] = float (std::log10 (dur + 0.005));
        s.f[1] = float (s.peakDb / 20.0);
        s.f[2] = float (std::log10 ((peak - a) * kHop / 12000.0 + 0.005));
        s.f[3] = float (std::log10 ((b - peak) * kHop / 12000.0 + 0.005));
        s.f[4] = float (std::log10 (nb * 12000.0 / kFft + 1) - 2);
        s.f[5] = float (std::max (-3.0, std::min (3.0, slope / 20.0)));
        s.f[6] = float (sdev / 10.0);
        s.f[7] = float (double (high) / (b - a));
        s.f[8] = float ((s.freqHz - 1500.0) / 1000.0);
        // contesto: ±1,5 s attorno al segmento (un aereo sale e scende lentamente, una meteora no)
        int const ctx = int (1.5 * 12000 / kHop);
        double cs = 0;
        int cn = 0, cup = 0;
        for (int c = std::max (0, a - ctx); c < std::min (cols, b + ctx); ++c)
          {
            if (c >= a && c < b) continue;
            cs += pw[c] - noise;
            if (pw[c] > noise + 2) ++cup;
            ++cn;
          }
        s.f[9] = float (cn ? cs / cn / 5.0 : 0.0);
        s.f[10] = float (cn ? double (cup) / cn : 0.0);
        s.f[11] = float (std::log10 (s.peakDb / (((peak - a) * kHop / 12000.0) * 1000 + 1) + 0.01));
        out.push_back (s);
      }
    return out;
  }
}

#include "nbm_pingnet_weights.hpp"
#include "nbm_pingdec_weights.hpp"

namespace nbm
{
  void pingClassify (PingSegment const& s, float prob[kPingClasses])
  {
    using namespace pingnet;
    float h[kHid];
    for (int j = 0; j < kHid; ++j)
      {
        float a = B1[j];
        for (int i = 0; i < kIn; ++i) a += W1[j][i] * (s.f[i] - kMean[i]) / kStd[i];
        h[j] = a > 0 ? a : 0;   // ReLU
      }
    float mx = -1e30f;
    for (int k = 0; k < kOut; ++k)
      {
        float a = B2[k];
        for (int j = 0; j < kHid; ++j) a += W2[k][j] * h[j];
        prob[k] = a;
        mx = std::max (mx, a);
      }
    float sum = 0;
    for (int k = 0; k < kOut; ++k) {prob[k] = std::exp (prob[k] - mx); sum += prob[k];}
    for (int k = 0; k < kOut; ++k) prob[k] /= sum;
  }

  float pingDecodability (PingSegment const& s, float const prob[kPingClasses])
  {
    using namespace pingdec;
    int best = 0;
    for (int i = 1; i < kPingClasses; ++i) if (prob[i] > prob[best]) best = i;
    float x[kIn];
    for (int i = 0; i < 12; ++i) x[i] = s.f[i];
    x[12] = float (s.peakDb / 20.);
    x[13] = float (s.t1 - s.t0);
    x[14] = prob[best];
    for (int k = 0; k < 5; ++k) x[15 + k] = k == best ? 1.f : 0.f;
    float z = B2;
    for (int j = 0; j < kHid; ++j)
      {
        float a = B1[j];
        for (int i = 0; i < kIn; ++i) a += (x[i] - kMean[i]) / kStd[i] * W1[i * kHid + j];
        z += std::tanh (a) * W2[j];
      }
    return 1.f / (1.f + std::exp (-z));
  }
}
