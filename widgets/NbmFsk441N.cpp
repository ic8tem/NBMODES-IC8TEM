// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 210): motore FSK441 «N». Fonti e idee in testa a NbmFsk441N.hpp.
#include "NbmFsk441N.hpp"
#include "../lib/nbm_impulse_reject.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <complex>

namespace nbm
{
  namespace fsk441n
  {
    namespace
    {
      // alfabeto di ricezione di FSK441 (c_FSK441_RX di MSHV, dalla specifica K1JT)
      char const kCharset[49] = " 123456789.,?/# $ABCD FGHIJKLMNOPQRSTUVWXY 0EZ*!";

      int constexpr kNfft = 256;
      int constexpr kHop = 128;
      int constexpr kBins = kNfft / 2;
      double constexpr kBinHz = double (kFs) / kNfft;   // 43,07 Hz
      double constexpr kPi = 3.14159265358979323846;

      // FFT complessa radice 2 da 256 punti su vettori separati (parte reale e immaginaria), con le tabelle pronte.
      // Due spettri reali (due finestre del periodo) per ogni FFT complessa: costo dimezzato sui PC vecchi
      struct Fft256
      {
        int rev[kNfft];
        float c[kNfft / 2], s[kNfft / 2];
        Fft256 ()
        {
          for (int i = 0; i < kNfft; ++i)
            {
              int r = 0;
              for (int b = 1, v = i; b < kNfft; b <<= 1, v >>= 1) r = (r << 1) | (v & 1);
              rev[i] = r;
            }
          for (int k = 0; k < kNfft / 2; ++k)
            {
              c[k] = float (std::cos (2 * kPi * k / kNfft));
              s[k] = float (-std::sin (2 * kPi * k / kNfft));
            }
        }
        void run (float * re, float * im) const
        {
          for (int i = 0; i < kNfft; ++i)
            if (i < rev[i]) {std::swap (re[i], re[rev[i]]); std::swap (im[i], im[rev[i]]);}
          for (int len = 2; len <= kNfft; len <<= 1)
            {
              int const half = len / 2, step = kNfft / len;
              for (int i = 0; i < kNfft; i += len)
                for (int k = 0; k < half; ++k)
                  {
                    int const a = i + k, b = a + half;
                    float const wr = c[k * step], wi = s[k * step];
                    float const vr = re[b] * wr - im[b] * wi, vi = re[b] * wi + im[b] * wr;
                    re[b] = re[a] - vr;
                    im[b] = im[a] - vi;
                    re[a] += vr;
                    im[a] += vi;
                  }
            }
        }
      };

      // bin (intero) del tono k con lo spostamento d (in bin)
      int toneBin (int k, int d) {return int (std::lround ((kTone0 + kBaud * k) / kBinHz)) + d;}

      float median (std::vector<float>& v)
      {
        if (v.empty ()) return 0.f;
        auto const mid = v.begin () + v.size () / 2;
        std::nth_element (v.begin (), mid, v.end ());
        return *mid;
      }

      // |z|^2 scritto a mano: std::norm di libstdc++ (senza -ffast-math) calcola il modulo e poi il quadrato (lento)
      template <typename T> T sq (std::complex<T> const& z) {return z.real () * z.real () + z.imag () * z.imag ();}

