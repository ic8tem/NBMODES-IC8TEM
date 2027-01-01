#include "HamlibTransceiver.hpp"
#include "HamlibMode.hpp"

#include <cstring>
#include <cmath>
#include <tuple>
#include <QByteArray>
#include <QString>
#include <algorithm>
#include <QStandardPaths>
#include <QFile>
#include <QLibrary>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QDebug>
#include <hamlib/rig.h>
#ifndef HAMLIB_PTTPORT
#include <hamlib/port.h>
#endif
#ifndef HAMLIB_STATE
#include <hamlib/rig_state.h>
#endif
#include "HamlibVfoRoleState.hpp"
#include "NbmCatHealth.hpp"
#include "Transceiver/NbmCatTiming.hpp"   // IC8TEM-Claude (22/12, voce 556): durata di ogni passaggio dell'apertura
#include "NbmFt847Meter.hpp"     // voce 504: potenza in TX dell'FT-847 dal misuratore PO
#include "NbmRfPowerLevel.hpp"   // voce 504: scritta al posto del cursore Potenza
#include "NbmHamlibError.hpp"
#include "pimpl_impl.hpp"
#include "moc_HamlibTransceiver.cpp"

// voce 504: il numero del modello in NbmFt847Meter.hpp e' quello della Hamlib in uso
static_assert (nbm::ft847::kModel == static_cast<unsigned> (RIG_MODEL_FT847), "RIG_MODEL_FT847 cambiato in Hamlib");

#if HAVE_HAMLIB_OLD_CACHING
#define HAMLIB_CACHE_ALL CACHE_ALL
#endif

namespace
{
  int vfo_list (RIG * rig)
  {
    return HAMLIB_STATE (rig)->vfo_list;
  }

  bool has_vfo (RIG * rig, vfo_t vfo)
  {
    return vfo_list (rig) & vfo;
  }

  vfo_t rx_vfo (RIG * rig)
  {
    return has_vfo (rig, RIG_VFO_A) ? RIG_VFO_A : RIG_VFO_MAIN;
  }

  vfo_t tx_vfo (RIG * rig)
  {
    return has_vfo (rig, RIG_VFO_B) ? RIG_VFO_B : RIG_VFO_SUB;
  }

  // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): Icom con Main e Sub ma senza VFO A/B (IC-7610, 7600, 7800, 785x).
  // Frequenza e modo si scrivono sul Main, che e' anche la banda che trasmette (Basic Manual, pag. 3-2): si leggono
  // da li'. Prima si leggeva la banda scelta sul frontale: col Sub scelto NBMODES prendeva la frequenza del Sub, e ogni
  // suo QSY finiva con «frequenza non confermata» e la radio scollegata
  vfo_t poll_vfo (RIG * rig)
  {
    auto const targets = RIG_TARGETABLE_FREQ | RIG_TARGETABLE_MODE;
    return RIG_ICOM == RIG_BACKEND_NUM (rig->caps->rig_model) && !has_vfo (rig, RIG_VFO_B) && has_vfo (rig, RIG_VFO_MAIN)
      && targets == (rig->caps->targetable_vfo & targets) ? RIG_VFO_MAIN : RIG_VFO_CURR;
  }

  bool ptt_port_configured (RIG * rig)
  {
    auto ptt_port = HAMLIB_PTTPORT (rig);
    return ptt_port && RIG_PTT_NONE != ptt_port->type.ptt;
  }

  // Unfortunately bandwidth is conflated  with mode, this is probably
  // because Icom do  the same. So we have to  care about bandwidth if
  // we want  to set  mode otherwise we  will end up  setting unwanted
  // bandwidths every time we change mode.  The best we can do via the
  // Hamlib API is to request the  normal option for the mode and hope
  // that an appropriate filter is selected.  Also ensure that mode is
  // only set is absolutely necessary.  On Icoms (and probably others)
  // the filter is  selected by number without checking  the actual BW
  // so unless the  "normal" defaults are set on the  rig we won't get
  // desirable results.
  //
  // As  an ultimate  workaround make  sure  the user  always has  the
  // option to skip mode setting altogether.

  // callback function that receives transceiver capabilities from the
  // hamlib libraries
  int register_callback (rig_model_t rig_model, void * callback_data)
  {
    TransceiverFactory::Transceivers * rigs = reinterpret_cast<TransceiverFactory::Transceivers *> (callback_data);
    // We can't use this one because it is only for testing Hamlib and
    // would confuse users, possibly causing operating on the wrong
    // frequency!
#ifdef RIG_MODEL_DUMMY_NOVFO
    if (RIG_MODEL_DUMMY_NOVFO == rig_model)
      {
        return 1;
      }
#endif

    QString key;
    if (RIG_MODEL_DUMMY == rig_model)
      {
        key = TransceiverFactory::basic_transceiver_name_;
      }
    else
      {
        key = QString::fromLatin1 (rig_get_caps_cptr (rig_model, RIG_CAPS_MFG_NAME_CPTR)).trimmed ()
          + ' '+ QString::fromLatin1 (rig_get_caps_cptr (rig_model, RIG_CAPS_MODEL_NAME_CPTR)).trimmed ()
          // + ' '+ QString::fromLatin1 (rig_get_caps_cptr (rig_model, RIG_CAPS_VERSION)).trimmed ()
          // + " (" + QString::fromLatin1 (rig_get_caps_cptr (rig_model, RIG_CAPS_STATUS)).trimmed () + ')'
          ;
      }

    auto port_type = TransceiverFactory::Capabilities::none;
    switch(rig_get_caps_int (rig_model, RIG_CAPS_PORT_TYPE))
      {
      case RIG_PORT_SERIAL:
        port_type = TransceiverFactory::Capabilities::serial;
        break;

      case RIG_PORT_NETWORK:
        port_type = TransceiverFactory::Capabilities::network;
        break;

      case RIG_PORT_USB:
        port_type = TransceiverFactory::Capabilities::usb;
        break;

      default: break;
      }
	  auto ptt_type = rig_get_caps_int (rig_model, RIG_CAPS_PTT_TYPE);
    (*rigs)[key] = TransceiverFactory::Capabilities (rig_model
                                                     , port_type
                                                     , RIG_MODEL_DUMMY != rig_model
                                                     && (RIG_PTT_RIG == ptt_type
                                                         || RIG_PTT_RIG_MICDATA == ptt_type)
                                                     , RIG_PTT_RIG_MICDATA == ptt_type);

    return 1;			// keep them coming
  }

  int unregister_callback (rig_model_t rig_model, void *)
  {
    rig_unregister (rig_get_caps_int (rig_model, RIG_CAPS_RIG_MODEL));
    return 1;			// keep them coming
  }

  // int frequency_change_callback (RIG * /* rig */, vfo_t vfo, freq_t f, rig_ptr_t arg)
  // {
  //   (void)vfo;			// unused in release build

  //   Q_ASSERT (vfo == RIG_VFO_CURR); // G4WJS: at the time of writing only current VFO is signalled by hamlib

  //   HamlibTransceiver * transceiver (reinterpret_cast<HamlibTransceiver *> (arg));
  //   Q_EMIT transceiver->frequency_change (f, Transceiver::A);
  //   return RIG_OK;
  // }

  class hamlib_tx_vfo_fixup final
  {
  public:
    hamlib_tx_vfo_fixup (RIG * rig, vfo_t tx_vfo)
      : rig_ {rig}
    {
      original_vfo_ = HAMLIB_STATE (rig_)->tx_vfo;
      HAMLIB_STATE (rig_)->tx_vfo = tx_vfo;
    }

    ~hamlib_tx_vfo_fixup ()
    {
      HAMLIB_STATE (rig_)->tx_vfo = original_vfo_;
    }

  private:
    RIG * rig_;
    vfo_t original_vfo_;
  };
}

class HamlibTransceiver::impl final
{
public:
  impl (HamlibTransceiver::logger_type * logger)
    : logger_ {logger}
    , model_ {RIG_MODEL_DUMMY}
    , rig_ {rig_init (model_)}
    , ptt_only_ {true}
    , back_ptt_port_ {false}
    , one_VFO_ {false}
    , is_dummy_ {true}
    , freq_query_works_ {true}
    , mode_query_works_ {true}
    , split_query_works_ {true}
    , tickle_hamlib_ {false}
    , get_vfo_works_ {true}
    , set_vfo_works_ {true}
    , do_snr_ {false}
    , do_pwr_ {false}
    , do_swr_ {false}
  {
  }

  impl (HamlibTransceiver::logger_type * logger, unsigned model_number
        , TransceiverFactory::ParameterPack const& params)
    :  logger_ {logger}
    , model_ {model_number}
    , rig_ {rig_init (model_)}
    , ptt_only_ {false}
    , back_ptt_port_ {TransceiverFactory::TX_audio_source_rear == params.audio_source}
    , one_VFO_ {false}
    , is_dummy_ {RIG_MODEL_DUMMY == model_}
    , freq_query_works_ {rig_ && rig_get_function_ptr (model_, RIG_FUNCTION_GET_FREQ)}
    , mode_query_works_ {rig_ && rig_get_function_ptr (model_, RIG_FUNCTION_GET_MODE)}
    , split_query_works_ {rig_ && rig_get_function_ptr (model_, RIG_FUNCTION_GET_SPLIT_VFO)}
    , tickle_hamlib_ {false}
    , get_vfo_works_ {true}
    , set_vfo_works_ {true}
    , do_snr_ {false}
    , do_pwr_ {false}
    , do_swr_ {false}
  {
  }

  HamlibTransceiver::logger_type& logger () const
  {
    return *logger_;
  }

  void error_check (int ret_code, QString const& doing) const;
  void set_conf (char const * item, char const * value);
  void set_conf_optional (char const * item, char const * value);
  Transceiver::MODE map_mode (rmode_t) const;
  rmode_t map_mode (Transceiver::MODE mode) const;
  std::tuple<vfo_t, vfo_t> get_vfos (bool for_split, bool split_ptt_active) const;
  std::tuple<vfo_t, vfo_t> resolve_vfos (bool for_split) const;

  HamlibTransceiver::logger_type mutable * logger_;
  unsigned model_;
  struct RIGDeleter {static void cleanup (RIG *);};
  QScopedPointer<RIG, RIGDeleter> rig_;
  nbm::pttguard::Plan guard_ {};      // voce 926: le stesse impostazioni di questa radio, per il guardiano del PTT
  bool guard_complete_ {true};
  bool rig_open_ {false};       // voce 727, da WSJT-X 34fead4e4: do_stop c'e' anche prima di aprire

  bool ptt_only_;               // we can use a dummy device for PTT
  bool back_ptt_port_;
  bool one_VFO_;
  bool is_dummy_;

  // these are saved on destruction so we can start new instances
  // where the last one left off
  static freq_t dummy_frequency_;
  static rmode_t dummy_mode_;

  HamlibVfoRoleState mutable vfo_roles_;

  bool freq_query_works_;
  bool mode_query_works_;
  bool split_query_works_;
  bool tickle_hamlib_;          // Hamlib requires a
                                // rig_set_split_vfo() call to
                                // establish the Tx VFO
  bool get_vfo_works_;          // Net rigctl promises what it can't deliver
  bool set_vfo_works_;          // More rigctl promises which it can't deliver
  bool do_snr_;
  bool do_pwr_;
  bool do_swr_;

  // voce 660: sempre falsi e UNK se non si sceglie una banda satellite
  bool satmode_ {false};         // modalita' satellite delle Icom in uso: Main = ricezione, Sub = trasmissione
  bool voice_usb_ {false};       // radio senza modo dati in USB: DIG_U diventa USB
  bool voice_lsb_ {false};       // radio senza modo dati in LSB: DIG_L diventa LSB
  Transceiver::MODE tx_mode_done_ {Transceiver::UNK};   // modo gia' messo sul VFO di trasmissione
  Transceiver::MODE for_rig (Transceiver::MODE mode) const
  {
    return (Transceiver::DIG_U == mode && voice_usb_) || (Transceiver::DIG_L == mode && voice_lsb_)
      ? Transceiver::without_data (mode) : mode;
  }

  static int debug_callback (enum rig_debug_level_e level, rig_ptr_t arg, char const * format, va_list ap);
};

