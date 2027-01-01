// NBMODES-IC8TEM - comportamenti anomali (GPLv3)
// IC8TEM-Claude (18/12, voce 495): decisioni di IC8TEM del 18/12 mattina per la 1.11.0 (docs/REQUISITI-IC8TEM.md,
// «Comportamenti anomali»). Le decisioni stanno in funzioni pure: NbmAudioStall.hpp (test_nbm_audio_stall),
// NbmResume.hpp (test_nbm_resume), NbmUdpPorts.hpp (test_nbm_udp_ports).
#include "Logger.hpp"
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "NbmPowerEvents.hpp"
#include "NbmHostDialogs.hpp"   // voce 935
#include "Radio.hpp"
#include "Audio/NbmIcomLan.hpp"
#include "Audio/NbmIcomLanAudio.hpp"
#include "Audio/NbmSdrInput.hpp"

#include <algorithm>

#include <QApplication>
#include <QAudioDeviceInfo>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QInputDialog>
#include <QLockFile>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QMetaObject>
#include <QPointer>
#include <QString>
#include <QTimer>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

extern qint32 g_iptt;   // widgets/mainwindow.cpp: PTT acceso

// IC8TEM-Claude (22/12, voce 574): un blocco di audio di ricezione e' arrivato. Un blocco di soli zeri arriva ma non e'
// audio; di solito bastano i primi campioni per saperlo
void MainWindow::nbmRxAudioSeen (short const * samples, int count)
{
  using namespace nbm::audiostall;
  m_nbmLastRxAudioMs = QDateTime::currentMSecsSinceEpoch ();
  m_nbmLastRxAudioMono = nbm::power::uptimeMs ();   // voce 495: per il controllo «nessun audio»
  if (!hasSound (samples, count)) return;
  m_nbmLastRxSoundMono = m_nbmLastRxAudioMono;
  if (hasSound (samples, count, kLoudSpan)) m_nbmLastRxLoudMono = m_nbmLastRxAudioMono;
}

// Audio di ricezione fermo da 5 s (cavo USB staccato, driver bloccato): la chiama il controllo «nessun audio» del
// riquadro Stato, una volta per buco. IC8TEM: «Avviso dopo 5 s e riprova». La TX si ferma e «Abilita TX» si spegne:
// senza audio NBMODES non sente il corrispondente e trasmetterebbe alla cieca (o, col cavo USB della radio staccato,
// non trasmetterebbe affatto con la radio in TX). Quando l'audio torna la TX resta spenta: la riaccende l'operatore.
QString MainWindow::nbmAudioStalled (qint64 silentMs)
{
  bool const txOn = m_auto || m_transmitting || m_tune || g_iptt == 1;
  LOG_WARN ("Audio fermo da " << silentMs / 1000 << " s: "
            << (txOn ? "TX fermata e «Abilita TX» spento (lo riaccende l'operatore)" : "TX gia' spenta"));
  // revisione: anche con la TX gia' spenta Multi Answer e Caccia non la riaccendono da sole quando tornano le
  // decodifiche (come dopo uno stop: la riaccende l'operatore)
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;
  m_nbmTxOffWhy = "audio di ricezione fermo";   // voce 843
  if (!txOn) return {};
  nbmFaultTxHold ();   // voce 651: ne' Wait & Reply, l'Hound, l'Aggancio e i Reply via UDP
  requestTxStop (TxEvidence::TxStopReason::Error);
  m_nbmTxOffWhy = "audio di ricezione fermo";
  return tr ("Transmission stopped: enable it again when the audio is back.");
}

// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): standby o ibernazione del PC. Al risveglio
// porte USB/seriali, scheda audio USB e collegamento TCI sono spesso ripartiti da capo; NBMODES non lo sapeva e con
// «Abilita TX» acceso al periodo dopo partiva una TX con CAT e audio morti. Due segni del risveglio: il messaggio di
// Windows (nbm::power) e il buco nel giro di 1 s di questo timer (riserva, e fuori da Windows); nbm::resume::Detector
// ne tiene uno solo. Per il TCI la guardia della voce 485 (TciLiveness, kGapMs) non da' il server per fermo dopo il buco:
// qui lo si riapre e basta, come la radio seriale.
// IC8TEM-Claude (20/12, voce 551): da dove arriva l'avviso, per il registro (sul Mac gli avvisi arrivano da IOKit)
#ifdef Q_OS_MACOS
#define NBM_POWER_NOTICE "avviso di macOS"
#else
#define NBM_POWER_NOTICE "avviso di Windows"
#endif

// IC8TEM-Claude (1/1, voce 935): le stazioni con un QSO aperto adesso, anche negli slot della Multi Answer e del Fox. A TX del
// tutto spenta nessuna: un QSO fermo non finisce da solo e il DX resta nella casella anche dopo (voce 803)
QStringList MainWindow::nbmOpenQsoCalls () const
{
  QStringList calls;
  auto const add = [&calls] (QString const& call) {
      auto const c = call.trimmed ().toUpper ();
      if (!c.isEmpty () && !calls.contains (c)) calls << c;
    };
  if (m_auto || m_transmitting)
    {
      // anche gia' registrato, finche' il mio ultimo messaggio e' in aria
      if (nbmDxQsoOpen () || (m_transmitting && !m_tune && m_QSOProgress != CALLING)) add (m_hisCall);
      // seguito: gia' nel log ma con l'RR73 ancora da ripetere (MSK144 e Q65 fino al suo 73, voce 237 ai deboli)
      if (m_auto && ((m_qsoCompletion && m_qsoCompletion->waiting ()
                      && m_qsoCompletion->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod))
                     || m_nbmWeakRr73.left > 0)) add (m_hisCall);
      if (nbmMaServing ())
        {
          add (m_nbmMaTarget);
          for (auto const& sl : m_nbmMaSlots) add (sl.call);
        }
      if (SpecOp::FOX == m_specOp) for (auto const& call : m_foxQSOinProgress) add (call);
    }
  if (m_nbmTxSwitchPending.active ()) add (m_nbmTxSwitchPending.call);
  return calls;
}

// seguito: con «Chiudi a fine QSO» si risponde solo alle stazioni che si aspettano, anche se tornano in coda (Multi Answer: uno
// slot tolto perche' non si sentiva piu'); una nuova resterebbe a meta'
bool MainWindow::nbmExitAtEndAllows (QString const& call) const
{
  if (!m_nbmExitAtEnd.waiting ()) return true;
  auto const base = Radio::base_callsign (call);
  return std::any_of (m_nbmExitAtEndCalls.cbegin (), m_nbmExitAtEndCalls.cend (), [&base] (QString const& asked) {
      return Radio::base_callsign (asked) == base;
    });
}

