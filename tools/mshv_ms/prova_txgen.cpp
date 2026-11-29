// SPDX-License-Identifier: GPL-3.0-or-later
// Collaudo D5: generatori TX dei modi MS di MSHV -> DecoderMs. Per ogni modo genera l'onda,
// la porta a 11025 Hz (decimazione 4), aggiunge rumore (ping per JTMS/FSK, continuo per
// ISCAT/JT6M) e verifica che il messaggio venga decodificato. Uscita 0 = tutti i modi OK.
#include "nbm_ms_txgen.hpp"
#include "HvDecoderMs/decoderms.h"
#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <cstdio>
#include <random>

static bool roundTrip (int mode, char const * msg, bool cont)
{
  std::vector<float> w;
  bool const msk = mode == 12;                       // MSKMS: 48 kHz -> 12 kHz
  int const n = msk ? nbm_ms_txgen_48k (msg, mode, w) : nbm_ms_txgen (msg, mode, w);
  if (n < 30 * (msk ? 48000 : 44100)) return false;
  std::vector<int> raw (15 * (msk ? 12000 : 11025));
  std::mt19937 rng (1);
  std::normal_distribution<double> g (0, 300);
  for (size_t i = 0; i < raw.size (); i++)
    {
      double const s = (w[4*i] + w[4*i+1] + w[4*i+2] + w[4*i+3]) / 4;
      double const t = i / (msk ? 12000.0 : 11025.0);
      double const env = cont ? 1.0 : ((t > 4 && t < 4.6) || (t > 10 && t < 10.8) ? 1.0 : 0.0);
      raw[i] = int (g (rng) + env * 3000 * s);
    }
  auto * dp = new DecoderMs {""};   // sul heap: ~117 MB di buffer
  auto& d = *dp;
  d.setMode (mode);
  bool ok = false;
  QObject::connect (&d, &DecoderMs::EmitDecodetText, [&] (QStringList l, bool, bool) {
      std::printf ("  %s\n", l.join (" | ").toLatin1 ().constData ());
      if (l.join (" ").contains ("IC8TEM IK0XYZ")) ok = true;
    });
  QEventLoop loop;
  QTimer::singleShot (0, [&] {d.SetDecode (raw.data (), int (raw.size ()), "120000", 0, 0, false, false, false);});
  QTimer::singleShot (6000, &loop, &QEventLoop::quit);
  loop.exec ();
  delete dp;
  return ok;
}

int main (int argc, char ** argv)
{
  QCoreApplication app (argc, argv);
  struct {int id; char const * name; bool cont;} const modes[] {
    {12, "MSKMS", false}, {1, "JTMS", false}, {2, "FSK441", false}, {3, "FSK315", false},
    {4, "ISCAT-A", true}, {5, "ISCAT-B", true}, {6, "JT6M", true}};
  int bad = 0;
  for (auto const& m : modes)
    {
      bool const ok = roundTrip (m.id, "IC8TEM IK0XYZ 26", m.cont);
      std::printf ("%-8s %s\n", m.name, ok ? "OK" : "FALLITO");
      if (!ok) ++bad;
    }
  return bad;
}
