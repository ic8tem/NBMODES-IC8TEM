// banco voce 19: prefiltro spento/acceso, stessi risultati? quanto tempo?
#include "NbmAircraft.hpp"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <cstdio>
using namespace nbm;
static bool same (QList<AsWindow> const& a, QList<AsWindow> const& b)
{
  if (a.size () != b.size ()) return false;
  for (int i = 0; i < a.size (); ++i)
    if (a[i].ac.flight != b[i].ac.flight || a[i].start != b[i].start || a[i].durationS != b[i].durationS
        || a[i].doppler144 != b[i].doppler144 || a[i].elevation != b[i].elevation) return false;
  return true;
}
int main (int argc, char ** argv)
{
  QCoreApplication app {argc, argv};
  int const nPlanes = argc > 1 ? atoi (argv[1]) : 150, nUsers = argc > 2 ? atoi (argv[2]) : 100;
  QRandomGenerator rng {19};
  auto const me = GeoPoint::fromLocator ("JN70CN");
  QList<Aircraft> planes;
  for (int i = 0; i < nPlanes; ++i)
    {
      Aircraft a; a.flight = QString {"FAKE%1"}.arg (i); a.type = "A320";
      a.lat = 38.0 + rng.bounded (10.0); a.lon = 6.0 + rng.bounded (14.0);
      a.altFt = 3000 + rng.bounded (38000); a.gsKt = 40 + rng.bounded (500); a.trackDeg = rng.bounded (360.0);
      planes << a;
    }
  QStringList grids {"JN54"};
  for (int i = 0; i < nUsers; ++i)
    grids << QString {"%1%2%3%4"}.arg (QChar ('I' + rng.bounded (3))).arg (QChar ('M' + rng.bounded (3))).arg (rng.bounded (10)).arg (rng.bounded (10));
  auto const now = QDateTime::currentDateTimeUtc ();
  AsEnvironment env; env.k = 1.6; env.elevM = [] (double la, double lo) {return 200.0 * (1 + std::sin (la * 7) * std::cos (lo * 5));};
  QElapsedTimer t;
  double off = 0, on = 0; int diff = 0, nw = 0;
  for (int pass = 0; pass < 2; ++pass)
    for (auto const& g : grids)
      {
        auto const dx = GeoPoint::fromLocator (g);
        AsEnvironment const* e = pass ? &env : nullptr;
        aircraft::setPrefilter (false); t.start (); auto const a = aircraft::windows (me, dx, planes, now, 900, 25.0, e); off += t.nsecsElapsed () / 1e6;
        aircraft::setPrefilter (true);  t.start (); auto const b = aircraft::windows (me, dx, planes, now, 900, 25.0, e); on += t.nsecsElapsed () / 1e6;
        nw += a.size ();
        if (!same (a, b)) {++diff; std::printf ("DIVERSO verso %s: %d / %d finestre\n", qPrintable (g), int (a.size ()), int (b.size ()));}
      }
  std::printf ("aerei %d, cammini %d (x2: terra liscia e terreno finto): finestre %d, differenze %d\n", nPlanes, int (grids.size ()), nw, diff);
  std::printf ("senza prefiltro %.0f ms, con prefiltro %.0f ms (%.0fx)\n", off, on, off / qMax (on, 0.001));
  return diff ? 1 : 0;
}
