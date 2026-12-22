// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 68): radio "Icom LAN". Vedi IcomLanTransceiver.hpp.
#include "IcomLanTransceiver.hpp"

#include <QElapsedTimer>
#include <QList>

#include <algorithm>

#include "Audio/NbmIcomLan.hpp"
#include "Transceiver/NbmCatTiming.hpp"   // IC8TEM-Claude (22/12, voce 556): durata di ogni passaggio dell'apertura

#include "moc_IcomLanTransceiver.cpp"

namespace
{
  int const replyTimeoutMs = 1000;
  int const connectTimeoutMs = 25000;

  // un pacchetto CI-V puo' portare piu' trame FE FE ... FD
  QList<QByteArray> split_frames (QByteArray const& data)
  {
    QList<QByteArray> frames;
    int at = 0;
    while ((at = data.indexOf ("\xFE\xFE", at)) >= 0)
      {
        int const end = data.indexOf (char (0xFD), at + 2);
        if (end < 0) break;
        frames << data.mid (at, end - at + 1);
        at = end + 1;
      }
    return frames;
  }
}

char const * const IcomLanTransceiver::name {"Icom LAN"};

void IcomLanTransceiver::register_transceivers (logger_type *, TransceiverFactory::Transceivers * registry, unsigned id)
{
  (*registry)[name] = TransceiverFactory::Capabilities {id, TransceiverFactory::Capabilities::network, true};
}

IcomLanTransceiver::IcomLanTransceiver (logger_type * logger, std::unique_ptr<TransceiverBase> wrapped,
                                        QString const& address, bool use_for_ptt,
                                        int poll_interval, QObject * parent)
  : IcomSatmodeTransceiver {logger, poll_interval, parent}
  , wrapped_ {std::move (wrapped)}
  , use_for_ptt_ {use_for_ptt}
  , address_ {address}
{
}

auto IcomLanTransceiver::modeFromCiv (int civMode, bool data) -> MODE
{
  switch (civMode)
    {
    case 0x00: return data ? DIG_L : LSB;
    case 0x01: return data ? DIG_U : USB;
    case 0x02: return AM;
    case 0x03: return CW;
    case 0x04: return FSK;
    case 0x05:
    case 0x06: return data ? DIG_FM : FM;
    case 0x07: return CW_R;
    case 0x08: return FSK_R;
    default: return UNK;
    }
}

int IcomLanTransceiver::civMode (MODE m, bool * data)
{
  if (data) *data = DIG_U == m || DIG_L == m || DIG_FM == m;
  switch (m)
    {
    case LSB: case DIG_L: return 0x00;
    case AM: return 0x02;
    case CW: return 0x03;
    case FSK: return 0x04;
    case FM: case DIG_FM: return 0x05;
    case CW_R: return 0x07;
    case FSK_R: return 0x08;
    default: return 0x01;                  // USB, DIG_U
    }
}

