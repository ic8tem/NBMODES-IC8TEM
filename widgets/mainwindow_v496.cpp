// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 496): comportamenti anomali, secondo giro (decisioni di IC8TEM del 18/12 mattina).
//  1. decoder che si chiude da solo: «Riavvio da solo» (regola in widgets/NbmDecoderRestart.hpp);
//  2. log ADIF bloccato da un altro programma: «File di riserva e riprova» (logbook/NbmAdifReserve.hpp);
//  3. finestra fuori dallo schermo all'avvio: «La riporto sullo schermo» (widgets/NbmScreenFit.hpp);
//  4. decoder che manca all'avvio (antivirus): «Spiego cosa fare» (widgets/NbmDecoderMissing.hpp).
// Le decisioni sono funzioni pure con i loro test; qui solo i collegamenti con la finestra.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "DecDataMutex.hpp"
#include "Logger.hpp"
#include "Audio/WavFile.hpp"
#include "NbmDecoderRestart.hpp"
#include "NbmDecoderMissing.hpp"
#include "NbmTxMessage.hpp"
#include "NbmLogWindow.hpp"
#include "logbook/NbmAdifReserve.hpp"
#include "NbmScreenFit.hpp"
#include "NbmWideWatch.hpp"
#include "NbmSupportBundle.hpp"
#include <QApplication>
#include <QEvent>
#include <QGuiApplication>
#include <QScreen>
#include <QWidget>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QSplashScreen>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <memory>
#include <vector>

extern dec_data_t& dec_data;   // widgets/mainwindow.cpp
extern qint32 g_iptt;          // widgets/mainwindow.cpp: PTT acceso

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
      // voce 604: non modale, la schermata d'avvio (sempre in primo piano per 20 s) la copriva
      if (m_splash && m_splash->isVisible ()) m_splash->hide ();
      box->show ();
    }
  else
    showStatusMessage (tr ("Decoder closed by itself: restarted"));
}

// voce 929: nel riquadro rosso e nella finestra con «Riprova»
static QString nbmDecoderDownText ()
{
  return MainWindow::tr ("The decoder is stopped: no decoding and no transmission until it starts again. Log and radio keep working.")
    + QLatin1Char {' '} + MainWindow::tr ("Only MSK144 keeps decoding and transmitting.");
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
      else
        {
          LOG_WARN ("DECODER: non riavviato, WSPR occupa la decodifica da 5 minuti");
          if (m_nbmDecoderDown)   // voce 929: TX ferma, senza «Riprova» non ripartirebbe piu'
            {
              m_nbmDecExitPending = false;
              nbmShowAlert (QStringLiteral ("decoder"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("Decoder Error"),
                            nbmDecoderDownText ());
            }
        }
      return;
    }
  requestDecoderRestart ("decoder exited by itself (voce 496)");
}

