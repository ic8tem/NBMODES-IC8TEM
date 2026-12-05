// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM N7 (richiesta del 2/12 07:04): «chi mi sente» dai rapporti di PSK Reporter dell'ultima
// mezz'ora: per banda, paese, numero di stazioni, distanza massima, SNR medio e direzione. Interroga
// retrieve.pskreporter.info al massimo ogni 5 minuti (limite chiesto dal servizio) e solo se acceso.
#ifndef NBM_WHO_HEARS_ME_HPP
#define NBM_WHO_HEARS_ME_HPP

#include <functional>
#include <QDateTime>
#include <QObject>
#include <QString>
#include <QVector>

class QNetworkAccessManager;

namespace nbm
{
  class WhoHearsMe final : public QObject
  {
    Q_OBJECT
  public:
    struct Report {QString rxCall; QString rxGrid; QString band; QString mode; int snr {0}; qint64 freq {0}; qint64 t {0};};
    struct Row {QString country; int stations {0}; int maxKm {0}; double snrMean {0}; int az {0};};
    WhoHearsMe (QNetworkAccessManager * nam, QObject * parent = nullptr);
    std::function<QString (QString const& call)> countryOf;
    std::function<bool (QString const& grid, int * km, int * az)> distance;   // dalla mia stazione
    std::function<QString (qint64 hz)> bandOf;
    void fetch (QString const& myCall);            // non fa nulla se l'ultima richiesta ha meno di 5 minuti
    QVector<Row> rows (QString const& band) const; // ordinate per numero di stazioni
    QStringList bands () const;
    QDateTime updated () const {return updated_;}
    static QVector<Report> parse (QByteArray const& xml);
    Q_SIGNAL void changed ();
  private:
    QNetworkAccessManager * nam_;
    QVector<Report> reports_;
    QDateTime updated_, asked_;
    QString retryCall_;   // IC8TEM-Claude (5/12, revisione): richiesta rimandata dal limite comune PSKReporter
    bool retryArmed_ {false};
  };
}

#endif
