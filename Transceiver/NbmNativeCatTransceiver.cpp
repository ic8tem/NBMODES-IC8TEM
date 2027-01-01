// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 41): radio CAT native. Vedi NbmNativeCatTransceiver.hpp.
#include "NbmNativeCatTransceiver.hpp"
#include "Transceiver/NbmCatTiming.hpp"   // IC8TEM-Claude (22/12, voce 556): durata di ogni passaggio dell'apertura

#include <QSerialPort>
#include <QElapsedTimer>

#include "moc_NbmNativeCatTransceiver.cpp"

using nbm::nativecat::Family;
namespace nc = nbm::nativecat;

char const * const NbmNativeCatTransceiver::icom_name {"Icom CI-V (native)"};
char const * const NbmNativeCatTransceiver::kenwood_name {"Kenwood/Elecraft (native)"};
char const * const NbmNativeCatTransceiver::yaesu_name {"Yaesu NEWCAT (native)"};

namespace
{
  class SerialPort final
    : public NbmNativeCatTransceiver::Port
  {
  public:
    SerialPort (TransceiverFactory::ParameterPack const& p, Family f)
      : name_ {p.serial_port}
      , baud_ {p.baud}
      , data_ {TransceiverFactory::seven_data_bits == p.data_bits ? QSerialPort::Data7 : QSerialPort::Data8}
      // senza scelta: 2 bit di stop per le Yaesu NEWCAT (come Hamlib), 1 per le altre
      , stop_ {TransceiverFactory::two_stop_bits == p.stop_bits ? QSerialPort::TwoStop
               : TransceiverFactory::one_stop_bit == p.stop_bits ? QSerialPort::OneStop
               : Family::Yaesu == f ? QSerialPort::TwoStop : QSerialPort::OneStop}
      , flow_ {TransceiverFactory::handshake_hardware == p.handshake ? QSerialPort::HardwareControl
               : TransceiverFactory::handshake_XonXoff == p.handshake ? QSerialPort::SoftwareControl
               : QSerialPort::NoFlowControl}
    {
    }

    void open () override
    {
      if (name_.trimmed ().isEmpty ())
        throw nc::Error {QObject::tr ("choose the serial port of the radio in Settings > Radio")};
      // IC8TEM-Claude (11/12, revisione voce 41): parametri impostati PRIMA dell'apertura (Qt li applica
      // all'apertura), cosi' fra open () e set_lines () passa il meno possibile con DTR com'era nel driver
      port_.setPortName (name_);
      port_.setBaudRate (baud_ > 0 ? baud_ : 9600);
      port_.setDataBits (data_);
      port_.setParity (QSerialPort::NoParity);
      port_.setStopBits (stop_);
      port_.setFlowControl (flow_);
      // alla chiusura Qt rimetterebbe le linee come le aveva trovate (spesso DTR alto = TX con
      // «USB SEND = DTR»): no
#if defined (__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
#if QT_DEPRECATED_SINCE(5, 3)
      port_.setSettingsRestoredOnClose (false);
#endif
#if defined (__GNUC__)
#pragma GCC diagnostic pop
#endif
      if (!port_.open (QIODevice::ReadWrite))
        throw nc::Error {QObject::tr ("cannot open %1: %2").arg (name_, port_.errorString ())};
    }

    void close () override
    {
      if (port_.isOpen ())
        {
          port_.waitForBytesWritten (300);      // «RX;» ancora in coda: prima esce, poi si chiude
          port_.close ();
        }
    }

    void set_lines (bool dtr, bool rts) override
    {
      set_dtr (dtr);
      if (QSerialPort::HardwareControl != flow_) set_rts (rts);
    }

    void set_dtr (bool on) override
    {
      if (port_.isOpen ()) port_.setDataTerminalReady (on);
    }

    void set_rts (bool on) override
    {
      if (port_.isOpen ()) port_.setRequestToSend (on);
    }

    void write (QByteArray const& data) override
    {
      if (!port_.isOpen ()) throw nc::Error {QObject::tr ("the serial port is closed")};
      // una scrittura persa (adattatore USB disturbato dalla RF) e' un errore, non un comando riuscito
      if (port_.write (data) != data.size () || (port_.bytesToWrite () && !port_.waitForBytesWritten (500)))
        throw nc::Error {QObject::tr ("cannot write to %1: %2").arg (name_, port_.errorString ())};
    }

    QByteArray read (int timeoutMs) override
    {
      if (!port_.isOpen ()) return {};
      if (!port_.bytesAvailable () && !port_.waitForReadyRead (timeoutMs > 0 ? timeoutMs : 1)) return {};
      return port_.readAll ();
    }

    void clear () override
    {
      if (!port_.isOpen ()) return;
      port_.readAll ();
      port_.clear (QSerialPort::Input);
    }

  private:
    QString name_;
    int baud_;
    QSerialPort::DataBits data_;
    QSerialPort::StopBits stop_;
    QSerialPort::FlowControl flow_;
    QSerialPort port_;
  };
}

