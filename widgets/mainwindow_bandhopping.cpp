#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "models/Bands.hpp"
#include "models/FrequencyList.hpp"
#include "models/Modes.hpp"
#include "widgets/BandHopping.hpp"
#include "widegraph.h"
#include "Logger.hpp"

#include <cmath>
#include <cstddef>
#include <limits>

#include <QDateTime>
#include <QTimer>
#include <QAction>
#include <QMenu>
#include <QSignalBlocker>
#include <QStringList>

extern bool m_displayBand;

namespace
{
  enum class BandHopMode
  {
    FT8,
    FT4,
    MSK144,
    CustomQRG
  };

  struct BandHopEntry
  {
    QAbstractButton * checkbox_;
    BandHopMode mode_;
    int frequency_;
    QSpinBox * custom_frequency_;
  };

  Radio::Frequency resolveBandHopFrequency (FrequencyList_v2_101 const& frequencies,
                                            Bands const& bands,
                                            Radio::Frequency requested,
                                            IARURegions::Region region,
                                            Modes::Mode mode)
  {
    auto const target_band = bands.find (requested);
    if (target_band.isEmpty ()) return 0;

    auto const now = QDateTime::currentDateTimeUtc ();
    Radio::Frequency result {0};
    Radio::FrequencyDelta delta {std::numeric_limits<Radio::FrequencyDelta>::max ()};
    for (auto const& candidate : frequencies.frequency_list ())
      {
        if (region != IARURegions::ALL
            && candidate.region_ != IARURegions::ALL
            && candidate.region_ != region) continue;
        if (candidate.mode_ != Modes::ALL && candidate.mode_ != mode) continue;
        if (candidate.start_time_.isValid () && candidate.start_time_ > now) continue;
        if (candidate.end_time_.isValid () && candidate.end_time_ < now) continue;
        if (bands.findListed (candidate.frequency_) != target_band) continue;   // voce 660: sui 70 cm mai la riga di RS-44
        if (candidate.preferred_) return candidate.frequency_;

        Radio::FrequencyDelta const candidate_delta =
          static_cast<Radio::FrequencyDelta> (requested)
          - static_cast<Radio::FrequencyDelta> (candidate.frequency_);
        if (std::abs (candidate_delta) < std::abs (delta))
          {
            delta = candidate_delta;
            result = candidate.frequency_;
          }
      }
    return result;
  }
}

void MainWindow::bandHoppingTimer()
{
    if(ui->pbBandHopping->isChecked()) {
    static int startIndex = 0;
    int nextStartIndex = startIndex +1;
    switch (startIndex){
    case 0:
            startIndex = nextStartIndex;  // band hopping every other minute
            return;
    case 1:
            bandHopping();
            startIndex = 0;
            return;
     }
   }
}

