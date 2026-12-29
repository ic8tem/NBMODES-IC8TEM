// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 820: vedi screen.hpp
#include "screen.hpp"

#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace mskmap
  {
    namespace
    {
      int constexpr Checks = 38, Most = 11, Bits = 128;
      // lib/ldpc_128_90_reordered_parity.f90, Nm: i bit di ogni controllo di parita' (-1 = fine)
      int const bitOf[Checks][Most] {
        {1, 14, 26, 39, 52, 64, 76, 90, 93, 114, -1},
        {2, 5, 27, 40, 53, 65, 77, 91, 93, 119, -1},
        {3, 15, 28, 41, 54, 66, 76, 89, 92, 105, 117},
        {4, 16, 29, 42, 51, 63, 78, 91, 101, 118, -1},
        {5, 17, 30, 43, 55, 67, 79, 88, 94, 107, 124},
        {6, 13, 31, 44, 56, 67, 78, 89, 95, 115, 120},
        {3, 18, 32, 42, 57, 68, 80, 96, 106, 120, -1},
        {1, 19, 29, 38, 53, 69, 79, 97, 106, 127, -1},
        {2, 20, 33, 45, 58, 66, 78, 98, 106, 122, -1},
        {7, 14, 28, 46, 55, 70, 81, 99, 110, 127, -1},
        {8, 21, 33, 43, 51, 71, 82, 100, 102, 125, -1},
        {9, 16, 25, 47, 59, 72, 83, 90, 109, 120, -1},
        {6, 22, 34, 37, 54, 72, 81, 100, 108, 119, -1},
        {10, 18, 35, 48, 52, 69, 84, 101, 103, 125, -1},
        {9, 19, 36, 45, 57, 70, 84, 104, 108, 121, -1},
        {4, 22, 36, 46, 56, 73, 85, 92, 109, 124, -1},
        {11, 12, 26, 40, 60, 67, 86, 96, 108, 112, -1},
        {10, 15, 37, 44, 57, 71, 77, 98, 107, 114, -1},
        {3, 21, 30, 40, 59, 73, 81, 104, 111, 114, -1},
        {11, 23, 31, 38, 61, 62, 87, 98, 101, 117, -1},
        {0, 18, 24, 44, 61, 74, 76, 99, 111, 118, -1},
        {5, 24, 32, 49, 58, 70, 82, 97, 116, 117, -1},
        {9, 15, 38, 50, 52, 65, 82, 94, 110, 123, -1},
        {8, 23, 34, 41, 58, 75, 88, 93, 113, 121, -1},
        {6, 16, 36, 49, 53, 74, 87, 110, 113, 122, -1},
        {10, 24, 34, 47, 60, 64, 87, 104, 115, 124, -1},
        {8, 20, 31, 48, 54, 68, 83, 85, 94, 112, 118},
        {1, 17, 27, 46, 62, 72, 86, 95, 105, 125, -1},
        {11, 25, 30, 48, 63, 71, 80, 99, 105, 119, -1},
        {12, 14, 27, 47, 50, 75, 84, 92, 102, 122, -1},
        {7, 19, 35, 43, 56, 74, 77, 90, 112, 116, -1},
        {4, 20, 28, 39, 50, 69, 80, 95, 116, 121, -1},
        {7, 25, 33, 39, 61, 73, 79, 91, 115, 126, -1},
        {0, 12, 13, 35, 41, 63, 65, 83, 100, 107, -1},
        {13, 21, 26, 49, 62, 68, 88, 103, 109, 127, -1},
        {0, 17, 29, 45, 59, 64, 89, 96, 113, 126, -1},
        {2, 22, 32, 51, 55, 75, 86, 103, 111, 123, -1},
        {23, 37, 42, 60, 66, 85, 97, 102, 123, 126, -1}};

      // tanh razionale: errore sotto 1e-6, senza salti cosi' il compilatore la fa a quattro alla volta
      inline float fastTanh (float x)
      {
        x = std::min (7.9f, std::max (-7.9f, x));
        float const s = x * x;
        float const p = ((((((-2.76076847742355e-16f * s + 2.00018790482477e-13f) * s - 8.60467152213735e-11f) * s + 5.12229709037114e-08f) * s
                           + 1.48572235717979e-05f) * s + 6.37261928875436e-04f) * s + 4.89352455891786e-03f) * x;
        float const q = ((1.19825839466702e-06f * s + 1.18534705686654e-04f) * s + 2.26843463243900e-03f) * s + 4.89352518554385e-03f;
        return p / q;
      }

      // lib/platanh.f90
      inline float roughAtanh (float x)
      {
        float const z = std::fabs (x);
        float const a = z / 0.83f, b = (z - 0.4064f) / 0.322f, c = (z - 0.8378f) / 0.0524f, d = (z - 0.9914f) / 0.0012f;
        float const v = z <= 0.664f ? a : z <= 0.9217f ? b : z <= 0.9951f ? c : z <= 0.9998f ? d : 7.0f;
        return std::copysign (v, x);
      }

      bool codeword (float const * llr)
      {
        float zn[Bits + 1], toc[Most][Checks], tov[Most][Checks] {}, before[Most + 1][Checks], after[Most + 1][Checks];
        std::copy (llr, llr + Bits, zn);
        int worse = 0, last = 0;
        for (int iter = 0; ; ++iter)
          {
            int bad = 0;
            for (auto const& row : bitOf)
              {
                unsigned odd = 0;
                for (int const b : row) odd ^= b >= 0 && zn[b] > 0;
                bad += int (odd);
              }
            if (!bad) return true;
            if (iter)
              {
                worse = bad < last ? 0 : worse + 1;
                if (worse >= 3 && iter >= 5 && bad > 10) return false;
              }
            if (iter == 10) return false;
            last = bad;
            for (int s = 0; s < Most; ++s)
              for (int j = 0; j < Checks; ++j) toc[s][j] = bitOf[j][s] < 0 ? 0.f : zn[bitOf[j][s]] - tov[s][j];
            for (auto& row : toc) for (float& v : row) v = fastTanh (-0.5f * v);
            for (int j = 0; j < Checks; ++j) if (bitOf[j][Most - 1] < 0) toc[Most - 1][j] = 1;
            for (int j = 0; j < Checks; ++j) before[0][j] = after[Most][j] = 1;
            for (int s = 0; s < Most; ++s) for (int j = 0; j < Checks; ++j) before[s + 1][j] = before[s][j] * toc[s][j];
            for (int s = Most; s > 0; --s) for (int j = 0; j < Checks; ++j) after[s - 1][j] = after[s][j] * toc[s - 1][j];
            for (int s = 0; s < Most; ++s) for (int j = 0; j < Checks; ++j) tov[s][j] = 2 * roughAtanh (-before[s][j] * after[s + 1][j]);
            std::copy (llr, llr + Bits, zn);
            for (int s = 0; s < Most; ++s) for (int j = 0; j < Checks; ++j) if (bitOf[j][s] >= 0) zn[bitOf[j][s]] += tov[s][j];
          }
      }
    }

    bool mayDecode (std::complex<float> const * c)
    {
      struct Shape
      {
        float pulse[12], re[42], im[42];
        Shape ()
        {
          int const s8[] {-1, 1, 1, 1, -1, -1, 1, -1};
          for (int i = 0; i < 12; ++i) pulse[i] = float (std::sin (i * std::acos (-1.0) / 12));
          for (int i = 0; i < 42; ++i)
            {
              re[i] = pulse[i % 12] * s8[2 * (i / 12) + 1];
              im[i] = pulse[(i + 6) % 12] * s8[2 * ((i + 6) / 12)];
            }
        }
      };
      static Shape const shape;
      // fase dalle due copie del sincronismo
      float a = 0, b = 0;
      for (int const at : {0, 336})
        for (int i = 0; i < 42; ++i)
          {
            float const x = c[at + i].real (), y = c[at + i].imag ();
            a += x * shape.re[i] + y * shape.im[i];
            b += y * shape.re[i] - x * shape.im[i];
          }
      float const size = std::hypot (a, b);
      if (!(size > 0) || !std::isfinite (size)) return false;
      a /= size;
      b /= size;
      float soft[144];
      auto const real = [&] (int i) {return c[i].real () * a + c[i].imag () * b;};
      auto const imag = [&] (int i) {return c[i].imag () * a - c[i].real () * b;};
      for (int k = 0; k < 72; ++k)
        {
          float q = 0, i = 0;
          for (int n = 0; n < 12; ++n)
            {
              q += imag ((k * 12 - 6 + n + 864) % 864) * shape.pulse[n];
              i += real (k * 12 + n) * shape.pulse[n];
            }
          soft[2 * k] = q;
          soft[2 * k + 1] = i;
        }
      int const s8[] {-1, 1, 1, 1, -1, -1, 1, -1};
      int wrong = 0;
      for (int i = 0; i < 8; ++i) wrong += ((soft[i] >= 0) != (s8[i] > 0)) + ((soft[56 + i] >= 0) != (s8[i] > 0));
      if (wrong > 4) return false;
      float sum = 0, squares = 0;
      for (float const v : soft)
        {
          sum += v;
          squares += v * v;
        }
      float const spread = std::sqrt (squares / 144 - sum / 144 * (sum / 144));
      if (!(spread > 0)) return false;
      float llr[Bits];
      for (int i = 0; i < Bits; ++i) llr[i] = 2 * soft[i < 48 ? i + 8 : i + 16] / spread / 0.36f;
      return codeword (llr);
    }
  }
}
