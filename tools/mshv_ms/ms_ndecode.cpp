// SPDX-License-Identifier: GPL-3.0-or-later
// N2 per i modi MS: decodifica con DecoderMs di MSHV (LZ2HV) una serie di WAV a 11025 Hz e stampa
// ogni riga come «FILE<TAB>riga». Uso: nbm_ms_ndecode <modo MSHV> file1.wav file2.wav ...
#include "HvDecoderMs/decoderms.h"
#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>
#include <QTimer>
#include <cstdio>
#include <vector>

int main (int argc, char ** argv)
{
  QCoreApplication app (argc, argv);
  if (argc < 3) return 2;
  auto * d = new DecoderMs {""};
  d->setMode (atoi (argv[1]));
  QString cur;
  QObject::connect (d, &DecoderMs::EmitDecodetText, [&] (QStringList l, bool, bool) {
      std::printf ("%s\t%s\n", cur.toLatin1 ().constData (), l.join (" | ").toLatin1 ().constData ());
      std::fflush (stdout);
    });
  for (int a = 2; a < argc; ++a)
    {
      QFile f {argv[a]};
      if (!f.open (QIODevice::ReadOnly)) continue;
      QByteArray const b = f.readAll ().mid (44);
      int const n = b.size () / 2;
      std::vector<int> raw (n);
      auto const * s = reinterpret_cast<short const *> (b.constData ());
      for (int i = 0; i < n; ++i) raw[i] = s[i];
      cur = QString::fromLocal8Bit (argv[a]);
      std::printf ("%s\t#\n", argv[a]);
      QEventLoop loop;
      auto c = QObject::connect (d, &DecoderMs::EmitDecode, &loop, [&] (bool busy, int) {if (!busy) QTimer::singleShot (50, &loop, &QEventLoop::quit);});   // fine decodifica
      QTimer::singleShot (0, [&] {d->SetDecode (raw.data (), n, "120000", 0, 0, false, false, false);});
      QTimer::singleShot (5000, &loop, &QEventLoop::quit);
      loop.exec ();
      QObject::disconnect (c);
    }
  return 0;
}
