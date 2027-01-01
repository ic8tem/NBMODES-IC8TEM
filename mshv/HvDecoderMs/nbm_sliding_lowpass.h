// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 894, IC8TEM: «PC a 2 core: MSHV più leggero, senza spegnersi mai e senza perdere righe»): il filtro con cui
// MSHV stima un segnale FT8 gia' letto prima di toglierlo dall'audio. Era fatto con due trasformate da 180000 punti a segnale;
// la finestra e' un cos2, cioe' una costante piu' un coseno, e la somma si fa scorrere di un campione alla volta. Stesso
// risultato (si differenzia oltre la decima cifra), una frazione del tempo.
#ifndef NBM_SLIDING_LOWPASS_H
#define NBM_SLIDING_LOWPASS_H
#include <cmath>
#include <vector>

namespace nbm
{
  // uscita i = somma su j da -N/2 a N/2 di cos2(pi*j/N)/somma * x[i+1+j], con x = 0 fuori da 0..n-1 (la finestra e' centrata
  // un campione avanti, come nel filtro originale). in (k, re, im) da' il campione, out (i, re, im) riceve il risultato
  class SlidingLowpass
  {
  public:
    explicit SlidingLowpass (int nfilt) : n_ {nfilt}, c_ (size_t (nfilt)), s_ (size_t (nfilt))
    {
      double const w = 8.0 * std::atan (1.0) / nfilt;
      for (int i = 0; i < nfilt; ++i)
        {
          c_[size_t (i)] = std::cos (w * i);
          s_[size_t (i)] = std::sin (w * i);
        }
      norm_ = 2.0 / nfilt;   // la somma dei cos2 su un giro intero e' N/2
    }

    template <typename In, typename Out> void run (int n, In in, Out out) const
    {
      int const h = n_ / 2;
      double ar = 0, ai = 0, br = 0, bi = 0, cr = 0, ci = 0;   // x, x*conj(e), x*e sommati nella finestra
      auto add = [&] (int k, double sign)
      {
        double x, y;
        in (k, x, y);
        x *= sign;
        y *= sign;
        double const c = c_[size_t (k % n_)], s = s_[size_t (k % n_)];
        ar += x;
        ai += y;
        br += x * c + y * s;
        bi += y * c - x * s;
        cr += x * c - y * s;
        ci += y * c + x * s;
      };
      for (int k = 0; k <= h && k < n; ++k) add (k, 1.0);      // il campione h+1 entra al primo passo
      for (int i = 0; i < n; ++i)
        {
          if (i + 1 + h < n) add (i + 1 + h, 1.0);
          if (i - h >= 0) add (i - h, -1.0);
          double const c = c_[size_t ((i + 1) % n_)], s = s_[size_t ((i + 1) % n_)];
          out (i, norm_ * (0.5 * ar + 0.25 * (cr * c + ci * s + br * c - bi * s)),
                  norm_ * (0.5 * ai + 0.25 * (ci * c - cr * s + bi * c + br * s)));
        }
    }

  private:
    int n_;
    std::vector<double> c_, s_;
    double norm_ {0};
  };
}
#endif