int IcomLanTransceiver::do_start ()
{
  CAT_TRACE ("starting");
  if (wrapped_) wrapped_->start (0);
  nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::Server);   // voce 556

  auto settings = nbm::icomlan::settings ();
  QString host;
  int port {nbm::icomlan::defaultControlPort};
  nbm::icomlan::splitHostPort (address_.trimmed ().isEmpty () ? settings.host : address_, &host, &port);
  if (host.isEmpty ())
    throw error {tr ("Icom LAN: write the address of the radio in Settings > Radio > Network Server")};
  settings.host = host;
  settings.controlPort = port;
  if (settings.password.isEmpty ()) settings.password = nbm::icomlan::loadPassword (settings.user, host);
  if (settings.password.isEmpty ())
    throw error {tr ("Icom LAN: the password for %1 is not in the system keychain, write it again in Settings > Radio")
                 .arg (nbm::icomlan::secretAccount (settings.user, host))};

  auto & session = nbm::IcomLanSession::instance ();
  session.open (settings);
  if (nbm::IcomLanCore::Connected != session.waitSettled (connectTimeoutMs))
    {
      auto const why = session.statusText ();
      session.close ();
      CAT_ERROR ("Icom LAN connection failed: " << why);
      throw error {why.isEmpty () ? tr ("Icom LAN: no connection to %1").arg (host) : why};
    }
  civ_ = session.radioCivAddress () ? session.radioCivAddress () : 0x94;
  auto model = session.radioName ();
  if (model.isEmpty ()) model = nbm::icomlan::modelName (civ_);
  CAT_INFO ("Icom LAN: " << model << " CI-V 0x" << QString::number (civ_, 16).toUpper () << " at " << host << ':' << port);
  mode_split_.reset ();
  satmode_reset ();   // voce 660
  keyed_ = false;
  nbm::cat::openTiming ().enter (nbm::cat::OpenTiming::Step::FirstRead);   // voce 556
  bool const satellite {satmode_found ()};   // voce 660
  update_rx_frequency (read_frequency ());
  observe_mode (read_mode ());
  // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): uno split rimasto acceso sulla radio faceva uscire la TX sul Sub (o
  // sul VFO B) mentre NBMODES mostrava una frequenza sola
  rig_split_ = !satellite && mode_split_.splitOn ();
  if (rig_split_ && mode_split_.splitOff ())
    {
      rig_split_ = false;
      CAT_INFO ("Icom LAN: split was on at the radio, switched off");
    }
  update_split (false);
  update_other_frequency (0);
  return 0;
}

void IcomLanTransceiver::do_stop ()
{
  auto & session = nbm::IcomLanSession::instance ();
  if (keyed_)
    {
      try {command (QByteArray::fromHex ("1C0000"));} catch (...) {}
      keyed_ = false;
    }
  session.setTxKeyed (false);
  session.close ();
  if (wrapped_) wrapped_->stop ();
  CAT_TRACE ("stopped");
}

QByteArray IcomLanTransceiver::command (QByteArray const& body, bool * accepted)
{
  auto & session = nbm::IcomLanSession::instance ();
  if (nbm::IcomLanCore::Connected != session.state ())
    throw error {tr ("Icom LAN: the radio is not connected (%1)").arg (session.statusText ())};
  CAT_TRACE ("CI-V " << QString::fromLatin1 (body.toHex (' ')));
  session.clearCiv ();
  for (int attempt = 0; attempt < 2; ++attempt)
    {
      session.sendCiv (nbm::icomlan::civFrame (civ_, nbm::icomlan::controllerAddress, body));
      QElapsedTimer t;
      t.start ();
      QByteArray chunk;
      while (t.elapsed () < replyTimeoutMs
             && session.waitCiv (&chunk, int (replyTimeoutMs - t.elapsed ())))
        for (auto const& f : split_frames (chunk))
          {
            if (f.size () < 6) continue;
            int const to = quint8 (f.at (2));
            int const from = quint8 (f.at (3));
            if (nbm::icomlan::controllerAddress == from) continue;      // eco del comando
            if (nbm::icomlan::controllerAddress != to) continue;        // trasmissione libera (00)
            auto const payload = f.mid (4, f.size () - 5);
            if (payload == QByteArray {"\xFB", 1})
              {
                if (accepted) *accepted = true;
                return {};
              }
            if (payload == QByteArray {"\xFA", 1})
              {
                if (accepted) *accepted = false;
                CAT_WARNING ("CI-V NG for " << QString::fromLatin1 (body.toHex (' ')));
                return {};
              }
            bool const sub = body.size () > 1 && (0x1A == quint8 (body.at (0)) || 0x1C == quint8 (body.at (0))
                                                 || 0x25 == quint8 (body.at (0))
                                                 // voce 660: 16 5A e lettura del modo con 26 01
                                                 || 0x16 == quint8 (body.at (0)) || 0x26 == quint8 (body.at (0)));
            if (!payload.isEmpty () && payload.at (0) == body.at (0)
                && (!sub || (payload.size () > 1 && payload.at (1) == body.at (1))))
              {
                if (accepted) *accepted = true;
                return payload;
              }
          }
      CAT_WARNING ("CI-V no answer to " << QString::fromLatin1 (body.toHex (' ')) << (attempt ? "" : ", retrying"));
    }
  throw error {tr ("Icom LAN: the radio did not answer the CI-V command %1").arg (QString::fromLatin1 (body.toHex (' ')))};
}

