// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 394, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA, F19): uscita I/Q a 96 kHz
// nel formato UDP di Linrad (timf2), quello che QMAP e MAP65 leggono dalla rete. Cosi' lo stesso SDR della banda larga
// da' a QMAP/MAP65 i 90 kHz attorno a 144,125 (o a 1296, 10368 con il LO del transverter) per Q65 e JT65 in EME, senza
// Linrad e senza una seconda chiavetta. Il formato e' quello di Network/LinradPacket.hpp (1416 byte, 174 coppie float,
// userx_no = -1); il coniugato e il segno alternato sono quelli che QMAP si aspetta (provati da JTSkimmer).
#ifndef NBM_IQ_OUT_HPP
#define NBM_IQ_OUT_HPP

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <vector>

namespace nbm
{
  // da un flusso I/Q a fsIn centrato su streamCenterHz a un flusso complesso a 96 kHz centrato su outCenterHz
  // (frequenze in FI, come IqChannel). Due stadi: FIR passa-basso con decimazione intera fino a ~200 kHz, poi
  // ricampionamento frazionario con sinc a finestra (Blackman). Banda pulita +-44 kHz (QMAP ne usa 90).
  class IqOut
  {
  public:
    static constexpr double OutRate = 96000.0;
    static constexpr int Half2 = 64;        // stadio 2: 128 prese per uscita
    static constexpr int Phases = 1024;     // tabella polifase: 1024 x 128 float = 512 KB

    IqOut (double fsIn, double streamCenterHz, double outCenterHz)
      : fsIn_ {fsIn}, center_ {streamCenterHz}, out_ {outCenterHz}
    {
      if (fsIn_ < OutRate) return;           // rateOk () falso: niente uscita
      M_ = std::max (1, int (fsIn_ / (2.0 * OutRate)));
      fs1_ = fsIn_ / M_;
      if (M_ > 1)
        {
          // le componenti oltre fs1 - 52 kHz ricadrebbero dentro +-44 kHz dopo la decimazione
          double const stop = fs1_ - 52000.0, pass = 48000.0;
          int n = int (std::ceil (5.5 * fsIn_ / (stop - pass))) | 1;
          h1_.resize (size_t (n));
          double const fc = 0.5 * (pass + stop) / fsIn_;
          double sum = 0;
          for (int k = 0; k < n; ++k)
            {
              double const t = k - 0.5 * (n - 1);
              double const w = 0.42 - 0.5 * std::cos (2 * M_PI * k / (n - 1)) + 0.08 * std::cos (4 * M_PI * k / (n - 1));
              double const s = t == 0 ? 2 * fc : std::sin (2 * M_PI * fc * t) / (M_PI * t);
              h1_[size_t (k)] = float (s * w);
              sum += s * w;
            }
          for (auto& v : h1_) v = float (v / sum);
          d1_.assign (2 * h1_.size (), {});
        }
      // stadio 2: taglio a 46 kHz sulla frequenza fs1 (revisione: a 48 kHz, il Nyquist dell'uscita, fra 44 e 48 kHz
      // l'alias era attenuato solo 20-35 dB); ogni fase normalizzata a guadagno 1
      h2_.resize (size_t (Phases + 1) * 2 * Half2);
      double const fc2 = 46000.0 / fs1_;
      for (int p = 0; p <= Phases; ++p)
        {
          double const frac = double (p) / Phases;
          double sum = 0;
          float * row = &h2_[size_t (p) * 2 * Half2];
          for (int j = 0; j < 2 * Half2; ++j)
            {
              double const t = (j - Half2 + 1) - frac;                  // da -Half2 a +Half2
              double const u = (t + Half2) / (2.0 * Half2);              // 0..1 per la finestra
              double const w = u <= 0 || u >= 1 ? 0.0 : 0.42 - 0.5 * std::cos (2 * M_PI * u) + 0.08 * std::cos (4 * M_PI * u);
              double const s = std::abs (t) < 1e-12 ? 2 * fc2 : std::sin (2 * M_PI * fc2 * t) / (M_PI * t);
              row[j] = float (s * w);
              sum += s * w;
            }
          for (int j = 0; j < 2 * Half2; ++j) row[j] = float (row[j] / sum);
        }
      step2_ = fs1_ / OutRate;
      buf2_.assign (size_t (Half2), {});
      t2_ = Half2 - 1;
      retune ();
    }

    bool rateOk () const {return fsIn_ >= OutRate;}
    // i 96 kHz attorno all'uscita stanno dentro la banda dell'SDR
    bool inBand () const {return rateOk () && std::abs (out_ - center_) + 0.5 * OutRate <= 0.5 * fsIn_;}
    void setCenter (double streamCenterHz)
    {
      if (streamCenterHz == center_) return;
      center_ = streamCenterHz;
      retune ();
    }
    // revisione: la FI dell'uscita cambia (QO-100, ppm, LO): si ritocca solo l'NCO, senza rifare i filtri
    void setOut (double outCenterHz)
    {
      if (outCenterHz == out_) return;
      out_ = outCenterHz;
      retune ();
    }
    double fs1 () const {return fs1_;}
    int decimation () const {return M_;}

