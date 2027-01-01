#include "TransceiverFactory.hpp"
#include "TxInhibitTransceiver.hpp"

#include <QMetaType>
#include <QStringList>

#include "HamlibTransceiver.hpp"
#include <hamlib/rig.h>   // voce 413: rig_get_function_ptr in can_switch_power
#include "TCITransceiver.hpp"
#include "DXLabSuiteCommanderTransceiver.hpp"
#include "HRDTransceiver.hpp"
#include "IcomLanTransceiver.hpp"   // NBMODES-IC8TEM (voce 68)
#include "NbmNativeCatTransceiver.hpp"   // IC8TEM-Claude (11/12, voce 41)
#include "EmulateSplitTransceiver.hpp"
#include "NbmPttGuard.hpp"   // voce 926

#if defined (WIN32)
#include "OmniRigTransceiver.hpp"
#endif

#include "moc_TransceiverFactory.cpp"

// we use the hamlib "Hamlib Dummy" transceiver for non-CAT radios,
// this allows us to still use the hamlib PTT control features for a
// unified PTT control solution

char const * const TransceiverFactory::basic_transceiver_name_ = "None";

namespace
{
  enum				// supported non-hamlib radio interfaces
    {
      NonHamlibBaseId = 99899
      , TCI1Id
      , TCI2Id
      , CommanderId
      , HRDId
      , OmniRigOneId
      , OmniRigTwoId
      , IcomLanId               // NBMODES-IC8TEM (voce 68)
      // IC8TEM-Claude (11/12, voce 41): CAT nativo senza Hamlib (sempre in coda: i numeri non si spostano)
      , NativeIcomId
      , NativeKenwoodId
      , NativeYaesuId
    };

  bool is_native (unsigned model)
  {
    return model >= NativeIcomId && model <= NativeYaesuId;
  }
}

TransceiverFactory::TransceiverFactory ()
  : logger_ (boost::log::keywords::channel = "RIGCTRL")
{
  HamlibTransceiver::register_transceivers (&logger_, &transceivers_);
  TCITransceiver::register_transceivers (&logger_, &transceivers_, TCI1Id, TCI2Id);
  DXLabSuiteCommanderTransceiver::register_transceivers (&logger_, &transceivers_, CommanderId);
  HRDTransceiver::register_transceivers (&logger_, &transceivers_, HRDId);
  IcomLanTransceiver::register_transceivers (&logger_, &transceivers_, IcomLanId);
  NbmNativeCatTransceiver::register_transceivers (&logger_, &transceivers_, NativeIcomId, NativeKenwoodId, NativeYaesuId);
  
#if defined (WIN32)
  // OmniRig is ActiveX/COM server so only on Windows
  OmniRigTransceiver::register_transceivers (&logger_, &transceivers_, OmniRigOneId, OmniRigTwoId);
#endif
}

TransceiverFactory::~TransceiverFactory ()
{
  HamlibTransceiver::unregister_transceivers ();
}

auto TransceiverFactory::supported_transceivers () const -> Transceivers const&
{
  return transceivers_;
}

auto TransceiverFactory::CAT_port_type (QString const& name) const -> Capabilities::PortType
{
  return supported_transceivers ()[name].port_type_;
}

bool TransceiverFactory::has_CAT_PTT (QString const& name) const
{
  return
    supported_transceivers ()[name].has_CAT_PTT_
    || supported_transceivers ()[name].model_number_ > NonHamlibBaseId;
}

bool TransceiverFactory::has_CAT_PTT_mic_data (QString const& name) const
{
  return supported_transceivers ()[name].has_CAT_PTT_mic_data_;
}

bool TransceiverFactory::has_CAT_indirect_serial_PTT (QString const& name) const
{
  return supported_transceivers ()[name].has_CAT_indirect_serial_PTT_;
}

bool TransceiverFactory::has_asynchronous_CAT (QString const& name) const
{
  return supported_transceivers ()[name].asynchronous_;
}