// IC8TEM-Claude (18/12, voce 496, revisione): il decoder nuovo non riesce a partire dopo un'uscita da solo (es. memoria
// che manca su un PC da 4 GB). Prima: messaggio sull'avvio e chiusura di NBMODES; ora altri tentativi dopo 5, 15 e 60 s,
// poi nbmDecoderStaysDown (voce 929). Vero se il guasto e' stato preso qui
bool MainWindow::nbmDecoderReplacementFailed (DecoderBackend::Failure const& failure)
{
  using Kind = DecoderBackend::Failure::Kind;
  bool const startup = Kind::StartError == failure.kind || Kind::StartExit == failure.kind
    || Kind::StartTimeout == failure.kind || Kind::HandshakeInvalid == failure.kind
    || Kind::HandshakeRefused == failure.kind || Kind::HandshakeMalformed == failure.kind
    || Kind::StopFailed == failure.kind || Kind::StateUnavailable == failure.kind;   // voce 929
  if (!startup || !m_nbmDecExitPending || m_closing || m_automated_test) return false;
  // IC8TEM-Claude (1/1/2027, voce 929, IC8TEM: «Sì, fermala subito»): la TX si ferma gia' al primo tentativo fallito. Prima, con
  // gli avvii che scadono (30, 60 e 120 s) e le attese, si chiamava senza decodificare fino a circa 7 minuti. In MSK144 no
  if (!m_nbmDecoderDown)
    {
      if (nbm::decrestart::txBlocked (true, m_mode)) nbmMessageStopTx (tr ("Decoder Error"));
      else LOG_INFO ("DECODER: in " << m_mode.toStdString () << " la TX resta permessa, la decodifica e' dentro NBMODES");
      m_nbmDecoderDown = true;
    }
  auto const delay = nbm::decrestart::startRetryDelayMs (++m_nbmDecStartRetries);
  if (delay <= 0)
    {
      LOG_WARN ("DECODER: non riparte neanche al tentativo " << m_nbmDecStartRetries
                << " (tipo " << int (failure.kind) << ", codice " << failure.code << ")");
      m_nbmDecExitPending = false;
      // con il file bloccato dal sistema lo spiega il popup del file mancante, che ha gia' «Riprova»: basta lui, ma la TX resta
      // ferma lo stesso, e il riquadro rosso con «Riprova» anche a popup chiuso (revisione)
      bool const popup = nbmDecoderFileMissing (failure);
      nbmDecoderStaysDown (failure, !popup);
      return true;
    }
  LOG_WARN ("DECODER: il decoder nuovo non e' partito (tipo " << int (failure.kind) << ", codice " << failure.code
            << ", " << failure.reason.toStdString () << "), nuovo tentativo fra " << delay / 1000 << " s");
  // IC8TEM-Claude (22/12, voce 551, seconda revisione): si arriva qui anche con un decoder fermato da
  // NBMODES (bloccato sotto carico) e uno nuovo che non e' ancora partito: «si e' chiuso da solo: riavviato» diceva il
  // contrario. Nel riquadro rosso, che si vede in ogni vista; lo toglie il decoder pronto (nbmV496Setup)
  nbmShowAlert (QStringLiteral ("decoder"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("Decoder Error"), tr ("The decoder did not start: new attempt in %1 s").arg (delay / 1000)
                + QLatin1Char {'\n'} + tr ("No transmission until it starts again, except in MSK144."));
  QTimer::singleShot (delay, this, [this] {nbmDecoderExitRestart (0);});
  return true;
}

// IC8TEM-Claude (1/1/2027, voce 929, IC8TEM: «poi NBMODES resta aperto con TX ferma e pulsante «Riprova»»): prima, finite le
// riprove, NBMODES si chiudeva e con lui il log aperto e il collegamento con la radio. Ora si ferma solo la TX (senza decoder si
// chiamerebbe alla cieca) e niente la riaccende finche' il decoder non torna. «Riprova» sta nel messaggio, che non blocca la
// finestra, e nel riquadro rosso, che per questo avviso non si chiude: se no non ci sarebbe piu' modo di riprovare.
// «Sì, in MSK144 resta»: MSK144 decodifica dentro NBMODES, li' la TX non si tocca (nbm::decrestart::txBlocked)
void MainWindow::nbmDecoderStaysDown (DecoderBackend::Failure const& failure, bool withBox)
{
  using Kind = DecoderBackend::Failure::Kind;
  QString reason = Kind::StopFailed == failure.kind ? tr ("The decoder subprocess could not be stopped.")
    : tr ("The decoder did not start after %1 attempts.").arg (nbm::decrestart::kStartRetries + 1);
  if (!failure.reason.isEmpty ()) reason += QLatin1Char {'\n'} + failure.reason;
  if (failure.code) reason += QStringLiteral (" (0x%1)").arg (quint32 (failure.code), 8, 16, QLatin1Char {'0'});
  auto const detail = m_decoderBackend->failureDetail (reason).trimmed ();
  LOG_ERROR ("DECODER: fermo dopo tutte le riprove, NBMODES resta aperto senza decodifica: "
             << detail.simplified ().toStdString ());
  m_nbmDecStartRetries = 0;   // la TX e' ferma dal primo tentativo fallito (nbmDecoderReplacementFailed)
  nbmClearAlert (QStringLiteral ("decoder"), true);   // anche se l'operatore aveva chiuso quello delle riprove
  nbmShowAlert (QStringLiteral ("decoder"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("Decoder Error"),
                nbmDecoderDownText (), nbm::alerts::kFrontMs);
  if (!withBox) return;
  // fuori dal segnale del processo, che puo' arrivare dentro restart ()
  QTimer::singleShot (0, this, [this, detail] {
      if (!m_closing && nbmDecoderRetryOffered ()) nbmDecoderDownBox (detail);
    });
}

void MainWindow::nbmDecoderDownBox (QString const& detail)
{
  if (m_nbmDecoderDownBox) m_nbmDecoderDownBox->close ();
  auto * box = new QMessageBox {QMessageBox::Warning, tr ("Decoder Error"),
                                nbmDecoderDownText () + QStringLiteral ("\n\n") + detail, QMessageBox::NoButton, this};
  m_nbmDecoderDownBox = box;
  box->setObjectName (QStringLiteral ("nbmDecoderDownBox"));
  box->setTextFormat (Qt::PlainText);   // la coda dello stderr
  box->setAttribute (Qt::WA_DeleteOnClose);
  box->setAttribute (Qt::WA_ShowWithoutActivating);   // chi sta scrivendo nel log non preme niente per sbaglio
  box->setWindowModality (Qt::NonModal);
  auto * again = box->addButton (tr ("Retry"), QMessageBox::AcceptRole);
  box->setEscapeButton (box->addButton (QMessageBox::Close));
  connect (again, &QPushButton::clicked, this, [this] {QTimer::singleShot (0, this, [this] {nbmDecoderRetry ();});});
  if (m_splash && m_splash->isVisible ()) m_splash->hide ();
  box->show ();
}

// «Riprova»: un tentativo subito e, se non va, di nuovo dopo 5, 15 e 60 s (requestDecoderRestart arma le riprove)
void MainWindow::nbmDecoderRetry ()
{
  if (m_closing || !nbmDecoderRetryOffered ()
      || m_decoderBackend->restartInProgress () || m_decoderBackend->available ()) return;
  LOG_INFO ("DECODER: nuovo tentativo chiesto dall'operatore");
  if (m_nbmDecoderDownBox) m_nbmDecoderDownBox->close ();
  // il riquadro resta: con wsprd al lavoro il tentativo aspetta, e se non va serve ancora «Riprova»
  nbmDecoderExitRestart (0);
}

// IC8TEM-Claude (22/12, voce 604, revisione): decoder fuori uso, messaggio che aspetta l'operatore e poi chiusura. Con
// «Abilita TX» acceso NBMODES continuerebbe a trasmettere alla cieca finche' qualcuno non preme OK, e Halt TX non si puo'
// premere: la TX si ferma prima, come con l'audio fermo (nbmAudioStalled). Prima la fermava la chiusura, che pero' portava
// via il messaggio
void MainWindow::nbmDecoderLostStopTx ()
{
  if (m_closing) return;
  bool const txOn = nbmTxOnOrStarting ();
  LOG_WARN ("DECODER: fuori uso, NBMODES si chiude dopo il messaggio; "
            << (txOn ? "TX fermata e «Abilita TX» spento" : "TX gia' spenta"));
  // seconda revisione: fermarla non basta. Un Reply UDP (JTAlert, GridTracker), l'Aggancio o la Multi Answer la riaccendevano
  // dietro il messaggio: fino alla chiusura Abilita TX e Tune si rifiutano da ogni strada (canEnableAutoTx, setTuneEnabled)
  m_nbmDecoderLost = true;
  m_config.stop_ptt_test ();   // voce 651: anche a TX spenta, la finestra principale non sa del Test PTT
  if (txOn) requestTxStop (TxEvidence::TxStopReason::Error);
}

// IC8TEM-Claude (22/12, voce 651): lo stesso prima di un messaggio di guasto dopo il quale NBMODES resta aperto (regole in
// NbmTxMessage.hpp). Come Halt TX, e anche a TX gia' spenta: con il messaggio aperto o appena chiuso Multi Answer, Caccia e
// Aggancio la accenderebbero alla prima chiamata. Chi apre il messaggio tiene un nbm::txmsg::Hold finche' non si chiude
void MainWindow::nbmMessageStopTx (QString const& title)
{
  if (m_closing) return;
  bool const txOn = nbmTxOnOrStarting ();
  LOG_WARN ("Messaggio che aspetta l'operatore, \"" << title.toStdString () << "\": "
            << (txOn ? "TX fermata e «Abilita TX» spento (la riaccende l'operatore)" : "TX gia' spenta"));
  nbmCallArmHalt ();   // requestTxStop non spegne l'Aggancio
  m_config.stop_ptt_test ();
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;
  if (txOn)
    {
      nbmFaultTxHold ();
      requestTxStop (TxEvidence::TxStopReason::Error);
    }
  else
    {
      // armati a TX spenta la accenderebbero loro: si spengono come con Halt TX, e il pulsante lo dice
      setBestSPArmed (false);
      if (ui->DX_Call_Button->isChecked ()) ui->DX_Call_Button->click ();
      cancelAutomaticCQSelection ();
      check_button_color ();
    }
}

// IC8TEM-Claude (22/12, voce 651, seconda e terza revisione): una TX spenta da un guasto (scheda audio, radio, audio fermo,
// finestra bloccata) o dallo standby la riaccende l'operatore: e' quello che dicono messaggi e riquadri rossi. Appena il DX
// ripeteva la riaccendevano da soli Wait & Reply (acceso di serie), l'Hound, lo Sprint NCCC, l'Aggancio e i programmi che
// rispondono via UDP. Si chiama solo se la TX era accesa: con la radio spenta all'avvio di NBMODES, o una porta sbagliata
// provata nelle Impostazioni, le risposte automatiche restano come prima
void MainWindow::nbmFaultTxHold ()
{
  nbmCallArmHalt ();   // requestTxStop non spegne l'Aggancio
  // una radio che cade a Impostazioni chiuse non passa da requestTxStop: la riaccendevano anche questi, al suo ritorno
  TxAgainTimer.stop ();
  m_pendingRigTune = false;
  setBestSPArmed (false);
  m_nbmHuntTxBlocked = m_nbmMaHalt = m_nbmFaultTxHeld = true;
}

// Finisce con un gesto dell'operatore: Abilita TX (installAutoTxEnabled), Wait & Call o l'Aggancio armati dopo il guasto, che
// chiedono a NBMODES di rispondere da solo, una trasmissione JTTY (li' Abilita TX non c'e')
void MainWindow::nbmFaultTxHoldEnd ()
{
  if (!m_nbmFaultTxHeld) return;
  m_nbmFaultTxHeld = false;
  m_nbmAwayHeld = false;   // voce 927
  nbmClearAlert (QStringLiteral ("txheld"));
  nbmClearAlert (QStringLiteral ("away"));
  if (!m_nbmWsprdWhy.isEmpty ()) nbmWsprdAlert (false);   // voce 928: decoder ancora guasto, ma la TX non e' piu' ferma
}

// chi lascia rispondere NBMODES da solo deve sapere perche' tace. La barra di stato si vede solo nella vista JTDX: nelle altre
// c'e' il riquadro rosso, che resta finche' la TX non si riaccende
void MainWindow::nbmFaultTxHeldNote (char const * what)
{
  auto const text = m_nbmAwayHeld ? tr ("TX stays off until you press Enable Tx: the time limit without the operator had stopped it")   // voce 927
    : tr ("TX stays off until you press Enable Tx: a fault or standby had stopped it");
  showStatusRefusal (text);
  static QElapsedTimer last;
  if (last.isValid () && last.elapsed () < 10000) return;   // in MSK144 il DX ripete piu' volte al secondo
  last.start ();
  LOG_INFO ("TX tenuta spenta dopo un guasto o lo standby: " << what << " non la riaccende, serve Abilita TX");
  nbmShowAlert (QStringLiteral ("txheld"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("Transmission stopped"), text);
}

// IC8TEM-Claude (23/12, voce 698): regole in NbmFileAlert.hpp. Senza la disposizione NBM non c'e' il riquadro: barra di stato
void MainWindow::nbmFileProblem (QString const& file, QString const& title, QString const& text)
{
  if (!m_nbmFileAlerts.failed (file, text, nbm::power::uptimeMs ())) return;
  if (!m_nbmMock) nbmRefuse (title + QStringLiteral (": ") + text, 10000);
  nbmShowAlert (QStringLiteral ("file-") + file, nbm::alerts::Rank::Info, nbm::alerts::Kind::State, title, text);
}

void MainWindow::nbmFileOk (QString const& file)
{
  if (m_nbmFileAlerts.ok (file)) nbmClearAlert (QStringLiteral ("file-") + file);
}

bool MainWindow::nbmTxOnOrStarting () const
{
  nbm::txmsg::Tx t;
  t.enabled = m_auto;
  t.onAir = m_transmitting || m_tune || g_iptt == 1 || m_jttyTxLifecycle.active () || !m_jttyTransmitQueue.empty ();
  t.starting = m_tx_when_ready || ptt1Timer.isActive () || TxAgainTimer.isActive ();
  t.tuner = rigTuneTimer.isActive () || m_pendingRigTune;
  return nbm::txmsg::on (t);
}

// da nessuna strada: canEnableAutoTx, setTuneEnabled, enqueueJttySegments. L'avviso della ROS alta (showHighSWRWarning) blocca
// la finestra senza exec (): il pedale rimetteva la portante sull'antenna guasta con l'avviso ancora aperto
bool MainWindow::nbmTxHeldByMessage () const
{
  return nbm::txmsg::refused (m_nbmDecoderLost || nbm::decrestart::txBlocked (m_nbmDecoderDown, m_mode),
                              m_nbmTxMessages + (m_swrWarning ? 1 : 0));
}

// WAV del periodo (gli ultimi m_TRperiod secondi di dec_data.d2, come «Salva tutto»), scritto fuori dalla finestra.
// Nella cartella restano gli ultimi 5 (nbm::decrestart::wavsToDelete)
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
      // sessione generale (18/12): nella cartella restano solo gli ultimi 5 WAV del decoder (solo i nostri, dal nome)
      QDir const folder {QFileInfo {name}.absolutePath ()};
      for (auto const& old : nbm::decrestart::wavsToDelete (folder.entryList ({QStringLiteral ("NBMODES-decoder-*.wav")}, QDir::Files)))
        if (QFile::remove (folder.filePath (old)))
          LOG_INFO ("DECODER: tolto il WAV piu' vecchio per l'assistenza " << old.toStdString ());
    });
}

