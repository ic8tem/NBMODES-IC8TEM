// NBMODES-IC8TEM - Bande programmate per FT8 (GPLv3)
// IC8TEM-Claude (4/12, JTDX-2): come il «Band scheduler» di JTDX, ma in versione leggera:
// per ogni ora UTC (0-23) una banda FT8 oppure «nessun cambio», e un interruttore generale.
// Il cambio vero e proprio lo fa la finestra principale (MainWindow::nbmBandScheduleTick,
// in mainwindow_bandhopping.cpp) allo scoccare del minuto, mai in TX o durante un QSO.
#ifndef NBM_BAND_SCHEDULE_HPP
#define NBM_BAND_SCHEDULE_HPP

#include <QDialog>
#include <QString>
#include <QStringList>

class QSettings;
class QCheckBox;
class QComboBox;

namespace nbm
{
  struct BandSchedule
  {
    bool on {false};
    QString band[24];              // nome banda («20m»); vuoto = nessun cambio in quell'ora

    void load (QSettings *);
    void save (QSettings *) const;
    QString bandForHour (int utcHour) const;
  };

  // IC8TEM-Claude (4/12, JTDX-2): finestra creata solo quando la si apre (WA_DeleteOnClose),
  // lavora su una copia e scrive nella tabella vera solo con OK
  class BandScheduleDialog : public QDialog
  {
    Q_OBJECT
  public:
    BandScheduleDialog (BandSchedule *, QStringList const& bands, QWidget * parent);
  Q_SIGNALS:
    void changed ();
  private:
    void apply ();
    BandSchedule * s_;
    QCheckBox * on_;
    QComboBox * combo_[24];
  };
}

#endif
