#include "Logger.hpp"
#include "mainwindow.h"
#include "MessageBox.hpp"
#include "TxOutputFaultPolicy.hpp"
#include "NbmTxMessage.hpp"
#include <QProcess>
#include <QStringList>
#include <QSplashScreen>
#include <QStatusBar>
#include <QTimer>
#include <QDateTime>

void MainWindow::showSoundInError(const QString& errorMsg)
{
  m_nbmRxByName = true;   // voce 571: vedi nbmResumeRxAudio
  if (m_splash && m_splash->isVisible ()) m_splash->hide ();
  // IC8TEM-Claude (22/12, voci 551 e 571): la scheda resta scelta dopo un errore e la serie di riavvii continua: il
  // riquadro si mostra una volta per serie, non a ogni tentativo, e mai a Monitor spento, quando nessuno riavvia la scheda
  // (regola in nbm::audiostall::noticeForInputError)
  using nbm::audiostall::Notice;
  int const n = m_nbmAudioReconnect.attempts ();
  auto const notice = nbm::audiostall::noticeForInputError (m_monitoring, m_nbmAudioReconnect.retrying (), n,
                                                            nbm::Reconnect::shouldLog (n));
  if (Notice::LogOnly == notice)
    LOG_WARN ("Scheda audio: errore in ingresso \"" << errorMsg.toStdString () << "\""
              << (m_monitoring ? ": riavvio automatico gia' in corso" : ": Monitor spento, si riapre quando lo si accende"));
  if (Notice::Banner != notice) return;
  // IC8TEM-Claude (9/12, voce 31): niente finestra bloccante; il riquadro rosso resta e la scheda audio si
  // riavvia da sola ogni 5 s (nbmReconnectTick), in ricezione e mai durante la trasmissione
  LOG_WARN ("Scheda audio: errore in ingresso \"" << errorMsg.toStdString () << "\": riavvio automatico ogni 5 s");
  nbmShowAlert (QStringLiteral ("soundin"), nbm::alerts::Rank::NoAudio, nbm::alerts::Kind::State, tr ("Error in Sound Input"),
                errorMsg + QStringLiteral ("\n") + tr ("NBMODES restarts the sound card by itself every 5 s."));
  m_nbmAudioReconnect.failed (nbm::power::uptimeMs ());   // voce 495: stesso tempo di nbmReconnectTick
}