// ---------------------------------------------------------------------------------------------------------------------
// 2. Log ADIF bloccato da un altro programma
// IC8TEM-Claude (18/12, voce 496, IC8TEM: «File di riserva e riprova»): regole e file in logbook/NbmAdifReserve.hpp.
// Qui: prima i QSO di riserva (nell'ordine), poi il QSO nuovo; se il log non si scrive, il QSO va in riserva, con un
// avviso leggero nella barra di stato (rossa per 8 s) e una riga nel registro. Ogni minuto si riprova.
// Risultato: 0 = nel log, 1 = nel file di riserva, 2 = non scritto da nessuna parte (messaggio di prima).
int MainWindow::nbmAdifLog (QString const& call, QString const& grid, QString const& band, QString const& mode,
                            QByteArray const& adif)
{
  if (nbmAdifReserveFlush (QStringLiteral ("QSO nuovo")) && m_logBook.add (call, grid, band, mode, adif)) return 0;
  auto const reserve = nbm::adifreserve::reservePath (m_logBook.path ());
  QString error;
  qint64 dropped = 0;
  if (!nbm::adifreserve::append (reserve, {call, grid, band, mode, adif}, &error, &dropped))
    {
      LOG_WARN ("LOG QSO " << call.toStdString () << ": non scritto ne' nel log ne' nel file di riserva \""
                << QDir::toNativeSeparators (reserve).toStdString () << "\" (" << error.toStdString () << ")");
      return 2;
    }
  if (dropped > 0)
    LOG_WARN ("LOG QSO: nel file di riserva c'era un pezzo di QSO senza fine (" << dropped
              << " byte, scrittura interrotta), tolto");
  LOG_WARN ("LOG QSO " << call.toStdString () << ": log ADIF \"" << QDir::toNativeSeparators (m_logBook.path ()).toStdString ()
            << "\" non scrivibile (bloccato da un altro programma?), QSO nel file di riserva \""
            << QDir::toNativeSeparators (reserve).toStdString () << "\": va nel log appena si libera");
  showStatusWarning (tr ("Log file locked: QSO with %1 kept in the reserve file, it goes into the log as soon as the file is free")
                       .arg (call));
  nbmAdifReserveTimer ();
  return 1;
}

