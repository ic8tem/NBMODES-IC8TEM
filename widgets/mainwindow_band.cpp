#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "widegraph.h"
#include "models/Bands.hpp"
#include "models/StationList.hpp"
#include "activeStations.h"
#include <QSignalBlocker>
#include <QMessageBox>
#include <QPushButton>
#include <QSplashScreen>
#include "Logger.hpp"
#include "widgets/NbmWheelGuard.hpp"   // IC8TEM-Claude (16/12, voce 446): nbm::VolumeCauseScope
#include "widgets/NbmTrPeriodRoute.hpp"
#include "widgets/NbmBandPill.hpp"   // IC8TEM-Claude (16/12, voce 453): esito del clic su una pillola di banda
#include <limits>

extern bool programStart;
extern bool m_displayBand;
extern bool no_decodes_to_UDP;
extern bool no_a7_decodes;
extern bool not_erase;
extern bool msk144qsy;
extern bool keep_msk144_frequency;
extern bool m_band_changed;
extern int m_msk144_tr;
extern int m_msk144_tr2;
extern int m_msk144_tr6;

auto MainWindow::displayedDialFrequency () const -> Frequency
{
  return OperatingBand::displayedDial (m_operatingFrequency.snapshot (), m_rigState.ptt (), m_rigState.split ());
}

QString MainWindow::operatingBand () const
{
  return m_config.bands ()->find (displayedDialFrequency ());
}

QString MainWindow::operatingBandName () const
{
  auto const band = operatingBand ();
  return band.isEmpty () ? m_config.bands ()->oob () : band;
}

QString MainWindow::nominalRxBand () const
{
  return m_config.bands ()->find (m_operatingFrequency.rx ());
}

QString MainWindow::processedOperatingBand () const
{
  auto const& state = m_operatingBandController.state ();
  return state ? state->band : QString {};
}

void MainWindow::updateBandEditor (bool force)
{
  auto const band = operatingBand ();
  // Routine rendering preserves an unfinished frequency entry.
  if (!force && m_renderedBand && *m_renderedBand == band) return;
  m_renderedBand = band;
  ui->bandComboBox->setCurrentText (band.isEmpty () ? m_config.bands ()->oob () : band);
  on_bandComboBox_editTextChanged (ui->bandComboBox->currentText ());
}

OperatingBand::Context MainWindow::operatingBandContext () const
{
  OperatingBand::Context context;
  // Observations retain installed-mode policy during setup; radio activity below stays live.
  if (m_modeSetupActive && m_operatingBandController.context ())
    context = *m_operatingBandController.context ();
  else
    {
      context.mode = m_mode;
      context.period = m_TRperiod;
      context.starting = programStart;
      context.bandHopping = ui->pbBandHopping->isChecked ();
      context.waitAndCall = ui->DX_Call_Button->isChecked ();
      context.callingFrequency = nbmCqTxActive ();
      context.rememberTxPower = m_config.pwrBandTxMemory ();
      context.eraseActivity = m_config.erase_BandActivity ();
      context.preserveActivity = not_erase;
      context.reportingEnabled = m_config.psk_reporter_open ();   // voce 579: manda gli spot gia' in coda
      context.bandButtonsVisible = ui->actionBand_Buttons->isChecked ();
      context.temporaryMskQsy = msk144qsy;
      context.preserveMskBase = keep_msk144_frequency;
      context.fox = m_config.special_op_id () == SpecOp::FOX;
      context.waterfallStart = m_wideGraph->nStartFreq ();
      context.waterfallSpan = m_wideGraph->fSpan ();
      context.txAudio = ui->TxFreqSpinBox->value ();
    }
  context.monitoring = m_monitoring;
  context.transmitting = m_transmitting;
  context.tuning = m_tune;
  context.acceptedRetune = false;
  context.selectionEffects = false;
  return context;
}