freq_t HamlibTransceiver::impl::dummy_frequency_;
rmode_t HamlibTransceiver::impl::dummy_mode_ {RIG_MODE_NONE};

  // reroute Hamlib diagnostic messages to Qt
int HamlibTransceiver::impl::debug_callback (enum rig_debug_level_e level, rig_ptr_t arg, char const * format, va_list ap)
{
  auto logger = reinterpret_cast<logger_type *> (arg);
  auto message = QString::vasprintf (format, ap);
  va_end (ap);
  auto severity = boost::log::trivial::trace;
  switch (level)
    {
    case RIG_DEBUG_BUG: severity = boost::log::trivial::fatal; break;
    case RIG_DEBUG_ERR: severity = boost::log::trivial::error; break;
    case RIG_DEBUG_WARN: severity = boost::log::trivial::warning; break;
    case RIG_DEBUG_VERBOSE: severity = boost::log::trivial::debug; break;
    case RIG_DEBUG_TRACE: severity = boost::log::trivial::trace; break;
    default: break;
    };
  // IC8TEM-Claude (5/12, IC8TEM: «risposte di cat che non interessano, semplicemente ignorare»): con la porta
  // CAT condivisa (ripartitore com0com) arrivano le risposte alle domande di un altro programma. Hamlib le
  // scarta e ripete la domanda: non sono errori. Si contano e restano solo nel registro dettagliato.
  // revisione: solo il messaggio delle Yaesu (newcat_get_cmd, che scarta e ripete la domanda); in kenwood.c la
  // stessa frase segnala anche una verifica di impostazione fallita, che resta un errore vero
  if (message.contains (QLatin1String ("newcat_get_cmd: wrong reply")))
    {
      int const n = ++nbm::cat::foreignReplies ();
      severity = boost::log::trivial::debug;
      if (n == 1 || n % 1000 == 0)
        BOOST_LOG_SEV (*logger, boost::log::trivial::info)
          << "CAT: risposte di un altro programma ignorate (" << n << " finora; la domanda viene ripetuta)";
    }
  if (level != RIG_DEBUG_NONE) // no idea what level NONE means so
    // ignore it
    {
      BOOST_LOG_SEV (*logger, severity) << message.trimmed ().toStdString ();
    }
  return 0;
}

void HamlibTransceiver::register_transceivers (logger_type * logger,
                                               TransceiverFactory::Transceivers * registry)
{
  rig_set_debug_callback (impl::debug_callback, logger);
  rig_set_debug (RIG_DEBUG_TRACE);
  BOOST_LOG_SEV (*logger, boost::log::trivial::info) << "Hamlib version: " << rig_version ();
#ifdef WIN32
  // IC8TEM-Claude (22/12, voce 566): la DLL di NBMODES dorme mentre aspetta la radio sulla porta COM
  // (.github/patches/hamlib-windows-serial-wait.patch); quella ufficiale, anche presa con «Aggiorna Hamlib», gira a
  // vuoto e usa molta piu' CPU. Si cerca la funzione aggiunta dalla patch, cosi' il programma parte con tutte e due.
  {
    auto const sleeps = reinterpret_cast<int (*) ()> (QLibrary::resolve (
        QString::fromLatin1 (rig_version ()).startsWith ("Hamlib 5") ? "libhamlib-5" : "libhamlib-4",
        "win32_serial_wait_sleeps"));
    BOOST_LOG_SEV (*logger, boost::log::trivial::info)
      << (!sleeps ? "voce 566: Hamlib originale, l'attesa della radio su porta COM gira a vuoto e usa piu' CPU"
          : sleeps () ? "voce 566: Hamlib di NBMODES, l'attesa della radio su porta COM e' a riposo"
          : "voce 566: Hamlib di NBMODES con l'attesa vecchia, chiesta da HAMLIB_SERIAL_BUSY_WAIT");
  }
#endif
  rig_load_all_backends ();
  rig_list_foreach_model (register_callback, registry);
}

void HamlibTransceiver::unregister_transceivers ()
{
  rig_list_foreach_model (unregister_callback, nullptr);
}

void HamlibTransceiver::impl::RIGDeleter::cleanup (RIG * rig)
{
  if (rig)
    {
      rig_cleanup (rig);
    }
}

void HamlibTransceiver::impl::error_check (int ret_code, QString const& doing) const
{
  if (RIG_OK != ret_code)
    {
      // IC8TEM-Claude (17/12, voce 479, IK0LYL, FTDX-10): rigerror () di Hamlib >= 4.5 e' tutto il buffer di debug con
      // la frase dell'errore in fondo; nel riquadro rosso (tagliato a 400 caratteri) restava solo il debug piu' vecchio
      // («rig_set_conf: ptt_share='1'»), che sembrava la causa. All'operatore la sola frase; il debug nel registro e
      // nei «Dettagli» (nbm::cat::lastHamlibDetails).
      auto const text = nbm::cat::splitHamlibError (ret_code, QString::fromLocal8Bit (rigerror (ret_code)));
      CAT_ERROR ("error: " << text.phrase.toStdString () << " while " << doing.toStdString ()
                 << (text.details.isEmpty () ? std::string {} : " | debug di Hamlib: " + QString {text.details}.replace (QLatin1Char ('\n'), QStringLiteral (" | ")).toStdString ()));
      nbm::cat::setLastHamlibDetails (text.details);
      QString message = tr ("Hamlib error: %1 while %2").arg (text.phrase).arg (doing);
      // registro di IK0LYL, 17/12 15:22:50 UTC: «serial port COM4 is already open» -> Access denied a ogni tentativo,
      // con la porta ancora tenuta dalla copia di NBMODES rimasta appesa nel driver. Si dice cosa fare.
      if (-RIG_EACCESS == ret_code || text.details.contains (QStringLiteral ("is already open")))
        message += tr (". The radio's port is held by another program, or by a copy of NBMODES that did not close: "
                       "unplug the radio's USB cable for a few seconds (or restart Windows).");
      throw error {message};
    }
}

std::tuple<vfo_t, vfo_t> HamlibTransceiver::impl::get_vfos (bool for_split, bool split_ptt_active) const
{
  if (get_vfo_works_ && rig_get_function_ptr (model_, RIG_FUNCTION_GET_VFO))
    {
      vfo_t v;
      error_check (rig_get_vfo (rig_.data (), &v), tr ("getting current VFO")); // has side effect of establishing current VFO inside hamlib
      CAT_TRACE ("rig_get_vfo VFO=" << rig_strvfo (v));

      vfo_roles_.observe_active_vfo (v, split_ptt_active);
    }
  else if (!for_split && set_vfo_works_ && rig_get_function_ptr (model_, RIG_FUNCTION_SET_VFO) && rig_get_function_ptr (model_, RIG_FUNCTION_SET_SPLIT_VFO))
    {
      // use VFO A/MAIN for main frequency and B/SUB for Tx
      // frequency if split since these type of radios can only
      // support this way around

      CAT_TRACE ("rig_set_vfo VFO=A/MAIN");
      error_check (rig_set_vfo (rig_.data (), rx_vfo (rig_.data ())), tr ("setting current VFO"));
    }
  // else only toggle available but VFOs should be substitutable 

  return resolve_vfos (for_split);
}

std::tuple<vfo_t, vfo_t> HamlibTransceiver::impl::resolve_vfos (bool for_split) const
{
  auto rx_vfo = ::rx_vfo (rig_.data ());
  auto tx_vfo = (WSJT_RIG_NONE_CAN_SPLIT || !is_dummy_) && for_split
    ? ::tx_vfo (rig_.data ())
    : rx_vfo;
  if (vfo_roles_.reversed ())
    {
      CAT_TRACE ("reversing VFOs");
    }

  auto vfos = vfo_roles_.resolve (rx_vfo, tx_vfo);
  CAT_TRACE ("RX VFO=" << rig_strvfo (std::get<0> (vfos)) << " TX VFO=" << rig_strvfo (std::get<1> (vfos)));
  return vfos;
}

void HamlibTransceiver::impl::set_conf (char const * item, char const * value)
{
  token_t token = rig_token_lookup (rig_.data (), item);
  if (RIG_CONF_END != token)	// only set if valid for rig model
    {
      error_check (rig_set_conf (rig_.data (), token, value), tr ("setting a configuration item"));
      // voce 926: il guardiano non accende e non spegne radio
      if (strncmp (item, "auto_power", 10) && !nbm::pttguard::addConf (guard_, item, value)) guard_complete_ = false;
    }
}

// IC8TEM-Claude (17/12, voce 479, IK0LYL): impostazioni che migliorano ma non servono (ptt_share, no_xchg): se il
// backend della radio le rifiuta si saltano con una riga nel registro, invece di un guasto che fa ripartire la
// riconnessione automatica all'infinito (ogni tentativo ricostruisce la radio e ritrova lo stesso rifiuto)
void HamlibTransceiver::impl::set_conf_optional (char const * item, char const * value)
{
  try
    {
      set_conf (item, value);
    }
  catch (std::exception const& e)
    {
      BOOST_LOG_SEV (*logger_, boost::log::trivial::warning)
        << "Hamlib: impostazione " << item << "=" << value << " non accettata da questa radio, si salta: " << e.what ();
    }
}

HamlibTransceiver::HamlibTransceiver (logger_type * logger,
                                      TransceiverFactory::PTTMethod ptt_type, QString const& ptt_port,
                                      QObject * parent)
  : PollingTransceiver {logger, 0, parent}
  , m_ {logger}
{
  if (!m_->rig_)
    {
      throw error {tr ("Hamlib initialisation error")};
    }
  switch (ptt_type)
    {
    case TransceiverFactory::PTT_method_VOX:
      m_->set_conf ("ptt_type", "None");
      break;

    case TransceiverFactory::PTT_method_CAT:
      // Use the default PTT_TYPE for the rig (defined in the Hamlib
      // rig back-end capabilities).
      break;

    case TransceiverFactory::PTT_method_DTR:
    case TransceiverFactory::PTT_method_RTS:
      if (!ptt_port.isEmpty ())
        {
#if defined (WIN32)
          m_->set_conf ("ptt_pathname", ("\\\\.\\" + ptt_port).toLatin1 ().data ());
#else
          m_->set_conf ("ptt_pathname", ptt_port.toLatin1 ().data ());
#endif
        }

      if (TransceiverFactory::PTT_method_DTR == ptt_type)
        {
          m_->set_conf ("ptt_type", "DTR");
        }
      else
        {
          m_->set_conf ("ptt_type", "RTS");
        }
      m_->set_conf_optional ("ptt_share", "1");   // voce 479: facoltativa
    }

  // do this late to allow any configuration option to be overriden
  load_user_settings ();
}

