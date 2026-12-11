// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 154, IC8TEM: «ok apri sessione e compila», idea presa da AetherSDR di KK7GWY, solo l'idea):
// spot POTA (Parks on the Air) nella finestra del cluster, accanto a DX cluster, RBN, DM4X e ON4KST.
// Fonte: https://api.pota.app/spot/activator, JSON pubblico senza chiave (formato verificato il 10/12/2026):
//   [{"spotId": 62451886, "activator": "N5NIQ", "frequency": "7254", "mode": "SSB", "reference": "US-2351",
//     "parkName": null, "spotTime": "2026-12-10T21:56:56", "spotter": "N5NIQ", "comments": "qrt", "source": "Web",
//     "invalid": null, "name": "Sandhills State Park", "locationDesc": "US-KS", "grid4": "EM18", "grid6": "EM18bc",
//     "latitude": 38.1, "longitude": -97.8, "count": 15, "expire": 308}, ...]
// frequenza in kHz come testo, ora UTC senza «Z», tutti gli spot ancora validi in un solo elenco (decine di kB).
// Lettura leggera per i PC vecchi: una ogni 90 s, solo con la finestra del cluster aperta e la fonte POTA accesa
// (spenta di serie); la rete si crea al primo uso e la lettura ha un tetto di peso e di tempo.
#ifndef NBM_POTA_HPP
#define NBM_POTA_HPP

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>

#include "NbmCluster.hpp"

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

namespace nbm
{
  namespace pota
  {
    struct Spot
    {
      ClusterSpot spot;      // utc, kHz, dx (attivatore), grid, comment, spotter
      QString reference;     // US-2351, I-0123...
      QString park;          // nome del parco
      QString location;      // US-KS, IT-CM...
      QString mode;          // come lo scrive POTA (SSB, CW, FT8...)
    };

    // elenco JSON -> spot validi (frequenza > 0, attivatore, ora); quelli segnati «invalid» o scaduti restano fuori.
    // error: vuoto se il testo e' un elenco JSON (anche vuoto)
    QList<Spot> parse (QByteArray const& json, QString * error = nullptr);
    // chiave del filtro dei modi della finestra: FT8 (anche FT4), MSK144, Q65, CW/SSB (tutto il resto)
    QString modeKey (QString const& potaMode);
    // le bande HF (160-10 m) hanno un solo pulsante «HF» nella finestra
    bool isHf (QString const& band);

    constexpr char kUrl[] = "https://api.pota.app/spot/activator";
    int constexpr kIntervalS = 90;               // tra 60 e 120 s
    qint64 constexpr kMaxBytes = 2 * 1024 * 1024;   // oggi ~30 kB
  }

  // lettura periodica, attiva solo quando la finestra la chiede (setActive)
  class PotaFeed final : public QObject
  {
    Q_OBJECT
  public:
    explicit PotaFeed (QObject * parent = nullptr);
    ~PotaFeed () override;
    void setActive (bool on);
    bool isActive () const;
    // prove senza rete: legge questo file al posto dell'indirizzo
    void setDemoFile (QString const& path) {demoFile_ = path;}

    Q_SIGNAL void spots (QList<nbm::pota::Spot> const&);
    Q_SIGNAL void problem (QString const& error);
    Q_SIGNAL void healthy ();

  private:
    void fetch ();
    QNetworkAccessManager * nam_ {nullptr};
    QTimer * timer_;
    QPointer<QNetworkReply> reply_;
    QString demoFile_;
  };
}

#endif
