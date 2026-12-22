#include "EmulateSplitTransceiver.hpp"

#include <utility>

#include <QMetaObject>

#include "Logger.hpp"

#include "moc_EmulateSplitTransceiver.cpp"

EmulateSplitTransceiver::EmulateSplitTransceiver (logger_type * logger,
                                                  std::unique_ptr<Transceiver> wrapped,
                                                  QObject * parent)
  : Transceiver {logger, parent}
  , wrapped_ {std::move (wrapped)}
  , rx_frequency_ {0}
  , tx_frequency_ {0}
  , split_ {false}
  , log_ {logger}   // IC8TEM-Claude (12/12): nell'ordine dei membri (-Werror=reorder nella build dei test)
{
  // Connect update signal of wrapped Transceiver object instance to ours.
  connect (wrapped_.get (), &Transceiver::update, this, &EmulateSplitTransceiver::handle_update);
  connect (wrapped_.get (), &Transceiver::frequency_result,
           this, &EmulateSplitTransceiver::handle_frequency_result);
  connect (wrapped_.get (), &Transceiver::frequency_observation,
           this, &EmulateSplitTransceiver::handle_frequency_observation);
  connect (wrapped_.get (), &Transceiver::mode_status, this, &EmulateSplitTransceiver::handle_mode_status);   // voce 660

  // Connect other signals of wrapped Transceiver object to our
  // parent matching signals.
  connect (wrapped_.get (), &Transceiver::resolution, this, [this] (int code) {
    frequency_resolution_ = RigFrequency::resolution_hz (code);
    Q_EMIT resolution (code);
  });
  connect (wrapped_.get (), &Transceiver::tciframeswritten, this, &Transceiver::tciframeswritten);
  connect (wrapped_.get (), &Transceiver::receiveAudio, this, &Transceiver::receiveAudio);
  connect (wrapped_.get (), &Transceiver::continuousAudioAvailable,
           this, &Transceiver::continuousAudioAvailable);
  connect (wrapped_.get (), &Transceiver::continuousReceptionStopped,
           this, &Transceiver::continuousReceptionStopped);
  connect (wrapped_.get (), &Transceiver::continuousReceiveDrained,
           this, &Transceiver::continuousReceiveDrained);
  connect (wrapped_.get (), &Transceiver::tci_mod_active, this, &Transceiver::tci_mod_active);
  connect (wrapped_.get (), &Transceiver::txSourceCommitted, this, &Transceiver::txSourceCommitted);
  connect (wrapped_.get (), &Transceiver::rawTxPlayoutSnapshot, this, &Transceiver::rawTxPlayoutSnapshot);
  connect (wrapped_.get (), &Transceiver::finished, this, &Transceiver::finished);
  // v360 (difetto 6): un guasto della radio avvolta disarma il ripristino del Fake It prima di essere passato su
  connect (wrapped_.get (), &Transceiver::failure, this, [this] (QString const& reason) {
    restore_armed_ = false;
    Q_EMIT failure (reason);
  });
  connect (wrapped_.get (), &Transceiver::rf_power_level, this, &Transceiver::rf_power_level);
  connect (wrapped_.get (), &Transceiver::link_state_changed, this, &Transceiver::link_state_changed);   // voce 485
  connect (wrapped_.get (), &Transceiver::foreign_tx, this, &Transceiver::foreign_tx);   // voce 509
}

