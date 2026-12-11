// NBMODES-IC8TEM - controllo della stazione (GPLv3)
// IC8TEM-Claude (10/12, voce 211, IC8TEM: «si procedi»): Aiuto › Controllo della stazione… e l'impronta di
// riferimento salvata alla prima chiusura regolare («Cosa è cambiato?»). Idea da Shack-Doctor di KF0OZX
// (github.com/BlueKF0OZX/Shack-Doctor), codice scritto da zero. Il controllo legge soltanto; niente gira finche'
// l'operatore non apre la finestra (costo nullo sui PC vecchi).
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmNtp.hpp"
#include "NbmStationCheck.hpp"

#include <QAction>
#include <QMenu>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>

extern qint32 g_iptt;

void MainWindow::nbmStationFill (nbm::station::Context& ctx)
{
  ctx.appName = QCoreApplication::applicationName ();
  ctx.iniPath = m_settings->fileName ();
  ctx.dataDir = m_config.writeable_data_dir ().absolutePath ();
  ctx.catPortType = m_config.nbm_cat_port_type ();
  ctx.inApp = true;
  ctx.ntp = [this] (double * offset) {
      if (!m_nbmNtp || !m_nbmNtp->valid ()) return false;
      *offset = m_nbmNtp->offsetSeconds ();
      return true;
    };
  ctx.log = [] (QString const& line) {LOG_INFO (line.toStdString ());};
  // IC8TEM-Claude (11/12, revisione voce 211): impostazioni lette dal QSettings del programma (mai un secondo
  // QSettings sullo stesso .ini) e nessuna raccolta mentre si trasmette
  ctx.settings = m_settings;
  ctx.busy = [this] {return g_iptt == 1 || m_transmitting || m_tune;};
}

void MainWindow::nbmStationCheckSetup ()
{
  auto * act = new QAction {tr ("Station check…"), this};
  act->setObjectName (QStringLiteral ("nbmActStationCheck"));
  act->setToolTip (tr ("Read-only check: COM ports, sound cards, other radio programs, Windows clock, UDP to the log, "
                       "and what changed since a session that worked"));
  connect (act, &QAction::triggered, this, [this] {
      nbm::station::Context ctx;
      nbmStationFill (ctx);
      LOG_INFO ("CONTROLLO STAZIONE aperto dall'operatore");
      nbm::station::showWindow (this, ctx);
    });
  ui->menuHelp->addAction (act);
  // prova a vista (solo --test-mode con NBM_TEST_GUI e NBM_TEST_STATION_CHECK): apre la finestra dopo l'avvio
  if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_GUI")
      && qEnvironmentVariableIsSet ("NBM_TEST_STATION_CHECK"))
    QTimer::singleShot (qMax (3, qEnvironmentVariableIntValue ("NBM_TEST_STATION_CHECK")) * 1000, act, &QAction::trigger);
}

// alla chiusura regolare: la prima volta salva l'impronta di radio, porte, audio e UDP (mai password)
void MainWindow::nbmStationReferenceAtClose ()
{
  nbm::station::Context ctx;
  nbmStationFill (ctx);
  if (nbm::station::saveReferenceIfMissing (ctx))
    LOG_INFO ("CONTROLLO STAZIONE: impronta di riferimento salvata alla prima chiusura regolare ("
              << nbm::station::referencePath (ctx).toStdString () << ")");
}
