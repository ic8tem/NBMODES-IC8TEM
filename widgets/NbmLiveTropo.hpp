// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, G4 popup 3: dati gia' scaricati da LIVETROPOVHF (programma di IC8TEM) letti in sola lettura
// per l'aircraft scatter. Dalla cartella Dati di LIVETROPOVHF:
//  - COP30/*.q16: quote del terreno Copernicus GLO-30 gia' decodificate da LIVETROPOVHF (intestazione di 64 byte
//    "TQ16", larghezza, altezza, centro del pixel (0,0) e passo in gradi, poi quote a 16 bit);
//  - cache-gfs/v2-<fonte>-AAAAMMGGHH/<lat>_<lon>.json: profili GFS dei punti (formato di Open-Meteo), da cui si
//    ricava la rifrattivita' N strato per strato; il raggio seguito fino alla quota dell'aereo da' il fattore k.
// Niente viene scritto nella cartella di LIVETROPOVHF.
#ifndef NBM_LIVE_TROPO_HPP
#define NBM_LIVE_TROPO_HPP

#include <QDateTime>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>
#include <memory>

class QFile;

namespace nbm
{
  // IC8TEM-Claude (24/12, IC8TEM: «Sì, correggi K»): rifrattivita' N per quota. Il k ricavato dal solo primo
  // chilometro valeva per tutto il raggio e portava l'orizzonte troppo lontano: su 635 radiosondaggi di Pratica di
  // Mare del 2026, aereo a 11 km, +19 km in mediana e fino a +99; seguendo gli strati +1 in mediana, da -4 a +8.
  struct RefractivityProfile
  {
    QVector<double> hKm;                       // quote s.l.m. crescenti
    QVector<double> n;                         // rifrattivita' N a quelle quote
    QString detail;                            // corsa, ora e punto del GFS, per il registro
    bool valid () const {return hKm.size () >= 4 && hKm.size () == n.size () && hKm.last () >= 2.5;}
    // k del raggio equivalente tra una stazione e un aereo (quote in m s.l.m.); NaN se non si puo' calcolare
    double kFor (double stationM, double planeM) const;
  };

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
    // cambia per ogni oggetto e a ogni refresh () che trova riquadri nuovi: chi conserva quote sa quando buttarle
    quint64 serial () const {return serial_;}
    // riquadri arrivati o tolti a programma aperto (data della cartella COP30): si rileggono anche quelli che mancavano
    void refresh ();
    // quota del terreno in metri (0 sul mare o dove manca il riquadro)
    double elevationM (double lat, double lon);
    int tilesLoaded () const {return tiles_.size ();}
    // profilo GFS del punto piu' vicino della cache, all'ora piu' vicina (entro 6 ore); non valido se non c'e'
    RefractivityProfile profile (double lat, double lon, QDateTime const& utc) const;

  private:
    struct Tile;
    Tile * tile (int lat, int lon);
    static quint64 nextSerial ();
    QString dir_;
    QDateTime tilesDate_;
    quint64 serial_;
    int lastLat_ {1000}, lastLon_ {1000};       // ultimo riquadro usato: le letture di fila cadono quasi sempre li'
    Tile * last_ {nullptr};
    QHash<QString, std::shared_ptr<Tile>> tiles_;
    QStringList lru_;
  };
}

#endif