void NbmNativeCatTransceiver::register_transceivers (logger_type *, TransceiverFactory::Transceivers * registry,
                                                     unsigned icom_id, unsigned kenwood_id, unsigned yaesu_id)
{
  using Caps = TransceiverFactory::Capabilities;
  (*registry)[icom_name] = Caps {icom_id, Caps::serial, true};
  (*registry)[kenwood_name] = Caps {kenwood_id, Caps::serial, true, true};   // TX1: audio dal connettore dati
  (*registry)[yaesu_name] = Caps {yaesu_id, Caps::serial, true};
}

auto NbmNativeCatTransceiver::serial_port (TransceiverFactory::ParameterPack const& params) -> PortMaker
{
  auto const family = params.rig_name == kenwood_name ? Family::Kenwood
    : params.rig_name == yaesu_name ? Family::Yaesu : Family::IcomCiv;
  return [params, family] () {return std::unique_ptr<Port> {new SerialPort {params, family}};};
}

auto NbmNativeCatTransceiver::ptt_line_on_cat_port (TransceiverFactory::ParameterPack const& p) -> PortLine
{
  if (TransceiverFactory::PTT_method_DTR != p.ptt_type && TransceiverFactory::PTT_method_RTS != p.ptt_type) return PortLine::none;
  // porta vuota o «None» = porta del CAT, come in Configuration e HamlibTransceiver; «\.COM3» = «COM3»
  auto plain = [] (QString s) {
    s = s.trimmed ();
    if (s.startsWith (QLatin1String {"\\\\.\\"})) s = s.mid (4);
    return s;
  };
  auto const ptt = plain (p.ptt_port);
  auto const same = ptt.isEmpty () || 0 == ptt.compare ("None", Qt::CaseInsensitive)
    || 0 == ptt.compare ("CAT", Qt::CaseInsensitive)
    || (!plain (p.serial_port).isEmpty () && 0 == ptt.compare (plain (p.serial_port), Qt::CaseInsensitive));
  if (!same) return PortLine::none;
  return TransceiverFactory::PTT_method_DTR == p.ptt_type ? PortLine::dtr : PortLine::rts;
}

NbmNativeCatTransceiver::NbmNativeCatTransceiver (logger_type * logger, Family family, PortMaker make_port,
                                                  std::unique_ptr<TransceiverBase> wrapped,
                                                  TransceiverFactory::ParameterPack const& params,
                                                  QObject * parent)
  : IcomSatmodeTransceiver {logger, params.poll_interval, parent}
  , family_ {family}
  , make_port_ {std::move (make_port)}
  , wrapped_ {std::move (wrapped)}
  , cat_ptt_ {TransceiverFactory::PTT_method_CAT == params.ptt_type}
  , params_ {params}
  , line_ {ptt_line_on_cat_port (params)}
  , rear_audio_ {TransceiverFactory::TX_audio_source_rear == params.audio_source}
  , force_dtr_ {params.force_dtr}
  , dtr_high_ {params.dtr_high}
  , force_rts_ {params.force_rts}
  , rts_high_ {params.rts_high}
  , hardware_handshake_ {TransceiverFactory::handshake_hardware == params.handshake}
  , power_on_ {rig__power == (params.poll_interval & rig__power)}   // voce 413
{
}