void MainWindow::synchronizeOperatingBandState (FrequencyChangeIntent intent)
{
  auto context = operatingBandContext ();
  auto event = OperatingBand::Event::Observation;
  if (intent == FrequencyChangeIntent::NominalRequest) event = OperatingBand::Event::NominalRequest;
  if (intent == FrequencyChangeIntent::BandSelection) event = OperatingBand::Event::Selection;
  OperatingBand::State const state {m_operatingFrequency.snapshot (), displayedDialFrequency (), nominalRxBand (), operatingBand ()};
  auto const plan = m_operatingBandController.transition (state, context, event);
  applyOperatingBandPlan (plan, state, context);
  // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Ferma MA e Caccia»): banda cambiata dalla manopola con MA o Caccia accese
  nbmBandKnobObserve (intent != FrequencyChangeIntent::Observation);
  nbmAircraftBandSync ();   // IC8TEM-Claude (22/12, voce 603): aerei in pausa sotto i 2 m e su QO-100
}

void MainWindow::completeBandReportingTransition (quint64 identity)
{
  auto const report = m_operatingBandController.completeReporting (identity, m_operatingFrequency.rx ());
  if (!report) return;
  m_bandReportingTimer.stop ();
  m_freqNominalPeriod = report->rx;
  m_nbmSpotWatch.setPeriodKnown (nbmDialKnown ());   // voce 579
  m_currentBandPeriod = report->band;
  m_displayBand = true;
  no_decodes_to_UDP = false;
  pskSetLocal (report->band);
}

