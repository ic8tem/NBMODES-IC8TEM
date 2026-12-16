// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 409): parti pure della finestra «Dati aerei» (scambio con airplanes.live, VHF e
// Superiori e OpenSky). Le risposte sono JSON annidato: si leggono in una tabella di controllo, un aereo per riga,
// con le stesse regole di parseAirplanesLive/parseOpenSky/parseVrs e del primo filtro di windows() (5000 ft, 60 nodi).
// Qui anche l'oscuramento dei segreti (token, client secret, password, intestazione Authorization) e la lettura
// del file .feed di AirScout (Virtual Radar Server). Niente rete e niente finestre: test_nbm_telnet_airdata.
#ifndef NBM_AIR_DATA_HPP
#define NBM_AIR_DATA_HPP

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace nbm
{
  namespace airdata
  {
    enum class Service {AirplanesLive, OpenSky, OpenSkyToken, Vrs};

    // perche' un aereo entra o no nel calcolo delle finestre
    enum class Reason {Used, NoPosition, OnGround, NoAltitude, LowAltitude, Slow};

    struct Row
    {
      QString hex;
      QString flight;
      QString type;
      bool hasPos {false};
      double lat {0.0};
      double lon {0.0};
      bool hasAlt {false};
      double altFt {0.0};
      double gsKt {0.0};
      double trackDeg {0.0};
      int ageS {-1};            // eta' della posizione in secondi, -1 se il servizio non la dice
      Reason reason {Reason::Used};
    };

    struct Table
    {
      QList<Row> rows;          // al massimo maxRows, prima gli usati
      int total {0};            // aerei nella risposta
      int used {0};
      QString error;            // vuoto se il JSON si legge
    };

    // tabella di controllo dalla risposta; maxRows tiene bassa la memoria (500 di serie)
    Table controlTable (Service service, QByteArray const& json, QDateTime const& nowUtc, bool vrsGeoAlt = true,
                        int maxRows = 500);

    // --- segreti ---
    // sostituisce i segreti dati (anche codificati per gli URL e in Base64 «utente:password») con hidden
    QString hide (QString text, QStringList secrets, QString const& hidden);
    // valori delle chiavi segrete di un JSON («access_token», «refresh_token», «id_token», «client_secret», «password»)
    QString hideJsonSecrets (QString text, QString const& hidden);
    // valori dei campi segreti di un corpo «a=b&c=d» (client_id, client_secret, password, username)
    QString hideFormSecrets (QString text, QString const& hidden);
    // intestazione come si mostra: «Authorization», «Proxy-Authorization», «Cookie» diventano hidden
    QString headerLine (QByteArray const& name, QByteArray const& value, QString const& hidden);
    // limite rimasto dalle intestazioni della risposta (X-Rate-Limit-Remaining di OpenSky, RateLimit-Remaining...)
    QString rateLimit (QList<QPair<QByteArray, QByteArray>> const& headers);

    // testo da mostrare: JSON valido rientrato per leggerlo, altrimenti com'e'; mai oltre maxBytes
    QString displayText (QByteArray const& body, int maxBytes = 256 * 1024, bool * cut = nullptr);

    // --- VHF e Superiori: file .feed di AirScout (Virtual Radar Server) ---
    struct VrsFeed
    {
      QString url;              // indirizzo di AircraftList.json, cosi' come e' nel file
      QString user;
      QString password;
      bool geoAlt {true};       // UseGeoAlt: quota GPS (GAlt) invece di quella barometrica (Alt)
      QString error;            // vuoto se il file va bene
      bool ok () const {return error.isEmpty ();}
    };
    VrsFeed parseVrsFeed (QByteArray const& xml);
    // indirizzo della richiesta: lo stesso percorso del file, senza «ldv» (si chiede sempre l'elenco completo) e con
    // il riquadro attorno al percorso (fNBnd/fSBnd/fWBnd/fEBnd di Virtual Radar Server)
    QUrl vrsRequestUrl (QString const& feedUrl, double latMin, double lonMin, double latMax, double lonMax);
    // valore dell'intestazione Authorization Basic
    QByteArray basicAuth (QString const& user, QString const& password);
  }
}

#endif
