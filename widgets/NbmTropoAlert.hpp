// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM N8 (richiesta del 2/12 07:05): avviso di apertura tropo / Es dalle sole decodifiche ricevute.
// Per ogni banda tiene l'ultima ora di stazioni sentite (nominativo, distanza, azimut, SNR) e segnala
// quando almeno due stazioni diverse superano la soglia (2 m: tropo oltre 800 km; 6 m: Es oltre 1500 km).
// Niente rete, poca memoria (una voce per nominativo e banda, solo l'ultima ora).
#ifndef NBM_TROPO_ALERT_HPP
#define NBM_TROPO_ALERT_HPP

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

namespace nbm
{
  class TropoAlert
  {
  public:
    struct Heard {QString call; QString grid; int km {0}; int az {0}; int snr {-30}; qint64 ms {0};};
    struct Alert {QString band; QString kind; int az {0}; QVector<Heard> stations; qint64 since {0};};

    // soglia in km per la banda ("2M", "6M", ...); 0 = banda senza avviso
    static int thresholdKm (QString const& band);
    // bordi delle fasce del grafico delle distanze per la banda
    static QVector<int> edgesKm (QString const& band);

    void setThreshold2m (int km) {threshold2m_ = km;}
    void observe (QString const& band, QString const& call, QString const& grid, int km, int az, int snr, qint64 nowMs);
    // conteggio per fascia di distanza nell'ultima ora
    QVector<int> histogram (QString const& band, qint64 nowMs) const;
    // avviso nuovo (non gia' dato nell'ultima mezz'ora per la stessa banda e direzione), altrimenti band vuota
    Alert check (QString const& band, qint64 nowMs);
    QStringList bands () const {return heard_.keys ();}

  private:
    void prune (QString const& band, qint64 nowMs);
    QHash<QString, QHash<QString, Heard>> heard_;          // banda -> nominativo -> ultima ricezione
    QHash<QString, QPair<int, qint64>> lastAlert_;        // banda -> (settore di 30 gradi, quando)
    int threshold2m_ {800};
  };
}

#endif