void MainWindow::applyOperatingBandPlan (OperatingBand::Plan const& plan,
                                        OperatingBand::State const& state,
                                        OperatingBand::Context const& context)
{
  auto const current = [this, &plan] {return m_operatingBandController.current (plan.revision);};
  if (plan.rxBandChanged) endQsoRepeat (QsoRepeatEnd::Superseded);
  if (plan.rxBandChanged) nbmListenRefresh ();   // voce 646: il filtro a priori dai 50 MHz in su di serie non vale
  // voce 558: le medie Q65 di una banda non si sommano a quelle della banda nuova
  if (plan.rxBandChanged && context.mode == "Q65") m_q65ClearAveragesPending = true;
  if (plan.rxChanged)
    {
      if (context.mode == "JTTY") updateJttyReceiveContext ();
      if (context.mode == "JT65") m_jt65ClearAveragesPending = true;
      cancelPendingFt8Decode ("dial frequency changed");
      setBestSPArmed (false);
      genCQMsg ();
    }
  if (plan.refreshRxPresentation)
    {
      if (m_ActiveStationsWidget)
        {
          m_recentCall.clear ();
          if (context.mode != "Q65") m_ActiveStationsWidget->erase ();
        }
      m_secBandChanged = QDateTime::currentMSecsSinceEpoch () / 1000;
      m_wideGraph->setDialFreq (state.frequency.rx / 1.e6);
    }
  // Q65 Active Stations: #, Wanted only and QSOs are per band, so a band
  // change redraws them at once (not only at the next decode or log entry).
  // Not in Q65 Pileup: its window shows the pileup list (clicks select from
  // m_callers) and no per-band count, as for Ctrl+Shift+R.
  if (plan.rxBandChanged && context.mode == "Q65" && m_ActiveStationsWidget
      && m_specOp != SpecOp::Q65_PILEUP) displayQ65ActiveStations ();
  if (plan.nominalChanged && m_astroWidget)
    m_astroWidget->nominal_frequency (state.frequency.rx, state.frequency.tx);
  if (plan.reporting)
    {
      auto const deadline = *plan.reporting;
      m_bandReportingTimer.stop ();
      disconnect (&m_bandReportingTimer, nullptr, this, nullptr);
      m_displayBand = false;
      no_decodes_to_UDP = true;
      m_bandReportingTimer.setSingleShot (true);
      connect (&m_bandReportingTimer, &QTimer::timeout, this,
               [this, deadline] {completeBandReportingTransition (deadline.identity);});
      m_bandReportingTimer.start (deadline.interval);
    }
  if (plan.apSuppression)
    {
      auto const deadline = *plan.apSuppression;
      m_bandApTimer.stop ();
      disconnect (&m_bandApTimer, nullptr, this, nullptr);
      no_a7_decodes = true;
      m_bandApTimer.setSingleShot (true);
      connect (&m_bandApTimer, &QTimer::timeout, this, [this, deadline] {
        if (m_operatingBandController.completeAP (deadline.identity)) no_a7_decodes = false;
      });
      m_bandApTimer.start (deadline.interval);
    }
  if (plan.disarmAutoRespond) m_autoRespondPeriodState.disarm ();
  if (plan.clearTemporaryMskQsy) msk144qsy = false;
  if (plan.stopAutoTx)
    {
      ui->stopTxButton->click ();
      auto_tx_mode (false);
    }
  if (!current ()) return;
  if (plan.flushSpots) m_psk_Reporter.sendReport ();
  if (plan.monitor && *plan.monitor != m_monitoring) monitor (*plan.monitor);
  if (!current ()) return;
  if (plan.initializeFreqCal) m_frequency_list_fcal_iter = calibrationEntryForDial (state.frequency.rx);
  if (plan.updateTxPlan) setXIT (context.txAudio);
  if (!current ()) return;
  if (plan.resetFox) FoxReset ("BandChange");
  if (plan.clearLastCall) m_lastloggedcall.clear ();
  if (plan.restorePower)
    {
      auto const key = state.band.isEmpty () ? m_config.bands ()->oob () : state.band;
      nbm::VolumeCauseScope const why {"memoria potenza per banda"};   // IC8TEM-Claude (16/12, voce 446): causa nel registro
      if (m_pwrBandTxMemory.contains (key)) ui->outAttenuation->setValue (m_pwrBandTxMemory[key].toInt ());
      else m_pwrBandTxMemory[key] = ui->outAttenuation->value ();
    }
  if (!current ()) return;
  if (plan.refreshWidegraph) m_wideGraph->setRxBand (state.band);
  if (plan.bandChanged) m_band_changed = true;
  if (plan.rxBandChanged) nbmFsk441BandChanged (state.rxBand);   // IC8TEM-Claude (11/12, voce 178): periodo FSK441
  // IC8TEM-Claude (11/12, voce 256): con «Consenti a NBMODES di regolare l'AGC» (TCI) il guadagno torna a quello
  // lasciato su questa banda
  if (plan.rxBandChanged && !state.band.isEmpty ()) m_config.transceiver_rx_gain_band (state.band);
  if (plan.setSkedFrequency && m_astroWidget)
    {
      m_astroWidget->setSkedFreq (state.dial * 0.000001);
      m_skedFreq = state.dial * 0.000001;
    }
  if (plan.eraseActivity)
    {
      ui->decodedTextBrowser->erase ();
      ui->decodedTextBrowser2->erase ();
    }
  if (plan.mskRestore)
    {
      auto const deadline = *plan.mskRestore;
      auto const period = deadline.band == "2m" ? m_msk144_tr2
        : (deadline.band == "6m" || deadline.band == "4m") ? m_msk144_tr6 : m_msk144_tr;
      m_bandMskTimer.stop ();
      disconnect (&m_bandMskTimer, nullptr, this, nullptr);
      m_bandMskTimer.setSingleShot (true);
      connect (&m_bandMskTimer, &QTimer::timeout, this, [this, deadline, period] {
        if (m_operatingBandController.completeMskRestore (deadline.identity)) ui->sbTR->setValue (period);
      });
      m_bandMskTimer.start (deadline.interval);
    }
  if (plan.mskBase) m_msk144basefreq = *plan.mskBase;
  if (plan.refreshButtons) check_button_color ();
  if (!current ()) return;
  displayDialFrequency ();
  if (plan.rxChanged && !m_modeEntries.active ()) statusChanged ();
}

// In FreqCal a list entry is a station to receive, so choosing one tunes
// the dial to entry - Rx rather than to the entry itself.
auto MainWindow::listSelectionDial (Frequency entry) const -> Frequency
{
  if (m_mode != "FreqCal") return entry;
  auto const dial = OperatingBand::calibrationDial (entry, ui->RxFreqSpinBox->value ());
  return dial ? *dial : entry;
}

