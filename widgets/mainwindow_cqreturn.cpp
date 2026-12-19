// IC8TEM-Claude (11/12, voce 350, IC8TEM: «mi serve un bottone per il rientro sulla frequenza di CQ», schermata
// MSK144 2 m: QSO con PD4DX su 144,325 dopo la chat KST): pulsante «Rientro CQ» nella riga di «Tx CQ».
// Memorizza dial, frequenze audio TX/RX, modo e banda quando parte la trasmissione di un CQ (anche il CQ ripreso
// in automatico); un clic riporta li', mai in TX o Accorda e senza mai avviare la trasmissione.
// Decisioni pure in widgets/NbmCqReturn.hpp (test_nbm_cq_return).
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Radio.hpp"
#include "models/Bands.hpp"
#include "widgets/NbmPingDisplay.hpp"
#include <QHBoxLayout>
#include <QSettings>
#include <QToolButton>

extern qint32 g_iptt;

namespace
{
  QString const kKey {QStringLiteral ("NBM/CqReturn/")};
}

void MainWindow::nbmCqReturnSetup ()
{
  if (m_nbmCqReturnBtn) return;
  m_nbmCqMemo.dialHz = m_settings->value (kKey + "Dial", 0).toLongLong ();
  m_nbmCqMemo.txHz = m_settings->value (kKey + "TxHz", 0).toInt ();
  m_nbmCqMemo.rxHz = m_settings->value (kKey + "RxHz", 0).toInt ();
  m_nbmCqMemo.mode = m_settings->value (kKey + "Mode").toString ();
  m_nbmCqMemo.band = m_settings->value (kKey + "Band").toString ();

  auto * b = new QToolButton {ui->cbCQTx->parentWidget ()};
  b->setObjectName (QStringLiteral ("nbmCqReturnButton"));
  b->setText (tr ("Back to CQ"));
  b->setAccessibleName (tr ("Back to the CQ frequency"));
  b->setFocusPolicy (Qt::NoFocus);
  b->setAutoRaise (false);
  // testo corto e margini minimi: la scheda stretta chiede gia' ~600 px (sessione «stringi-finestra», voce 320)
  b->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
  b->setStyleSheet (QStringLiteral ("QToolButton{padding:1px 4px;}"));
  b->setEnabled (false);
  b->setVisible (!ui->sbCQTxFreq->isHidden ());   // poi segue «Tx CQ» (modi VHF), vedi il cambio di modo
  m_nbmCqReturnBtn = b;
  // subito dopo la casella «Tx CQ» (accanto a «Tx CQ nnn»), nella stessa riga
  auto * row = ui->horizontalLayout_11;
  int const at = row->indexOf (ui->cbCQTx);
  row->insertWidget (at >= 0 ? at + 1 : row->count (), b);
  connect (b, &QToolButton::clicked, this, &MainWindow::nbmCqReturnClicked);
  nbmCqReturnUpdate ();
}

// 12/12 (IZ8DSX, IC-9700, MSK144 144,360 -> TX 144,277): «Tx CQ nnn» vale solo con la casella e la frequenza nnn in vista
bool MainWindow::nbmCqTxActive () const
{
  // voce 416: non nei modi MS di MSHV (nbmFsk441Active), dove il CQ e' la macro senza kHz
  return nbm::cqret::callingFrequencyActive (ui->cbCQTx->isEnabled (), nbm::shown (ui->cbCQTx), ui->cbCQTx->isChecked (),
                                             nbm::shown (ui->sbCQTxFreq), nbmFsk441Active ());
}

nbm::cqret::Now MainWindow::nbmCqReturnNow () const
{
  nbm::cqret::Now n;
  n.dialHz = qint64 (m_operatingFrequency.rx ());
  n.txHz = ui->TxFreqSpinBox->value ();
  n.rxHz = ui->RxFreqSpinBox->value ();
  // MSK144 col display MS di MSHV (FSK441, JTMS...): il modo e' quello mostrato, non la radio in MSK144
  n.mode = (m_mode == QLatin1String ("MSK144") && m_nbmPing) ? m_nbmPing->msMode () : m_mode;
  n.band = m_config.bands ()->find (m_operatingFrequency.rx ());
  n.txShown = !ui->TxFreqSpinBox->isHidden ();
  // revisione: anche con «Abilita TX» acceso, se no al periodo dopo partirebbe il messaggio dello sked sul dial del CQ
  n.busy = m_transmitting || m_tune || g_iptt == 1 || m_auto;
  return n;
}

