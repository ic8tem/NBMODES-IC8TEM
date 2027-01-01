#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDesktopServices>
#include <QUrl>
#include <QDateTime>
#include <QTimer>
#include <QSignalBlocker>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QInputDialog>
#include <QColor>
#include <QVector>
#include <QSettings>
#include <QtMath>
#include "MessageBox.hpp"
#include "JttyMacroEditor.hpp"
#include "NbmDxped.hpp"
#include "WaitFeaturePolicy.hpp"
#include "Logger.hpp"
#include "commons.h"
#include "echograph.h"
#include "widegraph.h"
#include "messageaveraging.h"
#include "widgets/NbmWaitPounce.hpp"   // IC8TEM-Claude (10/12, voce 101): nbm::wp::selfShown
#include "widgets/NbmWheelGuard.hpp"   // IC8TEM-Claude (16/12, voce 446): nbm::VolumeCauseScope

using SpecOp = Configuration::SpecialOperatingActivity;

extern dec_data_t& dec_data;
extern int volatile itone[MAX_NUM_SYMBOLS];
extern int volatile itone0[MAX_NUM_SYMBOLS];
extern int volatile icw[NUM_CW_SYMBOLS];
extern int outBufSize;
extern int rc;
extern qint32 g_iptt;
extern QVector<QColor> g_ColorTbl;
extern bool blocked;
extern bool m_displayBand;
extern bool wait_and_call;
extern bool no_wait_and_call;
extern bool no_a7_decodes;
extern bool keep_msk144_frequency;
extern bool msk144qsy;
extern bool keep_last_tx_label;
extern int m_Nslots0;
extern int m_TxFreqFox;
extern bool not_erase;
extern bool first_Fox_alert;
extern bool second_Fox_alert;
extern bool no_Fox_alert;
extern bool pounce;
extern bool filtered;
extern bool ignored;
extern bool keepTx5;
extern bool no_logging;
extern bool BlankLineInserted;
extern bool m_txing;
extern bool HoldTxFreqStatus;
extern bool m_band_changed;
extern bool m_muted;
extern bool no_decodes_to_UDP;
extern bool rigFailed;
extern bool programStart;
extern int m_msk144_tr;
extern int m_msk144_tr2;
extern int m_msk144_tr6;
extern QString txLog;
extern QString ignoreList;
extern QString ALLCALL7;
extern QString m_hisCall0;
extern QString earlyDecodes;


void MainWindow::on_monitorButton_clicked (bool checked)
{
  if (m_wav_load_coordinator.isLoading ()) {
    ui->monitorButton->setChecked (false);
    return;
  }

  if (!m_transmitting) {
    if (checked)
      {
        // IC8TEM-Claude (22/12, voce 572): Monitor acceso senza radio e riacceso dal programma (OK delle Impostazioni che
        // cambia l'audio): solo l'audio, senza mettere in coda una QRG per una radio che non ha mai risposto
        if (m_nbmMonitorNoRig.active ())
          {
            monitor (true);
            if (m_mode == "Echo") m_echoRunning = false;
            return;
          }
        if (m_config.radio_mode_yielded ())
          {
            applyMonitorEffects (true, false);
            return;
          }
        auto const online = m_config.transceiver_online ();
        m_operatingFrequency.setConnectionGeneration (m_config.frequency_generation (), online);
        auto const transition = m_operatingFrequency.enableMonitor (
          operatingFrequencyContext (), [this] (RigFrequency::Request const& request) {
            return dispatchNominalFrequency (request, FrequencyRequestOrigin::User, true);
          }, online);
        if (transition.restorationAccepted) m_pendingModeRetune.follow (m_operatingFrequency.snapshot ().rx);
        synchronizeOperatingBandState ();
        applyMonitorEffects (true, transition.restorationAccepted);
      }
    else
      {
        applyMonitorEffects (false, false);
      }
  } else {
    ui->monitorButton->setChecked (false); // disallow
  }
  if(m_mode=="Echo") m_echoRunning=false;
  check_button_color();
}

void MainWindow::applyMonitorEffects (bool checked, bool restored)
{
  auto const prior = m_monitoring;
  monitor (checked);
  if (restored) setXIT (ui->TxFreqSpinBox->value ());
  if (checked && !prior)
    {
      if (m_mode == "FST4W")
        on_sbFST4W_RxFreq_valueChanged (ui->sbFST4W_RxFreq->value ());
      else
        on_RxFreqSpinBox_valueChanged (ui->RxFreqSpinBox->value ());
    }
  if (!m_nbmMonitorNoRig.active ()) m_config.sync_transceiver (true, checked);   // voce 572: nessun comando senza radio
  if (m_mode == "Echo") m_echoRunning = false;
  check_button_color ();
}

void MainWindow::on_autoButton_clicked (bool checked)
{
  if (checked) nbmTxNoteClick ("Abilita TX");   // voce 555
  setAutoTxEnabled (checked, TxControlOrigin::Local);
}

bool MainWindow::canEnableAutoTx (TxControlOrigin origin, TxEnableIntent intent) const
{
  // voce 584 (revisione): uscita confermata: niente (Aggancio, Reply UDP, Wait) riaccende la TX mentre si salva l'estratto
  if (m_closing || m_nbmExitConfirmed) return false;
  // IC8TEM-Claude (10/12, voce 202): ascolto a rotazione (solo RX): Abilita TX non si accende da nessuna origine
  // (pulsante, tasti, UDP, Multi Answer, Caccia, Ricercati)
  if (nbm::rxhop::txBlocked (m_nbmRxHopOn)) return false;
  // IC8TEM-Claude (17/12, voce 485): radio comandata da un altro NBMODES (solo ascolto): da nessuna origine
  if (m_config.rig_listen_only ()) return false;
  // voci 604 e 651: un messaggio di guasto aspetta l'operatore e Halt TX non si puo' premere (NbmTxMessage.hpp)
  if (nbmTxHeldByMessage ()) return false;
  // IC8TEM-Claude (12/12, voce 396, registri di IW2DNI): dopo lo stop per ROS alta nessun percorso automatico (Reply UDP
  // di un programma esterno, Aggancio, Wait, Caccia…) riaccende la TX; la riaccende solo l'operatore (origine Local)
  if (origin == TxControlOrigin::Automatic && nbmSwrTxBlocked ()) return false;
  if (origin == TxControlOrigin::Automatic && m_nbmAway.stopped ()) return false;   // voce 927: tempo senza operatore scaduto
  if (origin == TxControlOrigin::Automatic
      && (m_pendingRigTune || rigTuneTimer.isActive () || m_config.radio_mode_yielded ())) return false;
  if (m_mode != "WSPR" && m_mode != "FST4W"
      && (ui->tuneButton->isChecked () || m_tune || tuneButtonTimer.isActive ())) return false;
  return !(ui->DX_Call_Button->isChecked () && m_specOp == SpecOp::HOUND && m_config.superFox ()
           && !m_bDoubleClicked && intent != TxEnableIntent::DecodedSelection);
}

