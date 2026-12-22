// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - Ascolto a rotazione delle bande, SOLO RX (voce 202): collegamento con la finestra principale.
// IC8TEM-Claude (10/12, voce 202, idea di sq5wbw/BANDHOPPER, codice riscritto): decisioni pure in NbmRxHop.hpp e
// NbmSolar.hpp. Qui: voci di menu (Accessori › FT8/FT4), blocco della TX, cambio di banda dopo la passata finale
// del decoder (le decodifiche e gli spot PSKReporter del periodo usano la frequenza del periodo, salvata
// all'avvio della decodifica). La modalita' non si salva: a ogni avvio del programma parte spenta.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "models/Bands.hpp"
#include "models/FrequencyList.hpp"
#include "models/Modes.hpp"
#include "Logger.hpp"
#include "widgets/NbmRxHop.hpp"

#include <QAction>
#include <QDateTime>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QStatusBar>

extern qint32 g_iptt;   // mainwindow.cpp: PTT chiesto (1) per il periodo in corso

namespace
{
  std::string hhmm (int minutes)
  {
    if (minutes < 0) return "--:--";
    return QString::asprintf ("%02d:%02d", minutes / 60, minutes % 60).toStdString ();
  }
}

void MainWindow::nbmRxHopSetup ()
{
  m_nbmRxHop.load (m_settings);
  QMenu * menu = m_nbmFt8Menu ? m_nbmFt8Menu : ui->menuTools;
  m_nbmRxHopAct = new QAction {tr ("Band rotation listening (RX only)"), this};
  m_nbmRxHopAct->setObjectName (QStringLiteral ("nbmActRxHop"));
  m_nbmRxHopAct->setCheckable (true);
  m_nbmRxHopAct->setToolTip (tr ("Changes band every N periods, by night, day and grey line at your locator. "
                                 "Transmission stays blocked while it is on."));
  connect (m_nbmRxHopAct, &QAction::toggled, this, [this] (bool on) {nbmRxHopSet (on);});
  menu->addAction (m_nbmRxHopAct);
  auto * opts = new QAction {tr ("Band rotation listening (RX only)…"), this};
  opts->setObjectName (QStringLiteral ("nbmActRxHopOptions"));
  connect (opts, &QAction::triggered, this, [this] {
      auto const ft = m_config.frequencies ()->all_bands (m_config.region (), m_mode == "FT4" ? Modes::FT4 : Modes::FT8);
      QStringList bands;
      for (auto const& b : *m_config.bands ()) if (ft.contains (b)) bands << b;
      auto * d = new nbm::rxhop::Dialog {&m_nbmRxHop, bands, m_config.my_grid (), this};
      d->setAttribute (Qt::WA_DeleteOnClose);
      connect (d, &nbm::rxhop::Dialog::changed, this, [this] {
          m_nbmRxHop.save (m_settings);
          m_nbmRxHopSkipped.clear ();   // bande cambiate: si riprovano anche quelle rifiutate
        });
      d->show ();
    });
  menu->addAction (opts);
}

