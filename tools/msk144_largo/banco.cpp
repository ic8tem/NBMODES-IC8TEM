// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 820 (STUDIO, non entra nel programma): banco di misura per l'MSK144 su tutta una banda I/Q.
// Genera un flusso I/Q complesso con ping MSK144 a frequenze diverse (stesso messaggio, stessa forma dei ping e stessa
// scala dei dB di msk144sim) e lo decodifica a canali con le routine di WSJT-X gia' in lib/ (msk144spd, msk144sync,
// msk144decodeframe). Per ogni ping dice quale strada lo decodifica:
//   A  tutto sempre: ping corti + medie di 4, 5 e 7 trame su tutta la tolleranza (come mskrtd «Deep»)
//   B  solo ping corti (msk144spd: cerca i due toni del segnale al quadrato, poi decodifica solo li')
//   C  B + medie lunghe solo dove lo spettro del quadrato dell'intero blocco mostra i due toni (ricerca larga, sync stretto)
//   V  la catena di oggi: IqChannel a 12 kHz + mskrtd, un canale per ping
//   N  il motore di MSKMAP (mskmap/engine.cpp): n=1 solo ping corti, n=2 anche le medie lunghe
// Uso: banco <scena> chiave=valore ...   (vedi main)
#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>
#include <fftw3.h>
#include <windows.h>
#include <psapi.h>
#include "../../lib/nbm_iqchan.hpp"
#include "../../mskmap/engine.hpp"

typedef std::complex<float> cf;
extern "C" {
  void msk144spd_ (cf *, int * n, int * ntol, int * ok, char * msg, float * fc, float * fret, float * tret, int * navg, cf * ct,
                   float * soft, size_t);
  void msk144sync_ (cf *, int * nframes, int * ntol, float * delf, int * mask, int * npeaks, float * fc, float * fest, int * loc,
                    int * ok, float * xmax, cf * c);
  void msk144decodeframe_ (cf *, float * soft, char * msg, int * ok, size_t);
  void genmsk_128_90_ (char const *, int * ichk, char * sent, int * tone, int * itype, size_t, size_t);
  void mskrtd_ (short *, int * nutc, float * tsec, int * ntol, int * nrx, int * depth, char const *, char const *, bool *, bool *,
                double const *, bool *, char const *, char *, size_t, size_t, size_t, size_t);
}
static int const NSPM = 864, NZ = 7168, HOP = 3584, NF = 8192;

static double cpu ()       // secondi di CPU di questo thread, dai cicli (base 3,6 GHz misurata all'avvio)
{
  static double hz = 0;
  if (!hz)
    {
      LARGE_INTEGER f, a, b; QueryPerformanceFrequency (&f); QueryPerformanceCounter (&a);
      unsigned long long t0 = __rdtsc (); Sleep (200); unsigned long long t1 = __rdtsc (); QueryPerformanceCounter (&b);
      hz = double (t1 - t0) * f.QuadPart / double (b.QuadPart - a.QuadPart);
    }
  ULONG64 c; QueryThreadCycleTime (GetCurrentThread (), &c); return c / hz;
}
struct Ping {double t, f, snr, w; std::string msg; int tone[144]; int group;
  bool b = false, c = false, a = false, v = false, n = false, aDone = false; double eB = -99, eA = -99, mA = 0, qB = 0; double off = 0;};
static std::string trim (char const * s, int n) {std::string r (s, n); while (!r.empty () && (r.back () == ' ' || !r.back ())) r.pop_back (); return r;}
static std::map<std::string, double> opt;
static double o (char const * k, double d) {auto i = opt.find (k); return i == opt.end () ? d : i->second;}

