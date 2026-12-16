// SPDX-License-Identifier: GPL-3.0-or-later
#include "nbm_iqchan.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <mutex>
#include <tuple>

namespace
{
  double constexpr Pi = 3.14159265358979323846;
  double constexpr AudioCenter = 2500.0;   // la banda 100-4900 Hz e' centrata qui
  double constexpr HalfBand = 2450.0;
  int constexpr Half2 = 24;                // semiampiezza del sinc dello stadio 2 a 48 kHz (campioni di fs1)
  int constexpr Half12 = 48;               // voce 380: a 12 kHz, filtro lungo il doppio (costa meno: un quarto delle uscite)
  int constexpr Phases = 512;              // fasi frazionarie precalcolate

  double sinc (double x) {return std::fabs (x) < 1e-12 ? 1.0 : std::sin (Pi * x) / (Pi * x);}
  double blackman (double u)               // u in [-1, 1]
  {
    return 0.42 + 0.5 * std::cos (Pi * u) + 0.08 * std::cos (2 * Pi * u);
  }

  // IC8TEM-Claude (13/12, voce 380): tabella polifase dello stadio 2 (passa-basso +-HalfBand a fs1), una per
  // parametri: i canali che la condividono la tengono viva, l'ultimo che sparisce la libera. Ogni riga e' normalizzata
  // a guadagno 1 in continua. Protetta da un mutex: i canali nascono nel thread della sorgente o della finestra.
  std::shared_ptr<std::vector<float> const> stage2Table (double fs1, int half, int phases)
  {
    static std::mutex m;
    static std::map<std::tuple<double, int, int>, std::weak_ptr<std::vector<float> const>> cache;
    std::lock_guard<std::mutex> lock {m};
    auto const key = std::make_tuple (fs1, half, phases);
    if (auto t = cache[key].lock ()) return t;
    auto h = std::make_shared<std::vector<float>> (size_t (phases) * 2 * half);
    double const fc = HalfBand / fs1;
    for (int ph = 0; ph < phases; ++ph)
      {
        double const frac = double (ph) / phases;
        double wsum = 0;
        float * row = &(*h)[size_t (ph) * 2 * half];
        for (int k = 0; k < 2 * half; ++k)
          {
            double const d = frac + half - 1 - k;     // distanza tra t2 e il campione c-half+1+k
            double const w = 2 * fc * sinc (2 * fc * d) * blackman (d / (half + 1));
            row[k] = float (w);
            wsum += w;
          }
        for (int k = 0; k < 2 * half; ++k) row[k] = float (row[k] / wsum);
      }
    for (auto it = cache.begin (); it != cache.end ();) it = it->second.expired () ? cache.erase (it) : std::next (it);
    std::shared_ptr<std::vector<float> const> t {std::move (h)};
    cache[key] = t;
    return t;
  }
}

namespace nbm
{
  IqChannel::IqChannel (double fsIn, double centerHz, double dialHz, double outRate)
    : fsIn_ {fsIn}, center_ {centerHz}, dial_ {dialHz}, outRate_ {outRate == OutRate12 ? OutRate12 : OutRate}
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
    step2_ = fs1_ / outRate_;
    half2_ = outRate_ == OutRate12 ? Half12 : Half2;
    // voce 380: passo intero (TCI e schede audio I/Q a 12 kHz: 24000/12000 = 2) -> t2_ sempre su un campione, una fase
    phases_ = outRate_ == OutRate12 && std::fabs (step2_ - std::round (step2_)) < 1e-9 ? 1 : Phases;
    if (phases_ == 1) step2_ = std::round (step2_);      // revisione: t2_ resta esattamente su un campione
    h2_ = stage2Table (fs1_, half2_, phases_);
    outStep_ = std::polar (1.0, 2 * Pi * AudioCenter / outRate_);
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

  IqDecimator::IqDecimator (int stages)
  {
    int const c = (Taps - 1) / 2;              // 23, dispari: i coefficienti agli estremi non sono zero
    double sum = 0.5;
    for (int j = 1; j <= c; j += 2)
      {
        double const v = 0.5 * sinc (0.5 * j) * blackman (double (j) / (c + 1));
        g_.push_back (float (v));
        sum += 2 * v;
      }
    hc_ = float (0.5 / sum);
    for (auto& v : g_) v = float (v / sum);
    stages_.resize (size_t (std::max (0, stages)));
    for (auto& s : stages_) s.d.assign (size_t (2 * Taps), {0.f, 0.f});
  }

