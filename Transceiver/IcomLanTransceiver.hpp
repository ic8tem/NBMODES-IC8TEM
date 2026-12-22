// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 68): radio "Icom LAN" in Impostazioni > Radio. CAT con i comandi CI-V
// sul flusso 50002 della connessione Icom LAN (Audio/NbmIcomLan), PTT via CAT (1C 00), audio a
// 48 kHz sul flusso 50003 (Audio/NbmIcomLanAudio). Il modello si riconosce dall'indirizzo CI-V
// che la radio annuncia al collegamento. Riconoscimenti in Audio/NbmIcomLan.hpp.
#ifndef ICOM_LAN_TRANSCEIVER_HPP__
#define ICOM_LAN_TRANSCEIVER_HPP__

#include <memory>

#include <QByteArray>
#include <QString>

#include "TransceiverFactory.hpp"
#include "IcomSatmodeTransceiver.hpp"
#include "NbmIcomCiv.hpp"

class IcomLanTransceiver final
  : public IcomSatmodeTransceiver
{
  Q_OBJECT;                     // per il contesto delle traduzioni

public:
  static char const * const name;            // "Icom LAN"
  static void register_transceivers (logger_type *, TransceiverFactory::Transceivers *, unsigned id);

  // prende possesso del trasmettitore avvolto (PTT di Hamlib se il PTT non e' via CAT)
  explicit IcomLanTransceiver (logger_type *, std::unique_ptr<TransceiverBase> wrapped,
                               QString const& address, bool use_for_ptt,
                               int poll_interval, QObject * parent = nullptr);

  // modi CI-V (comandi 04/06) <-> modi del programma; data: comando 1A 06
  static MODE modeFromCiv (int civMode, bool data);
  static int civMode (MODE, bool * data);

protected:
  int do_start () override;
  void do_stop () override;
  void do_frequency (Frequency, MODE, bool no_ignore) override;
  void do_tx_frequency (Frequency, MODE, bool no_ignore) override;
  void do_mode (MODE) override;
  void do_ptt (bool on) override;
  void do_poll () override;
  bool frequency_readback_expected (RigFrequency::Path, Frequency) const override;
  // voce 660: bande satellite, IC-9700 (IcomSatmodeTransceiver)
  bool sat_available () const override {return nbm::IcomSatMode::available (civ_);}
  bool sat_is_on () override {return satmode_civ_.on (civ_);}
  void sat_switch (bool on) override;
  void sat_select (bool sub) override;
  void sat_frequency (bool sub, Frequency) override;
  void sat_mode (MODE) override;
  MODE sat_read_mode () override {return read_mode ();}
  bool has_data_modes () const override {return mode_split_.hasDataModes ();}
  MODE split_read_mode () override;
  void split_mode (MODE) override;

private:
  // manda un comando CI-V e rende la risposta (dal byte di comando); vuoto = FB (va bene)
  QByteArray command (QByteArray const& body, bool * accepted = nullptr);
  void set_frequency (Frequency, bool other_vfo);
  Frequency read_frequency ();
  MODE read_mode ();

  std::unique_ptr<TransceiverBase> wrapped_; // puo' essere nullo
  bool use_for_ptt_;
  QString address_;
  int civ_ {0x94};
  int frequency_bytes_ {5};
  nbm::IcomModeSplit mode_split_ {[this] (QByteArray const& body, bool * ok) {return command (body, ok);}};   // voce 557
  nbm::IcomSatMode satmode_civ_ {[this] (QByteArray const& body, bool * ok) {return command (body, ok);}};    // voce 660
  bool rig_split_ {false};                   // split acceso sulla radio e non chiesto da NBMODES
  bool keyed_ {false};
};

#endif