NbmNativeCatTransceiver::~NbmNativeCatTransceiver ()
{
  // ultima rete di sicurezza: mai lasciare il PTT acceso
  if (port_)
    {
      try
        {
          if (keyed_ && cat_ptt_ && driver_) driver_->setPtt (false, rear_audio_);
        }
      catch (...) {}
      try
        {
          key_line (false);
          port_->close ();
        }
      catch (...) {}
    }
}

auto NbmNativeCatTransceiver::to_mode (nc::Mode m) -> MODE
{
  switch (m)
    {
    case nc::Mode::CW: return CW;
    case nc::Mode::CWR: return CW_R;
    case nc::Mode::USB: return USB;
    case nc::Mode::LSB: return LSB;
    case nc::Mode::FSK: return FSK;
    case nc::Mode::FSKR: return FSK_R;
    case nc::Mode::DataU: return DIG_U;
    case nc::Mode::DataL: return DIG_L;
    case nc::Mode::AM: return AM;
    case nc::Mode::FM: return FM;
    case nc::Mode::DataFM: return DIG_FM;
    default: return UNK;
    }
}

nc::Mode NbmNativeCatTransceiver::from_mode (MODE m)
{
  switch (m)
    {
    case CW: return nc::Mode::CW;
    case CW_R: return nc::Mode::CWR;
    case USB: return nc::Mode::USB;
    case LSB: return nc::Mode::LSB;
    case FSK: return nc::Mode::FSK;
    case FSK_R: return nc::Mode::FSKR;
    case DIG_U: return nc::Mode::DataU;
    case DIG_L: return nc::Mode::DataL;
    case AM: return nc::Mode::AM;
    case FM: return nc::Mode::FM;
    case DIG_FM: return nc::Mode::DataFM;
    default: return nc::Mode::Unknown;
    }
}

void NbmNativeCatTransceiver::fail (nc::Error const& e)
{
  CAT_ERROR (e.what ());
  throw error {QString::fromStdString (e.what ())};
}

void NbmNativeCatTransceiver::key_line (bool on)
{
  if (!port_) return;
  if (PortLine::dtr == line_) port_->set_dtr (on);
  else if (PortLine::rts == line_) port_->set_rts (on);
}