bool MainWindow::prepareAutoTxEnable (TxControlOrigin origin, TxEnableIntent intent)
{
  if (origin == TxControlOrigin::Automatic && nbmAwayRefuses ()) return false;   // voce 927: e lo dice
  if (!canEnableAutoTx (origin, intent)) return false;
  // NBMODES (G4 popup 8): avviso se la TX cade fuori dai limiti impostati per la banda
  if (origin == TxControlOrigin::Local && !nbmTxLimitsOk ()) return false;
  // IC8TEM-Claude (16/12, voce 427): una riga Tx fuori formato messa da una macro si conferma prima di trasmettere
  // (operatore: pulsante, tasti). Revisione: nei percorsi automatici niente finestra (le righe non sono ancora rifatte
  // per il nuovo corrispondente): li' una riga fuori formato non confermata parte col messaggio di serie (nbmTxMacroGuard)
  if (origin == TxControlOrigin::Local && !nbmTxMacrosConfirm ()) return false;
  // IC8TEM-Claude (5/12, B2): coppia crossband attiva senza split: Abilita TX non si accende
  // 11/12, voce 300 (IT9FTP): in split libero lo split non serve (la radio fa solo il PTT)
  if (nbmSplitMissing ())   // voce 659: non serve nemmeno quando riceve l'SDR
    {
      LOG_WARN ("Crossband " << m_nbmXband.name.toStdString () << ": Abilita TX rifiutato, manca lo Split operation");
      nbmShowError (tr ("Crossband: transmission refused"),
                    tr ("Split operation is off (Settings › Radio): with a crossband pair RX and TX must be sent to the rig separately."));
      return false;
    }
  cancelRigTune ();
  if (m_config.prepare_radio_mode ()) return true;
  updateRadioModeStatus ();
  if (origin == TxControlOrigin::Local) nbmNoRigTxNote ();   // voce 572
  return false;
}

bool MainWindow::setAutoTxEnabled (bool checked, TxControlOrigin origin, TxEnableIntent intent)
{
  if (checked && !prepareAutoTxEnable (origin, intent)) {
    ui->autoButton->setChecked (m_auto);
    return false;
  }
  if (!checked) cancelRigTune ();
  if (origin == TxControlOrigin::Local) nbmQsoDoneStop ();   // voce 770: Abilita TX toccato dall'operatore, decide lui
  bool const wasAuto = m_auto;
  bool const ok = installAutoTxEnabled (checked);
  // IC8TEM-Claude (4/12, revisione): solo l'operatore (pulsante Abilita TX, tasti F) sblocca la Caccia dopo uno stop
  if (checked && ok && origin == TxControlOrigin::Local) m_nbmHuntTxBlocked = m_nbmMaHalt = false;
  if (checked && ok && origin == TxControlOrigin::Local) m_nbmAway.touch (nbm::power::uptimeMs ());   // voce 927: anche dal pedale
  // IC8TEM-Claude (12/12, voce 396): solo l'operatore toglie il blocco dei comandi UDP dopo lo stop per ROS
  if (checked && ok && origin == TxControlOrigin::Local && nbmSwrTxBlocked ())
    {
      nbmSetSwrTxBlocked (false);
      LOG_INFO ("TX: blocco per ROS tolto dall'operatore (Abilita TX)");
    }
  // IC8TEM-Claude (4/12, log 12:31/12:47/13:00: la MA si fermava ogni volta nel periodo dopo un RR73): per la MA
  // e' un Halt solo lo stop dell'operatore (Abilita TX tolta, Halt/Stop), il watchdog o un errore; uno
  // spegnimento automatico (fine QSO, Wait, ...) non la ferma: la TX la riaccende lei al passo dopo
  if (!checked && origin == TxControlOrigin::Local && wasAuto) m_nbmMaHalt = true;
  if (!checked && origin == TxControlOrigin::Local && wasAuto) nbmWpStayEnd ("Abilita TX tolto dall'operatore");   // voce 859
  // voce 935, seguito: come Arresta TX. Senza, il QSO lasciato a meta' sembrava finito e NBMODES si chiudeva dopo 3 s
  if (!checked && origin == TxControlOrigin::Local && wasAuto && m_nbmExitAtEnd.waiting ()) nbmExitAtEndDrop ("Abilita TX tolto dall'operatore");
  if (checked && ok) m_nbmTxOffWhy.clear ();   // voce 843
  else if (origin == TxControlOrigin::Local && wasAuto) m_nbmTxOffWhy = "Abilita TX tolto dall'operatore";
  if (!checked && origin != TxControlOrigin::Local && wasAuto && m_nbmMaOn)
    LOG_INFO ("MULTI ANSWER: TX spenta in automatico (non e' un Halt): la MA la riaccende se ha messaggi");
  // IC8TEM-Claude (4/12, log 12:47 ZL1RPC/WB3BBG: «ha messo in coda ma ho dovuto cliccare abilita tx ed ha fatto
  // cq»): con la MA a piu' slot e gente in coda, Abilita TX (o il doppio clic) prepara subito i messaggi per la
  // coda prima che parta la TX; prima partiva il CQ e la coda si serviva solo al periodo dopo
  if (checked && ok && origin == TxControlOrigin::Local && m_nbmMaOn && nbmMaSlotsEffective () > 1
      && !m_nbmMaQueue.isEmpty () && m_nbmMaMultiPeriod == m_nbmMaPeriod && !m_nbmMaPeriod.isEmpty ())
    {
      LOG_INFO ("MULTI ANSWER Abilita TX con " << m_nbmMaQueue.size () << " in coda: servo subito la coda invece del CQ");
      nbmMaMultiStep ();
    }
  // 4/12: la riga «TX ferma» della card Multi Answer segue subito Abilita TX; a ciclo d'eventi successivo,
  // cosi' vede il blocco gia' ripristinato dalle QScopedValueRollback della fine normale del QSO
  if (m_nbmMaOn) QTimer::singleShot (0, this, [this] {if (m_nbmMaOn) nbmMaRefresh ();});
  return ok;
}