// QSO di riserva nel log. Vero se il file di riserva non c'e' (piu'): allora il log si puo' usare direttamente
bool MainWindow::nbmAdifReserveFlush (QString const& why)
{
  auto const reserve = nbm::adifreserve::reservePath (m_logBook.path ());
  if (!QFileInfo::exists (reserve)) return true;
  auto const r = nbm::adifreserve::flush (reserve, m_logBook.path (), [this] (nbm::adifreserve::Entry const& e) {
      return m_logBook.add (e.call, e.grid, e.band, e.mode, e.record);
    });
  if (r.dropped > 0)
    LOG_WARN ("LOG QSO: nel file di riserva c'era un pezzo di QSO senza fine (" << r.dropped
              << " byte, scrittura interrotta), non aggiunto al log");
  if (r.added > 0 || r.skipped > 0)
    {
      LOG_INFO ("LOG QSO: file di riserva (" << why.toStdString () << "): " << r.added << " QSO aggiunti al log"
                << (r.skipped ? ", " + std::to_string (r.skipped) + " erano gia' nel log" : std::string {})
                << (r.left ? ", " + std::to_string (r.left) + " ancora in riserva" : std::string {}));
      if (r.added > 0)
        {
          showStatusMessage (tr ("QSOs from the reserve file added to the log: %1").arg (r.added));
          if (m_nbmLogWindow) QTimer::singleShot (4000, m_nbmLogWindow.data (), [w = m_nbmLogWindow] {if (w) w->refreshIfIdle ();});
          // revisione: ora i QSO sono nell'indice dei lavorati, la scheda Segnalazioni DX li ricontrolla
          if (m_nbmWide) m_nbmWide->reclassifyDx ();
        }
    }
  if (!r.error.isEmpty ())
    LOG_WARN ("LOG QSO: file di riserva: " << r.error.toStdString ());
  if (r.done && m_nbmAdifReserveTimer) m_nbmAdifReserveTimer->stop ();
  return r.done;
}

