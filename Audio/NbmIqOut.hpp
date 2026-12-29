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
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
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
    // voce 565: la banda che serve attorno al centro (MAP65 e QMAP usano +-45 kHz, il filtro qui taglia a 46). Prima
    // erano +-48: a 96 kS/s bastava un DDS non al kHz intero per restare «fuori banda»
    static constexpr double HalfBand = 46000.0;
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
    // la banda utile attorno all'uscita sta dentro quella dell'SDR
    bool inBand (double slackHz = 0) const {return rateOk () && std::abs (out_ - center_) + HalfBand <= 0.5 * fsIn_ + slackHz;}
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
    // IC8TEM-Claude (29/12, voce 813, IC8TEM: «devi mantenere la compatibilità con linrad»): due canali sono lo stesso pacchetto,
    // coi numeri di Linrad: userx_no -2 e 87 volte I/Q del primo e I/Q del secondo canale, sempre float
    constexpr int DualPairs = Pairs / 2;

    inline void header (char * dst, double centerMHz, int msOfDay, std::uint16_t block, std::int8_t nrx)
    {
      float const rate = 96000.0f;
      std::int32_t const ms = msOfDay, ptr = 0;
      std::int8_t const dir = 1;
      std::memcpy (dst + 0, &centerMHz, 8);
      std::memcpy (dst + 8, &ms, 4);
      std::memcpy (dst + 12, &rate, 4);
      std::memcpy (dst + 16, &ptr, 4);
      std::memcpy (dst + 20, &block, 2);
      std::memcpy (dst + 22, &nrx, 1);
      std::memcpy (dst + 23, &dir, 1);
    }

    inline void pack (char * dst, double centerMHz, int msOfDay, std::uint16_t block, std::complex<float> const * s,
                      float scale)
    {
      header (dst, centerMHz, msOfDay, block, -1);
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

    // DualPairs e' dispari: il segno alternato lo decide il posto del campione nel flusso, dato dal numero di blocco
    inline void packDual (char * dst, double centerMHz, int msOfDay, std::uint16_t block, std::complex<float> const * a,
                          std::complex<float> const * b, float scale)
    {
      header (dst, centerMHz, msOfDay, block, -2);
      for (int i = 0; i < DualPairs; ++i)
        {
          float const s = ((block + i) & 1) == 0 ? -scale : scale;   // 87 e' dispari: block * 87 ha la parita' di block
          float const v[4] {a[i].real () * s, -a[i].imag () * s, b[i].real () * s, -b[i].imag () * s};
          std::memcpy (dst + 24 + 16 * i, v, sizeof v);
        }
    }
  }

  // IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): livello automatico
  // dell'uscita I/Q. MAP65 e QMAP portano ogni segnale trovato in interi a 16 bit: col guadagno fisso di prima (70000) e
  // un ricevitore dal rumore basso (provato con quello di IC-7610 e TCI: 1e-4 e 1e-6 del fondo scala) il misuratore dei
  // due programmi restava a 0 dB, MAP65 perdeva tutti i Q65 e QMAP i piu' deboli. Qui si misura il rumore e lo si porta
  // sempre allo stesso valore. Il rumore e' la mediana di uno spettro di 256 righe: un segnale forte o la riga dello zero
  // occupano poche righe e non spostano il guadagno.
  class IqLevel
  {
  public:
    static constexpr double Target = 64.0;     // rumore nei 96 kHz (valore efficace): 36 dB in QMAP, 33 in MAP65
    static constexpr double MaxGain = 1e9;     // rumore a -144 dB dal fondo scala: sotto non e' un ricevitore
    static constexpr int N = 256;              // righe da 375 Hz
    static constexpr int Need = 24;            // spettri per una misura
    static constexpr int Hop = 2048;           // uno spettro ogni 21 ms: una misura ogni mezzo secondo

    IqLevel ()
      : window_ (std::size_t (N)), twiddle_ (std::size_t (N / 2)), part_ (std::size_t (N)), sum_ (std::size_t (N), 0.0)
    {
      for (int i = 0; i < N; ++i)
        {
          double const w = 0.5 - 0.5 * std::cos (2 * M_PI * (i + 0.5) / N);
          window_[std::size_t (i)] = float (w);
          windowPower_ += w * w;
        }
      for (int i = 0; i < N / 2; ++i)
        twiddle_[std::size_t (i)] = {float (std::cos (2 * M_PI * i / N)), float (-std::sin (2 * M_PI * i / N))};
    }

    // campioni a 96 kHz prima del guadagno; minute = minuto UTC (il guadagno si ritocca al cambio di minuto)
    void feed (std::complex<float> const * x, std::size_t n, std::int64_t minute)
    {
      for (std::size_t i = 0; i < n; ++i)
        {
          if (wait_ > 0)
            {
              std::size_t const skip = std::min (n - i, std::size_t (wait_));
              wait_ -= int (skip);
              i += skip - 1;
              continue;
            }
          part_[std::size_t (fill_)] = x[i];
          if (++fill_ < N) continue;
          fill_ = 0;
          wait_ = Hop - N;
          addSpectrum ();
          // la prima misura si usa subito, con quello che c'e': i primi pacchetti hanno gia' un livello buono
          if (count_ >= Need || (gain_ <= 0 && count_ >= 1)) measure (minute);
        }
    }

    // livello fermo: il guadagno trovato non cambia piu' (misure di rumore di Sole e Luna)
    void setHold (bool on) {hold_ = on;}
    double gain () const {return gain_ > 0 ? gain_ : 70000.0;}
    double noise () const {return noise_;}      // valore efficace nei 96 kHz, fondo scala = 1; 0 = non misurato
    void reset ()
    {
      gain_ = noise_ = 0;
      fill_ = count_ = far_ = 0;
      wait_ = Hop;
      settled_ = false;
      std::fill (sum_.begin (), sum_.end (), 0.0);
    }

  private:
    void addSpectrum ()
    {
      std::complex<float> a[N];
      for (int i = 0, j = 0; i < N; ++i)       // inversione dei bit
        {
          a[j] = part_[std::size_t (i)] * window_[std::size_t (i)];
          int bit = N >> 1;
          for (; j & bit; bit >>= 1) j ^= bit;
          j |= bit;
        }
      for (int len = 2; len <= N; len <<= 1)
        for (int i = 0; i < N; i += len)
          for (int k = 0; k < len / 2; ++k)
            {
              std::complex<float> const w = twiddle_[std::size_t (k * (N / len))];
              std::complex<float> const u = a[i + k], b = a[i + k + len / 2];
              std::complex<float> const v {b.real () * w.real () - b.imag () * w.imag (),
                                           b.real () * w.imag () + b.imag () * w.real ()};
              a[i + k] = u + v;
              a[i + k + len / 2] = u - v;
            }
      double all = 0;
      for (int i = 0; i < N; ++i) all += std::norm (a[i]);
      if (!(all > 0) || !std::isfinite (all)) return;   // silenzio (pausa in trasmissione) o campioni rotti: non e' rumore
      for (int i = 0; i < N; ++i) sum_[std::size_t (i)] += std::norm (a[i]);
      ++count_;
    }

    void measure (std::int64_t minute)
    {
      std::vector<double> inside;              // +-40 kHz: i bordi sono attenuati dal filtro
      int const half = int (40000.0 * N / 96000.0);
      for (int i = -half; i <= half; ++i) inside.push_back (sum_[std::size_t ((i + N) % N)]);
      std::nth_element (inside.begin (), inside.begin () + std::ptrdiff_t (inside.size () / 2), inside.end ());
      noise_ = std::sqrt (inside[inside.size () / 2] / (count_ * windowPower_));
      bool const full = count_ >= Need;
      std::fill (sum_.begin (), sum_.end (), 0.0);
      count_ = 0;
      if (!(noise_ > 0)) return;
      double const want = std::min (Target / noise_, MaxGain);
      double const db = gain_ > 0 ? 20 * std::log10 (want / gain_) : 0;
      // guadagno fermo durante il minuto (i decoder confrontano pezzi lontani); si ritocca al cambio di minuto, o dopo
      // 2-3 s se il ricevitore ha cambiato davvero livello
      far_ = std::abs (db) > 10 ? far_ + 1 : 0;
      if (gain_ <= 0 || (!settled_ && full) || (!hold_ && (far_ >= 5 || (minute != minute_ && std::abs (db) > 1))))
        {
          gain_ = want;
          far_ = 0;
        }
      if (full) settled_ = true;
      minute_ = minute;
    }

    std::vector<float> window_;
    std::vector<std::complex<float>> twiddle_, part_;
    std::vector<double> sum_;
    double windowPower_ {0}, gain_ {0}, noise_ {0};
    int fill_ {0}, wait_ {Hop}, count_ {0}, far_ {0};   // i primi 21 ms si saltano: e' il transitorio dei filtri
    std::int64_t minute_ {-1};
    bool hold_ {false}, settled_ {false};
  };

  // voce 565: dal flusso a 96 kHz ai pacchetti di Linrad, sempre in passo con l'orologio.
  // - Il centro e' un numero intero di kHz: MAP65 e QMAP lo arrotondano, e con 144,1255 MHz mostravano tutto 500 Hz fuori
  //   posto. Chi sposta l'uscita (IqOut) usa lo stesso centro arrotondato.
  // - MAP65 e QMAP contano i campioni dall'inizio del minuto: se la sorgente si ferma (la radio in trasmissione) o perde
  //   campioni, quello che manca diventa silenzio, e i campioni arrivati in ritardo dopo il silenzio si buttano. Prima
  //   tutto il resto del minuto era spostato e non usciva niente (Q65-30 dopo la propria trasmissione).
  // - Certe DLL ExtIO mandano blocchi lunghi, anche di 2-3 s: aspettare il prossimo non e' un buco. Il silenzio parte solo
  //   dopo il blocco piu' lungo di questo minuto e di quello prima, e resta indietro di altrettanto: il blocco che arriva ci
  //   sta tutto.
  class LinradStream
  {
  public:
    static double roundCenter (double rfHz) {return 1000.0 * std::floor (rfHz / 1000.0 + 0.5);}

    void setCenter (double rfHz) {center_ = roundCenter (rfHz);}
    double center () const {return center_;}
    void setHold (bool on)
    {
      level_.setHold (on);
      levelB_.setHold (on);
    }
    // voce 813: due canali (due polarizzazioni)
    void setDual (bool on)
    {
      if (on == dual_) return;
      dual_ = on;
      restart ();
    }
    bool dual () const {return dual_;}
    // uno solo per i due canali, se no l'angolo di polarizzazione di MAP65 sarebbe falso: quello del canale col rumore piu' alto.
    // Un canale muto (antenna staccata) non conta
    double gain () const
    {
      if (!dual_ || !(levelB_.noise () > 0)) return level_.gain ();
      return level_.noise () > 0 ? std::min (level_.gain (), levelB_.gain ()) : levelB_.gain ();
    }
    double noise () const {return dual_ ? std::max (level_.noise (), levelB_.noise ()) : level_.noise ();}
    std::uint16_t block () const {return block_;}
    bool running () const {return running_;}
    // sorgente riaperta o frequenza cambiata: via quello che resta e la misura del livello
    void restart ()
    {
      rest_.clear ();
      restB_.clear ();
      level_.reset ();
      levelB_.reset ();
      running_ = stalled_ = false;
      longest_ = longestBefore_ = lateUntilMs_ = 0;
    }

    // Da chiamare a ogni giro, anche senza campioni (n = 0). utcMs = adesso; mute = propria trasmissione, si mandano zeri.
    // send (byte, quanti) spedisce un pacchetto e dice se e' andato; restituisce i pacchetti spediti.
    template <typename Send>
    int feed (std::complex<float> const * x, std::size_t n, std::int64_t utcMs, bool mute, Send&& send)
    {
      return feed (x, nullptr, n, utcMs, mute, std::forward<Send> (send));
    }

    // y: gli stessi istanti dal secondo canale (con setDual); senza, il secondo canale e' silenzio
    template <typename Send>
    int feed (std::complex<float> const * x, std::complex<float> const * y, std::size_t n, std::int64_t utcMs, bool mute, Send&& send)
    {
      std::size_t const pairs = dual_ ? linrad::DualPairs : linrad::Pairs;
      if (n > 0) dataMs_ = utcMs;
      else if (!running_ || utcMs - dataMs_ > Silence)
        {
          running_ = false;                    // ricevitore fermo da tanto: MAP65 e QMAP devono dire che non arriva niente
          return 0;
        }
      std::int64_t const minute = utcMs / 60000;
      if (minute != minute_)
        {
          longestBefore_ = longest_;
          longest_ = 0;
        }
      longest_ = std::max (longest_, std::int64_t (n));
      // NBMODES fermo a cavallo del minuto, o un blocco lungo: i campioni del minuto prima sposterebbero tutto quello nuovo
      std::size_t const inMinute = std::size_t (utcMs % 60000 * PerMs);
      if (n > inMinute + 250 * PerMs)
        {
          x += n - inMinute;
          if (y) y += n - inMinute;
          n = inMinute;
        }
      std::int64_t const have = std::int64_t (n);
      if (!running_ || minute != minute_ || utcMs < nowMs_ || utcMs - nowMs_ > 60000)
        {
          // al cambio di minuto MAP65 e QMAP ripartono da zero, e il conto con loro. Partendo a meta' di un minuto, o se si
          // sposta l'orologio, si conta da questo blocco
          bool const next = running_ && minute > minute_ && utcMs - nowMs_ <= 60000;
          if (minute != minute_)                   // un resto del minuto prima
            {
              rest_.clear ();
              restB_.clear ();
            }
          running_ = true;
          minute_ = minute;
          anchorMs_ = next ? minute * 60000 : utcMs;
          count_ = next ? 0 : -have;
        }
      nowMs_ = utcMs;
      std::int64_t miss = (utcMs - anchorMs_) * PerMs - count_ - have;
      std::int64_t const block = std::max (longest_, longestBefore_), wait = n > 0 ? 0 : block;
      bool const late = utcMs < lateUntilMs_;
      bool moved = true;
      if (miss > wait + (stalled_ && n == 0 ? 0 : Slack))
        {
          miss -= wait;
          count_ += miss;
          if (miss > std::int64_t (Keep))      // buco lungo: solo il numero di blocco, il silenzio lo mettono loro
            {
              std::int64_t const jump = (miss - std::int64_t (Keep)) / std::int64_t (pairs) + 1;
              block_ = std::uint16_t (block_ + jump);
              miss = std::max<std::int64_t> (0, miss - jump * std::int64_t (pairs));
            }
          rest_.insert (rest_.end (), std::size_t (miss), std::complex<float> {0, 0});
          if (dual_) restB_.resize (rest_.size ());
          stalled_ = n == 0;
        }
      else if (n > 0 && -miss > (late ? Jitter : Slack))
        {
          std::size_t const old = std::min (n, std::size_t (-miss));
          x += old;
          if (y) y += old;
          n -= old;
        }
      else moved = false;
      // dopo un buco la sorgente puo' mandare quello che aveva in memoria: finche' non e' in passo da un po', niente tolleranza
      if (moved) lateUntilMs_ = utcMs + 1000 + block / PerMs;
      if (n > 0)
        {
          stalled_ = false;
          count_ += std::int64_t (n);
          if (mute) rest_.insert (rest_.end (), n, std::complex<float> {0, 0});
          else
            {
              level_.feed (x, n, minute);
              addFinite (rest_, x, n);
              if (dual_ && y)
                {
                  levelB_.feed (y, n, minute);
                  addFinite (restB_, y, n);
                }
            }
          if (dual_) restB_.resize (rest_.size ());
        }
      if (blocked_ && rest_.size () > 2 * Keep)
        {
          // la rete non sta al passo: via i pacchetti piu' vecchi, contati nel numero di blocco
          std::size_t const lost = (rest_.size () - Keep) / pairs;
          rest_.erase (rest_.begin (), rest_.begin () + std::ptrdiff_t (lost * pairs));
          if (dual_) restB_.erase (restB_.begin (), restB_.begin () + std::ptrdiff_t (lost * pairs));
          block_ = std::uint16_t (block_ + lost);
        }
      int sent = 0;
      std::size_t pos = 0;
      blocked_ = false;
      float const scale = float (gain ());
      int const msOfDay = int (utcMs % 86400000);
      for (; pos + pairs <= rest_.size (); pos += pairs)
        {
          char bytes[linrad::Bytes];
          if (dual_) linrad::packDual (bytes, center_ / 1e6, msOfDay, block_, rest_.data () + pos, restB_.data () + pos, scale);
          else linrad::pack (bytes, center_ / 1e6, msOfDay, block_, rest_.data () + pos, scale);
          if (!send (static_cast<char const *> (bytes), int (linrad::Bytes)))
            {
              blocked_ = true;
              break;
            }
          ++block_;
          ++sent;
        }
      rest_.erase (rest_.begin (), rest_.begin () + std::ptrdiff_t (pos));
      if (dual_) restB_.erase (restB_.begin (), restB_.begin () + std::ptrdiff_t (pos));
      return sent;
    }

  private:
    // un solo valore non finito cancellerebbe tutto il minuto nei due programmi
    static void addFinite (std::vector<std::complex<float>>& to, std::complex<float> const * x, std::size_t n)
    {
      for (std::size_t i = 0; i < n; ++i)
        to.push_back (std::isfinite (x[i].real ()) && std::isfinite (x[i].imag ()) ? x[i] : std::complex<float> {0, 0});
    }

    static constexpr std::int64_t PerMs = 96;                        // campioni per millisecondo
    static constexpr std::int64_t Slack = 48000;                     // mezzo secondo di tolleranza sui tempi della sorgente
    static constexpr std::int64_t Jitter = 9600;                     // un decimo, subito dopo un buco
    static constexpr std::int64_t Silence = 300000;                  // silenzio al posto della sorgente: al massimo 5 minuti
    static constexpr std::size_t Keep = 96000;                       // un secondo

    std::vector<std::complex<float>> rest_, restB_;                  // restB_ e levelB_: secondo canale, lunghi uguali
    IqLevel level_, levelB_;
    bool dual_ {false};
    double center_ {0};
    std::uint16_t block_ {0};
    std::int64_t anchorMs_ {0}, nowMs_ {0}, dataMs_ {0}, minute_ {-1}, count_ {0};
    std::int64_t longest_ {0}, longestBefore_ {0};                   // blocco piu' lungo di questo minuto e di quello prima
    std::int64_t lateUntilMs_ {0};
    bool running_ {false}, stalled_ {false}, blocked_ {false};       // stalled_: non arriva niente, si va avanti col silenzio
  };

  // voce 565: dove mettere il centro del ricevitore perche' i 96 kHz attorno a outHz stiano nella sua banda, con la riga
  // dello zero (SDRplay e quasi tutti gli SDR) fuori dai 90 kHz di MAP65 e QMAP appena il campionamento lo permette.
  // others = tratti [da, a] degli altri canali accesi (stesse frequenze di outHz), che devono restare dentro. Falso se non
  // ci si sta (o il campionamento e' sotto i 96 kHz): center non si tocca.
  inline bool iqOutCenter (double outHz, double fs, std::vector<std::pair<double, double>> const& others, double& center)
  {
    if (fs < IqOut::OutRate) return false;
    double const off = std::max (0.0, std::min (fs / 4, fs / 2 - 49000.0));
    double lo = outHz - IqOut::HalfBand, hi = outHz + IqOut::HalfBand;
    for (auto const& o : others)
      {
        lo = std::min (lo, o.first);
        hi = std::max (hi, o.second);
      }
    for (double const c : {outHz - off, outHz + off, 0.5 * (lo + hi)})
      if (c - 0.5 * fs <= lo + 0.5 && c + 0.5 * fs >= hi - 0.5)
        {
          center = c;
          return true;
        }
    return false;
  }
}

#endif
