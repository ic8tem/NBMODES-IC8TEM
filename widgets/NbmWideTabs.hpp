// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 829, IK0NHT: «puoi a questo punto inserire linguette diverse per vari modi e bande»): la parte alta
// della finestra dell'ascolto a banda larga: linguette, transverter della linguetta VHF, avviso quando il ricevitore e' occupato
// da un altro uso, e rimando alla finestra di MAP65 e QMAP. Ascolta solo la linguetta aperta: le altre non costano niente.
// Provata senza schermo in tests/unit/common/test_nbm_wide_use.cpp.
#ifndef NBM_WIDE_TABS_HPP
#define NBM_WIDE_TABS_HPP

#include <QWidget>
#include "widgets/NbmWideUse.hpp"

class QDoubleSpinBox;
class QLabel;
class QTabBar;

namespace nbm
{
  class WideTabs final : public QWidget
  {
    Q_OBJECT
  public:
    explicit WideTabs (QWidget * parent = nullptr);
    wide::Use use () const;
    void setUse (wide::Use u);               // senza segnale
    double loHz () const;                    // scritto nella casella; conta quando si preme Applica
    void setLoHz (double hz);
    void setClash (QString const& text);     // vuoto: la linguetta ascolta
    QString clash () const;
    // IC8TEM-Claude (31/12, voce 883, IC8TEM: «avviso e cambio a fine trasmissione»): linguetta o canali cambiati durante la TX.
    // Il cambio aspetta la fine della trasmissione, e finche' aspetta la finestra lo dice
    void setWaiting (bool on);
    double typedLoHz () const;               // come loHz, qualunque linguetta sia aperta
    void setMap65Status (bool asked, bool receiving, QString const& receiver, double centreHz);
    // attacco per la voce 820: la linguetta MSK144 compare solo quando il suo motore c'e'
    void setMsk144Page (QWidget * page);
    Q_SIGNAL void useChanged ();
    Q_SIGNAL void openMap65 ();

  private:
    void refresh ();
    QTabBar * bar_;
    QWidget * loRow_;
    QDoubleSpinBox * lo_;
    QWidget * map65_;
    QLabel * map65Text_;
    QLabel * clash_;
    QLabel * waiting_;
    QWidget * msk144_ {nullptr};
  };
}

#endif