void MainWindow::nbmCqReturnUpdate ()
{
  if (!m_nbmCqReturnBtn) return;
  using nbm::cqret::State;
  auto const st = nbm::cqret::state (m_nbmCqMemo, nbmCqReturnNow ());
  // gira una volta al secondo anche sui PC vecchi: si rifa' tutto solo se cambiano stato o memoria
  auto const key = QString::number (int (st)) + '|' + QString::number (m_nbmCqMemo.dialHz) + '|' + m_nbmCqMemo.mode
    + '|' + QString::number (m_nbmCqMemo.txHz) + '|' + QString::number (m_nbmCqMemo.rxHz);
  if (key == m_nbmCqReturnKey) return;
  m_nbmCqReturnKey = key;
  QString tip;
  if (m_nbmCqMemo.valid ())
    {
      auto const where = tr ("%1 MHz, %2, TX %3 Hz / RX %4 Hz")
        .arg (Radio::pretty_frequency_MHz_string (Frequency (m_nbmCqMemo.dialHz)), m_nbmCqMemo.mode)
        .arg (m_nbmCqMemo.txHz).arg (m_nbmCqMemo.rxHz);
      switch (st)
        {
        case State::Ready: tip = tr ("Back to the frequency where you called CQ: %1").arg (where); break;
        case State::Busy: tip = tr ("CQ frequency: %1. Not while transmitting, tuning or with Enable Tx on").arg (where); break;
        case State::OtherBand: tip = tr ("CQ frequency: %1. You called CQ on another band: change band first").arg (where); break;
        case State::OtherMode: tip = tr ("CQ frequency: %1. You called CQ in another mode: change mode first").arg (where); break;
        case State::AlreadyThere: tip = tr ("Already on the CQ frequency: %1").arg (where); break;
        case State::NoMemo: break;
        }
    }
  else
    {
      tip = tr ("Back to the frequency where you called CQ. It is remembered when a CQ is transmitted: none yet");
    }
  m_nbmCqReturnBtn->setEnabled (st == State::Ready);
  m_nbmCqReturnBtn->setToolTip (tip);
}

void MainWindow::nbmCqReturnMemorize (QString const& message)
{
  if (m_tune) return;
  auto const now = nbmCqReturnNow ();
  // revisione: il CQ ripreso da solo sulla frequenza di sked (dopo aver chiamato PD4DX) non sostituisce il CQ vero
  if (!nbm::cqret::firstTxWasCq (m_nbmCqFirstTx, now.dialHz, message)) return;
  if (!nbm::cqret::memorize (m_nbmCqMemo, now, message)) return;
  m_settings->setValue (kKey + "Dial", m_nbmCqMemo.dialHz);
  m_settings->setValue (kKey + "TxHz", m_nbmCqMemo.txHz);
  m_settings->setValue (kKey + "RxHz", m_nbmCqMemo.rxHz);
  m_settings->setValue (kKey + "Mode", m_nbmCqMemo.mode);
  m_settings->setValue (kKey + "Band", m_nbmCqMemo.band);
  LOG_INFO ("Rientro CQ: memorizzato il CQ su " << m_nbmCqMemo.dialHz << " Hz, " << m_nbmCqMemo.mode.toStdString ()
            << ", TX " << m_nbmCqMemo.txHz << " Hz / RX " << m_nbmCqMemo.rxHz << " Hz");
  nbmCqReturnUpdate ();
}

void MainWindow::nbmCqReturnClicked ()
{
  using nbm::cqret::State;
  auto const now = nbmCqReturnNow ();
  auto const st = nbm::cqret::state (m_nbmCqMemo, now);
  if (st != State::Ready)
    {
      LOG_INFO ("Rientro CQ: clic ignorato (stato " << int (st) << ")");
      nbmCqReturnUpdate ();
      return;
    }
  LOG_INFO ("Rientro CQ: dial " << now.dialHz << " -> " << m_nbmCqMemo.dialHz << " Hz, TX " << now.txHz << " -> "
            << m_nbmCqMemo.txHz << " Hz, RX " << now.rxHz << " -> " << m_nbmCqMemo.rxHz << " Hz");
  // stesso percorso dello sked di Astro: rifiutato in TX/Accorda, con la radio in recupero o fuori dalle sue gamme
  if (m_nbmCqMemo.dialHz != now.dialHz
      && !requestBandChange (Frequency (m_nbmCqMemo.dialHz), FrequencyRequestOrigin::User))
    {
      LOG_INFO ("Rientro CQ: cambio di dial rifiutato");
      nbmCqReturnUpdate ();
      return;
    }
  if (ui->RxFreqSpinBox->value () != m_nbmCqMemo.rxHz) ui->RxFreqSpinBox->setValue (m_nbmCqMemo.rxHz);
  if (ui->TxFreqSpinBox->value () != m_nbmCqMemo.txHz) ui->TxFreqSpinBox->setValue (m_nbmCqMemo.txHz);
  showStatusMessage (tr ("Back to the CQ frequency %1 MHz")
                     .arg (Radio::pretty_frequency_MHz_string (Frequency (m_nbmCqMemo.dialHz))));
  nbmCqReturnUpdate ();
}