// FreqCal tunes the dial to entry - Rx, so the entry being received is dial + Rx.
auto MainWindow::calibrationEntryForDial (Frequency dial) const -> FrequencyList_v2_101::const_iterator
{
  auto const frequencies = m_config.frequencies ();
  auto const reference = OperatingBand::calibrationReference (dial, ui->RxFreqSpinBox->value ());
  return reference ? frequencies->find (*reference) : frequencies->end ();
}

// Start at the first reference the rig can tune; a refused frequency takes
// rig control offline, and Retry would request it again.
auto MainWindow::freqCalStartTarget () -> std::optional<Frequency>
{
  auto const frequencies = m_config.frequencies ();
  auto const audio = ui->RxFreqSpinBox->value ();
  std::optional<Frequency> target;
  bool skipped = false;
  for (m_frequency_list_fcal_iter = frequencies->begin ();
       m_frequency_list_fcal_iter != frequencies->end (); ++m_frequency_list_fcal_iter)
    {
      target = OperatingBand::calibrationDial (m_frequency_list_fcal_iter->frequency_, audio);
      if (!target) continue;
      if (!m_config.rig_cannot_tune (*target)) break;
      skipped = true;
      target.reset ();
    }
  if (skipped && target)
    statusBar ()->showMessage (
      tr ("FreqCal starts at the %1 MHz reference; lower references are outside the radio's range (check Ignore range to use them).")
      .arg (m_frequency_list_fcal_iter->frequency_ / 1.e6, 0, 'f', 3), 10000);
  else if (skipped)
    statusBar ()->showMessage (tr ("No FreqCal reference is within the radio's range (check Ignore range to use them)."), 10000);
  return target;
}

// IC8TEM-Claude (4/12): dopo un rifiuto della frequenza la radio resta "da recuperare" e ogni
// cambio veniva respinto finche' non si premeva Riprova, che rimandava la STESSA frequenza
// rifiutata. Ora la frequenza scelta dall'operatore diventa quella da applicare e il controllo
// della radio riparte subito con quella.
bool MainWindow::nbmRecoverWithFrequency (Frequency frequency)
{
  if (!frequency || m_transmitting) return false;
  m_operatingFrequency.requestNominal (frequency, [] (RigFrequency::Request const&) { return true; }, false);
  if (m_nbmMonitorNoRig.active ()) m_operatingFrequency.loadRemembered (frequency);   // voce 572: vedi tryRequestNominalFrequencyChange
  LOG_INFO ("CAT: frequenza rifiutata in precedenza, si riparte con " << frequency << " Hz scelta dall'operatore");
  if (m_nbmRigBandBox) m_nbmRigBandBox->close ();
  m_nbmRecoverDispatch = true;     // anche a Monitor spento, come un normale cambio di banda
  m_nbmBandKnobAskedMs = QDateTime::currentMSecsSinceEpoch ();   // voce 499: banda scelta dall'operatore
  m_frequencyRetryRequested = true;
  rigOpen ();
  m_pendingModeRetune.cancel ();
  synchronizeOperatingBandState (FrequencyChangeIntent::NominalRequest);
  return true;
}

