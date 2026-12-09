// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, QO-100, bozzetto docs/bozzetti/QO100-proposta.html approvato da IC8TEM):
// parti pure della banda QO-100: catena delle frequenze (discesa -> SDR, salita -> radio) e
// inseguitore del beacon PSK a 10489,750 MHz che misura la deriva dell'LNB dallo spettro dell'I/Q.
// Ricezione con l'SDR sull'illuminatore (dopo l'LNB), trasmissione con una radio esterna via CAT.
#ifndef NBM_QO100_HPP
#define NBM_QO100_HPP

#include <QtGlobal>
#include <algorithm>
#include <cmath>
#include <complex>
#include <deque>
#include <vector>

namespace nbm
{
  namespace qo100
  {
    // trasponder a banda stretta: discesa 10489,500-10490,000, salita 2400,000-2400,500 (non invertente)
    constexpr qint64 kDownLow = 10489500000LL;
    constexpr qint64 kDownHigh = 10490000000LL;
    constexpr qint64 kUpLow = 2400000000LL;
    constexpr qint64 kUpHigh = 2400500000LL;
    constexpr qint64 kConversion = -8089500000LL;   // salita = discesa + kConversion
    constexpr qint64 kBeaconPsk = 10489750000LL;    // beacon PSK (400 bit/s) a meta' trasponder
    constexpr qint64 kBeaconLow = 10489500000LL;    // beacon CW in basso
    constexpr qint64 kBeaconHigh = 10490000000LL;   // beacon in alto
    constexpr qint64 kDigital = 10489540000LL;      // FT8 e FT4 (stessa frequenza)
    constexpr qint64 kDigitalLow = 10489530000LL;   // segmento digitale del band plan (per la vista larga)
    constexpr qint64 kDigitalHigh = 10489560000LL;
    constexpr double kDefaultLnbLoHz = 9750000000.0;

    inline bool inDownlink (qint64 hz) {return hz >= kDownLow && hz <= kDownHigh;}
    inline qint64 uplinkOf (qint64 downHz) {return downHz + kConversion;}

    // la catena del riquadro «Frequenze in uso»
    struct Chain
    {
      qint64 rx {0};        // ricezione (discesa, dial)
      double sdr {0};       // all'SDR: rx - LO - deriva
      qint64 tx {0};        // trasmissione (salita, dial)
      qint64 radio {0};     // alla radio via CAT: tx + offset del transverter dei 13 cm
      qint64 txReal {0};    // salita vera con l'audio TX
    };
    inline Chain chain (qint64 rxDial, double lnbLoHz, double driftHz, qint64 txOffset13cm, int txAudioHz)
    {
      Chain c;
      c.rx = rxDial;
      c.sdr = double (rxDial) - lnbLoHz - driftHz;
      c.tx = uplinkOf (rxDial);
      c.radio = c.tx + txOffset13cm;
      c.txReal = c.tx + txAudioHz;
      return c;
    }

    // stima del beacon su uno spettro di potenza (lineare) di bin larghi binHz; bin 0 = freq0Hz (RF).
    // Cerca entro +-searchHz attorno a beaconHz il massimo della potenza media su ~800 Hz (lobo del BPSK a
    // 400 bit/s), poi ne prende il baricentro sopra il fondo: il centro vero anche con la modulazione.
    struct BeaconFix
    {
      bool found {false};
      double rfHz {0};      // dove si trova il beacon (RF, con il LO senza correzione)
      double offsetHz {0};  // rfHz - beaconHz = deriva dell'LNB
      double snrDb {0};
      bool inBand {false};  // la finestra di ricerca e' dentro lo spettro
    };
    inline BeaconFix findBeacon (std::vector<double> const& power, double freq0Hz, double binHz,
                                 double beaconHz, double searchHz, double minSnrDb = 8.0)
    {
      BeaconFix fix;
      int const n = int (power.size ());
      if (n < 16 || binHz <= 0) return fix;
      int lo = int (std::floor ((beaconHz - searchHz - freq0Hz) / binHz));
      int hi = int (std::ceil ((beaconHz + searchHz - freq0Hz) / binHz));
      if (hi < 0 || lo >= n) return fix;
      lo = std::max (lo, 0);
      hi = std::min (hi, n - 1);
      if (hi - lo < 8) return fix;
      fix.inBand = true;
      int const half = std::max (1, int (std::lround (400.0 / binHz)));     // +-400 Hz
      std::vector<double> sm (size_t (hi - lo + 1), 0.0);
      for (int i = lo; i <= hi; ++i)
        {
          double e = 0;
          int cnt = 0;
          for (int k = std::max (0, i - half); k <= std::min (n - 1, i + half); ++k) {e += power[size_t (k)]; ++cnt;}
          sm[size_t (i - lo)] = e / std::max (1, cnt);
        }
      std::vector<double> sorted (power.begin () + lo, power.begin () + hi + 1);
      std::nth_element (sorted.begin (), sorted.begin () + sorted.size () / 2, sorted.end ());
      double const floor = std::max (1e-30, sorted[sorted.size () / 2]);
      int best = 0;
      for (int i = 1; i < int (sm.size ()); ++i) if (sm[size_t (i)] > sm[size_t (best)]) best = i;
      double const snr = 10.0 * std::log10 (std::max (1e-30, sm[size_t (best)]) / floor);
      fix.snrDb = snr;
      if (snr < minSnrDb) return fix;
      // baricentro della potenza sopra il fondo entro +-600 Hz dal massimo
      int const c = lo + best;
      int const w = std::max (2, int (std::lround (600.0 / binHz)));
      double num = 0, den = 0;
      for (int k = std::max (0, c - w); k <= std::min (n - 1, c + w); ++k)
        {
          double const p = power[size_t (k)] - floor;
          if (p <= 0) continue;
          num += p * k;
          den += p;
        }
      if (den <= 0) return fix;
      fix.found = true;
      fix.rfHz = freq0Hz + num / den * binHz;
      fix.offsetHz = fix.rfHz - beaconHz;
      return fix;
    }

