// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IMPULSE_REJECT_HPP
#define NBM_IMPULSE_REJECT_HPP

// IC8TEM-Claude (11/12, voce 210, IC8TEM: «idea interessante, manda a compilare»): scarto degli impulsi a larga banda
// nei due motori FSK441 (MSHV e «N»). Idea dalla guida di George Smart M1GEO («Meteor Scatter Reception on RTL-SDR»,
// george-smart.co.uk, 2015): il termostato del vicino da' impulsi brevi di rumore forte che MSHV prende per ping e
// decodifica in testo spazzatura. Un ping si scarta solo se ha TUTTE queste cose:
//  - e' corto: l'energia sta sopra -10 dB dal suo picco per al massimo ~25 ms (misura a passi di 2,5 ms, non i 20 ms
//    del rivelatore di MSHV, che allunga un clic da 5 ms a 40 ms);
//  - e' piatto: energia simile su tutta la banda dei toni (piattezza spettrale alta);
//  - non ha i 4 toni FSK441 (882/1323/1764/2205 Hz con uno spostamento comune fino a +-400 Hz) sopra il resto, ne'
//    simboli da tono puro FSK441 (filtri adattati);
//  - e' da solo: fuori dall'impulso la finestra del ping e' rumore (un clic sopra un ping vero non lo porta via).
// Un ping debole (picco vicino al rumore) risulta lungo e non si scarta mai: nel dubbio il ping resta.
// Funzione pura, senza Qt: la usano decoderms.cpp (MSHV) e NbmFsk441N.cpp; prova in test_nbm_impulse_reject.

#include <algorithm>
#include <cmath>
#include <vector>

namespace nbm
{
  namespace impulse
  {
    struct Params
    {
      double maxMs {25.0};        // piu' corto di cosi' (sopra -10 dB dal picco)
      double minFlatness {0.35};  // piattezza spettrale (media geometrica / aritmetica) da cui l'energia e' «uguale ovunque»
      double minToneRatio {6.0};  // i 4 toni (miglior spostamento) almeno 6 volte sopra il resto della banda = FSK441
      // (11/12: con 3 il rumore bianco di un clic arrivava a 3-4 per caso, col massimo su 19 spostamenti, e meta'
      // dei clic da 10 ms restava; i ping veri restano protetti dai controlli dei simboli toneFit e restFit)
      double minToneFit {0.6};    // simboli da tono puro FSK441 da qui in su = ping vero (impulsi 0,1-0,5; ping forti 0,8-1)
      double maxRest {1.35};      // fuori dall'impulso nessun tratto di 20 ms sopra 1,35 volte il rumore vicino (rumore:
                                  // ~1,2 al massimo; un ping di 0 dB nei 2500 Hz porta la banda intera a 1,45)
      double maxRestFit {0.4};    // fuori dall'impulso niente simboli FSK441 (segnale vero e fermo attorno al clic)
    };

    struct Verdict
    {
      bool impulse {false};
      double ms {0};          // durata sopra -10 dB dal picco
      double flatness {0};    // 0..1
      double toneRatio {0};   // 4 toni / resto della banda
      double toneFit {0};     // simboli da tono puro FSK441 (0..1)
      double rest {0};        // tratto di 20 ms piu' forte fuori dall'impulso / rumore vicino (1 = solo rumore)
      double restFit {0};     // simboli FSK441 fuori dall'impulso (0..1)
    };

