#include "TransceiverBase.hpp"

#include <exception>
#include <utility>

#include <QString>
#include <QTimer>
#include <QElapsedTimer>
#include <QHash>
#include <QThread>
#include <QDebug>

#include "Transceiver/NbmCatTiming.hpp"   // IC8TEM-Claude (22/12, voce 556): durata di ogni passaggio dell'apertura
#include "widgets/NbmGuiWatch.hpp"   // IC8TEM-Claude (18/12, voce 494): TX fermata dal cane da guardia

#include "moc_TransceiverBase.cpp"

namespace
{
  auto const unexpected = TransceiverBase::tr ("Unexpected rig error");
}

void TransceiverBase::start (unsigned sequence_number) noexcept
{
  CAT_TRACE ("#: " << sequence_number);
  failure_reported_ = false;
  nbm::cat::openTiming ().started (sequence_number);   // voce 556

  QString message;
  try
    {
      last_sequence_number_ = sequence_number;
      may_update u {this, true};
      shutdown ();
      startup ();
    }
  catch (std::exception const& e)
    {
      CAT_TRACE ("#: " << sequence_number << " what: " << e.what ());
      message = e.what ();
    }
  catch (...)
    {
      CAT_TRACE ("#: " << sequence_number);
      message = unexpected;
    }
  if (!message.isEmpty ())
    {
      offline (message);
    }
}

