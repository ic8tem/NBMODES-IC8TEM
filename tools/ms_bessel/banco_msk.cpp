// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 823, SOLO BANCO: MSK144. Oggi = WSJT-X (mskrtd a passi di mezzo blocco, profonda) + MSHV sul periodo intero.
// In aggiunta, dove mskrtd non trova niente, la stessa ricerca con i demodulatori 1-6 di v823_msk.f90.
// Uso: banco_msk sim <ms> <dB> <spread Hz> <deriva Hz/s> <periodi> <seme>   |  rumore <periodi> <seme>  |  wav <rovescia 0/1> file...
//      tempo <kind 0..5> <blocchi> <seme>
#include "comune.hpp"
extern "C" {
void mskrtd_ (short id2[], int * nutc0, float * tsec, int * ntol, int * nrxfreq, int * ndepth, char const * mycall,
              char const * hiscall, bool * bshmsg, bool * btrain, double const pcoeffs[], bool * bswl, char const * datadir,
              char line[], size_t, size_t, size_t, size_t);
void v823_block_ (short const * id2, int * ntol, int * nrx, int * kinds, char * msgs, int * nld, float * z6, size_t);
void v823_tones_ (char const * msg, int * itone, char * sent, size_t, size_t);
}
static int const NK = 6;
static std::string f37 (std::string s) {s.resize (37, ' '); return s;}
static std::string trim (std::string s) {while (!s.empty () && (s.back () == ' ' || !s.back ())) s.pop_back (); return s;}
struct Out {std::set<std::string> w, m, k[NK];};
static int g_blocchi = 0, g_vuoti = 0;
static float g_z6 = 0;
// zone: solo i blocchi che toccano queste zone (campioni); vuoto = tutto. wvero = anche mskrtd vero (se no W = demodulatore 1)
static Out decodifica (DecoderMs * d, std::vector<short> & x, int nutc0, int const kin[NK], std::vector<std::pair<int,int>> const & zone, bool wvero)
{
  Out o;
  int const n = int (x.size ());
  int ntol = getenv ("NTOL") ? atoi (getenv ("NTOL")) : 200, nrx = 1500, ndepth = 3;
  bool sh = false, tr = false, swl = false;
  double const pc[5] {};
  for (int k = 7168; k <= n; k += 3584)
    {
      if (!zone.empty ()) {bool si = false; for (auto const & z : zone) si = si || (z.first < k && z.second > k - 7168); if (!si) continue;}
      float tsec = (k - 7168) / 12000.0f;
      char line[81];
      std::memset (line, ' ', 80); line[0] = 0; line[80] = 0;
      ++g_blocchi;
      if (wvero) mskrtd_ (x.data () + k - 7168, &nutc0, &tsec, &ntol, &nrx, &ndepth, "IC8TEM      ", "            ", &sh, &tr, pc, &swl, ".", line, 12, 12, 1, 80);
      if (line[0]) o.w.insert (trim (std::string (line + 24, 37)));
      char msgs[NK * 37 + 1];
      int kk[NK], nld = 0; float z6 = 0;
      std::copy (kin, kin + NK, kk);
      v823_block_ (x.data () + k - 7168, &ntol, &nrx, kk, msgs, &nld, &z6, 37);
      g_z6 = std::max (g_z6, z6);
      for (int j = 0; j < NK; ++j) {auto s = trim (std::string (msgs + 37 * j, 37)); if (!s.empty ()) o.k[j].insert (s);}
      if (!msgs[0] || msgs[0] == ' ') ++g_vuoti;
    }
  if (!wvero) o.w = o.k[0];
  std::vector<int> raw (x.begin (), x.end ());
  for (auto const & r : mshvPeriodo (d, raw)) o.m.insert (r.msg);
  return o;
}
int main (int argc, char ** argv)
{
  qputenv ("QT_QPA_PLATFORM", "offscreen");
  QCoreApplication app (argc, argv);
  std::string const cosa = argc > 1 ? argv[1] : "";
  auto * d = new DecoderMs {""};
  d->setMode (0); d->SetDfSdb (1, 400);
  int const tutti[NK] {1, 1, 1, 1, 1, 1}, veri[NK] {1, 1, 1, 1, 1, 0};
  char const * nomi[NK] {"controllo", "fase_diritta", "bessel", "fase_mobile_005", "fase_mobile_012", "senza_sync"};
  std::normal_distribution<double> G (0, 1);
  if (cosa == "tempo")
    {
      int const kind = atoi (argv[2]), nb = atoi (argv[3]);
      std::mt19937 r (atoi (argv[4]));
      std::vector<short> x (7168 + nb * 3584);
      for (auto & v : x) v = short (300 * G (r));
      int ntol = 500, nrx = 1500, nd = 3, u = 1; bool sh = false, tr = false, swl = false; double const pc[5] {};
      double t0 = ora (); long ld = 0;
      for (int b = 0; b < nb; ++b)
        {
          short * p = x.data () + b * 3584;
          if (!kind) {char line[81]; float ts = b * 0.3f; mskrtd_ (p, &u, &ts, &ntol, &nrx, &nd, "IC8TEM      ", "            ", &sh, &tr, pc, &swl, ".", line, 12, 12, 1, 80);}
          else {int kk[NK] {}; kk[kind - 1] = 1; char m[NK * 37]; int nld; float z; v823_block_ (p, &ntol, &nrx, kk, m, &nld, &z, 37); ld += nld;}
        }
      std::printf ("tempo kind %d: %.2f ms a blocco, %.1f prove LDPC a blocco\n", kind, 1000 * (ora () - t0) / nb, double (ld) / nb);
      return 0;
    }
  if (cosa == "wav")
    {
      bool const rov = atoi (argv[2]);
      for (int a = 3; a < argc; ++a)
        {
          auto x = leggiWav (argv[a]);
          if (rov) std::reverse (x.begin (), x.end ());
          auto o = decodifica (d, x, 200000 + a, veri, {}, true);
          for (auto const & s : o.w) std::printf ("W\t%s\n", s.c_str ());
          for (auto const & s : o.m) std::printf ("M\t%s\n", s.c_str ());
          for (int j = 0; j < NK; ++j) for (auto const & s : o.k[j]) if (!o.w.count (s) && !o.m.count (s)) std::printf ("NUOVA %s\t%s\n", nomi[j], s.c_str ());
        }
      return 0;
    }
  bool const sim = cosa == "sim";
  double const ms = sim ? atof (argv[2]) : 0, db = sim ? atof (argv[3]) : 0, spread = sim ? atof (argv[4]) : 0, deriva = sim ? atof (argv[5]) : 0;
  int const per = atoi (argv[sim ? 6 : 2]), seme = atoi (argv[sim ? 7 : 3]);
  std::mt19937 r (seme);
  std::uniform_real_distribution<double> U (0, 1);
  int const N = 30 * 12000, L = int (ms * 12);
  long ping = 0, nW = 0, nM = 0, nB = 0, nK[NK] {}, nS[NK] {}, fB = 0, fK[NK] {};
  double const sn = 300, A = sn * std::sqrt (2 * 2500.0 / 6000.0) * std::pow (10, db / 20);
  bool const wv = getenv ("WVERO") != nullptr;
  for (int p = 0; p < per; ++p)
    {
      std::vector<double> y (N, 0.0);
      std::set<std::string> veri1; std::vector<std::pair<int,int>> zone;
      if (sim) for (int q = 0; q < 18; ++q)
        {
          std::string sent (37, ' ');
          int tono[144];
          auto const m = f37 (nominativo (r) + " " + nominativo (r) + " " + locatore (r));
          v823_tones_ (m.c_str (), tono, &sent[0], 37, 37);
          veri1.insert (trim (sent));
          int const i0 = int ((0.8 + q * 1.6 + 0.6 * U (r)) * 12000), s0 = int (U (r) * 864);
          zone.push_back ({i0, i0 + L});
          double const f = 1500 + 200 * (U (r) - 0.5);
          double ph = 2 * M_PI * U (r);
          auto const g = canale (L, 12000, spread, r);
          for (int i = 0; i < L && i0 + i < N; ++i)
            {
              int const sy = ((s0 + i) / 6) % 144;
              ph += 2 * M_PI * (f + deriva * (i - L / 2) / 12000.0 + (tono[sy] ? 500 : -500)) / 12000;
              double const env = std::min (1.0, std::min (i + 1, L - i) / 24.0);
              y[i0 + i] += A * env * std::real (g[i] * std::polar (1.0, ph));
            }
        }
      std::vector<short> x (N);
      for (int i = 0; i < N; ++i) x[i] = short (std::max (-32000.0, std::min (32000.0, y[i] + sn * G (r))));
      auto o = decodifica (d, x, 100000 + p, p == 0 ? tutti : veri, zone, wv);
      ping += veri1.size ();
      for (auto const & s : veri1)
        {
          bool const w = o.w.count (s), m = o.m.count (s);
          nW += w; nM += m; nB += w || m;
          for (int j = 0; j < NK; ++j) {bool const k = o.k[j].count (s); nK[j] += k; nS[j] += k && !w && !m;}
        }
      std::set<std::string> b = o.w; b.insert (o.m.begin (), o.m.end ());
      for (auto const & s : b) if (!veri1.count (s)) {++fB; if (!sim) std::printf ("falsa oggi: %s\n", s.c_str ());}
      for (int j = 0; j < NK; ++j) for (auto const & s : o.k[j]) if (!veri1.count (s) && !b.count (s)) {++fK[j]; if (!sim) std::printf ("falsa %s: %s\n", nomi[j], s.c_str ());}
    }
  std::printf ("MSK ms %g dB %g spread %g deriva %g ping %ld | W %ld M %ld oggi %ld false %ld | in piu':", ms, db, spread, deriva, ping, nW, nM, nB, fB);
  for (int j = 0; j < NK; ++j) std::printf (" %s %ld (false %ld)", nomi[j], nS[j], fK[j]);
  std::printf (" | totali"); for (int j = 0; j < NK; ++j) std::printf (" %ld", nK[j]);
  std::printf (" | max senza sync %.3g blocchi %d vuoti %d\n", g_z6, g_blocchi, g_vuoti);
  return 0;
}