HamlibTransceiver::HamlibTransceiver (logger_type * logger,
                                      unsigned model_number,
                                      TransceiverFactory::ParameterPack const& params,
                                      QObject * parent)
  : PollingTransceiver {logger, params.poll_interval, parent}
  , m_ {logger, model_number, params}
{
  if (!m_->rig_)
    {
      throw error {tr ("Hamlib initialisation error")};
    }
  if (!m_->is_dummy_)
    {
      if (params.poll_interval & do__pwr) { do_pwr_ = true; do_swr_ = true; pwr_requested_ = true;}
      // IC8TEM-Claude (16/12, voce 413, IZ0BTV): «Accendi la radio all'avvio», come JTDX: Hamlib accende
      // da se' in rig_open (con le attese e i byte di risveglio del modello). Configuration mette il bit solo
      // alla prima apertura del CAT. auto_power_off invece mai: rig_close c'e' anche a ogni riavvio del CAT,
      // lo spegnimento passa da power_off (solo alla chiusura di NBMODES).
      if (params.poll_interval & rig__power)
        {
          if (rig_get_function_ptr (m_->model_, RIG_FUNCTION_SET_POWERSTAT))
            {
              // un rifiuto non deve impedire di aprire il CAT: solo un avviso nel log
              try
                {
                  m_->set_conf ("auto_power_on", "1");
                  LOG_LOG_LOCATION (this->logger (), info, "voce 413: accensione della radio chiesta all'apertura (Hamlib auto_power_on)");
                }
              catch (std::exception const& e)
                {
                  LOG_LOG_LOCATION (this->logger (), warning, "voce 413: Hamlib non accetta auto_power_on: " << e.what ());
                }
            }
          else
            {
              LOG_LOG_LOCATION (this->logger (), warning, "voce 413: questa radio in Hamlib non sa accendersi via CAT (set_powerstat assente)");
            }
        }

      switch (rig_get_caps_int (m_->model_, RIG_CAPS_PORT_TYPE))
        {
        case RIG_PORT_SERIAL:
          if (!params.serial_port.isEmpty ())
            {
              m_->set_conf ("rig_pathname", params.serial_port.toLatin1 ().data ());
            }
          m_->set_conf ("serial_speed", QByteArray::number (params.baud).data ());
          if (params.data_bits != TransceiverFactory::default_data_bits)
            {
              m_->set_conf ("data_bits", TransceiverFactory::seven_data_bits == params.data_bits ? "7" : "8");
            }
          if (params.stop_bits != TransceiverFactory::default_stop_bits)
            {
              m_->set_conf ("stop_bits", TransceiverFactory::one_stop_bit == params.stop_bits ? "1" : "2");
            }

          switch (params.handshake)
            {
            case TransceiverFactory::handshake_none: m_->set_conf ("serial_handshake", "None"); break;
            case TransceiverFactory::handshake_XonXoff: m_->set_conf ("serial_handshake", "XONXOFF"); break;
            case TransceiverFactory::handshake_hardware: m_->set_conf ("serial_handshake", "Hardware"); break;
            default: break;
            }

          if (params.force_dtr)
            {
              m_->set_conf ("dtr_state", params.dtr_high ? "ON" : "OFF");
            }
          if (params.force_rts)
            {
              if (TransceiverFactory::handshake_hardware != params.handshake)
                {
                  m_->set_conf ("rts_state", params.rts_high ? "ON" : "OFF");
                }
            }
          // NBMODES (1/12, registro IC-7300 13:19:48 UTC): una sola risposta persa del CI-V («Communication bus
          // error» dopo 1 s, con trame asincrone CI-V Transceive in mezzo) chiudeva il controllo della radio.
          // Hamlib riprova la lettura 3 volte invece di 1 prima di dare errore.
          try {m_->set_conf ("retry", "3");} catch (...) {}
          break;

        case RIG_PORT_NETWORK:
          if (!params.network_port.isEmpty ())
            {
              m_->set_conf ("rig_pathname", params.network_port.toLatin1 ().data ());
            }
          break;

        case RIG_PORT_USB:
          if (!params.usb_port.isEmpty ())
            {
              m_->set_conf ("rig_pathname", params.usb_port.toLatin1 ().data ());
            }
          break;

        default:
          throw error {tr ("Unsupported CAT type")};
          break;
        }
    }

  switch (params.ptt_type)
    {
    case TransceiverFactory::PTT_method_VOX:
      m_->set_conf ("ptt_type", "None");
      break;

    case TransceiverFactory::PTT_method_CAT:
      // Use the default PTT_TYPE for the rig (defined in the Hamlib
      // rig back-end capabilities).
      break;

    case TransceiverFactory::PTT_method_DTR:
    case TransceiverFactory::PTT_method_RTS:
      if (params.ptt_port.size ()
          && params.ptt_port != "None"
          && (m_->is_dummy_
              || RIG_PORT_SERIAL != rig_get_caps_int (m_->model_, RIG_CAPS_PORT_TYPE)
              || params.ptt_port != params.serial_port))
        {
#if defined (WIN32)
          m_->set_conf ("ptt_pathname", ("\\\\.\\" + params.ptt_port).toLatin1 ().data ());
#else
          m_->set_conf ("ptt_pathname", params.ptt_port.toLatin1 ().data ());
#endif
        }

      if (TransceiverFactory::PTT_method_DTR == params.ptt_type)
        {
          m_->set_conf ("ptt_type", "DTR");
        }
      else
        {
          m_->set_conf ("ptt_type", "RTS");
        }
      m_->set_conf_optional ("ptt_share", "1");   // voce 479: facoltativa
    }

  // Make Icom CAT split commands less glitchy
  // (30/11) con l'Hamlib di Windows l'IC-7300 rifiuta no_xchg: non e' un errore che deve fermare il CAT
  m_->set_conf_optional ("no_xchg", "1");

  // do this late to allow any configuration option to be overriden
  load_user_settings ();

  // would be nice to get events but not supported on Windows and also not on a lot of rigs
  // rig_set_freq_callback (m_->rig_.data (), &frequency_change_callback, this);
}

HamlibTransceiver::~HamlibTransceiver () = default;

void HamlibTransceiver::load_user_settings ()
{
  //
  // user defined Hamlib settings
  //
  auto settings_file_name = QStandardPaths::locate (QStandardPaths::AppConfigLocation
                                                    , "hamlib_settings.json");
  if (!settings_file_name.isEmpty ())
    {
      QFile settings_file {settings_file_name};
      qDebug () << "Using Hamlib settings file:" << settings_file_name;
      if (settings_file.open (QFile::ReadOnly))
        {
          QJsonParseError status;
          auto settings_doc = QJsonDocument::fromJson (settings_file.readAll (), &status);
          if (status.error)
            {
              throw error {tr ("Hamlib settings file error: %1 at character offset %2")
                             .arg (status.errorString ()).arg (status.offset)};
            }
          if (!settings_doc.isObject ())
            {
              throw error {tr ("Hamlib settings file error: top level must be a JSON object")};
            }
          auto const& settings = settings_doc.object ();

          //
          // configuration settings
          //
          auto const& config = settings["config"];
          if (!config.isUndefined ())
            {
              if (!config.isObject ())
                {
                  throw error {tr ("Hamlib settings file error: config must be a JSON object")};
                }
              auto const& config_list = config.toObject ();
              for (auto item = config_list.constBegin (); item != config_list.constEnd (); ++item)
                {
                  m_->set_conf (item.key ().toLocal8Bit ().constData ()
                                , (*item).toVariant ().toString ().toLocal8Bit ().constData ());
                }
            }
        }
    }
}

