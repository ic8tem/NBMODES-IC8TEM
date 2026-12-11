#ifndef NBM_MS_MACROS_DIALOG_HPP
#define NBM_MS_MACROS_DIALOG_HPP

// IC8TEM-Claude (11/12, voce 148, IC8TEM: «per i modi MSKMS JT6M ISCAT JTMS prendi da MSHV il sistema delle macro»):
// finestra Strumenti › Macro MS, come la finestra Macros di MSHV (HvMakros): regione IARU 1/2/3, macro per rapporto,
// locatore o RSQ e numero progressivo, 7 macro per JTMS/FSK441/ISCAT/JT6M e 7 per MSKMS, coi pulsanti «macro di
// serie». Salva sotto NBM/MsMacros/...; la finestra principale rifa' Tx1-Tx6 dopo OK.

#include <QDialog>
#include "NbmFsk441Seq.hpp"

class QSettings;
class QLineEdit;
class QRadioButton;
class QSpinBox;

class NbmMsMacrosDialog final
  : public QDialog
{
  Q_OBJECT

public:
  explicit NbmMsMacrosDialog (QSettings * settings, QWidget * parent = nullptr);

private:
  void fillA ();   // macro di serie del gruppo JTMS/FSK441/ISCAT/JT6M per regione e tipo scelti
  void fillB ();   // macro di serie di MSKMS
  void save ();

  QSettings * settings_;
  QRadioButton * region_[3];
  QRadioButton * kind_[3];
  QLineEdit * a_[7];
  QLineEdit * b_[7];
  QLineEdit * rsq_;
  QSpinBox * serial_;
  QLineEdit * qrg_;
  bool loading_ {true};
};

#endif