void EmulateSplitTransceiver::set (TransceiverState const& s, unsigned sequence_number) noexcept
{
#if WSJT_TRACE_CAT
  qDebug () << "EmulateSplitTransceiver::set: state:" << s << "#:" << sequence_number;
#endif
  // voce 660
  bool const direct = (only_satellite_ && !(s.satellite () && s.split ()))
    || (duplex_ && s.satellite () && s.split () && s.duplex () && wrapped_->satellite_duplex ());
  if (direct != direct_)
    {
      direct_ = direct;
      leaving_direct_ = !direct;
      tx_requested_ = tx_echo_window_ = restore_armed_ = tx_mode_sent_ = false;
      emulated_tx_ = logical_rx_ = logical_tx_ = physical_request_ = RigFrequency::Request {};
      physical_path_ = RigFrequency::Path::Rx;
    }
  if (direct_)
    {
      split_ = false;
      wrapped_->set (s, sequence_number);
      return;
    }
  if (satellite_ != s.satellite () || !s.satellite ()) asked_rx_mode_ = UNK;
  satellite_ = s.satellite ();
  tx_mode_ = satellite_ ? s.tx_mode () : UNK;
  if (satellite_ && UNK != s.mode ()) asked_rx_mode_ = s.mode ();

  bool const was_tx = tx_requested_;
  // save for use in updates
  rx_frequency_ = s.frequency ();
  tx_frequency_ = s.tx_frequency ();
  split_ = s.split ();
  tx_requested_ = s.ptt () && split_;
  if (tx_requested_) tx_echo_window_ = true;          // voce 120: eco della TX possibile da qui
  else if (!split_) tx_echo_window_ = false;

  TransceiverState emulated_state {s};
  auto const rx = s.frequency_request (RigFrequency::Path::Rx);
  auto const tx = s.frequency_request (RigFrequency::Path::Tx);
  if (rx) logical_rx_ = rx;
  else if (logical_rx_.target != s.frequency ()) logical_rx_ = {};
  if (tx) logical_tx_ = tx;
  else if (logical_tx_.target != s.tx_frequency ()) logical_tx_ = {};
  emulated_state.frequency_request (RigFrequency::Path::Rx, logical_rx_);
  if (tx_requested_)
    {
      emulated_state.frequency (s.tx_frequency ());
      emulated_state.frequency_request (RigFrequency::Path::Rx, logical_tx_);
      if (rx)
        Q_EMIT frequency_result ({rx, RigFrequency::Outcome::Deferred,
                                 RigFrequency::Basis::Retained, 0});
    }
  else if (tx && !RigFrequency::same_operation (tx, emulated_tx_))
    {
      emulated_tx_ = tx;
      Q_EMIT frequency_result ({tx, RigFrequency::Outcome::Established,
                               RigFrequency::Basis::Emulated, tx.target});
    }
  emulated_state.frequency_request (RigFrequency::Path::Tx, {});
  physical_request_ = emulated_state.frequency_request (RigFrequency::Path::Rx);
  emulated_state.split (false);
  emulated_state.tx_frequency (0);
  emulated_state.duplex (false);   // voce 660: la radio si sposta, niente modalita' satellite
  if (two_modes ())
    {
      if (tx_requested_)
        {
          emulated_state.mode (tx_mode_);
          tx_mode_sent_ = true;
        }
      else if (std::exchange (tx_mode_sent_, false) && UNK == s.mode ())
        emulated_state.mode (rx_mode ());   // fine TX: col PTT spento la finestra non manda il modo
    }
  else tx_mode_sent_ = false;
  // IC8TEM-Claude (12/12, fine TX col Fake It): si ricorda lo stato di ricezione da rimandare se la radio resta
  // sulla frequenza di TX (comando CAT perso, per esempio per il rientro di RF). Si arma solo quando la TX ha
  // spostato davvero la radio (TX diversa dalla RX); una nuova TX o il passaggio a simplex lo disarmano
  if (tx_requested_ || !split_)
    restore_armed_ = false;
  else
    {
      last_rx_state_ = emulated_state;
      if (two_modes ()) last_rx_state_.mode (rx_mode ());   // voce 660: restore_rx rimette anche il modo
      last_rx_sequence_ = sequence_number;
      if (was_tx && tx_frequency_ && rx_frequency_ && tx_frequency_ != rx_frequency_)
        {
          restore_armed_ = true;
          restore_tries_ = 0;
          tx_readback_ = 0;
          restore_clock_.start ();
        }
    }
  // revisione: salvato e rimesso, perche' il TCI puo' far girare un ciclo di eventi annidato dentro set
  auto const was_in_set = std::exchange (in_wrapped_set_, true);
  wrapped_->set (emulated_state, sequence_number);
  in_wrapped_set_ = was_in_set;
  if (!in_wrapped_set_ && restore_after_set_)
    {
      restore_after_set_ = false;
      QMetaObject::invokeMethod (this, [this] {restore_rx ();}, Qt::QueuedConnection);
    }
}