    // simboli da tono puro FSK441 nel tratto [s0, s1) dell'audio, con [skipLo, skipHi) messo a zero (il nucleo di un
    // clic): energia del tono migliore nel filtro adattato da 25 campioni / energia del simbolo, normalizzata (1 = tono
    // puro, rumore ~0,2-0,35, meno sui tratti lunghi); miglior spostamento comune (-400..400 Hz a passi di 25) e fase
    template <typename T>
    double toneFitOf (T const * x, int s0, int s1, int skipLo = 0, int skipHi = 0)
    {
      double constexpr kPi = 3.14159265358979323846;
      int const L = s1 - s0;
      if (L < 50) return 0;
      std::vector<double> xs (static_cast<size_t> (L));
      for (int i = 0; i < L; ++i) xs[size_t (i)] = (s0 + i >= skipLo && s0 + i < skipHi) ? 0.0 : double (x[s0 + i]);
      // IC8TEM-Claude (11/12): due vettori reali e non std::complex, perché in MSHV (decoderq65.h)
      // «complex» è una macro C (_Complex) e std::complex non si compila dentro decoderms.cpp.
      std::vector<double> cre (size_t (L) + 1), cim (size_t (L) + 1);
      std::vector<double> ecum (size_t (L) + 1, 0.0);
      for (int i = 0; i < L; ++i) ecum[size_t (i) + 1] = ecum[size_t (i)] + xs[size_t (i)] * xs[size_t (i)];
      std::vector<double> best (size_t (L), 0.0);
      double bestFit = 0;
      for (int df = -400; df <= 400; df += 25)
        {
          std::fill (best.begin (), best.end (), 0.0);
          for (int k = 0; k < 4; ++k)
            {
              double const w = 2 * kPi * (882.0 + 441.0 * k + df) / 11025.0;
              double const cr = std::cos (w), ci = -std::sin (w);
              double pr = 1, pi = 0;  // fasore a ricorrenza (niente seni per campione)
              cre[0] = 0; cim[0] = 0;
              for (int i = 0; i < L; ++i)
                {
                  double const s = xs[size_t (i)];
                  cre[size_t (i) + 1] = cre[size_t (i)] + s * pr;
                  cim[size_t (i) + 1] = cim[size_t (i)] + s * pi;
                  double const t = pr * cr - pi * ci;
                  pi = pr * ci + pi * cr;
                  pr = t;
                }
              for (int i = 0; i + 25 <= L; ++i)
                {
                  double const zr = cre[size_t (i) + 25] - cre[size_t (i)];
                  double const zi = cim[size_t (i) + 25] - cim[size_t (i)];
                  best[size_t (i)] = std::max (best[size_t (i)], zr * zr + zi * zi);
                }
            }
          for (int ph = 0; ph < 25; ++ph)
            {
              double num = 0, den = 0;
              for (int i = ph; i + 25 <= L; i += 25)
                {
                  num += best[size_t (i)];
                  den += 12.5 * (ecum[size_t (i) + 25] - ecum[size_t (i)]);
                }
              if (den > 0) bestFit = std::max (bestFit, num / den);
            }
        }
      return bestFit;
    }

