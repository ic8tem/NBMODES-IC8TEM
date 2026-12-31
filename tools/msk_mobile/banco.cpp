// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 828, SOLO BANCO: la fase mobile di MSK144 misurata sul codice del programma (mskrtd, nbm_msk144_pick, MSHV).
// «Oggi» = righe di mskrtd in tempo reale + MSHV sul periodo + seconda lettura automatica del ping (nbm_msk144_pick).
// Uso: banco sim <ms> <dB> <spread Hz> <deriva Hz/s> <periodi> <seme> [forma 0 piatta, 1 sale di colpo e cala (tau = ms)]
//      banco rumore <periodi> <seme>   |  banco wav <rovescia 0/1> file...   |  banco tempo <blocchi> <seme> [dB]
// Ambiente: NTOL (500), SIG (0.05), MSLIM e OWN (i due limiti di tempo in ms, di serie nessuno), UGUALI=1 (confronta anche le righe con la fase spenta)
#include "../ms_bessel/comune.hpp"
#include <windows.h>
#include <psapi.h>
extern "C" {
void mskrtd_ (short id2[], int * nutc0, float * tsec, int * ntol, int * nrxfreq, int * ndepth, char const * mycall,
              char const * hiscall, bool * bshmsg, bool * btrain, double const pcoeffs[], bool * bswl, char const * datadir,
              char line[], size_t, size_t, size_t, size_t);
void nbm_msk144_pick_ (short * id2, int * npts, float * t0, float * t1, int * nutc, int * ntol, int * nrx, int * ndepth,
                       double const * pc, char const * my, char const * his, char const * dir, char * lines, int * n,
                       size_t, size_t, size_t, size_t);
void v823_tones_ (char const * msg, int * itone, char * sent, size_t, size_t);
void nbm_msk_set_mobile_ (int *, int *, int *);
extern float __nbm_mskmobile_MOD_nbm_msk_mobile_spent;
extern int __nbm_mskmobile_MOD_nbm_msk_mobile_line;
extern float __nbm_mskmobile_MOD_nbm_msk_mobile_sig;
}
static char g_his[13] = "            ";
extern "C" { void nbm_msk_set_ap_ (int *); extern float __nbm_mskap_MOD_nbm_msk_ap_min, __nbm_mskap_MOD_nbm_msk_ap_gap, __nbm_mskmobile_MOD_apbest, __nbm_mskmobile_MOD_apgap; }
static std::map<std::string, std::pair<double, double>> g_ap;
static int g_tol = 500, g_lim = 1000000, g_own = 1000000;
static std::vector<float> g_speso;   // ms della sola fase mobile, un valore per blocco in cui e' partita
static void mobile (int on) {nbm_msk_set_mobile_ (&on, &g_lim, &g_own);}
static std::string trim (std::string s) {while (!s.empty () && (s.back () == ' ' || !s.back ())) s.pop_back (); return s;}
static std::string testo (std::string const& l) {return trim (l.substr (24, 37));}
static double cpu ()
{
  FILETIME a, b, k, u; GetProcessTimes (GetCurrentProcess (), &a, &b, &k, &u);
  auto f = [] (FILETIME t) {return (double (t.dwHighDateTime) * 4294967296.0 + t.dwLowDateTime) * 1e-7;};
  return f (k) + f (u);
}
static std::string blocco (short * p, int nutc, float tsec, char const * my)
{
  int nrx = 1500, nd = 3; bool sh = false, tr = false, swl = false; double const pc[5] {};
  char line[81]; std::memset (line, ' ', 80); line[0] = 0; line[80] = 0;
  mskrtd_ (p, &nutc, &tsec, &g_tol, &nrx, &nd, my, g_his, &sh, &tr, pc, &swl, ".", line, 12, 12, 1, 80);
  if (getenv ("DISTR") && __nbm_mskmobile_MOD_apbest > 0) std::printf ("D %.3f %.3f\n", __nbm_mskmobile_MOD_apbest, __nbm_mskmobile_MOD_apgap);
  if (__nbm_mskmobile_MOD_nbm_msk_mobile_spent > 0) g_speso.push_back (__nbm_mskmobile_MOD_nbm_msk_mobile_spent);
  return line[0] ? trim (std::string (line, 62)) + std::string () : std::string ();
}
// tempo reale su un periodo, dallo stato iniziale. oggi = righe del decoder di oggi, piu = righe della fase mobile
static void passata (std::vector<short> & x, int nutc, std::vector<std::string> & oggi, std::vector<std::string> & piu)
{
  std::vector<short> z (7168, 0);
  // cambio di nominativo: mskrtd lo prende alla chiamata dopo; cosi' riparte sempre dallo stesso stato, anche la prima volta
  for (int i = 0; i < 2; ++i) blocco (z.data (), nutc, 0, "K9AZZ       ");
  blocco (z.data (), nutc, 0, "IC8TEM      ");
  for (int k = 7168; k <= int (x.size ()); k += 3584)
    {
      auto l = blocco (x.data () + k - 7168, nutc, (k - 7168) / 12000.0f, "IC8TEM      ");
      if (l.empty ()) continue;
      l.resize (62, ' ');
      if (__nbm_mskmobile_MOD_nbm_msk_mobile_line == 2) g_ap[l] = {__nbm_mskmobile_MOD_apbest, __nbm_mskmobile_MOD_apgap};
      (__nbm_mskmobile_MOD_nbm_msk_mobile_line ? piu : oggi).push_back (l);
    }
}
static void speso ()
{
  auto & v = g_speso; if (v.empty ()) return; std::sort (v.begin (), v.end ()); double s = 0; for (auto x : v) s += x;
  std::printf ("SPESO dalla sola fase mobile: %d blocchi, media %.2f ms, mediana %.2f, 95%% %.2f, 99%% %.2f, massimo %.1f\n",
               int (v.size ()), s / v.size (), v[v.size () / 2], v[v.size () * 95 / 100], v[v.size () * 99 / 100], v.back ());
}
// una lettura sola da' le righe di oggi e quelle in piu' (con la �m� in colonna 80); che le prime siano le stesse lo verifica la prova automatica
static std::set<std::string> clic (std::vector<short> & x, double t0, double t1, std::set<std::string> & mob)
{
  int npts = x.size (), nutc = 0, nrx = 1500, nd = 3, n = 0; float a = float (t0), b = float (t1); double const pc[5] {};
  std::string l (1600, ' ');
  nbm_msk144_pick_ (x.data (), &npts, &a, &b, &nutc, &g_tol, &nrx, &nd, pc, "IC8TEM      ", g_his, ".", &l[0], &n, 12, 12, 1, 80);
  std::set<std::string> s; for (int i = 0; i < n; ++i) (l[i * 80 + 79] == 'm' ? mob : s).insert (testo (l.substr (i * 80, 79)));
  return s;
}
int main (int argc, char ** argv)
{
  qputenv ("QT_QPA_PLATFORM", "offscreen");
  QCoreApplication app (argc, argv);
  if (getenv ("NTOL")) g_tol = atoi (getenv ("NTOL"));
  if (getenv ("MSLIM")) g_lim = atoi (getenv ("MSLIM"));
  if (getenv ("OWN")) g_own = atoi (getenv ("OWN"));
  if (getenv ("SIG")) __nbm_mskmobile_MOD_nbm_msk_mobile_sig = float (atof (getenv ("SIG")));
  if (getenv ("HIS")) {std::string h = getenv ("HIS"); h.resize (12, ' '); std::memcpy (g_his, h.data (), 12); int on = 1; nbm_msk_set_ap_ (&on);}
  if (getenv ("APOFF")) {int off = 0; nbm_msk_set_ap_ (&off);}
  if (getenv ("APMIN")) __nbm_mskap_MOD_nbm_msk_ap_min = float (atof (getenv ("APMIN")));
  if (getenv ("APGAP")) __nbm_mskap_MOD_nbm_msk_ap_gap = float (atof (getenv ("APGAP")));
  std::string const cosa = argc > 1 ? argv[1] : "";
  std::normal_distribution<double> G (0, 1);
  if (cosa == "tempo")
    {
      int const nb = atoi (argv[2]); std::mt19937 r (atoi (argv[3])); double const sn = 300;
      std::vector<short> x (7168 + nb * 3584); for (auto & v : x) v = short (sn * G (r));
      double w[2] {}, c[2] {}, mx[2] {}; int over = 0; std::vector<double> d;
      for (int b = 0; b < nb; ++b)
        {
          double t[2];
          for (int q = 0; q < 2; ++q)
            {
              int const on = (b + q) & 1; mobile (on);
              double const t0 = ora (), c0 = cpu (); blocco (x.data () + b * 3584, 1, b * 0.3f, "IC8TEM      ");
              t[on] = 1000 * (ora () - t0); w[on] += t[on]; c[on] += 1000 * (cpu () - c0); mx[on] = std::max (mx[on], t[on]);
            }
          d.push_back (t[1] - t[0]); over += t[0] > 90;
        }
      std::sort (d.begin (), d.end ());
      PROCESS_MEMORY_COUNTERS m; GetProcessMemoryInfo (GetCurrentProcess (), &m, sizeof m);
      std::printf ("TEMPO %d blocchi tol %d: orologio oggi %.1f ms, con fase mobile %.1f; CPU %.1f -> %.1f; massimo %.0f -> %.0f; differenza mediana %.2f, 95%% %.2f; oggi oltre 90 ms: %d; RAM massima %.1f MB\n",
                   nb, g_tol, w[0] / nb, w[1] / nb, c[0] / nb, c[1] / nb, mx[0], mx[1], d[nb / 2], d[nb * 95 / 100], over, m.PeakWorkingSetSize / 1048576.0);
      speso ();
      return 0;
    }
  auto * d = new DecoderMs {""};
  d->setMode (0); d->SetDfSdb (1, 400);
  auto mshv = [&] (std::vector<short> const& x) {
      std::vector<int> raw (x.begin (), x.end ()); std::set<std::string> s; for (auto const& r : mshvPeriodo (d, raw)) s.insert (r.msg); return s;};
  if (cosa == "wav")
    {
      for (int a = 3; a < argc; ++a)
        {
          auto x = leggiWav (argv[a]); if (atoi (argv[2])) std::reverse (x.begin (), x.end ());
          std::vector<std::string> o0, p0, o1, p1;
          mobile (0); passata (x, 200000 + a, o0, p0); mobile (1); passata (x, 200000 + a, o1, p1);
          auto const m = mshv (x);
          std::printf ("%s\n righe di oggi %d, uguali con la fase mobile: %s, MSHV %d\n", argv[a], int (o0.size ()), o0 == o1 ? "SI" : "NO", int (m.size ()));
          for (size_t i = 0; i < std::max (o0.size (), o1.size ()); ++i)
            if (i >= o0.size () || i >= o1.size () || o0[i] != o1[i])
              {std::printf ("  prima differenza: spenta %s | accesa %s\n", i < o0.size () ? o0[i].c_str () : "-", i < o1.size () ? o1[i].c_str () : "-"); break;}
          for (auto const& s : o1) std::printf ("  oggi   %s\n", s.c_str ());
          for (auto const& s : p1) std::printf ("  MOBILE %s\n", s.c_str ());
          for (auto const& s : m) std::printf ("  MSHV   %s\n", s.c_str ());
        }
      return 0;
    }
  bool const sim = cosa == "sim", ug = getenv ("UGUALI");
  double const ms = sim ? atof (argv[2]) : 0, db = sim ? atof (argv[3]) : 0, spread = sim ? atof (argv[4]) : 0, deriva = sim ? atof (argv[5]) : 0;
  int const per = atoi (argv[sim ? 6 : 2]), seme = atoi (argv[sim ? 7 : 3]), forma = sim && argc > 8 ? atoi (argv[8]) : 0;
  std::mt19937 r (seme); std::uniform_real_distribution<double> U (0, 1);
  int const N = 30 * 12000, L = int (ms * 12 * (forma ? 4 : 1));
  long ping = 0, nW = 0, nWM = 0, nT = 0, pMob = 0, pTot = 0, fO = 0, fM = 0, diversi = 0, rMob = 0;
  double const sn = 300, A = sn * std::sqrt (2 * 2500.0 / 6000.0) * std::pow (10, db / 20);
  for (int p = 0; p < per; ++p)
    {
      std::vector<double> y (N, 0.0); std::map<std::string, double> veri;
      if (sim) for (int q = 0; q < 18; ++q)
        {
          std::string sent (37, ' '), m = nominativo (r) + " " + nominativo (r) + " " + locatore (r); if (getenv ("QSO")) {char c[12]; std::snprintf (c, 12, " %s%+03d", r () % 2 ? "R" : "", int (r () % 51) - 20); m = (atoi (getenv ("QSO")) == 2 ? nominativo (r) : std::string ("IC8TEM")) + " " + trim (g_his) + c;}
          m.resize (37, ' '); int tono[144];
          v823_tones_ (m.c_str (), tono, &sent[0], 37, 37);
          int const i0 = int ((0.8 + q * 1.6 + 0.6 * U (r)) * 12000), s0 = int (U (r) * 864);
          veri[trim (sent)] = i0 / 12000.0;
          double const f = 1500 + 200 * (U (r) - 0.5); double ph = 2 * M_PI * U (r); auto const g = canale (L, 12000, spread, r);
          for (int i = 0; i < L && i0 + i < N; ++i)
            {
              ph += 2 * M_PI * (f + deriva * (i - L / 2) / 12000.0 + (tono[((s0 + i) / 6) % 144] ? 500 : -500)) / 12000;
              double const env = forma ? std::min (1.0, (i + 1) / 60.0) * std::exp (-i / (ms * 12)) : std::min (1.0, std::min (i + 1, L - i) / 24.0);
              y[i0 + i] += A * env * std::real (g[i] * std::polar (1.0, ph));
            }
        }
      std::vector<short> x (N);
      for (int i = 0; i < N; ++i) x[i] = short (std::max (-32000.0, std::min (32000.0, y[i] + sn * G (r))));
      std::vector<std::string> o, m1, o0, m0;
      mobile (1); passata (x, 100000 + p, o, m1); rMob += m1.size ();
      if (ug) {mobile (0); passata (x, 100000 + p, o0, m0); diversi += o0 != o;}
      bool const veloce = getenv ("VELOCE");
      auto const M = veloce ? std::set<std::string> {} : mshv (x);
      std::set<std::string> W, B; for (auto const& s : o) W.insert (testo (s)); for (auto const& s : m1) B.insert (testo (s));
      for (auto const& v : veri)
        {
          ++ping; bool const w = W.count (v.first), wm = w || M.count (v.first), b = B.count (v.first);
          nW += w; nWM += wm; if (wm) {++nT; continue;}
          double const t0 = v.second - 0.2, t1 = v.second + L / 12000.0 + 0.2;
          std::set<std::string> cm; mobile (1); bool const c = !veloce && clic (x, t0, t1, cm).count (v.first); nT += c; if (b) ++pMob;
          if (!c && (b || cm.count (v.first))) ++pTot;
          for (auto const& s : cm) if (!veri.count (s)) {++fM; std::printf ("falsa del clic con fase mobile: %s\n", s.c_str ());}
        }
      for (auto const& s : W) if (!veri.count (s)) {++fO; std::printf ("falsa di oggi: %s\n", s.c_str ());}
      for (auto const& s : m1)
        {
          double const t = atof (s.substr (10, 5).c_str ()); bool g = false;
          for (auto const& v : veri) g = g || (v.first == testo (s) && std::abs (v.second - t) < 0.8);
          auto const q = g_ap.count (s) ? g_ap[s] : std::make_pair (0.0, 0.0);
          std::printf ("A %d %.3f %.3f %d | %s\n", q.first > 0 ? 2 : 1, q.first, q.second, int (g), s.c_str ());
        }
      g_ap.clear ();
      for (auto const& s : m1) if (!veri.count (testo (s))) {++fM; std::printf ("falsa fase mobile: %s\n", s.c_str ());}
    }
  std::printf ("RIS %s ms %g dB %g spread %g deriva %g forma %d tol %d sig %.2f seme %d ping %ld | mskrtd %ld con MSHV %ld con clic %ld | mobile oltre mskrtd+MSHV %ld, oltre tutto %ld | righe mobili %ld false oggi %ld mobili %ld | periodi %d, righe di oggi cambiate in %ld%s\n",
               cosa.c_str (), ms, db, spread, deriva, forma, g_tol, __nbm_mskmobile_MOD_nbm_msk_mobile_sig, seme, ping, nW, nWM, nT, pMob, pTot, rMob, fO, fM, per, diversi, ug ? "" : " (non confrontate)");
  speso ();
  return 0;
}