void TransceiverBase::set (TransceiverState const& requested_state,
                           unsigned sequence_number) noexcept
{
  // IC8TEM-Claude (18/12, voce 494): un release_ptt arrivato mentre set e' a meta' (ciclo di eventi annidato del TCI)
  // si fa qui, all'uscita del set piu' esterno: dopo un eventuale PTT messo da questo stesso set, mai prima
  struct SetScope
  {
    explicit SetScope (TransceiverBase * self) : self_ {self}, was_ {std::exchange (self->in_set_, true)} {}
    ~SetScope ()
    {
      self_->in_set_ = was_;
      if (!was_ && std::exchange (self_->release_after_set_, false)) self_->release_ptt ();
    }
    TransceiverBase * self_;
    bool was_;
  } const set_scope {this};
  // IC8TEM-Claude (18/12, voce 494, revisione avversaria): finche' la TX e' fermata dal cane da guardia (txHeld, lo
  // toglie la finestra quando riparte) questa radio non va in TX per nessun set: PTT, Tune e audio TCI chiesti
  // diventano spenti. Copre il set che arriva dopo un release_ptt gia' fatto: per esempio TxInhibitTransceiver, che fa
  // due set di fila (prima la ricezione, poi lo stato con il PTT), con il release eseguito fra i due nel ciclo di eventi
  // annidato di OmniRig o del TCI; e ogni set con il PTT rimasto in coda o consegnato in un ciclo annidato
  TransceiverState held_state;
  bool const held = nbm::guiwatch::txHeld ()
    && (requested_state.ptt () || requested_state.tune () || requested_state.tx_audio ());
  if (held)
    {
      held_state = requested_state;
      held_state.ptt (false);
      held_state.tune (false);
      held_state.tx_audio (false);
      CAT_TRACE ("#: " << sequence_number << " TX fermata dal cane da guardia: PTT, Tune e audio restano spenti");
    }
  TransceiverState const& s = held ? held_state : requested_state;
  CAT_TRACE ("#: " << s);

  try {
        do_txvolume (s.txvolume());
  } catch(...) {printf("Setting tx attenuation failed");}

  try {
      do_volume (s.volume());
  } catch(...) {printf("Setting rx attenuation failed");}

  QString message;
  try
    {
      last_sequence_number_ = sequence_number;
      may_update u {this, true};
      bool was_online {requested_.online ()};
      if (!s.online () && was_online)
        {
          shutdown ();
        }
      else if (s.online () && !was_online)
        {
          shutdown ();
          startup ();
        }
      if (requested_.online ())
        {
          bool const prepare_mode = s.mode () != UNK && !s.ptt ();
          if (prepare_mode) begin_mode_command (s, sequence_number);
          bool audio_cmd {false};
          if (requested_.receive_policy () != s.receive_policy ()) {
            do_receive_policy (s.receive_policy ());
            requested_.receive_policy (s.receive_policy ());
          }
          if (requested_.receive_context () != s.receive_context ()) {
            do_receive_context (s.receive_context ());
            requested_.receive_context (s.receive_context ());
          }
          if (requested_.blocksize() != s.blocksize()) {
            do_blocksize (s.blocksize());
            audio_cmd = true;
            requested_.blocksize (s.blocksize ());
          }
          if (!period_applied_ || applied_period_ != s.period()) {
            bool const had_applied_period {period_applied_};
            do_period (s.period());
            requested_.period (s.period ());
            applied_period_ = s.period ();
            period_applied_ = true;
            audio_cmd = audio_cmd || had_applied_period;
          }
          if (requested_.spread() != s.spread()) {
            do_spread (s.spread());
            audio_cmd = true;
            requested_.spread (s.spread ());
          }
          if (requested_.nsym() != s.nsym()) {
            do_nsym (s.nsym());
            audio_cmd = true;
            requested_.nsym (s.nsym ());
          }
          if (requested_.trfrequency() != s.trfrequency()) {
            do_trfrequency (s.trfrequency());
            audio_cmd = true;
            requested_.trfrequency (s.trfrequency ());
          }
          if (requested_.audio() != s.audio()) {
            do_audio (s.audio());
            audio_cmd = true;
            requested_.audio (s.audio ());
          }
          if (requested_.tx_audio() != s.tx_audio()) {
            if (s.tx_audio()) {
              do_modulator_start (s.tx_request ());
              requested_.tx_request (s.tx_request ());
            } else {
              do_modulator_stop(s.quick ());
              requested_.quick (s.quick ());
            }
            audio_cmd = true;

            requested_.tx_audio (s.tx_audio ());
          }

          if (requested_.tune() != s.tune()) {
            do_tune (s.tune());
            audio_cmd = true;
            requested_.tune (s.tune ());
          }
          if (!audio_cmd) {
            bool ptt_on {false};
            bool ptt_off {false};
            if (s.ptt () != requested_.ptt ())
              {
                ptt_on = s.ptt ();
                ptt_off = !s.ptt ();
              }
            if (ptt_off)
              {
                key_ptt (false);
                do_post_ptt (false);
                if (!requested_.audio()) QThread::msleep (100); // some rigs cannot process CAT
                                       // commands while switching from
                                       // Tx to Rx
              }
          // IC8TEM-Claude (22/12, voce 660, IC8TEM): entrata e uscita dalla banda satellite qui, col PTT gia' spento e prima
          // di frequenze e modi (la modalita' satellite della radio cambia i VFO). Senza satellite non fa niente
          bool const satellite_ready = satellite_command (s, ptt_on);

          // v360 (seconda revisione, 12/12, difetto 7): un set senza richiesta per un percorso dice comunque quale
          // frequenza si vuole li'. Una richiesta ancora in attesa con un'altra frequenza (per esempio la TX del Fake It
          // a fine TX) diventa superata: frequency_poll_complete non la rimanda
          for (auto path : {RigFrequency::Path::Rx, RigFrequency::Path::Tx})
            if (!s.frequency_request (path))
              {
                auto const wanted = path == RigFrequency::Path::Tx ? s.tx_frequency () : s.frequency ();
                if (wanted) last_wanted_[path == RigFrequency::Path::Tx] = wanted;
              }
          if (!satellite_ready)
            {
              defer_requests (s);   // voce 660: la radio non accetta ancora il cambio, fra mezzo secondo si riprova
            }
          else if (s.frequency_request (RigFrequency::Path::Rx)
              || s.frequency_request (RigFrequency::Path::Tx))
            {
              apply_frequency (s, RigFrequency::Path::Rx, ptt_off);
              apply_frequency (s, RigFrequency::Path::Tx, ptt_on);
              // IC8TEM-Claude (voce 120): frequenza RX rifiutata dalla radio (refuse_frequency): niente modo dopo
              auto const rx_request = s.frequency_request (RigFrequency::Path::Rx);
              bool const rx_refused = rx_request
                && RigFrequency::same_operation (frequency_results_[0].request, rx_request)
                && frequency_results_[0].outcome == RigFrequency::Outcome::Failed;
              if (!rx_refused && s.mode () != UNK && s.mode () != requested_.mode ())
                {
                  do_mode (s.mode ());
                  do_post_mode (s.mode ());
                }
              requested_.frequency (actual_.frequency ());
              requested_.tx_frequency (actual_.tx_frequency ());
              requested_.split (actual_.split ());
            }
          else if (s.frequency ()    // ignore bogus zero frequencies
              && ((s.frequency () != requested_.frequency () // and QSY
                   || (s.mode () != UNK && s.mode () != requested_.mode ())))) // or mode change
            {
                requested_.frequency (s.frequency ());
                requested_.mode (s.mode ());
              do_frequency (s.frequency (), s.mode (), ptt_off);
              do_post_frequency (s.frequency (), s.mode ());

              // record what actually changed
              requested_.frequency (actual_.frequency ());
              requested_.mode (actual_.mode ());
            }
            else if (!s.tx_frequency ()
              || (s.tx_frequency () > 10000 // ignore bogus startup values
                  && s.tx_frequency () < std::numeric_limits<Frequency>::max () - 10000))
            {
              if ((s.tx_frequency () != requested_.tx_frequency () // and QSY
                   || (s.mode () != UNK && s.mode () != requested_.mode ())) // or mode change
                  // || s.split () != requested_.split ())) // or split change
                   || (s.tx_frequency () && ptt_on)) // or about to tx split
                {
                  requested_.tx_frequency (s.tx_frequency ());
                  requested_.split (s.tx_frequency () != 0);
                  do_tx_frequency (s.tx_frequency (), s.mode (), ptt_on);
                  do_post_tx_frequency (s.tx_frequency (), s.mode ());

                  // record what actually changed
                  requested_.tx_frequency (actual_.tx_frequency ());
                  requested_.split (actual_.split ());
                }
            }
          if (prepare_mode && satellite_ready) finish_mode_command (sequence_number);
          else if (satellite_ready) satellite_held_mode ();   // voce 660
          // IC8TEM-Claude (12/12, registro di IZ8DSX, IC-9700, Split «None»): TX senza frequenza TX con la radio rimasta
          // in split (VFO B su 144,277): si spegne lo split prima del PTT, se no la TX esce sul VFO B. Qui e non nei rami
          // sopra: con una richiesta RX ancora in attesa (subito dopo un QSY) si passa dal ramo frequency_request, dove
          // senza split non c'e' mai una richiesta TX (revisione della sessione generale)
          if (ptt_on && !s.tx_frequency () && actual_.split ())
            {
              do_tx_frequency (0, s.mode (), true);
              do_post_tx_frequency (0, s.mode ());
              requested_.tx_frequency (actual_.tx_frequency ());
              requested_.split (actual_.split ());
            }
          if (ptt_on)
            {
              key_ptt (true);
              do_post_ptt (true);
              QThread::msleep (100); // some rigs cannot process CAT
                                     // commands while switching from
                                     // Rx to Tx
            }

          // record what actually changed
            if (ptt_on || ptt_off) requested_.ptt (actual_.ptt ());
        }
          else
            {
              bool const satellite_ready = satellite_command (s);   // voce 660: anche se nello stesso set cambia il periodo
              if (prepare_mode && satellite_ready)
                {
                  do_mode (s.mode ());
                  do_post_mode (s.mode ());
                  finish_mode_command (sequence_number);
                }
              else if (satellite_ready) satellite_held_mode ();
              defer_requests (s);
            }
    }
	}
  catch (std::exception const& e)
    {
      CAT_TRACE ("#: " << sequence_number << " what: " << e.what ());
      message = e.what ();
    }
  catch (...)
    {
      CAT_TRACE ("#: " << sequence_number << " " << sequence_number);
      message = unexpected;
    }
  if (!message.isEmpty ())
    {
      for (auto path : {RigFrequency::Path::Rx, RigFrequency::Path::Tx})
        {
          auto const request = s.frequency_request (path);
          auto& result = frequency_results_[path == RigFrequency::Path::Tx];
          if (request && (!RigFrequency::same_operation (request, result.request)
                          || result.outcome == RigFrequency::Outcome::Pending))
            {
              result = {request, RigFrequency::Outcome::Failed, RigFrequency::Basis::Retained,
                path == RigFrequency::Path::Tx ? actual_.tx_frequency () : actual_.frequency ()};
              Q_EMIT frequency_result (result);
            }
        }
      offline (message);
    }
}

