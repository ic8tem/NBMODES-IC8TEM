// SPDX-License-Identifier: GPL-3.0-or-later
// Voce 823, SOLO BANCO: pezzi comuni (rumore, segnale che svanisce, decodifica MSHV di un periodo).
// I membri privati di DecoderMs si leggono con un trucco del preprocessore: il decoder del programma non si tocca.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <QtCore>
#include <QtWidgets>
#define private public
#define protected public
#include "HvDecoderMs/decoderms.h"
#undef private
#undef protected
#undef I
#undef complex
using cplx = std::complex<double>;
inline double ora () {return std::chrono::duration<double> (std::chrono::steady_clock::now ().time_since_epoch ()).count ();}

// guadagno complesso del ping: spread = 0 fermo; altrimenti gaussiano complesso di larghezza spread Hz (evanescenza),
// con potenza media 1 dentro il ping
inline std::vector<cplx> canale (int n, double fs, double spread, std::mt19937 & r)
{
  std::vector<cplx> g (n, cplx (1, 0));
  if (spread <= 0) return g;
  std::normal_distribution<double> N (0, 1);
  std::uniform_real_distribution<double> U (0, 2 * M_PI);
  int const K = 24;
  std::vector<double> f (K), p (K);
  for (int k = 0; k < K; ++k) {f[k] = 0.5 * spread * N (r); p[k] = U (r);}   // spread = 2 sigma
  double pw = 0;
  for (int i = 0; i < n; ++i)
    {
      cplx s = 0;
      for (int k = 0; k < K; ++k) s += std::polar (1.0, 2 * M_PI * f[k] * i / fs + p[k]);
      g[i] = s; pw += std::norm (s);
    }
  double const a = std::sqrt (n / std::max (1e-9, pw));
  for (auto & v : g) v *= a;
  return g;
}

inline std::string nominativo (std::mt19937 & r)
{
  static char const * pre[] = {"IK", "IZ", "I", "DL", "DK", "OK", "OM", "HA", "SP", "S5", "YU", "F", "G", "PA", "ON", "OE", "LZ", "YO", "EA", "9A", "SM", "OZ"};
  std::string s = pre[r () % 22];
  s += char ('0' + r () % 10);
  int const n = 2 + r () % 2;
  for (int i = 0; i < n; ++i) s += "ABCDFGHIJKLMNOPQRSTUVWXY"[r () % 24];
  return s;
}
inline std::string locatore (std::mt19937 & r)
{
  std::string s;
  s += char ('A' + r () % 18); s += char ('A' + r () % 18); s += char ('0' + r () % 10); s += char ('0' + r () % 10);
  return s;
}

struct Riga {double t; int ms; int db; int df; std::string msg; std::string tipo;};
// un periodo intero nel decoder MS di MSHV, come MshvEngine
inline std::vector<Riga> mshvPeriodo (DecoderMs * d, std::vector<int> & raw)
{
  std::vector<Riga> out;
  QEventLoop loop;
  auto a = QObject::connect (d, &DecoderMs::EmitDecodetText, &loop, [&] (QStringList l, bool, bool) {
      out.push_back ({l.value (1).trimmed ().toDouble (), l.value (2).toInt (), l.value (3).toInt (), l.value (5).toInt (),
                      l.value (6).simplified ().toStdString (), l.value (8).trimmed ().toStdString ()});
    }, Qt::QueuedConnection);
  auto c = QObject::connect (d, &DecoderMs::EmitDecode, &loop, [&] (bool busy, int) {if (!busy) loop.quit ();}, Qt::QueuedConnection);
  QTimer::singleShot (0, &loop, [&] {d->SetDecode (raw.data (), int (raw.size ()), "120000", 0, 0, false, false, false);});
  QTimer::singleShot (60000, &loop, &QEventLoop::quit);
  loop.exec ();
  QCoreApplication::processEvents ();
  QObject::disconnect (a); QObject::disconnect (c);
  while (d->nbmThreadBusy ()) std::this_thread::sleep_for (std::chrono::milliseconds (1));
  return out;
}
inline std::vector<short> leggiWav (char const * path)
{
  FILE * f = std::fopen (path, "rb");
  if (!f) return {};
  std::vector<unsigned char> b;
  unsigned char buf[65536];
  size_t k;
  while ((k = std::fread (buf, 1, sizeof buf, f)) > 0) b.insert (b.end (), buf, buf + k);
  std::fclose (f);
  size_t pos = 12;
  while (pos + 8 <= b.size ())
    {
      unsigned len;
      std::memcpy (&len, &b[pos + 4], 4);
      if (!std::memcmp (&b[pos], "data", 4))
        {
          size_t const n = std::min<size_t> (len, b.size () - pos - 8) / 2;
          std::vector<short> x (n);
          std::memcpy (x.data (), &b[pos + 8], n * 2);
          return x;
        }
      pos += 8 + len + (len & 1);
    }
  return {};
}
