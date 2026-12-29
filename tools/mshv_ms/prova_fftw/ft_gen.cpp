// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 809, prova della FFTW con NEON sui Mac): periodi FT8 e FT4 finti, affollati e con messaggi noti,
// per contare le decodifiche di MSHV su GitHub, dove le registrazioni vere non vanno. Nominativi a caso.
// Uso: ft_gen <ft8|ft4> <quanti> <cartella>   ->  <modo>_NNN.wav (12000 Hz) e <modo>_messaggi.txt (file<TAB>messaggio)
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>
#include "HvMsPlayer/libsound/HvGenFt4/gen_ft4.h"
#include "HvMsPlayer/libsound/HvGenFt8/gen_ft8.h"

namespace
{
  double const pi = 3.14159265358979323846;

  // solo mt19937, senza le distribuzioni di std: danno numeri diversi da un sistema all'altro
  struct Random
  {
    explicit Random (unsigned seed): r (seed) {}
    double u (double a, double b) {return a + (b - a) * (r () / 4294967296.0);}
    int n (int k) {return int (u (0, k));}
    double gauss () {return std::sqrt (-2 * std::log (u (1e-9, 1))) * std::cos (2 * pi * u (0, 1));}
    std::mt19937 r;
  };

  QString call (Random& r)
  {
    static char const * const prefix[] {"IK", "DL", "F", "G", "EA", "SP", "UA", "K", "W", "JA", "OK", "PA", "LZ", "YO", "VK"};
    QString s {prefix[r.n (15)]};
    s += QChar ('0' + r.n (10));
    for (int i = 0, k = 2 + r.n (2); i < k; ++i) s += QChar ('A' + r.n (26));
    return s;
  }

  QString message (Random& r)
  {
    QString const a = call (r), b = call (r);
    QString const grid = QString {} + QChar ('A' + r.n (18)) + QChar ('A' + r.n (18)) + QChar ('0' + r.n (10)) + QChar ('0' + r.n (10));
    QString const db = QString::asprintf ("%+03d", r.n (35) - 24);
    switch (r.n (5))
      {
      case 0: return "CQ " + a + ' ' + grid;
      case 1: return a + ' ' + b + ' ' + grid;
      case 2: return a + ' ' + b + ' ' + db;
      case 3: return a + ' ' + b + " R" + db;
      default: return a + ' ' + b + " RR73";
      }
  }

  template <typename Gen> void tones (Gen& g, QString const& text, int * t)
  {
    bool c77[140] {};
    int i3 = -1;
    g.pack77 (text, i3, -1, c77);
    g.make_c77_i4tone (c77, t);
  }

  // GFSK di FT8 (BT 2) e FT4 (BT 1): frequenza lisciata su tre simboli
  void add (std::vector<double>& x, int const * tone, int nsym, int nsps, double bt, double f0, double t0, double amp)
  {
    double const c = pi * std::sqrt (2 / std::log (2.0)) * bt;
    std::vector<double> pulse (3 * nsps), f ((nsym + 2) * nsps, 0.);
    for (int i = 0; i < 3 * nsps; ++i)
      {
        double const t = double (i) / nsps - 1.5;
        pulse[i] = 0.5 * (std::erf (c * (t + 0.5)) - std::erf (c * (t - 0.5)));
      }
    for (int s = 0; s < nsym; ++s) for (int i = 0; i < 3 * nsps; ++i) f[s * nsps + i] += tone[s] * pulse[i];
    int const start = int (t0 * 12000);
    double phase = 0;
    for (int i = 0; i < nsym * nsps; ++i)
      {
        phase += 2 * pi * (f0 / 12000 + f[i + nsps] / nsps);
        int const k = start + i;
        if (k >= 0 && k < int (x.size ())) x[k] += amp * std::sin (phase);
      }
  }

  bool writeWav (std::string const& path, std::vector<double> const& x)
  {
    std::FILE * f = std::fopen (path.c_str (), "wb");
    if (!f) return false;
    uint32_t const bytes = uint32_t (x.size () * 2);
    uint32_t const h[] {0x46464952u, 36 + bytes, 0x45564157u, 0x20746d66u, 16, 0x00010001u, 12000, 24000, 0x00100002u, 0x61746164u, bytes};
    std::fwrite (h, 4, 11, f);
    for (double v : x)
      {
        int16_t const s = int16_t (std::lround (std::max (-32767., std::min (32767., v))));
        std::fwrite (&s, 2, 1, f);
      }
    return !std::fclose (f);
  }
}

int main (int argc, char ** argv)
{
  std::string const mode = argc > 3 ? argv[1] : "";
  if (mode != "ft8" && mode != "ft4") {std::fprintf (stderr, "uso: ft_gen <ft8|ft4> <quanti> <cartella>\n"); return 2;}
  bool const ft4 = mode == "ft4";
  std::string const dir = std::string {argv[3]} + '/';
  std::FILE * list = std::fopen ((dir + mode + "_messaggi.txt").c_str (), "wb");
  if (!list) return 1;
  auto * g8 = new GenFt8 {true};
  auto * g4 = new GenFt4 {true};
  double const noise = 300;
  for (int n = 1; n <= std::atoi (argv[2]); ++n)
    {
      Random r (unsigned (n + (ft4 ? 5000 : 0)));
      std::vector<double> x (ft4 ? 90000 : 180000);
      for (auto& v : x) v = noise * r.gauss ();
      char name[40];
      std::snprintf (name, sizeof name, "%s_%03d.wav", mode.c_str (), n);
      for (int k = 0, many = ft4 ? 16 : 30; k < many; ++k)
        {
          QString const text = message (r);
          int t[140] {};
          if (ft4) tones (*g4, text, t); else tones (*g8, text, t);
          // SNR in 2500 Hz: molti segnali al limite, dove un'ultima cifra diversa puo' contare
          double const snr = ft4 ? r.u (-20, 5) : r.u (-24, 5);
          double const amp = noise * std::sqrt (2 * 2500. / 6000. * std::pow (10., snr / 10));
          double const f0 = r.u (250, 2950), t0 = 0.5 + r.u (-0.3, 0.8);
          if (ft4) add (x, t, 103, 576, 1., f0, t0, amp); else add (x, t, 79, 1920, 2., f0, t0, amp);
          std::fprintf (list, "%s\t%s\n", name, text.toLatin1 ().constData ());
        }
      if (!writeWav (dir + name, x)) return 1;
    }
  return std::fclose (list) ? 1 : 0;
}