// controllo di ogni minuto, acceso solo finche' c'e' un file di riserva (niente lavoro a vuoto sui PC lenti)
void MainWindow::nbmAdifReserveTimer ()
{
  if (!m_nbmAdifReserveTimer)
    {
      m_nbmAdifReserveTimer = new QTimer {this};
      m_nbmAdifReserveTimer->setInterval (60000);
      connect (m_nbmAdifReserveTimer, &QTimer::timeout, this, [this] {nbmAdifReserveFlush (QStringLiteral ("controllo di ogni minuto"));});
    }
  if (!m_nbmAdifReserveTimer->isActive ()) m_nbmAdifReserveTimer->start ();
}

// ---------------------------------------------------------------------------------------------------------------------
// 3. Finestra fuori dallo schermo all'avvio
// IC8TEM-Claude (18/12, voce 496, IC8TEM: «La riporto sullo schermo»): regola in widgets/NbmScreenFit.hpp. Le finestre
// rimettono la posizione salvata in tanti punti diversi (readSettings, Astro, display MS, Log, cascata, finestre della
// disposizione in mainwindow_nbmlayout.cpp, ...): invece di toccarli uno per uno, un filtro sull'applicazione guarda
// ogni finestra quando si mostra e, solo se serve, la riporta sullo schermo principale. Il filtro guarda solo il tipo
// dell'evento (costo trascurabile anche sui PC vecchi); il conto vero si fa solo quando una finestra si apre.
namespace
{
  class ScreenFitFilter final
    : public QObject
  {
  public:
    using QObject::QObject;

    bool eventFilter (QObject * o, QEvent * e) override
    {
      if (e->type () == QEvent::Show && o->isWidgetType ())
        {
          auto * w = static_cast<QWidget *> (o);
          // revisione: solo la prima volta che ogni finestra si mostra (la posizione salvata); dopo e' l'operatore
          // che la mette dove vuole, anche a meta' fuori, e il ripristino da icona non la deve spostare
          if (w->isWindow () && !w->property ("nbm496Fit").toBool ())
            {
              w->setProperty ("nbm496Fit", true);
              // dopo il giro degli eventi: la cornice (barra del titolo) e' nota solo con la finestra gia' creata
              QPointer<QWidget> guard {w};
              QTimer::singleShot (0, this, [guard] {if (guard) fitWindow (guard.data ());});
            }
        }
      return false;
    }

    static void fitWindow (QWidget * w)
    {
      if (!w->isVisible () || w->testAttribute (Qt::WA_DontShowOnScreen)) return;
      auto const type = w->windowType ();
      if (type != Qt::Window && type != Qt::Dialog && type != Qt::Tool) return;   // niente menu, fumetti, schermata d'avvio
      if (w->windowState () & (Qt::WindowMaximized | Qt::WindowFullScreen | Qt::WindowMinimized)) return;
      auto * primary = QGuiApplication::primaryScreen ();
      if (!primary) return;
      QVector<QRect> screens;
      for (auto * s : QGuiApplication::screens ()) screens << s->availableGeometry ();
      auto const frame = w->frameGeometry ();
      auto const f = nbm::screenfit::fit (frame, screens, primary->availableGeometry ());
      if (!f.change) return;
      if (f.resized)
        {
          // resize vuole la parte interna: la cornice e' piu' grande della barra del titolo e dei bordi
          auto const margins = frame.size () - w->geometry ().size ();
          w->resize (f.frame.size () - margins);
        }
      w->move (f.frame.topLeft ());   // per una finestra di primo livello move () sposta la cornice
      auto const rect = [] (QRect const& r) {
          return QStringLiteral ("%1x%2 in %3,%4").arg (r.width ()).arg (r.height ()).arg (r.left ()).arg (r.top ()).toStdString ();
        };
      LOG_INFO ("Finestra \"" << (w->objectName ().isEmpty () ? std::string {w->metaObject ()->className ()}
                                                                 : w->objectName ().toStdString ())
                << "\" fuori dallo schermo (" << rect (frame) << "): riportata sullo schermo principale ("
                << rect (f.frame) << (f.resized ? ", rimpicciolita" : "") << ")");
    }
  };
}