    // x: audio a 11025 Hz (qualunque tipo numerico), [a, b): finestra del ping
    template <typename T>
    Verdict judge (T const * x, int n, int a, int b, Params const& p = Params {})
    {
      Verdict v;
      int constexpr kBlock = 28;      // 2,5 ms a 11025 Hz
      int constexpr kN = 256;         // spettro: 23 ms
      double constexpr kPi = 3.14159265358979323846;
      a = std::max (0, a);
      b = std::min (n, b);
      if (!x || n < kN || b - a < 2 * kBlock) return v;
      // inviluppo fine: potenza a blocchi da 2,5 ms
      int const nb = (b - a) / kBlock;
      std::vector<double> e (size_t (nb), 0.0);
      for (int k = 0; k < nb; ++k)
        for (int i = 0; i < kBlock; ++i)
          {
            double const s = double (x[a + k * kBlock + i]);
            e[size_t (k)] += s * s;
          }
      int pk = int (std::max_element (e.begin (), e.end ()) - e.begin ());
      double const lim = e[size_t (pk)] / 10.0;
      if (e[size_t (pk)] <= 0) return v;
      int k0 = pk, k1 = pk;
      while (k0 > 0 && e[size_t (k0 - 1)] >= lim) --k0;
      while (k1 + 1 < nb && e[size_t (k1 + 1)] >= lim) ++k1;
      v.ms = (k1 - k0 + 1) * kBlock * 1000.0 / 11025.0;
      if (v.ms > p.maxMs) return v;  // lungo: e' un ping, il resto non serve (CPU)
      // l'impulso deve essere da solo: un clic che cade sopra un ping vero piu' debole porterebbe via anche il ping.
      // Rumore vicino = mediana dei blocchi nei 0,5 s prima e dopo la finestra (robusta agli altri ping). Fuori dal
      // nucleo del clic (2 blocchi di margine per lato) nessun tratto di 20 ms (8 blocchi) deve salire sopra il rumore:
      // la media di tutta la finestra annacquerebbe un ping corto e debole (revisione)
      int const coreLo = a + std::max (0, k0 - 2) * kBlock, coreHi = a + std::min (nb, k1 + 3) * kBlock;
      {
        std::vector<double> ref;
        int const span = int (0.5 * 11025);
        auto const addRef = [&] (int lo, int hi) {
            lo = std::max (0, lo);
            hi = std::min (n, hi);
            for (int s = lo; s + kBlock <= hi; s += kBlock)
              {
                double q = 0;
                for (int i = 0; i < kBlock; ++i) q += double (x[s + i]) * double (x[s + i]);
                ref.push_back (q);
              }
          };
        addRef (a - span, a);
        addRef (b, b + span);
        if (ref.size () < 8) return v;   // non si sa: il ping resta
        std::nth_element (ref.begin (), ref.begin () + ref.size () / 2, ref.end ());
        double const noise = ref[ref.size () / 2];
        if (noise <= 0) return v;
        double worst = 0;
        int restN = 0;
        auto const side = [&] (int lo, int hi) {   // blocchi [lo, hi) della finestra
            int const m = hi - lo;
            if (m <= 0) return;
            restN += m;
            int const w = std::min (8, m);
            if (w < 4) return;
            for (int s = lo; s + w <= hi; ++s)
              {
                double q = 0;
                for (int k = s; k < s + w; ++k) q += e[size_t (k)];
                worst = std::max (worst, q / w / noise);
              }
          };
        side (0, std::max (0, k0 - 2));
        side (std::min (nb, k1 + 3), nb);
        if (restN < 4) return v;
        v.rest = worst;
        if (v.rest > p.maxRest) return v;
      }
      // spettro (Hann, 256 campioni) centrato sul picco; Hann e fasori calcolati una volta sola (CPU, revisione)
      static std::vector<double> const hann = [] {
          std::vector<double> h (kN);
          for (int i = 0; i < kN; ++i) h[size_t (i)] = 0.5 - 0.5 * std::cos (2 * kPi * i / kN);
          return h;
        } ();
      int c = a + pk * kBlock + kBlock / 2 - kN / 2;
      c = std::max (0, std::min (n - kN, c));
      std::vector<double> P (kN / 2, 0.0);
      for (int bin = 8; bin < 66; ++bin)
        {
          double const w = -2 * kPi * bin / kN;
          double const cr = std::cos (w), ci = std::sin (w);
          double pr = 1, pi = 0, sr = 0, si = 0;
          for (int i = 0; i < kN; ++i)
            {
              double const s = double (x[c + i]) * hann[size_t (i)];
              sr += s * pr;
              si += s * pi;
              double const t = pr * cr - pi * ci;
              pi = pr * ci + pi * cr;
              pr = t;
            }
          P[size_t (bin)] = sr * sr + si * si + 1e-30;
        }
      // piattezza nella banda dei toni (bin 11..62 = 474..2670 Hz)
      double lg = 0, ar = 0;
      int cnt = 0;
      for (int bin = 11; bin <= 62; ++bin)
        {
          lg += std::log (P[size_t (bin)]);
          ar += P[size_t (bin)];
          ++cnt;
        }
      v.flatness = std::exp (lg / cnt) / (ar / cnt);
      // 4 toni con lo spostamento comune migliore (+-9 bin = +-388 Hz) contro i bin lontani dai toni
      double best = 0;
      for (int d = -9; d <= 9; ++d)
        {
          int tb[4];
          double ts = 0;
          for (int k = 0; k < 4; ++k)
            {
              tb[k] = int (std::lround ((882.0 + 441.0 * k) / (11025.0 / kN))) + d;
              ts += P[size_t (tb[k])];
            }
          double gs = 0;
          int gc = 0;
          for (int bin = 11; bin <= 62; ++bin)
            {
              bool nearTone = false;
              for (int k = 0; k < 4; ++k) if (std::abs (bin - tb[k]) <= 2) nearTone = true;
              if (!nearTone) {gs += P[size_t (bin)]; ++gc;}
            }
          if (gc > 0 && gs > 0) best = std::max (best, (ts / 4) / (gs / gc));
        }
      v.toneRatio = best;
      if (v.flatness < p.minFlatness || v.toneRatio >= p.minToneRatio) return v;
      // simboli FSK441 nel clic: va bene anche per i ping di 10-20 ms, dove lo spettro da 23 ms non mostra i 4 toni
      v.toneFit = toneFitOf (x, std::max (0, a + k0 * kBlock - kBlock), std::min (n, a + (k1 + 1) * kBlock + kBlock));
      if (v.toneFit >= p.minToneFit) return v;
      // revisione: e simboli FSK441 nel resto della finestra, col nucleo del clic a zero. Un segnale vero e fermo attorno
      // (stazione forte per tutto il periodo, ping lungo a pezzi) rende il «rumore vicino» uguale al segnale e passa il
      // controllo sopra; qui invece i suoi simboli si vedono
      v.restFit = toneFitOf (x, a, b, coreLo, coreHi);
      if (v.restFit >= p.maxRestFit) return v;
      v.impulse = true;
      return v;
    }
  }
}

#endif
