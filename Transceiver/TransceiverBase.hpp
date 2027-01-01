#ifndef TRANSCEIVER_BASE_HPP__
#define TRANSCEIVER_BASE_HPP__

#include <stdexcept>
#include <functional>
#include <memory>
#include <optional>

#include <QByteArray>
#include <QString>
#include <QElapsedTimer>

#include "Logger.hpp"
#include "Transceiver.hpp"
#include "Transceiver/NbmPttGuardPlan.hpp"

class QTimer;

//
// Base Transceiver Implementation
//
//  Behaviour common to all Transceiver implementations.
//
// Collaborations
//
//  Implements the Transceiver abstract  interface as template methods
//  and provides  a new abstract interface  with similar functionality
//  (do_XXXXX operations). Provides and  calls abstract interface that
//  gets  called post  the above  operations (do_post_XXXXX)  to allow
//  caching implementation etc.
//
//  A  key factor  is  to  catch all  exceptions  thrown by  sub-class
//  implementations where  the template method  is a Qt slot  which is
//  therefore  likely  to  be  called   by  Qt  which  doesn't  handle
//  exceptions. Any exceptions are converted to Transceiver::failure()
//  signals.
//
//  Sub-classes update the stored state via a protected interface.
//
// Responsibilities:
//
//  Wrap incoming  Transceiver messages catching all  exceptions in Qt
//  slot driven  messages and converting  them to Qt signals.  This is
//  done because exceptions  make concrete Transceiver implementations
//  simpler  to   write,  but  exceptions  cannot   cross  signal/slot
//  boundaries  (especially across  threads).  This  also removes  any
//  requirement for the client code to handle exceptions.
//
//  Maintain the  state of the  concrete Transceiver instance  that is
//  passed back via  the Transceiver::update(TransceiverState) signal,
//  it   is  still   the   responsibility   of  concrete   Transceiver
//  implementations to emit  the state_change signal when  they have a
//  status update.
//
//  Maintain    a   go/no-go    status   for    concrete   Transceiver
//  implementations  ensuring only  a valid  sequence of  messages are
//  passed. A concrete Transceiver instance  must be started before it
//  can receive  messages, any exception thrown  takes the Transceiver
//  offline.
//
//  Implements methods  that concrete Transceiver  implementations use
//  to update the Transceiver state.  These do not signal state change
//  to  clients  as  this  is   the  responsibility  of  the  concrete
//  Transceiver implementation, thus allowing multiple state component
//  updates to be signalled together if required.
//
class TransceiverBase
  : public Transceiver
{
  Q_OBJECT;

protected:
  static constexpr unsigned polls_to_stabilize = 3;
  // IC8TEM-Claude (12/12): volte in piu' che si rimanda una frequenza non confermata dalle letture prima di darla
  // per rifiutata (frequency_poll_complete)
  static constexpr unsigned frequency_resends = 2;
  // IC8TEM-Claude (19/12, voce 538, DK5EW): attese in piu' (di polls_to_stabilize letture ciascuna) per una frequenza
  // non confermata quando la TX e' gia' finita (PTT spento chiesto) ma la radio legge ancora il PTT acceso
  // (frequency_poll_complete). A ogni attesa si ripete il PTT spento, mai un comando di frequenza
  static constexpr unsigned frequency_ptt_tail_waits = 2;
  // IC8TEM-Claude (22/12, voce 660, IC8TEM): volte che si riprova un cambio di satellite rifiutato dalla radio
  static constexpr unsigned satellite_retries = 5;
  TransceiverBase (logger_type * logger, QObject * parent)
    : Transceiver {logger, parent}
    , last_sequence_number_ {0}
  {}

public:
  //
  // Implement the Transceiver abstract interface.
  //
  void start (unsigned sequence_number) noexcept override final;
  void set (TransceiverState const&,
            unsigned sequence_number) noexcept override final;
  void stop () noexcept override final;
  void release_ptt () noexcept override final;   // voce 494

  //
  // Query operations
  //
  TransceiverState const& state () const {return actual_;}

  // IC8TEM-Claude (22/12, voce 660, IC8TEM): nome e porta della radio, li da' la fabbrica. Quello che il programma ha
  // cambiato per il satellite resta in memoria con questo nome: se la radio si scollega prima di rimetterlo a posto, lo fa
  // la prossima apertura della stessa radio
  void satellite_key (QString const&);

  // IC8TEM-Claude (1/1/2027, voce 926): chiave della radio per il guardiano del PTT (nbm::pttguard::radioKey), la da' la
  // fabbrica alla radio vera e non a quelle avvolte. Vuota = nessun guardiano e nessun annuncio alle altre copie
  void guard_key (QString const& key) {guard_key_ = key.toLatin1 ();}

protected:
  //
  // Error exception which is thrown to signal unexpected errors.
  //
  struct error
    : public std::runtime_error
  {
    explicit error (char const * const msg) : std::runtime_error (msg) {}
    explicit error (QString const& msg) : std::runtime_error (msg.toStdString ()) {}
  };

  // Template methods that sub classes implement to do what they need to do.
  //
  // These methods may throw exceptions to signal errors.
  virtual int do_start () = 0;  // returns resolution, See Transceiver::resolution
  virtual void do_post_start () {}

  virtual void do_stop () = 0;
  virtual void do_post_stop () {}

  virtual void do_frequency (Frequency, MODE, bool no_ignore) = 0;
  virtual void do_post_frequency (Frequency, MODE) {}

  virtual void do_tx_frequency (Frequency, MODE, bool no_ignore) = 0;
  virtual void do_post_tx_frequency (Frequency, MODE) {}

  virtual void do_mode (MODE) = 0;
  virtual void do_post_mode (MODE) {}

  virtual void do_ptt (bool = true) = 0;
  virtual void do_post_ptt (bool = true) {}

  // IC8TEM-Claude (1/1/2027, voce 926): come un altro processo toglie il PTT di questa radio se NBMODES sparisce in TX. Falso =
  // via non coperta (RTS e DTR, VOX, Omni-Rig, Icom LAN: docs/STUDIO-926-GUARDIANO-PTT.md)
  virtual bool ptt_guard_plan (nbm::pttguard::Plan&) const {return false;}
  // falso = il PTT spento appena mandato puo' non essere arrivato alla radio: il guardiano resta pronto
  virtual bool ptt_off_delivered () const {return true;}

  // IC8TEM-Claude (22/12, voce 660, IC8TEM): banda satellite (QO-100, RS-44). RS-44 inverte la banda laterale: discesa in
  // USB, salita in LSB. do_frequency, do_tx_frequency e do_mode ricevono sempre il modo di ricezione; chi scrive il modo sul
  // VFO di trasmissione lo passa da satellite_tx_mode ()
  struct Satellite
  {
    bool active {false};
    MODE rx {UNK};          // ultimo modo di ricezione comandato
    MODE tx {UNK};          // modo del VFO di trasmissione, UNK = come in ricezione
    bool duplex {false};    // ricezione e trasmissione su due bande insieme (Main e Sub)
  };
  Satellite const& satellite () const {return satellite_;}
  MODE satellite_tx_mode (MODE m) const {return satellite_.active && satellite_.tx != UNK ? satellite_.tx : m;}
  // quello che il programma ha cambiato sulla radio per il satellite e deve rimettere a posto all'uscita
  struct SatelliteResidue
  {
    bool active {false};
    bool satmode {false};   // modalita' satellite della radio accesa dal programma
    MODE tx {UNK};          // modo messo sul VFO di trasmissione, se diverso da quello di ricezione
    MODE entry {UNK};       // modo della radio prima del satellite
    quint32 modes {0};      // modi comandati durante il satellite, un bit per MODE
  };
  SatelliteResidue& satellite_residue () {return *satellite_residue_;}
  // Radio trovata gia' in modalita' satellite all'apertura: CAT caduto durante un passaggio, programma chiuso male o tasto della
  // radio. In quella modalita' trasmette il Sub, quindi su una banda normale la TX uscirebbe su una frequenza diversa da quella a
  // video: la spegne il primo comando che non e' di un satellite, come lo split trovato acceso (voce 557)
  void satellite_found_on ();
  // entrata, cambio e uscita (now.active falso): chiamata una volta per passaggio, mai in trasmissione. All'uscita back e' il
  // modo da rimettere sul VFO di trasmissione. Un errore non chiude la radio: si riprova
  virtual void do_satellite (Satellite const& /*now*/, MODE /*back*/) {}

  // this is the rig tuning -- use false if need to turn off tune -- do we need that for anyone?
  virtual void do_audio (bool = false) {}
  virtual void do_tune (bool = false) {}
  virtual void do_period (double) {}
  virtual void do_receive_policy (ReceivePolicy) {}
  virtual void do_receive_context (quint64) {}
  virtual void do_blocksize (qint32) {}
  virtual void do_spread(double) {}
  virtual void do_nsym(int) {}
  virtual void do_trfrequency(double) {}
  virtual void do_volume (qreal) {}
  virtual void do_txvolume (qreal) {}
  virtual void do_modulator_start (TxEvidence::TxRequest const&) {}
  virtual void do_modulator_stop(bool) {}

  virtual bool do_pre_update () {return true;}
  virtual bool frequency_readback_expected (RigFrequency::Path, Frequency) const {return false;}
  virtual bool mode_readback_expected () const {return false;}
  virtual void refresh_mode_observation () {}

  // sub classes report rig state changes with these methods
  void update_rx_frequency (Frequency, RigFrequency::Basis = RigFrequency::Basis::Retained);
  void update_other_frequency (Frequency = 0, RigFrequency::Basis = RigFrequency::Basis::Retained);
  void defer_frequency (RigFrequency::Path);
  // IC8TEM-Claude (voce 120): la radio ha risposto con un altra frequenza (rifiuto): l operazione in corso
  // finisce «Failed» con la frequenza letta (base Readback), ma la radio resta collegata (niente eccezione)
  void refuse_frequency (RigFrequency::Path, Frequency actual);
  void fail_pending_frequencies ();
  void frequency_poll_complete ();
  void update_split (bool);
  void update_mode (MODE);
  void observe_mode (MODE);
  void update_PTT (bool = true);
  void update_level (int = 0);
  void update_power (unsigned int = 0);
  void update_swr (unsigned int = 0);
  void update_alc (unsigned int = 0);   // NBMODES (R4)
  void update_tuning_ranges (RigFrequency::Ranges const&);

  // Calling this eventually triggers the Transceiver::update(State) signal.
  void update_complete (bool force_signal = false);

  // sub class may asynchronously take the rig offline by calling this
  void offline (QString const& reason);

private:
  friend class TestTransceiverFrequency;

  void startup ();
  void shutdown ();
  void key_ptt (bool on);        // voce 926: do_ptt, con il guardiano avvisato prima dell'ON e dopo l'OFF
  bool maybe_low_resolution (Frequency low_res, Frequency high_res);
  void apply_frequency (TransceiverState const&, RigFrequency::Path, bool force);
  void frequency_evidence (RigFrequency::Path, Frequency, RigFrequency::Basis);
  void begin_mode_command (TransceiverState const&, unsigned sequence_number);
  void finish_mode_command (unsigned sequence_number);
  void settle_mode ();
  void publish_mode_observation ();
  void publish_mode_status (MODE, ModeStatusKind, unsigned sequence_number);
  bool satellite_command (TransceiverState const&, bool last_chance = false);   // voce 660
  void satellite_held_mode ();
  void satellite_retry ();
  void defer_requests (TransceiverState const&);

  // use this convenience class to notify in update methods
  class may_update
  {
  public:
    explicit may_update (TransceiverBase * self, bool force_signal = false)
      : self_ {self}
      , force_signal_ {force_signal}
    {}
    ~may_update () {self_->update_complete (force_signal_);}
  private:
    TransceiverBase * self_;
    bool force_signal_;
  };

  TransceiverState requested_;
  TransceiverState actual_;
  // voce 494: release_ptt arrivato dentro un set (il TCI puo' far girare un ciclo di eventi annidato): si fa all'uscita
  bool in_set_ = false;
  bool release_after_set_ = false;
  QByteArray guard_key_;         // voce 926
  unsigned guard_token_ {0};     // annuncio «radio in uso» aperto da startup
  int guard_keying_ {0};         // PTT-on in corso: il TCI puo' far girare un ciclo di eventi annidato con dentro un PTT-off
  TransceiverState last_;
  unsigned last_sequence_number_;    // from set state operation
  RigFrequency::Request active_frequency_[2];
  RigFrequency::Result * active_frequency_result_[2] {nullptr, nullptr};
  RigFrequency::Result frequency_results_[2];
  RigFrequency::Basis frequency_basis_[2] {RigFrequency::Basis::Retained, RigFrequency::Basis::Retained};
  unsigned frequency_polls_remaining_[2] {0, 0};
  unsigned frequency_resends_remaining_[2] {0, 0};
  unsigned frequency_ptt_tail_waits_remaining_[2] {0, 0};   // IC8TEM-Claude (19/12, voce 538, DK5EW)
  MODE frequency_modes_[2] {UNK, UNK};   // modo dell'operazione, per il rinvio
  // v360 (seconda revisione, 12/12): ultima frequenza voluta per percorso (comandata o chiesta da un set senza
  // richiesta). Una richiesta in attesa con un'altra frequenza e' superata e non si rimanda
  Frequency last_wanted_[2] {0, 0};
  void resend_frequency (RigFrequency::Path);
  quint64 frequency_generation_ {0};
  quint64 frequency_serial_ {0};
  Frequency frequency_resolution_ {1};
  bool failure_reported_ {false};
  bool period_applied_ {false};
  double applied_period_ {0.0};
  QTimer * mode_timer_ {nullptr};
  std::function<qint64 ()> mode_now_ {[] {
    QElapsedTimer clock;
    clock.start ();
    return clock.msecsSinceReference ();
  }};
  std::optional<qint64> mode_settling_started_;
  MODE mode_expected_ {UNK};
  MODE mode_observed_ {UNK};
  MODE mode_published_ {UNK};
  ModeStatusKind mode_published_kind_ {ModeStatusKind::Unavailable};
  Frequency mode_frequency_ {0};
  unsigned mode_sequence_ {0};
  unsigned mode_observation_sequence_ {0};
  bool mode_command_active_ {false};
  bool mode_settling_ {false};
  bool mode_observation_pending_ {false};
  // voce 660
  Satellite satellite_;                                  // com'e' adesso la radio
  std::shared_ptr<SatelliteResidue> satellite_residue_ {std::make_shared<SatelliteResidue> ()};
  std::optional<TransceiverState> satellite_pending_;    // cambio che la radio non ha ancora accettato
  MODE satellite_held_mode_ {UNK};                       // modo chiesto nel frattempo
  unsigned satellite_tries_ {0};
  bool satellite_changing_ {false};                      // cambio in corso: le letture non sono manovre dell'operatore
};

// some loggimg macros
#define CAT_TRACE(MSG) LOG_LOG_LOCATION (logger (), trace, MSG)
#define CAT_DEBUG(MSG) LOG_LOG_LOCATION (logger (), debug, MSG)
#define CAT_INFO(MSG) LOG_LOG_LOCATION (logger (), info, MSG)
#define CAT_WARNING(MSG) LOG_LOG_LOCATION (logger (), warning, MSG)
#define CAT_ERROR(MSG) LOG_LOG_LOCATION (logger (), error, MSG)
#define CAT_FATAL(MSG) LOG_LOG_LOCATION (logger (), fatal, MSG)

// some trace macros
#if WSJT_TRACE_CAT
#define TRACE_CAT(FAC, MSG) qDebug () << QString {"%1::%2:"}.arg ((FAC)).arg (__func__) << MSG
#else
#define TRACE_CAT(FAC, MSG)
#endif

#if WSJT_TRACE_CAT && WSJT_TRACE_CAT_POLLS
#define TRACE_CAT_POLL(FAC, MSG) qDebug () << QString {"%1::%2:"}.arg ((FAC)).arg (__func__) << MSG
#else
#define TRACE_CAT_POLL(FAC, MSG)
#endif


#endif