int NbmNativeCatTransceiver::do_start ()
{
  CAT_TRACE ("starting");
  keyed_ = false;
  satmode_reset ();   // voce 660
  // con l'handshake hardware RTS lo comanda Windows (alto finche' la porta e' aperta): non puo' fare il PTT
  if (PortLine::rts == line_ && hardware_handshake_)
    throw error {tr ("native CAT: PTT on RTS of the CAT port does not work with Handshake Hardware, choose None")};
  if (wrapped_) wrapped_->start (0);
  try
    {
      nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::Port);   // voce 556
      port_ = make_port_ ();
      port_->open ();
      // subito dopo l'apertura, come Hamlib: la linea del PTT bassa; le altre come chieste nelle
      // Impostazioni (Force Control Lines), altrimenti basse
      bool dtr = force_dtr_ && dtr_high_;
      bool rts = !hardware_handshake_ && force_rts_ && rts_high_;
      if (PortLine::dtr == line_) dtr = false;
      if (PortLine::rts == line_) rts = false;
      port_->set_lines (dtr, rts);
      driver_ = nc::Driver::make (family_, port_.get ());
      // IC8TEM-Claude (16/12, voce 413, IZ0BTV): «Accendi la radio all'avvio». Solo la prima apertura; la
      // radio che si sta accendendo non risponde subito: identify si ritenta per 15 s al massimo.
      bool powering {false};
      if (power_on_)
        {
          power_on_ = false;
          powering = driver_->powerOn ();
          if (powering)
            CAT_INFO ("voce 413: accensione della radio chiesta via CAT (PS1;)");
          else
            CAT_WARNING ("voce 413: Icom CI-V nativo non sa accendere la radio (serve l'indirizzo): usare Hamlib");
        }
      QString model;
      QElapsedTimer waited;
      waited.start ();
      for (;;)
        {
          try
            {
              model = driver_->identify ();
              break;
            }
          catch (nc::Error const&)
            {
              if (!powering || waited.elapsed () > 15000) throw;
              port_->read (1000);   // attesa senza bloccare la porta: i byte del risveglio si buttano
              port_->clear ();
            }
        }
      // IC8TEM-Claude (11/12, revisione voce 41): una radio rimasta in TX (errore o riconnessione)
      // torna in ricezione prima di ogni altra cosa, con la verifica del driver
      if (cat_ptt_) driver_->setPtt (false, rear_audio_);
      nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::FirstRead);   // voce 556
      bool const satellite {satmode_found ()};   // voce 660
      auto const f = driver_->frequency ();
      auto const m = driver_->mode ();
      CAT_INFO ("native CAT: " << model << " at " << f << " Hz");
      update_rx_frequency (f);
      observe_mode (to_mode (m));
      // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): uno split rimasto acceso sulla radio faceva uscire la TX sul Sub
      // (o sul VFO B) mentre NBMODES mostrava una frequenza sola. Si spegne all'apertura, come fa Hamlib
      rig_split_ = !satellite && driver_->splitOn ();
      if (rig_split_ && driver_->splitOff ())
        {
          rig_split_ = false;
          CAT_INFO ("native CAT: split was on at the radio, switched off");
        }
    }
  catch (nc::Error const& e)
    {
      driver_.reset ();
      if (port_) port_->close ();
      port_.reset ();
      fail (e);
    }
  return 0;
}

void NbmNativeCatTransceiver::do_stop ()
{
  if (keyed_)
    {
      try
        {
          if (cat_ptt_ && driver_) driver_->setPtt (false, rear_audio_);
        }
      catch (...) {}
      keyed_ = false;
    }
  key_line (false);                             // sempre, anche se non risulta in TX
  // voce 413: spegnimento armato da power_off (solo alla chiusura di NBMODES), dopo il ritorno in ricezione
  if (power_off_armed_ && driver_ && !keyed_)
    {
      try
        {
          driver_->powerOff ();
          CAT_INFO ("voce 413: comando di spegnimento mandato alla radio alla chiusura di NBMODES");
        }
      catch (nc::Error const& e)
        {
          CAT_WARNING ("voce 413: spegnimento via CAT non riuscito: " << e.what ());
        }
    }
  power_off_armed_ = false;
  driver_.reset ();
  if (port_) port_->close ();
  port_.reset ();
  if (wrapped_) wrapped_->stop ();
  CAT_TRACE ("stopped");
}

// IC8TEM-Claude (16/12, voce 413, IZ0BTV): «Spegni la radio alla chiusura» (Icom 18 00, Kenwood/Yaesu PS0;).
// Solo radio collegata e in ricezione; qui si arma soltanto: spegne do_stop, subito dopo.
// Un rifiuto resta nel log e non ferma la chiusura.
void NbmNativeCatTransceiver::power_off ()
{
  if (!driver_ || !port_ || !state ().online ())
    {
      CAT_INFO ("voce 413: spegnimento saltato, radio non collegata");
      return;
    }
  if (keyed_ || state ().ptt ())
    {
      CAT_WARNING ("voce 413: spegnimento saltato, la radio e' in trasmissione");
      return;
    }
  power_off_armed_ = true;
  CAT_INFO ("voce 413: spegnimento della radio armato, lo fa lo stop");
}