bool MainWindow::installAutoTxEnabled (bool checked)
{
  ui->autoButton->setChecked (checked);
  // IC8TEM-Claude (4/12, revisione): ogni TX spenta blocca la Caccia (Abilita TX tolta, Halt UDP, Tune, ...);
  // fanno eccezione solo le pause della Caccia stessa e la fine normale del QSO (che ripristinano il valore).
  // Conta solo il passaggio accesa -> spenta: un «spegni» a TX gia' spenta non blocca una pausa della Caccia.
  if (!checked && m_auto) m_nbmHuntTxBlocked = true;
  if (checked) nbmFaultTxHoldEnd ();   // IC8TEM-Claude (22/12, voce 651): riaccesa, le risposte automatiche tornano
  if (!checked) nbmRepeatReset ();   // IC8TEM-Claude (5/12 notte): Enable TX spento, le ripetizioni ripartono da capo
  if (!checked) nbmTxDeferEnd ("Abilita TX spento");   // voce 521
  m_config.transceiver_tune (false);  // reset rig tuning
  if (checked) cancelWaitRetry (true);
  else invalidateWaitRetries ();
  if (!checked && !m_nbmWaitCallKeep && ui->DX_Call_Button->isChecked()) {   // voce 745: non dopo uno stop per QRM
      ui->DX_Call_Button->click ();                         // disable Wait & Call
      no_wait_and_call = false;                             // reset Wait & Call
  }
  m_specOp=m_config.special_op_id();
  ui->pbBandHopping->setChecked(false); // disable band hopping when Tx is enabled
  if (checked) {
      if (m_qsoCompletion && !m_qsoCompletion->waiting ()
          && m_qsoCompletion->phase != QsoCompletion::Phase::Ordinary
          && !(m_qsoCompletion->phase == QsoCompletion::Phase::TimedOut
               && repeatContextIsCurrent (m_qsoCompletion))) endQsoRepeat (QsoRepeatEnd::Superseded);
      m_auto = checked;
      if (pounce && !m_pounceSelectionTimer.isActive ()) m_pounceSelectionTimer.start (3000);
  } else {
      endQsoRepeat (QsoRepeatEnd::OperatorStop);
      cancelAutomaticCQSelection ();
      m_auto = false;
      m_bCallingCQ = false;
      ui->autoButton->setChecked(false);  // ensure autoButton is unchecked
      filtered = false;
      ignored = false;
      m_muted = false;
      m_autoRespondScores.reset();
  }
  if (m_mode=="WSPR" || m_mode=="FST4W")
    {
      m_beaconTxController.setAutoEnabled (checked);
    }
  bool const enableTxChanged = m_autoRespondPeriodState.setEnableTx(checked);
  if (checked && enableTxChanged && m_autoRespondPeriodState.armCurrentReceivePeriod(
        pendingCqAutoRespondIntent(), autoRespondPolicy())) {
    m_autoRespondScores.reset();
  }
  m_maxPoints=-1;
  if (checked && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ()) && autoRespondPolicy () != AutoRespondPolicy::None
      && CALLING == m_QSOProgress) {
      m_bAutoReply = false;         // ready for next
  }
  statusUpdate ();
  m_bEchoTxOK=false;
  if(m_mode=="Echo" and m_auto) {
    m_nclearave=1;
    echocom_.nsum=0;
  }
  m_tAutoOn=QDateTime::currentMSecsSinceEpoch()/1000;
  if(m_mode=="Echo") m_echoRunning=false;
  if (checked) setXIT (ui->TxFreqSpinBox->value ());
  check_button_color();
  return true;
}

void MainWindow::on_stopButton_clicked()                       //stopButton
{
  ui->pbBandHopping->setChecked(false); // disable band hopping
  monitor (false);
  m_loopall=false;
  finishReferenceSpectrumMeasurement(true);
  if (ui->DX_Call_Button->isChecked()) ui->DX_Call_Button->click ();
  invalidateWaitRetries ();
  no_wait_and_call = false;
  m_specOp=m_config.special_op_id();
  if (nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ()) and autoRespondPolicy () != AutoRespondPolicy::None and !m_diskData) {
    m_autoRespondScores.reset();
    if (!(m_mode=="Q65" or m_mode=="JT65")) {
      clearDX();                                   // clear dxCallEntry
      ui->dxGridEntry->clear ();                   // clear dxGridEntry
      if (!keepTx5) ui->tx5->setCurrentText("");   // clear tx5
    }
  }
  cancelAutomaticCQSelection ();
  nbmWpStayEnd ("Stop");   // voce 859
  nbmTxOffForStop ("Stop");
  ui->autoButton->setChecked(false);  // ensure auoButton is unchecked
  filtered = false;
  ignored = false;
  m_muted = false;
  check_button_color();
}

// IC8TEM-Claude (23/12, voce 699): «Stop» e l'apertura di un WAV spegnevano solo il pulsante: «Abilita TX» sembrava spento,
// m_auto restava acceso e la TX partiva al suo periodo, a Monitor spento. Vale come togliere «Abilita TX» a mano: un messaggio
// gia' in aria finisce, e niente la riaccende da solo. WSPR e FST4W tengono il loro stato nel BeaconTxController
void MainWindow::nbmTxOffForStop (char const * why)
{
  if (!m_auto && !m_beaconTxController.autoEnabled ()) return;
  LOG_INFO ("TX: «Abilita TX» spento da " << why);
  setAutoTxEnabled (false, TxControlOrigin::Local);
}

void MainWindow::on_pbBandHopping_clicked()
{
  if (m_auto) ui->pbBandHopping->setChecked(false); // don't allow band hopping when in QSO
}

void MainWindow::on_DecodeButton_clicked (bool /* checked */) //Decode request
{
  if (m_wav_load_coordinator.isLoading ()) {
    ui->DecodeButton->setChecked (false);
    return;
  }

  if(m_mode=="MSK144") {
    ui->DecodeButton->setChecked(false);
  } else if(m_mode=="JTTY") {
    jtty_again();
  } else {
    if(m_mode!="WSPR" && !decoderBusy ()) {
      if (usesJt9Process () && !m_decoderBackend->available ())
        {
          ui->DecodeButton->setChecked (false);
          // voce 496 pezzo 4: decoder fermo perche' manca un file, la scritta fissa nella barra lo dice gia'
          if (m_nbmMissingFile.isEmpty () && !m_nbmDecoderDown) showStatusRefusal (tr ("Decoder is starting; decode request skipped."));
          return;
        }
      m_manualDecode=true;
      dec_data.params.newdat=0;
      dec_data.params.nagain=1;
      decode();
    }
  }
}

void MainWindow::on_ClrAvgButton_clicked()
{
  m_nclearave=1;
  if (m_mode == "Q65") m_q65ClearAveragesPending = true;
  if (m_mode == "JT65") m_jt65ClearAveragesPending = true;   // voce 558: vale anche se la prossima decodifica salta
  if(m_mode=="Echo") {
    echocom_.nsum=0;
    m_echoGraph->clearAvg();
    m_wideGraph->restartTotalPower();
  } else {
    if(m_msgAvgWidget != NULL) {
      if(m_msgAvgWidget->isVisible()) m_msgAvgWidget->displayAvg("");
    }
    if(m_mode=="Q65") nbmQ65Averages (0, 0);   // voce 866
  }
}

void MainWindow::on_EraseButton_clicked ()
{
  qint64 ms=QDateTime::currentMSecsSinceEpoch();
  if (m_config.alternate_erase_button()) {
     ui->decodedTextBrowser->erase ();
     if((ms-m_msErase)<500) {
       ui->decodedTextBrowser2->erase ();
     }
  } else {
     ui->decodedTextBrowser2->erase ();
     if(m_mode=="WSPR" or m_mode=="Echo" or m_mode=="FST4W") {
       ui->decodedTextBrowser->erase ();
     } else {
       if((ms-m_msErase)<500) {
         ui->decodedTextBrowser->erase ();
       }
     }
  }
  m_msErase=ms;
}

void MainWindow::on_txb1_clicked()
{
  cancelAutomaticCQSelection ();
  if (ui->tx1->isEnabled ()) {
    m_ntx=1;
    m_QSOProgress = REPLYING;
    ui->txrb1->setChecked(true);
    if(m_transmitting) m_restart=true;
    if (m_auto) nbmTxNoteClick ("Tx1");   // voce 555
  }
  else {
    on_txb2_clicked ();
  }
}

void MainWindow::on_txb2_clicked()
{
    cancelAutomaticCQSelection ();
    m_ntx=2;
    m_QSOProgress = REPORT;
    ui->txrb2->setChecked(true);
    if(m_transmitting) m_restart=true;
    if (m_auto) nbmTxNoteClick ("Tx2");   // voce 555
}

void MainWindow::on_txb3_clicked()
{
    cancelAutomaticCQSelection ();
    m_ntx=3;
    m_QSOProgress = ROGER_REPORT;
    ui->txrb3->setChecked(true);
    if(m_transmitting) m_restart=true;
    if (m_auto) nbmTxNoteClick ("Tx3");   // voce 555
}

