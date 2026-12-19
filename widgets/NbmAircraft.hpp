// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (G4 popup 1, 2, 4): aircraft scatter. Posizioni ADS-B da airplanes.live
// (OpenSky in riserva), traiettoria in linea retta per i prossimi minuti, finestre in cui
// l'aereo e' sopra l'orizzonte radio di entrambe le stazioni e vicino al cammino di grande
// cerchio (volume comune), Doppler bistatico e puntamento del rotore.
#ifndef NBM_AIRCRAFT_HPP
#define NBM_AIRCRAFT_HPP

#include <QByteArray>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <atomic>
#include <functional>

namespace nbm
{
  struct GeoPoint
  {
    double lat {0.0};
    double lon {0.0};
    bool valid {false};
    static GeoPoint fromLocator (QString const& locator);   // centro del quadrato (4, 6 o 8 caratteri)
  };

  struct Aircraft
  {
    QString hex;
    QString flight;
    QString type;       // codice ICAO del modello (A333, B738...)
    double lat {0.0};
    double lon {0.0};
    double altFt {0.0};
    double gsKt {0.0};
    double trackDeg {0.0};
    QString sizeClass () const;   // "large", "medium", "small"
  };

  struct AsWindow
  {
    Aircraft ac;
    QDateTime start;
    int durationS {0};
    double doppler144 {0.0};   // Hz all'inizio della finestra
    double doppler432 {0.0};
    double azimuth {0.0};      // dal mio QTH a meta' finestra
    double elevation {0.0};
  };

  // G4 popup 3: dati di LIVETROPOVHF (quote del terreno Copernicus e rifrazione dal GFS); senza, terra 4/3 liscia
  struct AsEnvironment
  {
    double k {4.0 / 3.0};                                  // fattore del raggio terrestre equivalente
    std::function<double (double lat, double lon)> elevM;  // quota del terreno (m), vuota = terra liscia
    double antennaM {10.0};                                // antenna sopra il terreno
  };

  namespace aircraft
  {
    // JSON di airplanes.live (v2: {"ac":[{"hex","flight","t","lat","lon","alt_baro","gs","track"}]})
    QList<Aircraft> parseAirplanesLive (QByteArray const& json);
    // JSON di OpenSky /api/states/all ({"states":[[icao24, callsign, ..., lon(5), lat(6), baro_alt m(7), on_ground(8), velocity m/s(9), track(10)...]]})
    QList<Aircraft> parseOpenSky (QByteArray const& json);
    // IC8TEM-Claude (16/12, voce 409): Virtual Radar Server (server ADS-B di VHF e Superiori, file .feed di AirScout):
    // {"acList":[{"Icao","Call","Type","Lat","Long","Alt" ft barometrica,"GAlt" ft GPS,"Spd" nodi,"Trak","Gnd"}]}
    QList<Aircraft> parseVrs (QByteArray const& json, bool geoAlt = true);

    double distanceKm (GeoPoint const&, GeoPoint const&);
    double bearingDeg (GeoPoint const& from, GeoPoint const& to);
    GeoPoint destination (GeoPoint const& from, double bearingDeg, double km);
    double crossTrackKm (GeoPoint const& a, GeoPoint const& b, GeoPoint const& p);
    double alongTrackKm (GeoPoint const& a, GeoPoint const& b, GeoPoint const& p);
    double radioHorizonKm (double altFt);   // terra 4/3, stazione a livello del suolo

