// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 838, IC8FAX): lo spot automatico del QSO appena messo a log. Le regole stanno in NbmAutoSpot.hpp;
// qui solo i dati di MainWindow. Si chiama solo da acceptQSO: QSO importati, scritti a mano nella finestra Log o ricevuti
// via UDP non passano di qua.
#include "mainwindow.h"

#include <QSettings>
#include <QStandardPaths>

#include "Configuration.hpp"
#include "Logger.hpp"
#include "widgets/NbmAutoSpot.hpp"
#include "widgets/NbmCluster.hpp"
#include "widgets/NbmClusterCall.hpp"

void MainWindow::nbmAutoSpot (nbm::autospot::Qso q)
{
  q.enabled = m_nbmCluster && m_settings->value (nbm::autospot::kKey, false).toBool ();
  if (!q.enabled) return;
  q.testMode = QStandardPaths::isTestModeEnabled () || qEnvironmentVariableIsSet ("NBM_TEST_GUI");
  q.fromFile = m_diskData;
  q.closing = m_nbmLogAtClose;
  q.dialKnown = nbmRigDialTrue ();
  q.dialKHz = m_operatingFrequency.rx () / 1000.0;
  q.clusterCall = nbm::clustercall::withoutSsid (m_nbmCluster->settings ().callsign);
  q.now = QDateTime::currentDateTimeUtc ();
  auto why = nbm::autospot::refusal (q);
  if (why.isEmpty ()) why = m_nbmCluster->sendAutoSpot (q.dialKHz, q.call, nbm::autospot::comment (q));
  if (why.isEmpty ()) LOG_INFO ("DX cluster: spot automatico di " << q.call << " a " << QString::number (q.dialKHz, 'f', 1) << " kHz");
  else LOG_INFO ("DX cluster: niente spot automatico di " << q.call << ": " << why);
}
