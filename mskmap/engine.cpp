// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 820: il motore di MSKMAP, vedi engine.hpp
#include "engine.hpp"
#include "screen.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fftw3.h>
#include <sstream>

typedef std::complex<float> cf;

extern "C" void msk144decodeframe_ (cf * c, float * softbits, char * message, int * ok, std::size_t);

namespace nbm
{
  namespace mskmap
  {
    namespace
    {
      double constexpr Pi = 3.14159265358979323846;
      int constexpr Frame = 864, Narrow = 8192, Middle = 1024;   // Middle: la riga di 1500 Hz, il centro di ogni canale
      int constexpr Pass = 900, Skirt = 200;                     // il filtro di «analytic», piu' la tolleranza
      int constexpr Fine = 9, Long = 7;                          // passi di frequenza attorno a un candidato
      double constexpr FineHz = 2.0, LongHz = 10.0 / 7;
      double const lineHz = 12000.0 / Narrow;
      double constexpr Density = 0.67 / 1950;                    // rumore per Hz di mskrtd: 0,67 nei 1950 Hz del filtro di «analytic»

      // vettori allineati per FFTW
      struct Buffer
      {
        explicit Buffer (std::size_t n) : p {reinterpret_cast<cf *> (fftwf_malloc (n * sizeof (cf)))}, size {n} {std::fill (p, p + n, cf {});}
        ~Buffer () {fftwf_free (p);}
        Buffer (Buffer const&) = delete;
        Buffer& operator= (Buffer const&) = delete;
        operator cf * () const {return p;}
        cf * p;
        std::size_t size;
      };
      struct Plan
      {
        Plan (int n, cf * in, cf * out, int sign)
          : p {fftwf_plan_dft_1d (n, reinterpret_cast<fftwf_complex *> (in), reinterpret_cast<fftwf_complex *> (out), sign, FFTW_MEASURE)} {}
        ~Plan () {fftwf_destroy_plan (p);}
        Plan (Plan const&) = delete;
        Plan& operator= (Plan const&) = delete;
        void operator() () const {fftwf_execute (p);}
        void operator() (cf * in, cf * out) const {fftwf_execute_dft (p, reinterpret_cast<fftwf_complex *> (in), reinterpret_cast<fftwf_complex *> (out));}
        fftwf_plan p;
      };

      // (a + ib)(c + id) scritto per esteso: senza -ffast-math quello di std::complex controlla i NaN e non si vettorizza
      inline cf mul (cf a, cf b)
      {
        return {a.real () * b.real () - a.imag () * b.imag (), a.real () * b.imag () + a.imag () * b.real ()};
      }

      // msk_peak_offset di lib/msk_spectrum.f90
      float peakOffset (cf const * s, int i, int n)
      {
        if (i <= 0 || i >= n - 1) return 0;
        cf const curve = 2.f * s[i] - s[i - 1] - s[i + 1];
        float const scale = std::max (std::abs (s[i - 1]), std::max (std::abs (s[i]), std::abs (s[i + 1])));
        if (!(scale > 0) || std::abs (curve) <= 1.2e-7f * scale) return 0;
        float const x = -((s[i - 1] - s[i + 1]) / curve).real ();
        return std::isfinite (x) ? x : 0;
      }

      std::string trimmed (char const * s, int n)
      {
        while (n > 0 && (s[n - 1] == ' ' || !s[n - 1])) --n;
        return {s, std::size_t (n)};
      }
    }

    struct Engine::Private
    {
      Config c;
      int wide;
      std::vector<long> centre;                // riga dello spettro largo su cui sta ogni canale
      std::vector<float> noise;                // rumore medio di ogni canale, < 0 = non ancora misurato
      std::vector<float> shape;                // filtro del canale
      std::vector<int> shapeAt;                // righe che non sono zero
      float noiseBandDb;                       // dalla banda del canale a 2500 Hz
      float level;                             // potenza a cui si porta il rumore: il canale e' piu' largo, la soglia 1,3 del
                                               // sincronismo deve vedere il segnale grande come lo vede mskrtd
      float shapeSum {0};                      // guadagno in potenza del filtro
      Buffer in, spec, line, chan, square, squareSpec, frame, frameSpec;
      Buffer corr, corrOut, turned, templ;
      std::vector<std::vector<cf>> fineTurn, longTurn;
      std::vector<float> mag, power;
      Plan toSpec, toChan, toSquare, toFrame, toCorr;
      std::vector<double> sums;

