// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (G4 popup 1, 2, 4): aircraft scatter. Posizioni ADS-B da adsb.fi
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
#include <QVector>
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
    // IC8TEM-Claude (24/12, voce 776, IC8TEM: «in q65 permetti pure la valutazione delle derive per airscatter»):
    // quanto cambia il Doppler in un secondo (Hz/s), nel punto della finestra dove cambia di piu'. E' proporzionale
    // alla frequenza: per un'altra banda si moltiplica per MHz / 144,2
    double drift144 {0.0};
    double azimuth {0.0};      // dal mio QTH a meta' finestra
    double elevation {0.0};
  };

  // IC8TEM-Claude (24/12, IC8TEM: «ok procedi», «sto cercando di rendere snello il programma»): terreno attorno alle
  // stazioni, letto una volta per direzione (passi di 0,25 gradi) e riusato per tutti gli aerei. Prima ogni controllo
  // rileggeva 300 quote: con 100 aerei oltre un milione di letture e circa 4 s ogni 30 s nel filo dell'interfaccia.
  // Tiene due stazioni, la mia e il corrispondente: al massimo 1 MB ciascuna, di solito molto meno.
  class AsTerrain
  {
  public:
    using Elevation = std::function<double (double lat, double lon)>;
    // vista libera tra l'antenna (suolo + antennaM) e l'aereo, con il fattore k dato
    bool clearPath (GeoPoint const& station, GeoPoint const& plane, double planeAltM, double antennaM, double k,
                    Elevation const& elevM);
    void clear ();
    int directions () const {return site_[0].dirs.size () + site_[1].dirs.size ();}   // per le prove
    int exactChecks () const {return exact_;}

  private:
    struct Site
    {
      GeoPoint at;                             // valid = posto occupato
      double groundM {0.0};
      QHash<int, QVector<qint16>> dirs;        // direzione -> quote (m) alle distanze di steps ()
    };
    static int constexpr perDegree = 4;        // direzioni memorizzate per grado
    static QVector<double> const& steps ();
    Site & site (GeoPoint const& station, Elevation const& elevM);
    Site site_[2];
    int recent_ {0};
    int exact_ {0};
  };

  // G4 popup 3: dati di LIVETROPOVHF (quote del terreno Copernicus e rifrazione dal GFS); senza, terra 4/3 liscia
  struct AsEnvironment
  {
    double k {4.0 / 3.0};                                  // fattore del raggio terrestre equivalente, se manca kFor
    // k per una stazione e una quota d'aereo (m s.l.m.), dal raggio seguito strato per strato; vuota o NaN = k
    std::function<double (GeoPoint const& station, double stationM, double planeM)> kFor;
    std::function<double (double lat, double lon)> elevM;  // quota del terreno (m), vuota = terra liscia
    double antennaM {10.0};                                // antenna sopra il terreno
    std::atomic_bool const* cancel {nullptr};              // vero = windows () si ferma all'aereo dopo (risultato da buttare)
    AsTerrain * terrain {nullptr};                         // terreno gia' letto, da un giro all'altro; vuoto = solo per questo giro
  };

  namespace aircraft
  {
    // quota dell'antenna (m s.l.m.) e k tra una stazione e un aereo a quella quota
    double antennaAslM (GeoPoint const& station, AsEnvironment const& env);
    double effectiveK (GeoPoint const& station, double planeAltM, AsEnvironment const& env);

    // JSON di adsb.fi (API v3: {"ac":[{"hex","flight","t","lat","lon","alt_baro","gs","track"}]})
    QList<Aircraft> parseAdsbFi (QByteArray const& json);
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
    // IC8TEM-Claude (24/12, revisione): avviso per una finestra che comincia entro leadS secondi, o che e' cominciata
    // mentre si calcolava (computedAt = ora di partenza del calcolo) e non e' ancora finita
    bool alertDue (AsWindow const& w, QDateTime const& computedAt, QDateTime const& now, int leadS);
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