// ---------------------------------------------------------------------------------------------------------------------
// 4. Decoder che manca all'avvio
// IC8TEM-Claude (18/12, voce 496 pezzo 4, IC8TEM: «Spiego cosa fare»): regole in widgets/NbmDecoderMissing.hpp. Se il
// decoder non parte perche' il suo eseguibile o una DLL mancano (antivirus che li mette in quarantena) un popup dice
// quale file e cosa fare, con una riga nel registro. Il programma resta aperto senza decodifica: niente riavvio
// automatico (pezzo 1) ne' riprove, si riprova solo col pulsante «Riprova» dopo aver rimesso il file.
// Vero se il guasto era questo (gestito qui)
namespace
{
#ifdef Q_OS_WIN
  constexpr bool nbmWindows = true;
#else
  constexpr bool nbmWindows = false;
#endif
}

// IC8TEM-Claude (22/12, voce 551, seconda revisione): il sistema non ha avviato un eseguibile che c'e', durante un riavvio
// automatico: prima le riprove, poi il popup (nbm::decrestart::retryBeforeMissingPopup)
bool MainWindow::nbmDecoderStartRefused (DecoderBackend::Failure const& failure) const
{
  auto const exe = nbm::decmissing::exeFile (failure.program, nbmWindows);
  return nbm::decrestart::retryBeforeMissingPopup (m_nbmDecExitPending,
                                                   DecoderBackend::Failure::Kind::StartError == failure.kind,
                                                   !exe.isEmpty () && QFileInfo::exists (exe));
}

// quali DLL mancano accanto all'eseguibile, una per riga (anche per wsprd, voce 928)
QString MainWindow::nbmMissingDllText (QString const& exe, int exitCode) const
{
  QDir const dir {QFileInfo {exe}.absolutePath ()};
  auto const missing = nbm::decmissing::missingDlls ([&dir] (QString const& n) {return dir.exists (n);});
  if (missing.isEmpty ())
    return tr ("a DLL needed by %1 (Windows code %2). On Windows 7 the Windows update KB2999226 "
               "(Universal C Runtime) may be missing.")
      .arg (QDir::toNativeSeparators (exe)
            , QStringLiteral ("0x") + QString::number (quint32 (exitCode), 16).toUpper ().rightJustified (8, QLatin1Char {'0'}));
  QStringList files;
  for (auto const& n : missing) files << QDir::toNativeSeparators (dir.filePath (n));
  return files.join (QLatin1Char {'\n'});
}

