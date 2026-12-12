// SPDX-License-Identifier: GPL-3.0-or-later
// N2 per i modi MS: decodifica con DecoderMs di MSHV (LZ2HV) una serie di WAV e stampa ogni riga come
// «FILE<TAB>riga». Uso: nbm_ms_ndecode <modo MSHV> file1.wav file2.wav ...
// IC8TEM-Claude (10/12, voce 148, IC8TEM: «voglio prove di miglioramento del jt6m»): i WAV salvati da NBMODES sono a
// 12000 Hz: si riportano a 11025 Hz con lo stesso filtro di MshvEngine (prima andavano convertiti a mano).
// NBM_NORM=1 porta il rumore al livello fisso di nbm::jt6m (come NBMODES in JT6M). NBM_GAIN=<fattore> moltiplica i campioni (prova del livello). NBM_SDB=<dB> sceglie la soglia del segnale (G_MinSigdB, in MSHV «S dB» del modo), NBM_DFTOL=<Hz> la tolleranza.
#include "HvDecoderMs/decoderms.h"
#include "widgets/NbmJt6mLevel.hpp"
#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>
#include <QTimer>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace
{
  // come nbm::MshvEngine::resample12kTo11025 (sinc finestrato, taglio 5 kHz, 32 coefficienti per lato)
  std::vector<int> resample12kTo11025 (short const * x, int n)
  {
    double const ratio = 12000.0 / 11025.0, fc = 5000.0 / 12000.0;
    int const m = int (n / ratio), half = 32;
    std::vector<int> y (m);
    for (int k = 0; k < m; ++k)
      {
        double const t = k * ratio;
        int const c = int (t);
        double s = 0, w = 0;
        for (int i = c - half + 1; i <= c + half; ++i)
          {
            if (i < 0 || i >= n) continue;
            double const d = t - i;
            double const sinc = std::fabs (d) < 1e-9 ? 2 * fc : std::sin (2 * M_PI * fc * d) / (M_PI * d);
            double const win = 0.5 + 0.5 * std::cos (M_PI * d / half);
            s += x[i] * sinc * win;
            w += sinc * win;
          }
        y[k] = int (std::lround (w != 0 ? s / w : 0));
      }
    return y;
  }
}

int main (int argc, char ** argv)
{
  QCoreApplication app (argc, argv);
  if (argc < 3) return 2;
  auto * d = new DecoderMs {""};
  d->setMode (atoi (argv[1]));
  // IC8TEM-Claude (12/12, voce 370): NBM_MSKNB=0/1/2/3 (niente, azzera impulsi, LPC, limitatore con fase) e NBM_MSKZAP=1 nei WAV MSK144 (modo 0) e MSKMS (modo 12, stesso percorso in MSHV; revisione 12/12)
  if (std::getenv ("NBM_MSKNB") || std::getenv ("NBM_MSKZAP"))
    d->SetMskNoise (std::getenv ("NBM_MSKNB") ? atoi (std::getenv ("NBM_MSKNB")) : 0, std::getenv ("NBM_MSKZAP") != nullptr);
  if (std::getenv ("NBM_SDB"))
    d->SetDfSdb (atoi (std::getenv ("NBM_SDB")), std::getenv ("NBM_DFTOL") ? atoi (std::getenv ("NBM_DFTOL")) : 400);
  QString cur;
  QObject::connect (d, &DecoderMs::EmitDecodetText, [&] (QStringList l, bool, bool) {
      std::printf ("%s\t%s\n", cur.toLatin1 ().constData (), l.join (" | ").toLatin1 ().constData ());
      std::fflush (stdout);
    });
  for (int a = 2; a < argc; ++a)
    {
      QFile f {argv[a]};
      if (!f.open (QIODevice::ReadOnly)) continue;
      QByteArray const all = f.readAll ();
      if (all.size () < 44) continue;
      quint32 rate = 0;
      std::memcpy (&rate, all.constData () + 24, 4);
      QByteArray const b = all.mid (44);
      int const n = b.size () / 2;
      auto const * s = reinterpret_cast<short const *> (b.constData ());
      std::vector<int> raw;
      // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): si ricampiona solo nei modi che MSHV fa girare a 11025 Hz
      // (1..6, stessa regola di DecoderMs::setMode, decoderms.cpp ~815). Prima restava a 12000 Hz solo il modo 0, e i WAV
      // di MSKMS (12), FT8 (11), FT4 (13) e FT2 (18) arrivavano a 11025 Hz a un decoder a 12000: toni e velocita'
      // sbagliati dell'8,8%, nessuna riga (prove del limitatore della voce 370 in MSKMS false)
      int const mshvMode = atoi (argv[1]);
      if (rate == 12000 && mshvMode > 0 && mshvMode < 7) raw = resample12kTo11025 (s, n);
      else
        {
          raw.resize (n);
          for (int i = 0; i < n; ++i) raw[i] = s[i];
        }
      if (std::getenv ("NBM_GAIN"))   // prova del livello: i campioni moltiplicati per NBM_GAIN
        for (auto & v : raw) v = int (std::max (-1.0e9, std::min (1.0e9, v * atof (std::getenv ("NBM_GAIN")))));
      if (std::getenv ("NBM_NORM")) nbm::jt6m::normalize (raw);   // come MshvEngine in JT6M (voce 148)
      cur = QString::fromLocal8Bit (argv[a]);
      std::printf ("%s\t#\n", argv[a]);
      QEventLoop loop;
      auto c = QObject::connect (d, &DecoderMs::EmitDecode, &loop, [&] (bool busy, int) {if (!busy) QTimer::singleShot (50, &loop, &QEventLoop::quit);});   // fine decodifica
      QTimer::singleShot (0, [&] {d->SetDecode (raw.data (), int (raw.size ()), "120000", 0, 0, false, false, false);});
      QTimer::singleShot (5000, &loop, &QEventLoop::quit);
      loop.exec ();
      QObject::disconnect (c);
    }
  return 0;
}
