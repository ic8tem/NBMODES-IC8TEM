// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7, IC8TEM: «Sì, SpyServer qui»): motore I/Q SpyServer (Airspy R2/Mini, Airspy HF+,
// RTL-SDR dietro il server di rete di Airspy, sul proprio PC, di un amico o pubblico). Nel campo «File o DLL»
// l'indirizzo e le opzioni, per esempio "192.168.1.20:5555 rate=48000 gain=10" (vuoto = 127.0.0.1:5555).
// Solo ricezione. Il campionamento non viene dalla tendina della finestra SDR ma da rate= (di serie 48 kS/s, decisione
// del 12/12): il server decide fra potenze di 2 del suo massimo e si prende il piu' basso che basti. Il campionamento
// vero e un centro fuori dai limiti del server arrivano dopo la connessione (onRateChanged, onCenterChanged).
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmSpyServer.hpp"
#include "Logger.hpp"
#include "qt_helpers.hpp"                     // operator<< per QString nel registro

namespace nbm
{
  namespace
  {
    class SpyServerBackend final : public IqBackend
    {
    public:
      ~SpyServerBackend () override {close ();}
      QString name () const override {return "spyserver";}
      QString label () const override {return label_;}
      double sampleRate () const override {return client_.rate ();}
      double centerHz () const override {return client_.center ();}

      bool setCenterHz (double hz) override
      {
        client_.setCenterHz (hz);
        return true;
      }

      bool open (QVariantMap const& config, QString * error) override
      {
        auto const device = config.value ("device").toString ();
        auto const opt = spyserver::parseDevice (device);
        if (!opt.ok)
          {
            if (error) *error = opt.error;
            return false;
          }
        label_ = spyserver::sourceLabel (opt.ignoredPath ? QString {} : device);
        LOG_INFO ("SpyServer: sorgente " << label_);
        if (opt.ignoredPath)
          LOG_INFO ("SpyServer: nel campo «File o DLL» c'e' un percorso di file, uso 127.0.0.1:" << spyserver::DefaultPort);
        client_.onSamples = [this] (std::complex<float> const * x, int n) {if (onSamples) onSamples (x, n);};
        client_.onRate = [this] (double fs) {if (onRateChanged) onRateChanged (fs);};
        client_.onCenter = [this] (double hz) {if (onCenterChanged) onCenterChanged (hz);};
        client_.onLog = [] (QString const& line, bool warn) {
            if (warn) LOG_WARN (line);
            else LOG_INFO (line);
          };
        client_.start (opt, config.value ("centerHz").toDouble ());
        return true;
      }

      void close () override
      {
        client_.stop ();
      }

    private:
      SpyServerClient client_;
      QString label_ {"SpyServer"};
    };
  }

  std::unique_ptr<IqBackend> makeSpyServerBackend () {return std::unique_ptr<IqBackend> {new SpyServerBackend};}
}
