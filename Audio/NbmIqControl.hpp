// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IQ_CONTROL_HPP
#define NBM_IQ_CONTROL_HPP

#include <QMetaType>
#include <QString>
#include <QStringList>
#include <QVector>

namespace nbm
{
  // IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale» e «voglio implementare quanti più sdr in map65 e qmap»): una
  // regolazione del ricevitore che la finestra mostra come tendina (attenuatore, guadagno, AGC, antenna). Il motore le elenca
  // con onControls appena le sa e ogni volta che cambiano; la finestra ne chiede una con setControl
  struct IqControl
  {
    QString id;                  // chiave fissa, per salvarla: "att", "gain", "agc", "ant"...
    QString label;               // gia' tradotto
    QStringList options;         // come si leggono, per esempio "-10 dB"
    int current {-1};            // indice in options; -1 = non si sa
    bool operator == (IqControl const& o) const {return id == o.id && label == o.label && options == o.options && current == o.current;}
  };
  using IqControls = QVector<IqControl>;
}
Q_DECLARE_METATYPE (nbm::IqControls)

#endif
