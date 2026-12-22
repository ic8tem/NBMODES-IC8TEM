#ifndef EMULATE_SPLIT_TRANSCEIVER_HPP__
#define EMULATE_SPLIT_TRANSCEIVER_HPP__

#include <memory>

#include <QElapsedTimer>

#include "Transceiver.hpp"

//
// Emulate Split Transceiver
//
// Helper decorator class that encapsulates  the emulation of split TX
// operation.
//
// Responsibilities
//
//  Delegates  all  but setting  of  other  (split) frequency  to  the
//  wrapped Transceiver instance. Also routes failure signals from the
//  wrapped Transceiver instance to this instances failure signal.
//
//  Intercepts status  updates from  the wrapped  Transceiver instance
//  and re-signals it with the emulated status.
//
//  Generates a status update signal if the other (split) frequency is
//  changed, this is necessary  since the wrapped transceiver instance
//  never receives other frequency changes.
//
class EmulateSplitTransceiver final
  : public Transceiver
{
  Q_OBJECT

public:
  // takes ownership of wrapped Transceiver
  explicit EmulateSplitTransceiver (logger_type *,
                                    std::unique_ptr<Transceiver> wrapped,
                                    QObject * parent = nullptr);

  // IC8TEM-Claude (22/12, voce 660, IC8TEM): CAT nativo, che non fa lo split sulla radio. only_satellite (split «Nessuno»):
  // il Fake It serve solo con una banda satellite, per il resto passa tutto com'e'. duplex (split non «Fake It»): le Icom da
  // satellite trasmettono sul Sub senza spostare la ricezione (Transceiver::satellite_duplex)
  void native_split (bool only_satellite, bool duplex) {direct_ = only_satellite_ = only_satellite; duplex_ = duplex;}

  void set (TransceiverState const&,
            unsigned sequence_number) noexcept override;

  // forward everything else to wrapped Transceiver
  // v360 (seconda revisione, difetti 5 e 6): fermare o riaprire la radio disarma il ripristino del Fake It, cosi' un
  // restore_rx gia' in coda non riapre la porta CAT
  void start (unsigned sequence_number) noexcept override {restore_armed_ = false; wrapped_->start (sequence_number);}
  void stop () noexcept override {restore_armed_ = false; wrapped_->stop ();}
  void receive_discontinuity (JttyReceiveReason reason) override
  { wrapped_->receive_discontinuity (reason); }
  void receive_stop_reason (JttyReceiveReason reason) override
  { wrapped_->receive_stop_reason (reason); }
  void set_agc_off () override { wrapped_->set_agc_off (); }
  void rx_gain_step (int step_db) override { wrapped_->rx_gain_step (step_db); }   // voce 91
  void rx_gain_band (QString const& band) override { wrapped_->rx_gain_band (band); }   // voce 256
  void rx_gain_restore () override { wrapped_->rx_gain_restore (); }
  void query_rf_power () override { wrapped_->query_rf_power (); }
  void set_rf_power (int percent) override { wrapped_->set_rf_power (percent); }
  void power_off () override { restore_armed_ = false; wrapped_->power_off (); }   // voce 413
  // voce 494: PTT tolto dal cane da guardia; la frequenza RX si rimette al prossimo set della finestra (PTT spento)
  void release_ptt () noexcept override { wrapped_->release_ptt (); }
  void requestContinuousReceiveDrain (quint64 requestId) override
  { wrapped_->requestContinuousReceiveDrain (requestId); }

private:
  void handle_update (TransceiverState const&, unsigned seqeunce_number);
  void handle_frequency_result (RigFrequency::Result const&);
  void handle_frequency_observation (RigFrequency::Evidence const&);
  void handle_mode_status (ModeStatus const&, unsigned sequence_number);
  void check_rx_restored (Frequency read_back);
  void restore_rx ();
  void queue_restore ();

  std::unique_ptr<Transceiver> wrapped_;
  Frequency rx_frequency_;        // requested Rx frequency
  Frequency tx_frequency_;        // requested Tx frequency
  bool split_; // requested split state
  bool tx_requested_ = false;
  // IC8TEM-Claude (10/12, voce 120): dall'inizio di una TX finche' la manopola non si muove: una lettura
  // uguale alla frequenza di TX e' l'eco della TX (anche in ritardo), non una QSY dell'operatore
  bool tx_echo_window_ = false;
  Frequency frequency_resolution_ = 1;
  RigFrequency::Request emulated_tx_;
  RigFrequency::Request logical_rx_;
  RigFrequency::Request logical_tx_;
  RigFrequency::Request physical_request_;
  RigFrequency::Path physical_path_ = RigFrequency::Path::Rx;
  // IC8TEM-Claude (12/12, IC8TEM: «se è attivo fake it ... se non torna indietro la frequenza che si è spostata,
  // rimetti tu a posto la frequenza. magari ... c'è rientro di radiofrequenza e quindi saltano i pacchetti di
  // controllo CAT»): dopo la fine della TX si controlla che la radio sia davvero tornata sulla frequenza RX
  logger_type * log_ = nullptr;
  bool in_wrapped_set_ = false;   // aggiornamenti emessi dentro wrapped_->set: eco del comando, non lettura della radio
  bool restore_armed_ = false;
  bool restore_queued_ = false;
  bool restore_after_set_ = false;   // v360 (difetto 8): restore_rx arrivato dentro un set, si rifa' all'uscita
  bool rig_ptt_ = false;             // v360 (difetto 3): PTT letto dalla radio (ultimo update fuori dai set)
  Frequency tx_readback_ = 0;        // v360 (difetto 3): lettura sulla TX, in attesa dell'update col PTT letto
  int restore_tries_ = 0;
  QElapsedTimer restore_clock_;
  TransceiverState last_rx_state_;
  unsigned last_rx_sequence_ = 0;
  // IC8TEM-Claude (22/12, voce 660, IC8TEM): RS-44 inverte la banda laterale, quindi col Fake It cambia anche il modo:
  // in TX quello di trasmissione, alla fine quello di ricezione
  bool two_modes () const {return satellite_ && split_ && UNK != tx_mode_;}
  MODE rx_mode () const {return UNK != asked_rx_mode_ ? asked_rx_mode_ : read_rx_mode_;}
  // il modo letto e' quello di trasmissione, anche come lo legge una radio senza modi dati
  bool is_tx_mode (MODE m) const {return UNK != m && (m == tx_mode_ || m == without_data (tx_mode_));}
  bool only_satellite_ = false;
  bool duplex_ = false;
  bool direct_ = false;              // comandi e segnali passano com'e'
  bool leaving_direct_ = false;      // la radio avvolta non ha ancora tolto il suo split
  bool satellite_ = false;
  bool tx_mode_sent_ = false;        // la radio e' nel modo di trasmissione: alla fine della TX va rimesso
  MODE tx_mode_ = UNK;
  MODE asked_rx_mode_ = UNK;         // modo di ricezione chiesto dal programma; se non lo chiede, quello letto
  MODE read_rx_mode_ = UNK;

public:
  static constexpr int restore_max_tries = 3;
  static constexpr qint64 restore_window_ms = 15000;
};

#endif