std::unique_ptr<Transceiver> TransceiverFactory::create (ParameterPack const& params, QThread * target_thread)
{
  std::unique_ptr<Transceiver> result;
  switch (supported_transceivers ()[params.rig_name].model_number_)
    {
    case TCI1Id:
      {
        std::unique_ptr<TransceiverBase> basic_transceiver;

        // wrap the basic Transceiver object instance with a decorator object that talks to TCI Commander
        result.reset (new TCITransceiver {&logger_, std::move (basic_transceiver), "0", params.tci_port, PTT_method_CAT == params.ptt_type, params.poll_interval});
        if (target_thread)
          {
            result->moveToThread (target_thread);
          }
      }
      break;

    case TCI2Id:
      {
        std::unique_ptr<TransceiverBase> basic_transceiver;

        // wrap the basic Transceiver object instance with a decorator object that talks to TCI Commander
        result.reset (new TCITransceiver {&logger_, std::move (basic_transceiver), "1", params.tci_port, PTT_method_CAT == params.ptt_type, params.poll_interval});
        if (target_thread)
          {
            result->moveToThread (target_thread);
          }
      }
      break;

    case CommanderId:
      {
        std::unique_ptr<TransceiverBase> basic_transceiver;
        if (PTT_method_CAT != params.ptt_type)
          {
            // we start with a dummy HamlibTransceiver object instance that can support direct PTT
            basic_transceiver.reset (new HamlibTransceiver {&logger_, params.ptt_type, params.ptt_port});
            if (target_thread)
              {
                basic_transceiver.get ()->moveToThread (target_thread);
              }
          }

        // wrap the basic Transceiver object instance with a decorator object that talks to DX Lab Suite Commander
        result.reset (new DXLabSuiteCommanderTransceiver {&logger_, std::move (basic_transceiver), params.network_port, PTT_method_CAT == params.ptt_type, params.poll_interval});
        if (target_thread)
          {
            result->moveToThread (target_thread);
          }
      }
      break;

    case HRDId:
      {
        std::unique_ptr<TransceiverBase> basic_transceiver;
        if (PTT_method_CAT != params.ptt_type)
          {
            // we start with a dummy HamlibTransceiver object instance that can support direct PTT
            basic_transceiver.reset (new HamlibTransceiver {&logger_, params.ptt_type, params.ptt_port});
            if (target_thread)
              {
                basic_transceiver.get ()->moveToThread (target_thread);
              }
          }

        // wrap the basic Transceiver object instance with a decorator object that talks to ham Radio Deluxe
        result.reset (new HRDTransceiver {&logger_, std::move (basic_transceiver), params.network_port, PTT_method_CAT == params.ptt_type, params.audio_source, params.poll_interval});
        if (target_thread)
          {
            result->moveToThread (target_thread);
          }
      }
      break;

    case IcomLanId:           // NBMODES-IC8TEM (voce 68): Icom LAN, CI-V e audio in rete
      {
        std::unique_ptr<TransceiverBase> basic_transceiver;
        if (PTT_method_CAT != params.ptt_type)
          {
            basic_transceiver.reset (new HamlibTransceiver {&logger_, params.ptt_type, params.ptt_port});
            if (target_thread)
              {
                basic_transceiver.get ()->moveToThread (target_thread);
              }
          }
        result.reset (new IcomLanTransceiver {&logger_, std::move (basic_transceiver), params.network_port, PTT_method_CAT == params.ptt_type, params.poll_interval});
        if (target_thread)
          {
            result->moveToThread (target_thread);
          }
      }
      break;

    // IC8TEM-Claude (11/12, voce 41, IC8TEM: «driver nativi MSHV»): CAT nativo sulla seriale.
    // PTT via CAT: solo il driver; DTR/RTS sulla porta del CAT: la linea la comanda il driver
    // (Hamlib non deve riaprire la stessa porta); DTR/RTS su un'altra porta o VOX: Hamlib "None".
    case NativeIcomId:
    case NativeKenwoodId:
    case NativeYaesuId:
      {
        auto const model = supported_transceivers ()[params.rig_name].model_number_;
        auto const family = NativeKenwoodId == model ? nbm::nativecat::Family::Kenwood
          : NativeYaesuId == model ? nbm::nativecat::Family::Yaesu : nbm::nativecat::Family::IcomCiv;
        std::unique_ptr<TransceiverBase> basic_transceiver;
        if (PTT_method_CAT != params.ptt_type
            && NbmNativeCatTransceiver::PortLine::none == NbmNativeCatTransceiver::ptt_line_on_cat_port (params))
          {
            basic_transceiver.reset (new HamlibTransceiver {&logger_, params.ptt_type, params.ptt_port});
            if (target_thread)
              {
                basic_transceiver.get ()->moveToThread (target_thread);
              }
          }
        result.reset (new NbmNativeCatTransceiver {&logger_, family, NbmNativeCatTransceiver::serial_port (params),
                                                   std::move (basic_transceiver), params});
        if (target_thread)
          {
            result->moveToThread (target_thread);
          }
      }
      break;

#if defined (WIN32)
    case OmniRigOneId:
      {
        std::unique_ptr<TransceiverBase> basic_transceiver;
        if (PTT_method_CAT != params.ptt_type && "CAT" != params.ptt_port)
          {
            // we start with a dummy HamlibTransceiver object instance that can support direct PTT
            basic_transceiver.reset (new HamlibTransceiver {&logger_, params.ptt_type, params.ptt_port});
            if (target_thread)
              {
                basic_transceiver.get ()->moveToThread (target_thread);
              }
          }

        // wrap the basic Transceiver object instance with a decorator object that talks to OmniRig rig one
        result.reset (new OmniRigTransceiver {&logger_, std::move (basic_transceiver), OmniRigTransceiver::One, params.ptt_type, params.ptt_port});
        if (target_thread)
          {
            result->moveToThread (target_thread);
          }
      }
      break;

    case OmniRigTwoId:
      {
        std::unique_ptr<TransceiverBase> basic_transceiver;
        if (PTT_method_CAT != params.ptt_type && "CAT" != params.ptt_port)
          {
            // we start with a dummy HamlibTransceiver object instance that can support direct PTT
            basic_transceiver.reset (new HamlibTransceiver {&logger_, params.ptt_type, params.ptt_port});
            if (target_thread)
              {
                basic_transceiver.get ()->moveToThread (target_thread);
              }
          }

        // wrap the basic Transceiver object instance with a decorator object that talks to OmniRig rig two
        result.reset (new OmniRigTransceiver {&logger_, std::move (basic_transceiver), OmniRigTransceiver::Two, params.ptt_type, params.ptt_port});
        if (target_thread)
          {
            result->moveToThread (target_thread);
          }
      }
      break;
#endif

    default:
      result.reset (new HamlibTransceiver {&logger_, supported_transceivers ()[params.rig_name].model_number_, params});
      if (target_thread)
        {
          result->moveToThread (target_thread);
        }
      break;
    }

  // IC8TEM-Claude (22/12, voce 660, IC8TEM): la stessa radio riaperta rimette a posto quello che il satellite ha lasciato
  if (auto * base = qobject_cast<TransceiverBase *> (result.get ()))
    {
      base->satellite_key (QStringList {params.rig_name, params.serial_port, params.network_port, params.usb_port, params.tci_port}
                           .join (QLatin1Char ('|')));
      // IC8TEM-Claude (1/1/2027, voce 926): anche con PTT RTS, DTR o VOX, perche' il guardiano di un'altra copia sappia che la
      // radio e' in uso
      auto const port = CAT_port_type (params.rig_name);
      base->guard_key (nbm::pttguard::radioKey (params.rig_name, Capabilities::tci == port, params.tci_port
                                                , Capabilities::serial == port, params.serial_port
                                                , Capabilities::network == port, params.network_port));
    }

  // IC8TEM-Claude (11/12, voce 41): le radio native non fanno lo split sulla radio: «Rig» diventa «Fake It»
  // voce 660: con «Nessuno» il decoratore serve solo alle bande satellite, che lo split lo vogliono sempre
  bool const emulated = emulates_split (params.rig_name, params.split_mode);
  bool const native = is_native (supported_transceivers ()[params.rig_name].model_number_);
  if (emulated || native)
    {
      // wrap the Transceiver object instance with a decorator that emulates split mode
      auto * split = new EmulateSplitTransceiver {&logger_, std::move (result)};
      if (native) split->native_split (!emulated, split_mode_emulate != params.split_mode);
      result.reset (split);
      if (target_thread)
        {
          result->moveToThread (target_thread);
        }
    }

  if (supports_tx_inhibit (params.ptt_type))
    {
      result.reset (new TxInhibitTransceiver {&logger_, std::move (result)});
      if (target_thread)
        {
          result->moveToThread (target_thread);
        }
    }

  return result;
}