      bool isAlnum (char c) {return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');}

      // parola che sembra un nominativo: prefisso (1-2 lettere, o cifra+lettera, o lettera+cifra), cifra, 1-4 lettere,
      // con eventuale /P o /xx
      bool looksLikeCall (std::string const& w)
      {
        auto const slash = w.find ('/');
        std::string const c = slash == std::string::npos ? w : (slash >= 3 ? w.substr (0, slash) : w.substr (slash + 1));
        if (c.size () < 3 || c.size () > 7) return false;
        // ultima cifra del nominativo: poi solo lettere (1..4); prima 1..3 caratteri di prefisso con almeno una lettera
        int d = -1;
        for (int i = int (c.size ()) - 1; i >= 0; --i)
          if (c[i] >= '0' && c[i] <= '9') {d = i; break;}
        if (d < 1 || d > 3) return false;
        int const suf = int (c.size ()) - d - 1;
        if (suf < 1 || suf > 4) return false;
        for (int i = d + 1; i < int (c.size ()); ++i) if (c[i] < 'A' || c[i] > 'Z') return false;
        bool letter = false;
        for (int i = 0; i < d; ++i)
          {
            if (!isAlnum (c[i])) return false;
            if (c[i] >= 'A' && c[i] <= 'Z') letter = true;
          }
        return letter;
      }

      bool looksLikeReport (std::string const& w)
      {
        // rapporti FSK441 (durata + forza: 26, 27, 36, 37...), conferme e saluti
        std::string r = w;
        if (r.size () == 3 && r[0] == 'R' && r[1] >= '1' && r[1] <= '5' && r[2] >= '5' && r[2] <= '9') return true;
        if (r.size () == 2 && r[0] >= '1' && r[0] <= '5' && r[1] >= '5' && r[1] <= '9') return true;
        return r == "RRR" || r == "73" || r == "TNX" || r == "CQ" || r == "RR73" || r == "R73";
      }

      std::vector<std::string> words (std::string const& s)
      {
        std::vector<std::string> out;
        std::string cur;
        for (char c : s)
          {
            if (c == ' ') {if (!cur.empty ()) out.push_back (cur); cur.clear ();}
            else cur += c;
          }
        if (!cur.empty ()) out.push_back (cur);
        return out;
      }

      int longestCommon (std::string const& a, std::string const& b)
      {
        int best = 0;
        std::vector<int> prev (b.size () + 1, 0), cur (b.size () + 1, 0);
        for (size_t i = 1; i <= a.size (); ++i)
          {
            for (size_t j = 1; j <= b.size (); ++j)
              {
                cur[j] = a[i - 1] == b[j - 1] ? prev[j - 1] + 1 : 0;
                best = std::max (best, cur[j]);
              }
            std::swap (prev, cur);
          }
        return best;
      }

      struct Run
      {
        int f0 {0}, f1 {0};     // primo e ultimo spettro
        int d {0};              // spostamento comune (bin)
        double peakR {0};
        int peakFrame {0};
        double toneExcess {0};  // somma di (R-1) sui toni
        double gapExcess {0};   // somma di (G-1) fra i toni
      };
    }

    char charOf (int nc) {return nc >= 0 && nc < 48 ? kCharset[nc] : '\0';}

    int codeOf (char c)
    {
      c = char (std::toupper (static_cast<unsigned char> (c)));
      for (int i = 0; i < 48; ++i) if (kCharset[i] == c) return i;
      return -1;
    }

    std::string cleanText (std::string const& s)
    {
      std::string out;
      for (char c : s)
        {
          if (c == ' ' && (out.empty () || out.back () == ' ')) continue;
          out += c;
        }
      while (!out.empty () && out.back () == ' ') out.pop_back ();
      return out;
    }

    bool plausibleText (std::string const& s)
    {
      auto const t = cleanText (s);
      int good = 0, odd = 0;
      for (char c : t)
        {
          if (c == ' ') continue;
          if (isAlnum (c)) ++good; else ++odd;
        }
      if (good < 2) return false;
      if (odd * 4 > good + odd) return false;   // piu' di un carattere su 4 fuori da lettere e cifre: rumore
      for (auto const& w : words (t))
        if (looksLikeCall (w) || looksLikeReport (w)) return true;
      return false;
    }

    bool sameText (std::string const& a0, std::string const& b0)
    {
      auto const a = cleanText (a0), b = cleanText (b0);
      if (a.empty () || b.empty ()) return false;
      if (a == b) return true;
      int const lc = longestCommon (a, b);
      if (lc >= std::min<int> (4, int (std::min (a.size (), b.size ()))) && lc * 10 >= 7 * int (a.size ())) return true;
      return false;
    }

