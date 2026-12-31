// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 823, SOLO BANCO: FSK441. Oggi = decoder FSK441 del programma (DecoderMs + somma dei ping, voce 150), coi valori di
// serie (soglia -1 dB, parziali accesi). Dai suoi stessi ping si riprendono le energie dei 4 toni e si provano:
//  T  testo del ping singolo: inizio del carattere («jsync») scelto con la Bessel o con le energie, e primo dit senza tono 4
//  P  piega: ripetizioni del messaggio dentro lo stesso ping          (regola attuale E/somma, energia, Bessel)
//  L  lista: messaggi IARU possibili fra me e il DX                   (toni contati, E/somma, energia, Bessel)
//  S  somma dei ping (stella) di oggi con le probabilita' della Bessel al posto di E/somma
// Uso: banco_fsk uno <ms> <dB> <periodi> <seme> [altrui 0/1] [rovescia 0/1] [spread Hz]
//      banco_fsk stella <ms> <dB> <n ping> <periodi> <seme> [rovescia]
#include "comune.hpp"
#include "widgets/NbmFsk441Accum.hpp"
namespace acc = nbm::fsk441acc;
using Q4 = std::array<double, 4>;
static double li0 (double x)
{
  if (x < 3.75) {double y = x / 3.75; y *= y; return std::log (1 + y * (3.5156229 + y * (3.0899424 + y * (1.2067492 + y * (0.2659732 + y * (0.0360768 + y * 0.0045813))))));}
  double const y = 3.75 / x;
  return x - 0.5 * std::log (x) + std::log (0.39894228 + y * (0.01328592 + y * (0.00225319 + y * (-0.00157565 + y * (0.00916281 + y * (-0.02057706 + y * (0.02635537 + y * (-0.01647633 + y * 0.00392377))))))));
}
static double lse (double const * v, int n) {double m = *std::max_element (v, v + n), s = 0; for (int i = 0; i < n; ++i) s += std::exp (v[i] - m); return m + std::log (s);}