  double IqDecimator::usableHalf (double fsIn, int k)
  {
    if (k <= 0) return 0.5 * fsIn;
    // dopo l'ultimo passo (uscita fsOut): transizione 5,5*fsIn_ultimo/Taps centrata su fsOut/2; si tiene la parte piatta
    double const fsOut = fsIn / std::pow (2.0, k);
    double const trans = 5.5 * (2 * fsOut) / Taps;
    return 0.5 * fsOut - 0.5 * trans;
  }

  void IqDecimator::process (std::complex<float> const * x, int n, std::vector<std::complex<float>>& out)
  {
    std::complex<float> const * in = x;
    int len = n;
    int const c = (Taps - 1) / 2;
    int const ng = int (g_.size ());
    for (auto& s : stages_)
      {
        s.out.clear ();
        for (int i = 0; i < len; ++i)
          {
            s.d[size_t (s.pos)] = s.d[size_t (s.pos + Taps)] = in[i];
            s.pos = (s.pos + 1) % Taps;
            s.odd = !s.odd;
            if (s.odd) continue;               // un'uscita ogni due ingressi
            std::complex<float> const * w = &s.d[size_t (s.pos)];   // dal piu' vecchio al piu' recente
            float ar = hc_ * w[c].real (), ai = hc_ * w[c].imag ();
            for (int q = 0; q < ng; ++q)
              {
                int const j = 2 * q + 1;
                ar += g_[size_t (q)] * (w[c - j].real () + w[c + j].real ());
                ai += g_[size_t (q)] * (w[c - j].imag () + w[c + j].imag ());
              }
            s.out.emplace_back (ar, ai);
          }
        in = s.out.data ();
        len = int (s.out.size ());
      }
    out.assign (in, in + len);
  }

  void IqChannel::process (std::complex<float> const * x, int n, std::vector<short>& out)
  {
    int const taps = int (h1_.size ());
    for (int i = 0; i < n; ++i)
      {
        float const nr = float (nco_.real ()), ni = float (nco_.imag ());
        std::complex<float> const y {x[i].real () * nr - x[i].imag () * ni, x[i].real () * ni + x[i].imag () * nr};
        nco_ *= ncoStep_;
        if (++ncoCount_ >= 4096) {nco_ /= std::abs (nco_); ncoCount_ = 0;}
        std::complex<float> s;
        if (M_ > 1)
          {
            d1_[d1pos_] = d1_[d1pos_ + taps] = y;
            d1pos_ = (d1pos_ + 1) % taps;
            if (++phase_ < M_) continue;
            phase_ = 0;
            float ar = 0.f, ai = 0.f;
            // d1_[d1pos_ .. d1pos_+taps-1] e' la finestra dal piu' vecchio al piu' recente
            std::complex<float> const * w = &d1_[d1pos_];
            float const * h = h1_.data ();
            for (int k = 0; k < taps; ++k) {ar += w[k].real () * h[k]; ai += w[k].imag () * h[k];}
            s = {ar, ai};
          }
        else
          s = y;
        buf2_.push_back (s);
      }
    // stadio 2: passa-basso +-HalfBand e ricampionamento a outRate (tabella polifase)
    int const half = half2_, taps2 = 2 * half2_;
    float const * const table = h2_->data ();
    int const avail = int (buf2_.size ());
    while (t2_ + half + 1 < avail)
      {
        int const c = int (std::floor (t2_));
        if (c - half + 1 < 0) {t2_ += step2_; continue;}
        int const ph = std::min (phases_ - 1, int ((t2_ - c) * phases_ + 0.5));
        float const * h = table + size_t (ph) * taps2;
        std::complex<float> const * b = &buf2_[c - half + 1];
        float ar = 0.f, ai = 0.f;
        for (int k = 0; k < taps2; ++k) {ar += b[k].real () * h[k]; ai += b[k].imag () * h[k];}
        double const zr = ar * out_.real () - ai * out_.imag ();
        out_ *= outStep_;
        if (++outCount_ >= 4096) {out_ /= std::abs (out_); outCount_ = 0;}
        double v = 32767.0 * gain_ * zr;
        if (v > 32767) v = 32767; else if (v < -32768) v = -32768;
        out.push_back (short (std::lround (v)));
        t2_ += step2_;
      }
    // scarta i campioni gia' consumati, tenendo la coda per il sinc
    int const keep0 = std::max (0, int (std::floor (t2_)) - half2_ - 1);
    if (keep0 > 0)
      {
        buf2_.erase (buf2_.begin (), buf2_.begin () + keep0);
        t2_ -= keep0;
      }
  }
}