      explicit Private (Config const& config)
        : c {config}, wide {Narrow * config.ratio}
        , in (std::size_t (wide)), spec (std::size_t (wide)), line (Narrow), chan (Narrow), square (Narrow), squareSpec (Narrow)
        , frame (Frame), frameSpec (Frame), corr (Frame), corrOut (std::size_t (Fine) * 8 * Frame), turned (std::size_t (Fine) * 8 * Frame), templ (Frame)
        , mag (Frame), power (Narrow)
        , toSpec {wide, in, spec, FFTW_FORWARD}, toChan {Narrow, line, chan, FFTW_BACKWARD}, toSquare {Narrow, square, squareSpec, FFTW_FORWARD}
        , toFrame {Frame, frame, frameSpec, FFTW_FORWARD}, toCorr {Frame, corr, corrOut, FFTW_BACKWARD}
        , sums (Narrow + 1)
      {
        for (double f = c.low; f <= c.high + 1; f += c.step) centre.push_back (std::lround (f / lineHz));
        noise.assign (centre.size (), -1.f);
        double const a = Pass + c.tolerance, b = a + Skirt;
        double band = 0;
        for (int k = -int (b / lineHz) - 1; k <= int (b / lineHz) + 1; ++k)
          {
            double const f = std::abs (k * lineHz);
            float const h = f <= a ? 1.f : f >= b ? 0.f : float (0.5 * (1 + std::cos (Pi * (f - a) / (b - a))));
            if (h <= 0) continue;
            shape.push_back (h);
            shapeAt.push_back (k);
            band += double (h) * h * lineHz;
            shapeSum += h * h;
          }
        noiseBandDb = float (10 * std::log10 (band / 2500.0));
        level = float (Density * band);

        std::fill (frame.p, frame.p + Frame, cf {});           // i piani di FFTW possono averlo sporcato
        // parola di sincronismo, le due copie nella trama: le stesse forme di msk144sync
        int const s8[] {-1, 1, 1, 1, -1, -1, 1, -1};
        float pp[12];
        for (int i = 0; i < 12; ++i) pp[i] = float (std::sin (i * Pi / 12));
        for (int i = 0; i < 42; ++i)
          {
            float const re = pp[i % 12] * s8[2 * (i / 12) + 1], im = pp[(i + 6) % 12] * s8[2 * ((i + 6) / 12)];
            frame[i] = frame[i + 336] = {re, im};
          }
        toFrame ();
        for (int i = 0; i < Frame; ++i) templ[i] = std::conj (frameSpec[i]) / float (Frame);

        auto const turns = [] (int n, double step, int frames) {
            std::vector<std::vector<cf>> all;
            for (int k = 0; k < n; ++k)
              {
                std::vector<cf> t (std::size_t (frames * Frame));
                double const w = -2 * Pi * (k - n / 2) * step / 12000;
                for (std::size_t i = 0; i < t.size (); ++i) t[i] = cf (std::polar (1.0, w * double (i + 1)));
                all.push_back (std::move (t));
              }
            return all;
          };
        fineTurn = turns (Fine, FineHz, 3);
        longTurn = turns (Long, LongHz, 8);
      }

      // porta a zero la frequenza f
      static void turn (cf const * x, int n, double f, cf * out)
      {
        std::complex<double> w {1, 0};
        auto const step = std::polar (1.0, -2 * Pi * f / 12000);
        for (int i = 0; i < n; ++i)
          {
            w *= step;
            out[i] = mul (x[i], cf (w));
          }
      }