// IC8TEM-Claude (12/12, revisione avversaria): si guardano solo le letture vere della radio (base Readback, fuori dal
// comando appena mandato e senza un'operazione di frequenza in attesa). Un update del trasmettitore avvolto puo'
// portare la frequenza voluta scritta in anticipo da do_frequency (Hamlib, nativo, Icom LAN) e disarmava il controllo;
// una richiesta RX in attesa la segue gia' TransceiverBase (rinvio del comando, poi rifiuto): una regola sola
void EmulateSplitTransceiver::check_rx_restored (Frequency f)
{
  if (!restore_armed_ || in_wrapped_set_) return;
  if (tx_requested_ || !split_ || restore_clock_.elapsed () > restore_window_ms)
    {
      restore_armed_ = false;
      return;
    }
  if (!f) return;
  // tornata sulla RX, oppure mossa dall'operatore su un'altra frequenza: niente da rimettere
  if (!RigFrequency::within_resolution (f, tx_frequency_, frequency_resolution_)
      || RigFrequency::within_resolution (f, rx_frequency_, frequency_resolution_))
    {
      restore_armed_ = false;
      return;
    }
  // v360 (seconda revisione, difetto 3, e terza revisione): qui non si decide ancora. PollingTransceiver legge la
  // frequenza prima del PTT e dopo un set trattiene gli update fino a 3 letture: il PTT letto arriva solo con l'update
  // vero della lettura (handle_update, fuori dai set). Se quell'update dice PTT acceso (PTT-off perso, MOX o TUNE dal
  // pannello) non si manda niente alla radio
  tx_readback_ = f;
}

void EmulateSplitTransceiver::queue_restore ()
{
  auto const f = std::exchange (tx_readback_, 0);
  if (restore_tries_ >= restore_max_tries)
    {
      restore_armed_ = false;
      if (log_)
        LOG_LOG_LOCATION (*log_, warning, "FAKE IT: la radio resta sulla frequenza di TX " << f << " Hz dopo "
                          << restore_max_tries << " tentativi di rimetterla in RX (" << rx_frequency_ << " Hz): lascio stare");
      return;
    }
  // rimandato al giro dopo del ciclo di eventi: qui si e' dentro l'emissione del trasmettitore avvolto (lettura)
  if (restore_queued_) return;
  restore_queued_ = true;
  ++restore_tries_;
  if (log_)
    LOG_LOG_LOCATION (*log_, warning, "FAKE IT: dopo la TX la radio e' rimasta sulla frequenza di TX " << f
                      << " Hz invece di tornare in RX (" << rx_frequency_ << " Hz), forse un comando CAT perso"
                      " (rientro di RF?): la rimetto in RX, tentativo " << restore_tries_ << "/" << restore_max_tries);
  QMetaObject::invokeMethod (this, [this] {restore_rx ();}, Qt::QueuedConnection);
}

void EmulateSplitTransceiver::restore_rx ()
{
  restore_queued_ = false;
  // v360 (difetto 3): mai un comando di frequenza a una radio che risulta in trasmissione (PTT-off perso, MOX/TUNE
  // dal pannello): con Hamlib la frequenza si legge prima del PTT, quindi si guarda di nuovo qui
  if (rig_ptt_) restore_armed_ = false;
  if (!restore_armed_ || tx_requested_ || !split_) return;
  if (in_wrapped_set_)   // v360 (difetto 8): dentro un set (ciclo annidato del TCI) si rifa' all'uscita, una volta sola
    {
      restore_queued_ = true;
      restore_after_set_ = true;
      return;
    }
  // senza richieste di frequenza: il trasmettitore avvolto confronta la RX voluta con l'ultima lettura (la TX) e
  // rimanda il comando; una richiesta gia' chiusa (anche fallita) verrebbe invece solo ripetuta come esito
  auto s = last_rx_state_;
  s.frequency_request (RigFrequency::Path::Rx, {});
  s.frequency_request (RigFrequency::Path::Tx, {});
  in_wrapped_set_ = true;
  wrapped_->set (s, last_rx_sequence_);
  in_wrapped_set_ = false;
}