void MainWindow::nbmRigBandWarning (Frequency failed, bool rejectedBeforeSend, bool txPath)
{
  auto const mhz = [] (Frequency f) { return QString::number (f / 1.e6, 'f', 3); };
  QString const band = failed ? m_config.bands ()->find (failed) : QString {};
  QString const where = band.isEmpty () ? mhz (failed) + " MHz"
                                        : QStringLiteral ("%1 MHz (%2)").arg (mhz (failed), band);
  QString text;
  // IC8TEM-Claude (10/12, voce 120): col TCI l'avviso non parla di CAT; l'SDR resta sulla sua frequenza e
  // la finestra ci torna da sola (frequency_failure in mainwindow.cpp)
  bool const tci = m_config.is_tci ();
  if (tci && txPath)
    text = tr ("The SDR did not accept the transmit (split) frequency %1 via TCI.").arg (mhz (failed) + " MHz");
  else if (tci && !rejectedBeforeSend)
    text = tr ("The SDR did not accept %1 via TCI (perhaps it is outside its range). The TCI connection stays open and the window goes back to the SDR frequency.").arg (where);
  else if (txPath)
    text = tr ("The radio did not accept the transmit (split) frequency %1 via CAT.").arg (mhz (failed) + " MHz");
  else if (rejectedBeforeSend)
    text = tr ("The radio reports via CAT that it cannot tune %1: the frequency was not changed.").arg (where);
  else
    text = tr ("The radio did not accept %1 via CAT (perhaps it does not have this band, or it does not answer on it).").arg (where);
  Frequency const back = m_nbmLastGoodDial && m_nbmLastGoodDial != failed ? m_nbmLastGoodDial : 0;
  QString info = tr ("You can change band or frequency right away: rig control restarts by itself with the new frequency.");
  if (!rejectedBeforeSend && back)
    info += ' ' + tr ("Or go back to %1 MHz, the last frequency the radio accepted.").arg (mhz (back));
  LOG_WARN ((tci ? "TCI" : "CAT") << ": avviso banda/frequenza non accettata: " << text.toStdString ());

  // ogni avviso e' una finestra nuova: ricostruire i pulsanti di una QMessageBox gia' visibile
  // lascerebbe il tasto Esc puntato al vecchio pulsante Chiudi distrutto
  if (m_nbmRigBandBox)
    {
      m_nbmRigBandBox->hide ();
      m_nbmRigBandBox->deleteLater ();
    }
  m_nbmRigBandBox = new QMessageBox (this);
  m_nbmRigBandBox->setIcon (QMessageBox::Warning);
  m_nbmRigBandBox->setWindowModality (Qt::NonModal);
  m_nbmRigBandBox->setAttribute (Qt::WA_DeleteOnClose);
  auto * box = m_nbmRigBandBox.data ();
  box->setWindowTitle (tr ("Band not accepted by the radio"));
  box->setText (text);
  box->setInformativeText (info);
  QPushButton * backButton = nullptr;
  if (!rejectedBeforeSend && back)
    backButton = box->addButton (tr ("Back to %1 MHz").arg (mhz (back)), QMessageBox::AcceptRole);
  QPushButton * retryButton = rejectedBeforeSend ? nullptr
    : box->addButton (tr ("Retry %1 MHz").arg (mhz (failed)), QMessageBox::ActionRole);
  auto * settingsButton = box->addButton (tr ("Radio settings"), QMessageBox::ActionRole);
  box->setEscapeButton (box->addButton (QMessageBox::Close));
  connect (box, &QMessageBox::buttonClicked, this,
           [this, backButton, retryButton, settingsButton, back] (QAbstractButton * clicked) {
             if (clicked && clicked == backButton && back)
               {
                 if (m_operatingFrequency.recoveryRequired ()) nbmRecoverWithFrequency (back);
                 else requestNominalFrequencyChange (back, FrequencyRequestOrigin::User);
               }
             else if (clicked && clicked == retryButton)
               {
                 m_frequencyRetryRequested = m_operatingFrequency.recoveryRequired ();
                 QTimer::singleShot (0, this, SLOT (rigOpen ()));
               }
             else if (clicked && clicked == settingsButton)
               {
                 m_config.select_tab (1);
                 QTimer::singleShot (0, this, SLOT (on_actionSettings_triggered ()));
               }
           });
  // voce 604: non modale, la schermata d'avvio (sempre in primo piano per 20 s) la copriva
  if (m_splash && m_splash->isVisible ()) m_splash->hide ();
  box->show ();
  box->raise ();
}

