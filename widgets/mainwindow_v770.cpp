// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 770, DK5EW in Q65: «stay in CQ after QSO finished without activate TX again»): finito il QSO la TX
// torna sul CQ, solo se l'operatore l'ha scelto (spento di serie) e stava chiamando CQ. Regole in NbmQsoDone.hpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "qt_helpers.hpp"

#include <QAction>

namespace
{
  char const * const cqKey = "NBM/CqAfterQso";
}

// ☰ › Automatismi
QAction * MainWindow::nbmCqAfterQsoAction ()
{
  if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActCqAfterQso"))) return a;
  auto * a = new QAction {tr ("After a QSO go back to CQ by itself (Q65)"), this};
  a->setObjectName (QStringLiteral ("nbmActCqAfterQso"));
  a->setCheckable (true);
  a->setChecked (m_settings->value (cqKey, false).toBool ());
  a->setToolTip (tr ("In Q65, if you were calling CQ, after the QSO Enable Tx comes back on with CQ. Transmits. Halt Tx stops it and the Tx watchdog keeps counting"));
  connect (a, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue (cqKey, on);
      if (!on) m_nbmDone.cq = false;
    });
  return a;
}

// parte un CQ: da qui un QSO chiuso puo' tornare al CQ
void MainWindow::nbmQsoDoneCqSent ()
{
  m_nbmCqRun = m_mode == "Q65" && m_auto;
  m_nbmCqRunDial = m_operatingFrequency.rx ();
}

// Halt TX, Abilita TX tolta dall'operatore, watchdog, guasto: niente CQ da solo. La pulizia invece resta
void MainWindow::nbmQsoDoneStop ()
{
  m_nbmCqRun = m_nbmDone.cq = false;
}

void MainWindow::nbmQsoDoneCq (nbm::qsodone::Now n)
{
  if (!m_nbmDone.cq) return;
  auto const dial = m_operatingFrequency.rx ();
  n.enabled = m_settings->value (cqKey, false).toBool () && !m_nbmMaHalt && !m_tx_watchdog
    && nbm::shown (ui->cbAutoSeq) && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ()
    && (dial > m_nbmCqRunDial ? dial - m_nbmCqRunDial : m_nbmCqRunDial - dial) <= 10000;
  auto const step = nbm::qsodone::cqStep (m_nbmDone, n);
  if (step == nbm::qsodone::Cq::Wait) return;
  m_nbmDone.cq = false;
  if (step == nbm::qsodone::Cq::Drop) return;
  selectTx6Message ();
  m_QSOProgress = CALLING;
  auto_tx_mode (true);
  LOG_INFO ("FINE QSO: " << m_nbmDone.call.toStdString () << " finito, " << (m_auto ? "torno al CQ" : "CQ non ripreso: la TX non si puo' accendere"));
}