// IC8TEM-Claude (22/12, voce 660, IC8TEM): dopo una TX sul satellite la radio legge ancora il modo di trasmissione (LSB invece
// di USB): e' un comando CAT perso, non una scelta dell'operatore. Si rimette come la frequenza (stessi tentativi) e non si
// passa su: per RadioModePolicy sarebbe un modo cambiato a mano, e la TX dopo non partirebbe
void EmulateSplitTransceiver::handle_mode_status (ModeStatus const& status, unsigned sequence_number)
{
  if (!direct_ && two_modes () && !tx_requested_ && ModeStatusKind::Observed == status.kind
      && is_tx_mode (status.mode) && UNK != rx_mode () && status.mode != rx_mode ()
      && restore_clock_.isValid () && restore_clock_.elapsed () <= restore_window_ms && restore_tries_ < restore_max_tries)
    {
      if (!restore_queued_)
        {
          restore_queued_ = restore_armed_ = true;
          ++restore_tries_;
          if (log_)
            LOG_LOG_LOCATION (*log_, warning, "FAKE IT: dopo la TX la radio e' rimasta nel modo di trasmissione, lo rimetto in "
                              "ricezione, tentativo " << restore_tries_ << "/" << restore_max_tries);
          QMetaObject::invokeMethod (this, [this] {restore_rx ();}, Qt::QueuedConnection);
        }
      return;
    }
  Q_EMIT mode_status (status, sequence_number);
}

void EmulateSplitTransceiver::handle_frequency_result (RigFrequency::Result const& result)
{
  if (direct_)   // voce 660
    {
      Q_EMIT frequency_result (result);
      return;
    }
  if (result.outcome == RigFrequency::Outcome::Established
      && result.basis != RigFrequency::Basis::Emulated
      && RigFrequency::same_operation (result.request, physical_request_))
    physical_path_ = result.request.path;
  Q_EMIT frequency_result (result);
}

void EmulateSplitTransceiver::handle_frequency_observation (RigFrequency::Evidence const& report)
{
  if (direct_)   // voce 660
    {
      Q_EMIT frequency_observation (report);
      return;
    }
  if (report.path == RigFrequency::Path::Rx && report.basis == RigFrequency::Basis::Readback && !report.operation)
    check_rx_restored (report.value);
  // IC8TEM-Claude (16/12, IC8TEM: "il programma va in trasmissione su sub-banda cw e non in su vfo giusto della
  // ricezione", IZ1DNQ log 19:01:30, HRD 6.10): la radio avvolta lavora in simplex, quindi una sua lettura sul percorso
  // TX senza comando (il VFO B, per IZ1DNQ 14,020 MHz rimasto dal CW) non e' la frequenza di trasmissione: col Fake It
  // la TX la decide il programma (come in handle_update, che riporta sempre tx_frequency_). Prima la lettura passava e
  // diventava la TX in cache: tutte le trasmissioni uscivano su 14,020, anche ascoltando sui 30 m
  if (report.path == RigFrequency::Path::Tx && !report.operation) return;
  auto logical = report;
  if (!logical.operation && logical.path == RigFrequency::Path::Rx)
    {
      auto const matches_rx = RigFrequency::within_resolution (
        report.value, rx_frequency_, frequency_resolution_);
      // A manual QSY can discard the logical RX request. Its legacy restore
      // then has no result, so wait for RX evidence before changing paths.
      if (!tx_requested_ && !physical_request_ && rx_frequency_ && matches_rx
          && report.basis != RigFrequency::Basis::Retained)
        physical_path_ = RigFrequency::Path::Rx;
      logical.path = physical_path_;
      // IC8TEM-Claude (10/12, voce 120): con Fake It l'SDR (TCI) puo' rimandare la frequenza di TX anche
      // all'inizio della TX o in ritardo, dopo che la RX e' gia' stata rimessa. Quell'eco e' la frequenza
      // di trasmissione, non una nuova frequenza RX: si riporta sul percorso TX, come fa handle_update.
      // Solo dall'inizio della TX finche' la manopola non si muove: se in ricezione l'operatore gira la
      // manopola (un'altra frequenza) e poi arriva proprio sulla frequenza di TX, quella e' una QSY sul
      // percorso RX (prova test_emulate_split_transceiver::manualQsyAcrossTransmitCycle).
      if (split_ && tx_frequency_ && !matches_rx)
        {
          bool const tx_echo = RigFrequency::within_resolution (report.value, tx_frequency_, frequency_resolution_);
          if (tx_echo && tx_echo_window_) logical.path = RigFrequency::Path::Tx;
          else if (!tx_echo && !tx_requested_) tx_echo_window_ = false;
        }
    }
  Q_EMIT frequency_observation (logical);
}

