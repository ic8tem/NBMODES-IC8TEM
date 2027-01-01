// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 927): limite alla TX senza operatore, spento di serie. Regole in NbmAwayLimit.hpp; qui i
// collegamenti con la finestra. Il watchdog della TX (tx_watchdog, m_idleMinutes) non cambia.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmAwayLimit.hpp"
#include "NbmPowerEvents.hpp"

#include <QApplication>
#include <QCursor>
#include <QTimer>

extern bool pounce;   // Wait and Pounce armato (mainwindow.cpp)

namespace
{
  // sull'applicazione: vede anche Impostazioni, Log, spettro e le altre finestre. C'e' solo a limite acceso
  class AwayProbe final : public QObject
  {
  public:
    AwayProbe (QObject * parent, nbm::away::Guard& guard) : QObject {parent}, guard_ (guard), last_ {QCursor::pos ()} {}
    bool eventFilter (QObject *, QEvent * e) override
    {
      if (nbm::away::isTouch (e, last_)) guard_.touch (nbm::power::uptimeMs ());
      return false;
    }
  private:
    nbm::away::Guard& guard_;
    QPoint last_;
  };
}

// ogni 500 ms, da nbmReconnectTick
void MainWindow::nbmAwayTick (qint64 now)
{
  if (m_closing) return;
  nbm::away::Now n;
  n.ms = now;
  n.limitMin = qBound (0, m_settings->value ("NBM/AwayLimitMin", 0).toInt (), nbm::away::kMaxMinutes);
  if ((n.limitMin > 0) != bool (m_nbmAwayProbe))
    {
      if (m_nbmAwayProbe) delete m_nbmAwayProbe.data ();
      else
        {
          m_nbmAwayProbe = new AwayProbe {this, m_nbmAway};
          qApp->installEventFilter (m_nbmAwayProbe);
        }
    }
  if (n.limitMin > 0)
    {
      n.beacon = m_mode == "WSPR" || m_mode == "FST4W";
      // da sole la accendono anche a TX spenta; quelle gia' bloccate da uno stop no
      bool const selfStarting = !m_nbmFaultTxHeld
        && ((nbmMaServing () && !m_nbmMaHalt) || (m_nbmHuntOn && !m_nbmHuntTxBlocked) || ui->DX_Call_Button->isChecked ()
            || m_nbmCallArm.state () != nbm::CallArmState::Off || m_bestSP.armed () || m_nbmWpStay.on || pounce);
      n.armed = nbmTxOnOrStarting () || selfStarting;
      n.inQso = nbmAwayInQso ();
      n.onAir = m_transmitting && !m_tune;
      n.periodS = m_TRperiod > 0 ? m_TRperiod : 15.;
    }
  switch (m_nbmAway.step (n))
    {
    case nbm::away::Step::None:
      break;
    case nbm::away::Step::Finish:
      LOG_INFO ("LIMITE SENZA OPERATORE: " << n.limitMin << " min senza mouse ne' tastiera su NBMODES, "
                << (n.inQso ? "finisco il QSO con " + m_hisCall.toStdString () : std::string {"finisco il messaggio in aria"})
                << " (al massimo " << nbm::away::finishCapMs (n.periodS) / 1000 << " s) e fermo la TX");
      break;
    case nbm::away::Step::Stop:
      nbmAwayStop (n.limitMin);
      break;
    case nbm::away::Step::Resume:
      LOG_INFO ("LIMITE SENZA OPERATORE: operatore tornato, il conto riparte"
                << (m_nbmFaultTxHeld ? "; la TX resta spenta fino ad Abilita TX" : ""));
      break;
    }
}

// Tx1 non e' ancora un QSO: chiamo, e nessuno ha risposto
bool MainWindow::nbmAwayInQso () const
{
  if (SpecOp::FOX == m_specOp) return !m_foxQSOinProgress.isEmpty ();
  if (m_nbmMaOn && nbmMaSlotsEffective () > 1) return !m_nbmMaSlots.isEmpty ();
  if (m_hisCall.isEmpty () || m_QSOProgress == CALLING || m_QSOProgress == REPLYING) return false;
  return m_auto || m_transmitting;   // dopo il 73 la TX si spegne da sola: QSO finito
}

void MainWindow::nbmAwayStop (int minutes)
{
  bool const txOn = nbmTxOnOrStarting ();
  LOG_WARN ("LIMITE SENZA OPERATORE: " << minutes << " min senza mouse ne' tastiera su NBMODES, "
            << (txOn ? "TX fermata" : "TX gia' spenta") << "; la riabilita solo l'operatore (Abilita TX)");
  nbmWpStayEnd ("limite senza operatore");
  nbmFaultTxHold ();
  m_nbmAwayHeld = true;
  if (txOn) requestTxStop (TxEvidence::TxStopReason::Watchdog);
  // Wait & Call e Wait and Pounce armati a TX spenta la accenderebbero loro, appena il mouse si muove: si spengono, come con Halt
  // TX. Dopo, non qui: nbmAwayRefuses arriva da dentro la scelta automatica, che li sta usando
  QTimer::singleShot (0, this, [this] {
    if (m_closing || !m_nbmAwayHeld) return;   // intanto l'operatore ha riacceso
    if (ui->DX_Call_Button->isChecked ()) ui->DX_Call_Button->click ();
    cancelAutomaticCQSelection ();
    check_button_color ();
  });
  m_nbmTxOffWhy = "limite di tempo senza operatore";
  nbmShowAlert (QStringLiteral ("away"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("Transmission stopped"),
                tr ("No mouse or keyboard on NBMODES for %1 minutes. Press Enable Tx to transmit again.").arg (minutes));
  QApplication::alert (this);
}

// A tempo scaduto niente accende la TX da solo (Reply via UDP, Wait & Reply, Aggancio...). Se qualcosa ci prova a TX gia' spenta
// l'operatore deve trovare scritto perche' non e' partita
bool MainWindow::nbmAwayRefuses ()
{
  if (!m_nbmAway.stopped ()) return false;
  if (!m_nbmFaultTxHeld) nbmAwayStop (qBound (0, m_settings->value ("NBM/AwayLimitMin", 0).toInt (), nbm::away::kMaxMinutes));
  return true;
}