// le richieste di frequenza di questo set tornano a chi le ha fatte: le rimanda fra poco
void TransceiverBase::defer_requests (TransceiverState const& s)
{
  for (auto path : {RigFrequency::Path::Rx, RigFrequency::Path::Tx})
    {
      auto const request = s.frequency_request (path);
      auto& result = frequency_results_[path == RigFrequency::Path::Tx];
      if (request && !(RigFrequency::same_operation (request, result.request)
                       && result.outcome == RigFrequency::Outcome::Established))
        {
          result = {request, RigFrequency::Outcome::Deferred, RigFrequency::Basis::Retained,
            path == RigFrequency::Path::Tx ? actual_.tx_frequency () : actual_.frequency ()};
          Q_EMIT frequency_result (result);
        }
    }
}

// IC8TEM-Claude (22/12, voce 660, IC8TEM: satelliti QO-100 e RS-44)
void TransceiverBase::satellite_key (QString const& key)
{
  // usata solo dalla fabbrica, nel thread della finestra; il residuo invece lo usa solo il thread della radio
  static QHash<QString, std::shared_ptr<SatelliteResidue>> known;
  auto& residue = known[key];
  if (!residue) residue = satellite_residue_;
  satellite_residue_ = residue;
}

void TransceiverBase::satellite_found_on ()
{
  auto& left = satellite_residue ();
  left.active = left.satmode = true;
  CAT_INFO ("satellite: radio trovata in modalita' satellite, si spegne appena si lavora su una banda normale");
}

// Entrata, cambio e uscita dalla banda satellite. Vero = la radio e' a posto per le frequenze e i modi che seguono, falso =
// non accetta ancora il cambio e si riprova (Configuration rimanda le frequenze, e satellite_retry a ogni lettura).
// Se il satellite non e' mai stato scelto esce subito: per tutte le altre radio nessun comando cambia
bool TransceiverBase::satellite_command (TransceiverState const& s, bool last_chance)
{
  auto& left = satellite_residue ();
  bool const has_mode {UNK != s.mode () && !s.ptt ()};
  if (has_mode) satellite_held_mode_ = UNK;
  if (!s.satellite () && !satellite_.active && !left.active)
    {
      satellite_pending_.reset ();
      return true;
    }
  if (s.satellite () && satellite_.active && satellite_.tx == s.tx_mode () && satellite_.duplex == s.duplex ())
    {
      if (UNK != s.mode ())
        {
          satellite_.rx = s.mode ();
          left.modes |= 1u << s.mode ();
        }
      satellite_pending_.reset ();
      return true;
    }
  // mai in trasmissione, voluta o letta: l'IC-9700 legge il PTT acceso per circa 1,2 s dopo la fine (voce 538)
  bool ready {last_chance || (!actual_.ptt () && !(s.ptt () && requested_.ptt ()))};
  if (ready)
    {
      Satellite now;
      now.active = s.satellite ();
      if (now.active)
        {
          now.rx = s.mode ();
          now.tx = s.tx_mode ();
          now.duplex = s.duplex ();
          if (!left.active)
            {
              left = SatelliteResidue {};
              left.active = true;
              left.entry = actual_.mode ();
            }
          if (UNK != now.rx) left.modes |= 1u << now.rx;
        }
      // all'uscita si rimette il modo che il programma vuole adesso; col Modo «Nessuno» quello di prima del satellite; se
      // non si sa, quello del satellite ma mai con la banda laterale inferiore
      MODE back {UNK != s.mode () ? s.mode () : left.entry};
      if (UNK == back && left.modes) back = left.modes & (1u << DIG_U | 1u << DIG_L) ? DIG_U : USB;
      bool done {true};
      satellite_changing_ = true;
      try
        {
          if (now.active)
            CAT_INFO ("satellite: entrata, modo RX " << now.rx << ", modo TX " << now.tx << (now.duplex ? ", duplex" : ""));
          else
            CAT_INFO ("satellite: uscita, rimetto " << back);
          do_satellite (now, back);
          satellite_ = now;   // i modi e lo split qui sotto sono gia' quelli di adesso, non quelli del satellite di prima
          if (!now.active && UNK == s.mode () && UNK != back && back != actual_.mode ()
              && (UNK == actual_.mode () || (left.modes & 1u << actual_.mode ())))
            {
              // il modo di ricezione l'aveva messo il programma: anche quello torna come prima
              do_mode (back);
              do_post_mode (back);
            }
          // split acceso per la banda di prima e non piu' voluto («Nessuno», o radio ferma sulla salita): via subito, non alla
          // prossima trasmissione
          if (!s.tx_frequency () && actual_.split ())
            {
              do_tx_frequency (0, UNK, true);
              do_post_tx_frequency (0, UNK);
              requested_.tx_frequency (actual_.tx_frequency ());
              requested_.split (actual_.split ());
            }
        }
      catch (std::exception const& e)
        {
          done = false;
          if (!last_chance && ++satellite_tries_ < satellite_retries)
            {
              CAT_WARNING ("satellite: la radio non accetta ancora il cambio (" << e.what () << "), riprovo");
              ready = false;
            }
          else
            CAT_WARNING ("satellite: la radio non accetta il cambio (" << e.what () << "), vado avanti: controllare sulla"
                         " radio la modalita' satellite e il modo del VFO di trasmissione");
        }
      satellite_changing_ = false;
      if (ready)
        {
          if (!now.active && (done || satellite_tries_ >= satellite_retries)) left = SatelliteResidue {};
          satellite_ = now;
          satellite_tries_ = 0;
          satellite_pending_.reset ();
          // la modalita' satellite cambia i VFO: le frequenze gia' confermate non valgono piu'
          for (auto& basis : frequency_basis_) basis = RigFrequency::Basis::Retained;
          return true;
        }
    }
  satellite_pending_ = s;
  for (auto path : {RigFrequency::Path::Rx, RigFrequency::Path::Tx})
    satellite_pending_->frequency_request (path, RigFrequency::Request {});
  if (has_mode) satellite_held_mode_ = s.mode ();
  return false;
}