void MainWindow::nbmRxHopSet (bool on)
{
  if (on == m_nbmRxHopOn) return;
  double lat {0.0}, lon {0.0};
  if (on && !nbm::solar::gridToLatLon (m_config.my_grid (), lat, lon))
    {
      // senza locatore niente alba e tramonto: non si accende
      if (m_nbmRxHopAct) {QSignalBlocker b {m_nbmRxHopAct}; m_nbmRxHopAct->setChecked (false);}
      QMessageBox::information (this, tr ("Band rotation listening"),
                                tr ("Set your locator in Settings › General: it is needed for sunrise and sunset."));
      return;
    }
  if (on)
    {
      // prima si ferma ogni trasmissione: Tune, Abilita TX e la TX in corso (come Halt Tx)
      if (ui->tuneButton->isChecked () || m_tune) setTuneEnabled (false, TxControlOrigin::Local);
      if (m_auto) setAutoTxEnabled (false, TxControlOrigin::Local);
      if (m_transmitting || g_iptt == 1 || m_tx_when_ready) on_stopTxButton_clicked ();
      ui->pbBandHopping->setChecked (false);   // il band hopping FT8 di WSJT-X non gira insieme
    }
  // IC8TEM-Claude (10/12, voce 202, revisione): Multi Answer e Caccia non riaccendono la TX da sole, ne' durante
  // l'ascolto (anche se erano in pausa con Abilita TX gia' spento) ne' quando si spegne: dopo la rotazione la radio
  // e' su una banda scelta dalla rotazione, la TX riparte solo con Abilita TX premuto dall'operatore
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;
  m_nbmRxHopOn = on;
  m_nbmRxHopPeriods = 0;
  m_nbmRxHopSkipped.clear ();
  m_nbmRxHopPart = -1;
  if (m_nbmRxHopAct && m_nbmRxHopAct->isChecked () != on)
    {
      QSignalBlocker b {m_nbmRxHopAct};
      m_nbmRxHopAct->setChecked (on);
    }
  nbmRxHopApplyLock ();
  nbmRefreshMockup ();   // riga TX del riquadro Stato subito, senza aspettare i 2 s
  if (on)
    {
      auto const t = nbm::solar::sunTimes (QDateTime::currentDateTimeUtc ().date (), lat, lon);
      auto const part = nbm::solar::dayPart (QDateTime::currentMSecsSinceEpoch (), lat, lon, m_nbmRxHop.greyMinutes);
      LOG_INFO ("ASCOLTO A ROTAZIONE: attivato (solo RX, TX bloccata), " << m_nbmRxHop.periods << " periodi per banda, "
                << m_config.my_grid ().toStdString () << " alba " << hhmm (t.sunriseMin)
                << " tramonto " << hhmm (t.sunsetMin) << " UTC, adesso "
                << nbm::solar::dayPartName (part));
      showStatusMessage (tr ("Band rotation listening on: transmission blocked"));
    }
  else
    {
      LOG_INFO ("ASCOLTO A ROTAZIONE: disattivato, TX di nuovo consentita");
      showStatusMessage (tr ("Band rotation listening off"));
    }
}

// pulsanti della TX spenti con la scritta; il blocco vero e' nei controlli di Abilita TX, Tune e avvio della TX
// (nbm::rxhop::txBlocked), che valgono anche per i comandi UDP, la Multi Answer e la Caccia
void MainWindow::nbmRxHopApplyLock ()
{
  bool const lock = nbm::rxhop::txBlocked (m_nbmRxHopOn);
  if (!lock && !m_nbmRxHopLabel) return;   // mai acceso: niente da rimettere
  auto const why = tr ("Band rotation listening (RX only): transmission blocked");
  QWidget * const buttons[3] {ui->autoButton, ui->tuneButton, ui->txb6};
  // IC8TEM-Claude (revisione): allo sblocco si rimettono stato e suggerimento di prima (es. CQ spento in Hound)
  if (lock && m_nbmRxHopSaved.isEmpty ())
    for (auto * w : buttons) m_nbmRxHopSaved << qMakePair (w->isEnabled (), w->toolTip ());
  for (int i = 0; i < 3; ++i)
    {
      auto * w = buttons[i];
      if (lock)
        {
          w->setEnabled (false);
          w->setToolTip (why);
        }
      else if (i < m_nbmRxHopSaved.size ())
        {
          w->setEnabled (m_nbmRxHopSaved[i].first);
          w->setToolTip (m_nbmRxHopSaved[i].second);
        }
    }
  if (!lock) m_nbmRxHopSaved.clear ();
  if (lock && !m_nbmRxHopLabel)
    {
      // allocata al primo uso (PC vecchi: niente widget per chi non usa la funzione)
      m_nbmRxHopLabel = new QLabel {this};
      m_nbmRxHopLabel->setStyleSheet ("QLabel {color: #8a5a00; background: #fff6e0; border: 1px solid #f0d28a; padding: 1px 6px;}");
      statusBar ()->addPermanentWidget (m_nbmRxHopLabel);
    }
  if (m_nbmRxHopLabel)
    {
      m_nbmRxHopLabel->setText (why);
      m_nbmRxHopLabel->setVisible (lock);
    }
}