    // finestre nei prossimi horizonS secondi; corridor = distanza massima dal cammino (km)
    QList<AsWindow> windows (GeoPoint const& me, GeoPoint const& dx, QList<Aircraft> const& planes,
                             QDateTime const& now, int horizonS = 900, double corridorKm = 25.0,
                             AsEnvironment const* env = nullptr);
    // IC8TEM-Claude (9/12, voce 19): prefiltro prudente di windows(). In horizonS secondi l'aereo si sposta al
    // massimo di R = velocita' x horizonS lungo il grande cerchio; distanza dalle stazioni e distanza dal cammino
    // cambiano al massimo di R (sono 1-lipschitziane), quindi se gia' alla partenza mancano di piu' di R (+1 km di
    // margine) l'aereo non puo' dare finestre e si salta senza i 901 passi. Stesso risultato, molto meno calcolo.
    // Nella libreria e' spento finche' non si chiama setPrefilter (o NBM_AS_PREFILTER=1); il programma lo accende
    // in nbmSetupAircraft (NBM/AS/Prefilter, vero di serie). Misure in docs/V19-PROCESSO-ESTERNO.md.
    bool mayGiveWindow (GeoPoint const& me, GeoPoint const& dx, Aircraft const& a, int horizonS, double corridorKm,
                        double horizonKm);
    void setPrefilter (bool on);
    bool prefilter ();

    // IC8TEM-Claude (9/12, voce 19): finestre per locatore della tabella KST, calcolate una volta per giro di
    // Airscatter (generation cambia quando arrivano aerei nuovi, ogni 30 s) invece che a ogni elenco utenti o
    // utente che entra. Si svuota se cambiano generazione, il mio locatore o il corridoio. Le finestre hanno ore
    // assolute: chi legge le confronta con l'ora attuale come prima.
    class GridWindowsCache
    {
    public:
      QList<AsWindow> windows (GeoPoint const& me, QString const& grid, QList<Aircraft> const& planes,
                               quint64 generation, QDateTime const& now, double corridorKm);
      void clear ();
      int computed () const {return computed_;}   // quante volte ha calcolato davvero (per i test)
      int size () const {return byGrid_.size ();}

      // IC8TEM-Claude (11/12, voce 174): le stesse regole di windows() divise in due, per il calcolo in un thread
      // (GridWindowsJob): lookup() non calcola mai (vero se il locatore e' gia' pronto per questa generazione,
      // mio locatore e corridoio; altrimenti la cache si svuota come in windows()); insert() mette i risultati
      // di un lotto solo se sono ancora della generazione/locatore/corridoio di adesso (vero se li ha messi).
      static QString key (QString const& grid) {return grid.trimmed ().toUpper ();}
      bool lookup (GeoPoint const& me, QString const& grid, quint64 generation, double corridorKm, QList<AsWindow> * out);
      bool insert (GeoPoint const& me, quint64 generation, double corridorKm, QHash<QString, QList<AsWindow>> const& byGrid);
      bool matches (GeoPoint const& me, quint64 generation, double corridorKm) const;

    private:
      void reset (GeoPoint const& me, quint64 generation, double corridorKm);

      quint64 generation_ {~quint64 (0)};
      GeoPoint me_;
      double corridorKm_ {-1.0};
      QHash<QString, QList<AsWindow>> byGrid_;
      int computed_ {0};
    };

    // IC8TEM-Claude (11/12, voce 174): finestre di un lotto di locatori (chiavi gia' normalizzate con
    // GridWindowsCache::key), come le calcolerebbe GridWindowsCache::windows() uno per uno. Funzione pura su copie:
    // si puo' chiamare da un thread di lavoro. Se *cancel diventa vero si ferma fra un locatore e l'altro
    // (i locatori gia' fatti restano nel risultato, completi).
    QHash<QString, QList<AsWindow>> gridWindowsBatch (GeoPoint const& me, QStringList const& grids,
                                                      QList<Aircraft> const& planes, QDateTime const& now,
                                                      double corridorKm, std::atomic_bool const* cancel = nullptr);

    // vista libera dal terreno tra la stazione (quota del suolo + antenna) e l'aereo
    bool lineOfSight (GeoPoint const& station, GeoPoint const& plane, double planeAltM, AsEnvironment const& env);

    // messaggio per la chat KST: "/CQ I4XYZ AS 14:21:05(18s) 14:24:40(12s) 144.174 FT8 1st de IC8TEM"
    QString kstMessage (QString const& dxCall, QList<AsWindow> const& windows, double dialMHz,
                        QString const& mode, bool firstPeriod, QString const& myCall, int maxWindows = 3);
  }
}

#endif
