// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 462, IC8TEM: «valutare nuove ottimizzazioni cpu gpu ram»): banco offline della fase
// tardiva FT8 di MSHV (DecoderMs, modo 11), come nbm::MshvEngine nell'app: sotto-decoder pigri, un periodo intero
// a 12000 Hz per file. Serve a confrontare le righe prima e dopo un cambio del decoder (devono essere identiche) e a
// misurare tempo e page fault per periodo.
// Uso: nbm_ft8_late_bench [--ft4] file1.wav file2.wav ...   (--ft4: voce 809, modo 13)
// Righe: L<TAB>file<TAB>colonne di MSHV separate da |
//        T<TAB>file<TAB>ms del periodo<TAB>page fault del periodo
//        S<TAB>periodi<TAB>righe<TAB>ms in tutto<TAB>page fault in tutto<TAB>picco del working set (MB)
#include "HvDecoderMs/decoderms.h"
#undef I
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QThread>
#include <QTimer>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>   // voce 809: anche sul Mac
#endif

namespace
{
  std::vector<short> readWav (char const * path)
  {
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return {};
    QByteArray const b = f.readAll ();
    int pos = 12;
    while (pos + 8 <= b.size ())
      {
        quint32 len;
        std::memcpy (&len, b.constData () + pos + 4, 4);
        if (b.mid (pos, 4) == "data")
          {
            int const n = int (std::min<qint64> (len, b.size () - pos - 8) / 2);
            std::vector<short> x (n);
            std::memcpy (x.data (), b.constData () + pos + 8, size_t (n) * 2);
            return x;
          }
        if (len > quint32 (b.size ())) break;
        pos += 8 + int (len) + int (len & 1);
      }
    return {};
  }

  struct Mem {qint64 faults {0}; double peakMB {0};};
  Mem mem ()
  {
    Mem m;
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS c {};
    if (GetProcessMemoryInfo (GetCurrentProcess (), &c, sizeof c))
      {
        m.faults = c.PageFaultCount;
        m.peakMB = c.PeakWorkingSetSize / 1048576.0;
      }
#else
    struct rusage u {};
    if (!getrusage (RUSAGE_SELF, &u))
      {
        m.faults = u.ru_minflt + u.ru_majflt;
#ifdef __APPLE__
        m.peakMB = u.ru_maxrss / 1048576.0;   // byte sul Mac, kB su Linux
#else
        m.peakMB = u.ru_maxrss / 1024.0;
#endif
      }
#endif
    return m;
  }
}

int main (int argc, char ** argv)
{
  QCoreApplication app (argc, argv);
  bool const ft4 = argc > 1 && !std::strcmp (argv[1], "--ft4");
  if (argc < 2 + ft4) {std::fprintf (stderr, "uso: nbm_ft8_late_bench [--ft4] file.wav ...\n"); return 2;}
  DecoderMs::nbm_lazy_subdecoders = true;   // come nbm::MshvEngine::ensure
  auto * d = new DecoderMs {""};
  d->setMode (ft4 ? 13 : 11);   // FT4 o FT8 di MSHV, come MshvEngine::setMode
  QStringList lines;
  QObject::connect (d, &DecoderMs::EmitDecodetText, &app, [&] (QStringList l, bool, bool) {
      if (l.size () < 5 || l.value (4).trimmed ().isEmpty ()) return;
      for (auto& s : l) s = s.trimmed ();
      lines << l.join ('|');
    }, Qt::QueuedConnection);
  int periods = 0, total = 0;
  qint64 msAll = 0, pfAll = 0;
  for (int a = 1 + ft4; a < argc; ++a)
    {
      auto x = readWav (argv[a]);
      if (x.size () < size_t (12000 * (ft4 ? 4 : 6))) continue;
      std::vector<int> raw (x.begin (), x.end ());
      lines.clear ();
      QString const utc = QString::asprintf ("%06d", 120000 + a * 15);   // un periodo diverso per file
      auto const m0 = mem ();
      QElapsedTimer t;
      t.start ();
      QEventLoop loop;
      auto c = QObject::connect (d, &DecoderMs::EmitDecode, &loop, [&] (bool busy, int) {if (!busy) loop.quit ();},
                                 Qt::QueuedConnection);
      QTimer::singleShot (0, &loop, [&] {d->SetDecode (raw.data (), int (raw.size ()), utc, 0, 0, false, false, false);});
      QTimer::singleShot (60000, &loop, &QEventLoop::quit);
      loop.exec ();
      QObject::disconnect (c);
      // le righe FT8 fanno due passi in coda (sotto-decoder -> DecoderMs -> qui), come in MshvEngine
      for (int k = 0; k < 3; ++k) QCoreApplication::processEvents ();
      while (d->nbmThreadBusy ()) QThread::msleep (5);
      for (int k = 0; k < 3; ++k) QCoreApplication::processEvents ();
      qint64 const ms = t.elapsed ();
      auto const m1 = mem ();
      lines.sort ();
      for (auto const& l : lines) std::printf ("L\t%s\t%s\n", argv[a], l.toLatin1 ().constData ());
      std::printf ("T\t%s\t%lld\t%lld\n", argv[a], (long long) ms, (long long) (m1.faults - m0.faults));
      std::fflush (stdout);
      ++periods;
      total += lines.size ();
      msAll += ms;
      pfAll += m1.faults - m0.faults;
    }
  std::printf ("S\t%d\t%d\t%lld\t%lld\t%.1f\n", periods, total, (long long) msAll, (long long) pfAll, mem ().peakMB);
  return 0;
}
