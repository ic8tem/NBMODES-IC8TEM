// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 823 seguito, SOLO BANCO: FSK441, righe in piu' dalle somme con la Bessel (ripetizioni nel ping = R, somma dei ping = S)
// con un controllo finale che scarta quelle dubbie. Le righe di oggi non si toccano mai: si puo' solo aggiungere.
// Scrive una riga per candidato, con le misure del controllo; le soglie si scelgono fuori (filtro.js).
// Uso: banco_fsk_filtro <ms> <dB> <n ping> <periodi> <seme> [modo] [spread Hz]
//   modo: 0 una stazione, 1 rovesciato, 2 due stazioni con messaggi diversi, 3 solo rumore, 4 la stazione cambia messaggio a meta'
#define main banco_fsk_main
#include "banco_fsk.cpp"
#undef main
#undef near
#undef far
#include "../../widgets/NbmFsk441N.cpp"   // voce 907: «oggi» comprende il secondo decoder (N), acceso di serie dalla voce 898
#include <windows.h>
static double cicli () {ULONG64 c = 0; QueryThreadCycleTime (GetCurrentThread (), &c); return double (c);}   // non conta l'attesa

static bool nominativoVero (std::string const & w)   // prefisso, cifra, 1-4 lettere, con /P o simili
{
  size_t const b = w.find ('/');
  std::string const s = w.substr (0, b);
  if (b != std::string::npos && (w.size () - b < 2 || w.size () - b > 4)) return false;
  if (s.size () < 3 || s.size () > 7) return false;
  size_t u = std::string::npos;
  for (size_t i = 0; i < s.size (); ++i) if (std::isdigit ((unsigned char) s[i])) u = i; else if (!std::isalpha ((unsigned char) s[i])) return false;
  if (u == std::string::npos || !u || u > 3 || s.size () - u - 1 < 1 || s.size () - u - 1 > 4) return false;
  bool l = false; for (size_t i = 0; i < u; ++i) l = l || std::isalpha ((unsigned char) s[i]);
  return l;
}
static bool rapporto (std::string w)
{
  if (w.size () == 3 && w[0] == 'R') w = w.substr (1);
  return w.size () == 2 && w[0] >= '2' && w[0] <= '5' && w[1] >= '6' && w[1] <= '9';
}
// il giro comincia da una parola e ha la forma di un messaggio IARU: testo senza spazi ai bordi, vuoto se non va
static std::string forma (std::string const & giro)
{
  size_t const n = giro.size ();
  for (size_t i = 0; i < n; ++i)
    {
      if (giro[i] == ' ' || giro[(i + n - 1) % n] != ' ') continue;
      std::string const t = giro.substr (i) + giro.substr (0, i);
      auto const w = acc::detail::tokens (t);
      std::string u; for (auto const & x : w) u += x + " ";
      if (u != t) continue;   // uno spazio solo fra le parole e uno in fondo
      u.pop_back ();
      if (w.size () == 1 && w[0] == "RRR") return u;
      if (w.size () == 2 && w[0] == "CQ" && nominativoVero (w[1])) return u;
      if (w.size () >= 2 && w.size () <= 3 && nominativoVero (w[0]) && nominativoVero (w[1]) && w[0] != w[1] && (w.size () == 2 || rapporto (w[2]))) return u;
    }
  return "";
}
struct Esame {double prove {0}, distacco {-99}; int finestra {0}, ping {0}, viste {0};};
static Esame esamina (std::vector<Ping const *> const & pp, std::string const & testo)
{
  std::string const g = testo + " ";
  int const P = int (g.size ());
  std::vector<std::vector<int>> idx (P);
  for (int k = 0; k < P; ++k) for (int c = 0; c < 48; ++c) if (acc::charset48 ()[c] == g[k]) idx[k].push_back (c);
  std::vector<std::array<double, 48>> S (P);
  for (auto & s : S) s.fill (0);
  std::vector<int> viste (P);
  std::vector<std::pair<int, int>> tratti;   // inizio nel giro, lunghezza
  Esame e;
  for (auto const * p : pp)
    {
      int const js = inizio (*p, 3) % 3, nc = (int (p->E.size ()) - js) / 3;
      std::vector<std::array<double, 48>> L (std::max (0, nc));
      for (int j = 0; j < nc; ++j)
        {
          for (int c = 0; c < 48; ++c) L[j][c] = p->l[3][js + 3 * j][c / 16] + p->l[3][js + 3 * j + 1][(c / 4) % 4] + p->l[3][js + 3 * j + 2][c % 4];
          double const z = lse (L[j].data (), 48) - std::log (48.0);
          for (auto & v : L[j]) v -= z;
        }
      double best = 0; int bo = 0, ba = 0, bz = -1;
      for (int o = 0; o < P; ++o)
        {
          double s = 0; int a = 0;
          for (int j = 0; j < nc; ++j)
            {
              if (s <= 0) {s = 0; a = j;}
              double m = -1e9; for (int c : idx[(j + o) % P]) m = std::max (m, L[j][c]);
              s += m;
              if (s > best) {best = s; bo = o; ba = a; bz = j;}
            }
        }
      if (bz < ba || best < 6) continue;
      ++e.ping; tratti.push_back ({(ba + bo) % P, bz - ba + 1});
      for (int j = ba; j <= bz; ++j) {int const k = (j + bo) % P; ++viste[k]; for (int c = 0; c < 48; ++c) S[k][c] += L[j][c];}
    }
  e.distacco = 1e9; e.viste = 99;
  for (int k = 0; k < P; ++k)
    {
      e.viste = std::min (e.viste, viste[k]);
      double a = -1e9, b = -1e9;
      for (int c = 0; c < 48; ++c) (acc::charset48 ()[c] == g[k] ? a : b) = std::max (acc::charset48 ()[c] == g[k] ? a : b, S[k][c]);
      e.distacco = std::min (e.distacco, viste[k] ? a - b : -99.0);
      if (viste[k] > 1) e.prove += lse (S[k].data (), 48) - std::log (48.0);
    }
  // finestra piu' lunga che, da ogni punto del giro, sta intera dentro un solo tratto: niente pezzi incollati a caso
  e.finestra = 99;
  for (int k = 0; k < P; ++k)
    {
      int m = 0;
      for (auto const & t : tratti) {int const d = (k - t.first + P) % P; m = std::max (m, t.second - d);}
      e.finestra = std::min (e.finestra, m);
    }
  return e;
}
int main (int argc, char ** argv)
{
  qputenv ("QT_QPA_PLATFORM", "offscreen");
  QCoreApplication app (argc, argv);
  auto * d = new DecoderMs {""};
  d->setMode (2); d->SetDfSdb (-1, 400);
  DecoderMs::nbm_fsk_partial = true; DecoderMs::nbm_fsk_min_width_ms = 20; DecoderMs::nbm_fsk_partial_max_s = 0.12; DecoderMs::nbm_fsk_accum = true;
  std::setvbuf (stdout, nullptr, _IONBF, 0);
  auto const arg = [&] (int i, double v) {return argc > i ? atof (argv[i]) : v;};
  double const ms = arg (1, 100), db = arg (2, 3); int const np = int (arg (3, 6)), per = int (arg (4, 10)), seme = int (arg (5, 1)), modo = int (arg (6, 0));
  double const spread = arg (7, 0), sn = 300, A = sn * std::sqrt (2 * 2500.0 / 5512.5) * std::pow (10, db / 20);
  int const N = 30 * 11025;
  std::mt19937 r (seme); std::normal_distribution<double> G (0, 1); std::uniform_real_distribution<double> U (0, 1);
  long righe = 0, giuste = 0, sbagliate = 0, stelleSb = 0, conMess = 0; double c0 = 0, c1 = 0;
  for (int p = 0; p < per; ++p)
    {
      std::vector<std::string> veri;
      std::vector<double> y (N, 0.0);
      auto const messaggio = [&] {auto const a = nominativo (r), b = nominativo (r); auto const li = lista (a, b); std::string m; do m = li[r () % 2 ? r () % 4 : r () % li.size ()]; while (m == "73" || (modo == 1 && m == "RRR")); return m;};
      veri.push_back (messaggio ()); if (modo == 2 || modo == 4) veri.push_back (messaggio ());
      double const f0 = 200 * (U (r) - 0.5), f1 = modo == 4 ? f0 : f0 + 300 * (U (r) - 0.5);
      if (modo != 3) for (int q = 0; q < np; ++q)
        {
          int const chi = modo == 2 ? q % 2 : modo == 4 ? q >= np / 2 : 0;
          metti (y, dit (d, veri[chi]), int ((2 + (q + 0.6 * U (r)) * 26.0 / np) * 11025), int (ms * 11.025), A, chi ? f1 : f0, spread, r);
        }
      std::vector<int> raw (N);
      for (int i = 0; i < N; ++i) raw[i] = int (std::max (-32000.0, std::min (32000.0, y[i] + sn * G (r))));
      if (modo == 1) std::reverse (raw.begin (), raw.end ());
      double const o0 = ora ();
      auto const rg = mshvPeriodo (d, raw);
      double const o1 = ora ();
      std::vector<std::string> shown; std::string tutte;
      std::vector<bool> letto (veri.size ());
      for (auto const & x : rg)
        {
          ++righe; if (x.tipo != "a") shown.push_back (x.msg);
          tutte += x.msg + "|"; bool ok = false;
          for (size_t i = 0; i < veri.size (); ++i) if (modo != 1 && completo (x.tipo == "a" ? x.msg + " " + x.msg : x.msg, acc::detail::tokens (veri[i]))) {letto[i] = true; ok = true;}
          if (ok) ++giuste; else {++sbagliate; stelleSb += x.tipo == "a";}
        }
      {
        std::vector<float> a (raw.begin (), raw.end ());
        std::vector<nbm::fsk441n::MainLine> mm;
        for (auto const & x : rg) if (x.tipo != "a") mm.push_back ({x.t, 100, nbm::fsk441n::kUnknownDf, x.msg});
        for (auto const & l : nbm::fsk441n::decode11025 (a.data (), int (a.size ())))
          {
            if (nbm::fsk441n::duplicateOf (l, mm)) continue;
            ++righe; tutte += l.text + "|"; bool ok = false;
            for (size_t i = 0; i < veri.size (); ++i) if (modo != 1 && completo (l.text, acc::detail::tokens (veri[i]))) {letto[i] = true; ok = true;}
            if (ok) ++giuste; else ++sbagliate;
          }
      }
      conMess += std::count (letto.begin (), letto.end (), true);
      double const o2 = ora ();
      auto F = d->nbm_fsk_frags_;
      std::vector<Ping> Q; for (auto const & f : F) Q.push_back (rileggi (d, f.t, f.ms));
      double const t0 = cicli ();
      for (auto & q : Q) if (!q.E.empty ()) metriche (q);
      std::map<std::string, std::pair<char, Esame>> cand;
      auto const metti1 = [&] (char tipo, std::string const & giro, std::vector<Ping const *> const & pp) {
          std::string const t = forma (giro);
          if (t.empty () || tutte.find (t) != std::string::npos) return;
          auto const e = esamina (pp, t);
          auto const i = cand.find (t);
          if (i == cand.end () || i->second.second.distacco < e.distacco) cand[t] = {tipo, e};
        };
      for (auto const & q : Q) if (!q.E.empty ()) for (int k = 2; k < 4; ++k) {std::string t; if (piega (q, k, t) > 4) metti1 ('R', t, {&q});}
      static bool const soloR = std::getenv ("SOLO_R");   // voce 907: solo dentro lo stesso ping, mai fra ping diversi
      for (int k = soloR ? 4 : 2; k < 4; ++k)
        {
          auto V = F;
          for (size_t v = 0; v < V.size (); ++v)
            {
              auto & f = V[v]; auto const & x = Q[v]; if (x.E.empty ()) {f.probs.clear (); continue;}
              int const js = inizio (x, 0); size_t const n = std::min (f.probs.size (), (x.E.size () - js) / 3); f.probs.clear ();
              for (size_t i = 0; i < n; ++i)
                {
                  Q4 e[3]; for (int q = 0; q < 3; ++q) {e[q] = x.l[k][3 * i + js + q]; double const z = lse (e[q].data (), 4); for (auto & w : e[q]) w = std::exp (w - z);}
                  f.probs.push_back (acc::charProbs (e[0].data (), e[1].data (), e[2].data ()));
                }
            }
          for (auto const & x : acc::accumulate (V, acc::Constraint {}, shown))
            {
              // un pezzo per ping (il piu' largo): i pezzi dello stesso ping leggono lo stesso audio e non sono prove in piu'
              std::vector<size_t> o; for (size_t i = 0; i < F.size (); ++i) if (!Q[i].E.empty () && std::fabs (F[i].df - x.df) <= 40) o.push_back (i);
              std::sort (o.begin (), o.end (), [&] (size_t a, size_t b) {return F[a].ms > F[b].ms;});
              std::vector<Ping const *> pp; std::vector<double> tt;
              for (size_t i : o) {bool v = true; for (double t : tt) v = v && std::fabs (t - F[i].t) > 0.5; if (v && pp.size () < 8) {pp.push_back (&Q[i]); tt.push_back (F[i].t);}}
              std::string g = x.text; if (int (g.size ()) < x.period) g += std::string (x.period - g.size (), ' ');
              metti1 ('S', g, pp);
            }
        }
      c1 += cicli () - t0;
      std::fprintf (stderr, "periodo %d: MSHV %.1f s, N %.1f s, somme %.1f s\n", p, o1 - o0, o2 - o1, ora () - o2);
      for (auto const & c : cand)
        {
          int v = -1; for (size_t i = 0; i < veri.size (); ++i) if (modo != 1 && modo != 3 && c.first == veri[i]) v = int (i);
          auto const & e = c.second.second;
          std::printf ("C %c %d %d %.2f %.2f %d %d %d per %d|%s|%s\n", c.second.first, v >= 0, v >= 0 && letto[v], e.prove, e.distacco, e.finestra, e.ping, e.viste, p, c.first.c_str (), veri[0].c_str ());
        }
    }
  std::printf ("FINE ms %g dB %g np %d modo %d spread %g periodi %d | righe oggi %ld giuste %ld sbagliate %ld (stelle %ld) messaggi letti %ld | cicli aggiunti a periodo %.0f\n", ms, db, np, modo, spread, per, righe, giuste, sbagliate, stelleSb, conMess, c1 / per);
  (void) c0;
  return 0;
}