bool NbmNativeCatTransceiver::frequency_readback_expected (RigFrequency::Path path, Frequency target) const
{
  // voce 660: in modalita' satellite il Sub si scrive e basta
  return !state ().ptt () && (path == RigFrequency::Path::Rx || (target && !satmode ()));
}

// IC8TEM-Claude (22/12, voce 660, IC8TEM: QO-100 e RS-44): i comandi della modalita' satellite, le regole sono in
// IcomSatmodeTransceiver
nc::Driver& NbmNativeCatTransceiver::connected ()
{
  if (!driver_) throw error {tr ("native CAT: the radio is not connected")};
  return *driver_;
}

bool NbmNativeCatTransceiver::sat_is_on ()
{
  return connected ().satelliteOn ();
}

void NbmNativeCatTransceiver::sat_switch (bool on)
{
  if (on && rig_split_ && connected ().splitOff ()) rig_split_ = false;   // split e modalita' satellite non stanno insieme
  connected ().setSatellite (on);
}

void NbmNativeCatTransceiver::sat_select (bool sub)
{
  connected ().selectBand (sub);
}

void NbmNativeCatTransceiver::sat_frequency (bool sub, Frequency f)
{
  connected ().setBandFrequency (sub, f);
}

void NbmNativeCatTransceiver::sat_mode (MODE m)
{
  connected ().setMode (from_mode (m));
}

auto NbmNativeCatTransceiver::sat_read_mode () -> MODE
{
  return to_mode (connected ().mode ());
}

void NbmNativeCatTransceiver::do_frequency (Frequency f, MODE m, bool no_ignore)
{
  CAT_TRACE (f << ' ' << state ());
  if (satmode ()) return satmode_frequency (f, m, no_ignore);   // voce 660
  if (!driver_) throw error {tr ("native CAT: the radio is not connected")};
  driver_->exchangeBands = !keyed_ && !state ().ptt ();   // voce 712
  try
    {
      driver_->setFrequency (f);
    }
  catch (nc::Error const& e) {fail (e);}
  update_rx_frequency (f);
  if (UNK != m) do_mode (m);
}

void NbmNativeCatTransceiver::do_tx_frequency (Frequency tx, MODE m, bool no_ignore)
{
  CAT_TRACE (tx << ' ' << state ());
  if (satmode ()) return satmode_tx_frequency (tx, m, no_ignore);   // voce 660
  // la radio non ha accettato la modalita' satellite: il prossimo comando passa dal Fake It
  if (tx && satellite ().active && !no_ignore) return defer_frequency (RigFrequency::Path::Tx);
  if (tx)
    throw error {tr ("native CAT: split on the radio is not supported, choose Split Operation \"Fake It\"")};
  update_split (false);
  update_other_frequency (0);
}

void NbmNativeCatTransceiver::do_mode (MODE m)
{
  CAT_TRACE (m << ' ' << state ());
  if (!driver_) throw error {tr ("native CAT: the radio is not connected")};
  if (satmode ()) return satmode_mode (m);   // voce 660
  try
    {
      driver_->setMode (from_mode (m));
    }
  catch (nc::Error const& e) {fail (e);}
  update_mode (m);
}