void MainWindow::bandHopping(bool user_requested)
{
  if (!ui->pbBandHopping->isChecked()) return;
  if (m_nbmRxHopOn) return;   // IC8TEM-Claude (10/12, voce 202): cambia banda l'ascolto a rotazione
  bool const schedule_blocked = ui->autoButton->isChecked() || ui->tuneButton->isChecked ();

  static int startIndex = 0;

  BandHopEntry entries[] =
    {
      {ui->cb160m, BandHopMode::FT8, 1840000, nullptr},
      {ui->cb80m, BandHopMode::FT8, 3573000, nullptr},
      {ui->cb60m, BandHopMode::FT8, 5357000, nullptr},
      {ui->cb40m, BandHopMode::FT8, 7074000, nullptr},
      {ui->cb30m, BandHopMode::FT8, 10136000, nullptr},
      {ui->cb20m, BandHopMode::FT8, 14074000, nullptr},
      {ui->cb17m, BandHopMode::FT8, 18100000, nullptr},
      {ui->cb15m, BandHopMode::FT8, 21074000, nullptr},
      {ui->cb12m, BandHopMode::FT8, 24915000, nullptr},
      {ui->cb10m, BandHopMode::FT8, 28074000, nullptr},
      {ui->cb6m, BandHopMode::FT8, 50313000, nullptr},
      {ui->cb4m, BandHopMode::FT8, 70154000, nullptr},
      {ui->cb2m, BandHopMode::FT8, 144174000, nullptr},
      {ui->cb70cm, BandHopMode::FT8, 432174000, nullptr},
      {ui->cb80mFT4, BandHopMode::FT4, 3575000, nullptr},
      {ui->cb40mFT4, BandHopMode::FT4, 7047500, nullptr},
      {ui->cb30mFT4, BandHopMode::FT4, 10140000, nullptr},
      {ui->cb20mFT4, BandHopMode::FT4, 14080000, nullptr},
      {ui->cb17mFT4, BandHopMode::FT4, 18104000, nullptr},
      {ui->cb15mFT4, BandHopMode::FT4, 21140000, nullptr},
      {ui->cb12mFT4, BandHopMode::FT4, 24919000, nullptr},
      {ui->cb10mFT4, BandHopMode::FT4, 28180000, nullptr},
      {ui->cb2mMSK, BandHopMode::MSK144, 144360000, nullptr},
      {ui->cbQRG1, BandHopMode::CustomQRG, 0, ui->sbQRG1},
      {ui->cbQRG2, BandHopMode::CustomQRG, 0, ui->sbQRG2},
      {ui->cbQRG3, BandHopMode::CustomQRG, 0, ui->sbQRG3},
      {ui->cbQRG4, BandHopMode::CustomQRG, 0, ui->sbQRG4},
      {ui->cbQRG5, BandHopMode::CustomQRG, 0, ui->sbQRG5},
      {ui->cbQRG6, BandHopMode::CustomQRG, 0, ui->sbQRG6},
      {ui->cbQRG7, BandHopMode::CustomQRG, 0, ui->sbQRG7},
      {ui->cbQRG8, BandHopMode::CustomQRG, 0, ui->sbQRG8},
    };

  auto const entry_count = sizeof entries / sizeof entries[0];
  std::vector<bool> selected (entry_count);
  for (std::size_t index = 0; index < entry_count; ++index)
    {
      selected[index] = entries[index].checkbox_->isChecked ();
    }

  // Checkboxes are live controls; a user can leave the active set empty while
  // band hopping remains on, so the scan must terminate without recursive wrap.
  auto const hop_index = next_band_hop_index (selected, startIndex);
  if (hop_index < 0)
    {
      startIndex = 0;
      showStatusMessage (tr ("Band hopping has no selected frequencies."));
      return;
    }

  auto const& entry = entries[hop_index];
  auto const frequency = BandHopMode::CustomQRG == entry.mode_
    ? entry.custom_frequency_->value () * 1000
    : entry.frequency_;

  auto const origin = user_requested
    ? FrequencyRequestOrigin::User
    : FrequencyRequestOrigin::Automatic;
  auto const skip_hop = [&] {
    if (!user_requested) startIndex = hop_index + 1;
  };
  if (!nominalFrequencyChangeAllowed (origin))
    {
      skip_hop ();
      return;
    }
  if (schedule_blocked)
    {
      skip_hop ();
      return;
    }
  if (entry.mode_ == BandHopMode::CustomQRG)
    {
      ui->pbBandHopping->setChecked (true);
      requestModeChange ({"FT8", ModeEntry::RetunePolicy::Explicit, frequency, false,
                         origin == FrequencyRequestOrigin::User});
      startIndex = hop_index + 1;
      return;
    }

  Modes::Mode mode {Modes::FT8};
  if (entry.mode_ == BandHopMode::FT4) mode = Modes::FT4;
  if (entry.mode_ == BandHopMode::MSK144) mode = Modes::MSK144;
  auto const requested_frequency = resolveBandHopFrequency (
    *m_config.frequencies (), *m_config.bands (), frequency, m_config.region (), mode);
  if (!requested_frequency)
    {
      skip_hop ();
      return;
    }

  ui->pbBandHopping->setChecked (true);
  requestModeChange ({Modes::name (mode), ModeEntry::RetunePolicy::Explicit, requested_frequency, true,
                     origin == FrequencyRequestOrigin::User});
  startIndex = hop_index + 1;
}

