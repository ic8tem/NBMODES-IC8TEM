// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (#8): finestra della chat KST a 3 pannelli (bozzetto approvato 3/12).
// - pannello messaggi (sinistra): la chat testuale
// - tabella stazioni (destra): nominativo, locatore, distanza, puntamento e indicatori
//     pallino aereo:  viola = aereo ora, rosso = entro 3 min, arancio = utile nel piano ma non in quota
//     quadrato verde: la stazione e' presente su PSKReporter
// - riga di input (sotto): scrivi un messaggio o un comando (le righe che iniziano con "/")
// La finestra NON calcola gli indicatori: MainWindow calcola distanza/azimuth/aereo/PSK e
// chiama setStations(). Emette sendText()/sendCommand()/refreshUsers().
#ifndef NBM_KST_DIALOG_HPP
#define NBM_KST_DIALOG_HPP

#include <QDialog>
#include <QList>
#include <QString>

class QLineEdit;
class QPlainTextEdit;
class QTableWidget;
class QLabel;

namespace nbm
{
  struct KstMessage;

  enum class KstAir {None, Now, Soon, PlanNotAlt};   // nessuno / viola / rosso / arancio

  struct KstStationRow
  {
    QString call;
    QString grid;
    double distanceKm {0.0};
    double azimuthDeg {0.0};
    KstAir air {KstAir::None};
    bool psk {false};
  };

  class KstDialog final : public QDialog
  {
    Q_OBJECT
  public:
    explicit KstDialog (QWidget * parent = nullptr);
    void appendMessage (nbm::KstMessage const& m);
    void setStations (QList<nbm::KstStationRow> const& rows);
    void setState (QString const& state);

    Q_SIGNAL void sendText (QString const& text);        // riga di chat
    Q_SIGNAL void sendCommand (QString const& cmd);      // comando grezzo (inizia con "/")
    Q_SIGNAL void refreshUsers ();
    Q_SIGNAL void stationPicked (QString const& call);   // doppio clic su una stazione

  private:
    void onSend ();
    QPlainTextEdit * messages_;
    QTableWidget * stations_;
    QLineEdit * input_;
    QLabel * state_;
  };
}

#endif