bool MainWindow::nbmDecoderFileMissing (DecoderBackend::Failure const& failure)
{
  using Kind = DecoderBackend::Failure::Kind;
  if (m_closing || !m_valid || m_automated_test) return false;
  auto const exe = nbm::decmissing::exeFile (failure.program, nbmWindows);
  bool const exists = !exe.isEmpty () && QFileInfo::exists (exe);
  auto const cause = nbm::decmissing::cause (Kind::StartError == failure.kind, Kind::StartExit == failure.kind,
                                             failure.code, exists);
  if (nbm::decmissing::Cause::None == cause) return false;
  m_nbmDecExitPending = false;   // niente riprove automatiche del pezzo 1: il file non torna da solo
  m_nbmDecStartRetries = 0;
  auto const program = QDir::toNativeSeparators (exe);
  QString file;
  QString why;
  switch (cause)
    {
    case nbm::decmissing::Cause::Exe:
      file = program;
      why = QStringLiteral ("manca l'eseguibile");
      break;
    case nbm::decmissing::Cause::Blocked:
      file = program;
      why = QStringLiteral ("il sistema non lo avvia (") + failure.reason + QStringLiteral (")");
      break;
    case nbm::decmissing::Cause::Dll:
      {
        file = nbmMissingDllText (exe, failure.code);
        why = QStringLiteral ("manca una DLL, codice 0x") + QString::number (quint32 (failure.code), 16).toUpper ()
          + QStringLiteral (": ") + QString {file}.replace (QLatin1Char {'\n'}, QStringLiteral (", "));
      }
      break;
    case nbm::decmissing::Cause::None:
      return false;
    }
  LOG_WARN ("DECODER: non parte, " << why.toStdString () << " (" << program.toStdString ()
            << ")." << (nbmWindows ? " Antivirus?" : "") << " Popup all'operatore, decodifica ferma finche' il file non torna");
  m_nbmMissingFile = file;   // da subito: niente «Decoder is starting» nella barra
  // scritta, riquadro e popup fuori dal segnale del processo (a volte arriva dentro QProcess::start, nel costruttore,
  // prima che la vista NBMODES e il suo riquadro degli errori esistano)
  QTimer::singleShot (0, this, [this, file] {
      if (m_closing || m_nbmMissingFile != file) return;   // decoder gia' tornato, o NBMODES che si chiude (voce 652)
      nbmDecoderMissingBar (file);
      nbmDecoderMissingPopup (file, true);
    });
  return true;
}

// popup del file mancante. retry: pulsante «Riprova» che rilancia il decoder (solo per il decoder principale); senza,
// NBMODES poi si chiude come prima
bool MainWindow::nbmDecoderMissingPopup (QString const& file, bool retry)
{
  if (m_splash && m_splash->isVisible ()) m_splash->hide ();
  // IC8TEM-Claude (22/12, voce 651): senza decoder un CQ continuava alla cieca finche' qualcuno non chiudeva il popup
  nbmMessageStopTx (QStringLiteral ("Decoder file missing"));
  nbm::txmsg::Hold const hold {m_nbmTxMessages};
  QMessageBox box {QMessageBox::Warning, tr ("Decoder file missing"),
                   nbm::decmissing::popupText (nbm::decmissing::thisOs (), file)
                   + (retry ? QString {} : QStringLiteral ("\n\n") + tr ("NBMODES will now close.")),
                   QMessageBox::NoButton, this};
  QPushButton * again = retry ? box.addButton (tr ("Retry"), QMessageBox::AcceptRole) : nullptr;
  box.addButton (QMessageBox::Close);
  box.exec ();
  if (again && box.clickedButton () == again)
    {
      LOG_INFO ("DECODER: nuovo tentativo chiesto dall'operatore dopo il file mancante");
      QTimer::singleShot (0, this, [this] {
          if (!m_closing && !m_decoderBackend->restartInProgress () && !m_decoderBackend->available ())
            nbmDecoderExitRestart (0);   // gli stessi controlli, e aspetta se wsprd ha la decodifica
        });
      return true;
    }
  return false;
}

// decoder principale (wsprd: mainwindow_v928.cpp): se l'eseguibile manca, al posto del messaggio di sistema lo stesso
// popup che spiega cosa fare, poi il comportamento di prima (chiusura). Vero se il file manca
bool MainWindow::nbmProcessFileMissing (QString const& program)
{
  auto const exe = nbm::decmissing::exeFile (program, nbmWindows);
  if (m_automated_test || exe.isEmpty () || QFileInfo::exists (exe)) return false;
  LOG_WARN ("DECODER: manca " << QDir::toNativeSeparators (exe).toStdString () << (nbmWindows ? " (antivirus?)" : ""));
  if (!nbm::decmissing::firstTime (m_nbmMissingShown, exe)) return true;
  nbmDecoderMissingPopup (QDir::toNativeSeparators (exe), false);
  return true;
}

