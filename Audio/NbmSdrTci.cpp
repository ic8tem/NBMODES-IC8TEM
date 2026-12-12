// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S2): motore TCI I/Q (ExpertSDR/SunSDR e compatibili). Apre una propria
// connessione TCI (oltre a quella del controllo radio), chiede il flusso I/Q alla frequenza di
// campionamento scelta e segue il centro (DDS) annunciato dal server.
// IC8TEM-Claude (11/12, voce 13, IC8TEM: «la rete OSSERVA … e CORREGGE DA SOLA»): la connessione e' ora
// nbm::TciIqClient (Audio/NbmTciIq.*): stesso ricevitore del controllo TCI (prima sempre «iq_start:0»), riparte da
// sola dopo una caduta rimandando iq_start (prima restava ferma fino al riavvio del programma), rimanda iq_start se il
// flusso si ferma, adotta la frequenza di campionamento del server e passa al server del controllo se il suo non
// risponde. Solo comandi I/Q: mai PTT, TX o impostazioni della radio. Ogni correzione va nel registro verboso.
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmTciIq.hpp"

#include "Logger.hpp"
#include <QCoreApplication>
#include <algorithm>

namespace nbm
{
  namespace
  {
    class TciIqBackend final : public IqBackend
    {
    public:
      ~TciIqBackend () override {close ();}
      QString name () const override {return "tci";}
      QString label () const override {return QString {"TCI I/Q %1 RX%2"}.arg (host_).arg (client_.receiver () + 1);}
      double sampleRate () const override {return client_.rate ();}
      double centerHz () const override {return client_.center () > 0 ? client_.center () : center_;}
      // IC8TEM-Claude (13/12, voce 381): centro vero solo dopo il dds del server (prima quello della finestra)
      bool centerKnown () const override {return client_.center () > 0;}

      bool open (QVariantMap const& config, QString * error) override
      {
        auto const pick = tciiq::choose (config.value ("device").toString (), config.value ("tciControl").toString (),
                                         config.value ("tciControlRx", 0).toInt ());
        if (!pick.main.ok)
          {
            // IC8TEM-Claude (13/12, voce 381): nel riquadro rosso in inglese con la traduzione (prima solo italiano)
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "invalid TCI address (e.g. localhost:40001 or localhost:40001#2)");
            return false;
          }
        int const r = config.value ("rate", 192000).toInt ();
        TciIqClient::Options o;
        o.main = pick.main;
        o.alt = pick.alt;
        o.rate = r <= 48000 ? 48000 : r <= 96000 ? 96000 : r <= 192000 ? 192000 : 384000;
        // tempi della «rete» (solo per le prove: di serie 1 s, 5 s, 2-30 s, 8 tentativi)
        auto const ms = [&config] (char const * key, int def) {return std::max (10, config.value (key, def).toInt ());};
        o.limits.tickMs = ms ("tciTickMs", o.limits.tickMs);
        o.limits.stallMs = ms ("tciStallMs", o.limits.stallMs);
        o.limits.retryMinMs = ms ("tciRetryMinMs", o.limits.retryMinMs);
        o.limits.retryMaxMs = ms ("tciRetryMaxMs", o.limits.retryMaxMs);
        o.limits.maxReconnects = std::max (1, config.value ("tciMaxReconnects", o.limits.maxReconnects).toInt ());
        center_ = config.value ("centerHz").toDouble ();
        host_ = pick.main.hostPort;
        LOG_INFO ("TCI I/Q: " << pick.why.toStdString () << " (" << pick.main.url.toStdString () << " RX"
                  << pick.main.receiver + 1 << ")");
        client_.onLog = [] (QString const& line, bool warn) {
            if (warn) LOG_WARN (line.toStdString ());
            else LOG_INFO (line.toStdString ());
          };
        client_.onSamples = [this] (std::complex<float> const * x, int n) {if (onSamples) onSamples (x, n);};
        client_.onCenter = [this] (double hz) {if (onCenterChanged) onCenterChanged (hz);};
        client_.onRate = [this] (double fs) {if (onRateChanged) onRateChanged (fs);};
        client_.onHealth = [this] (tciiq::Cause c, int other) {if (onHealth) onHealth (int (c), other);};
        client_.start (o);
        return true;
      }

      void close () override
      {
        client_.stop ();
      }

      bool stopped () const override {return client_.observer ().gaveUp ();}
      void setTransmitting (bool on) override {client_.setTransmitting (on);}

    private:
      TciIqClient client_;
      double center_ {0};
      QString host_;
    };
  }
  std::unique_ptr<IqBackend> makeTciIqBackend () {return std::unique_ptr<IqBackend> {new TciIqBackend};}
}