void MainWindow::nbmExitAtEndArm (bool extract)
{
  // se e' finito mentre si rispondeva restano i nomi della domanda: non sono piu' aperti e si chiude fra pochi secondi
  auto const open = nbmOpenQsoCalls ();
  if (!open.isEmpty ()) m_nbmExitAtEndCalls = open;
  m_nbmExitAtEndExtract = extract;
  m_nbmExitAtEnd.arm (nbm::power::uptimeMs (), m_TRperiod);
  auto const latest = QDateTime::currentDateTimeUtc ().addMSecs (nbm::closing::ExitAtEnd::capMs (m_TRperiod));
  LOG_INFO ("Chiusura a fine QSO chiesta: aspetto " << m_nbmExitAtEndCalls.join (", ").toStdString ()
            << ", al massimo fino alle " << latest.toString ("HH:mm:ss").toStdString () << " UTC");
  m_nbmExitAtEndWindow = nbm::exitPendingWindow (this, m_nbmExitAtEndCalls, latest.toString ("HH:mm") + QStringLiteral (" UTC"),
                                                 [this] {nbmExitAtEndDrop ("annullata dall'operatore");});
  auto * t = new QTimer {m_nbmExitAtEndWindow.data ()};   // finisce con la finestrella
  connect (t, &QTimer::timeout, this, &MainWindow::nbmExitAtEndTick);
  t->start (500);
}

// why nullo: si sta gia' chiudendo
void MainWindow::nbmExitAtEndDrop (char const * why)
{
  if (!m_nbmExitAtEndWindow) return;
  if (why) LOG_INFO ("Chiusura a fine QSO: non si chiude piu', " << why);
  m_nbmExitAtEnd.cancel ();
  auto * const w = m_nbmExitAtEndWindow.data ();
  m_nbmExitAtEndWindow.clear ();
  w->hide ();
  w->deleteLater ();
}

void MainWindow::nbmExitAtEndTick ()
{
  if (!m_nbmExitAtEndWindow) return;
  using nbm::closing::ExitAtEnd;
  ExitAtEnd::Now now;
  // nominativi base: il DX scritto a mano senza «/P» diventa completo quando risponde
  for (auto const& call : nbmOpenQsoCalls ())
    for (auto const& asked : m_nbmExitAtEndCalls)
      now.qsoOpen = now.qsoOpen || Radio::base_callsign (call) == Radio::base_callsign (asked);
  now.transmitting = m_transmitting || g_iptt == 1 || m_tx_when_ready || ptt0Timer.isActive ();
  now.enableTx = m_auto || m_tune;
  now.window = QApplication::activeModalWidget () || QApplication::activePopupWidget ();
  switch (m_nbmExitAtEnd.step (now, nbm::power::uptimeMs ()))
    {
    case ExitAtEnd::Step::Wait: return;
    case ExitAtEnd::Step::Stop:
      LOG_INFO ("Chiusura a fine QSO: " << (now.qsoOpen ? "QSO non finito nel tempo massimo" : "QSO finito") << ", fermo la TX");
      nbmCallArmHalt ();
      requestTxStop (TxEvidence::TxStopReason::UserHalt);
      return;
    case ExitAtEnd::Step::Close: break;
    }
  LOG_INFO ("Chiusura a fine QSO: NBMODES si chiude");
  // come un «Si'» dell'operatore alla domanda di uscita (voci 413 e 584)
  m_nbmExitConfirmed = true;
  m_nbmUserExit = true;
  m_nbmExtractAtClose = m_nbmExitAtEndExtract;
  nbmExitAtEndDrop (nullptr);
  close ();
}

void MainWindow::nbmAnomalySetup ()
{
  QPointer<MainWindow> self {this};
  nbm::power::install ([self] (nbm::power::Event e) {
      if (!self) return;
      // revisione: lo stop prima dello standby subito (siamo nel thread della finestra): accodato poteva arrivare
      // dopo che Windows aveva gia' sospeso il PC, con la radio in TX. Il risveglio invece nel giro normale degli eventi
      if (e == nbm::power::Event::Suspend)
        self->nbmPcSuspending ();
      else if (self->m_nbmResume.event (nbm::power::uptimeMs ()))
        QMetaObject::invokeMethod (self.data (), [self] {if (self) self->nbmPcResumed (NBM_POWER_NOTICE);},
                                   Qt::QueuedConnection);
    });
  auto * t = new QTimer {this};
  connect (t, &QTimer::timeout, this, [this] {
      nbmAwakeUpdate ();   // voce 934
      // voce 495, generale: decide il tempo dall'avvio del PC (standby compreso); l'ora di Windows, che la voce 476
      // corregge da sola, finisce solo nel registro
      if (m_nbmResume.tick (nbm::power::uptimeMs (), QDateTime::currentMSecsSinceEpoch ()))
        nbmPcResumed ("buco di oltre 60 s nel tempo dall'avvio del PC");
      else if (qint64 const jump = m_nbmResume.clockJumpMs ())
        LOG_INFO ("Ora del PC spostata di " << jump / 1000.0 << " s (correzione dell'orologio): non e' uno standby, "
                  << "radio, audio e TX restano come sono");
    });
  t->start (1000);
  // porte UDP: dopo l'apertura della finestra (il popup non deve stare dietro lo splash). Dopo l'OK delle
  // Impostazioni il file si riscrive (on_actionSettings_triggered), per le copie che partono dopo
  QTimer::singleShot (4000, this, [this] {nbmUdpPortsCheck ();});
}

// IC8TEM-Claude (1/1, voce 934): si guarda ogni secondo, cosi' vale per ogni strada che accende o spegne il Monitor. In TX il
// Monitor e' spento ma il PC deve restare sveglio lo stesso
void MainWindow::nbmAwakeUpdate ()
{
  bool const want = m_nbmAwakeHold.want (m_monitoring, m_transmitting || m_tune, m_closing, nbm::power::uptimeMs ());
  if (want == m_nbmAwake) return;
  m_nbmAwake = want;
  bool const done = nbm::power::keepAwake (want);
#ifdef Q_OS_WIN
  if (!done) LOG_WARN ("PC sveglio col Monitor acceso: Windows non ha accettato la richiesta");
  else LOG_INFO ((want ? "Monitor acceso: il PC non si addormenta da solo (lo schermo si')"
                       : "Monitor spento: il PC puo' di nuovo addormentarsi da solo"));
#else
  Q_UNUSED (done);
#endif
}