auto IcomLanTransceiver::read_frequency () -> Frequency
{
  auto const reply = command (QByteArray::fromHex ("03"));
  if (reply.size () < 6)
    throw error {tr ("Icom LAN: unexpected frequency reply %1").arg (QString::fromLatin1 (reply.toHex (' ')))};
  frequency_bytes_ = reply.size () - 1;
  return nbm::icomlan::frequencyFromBcd (reply, 1, frequency_bytes_);
}

auto IcomLanTransceiver::read_mode () -> MODE
{
  bool data {false};
  auto const m = mode_split_.mode (&data);
  return m < 0 ? UNK : modeFromCiv (m, data);
}

void IcomLanTransceiver::set_frequency (Frequency f, bool other_vfo)
{
  auto const bcd = nbm::icomlan::bcdFrequency (f, std::max (5, frequency_bytes_));
  bool ok {false};
  if (other_vfo) command (QByteArray::fromHex ("2501") + bcd, &ok);
  else command (QByteArray::fromHex ("05") + bcd, &ok);
  // voce 660: dopo un satellite la banda puo' essere rimasta sull'altro ricevitore
  if (!ok && !other_vfo && bands_moved () && sat_available () && satmode_civ_.exchange ())
    command (QByteArray::fromHex ("05") + bcd, &ok);
  if (!ok)
    throw error {tr ("Icom LAN: the radio refused the frequency %1 Hz").arg (f)};
}

bool IcomLanTransceiver::frequency_readback_expected (RigFrequency::Path path, Frequency target) const
{
  // voce 660: in modalita' satellite il Sub si scrive e basta
  return !state ().ptt () && (path == RigFrequency::Path::Rx || (target && !satmode ()));
}

// IC8TEM-Claude (22/12, voce 660, IC8TEM: QO-100 e RS-44): i comandi della modalita' satellite, le regole sono in
// IcomSatmodeTransceiver
void IcomLanTransceiver::sat_switch (bool on)
{
  if (on && (state ().split () || rig_split_) && mode_split_.splitOff ())   // split e modalita' satellite non stanno insieme
    {
      rig_split_ = false;
      update_split (false);
    }
  if (!satmode_civ_.set (civ_, on)) throw error {tr ("Icom LAN: the radio refused the satellite mode")};
}

void IcomLanTransceiver::sat_select (bool sub)
{
  if (!satmode_civ_.select (sub)) throw error {tr ("Icom LAN: the radio refused the satellite mode")};
}

void IcomLanTransceiver::sat_frequency (bool sub, Frequency f)
{
  if (!satmode_civ_.frequency (sub, QByteArray::fromHex ("05")
                               + nbm::icomlan::bcdFrequency (f, std::max (5, frequency_bytes_))))
    throw error {tr ("Icom LAN: the radio refused the frequency %1 Hz").arg (f)};
}

void IcomLanTransceiver::sat_mode (MODE m)
{
  bool data {false};
  auto const civ_mode = civMode (m, &data);
  if (!mode_split_.setMode (civ_mode, data)) CAT_WARNING ("Icom LAN: the radio refused the mode");
}

// modo del VFO non scelto, quello di trasmissione con lo split
auto IcomLanTransceiver::split_read_mode () -> MODE
{
  auto const r = command (QByteArray::fromHex ("2601"));
  return r.size () >= 4 ? modeFromCiv (quint8 (r.at (2)), r.at (3)) : UNK;
}

void IcomLanTransceiver::split_mode (MODE m)
{
  bool data {false};
  auto const civ_mode = civMode (m, &data);
  command (QByteArray::fromHex ("2601") + mode_split_.modeBytes (civ_mode, data));
}

