// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 41): radio "Icom CI-V (native)", "Kenwood/Elecraft (native)" e
// "Yaesu NEWCAT (native)" in Impostazioni > Radio. CAT sulla seriale senza Hamlib, con i driver di
// NbmNativeCat (stesse famiglie che MSHV di LZ2HV pilota da se'). Il modello si riconosce dalla radio.
//
// PTT, in ordine di sicurezza:
//  - CAT: solo il comando del driver (1C 00 01, TX;/TX1;), mai durante avvio, lettura o cambio di frequenza;
//  - DTR/RTS sulla stessa porta del CAT: la linea si abbassa appena aperta la porta e alla chiusura;
//  - DTR/RTS su un'altra porta o VOX: il PTT di Hamlib (radio "None") avvolto, come Icom LAN e HRD.
// Lo split "Rig" non c'e': la fabbrica avvolge sempre in EmulateSplitTransceiver («Fake It»). Eccezione (voce 660): le bande
// satellite con IC-9700, IC-9100 e IC-910H, che trasmettono sul Sub (IcomSatmodeTransceiver).
#ifndef NBM_NATIVE_CAT_TRANSCEIVER_HPP__
#define NBM_NATIVE_CAT_TRANSCEIVER_HPP__

#include <functional>
#include <memory>

#include "TransceiverFactory.hpp"
#include "IcomSatmodeTransceiver.hpp"
#include "NbmNativeCat.hpp"

class NbmNativeCatTransceiver final
  : public IcomSatmodeTransceiver
{
  Q_OBJECT;                     // per il contesto delle traduzioni

public:
  static char const * const icom_name;      // "Icom CI-V (native)"
  static char const * const kenwood_name;   // "Kenwood/Elecraft (native)"
  static char const * const yaesu_name;     // "Yaesu NEWCAT (native)"
  static void register_transceivers (logger_type *, TransceiverFactory::Transceivers *,
                                     unsigned icom_id, unsigned kenwood_id, unsigned yaesu_id);

  // linea del PTT sulla stessa porta del CAT (DTR o RTS), comandata qui e non da Hamlib
  enum class PortLine {none, dtr, rts};

  // canale verso la radio; di serie la seriale di params, le prove passano una radio finta
  class Port : public nbm::nativecat::Link
  {
  public:
    virtual void open () = 0;               // eccezione se la porta non si apre
    virtual void close () = 0;
    virtual void set_lines (bool dtr, bool rts) = 0;
    virtual void set_dtr (bool) = 0;
    virtual void set_rts (bool) = 0;
  };
  using PortMaker = std::function<std::unique_ptr<Port> ()>;
  static PortMaker serial_port (TransceiverFactory::ParameterPack const&);

  explicit NbmNativeCatTransceiver (logger_type *, nbm::nativecat::Family, PortMaker,
                                    std::unique_ptr<TransceiverBase> wrapped,
                                    TransceiverFactory::ParameterPack const&,
                                    QObject * parent = nullptr);
  ~NbmNativeCatTransceiver ();

  static PortLine ptt_line_on_cat_port (TransceiverFactory::ParameterPack const&);
  static MODE to_mode (nbm::nativecat::Mode);
  static nbm::nativecat::Mode from_mode (MODE);

  void power_off () override;     // voce 413: spegnimento alla chiusura di NBMODES
  bool satellite_duplex () const noexcept override {return satmode_usable ();}   // voce 660

protected:
  int do_start () override;
  void do_stop () override;
  void do_frequency (Frequency, MODE, bool no_ignore) override;
  void do_tx_frequency (Frequency, MODE, bool no_ignore) override;
  void do_mode (MODE) override;
  void do_ptt (bool on) override;
  bool ptt_guard_plan (nbm::pttguard::Plan&) const override;   // voce 926
  void do_poll () override;
  bool frequency_readback_expected (RigFrequency::Path, Frequency) const override;
  // voce 660
  bool sat_available () const override {return driver_ && driver_->satellite ();}
  bool sat_is_on () override;
  void sat_switch (bool on) override;
  void sat_select (bool sub) override;
  void sat_frequency (bool sub, Frequency) override;
  void sat_mode (MODE) override;
  MODE sat_read_mode () override;
  bool has_data_modes () const override {return !driver_ || driver_->dataModes ();}

private:
  nbm::nativecat::Driver& connected ();                  // eccezione se la radio non e' collegata
  void key_line (bool on);
  [[noreturn]] void fail (nbm::nativecat::Error const&);

  nbm::nativecat::Family family_;
  PortMaker make_port_;
  std::unique_ptr<Port> port_;
  std::unique_ptr<nbm::nativecat::Driver> driver_;
  std::unique_ptr<TransceiverBase> wrapped_;   // PTT di Hamlib su un'altra porta, puo' essere nullo
  bool cat_ptt_;
  TransceiverFactory::ParameterPack params_;   // voce 926
  PortLine line_;
  bool rear_audio_;
  bool force_dtr_, dtr_high_, force_rts_, rts_high_, hardware_handshake_;
  bool keyed_ {false};
  bool rig_split_ {false};               // voce 557: split acceso sulla radio all'ultima lettura
  bool power_on_;                // voce 413: PS1; prima di identify (solo la prima apertura)
  bool power_off_armed_ {false};  // voce 413: power_off chiesto, lo esegue do_stop
};

#endif