      // Le stesse prove di msk144sync + msk144decodeframe: nframes trame attorno alla frequenza f, i modi di sommarle in ordine.
      // Correlazione di ogni trama una volta sola per frequenza; quella di una media e' la somma
      bool attempt (cf const * x, int nframes, double f, std::vector<std::vector<cf>> const& turns, double stepHz,
                    unsigned const * patterns, int npatterns, std::string& message, double& found, int& frames)
      {
        std::vector<cf> base (std::size_t (nframes * Frame));
        turn (x, nframes * Frame, f, base.data ());
        int const nf = int (turns.size ());
        std::vector<float> best (std::size_t (npatterns), 0.f);
        std::vector<int> at (std::size_t (npatterns), 0);
        for (int k = 0; k < nf; ++k)
          {
            cf * const t = turned + k * nframes * Frame;
            cf const * const w = turns[std::size_t (k)].data ();
            for (int i = 0; i < nframes * Frame; ++i) t[i] = mul (base[std::size_t (i)], w[i]);
            for (int j = 0; j < nframes; ++j)
              {
                std::memcpy (frame.p, t + j * Frame, Frame * sizeof (cf));
                toFrame ();
                for (int i = 0; i < Frame; ++i) corr[i] = mul (frameSpec[i], templ[i]);
                toCorr ();
                std::memcpy (static_cast<void *> (all (k, j, nframes)), corrOut.p, Frame * sizeof (cf));
              }
            for (int q = 0; q < npatterns; ++q)
              {
                float const m = magnitudes (k, nframes, patterns[q]);
                if (k == 0 || m > best[std::size_t (q)]) {best[std::size_t (q)] = m; at[std::size_t (q)] = k;}
              }
          }
        for (int q = 0; q < npatterns; ++q)
          {
            int n = 0;
            for (int j = 0; j < nframes; ++j) n += patterns[q] >> j & 1;
            if (std::sqrt (best[std::size_t (q)] / float (n)) / 48.f < 1.3f) continue;
            int const k = at[std::size_t (q)];
            magnitudes (k, nframes, patterns[q]);
            cf sum[Frame] {};
            for (int j = 0; j < nframes; ++j)
              if (patterns[q] >> j & 1)
                for (int i = 0; i < Frame; ++i) sum[i] += turned[(k * nframes + j) * Frame + i];
            int peaks[2];
            for (int& p : peaks)
              {
                p = int (std::max_element (mag.begin (), mag.end ()) - mag.begin ());
                for (int i = std::max (0, p - 6); i <= std::min (Frame - 1, p + 8); ++i) mag[std::size_t (i)] = 0;
              }
            for (int p : peaks)
              for (int const shift : {p, std::max (0, p - 1), std::min (Frame - 1, p + 1)})
                {
                  cf one[Frame];
                  std::copy (sum + shift, sum + Frame, one);
                  std::copy (sum, sum + shift, one + (Frame - shift));
                  if (!mayDecode (one)) continue;
                  float soft[144];
                  char text[37];
                  int ok = 0;
                  msk144decodeframe_ (one, soft, text, &ok, sizeof text);
                  if (ok <= 0) continue;
                  message = trimmed (text, sizeof text);
                  if (message.empty () || !possible (message)) continue;
                  found = f + (k - nf / 2) * stepHz;
                  frames = n;
                  return true;
                }
          }
        return false;
      }

      std::vector<cf> store;
      cf * all (int k, int j, int nframes)
      {
        if (store.empty ()) store.resize (std::size_t (Fine) * 8 * Frame);
        return &store[std::size_t ((k * nframes + j) * Frame)];
      }
      float magnitudes (int k, int nframes, unsigned pattern)
      {
        float re[Frame] {}, im[Frame] {};
        for (int j = 0; j < nframes; ++j)
          {
            if (!(pattern >> j & 1)) continue;
            auto const * s = reinterpret_cast<float const *> (all (k, j, nframes));
            for (int i = 0; i < Frame; ++i) {re[i] += s[2 * i]; im[i] += s[2 * i + 1];}
          }
        float top = 0;
        for (int i = 0; i < Frame; ++i) mag[std::size_t (i)] = re[i] * re[i] + im[i] * im[i];
        for (int i = 0; i < Frame; ++i) top = std::max (top, mag[std::size_t (i)]);
        return top;
      }