// IC8TEM-Claude (1/1/2027, voce 926): stessi parametri di SerialPort qui sopra
bool NbmNativeCatTransceiver::ptt_guard_plan (nbm::pttguard::Plan& plan) const
{
  if (!cat_ptt_ || !driver_) return false;
  auto const command = driver_->releaseCommand (), reply = driver_->releaseReply ();
  auto port = params_.serial_port.trimmed ();
  if (port.startsWith (QLatin1String {"\\\\.\\"})) port = port.mid (4);
  auto const name = port.toLatin1 ();
  if (command.isEmpty () || name.isEmpty () || !nbm::pttguard::put (plan.port, sizeof plan.port, name.constData (), name.size ())
      || !nbm::pttguard::addStep (plan, command.constData (), command.size (), reply.constData (), reply.size (),
                                  reply.isEmpty () ? 200 : 500, !reply.isEmpty ())) return false;
  plan.route = nbm::pttguard::Route::serial;
  plan.baud = params_.baud > 0 ? params_.baud : 9600;
  plan.dataBits = TransceiverFactory::seven_data_bits == params_.data_bits ? 7 : 8;
  plan.stopBits = TransceiverFactory::two_stop_bits == params_.stop_bits
    || (TransceiverFactory::one_stop_bit != params_.stop_bits && Family::Yaesu == family_) ? 2 : 1;
  plan.flow = hardware_handshake_ ? 2 : TransceiverFactory::handshake_XonXoff == params_.handshake ? 1 : 0;
  plan.dtr = force_dtr_ && dtr_high_;
  plan.rts = !hardware_handshake_ && force_rts_ && rts_high_;
  // un comando di NBMODES tagliato a meta' puo' rovinare il primo: dove la radio non risponde si manda due volte
  plan.sendAtLeast = reply.isEmpty () ? 2 : 1;
  return true;
}

void NbmNativeCatTransceiver::do_ptt (bool on)
{
  CAT_TRACE (on << ' ' << state ());
  if (on) satmode_check_ptt ();   // voce 660
  // voce 557: split riacceso dall'operatore: si spegne prima del PTT. Non si dichiara nello stato: con «Fake It»
  // EmulateSplitTransceiver chiuderebbe il CAT, e in ascolto l'operatore puo' tenerlo
  if (on && rig_split_ && driver_)
    {
      try
        {
          if (!driver_->splitOff ()) throw nc::Error {tr ("native CAT: split is on at the radio and it refuses to switch it off")};
        }
      catch (nc::Error const& e) {fail (e);}
      rig_split_ = false;
      CAT_INFO ("native CAT: split was on at the radio, switched off before transmitting");
    }
  if (cat_ptt_)
    {
      if (!driver_)
        {
          if (on) throw error {tr ("native CAT: the radio is not connected")};
        }
      else
        try
          {
            driver_->setPtt (on, rear_audio_);
          }
        catch (nc::Error const& e)
          {
            if (on)
              {
                try {driver_->setPtt (false, rear_audio_);} catch (...) {}
                keyed_ = false;
              }
            // spegnendo: la radio non e' tornata in RX. keyed_ resta vero (do_stop riprova) e
            // l'errore porta il CAT fuori linea con il messaggio a schermo
            fail (e);
          }
    }
  else if (PortLine::none != line_)
    {
      if (on && !port_) throw error {tr ("native CAT: the radio is not connected")};
      key_line (on);
    }
  else if (wrapped_)
    {
      TransceiverState new_state {wrapped_->state ()};
      new_state.ptt (on);
      wrapped_->set (new_state, 0);
    }
  keyed_ = on;
  update_PTT (on);
}

void NbmNativeCatTransceiver::do_poll ()
{
  // in TX niente letture: una radio lenta a rispondere ritarderebbe il ritorno in RX (stesso thread)
  if (!driver_ || keyed_) return;
  try
    {
      if (!state ().ptt ())
        {
          auto const f = driver_->frequency ();
          if (satmode_reads_tx (f)) return;                      // voce 660: Sub scelto a mano, non e' la ricezione
          if (f) update_rx_frequency (f);
          if (!satmode ()) rig_split_ = driver_->splitOn ();     // voce 557: si spegne in do_ptt, prima della TX
        }
      observe_mode (mode_read (to_mode (driver_->mode ())));     // voce 660: radio senza modi dati
    }
  catch (nc::Error const& e) {fail (e);}
}