void MainWindow::nbmPcSuspending ()
{
  qint64 const now = nbm::power::uptimeMs ();
  // lo stesso avviso arriva a ogni finestra di primo livello: uno solo in 10 s
  if (m_nbmSuspendNoticeMs && now - m_nbmSuspendNoticeMs >= 0 && now - m_nbmSuspendNoticeMs < 10000) return;
  m_nbmSuspendNoticeMs = now;
#ifdef Q_OS_MACOS
  m_nbmResume.suspending (nbm::power::systemEventsInstalled ());   // voce 551: conta solo il risveglio vero (IOKit)
#else
  m_nbmResume.suspending ();
#endif
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // revisione: Multi Answer e Caccia non riaccendono la TX da sole
  bool const txOn = m_auto || m_transmitting || m_tune || g_iptt == 1 || nbmTxAboutToStart ();
  LOG_WARN ("PC in standby o ibernazione (" NBM_POWER_NOTICE "): "
            << (txOn ? "TX fermata e «Abilita TX» spento" : "TX gia' spenta"));
  if (txOn) nbmFaultTxHold ();   // voce 651
  if (txOn) requestTxStop (TxEvidence::TxStopReason::Error);
  // IC8TEM-Claude (18/12, revisione avversaria della generale prima della 1.11.0): stopTx lascia il PTT spento a ptt0Timer (200 ms) e
  // Windows puo' sospendere prima: qui il PTT si toglie subito, con lo stesso giro di stopTx2
  if (ptt0Timer.isActive ()) {ptt0Timer.stop (); stopTx2 ();}
}

// IC8TEM-Claude (22/12, voce 551, terza revisione): TX che doveva partire fra un attimo da sola (TxAgainTimer, 1,5 s, o la
// sintonia della radio in attesa): il segno di TX e' spento, lo stop non la fermava e al risveglio «Abilita TX» si
// riaccendeva senza nessuno davanti. Su Windows come prima
bool MainWindow::nbmTxAboutToStart () const
{
  return nbm::resume::revisedRules () && (TxAgainTimer.isActive () || rigTuneTimer.isActive () || m_pendingRigTune);
}

void MainWindow::nbmPcResumed (char const * how)
{
  if (m_closing) return;
  m_nbmSuspendNoticeMs = 0;   // il prossimo avviso di standby conta
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // revisione: Multi Answer e Caccia non riaccendono la TX da sole
  bool const txOn = m_auto || m_transmitting || m_tune || g_iptt == 1 || nbmTxAboutToStart ();
  LOG_WARN ("Ripresa dopo standby o ibernazione (" << how << "): "
            << (txOn ? "TX fermata e «Abilita TX» spento" : "TX gia' spenta")
            << "; radio e audio si riaprono fra " << nbm::resume::kReopenDelayMs / 1000 << " s");
  if (txOn) nbmFaultTxHold ();   // voce 651
  if (txOn) requestTxStop (TxEvidence::TxStopReason::Error);
  if (nbm::resume::revisedRules () && m_nbmAudioReconnect.retrying ())
    {
      // IC8TEM-Claude (22/12, voce 551, terza revisione): la scheda mancava gia' prima dello stop. L'ora dell'ultimo audio
      // resta quella vera: messa ad adesso passava per audio arrivato («di nuovo in arrivo dopo N riavvii», riquadro tolto,
      // scheda ancora muta). La serie riparte con la riapertura di fra 5 s
      m_nbmAudioReconnect.reset ();
      m_nbmAudioReconnect.failed (nbm::power::uptimeMs (), nbm::resume::kReopenDelayMs);
    }
  else
    {
      // il controllo «nessun audio» conta da adesso: il buco dello standby non e' audio perso
      m_nbmLastRxAudioMs = QDateTime::currentMSecsSinceEpoch ();
      m_nbmLastRxAudioMono = nbm::power::uptimeMs ();
    }
  // IC8TEM-Claude (22/12, voce 551, seconda revisione): la serie di riconnessione del CAT gia' in corso quando il Mac si
  // e' addormentato. Il tempo dall'avvio conta lo stop: il tentativo partiva subito, con l'USB non ancora pronta, e
  // quello dopo a 30 s (setSlowAfter). Riparte da adesso, come per una radio che era collegata
  if (nbm::resume::revisedRules () && m_nbmCatReconnect.retrying ())
    {
      m_nbmCatReconnect.reset ();
      m_nbmCatReconnect.failed (nbm::power::uptimeMs (), nbm::resume::kReopenDelayMs);
    }
  int const sleeps = m_nbmResume.announcedSleeps ();
  QTimer::singleShot (nbm::resume::kReopenDelayMs, this, [this, sleeps] {
      // coperchio aperto e richiuso in 5 s: questa riapertura cadeva a coperchio chiuso o prima dell'USB. La fa il
      // risveglio dopo (solo dove lo stop e' annunciato dal sistema: Mac)
      if (m_nbmResume.announcedSleeps () != sleeps)
        LOG_INFO ("Ripresa dopo standby: nuovo stop prima della riapertura, radio e audio si riaprono al prossimo risveglio");
      else nbmReopenAfterResume ();
    });
}