// IC8TEM-Claude (16/12, voce 453, IC8TEM: «COMMIT IK3BNO - NON CHIAMA LA BANDA 1296», IK3BNO con IC-9700): 5 s dopo il
// clic su una pillola di banda. Hamlib mette subito la frequenza chiesta come frequenza della radio; se la radio risponde
// «OK» ma resta dov'era (IC-9700 con la banda chiesta sul ricevitore SUB), la lettura successiva riportava la finestra
// sulla frequenza della radio senza una parola: alla vista un clic che non chiama la banda. Ora riga nel registro e
// messaggio nella barra di stato. Gli errori CAT hanno gia' il loro avviso (nbmRigBandWarning) e qui non si ripetono.
// Revisione: due controlli, a 5 s e a 20 s (la radio puo' essere letta ogni pochi secondi, e la lettura che riporta
// indietro la finestra arriva solo dopo); «raggiunta» si scrive solo all'ultimo.
void MainWindow::nbmBandPillCheck (quint64 seq, QString const& wantedBand, QString const& oldBand, Frequency wanted,
                                   bool sent, int attempt)
{
  // dopo il clic un'altra richiesta di frequenza o un rifiuto della radio (con il suo avviso): vale quello
  if (m_closing || seq != m_nbmBandPillSeq) return;
  if (!sent)
    {
      LOG_INFO ("BANDA: " << wantedBand.toStdString () << " non ancora inviata alla radio (Monitor spento), controllo saltato");
      return;
    }
  // m_rigState, non transceiver_online (): quella prova ad aprire il CAT e puo' mostrare un errore
  if (!m_rigState.online ())
    {
      LOG_INFO ("BANDA: controllo di " << wantedBand.toStdString () << " saltato: radio non collegata");
      return;
    }
  if (m_nbmRigBandBox && m_nbmRigBandBox->isVisible ()) return;   // c'e' gia' «Banda non accettata dalla radio»
  Frequency const now = m_operatingFrequency.rx ();
  Frequency const rig = m_rigState.frequency ();
  QString const nowBand = m_config.bands ()->find (now);
  bool const recovery = m_operatingFrequency.recoveryRequired ();
  auto const outcome = nbm::bandpill::outcome (wantedBand, oldBand, nowBand);
  if (outcome == nbm::bandpill::Outcome::Reached && !recovery)
    {
      if (attempt < 2)
        {
          QTimer::singleShot (15000, this, [this, seq, wantedBand, oldBand, wanted] {
              nbmBandPillCheck (seq, wantedBand, oldBand, wanted, true, 2);
            });
          return;
        }
      LOG_INFO ("BANDA: " << wantedBand.toStdString () << " raggiunta, finestra su " << now << " Hz (radio " << rig << " Hz)");
      return;
    }
  if (outcome == nbm::bandpill::Outcome::ElsewhereBand && !recovery)
    {
      // nel frattempo l'operatore ha scelto un'altra banda (tendina, manopola, altro clic): niente avviso
      LOG_INFO ("BANDA: dopo il clic su " << wantedBand.toStdString () << " la finestra e' su " << nowBand.toStdString ()
                << " (" << now << " Hz): banda cambiata nel frattempo");
      return;
    }
  auto const mhz = [] (Frequency f) {return QString::number (f / 1.e6, 'f', 3);};
  QString text = outcome == nbm::bandpill::Outcome::Reached
    ? tr ("The radio has not confirmed %1 MHz (%2).").arg (mhz (wanted), wantedBand)
    : tr ("The radio did not go to %1 MHz (%2): it is still on %3 MHz.").arg (mhz (wanted), wantedBand, mhz (now));
  QString const rigName = m_config.rig_name ();
  switch (nbm::bandpill::hint (rigName, wantedBand))
    {
    case nbm::bandpill::Hint::SubReceiver:
      text += ' ' + tr ("%1: MAIN and SUB cannot be on the same band. If %2 is on the SUB receiver, swap MAIN/SUB on the radio (or move SUB to another band) and click again.")
        .arg (rigName, wantedBand);
      break;
    case nbm::bandpill::Hint::SubReceiverOrModule:
      text += ' ' + tr ("%1: 23 cm needs the optional 23 cm unit; MAIN and SUB cannot be on the same band either (swap MAIN/SUB on the radio and click again).")
        .arg (rigName);
      break;
    case nbm::bandpill::Hint::None:
      text += ' ' + tr ("Check that the radio has this band and accepts it via CAT.");
      break;
    }
  LOG_WARN ("BANDA: " << text.toStdString () << " [radio " << rigName.toStdString () << " su " << rig << " Hz, finestra "
            << now << " Hz, frequenza da rileggere: " << (recovery ? "si'" : "no") << "]");
  statusBar ()->showMessage (text, 30000);
}