int HamlibTransceiver::do_start ()
{
  CAT_TRACE ("starting: " << rig_get_caps_cptr (m_->model_, RIG_CAPS_MFG_NAME_CPTR)
             << ": " << rig_get_caps_cptr (m_->model_, RIG_CAPS_MODEL_NAME_CPTR));

  nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::Port);   // voce 556
  token_t token = rig_token_lookup (m_->rig_.data (), "client");
  if (RIG_CONF_END != token)	// only set if valid for rig model
    {
      rig_set_conf (m_->rig_.data (), token, "WSJTX");
    }

  m_->error_check (rig_open (m_->rig_.data ()), tr ("opening connection to rig"));
  m_->rig_open_ = true;

  // A rig receives wherever it transmits, so the transmit ranges are added.
  // Hamlib (4.7.2 in our builds) swaps the second caps lists in when the first
  // receive list is empty, so for backends that fill only the second lists
  // rx_range_list holds the transmit bands alone. The "None" rig controls no
  // radio, so it reports no ranges.
  RigFrequency::Ranges tuning_ranges;
  if (RIG_MODEL_DUMMY != m_->rig_.data ()->caps->rig_model)
    {
      auto const * rig_state = HAMLIB_STATE (m_->rig_.data ());
      for (auto const * range_list : {rig_state->rx_range_list, rig_state->tx_range_list})
        {
          for (int i = 0; i < HAMLIB_FRQRANGESIZ && !RIG_IS_FRNG_END (range_list[i]); ++i)
            {
              if (range_list[i].startf >= 0 && range_list[i].endf >= range_list[i].startf)
                tuning_ranges.push_back ({static_cast<Frequency> (std::llround (range_list[i].startf)),
                                          static_cast<Frequency> (std::llround (range_list[i].endf))});
            }
        }
    }
  update_tuning_ranges (tuning_ranges);

  // reset dynamic state
  m_->one_VFO_ = false;
  m_->vfo_roles_.reset ();
  m_->freq_query_works_ = rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_FREQ);
  m_->mode_query_works_ = rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_MODE);
  m_->split_query_works_ = rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_SPLIT_VFO);
  m_->tickle_hamlib_ = false;
  m_->get_vfo_works_ = true;
  m_->set_vfo_works_ = true;
  m_->satmode_ = false;   // voce 660
  m_->voice_usb_ = false;
  m_->voice_lsb_ = false;
  m_->tx_mode_done_ = UNK;
  do_pwr_ &= (!m_->is_dummy_ && rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_LEVEL) && (rig_get_caps_int (m_->model_, RIG_CAPS_HAS_GET_LEVEL) & RIG_LEVEL_RFPOWER_METER_WATTS) == RIG_LEVEL_RFPOWER_METER_WATTS);
  do_swr_ &= (!m_->is_dummy_ && rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_LEVEL) && (rig_get_caps_int (m_->model_, RIG_CAPS_HAS_GET_LEVEL) & RIG_LEVEL_SWR) == RIG_LEVEL_SWR);
  // NBMODES (voce 47): il cursore Potenza c'e' solo se la radio legge e scrive RIG_LEVEL_RFPOWER.
  // Qui non si legge ne' si scrive nulla: la lettura arriva con query_rf_power.
  rf_power_ok_ = !m_->is_dummy_ && !m_->ptt_only_
    && rig_has_get_level (m_->rig_.data (), RIG_LEVEL_RFPOWER)
    && rig_has_set_level (m_->rig_.data (), RIG_LEVEL_RFPOWER);
  // IC8TEM-Claude (18/12, voce 504, IU8MHG: col FT-847 il cursore Potenza spariva senza spiegazione): radio aperta
  // via CAT che non accetta RIG_LEVEL_RFPOWER = scritta al posto del cursore (Transceiver/NbmRfPowerLevel.hpp)
  rf_power_fixed_ = !m_->is_dummy_ && !m_->ptt_only_ && !rf_power_ok_;
  // IC8TEM-Claude (18/12, voce 504, IU8MHG: «POWER: 0mWatts» anche in TX su 144,174 MHz; IC8TEM: in JTDX la
  // potenza si legge): l'FT-847 non ha wattmetro in Hamlib, ha il misuratore PO/ALC dello stato TX (0xF7), che la
  // Hamlib ufficiale da' come RIG_LEVEL_ALC. Come JTDX: in TX lo si legge e lo si passa in watt con la tabella
  // del fork Hamlib di JTDX. Nessun comando in piu' in ricezione; 0xF7 e' solo una domanda, non accende la TX.
  tx_wanted_ = false;
  ft847_po_meter_ = !m_->is_dummy_ && !m_->ptt_only_
    && nbm::ft847::usesPoMeter (static_cast<unsigned> (m_->model_), pwr_requested_, do_pwr_,
                                rig_has_get_level (m_->rig_.data (), RIG_LEVEL_ALC));
  if (ft847_po_meter_)
    CAT_INFO ("voce 504: FT-847, potenza in TX letta dal misuratore PO/ALC (stato TX 0xF7, tasto METER della radio su PO)");
  else if (nbm::ft847::kModel == static_cast<unsigned> (m_->model_) && !pwr_requested_)
    CAT_INFO ("voce 504: FT-847, potenza in TX non letta: casella «Leggere e visualizzare PWR e SWR» non spuntata");

  nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::Vfo);   // voce 556
  // the Net rigctl back end promises all functions work but we must
  // test get_vfo as it determines our strategy for Icom rigs
  vfo_t vfo;
  int rc = rig_get_vfo (m_->rig_.data (), &vfo);
  if (-RIG_ENAVAIL == rc || -RIG_ENIMPL == rc)
    {
      m_->get_vfo_works_ = false;
      // determine if the rig uses single VFO addressing i.e. A/B and
      // no get_vfo function
      if (has_vfo (m_->rig_.data (), RIG_VFO_B))
        {
          m_->one_VFO_ = true;
        }
    }
  else
    {
      m_->error_check (rc, "testing getting current VFO");
    }

  // IC8TEM-Claude (22/12, voce 660, IC8TEM): Icom rimasta in modalita' satellite. L'IC-9700 li' rifiuta i comandi 25 e 26, e Hamlib
  // passa a 03 e 04 solo dopo aver letto quella modalita': senza questa domanda il CAT caduto durante un passaggio non si riapriva
  // piu'. Niente prove sull'altro VFO: Main riceve e Sub trasmette
  int satmode_on {0};
  if (satmode_rig () && RIG_OK == rig_get_func (m_->rig_.data (), RIG_VFO_CURR, RIG_FUNC_SATMODE, &satmode_on) && satmode_on)
    {
      satellite_found_on ();
      m_->satmode_ = true;
      satmode_select (false);
      freq_t f;
      rmode_t m;
      pbwidth_t w;
      m_->error_check (rig_get_freq (m_->rig_.data (), RIG_VFO_CURR, &f), tr ("getting current frequency"));
      update_rx_frequency (std::round (f));
      m_->error_check (rig_get_mode (m_->rig_.data (), RIG_VFO_CURR, &m, &w), tr ("getting current mode"));
      update_mode (HamlibMode::from_hamlib (m));
    }
  else if ((WSJT_RIG_NONE_CAN_SPLIT || !m_->is_dummy_)
      && rig_get_function_ptr (m_->model_, RIG_FUNCTION_SET_SPLIT_VFO)) // if split is possible do some extra setup
    {
      freq_t f1;
      freq_t f2;
      rmode_t m {RIG_MODE_USB};
      rmode_t mb;
      pbwidth_t w {RIG_PASSBAND_NORMAL};
      pbwidth_t wb;
      if (m_->freq_query_works_ && m_->mode_query_works_
          && (!m_->get_vfo_works_ || !rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_VFO)))
        {
          // Icom have deficient CAT protocol with no way of reading which
          // VFO is selected or if SPLIT is selected so we have to simply
          // assume it is as when we started by setting at open time right
          // here. We also gather/set other initial state.
          m_->error_check (rig_get_freq (m_->rig_.data (), RIG_VFO_CURR, &f1), tr ("getting current frequency"));
          f1 = std::round (f1);
          CAT_TRACE ("current frequency=" << f1);

          m_->error_check (rig_get_mode (m_->rig_.data (), RIG_VFO_CURR, &m, &w), tr ("getting current mode"));
          CAT_TRACE ("current mode=" << rig_strrmode (m) << " bw=" << w);

          if (!rig_get_function_ptr (m_->model_, RIG_FUNCTION_SET_VFO))
            {
              CAT_TRACE ("rig_vfo_op TOGGLE");
              rc = rig_vfo_op (m_->rig_.data (), RIG_VFO_CURR, RIG_OP_TOGGLE);
            }
          else
            {
              CAT_TRACE ("rig_set_vfo to other VFO");
              rc = rig_set_vfo (m_->rig_.data (), tx_vfo (m_->rig_.data ()));
              if (-RIG_ENAVAIL == rc || -RIG_ENIMPL == rc)
                {
                  // if we are talking to netrigctl then toggle VFO op
                  // may still work
                  CAT_TRACE ("rig_vfo_op TOGGLE");
                  rc = rig_vfo_op (m_->rig_.data (), RIG_VFO_CURR, RIG_OP_TOGGLE);
                }
            }
          if (-RIG_ENAVAIL == rc || -RIG_ENIMPL == rc)
            {
              // we are probably dealing with rigctld so we do not
              // have completely accurate rig capabilities
              m_->set_vfo_works_ = false;
              m_->one_VFO_ = false; // we do not need single VFO addressing
            }
          else
            {
              m_->error_check (rc, tr ("exchanging VFOs"));
            }

          if (m_->set_vfo_works_)
            {
              // without the above we cannot proceed but we know we
              // are on VFO A and that will not change so there's no
              // need to execute this block
              m_->error_check (rig_get_freq (m_->rig_.data (), RIG_VFO_CURR, &f2), tr ("getting other VFO frequency"));
              f2 = std::round (f2);
              CAT_TRACE ("rig_get_freq other frequency=" << f2);

              m_->error_check (rig_get_mode (m_->rig_.data (), RIG_VFO_CURR, &mb, &wb), tr ("getting other VFO mode"));
              CAT_TRACE ("rig_get_mode other mode=" << rig_strrmode (mb) << " bw=" << wb);

              update_other_frequency (f2);

              if (!rig_get_function_ptr (m_->model_, RIG_FUNCTION_SET_VFO))
                {
                  CAT_TRACE ("rig_vfo_op TOGGLE");
                  m_->error_check (rig_vfo_op (m_->rig_.data (), RIG_VFO_CURR, RIG_OP_TOGGLE), tr ("exchanging VFOs"));
                }
              else
                {
                  CAT_TRACE ("rig_set_vfo A/MAIN");
                  m_->error_check (rig_set_vfo (m_->rig_.data (), rx_vfo (m_->rig_.data ())), tr ("setting current VFO"));
                }

              if (f1 != f2 || m != mb || w != wb)	// we must have started with MAIN/A
                {
                  update_rx_frequency (f1);
                }
              else
                {
                  m_->error_check (rig_get_freq (m_->rig_.data (), RIG_VFO_CURR, &f1), tr ("getting frequency"));
                  f1 = std::round (f1);
                  CAT_TRACE ("rig_get_freq frequency=" << f1);

                  m_->error_check (rig_get_mode (m_->rig_.data (), RIG_VFO_CURR, &m, &w), tr ("getting mode"));
                  CAT_TRACE ("rig_get_mode mode=" << rig_strrmode (m) << " bw=" << w);

                  update_rx_frequency (f1);
                }
            }

          // TRACE_CAT ("rig_set_split_vfo split off");
          // m_->error_check (rig_set_split_vfo (m_->rig_.data (), RIG_VFO_CURR, RIG_SPLIT_OFF, RIG_VFO_CURR), tr ("setting split off"));
          // update_split (false);
        }
      else
        {
          vfo_t v {RIG_VFO_A};  // assume RX always on VFO A/MAIN

          if (m_->get_vfo_works_ && rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_VFO))
            {
              m_->error_check (rig_get_vfo (m_->rig_.data (), &v), tr ("getting current VFO")); // has side effect of establishing current VFO inside hamlib
              CAT_TRACE ("rig_get_vfo current VFO=" << rig_strvfo (v));
            }

          m_->vfo_roles_.observe_active_vfo (v, false);

          if (m_->mode_query_works_ && !(rig_get_caps_int (m_->model_, RIG_CAPS_TARGETABLE_VFO) & RIG_TARGETABLE_MODE))
            {
              if (RIG_OK == rig_get_mode (m_->rig_.data (), RIG_VFO_CURR, &m, &w))
                {
                  CAT_TRACE ("rig_get_mode current mode=" << rig_strrmode (m) << " bw=" << w);
                }
              else
                {
                  m_->mode_query_works_ = false;
                  // Some rigs (HDSDR) don't have a working way of
                  // reporting MODE so we give up on mode queries -
                  // sets will still cause an error
                  CAT_TRACE ("rig_get_mode can't do on this rig");
                }
            }
        }
      update_mode (HamlibMode::from_hamlib (m));
    }

  m_->tickle_hamlib_ = true;

  if (m_->is_dummy_ && !m_->ptt_only_ && impl::dummy_frequency_)
    {
      // return to where last dummy instance was
      // TODO: this is going to break down if multiple dummy rigs are used
      rig_set_freq (m_->rig_.data (), RIG_VFO_CURR, impl::dummy_frequency_);
      update_rx_frequency (impl::dummy_frequency_);
      if (RIG_MODE_NONE != impl::dummy_mode_)
        {
          rig_set_mode (m_->rig_.data (), RIG_VFO_CURR, impl::dummy_mode_, RIG_PASSBAND_NOCHANGE);
          update_mode (HamlibMode::from_hamlib (impl::dummy_mode_));
        }
    }

#if HAVE_HAMLIB_CACHING || HAVE_HAMLIB_OLD_CACHING
  // we must disable Hamlib caching because it lies about frequency
  // for less than 1 Hz resolution rigs
  auto orig_cache_timeout = rig_get_cache_timeout_ms (m_->rig_.data (), HAMLIB_CACHE_ALL);
  rig_set_cache_timeout_ms (m_->rig_.data (), HAMLIB_CACHE_ALL, 0);
#endif

  nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::Resolution);   // voce 556
  int resolution {0};
  if (m_->freq_query_works_)
    {
      freq_t current_frequency;
      m_->error_check (rig_get_freq (m_->rig_.data (), RIG_VFO_CURR, &current_frequency), tr ("getting current VFO frequency"));
      current_frequency = std::round (current_frequency);
      Frequency f = current_frequency;
      if (f && !(f % 10))
        {
          auto test_frequency = f - f % 100 + 55;
          m_->error_check (rig_set_freq (m_->rig_.data (), RIG_VFO_CURR, test_frequency), tr ("setting frequency"));
          freq_t new_frequency;
          m_->error_check (rig_get_freq (m_->rig_.data (), RIG_VFO_CURR, &new_frequency), tr ("getting current VFO frequency"));
          new_frequency = std::round (new_frequency);
          switch (static_cast<Radio::FrequencyDelta> (new_frequency - test_frequency))
            {
            case -5: resolution = -1; break;  // 10Hz truncated
            case 5: resolution = 1; break;    // 10Hz rounded
            case -15: resolution = -2; break; // 20Hz truncated
            case -55: resolution = -3; break; // 100Hz truncated
            case 45: resolution = 3; break;   // 100Hz rounded
            }
          if (1 == resolution)      // may be 20Hz rounded
            {
              test_frequency = f - f % 100 + 51;
              m_->error_check (rig_set_freq (m_->rig_.data (), RIG_VFO_CURR, test_frequency), tr ("setting frequency"));
              m_->error_check (rig_get_freq (m_->rig_.data (), RIG_VFO_CURR, &new_frequency), tr ("getting current VFO frequency"));
              if (9 == static_cast<Radio::FrequencyDelta> (new_frequency - test_frequency))
                {
                  resolution = 2;   // 20Hz rounded
                }
            }
          m_->error_check (rig_set_freq (m_->rig_.data (), RIG_VFO_CURR, current_frequency), tr ("setting frequency"));
        }
    }
  else
    {
      resolution = -1;          // best guess
    }

#if HAVE_HAMLIB_CACHING || HAVE_HAMLIB_OLD_CACHING
  // revert Hamlib cache timeout
  rig_set_cache_timeout_ms (m_->rig_.data (), HAMLIB_CACHE_ALL, orig_cache_timeout);
#endif

  nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::FirstRead);   // voce 556
  do_poll ();

  CAT_TRACE ("finished start " << state () << " reversed=" << m_->vfo_roles_.reversed () << " resolution=" << resolution);
  return resolution;
}

void HamlibTransceiver::do_stop ()
{
  rf_power_ok_ = false;
  rf_power_fixed_ = false;   // voce 504
  ft847_po_meter_ = false;   // voce 504
  tx_wanted_ = false;        // voce 504
  if (m_->rig_open_ && m_->is_dummy_ && !m_->ptt_only_)
    {
      freq_t frequency;
      if (RIG_OK == rig_get_freq (m_->rig_.data (), RIG_VFO_CURR, &frequency))
        impl::dummy_frequency_ = std::round (frequency);
      if (m_->mode_query_works_)
        {
          rmode_t mode;
          pbwidth_t width;
          if (RIG_OK == rig_get_mode (m_->rig_.data (), RIG_VFO_CURR, &mode, &width))
            impl::dummy_mode_ = mode;
        }
    }
  // voce 413: spegnimento armato da power_off (solo alla chiusura di NBMODES), dopo il ritorno in ricezione
  // fatto da TransceiverBase::shutdown e prima di chiudere la porta
  if (power_off_armed_ && m_->rig_ && !m_->is_dummy_ && !m_->ptt_only_)
    {
      auto const rc = rig_set_powerstat (m_->rig_.data (), RIG_POWER_OFF);
      if (RIG_OK == rc)
        CAT_INFO ("voce 413: comando di spegnimento mandato alla radio alla chiusura di NBMODES");
      else
        CAT_WARNING ("voce 413: spegnimento via CAT non riuscito: " << rigerror (rc));
    }
  power_off_armed_ = false;
  if (m_->rig_)
    {
      rig_close (m_->rig_.data ());
      m_->rig_open_ = false;
    }

  CAT_TRACE ("state: " << state () << " reversed=" << m_->vfo_roles_.reversed ());
}

