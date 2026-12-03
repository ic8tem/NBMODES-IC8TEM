// IC8TEM-Claude (4/12): build di collaudo mirato Multi Answer + MAP (opzione CMake NBM_COLLAUDO).
// Menu «Collaudo» e finestra con la checklist, aperta all'avvio. Nella build normale qui non c'e' nulla.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "nbm_variant.h"

#ifdef NBM_COLLAUDO
#include "Logger.hpp"
#include "widgets/NbmCollaudo.hpp"

#include <QAction>
#include <QMenu>
#include <QMenuBar>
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
}
