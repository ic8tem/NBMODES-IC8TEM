// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 496): comportamenti anomali, secondo giro (decisioni di IC8TEM del 18/12 mattina).
//  1. decoder che si chiude da solo: «Riavvio da solo» (regola in widgets/NbmDecoderRestart.hpp).
// Le decisioni sono funzioni pure con i loro test; qui solo i collegamenti con la finestra.
#include "mainwindow.h"
#include "Configuration.hpp"
#include "DecDataMutex.hpp"
#include "Logger.hpp"
#include "Audio/WavFile.hpp"
#include "NbmDecoderRestart.hpp"
#include "NbmSupportBundle.hpp"
#include <QDateTime>
#include <QDir>
#include <QMessageBox>
#include <QPointer>
#include <QStandardPaths>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <memory>
#include <vector>

extern dec_data_t& dec_data;   // widgets/mainwindow.cpp

// ---------------------------------------------------------------------------------------------------------------------
// 1. Decoder che si chiude da solo
// IC8TEM-Claude (18/12, voce 496, IC8TEM: «Riavvio da solo»): prima un'uscita del decoder dopo l'avvio (codice diverso
// da 0 o crash come 0xC0000005) mostrava «Subprocess failed» e chiudeva NBMODES. Ora si riavvia subito con la stessa
// strada del decoder bloccato (requestDecoderRestart: abortJt9Transaction chiude la decodifica in corso, poi
// Session::reset rimette la memoria condivisa allo stato iniziale prima di lanciare il decoder nuovo), una riga nel
// registro verboso con codice e fine dello stderr, il WAV del periodo nella cartella per l'assistenza (quella dello zip
// della voce 487: Desktop, o NBM_SUPPORT_BUNDLE_DIR) e l'avviso solo dalla terza uscita in 10 minuti.
void MainWindow::nbmDecoderExited (DecoderBackend::Failure const& failure)
{
  if (!m_nbmDecExitClock.isValid ()) m_nbmDecExitClock.start ();
  auto const d = nbm::decrestart::onExit (m_nbmDecExit, m_nbmDecExitClock.elapsed (), m_closing);
  if (!d.restart) return;
  auto const err = QString::fromLocal8Bit (m_decoderBackend->diagnosticsTail ()).simplified ().right (300);
  LOG_WARN (QString {"DECODER: uscito da solo (codice %1 = 0x%2%3), %4 volte negli ultimi 10 minuti: lo riavvio. "
                     "Modo %5, stderr: %6"}
              .arg (failure.code).arg (quint32 (failure.code), 8, 16, QLatin1Char {'0'})
              .arg (failure.crashed ? QStringLiteral (", crash") : QString {})
              .arg (d.inWindow).arg (m_mode)
              .arg (err.isEmpty () ? QStringLiteral ("(vuoto)") : err));
  if (d.saveWav) nbmDecoderExitWav ();
  m_nbmDecExitPending = true;   // fino a quando il decoder nuovo e' pronto (vedi nbmDecoderReplacementFailed)
  m_nbmDecStartRetries = 0;
  if (d.delayMs > 0)
    {
      // revisione: freno se esce di continuo. Durante l'attesa niente decodifiche (available () vuole il processo
      // vivo); la decodifica FT8 rimasta in sospeso si scarta, potrebbe essere proprio quella che lo fa cadere
      LOG_WARN ("DECODER: esce di continuo, riavvio fra " << d.delayMs / 1000 << " s");
      QTimer::singleShot (d.delayMs, this, [this] {
          cancelPendingFt8Decode ("decoder exited repeatedly (voce 496)");
          nbmDecoderExitRestart (0);
        });
    }
  else
    // fuori dal segnale finished del processo morto: il decoder nuovo parte al giro successivo degli eventi
    QTimer::singleShot (0, this, [this] {nbmDecoderExitRestart (0);});
  if (d.warn)
    {
      // avviso leggero: non modale, la finestra resta libera e la decodifica e' gia' ripartita
      auto * box = new QMessageBox {QMessageBox::Warning, tr ("Decoder restarted"),
                                    tr ("The decoder closed by itself %1 times in the last 10 minutes. NBMODES restarted it "
                                        "each time and decoding goes on.\n\nIf it keeps happening, create the support "
                                        "package (Help menu) and send it to IC8TEM together with the WAV files "
                                        "\"NBMODES-decoder-...wav\" saved in the same folder.").arg (d.inWindow),
                                    QMessageBox::Ok, this};
      box->setAttribute (Qt::WA_DeleteOnClose);
      box->setModal (false);
      box->show ();
    }
  else
    showStatusMessage (tr ("Decoder closed by itself: restarted"));
}

