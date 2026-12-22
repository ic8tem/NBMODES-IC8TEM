// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 660): quello che la finestra principale ricorda di RS-44 mentre lo segue. Nasce al primo uso: chi
// non ha mai scelto RS-44 non ha ne' orbita ne' dati ne' conti. Le funzioni sono in mainwindow_rs44.cpp, le regole in
// NbmSatDoppler.hpp e NbmSatStation.hpp.
#ifndef NBM_RS44_HPP_
#define NBM_RS44_HPP_

#include <QDialog>
#include <QPointer>
#include <QString>

#include "NbmSatElements.hpp"
#include "NbmSatStation.hpp"

namespace nbm
{
  struct Rs44
  {
    bool on {false};                       // la banda e' RS-44
    SatElements * elements {nullptr};      // figlio della finestra
    satdop::Station station;               // l'orbita vista da qui...
    QString grid;                          // ...fatta con questo locatore...
    qint64 epochMs {-1};                   // ...e questi dati
    bool gridOk {true};
    sat::Look look;                        // posizione dell'ultimo secondo
    satdop::Sky sky {satdop::Sky::Unknown};
    qint64 secondMs {0};                   // ultimo giro del secondo
    qint64 gapPeriod {-1};                 // periodo in cui il dial e' gia' stato guardato nella pausa
    double rampDial {0.0};                 // dial di ricezione con cui e' fatto lo spostamento dell'audio
    qint64 warnedMs {0};                   // ultimo avviso su una TX a mano sotto l'orizzonte o rifiutata
    QPointer<QDialog> dialog;
  };
}

#endif
