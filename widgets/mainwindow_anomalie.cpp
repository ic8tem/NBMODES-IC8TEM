// NBMODES-IC8TEM - comportamenti anomali (GPLv3)
// IC8TEM-Claude (18/12, voce 495): decisioni di IC8TEM del 18/12 mattina per la 1.11.0 (docs/REQUISITI-IC8TEM.md,
// «Comportamenti anomali»). Le decisioni stanno in funzioni pure: NbmAudioStall.hpp (test_nbm_audio_stall),
// NbmResume.hpp (test_nbm_resume).
#include "Logger.hpp"
#include "mainwindow.h"
#include "NbmPowerEvents.hpp"
#include "Audio/NbmSdrInput.hpp"

#include <QDateTime>
#include <QMetaObject>
#include <QPointer>
#include <QString>
#include <QTimer>

extern qint32 g_iptt;   // widgets/mainwindow.cpp: PTT acceso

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
  if (!txOn) return {};
  requestTxStop (TxEvidence::TxStopReason::Error);
  return tr ("Transmission stopped: enable it again when the audio is back.");
}

// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): standby o ibernazione del PC. Al risveglio
// porte USB/seriali, scheda audio USB e collegamento TCI sono spesso ripartiti da capo; NBMODES non lo sapeva e con
// «Abilita TX» acceso al periodo dopo partiva una TX con CAT e audio morti. Due segni del risveglio: il messaggio di
// Windows (nbm::power) e il buco nel giro di 1 s di questo timer (riserva, e fuori da Windows); nbm::resume::Detector
// ne tiene uno solo. Per il TCI la guardia della voce 485 (TciLiveness, kGapMs) non da' il server per fermo dopo il buco:
// qui lo si riapre e basta, come la radio seriale.
void MainWindow::nbmAnomalySetup ()
{
  m_nbmResumeClock.start ();
  QPointer<MainWindow> self {this};
  nbm::power::install ([self] (nbm::power::Event e) {
      if (!self) return;
      // revisione: lo stop prima dello standby subito (siamo nel thread della finestra): accodato poteva arrivare
      // dopo che Windows aveva gia' sospeso il PC, con la radio in TX. Il risveglio invece nel giro normale degli eventi
      if (e == nbm::power::Event::Suspend)
        self->nbmPcSuspending ();
      else if (self->m_nbmResume.event (self->m_nbmResumeClock.elapsed ()))
        QMetaObject::invokeMethod (self.data (), [self] {if (self) self->nbmPcResumed ("avviso di Windows");},
                                   Qt::QueuedConnection);
    });
  auto * t = new QTimer {this};
  connect (t, &QTimer::timeout, this, [this] {
#ifdef Q_OS_WIN
      bool const useWall = false;   // c'e' l'avviso di Windows; l'orologio del PC puo' saltare per la sincronizzazione
#else
      bool const useWall = true;    // Linux: l'orologio monotono si ferma durante lo standby
#endif
      if (m_nbmResume.tick (m_nbmResumeClock.elapsed (), QDateTime::currentMSecsSinceEpoch (), useWall))
        nbmPcResumed ("buco nell'orologio di oltre 60 s");
    });
  t->start (1000);
}

void MainWindow::nbmPcSuspending ()
{
  qint64 const now = m_nbmResumeClock.elapsed ();
  // lo stesso avviso arriva a ogni finestra di primo livello: uno solo in 10 s
  if (m_nbmSuspendNoticeMs && now - m_nbmSuspendNoticeMs >= 0 && now - m_nbmSuspendNoticeMs < 10000) return;
  m_nbmSuspendNoticeMs = now;
  m_nbmResume.suspending ();
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // revisione: Multi Answer e Caccia non riaccendono la TX da sole
  bool const txOn = m_auto || m_transmitting || m_tune || g_iptt == 1;
  LOG_WARN ("PC in standby o ibernazione (avviso di Windows): "
            << (txOn ? "TX fermata e «Abilita TX» spento" : "TX gia' spenta"));
  if (txOn) requestTxStop (TxEvidence::TxStopReason::Error);
}

void MainWindow::nbmPcResumed (char const * how)
{
  if (m_closing) return;
  m_nbmSuspendNoticeMs = 0;   // il prossimo avviso di standby conta
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // revisione: Multi Answer e Caccia non riaccendono la TX da sole
  bool const txOn = m_auto || m_transmitting || m_tune || g_iptt == 1;
  LOG_WARN ("Ripresa dopo standby o ibernazione (" << how << "): "
            << (txOn ? "TX fermata e «Abilita TX» spento" : "TX gia' spenta")
            << "; radio e audio si riaprono fra " << nbm::resume::kReopenDelayMs / 1000 << " s");
  if (txOn) requestTxStop (TxEvidence::TxStopReason::Error);
  // il controllo «nessun audio» conta da adesso: il buco dello standby non e' audio perso
  m_nbmLastRxAudioMs = QDateTime::currentMSecsSinceEpoch ();
  QTimer::singleShot (nbm::resume::kReopenDelayMs, this, [this] {nbmReopenAfterResume ();});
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
  if (haveRig && !inSettings && !m_nbmCatReconnect.retrying ())
    {
      // radio (CAT seriale, rete o TCI): chiusa e riaperta. Se non risponde ancora ci pensano i tentativi ogni 5 s
      // della voce 31 (rigFailure)
      m_config.transceiver_offline ();
      m_frequencyRetryRequested = m_operatingFrequency.recoveryRequired ();
      rigOpen ();
    }
  // audio: la scheda di ricezione (cercata per nome, la USB puo' aver cambiato numero) e quella di trasmissione. Il
  // TCI ha l'audio dentro il collegamento appena riaperto; l'SDR non si riapre (chiuderebbe l'I/Q del doppio ascolto)
  bool const sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput) && m_settings->value ("NBM/Sdr/Enabled", false).toBool ();
  bool const rxCard = !m_tci_audio && !sdr && !m_config.audio_input_device ().isNull ();
  if (rxCard)
    {
      startSoundcardInputStream ();
      if (!m_monitoring) Q_EMIT suspendAudioInputStream ();
    }
  bool const txCard = !m_tci_tx_audio && !m_config.audio_output_device ().isNull ();
  if (txCard)
    Q_EMIT initializeAudioOutputStream (m_config.audio_output_device ()
                                        , AudioDevice::Mono == m_config.audio_output_channel () ? 1 : 2
                                        , m_tx_audio_buffer_frames);
  LOG_INFO ("Ripresa dopo standby: " << (haveRig && !inSettings ? "radio \"" + rig.toStdString () + "\" riaperta"
                                         : std::string {"radio non riaperta (nessuna radio o Impostazioni aperte)"})
            << ", audio RX " << (rxCard ? "riaperto" : m_tci_audio ? "dal TCI" : sdr ? "SDR, non riaperto" : "nessuna scheda")
            << ", audio TX " << (txCard ? "riaperto" : m_tci_tx_audio ? "dal TCI" : "nessuna scheda"));
}