    bool duplicateOf (Line const& n, std::vector<MainLine> const& main)
    {
      for (auto const& m : main)
        {
          bool const near = std::fabs (n.t - m.t) <= 0.5
            || (n.t <= m.t + m.ms / 1000.0 + 0.1 && m.t <= n.t + n.ms / 1000.0 + 0.1);
          if (!near || (m.df != kUnknownDf && std::abs (n.df - m.df) > 100)) continue;
          if (sameText (n.text, m.text)) return true;
          // tutte le parole della riga N gia' nella riga di MSHV
          auto const w = words (cleanText (n.text));
          bool all = !w.empty ();
          for (auto const& x : w) if (m.text.find (x) == std::string::npos) {all = false; break;}
          if (all) return true;
        }
      return false;
    }

    std::vector<float> resample12kTo11025 (short const * x, int n)
    {
      std::vector<float> y;
      if (!x || n < 2) return y;
      double const ratio = 12000.0 / 11025.0;
      int const m = int ((n - 1) / ratio);
      y.resize (size_t (std::max (0, m)));
      for (int k = 0; k < m; ++k)
        {
          double const t = k * ratio;
          int const i = int (t);
          double const fr = t - i;
          y[size_t (k)] = float (x[i] + fr * (x[i + 1] - x[i]));
        }
      return y;
    }

    std::vector<Line> decode (short const * x12k, int n, Params const& p, Stats * st)
    {
      auto const y = resample12kTo11025 (x12k, n);
      return decode11025 (y.data (), int (y.size ()), p, st);
    }