void IcomLanTransceiver::do_frequency (Frequency f, MODE m, bool no_ignore)
{
  CAT_TRACE (f << ' ' << state ());
  if (satmode ()) return satmode_frequency (f, m, no_ignore);   // voce 660
  set_frequency (f, false);
  update_rx_frequency (f);
  if (UNK != m) do_mode (m);
}

void IcomLanTransceiver::do_tx_frequency (Frequency tx, MODE mode, bool no_ignore)
{
  CAT_TRACE (tx << ' ' << state ());
  if (satmode ()) return satmode_tx_frequency (tx, mode, no_ignore);   // voce 660
  mode = tx_mode_wanted (mode);                                        // senza satellite resta com'e'
  if (tx)
    {
      set_frequency (tx, true);
      command (QByteArray::fromHex ("0F01"));
      if (UNK != mode)
        {
          bool data {false};
          auto const m = civMode (mode, &data);
          command (QByteArray::fromHex ("2601") + mode_split_.modeBytes (m, data));   // modo del VFO non scelto (voce 557: DATA e filtro dell'operatore)
          tx_mode_done (mode);
        }
    }
  else
    {
      command (QByteArray::fromHex ("0F00"));
    }
  rig_split_ = false;                    // voce 557: da qui lo split e' quello chiesto dal programma
  update_split (tx);
  update_other_frequency (tx);
}

void IcomLanTransceiver::do_mode (MODE m)
{
  CAT_TRACE (m << ' ' << state ());
  if (satmode ()) return satmode_mode (m);   // voce 660
  bool data {false};
  auto const civ_mode = civMode (m, &data);
  if (!mode_split_.setMode (civ_mode, data)) CAT_WARNING ("Icom LAN: the radio refused the mode");
  update_mode (m);
}

void IcomLanTransceiver::do_ptt (bool on)
{
  CAT_TRACE (on << ' ' << state ());
  auto & session = nbm::IcomLanSession::instance ();
  if (on) satmode_check_ptt ();                // voce 660
  if (on && rig_split_)                        // voce 557: split riacceso a mano, come nel CAT nativo
    {
      if (!mode_split_.splitOff ()) throw error {tr ("Icom LAN: split is on at the radio and it refuses to switch it off")};
      rig_split_ = false;
      CAT_INFO ("Icom LAN: split was on at the radio, switched off before transmitting");
    }
  if (on) session.setTxKeyed (true);           // l'audio TX va alla radio solo in trasmissione
  if (use_for_ptt_)
    {
      bool ok {false};
      command (on ? QByteArray::fromHex ("1C0001") : QByteArray::fromHex ("1C0000"), &ok);
      if (!ok && on)
        {
          session.setTxKeyed (false);
          throw error {tr ("Icom LAN: the radio refused to transmit")};
        }
    }
  else
    {
      Q_ASSERT (wrapped_);
      TransceiverState new_state {wrapped_->state ()};
      new_state.ptt (on);
      wrapped_->set (new_state, 0);
    }
  keyed_ = on;
  if (!on) session.setTxKeyed (false);
  update_PTT (on);
}

void IcomLanTransceiver::do_poll ()
{
  if (!state ().ptt ())
    {
      auto const f = read_frequency ();
      if (satmode_reads_tx (f)) return;                        // voce 660: Sub scelto a mano, non e' la ricezione
      if (f) update_rx_frequency (f);
      if (!satmode ())                                         // voce 660: in modalita' satellite niente 0F, 25 e 26
        {
          bool const split = mode_split_.splitOn ();           // voce 557
          if (!state ().split ()) rig_split_ = split;          // non chiesto da NBMODES: si spegne in do_ptt
        }
      if (state ().split () && !satmode ())
        {
          auto const reply = command (QByteArray::fromHex ("2501"));
          if (reply.size () >= 7) update_other_frequency (nbm::icomlan::frequencyFromBcd (reply, 2, reply.size () - 2));
        }
    }
  observe_mode (mode_read (read_mode ()));                     // voce 660: radio senza modi dati
}