struct Ping {std::vector<Q4> E, l[4]; std::string testo; double t; int ms;};   // l: 0 toni contati, 1 E/somma, 2 energia, 3 Bessel
static void metriche (Ping & p)
{
  int const n = int (p.E.size ());
  double mx = 0, al = 0;
  for (auto const & e : p.E) {double m = *std::max_element (e.begin (), e.end ()); mx += m; al += e[0] + e[1] + e[2] + e[3] - m;}
  double N0 = std::max (1e-30, al / (3.0 * n)), S = std::max (0.3 * N0, mx / n - N0);
  for (int k = 0; k < 4; ++k) p.l[k].assign (n, Q4 {});
  for (int it = 0; it < 8; ++it)
    {
      double sp = 0, sn = 0;
      for (int i = 0; i < n; ++i)
        {
          Q4 & l = p.l[3][i];
          for (int t = 0; t < 4; ++t) l[t] = li0 (2 * std::sqrt (S * p.E[i][t]) / N0);
          double const z = lse (l.data (), 4);
          for (int t = 0; t < 4; ++t) {double const q = std::exp (l[t] - z); sp += q * p.E[i][t]; sn += (1 - q) * p.E[i][t];}
        }
      N0 = std::max (1e-30, sn / (3.0 * n)); S = std::max (0.3 * N0, sp / n - N0);
    }
  double const g = std::min (S / N0, 8.0);
  for (int i = 0; i < n; ++i)
    {
      auto const & e = p.E[i];
      double const T = std::max (1e-30, e[0] + e[1] + e[2] + e[3]), m = *std::max_element (e.begin (), e.end ());
      for (int t = 0; t < 4; ++t)
        {
          p.l[0][i][t] = e[t] == m ? 1.0 : 0.0;
          p.l[1][i][t] = std::log (std::max (1e-6, e[t] / T));
          p.l[2][i][t] = g * e[t] / N0;
          p.l[3][i][t] = li0 (2 * std::sqrt (S * e[t]) / N0);
        }
      // pavimento: il 5% dei dit puo' essere solo rumore (bordi del ping), cosi' un dit sbagliato non pesa all'infinito
      for (int k = 2; k < 4; ++k)
        {
          double const z = lse (p.l[k][i].data (), 4);
          for (auto & v : p.l[k][i]) v = std::log (0.95 * std::exp (v - z) + 0.05 / 4);
        }
    }
}
// energie dei dit di un ping gia' trovato dal decoder: stessi passi di longx (detect, correzione di banda, sync)
static Ping rileggi (DecoderMs * d, double t, int ms)
{
  Ping p; p.t = t; p.ms = ms;
  double const dt = 1.0 / 11025, dtb = 221.0 / 11025;
  int k = 1;
  while (10 * int (100.0 * k * dtb) < ms) ++k;
  double const width = k * dtb;
  int jj = std::max (0, int ((t - 0.02) / dt));
  int const jjz = std::min (int ((width + 0.05) / dt + 1.0), d->s_static_dat_count + 1 - jj);
  double ps[128] {};
  int ml = 0;
  d->spec441 (d->static_dat0, jj, jjz, ps);
  p.testo = d->longx (d->static_dat0, jj, jjz, ps, d->G_DfTolerance, ml, 0.0, 2).toStdString ();
  static std::vector<double> y[4];
  int npts = std::min (11025, jjz);
  double const a[4] {d->a1_, d->a2_, d->a3_, d->a4_};
  for (int q = 0; q < 4; ++q)
    {
      y[q].assign (11100, 0.0);
      d->detect (d->static_dat0, jj, npts, (2 + q) * 441.0 + d->noffset_fsk441_dfx, y[q].data (), 2);
    }
  npts -= 25;
  for (int q = 0; q < 4; ++q) for (int i = 0; i < npts; ++i) y[q][i] *= a[q];
  int const jpk = d->sync (y[0].data (), y[1].data (), y[2].data (), y[3].data (), npts, 2);
  for (int i = 0; i < npts / 25; ++i) p.E.push_back ({y[0][jpk + i * 25], y[1][jpk + i * 25], y[2][jpk + i * 25], y[3][jpk + i * 25]});
  if (!p.E.empty ()) metriche (p);
  return p;
}
// inizio del carattere: 3, 1 o 2 come nel programma. come: 0 oggi (conta i toni 4), 1/2/3 con la metrica l[come]
static int inizio (Ping const & p, int come)
{
  double v[3] {};
  for (size_t i = 0; i < p.E.size (); ++i)
    {
      auto const & e = p.E[i];
      if (!come) {if (e[3] == *std::max_element (e.begin (), e.end ())) v[i % 3] -= 1;}
      else v[i % 3] += lse (p.l[come][i].data (), 3) - lse (p.l[come][i].data (), 4);
    }
  int const js[3] {3, 1, 2};
  double const m = std::max ({v[0], v[1], v[2]});
  int r = 3;
  for (int k = 0; k < 3; ++k) if (v[k] == m) r = js[k];
  return r;
}
static std::string testo (Ping const & p, int js, bool vincolo)
{
  std::string s;
  int const n = std::min (int (p.E.size () / 3), 46);
  for (int i = 0; i < n; ++i)
    {
      int const j = 3 * i + js;
      int c = 0;
      for (int q = 0; q < 3; ++q)
        {
          int b = 0;
          if (j + q < int (p.E.size ())) for (int t = 1; t < (vincolo && !q ? 3 : 4); ++t) if (p.E[j + q][t] >= p.E[j + q][b]) b = t;
          c = 4 * c + b;
        }
      s += c < 48 ? acc::charset48 ()[c] : ' ';
    }
  return s;
}
static bool completo (std::string const & t, std::vector<std::string> const & par)
{
  std::string const s = " " + t + " ";
  for (auto const & w : par) if (s.find (" " + w + " ") == std::string::npos) return false;
  return true;
}
static bool parola (std::string const & w)
{
  return acc::detail::looksLikeCall (w) || w == "RRR" || w == "73" || (w.size () == 2 && w[0] >= '2' && w[0] <= '5' && w[1] >= '6' && w[1] <= '9');
}
// piega: giro di P caratteri; punteggio = prove a favore di «si ripete» meno «caratteri indipendenti»
static double piega (Ping const & p, int come, std::string & out)
{
  int const js = inizio (p, come) % 3, nc = (int (p.E.size ()) - js) / 3;
  double best = 0;
  std::vector<std::array<double, 48>> L (std::max (0, nc));
  std::vector<double> z (L.size ());
  for (int j = 0; j < nc; ++j)
    {
      for (int c = 0; c < 48; ++c) L[j][c] = p.l[come][js + 3 * j][c / 16] + p.l[come][js + 3 * j + 1][(c / 4) % 4] + p.l[come][js + 3 * j + 2][c % 4];
      z[j] = lse (L[j].data (), 48) - std::log (48.0);
      for (auto & v : L[j]) v -= z[j];
    }
  for (int P = 4; P <= 28 && P + 3 <= nc; ++P)
    {
      double s = 0;
      std::string t;
      for (int k = 0; k < P; ++k)
        {
          std::array<double, 48> a {};
          for (int j = k; j < nc; j += P) for (int c = 0; c < 48; ++c) a[c] += L[j][c];
          s += lse (a.data (), 48) - std::log (48.0);
          t += acc::charset48 ()[std::max_element (a.begin (), a.end ()) - a.begin ()];
        }
      if (s > best * 1.03) {best = s; out = t;}
    }
  bool senso = false;
  if (!out.empty ()) for (auto const & w : acc::detail::cyclicTokens (out)) senso = senso || parola (w);
  return senso ? best : 0;
}
static std::vector<std::string> lista (std::string const & my, std::string const & his)
{
  std::vector<std::string> v {my + " " + his, "CQ " + his, "RRR", "73"}   /* Tx1-Tx6 di NbmFsk441Seq */;
  for (char a = '2'; a <= '5'; ++a) for (char b = '6'; b <= '9'; ++b)
    {std::string const r {a, b}; v.push_back (my + " " + his + " " + r); v.push_back (my + " " + his + " R" + r);}
  return v;
}
static std::vector<int> dit (DecoderMs * d, std::string m)
{
  m += ' ';
  std::vector<short> t (3 * m.size () + 8);
  d->abc441 (&m[0], int (m.size ()), t.data ());
  return std::vector<int> (t.begin (), t.begin () + 3 * m.size ());
}
struct Voto {double s {-1e9}, s2 {-1e9}; int m {-1};};   // s2 = migliore fra gli altri messaggi
static Voto cerca (Ping const & p, int come, std::vector<std::vector<int>> const & D)
{
  Voto v;
  int const n = int (p.E.size ());
  std::vector<Q4> l = p.l[come];
  for (auto & e : l) {double const z = come ? lse (e.data (), 4) - std::log (4.0) : 0.5; for (auto & x : e) x -= z;}
  for (size_t m = 0; m < D.size (); ++m)
    {
      int const P = int (D[m].size ());
      double b = -1e9;
      for (int o = 0; o < P; ++o)
        {
          double s = 0;   // tratto migliore: il ping puo' essere piu' corto della finestra
          for (int i = 0, k = o; i < n; ++i) {s = std::max (0.0, s) + l[i][D[m][k] - 1]; b = std::max (b, s); if (++k == P) k = 0;}
        }
      if (b > v.s) {v.s2 = v.s; v.s = b; v.m = int (m);} else v.s2 = std::max (v.s2, b);
    }
  return v;
}
static void metti (std::vector<double> & y, std::vector<int> const & D, int i0, int L, double A, double f0, double spread, std::mt19937 & r)
{
  std::uniform_real_distribution<double> U (0, 1);
  int const s0 = int (U (r) * D.size () * 25);
  double ph = 2 * M_PI * U (r);
  auto const g = canale (L, 11025, spread, r);
  for (int i = 0; i < L && i0 + i < int (y.size ()); ++i)
    {
      ph += 2 * M_PI * (441.0 * (1 + D[((s0 + i) / 25) % D.size ()]) + f0) / 11025;
      y[i0 + i] += A * std::min (1.0, std::min (i + 1, L - i) / 22.0) * std::real (g[i] * std::polar (1.0, ph));
    }
}
int main (int argc, char ** argv)
{
  qputenv ("QT_QPA_PLATFORM", "offscreen");
  QCoreApplication app (argc, argv);
  std::string const cosa = argc > 1 ? argv[1] : "";
  auto * d = new DecoderMs {""};
  d->setMode (2); d->SetDfSdb (-1, 400);
  DecoderMs::nbm_fsk_partial = true; DecoderMs::nbm_fsk_min_width_ms = 20; DecoderMs::nbm_fsk_partial_max_s = 0.12; DecoderMs::nbm_fsk_accum = true;
  std::normal_distribution<double> G (0, 1);
  std::uniform_real_distribution<double> U (0, 1);
  auto const arg = [&] (int i, double v) {return argc > i ? atof (argv[i]) : v;};
  int const N = 30 * 11025;
  double const sn = 300, marg = getenv ("MARG") ? atof (getenv ("MARG")) : 1.5;   // distacco dal secondo messaggio (toni contati: almeno 1)
  char const * nm[4] {"conta", "E/somma", "energia", "Bessel"};
  auto const rilevati = [&] {return d->nbm_fsk_frags_;};
  if (cosa == "uno")
    {
      double const ms = arg (2, 0), db = arg (3, 0);
      int const per = int (arg (4, 1)); std::mt19937 r (int (arg (5, 1)));
      bool const altrui = arg (6, 0) > 0, rov = arg (7, 0) > 0; double const spread = arg (8, 0);
      double const A = sn * std::sqrt (2 * 2500.0 / 5512.5) * std::pow (10, db / 20);
      std::vector<double> gp {3, 4, 5, 6, 8, 10, 12, 15, 20}, gl {8, 10, 12, 16, 20, 25, 30, 35, 45};
      double tm = 0;
      long ping = 0, trov = 0, oggi = 0, righe = 0, T[5] {}, uguali = 0, letti = 0, car[5] {}, ncar = 0;
      std::vector<std::vector<long>> Pg (4, std::vector<long> (9)), Pn = Pg, Pf = Pg, Lg = Pg, Ln = Pg, Lf = Pg;
      double tp[4] {}, tl[4] {}; long nw = 0;
      for (int p = 0; p < per; ++p)
        {
          std::string const my = nominativo (r), his = nominativo (r);
          auto const li = lista (my, his);
          std::vector<std::vector<int>> D; for (auto const & m : li) D.push_back (dit (d, m));
          std::vector<double> y (N, 0.0);
          struct V {double t; int m; std::vector<std::string> par; std::vector<int> dd;}; std::vector<V> veri;
          if (ms > 0) for (int q = 0; q < 12; ++q)
            {
              V v; do v.m = int (r () % li.size ()); while (rov && v.m == 2);   // RRR al rovescio e' ancora RRR (R = toni 2 0 2)
              std::string m = li[v.m];
              if (altrui) {m = nominativo (r) + " " + nominativo (r); if (r () % 2) m += " 26";}
              v.par = acc::detail::tokens (m); v.dd = dit (d, m);
              v.t = 1.5 + q * 2.3 + U (r);
              metti (y, v.dd, int (v.t * 11025), int (ms * 11.025), A, 200 * (U (r) - 0.5), spread, r);
              veri.push_back (v);
            }
          std::vector<int> raw (N);
          for (int i = 0; i < N; ++i) raw[i] = int (std::max (-32000.0, std::min (32000.0, y[i] + sn * G (r))));
          if (rov) {std::reverse (raw.begin (), raw.end ()); veri.clear ();}
          auto const rg = mshvPeriodo (d, raw);
          for (auto const & x : rg) righe += x.tipo != "a";
          ping += veri.size ();
          std::vector<Ping> P; for (auto const & f : rilevati ()) {P.push_back (rileggi (d, f.t, f.ms)); double const t0 = ora (); if (!P.back ().E.empty ()) metriche (P.back ()); tm += ora () - t0;}
          std::vector<bool> preso (P.size ());
          auto const prova = [&] (Ping const & x, V const * v, bool gia) {
              ++nw;
              for (int k = 1; k < 4; ++k)
                {
                  std::string t; double t0 = ora (); double const s = piega (x, k, t); tp[k] += ora () - t0;
                  bool const ok = v && completo (t + t + t, v->par);
                  for (int g = 0; g < 9; ++g) if (s >= gp[g]) {if (ok) {++Pg[k][g]; if (!gia) ++Pn[k][g];} else ++Pf[k][g];}
                }
              for (int k = 0; k < 4; ++k)
                {
                  double t0 = ora (); auto const vo = cerca (x, k, D); tl[k] += ora () - t0;
                  bool const ok = v && !altrui && vo.m == v->m;
                  for (int g = 0; g < 9; ++g) if (vo.s >= gl[g] && vo.s - vo.s2 >= (k ? marg : 1.0)) {if (ok) {++Lg[k][g]; if (!gia) ++Ln[k][g];} else {++Lf[k][g]; if (k == 3 && g == 7) std::fprintf (stderr, "lista, falsa a >35: %s (vero: %s)\n", li[vo.m].c_str (), v ? v->par.back ().c_str () : "-");}}
                }
            };
          for (auto const & v : veri)
            {
              bool gia = false;
              for (auto const & x : rg) if (x.tipo != "a" && x.t > v.t - 0.15 && x.t < v.t + ms / 1000 + 0.1 && completo (x.msg, v.par)) gia = true;
              oggi += gia;
              int b = -1;
              for (size_t i = 0; i < P.size (); ++i) if (!preso[i] && P[i].t > v.t - 0.12 && P[i].t < v.t + ms / 1000 + 0.05 && (b < 0 || P[i].ms > P[b].ms)) b = int (i);
              for (size_t i = 0; i < P.size (); ++i) if (P[i].t > v.t - 0.12 && P[i].t < v.t + ms / 1000 + 0.05) preso[i] = true;
              if (b < 0) continue;
              ++trov;
              Ping const & x = P[b];
              std::string const tt[5] {testo (x, inizio (x, 0), false), testo (x, inizio (x, 1), false), testo (x, inizio (x, 3), false), testo (x, inizio (x, 1), true), testo (x, inizio (x, 3), true)};
              ++letti; uguali += d->RemBegEndWSpaces (d->RemWSpacesInside (QString::fromStdString (tt[0]))).toStdString () == x.testo;
              for (int k = 0; k < 5; ++k)
                {
                  T[k] += completo (tt[k], v.par);
                  int const P3 = int (v.dd.size ()) / 3; int mg = 0;
                  std::string giro; for (int j = 0; j < P3; ++j) {int const c = 16 * (v.dd[3*j] - 1) + 4 * (v.dd[3*j+1] - 1) + v.dd[3*j+2] - 1; giro += acc::charset48 ()[c];}
                  for (int o = 0; o < P3; ++o) {int u = 0; for (size_t j = 0; j < tt[k].size (); ++j) u += tt[k][j] == giro[(j + o) % P3]; mg = std::max (mg, u);}
                  car[k] += mg;
                }
              ncar += tt[0].size ();
              prova (x, &v, gia);
            }
          for (size_t i = 0; i < P.size (); ++i) if (!preso[i]) prova (P[i], nullptr, false);
        }
      std::printf ("UNO ms %g dB %g spread %g altrui %d rov %d | ping %ld trovati %ld, oggi completi %ld, righe %ld | testo uguale al programma %ld/%ld | pezzi provati %ld\n", ms, db, spread, altrui, rov, ping, trov, oggi, righe, uguali, letti, nw);
 std::printf ("  calcolo delle metriche %.0f us a ping\n", 1e6 * tm / std::max (1L, nw));
      std::printf ("  T completi: oggi %ld, E/somma %ld, Bessel %ld, E/somma+vincolo %ld, Bessel+vincolo %ld | caratteri giusti %% %.1f %.1f %.1f %.1f %.1f\n", T[0], T[1], T[2], T[3], T[4],
                   100.0 * car[0] / std::max (1L, ncar), 100.0 * car[1] / std::max (1L, ncar), 100.0 * car[2] / std::max (1L, ncar), 100.0 * car[3] / std::max (1L, ncar), 100.0 * car[4] / std::max (1L, ncar));
      for (int k = 1; k < 4; ++k) {std::printf ("  P %-8s", nm[k]); for (int g = 0; g < 9; ++g) std::printf (" >%g:%ld/+%ld/f%ld", gp[g], Pg[k][g], Pn[k][g], Pf[k][g]); std::printf ("  %.0f us\n", 1e6 * tp[k] / std::max (1L, nw));}
      for (int k = 0; k < 4; ++k) {std::printf ("  L %-8s", nm[k]); for (int g = 0; g < 9; ++g) std::printf (" >%g:%ld/+%ld/f%ld", gl[g], Lg[k][g], Ln[k][g], Lf[k][g]); std::printf ("  %.0f us\n", 1e6 * tl[k] / std::max (1L, nw));}
      return 0;
    }
  if (cosa == "stella")
    {
      double const ms = arg (2, 0), db = arg (3, 0); int const np = int (arg (4, 3)), per = int (arg (5, 1)); std::mt19937 r (int (arg (6, 1))); bool const rov = arg (7, 0) > 0;
      double const A = sn * std::sqrt (2 * 2500.0 / 5512.5) * std::pow (10, db / 20);
      double const soglie[8] {0.25, 0.35, 0.45, 0.55, 0.60, 0.65, 0.70, 0.80};
      long oggi1 = 0, stelle = 0, stok = 0, g[3][8] {}, nu[3][8] {}, sb[3][8] {}, fr = 0;
      for (int p = 0; p < per; ++p)
        {
          std::string const my = nominativo (r), his = nominativo (r); auto const li = lista (my, his);
          std::string const m = li[r () % li.size ()]; auto const par = acc::detail::tokens (m); auto const D = dit (d, m);
          std::vector<double> y (N, 0.0); double const f0 = 200 * (U (r) - 0.5);
          for (int q = 0; q < np; ++q) metti (y, D, int ((2 + (q + 0.6 * U (r)) * 26.0 / np) * 11025), int (ms * 11.025), A, f0, 0, r);
          std::vector<int> raw (N);
          for (int i = 0; i < N; ++i) raw[i] = int (std::max (-32000.0, std::min (32000.0, y[i] + sn * G (r))));
          if (rov) std::reverse (raw.begin (), raw.end ());
          auto const rg = mshvPeriodo (d, raw);
          std::vector<std::string> shown; bool gia = false;
          for (auto const & x : rg) if (x.tipo == "a") {++stelle; stok += !rov && completo (x.msg + " " + x.msg, par);} else {shown.push_back (x.msg); gia = gia || (!rov && completo (x.msg, par));}
          oggi1 += gia;
          auto F = rilevati (); fr += F.size (); std::vector<acc::Fragment> V[3] {F, F, F};
          bool okOggi = false;
          for (int k = 1; k < 3; ++k) for (auto & f : V[k])
            {
              auto const x = rileggi (d, f.t, f.ms); int const js = inizio (x, 0); size_t const n = f.probs.size (); f.probs.clear ();
              for (size_t i = 0; i < n; ++i)
                {
                  Q4 e[3]; for (int q = 0; q < 3; ++q) {e[q] = x.l[k + 1][3 * i + js + q]; double const z = lse (e[q].data (), 4); for (auto & v : e[q]) v = std::exp (v - z);}
                  f.probs.push_back (acc::charProbs (e[0].data (), e[1].data (), e[2].data ()));
                }
            }
          for (int k = 0; k < 3; ++k) for (int s = 0; s < 8; ++s)
            {
              acc::Params pr; pr.meanConfMin = soglie[s];
              bool ok = false;
              for (auto const & x : acc::accumulate (V[k], acc::Constraint {}, shown, pr)) if (!rov && completo (x.text + " " + x.text, par)) ok = true; else ++sb[k][s];
              g[k][s] += ok; if (!k && !s) okOggi = ok;   // 0,25 = soglia del programma
              nu[k][s] += ok && !gia && !okOggi;   // in piu' rispetto a ping singoli e stelle di oggi
            }
        }
      std::printf ("STELLA ms %g dB %g ping %d periodi %d rov %d | completi da ping singolo %ld, stelle del programma %ld (complete %ld), pezzi %ld\n", ms, db, np, per, rov, oggi1, stelle, stok, fr);
      for (int k = 0; k < 3; ++k) {std::printf ("  S %-8s", !k ? "oggi" : k == 1 ? "energia" : "Bessel"); for (int s = 0; s < 8; ++s) std::printf (" %.2f:%ld/+%ld/f%ld", soglie[s], g[k][s], nu[k][s], sb[k][s]); std::printf ("\n");}
      return 0;
    }
  return 2;
}