ENUM_QDATASTREAM_OPS_IMPL (TransceiverFactory, DataBits);
ENUM_QDATASTREAM_OPS_IMPL (TransceiverFactory, StopBits);
ENUM_QDATASTREAM_OPS_IMPL (TransceiverFactory, Handshake);
ENUM_QDATASTREAM_OPS_IMPL (TransceiverFactory, PTTMethod);
ENUM_QDATASTREAM_OPS_IMPL (TransceiverFactory, TXAudioSource);
ENUM_QDATASTREAM_OPS_IMPL (TransceiverFactory, SplitMode);

ENUM_CONVERSION_OPS_IMPL (TransceiverFactory, DataBits);
ENUM_CONVERSION_OPS_IMPL (TransceiverFactory, StopBits);
ENUM_CONVERSION_OPS_IMPL (TransceiverFactory, Handshake);
ENUM_CONVERSION_OPS_IMPL (TransceiverFactory, PTTMethod);
ENUM_CONVERSION_OPS_IMPL (TransceiverFactory, TXAudioSource);
ENUM_CONVERSION_OPS_IMPL (TransceiverFactory, SplitMode);

// IC8TEM-Claude (16/12, IC8TEM: «il programma va in trasmissione su sub-banda cw», IZ1DNQ log 19:01:30): una sola regola
// per create() e per Configuration, che col Fake It non deve prendere il VFO B letto come TX (anche native con «Rig», voce 41)
bool TransceiverFactory::emulates_split (QString const& name, SplitMode split_mode) const
{
  auto const native = is_native (supported_transceivers ()[name].model_number_);
  return split_mode_emulate == split_mode || (native && split_mode_rig == split_mode);
}

