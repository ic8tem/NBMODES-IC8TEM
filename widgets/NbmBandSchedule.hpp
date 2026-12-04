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
#include <QtGlobal>

#include "QsoProgress.hpp"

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

  // IC8TEM-Claude (4/12, prove simulate): la decisione «cambio banda adesso?» di
  // MainWindow::nbmBandScheduleTick, spostata qui in funzioni pure senza cambiarla,
  // così si prova con orologio e stato finti senza la finestra principale

  // attività vista a ogni minuto: TX abilitato/in corso, oppure QSO appena impostato
  // (stato o nominativo DX cambiati, con stato diverso da CQ) -> busyMs = nowMs.
  // lastQso nullo = primo giro: memorizza lo stato senza contarlo come attività
  void bandScheduleNoteActivity (qint64 & busyMs, QString & lastQso, qint64 nowMs,
                                 bool txActive, QsoProgress progress, QString const& dxCall);

  // QSO ancora aperto: stato di sequenza diverso da CQ e da 73, e attività negli ultimi 3 minuti
  bool bandScheduleQsoOpen (QsoProgress progress, qint64 nowMs, qint64 busyMs);

  struct BandScheduleStep
  {
    enum Kind
    {
      Off,            // programma spento o modo diverso da FT8
      WaitBoundary,   // timer in anticipo sul minuto: riprovare fra retryInMs
      AlreadyDone,    // ora già sistemata
      Settled,        // nessun cambio previsto o già sulla banda giusta: segnare l'ora come fatta
      Pending         // serve il cambio a target (se nessun blocco)
    };
    Kind kind {Off};
    int hour {-1};
    int retryInMs {0};
    QString target;
  };
  BandScheduleStep bandScheduleStep (BandSchedule const&, bool modeIsFt8, qint64 nowMs,
                                     int doneHour, QString const& currentBand);

  // blocchi del cambio, nello stesso ordine di priorità del motivo scritto nel log;
  // i valori di default vogliono dire «nessun blocco»
  struct BandScheduleBlockers
  {
    bool monitoring {true};
    bool radioModeYielded {false};
    bool transmitting {false};
    bool tune {false};
    bool txEnabled {false};
    bool qsoOpen {false};
    bool multiAnswerInQso {false};
    bool huntActive {false};
    bool bandHopping {false};
    bool recoveryRequired {false};
    bool changeAllowed {true};
  };
  // nullptr = via libera, altrimenti il motivo del rinvio (testo del log)
  char const * bandScheduleBlockReason (BandScheduleBlockers const&);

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