// IC8TEM-Claude (22/12, voce 572, IK0NHT): la radio non ha risposto all'avvio (primo guasto del CAT, o 10 s di silenzio).
// Il Monitor si accende lo stesso, una volta per sessione: cascata e controlli dell'audio non dipendono dalla radio. La
// bandierina tiene fermi i comandi (nbmMonitorForRig) finche' non risponde (handle_transceiver_update)
void MainWindow::nbmMonitorWithoutRig (char const * why)
{
  QString const rig = m_config.rig_name ();
  nbm::monitornorig::Inputs in;
  in.realRig = !rig.isEmpty () && rig != QLatin1String ("None") && !m_config.is_dummy_rig () && !m_config.rig_listen_only ();
  in.everOnline = m_nbmQrgNoCatStarted;
  in.monitoring = m_monitoring;
  in.monitorOffAtStartup = m_config.monitor_off_at_startup ();
  in.tciAudio = m_tci_audio;
  in.mode = m_mode;
  in.wavBusy = m_diskData || m_wav_load_coordinator.isLoading ();
  in.txBusy = m_transmitting || g_iptt == 1 || m_tune;
  in.closing = m_closing;
  in.done = m_nbmMonitorNoRig.done ();
  auto const refusal = nbm::monitornorig::refusal (in);
  if (refusal != nbm::monitornorig::Refusal::None)
    {
      // una riga per motivo: i guasti si ripetono ogni 5-30 s
      static auto last = nbm::monitornorig::Refusal::None;
      if (refusal != last && !m_closing)
        LOG_INFO ("MONITOR senza radio (" << why << "): non acceso, " << nbm::monitornorig::text (refusal));
      last = refusal;
      // una radio muta non da' guasti: dopo il WAV o la TX ci si riprova da qui
      if ((refusal == nbm::monitornorig::Refusal::Wav || refusal == nbm::monitornorig::Refusal::Tx) && !m_nbmMonitorNoRigRetry)
        {
          m_nbmMonitorNoRigRetry = true;
          QTimer::singleShot (10000, this, [this] {
              m_nbmMonitorNoRigRetry = false;
              nbmMonitorWithoutRig ("nessuna risposta della radio");
            });
        }
      return;
    }
  LOG_INFO ("MONITOR acceso senza radio (" << why << "): ricezione avviata, nessun comando alla radio finche' non risponde");
  m_nbmMonitorNoRig.start ();   // prima di monitor (true)
  monitor (true);
  if (!m_monitoring)
    {
      m_nbmMonitorNoRig.rigOnline ();   // rifiutato (coda di una TX JTTY): niente bandierina alzata a Monitor spento
      return;
    }
  // come applyMonitorEffects, che al collegamento trovera' il Monitor gia' acceso
  if (m_mode == "FST4W") on_sbFST4W_RxFreq_valueChanged (ui->sbFST4W_RxFreq->value ());
  else on_RxFreqSpinBox_valueChanged (ui->RxFreqSpinBox->value ());
}

// La TX rifiutata, o partita a vuoto, perche' la radio non risponde: detto dove si vede (la barra di stato e' nascosta).
// Con il thread della radio fermo nel driver c'e' gia' l'avviso della voce 479
// IC8TEM-Claude (22/12, voce 591): da chiedere prima di ogni TX. In guiUpdate gira 10 volte al secondo: riquadro e registro al
// massimo ogni 30 s; a un comando dell'operatore (Tune, JTTY) il riquadro esce sempre
bool MainWindow::nbmNoRigBlocksTx (bool byOperator)
{
  if (!m_config.rig_awaits_frequency ()) return false;
  static qint64 lastNoteMs = 0;
  qint64 const nowMs = QDateTime::currentMSecsSinceEpoch ();
  if (byOperator || !m_nbmNoRigTxShown || qAbs (nowMs - lastNoteMs) > 30000)
    {
      lastNoteMs = nowMs;
      LOG_WARN ("TX non avviata: la radio non e' collegata o non ha ancora dato la sua frequenza");
      nbmNoRigTxNote (byOperator || !m_nbmNoRigTxShown);
    }
  return true;
}

bool MainWindow::nbmNoRigTxNote (bool front)
{
  if (!m_config.rig_awaits_frequency ()) return false;   // voce 591: la stessa domanda che ferma la TX
  m_nbmNoRigTxShown = true;
  showStatusRefusal (tr ("Transmission not started: the radio is not connected."));
  // voce 594: davanti al guasto del CAT solo quando risponde a un comando, non a ogni ripetizione dei 30 s
  nbmShowAlert (QStringLiteral ("tx"), nbm::alerts::Rank::Info, nbm::alerts::Kind::Reply, tr ("Transmission not started"),
                m_config.is_transceiver_online () && m_rigState.online () && !m_rigState.frequency ()
                ? tr ("the radio is connected but does not give its frequency: choose the band.")   // voce 591
                : tr ("the radio is not connected. Check that it is switched on and the settings in Settings › Radio."),
                front ? nbm::alerts::kFrontMs : 0);
  return true;
}

void MainWindow::nbmReopenAfterResume ()
{
  if (m_closing) return;
  bool const txNow = m_transmitting || g_iptt == 1 || m_tune;
  if (txNow)
    {
      // l'operatore ha gia' riacceso la TX ed e' in aria: non si strappa la radio
      LOG_INFO ("Ripresa dopo standby: TX in corso, radio e audio non riaperti");
      return;
    }
  QString const rig = m_config.rig_name ();
  bool const haveRig = !rig.isEmpty () && rig != QLatin1String ("None");
  // IC8TEM-Claude (22/12, voce 551, seconda revisione; IK0LYL: errore sulla porta USB dopo uno stop del Mac): se la porta
  // non e' ancora tornata la radio la riapre il controllo delle porte (voce 499), 1,5 s dopo il suo ritorno, e toglie il
  // riquadro rosso. Aperta da qui, «porta sparita» restava sullo schermo con la radio gia' collegata. Su Windows come prima
  bool const revised = nbm::resume::revisedRules ();
  using nbm::resume::Rig;
  Rig const rigDo = nbm::resume::rigAction (haveRig, inSettings, m_nbmCatReconnect.retrying (),
                                            revised && m_nbmCatPort.missing ());
  if (Rig::Reopen == rigDo)
    {
      // radio (CAT seriale, rete o TCI): chiusa e riaperta. Se non risponde ancora ci pensano i tentativi ogni 5 s
      // della voce 31 (rigFailure)
      m_config.transceiver_offline ();
      m_frequencyRetryRequested = m_operatingFrequency.recoveryRequired ();
      rigOpen ();
    }
  // audio: la scheda di ricezione (cercata per nome, la USB puo' aver cambiato numero) e quella di trasmissione. Il
  // TCI ha l'audio dentro il collegamento appena riaperto; l'SDR non si riapre. Voce 593: col doppio ascolto la scheda si',
  // perche' un I/Q che arriva resta aperto (voce 565)
  bool const sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput) && m_settings->value ("NBM/Sdr/Enabled", false).toBool ()
    && (nbmSdrHears () || m_settings->value ("NBM/Sdr/SameFreq", false).toBool ());   // voce 659: dove l'SDR non arriva riceve la radio
  bool const rxCard = nbmRxFromCard ();
  bool rxFound = false;
  if (rxCard)
    {
      rxFound = startSoundcardInputStream ();
      if (!m_monitoring) Q_EMIT suspendAudioInputStream ();
      // voce 551: questa attesa e quella del controllo «nessun audio» (kStallMs) sono tutte e due di 5 s e partono
      // insieme: il controllo poteva cadere prima del primo blocco della scheda appena riaperta, col riquadro rosso e
      // «Abilita TX» spento per niente
      if (revised && m_nbmAudioReconnect.retrying ())
        m_nbmAudioReconnect.attempt (nbm::power::uptimeMs ());   // vale come tentativo della serie: il prossimo fra 5 s
      else if (revised && rxFound)
        {
          m_nbmLastRxAudioMs = QDateTime::currentMSecsSinceEpoch ();
          m_nbmLastRxAudioMono = nbm::power::uptimeMs ();
        }
    }
  bool const txCard = !m_tci_tx_audio && !nbmCardName (QAudio::AudioOutput).isEmpty ();
  bool const txFound = txCard && nbmReopenTxCard ();
  // voce 551: il registro dice che cosa e' successo davvero (prima «riaperta» anche quando la riapertura era saltata)
  std::string rigText;
  switch (rigDo)
    {
    case Rig::None: rigText = "nessuna radio scelta"; break;
    case Rig::SettingsOpen: rigText = "radio non riaperta (Impostazioni aperte)"; break;
    case Rig::Retrying: rigText = "radio gia' in riconnessione automatica"; break;
    case Rig::PortMissing: rigText = "porta della radio non ancora tornata, si riapre quando torna"; break;
    case Rig::Reopen: rigText = "radio \"" + rig.toStdString () + "\" riaperta"; break;
    }
  LOG_INFO ("Ripresa dopo standby: " << rigText
            << ", audio RX " << (rxCard ? (rxFound ? "riaperto" : "scheda non trovata fra quelle presenti")
                                 : m_tci_audio ? "dal TCI" : sdr ? "SDR, non riaperto" : "nessuna scheda")
            << ", audio TX " << (txCard ? (txFound ? "riaperto" : "scheda non trovata fra quelle presenti, si cerca ogni 5 s")
                                 : m_tci_tx_audio ? "dal TCI" : "nessuna scheda"));
}

