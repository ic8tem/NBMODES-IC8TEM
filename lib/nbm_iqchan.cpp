// SPDX-License-Identifier: GPL-3.0-or-later
#include "nbm_iqchan.hpp"
#include <cmath>

namespace
{
  double constexpr Pi = 3.14159265358979323846;
  double constexpr AudioCenter = 2500.0;   // la banda 100-4900 Hz e' centrata qui
  double constexpr HalfBand = 2450.0;
  int constexpr Half2 = 24;                // semiampiezza del sinc dello stadio 2 (campioni di fs1)

  double sinc (double x) {return std::fabs (x) < 1e-12 ? 1.0 : std::sin (Pi * x) / (Pi * x);}
  double blackman (double u)               // u in [-1, 1]
  {
    return 0.42 + 0.5 * std::cos (Pi * u) + 0.08 * std::cos (2 * Pi * u);
  }
}

namespace nbm
{
  IqChannel::IqChannel (double fsIn, double centerHz, double dialHz)
    : fsIn_ {fsIn}, center_ {centerHz}, dial_ {dialHz}
  {
    // stadio 1: decimazione intera finche' resta almeno ~2x il necessario prima del ricampionamento
    M_ = std::max (1, int (std::floor (fsIn_ / 24000.0)));
    fs1_ = fsIn_ / M_;
    if (M_ > 1)
      {
        int const taps = 8 * M_ + 1;
        double const fc = 0.40 / M_;           // frazione di fsIn (taglio a 0,4 fs1)
        h1_.resize (taps);
        double sum = 0;
        for (int i = 0; i < taps; ++i)
          {
            double const k = i - (taps - 1) / 2.0;
            h1_[i] = float (2 * fc * sinc (2 * fc * k) * blackman (k / ((taps - 1) / 2.0 + 1)));
            sum += h1_[i];
          }
        for (auto& v : h1_) v = float (v / sum);
        d1_.assign (2 * taps, {0.f, 0.f});
      }
    step2_ = fs1_ / OutRate;
    outStep_ = std::polar (1.0, 2 * Pi * AudioCenter / OutRate);
    retune ();
  }

  void IqChannel::setDial (double dialHz) {dial_ = dialHz; retune ();}
  void IqChannel::setCenter (double centerHz) {center_ = centerHz; retune ();}

  bool IqChannel::inBand () const
  {
    double const off = dial_ + AudioCenter - center_;
    return std::fabs (off) + HalfBand < 0.5 * fsIn_;
  }

  void IqChannel::retune ()
  {
    double const off = dial_ + AudioCenter - center_;   // la frequenza RF dell'audio 2500 Hz va a 0
    ncoStep_ = std::polar (1.0, -2 * Pi * off / fsIn_);
  }

  void IqChannel::process (std::complex<float> const * x, int n, std::vector<short>& out)
  {
    int const taps = int (h1_.size ());
    for (int i = 0; i < n; ++i)
      {
        std::complex<float> const y = x[i] * std::complex<float> (nco_);
        nco_ *= ncoStep_;
        if (++ncoCount_ >= 4096) {nco_ /= std::abs (nco_); ncoCount_ = 0;}
        std::complex<float> s;
        if (M_ > 1)
          {
            d1_[d1pos_] = d1_[d1pos_ + taps] = y;
            d1pos_ = (d1pos_ + 1) % taps;
            if (++phase_ < M_) continue;
            phase_ = 0;
            std::complex<float> acc {0.f, 0.f};
            // d1_[d1pos_ .. d1pos_+taps-1] e' la finestra dal piu' vecchio al piu' recente
            std::complex<float> const * w = &d1_[d1pos_];
            for (int k = 0; k < taps; ++k) acc += w[k] * h1_[k];
            s = acc;
          }
        else
          s = y;
        buf2_.push_back (s);
      }
    // stadio 2: passa-basso +-HalfBand e ricampionamento a 48 kHz
    double const fc = HalfBand / fs1_;
    int const avail = int (buf2_.size ());
    while (t2_ + Half2 + 1 < avail)
      {
        int const c = int (std::floor (t2_));
        if (c - Half2 + 1 < 0) {t2_ += step2_; continue;}
        std::complex<double> acc {0, 0};
        double wsum = 0;
        for (int j = c - Half2 + 1; j <= c + Half2; ++j)
          {
            double const d = t2_ - j;
            double const w = 2 * fc * sinc (2 * fc * d) * blackman (d / (Half2 + 1));
            acc += std::complex<double> (buf2_[j]) * w;
            wsum += w;
          }
        acc /= wsum;
        std::complex<double> const z = acc * out_;
        out_ *= outStep_;
        if (++outCount_ >= 4096) {out_ /= std::abs (out_); outCount_ = 0;}
        double v = 32767.0 * gain_ * z.real ();
        if (v > 32767) v = 32767; else if (v < -32768) v = -32768;
        out.push_back (short (std::lround (v)));
        t2_ += step2_;
      }
    // scarta i campioni gia' consumati, tenendo la coda per il sinc
    int const keep0 = std::max (0, int (std::floor (t2_)) - Half2 - 1);
    if (keep0 > 0)
      {
        buf2_.erase (buf2_.begin (), buf2_.begin () + keep0);
        t2_ -= keep0;
      }
  }
}
