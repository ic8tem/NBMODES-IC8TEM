// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voci 230, 231, 232, 236, 237 (11/12, idee da Decodium 4 di IU8LMC): scheda «Varie» delle
// Impostazioni. Tutto spento di serie tranne l'avviso di ingresso saturo (solo un messaggio nella barra di stato).
// Chiavi: NBM/ProcPriority, NBM/RxAutoLevel, NBM/RxClipWarn, NBM/AlcTarget, NBM/UdpExtra, NBM/WeakRr73,
// NBM/WeakRr73Snr, NBM/WeakRr73Extra; voce 478: NBM/Layout/ModeBandRows (righe Modo e Banda della vista normale).
// Voce 526 (20/12): i riquadri Livello di ricezione, Taratura dell ALC, UDP in piu e Stazioni deboli li sposta
// Configuration nelle linguette di WSJT-X (Audio, Radio, Segnalazione, Generale); load e save restano qui.
#pragma once

#include <QWidget>

class QSettings;
class QCheckBox;
class QComboBox;
class QSpinBox;
class QLineEdit;
class QLabel;

namespace nbm
{
  class ExtrasPage : public QWidget
  {
    Q_OBJECT

  public:
    ExtrasPage (QSettings * settings, QWidget * parent = nullptr);
    void load ();   // dalle impostazioni salvate (all'apertura della finestra)
    bool save ();   // all'OK; true = qualcosa e' cambiato

  private:
    void checkUdp ();

    QSettings * settings_;
    QComboBox * modeBandRows_;   // voce 478: NBM/Layout/ModeBandRows (auto, show, hide)
    QCheckBox * menuRow_;        // voce 568: NBM/Layout/MenuRow
    QCheckBox * priority_;
    QCheckBox * rxAuto_;
    QCheckBox * rxClip_;
    QSpinBox * alcTarget_;
    QLineEdit * udpExtra_;
    QLabel * udpStatus_;
    QCheckBox * udpLogIn_;       // voce 789: NBM/UdpLogIn, UdpLogPort, UdpLogLan, UdpLogForward
    QSpinBox * udpLogPort_;
    QCheckBox * udpLogLan_;
    QCheckBox * udpLogForward_;
    QCheckBox * udpLogUpload_;   // NBM/UdpLogUpload
    QCheckBox * weakRr73_;
    QSpinBox * weakSnr_;
    QSpinBox * weakExtra_;
  };
}
