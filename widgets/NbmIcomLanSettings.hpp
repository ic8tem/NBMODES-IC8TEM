// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 68): riquadro «Icom LAN» in Impostazioni > Radio, visibile solo con la
// radio "Icom LAN". L'indirizzo (e la porta di controllo, 50001) stanno nel campo «Network Server»
// della scheda Radio; qui porte CI-V e audio, utente, password e audio in rete. La password va
// nel portachiavi di sistema (nbm::icomlan::storePassword), mai nel file .ini.
#ifndef NBM_ICOM_LAN_SETTINGS_HPP
#define NBM_ICOM_LAN_SETTINGS_HPP

#include <QGroupBox>

class QCheckBox;
class QLabel;
class QLineEdit;
class QSettings;
class QSpinBox;

namespace nbm
{
  class IcomLanBox final
    : public QGroupBox
  {
    Q_OBJECT

  public:
    struct Applied
    {
      bool connectionChanged {false};      // la radio va riaperta
      bool routingChanged {false};         // l'audio passa (o non passa piu') per la rete
    };

    explicit IcomLanBox (QWidget * parent = nullptr);
    static bool isIcomLanRig (QString const& rigName);

    void load (QSettings *, QString const& rigName, QString const& networkPort);
    void save (QSettings *) const;
    // rende effettive le impostazioni (anche per la radio e l'audio) e salva la password nel portachiavi
    Applied apply (QString const& rigName, QString const& networkPort);
    void setRadioInfo (QString const& text);

  private:
    void showPasswordState (QString const& host);
    void watchSession ();

    QSpinBox * civPort_;
    QSpinBox * audioPort_;
    QLineEdit * user_;
    QLineEdit * password_;
    QCheckBox * audio_;
    QLabel * info_;
    bool watching_ {false};
  };
}

#endif