// IC8TEM-Claude (22/12, voce 593): il nome della scheda scelta, anche se mancava quando NBMODES si e' aperto (radio con
// l'audio USB spenta: in Configuration e' nulla, il nome resta nelle impostazioni). Vuoto = nessuna scelta o audio TCI. Con
// l'audio della radio dalla rete (Icom LAN) la scheda non serve: una che manca non si cerca
QString MainWindow::nbmCardName (QAudio::Mode mode) const
{
  auto const& device = QAudio::AudioInput == mode ? m_config.audio_input_device () : m_config.audio_output_device ();
  if (!device.isNull ()) return device.deviceName ();
  return nbm::icomlan::audioRouted () ? QString {} : m_config.nbm_saved_audio_name (mode);
}

// la ricezione arriva da una scheda audio scelta, presente o no: non dal TCI ne' dall'SDR, che hanno le loro regole. E' la
// scheda che si riavvia da sola ogni 5 s. Anche col doppio ascolto (SameFreq): l'SDR e' acceso, ma la ricezione resta quella
// della radio. Dal 12/12 li' non si riavviava, perche' ogni volta si riapriva anche l'I/Q; dal 22/12 (voce 565) un I/Q che
// arriva resta aperto
bool MainWindow::nbmRxFromCard () const
{
  return !m_tci_audio && !nbmCardName (QAudio::AudioInput).isEmpty ()
    && !(qobject_cast<nbm::SdrAudioInput *> (m_soundInput) && nbmSdrHears ());   // voce 659: compreso «SameFreq»
}

namespace
{
  // quale scheda ha adesso quale numero per Windows: 2-3 ms di CPU, contro i 13-20 dell'elenco di Qt (misurati il 22/12).
  // Nulla = non serve: Mac e Linux non aprono le schede per numero
  QString cardNumbers (QAudio::Mode mode)
  {
    // solo per test_nbm_audio_card: le sue schede finte stanno in un file, Windows non le conosce
    static QString const fake = qEnvironmentVariable ("NBM_FAKE_AUDIO");
    if (!fake.isEmpty ())
      {
        QFile file {fake};
        QStringList cards {QString {}};
        if (file.open (QIODevice::ReadOnly))
          for (auto const& line : QString::fromUtf8 (file.readAll ()).split (QLatin1Char ('\n')))
            if (line.startsWith (QLatin1String (QAudio::AudioInput == mode ? "in " : "out "))) cards << line;
        return cards.join (QLatin1Char ('|')) + QLatin1Char ('|');
      }
#ifdef Q_OS_WIN
    QString cards {QStringLiteral ("|")};
    if (QAudio::AudioInput == mode)
      for (UINT i = 0, n = waveInGetNumDevs (); i < n; ++i)
        {
          WAVEINCAPSW caps {};
          if (MMSYSERR_NOERROR == waveInGetDevCapsW (i, &caps, sizeof caps)) cards += QString::fromWCharArray (caps.szPname);
          cards += QLatin1Char ('|');
        }
    else
      for (UINT i = 0, n = waveOutGetNumDevs (); i < n; ++i)
        {
          WAVEOUTCAPSW caps {};
          if (MMSYSERR_NOERROR == waveOutGetDevCapsW (i, &caps, sizeof caps)) cards += QString::fromWCharArray (caps.szPname);
          cards += QLatin1Char ('|');
        }
    return cards;
#else
    Q_UNUSED (mode);
    return {};
#endif
  }

  // una finestra principale per volta; 0 = ingresso, 1 = uscita
  nbm::audiostall::MissingCard missingCard[2];
  QString numbersAtSearch[2];
  bool txWithoutCard {false};   // «non c'e'» nel registro una volta sola
}

// i numeri delle schede sono cambiati dall'ultima ricerca per nome: quella conservata puo' essere ormai un'altra. La prima volta
// si annotano e basta
bool MainWindow::nbmCardNumbersChanged (QAudio::Mode mode)
{
  if (nbm::icomlan::audioRouted () || nbmCardName (mode).isEmpty ()) return false;
  auto& known = numbersAtSearch[QAudio::AudioInput == mode ? 0 : 1];
  QString const numbers = cardNumbers (mode);
  if (known.isNull ()) known = numbers;
  return numbers != known;
}