void MainWindow::on_freqcal_range_check_box_toggled (bool checked)
{
  m_config.set_rig_range_override (checked);
  if (m_mode != "FreqCal" || m_modeSetupActive) return;
  // Entry may have skipped references, or the current one may now be out of
  // range: begin again at the first reference the radio can use.
  auto const previous = m_frequency_list_fcal_iter;
  auto const target = freqCalStartTarget ();
  if (!target || !requestBandChange (*target, FrequencyRequestOrigin::User))
    m_frequency_list_fcal_iter = previous;
}

void MainWindow::completeModeFrequencyChange (ModeEntry::Operation const& operation)
{
  auto const& request = operation.request;
  auto const policy = ModeEntry::policyFor (request, m_specOp == SpecOp::HOUND);
  auto context = operatingBandContext ();
  bool accepted = false;
  std::optional<Frequency> target;
  if (request.mode == "FreqCal")
    m_frequency_list_fcal_iter = calibrationEntryForDial (m_operatingFrequency.rx ());
  if (m_modeEntries.current (operation.identity) && policy.target != ModeEntry::TargetKind::None
      && nominalFrequencyChangeAllowed (request.userInitiated ? FrequencyRequestOrigin::User : FrequencyRequestOrigin::Automatic))
    {
      bool const calibration_start = policy.target == ModeEntry::TargetKind::CalibrationStart;
      if (policy.target == ModeEntry::TargetKind::Explicit) target = request.frequency;
      else if (!calibration_start)
        {
          Frequency frequency;
          if (workingFrequencyAt (m_config.frequencies ()->best_working_frequency (m_operatingFrequency.rx ()), frequency)) target = frequency;
        }
      auto const state = m_operatingFrequency.snapshot ();
      // The rig's ranges arrive with its first online update, which can follow
      // the first frequency report; the start is chosen only once they are known.
      if (!state.rx || state.pendingRx || state.pendingTx
          || (calibration_start && m_config.rig_ranges_pending ()))
        m_pendingModeRetune.defer (operation, m_config.frequency_generation (), state.rx);
      else
        {
          if (calibration_start) target = freqCalStartTarget ();
          if (target)
            {
              auto const origin = request.userInitiated ? FrequencyRequestOrigin::User : FrequencyRequestOrigin::Automatic;
              accepted = tryRequestNominalFrequencyChange (*target, origin, true);
            }
        }
    }
  context.acceptedRetune = accepted;
  context.selectionEffects = policy.selectionEffects;
  if (nbm::trperiod::route (m_tci_audio, m_tci_tx_audio).tci && !operatingBand ().isEmpty ())   // voce 558: anche solo TX
    Q_EMIT m_config.transceiver_period (context.period);
  OperatingBand::State const state {m_operatingFrequency.snapshot (), displayedDialFrequency (), nominalRxBand (), operatingBand ()};
  auto const plan = m_operatingBandController.transition (state, context, OperatingBand::Event::ModeConfigured);
  applyOperatingBandPlan (plan, state, context);
  updateBandEditor (true);
  statusChanged ();
}

void MainWindow::resumeModeRetune ()
{
  if (m_modeEntries.active ()) return;
  auto const operation = m_pendingModeRetune.resume (m_modeEntries.acceptedIdentity (),
    m_config.frequency_generation (), m_operatingFrequency.snapshot ());
  if (operation) completeModeFrequencyChange (*operation);
}
