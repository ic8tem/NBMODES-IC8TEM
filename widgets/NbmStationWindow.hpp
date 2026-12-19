// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 428, richiesta di IZ0JNY, bozzetto docs/bozzetti/voce-428-stazione.html approvato da
// IC8TEM il 16/12): finestra «Stazione» (Strumenti › Stazione…), separata e non modale.
// Fase 1: rotore (rotctld o PstRotator, R12) e wattmetro con le letture che la radio gia' manda (CAT o TCI).
// Amplificatore e commutatore d'antenna: fase 2, dopo i modelli di IZ0JNY.
// Niente CPU a finestra chiusa: la crea MainWindow alla prima apertura; il timer da 1 s (aggiornamento del DX e
// lettura della posizione del rotore) gira solo mentre la finestra si vede; le letture della radio arrivano solo se
// la finestra si vede (MainWindow::nbmStationFeed).
#ifndef NBM_STATION_WINDOW_HPP
#define NBM_STATION_WINDOW_HPP

#include <QWidget>

class QGroupBox;
class QLabel;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTimer;

namespace nbm
{
  class StationWindow final : public QWidget
  {
    Q_OBJECT
  public:
    explicit StationWindow (QWidget * parent = nullptr);

    // rotore: acceso o spento (NBM/Rotor/On) e come si parla con lui
    void setRotor (bool on, QString const& how);
    void setRotorPosition (int az);         // -1 = non nota
    void setRotorFailed (QString const& why);
    void clearRotorFailed ();               // il rotore ha risposto
    void setDx (QString const& call, int az);   // az -1 = senza locatore
    // letture della radio: potenza in mW, ROS in centesimi, ALC in millesimi; 0 = non letto
    void setMeters (bool reading, bool tx, unsigned powerMw, unsigned swr, unsigned alc);

    int dxAzimuth () const {return dxAz_;}
    bool rotorShown () const;

    Q_SIGNAL void turnRequested (int az);
    Q_SIGNAL void stopRequested ();
    Q_SIGNAL void rotorSettingsRequested ();
    Q_SIGNAL void refresh ();   // ogni secondo, solo a finestra aperta
    Q_SIGNAL void hidden ();    // chiusa da chi la usa: MainWindow salva posizione e grandezza (non alla chiusura del programma)

  protected:
    void showEvent (QShowEvent *) override;
    void hideEvent (QHideEvent *) override;
    void closeEvent (QCloseEvent *) override;

  private:
    QTimer * timer_;
    QGroupBox * rotorBox_;
    QLabel * rotorNow_;
    QLabel * rotorHow_;
    QLabel * rotorState_;
    QSpinBox * azSpin_;
    QPushButton * toDx_;
    QPushButton * longPath_;
    QLabel * dxLabel_;
    QLabel * rotorOff_;
    QProgressBar * powerBar_;
    QLabel * powerText_;
    QProgressBar * swrBar_;
    QLabel * swrText_;
    QProgressBar * alcBar_;
    QLabel * alcText_;
    QLabel * alcName_;
    QLabel * meterHint_;
    int dxAz_ {-1};
    unsigned maxW_ {0};   // potenza piu' alta vista, per il fondo scala
  };
}

#endif