void MainWindow::nbmDecoderExitRestart (int tries)
{
  if (m_closing) return;
  // gia' ripartito o in partenza. Non basta running (): dopo un avvio scaduto (StartTimeout) il processo e' vivo ma
  // non pronto, e va fermato e rilanciato da restart ()
  if (m_decoderBackend->restartInProgress () || m_decoderBackend->available ()) return;
  // requestDecoderRestart non riavvia mentre WSPR (wsprd) ha la decodifica: si riprova ogni 2 s, per al massimo 5 minuti
  if (DecodeOwner::Wsprd == m_decodeOwner)
    {
      if (tries < 150) QTimer::singleShot (2000, this, [this, tries] {nbmDecoderExitRestart (tries + 1);});
      else LOG_WARN ("DECODER: non riavviato, WSPR occupa la decodifica da 5 minuti");
      return;
    }
  requestDecoderRestart ("decoder exited by itself (voce 496)");
}

// IC8TEM-Claude (18/12, voce 496, revisione): il decoder nuovo non riesce a partire dopo un'uscita da solo (es. memoria
// che manca su un PC da 4 GB). Prima: messaggio sull'avvio e chiusura di NBMODES; ora altri tentativi dopo 5, 15 e 60 s,
// poi il comportamento di prima. Vero se il guasto e' stato preso qui
bool MainWindow::nbmDecoderReplacementFailed (DecoderBackend::Failure const& failure)
{
  using Kind = DecoderBackend::Failure::Kind;
  bool const startup = Kind::StartError == failure.kind || Kind::StartExit == failure.kind
    || Kind::StartTimeout == failure.kind || Kind::HandshakeInvalid == failure.kind
    || Kind::HandshakeRefused == failure.kind || Kind::HandshakeMalformed == failure.kind;
  if (!startup || !m_nbmDecExitPending || m_closing || m_automated_test) return false;
  auto const delay = nbm::decrestart::startRetryDelayMs (++m_nbmDecStartRetries);
  if (delay <= 0)
    {
      LOG_WARN ("DECODER: dopo l'uscita da solo non riparte neanche al tentativo " << m_nbmDecStartRetries
                << " (tipo " << int (failure.kind) << ", codice " << failure.code << "): messaggio come prima");
      m_nbmDecExitPending = false;
      return false;
    }
  LOG_WARN ("DECODER: il decoder nuovo non e' partito (tipo " << int (failure.kind) << ", codice " << failure.code
            << ", " << failure.reason.toStdString () << "), nuovo tentativo fra " << delay / 1000 << " s");
  showStatusMessage (tr ("Decoder closed by itself: restarted"));
  QTimer::singleShot (delay, this, [this] {nbmDecoderExitRestart (0);});
  return true;
}

// WAV del periodo (gli ultimi m_TRperiod secondi di dec_data.d2, come «Salva tutto»), scritto fuori dalla finestra
void MainWindow::nbmDecoderExitWav ()
{
  int const capacity = static_cast<int> (sizeof (dec_data.d2) / sizeof (dec_data.d2[0]));
  int const samples = std::min (capacity, int (m_TRperiod * 12000.0));
  if (samples <= 0) return;
  auto data = std::make_shared<std::vector<short>> (samples);
  {
    QMutexLocker lock {&dec_data_mutex ()};
    std::copy (dec_data.d2, dec_data.d2 + samples, data->begin ());
  }
  // stessa cartella dello zip per l'assistenza (voce 487); in --test-mode la cartella temporanea dell'istanza
  auto dir = qEnvironmentVariable ("NBM_SUPPORT_BUNDLE_DIR");
  if (dir.isEmpty ())
    dir = QStandardPaths::isTestModeEnabled () ? m_config.temp_dir ().absolutePath () : nbm::support::defaultFolder ();
  auto const name = QDir {dir}.filePath (QStringLiteral ("NBMODES-decoder-%1Z")
                                         .arg (QDateTime::currentDateTimeUtc ().toString ("yyyyMMdd-HHmmss")));
  QString const my_callsign = m_config.my_callsign ();
  QString const my_grid = m_config.my_grid ();
  QString const mode = m_mode;
  qint32 const sub_mode = m_nSubMode;
  QString const his_call = m_hisCall;
  QString const his_grid = m_hisGrid;
  Frequency const frequency = m_freqNominalPeriod;
  QtConcurrent::run ([=] {
      auto const error = Radio::WavFile::save (name, data->data (), samples, my_callsign, my_grid, mode, sub_mode,
                                               frequency, his_call, his_grid, QString {});
      if (error.isEmpty ())
        LOG_INFO ("DECODER: WAV del periodo per l'assistenza: " << QDir::toNativeSeparators (name).toStdString () << ".wav");
      else
        LOG_WARN ("DECODER: WAV per l'assistenza non scritto (" << error.toStdString () << ")");
    });
}

// ---------------------------------------------------------------------------------------------------------------------
// all'avvio (fine del costruttore)
void MainWindow::nbmV496Setup ()
{
  // voce 496 (revisione): decoder di nuovo pronto, finite le riprove dopo un'uscita da solo
  connect (m_decoderBackend.get (), &DecoderBackend::becameReady, this, [this] {
      if (m_nbmDecExitPending) LOG_INFO ("DECODER: ripartito dopo l'uscita da solo");
      m_nbmDecExitPending = false;
      m_nbmDecStartRetries = 0;
    });
}
