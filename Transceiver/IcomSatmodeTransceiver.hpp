// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 660, IC8TEM: QO-100 e RS-44): bande satellite delle strade senza Hamlib, in comune fra CAT nativo
// (NbmNativeCatTransceiver) e Icom LAN (IcomLanTransceiver). IC-9700, IC-9100 e IC-910H ricevono e trasmettono insieme su due
// bande con la loro modalita' satellite: Main = ricezione (discesa), Sub = trasmissione (salita). Le regole sono le stesse di
// HamlibTransceiver:
//  - si accende solo se la banda satellite usa due bande insieme (duplex) e si spegne all'uscita, anche se l'aveva accesa
//    l'operatore o se la radio era gia' cosi' all'apertura: fuori dal satellite la TX uscirebbe sul Sub;
//  - il Sub si scrive e non si legge: dopo ogni comando si torna sul Main, che e' la ricezione;
//  - in trasmissione niente comandi di frequenza e di modo.
// Senza una banda satellite scelta qui non parte nessun comando. Chi deriva mette i comandi della sua radio
#ifndef ICOM_SATMODE_TRANSCEIVER_HPP__
#define ICOM_SATMODE_TRANSCEIVER_HPP__

#include "PollingTransceiver.hpp"

class IcomSatmodeTransceiver
  : public PollingTransceiver
{
protected:
  IcomSatmodeTransceiver (logger_type * logger, int poll_interval, QObject * parent)
    : PollingTransceiver {logger, poll_interval, parent}
  {}

  // comandi della radio: rifiuto o silenzio = eccezione
  virtual bool sat_available () const = 0;                 // la radio ha la modalita' satellite
  virtual bool sat_is_on () = 0;
  virtual void sat_switch (bool on) = 0;
  virtual void sat_select (bool sub) = 0;                  // Main o Sub
  virtual void sat_frequency (bool sub, Frequency) = 0;    // sceglie la banda e scrive la frequenza
  virtual void sat_mode (MODE) = 0;                        // modo della banda scelta, scritto solo se serve
  virtual MODE sat_read_mode () = 0;
  virtual bool has_data_modes () const = 0;
  // modo del VFO di trasmissione con lo split della radio, fuori dalla modalita' satellite
  virtual MODE split_read_mode () {return UNK;}
  virtual void split_mode (MODE) {}

  bool satmode () const {return satmode_;}
  bool satmode_usable () const {return sat_available () && refusals_ < satellite_retries;}
  // Dopo un satellite Main e Sub restano sulle bande di discesa e salita: una frequenza rifiutata si riprova scambiandoli
  // (07 B0). Vale fino alla chiusura della radio, se no all'uscita i 144 MHz, rimasti sul Sub, chiuderebbero il CAT
  bool bands_moved () const {return bands_moved_;}
  void satmode_reset ()                                    // radio appena aperta
  {
    satmode_ = bands_moved_ = false;
    refusals_ = 0;
    tx_mode_done_ = UNK;
  }

  // radio appena aperta, prima di leggere frequenza e split. Vero = era gia' in modalita' satellite
  bool satmode_found ()
  {
    if (!sat_available () || !sat_is_on ()) return false;
    satellite_found_on ();
    satmode_ = true;
    sat_select (false);
    return true;
  }

  void do_satellite (Satellite const& now, MODE back) override
  {
    auto& left = satellite_residue ();
    bands_moved_ = true;
    if (!now.active) restore_tx_mode (back);
    if ((satmode_ || left.satmode) && !(now.active && now.duplex)) satmode_off ();
    tx_mode_done_ = UNK;
    if (now.active && now.duplex && !satmode_ && satmode_usable ())
      try
        {
          satmode_on ();
          refusals_ = 0;
        }
      catch (...)
        {
          ++refusals_;                                     // dopo satellite_retries volte si fa senza
          throw;
        }
  }

  // Col satellite il modo di trasmissione si scrive quando arriva un comando con il modo, o se non e' ancora stato messo: le
  // correzioni del Doppler (senza modo) mandano solo la frequenza. Senza satellite resta quello chiesto
  MODE tx_mode_wanted (MODE mode) const
  {
    if (!satellite ().active || UNK == satellite ().tx) return mode;
    return UNK != mode || tx_mode_done_ != satellite ().tx ? satellite ().tx : UNK;
  }

  void tx_mode_done (MODE mode)
  {
    tx_mode_done_ = mode;
    if (satellite ().active) satellite_residue ().tx = mode;
  }

  // Una radio senza modi dati (TS-2000, IC-910H) legge USB quando il programma le ha chiesto DIG_U: e' quello che voleva, non
  // un cambio dell'operatore (RadioModePolicy). Solo col satellite
  MODE mode_read (MODE read) const
  {
    auto const asked = satellite ().rx;
    return satellite ().active && UNK != asked && !has_data_modes () && without_data (asked) == read ? asked : read;
  }

  // Col Sub scelto sul frontale si legge la salita: non e' la frequenza di ricezione
  bool satmode_reads_tx (Frequency f) const
  {
    auto const gap = [] (Frequency a, Frequency b) {return a > b ? a - b : b - a;};
    auto const rx = state ().frequency ();
    auto const tx = state ().tx_frequency ();
    return satmode_ && rx && tx && gap (rx, tx) > 10000000 && gap (f, tx) < gap (f, rx);
  }

  void satmode_frequency (Frequency f, MODE mode, bool no_ignore)
  {
    if (state ().ptt () && !no_ignore) return defer_frequency (RigFrequency::Path::Rx);
    sat_frequency (false, f);
    update_rx_frequency (f);
    if (UNK == mode) return;
    sat_mode (mode);
    update_mode (mode);
  }

  void satmode_mode (MODE mode)
  {
    if (state ().ptt ()) return;                           // il modo resta da fare, lo rimanda il prossimo comando
    sat_select (false);
    sat_mode (mode);
    if (state ().split () && satellite_tx_mode (mode) != tx_mode_done_)
      satmode_tx_frequency (state ().tx_frequency (), mode, false);
    update_mode (mode);
  }

  void satmode_tx_frequency (Frequency tx, MODE mode, bool no_ignore)
  {
    if (!tx)                                               // la modalita' satellite la spegne do_satellite all'uscita
      {
        update_split (false);
        update_other_frequency (0);
        return;
      }
    if (state ().ptt () && !no_ignore) return defer_frequency (RigFrequency::Path::Tx);
    // prima di ogni trasmissione: se l'operatore l'ha spenta sulla radio si uscirebbe sul Main, cioe' sulla discesa
    if (no_ignore) satmode_on ();
    mode = tx_mode_wanted (mode);
    try
      {
        sat_frequency (true, tx);
        if (UNK != mode) sat_mode (mode);
      }
    catch (...)
      {
        try {sat_select (false);} catch (...) {}           // la ricezione resta sempre sul Main
        throw;
      }
    sat_select (false);
    if (UNK != mode) tx_mode_done (mode);
    update_other_frequency (tx);
    update_split (true);
  }

  // in modalita' satellite si trasmette sul Sub: senza la sua frequenza si uscirebbe dove era rimasto
  void satmode_check_ptt () const
  {
    if (satmode_ && !state ().tx_frequency ())
      throw error {TransceiverBase::tr ("satellite mode is on but there is no transmit frequency")};
  }

private:
  void satmode_on ()
  {
    if (!sat_is_on ())
      {
        sat_switch (true);
        CAT_INFO ("satellite: modalita' satellite della radio accesa, Main in ricezione e Sub in trasmissione");
      }
    satellite_residue ().satmode = satmode_ = true;
    sat_select (false);
  }

  void satmode_off ()
  {
    auto& left = satellite_residue ();
    if (left.satmode)
      {
        sat_select (false);
        sat_switch (false);
        left.satmode = false;
        CAT_INFO ("satellite: modalita' satellite della radio spenta");
      }
    satmode_ = false;
    update_split (false);
    update_other_frequency (0);
  }

  // All'uscita il VFO di trasmissione torna nel modo di ricezione, se e' ancora in quello messo dal programma
  void restore_tx_mode (MODE back)
  {
    auto& left = satellite_residue ();
    if (UNK == left.tx || UNK == back || left.tx == back) return;
    bool const satmode = satmode_ || left.satmode;
    if (satmode) sat_select (true);
    auto const read = satmode ? sat_read_mode () : split_read_mode ();
    if (read == left.tx || read == without_data (left.tx))
      {
        if (satmode) sat_mode (back);
        else split_mode (back);
        CAT_INFO ("satellite: VFO di trasmissione rimesso in " << back);
      }
    if (satmode) sat_select (false);
    left.tx = UNK;
  }

  bool satmode_ {false};                                   // in uso: Main = ricezione, Sub = trasmissione
  bool bands_moved_ {false};
  unsigned refusals_ {0};
  MODE tx_mode_done_ {UNK};                                // modo gia' messo sul VFO di trasmissione
};

#endif