    namespace
    {
      // decodifica dei simboli di un ping (gia' trovato) col DF dato: filtri adattati sui 4 toni, fase del simbolo,
      // tono a singolo (R26/R27/RRR/73), inquadramento dei caratteri
      bool decodeRun (float const * x, int n, int a, int b, double dfHz, Params const& p, Line& out)
      {
        a = std::max (0, a);
        b = std::min (n, b);
        int const L = b - a;
        if (L < kNsps * 8) return false;
        // filtri adattati: energia del simbolo (25 campioni) che parte in ogni campione, per i 4 toni
        int const ne = L - kNsps + 1;
        std::vector<float> E[4];
        std::vector<std::complex<double>> cum (size_t (L) + 1);
        for (int k = 0; k < 4; ++k)
          {
            double const w = 2 * kPi * (kTone0 + kBaud * k + dfHz) / kFs;
            std::complex<double> const rot {std::cos (w), -std::sin (w)};
            std::complex<double> ph {1, 0};
            cum[0] = 0;
            for (int i = 0; i < L; ++i)
              {
                cum[size_t (i) + 1] = cum[size_t (i)] + double (x[a + i]) * ph;
                ph = {ph.real () * rot.real () - ph.imag () * rot.imag (), ph.real () * rot.imag () + ph.imag () * rot.real ()};
                if ((i & 255) == 255) ph /= std::abs (ph);
              }
            E[k].resize (size_t (ne));
            for (int i = 0; i < ne; ++i) E[k][size_t (i)] = float (sq (cum[size_t (i + kNsps)] - cum[size_t (i)]));
          }
        // fase del simbolo: dove il tono migliore stacca di piu' il secondo
        double z[kNsps] = {};
        for (int i = 0; i < ne; ++i)
          {
            float e[4] = {E[0][size_t (i)], E[1][size_t (i)], E[2][size_t (i)], E[3][size_t (i)]};
            std::sort (e, e + 4);
            z[i % kNsps] += e[3] - e[2];
          }
        int jpk = 0;
        double zb = -1;
        for (int j = 0; j < kNsps; ++j)
          {
            double const s = z[(j + kNsps - 1) % kNsps] + 2 * z[j] + z[(j + 1) % kNsps];
            if (s > zb) {zb = s; jpk = j;}
          }
        // simboli
        struct Dit {int tone; float best; float second;};
        std::vector<Dit> dits;
        for (int i = jpk; i < ne; i += kNsps)
          {
            int t = 0;
            float best = E[0][size_t (i)], second = 0;
            for (int k = 1; k < 4; ++k)
              {
                float const v = E[k][size_t (i)];
                if (v > best) {second = best; best = v; t = k;}
                else if (v > second) second = v;
              }
            dits.push_back ({t, best, second});
          }
        if (dits.size () < 6) return false;
        // rumore del filtro adattato = mediana del secondo tono; si tengono i simboli dal primo all'ultimo ben sopra
        std::vector<float> sec;
        float peak = 0;
        for (auto const& d : dits) {sec.push_back (d.second); peak = std::max (peak, d.best);}
        float const noiseE = median (sec);
        float const thr = std::max (0.15f * peak, 3.f * noiseE);
        int i0 = 0, i1 = int (dits.size ()) - 1;
        while (i0 <= i1 && dits[size_t (i0)].best < thr) ++i0;
        while (i1 >= i0 && dits[size_t (i1)].best < thr) --i1;
        int const nd = i1 - i0 + 1;
        if (nd < 6) return false;
        double conf = 0;
        int count[4] = {};
        for (int i = i0; i <= i1; ++i)
          {
            auto const& d = dits[size_t (i)];
            conf += d.best > 0 ? (d.best - d.second) / d.best : 0;
            ++count[d.tone];
          }
        conf /= nd;
        out.conf = conf;
        out.t = (a + jpk + kNsps * i0) / double (kFs);
        out.ms = 10 * int (100.0 * nd * kNsps / kFs);
        // tono singolo (sdroxide): il 90% dei simboli sullo stesso tono = R26, R27, RRR, 73
        int dom = 0;
        for (int k = 1; k < 4; ++k) if (count[k] > count[dom]) dom = k;
        if (nd >= 8 && count[dom] >= 0.9 * nd)
          {
            static char const * const sh[4] = {"R26", "R27", "RRR", "73"};
            // IC8TEM-Claude (11/12, voce 210, revisione): un tono solo sta su due «tasti» (tono k con spostamento d e tono
            // k+-1 con d-+10 bin): R27 a +230 Hz usciva RRR a -211 Hz. Vale il tono nominale piu' vicino alla frequenza
            // vera, |DF| <= 220 Hz (come WSJT)
            double const f = kTone0 + kBaud * dom + dfHz;
            int const k = std::max (0, std::min (3, int (std::lround ((f - kTone0) / kBaud))));
            out.df = int (std::lround (f - (kTone0 + kBaud * k)));
            out.text = sh[k];
            out.shorthand = true;
            return true;
          }
        // inquadramento: il tono 3 non inizia mai un carattere (nc <= 47); a pari conteggio vince il testo con piu'
        // lettere e cifre
        int n3[3] = {};
        for (int i = i0; i <= i1; ++i) if (dits[size_t (i)].tone == 3) ++n3[(i - i0) % 3];
        int bestScore = -(1 << 30);
        std::string bestText;
        for (int j = 0; j < 3; ++j)
          {
            std::string txt;
            int good = 0;
            for (int i = i0 + j; i + 2 <= i1 && int (txt.size ()) < p.maxChars; i += 3)
              {
                int const nc = 16 * dits[size_t (i)].tone + 4 * dits[size_t (i + 1)].tone + dits[size_t (i + 2)].tone;
                char const c = nc < 48 ? kCharset[nc] : '*';
                if (isAlnum (c) || c == ' ') ++good;
                txt += c;
              }
            int const score = -100 * n3[j] + good;
            if (score > bestScore) {bestScore = score; bestText = txt;}
          }
        out.text = cleanText (bestText);
        return !out.text.empty ();
      }
    }