void MainWindow::on_txb4_clicked()
{
    cancelAutomaticCQSelection ();
    m_ntx=4;
    m_QSOProgress = ROGERS;
    ui->txrb4->setChecked(true);
    if(m_transmitting) m_restart=true;
    if (m_auto) nbmTxNoteClick ("Tx4");   // voce 555
}

void MainWindow::on_txb5_clicked()
{
    cancelAutomaticCQSelection ();
    m_ntx=5;
    m_QSOProgress = SIGNOFF;
    ui->txrb5->setChecked(true);
    if(m_transmitting) m_restart=true;
    if (m_auto) nbmTxNoteClick ("Tx5");   // voce 555
}

void MainWindow::on_txb6_clicked()
{
  cancelAutomaticCQSelection ();
  selectTx6Message ();
  if (m_auto) nbmTxNoteClick ("Tx6");   // voce 555
}

void MainWindow::selectTx6Message ()
{
    m_autoRespondPeriodState.disarm ();
    m_ntx=6;
    m_QSOProgress = CALLING;
    set_dateTimeQSO(-1);
    ui->txrb6->setChecked(true);
    if(m_transmitting) m_restart=true;
    if(m_mode=="MSK144" && !programStart && !m_band_changed && !keep_msk144_frequency
        && hasMsk144BaseFrequency ()) {
      if (requestNominalFrequencyChange (m_msk144basefreq, FrequencyRequestOrigin::User))
        {
          msk144qsy = false;
        }
    }
}

void MainWindow::on_lookupButton_clicked()                    //Lookup button
{
  qint64 ms=QDateTime::currentMSecsSinceEpoch();
  lookup();
  if((ms-m_msErase)<500) {
    QString hisCall=ui->dxCallEntry->text();
    if (hisCall !="") QDesktopServices::openUrl (QUrl {"https://www.qrz.com/db/" + hisCall});
  }
  m_msErase=ms;
}

void MainWindow::on_addButton_clicked()                       //Add button
{
  if(!ui->dxGridEntry->text ().size ()) {
    MessageBox::warning_message (this, tr ("Add to CALL3.TXT")
                                 , tr ("Please enter a valid grid locator"));
    return;
  }
  m_call3Modified=false;
  QString hisCall=ui->dxCallEntry->text();
  QString hisgrid=ui->dxGridEntry->text();
  QString newEntry=hisCall + "," + hisgrid;

  //  int ret = MessageBox::query_message(this, tr ("Add to CALL3.TXT"),
  //       tr ("Is %1 known to be active on EME?").arg (newEntry));
  //  if(ret==MessageBox::Yes) {
  //    newEntry += ",EME,,";
  //  } else {
  newEntry += ",,,";
  //  }

  QFile f1 {m_config.writeable_data_dir ().absoluteFilePath ("CALL3.TXT")};
  if(!f1.open(QIODevice::ReadWrite | QIODevice::Text)) {
    MessageBox::warning_message (this, tr ("Add to CALL3.TXT")
                                 , tr ("Cannot open \"%1\" for read/write: %2")
                                 .arg (f1.fileName ()).arg (f1.errorString ()));
    return;
  }
  if(f1.size()==0) {
    QTextStream out(&f1);
    out << "ZZZZZZ"
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        << Qt::endl
#else
        << endl
#endif
      ;
    f1.seek (0);
  }
  QFile f2 {m_config.writeable_data_dir ().absoluteFilePath ("CALL3.TMP")};
  if(!f2.open(QIODevice::ReadWrite | QIODevice::Truncate | QIODevice::Text)) {
    MessageBox::warning_message (this, tr ("Add to CALL3.TXT")
                                 , tr ("Cannot open \"%1\" for writing: %2")
                                 .arg (f2.fileName ()).arg (f2.errorString ()));
    return;
  }
  {
    QTextStream in(&f1);          //Read from CALL3.TXT
    QTextStream out(&f2);         //Copy into CALL3.TMP
    QString hc=hisCall;
    QString hc1="";
    QString hc2="000000";
    QString s;
    do {
      s=in.readLine();
      hc1=hc2;
      if(s.mid(0,2)=="//") {
        out << s + QChar::LineFeed; //Copy all comment lines
      } else {
        int i1=s.indexOf(",");
        hc2=s.mid(0,i1);
        if(hc>hc1 && hc<hc2) {
          out << newEntry + QChar::LineFeed;
          out << s + QChar::LineFeed;
          m_call3Modified=true;
        } else if(hc==hc2) {
          QString t {tr ("%1\nis already in CALL3.TXT"
                         ", do you wish to replace it?").arg (s)};
          int ret = MessageBox::query_message (this, tr ("Add to CALL3.TXT"), t);
          if(ret==MessageBox::Yes) {
            out << newEntry + QChar::LineFeed;
            m_call3Modified=true;
          }
        } else {
          if(s!="") out << s + QChar::LineFeed;
        }
      }
    } while(!s.isNull());
    if(hc>hc1 && !m_call3Modified) out << newEntry + QChar::LineFeed;
  }

  if(m_call3Modified) {
    auto const& old_path = m_config.writeable_data_dir ().absoluteFilePath ("CALL3.OLD");
    QFile f0 {old_path};
    if (f0.exists ()) f0.remove ();
    f1.copy (old_path);                       // copying as we want to
                                              // preserve symlinks
    f1.open (QFile::WriteOnly | QFile::Text); // truncates
    f2.seek (0);
    QByteArray tmp = f2.readAll();
    if (tmp != (const char*)NULL) f1.write (tmp);                 // copy contents
    else qDebug() << "tmp==NULL at f1.write";
    f2.remove ();
  }
}

void MainWindow::on_ignoreButton_clicked()                    //Ignore button
{
  addCallsignToignoreList();
}

void MainWindow::on_DX_Call_Button_clicked (bool checked)
{
  cancelWaitRetry (false);
  no_wait_and_call = false;
  m_nbmWaitCallKept.reset ();   // voce 745: acceso o spento, si riparte da capo
  m_nbmWaitCallTx = 0;
  WaitFeatureContext const waitContext {
    m_mode,
    m_specOp,
    m_config.Wait_features_enabled(),
    ui->cbAutoSeq->isChecked(),
    !m_hisCall.isEmpty(),
    m_config.NCCC_Sprint()
  };
  if (checked && wait_and_call_arming_eligible (waitContext)) {
      wait_and_call = true;       // toggle Wait & Call on when allowed
      // IC8TEM-Claude (22/12, voce 651): armato dopo un guasto: se il DX lo chiama direttamente risponde Wait & Reply
      nbmFaultTxHoldEnd ();
  } else {
      wait_and_call = false;      // toggle Wait & Call off in any other case
      ui->DX_Call_Button->setChecked (false);
      if (m_specOp==SpecOp::HOUND && m_config.superFox() && !m_auto) clearDX();
  }
  check_button_color();
  cancelBestSPForCQSelection ();
}