bool HamlibTransceiver::mode_readback_expected () const
{
  return m_->mode_query_works_;
}

bool HamlibTransceiver::frequency_readback_expected (RigFrequency::Path path, Frequency target) const
{
  if (!m_->freq_query_works_) return false;
  if (path == RigFrequency::Path::Rx) return !state ().ptt () || !state ().split ();
  if (m_->satmode_) return false;   // voce 660: il Sub si legge solo spostandosi dalla ricezione, si scrive e basta
  return target && (WSJT_RIG_NONE_CAN_SPLIT || !m_->is_dummy_) && !m_->one_VFO_
    && (rig_get_caps_int (m_->model_, RIG_CAPS_TARGETABLE_VFO) & RIG_TARGETABLE_FREQ);
}

void HamlibTransceiver::do_frequency (Frequency f, MODE m, bool no_ignore)
{
  CAT_TRACE ("f: " << f << " mode: " << m << " reversed: " << m_->vfo_roles_.reversed ());
  if (m_->satmode_) return satmode_frequency (f, m, no_ignore);   // voce 660

  // only change when receiving or simplex or direct VFO addressing
  // unavailable or forced
  if (!state ().ptt () || !state ().split () || !m_->one_VFO_ || no_ignore)
    {
      vfo_t tx_mode_vfo = RIG_VFO_NONE;
      std::tuple<vfo_t, vfo_t> vfos {RIG_VFO_CURR, RIG_VFO_NONE};
      if (state ().split () && m_->mode_query_works_ && UNK != m)
        {
          // During split TX the active VFO can be TX; retain the established roles.
          vfos = state ().ptt ()
            ? m_->resolve_vfos (true)
            : m_->get_vfos (true, false);
          tx_mode_vfo = std::get<1> (vfos);
        }
      // for the 1st time as a band change may cause a recalled mode to be
      // set
      vfo_t target_vfo = RIG_VFO_CURR;
      if (!has_vfo (m_->rig_.data (), RIG_VFO_B))
        {
          target_vfo = RIG_VFO_MAIN; // no VFO A/B so force to Rx on MAIN
        }
      m_->error_check (rig_set_freq (m_->rig_.data (), target_vfo, f), tr ("setting frequency"));
      update_rx_frequency (f);

      if (m_->mode_query_works_ && UNK != m)
        {
          rmode_t current_mode;
          pbwidth_t current_width;
          auto new_mode = rig_mode (m);
          m_->error_check (HamlibMode::get_uncached_mode (m_->rig_.data (), target_vfo, &current_mode, &current_width), tr ("getting current VFO mode"));
          CAT_TRACE ("rig_get_mode mode=" << rig_strrmode (current_mode) << " bw=" << current_width);

          if (mode_change_required (m, current_mode))
            {
              CAT_TRACE ("rig_set_mode mode=" << rig_strrmode (new_mode));
              m_->error_check (rig_set_mode (m_->rig_.data (), target_vfo, new_mode,
                                             HamlibMode::data_width (m_->rig_->caps->rig_model, new_mode, current_mode)),   // voce 557
                               tr ("setting current VFO mode"));

              // for the 2nd time because a mode change may have caused a
              // frequency change
              // (voce 557: sulla stessa banda di prima; con RIG_VFO_CURR e il Sub scelto si spostava il Sub)
              m_->error_check (rig_set_freq (m_->rig_.data (), target_vfo, f), tr ("setting frequency"));

              // for the second time because some rigs change mode according
              // to frequency such as the TS-2000 auto mode setting
              CAT_TRACE ("rig_set_mode mode=" << rig_strrmode (new_mode));
              m_->error_check (rig_set_mode (m_->rig_.data (), target_vfo, new_mode, RIG_PASSBAND_NOCHANGE), tr ("setting current VFO mode"));
            }
          if (state ().split () && satellite ().active && mode_on_chosen_vfo_only ()) tx_vfo_mode (vfos, satellite_tx_mode (m));   // voce 660
          else if (state ().split ())
            {
              rmode_t tx_mode;
              pbwidth_t tx_width;
              auto rc = rig_get_mode (m_->rig_.data (), tx_mode_vfo, &tx_mode, &tx_width);
              auto const tx_wanted = satellite_tx_mode (m);   // voce 660: col satellite puo' essere diverso da m
              if (RIG_OK != rc || mode_change_required (tx_wanted, tx_mode))
                {
                  rc = rig_set_mode (m_->rig_.data (), tx_mode_vfo, rig_mode (tx_wanted), RIG_PASSBAND_NOCHANGE);
                }
              if (RIG_OK == rc) tx_mode_done (tx_wanted);
            }
          update_mode (m);
        }
    }
  else defer_frequency (RigFrequency::Path::Rx);
}

void HamlibTransceiver::do_tx_frequency (Frequency tx, MODE mode, bool no_ignore)
{
  CAT_TRACE ("txf: " << tx << " reversed: " << m_->vfo_roles_.reversed ());
  if (m_->satmode_) return satmode_tx_frequency (tx, mode, no_ignore);   // voce 660
  mode = tx_mode_wanted (mode);   // voce 660: senza satellite resta com'e'

  if (WSJT_RIG_NONE_CAN_SPLIT || !m_->is_dummy_) // split is meaningless if you can't see it
    {
      auto split = tx ? RIG_SPLIT_ON : RIG_SPLIT_OFF;
      auto vfos = m_->get_vfos (tx, state ().ptt () && state ().split ());
      // auto rx_vfo = std::get<0> (vfos); // or use RIG_VFO_CURR
      auto tx_vfo = std::get<1> (vfos);

      if (tx)
        {
          // Doing set split for the 1st of two times, this one
          // ensures that the internal Hamlib state is correct
          // otherwise rig_set_split_freq() will target the wrong VFO
          // on some rigs

          if (m_->tickle_hamlib_)
            {
              // This potentially causes issues with the Elecraft K3
              // which will block setting split mode when it deems
              // cross mode split operation not possible. There's not
              // much we can do since the Hamlib Library needs this
              // call at least once to establish the Tx VFO. Best we
              // can do is only do this once per session.
              CAT_TRACE ("rig_set_split_vfo split=" << split);
              auto rc = rig_set_split_vfo (m_->rig_.data (), RIG_VFO_CURR, split, tx_vfo);
              if (tx || (-RIG_ENAVAIL != rc && -RIG_ENIMPL != rc))
                {
                  // On rigs that can't have split controlled only throw an
                  // exception when an error other than command not accepted
                  // is returned when trying to leave split mode. This allows
                  // fake split mode and non-split mode to work without error
                  // on such rigs without having to know anything about the
                  // specific rig.
                  m_->error_check (rc, tr ("setting/unsetting split mode"));
                }
              m_->tickle_hamlib_ = false;
              update_split (tx);
            }

          // just change current when transmitting with single VFO
          // addressing
          if (state ().ptt () && m_->one_VFO_)
            {
              CAT_TRACE ("rig_set_split_vfo split=" << split);
              m_->error_check (rig_set_split_vfo (m_->rig_.data (), RIG_VFO_CURR, split, tx_vfo), tr ("setting split mode"));

              m_->error_check (rig_set_freq (m_->rig_.data (), RIG_VFO_CURR, tx), tr ("setting frequency"));

              if (UNK != mode && m_->mode_query_works_)
                {
                  rmode_t current_mode;
                  pbwidth_t current_width;
                  auto new_mode = rig_mode (mode);
                  m_->error_check (rig_get_mode (m_->rig_.data (), RIG_VFO_CURR, &current_mode, &current_width), tr ("getting current VFO mode"));
                  CAT_TRACE ("rig_get_mode mode=" << rig_strrmode (current_mode) << " bw=" << current_width);

                  if (mode_change_required (mode, current_mode))
                    {
                      CAT_TRACE ("rig_set_mode mode=" << rig_strrmode (new_mode));
                      m_->error_check (rig_set_mode (m_->rig_.data (), RIG_VFO_CURR, new_mode, RIG_PASSBAND_NOCHANGE), tr ("setting current VFO mode"));
                    }
                  tx_mode_done (mode);
                }
              update_other_frequency (tx);
            }
          else if (!m_->one_VFO_ || no_ignore)   // if not single VFO addressing and not forced
            {
              hamlib_tx_vfo_fixup fixup (m_->rig_.data (), tx_vfo);
              if (satellite ().active && mode_on_chosen_vfo_only ())   // voce 660
                {
                  tx_vfo_mode (vfos, mode);
                  mode = UNK;
                }
              if (UNK != mode)
                {
                  auto new_mode = rig_mode (mode);
                  rmode_t current_mode;
                  pbwidth_t current_width;
                  int rc;
                  if (state ().split ())
                    {
                      rc = rig_get_split_mode (m_->rig_.data (), RIG_VFO_CURR, &current_mode, &current_width);
                    }
                  else
                    {
                      rc = rig_get_mode (m_->rig_.data (), tx_vfo, &current_mode, &current_width);
                    }
                  if (RIG_OK == rc && HamlibMode::satisfies_request (new_mode, current_mode))
                    {
                      new_mode = current_mode;
                    }
                  CAT_TRACE ("rig_set_split_freq_mode freq=" << tx
                             << " mode = " << rig_strrmode (new_mode));
                  m_->error_check (rig_set_split_freq_mode (m_->rig_.data (), RIG_VFO_CURR, tx, new_mode, RIG_PASSBAND_NOCHANGE), tr ("setting split TX frequency and mode"));
                  tx_mode_done (mode);
                }
              else
                {
                  CAT_TRACE ("rig_set_split_freq freq=" << tx);
                  m_->error_check (rig_set_split_freq (m_->rig_.data (), RIG_VFO_CURR, tx), tr ("setting split TX frequency"));
                }
              // Enable split last since some rigs (Kenwood for one) come out
              // of split when you switch RX VFO (to set split mode above for
              // example). Also the Elecraft K3 will refuse to go to split
              // with certain VFO A/B mode combinations.
              CAT_TRACE ("rig_set_split_vfo split=" << split);
              m_->error_check (rig_set_split_vfo (m_->rig_.data (), RIG_VFO_CURR, split, tx_vfo), tr ("setting split mode"));
              update_other_frequency (tx);
              update_split (tx);
            }
          else defer_frequency (RigFrequency::Path::Tx);
        }
      else
        {
          // Disable split
          CAT_TRACE ("rig_set_split_vfo split=" << split);
          auto rc = rig_set_split_vfo (m_->rig_.data (), RIG_VFO_CURR, split, tx_vfo);
          if (tx || (-RIG_ENAVAIL != rc && -RIG_ENIMPL != rc))
            {
              // On rigs that can't have split controlled only throw an
              // exception when an error other than command not accepted
              // is returned when trying to leave split mode. This allows
              // fake split mode and non-split mode to work without error
              // on such rigs without having to know anything about the
              // specific rig.
              m_->error_check (rc, tr ("setting/unsetting split mode"));
            }
          update_other_frequency (tx);
          update_split (tx);
        }
    }
  else defer_frequency (RigFrequency::Path::Tx);
}