    // correzione nel tempo: mediana delle ultime misure buone; un salto oltre 3 kHz dalla correzione in uso
    // vale solo se confermato da tre misure di fila (un disturbo forte nella finestra non sposta l'ascolto)
    class DriftFilter
    {
    public:
      explicit DriftFilter (double start = 0) : value_ {start} {}
      double value () const {return value_;}
      bool locked () const {return locked_;}
      void reset (double v = 0) {value_ = v; history_.clear (); jump_.clear (); locked_ = false; misses_ = 0;}
      // ritorna true se la correzione e' cambiata
      bool add (BeaconFix const& f)
      {
        if (!f.found)
          {
            if (++misses_ >= 8) locked_ = false;   // ~2 s senza beacon: «cerco», la correzione resta
            return false;
          }
        misses_ = 0;
        if (locked_ && std::abs (f.offsetHz - value_) > 3000.0)
          {
            jump_.push_back (f.offsetHz);
            if (jump_.size () < 3) return false;
            double const a = jump_[0], b = jump_[1], c = jump_[2];
            jump_.clear ();
            if (std::abs (a - b) > 500 || std::abs (b - c) > 500) return false;
            history_.clear ();
          }
        else jump_.clear ();
        history_.push_back (f.offsetHz);
        while (history_.size () > 7) history_.pop_front ();
        std::vector<double> v (history_.begin (), history_.end ());
        std::nth_element (v.begin (), v.begin () + v.size () / 2, v.end ());
        double const m = v[v.size () / 2];
        bool const changed = std::abs (m - value_) >= 1.0 || !locked_;
        value_ = m;
        locked_ = history_.size () >= 3;
        return changed;
      }
    private:
      double value_;
      std::deque<double> history_;
      std::vector<double> jump_;
      bool locked_ {false};
      int misses_ {0};
    };

    // FFT radix-2 in loco (N potenza di 2)
    inline void fft (std::vector<std::complex<float>>& a)
    {
      size_t const N = a.size ();
      for (size_t i = 1, j = 0; i < N; ++i)
        {
          size_t bit = N >> 1;
          for (; j & bit; bit >>= 1) j ^= bit;
          j ^= bit;
          if (i < j) std::swap (a[i], a[j]);
        }
      for (size_t len = 2; len <= N; len <<= 1)
        {
          double const ang = -2 * M_PI / double (len);
          std::complex<float> const wl (float (std::cos (ang)), float (std::sin (ang)));
          for (size_t i = 0; i < N; i += len)
            {
              std::complex<float> w (1.f, 0.f);
              for (size_t k = 0; k < len / 2; ++k, w *= wl)
                {
                  auto const u = a[i + k], v = a[i + k + len / 2] * w;
                  a[i + k] = u + v;
                  a[i + k + len / 2] = u - v;
                }
            }
        }
    }

    // spettro di potenza medio (Hann) di blocchi di N campioni I/Q, riordinato da -fs/2 a +fs/2
    inline std::vector<double> powerSpectrum (std::complex<float> const * x, size_t count, size_t N, int maxFrames = 8)
    {
      std::vector<double> out (N, 0.0);
      if (count < N || N < 16) return {};
      int frames = int (std::min<size_t> (size_t (maxFrames), count / N));
      std::vector<std::complex<float>> a (N);
      for (int f = 0; f < frames; ++f)
        {
          auto const * p = x + (count - size_t (frames - f) * N);   // gli ultimi blocchi
          for (size_t i = 0; i < N; ++i)
            {
              float const win = float (0.5 - 0.5 * std::cos (2 * M_PI * double (i) / double (N - 1)));
              a[i] = p[i] * win;
            }
          fft (a);
          for (size_t i = 0; i < N; ++i)
            out[(i + N / 2) % N] += double (std::norm (a[i]));
        }
      for (auto& v : out) v /= frames;
      return out;
    }
  }
}

#endif