void MainWindow::on_genStdMsgsPushButton_clicked()          //genStdMsgs button
{
  ui->pbBandHopping->setChecked(false); // disable band hopping
  // IC8TEM-Claude (23/12, voce 729, da WSJT-X ffa162881): senza nominativo si pulisce anche il Tx5 (se non e' bloccato), come Alt+G
  genStdMsgsForSelection(m_rpt, ui->dxCallEntry->text().isEmpty());
  if (!m_bDoubleClicked && m_hisCall!="") {
      if (ui->tx1->isEnabled ()) {
          QTimer::singleShot (0, this, [this] {selectTxNextMessage(1);});
      } else {
          QTimer::singleShot (0, this, [this] {selectTxNextMessage(2);});
      }
      m_bMyCallStd=stdCall(m_config.my_callsign()); //ft8md
      m_bHisCallStd=stdCall(m_hisCall); //ft8md
      
  }
}

void MainWindow::on_tuneButton_clicked (bool checked)
{
  setTuneEnabled (checked, TxControlOrigin::Local);
}

void MainWindow::setTuneEnabled (bool checked, TxControlOrigin origin)
{
  if (checked && nbmTxHeldByMessage ())   // voci 604 e 651: come in canEnableAutoTx; il pedale funziona anche con un messaggio aperto
    {
      ui->tuneButton->setChecked (false);
      return;
    }
  // IC8TEM-Claude (10/12, voce 202): ascolto a rotazione (solo RX): Tune non si accende
  if (checked && nbm::rxhop::txBlocked (m_nbmRxHopOn))
    {
      ui->tuneButton->setChecked (false);
      showStatusRefusal (tr ("Band rotation listening (RX only): transmission blocked"));
      return;
    }
  // IC8TEM-Claude (17/12, voce 485): radio comandata da un altro NBMODES (solo ascolto): Tune non si accende
  if (checked && m_config.rig_listen_only ())
    {
      ui->tuneButton->setChecked (false);
      showStatusRefusal (tr ("Listen only: the radio is controlled by another NBMODES, no transmission."));
      return;
    }
  // IC8TEM-Claude (22/12, voce 591): radio che si sta collegando: la portante partirebbe sulla sua frequenza
  if (checked && nbmNoRigBlocksTx (origin == TxControlOrigin::Local))
    {
      ui->tuneButton->setChecked (false);
      updateRadioModeStatus ();
      return;
    }
  if (checked) endQsoRepeat (QsoRepeatEnd::Superseded);
  cancelRigTune ();
  bool const recovering_mode = checked && !m_config.radio_mode_ready ();
  if (checked && ((origin == TxControlOrigin::Automatic && m_config.radio_mode_yielded ())
                  || !m_config.prepare_radio_mode ()))
    {
      ui->tuneButton->setChecked (false);
      updateRadioModeStatus ();
      if (origin == TxControlOrigin::Local) nbmNoRigTxNote ();   // voce 572
      return;
    }
  if (checked) m_autoRespondPeriodState.disarm();
  rigTuneTimer.stop ();
  ui->pbBandHopping->setChecked(false); // disable band hopping
  // prevent tuning on top of a SuperFox message
  if (SpecOp::HOUND==m_specOp && m_config.superFox() && !m_tune) {
    QDateTime now = QDateTime::currentDateTimeUtc();
    int s = now.time().toString("ss").toInt();
    if ((s >= 0 && s < 15) || (s >= 30 && s < 45)) {
      ui->tuneButton->setChecked (false);
      m_config.transceiver_tune (false);  // reset rig tuning
      return;
    }
  }
  m_config.transceiver_tune (false);  // reset rig tuning
  if (blocked && (checked || !m_tune)) return;   // voce 623: lo stop di un Tune acceso non si perde mai
  if (checked && (m_mode=="WSPR" || m_mode=="FST4W")
      && m_beaconTxController.tuneKind () == BeaconTx::TuneKind::None)
    {
      processBeaconActions (m_beaconTxController.tuneStarted (BeaconTx::TuneKind::Manual));
    }
  if (m_auto && !(m_mode=="WSPR" || m_mode=="FST4W")) ui->autoButton->click();   // stop any other transmission
  invalidateWaitRetries ();
  if (checked && !m_footswitchTune && m_config.tune_watchdog() && !(m_mode=="WSPR" || m_mode=="FST4W")) {
      tuneATU_Timer.start (m_config.tune_watchdog_time()*1000); // tune watchdog
  }
  if (!checked) {
      tuneATU_Timer.stop ();    // stop tune watchdog when stopping Tune manually
      ui->tuneButton->setText(tr ("Tune")); // IC8TEM-Claude (5/12, Tune tr): testo traducibile
  }
  static bool lastChecked = false;
  if (lastChecked == checked) return;
  lastChecked = checked;
  if (checked && m_tune==false) { // we're starting tuning so remember Tx and change pwr to Tune value
    m_footswitchPowerBypass = m_footswitchTune;
    if (m_config.pwrBandTuneMemory () && !m_footswitchTune) {
      auto const curBand = operatingBandName ();
      m_pwrBandTxMemory[curBand] = ui->outAttenuation->value(); // remember our Tx pwr
      m_PwrBandSetOK = false;
      if (m_pwrBandTuneMemory.contains(curBand)) {
        nbm::VolumeCauseScope const why {"memoria potenza Tune"};   // IC8TEM-Claude (16/12, voce 446): causa nel registro
        ui->outAttenuation->setValue(m_pwrBandTuneMemory[curBand].toInt()); // set to Tune pwr
      }
      m_PwrBandSetOK = true;
    }
  }
  if (m_tune) {
    tuneButtonTimer.start(250);
  } else {
    m_sentFirst73=false;
    itone[0]=0;
    if (recovering_mode) applyMonitorEffects (true, false);
    else on_monitorButton_clicked (true);
    setXIT (ui->TxFreqSpinBox->value ());
    m_tune=true;
  }
  if (m_tci_audio) Q_EMIT m_config.transceiver_tune(checked);
  else Q_EMIT tune (checked);
}

void MainWindow::reset_transmit_controls_after_stop ()
{
  endQsoRepeat (QsoRepeatEnd::AutoDisabled);
  m_autoRespondPeriodState.setEnableTx(false);
  ui->pbBandHopping->setChecked(false); // disable band hopping
  m_btxok=false;
  m_bCallingCQ = false;
  m_bAutoReply = false;         // ready for next
  m_maxPoints=-1;
  if (!m_nbmWaitCallKeep && ui->DX_Call_Button->isChecked()) ui->DX_Call_Button->click ();   // voce 745
  invalidateWaitRetries ();
  tuneATU_Timer.stop ();        // stop tune watchdog when stopping Tune manually
  no_wait_and_call = false;
  m_specOp=m_config.special_op_id();
  if (nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ()) && autoRespondPolicy () != AutoRespondPolicy::None) {
      m_autoRespondScores.reset();
  }
  cancelAutomaticCQSelection ();
  ui->autoButton->setChecked(false);  // ensure autoButton is unchecked
  ui->tuneButton->setChecked (false);
  ui->tuneButton->setText(tr ("Tune")); // IC8TEM-Claude (5/12, Tune tr): testo traducibile
  m_tune=false;
  m_footswitchTune=false;
  m_bTxTime=false;
  filtered = false;
  ignored = false;
  m_muted = false;
  check_button_color();
}

void MainWindow::on_stopTxButton_clicked()                    // Stop Tx
{
  nbmCallArmHalt ();   // voce 90: Halt TX e' prioritario, l'aggancio si spegne
  requestTxStop (TxEvidence::TxStopReason::UserHalt);
}

