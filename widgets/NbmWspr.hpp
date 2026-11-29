// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: bozzetto WSPR (G12). Memoria degli spot ricevuti (nuovo quadrato, nuovo
// DXCC, record di distanza, gia' ricevuto) e "Chi ti ha ricevuto" letto da WSPRnet tramite
// wspr.live, in sola lettura, dopo ogni trasmissione.
#ifndef NBM_WSPR_HPP
#define NBM_WSPR_HPP

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <functional>

class QNetworkAccessManager;

namespace nbm
{
  enum class WsprClass {Normal, Heard, NewGrid, NewDxcc, Record};

  // Ricordo per banda: quadrati (4 caratteri) e DXCC mai ricevuti prima, distanza record;
  // nominativi gia' ricevuti in questa sessione. Salvato in un file di testo nella cartella dati.
  class WsprMemory
  {
  public:
    explicit WsprMemory (QString const& path = {});
    WsprClass classify (QString const& band, QString const& call, QString const& grid,
                        QString const& entity, int km);
    void save () const;
    // carica quadrati e DXCC gia' ricevuti da ALL_WSPR.TXT (ultimi 20 MB); ritorna gli spot letti
    int seed (QString const& allWspr, std::function<QString (double)> const& bandOf,
              std::function<QString (QString const&)> const& entityOf);
    int record (QString const& band) const {return record_.value (band.toUpper (), 0);}
  private:
    QString path_;
    QHash<QString, QSet<QString>> grids_;      // banda -> quadrati
    QHash<QString, QSet<QString>> entities_;   // banda -> DXCC
    QHash<QString, int> record_;               // banda -> km
    QHash<QString, QSet<QString>> session_;    // banda -> nominativi di questa sessione
    bool dirty_ {false};
  };

  struct WsprReport
  {
    QDateTime time;
    QString receiver;
    QString grid;
    int snr {0};
    int km {0};
    int az {0};
    int drift {0};
  };

  // risposta TSV di wspr.live: time, rx_sign, rx_loc, snr, distance, azimuth, drift
  QList<WsprReport> parseWsprLive (QByteArray const& tsv);

  class WsprHeard final : public QObject
  {
    Q_OBJECT
  public:
    WsprHeard (QNetworkAccessManager * nam, QObject * parent = nullptr);
    void fetch (QString const& myCall);   // ultime 2 ore
    QList<WsprReport> const& reports () const {return reports_;}
    Q_SIGNAL void updated ();
  private:
    QNetworkAccessManager * nam_;
    QList<WsprReport> reports_;
    bool busy_ {false};
  };
}

#endif