// il modo chiesto mentre la radio non accettava ancora il cambio di satellite
void TransceiverBase::satellite_held_mode ()
{
  if (UNK == satellite_held_mode_ || actual_.ptt () || requested_.ptt ()) return;
  auto const mode = std::exchange (satellite_held_mode_, UNK);
  do_mode (mode);
  do_post_mode (mode);
  finish_mode_command (mode_sequence_);
}

void TransceiverBase::satellite_retry ()
{
  if (actual_.ptt () || requested_.ptt ()) return;
  if (satellite_pending_)
    {
      auto const pending = *satellite_pending_;
      auto const mode = satellite_held_mode_;
      if (!satellite_command (pending)) return;
      satellite_held_mode_ = mode;
    }
  satellite_held_mode ();
}

// IC8TEM-Claude (1/1/2027, voce 926, IC8TEM: «Sì, nella 1.19»): il guardiano si arma PRIMA del comando di accensione (NBMODES
// puo' sparire mentre lo manda) e si disarma solo DOPO uno spegnimento riuscito: con un errore resta pronto
void TransceiverBase::key_ptt (bool on)
{
  auto * const guard = guard_key_.isEmpty () ? nullptr : nbm::pttguard::keeper ();
  if (!guard)
    {
      do_ptt (on);
      return;
    }
  if (on)
    {
      nbm::pttguard::Plan plan {};
      if (ptt_guard_plan (plan) && nbm::pttguard::put (plan.radio, sizeof plan.radio, guard_key_.constData (), guard_key_.size ()))
        guard->keying (plan);
      struct Keying
      {
        explicit Keying (int& n) : n_ {n} {++n_;}
        ~Keying () {--n_;}
        int& n_;
      } const keying {guard_keying_};
      do_ptt (true);
    }
  else do_ptt (false);
  if (!guard_keying_ && !actual_.ptt () && ptt_off_delivered ()) guard->released ();
}

void TransceiverBase::startup ()
{
  CAT_TRACE ("startup\n");
  failure_reported_ = false;
  for (auto& basis : frequency_basis_) basis = RigFrequency::Basis::Retained;
  for (auto& result : frequency_results_) result = RigFrequency::Result {};
  QString message;
  try
    {
      actual_.online (true);
      requested_.online (true);
      auto * const guard = guard_key_.isEmpty () ? nullptr : nbm::pttguard::keeper ();   // voce 926
      if (guard) guard_token_ = guard->opening (guard_key_.constData ());
      else if (nbm::pttguard::keeper ())
        {
          // radio senza guardiano (Omni-Rig, Icom LAN, nessuna): il piano della radio di prima non vale piu'
          nbm::pttguard::keeper ()->released ();
          nbm::pttguard::keeper ()->opened (false);
        }
      auto res = do_start ();
      if (guard)
        {
          // riaperta dopo un errore in TX: lo spento di allora non era riuscito. Si rimanda e, se riesce, si disarma
          if (nbm::pttguard::armed ()) key_ptt (false);
          nbm::pttguard::Plan plan {};
          guard->opened (ptt_guard_plan (plan));
        }
      frequency_resolution_ = RigFrequency::resolution_hz (res);
      do_post_start ();
      Q_EMIT resolution (res);
      if (last_sequence_number_)   // voce 556: la radio del solo PTT (numero 0) non e' la fine dell'apertura
        nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::Deliver);
    }
  catch (std::exception const& e)
    {
      CAT_TRACE ("startup" << " what: " << e.what () << '\n');
      message = e.what ();
    }
  catch (...)
    {
      CAT_TRACE ("startup error: unexpected\n");
      message = unexpected;
    }
  if (!message.isEmpty ())
    {
      offline (message);
    }
}

void TransceiverBase::shutdown ()
{
  CAT_TRACE ("shutdown\n");
  if (mode_timer_) mode_timer_->stop ();
  mode_command_active_ = false;
  mode_settling_ = false;
  mode_observation_pending_ = false;
  mode_expected_ = UNK;
  mode_observed_ = UNK;
  mode_published_ = UNK;
  mode_published_kind_ = ModeStatusKind::Unavailable;
  may_update u {this};
  if (requested_.online ())
    {
      try
        {
          // try and ensure PTT isn't left set
          key_ptt (false);
          do_post_ptt (false);
          // IC8TEM-Claude (22/12, voce 660, IC8TEM): si chiude la radio con la banda satellite scelta: la modalita' satellite
          // e i modi tornano quelli di prima. Se la radio non risponde resta tutto in memoria per la prossima apertura
          if (satellite_residue ().active) satellite_command (TransceiverState {}, true);
          if (requested_.split ())
            {
              // try and reset split mode
              do_tx_frequency (0, UNK, true);
              do_post_tx_frequency (0, UNK);
              update_split(false); //w3sz tci
            }
        }
      catch (...)
        {
          CAT_TRACE ("shutdown\n");
          // don't care about exceptions
        }
    }
  do_stop();
  if (guard_token_ && nbm::pttguard::keeper ()) nbm::pttguard::keeper ()->closed (guard_token_);   // voce 926
  guard_token_ = 0;
  do_post_stop ();
  actual_ = TransceiverState {};
  requested_ = TransceiverState {};
  satellite_ = Satellite {};   // voce 660
  satellite_pending_.reset ();
  satellite_held_mode_ = UNK;
  satellite_tries_ = 0;
  satellite_changing_ = false;
  period_applied_ = false;
  applied_period_ = 0.0;
}

