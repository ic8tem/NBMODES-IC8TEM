// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 839, IC8FAX: «unisci la finestra di impostazioni del cluster a quella del telnet visibile»):
// le impostazioni del DX cluster come riquadro della finestra «Telnet cluster». Prima erano una finestra a parte in
// mainwindow_nbmlayout.cpp: stessi campi e stesse chiavi, quindi i valori gia' salvati restano. E' l'unica copia: ogni voce
// di menu e ogni pulsante «Impostazioni» del cluster porta qui.
#ifndef NBM_CLUSTER_SETTINGS_PANEL_HPP
#define NBM_CLUSTER_SETTINGS_PANEL_HPP

#include <QWidget>

#include <functional>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSettings;

namespace nbm
{
  class ClusterClient;

  class ClusterSettingsPanel final : public QWidget
  {
    Q_OBJECT
  public:
    // myCall = nominativo del profilo in uso, senza SSID
    ClusterSettingsPanel (ClusterClient * client, QSettings * settings, std::function<QString ()> myCall, QWidget * parent);
    void load ();             // dai valori salvati; le modifiche non salvate si perdono
    void callsignChanged ();  // profilo cambiato a riquadro aperto: si rileggono nominativo e password

    Q_SIGNAL void saved ();      // valori scritti: chi ascolta li passa al client
    Q_SIGNAL void cancelled ();

  private:
    void save ();
    void test ();
    QString call () const;

    ClusterClient * client_;
    QSettings * settings_;
    std::function<QString ()> myCall_;
    QString loadedCall_;      // di chi sono i valori a video
    bool keychain_;
    QComboBox * server_;
    QLabel * callLabel_;
    QLineEdit * ssid_;
    QLineEdit * password_;
    QPlainTextEdit * startup_;
    QCheckBox * reconnect_;
    QCheckBox * useBackup_;
    QLineEdit * backup_;
    QCheckBox * autoSpot_;
    QCheckBox * dxSummit_;
    QLabel * result_;
  };
}

#endif