// IC8TEM-Claude (22/12, voci 571 e 593): Monitor acceso, anche dopo ogni TX. resume () riapre la scheda di prima, su Windows per
// numero: dopo un errore, o se Windows ha cambiato i numeri (cuffie USB collegate, radio accesa dopo NBMODES), quel numero puo'
// essere di un'altra, e allora si cerca per nome. Lo stesso per una che mancava all'avvio: se c'e' si apre subito, senza i 5 s
// di «nessun audio» che spengono anche «Abilita TX»
void MainWindow::nbmResumeRxAudio ()
{
  if (nbmRxFromCard () && !nbm::icomlan::audioRouted ()
      && (m_nbmRxByName || m_config.audio_input_device ().isNull () || nbmCardNumbersChanged (QAudio::AudioInput)))
    {
      m_nbmRxByName = true;
      // a fine TX la radio trasmette ancora finche' non scade ptt0Timer, e l'elenco puo' fermare la finestra mezzo secondo:
      // si cerca in fondo a stopTx2, a PTT abbassato
      if (m_transmitting || m_tune || g_iptt == 1 || ptt0Timer.isActive ()) return;
      if (startSoundcardInputStream ()) return;
    }
  Q_EMIT resumeAudioInputStream ();   // su un ingresso chiuso perche' la scheda manca non apre niente
}

// IC8TEM-Claude (22/12, voce 551, seconda revisione): la scheda scelta fra quelle presenti adesso, cercata per nome (voce
// 495, nbm::audiostall::pickByName): dopo uno stop o un cavo staccato e riattaccato ha spesso un altro numero. present =
// c'e'; se manca si restituisce quella salvata. Finche' manca l'elenco si legge solo quando serve (voce 593, MissingCard)
QAudioDeviceInfo MainWindow::nbmPresentDevice (QAudio::Mode mode, bool * present)
{
  *present = false;
  bool const input = QAudio::AudioInput == mode;
  QAudioDeviceInfo const saved = input ? m_config.audio_input_device () : m_config.audio_output_device ();
  QString const name = nbmCardName (mode);
  // Impostazioni aperte: una scheda che mancava la rimette l'operatore, o il primo giro dopo (Configuration::nbm_audio_appeared)
  if (name.isEmpty () || (saved.isNull () && m_config.is_active ())) return saved;
  auto& search = missingCard[input ? 0 : 1];
  qint64 const now = nbm::power::uptimeMs ();
  QString const cards = cardNumbers (mode);
  // una scheda ritrovata dalle Impostazioni (saved non piu' nulla) vale come una nuova: si guarda subito
  QString const wanted = (saved.isNull () ? QStringLiteral ("?") : QString {}) + name;
  if (!search.lookNow (wanted, cards, now)) return saved;
  numbersAtSearch[input ? 0 : 1] = cards;
  auto const devices = QAudioDeviceInfo::availableDevices (mode);
  QStringList names;
  int exact = -1;
  for (int i = 0; i < devices.size (); ++i)
    {
      names << devices.at (i).deviceName ();
      if (exact < 0 && devices.at (i) == saved) exact = i;
    }
  int const at = nbm::audiostall::pickByName (names, name, exact);
  search.listed (wanted, at >= 0, cards, now);
  if (at < 0) return saved;
  // voce 593: mancava all'avvio, adesso torna quella scelta
  if (saved.isNull () && !m_config.nbm_audio_appeared (devices.at (at), mode)) return saved;
  *present = true;
  return at == exact ? saved : devices.at (at);
}

// La scheda di trasmissione per la prossima TX (SoundOutput::setFormat la conserva, si apre quando si trasmette), cercata per
// nome: con quella salvata prima dello stop ogni TX falliva fino alle Impostazioni, col registro che diceva «riaperto», e su
// Windows il numero vecchio puo' essere di un'altra scheda, per esempio gli altoparlanti (voce 571). Falso = non c'e'
// ancora: nbmReconnectTick la cerca ogni 5 s, e fino ad allora la TX resta senza scheda e si ferma con un errore, invece di
// uscire da un'altra
bool MainWindow::nbmReopenTxCard ()
{
  m_nbmTxCardLost = false;
  if (m_tci_tx_audio || nbmCardName (QAudio::AudioOutput).isEmpty ()) return false;
  bool present = false;
  QAudioDeviceInfo const device = nbmPresentDevice (QAudio::AudioOutput, &present);
  m_nbmTxCardLost = !present;
  m_nbmTxCardCheckMs = nbm::power::uptimeMs ();
  if (!present && !txWithoutCard)
    LOG_WARN ("Scheda audio di trasmissione: \"" << nbmCardName (QAudio::AudioOutput).toStdString ()
              << "\" non c'e' fra quelle presenti, si cerca ogni 5 s");
  txWithoutCard = !present;
  Q_EMIT initializeAudioOutputStream (present ? device : QAudioDeviceInfo {}
                                      , AudioDevice::Mono == m_config.audio_output_channel () ? 1 : 2
                                      , m_tx_audio_buffer_frames);
  return present;
}

// IC8TEM-Claude (22/12, voce 608): ogni 5 s, e un attimo prima di alzare il PTT: una cuffia USB collegata o un cavo staccato in
// quei 5 s cambiano i numeri di Windows, e la TX usciva da un'altra scheda. Guardare i numeri costa 2-3 ms di CPU; l'elenco si
// legge solo se sono cambiati. Con l'audio di trasmissione dal TCI o dalla rete (Icom LAN) la scheda non serve
void MainWindow::nbmCheckTxCard ()
{
  if (m_tci_tx_audio || nbm::icomlan::audioRouted ()
      || !(m_nbmTxCardLost || nbmCardNumbersChanged (QAudio::AudioOutput))) return;
  if (nbmReopenTxCard ())
    LOG_INFO ("Scheda audio di trasmissione: \"" << nbmCardName (QAudio::AudioOutput).toStdString ()
              << "\" presente, la usa la prossima TX");
}

// IC8TEM-Claude (23/12, voce 699): dal TCI, dalla rete (Icom LAN) o dalla scheda finta delle prove la scheda non c'entra.
// In JTTY decide la strada scelta all'inizio della trasmissione (dispatchTxRequest)
bool MainWindow::nbmTxUsesCard (bool jtty) const
{
  bool const tci = jtty ? m_jttyTxLifecycle.backend () == JttyTxLifecycle::Backend::Tci : m_tci_tx_audio;
  return !tci && !nbm::icomlan::audioRouted () && qobject_cast<nbm::IcomLanAudioOutput *> (m_soundOutput);
}