void HamlibTransceiver::do_mode (MODE mode)
{
  CAT_TRACE (mode);
  if (m_->satmode_)   // voce 660
    {
      if (state ().ptt ()) return;   // mai in trasmissione: il modo resta da fare, lo rimanda il prossimo comando
      satmode_select (false);
      satmode_mode (mode);
      auto const tx_wanted = satellite_tx_mode (mode);
      if (state ().split () && tx_wanted != m_->tx_mode_done_)
        satmode_tx_frequency (state ().tx_frequency (), mode, false);
      update_mode (mode);
      return;
    }

  auto vfos = m_->get_vfos (state ().split (), state ().ptt () && state ().split ());
  // auto rx_vfo = std::get<0> (vfos);
  auto tx_vfo = std::get<1> (vfos);

  rmode_t current_mode;
  pbwidth_t current_width;
  auto new_mode = rig_mode (mode);

  vfo_t target_vfo = RIG_VFO_CURR;
  if (!has_vfo (m_->rig_.data (), RIG_VFO_B))
    {
      target_vfo = RIG_VFO_MAIN; // no VFO A/B so force to Rx on MAIN
    }

  // only change when receiving or simplex if direct VFO addressing unavailable
  if (!(state ().ptt () && state ().split () && m_->one_VFO_))
    {
      m_->error_check (rig_get_mode (m_->rig_.data (), target_vfo, &current_mode, &current_width), tr ("getting current VFO mode"));
      CAT_TRACE ("rig_get_mode mode=" << rig_strrmode (current_mode) << " bw=" << current_width);

      if (mode_change_required (mode, current_mode))
        {
          CAT_TRACE ("rig_set_mode mode=" << rig_strrmode (new_mode));
          m_->error_check (rig_set_mode (m_->rig_.data (), target_vfo, new_mode,
                                         HamlibMode::data_width (m_->rig_->caps->rig_model, new_mode, current_mode)),   // voce 557
                           tr ("setting current VFO mode"));
        }
    }

  // just change current when transmitting split with one VFO mode
  auto const tx_wanted = satellite_tx_mode (mode);   // voce 660: col satellite puo' essere diverso da mode
  new_mode = rig_mode (tx_wanted);
  if (satellite ().active && mode_on_chosen_vfo_only ())
    {
      if (state ().split ()) tx_vfo_mode (vfos, tx_wanted);
    }
  else if (state ().ptt () && state ().split () && m_->one_VFO_)
    {
      m_->error_check (rig_get_mode (m_->rig_.data (), RIG_VFO_CURR, &current_mode, &current_width), tr ("getting current VFO mode"));
      CAT_TRACE ("rig_get_mode mode=" << rig_strrmode (current_mode) << " bw=" << current_width);

      if (mode_change_required (tx_wanted, current_mode))
        {
          CAT_TRACE ("rig_set_mode mode=" << rig_strrmode (new_mode));
          m_->error_check (rig_set_mode (m_->rig_.data (), RIG_VFO_CURR, new_mode, RIG_PASSBAND_NOCHANGE), tr ("setting current VFO mode"));
        }
      tx_mode_done (tx_wanted);
    }
  else if (state ().split () && !m_->one_VFO_)
    {
      m_->error_check (rig_get_split_mode (m_->rig_.data (), RIG_VFO_CURR, &current_mode, &current_width), tr ("getting split TX VFO mode"));
      CAT_TRACE ("rig_get_split_mode mode=" << rig_strrmode (current_mode) << " bw=" << current_width);

      if (mode_change_required (tx_wanted, current_mode))
        {
          CAT_TRACE ("rig_set_split_mode mode=" << rig_strrmode (new_mode));
          hamlib_tx_vfo_fixup fixup (m_->rig_.data (), tx_vfo);
          m_->error_check (rig_set_split_mode (m_->rig_.data (), RIG_VFO_CURR, new_mode, RIG_PASSBAND_NOCHANGE), tr ("setting split TX VFO mode"));
        }
      tx_mode_done (tx_wanted);
    }
  update_mode (mode);
}

// IC8TEM-Claude (22/12, voce 660, IC8TEM: QO-100 e RS-44). RS-44 inverte la banda laterale: discesa in USB, salita in LSB,
// quindi i due VFO hanno modi diversi. Le funzioni qui sotto servono solo con una banda satellite scelta; senza, rig_mode e
// mode_change_required sono quelle di HamlibMode e tx_mode_wanted lascia il modo com'e'
rmode_t HamlibTransceiver::rig_mode (MODE mode) const
{
  return HamlibMode::to_hamlib (m_->for_rig (mode));
}

bool HamlibTransceiver::mode_change_required (MODE requested, rmode_t current) const
{
  return HamlibMode::change_required (m_->for_rig (requested), current);
}

// Una radio senza modi dati legge USB quando il programma le ha chiesto DIG_U: e' quello che voleva, non un cambio
// dell'operatore (RadioModePolicy)
auto HamlibTransceiver::mode_read (rmode_t mode) const -> MODE
{
  auto const read = HamlibMode::from_hamlib (mode);
  auto const asked = satellite ().rx;
  return m_->for_rig (asked) == read ? asked : read;
}

// Col satellite il modo di trasmissione si scrive quando arriva un comando con il modo, o se non e' ancora stato messo: le
// correzioni del Doppler (senza modo) mandano solo la frequenza
auto HamlibTransceiver::tx_mode_wanted (MODE mode) const -> MODE
{
  if (!satellite ().active || UNK == satellite ().tx) return mode;
  return UNK != mode || m_->tx_mode_done_ != satellite ().tx ? satellite ().tx : UNK;
}

void HamlibTransceiver::tx_mode_done (MODE mode)
{
  m_->tx_mode_done_ = mode;
  if (satellite ().active) satellite_residue ().tx = mode;
}

int HamlibTransceiver::set_mode_or_voice (vfo_t vfo, MODE mode)
{
  auto rc = rig_set_mode (m_->rig_.data (), vfo, rig_mode (mode), RIG_PASSBAND_NOCHANGE);
  if (RIG_OK != rc && without_data (mode) != mode && m_->for_rig (mode) == mode)
    {
      m_->voice_usb_ = m_->voice_lsb_ = true;
      CAT_INFO ("satellite: la radio non accetta " << rig_strrmode (HamlibMode::to_hamlib (mode)) << ", uso USB e LSB");
      rc = rig_set_mode (m_->rig_.data (), vfo, rig_mode (mode), RIG_PASSBAND_NOCHANGE);
    }
  return rc;
}

// Le Kenwood (TS-2000) cambiano il modo solo sul VFO scelto. Per l'altro VFO Hamlib 4.7.2 si fida di una risposta IF tenuta
// mezzo secondo: con due modi diversi il modo finiva sul VFO di ricezione e i due VFO restavano scambiati, cioe' si
// riceveva sulla salita. Per le bande satellite si va sul VFO di trasmissione, si mette il modo e si torna
bool HamlibTransceiver::mode_on_chosen_vfo_only () const
{
  auto const * caps = m_->rig_->caps;
  return !m_->one_VFO_ && caps->set_vfo && !caps->set_split_mode && !caps->set_split_freq_mode
    && !(caps->targetable_vfo & RIG_TARGETABLE_MODE);
}

// here: VFO a cui tornare; expected: se c'e', il modo si cambia solo se il VFO e' ancora in quello
int HamlibTransceiver::other_vfo_mode (vfo_t here, vfo_t there, MODE mode, MODE expected)
{
  auto * rig = m_->rig_.data ();
  auto const select = [rig] (vfo_t vfo) {
    auto const rc = rig->caps->set_vfo (rig, vfo);
    if (RIG_OK == rc) HAMLIB_STATE (rig)->current_vfo = vfo;
    return rc;
  };
  auto rc = select (there);
  bool change {true};
  if (RIG_OK == rc && UNK != expected)
    {
      rmode_t current {RIG_MODE_NONE};
      pbwidth_t width;
      rc = HamlibMode::get_uncached_mode (rig, RIG_VFO_CURR, &current, &width);
      auto const read = HamlibMode::from_hamlib (current);
      change = read == expected || read == without_data (expected);
    }
  if (RIG_OK == rc && change) rc = set_mode_or_voice (RIG_VFO_CURR, mode);
  auto const back = select (here);   // si torna in ricezione anche dopo un errore
  return RIG_OK == rc ? back : rc;
}

void HamlibTransceiver::tx_vfo_mode (std::tuple<vfo_t, vfo_t> const& vfos, MODE mode)
{
  if (UNK == mode || mode == m_->tx_mode_done_ || state ().ptt ()) return;   // in trasmissione resta da fare
  m_->error_check (other_vfo_mode (std::get<0> (vfos), std::get<1> (vfos), mode), tr ("setting split TX VFO mode"));
  tx_mode_done (mode);
}

// La radio ha i modi dati? L'elenco di Hamlib non basta: quello dell'IC-9700 non li ha e la radio li accetta. Se mancano si
// prova una volta, sul VFO di ricezione e col modo che deve avere
void HamlibTransceiver::find_data_modes (Satellite const& now)
{
  m_->voice_usb_ = m_->voice_lsb_ = false;
  auto const rx_data = HamlibMode::data_modes (now.rx);
  auto const tx_data = HamlibMode::data_modes (now.tx);
  if (!rx_data && !tx_data) return;
  auto * rig = m_->rig_.data ();
  auto const usb = HamlibMode::data_modes (DIG_U);
  auto const lsb = HamlibMode::data_modes (DIG_L);
  auto const listed = HAMLIB_STATE (rig)->mode_list & (usb | lsb);
  if (rx_data && tx_data && rx_data != tx_data && HamlibMode::one_digital_sideband (rig->caps->rig_model))
    m_->voice_usb_ = m_->voice_lsb_ = true;
  else if (listed)
    {
      m_->voice_usb_ = !(listed & usb);
      m_->voice_lsb_ = !(listed & lsb);
    }
  else
    {
      rmode_t mode {RIG_MODE_NONE};
      pbwidth_t width;
      rig_get_mode (rig, RIG_VFO_CURR, &mode, &width);
      if (mode & (usb | lsb)) return;   // e' gia' in un modo dati
      if (rx_data)
        {
          m_->error_check (set_mode_or_voice (RIG_VFO_CURR, now.rx), tr ("setting current VFO mode"));
          if (!m_->voice_usb_ && RIG_OK == HamlibMode::get_uncached_mode (rig, RIG_VFO_CURR, &mode, &width) && (mode & rx_data))
            return;
        }
      m_->voice_usb_ = m_->voice_lsb_ = true;
    }
  if (m_->voice_usb_ || m_->voice_lsb_)
    CAT_INFO ("satellite: radio senza modi dati adatti, uso " << (m_->voice_usb_ ? "USB " : "") << (m_->voice_lsb_ ? "LSB" : ""));
}

void HamlibTransceiver::do_satellite (Satellite const& now, MODE back)
{
  if (m_->is_dummy_ || m_->ptt_only_) return;   // nessuna radio da comandare
  auto& left = satellite_residue ();
  if (!now.active) restore_tx_mode (back);
  if ((m_->satmode_ || left.satmode) && !(now.active && now.duplex)) satmode_off ();
  m_->tx_mode_done_ = UNK;
  if (now.active)
    {
      if (now.duplex && !m_->satmode_ && satmode_rig ()) satmode_on ();
      find_data_modes (now);
    }
  else m_->voice_usb_ = m_->voice_lsb_ = false;
}

// All'uscita il VFO di trasmissione torna nel modo di ricezione, se e' ancora in quello messo dal programma
void HamlibTransceiver::restore_tx_mode (MODE back)
{
  auto& left = satellite_residue ();
  if (UNK == left.tx || UNK == back || left.tx == back) return;
  auto * rig = m_->rig_.data ();
  bool const satmode = m_->satmode_ || left.satmode;
  vfo_t vfo {RIG_VFO_CURR};
  if (!satmode && mode_on_chosen_vfo_only ())
    {
      auto const vfos = m_->get_vfos (true, false);
      m_->error_check (other_vfo_mode (std::get<0> (vfos), std::get<1> (vfos), back, left.tx), tr ("setting split TX VFO mode"));
      left.tx = UNK;
      return;
    }
  if (satmode) satmode_select (true);
  else vfo = std::get<1> (m_->get_vfos (true, false));
  rmode_t mode {RIG_MODE_NONE};
  pbwidth_t width;
  auto rc = rig_get_mode (rig, vfo, &mode, &width);
  auto const read = HamlibMode::from_hamlib (mode);
  if (RIG_OK == rc && (read == left.tx || read == without_data (left.tx)))
    {
      rc = set_mode_or_voice (vfo, back);
      if (RIG_OK == rc) CAT_INFO ("satellite: VFO di trasmissione rimesso in " << back);
    }
  if (satmode) satmode_select (false);
  m_->error_check (rc, tr ("setting split TX VFO mode"));
  left.tx = UNK;
}

// IC-9700, IC-9100 e IC-910H. FT-847: lo split di Hamlib e' gia' la sua modalita' satellite. TS-2000: split A/B su due bande
bool HamlibTransceiver::satmode_rig () const
{
  auto * rig = m_->rig_.data ();
  return !m_->is_dummy_ && !m_->ptt_only_ && has_vfo (rig, RIG_VFO_MAIN) && has_vfo (rig, RIG_VFO_SUB)
    && rig_has_get_func (rig, RIG_FUNC_SATMODE) && rig_has_set_func (rig, RIG_FUNC_SATMODE);
}

