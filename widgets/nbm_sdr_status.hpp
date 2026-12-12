// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (13/12, voce 381, IC8TEM: «iw2dni è utente sunsdr, ed usa protocollo tci: se attiva la sorgente sdr in
// ricezione, come fa ad accorgersi che sta realmente ricevendo la seconda fonte? c'è uno spettro che può vedere?»):
// regole della riga «SDR» del riquadro Stato (spia del flusso I/Q), senza Qt Widgets, provate da
// tests/unit/common/test_nbm_sdr_status.cpp. I dati arrivano ogni 2 s da nbm::SdrAudioInput::sdrStats.
#ifndef NBM_SDR_STATUS_HPP
#define NBM_SDR_STATUS_HPP

#include <QString>
#include <QtGlobal>

namespace nbm
{
  namespace sdrstatus
  {
    struct Stats
    {
      QString label;              // motore leggibile («TCI I/Q localhost:40001 RX1»); vuoto = SDR chiuso
      double rateHz {0};          // campionamento in uso (quello adottato dal server col TCI)
      double centerRfHz {0};      // centro del flusso in RF (con il LO del transverter)
      bool centerKnown {true};    // centro vero (col TCI solo dopo il dds del server)
      qint64 iqPerSec {0};        // campioni I/Q arrivati al secondo negli ultimi 2 s
      int health {0};             // nbm::tciiq::Cause: 0 regolare, 1 non collegato, 2 senza I/Q, 3 ricevitore
                                  // estraneo (healthDetail), 4 tutto a zero, 5 tentativi finiti
      int healthDetail {-1};
      qint64 upMs {0};            // ms dall'apertura
      bool main {false};          // l'SDR e' la ricezione principale (non solo secondo canale o banda larga)
      bool tx {false};            // si sta trasmettendo (revisione: col SunSDR in TX l'I/Q puo' fermarsi o andare a zero)
    };

    // primi secondi dopo l'apertura: «non collegato» e «nessun campione» sono normali (connessione TCI in corso)
    constexpr qint64 kStartGraceMs = 6000;

    enum class Level {Ok, Wait, Bad};

    // Verde: i campioni arrivano (almeno meta' del campionamento) e il centro e' quello vero.
    // Giallo: in avvio, in attesa del dds, flusso a singhiozzo. Rosso: niente campioni dopo l'avvio, non collegato o
    // senza I/Q dopo l'avvio, ricevitore estraneo, tutto a zero, tentativi finiti: la seconda fonte non si riceve.
    inline Level level (Stats const& s)
    {
      // revisione: in TX il motore TCI non giudica il flusso (Observer: «in TX non si giudica») e la spia nemmeno,
      // se no ogni periodo di TX col SunSDR diventava rosso; restano rossi solo i tentativi finiti
      if (s.tx) return s.health == 5 ? Level::Bad : Level::Wait;
      bool const young = s.upMs < kStartGraceMs;
      if (s.health == 5 || s.health == 3 || s.health == 4) return Level::Bad;
      if (s.health == 1 || s.health == 2) return young ? Level::Wait : Level::Bad;
      if (s.iqPerSec <= 0) return young ? Level::Wait : Level::Bad;
      if (!s.centerKnown) return Level::Wait;
      if (s.rateHz > 0 && double (s.iqPerSec) < 0.5 * s.rateHz) return Level::Wait;
      return Level::Ok;
    }

    inline char const * levelColor (Level l)
    {
      return l == Level::Ok ? "#139650" : l == Level::Wait ? "#d98e04" : "#d93025";
    }

    // il doppio ascolto (popup 7, stessa frequenza della radio) decodifica il secondo canale solo in questi modi
    inline bool dualModeHandled (QString const& mode)
    {
      return mode == QLatin1String ("MSK144") || mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4");
    }
  }
}

#endif