// dopo ogni passata del decoder: conta i periodi e, dopo la finale, cambia banda se e' il momento
void MainWindow::nbmRxHopComplete ()
{
  if (!m_nbmRxHopOn || !m_nbmDecodeFinalPass) return;
  nbmRxHopApplyLock ();   // un cambio di modo o di vista puo' aver riacceso i pulsanti
  ++m_nbmRxHopPeriods;
  if (m_mode != "FT8" && m_mode != "FT4") return;
  double lat {0.0}, lon {0.0};
  if (!nbm::solar::gridToLatLon (m_config.my_grid (), lat, lon)) return;
  auto const nowMs = QDateTime::currentMSecsSinceEpoch ();
  auto const part = nbm::solar::dayPart (nowMs, lat, lon, m_nbmRxHop.greyMinutes);
  if (int (part) != m_nbmRxHopPart)
    {
      if (m_nbmRxHopPart >= 0) LOG_INFO ("ASCOLTO A ROTAZIONE: ora " << nbm::solar::dayPartName (part));
      m_nbmRxHopPart = int (part);
    }
  auto const current = m_config.bands ()->find (m_operatingFrequency.rx ());
  auto const st = nbm::rxhop::step (m_nbmRxHop, part, current, m_nbmRxHopPeriods, m_nbmRxHopSkipped);
  if (st.kind == nbm::rxhop::Step::NoBands)
    {
      if (m_nbmRxHopPeriods == 1) LOG_INFO ("ASCOLTO A ROTAZIONE: nessuna banda scelta per " << nbm::solar::dayPartName (part));
      return;
    }
  if (st.kind != nbm::rxhop::Step::Hop) return;
  // mai durante una TX (comunque bloccata), con la radio lasciata all'operatore o a Monitor spento
  if (m_transmitting || m_tune || !nbmMonitorForRig () || m_config.radio_mode_yielded ()
      || m_operatingFrequency.recoveryRequired () || !nominalFrequencyChangeAllowed (FrequencyRequestOrigin::Automatic))
    return;   // si riprova dopo la prossima passata finale
  auto const row = m_config.frequencies ()->best_working_frequency (st.band);
  Frequency f {0};
  if (row < 0 || !workingFrequencyAt (row, f))
    {
      LOG_INFO ("ASCOLTO A ROTAZIONE: nessuna frequenza " << m_mode.toStdString () << " per " << st.band.toStdString () << ", la salto");
      m_nbmRxHopSkipped << st.band;
      return;
    }
  auto const dial = listSelectionDial (f);
  if (!m_config.rig_ranges_pending () && m_config.rig_cannot_tune (dial))
    {
      LOG_INFO ("ASCOLTO A ROTAZIONE: la radio non accetta " << dial << " Hz (" << st.band.toStdString () << "), la salto");
      m_nbmRxHopSkipped << st.band;
      return;
    }
  bool ok;
  {
    QSignalBlocker const blocker {ui->bandComboBox};
    ui->bandComboBox->setCurrentIndex (row);
    ok = requestBandChange (dial, FrequencyRequestOrigin::Automatic);
  }
  if (ok)
    {
      LOG_INFO ("ASCOLTO A ROTAZIONE: " << current.toStdString () << " -> " << st.band.toStdString () << " (" << dial
                << " Hz, " << nbm::solar::dayPartName (part) << ", dopo " << m_nbmRxHopPeriods << " periodi)");
      showStatusMessage (tr ("Band rotation listening: %1").arg (st.band));
      m_nbmRxHopPeriods = 0;
    }
  else
    {
      LOG_INFO ("ASCOLTO A ROTAZIONE: cambio a " << st.band.toStdString () << " rifiutato, la salto");
      m_nbmRxHopSkipped << st.band;
    }
}