void HamlibTransceiver::satmode_on ()
{
  auto * rig = m_->rig_.data ();
  int on {0};
  m_->error_check (rig_get_func (rig, RIG_VFO_CURR, RIG_FUNC_SATMODE, &on), tr ("setting satellite mode"));
  if (!on)
    {
      if (state ().split ())   // split A/B e modalita' satellite non stanno insieme
        {
          rig_set_split_vfo (rig, RIG_VFO_CURR, RIG_SPLIT_OFF, RIG_VFO_A);
          update_split (false);
        }
      m_->error_check (rig_set_func (rig, RIG_VFO_CURR, RIG_FUNC_SATMODE, 1), tr ("setting satellite mode"));
      CAT_INFO ("satellite: modalita' satellite della radio accesa, Main in ricezione e Sub in trasmissione");
    }
  satellite_residue ().satmode = m_->satmode_ = true;
  satmode_select (false);
}

// Spenta anche se l'aveva accesa l'operatore: fuori dal satellite la TX uscirebbe sul Sub
void HamlibTransceiver::satmode_off ()
{
  auto * rig = m_->rig_.data ();
  auto& left = satellite_residue ();
  if (left.satmode)
    {
      satmode_select (false);
      m_->error_check (rig_set_func (rig, RIG_VFO_CURR, RIG_FUNC_SATMODE, 0), tr ("setting satellite mode"));
      left.satmode = false;
      CAT_INFO ("satellite: modalita' satellite della radio spenta");
      m_->error_check (rig_set_vfo (rig, RIG_VFO_A), tr ("setting current VFO"));
    }
  m_->satmode_ = false;
  m_->tickle_hamlib_ = true;   // Hamlib deve sapere di nuovo qual e' il VFO di trasmissione
  update_split (false);
}

// Main o Sub col comando della radio: rig_set_vfo li cambia in A e B per IC-9100 e IC-910H. Per Hamlib il VFO corrente e' A
// (Main) o B (Sub): cosi' le funzioni con RIG_VFO_CURR agiscono dove si e' senza altri cambi di VFO
void HamlibTransceiver::satmode_select (bool tx)
{
  auto * rig = m_->rig_.data ();
  auto const rc = rig->caps->set_vfo ? rig->caps->set_vfo (rig, tx ? RIG_VFO_SUB : RIG_VFO_MAIN) : -RIG_ENAVAIL;
  HAMLIB_STATE (rig)->current_vfo = tx ? RIG_VFO_B : RIG_VFO_A;
  m_->error_check (rc, tr ("setting current VFO"));
}

// Col Sub scelto sul frontale si legge la salita: non e' la frequenza di ricezione
bool HamlibTransceiver::satmode_reads_tx (Frequency f) const
{
  auto const gap = [] (Frequency a, Frequency b) {return a > b ? a - b : b - a;};
  auto const rx = state ().frequency ();
  auto const tx = state ().tx_frequency ();
  return m_->satmode_ && rx && tx && gap (rx, tx) > 10000000 && gap (f, tx) < gap (f, rx);
}

// modo della banda scelta, scritto solo se serve; vero = scritto
bool HamlibTransceiver::satmode_mode (MODE mode)
{
  if (UNK == mode || !m_->mode_query_works_) return false;
  rmode_t current;
  pbwidth_t width;
  m_->error_check (HamlibMode::get_uncached_mode (m_->rig_.data (), RIG_VFO_CURR, &current, &width), tr ("getting current VFO mode"));
  if (!mode_change_required (mode, current)) return false;
  m_->error_check (rig_set_mode (m_->rig_.data (), RIG_VFO_CURR, rig_mode (mode), RIG_PASSBAND_NOCHANGE), tr ("setting current VFO mode"));
  return true;
}

void HamlibTransceiver::satmode_frequency (Frequency f, MODE mode, bool no_ignore)
{
  if (state ().ptt () && !no_ignore) return defer_frequency (RigFrequency::Path::Rx);
  auto * rig = m_->rig_.data ();
  satmode_select (false);
  m_->error_check (rig_set_freq (rig, RIG_VFO_CURR, f), tr ("setting frequency"));
  update_rx_frequency (f);
  if (UNK != mode && m_->mode_query_works_)
    {
      if (satmode_mode (mode)) m_->error_check (rig_set_freq (rig, RIG_VFO_CURR, f), tr ("setting frequency"));
      update_mode (mode);
    }
  // se il Main era sull'altra banda Hamlib ha scambiato Main e Sub
  if (RIG_VFO_A != HAMLIB_STATE (rig)->current_vfo) satmode_select (false);
}

void HamlibTransceiver::satmode_tx_frequency (Frequency tx, MODE mode, bool no_ignore)
{
  if (!tx)   // la modalita' satellite la spegne do_satellite all'uscita
    {
      update_other_frequency (0);
      update_split (false);
      return;
    }
  if (state ().ptt () && !no_ignore) return defer_frequency (RigFrequency::Path::Tx);
  auto * rig = m_->rig_.data ();
  if (no_ignore)
    {
      // prima di ogni trasmissione: se l'operatore l'ha spenta sulla radio si uscirebbe sul Main, cioe' sulla discesa
      satmode_on ();
    }
  mode = tx_mode_wanted (mode);
  satmode_select (true);
  try
    {
      m_->error_check (rig_set_freq (rig, RIG_VFO_CURR, tx), tr ("setting split TX frequency"));
      if (satmode_mode (mode)) m_->error_check (rig_set_freq (rig, RIG_VFO_CURR, tx), tr ("setting split TX frequency"));
    }
  catch (...)
    {
      // la ricezione resta sempre sul Main
      if (rig->caps->set_vfo) rig->caps->set_vfo (rig, RIG_VFO_MAIN);
      HAMLIB_STATE (rig)->current_vfo = RIG_VFO_A;
      throw;
    }
  satmode_select (false);
  if (UNK != mode) tx_mode_done (mode);
  update_other_frequency (tx);
  update_split (true);
}

// NBMODES (G11): AGC spento per i modi meteor scatter (IC-7300/IC-9700/IC-7610 e altre radio
// che in Hamlib accettano RIG_LEVEL_AGC). Se la radio non lo accetta resta solo l'avviso a video.
void HamlibTransceiver::set_agc_off ()
{
  if (!m_->rig_ || m_->is_dummy_)
    {
      CAT_INFO ("AGC spento: nessuna radio CAT");
      return;
    }
  if (!rig_has_set_level (m_->rig_.data (), RIG_LEVEL_AGC))
    {
      CAT_WARNING ("AGC spento: la radio non accetta il comando AGC via CAT");
      return;
    }
  value_t v;
  v.i = RIG_AGC_OFF;
  auto rc = rig_set_level (m_->rig_.data (), RIG_VFO_CURR, RIG_LEVEL_AGC, v);
#ifdef RIG_LEVEL_AGC_TIME
  // IC8TEM-Claude (22/12, voce 557, IK0NHT): l'IC-7610 come AGC ha solo FAST, MID e SLOW (16 12) e rifiutava OFF; si
  // spegne con la costante di tempo a zero (1A 04 00, CI-V Reference Guide)
  if (-RIG_EINVAL == rc && rig_has_set_level (m_->rig_.data (), RIG_LEVEL_AGC_TIME))
    {
      v.f = 0.f;
      rc = rig_set_level (m_->rig_.data (), RIG_VFO_CURR, RIG_LEVEL_AGC_TIME, v);
      if (RIG_OK == rc) CAT_INFO ("AGC spento con la costante di tempo a zero: per riaccenderlo, tasto AGC tenuto premuto sulla radio");
    }
#endif
  if (RIG_OK == rc)
    CAT_INFO ("AGC spento via CAT (RIG_LEVEL_AGC = OFF)");
  else
    CAT_WARNING ("AGC spento via CAT non riuscito: " << rigerror (rc));
}

// NBMODES (voce 47): potenza RF in percento (RIG_LEVEL_RFPOWER di Hamlib, 0.0-1.0). Si legge su
// richiesta (all'apertura della radio) e si scrive solo quando l'operatore muove il cursore.
void HamlibTransceiver::query_rf_power ()
{
  if (!rf_power_ok_ || !m_->rig_)
    {
      // voce 504: radio aperta che non accetta la potenza via CAT -> scritta al posto del cursore
      Q_EMIT rf_power_level (false, rf_power_fixed_ && m_->rig_ ? nbm::rfpower::kRfPowerFixedOnRig : 0);
      return;
    }
  value_t v;
  v.f = 0.f;
  auto const rc = rig_get_level (m_->rig_.data (), RIG_VFO_CURR, RIG_LEVEL_RFPOWER, &v);
  if (RIG_OK != rc)
    {
      CAT_WARNING ("Potenza RF: lettura non riuscita, cursore nascosto: " << rigerror (rc));
      rf_power_ok_ = false;
      Q_EMIT rf_power_level (false, 0);
      return;
    }
  auto const percent = std::max (0, std::min (100, static_cast<int> (std::lround (v.f * 100.f))));
  CAT_TRACE ("rig_get_level RFPOWER=" << v.f << " (" << percent << "%)");
  Q_EMIT rf_power_level (true, percent);
}

void HamlibTransceiver::set_rf_power (int percent)
{
  if (!rf_power_ok_ || !m_->rig_)
    {
      CAT_WARNING ("Potenza RF: la radio non accetta il comando via CAT");
      Q_EMIT rf_power_level (false, rf_power_fixed_ && m_->rig_ ? nbm::rfpower::kRfPowerFixedOnRig : 0);   // voce 504
      return;
    }
  percent = std::max (0, std::min (100, percent));
  value_t v;
  v.f = percent / 100.f;
  auto const rc = rig_set_level (m_->rig_.data (), RIG_VFO_CURR, RIG_LEVEL_RFPOWER, v);
  if (RIG_OK == rc)
    CAT_INFO ("Potenza RF impostata via CAT dall'operatore: " << percent << "%");
  else
    CAT_WARNING ("Potenza RF via CAT non riuscita: " << rigerror (rc));
  query_rf_power ();   // il cursore mostra quello che la radio ha davvero preso
}

// IC8TEM-Claude (16/12, voce 413, IZ0BTV): «Spegni la radio alla chiusura». Solo radio collegata, in
// ricezione e con il comando nel modello. Qui si arma soltanto: spegne do_stop (lo stop arriva subito dopo),
// dopo il ritorno in ricezione e prima di rig_close. Un rifiuto resta nel log e non ferma la chiusura.
void HamlibTransceiver::power_off ()
{
  if (!m_->rig_ || m_->is_dummy_ || m_->ptt_only_ || !state ().online ())
    {
      CAT_INFO ("voce 413: spegnimento saltato, radio non collegata");
      return;
    }
  if (state ().ptt ())
    {
      CAT_WARNING ("voce 413: spegnimento saltato, la radio e' in trasmissione");
      return;
    }
  if (!rig_get_function_ptr (m_->model_, RIG_FUNCTION_SET_POWERSTAT))
    {
      CAT_WARNING ("voce 413: questa radio in Hamlib non sa spegnersi via CAT (set_powerstat assente)");
      return;
    }
  power_off_armed_ = true;
  CAT_INFO ("voce 413: spegnimento della radio armato, lo fa lo stop");
}