      // msk144spd: i due toni del segnale al quadrato ogni 18 ms, poi i cinque momenti migliori. at = campione del centro
      bool shortPings (std::string& message, double& hz, int& frames, int& atSample)
      {
        int constexpr Steps = 28;
        double const df = 12000.0 / Frame;
        float level[Steps], ratio[Steps], error[Steps];
        int const span = int (std::lround (2.0 * c.tolerance / df));
        int const lowTone = int (std::lround (2000 / df)), highTone = int (std::lround (4000 / df));
        for (int s = 0; s < Steps; ++s)
          {
            cf const * x = chan + 216 * s;
            for (int i = 0; i < Frame; ++i) frame[i] = mul (x[i], x[i]);
            for (int i = 0; i < 12; ++i)
              {
                float const w = float ((1 - std::cos (i * Pi / 12)) / 2);
                frame[i] *= w;
                frame[Frame - 1 - i] *= w;
              }
            toFrame ();
            float a[2], r[2], e[2];
            for (int t = 0; t < 2; ++t)
              {
                int const tone = t ? highTone : lowTone;
                float top = -1, sum = 0;
                int peak = tone;
                for (int i = tone - span; i <= tone + span; ++i)
                  {
                    float const v = std::norm (frameSpec[i]);
                    sum += v;
                    if (v > top) {top = v; peak = i;}
                  }
                a[t] = top;
                r[t] = top / ((sum - top) / (2 * span + 1) + 0.01f);
                e[t] = float ((peak + peakOffset (frameSpec, peak, Frame)) * df - (t ? 4000 : 2000)) / 2;
              }
            level[s] = std::max (a[0], a[1]);
            ratio[s] = std::max (r[0], r[1]);
            error[s] = a[1] >= a[0] ? e[1] : e[0];
          }
        float sorted[Steps];
        std::copy (level, level + Steps, sorted);
        std::nth_element (sorted, sorted + Steps / 4 - 1, sorted + Steps);
        float const ground = sorted[Steps / 4 - 1];
        if (!(ground > 0) || !std::isfinite (ground)) return false;
        int cand[5], n = 0;
        auto const pick = [&] (float * v, float threshold, int tries) {
            for (int k = 0; k < tries; ++k)
              {
                int const i = int (std::max_element (v, v + Steps) - v);
                if (v[i] < threshold) break;
                if (std::abs (error[i]) <= c.tolerance) cand[n++] = i;
                v[i] = 0;
              }
          };
        pick (level, 3 * ground, 5);
        if (n < 3) pick (ratio, 12, 5 - n);
        static unsigned const patterns[] {2, 1, 4, 3, 6, 7};   // la trama in mezzo, le altre due, le medie
        for (int k = 0; k < n; ++k)
          {
            int const start = 216 * cand[k] + 1;               // il «+1» di nstart: un campione, tenuto com'e'
            int const begin = std::min (std::max (0, start - Frame), 8 * Frame - 3 * Frame);
            if (!attempt (chan + begin, 3, 1500 + error[cand[k]], fineTurn, FineHz, patterns, 6, message, hz, frames)) continue;
            atSample = 216 * cand[k] + Frame / 2;
            return true;
          }
        return false;
      }

      // i due toni sull'intero blocco, e solo li' le medie di 4, 5 e 7 trame di mskrtd
      bool longPings (std::string& message, double& hz, int& frames)
      {
        for (int i = 0; i < Block; ++i) square[i] = mul (chan[i], chan[i]);
        std::fill (square.p + Block, square.p + Narrow, cf {});
        toSquare ();
        int const span = int (2.0 * c.tolerance / lineHz);
        int const low = int (std::lround (2000 / lineHz)), high = int (std::lround (4000 / lineHz));
        int const from = std::max (0, low - span - 104), to = std::min (Narrow, high + span + 105);
        sums[std::size_t (from)] = 0;
        for (int i = from; i < to; ++i)
          {
            power[std::size_t (i)] = std::norm (squareSpec[i]);
            sums[std::size_t (i) + 1] = sums[std::size_t (i)] + power[std::size_t (i)];
          }
        auto const ratio = [&] (int i) {
            int const a = std::max (from, i - 100), b = std::min (to, i + 101);
            return float (power[std::size_t (i)] * (b - a) / (sums[std::size_t (b)] - sums[std::size_t (a)] + 1e-9));
          };
        float best[2] {};
        int at[2] {};
        for (int d = -span; d <= span; ++d)
          {
            float const l = ratio (low + d);
            float const s = l + std::max (ratio (high + d), std::max (ratio (high + d - 1), ratio (high + d + 1)));
            if (s <= c.longThreshold) continue;
            int const slot = best[0] > 0 && std::abs (at[0] - d) < 12 ? 0 : best[1] > 0 && std::abs (at[1] - d) < 12 ? 1 : best[0] <= best[1] ? 0 : 1;
            if (s > best[slot]) {best[slot] = s; at[slot] = d;}
          }
        static unsigned const patterns[] {0x0f, 0x3c, 0x1f, 0x7f};
        int const first = best[1] > best[0] ? 1 : 0;
        for (int const k : {first, 1 - first})
          if (best[k] > 0 && attempt (chan, 8, 1500 + at[k] * lineHz / 2, longTurn, LongHz, patterns, 4, message, hz, frames)) return true;
        return false;
      }

