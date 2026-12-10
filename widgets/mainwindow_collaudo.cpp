// IC8TEM-Claude (4/12): build di collaudo mirato Multi Answer + MAP (opzione CMake NBM_COLLAUDO).
// Menu «Collaudo» e finestra con la checklist, aperta all'avvio. Nella build normale qui non c'e' nulla.
// Voce 135 (10/12): con NBM_COLLAUDO_ARIA lo stesso menu apre il collaudo in aria RX/TX guidato
// (IC-7300 + microHAM, widgets/NbmAirCheckupWindow), che legge soltanto: stato della radio, ALL.TXT, ADIF, WAV.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "nbm_variant.h"

#ifdef NBM_COLLAUDO
#include "Logger.hpp"
#include "widgets/NbmCollaudo.hpp"
#ifdef NBM_COLLAUDO_ARIA
#include "widgets/NbmAirCheckupWindow.hpp"
#endif

#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#endif

void MainWindow::nbmSetupCollaudo ()
{
#ifdef NBM_COLLAUDO
  if (m_nbmCollaudoWin) return;
  auto info = [this] {
      return QStringLiteral (NBM_APP_LABEL " " NBM_VERSION_STR "\n"
                             "Nominativo: %1 · radio: %2\n"
                             "Modo: %3 · frequenza: %4\n"
                             "Multi Answer: %5")
        .arg (m_config.my_callsign (), m_config.rig_name (), m_mode,
              ui->labDialFreq->text ().simplified (), m_nbmMaOn ? QStringLiteral ("acceso") : QStringLiteral ("spento"));
    };
#ifdef NBM_COLLAUDO_ARIA
  nbm::AirCheckupHooks hooks;
  hooks.version = QStringLiteral (NBM_APP_LABEL " " NBM_VERSION_STR);
  hooks.header = info;
  hooks.verboseDir = QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation);
  hooks.logDir = [this] {return m_config.writeable_data_dir ().absolutePath ();};
  hooks.saveDir = [this] {return m_config.save_directory ().absolutePath ();};
  hooks.adifPath = [this] {return m_config.adif_log_file_path ();};
  hooks.iniPath = [this] {return m_settings->fileName ();};
  hooks.saveMode = [this] {
      return ui->actionSave_all->isChecked () ? QStringLiteral ("all")
        : ui->actionSave_decoded->isChecked () ? QStringLiteral ("decoded") : QStringLiteral ("none");
    };
  hooks.setSaveMode = [this] (QString const& m) {
      if (m == QLatin1String ("all")) on_actionSave_all_triggered ();
      else if (m == QLatin1String ("decoded")) on_actionSave_decoded_triggered ();
      else on_actionNone_triggered ();
    };
  auto * air = nbm::AirCheckup::create (m_settings, hooks, this);
  m_nbmCollaudoWin = air->widget ();
  // stato della radio: solo lettura (gli stessi segnali che aggiornano la finestra principale)
  connect (&m_config, &Configuration::transceiver_update, m_nbmCollaudoWin, [air] (Transceiver::TransceiverState const& s) {
      air->rig (s.online (), static_cast<double> (s.frequency ()), static_cast<int> (s.mode ()), s.ptt (),
                s.power (), s.swr (), s.alc ());
    });
  connect (&m_config, &Configuration::transceiver_failure, m_nbmCollaudoWin, [air] (QString const& why) {air->failure (why);});
  auto * menu = new QMenu {QStringLiteral ("Collaudo"), this};
  auto * act = menu->addAction (QStringLiteral ("Collaudo in aria RX/TX (IC-7300 + microHAM)…"));
  connect (act, &QAction::triggered, this, [air] {air->open ();});
  menuBar ()->insertMenu (ui->menuHelp->menuAction (), menu);
  LOG_INFO ("COLLAUDO-ARIA: build " NBM_APP_LABEL " " NBM_VERSION_STR " avviata");
  QTimer::singleShot (3000, this, [air] {if (!QStandardPaths::isTestModeEnabled ()) air->open ();});
#else
  m_nbmCollaudoWin = new nbm::CollaudoWindow {m_settings, info,
      QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation),
      m_config.writeable_data_dir ().absolutePath (), this};
  auto * menu = new QMenu {QStringLiteral ("Collaudo"), this};
  auto * act = menu->addAction (QStringLiteral ("Checklist Multi Answer + MAP…"));
  connect (act, &QAction::triggered, this, [this] {
      m_nbmCollaudoWin->show ();
      m_nbmCollaudoWin->raise ();
      m_nbmCollaudoWin->activateWindow ();
    });
  menuBar ()->insertMenu (ui->menuHelp->menuAction (), menu);
  LOG_INFO ("COLLAUDO: build " NBM_APP_LABEL " " NBM_VERSION_STR " avviata");
  // si apre da sola poco dopo l'avvio, quando la finestra principale e' gia' al suo posto
  QTimer::singleShot (3000, this, [this] {
      if (m_nbmCollaudoWin && !QStandardPaths::isTestModeEnabled ()) m_nbmCollaudoWin->show ();
    });
#endif
#endif
}