// IC8TEM-Claude (4/12, JTDX-2): bande programmate per FT8, come il «Band scheduler» di JTDX
// ma più semplice: 24 ore UTC -> banda (o nessun cambio). Le voci stanno nel menù
// Accessori > FT8/FT4; la tabella è in QSettings sotto NBM/BandSchedule.
void MainWindow::nbmBandScheduleSetup ()
{
  m_nbmBandSched.load (m_settings);
  QMenu * menu = m_nbmFt8Menu ? m_nbmFt8Menu : ui->menuTools;
  menu->addSeparator ();
  m_nbmBandSchedAct = new QAction {tr ("FT8 band schedule"), this};
  m_nbmBandSchedAct->setObjectName (QStringLiteral ("nbmActBandSched"));
  m_nbmBandSchedAct->setCheckable (true);
  m_nbmBandSchedAct->setChecked (m_nbmBandSched.on);
  m_nbmBandSchedAct->setToolTip (tr ("At the start of each UTC hour moves to the FT8 band chosen for that hour, "
                                     "never while transmitting or in a QSO"));
  connect (m_nbmBandSchedAct, &QAction::toggled, this, [this] (bool on) {
      m_nbmBandSched.on = on;
      m_nbmBandSched.save (m_settings);
      // come JTDX («Activating band scheduler»): all'accensione l'ora in corso si applica al prossimo minuto
      m_nbmBandSchedDoneHour = -1;
      m_nbmBandSchedWarnHour = -1;
      LOG_INFO ("PROGRAMMA BANDE: " << (on ? "attivato" : "disattivato"));
    });
  menu->addAction (m_nbmBandSchedAct);
  auto * opts = new QAction {tr ("FT8 band schedule…"), this};
  opts->setObjectName (QStringLiteral ("nbmActBandSchedTable"));
  connect (opts, &QAction::triggered, this, [this] {
      // bande FT8 della mia regione, nell'ordine della tabella delle bande (dalla più bassa)
      auto const ft8 = m_config.frequencies ()->all_bands (m_config.region (), Modes::FT8);
      QStringList bands;
      for (auto const& b : *m_config.bands ()) if (ft8.contains (b)) bands << b;
      auto * d = new nbm::BandScheduleDialog {&m_nbmBandSched, bands, this};
      d->setAttribute (Qt::WA_DeleteOnClose);
      // IC8TEM-Claude (4/12, JTDX-2): modale, così l'interruttore del menu non può cambiare
      // a finestra aperta (con OK la casella letta all'apertura lo riscriverebbe)
      d->setModal (true);
      connect (d, &nbm::BandScheduleDialog::changed, this, [this] {
          m_nbmBandSched.save (m_settings);
          m_nbmBandSchedDoneHour = -1;   // tabella cambiata: rivaluto l'ora in corso
          m_nbmBandSchedWarnHour = -1;
          if (m_nbmBandSchedAct && m_nbmBandSchedAct->isChecked () != m_nbmBandSched.on)
            m_nbmBandSchedAct->setChecked (m_nbmBandSched.on);   // il toggled scrive anche il log
          else
            LOG_INFO ("PROGRAMMA BANDE: tabella aggiornata");
        });
      d->show ();
    });
  menu->addAction (opts);
}