      // rumore atteso in un canale, dalla mediana di tutta la banda: serve finche' il suo non e' misurato, se no una stazione che sta
      // gia' trasmettendo all'avvio passerebbe per rumore
      std::vector<float> lines;
      float expectedNoise ()
      {
        long const edge = std::lround (std::min (44000.0, 6000.0 * c.ratio - 4000) / lineHz);
        lines.clear ();
        for (long k = -edge; k <= edge; k += 3) lines.push_back (std::norm (spec[(k + wide) % wide]));
        auto const middle = lines.begin () + std::ptrdiff_t (lines.size () / 2);
        std::nth_element (lines.begin (), middle, lines.end ());
        return *middle / 0.6931f * shapeSum * float (Narrow) / float (Block);
      }

      // durata e forza dal profilo di potenza, a passi di 18 ms
      void measure (Decode& d, double t, int atSample, float ground) const
      {
        int constexpr Slices = Block / 216;
        float s[Slices];
        for (int i = 0; i < Slices; ++i)
          {
            float sum = 0;
            for (int j = 0; j < 216; ++j) sum += std::norm (chan[i * 216 + j]);
            s[i] = sum / 216;
          }
        int top = 0;
        float peak = 0;
        for (int i = 0; i + 4 <= Slices; ++i)
          {
            float const m = (s[i] + s[i + 1] + s[i + 2] + s[i + 3]) / 4;
            bool const here = atSample < 0 || std::abs (216 * (i + 2) - atSample) <= 3 * 432;
            if (here && m > peak) {peak = m; top = i;}
          }
        int a = top + 1, b = top + 2;
        float const edge = 1.5f * ground;
        while (a > 0 && s[a - 1] > edge) --a;
        while (b < Slices - 1 && s[b + 1] > edge) ++b;
        d.from = t + a * 216 / 12000.0;
        d.to = t + (b + 1) * 216 / 12000.0;
        d.db = 10 * std::log10 (std::max (peak / ground - 1, 0.03f)) + noiseBandDb;
      }
    };

    Engine::Engine (Config const& c) : p_ {new Private {c}} {}
    Engine::~Engine () = default;
    int Engine::blockSize () const {return Block * p_->c.ratio;}
    int Engine::hopSize () const {return Hop * p_->c.ratio;}
    bool possible (std::string const& message)
    {
      std::vector<std::string> w;
      std::istringstream in {message};
      for (std::string s; in >> s;) w.push_back (s);
      auto const digit = [] (char c) {return c >= '0' && c <= '9';};
      auto const tail = [] (std::string const& s) {return s == "RRR" || s == "RR73" || s == "73";};
      if (w.size () >= 3 && w.size () <= 4 && w[0][0] == '<' && w[1][0] != '<')
        {
          auto const& s = w[2];                // <...> NOMINATIVO e poi: chiusura, locatore o rapporto
          bool const grid = s.size () == 4 && s[0] >= 'A' && s[0] <= 'R' && s[1] >= 'A' && s[1] <= 'R' && digit (s[2]) && digit (s[3]);
          std::size_t const sign = !s.empty () && s[0] == 'R' ? 1 : 0;
          bool const report = s.size () == sign + 3 && (s[sign] == '+' || s[sign] == '-') && digit (s[sign + 1]) && digit (s[sign + 2]);
          return w.size () == 3 ? tail (s) || grid || report : !tail (w[3]);
        }
      // NOMINATIVO <...> e la chiusura: prima del <...> c'e' una parola sola
      if (w.size () >= 3 && w.size () <= 4 && w[2][0] == '<' && w[0] != "CQ" && w[1][0] != '<') return w.size () == 4 && !tail (w[3]);
      return true;
    }

    int Engine::channels () const {return int (p_->centre.size ());}
    void Engine::setLongAverages (bool on) {p_->c.longAverages = on;}
    void Engine::restart () {std::fill (p_->noise.begin (), p_->noise.end (), -1.f);}