void HamlibTransceiver::do_poll ()
{
  freq_t f;
  rmode_t m;
  pbwidth_t w;
  split_t s;

  // voce 660: in modalita' satellite Main = ricezione e Sub = trasmissione, sempre: niente ruoli dei VFO ne' split da leggere
  bool const satmode = m_->satmode_;
  bool skip_mode {false};
  if (!satmode && m_->get_vfo_works_ && rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_VFO))
    {
      vfo_t v;
      m_->error_check (rig_get_vfo (m_->rig_.data (), &v), tr ("getting current VFO")); // has side effect of establishing current VFO inside hamlib
      CAT_TRACE ("VFO=" << rig_strvfo (v));
      m_->vfo_roles_.observe_active_vfo (v, state ().ptt () && state ().split ());
    }

  if (!satmode && (WSJT_RIG_NONE_CAN_SPLIT || !m_->is_dummy_)
      && rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_SPLIT_VFO) && m_->split_query_works_)
    {
      vfo_t v {RIG_VFO_NONE};		// so we can tell if it doesn't get updated :(
      auto rc = rig_get_split_vfo (m_->rig_.data (), RIG_VFO_CURR, &s, &v);
      if (-RIG_OK == rc && RIG_SPLIT_ON == s)
        {
          CAT_TRACE ("rig_get_split_vfo split=" << s << " VFO=" << rig_strvfo (v));
          update_split (true);
        }
      else if (-RIG_OK == rc)	// not split
        {
          CAT_TRACE ("rig_get_split_vfo split=" << s << " VFO=" << rig_strvfo (v));
          update_split (false);
        }
      else
        {
          // Some rigs (Icom) don't have a way of reporting SPLIT
          // mode
          CAT_TRACE ("rig_get_split_vfo can't do on this rig");
          // just report how we see it based on prior commands
          m_->split_query_works_ = false;
        }
    }

  if (m_->freq_query_works_)
    {
      // only read if possible and when receiving or simplex
      if (!state ().ptt () || !state ().split ())
        {
          m_->error_check (rig_get_freq (m_->rig_.data (), poll_vfo (m_->rig_.data ()), &f), tr ("getting current VFO frequency"));
          f = std::round (f);
          CAT_TRACE ("rig_get_freq frequency=" << Radio::frequency (f));
          skip_mode = satmode_reads_tx (f);   // voce 660: Sub scelto a mano sul frontale, non e' la ricezione
          if (!skip_mode) update_rx_frequency (f);
        }

      if (!satmode && (WSJT_RIG_NONE_CAN_SPLIT || !m_->is_dummy_)
          && state ().split ()
          && (rig_get_caps_int (m_->model_, RIG_CAPS_TARGETABLE_VFO) & RIG_TARGETABLE_FREQ)
          && !m_->one_VFO_)
        {
          // only read "other" VFO if in split, this allows rigs like
          // FlexRadio to work in Kenwood TS-2000 mode despite them
          // not having a FB; command

          // we can only probe current VFO unless rig supports reading
          // the other one directly because we can't glitch the Rx
          auto vfos = m_->vfo_roles_.resolve (rx_vfo (m_->rig_.data ()), tx_vfo (m_->rig_.data ()));
          m_->error_check (rig_get_freq (m_->rig_.data (), std::get<1> (vfos), &f), tr ("getting other VFO frequency"));
          f = std::round (f);
          CAT_TRACE ("rig_get_freq other VFO=" << f);
          update_other_frequency (f);
        }
    }

  // only read when receiving or simplex if direct VFO addressing unavailable
  if ((!state ().ptt () || !state ().split ())
      && m_->mode_query_works_ && !skip_mode)
    {
      // We have to ignore errors here because Yaesu FTdx... rigs can
      // report the wrong mode when transmitting split with different
      // modes per VFO. This is unfortunate because that is exactly
      // what you need to do to get 4kHz Rx b.w and modulation into
      // the rig through the data socket or USB. I.e.  USB for Rx and
      // DATA-USB for Tx.
      auto rc = rig_get_mode (m_->rig_.data (), poll_vfo (m_->rig_.data ()), &m, &w);   // voce 557
      if (RIG_OK == rc)
        {
          CAT_TRACE ("rig_get_mode mode=" << rig_strrmode (m) << " bw=" << w);
          observe_mode (mode_read (m));   // voce 660
        }
      else
        {
          CAT_TRACE ("rig_get_mode mode failed with rc: " << rc << " ignoring");
        }
    }

  if (ptt_port_configured (m_->rig_.data ()) && rig_get_function_ptr (m_->model_, RIG_FUNCTION_GET_PTT))
  {
    ptt_t p;
    auto rc = rig_get_ptt (m_->rig_.data (), RIG_VFO_CURR, &p);
    if (-RIG_ENAVAIL != rc && -RIG_ENIMPL != rc) // may fail if
      // Net rig ctl and target doesn't
      // support command
      {
        m_->error_check (rc, tr ("getting PTT state"));
        CAT_TRACE ("rig_get_ptt PTT=" << p);
        update_PTT (!(RIG_PTT_OFF == p));
     }
   }

  // IC8TEM-Claude (18/12, voce 504, IU8MHG): l'FT-847 legge il misuratore PO anche col PTT VOX
  // (ptt_on_ si accende solo se Hamlib tiene il PTT: CAT, RTS, DTR): basta che NBMODES abbia chiesto la TX. Le altre
  // radio come prima.
  if (ptt_on_ || (ft847_po_meter_ && tx_wanted_)) {
    // update PWR and SWR
    value_t strength;
    int rc;
    // IC8TEM-Claude (5/12): potenza mancata = si tiene l'ultima buona (prima tornava a 0 W); il ROS mancato
    // torna a 0 (sicurezza del blocco ROS alto). Si contano le mancate: la finestra principale avvisa dopo
    // kMeterFailWarn di fila
    bool meterOk = false, meterTried = false;
    if (do_swr_) {
        rc = rig_get_level (m_->rig_.data (), RIG_VFO_CURR, RIG_LEVEL_SWR, &strength);
        meterTried = true;
        if (RIG_OK == rc) meterOk = true;
        if (RIG_OK == rc && ptt_on_) {
          // printf ("SWR %.3f\n",strength.f);
          if (strength.f >= 1.000)
          {
            update_swr (strength.f*100);
          }
          else
          {
            update_swr (0);
          }
        } else {
          CAT_TRACE ("rig_get_level RIG_LEVEL_SWR failed with rc:" << rc << "ignoring");
          // revisione: il ROS torna a 0 come prima (il blocco per ROS alto vuole due letture alte vere di fila:
          // tenendo l'ultimo valore un solo ROS alto passeggero contava due volte)
          update_swr (0);
        }
        // NBMODES (R4): ALC letto insieme al ROS (radio che lo espongono in Hamlib, es. Icom)
        if (rig_has_get_level (m_->rig_.data (), RIG_LEVEL_ALC))
          {
            value_t alc;
            if (RIG_OK == rig_get_level (m_->rig_.data (), RIG_VFO_CURR, RIG_LEVEL_ALC, &alc) && ptt_on_)
              update_alc (static_cast<unsigned> (std::max (0.f, std::min (1.f, alc.f)) * 1000.f + 0.5f));
          }
    }
    if (do_pwr_) {
      rc = rig_get_level (m_->rig_.data (), RIG_VFO_CURR, RIG_LEVEL_RFPOWER_METER_WATTS, &strength);
      meterTried = true;
      if (RIG_OK == rc) {
          meterOk = true;
          update_power (strength.f*1000);
      } else {
          CAT_TRACE ("rig_get_level RFPOWER_METER_WATTS failed with rc:" << rc << "ignoring");
          // IC8TEM-Claude (7/12, test_hamlib_transceiver «transmitPowerRequiresWattmeter(wattmeter)»): come il
          // ROS, una lettura fallita torna a 0 invece di tenere l'ultima potenza; il riquadro Stato tiene gia'
          // l'ultimo valore buono (updateRigMeters ignora lo 0)
          update_power (0);
      }
    } else if (ft847_po_meter_) {
      // voce 504: FT-847, misuratore PO/ALC dello stato TX (Hamlib RIG_LEVEL_ALC, 0-1 = tacche 0-31) -> milliwatt
      // revisione: la lettura PO non conta nelle «risposte CAT mancanti» (meterTried resta com'e'): un rifiuto
      // di questa lettura nuova non deve far comparire l'avviso generico sul cavo CAT
      rc = rig_get_level (m_->rig_.data (), RIG_VFO_CURR, RIG_LEVEL_ALC, &strength);
      if (RIG_OK == rc) {
          auto const mw = nbm::ft847::poLevelToMilliwatts (strength.f);
          CAT_TRACE ("voce 504: FT-847 misuratore PO " << strength.f << " -> " << mw << " mW");
          update_power (mw);
      } else {
          CAT_TRACE ("voce 504: FT-847 misuratore PO non letto, rc:" << rc);
          update_power (0);
      }
    } else  update_power (0);
    if (meterOk || !meterTried) nbm::cat::meterFailStreak () = 0;
    else ++nbm::cat::meterFailStreak ();
  } else {
    update_power (0);
    update_swr (0);
    update_alc (0);
    // la serie di mancate NON si azzera a TX spenta: con un polling lento si somma sulle trasmissioni
  }
}

// IC8TEM-Claude (1/1/2027, voce 926): solo il PTT comandato da Hamlib con un comando alla radio o al programma in rete. Con RTS e DTR
// la linea la lascia Windows chiudendo la porta, e riaprirla potrebbe rialzarla
bool HamlibTransceiver::ptt_guard_plan (nbm::pttguard::Plan& plan) const
{
  if (m_->is_dummy_ || m_->ptt_only_ || !m_->rig_ || !m_->guard_complete_) return false;
  auto const type = HAMLIB_PTTPORT (m_->rig_.data ())->type.ptt;
  if (RIG_PTT_RIG != type && RIG_PTT_RIG_MICDATA != type) return false;
  if (!rig_get_function_ptr (m_->model_, RIG_FUNCTION_SET_PTT)) return false;
  plan = m_->guard_;
  plan.route = nbm::pttguard::Route::hamlib;
  plan.model = m_->model_;
  return true;
}

void HamlibTransceiver::do_ptt (bool on)
{
    CAT_TRACE ("PTT: " << on << " " << state () << " reversed=" << m_->vfo_roles_.reversed ());
  tx_wanted_ = on;   // voce 504: TX chiesta da NBMODES, qualunque sia il PTT (lettura PO dell'FT-847)
  if (on)
    {
      // voce 660: in modalita' satellite si trasmette sul Sub: senza la sua frequenza si uscirebbe dove era rimasto
      if (m_->satmode_ && !state ().tx_frequency ())
        throw error {TransceiverBase::tr ("satellite mode is on but there is no transmit frequency")};
       if (ptt_port_configured (m_->rig_.data ()))
        {
          ptt_on_ = true;
          CAT_TRACE ("rig_set_ptt PTT=true");
          auto ptt_type = rig_get_caps_int (m_->model_, RIG_CAPS_PTT_TYPE);
          m_->error_check (rig_set_ptt (m_->rig_.data (), RIG_VFO_CURR
                                        , RIG_PTT_RIG_MICDATA == ptt_type && m_->back_ptt_port_
                                        ? RIG_PTT_ON_DATA : RIG_PTT_ON), tr ("setting PTT on"));
        }
    }
  else
    {
      if (ptt_port_configured (m_->rig_.data ()))
        {
          ptt_on_ = false;
          CAT_TRACE ("rig_set_ptt PTT=false");
          m_->error_check (rig_set_ptt (m_->rig_.data (), RIG_VFO_CURR, RIG_PTT_OFF), tr ("setting PTT off"));
        }
    }

  update_PTT (on);
}

// pass in false if any post_action is needed for a rig -- don't know of any as of 2024-04-14
void HamlibTransceiver::do_tune (bool on)
{
  CAT_TRACE ("Tune: " << on << " " << state ());
  if (on)
    {
       if (ptt_port_configured (m_->rig_.data ()))
        {
          update_PTT (true); // we'll change the PTT button while we do this
          CAT_TRACE ("rig_vfo_opt RIG_VFO_OP_TUNE=" << on);
          // ptt button will stay lit if error message is displaye
          m_->error_check(rig_vfo_op (m_->rig_.data (), RIG_VFO_CURR, RIG_OP_TUNE), "turning TUNE on");
          update_PTT (false);
        }
    }
#if 0
  else // do we need to be able to turn PTT off on anybody?
    {
      if (ptt_port_configured (m_->rig_.data ()))
        {
          ptt_on_ = false;
          CAT_TRACE ("rig_set_ptt PTT=false");
          m_->error_check (rig_set_ptt (m_->rig_.data (), RIG_VFO_CURR, RIG_PTT_OFF), tr ("setting PTT off"));
        }
    }
#endif
}