    std::vector<Line> decode11025 (float const * x, int n, Params const& p, Stats * st)
    {
      Stats dummy;
      Stats& S = st ? *st : dummy;
      S = Stats {};
      std::vector<Line> out;
      if (!x || n < kNfft * 4) return out;
      int const nf = (n - kNfft) / kHop + 1;
      S.frames = nf;
      // spettri di potenza del periodo (Hann)
      std::vector<float> win (kNfft);
      for (int i = 0; i < kNfft; ++i) win[size_t (i)] = float (0.5 - 0.5 * std::cos (2 * kPi * i / kNfft));
      Fft256 const fftp;
      std::vector<float> P (size_t (nf) * kBins);
      for (int f = 0; f < nf; f += 2)
        {
          // finestra f nella parte reale, finestra f+1 in quella immaginaria; poi si separano coi simmetrici
          float re[kNfft], im[kNfft];
          float const * s0 = x + size_t (f) * kHop;
          bool const two = f + 1 < nf;
          for (int i = 0; i < kNfft; ++i)
            {
              re[i] = s0[i] * win[size_t (i)];
              im[i] = two ? s0[i + kHop] * win[size_t (i)] : 0.f;
            }
          fftp.run (re, im);
          float * r0 = &P[size_t (f) * kBins];
          float * r1 = two ? &P[size_t (f + 1) * kBins] : nullptr;
          for (int b = 0; b < kBins; ++b)
            {
              int const m = (kNfft - b) & (kNfft - 1);
              float const ar = 0.5f * (re[b] + re[m]), ai = 0.5f * (im[b] - im[m]);   // spettro della finestra f
              float const br = 0.5f * (im[b] + im[m]), bi = -0.5f * (re[b] - re[m]);  // spettro della finestra f+1
              r0[b] = ar * ar + ai * ai;
              if (r1) r1[b] = br * br + bi * bi;
            }
        }
      auto const at = [&] (int f, int b) {return P[size_t (f) * kBins + size_t (b)];};

      // rumore per bin dal blocco (circa 1 s) piu' silenzioso del periodo (sdroxide): mediana del blocco / ln 2
      int const D = std::min (9, int (p.dfTolHz / kBinHz));
      int const bLo = std::max (1, toneBin (0, -D) - 6), bHi = std::min (kBins - 1, toneBin (3, D) + 6);
      int const blockF = 86;
      int const nb = std::max (1, nf / blockF);
      std::vector<std::vector<float>> med (static_cast<size_t> (nb), std::vector<float> (kBins));
      std::vector<double> level (size_t (nb), 0);
      std::vector<float> tmp;
      // revisione: spettri a zero (audio mancante a inizio periodo o un vuoto) abbassavano la mediana del blocco di ~4 dB:
      // quel blocco diventava il rumore, tutto il periodo era «ping» e si perdevano anche i ping veri. La mediana si fa
      // sui soli spettri con energia nella banda dei toni; un blocco con meno del 70% di spettri buoni non conta
      std::vector<char> alive (size_t (nf), 0);
      for (int f = 0; f < nf; ++f)
        {
          double e = 0;
          for (int b = bLo; b <= bHi; ++b) e += at (f, b);
          alive[size_t (f)] = e > 1e-6;
        }
      for (int k = 0; k < nb; ++k)
        {
          int const fa = k * blockF, fb = k == nb - 1 ? nf : fa + blockF;
          int good = 0;
          for (int f = fa; f < fb; ++f) good += alive[size_t (f)];
          if (good * 10 < 7 * (fb - fa)) continue;   // level resta 0: escluso
          for (int b = 1; b < kBins; ++b)
            {
              tmp.clear ();
              for (int f = fa; f < fb; ++f) if (alive[size_t (f)]) tmp.push_back (at (f, b));
              med[size_t (k)][size_t (b)] = median (tmp) / 0.6931f;
              if (b >= bLo && b <= bHi) level[size_t (k)] += med[size_t (k)][size_t (b)];
            }
        }
      double const maxLevel = *std::max_element (level.begin (), level.end ());
      if (maxLevel <= 0) return out;
      int q = -1;
      for (int k = 0; k < nb; ++k)   // blocchi muti (audio mancante) esclusi
        if (level[size_t (k)] > 1e-4 * maxLevel && (q < 0 || level[size_t (k)] < level[size_t (q)])) q = k;
      if (q < 0) return out;
      S.uniform = nb >= 2 && level[size_t (q)] * 4 > maxLevel;
      std::vector<float> Nb (kBins);
      double floorTot = 0;
      {
        double mean = 0;
        for (int b = bLo; b <= bHi; ++b) mean += med[size_t (q)][size_t (b)];
        mean /= (bHi - bLo + 1);
        for (int b = 1; b < kBins; ++b)
          {
            Nb[size_t (b)] = std::max (med[size_t (q)][size_t (b)], float (1e-3 * mean) + 1e-12f);
            floorTot += Nb[size_t (b)];
          }
      }

      // bin della frequenza vera di una riga a tono singolo
      auto const shBin = [] (Line const& l) {
          int k = 0;
          static char const * const sh[4] = {"R26", "R27", "RRR", "73"};
          for (int i = 0; i < 4; ++i) if (l.text == sh[i]) k = i;
          return std::max (1, std::min (kBins - 1, int (std::lround ((kTone0 + kBaud * k + l.df) / kBinHz))));
        };
      // rapporto dei 4 toni (spostamento comune d) e rapporto medio fra i toni
      auto const toneR = [&] (int f, int d) {
          double num = 0, den = 0;
          for (int k = 0; k < 4; ++k) {int const b = toneBin (k, d); num += at (f, b); den += Nb[size_t (b)];}
          return num / den;
        };
      auto const gapR = [&] (int f, int d) {
          double s = 0;
          int c = 0;
          for (int b = toneBin (0, d) - 5; b <= toneBin (3, d) + 5; ++b)
            {
              if (b < 1 || b >= kBins) continue;
              bool nearTone = false;
              for (int k = 0; k < 4; ++k) if (std::abs (b - toneBin (k, d)) <= 3) nearTone = true;
              if (nearTone) continue;
              s += at (f, b) / Nb[size_t (b)];
              ++c;
            }
          return c ? s / c : 1.0;
        };

      // ping con isteresi (G4KLX): inizia col miglior d sopra startRatio, prosegue finche' i toni (d +-1) restano sopra
      // endRatio; due pezzi dello stesso ping divisi da uno spettro si riuniscono
      std::vector<Run> runs;
      bool locked = false;
      Run cur;
      auto const closeRun = [&] {
          if (!runs.empty () && cur.f0 - runs.back ().f1 <= 2 && std::abs (cur.d - runs.back ().d) <= 2)
            {
              auto& r = runs.back ();
              r.f1 = cur.f1;
              if (cur.peakR > r.peakR) {r.peakR = cur.peakR; r.peakFrame = cur.peakFrame;}
              r.toneExcess += cur.toneExcess;
              r.gapExcess += cur.gapExcess;
            }
          else runs.push_back (cur);
        };
      for (int f = 0; f < nf; ++f)
        {
          if (!locked)
            {
              double best = 0;
              int bd = 0;
              for (int d = -D; d <= D; ++d)
                {
                  double const r = toneR (f, d);
                  if (r > best) {best = r; bd = d;}
                }
              if (best >= p.startRatio)
                {
                  locked = true;
                  cur = Run {};
                  cur.f0 = cur.f1 = f;
                  cur.d = bd;
                  cur.peakR = best;
                  cur.peakFrame = f;
                  cur.toneExcess = best - 1;
                  cur.gapExcess = gapR (f, bd) - 1;
                }
              continue;
            }
          double best = 0;
          for (int d = std::max (-D, cur.d - 1); d <= std::min (D, cur.d + 1); ++d) best = std::max (best, toneR (f, d));
          if (best >= p.endRatio)
            {
              cur.f1 = f;
              if (best > cur.peakR) {cur.peakR = best; cur.peakFrame = f;}
              cur.toneExcess += toneR (f, cur.d) - 1;
              cur.gapExcess += gapR (f, cur.d) - 1;
            }
          else
            {
              locked = false;
              closeRun ();
            }
        }
      if (locked) closeRun ();   // revisione: anche l'ultima corsa si riunisce alla precedente
      S.runs = int (runs.size ());

      // periodo tutto entro 6 dB col segnale sopra (sdroxide): il rumore del blocco piu' silenzioso e' segnale anche
      // lui e l'isteresi non trova niente; se i toni staccano dal resto in quasi tutto il periodo e' una sola corsa
      if (S.uniform && runs.empty ())
        {
          std::vector<float> c;
          int bd = 0;
          {
            double best = 0;
            std::vector<double> acc (size_t (2 * D + 1), 0);
            for (int f = 0; f < nf; ++f)
              for (int d = -D; d <= D; ++d) acc[size_t (d + D)] += toneR (f, d);
            for (int d = -D; d <= D; ++d) if (acc[size_t (d + D)] > best) {best = acc[size_t (d + D)]; bd = d;}
          }
          for (int f = 0; f < nf; ++f) c.push_back (float (toneR (f, bd) / std::max (1e-9, gapR (f, bd))));
          if (median (c) >= 4.0)
            {
              Run r;
              r.f0 = 0;
              r.f1 = std::min (nf - 1, int (p.maxSeconds * kFs / kHop));
              r.d = bd;
              r.peakR = 1;
              r.peakFrame = 0;
              r.toneExcess = 1;
              r.gapExcess = 0;
              runs.push_back (r);
            }
        }

      for (auto const& r0 : runs)
        {
          Run r = r0;
          if (r.f1 - r.f0 + 1 < p.minFrames) {++S.shortRuns; continue;}
          // spostamento comune dei 4 toni su tutto il ping (il primo spettro e' sporco del fronte di salita) e
          // rifinitura coi 4 toni insieme (sdroxide): parabola sui d vicini dello spettro medio del ping
          std::vector<double> acc (size_t (2 * D + 3), 0.0);
          for (int f = r.f0; f <= r.f1; ++f)
            for (int d = -D - 1; d <= D + 1; ++d)
              {
                if (toneBin (0, d) < 1 || toneBin (3, d) >= kBins) continue;
                acc[size_t (d + D + 1)] += toneR (f, d);
              }
          int bd = r.d;
          for (int d = -D; d <= D; ++d) if (acc[size_t (d + D + 1)] > acc[size_t (bd + D + 1)]) bd = d;
          r.d = bd;
          double const y0 = acc[size_t (bd + D)], y1 = acc[size_t (bd + D + 1)], y2 = acc[size_t (bd + D + 2)];
          double delta = 0;
          if (y0 - 2 * y1 + y2 < 0) delta = std::max (-0.5, std::min (0.5, 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2)));
          // i bin interi dei 4 toni nominali stanno in media 0,09 bin sotto le frequenze vere
          double const dfHz = (bd + delta - 0.09) * kBinHz;
          // impulso a larga banda (M1GEO): l'energia sale anche fra i toni. Senza gli spettri di bordo (fronti di
          // salita e discesa del ping, che sporcano tutta la banda)
          double te = 0, ge = 0;
          int const fa = r.f1 - r.f0 >= 3 ? r.f0 + 1 : r.f0, fb = r.f1 - r.f0 >= 3 ? r.f1 - 1 : r.f1;
          for (int f = fa; f <= fb; ++f)
            {
              te += toneR (f, bd) - 1;
              ge += gapR (f, bd) - 1;
            }
          if (r0.toneExcess == 1 && r0.gapExcess == 0) ge = 0;   // periodo tutto segnale: gia' controllato
          if (te <= 0 || ge > p.maxGapShare * te) {++S.impulses; continue;}
          // forza sulla scala di MSHV: potenza di tutta la banda nello spettro di picco sul rumore, meno 3 dB
          double tot = 0;
          for (int bb = 1; bb < kBins; ++bb) tot += at (r.peakFrame, bb);
          int const db = int (std::lround (10 * std::log10 (std::max (1e-9, tot / floorTot)) - 3));
          // IC8TEM-Claude (11/12, voce 210): impulso corto, piatto e senza i 4 toni (stessa finestra di MSHV: 20 ms prima,
          // 50 ms dopo)
          if (p.impulseReject && !(r0.toneExcess == 1 && r0.gapExcess == 0))   // il periodo tutto segnale non e' un clic
            {
              auto const iv = impulse::judge (x, n, r.f0 * kHop - int (0.02 * kFs), r.f1 * kHop + kNfft + int (0.05 * kFs));
              if (iv.impulse)
                {
                  S.clicks.push_back ({r.f0 * kHop / double (kFs), iv.ms, db});
                  continue;
                }
            }
          int const a = r.f0 * kHop - int (0.02 * kFs);
          int const b = std::min (r.f1 * kHop + kNfft + int (0.02 * kFs), r.f0 * kHop + int (p.maxSeconds * kFs));
          Line l;
          l.df = int (std::lround (dfHz));
          l.ratio = r.peakR;
          if (!decodeRun (x, n, a, b, dfHz, p, l)) {++S.shortRuns; continue;}
          if (l.conf < p.minConf) {++S.lowConf; continue;}
          if (!l.shorthand && !plausibleText (l.text)) {++S.implausible; continue;}
          if (l.shorthand && l.ms < 40) {++S.implausible; continue;}
          // IC8TEM-Claude (11/12, voce 210, revisione): una portante o un «Tune» nella banda, assente nel secondo piu'
          // silenzioso, e' un tono solo come R26/R27/RRR/73: se lo stesso bin sta alto nella mediana di 2 blocchi da 1 s
          // (fermo per piu' di 1 s) non e' un ping
          if (l.shorthand)
            {
              int const sb = shBin (l);
              int steady = 0;
              for (int k = 0; k < nb; ++k)
                if (k != q && level[size_t (k)] > 0 && med[size_t (k)][size_t (sb)] > 3 * Nb[size_t (sb)]) ++steady;
              if (steady >= 2) {++S.carriers; continue;}
            }
          l.db = db;
          out.push_back (l);
        }
      // revisione: un CW nella banda da' un «tono singolo» per ogni punto e linea: piu' di 4 sullo stesso bin in un periodo
      // non sono ping (una stazione che manda RRR ne fa al massimo qualcuno)
      {
        std::vector<Line> keep;
        for (auto const& l : out)
          {
            int same = 0;
            if (l.shorthand)
              for (auto const& o : out) if (o.shorthand && std::abs (shBin (o) - shBin (l)) <= 1) ++same;
            if (same > 4) ++S.carriers; else keep.push_back (l);
          }
        out.swap (keep);
      }
      // due pezzi dello stesso segnale che si sovrappongono (stessa frequenza): resta il piu' lungo
      std::vector<Line> kept;
      for (auto const& l : out)
        {
          bool drop = false;
          for (auto& k : kept)
            if (std::abs (l.df - k.df) <= 100 && l.t < k.t + k.ms / 1000.0 && k.t < l.t + l.ms / 1000.0)
              {
                if (l.ms > k.ms) k = l;
                drop = true;
                break;
              }
          if (!drop) kept.push_back (l);
        }
      out.swap (kept);
      S.lines = int (out.size ());
      return out;
    }
  }
}
