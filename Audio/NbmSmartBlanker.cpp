// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 50): noise blanker «smart» sul flusso I/Q dell'SDR (vedi NbmSmartBlanker.hpp)
#include "Audio/NbmSmartBlanker.hpp"

#include <algorithm>
#include <cmath>

namespace nbm
{
  SmartBlanker::SmartBlanker (double sampleRate, double thresholdDb, double maxPulseSec, double guardSec)
    : fs_ {sampleRate > 0 ? sampleRate : 48000.0}
    , maxLen_ {std::max (4, int (std::lround (fs_ * maxPulseSec)))}
    , guard_ {std::max (1, int (std::lround (fs_ * guardSec)))}
    , alpha_ {1.0 / (fs_ * 0.05)}                // fondo: costante di tempo 50 ms
  {
    setThresholdDb (thresholdDb);
  }

  void SmartBlanker::setThresholdDb (double db)
  {
    thresholdDb_ = std::clamp (db, 6.0, 40.0);
    hi_ = std::pow (10.0, thresholdDb_ / 10.0);
    lo_ = 4.0;                                   // l'impulso si allarga finche' resta 6 dB sopra il fondo
  }

  void SmartBlanker::reset ()
  {
    buf_.clear ();
    base_ = scan_ = 0;
    init_ = false;
    floor_ = 0;
    state_ = State::Idle;
    samples_ = blanked_ = pulses_ = longs_ = 0;
  }

  void SmartBlanker::process (Sample const * x, int n, std::vector<Sample>& out)
  {
    if (n <= 0) return;
    buf_.insert (buf_.end (), x, x + n);
    samples_ += n;
    if (!init_)
      {
        // fondo iniziale dalla mediana (robusta agli impulsi): per il rumore |x|^2 e' esponenziale,
        // mediana = media * ln 2
        size_t const m = std::min<size_t> (buf_.size (), 4096);
        std::vector<double> p (m);
        for (size_t k = 0; k < m; ++k) p[k] = std::norm (buf_[k]);
        std::nth_element (p.begin (), p.begin () + m / 2, p.end ());
        floor_ = p[m / 2] / std::log (2.0);
        init_ = true;
      }
    std::int64_t const end = base_ + std::int64_t (buf_.size ());
    for (; scan_ < end; ++scan_) step (scan_);
    std::int64_t limit = scan_ - guard_ - 1;     // da qui in poi un impulso nuovo potrebbe ancora cambiarli
    if (state_ == State::Pulse) limit = std::min (limit, start_ - guard_ - 1);
    release (limit, out);
  }

  void SmartBlanker::flush (std::vector<Sample>& out)
  {
    release (base_ + std::int64_t (buf_.size ()), out);
  }

  void SmartBlanker::release (std::int64_t limit, std::vector<Sample>& out)
  {
    if (limit <= base_) return;
    auto const k = size_t (limit - base_);
    out.insert (out.end (), buf_.begin (), buf_.begin () + std::ptrdiff_t (k));
    buf_.erase (buf_.begin (), buf_.begin () + std::ptrdiff_t (k));
    base_ = limit;
  }

  void SmartBlanker::step (std::int64_t i)
  {
    double const p = std::norm (buf_[size_t (i - base_)]);
    double const fl = std::max (floor_, 1e-30);
    switch (state_)
      {
      case State::Idle:
        if (p > hi_ * fl)
          {
            state_ = State::Pulse;
            start_ = lastHot_ = i;
          }
        else
          floor_ += alpha_ * (p - floor_);
        break;
      case State::Pulse:
        if (p > lo_ * fl) lastHot_ = i;
        if (lastHot_ - start_ + 1 > maxLen_)
          {
            state_ = State::Long;               // troppo lungo per un impulso: segnale vero, non si tocca
            ++longs_;
          }
        else if (i - lastHot_ > guard_)
          {
            blank (start_ - guard_, lastHot_ + guard_);
            ++pulses_;
            state_ = State::Idle;
            floor_ += alpha_ * (p - floor_);
          }
        break;
      case State::Long:
        floor_ += alpha_ * (std::min (p, hi_ * fl) - floor_);   // il fondo segue il nuovo livello, a passi limitati
        if (p > lo_ * fl) lastHot_ = i;
        if (i - lastHot_ > guard_) state_ = State::Idle;
        break;
      }
  }

  // interpolazione lineare fra il campione prima di a e quello dopo b (entrambi buoni)
  void SmartBlanker::blank (std::int64_t a, std::int64_t b)
  {
    a = std::max (a, base_);
    std::int64_t const last = base_ + std::int64_t (buf_.size ()) - 1;
    b = std::min (b, last - 1);
    if (b < a) return;
    Sample const before = a > base_ ? buf_[size_t (a - 1 - base_)] : Sample {0, 0};
    Sample const after = buf_[size_t (b + 1 - base_)];
    double const span = double (b - a + 2);
    for (std::int64_t k = a; k <= b; ++k)
      {
        float const t = float (double (k - a + 1) / span);
        buf_[size_t (k - base_)] = before + (after - before) * t;
      }
    blanked_ += b - a + 1;
  }
}