// Un attimo prima del PTT. La scheda si cerca adesso (voce 608); se non c'e', o non se n'e' scelta una, prima il PTT saliva lo
// stesso e la TX si fermava subito dopo con un errore. Siamo dentro guiUpdate: niente finestre, basta il riquadro rosso, che
// nbmReconnectTick toglie quando la scheda torna. La TX la riaccende l'operatore, come dopo ogni guasto (voce 651)
bool MainWindow::nbmTxCardBlocksTx ()
{
  nbmCheckTxCard ();
  QString const name = nbmCardName (QAudio::AudioOutput);
  if (!nbm::txidle::cardMissing (nbmTxUsesCard (m_jttyTxLifecycle.active () && !m_tune), !name.isEmpty (), m_nbmTxCardLost))
    return false;
  LOG_WARN ("TX non avviata, niente PTT: " << (name.isEmpty () ? std::string {"nessuna scheda di trasmissione scelta"}
                                               : "la scheda di trasmissione \"" + name.toStdString () + "\" non c'e'")
            << "; «Abilita TX» spento (la riaccende l'operatore)");
  nbmFaultTxHold ();
  requestTxStop (TxEvidence::TxStopReason::Error);
  QString const text = name.isEmpty ()
    ? tr ("Transmission stopped: no output sound card is chosen. Choose it in Settings › Audio, then press Enable Tx.")
    : tr ("Transmission stopped: the output sound card \"%1\" is not there. Connect it again, then press Enable Tx.").arg (name);
  nbmShowAlert (QStringLiteral ("soundout"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("Error in Sound Output"),
                text, nbm::alerts::kFrontMs);
  nbmRefuse (text, 15000);
  return true;
}

// Thread della radio fermo nel driver della porta (voce 479): i comandi restano in coda, e alla ripresa il PTT partirebbe a
// periodo finito. Anche col VOX: non si sa piu' su che banda e' la radio (come nbmOfflineBandBlocksTx)
bool MainWindow::nbmRadioStuckBlocksTx ()
{
  if (!nbm::txidle::radioStuck (m_config.is_tci (), m_config.cat_thread_stuck ())) return false;
  static qint64 lastNoteMs = -30000;
  qint64 const now = nbm::power::uptimeMs ();
  if (now - lastNoteMs >= 30000)
    {
      lastNoteMs = now;
      LOG_WARN ("TX non avviata: il thread della radio e' fermo nel driver della porta");
      nbmRefuse (tr ("TX not started: the radio does not answer."), 15000);
    }
  return true;
}

// «Abilita TX» restava acceso: ogni periodo un PTT in piu' in coda, tutti alla radio quando si sbloccava
bool MainWindow::nbmRadioStuckStopTx ()
{
  if (!nbm::txidle::radioStuck (m_config.is_tci (), m_config.cat_thread_stuck ()) || !nbmTxOnOrStarting ()) return false;
  LOG_WARN ("CAT: thread della radio fermo, TX fermata e «Abilita TX» spento (la riaccende l'operatore)");
  nbmFaultTxHold ();
  requestTxStop (TxEvidence::TxStopReason::Error);
  return true;
}

void MainWindow::nbmTxCardWatchStart (bool jtty)
{
  if (nbmTxUsesCard (jtty)) m_nbmTxCardWatch.start (nbm::power::uptimeMs ());
  else m_nbmTxCardWatch.stop ();
}

// Scheda ferma a TX partita, senza un errore: come se l'errore lo avesse dato lei (TX fermata, scheda cercata per nome, avviso)
void MainWindow::nbmTxCardWatchTick (qint64 now)
{
  if (!m_nbmTxCardWatch.stalled (now)) return;
  LOG_ERROR ("Scheda audio di trasmissione: \"" << nbmCardName (QAudio::AudioOutput).toStdString ()
             << "\" ferma a TX partita, senza un errore");
  TxEvidence::TxPlaybackContext const context {m_txEvidenceSession, m_txEvidenceGeneration};
  // al giro dopo: il messaggio si apre fuori da nbmReconnectTick
  QTimer::singleShot (0, this, [this, context] {
      showSoundOutError ({context, TxEvidence::TxBackendError::Io,
                          tr ("The output sound card stopped during the transmission: transmission stopped. Check its cable, then press Enable Tx.")});
    });
}

// IC8TEM-Claude (18/12, voce 495, IC8TEM: «popup con richiesta nuove porte o ricerca altre»): due NBMODES aperti sullo
// stesso PC (seconda istanza con -r, copia in solo ascolto della 485, ognuna con la sua configurazione) che mandano
// allo stesso destinatario e alla stessa porta UDP mescolano i loro dati nel programma che li riceve. Ogni copia scrive
// le sue porte in <temp>/NBMODES-IC8TEM-udp/<nome>.ports e tiene <nome>.lock finche' e' aperta (QLockFile: quello di
// una copia chiusa o morta si libera da solo e il suo file non conta). Le regole sono in nbm::udpports.
namespace
{
  QString udpPortsDir ()
  {
    return QDir {QStandardPaths::writableLocation (QStandardPaths::TempLocation)}
      .absoluteFilePath (QStringLiteral ("NBMODES-IC8TEM-udp"));
  }

  QString udpRoleText (nbm::udpports::Role role)
  {
    return role == nbm::udpports::Role::N1mm
      ? MainWindow::tr ("N1MM Logger+ broadcast")
      : MainWindow::tr ("UDP server, for JTAlert, GridTracker and the logging programs");
  }
}

QList<nbm::udpports::Use> MainWindow::nbmUdpPortsMine () const
{
  using namespace nbm::udpports;
  QList<Use> mine;
  // revisione: server vuoto = invio spento (Impostazioni: «lascia vuoto per disattivare»), niente da proteggere
  if (!m_config.udp_server_name ().trimmed ().isEmpty ())
    mine << Use {Role::Server, m_config.udp_server_name (), quint16 (m_config.udp_server_port ())};
  if (m_config.broadcast_to_n1mm () && !m_config.n1mm_server_name ().trimmed ().isEmpty ())
    mine << Use {Role::N1mm, m_config.n1mm_server_name (), quint16 (m_config.n1mm_server_port ())};
  return mine;
}

void MainWindow::nbmUdpPortsRegister ()
{
  QDir const dir {udpPortsDir ()};
  if (!dir.exists () && !QDir {}.mkpath (dir.absolutePath ())) return;
  if (!m_nbmUdpPortsLock)
    {
      auto key = nbm::udpports::fileKey (QApplication::applicationName ());
      QSharedPointer<QLockFile> lock {new QLockFile {dir.absoluteFilePath (key + QStringLiteral (".lock"))}};
      lock->setStaleLockTime (0);
      if (!lock->tryLock (200))
        {
          // nome uguale dopo la pulizia dei caratteri (caso raro): un file a parte per questa copia
          key += QStringLiteral ("_%1").arg (QCoreApplication::applicationPid ());
          lock.reset (new QLockFile {dir.absoluteFilePath (key + QStringLiteral (".lock"))});
          lock->setStaleLockTime (0);
          if (!lock->tryLock (200)) return;
        }
      m_nbmUdpPortsLock = lock;
      m_nbmUdpPortsKey = key;
    }
  QSaveFile f {dir.absoluteFilePath (m_nbmUdpPortsKey + QStringLiteral (".ports"))};
  if (f.open (QIODevice::WriteOnly | QIODevice::Text))
    {
      f.write (nbm::udpports::serialize (QApplication::applicationName (), nbmUdpPortsMine ()).toUtf8 ());
      f.commit ();
    }
}

QList<nbm::udpports::Use> MainWindow::nbmUdpPortsOthers (QStringList * names) const
{
  QList<nbm::udpports::Use> out;
  QDir const dir {udpPortsDir ()};
  for (auto const& file : dir.entryList ({QStringLiteral ("*.ports")}, QDir::Files))
    {
      QString const key = file.left (file.size () - 6);
      if (key == m_nbmUdpPortsKey) continue;
      QLockFile lock {dir.absoluteFilePath (key + QStringLiteral (".lock"))};
      lock.setStaleLockTime (0);
      if (lock.tryLock (0))
        {
          // nessuno la tiene: copia chiusa o morta, il suo file non conta piu'
          lock.unlock ();
          QFile::remove (dir.absoluteFilePath (file));
          continue;
        }
      if (lock.error () != QLockFile::LockFailedError) continue;   // non si sa: meglio nessun popup
      QFile f {dir.absoluteFilePath (file)};
      if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) continue;
      QString name;
      auto const uses = nbm::udpports::parse (QString::fromUtf8 (f.readAll ()), &name);
      for (auto const& u : uses)
        {
          out << u;
          if (names) *names << name;
        }
    }
  return out;
}

