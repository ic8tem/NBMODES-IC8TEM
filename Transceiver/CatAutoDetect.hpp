#ifndef NBMODES_CAT_AUTO_DETECT_HPP__
#define NBMODES_CAT_AUTO_DETECT_HPP__

// IC8TEM-Claude (4/12, registro IQ6TC FTDX-10: CAT muto, «0 chars» a ogni lettura): ricerca automatica
// delle impostazioni CAT seriali. Prova, con la stessa Hamlib del programma, porta, velocità, handshake e
// linea RTS finché la radio risponde con la sua frequenza; il primo insieme che funziona viene proposto
// all'utente. Niente PTT: nessuna prova manda in trasmissione la radio.

#include <atomic>
#include <functional>
#include <QList>
#include <QString>
#include <QStringList>

#include "Transceiver/TransceiverFactory.hpp"

namespace CatAutoDetect
{
  // Forzatura della linea RTS, come la tendina «Forza RTS» della configurazione
  enum class Rts {unset, high, low};

  // Linea della porta CAT usata come PTT (PTT su RTS/DTR sulla stessa porta del CAT)
  enum class PttLine {none, rts, dtr};

  struct Settings
  {
    QString port;
    int baud {0};
    TransceiverFactory::DataBits data_bits {TransceiverFactory::default_data_bits};
    TransceiverFactory::StopBits stop_bits {TransceiverFactory::default_stop_bits};
    TransceiverFactory::Handshake handshake {TransceiverFactory::handshake_default};
    Rts rts {Rts::unset};
    // sulla porta configurata si rispetta la DTR scelta dall'utente (interfacce alimentate dalla DTR);
    // sulle altre porte la DTR resta bassa, per non mandare in trasmissione una radio con PTT su DTR
    bool force_dtr {false};
    bool dtr_high {false};
    // la linea PTT di questa porta: Hamlib la tiene bassa per tutta la prova (non si applica, serve solo
    // alla sicurezza della prova)
    PttLine ptt_line {PttLine::none};
  };

  struct Result
  {
    bool found {false};
    bool cancelled {false};
    Settings settings;
    double frequency_hz {0.};
    int tried {0};
    QStringList busy_ports;     // porte che Windows rifiuta (aperte da un altro programma)
  };

  // Prove sulla porta configurata, la scelta attuale per prima. ptt_line: il PTT usa la RTS o la DTR della
  // stessa porta, quindi quella linea non si forza mai e Hamlib la tiene bassa.
  QList<Settings> candidates_on_port (Settings const& current, PttLine ptt_line);

  // Prove sulle altre porte (mai la porta configurata né quella riservata al PTT), con RTS e DTR basse.
  QList<Settings> candidates_other_ports (Settings const& current, QStringList const& ports,
                                          QString const& ptt_port_reserved);

  QString describe (Settings const&);

  // Gira in un thread di lavoro; progress viene chiamata dallo stesso thread prima di ogni prova.
  Result run (unsigned hamlib_model, QList<Settings> const& candidates, std::atomic<bool> const& cancel,
              std::function<void (int done, int total, QString const& what)> const& progress);
}

#endif