void TransceiverBase::stop () noexcept
{
  CAT_TRACE ("stop");
  QString message;
  QElapsedTimer closing;   // voce 556: se intanto una radio nuova aspetta il thread, il registro dice quanto
  closing.start ();
  try
    {
      shutdown ();
    }
  catch (std::exception const& e)
    {
      CAT_TRACE ("stop" << " what: " << e.what ());
      message = e.what ();
    }
  catch (...)
    {
      CAT_TRACE ("stop");
      message = unexpected;
    }
  nbm::cat::openTiming ().closed (closing.elapsed ());   // voce 556
  if (!message.isEmpty ())
    {
      offline (message);
    }
  else
    {
      Q_EMIT finished ();
    }
}

// IC8TEM-Claude (18/12, voce 494, IC8TEM: «Ferma la TX dopo 15 s»): la finestra e' ferma in TX; il cane da guardia
// lo chiede in coda a questo thread. Come la prima parte di shutdown (PTT giu' comunque, anche se risulta gia' su), ma
// la radio resta collegata: niente do_stop, niente split tolto, niente frequenze. requested_ diventa «in ricezione»:
// la configurazione, quando la finestra riparte, manda anch'essa PTT e Tune spenti, quindi il prossimo set non rimette
// in TX. Un errore della porta fa come in set: radio fuori linea (e poi stop, che riprova il PTT giu')
void TransceiverBase::release_ptt () noexcept
{
  if (in_set_)
    {
      release_after_set_ = true;
      return;
    }
  CAT_TRACE ("release_ptt");
  // esito vero per il cane da guardia (revisione avversaria): 1 solo dopo il PTT giu' senza errori; radio non in linea
  // = niente da togliere (la chiusura ha gia' messo il PTT giu')
  auto& result = nbm::guiwatch::board ().rigReleaseResult;
  if (!requested_.online ()) {result.store (1); return;}
  QString message;
  try
    {
      may_update u {this};
      if (requested_.tx_audio ())
        {
          do_modulator_stop (true);
          requested_.quick (true);
          requested_.tx_audio (false);
        }
      if (requested_.tune ())
        {
          do_tune (false);
          requested_.tune (false);
        }
      key_ptt (false);
      do_post_ptt (false);
      // revisione avversaria: lo stato vero, come in set, non «spento» per forza: col TCI do_ptt (false) torna senza
      // mandare nulla se l'SDR non e' pronto; cosi' il prossimo set della finestra con il PTT spento lo riprova
      requested_.ptt (actual_.ptt ());
    }
  catch (std::exception const& e)
    {
      CAT_TRACE ("release_ptt what: " << e.what ());
      message = e.what ();
    }
  catch (...)
    {
      message = unexpected;
    }
  // -2: nessun errore ma la radio dice ancora PTT acceso (TCI con l'SDR non pronto, comando ignorato)
  result.store (!message.isEmpty () ? -1 : actual_.ptt () ? -2 : 1);
  if (!message.isEmpty ()) offline (message);
}

void TransceiverBase::apply_frequency (TransceiverState const& s, RigFrequency::Path path, bool force)
{
  using namespace RigFrequency;
  auto const index = path == Path::Tx;
  auto const request = s.frequency_request (path);
  if (!request) return;
  auto const cached = frequency_results_[index];
  if (request.generation < frequency_generation_) return;
  auto const value = index ? s.tx_frequency () : s.frequency ();
  auto const current = index ? actual_.tx_frequency () : actual_.frequency ();
  bool const arrangement_matches = (!index || actual_.split () == (value != 0))
    && (s.mode () == UNK || s.mode () == actual_.mode ());
  // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): al PTT-on (force sul percorso TX) una richiesta TX ancora
  // in attesa (comando split perso, rinvii in corso fino a circa 4,5 s) non si salta: si rimanda do_tx_frequency
  // prima di do_ptt(true), come il vecchio «about to tx split». Icom LAN, DXLab e CAT nativo in TX non rileggono la
  // frequenza, quindi frequency_poll_complete non arriva mai al Failed e tutta la TX usciva sul VFO split vecchio
  if (same_operation (request, cached.request)
      && cached.outcome != Outcome::Deferred
      && !(index && force && cached.outcome == Outcome::Pending)
      && (cached.outcome != Outcome::Established || (current == value && arrangement_matches && !force)))
    {
      Q_EMIT frequency_result (cached);
      return;
    }
  frequency_generation_ = request.generation;
  if (cached.request && cached.outcome == Outcome::Pending
      && cached.request.path != request.path && !same_operation (cached.request, request))
    Q_EMIT frequency_result (Result {cached.request, Outcome::Deferred, Basis::Retained, current});
  Result result {request, Outcome::Pending, Basis::Retained, current};
  frequency_results_[index] = result;
  frequency_polls_remaining_[index] = polls_to_stabilize;
  frequency_resends_remaining_[index] = frequency_resends;
  frequency_ptt_tail_waits_remaining_[index] = frequency_ptt_tail_waits;   // IC8TEM-Claude (19/12, voce 538, DK5EW)
  frequency_modes_[index] = s.mode ();
  last_wanted_[index] = value;
  if (request.target != value || (!index && !value))
    {
      result.outcome = Outcome::Rejected;
      frequency_results_[index] = result;
      Q_EMIT frequency_result (result);
      return;
    }
  if (current == value && frequency_basis_[index] != Basis::Retained && arrangement_matches && !force
      && (!frequency_readback_expected (path, value) || frequency_basis_[index] == Basis::Readback))
    {
      result = {request, Outcome::Established, frequency_basis_[index], current};
      frequency_results_[index] = result;
      Q_EMIT frequency_result (result);
      return;
    }
  Q_EMIT frequency_result (result);
  auto const previous = active_frequency_[index];
  auto const previous_result = active_frequency_result_[index];
  active_frequency_[index] = request;
  active_frequency_result_[index] = &result;
  try
    {
      if (index)
        {
          do_tx_frequency (value, s.mode (), force);
          if (result.outcome != Outcome::Deferred) do_post_tx_frequency (value, s.mode ());
        }
      else
        {
          do_frequency (value, s.mode (), force);
          if (result.outcome != Outcome::Deferred) do_post_frequency (value, s.mode ());
        }
    }
  catch (...)
    {
      active_frequency_[index] = previous;
      active_frequency_result_[index] = previous_result;
      result = {request, Outcome::Failed, Basis::Retained, current};
      if (same_operation (frequency_results_[index].request, request)) frequency_results_[index] = result;
      Q_EMIT frequency_result (result);
      throw;
    }
  active_frequency_[index] = previous;
  active_frequency_result_[index] = previous_result;
  if (same_operation (frequency_results_[index].request, request)) frequency_results_[index] = result;
  Q_EMIT frequency_result (result);
}