    void process (std::complex<float> const * x, int n, std::vector<std::complex<float>>& out)
    {
      if (!rateOk ()) return;
      size_t const n1 = h1_.size ();
      for (int i = 0; i < n; ++i)
        {
          std::complex<double> const m = std::complex<double> (x[i]) * nco_;
          nco_ *= step_;
          if (++ncoCount_ >= 4096) {nco_ /= std::abs (nco_); ncoCount_ = 0;}
          std::complex<float> y {float (m.real ()), float (m.imag ())};
          if (M_ > 1)
            {
              d1_[size_t (d1pos_)] = d1_[size_t (d1pos_) + n1] = y;
              if (++d1pos_ == int (n1)) d1pos_ = 0;   // revisione: niente divisione per ogni campione
              if (++phase_ < M_) continue;
              phase_ = 0;
              std::complex<float> acc {0, 0};
              std::complex<float> const * d = &d1_[size_t (d1pos_)];   // il piu' vecchio per primo
              for (size_t k = 0; k < n1; ++k) acc += d[k] * h1_[k];
              y = acc;
            }
          buf2_.push_back (y);
        }
      // stadio 2
      while (t2_ + Half2 < double (buf2_.size ()))
        {
          long const i0 = long (std::floor (t2_));
          double const frac = t2_ - double (i0);
          int const p = int (std::lround (frac * Phases));
          float const * row = &h2_[size_t (p) * 2 * Half2];
          std::complex<float> const * s = &buf2_[size_t (i0 - Half2 + 1)];
          std::complex<float> acc {0, 0};
          for (int j = 0; j < 2 * Half2; ++j) acc += s[j] * row[j];
          out.push_back (acc);
          t2_ += step2_;
        }
      long const keep = long (std::floor (t2_)) - Half2 + 1;
      if (keep > 0)
        {
          buf2_.erase (buf2_.begin (), buf2_.begin () + std::min<long> (keep, long (buf2_.size ())));
          t2_ -= double (keep);
        }
    }

  private:
    void retune ()
    {
      double const w = -2.0 * M_PI * (out_ - center_) / fsIn_;
      step_ = std::complex<double> {std::cos (w), std::sin (w)};
    }

    double fsIn_, center_, out_;
    int M_ {1};
    double fs1_ {0};
    std::vector<float> h1_;
    std::vector<std::complex<float>> d1_;
    int d1pos_ {0}, phase_ {0};
    std::vector<float> h2_;
    std::vector<std::complex<float>> buf2_;
    double t2_ {0}, step2_ {1};
    std::complex<double> nco_ {1.0, 0.0}, step_ {1.0, 0.0};
    long ncoCount_ {0};
  };

  namespace linrad
  {
    // pacchetto di Linrad (globdef.h, e Network/LinradPacket.hpp): passband_center (double, MHz), time (int, ms dalla
    // mezzanotte), userx_freq (float), ptr (int), block_no (uint16), userx_no (int8, -1 = un ricevitore, dati float),
    // passband_direction (int8), poi 174 coppie I/Q float. Intel little-endian come Linrad, QMAP e MAP65.
    constexpr int Pairs = 174;
    constexpr int Bytes = 24 + Pairs * 8;   // 1416

    inline void pack (char * dst, double centerMHz, int msOfDay, std::uint16_t block, std::complex<float> const * s,
                      float scale)
    {
      float const rate = 96000.0f;
      std::int32_t const ms = msOfDay, ptr = 0;
      std::int8_t const nrx = -1, dir = 1;
      std::memcpy (dst + 0, &centerMHz, 8);
      std::memcpy (dst + 8, &ms, 4);
      std::memcpy (dst + 12, &rate, 4);
      std::memcpy (dst + 16, &ptr, 4);
      std::memcpy (dst + 20, &block, 2);
      std::memcpy (dst + 22, &nrx, 1);
      std::memcpy (dst + 23, &dir, 1);
      for (int i = 0; i < Pairs; ++i)
        {
          // quello che QMAP si aspetta: coniugato, e un campione si' e uno no col segno cambiato (Pairs e' pari, la
          // sequenza resta continua da un pacchetto all'altro)
          float re = s[i].real () * scale, im = -s[i].imag () * scale;
          if ((i & 1) == 0) {re = -re; im = -im;}
          std::memcpy (dst + 24 + 8 * i, &re, 4);
          std::memcpy (dst + 28 + 8 * i, &im, 4);
        }
    }
  }
}

#endif