void EmulateSplitTransceiver::handle_update (TransceiverState const& state,
                                             unsigned sequence_number)
{
  if (direct_)   // voce 660
    {
      Q_EMIT update (state, sequence_number);
      return;
    }
  // v360 (difetto 3): solo gli update delle letture (fuori dai set) dicono il PTT vero; quelli emessi dentro un set
  // portano il PTT scritto in anticipo da do_ptt, anche se il comando si e' perso
  if (!in_wrapped_set_)
    {
      rig_ptt_ = state.ptt ();
      if (!rig_ptt_ && !tx_requested_ && UNK != state.mode () && !is_tx_mode (state.mode ())) read_rx_mode_ = state.mode ();   // voce 660
      if (restore_armed_ && tx_readback_)
        {
          if (rig_ptt_ || tx_requested_ || !split_ || restore_clock_.elapsed () > restore_window_ms)
            {
              restore_armed_ = false;
              tx_readback_ = 0;
              if (rig_ptt_ && log_)
                LOG_LOG_LOCATION (*log_, warning, "FAKE IT: dopo la TX la radio risulta ancora in trasmissione"
                                  " sulla frequenza di TX: nessun comando di frequenza");
            }
          else
            queue_restore ();
        }
    }
#if WSJT_TRACE_CAT
  qDebug () << "EmulateSplitTransceiver::handle_update: from wrapped:" << state;
#endif

  if (!state.split ()) leaving_direct_ = false;
  if (state.split () && !leaving_direct_)
    {
      Q_EMIT failure (tr ("Emulated split mode requires rig to be in simplex mode"));
    }
  else
    {
      TransceiverState new_state {state};
      // Fake split QSYs the rig to the TX dial before the PTT echo may
      // arrive. Keep that transient from being adopted as the RX dial.
      if (state.ptt () || (split_ && tx_frequency_
                           && state.frequency () == tx_frequency_
                           && state.frequency () != rx_frequency_))
        {
          new_state.frequency (rx_frequency_);
        }

      // These are always what was requested in prior set state operation
      new_state.tx_frequency (tx_frequency_);
      new_state.split (split_);
      // voce 660: per il programma il modo e' quello di ricezione, anche mentre la radio trasmette nell'altro
      if (two_modes () && UNK != rx_mode () && is_tx_mode (state.mode ())) new_state.mode (rx_mode ());

#if WSJT_TRACE_CAT
      qDebug () << "EmulateSplitTransceiver::handle_update: signalling:" << state;
#endif

      // signal emulated state
      Q_EMIT update (new_state, sequence_number);
    }
}
