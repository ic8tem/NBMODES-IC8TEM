// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 902, SOLO BANCO: MSK144, segnale forte tolto per cercare quello che ci sta sotto (lib/nbm_mskunder.f90), misurato sul
// codice del programma (mskrtd). Due segnali sovrapposti in ogni ping, o uno solo.
// «Oggi» = mskrtd in tempo reale + lettura del ping (nbm_msk144_pick, larga). MSHV resta fuori: legge il segnale piu' forte.
// Uso: banco_togli <ms> <dB forte> <dB debole> <distanza Hz, max> <periodi> <seme> [spread Hz]   (dB debole -99 = un segnale solo)
#include "../ms_bessel/comune.hpp"
extern "C" {
void mskrtd_ (short id2[], int * nutc0, float * tsec, int * ntol, int * nrxfreq, int * ndepth, char const * mycall,
              char const * hiscall, bool * bshmsg, bool * btrain, double const pcoeffs[], bool * bswl, char const * datadir,
              char line[], size_t, size_t, size_t, size_t);
void nbm_msk144_pick_ (short * id2, int * npts, float * t0, float * t1, int * nutc, int * ntol, int * nrx, int * ndepth,
                       double const * pc, char const * my, char const * his, char const * dir, char * lines, int * n,
                       size_t, size_t, size_t, size_t);
void v823_tones_ (char const * msg, int * itone, char * sent, size_t, size_t);
void nbm_msk_set_mobile_ (int *, int *, int *);
void nbm_msk_set_under_ (int *);
extern char __nbm_mskunder_MOD_nbm_msk_under_line[80];
}
typedef std::complex<double> C;
static int g_tol = 200;
static std::string trim (std::string s) {while (!s.empty () && (s.back () == ' ' || !s.back ())) s.pop_back (); return s;}
static std::string leggi (short * p, int nutc, float tsec, char const * my, std::string * sotto = nullptr)
{
  int nrx = 1500, nd = 3; bool no = false; double const pc[5] {};
  char line[81]; std::memset (line, ' ', 80); line[0] = 0; line[80] = 0;
  mskrtd_ (p, &nutc, &tsec, &g_tol, &nrx, &nd, my, "            ", &no, &no, pc, &no, ".", line, 12, 12, 1, 80);
  if (sotto && __nbm_mskunder_MOD_nbm_msk_under_line[0]) *sotto = trim (std::string (__nbm_mskunder_MOD_nbm_msk_under_line, 62).substr (24, 37));
  if (!line[0]) return {};
  std::string l (line, 62);
  return trim (l.substr (24, 37));
}
int main (int argc, char ** argv)
{
  std::setvbuf (stdout, nullptr, _IONBF, 0);
  double const ms = atof (argv[1]), da = atof (argv[2]), dbb = atof (argv[3]), dist = atof (argv[4]); int const per = atoi (argv[5]), seme = atoi (argv[6]);
  double const spread = argc > 7 ? atof (argv[7]) : 0, sn = 300; int const N = 15 * 12000, L = int (ms * 12), Q = 9;
  int on = 1, big = 100000; nbm_msk_set_mobile_ (&on, &big, &big); if (!getenv ("SPENTA")) nbm_msk_set_under_ (&on);
  std::mt19937 r (seme); std::uniform_real_distribution<double> U (0, 1); std::normal_distribution<double> G (0, 1);
  long ping = 0, forteOggi = 0, deboleOggi = 0, piu = 0, false0 = 0, falseP = 0, riletti = 0, nn = 0; double ts = 0, tn = 0;
  for (int p = 0; p < per; ++p)
    {
      std::vector<double> y (N, 0.0); std::map<std::string, int> a, b; std::vector<std::string> mb (Q);
      std::vector<double> t (Q);
      for (int q = 0; q < Q; ++q)
        {
          int const i0 = int ((0.8 + q * 1.5 + 0.4 * U (r)) * 12000); t[q] = i0 / 12000.0;
          double const f1 = 1500 + 60 * (U (r) - 0.5);
          for (int w = 0; w < (dbb > -90 ? 2 : 1); ++w)
            {
              std::string sent (37, ' '), m = nominativo (r) + " " + nominativo (r) + " " + locatore (r); m.resize (37, ' '); int tono[144];
              v823_tones_ (m.c_str (), tono, &sent[0], 37, 37); (w ? b : a)[trim (sent)] = q; if (w) mb[q] = trim (sent);
              double const A = sn * std::sqrt (2 * 2500.0 / 6000) * std::pow (10, (w ? dbb : da) / 20), f = f1 + (w ? 2 * dist * (U (r) - 0.5) : 0);
              int const s0 = int (U (r) * 864); double ph = 2 * M_PI * U (r); auto const g = canale (L, 12000, spread, r);
              for (int i = 0; i < L && i0 + i < N; ++i)
                {
                  ph += 2 * M_PI * (f + (tono[((s0 + i) / 6) % 144] ? 500 : -500)) / 12000;
                  y[i0 + i] += A * std::min (1.0, std::min (i + 1, L - i) / 24.0) * std::real (g[i] * std::polar (1.0, ph));
                }
            }
        }
      std::vector<short> x (N); for (int i = 0; i < N; ++i) x[i] = short (std::max (-32000.0, std::min (32000.0, y[i] + sn * G (r))));
      std::vector<short> z (7168, 0); leggi (z.data (), 100000 + p, 0, "K9AZZ       "); leggi (z.data (), 100000 + p, 0, "IC8TEM      ");
      std::set<std::string> oggi, extra;
      for (int k = 0; k + 7168 <= N; k += 3584)
        {
          std::string m2; double const h0 = ora (); auto const m = leggi (x.data () + k, 100000 + p, k / 12000.0f, "IC8TEM      ", &m2);
          double const h = 1000 * (ora () - h0); if (m.empty ()) {tn += h; ++nn; continue;}
          ts += h; ++riletti; oggi.insert (m); if (!m2.empty ()) extra.insert (m2);
        }
      for (int q = 0; q < Q; ++q)
        {
          ++ping; if (dbb < -90 || oggi.count (mb[q])) continue;
          int npts = N, nutc = 0, nrx = 1500, nd = 3, n = 0; float t0 = float (t[q] - 0.2), t1 = float (t[q] + ms / 1000 + 0.2); double const pc[5] {};
          std::string l (1600, ' '); int off = 0, su = 1; nbm_msk_set_under_ (&off);
          nbm_msk144_pick_ (x.data (), &npts, &t0, &t1, &nutc, &g_tol, &nrx, &nd, pc, "IC8TEM      ", "            ", ".", &l[0], &n, 12, 12, 1, 80);
          nbm_msk_set_under_ (&su);
          for (int i = 0; i < n; ++i) oggi.insert (trim (l.substr (i * 80 + 24, 37)));
        }
      for (auto const& s : oggi) if (a.count (s)) ++forteOggi; else if (b.count (s)) ++deboleOggi; else {++false0; std::printf ("falsa di oggi: %s\n", s.c_str ());}
      for (auto const& s : extra) if (oggi.count (s) || a.count (s)) continue; else if (b.count (s)) ++piu; else {++falseP; std::printf ("falsa in piu': %s\n", s.c_str ());}
    }
  std::printf ("TOGLI ms %g forte %g debole %g dist %g spread %g | ping %ld | oggi: forti %ld, deboli %ld, false %ld | togliendo: deboli in piu' %ld, false in piu' %ld | blocchi letti %ld, ms per blocco letto %.0f, non letto %.0f\n",
               ms, da, dbb, dist, spread, ping, forteOggi, deboleOggi, false0, piu, falseP, riletti, riletti ? ts / riletti : 0, nn ? tn / nn : 0);
  return 0;
}