void MainWindow::nbmBandScheduleTick ()
{
  auto const nowMs = QDateTime::currentMSecsSinceEpoch ();
  // memorizzo quando ho visto l'ultima volta TX abilitato/in corso: serve a capire se un
  // QSO lasciato a metà (stato di sequenza non a CQ) è davvero ancora in corso
  // IC8TEM-Claude (4/12, JTDX-2): anche un QSO appena impostato (doppio clic: stato e
  // nominativo DX cambiati) senza Enable TX conta come attività. Lo seguo anche a programma
  // spento, così all'accensione lo stato vecchio non sembra un cambio
  // IC8TEM-Claude (4/12, prove simulate): la logica sta ora in funzioni pure di
  // NbmBandSchedule.hpp (stesso comportamento), provate in test_nbm_band_schedule_sim
  nbm::bandScheduleNoteActivity (m_nbmBandSchedBusyMs, m_nbmBandSchedLastQso, nowMs,
                                 m_transmitting || m_auto || ui->autoButton->isChecked () || ui->tuneButton->isChecked (),
                                 m_QSOProgress, ui->dxCallEntry->text ());
  if (!m_nbmBandSched.on || m_mode != "FT8") return;
  if (m_nbmRxHopOn) return;   // IC8TEM-Claude (10/12, voce 202): cambia banda l'ascolto a rotazione

  // IC8TEM-Claude (4/12, JTDX-2): il minuteTimer gira libero e può scattare fino a ~1 s prima
  // del minuto; se sono in anticipo aspetto il confine (WaitBoundary), così leggo l'ora nuova
  // e il cambio cade sul bordo del periodo e non un minuto dopo
  auto const step = nbm::bandScheduleStep (m_nbmBandSched, true, nowMs, m_nbmBandSchedDoneHour,
                                           m_config.bands ()->find (m_operatingFrequency.rx ()));
  switch (step.kind)
    {
    case nbm::BandScheduleStep::WaitBoundary:
      QTimer::singleShot (step.retryInMs, this, &MainWindow::nbmBandScheduleTick);
      return;
    case nbm::BandScheduleStep::Settled:
      m_nbmBandSchedDoneHour = step.hour;   // nessun cambio previsto, o sono già sulla banda giusta
      return;
    case nbm::BandScheduleStep::Off:
    case nbm::BandScheduleStep::AlreadyDone:
      return;
    case nbm::BandScheduleStep::Pending:
      break;
    }
  int const h = step.hour;
  auto const target = step.target;
  auto const hh = QString {"%1"}.arg (h, 2, 10, QChar {'0'});

  // blocchi: mai in TX, in sintonia, con TX abilitato, durante un QSO o con Multi Answer / Hunt attivi
  // IC8TEM-Claude (4/12, JTDX-2): a Monitor spento o con la radio lasciata all'operatore
  // (modo cambiato dal pannello) la manopola non si tocca, come negli altri cambi automatici
  nbm::BandScheduleBlockers blk;
  blk.monitoring = nbmMonitorForRig ();   // voce 572: acceso senza radio = nessun comando
  blk.radioModeYielded = m_config.radio_mode_yielded ();
  blk.transmitting = m_transmitting;
  blk.tune = ui->tuneButton->isChecked ();
  blk.txEnabled = m_auto || ui->autoButton->isChecked ();
  blk.qsoOpen = nbm::bandScheduleQsoOpen (m_QSOProgress, nowMs, m_nbmBandSchedBusyMs);
  blk.multiAnswerInQso = m_nbmMaOn && !m_nbmMaTarget.isEmpty ();
  blk.huntActive = !m_nbmHuntTarget.isEmpty ();
  blk.bandHopping = ui->pbBandHopping->isChecked ();
  blk.recoveryRequired = m_operatingFrequency.recoveryRequired ();
  blk.changeAllowed = nominalFrequencyChangeAllowed (FrequencyRequestOrigin::Automatic);
  char const * why = nbm::bandScheduleBlockReason (blk);
  if (why)
    {
      // riprovo al prossimo minuto (resta nella stessa ora); nel log una riga sola per ora
      if (m_nbmBandSchedWarnHour != h)
        {
          m_nbmBandSchedWarnHour = h;
          LOG_INFO ("PROGRAMMA BANDE: ore " << hh.toStdString () << " UTC -> " << target.toStdString ()
                    << " rinviato (" << why << ")");
          showStatusMessage (tr ("Band schedule: change to %1 postponed (TX or QSO in progress)").arg (target));
        }
      return;
    }

  auto const row = m_config.frequencies ()->best_working_frequency (target);
  Frequency f {0};
  if (row < 0 || !workingFrequencyAt (row, f))
    {
      LOG_INFO ("PROGRAMMA BANDE: ore " << hh.toStdString () << " UTC, nessuna frequenza FT8 per " << target.toStdString ());
      m_nbmBandSchedDoneHour = h;
      return;
    }
  auto const dial = listSelectionDial (f);
  // con origine Automatic requestBandChange non controlla le gamme dichiarate dalla radio:
  // lo faccio qui, così una banda che la radio non ha (es. VHF) non viene mai inviata via CAT
  if (!m_config.rig_ranges_pending () && m_config.rig_cannot_tune (dial))
    {
      LOG_INFO ("PROGRAMMA BANDE: ore " << hh.toStdString () << " UTC, la radio non accetta " << dial
                << " Hz (" << target.toStdString () << "), nessun cambio");
      m_nbmBandSchedDoneHour = h;
      return;
    }
  bool ok;
  {
    QSignalBlocker const blocker {ui->bandComboBox};   // niente secondo requestBandChange dal combo
    ui->bandComboBox->setCurrentIndex (row);
    ok = requestBandChange (dial, FrequencyRequestOrigin::Automatic);
  }
  if (ok)
    {
      LOG_INFO ("PROGRAMMA BANDE: ore " << hh.toStdString () << " UTC, cambio banda a " << target.toStdString ()
                << " (" << dial << " Hz)");
      showStatusMessage (tr ("Band schedule: switched to %1").arg (target));
    }
  else
    {
      LOG_INFO ("PROGRAMMA BANDE: ore " << hh.toStdString () << " UTC, cambio a " << target.toStdString ()
                << " rifiutato, nessun nuovo tentativo in quest'ora");
    }
  m_nbmBandSchedDoneHour = h;
}