bool TransceiverFactory::sets_tx_mode (QString const& name, SplitMode split_mode) const
{
  if (!supported_transceivers ().contains (name)) return false;
  auto const model = supported_transceivers ().value (name).model_number_;
  if (!model || RIG_MODEL_DUMMY == model) return false;   // nessuna radio
  // Fake It: un modo alla volta, cambia col PTT. CAT nativo: Fake It, o Main e Sub delle Icom da satellite
  if (split_mode_emulate == split_mode || is_native (model) || IcomLanId == model) return true;
  // TCI, DX Lab, HRD e OmniRig con lo split della radio hanno un modo solo per i due VFO
  return model < NonHamlibBaseId && nullptr != rig_get_function_ptr (model, RIG_FUNCTION_SET_SPLIT_VFO);
}

bool TransceiverFactory::can_switch_power (QString const& name, bool on) const
{
  if (!supported_transceivers ().contains (name)) return false;
  auto const caps = supported_transceivers ().value (name);
  if (Capabilities::tci == caps.port_type_) return on;   // l'SDR puo' servire altri client: mai «stop;»
  auto const model = caps.model_number_;
  if (is_native (model))
    return on ? NativeIcomId != model : true;   // Icom nativo: l'indirizzo CI-V si scopre solo a radio accesa
  if (model && model < NonHamlibBaseId)
    return nullptr != rig_get_function_ptr (model, RIG_FUNCTION_SET_POWERSTAT);
  return false;
}