// IC8TEM-Claude (18/12, voce 496 pezzo 4, sessione generale: «correggi nella 496 il messaggio sbagliato»): con il
// decoder fermo perche' manca un file la barra di stato ripeteva a ogni periodo «Decoder is starting; decode request
// skipped.». Ora una scritta fissa in rosso nella barra, una volta sola, che rimanda al popup (un clic lo riapre),
// e la stessa cosa nel riquadro rosso degli errori della finestra principale (nbmShowError: nella vista NBMODES la
// barra di stato e' nascosta). File vuoto: decoder di nuovo pronto, scritta e riquadro spariscono
void MainWindow::nbmDecoderMissingBar (QString const& file)
{
  bool const was = m_nbmMissingLabel && m_nbmMissingLabel->isVisible ();
  m_nbmMissingFile = file;
  if (file.isEmpty ())
    {
      if (m_nbmMissingLabel) m_nbmMissingLabel->hide ();
      nbmClearAlert (QStringLiteral ("decoderfile"));
      return;
    }
  if (!was)
    nbmShowAlert (QStringLiteral ("decoderfile"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("Decoder file missing"),
                  tr ("Decoding is stopped until the file is back. The message window explains which file is missing "
                      "and what to do."), nbm::alerts::kFrontMs);
  if (!m_nbmMissingLabel)
    {
      m_nbmMissingLabel = new QLabel {this};
      m_nbmMissingLabel->setObjectName (QStringLiteral ("nbmDecoderMissingLabel"));
      m_nbmMissingLabel->setStyleSheet (QStringLiteral ("QLabel{background-color: #ff6666; color: #000000; padding: 0 6px;}"));
      m_nbmMissingLabel->setTextFormat (Qt::RichText);
      m_nbmMissingLabel->setText (QStringLiteral ("<a href=\"#\" style=\"color:#000000;\">")
                                  + tr ("Decoder missing: decoding stopped. Click here for what to do").toHtmlEscaped ()
                                  + QStringLiteral ("</a>"));
      m_nbmMissingLabel->setToolTip (nbm::decmissing::barTip (nbm::decmissing::thisOs ()));
      connect (m_nbmMissingLabel, &QLabel::linkActivated, this, [this] {
          if (!m_nbmMissingFile.isEmpty ()) nbmDecoderMissingPopup (m_nbmMissingFile, true);
        });
      statusBar ()->addPermanentWidget (m_nbmMissingLabel);
    }
  m_nbmMissingLabel->show ();
}

// ---------------------------------------------------------------------------------------------------------------------
// all'avvio (fine del costruttore)
void MainWindow::nbmV496Setup ()
{
  // voce 496 (revisione): decoder di nuovo pronto, finite le riprove dopo un'uscita da solo
  connect (m_decoderBackend.get (), &DecoderBackend::becameReady, this, [this] {
      if (m_nbmDecExitPending) LOG_INFO ("DECODER: ripartito dopo l'uscita da solo o il riavvio automatico");   // voce 551
      m_nbmDecExitPending = false;
      m_nbmDecStartRetries = 0;
      bool const wasDown = m_nbmDecoderDown;   // voce 929
      m_nbmDecoderDown = false;
      if (m_nbmDecoderDownBox) m_nbmDecoderDownBox->close ();
      nbmClearAlert (QStringLiteral ("decoder"));   // voce 551
      // voce 929: il riquadro sparisce, e chi aveva la TX accesa deve sapere che e' rimasta spenta (come nella voce 928)
      if (wasDown && m_nbmFaultTxHeld)
        {
          LOG_INFO ("DECODER: di nuovo pronto; la TX la riaccende l'operatore");
          nbmShowAlert (QStringLiteral ("txheld"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("Transmission stopped"),
                        tr ("The decoder works again. Transmission is stopped: press Enable Tx to start it again."));
        }
      if (!m_nbmMissingFile.isEmpty ())
        {
          LOG_INFO ("DECODER: il file che mancava e' tornato, decoder pronto");
          nbmDecoderMissingBar ({});
        }
    });
  // QSO rimasti in riserva dalla sessione prima (log bloccato fino alla chiusura, o crash): si aggiungono al log 15 s
  // dopo l'avvio, fuori dal momento piu' carico, e poi ogni minuto finche' il file c'e'
  if (QFileInfo::exists (nbm::adifreserve::reservePath (m_logBook.path ())))
    {
      LOG_INFO ("LOG QSO: all'avvio c'e' il file di riserva \""
                << QDir::toNativeSeparators (nbm::adifreserve::reservePath (m_logBook.path ())).toStdString ()
                << "\": i suoi QSO vanno nel log appena si puo'");
      QTimer::singleShot (15000, this, [this] {
          if (!nbmAdifReserveFlush (QStringLiteral ("avvio"))) nbmAdifReserveTimer ();
        });
    }
  // voce 805: QSO rimasti da aggiungere al log dell'altro programma dalla sessione prima
  if (QFileInfo::exists (nbmOtherAdifQueue ())) QTimer::singleShot (20000, this, [this] {if (!m_closing) nbmOtherAdifStart ();});
  // finestre fuori dallo schermo: filtro per tutta la sessione (vale anche per le finestre aperte dopo)
  qApp->installEventFilter (new ScreenFitFilter {this});
}