void MainWindow::showSoundOutError(TxEvidence::TxOutputError const& error)
{
  TxEvidence::TxPlaybackContext active;
  if (m_txEvidenceSession == m_txEvidenceSourceSession)
    active = {m_txEvidenceSession, m_txEvidenceGeneration};
  bool const jtty = m_jttyTxLifecycle.active () || !m_jttyTransmitQueue.empty ();
  auto const action = TxOutputFaultPolicy::decide (error, active, jtty);
  if (action == TxOutputFaultPolicy::Action::Ignore) return;

  auto const& errorMsg = error.message;
  LOG_WARN ("Audio in uscita: errore \"" << errorMsg.toStdString () << "\""
            << (action == TxOutputFaultPolicy::Action::Stop ? ": TX fermata, la riaccende l'operatore" : ""));
  noteTxStopReason (TxEvidence::TxStopReason::Error);
  if (action == TxOutputFaultPolicy::Action::Stop)
    {
      nbmFaultTxHold ();   // voce 651: come per la ROS (voce 396), senza scheda audio niente la riaccende da solo
      requestTxStop (TxEvidence::TxStopReason::Error);
    }
  // IC8TEM-Claude (22/12, voci 551 e 571): la scheda di trasmissione resta scelta e si cerca per nome; WSJT-X la cancellava
  // e la TX restava muta fino alle Impostazioni anche dopo il ritorno della scheda. La cerca nbmReconnectTick appena il PTT e'
  // abbassato (voce 593): qui la radio trasmette ancora, e l'elenco puo' fermare la finestra mezzo secondo
  m_nbmTxCardLost = true;
  m_nbmTxCardCheckMs = 0;
  if (jtty) {
    m_jttyQueueNotice = errorMsg;
    updateJttySendButton ();
  }
  if (m_splash && m_splash->isVisible ()) m_splash->hide ();
  // IC8TEM-Claude (22/12, voce 651): con la TX che continua (un vuoto nell'audio) solo il riquadro rosso: la finestra copriva
  // Halt TX a radio in aria. Resta finche' l'operatore lo chiude: la scheda non e' persa, e nbmReconnectTick lo toglierebbe
  // dopo 15 s anche a chi non guardava
  if (!TxOutputFaultPolicy::opensDialog (action))
    {
      nbmShowAlert (QStringLiteral ("txgap"), nbm::alerts::Rank::Info, nbm::alerts::Kind::Once,
                    tr ("Error in Sound Output"), errorMsg, nbm::alerts::kFrontMs);
      return;
    }
  // voce 594: l'avviso resta in elenco finche' nbmReconnectTick non ritrova la scheda
  nbmShowAlert (QStringLiteral ("soundout"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State,
                tr ("Error in Sound Output"), errorMsg, nbm::alerts::kFrontMs);
  // voce 651: a finestra aperta la TX non si riaccende
  nbm::txmsg::Hold const hold {m_nbmTxMessages};
  MessageBox::critical_message (this, tr ("Error in Sound Output"), errorMsg);
}

void MainWindow::showStatusMessage(const QString& statusMsg)
{
  statusBar()->showMessage(statusMsg, 5000);
}

// voce 581: come sopra, per un rifiuto o un errore (in rosso, tranne che nella barra della vista JTDX: li' com'era)
void MainWindow::showStatusRefusal (QString const& statusMsg)
{
  nbmRefuse (statusMsg, 5000);
}

// Like showStatusMessage, but with the whole bar red until the message
// expires or is replaced, for refusals an operator would otherwise miss.
void MainWindow::showStatusWarning(const QString& statusMsg)
{
  auto * const bar = statusBar ();
  if (m_statusWarningConnection) {
    disconnect (m_statusWarningConnection);
  } else {
    m_statusBarStyleBeforeWarning = bar->styleSheet ();
  }
  bar->setStyleSheet (m_statusBarStyleBeforeWarning
                      + QStringLiteral ("QStatusBar{background-color: #ff6666; color: #000000;}"));
  nbmRefuse (statusMsg, 8000);
  // Connected after showMessage, so only a later change restores the style.
  m_statusWarningConnection = connect (bar, &QStatusBar::messageChanged, this, [this, bar] {
    disconnect (m_statusWarningConnection);
    m_statusWarningConnection = {};
    bar->setStyleSheet (m_statusBarStyleBeforeWarning);
  });
}

bool MainWindow::subProcessFailed (QProcess * process, int exit_code, QProcess::ExitStatus status)
{
  return subProcessFailed (process->program (), process->arguments (), exit_code, status,
                           m_valid && (exit_code || QProcess::NormalExit != status)
                           ? process->readAllStandardError () : QByteArray {});
}

bool MainWindow::subProcessFailed (QString const& program, QStringList const& processArguments,
                                   int exit_code, QProcess::ExitStatus status,
                                   QByteArray const& standardError)
{
  if (m_valid && (exit_code || QProcess::NormalExit != status))
    {
      QStringList arguments;
      for (auto argument: processArguments)
        {
          if (argument.contains (' ')) argument = '"' + argument + '"';
          arguments << argument;
        }
      if (m_splash && m_splash->isVisible ()) m_splash->hide ();
      MessageBox::critical_message (this, tr ("Subprocess Error")
                                    , tr ("Subprocess failed with exit code %1")
                                    .arg (exit_code)
                                    + QStringLiteral ("\n\n") + tr ("NBMODES will now close.")   // voce 651: lo fa chi chiama
                                    , tr ("Running: %1\n%2")
                                    .arg (program + ' ' + arguments.join (' '))
                                    .arg (QString {standardError}));
      return true;
    }
  return false;
}

void MainWindow::subProcessError (QProcess * process, QProcess::ProcessError)
{
  subProcessError (process->program (), process->arguments (), process->errorString ());
}

void MainWindow::subProcessError (QString const& program, QStringList const& processArguments,
                                  QString const& detail)
{
  if (m_valid)
    {
      nbmDecoderLostStopTx ();   // voce 604: qui sotto un messaggio aspetta l'operatore, poi NBMODES si chiude
      // IC8TEM-Claude (18/12, voce 496 pezzo 4, IC8TEM: «Spiego cosa fare»): se l'eseguibile (es. wsprd) manca, per
      // esempio in quarantena dall'antivirus, il popup spiega quale file e cosa fare invece del messaggio di sistema
      if (nbmProcessFileMissing (program))
        {
          m_valid = false;              // ensures exit if still constructing
          QTimer::singleShot (0, this, SLOT (close ()));
          return;
        }
      QStringList arguments;
      for (auto argument: processArguments)
        {
          if (argument.contains (' ')) argument = '"' + argument + '"';
          arguments << argument;
        }
      if (m_splash && m_splash->isVisible ()) m_splash->hide ();
      MessageBox::critical_message (this, tr ("Subprocess error")
                                    , tr ("Running: %1\n%2")
                                    .arg (program + ' ' + arguments.join (' '))
                                    .arg (detail)
                                    + QStringLiteral ("\n\n") + tr ("NBMODES will now close."));   // voce 651
      m_valid = false;              // ensures exit if still constructing
      QTimer::singleShot (0, this, SLOT (close ()));
    }
}