void TransceiverBase::defer_frequency (RigFrequency::Path path)
{
  auto result = active_frequency_result_[path == RigFrequency::Path::Tx];
  if (result) result->outcome = RigFrequency::Outcome::Deferred;
}

void TransceiverBase::refuse_frequency (RigFrequency::Path path, Frequency actual)
{
  auto result = active_frequency_result_[path == RigFrequency::Path::Tx];
  if (!result) return;
  result->outcome = RigFrequency::Outcome::Failed;
  result->basis = RigFrequency::Basis::Readback;
  result->applied = actual;
}

void TransceiverBase::fail_pending_frequencies ()
{
  for (auto& result : frequency_results_)
    if (result.request && result.outcome == RigFrequency::Outcome::Pending)
      {
        result.outcome = RigFrequency::Outcome::Failed;
        Q_EMIT frequency_result (result);
      }
}

void TransceiverBase::frequency_poll_complete ()
{
  using namespace RigFrequency;
  satellite_retry ();   // voce 660
  for (auto path : {Path::Rx, Path::Tx})
    {
      auto const index = path == Path::Tx;
      auto& result = frequency_results_[index];
      if (result.request && result.outcome == Outcome::Pending
          && frequency_readback_expected (path, result.request.target)
          && frequency_polls_remaining_[index] && !--frequency_polls_remaining_[index])
        {
          // IC8TEM-Claude (12/12, IC8TEM: «pure con split rig correggi la qrg se c'è rientro o perdita dei
          // pacchetti»; log di IK0NHT 11/12 05:48:16 UTC, split Rig su rigctl: «La radio non ha accettato via CAT la
          // frequenza di trasmissione (split) 3.571 MHz» senza nessun errore di Hamlib): una frequenza che le letture
          // non confermano entro polls_to_stabilize letture non e' per forza rifiutata. Col rientro di RF o con un
          // pacchetto CAT perso il comando non e' arrivato, e prima si chiudeva la radio con l'avviso. Ora si rimanda
          // lo stesso comando fino a frequency_resends volte (solo in ricezione: in TX si aspetta la fine) e solo
          // dopo si da' per fallita come prima.
          // v360 (seconda revisione avversaria del 12/12, 9 difetti): il rinvio vale SOLO in ricezione pulita e per una
          // richiesta ancora attuale. In TX (PTT voluto o letto) si fa come la 1.9.0: Failed alla terza lettura, poi
          // close_rig, shutdown e do_ptt(false). Cosi' una TX partita sul VFO split vecchio si ferma (difetto 1) e un
          // PTT-off perso col Fake It non lascia la radio in TX senza limite (difetto 2). Una richiesta di un altro
          // percorso (la TX del Fake It sullo slot RX, difetto 4) o superata da un set dopo (difetto 7) non si rimanda
          // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): il «Failed in TX» qui sopra vale solo per i backend
          // che in TX rileggono la frequenza (Hamlib): Icom LAN, DXLab e CAT nativo in TX non contano le letture
          // (frequency_readback_expected falso col PTT), per loro la TX sul VFO giusto la garantisce apply_frequency,
          // che al PTT-on rimanda la richiesta TX ancora in attesa. Anche il difetto 2 (PTT-off perso) si chiude cosi'
          // solo se il PTT si legge dalla radio e c'e' una richiesta RX in attesa
          bool const transmitting = requested_.ptt () || actual_.ptt ();
          bool const current = result.request.path == path && last_wanted_[index]
            && within_resolution (result.request.target, last_wanted_[index], frequency_resolution_);
          // IC8TEM-Claude (19/12, voce 538, DK5EW): IC-9700 su Hamlib 4.7.2, «Fake It», PTT via CAT. La radio legge
          // il PTT acceso per circa 1,2 s dopo il PTT spento in quasi ogni fine TX (registro di DK5EW: update «PTT:
          // on» a :00.3 e :30.3 dopo il PTT spento a :59.1 e :29.1), cioe' proprio alla terza lettura qui. Quando in
          // quei 0,85 s la RX rimandata dal set del PTT spento non si rilegge ancora (comando perso o non eseguito
          // finche' la radio trasmette), «transmitting» era vero solo per il PTT letto e la RX finiva «rifiutata in
          // TX»: radio chiusa e TX ferma con «RIG failure» (18:51:29, 18:52:29, 19:36:59). Ma la TX e' gia' finita
          // (PTT spento chiesto e mandato): qui non e' il difetto 1 (TX sul VFO sbagliato, PTT voluto) e per il
          // difetto 2 (PTT spento perso) chiudere subito non serve. Si ripete il PTT spento e si aspettano altre
          // polls_to_stabilize letture, al massimo frequency_ptt_tail_waits volte, senza mai mandare la frequenza a
          // una radio che legge il PTT acceso (difetto 3). Se poi il PTT si legge spento e la RX non e' ancora
          // confermata, il rinvio qui sotto (ricezione pulita) la rimanda, come alle 19:36:29.875; se la radio resta
          // in TX dopo tutte le attese si da' per fallita come prima (close_rig e shutdown rimandano il PTT spento)
          bool const ptt_tail = !requested_.ptt () && actual_.ptt ();
          if (ptt_tail && current && frequency_ptt_tail_waits_remaining_[index])
            {
              --frequency_ptt_tail_waits_remaining_[index];
              frequency_polls_remaining_[index] = polls_to_stabilize;
              CAT_WARNING ("frequenza " << (index ? "TX " : "RX ") << result.request.target
                           << " Hz non ancora confermata: la TX e' finita ma la radio legge ancora il PTT acceso;"
                           " PTT spento ripetuto, attendo altre " << polls_to_stabilize << " letture (restano "
                           << frequency_ptt_tail_waits_remaining_[index] << " attese)");
              key_ptt (false);
              do_post_ptt (false);
              continue;
            }
          if (frequency_resends_remaining_[index] && !transmitting && current)
            {
              --frequency_resends_remaining_[index];
              frequency_polls_remaining_[index] = polls_to_stabilize;
              CAT_WARNING ("frequenza " << (index ? "TX " : "RX ") << result.request.target
                           << " Hz non confermata dalla radio (comando CAT perso? rientro di RF?): comando ripetuto, restano "
                           << frequency_resends_remaining_[index] << " tentativi");
              resend_frequency (path);
              continue;
            }
          if (transmitting)
            CAT_WARNING ("frequenza " << (index ? "TX " : "RX ") << result.request.target
                         << " Hz non confermata dalla radio in TX: rifiutata (la radio si chiude e il PTT si spegne)");
          // IC8TEM-Claude (22/12, voce 553, DK5EW: «RIG failure message only when I stop Multi CQ», senza registro della
          // 1.12.0): solo diagnosi, nessun cambio di comportamento. Si scrive perche' le attese della 538 (PTT letto in
          // ritardo) non sono bastate o non sono scattate: PTT voluto e letto, richiesta ancora attuale o superata da una
          // dopo (es. un set arrivato allo stop), attese e rinvii rimasti, frequenza letta. Cosi' il prossimo registro
          // di uno stop dice quale percorso porta al RIG failure
          CAT_WARNING ("frequenza " << (index ? "TX " : "RX ") << result.request.target << " Hz non confermata, dettagli:"
                       << " PTT voluto " << (requested_.ptt () ? "acceso" : "spento")
                       << ", PTT letto " << (actual_.ptt () ? "acceso" : "spento")
                       << ", richiesta " << (current ? "attuale" : "superata")
                       << " (percorso " << (result.request.path == Path::Tx ? "TX" : "RX")
                       << ", ultima voluta " << last_wanted_[index] << " Hz, id " << result.request.id << ")"
                       << ", attese per il PTT rimaste " << frequency_ptt_tail_waits_remaining_[index]
                       << ", rinvii rimasti " << frequency_resends_remaining_[index]
                       << ", letta " << (index ? actual_.tx_frequency () : actual_.frequency ()) << " Hz"
                       << ", split " << (actual_.split () ? "si" : "no"));
          result.outcome = Outcome::Failed;
          Q_EMIT frequency_result (result);
        }
    }
}

