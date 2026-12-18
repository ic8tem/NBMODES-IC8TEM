// NBMODES-IC8TEM - comportamenti anomali (GPLv3)
// IC8TEM-Claude (18/12, voce 495): decisioni di IC8TEM del 18/12 mattina per la 1.11.0 (docs/REQUISITI-IC8TEM.md,
// «Comportamenti anomali»). Le decisioni stanno in funzioni pure (NbmAudioStall.hpp, provate da test_nbm_audio_stall).
#include "Logger.hpp"
#include "mainwindow.h"

#include <QString>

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
