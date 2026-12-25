// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 769, DK5EW in Q65): a QSO finito le caselle del DX e i messaggi Tx1-Tx5 si vuotano da
// soli. Regole in NbmQsoDone.hpp. La scelta di WSJT-X «Cancella nominativo DX dopo
// il QSO» (Impostazioni) resta com'e': vuota appena il QSO entra nel log.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "astro.h"
#include "NbmBoxClear.hpp"
#include "NbmLogGuard.hpp"
#include "Logger.hpp"
#include "qt_helpers.hpp"

#include <QAction>
#include <QScopedValueRollback>

extern bool blocked;
extern bool keepTx5;
extern qint32 g_iptt;

namespace
{
  char const * const clearKey = "NBM/ClearAfterQso";
}

// ☰ › Automatismi
QAction * MainWindow::nbmClearAfterQsoAction ()
{
  if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActClearAfterQso"))) return a;
  auto * a = new QAction {tr ("Clear the DX call and Tx1-Tx5 after the QSO (Q65)"), this};
  a->setObjectName (QStringLiteral ("nbmActClearAfterQso"));
  a->setCheckable (true);
  a->setChecked (m_settings->value (clearKey, true).toBool ());
  a->setToolTip (tr ("In Q65, once the QSO is in the log and closed with 73, the call, the locator and Tx1-Tx5 are cleared by themselves"));
  connect (a, &QAction::toggled, this, [this] (bool on) {m_settings->setValue (clearKey, on);});
  return a;
}

// parte il mio messaggio finale (RR73 o 73, anche ripetuto)
void MainWindow::nbmQsoDoneFinalSent (QStringList const& words)
{
  if (m_mode != "Q65" || m_hisCall.isEmpty ()) return;
  bool const cq = m_nbmCqRun || (m_nbmDone.cq && m_nbmDone.call == m_hisCall);
  m_nbmDone = {};
  m_nbmDone.call = m_hisCall;
  m_nbmDone.my73 = !words.contains (QStringLiteral ("RR73"));
  m_nbmDone.trPeriod = m_TRperiod;
  m_nbmDone.startMs = qt_truncate_date_time_to (QDateTime::currentDateTimeUtc (), qRound (m_TRperiod * 1000.0)).toMSecsSinceEpoch ();
  m_nbmDone.cq = cq;
  m_nbmDoneBand = nominalRxBand ();
  m_nbmCqRun = false;
}

void MainWindow::nbmQsoDoneHeard (QString const& message)
{
  if (m_mode != "Q65") return;
  if (!m_nbmDone.valid () && m_ntx == 4 && !m_hisCall.isEmpty ())
    {
      // col mio RRR il finale e' il suo 73
      nbm::qsodone::Final f;
      f.call = m_hisCall;
      if (message.simplified ().section (' ', 2, 2) != QLatin1String ("73")
          || nbm::qsodone::heard (f, message, m_config.my_callsign ()) != nbm::qsodone::Heard::Done) return;
      nbmQsoDoneFinalSent ({QStringLiteral ("RR73")});
    }
  auto const h = nbm::qsodone::heard (m_nbmDone, message, m_config.my_callsign ());
  if (h == nbm::qsodone::Heard::Again && !m_nbmDone.asksAgain && !m_nbmDone.his73)
    LOG_INFO ("FINE QSO: " << m_nbmDone.call.toStdString () << " chiede ancora il messaggio finale: caselle e messaggi restano");
  nbm::qsodone::note (m_nbmDone, h);
}

void MainWindow::nbmQsoDoneClear ()
{
  LOG_INFO ("FINE QSO: " << m_nbmDone.call.toStdString () << " finito e nel log: nominativo, locatore e Tx1-Tx5 vuotati");
  m_nbmDone.cleared = true;
  QScopedValueRollback<bool> clearing {blocked, true};
  if (keepTx5 && nbm::box::callsStation (ui->tx5->currentText (), m_nbmDone.call)) ui->tx5->setCurrentText (QString {});
  m_QSOProgress = CALLING;   // clearDX spegne la TX fuori da CALLING: qui o e' gia' spenta o chiama CQ
  clearDX ();
  ui->dxGridEntry->clear ();
}

// una volta al secondo
void MainWindow::nbmQsoDoneTick ()
{
  if (!m_nbmDone.valid ()) return;
  if (m_mode != "Q65" || m_TRperiod != m_nbmDone.trPeriod || nominalRxBand () != m_nbmDoneBand
      || (!m_hisCall.isEmpty () && m_hisCall != m_nbmDone.call))
    {
      m_nbmDone = {};   // un altro QSO, modo o banda
      return;
    }
  nbm::qsodone::Now n;
  n.ms = QDateTime::currentMSecsSinceEpoch ();
  n.sameContact = m_hisCall == m_nbmDone.call;
  n.transmitting = m_transmitting || m_tune || g_iptt == 1 || m_tx_when_ready;
  // voce 788: solo a CQ gia' partito e col Tx6 uguale a quello in aria: la pulizia non tocca la trasmissione
  // Con la correzione Doppler permessa in TX il locatore del DX decide la frequenza: li' si aspetta la fine del CQ
  bool const dopplerInTx = m_config.tx_frequency_corrections_allowed () && m_astroWidget && m_astroWidget->doppler_tracking ();
  n.cqOnAir = !dopplerInTx && m_transmitting && !m_tune && m_auto && m_ntx == 6 && m_QSOProgress == CALLING
    && m_currentMessage.startsWith (QLatin1String ("CQ ")) && m_currentMessage.trimmed () == ui->tx6->text ().trimmed ();
  n.autoTx = m_auto;
  n.ntx = m_ntx;
  n.decoding = decoderBusy ();
  n.otherDriver = nbmMaServing () || SpecOp::Q65_PILEUP == m_specOp || SpecOp::FOX == m_specOp || SpecOp::HOUND == m_specOp
    || m_nbmWeakRr73.left > 0 || ui->DX_Call_Button->isChecked () || m_nbmCallArm.state () != nbm::CallArmState::Off;
  auto const& c = m_qsoCompletion;
  bool const mine = c && c->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod);
  // gia' nel log da meno di 10 minuti (V11): nessuna registrazione nuova, ma il QSO c'e'
  n.logged = mine && c->logState != QsoCompletion::LogState::None ? c->logState == QsoCompletion::LogState::Accepted
    : !(mine && c->nbmDeclined) && nbm::logguard::recentlyLogged (m_nbmLogGuard, m_nbmDone.call, nbmLogBandNow (), nbmLogModeNow (), n.ms);

  n.enabled = m_settings->value (clearKey, true).toBool ();
  if (nbm::qsodone::clearNow (m_nbmDone, n)) nbmQsoDoneClear ();
  nbmQsoDoneCq (n);   // voce 770
}