int main (int argc, char ** argv)
{
  setvbuf (stdout, nullptr, _IOFBF, 1 << 16);
  std::string scena = argc > 1 ? argv[1] : "";
  for (int i = 2; i < argc; ++i) {char * e = std::strchr (argv[i], '='); if (e) opt[std::string (argv[i], e)] = std::atof (e + 1);}
  int const R = int (o ("fs", 96)) / 12;              // fs in kHz: 48, 96, 192
  double const fs = 12000.0 * R, T = o ("sec", 60), step = o ("passo", 1000), ext = o ("filtro", 500);
  int ntol = int (o ("ntol", 500));
  double const half = o ("banda", fs / 2 - 4000);     // meta' della banda coperta
  int const everyA = int (o ("a", 0)), doV = int (o ("v", 0)), doC = int (o ("c", 1)), doB = int (o ("b", 1));
  double const thrM = o ("m", 13);
  std::mt19937_64 rng (uint64_t (o ("seme", 1)));
  std::normal_distribution<float> g (0.f, 1.f);
  std::uniform_real_distribution<double> u (0, 1);

  // --- scena
  std::vector<Ping> P;
  auto add = [&] (double t, double f, double snr, double w, int group) {
    Ping p; p.t = t; p.f = f; p.snr = snr; p.w = w; p.group = group;
    int n = int (P.size ()) + int (o ("seme", 1)) * 7919;
    char m[64]; std::snprintf (m, sizeof m, "CQ I%c%d%c%c%c JN%d%d", "KZWUN"[n % 5], n / 5 % 10, 'A' + n / 50 % 26, 'A' + n / 1300 % 26, 'A' + n / 33800 % 26, n % 9, n / 9 % 9);
    char msg[38], sent[38]; std::memset (msg, ' ', 37); std::memcpy (msg, m, std::strlen (m));
    int ichk = 0, itype = 1; genmsk_128_90_ (msg, &ichk, sent, p.tone, &itype, 37, 37); p.msg = trim (sent, 37); P.push_back (p);
  };
  double const snr0 = o ("snr0", -2), snr1 = o ("snr1", 8);
  std::vector<double> widths {0.03, 0.06, 0.12, 0.3};
  if (o ("w", 0) > 0) widths = {o ("w", 0)};
  if ((scena == "sparsi" || scena == "disturbi") && o ("ping", 1) > 0)
    for (double t = 0.4; t < T - 2; t += 1.8)
      for (double f = -half + 2000; f < half - 1500; f += 6000)
        // scarto=Hz: tutti i ping a quella distanza dal centro di un canale (il Doppler); senza, a caso
        add (t + 0.5 * u (rng), opt.count ("scarto") ? std::round ((f + (u (rng) - .5) * 3000) / 1000) * 1000 + o ("scarto", 0) : f + (u (rng) - .5) * 3000, std::floor (snr0 + (snr1 - snr0 + 1) * u (rng)), widths[size_t (u (rng) * widths.size ())], 0);
  if (scena == "coppie")                              // due ping insieme: distanza e dislivello
    {
      int k = 0; double const sep[] {500, 1000, 1500, 2000, 2500, 3000, 5000}, lev[] {0, 10, 20, 30};
      for (double t = 0.4; t < T - 2; t += 1.8)
        for (double f = -half + 2000; f < half - 7000; f += 12000, ++k)
          {
            double const s = sep[k % 7], d = lev[k / 7 % 4]; double const f0 = f + 1000 * u (rng);
            add (t, f0, 8, 0.12, k % 7 * 10 + k / 7 % 4); add (t + 0.05 * u (rng), f0 + s, 8 + d, 0.12, 100 + k % 7 * 10 + k / 7 % 4);
          }
    }
  size_t const N = size_t (T * fs);
  std::vector<cf> x (N);
  float const sg = float (std::sqrt (fs / 2500.0 / 2.0));
  for (auto& v : x) v = cf (g (rng) * sg, g (rng) * sg);
  for (auto const& p : P)
    {
      double const amp = std::pow (10.0, p.snr / 20), ph0 = 6.283185307179586 * u (rng); double ph = ph0;
      size_t const i0 = size_t (p.t * fs), n = std::min (N - i0, size_t (10 * p.w * fs)); int const sps = 6 * R;
      for (size_t i = 0; i < n; ++i)
        {
          double const tt = i / fs / p.w, a = amp * 2.718 * tt * std::exp (-tt);
          x[i0 + i] += cf (float (a * std::cos (ph)), float (a * std::sin (ph)));
          ph += 6.283185307179586 * (p.f + (p.tone[(i / sps) % 144] ? 500.0 : -500.0)) / fs; if (ph > 1e3) ph = std::fmod (ph, 6.283185307179586);
        }
    }
  if (scena == "disturbi")                            // portanti fisse ogni 7,3 kHz (portanti=0 niente) e impulsi di rete a 100 Hz
    {
      int k = 0; if (o ("portanti", 1) > 0) for (double f = -half + 700; f < half; f += 7300, ++k)
        {double const a = std::pow (10.0, (5 + 10 * (k % 3)) / 20.0), w = 6.283185307179586 * f / fs; for (size_t i = 0; i < N; ++i) x[i] += cf (float (a * std::cos (w * i)), float (a * std::sin (w * i)));}
      double const ai = o ("impulsi", 0); if (ai > 0) for (size_t i = 0; i < N; i += size_t (fs / 100)) for (int j = 0; j < R; ++j) x[i + j] += cf (g (rng), g (rng)) * float (ai * sg);
    }

  // --- strada N: il motore del programma
  if (int const doN = int (o ("n", 0)))
    {
      nbm::mskmap::Engine::Config ec; ec.ratio = R; ec.low = -half; ec.high = half; ec.step = step; ec.tolerance = ntol; ec.longAverages = doN > 1; ec.longThreshold = float (thrM);
      nbm::mskmap::Engine e {ec}; nbm::mskmap::PingList list; std::map<std::string, int> wrong; long lines = 0, blocks = 0; double busy = 0, worst = 0;
      for (size_t b = 0; b + size_t (e.blockSize ()) <= N; b += size_t (e.hopSize ()), ++blocks)
        {
          double const t = cpu (); auto const found = e.process (&x[b], b / fs); double const dt = cpu () - t; busy += dt; worst = std::max (worst, dt);
          for (auto const& d : found)
            {
              bool fresh = false; auto const& g1 = list.add (d, &fresh); lines += fresh; int hit = -1;
              for (size_t k = 0; k < P.size (); ++k) if (P[k].msg == d.message && std::fabs (P[k].f - d.hz) < 60 && d.to > P[k].t - 0.3 && d.from < P[k].t + 10 * P[k].w + 0.3) hit = int (k);
              if (hit < 0) {++wrong[d.message]; if (o ("vedi", 0) > 0) std::printf ("#W %.2f %.0f %.1f %d %s\n", d.from, d.hz, d.db, d.frames, d.message.c_str ());}
              else {P[hit].n = true; if (o ("vedi", 0) > 0) std::printf ("#N %.2f-%.2f vero %.2f w %.2f; %.0f vero %.0f; dB %.1f vero %.0f; trame %d %s\n", g1.from, g1.to, P[hit].t, P[hit].w, d.hz, P[hit].f, d.db, P[hit].snr, d.frames, d.message.c_str ());}
            }
        }
      double const s = blocks * double (e.hopSize ()) / fs; int nw = 0; for (auto const& i : wrong) nw += i.second; int got = 0; for (auto const& p : P) got += p.n;
      std::printf ("#N n=%d canali=%d cpu %.2f%% di un core (%.4f per canale), blocco peggiore %.0f ms su %.0f; ping %d/%zu, righe %ld, inventate %d (%zu diverse) in %.0f s\n", doN, e.channels (),
                   100 * busy / s, 100 * busy / s / e.channels (), 1000 * worst, 1000.0 * e.hopSize () / fs, got, P.size (), lines, nw, wrong.size (), s);
      for (auto const& i : wrong) std::printf ("#F %s\n", i.first.c_str ());
      if (o ("solo", 0) > 0) return 0;
    }

  // --- canali
  std::vector<double> ch; for (double f = -half; f <= half + 1; f += step) ch.push_back (f);
  if (o ("canali", 0) > 0) ch.resize (std::min (ch.size (), size_t (o ("canali", 0))));
  int const NW = NF * R; double const df = 12000.0 / NF;
  fftwf_complex * wi = fftwf_alloc_complex (NW), * wo = fftwf_alloc_complex (NW), * ci = fftwf_alloc_complex (NF), * co = fftwf_alloc_complex (NF),
    * qi = fftwf_alloc_complex (NF), * qo = fftwf_alloc_complex (NF);
  auto pw = fftwf_plan_dft_1d (NW, wi, wo, FFTW_FORWARD, FFTW_MEASURE); auto pc = fftwf_plan_dft_1d (NF, ci, co, FFTW_BACKWARD, FFTW_MEASURE);
  auto pq = fftwf_plan_dft_1d (NF, qi, qo, FFTW_FORWARD, FFTW_MEASURE);
  int const kc = 1024; std::vector<float> H (NF, 0.f); double enbw = 0;   // canale centrato a 1500 Hz (campione 1024)
  for (int k = 0; k < NF; ++k)
    {
      double const f = std::fabs ((k - kc) * df), a = 900 + ext, b = 1100 + ext;
      double h = f <= a ? 1 : f >= b ? 0 : 0.5 * (1 + std::cos (M_PI * (f - a) / (b - a)));
      if (k > NF * 3 / 4) {double const f2 = std::fabs ((k - NF - kc) * df); h = f2 <= a ? 1 : f2 >= b ? 0 : 0.5 * (1 + std::cos (M_PI * (f2 - a) / (b - a)));}
      H[k] = float (h); enbw += h * h * df;
    }
  double const noiseP = enbw / 2500.0; float const scale = float (std::sqrt (0.67 / noiseP) / NW);   // potenza attesa del rumore nel canale
  double cW = 0, cI = 0, cG = 0, cB = 0, cC = 0, cA = 0, cV = 0; long nb = 0, nA = 0, nC = 0, nBlk = 0, nV = 0;
  std::map<int, long> histE, histM; std::map<std::string, int> falseB, falseC, falseA; long decB = 0, decC = 0, dupB = 0;
  std::map<std::string, std::vector<int>> byMsg; for (size_t i = 0; i < P.size (); ++i) byMsg[P[i].msg].push_back (int (i));
  static int const pat[4][8] {{1,1,1,1,0,0,0,0},{0,0,1,1,1,1,0,0},{1,1,1,1,1,0,0,0},{1,1,1,1,1,1,1,0}};
  std::vector<cf> c (NF); std::vector<float> pq2 (NF), pre (NF + 1);
  auto deep = [&] (float fc, int tol, std::string& msg, float& fest) {
    for (int p = 0; p < 4; ++p)
      {
        int navg = 0, m[8]; for (int i = 0; i < 8; ++i) {m[i] = pat[p][i]; navg += m[i];}
        float delf = 10.f / navg, xmax; int nfr = 8, npk = 2, loc[10], ok; cf cc[NSPM], ct[NSPM];
        msk144sync_ (c.data (), &nfr, &tol, &delf, m, &npk, &fc, &fest, loc, &ok, &xmax, cc);
        if (!ok) continue;
        for (int k = 0; k < 2; ++k) for (int s = 0; s < 3; ++s)
          {
            int ic = loc[k]; if (s == 1) ic = std::max (1, ic - 1); if (s == 2) ic = std::min (NSPM, ic + 1);
            for (int i = 0; i < NSPM; ++i) ct[i] = cc[(i + ic - 1) % NSPM];
            float soft[144]; char mm[38]; int suc = 0; msk144decodeframe_ (ct, soft, mm, &suc, 37);
            if (suc > 0) {msg = trim (mm, 37); return true;}
          }
      }
    return false;
  };
  // quale ping e' (stesso messaggio, entro 60 Hz e nel tempo giusto); -1 = inventata
  auto which = [&] (std::string const& m, double f, double t) {
    auto i = byMsg.find (m); if (i == byMsg.end ()) return -1;
    for (int k : i->second) if (std::fabs (P[k].f - f) < 60 && t > P[k].t - 0.7 && t < P[k].t + 10 * P[k].w + 0.1) return k;
    return -2;                                        // messaggio vero ma a una frequenza sbagliata
  };
  long wrongF = 0;
  auto wall0 = std::chrono::steady_clock::now ();
  for (size_t b0 = 0; b0 + size_t (NZ) * R <= N; b0 += size_t (HOP) * R)
    {
      double const tb = b0 / fs; ++nBlk;
      double t0 = cpu ();
      std::memcpy (wi, &x[b0], sizeof (cf) * NZ * R); std::memset (wi + NZ * R, 0, sizeof (cf) * (NW - NZ * R)); fftwf_execute (pw);
      cW += cpu () - t0;
      for (size_t k = 0; k < ch.size (); ++k)
        {
          ++nb; t0 = cpu ();
          long const kb = std::lround (ch[k] / df); double const fc0 = kb * df;     // centro vero del canale
          cf const * W = reinterpret_cast<cf *> (wo); cf * C = reinterpret_cast<cf *> (ci);
          for (int i = 0; i < NF; ++i)
            {
              if (H[i] == 0.f) {C[i] = 0; continue;}
              long const off = (i > NF * 3 / 4 ? i - NF : i) - kc; long const w = ((kb + off) % NW + NW) % NW; C[i] = W[w] * H[i] * scale;
            }
          fftwf_execute (pc); std::memcpy (c.data (), co, sizeof (cf) * NF);
          double t1 = cpu (); cI += t1 - t0;
          // energia: finestra di 72 ms piu' forte del blocco, in dB sul rumore del canale
          float pw216[33]; for (int i = 0; i < 33; ++i) {float s = 0; for (int j = 0; j < 216; ++j) s += std::norm (c[i * 216 + j]); pw216[i] = s;}
          float em = 0; for (int i = 0; i + 4 <= 33; ++i) em = std::max (em, pw216[i] + pw216[i + 1] + pw216[i + 2] + pw216[i + 3]);
          double const E = 10 * std::log10 (em / NSPM / 0.67);
          double t2 = cpu (); cG += t2 - t1;
          std::string msg; float fc = 1500.f, fest = 0, tret = 0; int hit = -1; bool okB = false, okC = false; double M = 0;
          if (doB)
            {
              int n = 8 * NSPM, ok = 0, navg = 0; char mm[38]; cf ct[NSPM]; float soft[144];
              msk144spd_ (c.data (), &n, &ntol, &ok, mm, &fc, &fest, &tret, &navg, ct, soft, 37);
              if (ok > 0) {okB = true; msg = trim (mm, 37);}
            }
          double t3 = cpu (); cB += t3 - t2;
          if (okB)
            {
              ++decB; hit = which (msg, fc0 + fest - 1500, tb + tret);
              if (hit >= 0) {if (P[hit].b) ++dupB; P[hit].b = P[hit].c = true; P[hit].eB = std::max (P[hit].eB, E);} else if (hit == -2) ++wrongF; else ++falseB[msg];
            }
          std::string msgA; float festA = 0;
          if (doC)
            {
              // i due toni del segnale al quadrato, 2(f-500) e 2(f+500), sull'intero blocco da 0,6 s
              t3 = cpu ();
              cf * q = reinterpret_cast<cf *> (qi); for (int i = 0; i < NZ; ++i) q[i] = c[i] * c[i]; std::memset (q + NZ, 0, sizeof (cf) * (NF - NZ));
              fftwf_execute (pq); cf const * Q = reinterpret_cast<cf *> (qo);
              pre[0] = 0; for (int i = 0; i < NF; ++i) {pq2[i] = std::norm (Q[i]); pre[i + 1] = pre[i] + pq2[i];}
              auto nrm = [&] (int i) {int const a = std::max (0, i - 100), b = std::min (NF, i + 101); return pq2[i] * (b - a) / (pre[b] - pre[a] + 1e-9f);};
              int const lim = int (2.0 * ntol / df); double const base = 2 * kc - 1000 / df, sep = 2000 / df;
              std::vector<std::pair<float, int>> cand;
              for (int d = -lim; d <= lim; ++d)
                {
                  int const l = int (std::lround (base + d)), h = int (std::lround (base + sep + d)); if (l < 1 || h > NF - 2) continue;
                  float const s = nrm (l) + std::max (nrm (h), std::max (nrm (h - 1), nrm (h + 1))); if (s > thrM) cand.push_back ({s, d}); M = std::max (M, double (s));
                }
              if (!okB && !cand.empty ())
                {
                  std::sort (cand.rbegin (), cand.rend ()); int tried = 0; std::vector<int> done;
                  for (auto const& cc : cand)
                    {
                      bool close = false; for (int d : done) close |= std::abs (d - cc.second) < 12; if (close) continue;
                      done.push_back (cc.second); if (++tried > 2) break;
                      if (deep (float (1500 + cc.second * df / 2), 4, msgA, festA)) {okC = true; break;}
                    }
                  ++nC;
                }
              cC += cpu () - t3;
              if (okC)
                {++decC; int const h = which (msgA, fc0 + festA - 1500, tb + 0.3); if (h >= 0) {P[h].c = true;} else if (h == -2) ++wrongF; else ++falseC[msgA];}
            }
          ++histE[int (std::floor (E * 5))]; ++histM[int (std::floor (M))];
          // strada A (cara): solo nel canale piu' vicino a un ping scelto, oppure su tutti se a=-1
          int target = -1;
          if (everyA > 0) for (size_t i = 0; i < P.size (); i += size_t (everyA))
            if (std::fabs (P[i].f - fc0) <= step / 2 + 1 && tb + NZ / 12000.0 > P[i].t && tb < P[i].t + 7 * P[i].w) target = int (i);
          if (target >= 0) P[target].aDone = true;
          if (everyA < 0 || target >= 0)
            {
              ++nA;
              if (okB) {if (hit >= 0) {P[hit].a = true; P[hit].eA = std::max (P[hit].eA, E);}}
              else
                {
                  t3 = cpu (); bool const ok = deep (1500.f, ntol, msgA, festA); cA += cpu () - t3;
                  if (ok) {int const h = which (msgA, fc0 + festA - 1500, tb + 0.3); if (h >= 0) {P[h].a = true; P[h].eA = std::max (P[h].eA, E); P[h].mA = std::max (P[h].mA, M);} else if (h == -1) ++falseA[msgA];}
                }
            }
        }
    }
  double const wall = std::chrono::duration<double> (std::chrono::steady_clock::now () - wall0).count ();
  // strada V: la catena di oggi (IqChannel + mskrtd), un canale per ping
  double cV1 = 0; double secV = 0;
  if (doV > 0) for (size_t i = 0; i < P.size (); i += size_t (doV))
    {
      double const fc = std::round (P[i].f / step) * step; nbm::IqChannel q (fs, 0, fc - 1500, 12000.0); q.setGain (0.02 / std::sqrt (fs / 2500.0));
      size_t const a = size_t (std::max (0.0, P[i].t - 0.7) * fs) / (HOP * R) * (HOP * R), z = std::min (N, a + size_t ((1.4 + 8 * P[i].w) * fs)); std::vector<short> out;
      double t = cpu (); q.process (&x[a], int (z - a), out); cV1 += cpu () - t; secV += (z - a) / fs; P[i].v = false;
      for (size_t k = 0; k + NZ <= out.size (); k += HOP)
        {
          static int utc = 0; ++utc; float ts = float (k / 12000.0); int nrx = 1500, dep = 3; bool sh = false, tr = false, sw = false; double pco[5] {};
          char line[81] {}; char my[13] = "IC8TEM      ", his[13] = "            ";
          t = cpu (); mskrtd_ (&out[k], &utc, &ts, &ntol, &nrx, &dep, my, his, &sh, &tr, pco, &sw, ".", line, 12, 12, 1, 80); cV += cpu () - t; ++nV;
          if (line[0] && trim (line + 24, 37).find (P[i].msg) == 0) P[i].v = true;
        }
    }
  double const secs = nBlk * HOP / 12000.0; PROCESS_MEMORY_COUNTERS mc; GetProcessMemoryInfo (GetCurrentProcess (), &mc, sizeof mc);
  std::printf ("#scena %s fs=%.0f sec=%.1f canali=%zu passo=%.0f ntol=%d filtro=%.0f ping=%zu\n", scena.c_str (), fs, secs, ch.size (), step, ntol, ext, P.size ());
  std::printf ("#cpu%% di un core: FFTlarga %.2f canalizz %.2f energia %.2f B %.2f C %.2f | per canale: canalizz %.4f B %.4f C %.4f\n", 100 * cW / secs, 100 * cI / secs, 100 * cG / secs,
               100 * cB / secs, 100 * cC / secs, 100 * cI / secs / ch.size (), 100 * cB / secs / ch.size (), 100 * cC / secs / ch.size ());
  if (nA) std::printf ("#A blocchi %ld ms/blocco %.2f -> %.1f%% di un core per canale\n", nA, 1000 * cA / nA, 100 * cA / nA / (HOP / 12000.0));
  if (nV) std::printf ("#V blocchi %ld mskrtd ms/blocco %.2f -> %.1f%% per canale; IqChannel %.2f%% per canale\n", nV, 1000 * cV / nV, 100 * cV / nV / (HOP / 12000.0), 100 * cV1 / secV);
  std::printf ("#orologio %.1f s; RAM picco %.1f MB (di cui registrazione %.1f)\n", wall, mc.PeakWorkingSetSize / 1048576.0, N * sizeof (cf) / 1048576.0);
  auto cnt = [] (std::map<std::string, int> const& m) {int n = 0; for (auto const& i : m) n += i.second; return n;};
  std::printf ("#inventate: B %d (%zu diverse) C %d (%zu) A %d (%zu); frequenza sbagliata %ld; decodifiche B %ld C %ld; blocchi-canale %ld, C provata %ld\n", cnt (falseB), falseB.size (),
               cnt (falseC), falseC.size (), cnt (falseA), falseA.size (), wrongF, decB, decC, nb, nC);
  for (auto const* m : {&falseB, &falseC, &falseA}) for (auto const& i : *m) std::printf ("#F %s\n", i.first.c_str ());
  if (o ("isto", 0) > 0) {for (auto const& i : histE) std::printf ("#E %.1f %ld\n", i.first / 5.0, i.second); for (auto const& i : histM) std::printf ("#M %d %ld\n", i.first, i.second);}
  for (size_t i = 0; i < P.size (); ++i)
    {
      auto const& p = P[i]; double const off = p.f - std::round ((p.f + half) / step) * step + half;
      std::printf ("P,%d,%.2f,%.0f,%.0f,%.2f,%.0f,%d,%d,%d,%d,%.1f,%.1f,%.1f,%d\n", p.group, p.t, p.f, p.snr, p.w, off, p.b, p.c, p.aDone ? int (p.a) : -1, doV > 0 && i % size_t (doV) == 0 ? int (p.v) : -1, p.eB, p.eA, p.mA, int (p.n));
    }
}
