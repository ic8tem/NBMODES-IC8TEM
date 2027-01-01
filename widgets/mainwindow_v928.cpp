// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 928, IC8TEM: «Resta aperto»): decoder WSPR guasto o mancante. Regole in NbmWsprdFault.hpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmWsprdFault.hpp"

#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QSplashScreen>

namespace
{
#ifdef Q_OS_WIN
  constexpr bool nbmWindows = true;
#else
  constexpr bool nbmWindows = false;
#endif
}

// Ogni 500 ms, in tutti i modi e coi file WAV. Un PC lento ci mette piu' di un periodo; dieci minuti (cinque periodi) vuol dire che
// wsprd non risponde piu': si chiude, e finished libera la decodifica. Se no resterebbero sordi anche gli altri modi
void MainWindow::nbmWsprdTick (qint64 now)
{
  if (m_closing) return;
  if (DecodeOwner::Wsprd == m_decodeOwner && QProcess::NotRunning != p1.state () && now - m_nbmWsprdStartMs > 600000)
    {
      LOG_WARN ("WSPR: il decoder non risponde da 10 minuti, lo chiudo");
      m_nbmWsprdStartMs = now;
      p1.kill ();
    }
  // lasciato il WSPR l'avviso non serve; al ritorno, se e' ancora guasto, si rida'
  if (m_mode != "WSPR" && m_nbmWsprdSeries.worked ())
    {
      m_nbmWsprdWhy.clear ();
      nbmClearAlert (QStringLiteral ("wsprd"));
    }
}

// txStopped falso: l'operatore ha riacceso la TX col decoder ancora guasto
void MainWindow::nbmWsprdAlert (bool txStopped)
{
  auto text = m_nbmWsprdWhy + QLatin1Char ('\n') + tr ("NBMODES tries again at every period.");
  if (txStopped) text += QLatin1Char (' ') + tr ("Transmission is stopped: press Enable Tx to start it again.");
  nbmShowAlert (QStringLiteral ("wsprd"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("WSPR decoder not working"),
                text, txStopped ? nbm::alerts::kFrontMs : 0);
}

// p1 non e' partito (startError), o e' uscito
void MainWindow::nbmWsprdDone (bool startError, int exitCode, bool crashed)
{
  if (m_closing || m_nbmDecoderLost) return;
  using nbm::wsprdfault::Outcome;
  bool const finished = !startError && m_nbmWsprdFinished;
  auto const errors = startError ? QString {} : QString::fromLocal8Bit (p1.readAllStandardError ()).simplified ().right (300);
  switch (nbm::wsprdfault::outcome (finished, exitCode, crashed))
    {
    case Outcome::FineButExit:
      LOG_WARN ("WSPR: decodifica finita, poi il decoder e' uscito male (codice " << exitCode << (crashed ? ", crash" : "")
                << ") " << errors.toStdString ());
      Q_FALLTHROUGH ();
    case Outcome::Fine:
      if (m_nbmWsprdSeries.worked ())
        {
          LOG_INFO ("WSPR: il decoder funziona di nuovo");
          m_nbmWsprdWhy.clear ();
          nbmClearAlert (QStringLiteral ("wsprd"));
          if (m_nbmWsprdBox) m_nbmWsprdBox->close ();
          // il riquadro di prima sparisce: senza questo il beacon resterebbe spento senza dire perche'
          if (m_nbmFaultTxHeld)
            nbmShowAlert (QStringLiteral ("txheld"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("Transmission stopped"),
                          tr ("The WSPR decoder works again. Transmission is stopped: press Enable Tx to start it again."));
        }
      return;
    case Outcome::Failed:
      break;
    }

  auto const exe = nbm::decmissing::exeFile (p1.program (), nbmWindows);
  auto const cause = nbm::decmissing::cause (startError, !startError, exitCode, QFileInfo::exists (exe));
  auto const file = nbm::decmissing::Cause::Dll == cause ? nbmMissingDllText (exe, exitCode) : QDir::toNativeSeparators (exe);
  auto const why = startError ? p1.errorString () : tr ("Subprocess failed with exit code %1").arg (exitCode)
    + (errors.isEmpty () ? QString {} : QStringLiteral (": ") + errors);
  bool const first = m_nbmWsprdSeries.failed ();
  LOG_WARN ("WSPR: decoder guasto (" << m_nbmWsprdSeries.count () << " di fila, "
            << (nbm::decmissing::Cause::None == cause ? "" : "file mancante o bloccato, ") << file.toStdString () << "): "
            << why.toStdString () << (crashed ? ", crash" : "") << ". Riprovo al periodo dopo");

  // La decodifica torna libera, come alla fine normale: se no nessun modo decodificherebbe piu'
  m_nWSPRdecodes = 0;
  m_RxLog = 0;
  m_bDecoded = false;
  ndecodes_label.setText (QStringLiteral ("0"));
  ui->DecodeButton->setChecked (false);
  if (m_diskData) m_startAnother = m_loopall = false;   // file WAV in fila: non uno dopo l'altro col decoder guasto
  else killFileTimer.start (45 * 1000);                 // il WAV del periodo si cancella come sempre
  if (DecodeOwner::Wsprd == m_decodeOwner) endDecode (DecodeOwner::Wsprd, DecodeEndState::Aborted);

  // solo il primo; e il modo puo' essere gia' cambiato: la TX degli altri modi continua
  if (!first || m_mode != "WSPR") return;
  bool const stopTx = nbmTxOnOrStarting () || m_beaconTxController.autoEnabled ();
  if (stopTx)
    {
      nbmFaultTxHold ();
      requestTxStop (TxEvidence::TxStopReason::Error);
      LOG_WARN ("WSPR: TX e beacon fermati, li riaccende l'operatore (Abilita TX)");
    }
  m_nbmWsprdWhy = nbm::decmissing::Cause::None == cause ? why : tr ("A decoder file is missing or blocked: %1").arg (file);
  nbmWsprdAlert (stopTx);
  // file mancante: la spiegazione della voce 496, in una finestra che non ferma niente
  if (nbm::decmissing::Cause::None == cause || m_automated_test || m_nbmWsprdBox) return;
  if (m_splash && m_splash->isVisible ()) m_splash->hide ();
  auto * box = new QMessageBox {QMessageBox::Warning, tr ("Decoder file missing"),
                                nbm::decmissing::popupText (nbm::decmissing::thisOs (), file), QMessageBox::Close, this};
  box->setAttribute (Qt::WA_DeleteOnClose);
  box->setModal (false);
  m_nbmWsprdBox = box;
  box->show ();
}