void MainWindow::requestTxStop (TxEvidence::TxStopReason reason)
{
  // voce 935: Arresta TX annulla «Chiudi a fine QSO»: l'operatore e' alla radio e il QSO non finisce piu' da solo
  // (seguito) non lo stop dell'auto-sequenza a QSO finito: passa da Arresta TX, ma e' la fine che si aspettava
  if (reason == TxEvidence::TxStopReason::UserHalt && !m_nbmSequenceStop && m_nbmExitAtEnd.waiting ()) nbmExitAtEndDrop ("Arresta TX");
  nbmRepeatReset ();   // IC8TEM-Claude (5/12 notte): dopo uno stop le ripetizioni ripartono da capo
  nbmQsoDoneStop ();      // voce 770
  nbmSpotCallCancel ();   // giro 31: uno stop ferma anche la chiamata che aspetta la radio
  // IC8TEM-Claude (8/12, voce 0): RR73 cambiato in aria e TX fermata prima della fine: niente registrazione
  if (m_transmitting || g_iptt == 1) nbmTxSwitchTxEnded (true);
  nbmTxSwitchMaDrop ();          // voce 555: gli RR73 della MA non ancora partiti
  nbmTxSwitchFlushOwed ({});     // e i QSO gia' confermati col mio 73 interrotto vanno nel registro
  if (reason == TxEvidence::TxStopReason::UserHalt)
    endQsoRepeat (QsoRepeatEnd::OperatorStop);
  else endQsoRepeat (QsoRepeatEnd::Fault);
  cancelRigTune ();
  setBestSPArmed (false);
  noteTxStopReason (reason);
  if (reason == TxEvidence::TxStopReason::UserHalt) m_nbmTxOffWhy = "Arresta TX (operatore o comando equivalente)";   // voce 843: anche a TX gia' spenta
  // IC8TEM-Claude (4/12, revisione): stop vero (Halt, errore, DX occupato): Caccia e MA non riaccendono la TX.
  // Non in noteTxStopReason: li' passano anche gli errori audio solo segnalati, con la TX che continua.
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;
  m_nbmTxClickPeriod = -1;   // voce 555: dopo uno stop serve un clic nuovo
  nbmTxDeferEnd ("TX fermata");   // voce 521
  bool const pending_start = m_tx_when_ready || ptt1Timer.isActive ();
  m_tx_when_ready = false;
  ptt1Timer.stop ();
  TxAgainTimer.stop ();
  m_restart = false;
  if (m_beaconTxController.txLifecycle () == BeaconTx::TxLifecycle::Decided
      || m_beaconTxController.txLifecycle () == BeaconTx::TxLifecycle::StartRequested)
    {
      processBeaconActions (m_beaconTxController.transmitWindowEnded ());
    }
  if (m_beaconTxController.active ())
    {
      m_beaconTxController.setAutoEnabled (false);
    }
  if (m_tune) stop_tuning ();
  if (m_auto) auto_tx_mode (false);
  reset_transmit_controls_after_stop ();
  // Reported PTT may remain high while the delayed PTT-off is already pending.
  if (pending_start || g_iptt == 1 || m_transmitting
      || m_jttyTxLifecycle.active () || !m_jttyTransmitQueue.empty ())
    {
      stopTx ();
    }
#ifdef WIN32
  finalizeMmttyExternalAbort ();
#endif
}

void MainWindow::on_pbR2T_clicked()
{
  ui->TxFreqSpinBox->setValue(ui->RxFreqSpinBox->value ());
}

void MainWindow::on_pbT2R_clicked()
{
  if (ui->RxFreqSpinBox->isEnabled ())
    {
      ui->RxFreqSpinBox->setValue (ui->TxFreqSpinBox->value ());
    }
}

void MainWindow::on_pbR2T_2_clicked()
{
    ui->TxFreqSpinBox_2->setValue(ui->RxFreqSpinBox_2->value ());
}

void MainWindow::on_pbT2R_2_clicked()
{
    ui->RxFreqSpinBox_2->setValue (ui->TxFreqSpinBox_2->value ());
}

void MainWindow::on_readFreq_clicked()
{
  if (m_transmitting) return;
  m_config.transceiver_allow_reopen ();   // IC8TEM-Claude (16/12, voce 413): dopo «Spegni la radio» a mano

  if (m_operatingFrequency.recoveryRequired ())
    {
      m_frequencyRetryRequested = true;
      rigOpen ();
      return;
    }

  if (m_config.transceiver_online ())
    {
      m_config.sync_transceiver (true, true);
    }
}

void MainWindow::on_cbFast9_clicked(bool b)
{
  if(m_mode=="JT9") {
    m_bFast9=b;
//    ui->cbAutoSeq->setVisible(b);
    // FreqCal and JT65 run setupJT9 first; a JT9 request queued from there would replace them.
    if (!(m_modeSetupActive && (m_modeSetupMode == "FreqCal" || m_modeSetupMode == "JT65"))) {
      blocked=true;   // needed to prevent a loop
      on_actionJT9_triggered();
      QTimer::singleShot (50, this, [=] {blocked = false;});   // needed to prevent a loop
    }
    QTimer::singleShot (200, this, [=] {
      if(m_mode=="JT9") m_settings->setValue("JT9_Fast",m_bFast9);
    });
  }

  if(b) {
    m_TRperiod = ui->sbTR->value ();
  } else {
    m_TRperiod=60.0;
  }
  progressBar.setMaximum(int(m_TRperiod));
  m_wideGraph->setPeriod(m_TRperiod,m_nsps);
  fast_config(b);
  statusChanged ();
}

void MainWindow::on_pbTxNext_clicked(bool b)
{
  if (m_mode=="WSPR" || m_mode=="FST4W")
    {
      auto const pendingStart = m_beaconTxController.txLifecycle ()
        == BeaconTx::TxLifecycle::StartRequested;
      auto const planId = m_beaconTxController.txPlanId ();
      processBeaconActions (m_beaconTxController.setTxNext (b));
      if (!b && pendingStart && !m_beaconTxController.transmitWindow ())
        {
          m_tx_when_ready = false;
          ptt1Timer.stop ();
          if (m_transmitting) stopTx ();
          else
            {
              g_iptt = 0;
              processBeaconActions (m_beaconTxController.txStopped (planId));
            }
        }
    }
  if (b && !ui->autoButton->isChecked ())
    {
      ui->autoButton->click (); // make sure Tx is possible
    }
}

void MainWindow::on_pbFoxReset_clicked()
{
  if(m_specOp!=SpecOp::FOX) return;
  auto button = MessageBox::query_message (this, tr ("Confirm Reset"),
      tr ("Are you sure you want to clear the QSO queues?"));
  if(button == MessageBox::Yes) {
    FoxReset("Manual Reset");
  }
}

void MainWindow::on_pbFreeText_clicked()
{
  bool ok;
  QString freeTextMsg;
  if(m_config.superFox()) {
    freeTextMsg = QInputDialog::getText (this, tr("Free Text Message"),
           tr("Message:"), QLineEdit::Normal, m_freeTextMsg0, &ok).left(26);
  } else {
    freeTextMsg = QInputDialog::getText (this, tr("Free Text Message"),
           tr("Message:"), QLineEdit::Normal, m_freeTextMsg0, &ok).left(13);
  }
  if(!ok) return;

  freeTextMsg=freeTextMsg.toUpper();
  if(m_config.superFox()) {
    // Mirrors valid_sfox_free_text in lib/superfox/sfox_pack.f90.
    QString const validChars {" 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-./?"};
    for(QChar const ch: freeTextMsg) {
      if(!validChars.contains(ch)) {
        QString const message = tr ("SuperFox free text may only contain "
            "spaces, digits, uppercase letters, and + - . / ?.");
        MessageBox::warning_message (this, tr ("Free Text Message"), message);
        return;
      }
    }
  }

  m_freeTextMsg=freeTextMsg;
  m_freeTextMsg0=m_freeTextMsg;
}

