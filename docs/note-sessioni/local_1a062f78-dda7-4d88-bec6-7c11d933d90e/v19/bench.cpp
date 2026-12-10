// banco voce 19: costo di parse + windows() + righe KST con dati finti
#include "NbmAircraft.hpp"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <cstdio>
#include <cmath>
using namespace nbm;
int main (int argc, char ** argv)
{
  QCoreApplication app {argc, argv};
  int const nPlanes = argc > 1 ? atoi (argv[1]) : 200;
  int const nUsers = argc > 2 ? atoi (argv[2]) : 100;
  QRandomGenerator rng {19};
  auto const me = GeoPoint::fromLocator ("JN70CN"), dx = GeoPoint::fromLocator ("JN54");
  QJsonArray ac;
  for (int i = 0; i < nPlanes; ++i)
    {
      QJsonObject o;
      o["hex"] = QString::number (0x400000 + i, 16); o["flight"] = QString {"FAKE%1"}.arg (i); o["t"] = "A320";
      o["lat"] = 40.0 + rng.bounded (6.0); o["lon"] = 10.0 + rng.bounded (6.0);
      o["alt_baro"] = 20000 + rng.bounded (20000); o["gs"] = 380 + rng.bounded (100); o["track"] = rng.bounded (360.0);
      ac.append (o);
    }
  QByteArray const json = QJsonDocument {QJsonObject {{"ac", ac}}}.toJson (QJsonDocument::Compact);
  QElapsedTimer t; t.start ();
  auto const planes = aircraft::parseAirplanesLive (json);
  auto const tParse = t.nsecsElapsed () / 1e6;
  auto const now = QDateTime::currentDateTimeUtc ();
  t.restart ();
  auto const w = aircraft::windows (me, dx, planes, now, 900, 25.0);
  auto const tWin = t.nsecsElapsed () / 1e6;
  // come nbmKstRows: una windows() per ogni utente KST
  QStringList grids;
  for (int i = 0; i < nUsers; ++i)
    grids << QString {"%1%2%3%4"}.arg (QChar ('I' + rng.bounded (3))).arg (QChar ('M' + rng.bounded (3))).arg (rng.bounded (10)).arg (rng.bounded (10));
  t.restart ();
  int nw = 0;
  for (auto const& g : grids) nw += aircraft::windows (me, GeoPoint::fromLocator (g), planes, now, 900, 25.0).size ();
  auto const tKst = t.nsecsElapsed () / 1e6;
  std::printf ("aerei %d (json %d byte), utenti KST %d\n", planes.size (), int (json.size ()), nUsers);
  std::printf ("parse %.1f ms | windows() verso il DX %.1f ms (%d finestre) | righe KST %.1f ms (%d finestre)\n",
               tParse, tWin, int (w.size ()), tKst, nw);
  return 0;
}