void MainWindow::nbmUdpPortsCheck ()
{
  using namespace nbm::udpports;
  if (m_closing || m_automated_test) return;
  // revisione: niente popup modale nelle prove (--test-mode, foto NBM_TEST_GUI): sessioni diverse ne avviano piu'
  // insieme sulla stessa porta e la finestra bloccherebbe clic e foto. NBM_UDP_PORTS_TEST=1 la prova apposta
  if ((QStandardPaths::isTestModeEnabled () || qEnvironmentVariableIsSet ("NBM_TEST_GUI"))
      && !qEnvironmentVariableIsSet ("NBM_UDP_PORTS_TEST"))
    return;
  nbmUdpPortsRegister ();
  if (!m_nbmUdpPortsLock) return;
  QStringList names;
  auto const others = nbmUdpPortsOthers (&names);
  if (others.isEmpty ()) return;
  auto mine = nbmUdpPortsMine ();
  for (int i = 0; i < mine.size (); ++i)
    {
      Use use = mine.at (i);
      quint16 const was = use.port;
      // al piu' qualche giro: porta scritta a mano ma anche quella gia' usata
      for (int round = 0; round < 5; ++round)
        {
          int const at = firstClash (use, others);
          if (at < 0) break;
          QList<quint16> taken;
          for (int j = 0; j < mine.size (); ++j)
            if (j != i) taken << mine.at (j).port;
          quint16 const proposed = suggest (use, others, taken);
          LOG_WARN ("Porte UDP: la porta " << use.port << " (" << (use.role == Role::N1mm ? "N1MM" : "server UDP")
                    << " verso " << use.host.toStdString () << ") e' gia' usata da un altro NBMODES aperto: \""
                    << names.value (at).toStdString () << "\"; proposta la " << proposed);
          QMessageBox box {QMessageBox::Warning, tr ("UDP port already in use"),
                           tr ("Port %1 (%2) is already used by another NBMODES open on this PC: «%3».\n\n"
                               "Two copies on the same port mix their data in the program that receives them. "
                               "NBMODES proposes port %4, which no other NBMODES is using. If you change it, set the same "
                               "port in the program that receives the data.")
                           .arg (use.port).arg (udpRoleText (use.role)).arg (names.value (at)).arg (proposed),
                           QMessageBox::NoButton, this};
          QPushButton * take = proposed ? box.addButton (tr ("Use port %1").arg (proposed), QMessageBox::AcceptRole) : nullptr;
          QPushButton * other = box.addButton (tr ("Another port..."), QMessageBox::ActionRole);
          QPushButton * keep = box.addButton (tr ("Keep port %1").arg (use.port), QMessageBox::RejectRole);
          box.setDefaultButton (take ? take : keep);
          box.setEscapeButton (keep);
          box.exec ();
          if (m_closing) return;
          if (take && box.clickedButton () == take)
            use.port = proposed;
          else if (box.clickedButton () == other)
            {
              bool ok = false;
              int const p = QInputDialog::getInt (this, tr ("UDP port already in use"),
                                                  tr ("New port for: %1").arg (udpRoleText (use.role)),
                                                  proposed ? proposed : use.port, 1024, 65535, 1, &ok);
              if (!ok) break;
              use.port = quint16 (p);
              continue;   // si ricontrolla la porta scritta
            }
          else break;   // tiene la porta: niente salvato
        }
      // revisione: due copie partite insieme possono aver proposto la stessa porta: prima di salvare si rileggono le
      // altre copie (chi ha confermato per primo ha gia' riscritto il suo file)
      if (use.port != was && firstClash (use, nbmUdpPortsOthers (nullptr)) < 0)
        {
          LOG_INFO ("Porte UDP: " << (use.role == Role::N1mm ? "N1MM" : "server UDP") << " dalla porta " << was
                    << " alla " << use.port << " (confermata dall'operatore, salvata)");
          if (use.role == Role::N1mm) m_config.set_n1mm_server_port (use.port);
          else m_config.set_udp_server_port (use.port);
          mine[i] = use;
          nbmUdpPortsRegister ();   // subito, per l'altra copia che sta per salvare
        }
      else if (use.port != was)
        LOG_INFO ("Porte UDP: la porta " << use.port << " scritta dall'operatore e' ancora usata da un'altra copia: "
                  "niente salvato, resta la " << was);
      else
        LOG_INFO ("Porte UDP: l'operatore tiene la porta " << was);
    }
  nbmUdpPortsRegister ();
}