void MainWindow::on_pbBestSP_toggled (bool checked)
{
  setBestSPArmed (checked);
}

void MainWindow::cancelAutomaticCQSelection ()
{
  m_autoRespondPeriodState.disarm ();
  pounce = false;
  m_autoRespondSelectionLatch.clear ();
  m_pounceSelectionTimer.stop ();
  if (m_waitCallTimeoutOwner == WaitCallTimeoutOwner::Pounce) cancelWaitRetry (false);
}

MainWindow::CompetingCQSelection MainWindow::competingCQSelection () const
{
  WaitFeatureContext const context {
    m_mode, m_specOp, m_config.Wait_features_enabled (), ui->cbAutoSeq->isChecked (),
    !m_hisCall.isEmpty (), m_config.NCCC_Sprint ()
  };
  if (wait_and_call && !no_wait_and_call && wait_and_call_arming_eligible (context))
    return CompetingCQSelection::WaitAndCall;
  if (pounce && context.waitFeaturesEnabled && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ())
      && autoRespondPolicy () != AutoRespondPolicy::None)
    return CompetingCQSelection::WaitAndPounce;
  return CompetingCQSelection::None;
}

void MainWindow::cancelBestSPForCQSelection ()
{
  if (!m_bestSP.armed ()) return;
  switch (competingCQSelection ())
    {
    case CompetingCQSelection::WaitAndCall:
      setBestSPArmed (false, tr ("Best S+P canceled: Wait & Call is active."));
      break;
    case CompetingCQSelection::WaitAndPounce:
      setBestSPArmed (false, tr ("Best S+P canceled: Wait & Pounce is active."));
      break;
    case CompetingCQSelection::None:
      break;
    }
}

void MainWindow::setBestSPArmed (bool armed, QString const& feedback)
{
  bool const wasArmed = m_bestSP.armed ();
  bool const wanted = armed;
  auto status = feedback;
  if (armed && (!m_config.best_sp_new_dxcc () && !m_config.best_sp_new_call_on_band ()))
    {
      armed = false;
      status = tr ("Enable a selection category in Settings > Advanced > Best S+P.");
    }
  if (armed && (m_mode != "FT4" || m_transmitting || m_txing || g_iptt
                || m_tx_when_ready || ptt1Timer.isActive ()))
    {
      armed = false;
      status = tr ("Best S+P is available in FT4 while receiving.");
    }
  if (armed && CALLING != m_QSOProgress)
    {
      armed = false;
      status = tr ("Best S+P is available before starting a QSO.");
    }
  if (armed)
    switch (competingCQSelection ())
      {
      case CompetingCQSelection::WaitAndCall:
        armed = false;
        status = tr ("Turn off Wait & Call before arming Best S+P.");
        break;
      case CompetingCQSelection::WaitAndPounce:
        armed = false;
        status = tr ("Turn off Wait & Pounce before arming Best S+P.");
        break;
      case CompetingCQSelection::None:
        break;
      }
  if (armed && !wasArmed) m_bestSP.arm (QDateTime::currentDateTimeUtc ());
  else if (!armed && wasArmed) m_bestSP.cancel ();
  QSignalBlocker const blocker {ui->pbBestSP};
  ui->pbBestSP->setChecked (m_bestSP.armed ());
  QString const style = m_bestSP.armed () && !m_config.button_coloring_disabled ()
    ? "QPushButton{color:red}" : "";
  if (ui->pbBestSP->styleSheet () != style) ui->pbBestSP->setStyleSheet (style);
  if (status.isEmpty ())
    {
      if (armed && !wasArmed) status = tr ("Best S+P armed. Waiting for decode completion.");
      else if (!armed && wasArmed) status = tr ("Best S+P canceled.");
    }
  if (status.isEmpty ()) return;
  ui->pbBestSP->setAccessibleDescription (status);
  ui->pbBestSP->setStatusTip (status);
  if (wanted && !armed) showStatusRefusal (status);   // voce 581: rifiutato
  else showStatusMessage (status);
}

void MainWindow::on_houndButton_clicked (bool checked)
{
  // IC8TEM-Claude (16/12, voce 402): stessa strada del menu (mai durante la TX, domanda con un QSO in corso);
  // acceso = Hound o SuperHound secondo la casella SuperFox, come prima
  nbmDxpedRequest (!checked ? nbm::dxped::Choice::Off
                   : m_config.superFox () ? nbm::dxped::Choice::SuperHound : nbm::dxped::Choice::Hound);
}

void MainWindow::configureHound (bool checked, ModeEntry::RetunePolicy policy)
{
  if (checked) {
    HoldTxFreqStatus = ui->cbHoldTxFreq->isChecked();  // save state of the Hold Tx Freq checkbox
    m_config.setSpecial_Hound();
    ui->tx1->setVisible(true);
  } else {
    m_config.setSpecial_None();
  }
  m_specOp=m_config.special_op_id();
  nbmApplyTx1 ();   // voce 658: Hound usa sempre Tx1; uscendo, anche col ritorno automatico, torna la scelta dell'operatore
  set_mode ("FT8", policy);
  check_button_color();
}

void MainWindow::on_cbHoldTxFreq_clicked (bool)
{
    HoldTxFreqStatus = ui->cbHoldTxFreq->isChecked();  // save state of the Hold Tx Freq checkbox
}

void MainWindow::on_ft8Button_clicked()
{
    if (m_specOp==SpecOp::HOUND or m_specOp==SpecOp::FOX) {
      m_config.setSpecial_None();
      m_specOp=m_config.special_op_id();
    }
    on_actionFT8_triggered();
}

void MainWindow::on_ft4Button_clicked()
{
    on_actionFT4_triggered();
}

void MainWindow::on_msk144Button_clicked()
{
    on_actionMSK144_triggered();
}

void MainWindow::on_q65Button_clicked()
{
    if (m_specOp==SpecOp::Q65_PILEUP) {
      m_q65PileupCopiedLastRxCall.clear();
      m_q65PileupCopiedCallers.clear();
      m_config.setSpecial_None();
      m_specOp=m_config.special_op_id();
      // Pileup temporarily skips Tx1; the current callsign can require it on exit.
      nbmApplyTx1 ();   // voce 658
    }
    on_actionQ65_triggered();
}

void MainWindow::on_jt65Button_clicked()
{
    on_actionJT65_triggered();
}

// IC8TEM-Claude (20/12, voce 544): pulsante JTTY della riga dei modi (vista classica)
void MainWindow::on_jttyButton_clicked()
{
    on_actionJTTY_triggered();
}

void MainWindow::on_echoButton_clicked()
{
    on_actionEcho_triggered();
}

void MainWindow::on_pb15A_clicked()
{
    ui->sbTR->setValue(15);
    ui->sbSubmode->setValue(0);
}

