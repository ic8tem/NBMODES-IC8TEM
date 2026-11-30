// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, G4 popup 3: dati gia' scaricati da LIVETROPOVHF (programma di IC8TEM) letti in sola lettura
// per l'aircraft scatter. Dalla cartella Dati di LIVETROPOVHF:
//  - COP30/*.q16: quote del terreno Copernicus GLO-30 gia' decodificate da LIVETROPOVHF (intestazione di 64 byte
//    "TQ16", larghezza, altezza, centro del pixel (0,0) e passo in gradi, poi quote a 16 bit);
//  - cache-gfs/v2-<fonte>-AAAAMMGGHH/<lat>_<lon>.json: profili GFS dei punti (formato di Open-Meteo), da cui si
//    ricava il gradiente di rifrattivita' nel primo chilometro e quindi il fattore k del raggio terrestre.
// Niente viene scritto nella cartella di LIVETROPOVHF.
#ifndef NBM_LIVE_TROPO_HPP
#define NBM_LIVE_TROPO_HPP

#include <QDateTime>
#include <QHash>
#include <QString>
#include <QStringList>
#include <memory>

class QFile;

namespace nbm
{
  class LiveTropoData
  {
  public:
    // cartelle dove LIVETROPOVHF tiene i dati (installazione predefinita C:\LIVETROPOVHF\Dati)
    static QStringList candidateDirs ();
    static QString findDir ();                 // la prima che contiene COP30 o cache-gfs
    struct Summary
    {
      int tiles {0};
      QStringList tileNames;                   // N40E014...
      QDateTime gfsRun;                        // ultima corsa in cache (UTC), non valida se manca
      int gfsPoints {0};
      bool valid () const {return tiles > 0 || gfsRun.isValid ();}
    };
    static Summary describe (QString const& dir);

    explicit LiveTropoData (QString const& dir);
    ~LiveTropoData ();
    QString dir () const {return dir_;}
    // quota del terreno in metri (0 sul mare o dove manca il riquadro)
    double elevationM (double lat, double lon);
    int tilesLoaded () const {return tiles_.size ();}
    // fattore k dal GFS nel punto piu' vicino della cache, all'ora piu' vicina; NaN se non c'e'
    double kFactor (double lat, double lon, QDateTime const& utc, QString * detail = nullptr) const;

  private:
    struct Tile;
    Tile * tile (int lat, int lon);
    QString dir_;
    QHash<QString, std::shared_ptr<Tile>> tiles_;
    QStringList lru_;
  };
}

#endif
