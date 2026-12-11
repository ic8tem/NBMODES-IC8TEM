// SPDX-License-Identifier: GPL-3.0-or-later
// Collaudo D5: generatori TX dei modi MS di MSHV -> DecoderMs. Per ogni modo genera l'onda,
// la porta a 11025 Hz (decimazione 4), aggiunge rumore (ping per JTMS/FSK, continuo per
// ISCAT/JT6M) e verifica che il messaggio venga decodificato. Uscita 0 = tutti i modi OK.
#include "nbm_ms_txgen.hpp"
#include "HvDecoderMs/decoderms.h"
#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>

static bool roundTrip (int mode, char const * msg, bool cont, char const * expect)
{
  std::vector<float> w;
  bool const msk = mode == 12;                       // MSKMS: 48 kHz -> 12 kHz
  int const n = msk ? nbm_ms_txgen_48k (msg, mode, w) : nbm_ms_txgen (msg, mode, w);
  if (n < 30 * (msk ? 48000 : 44100)) return false;
  std::vector<int> raw (15 * (msk ? 12000 : 11025));
  // voce 148: NBM_AMP (ampiezza del segnale, 3000), NBM_GAIN (guadagno di tutto l'audio, 1), NBM_SEED (1)
  double const amp = std::getenv ("NBM_AMP") ? std::atof (std::getenv ("NBM_AMP")) : 3000.0;
  double const gain = std::getenv ("NBM_GAIN") ? std::atof (std::getenv ("NBM_GAIN")) : 1.0;
  std::mt19937 rng (std::getenv ("NBM_SEED") ? unsigned (std::atoi (std::getenv ("NBM_SEED"))) : 1u);
  std::normal_distribution<double> g (0, 300);
  for (size_t i = 0; i < raw.size (); i++)
    {
      double const s = (w[4*i] + w[4*i+1] + w[4*i+2] + w[4*i+3]) / 4;
      double const t = i / (msk ? 12000.0 : 11025.0);
      double const env = cont ? 1.0 : ((t > 4 && t < 4.6) || (t > 10 && t < 10.8) ? 1.0 : 0.0);
      raw[i] = int (gain * (g (rng) + env * amp * s));
    }
  // voce 148: NBM_WAV=<file> salva anche l'audio di prova (16 bit mono, 12000 o 11025 Hz) per la prova a vista
  if (char const * wf = std::getenv ("NBM_WAV"))
    if (FILE * f = std::fopen (wf, "wb"))
      {
        unsigned const rate = msk ? 12000u : 11025u, bytes = unsigned (raw.size () * 2);
        auto u32 = [&] (unsigned v) {std::fwrite (&v, 4, 1, f);};
        auto u16 = [&] (unsigned short v) {std::fwrite (&v, 2, 1, f);};
        std::fwrite ("RIFF", 1, 4, f); u32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (1);
        u32 (rate); u32 (rate * 2); u16 (2); u16 (16); std::fwrite ("data", 1, 4, f); u32 (bytes);
        for (int v : raw) {short const x = short (std::max (-32767, std::min (32767, v))); std::fwrite (&x, 2, 1, f);}
        std::fclose (f);
      }
  auto * dp = new DecoderMs {""};   // sul heap: ~117 MB di buffer
  auto& d = *dp;
  d.setMode (mode);
  bool ok = false;
  QObject::connect (&d, &DecoderMs::EmitDecodetText, [&] (QStringList l, bool, bool) {
      std::printf ("  %s\n", l.join (" | ").toLatin1 ().constData ());
      if (l.join (" ").contains (QString::fromLatin1 (expect))) ok = true;
    });
  QEventLoop loop;
  QTimer::singleShot (0, [&] {d.SetDecode (raw.data (), int (raw.size ()), "120000", 0, 0, false, false, false);});
  QTimer::singleShot (6000, &loop, &QEventLoop::quit);
  loop.exec ();
  delete dp;
  return ok;
}

// IC8TEM-Claude (10/12, voce 148, IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»): con argomenti
// prova i messaggi dati (uso: nbm_ms_txgen_prova [<id modo> "<messaggio>" "<testo atteso>"]...); senza, il collaudo D5
int main (int argc, char ** argv)
{
  QCoreApplication app (argc, argv);
  int bad = 0;
  if (argc >= 4)
    {
      for (int a = 1; a + 2 < argc; a += 3)
        {
          int const id = atoi (argv[a]);
          bool const ok = roundTrip (id, argv[a + 1], id == 4 || id == 5 || id == 6, argv[a + 2]);
          std::printf ("modo %d \"%s\" -> %s\n", id, argv[a + 1], ok ? "OK" : "FALLITO");
          if (!ok) ++bad;
        }
      return bad;
    }
  struct {int id; char const * name; bool cont;} const modes[] {
    {12, "MSKMS", false}, {1, "JTMS", false}, {2, "FSK441", false}, {3, "FSK315", false},
    {4, "ISCAT-A", true}, {5, "ISCAT-B", true}, {6, "JT6M", true}};
  for (auto const& m : modes)
    {
      bool const ok = roundTrip (m.id, "IC8TEM IK0XYZ 26", m.cont, "IC8TEM IK0XYZ");
      std::printf ("%-8s %s\n", m.name, ok ? "OK" : "FALLITO");
      if (!ok) ++bad;
    }
  return bad;
}