void MainWindow::on_pb15C_clicked()
{
    ui->sbTR->setValue(15);
    ui->sbSubmode->setValue(2);
    ui->TxFreqSpinBox->setValue(700);
}

void MainWindow::on_pb30B_clicked()
{
    ui->sbTR->setValue(30);
    ui->sbSubmode->setValue(1);
}

void MainWindow::on_pb60C_clicked()
{
    ui->sbTR->setValue(60);
    ui->sbSubmode->setValue(2);
}

void MainWindow::on_pb60D_clicked()
{
    ui->sbTR->setValue(60);
    ui->sbSubmode->setValue(3);
}

void MainWindow::on_pb60E_clicked()
{
    ui->sbTR->setValue(60);
    ui->sbSubmode->setValue(4);
    ui->TxFreqSpinBox->setValue(700);
}

void MainWindow::on_pb160_clicked()
{
  requestBandButtonFrequency (1840000, 1837000, m_msk144_tr);
}

void MainWindow::on_pb80_clicked()
{
  requestBandButtonFrequency (3573000, 3576000, m_msk144_tr);
}

void MainWindow::on_pb60_clicked()
{
  requestBandButtonFrequency (5357000, 5357000, m_msk144_tr);
}

void MainWindow::on_pb40_clicked()
{
  requestBandButtonFrequency (7074000, 7077000, m_msk144_tr);
}

void MainWindow::on_pb30_clicked()
{
  requestBandButtonFrequency (10136000, 10139000, m_msk144_tr);
}

void MainWindow::on_pb20_clicked()
{
  requestBandButtonFrequency (14074000, 14077000, m_msk144_tr);
}

void MainWindow::on_pb17_clicked()
{
  requestBandButtonFrequency (18100000, 18103000, m_msk144_tr);
}

void MainWindow::on_pb15_clicked()
{
  requestBandButtonFrequency (21074000, 21077000, m_msk144_tr);
}

void MainWindow::on_pb12_clicked()
{
  requestBandButtonFrequency (24915000, 24918000, m_msk144_tr);
}

void MainWindow::on_pb10_clicked()
{
  requestBandButtonFrequency (28074000, 28077000, m_msk144_tr);
}

void MainWindow::on_pb6_clicked()
{
  requestBandButtonFrequency (50313000, 50316000, m_msk144_tr6);
}

void MainWindow::on_pb2_clicked()
{
  requestBandButtonFrequency (144074000, 144077000, m_msk144_tr2);
}

void MainWindow::on_pb70_clicked()
{
  requestBandButtonFrequency (432074000, 432077000, m_msk144_tr);
}

void MainWindow::on_pb8_clicked()
{
  requestBandButtonFrequency (40680000, 40680000, m_msk144_tr);
}

void MainWindow::on_pb50_clicked()
{
  requestBandButtonFrequency (50313000, 50316000, m_msk144_tr6);
}

void MainWindow::on_pb4_clicked()
{
  requestBandButtonFrequency (70154000, 70154000, m_msk144_tr6);
}

void MainWindow::on_pb144_clicked()
{
  requestBandButtonFrequency (144074000, 144077000, m_msk144_tr2);
}

void MainWindow::on_pb220_clicked()
{
  requestBandButtonFrequency (222174000, 222177000, m_msk144_tr);
}

void MainWindow::on_pb432_clicked()
{
  requestBandButtonFrequency (432174000, 432177000, m_msk144_tr);
}

// IC8TEM-Claude (22/12, voce 660, IC8TEM: «introduci una nuova banda RS-44 FT4: in uplink siamo a 145993 LSB e downlink 435612
// USB»): modo, coppia di frequenze, split e Doppler si mettono a posto da soli (mainwindow_satelliti.cpp, mainwindow_rs44.cpp)
void MainWindow::on_pbRS44_clicked()
{
  nbmSatPrepare (nbm::satband::Band::Rs44);
  requestBandButtonFrequency (435612000, 435612000, m_msk144_tr);
}

void MainWindow::on_pb902_clicked()
{
  requestBandButtonFrequency (902174000, 902177000, m_msk144_tr);
}

void MainWindow::on_pb23_clicked()
{
  requestBandButtonFrequency (1296065000, 1296065000, m_msk144_tr);
}

void MainWindow::on_pb13_clicked()
{
  requestBandButtonFrequency (2304065000, 2304065000, m_msk144_tr);
}

// IC8TEM-Claude (9/12, QO-100): trasponder a banda stretta, discesa 10489,540 (FT8 e FT4)
// voce 659: un clic mette a posto anche la coppia di frequenze, l'SDR e lo split (widgets/mainwindow_satelliti.cpp)
void MainWindow::on_pbQO100_clicked()
{
  nbmSatPrepare (nbm::satband::Band::Qo100);
  requestBandButtonFrequency (10489540000, 10489540000, m_msk144_tr);
}

void MainWindow::on_pb9_clicked()
{
  requestBandButtonFrequency (3400065000, 3400065000, m_msk144_tr);
}

void MainWindow::on_pb5G_clicked()
{
  requestBandButtonFrequency (5760200000, 5760200000, m_msk144_tr);
}

void MainWindow::on_pb10G_clicked()
{
  requestBandButtonFrequency (10368200000, 10368200000, m_msk144_tr);
}

void MainWindow::on_pb24G_clicked()
{
  requestBandButtonFrequency (24048200000, 24048200000, m_msk144_tr);
}

void MainWindow::on_pbSendMessage_clicked()
{
  commitJttyLiveEntry ();
}

void MainWindow::on_pbF1_clicked()
{
  sendJttyFunctionKey(1);
}

void MainWindow::on_pbF2_clicked()
{
  sendJttyFunctionKey(2);
}

void MainWindow::on_pbF3_clicked()
{
  sendJttyFunctionKey(3);
}

void MainWindow::on_pbF4_clicked()
{
  sendJttyFunctionKey(4);
}

void MainWindow::on_pbF5_clicked()
{
  sendJttyFunctionKey(5);
}

void MainWindow::on_pbF6_clicked()
{
  sendJttyFunctionKey(6);
}

void MainWindow::on_pbF7_clicked()
{
  sendJttyFunctionKey(7);
}

void MainWindow::on_pbF8_clicked()
{
  sendJttyFunctionKey(8);
}

void MainWindow::on_pbSF1_clicked()
{
  sendJttyFunctionKey(9);
}

void MainWindow::on_pbSF2_clicked()
{
  sendJttyFunctionKey(10);
}

void MainWindow::on_pbSF3_clicked()
{
  sendJttyFunctionKey(11);
}

void MainWindow::on_pbSF4_clicked()
{
  sendJttyFunctionKey(12);
}

void MainWindow::on_pbSF5_clicked()
{
  sendJttyFunctionKey(13);
}

void MainWindow::on_pbSF6_clicked()
{
  sendJttyFunctionKey(14);
}

void MainWindow::on_pbSF7_clicked()
{
  sendJttyFunctionKey(15);
}

void MainWindow::on_pbSF8_clicked()
{
  sendJttyFunctionKey(16);
}

void MainWindow::on_pbEditJttyMacros_clicked()
{
  JttyMacroEditor editor {m_jttyMacros, this};
  if (editor.exec () != QDialog::Accepted) return;
  m_jttyMacros = editor.library ();
  refreshJttyMacroControls ();
}