    std::vector<Decode> Engine::process (std::complex<float> const * samples, double t)
    {
      auto& p = *p_;
      std::vector<Decode> found;
      // un pezzo di silenzio (NBMODES in trasmissione, pacchetti persi): si decodifica quello che c'e', ma non e' una misura del rumore
      int const zeros = int (std::count (samples, samples + blockSize (), cf {}));
      if (zeros == blockSize ()) return found;
      bool const whole = zeros <= blockSize () / 100;
      std::copy (samples, samples + blockSize (), p.in.p);
      std::fill (p.in.p + blockSize (), p.in.p + p.wide, cf {});
      p.toSpec ();
      float expected = -1;
      for (std::size_t k = 0; k < p.centre.size (); ++k)
        {
          std::fill (p.line.p, p.line.p + Narrow, cf {});
          for (std::size_t i = 0; i < p.shape.size (); ++i)
            {
              long const from = ((p.centre[k] + p.shapeAt[i]) % p.wide + p.wide) % p.wide;
              p.line[(Middle + p.shapeAt[i] + Narrow) % Narrow] = p.spec[from] * p.shape[i];
            }
          p.toChan ();
          float power = 0;
          for (int i = 0; i < Block; ++i) power += std::norm (p.chan[i]);
          power /= Block;
          if (!(power > 0) || !std::isfinite (power)) continue;
          float& noise = p.noise[k];
          if (noise <= 0 && expected < 0) expected = p.expectedNoise ();
          float const before = noise > 0 ? noise : expected > 0 ? std::min (power, expected) : power;
          float const gain = std::sqrt (p.level / before);
          for (int i = 0; i < Block; ++i) p.chan[i] *= gain;
          Decode d;
          double hz = 0;
          int at = -1;
          if (p.shortPings (d.message, hz, d.frames, at) || (p.c.longAverages && p.longPings (d.message, hz, d.frames)))
            {
              d.hz = p.centre[k] * lineHz + hz - 1500;
              p.measure (d, t, at, p.level);
              found.push_back (std::move (d));
              if (noise <= 0 && whole) noise = before;
            }
          // come mskrtd: sale piano, scende subito, e coi ping decodificati non si tocca
          else if (whole) noise = noise <= 0 || power < noise ? power : 0.9f * noise + 0.1f * power;
        }
      // un messaggio in un blocco viene da una stazione sola: vale il canale dove e' piu' forte. Via i canali vicini e i fantasmi
      std::vector<Decode> one;
      for (auto& d : found)
        {
          auto const same = std::find_if (one.begin (), one.end (), [&d] (Decode const& o) {return o.message == d.message;});
          if (same == one.end ()) one.push_back (std::move (d));
          else if (d.db > same->db) *same = std::move (d);
        }
      return one;
    }

    std::vector<float> Engine::spectrum (double low, double high, int n) const
    {
      auto const& p = *p_;
      std::vector<float> out (std::size_t (std::max (0, n)), 0.f);
      double const from = low / lineHz, width = (high - low) / lineHz / std::max (1, n);
      for (int i = 0; i < n; ++i)
        {
          long const a = std::lround (from + i * width), b = std::max (a + 1, std::lround (from + (i + 1) * width));
          float sum = 0;
          for (long k = a; k < b; ++k) sum += std::norm (p.spec[((k % p.wide) + p.wide) % p.wide]);
          out[std::size_t (i)] = sum / float (b - a);
        }
      return out;
    }

    PingList::Ping const& PingList::add (Decode const& d, bool * isNew)
    {
      last_.erase (std::remove_if (last_.begin (), last_.end (), [&d] (Ping const& o) {return o.to < d.from - 5;}), last_.end ());
      for (auto& o : last_)
        if (o.message == d.message && std::abs (o.hz - d.hz) < 100 && d.from <= o.to + 0.1 && d.to >= o.from - 0.1)
          {
            if (d.db > o.db)
              {
                o.db = d.db;
                o.hz = d.hz;
              }
            o.from = std::min (o.from, d.from);
            o.to = std::max (o.to, d.to);
            o.frames = std::min (o.frames, d.frames);
            ++o.blocks;
            if (isNew) *isNew = false;
            return o;
          }
      Ping n;
      static_cast<Decode&> (n) = d;
      n.id = next_++;
      last_.push_back (n);
      if (isNew) *isNew = true;
      return last_.back ();
    }
  }
}