void TransceiverBase::resend_frequency (RigFrequency::Path path)
{
  using namespace RigFrequency;
  auto const index = path == Path::Tx;
  auto& result = frequency_results_[index];
  auto const request = result.request;
  if (!request || result.outcome != Outcome::Pending) return;
  // come apply_frequency: durante il comando le letture appartengono all'operazione in corso
  auto const previous = active_frequency_[index];
  auto const previous_result = active_frequency_result_[index];
  active_frequency_[index] = request;
  active_frequency_result_[index] = &result;
  try
    {
      if (index)
        {
          do_tx_frequency (request.target, frequency_modes_[index], false);
          if (result.outcome != Outcome::Deferred) do_post_tx_frequency (request.target, frequency_modes_[index]);
        }
      else
        {
          do_frequency (request.target, frequency_modes_[index], false);
          if (result.outcome != Outcome::Deferred) do_post_frequency (request.target, frequency_modes_[index]);
        }
    }
  catch (...)
    {
      active_frequency_[index] = previous;
      active_frequency_result_[index] = previous_result;
      throw;
    }
  active_frequency_[index] = previous;
  active_frequency_result_[index] = previous_result;
  if (result.outcome != Outcome::Pending) Q_EMIT frequency_result (result);
}

void TransceiverBase::frequency_evidence (RigFrequency::Path path, Frequency value,
                                         RigFrequency::Basis basis)
{
  using namespace RigFrequency;
  auto const index = path == Path::Tx;
  auto const operation = active_frequency_[index];
  if (basis == Basis::Retained) basis = operation ? Basis::BackendOperation : Basis::Readback;
  frequency_basis_[index] = basis;
  if (operation && basis == Basis::BackendOperation
      && frequency_readback_expected (path, operation.target)) return;
  // voce 660: mentre la radio entra o esce dalla modalita' satellite i VFO cambiano da soli, l'operatore non ha girato niente
  if (!operation && (satellite_changing_ || satellite_pending_)) return;
  auto& result = active_frequency_result_[index] ? *active_frequency_result_[index] : frequency_results_[index];
  auto const pending = operation ? operation :
    (result.outcome == Outcome::Pending ? result.request : Request {});
  Q_EMIT frequency_observation (Evidence {pending ? pending.generation : frequency_generation_, ++frequency_serial_,
    pending ? pending.path : path, value, basis, pending});
  if (pending && same_operation (result.request, pending)
      && within_resolution (value, pending.target, frequency_resolution_))
    {
      result = {pending, Outcome::Established, basis, value};
      if (!operation) Q_EMIT frequency_result (result);
    }
}

