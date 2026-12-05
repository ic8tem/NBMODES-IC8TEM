#ifndef NBM_CROSSBAND_DIALOG_HPP
#define NBM_CROSSBAND_DIALOG_HPP

// IC8TEM-Claude (5/12, B2): finestra Strumenti › Crossband RX/TX (QO-100, RS-44, 160 m Asia,
// personale). Salva tutto sotto NBM/Crossband/...; la finestra principale rilegge con
// nbmCrossbandLoad () dopo OK.

#include <QDialog>
#include <QHash>
#include "NbmCrossband.hpp"

class QSettings;
class QComboBox;
class QDoubleSpinBox;
class QSpinBox;
class QLineEdit;
class QLabel;
class QGroupBox;
class QPushButton;

// coppia scelta (false = spenta) e la sua correzione RX in Hz (NBM/Crossband/RxCorrectionHz/<id>)
bool nbmCrossbandLoad (QSettings * settings, nbm::crossband::Profile * profile, qint64 * rxCorrectionHz);

class NbmCrossbandDialog final
  : public QDialog
{
  Q_OBJECT

public:
  explicit NbmCrossbandDialog (QSettings * settings, QWidget * parent = nullptr);

  // true se l'utente ha chiesto anche di portare la radio sul dial RX della coppia
  bool goToRx () const { return go_; }

private:
  void save ();
  void refresh ();
  nbm::crossband::Profile current (bool * on) const;

  QSettings * settings_;
  QComboBox * profile_;
  QGroupBox * custom_;
  QComboBox * kind_;
  QDoubleSpinBox * rxDial_;
  QDoubleSpinBox * value_;
  QDoubleSpinBox * txLow_;
  QDoubleSpinBox * txHigh_;
  QLineEdit * satName_;
  QLabel * valueLabel_;
  QSpinBox * rxCorr_;
  QLabel * info_;
  bool go_ {false};
  QPushButton * ok_ {nullptr};
  QPushButton * goButton_ {nullptr};
  QHash<QString, int> corr_;   // correzione RX per coppia (id -> Hz)
  QString corrId_;             // coppia di cui rxCorr_ mostra la correzione
};

#endif
