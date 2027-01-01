#ifndef HAMLIB_TRANSCEIVER_HPP_
#define HAMLIB_TRANSCEIVER_HPP_

#include <tuple>
#include <QString>
#include <hamlib/rig.h>

#include "TransceiverFactory.hpp"
#include "PollingTransceiver.hpp"
#include "pimpl_h.hpp"

// hamlib transceiver and PTT mostly delegated directly to hamlib Rig class
class HamlibTransceiver final
  : public PollingTransceiver
{
  Q_OBJECT                      // for translation context

public:
  static void register_transceivers (logger_type *, TransceiverFactory::Transceivers *);
  static void unregister_transceivers ();

  explicit HamlibTransceiver (logger_type *, unsigned model_number, TransceiverFactory::ParameterPack const&,
                              QObject * parent = nullptr);
  explicit HamlibTransceiver (logger_type *, TransceiverFactory::PTTMethod ptt_type, QString const& ptt_port,
                              QObject * parent = nullptr);
  ~HamlibTransceiver ();

private:
  void load_user_settings ();
  int do_start () override;
  void do_stop () override;
  void do_frequency (Frequency, MODE, bool no_ignore) override;
  void do_tx_frequency (Frequency, MODE, bool no_ignore) override;
  void do_mode (MODE) override;
  void do_ptt (bool) override;
  bool ptt_guard_plan (nbm::pttguard::Plan&) const override;   // voce 926
  void do_tune (bool) override;

  void do_poll () override;
  void set_agc_off () override;
  void query_rf_power () override;
  void set_rf_power (int percent) override;
  void power_off () override;   // voce 413
  bool frequency_readback_expected (RigFrequency::Path, Frequency) const override;
  bool mode_readback_expected () const override;

  // IC8TEM-Claude (22/12, voce 660, IC8TEM): bande satellite QO-100 e RS-44 (TransceiverBase::Satellite). Con le Icom da
  // satellite (IC-9700, IC-9100, IC-910H) si usa la loro modalita' satellite: Main = ricezione, Sub = trasmissione
  void do_satellite (Satellite const& now, MODE back) override;
  rmode_t rig_mode (MODE) const;                              // modo per la radio, senza dati se non li ha
  bool mode_change_required (MODE, rmode_t current) const;
  MODE mode_read (rmode_t) const;                             // modo letto, detto come l'aveva chiesto il programma
  MODE tx_mode_wanted (MODE) const;                           // modo da mettere adesso sul VFO di trasmissione, UNK = nessuno
  void tx_mode_done (MODE);
  void restore_tx_mode (MODE back);
  void find_data_modes (Satellite const& now);
  int set_mode_or_voice (vfo_t, MODE);
  bool mode_on_chosen_vfo_only () const;                      // radio che cambia il modo solo sul VFO scelto (TS-2000)
  int other_vfo_mode (vfo_t here, vfo_t there, MODE, MODE expected = UNK);
  void tx_vfo_mode (std::tuple<vfo_t, vfo_t> const& vfos, MODE);
  bool satmode_rig () const;
  void satmode_on ();
  void satmode_off ();
  void satmode_select (bool tx);
  bool satmode_reads_tx (Frequency) const;
  bool satmode_mode (MODE);
  void satmode_frequency (Frequency, MODE, bool no_ignore);
  void satmode_tx_frequency (Frequency, MODE, bool no_ignore);

  bool ptt_on_ = false;
  bool do_pwr_ = false;
  bool do_swr_ = false;
  bool power_off_armed_ = false;   // voce 413: power_off chiesto, lo esegue do_stop
  bool rf_power_ok_ = false;   // NBMODES (voce 47): radio aperta che legge e scrive RIG_LEVEL_RFPOWER
  // IC8TEM-Claude (18/12, voce 504, IU8MHG): FT-847, potenza in TX dal misuratore PO (Transceiver/NbmFt847Meter.hpp)
  bool pwr_requested_ = false;      // casella «Leggere e visualizzare PWR e SWR» (do_pwr_ si spegne in do_start senza wattmetro)
  bool ft847_po_meter_ = false;     // FT-847 aperto: in TX si legge RIG_LEVEL_ALC (stato TX 0xF7) come potenza
  bool tx_wanted_ = false;          // NBMODES ha chiesto la TX (anche con PTT VOX, dove ptt_on_ resta spento)
  bool rf_power_fixed_ = false;     // radio aperta via CAT che non accetta RIG_LEVEL_RFPOWER: scritta al posto del cursore

  class impl;
  pimpl<impl> m_;
};

#endif