void TransceiverBase::update_rx_frequency (Frequency rx, RigFrequency::Basis basis)
{
  CAT_TRACE ("frequency: " << rx);
  if (rx)
    {
      actual_.frequency (rx);
      if (!active_frequency_[0]) requested_.frequency (rx);
      frequency_evidence (RigFrequency::Path::Rx, rx, basis);
    }
}

void TransceiverBase::update_other_frequency (Frequency tx, RigFrequency::Basis basis)
{
  CAT_TRACE ("frequency: " << tx);
  actual_.tx_frequency (tx);
  frequency_evidence (RigFrequency::Path::Tx, tx, basis);
}

void TransceiverBase::update_split (bool state)
{
  CAT_TRACE ("state: " << state);
  actual_.split (state);
}

void TransceiverBase::update_mode (MODE m)
{
  CAT_TRACE ("mode: " << m);
  actual_.mode (m);
  requested_.mode (m);    // track rig changes
}

void TransceiverBase::observe_mode (MODE m)
{
  update_mode (m);
  if (m == UNK) return;
  mode_observed_ = m;
  mode_observation_sequence_ = last_sequence_number_;
  mode_observation_pending_ = true;
}

void TransceiverBase::begin_mode_command (TransceiverState const& s, unsigned sequence_number)
{
  bool const same_pending = mode_settling_ && mode_expected_ == s.mode ()
    && mode_frequency_ == s.frequency ();
  mode_expected_ = s.mode ();
  mode_frequency_ = s.frequency ();
  mode_sequence_ = sequence_number;
  mode_command_active_ = true;
  mode_observation_pending_ = false;
  publish_mode_status (mode_expected_, ModeStatusKind::Preparing, sequence_number);
  if (same_pending) return;
  if (!mode_timer_)
    {
      mode_timer_ = new QTimer {this};
      mode_timer_->setSingleShot (true);
      connect (mode_timer_, &QTimer::timeout, this, &TransceiverBase::settle_mode);
    }
  mode_settling_ = true;
  mode_timer_->stop ();
  mode_settling_started_.reset ();
}

void TransceiverBase::finish_mode_command (unsigned sequence_number)
{
  if (!mode_command_active_ || sequence_number != mode_sequence_) return;
  refresh_mode_observation ();
  mode_command_active_ = false;
  if (!mode_readback_expected ())
    {
      mode_timer_->stop ();
      mode_settling_ = false;
      publish_mode_status (mode_expected_, ModeStatusKind::Applied, mode_sequence_);
    }
  else
    {
      if (!mode_settling_started_)
        {
          // CAT writes can block the same thread that must poll for confirmation.
          mode_settling_started_ = mode_now_ ();
          mode_timer_->start (polls_to_stabilize * 500);
        }
      if (mode_now_ () - *mode_settling_started_ >= polls_to_stabilize * 500)
        settle_mode ();
      else
        publish_mode_observation ();
    }
}

void TransceiverBase::settle_mode ()
{
  if (mode_command_active_ || !mode_settling_) return;
  mode_settling_ = false;
  if (mode_observation_pending_)
    publish_mode_observation ();
  else if (actual_.ptt ())
    // NBMODES: in trasmissione la lettura del modo viene scartata; non e' un modo
    // "non disponibile" (fermava la TX dopo 1,5 s senza audio, IC-7300 29/11)
    publish_mode_status (mode_expected_, ModeStatusKind::Applied, mode_sequence_);
  else
    publish_mode_status (UNK, ModeStatusKind::Unavailable, mode_sequence_);
}

void TransceiverBase::publish_mode_observation ()
{
  if (!mode_observation_pending_ || mode_command_active_) return;
  if (!actual_.online () || actual_.ptt ())
    {
      mode_observation_pending_ = false;
      return;
    }
  if (mode_settling_ && (mode_observed_ != mode_expected_
                          || mode_observation_sequence_ < mode_sequence_)) return;
  publish_mode_status (mode_observed_, ModeStatusKind::Observed, mode_observation_sequence_);
  if (!mode_settling_) mode_observation_pending_ = false;
}

void TransceiverBase::publish_mode_status (MODE mode, ModeStatusKind kind, unsigned sequence_number)
{
  if (kind != ModeStatusKind::Preparing
      && mode_published_ == mode && mode_published_kind_ == kind) return;
  mode_published_ = mode;
  mode_published_kind_ = kind;
  Q_EMIT mode_status ({mode, kind}, sequence_number);
}

void TransceiverBase::update_PTT (bool state)
{
  CAT_TRACE ("state: " << state);
  actual_.ptt (state);
}

void TransceiverBase::update_level (int l)
{
    CAT_TRACE ("level: " << l);
    actual_.level (l);
    //  requested_.level (l);    // track rig changes
}

void TransceiverBase::update_power (unsigned int p)
{
  CAT_TRACE ("power: " << p);
  actual_.power (p);
}

void TransceiverBase::update_swr (unsigned int p)
{
  CAT_TRACE ("swr: " << p);
  actual_.swr (p);
}

void TransceiverBase::update_alc (unsigned int a)
{
  CAT_TRACE ("alc: " << a);
  actual_.alc (a);
}

void TransceiverBase::update_tuning_ranges (RigFrequency::Ranges const& ranges)
{
  CAT_TRACE ("tuning ranges: " << ranges.size ());
  actual_.tuning_ranges (ranges);
}

void TransceiverBase::update_complete (bool force_signal)
{
  CAT_TRACE ("force signal: " << force_signal) << '\n';
  publish_mode_observation ();
  if ((do_pre_update () && actual_ != last_) || force_signal)
    {
      Q_EMIT update (actual_, last_sequence_number_);
      last_ = actual_;
    }
}

void TransceiverBase::offline (QString const& reason)
{
  CAT_TRACE ("reason: " << reason << '\n');
  if (failure_reported_) return;
  failure_reported_ = true;
  Q_EMIT failure (reason);
  try
    {
      shutdown ();
    }
  catch (...)
    {
      CAT_TRACE ("reason: " << reason);
      // don't care
    }
}
