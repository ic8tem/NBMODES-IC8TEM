// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, S4): motore I/Q rtl_tcp (chiavette RTL-SDR tramite il server di rete rtl_tcp, anche su
// un altro PC o su un Raspberry). Nel campo «File o DLL» l'indirizzo e le opzioni, per esempio
// "127.0.0.1:1234 gain=30 ppm=-2 agc=0 direct=0" (vuoto = 127.0.0.1:1234, guadagno automatico).
// La frequenza di campionamento si porta a un valore accettato dalla chiavetta (240000, 960000 o 0,9-3,2 MS/s).
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmRtlTcp.hpp"
#include "Logger.hpp"
#include "qt_helpers.hpp"

#include <cmath>

namespace nbm
{
  namespace
  {
    class RtlTcpBackend final : public IqBackend
    {
    public:
      ~RtlTcpBackend () override {close ();}
      QString name () const override {return "rtl_tcp";}
      QString label () const override {return label_;}   // IC8TEM-Claude (5/12, S4 etichetta)
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}

      bool setCenterHz (double hz) override
      {
        center_ = hz;
        client_.setCenterHz (hz);
        return true;
      }

      bool open (QVariantMap const& config, QString * error) override
      {
        auto const opt = rtltcp::parseDevice (config.value ("device").toString ());
        if (!opt.ok)
          {
            if (error) *error = opt.error;
            return false;
          }
        label_ = rtltcp::sourceLabel (opt.ignoredPath ? QString {} : config.value ("device").toString ());
        LOG_INFO ("rtl_tcp: sorgente " << label_);
        if (opt.ignoredPath)
          LOG_INFO ("rtl_tcp: nel campo «File o DLL» c'e' un percorso di file, uso 127.0.0.1:" << rtltcp::DefaultPort);
        double const asked = config.value ("rate", 240000).toDouble ();
        rate_ = rtltcp::legalRate (asked);
        if (std::fabs (rate_ - asked) > 0.5)
          LOG_WARN ("rtl_tcp: " << qint64 (asked) << " S/s non accettati dalla chiavetta, uso " << qint64 (rate_));
        center_ = config.value ("centerHz").toDouble ();
        client_.onSamples = [this] (std::complex<float> const * x, int n) {if (onSamples) onSamples (x, n);};
        client_.onLog = [] (QString const& line) {LOG_INFO (line);};
        client_.start (opt, quint32 (rate_), center_);
        return true;
      }

      void close () override
      {
        client_.stop ();
      }

    private:
      RtlTcpClient client_;
      double rate_ {240000}, center_ {0};
      QString label_ {"rtl_tcp"};
    };
  }

  std::unique_ptr<IqBackend> makeRtlTcpBackend () {return std::unique_ptr<IqBackend> {new RtlTcpBackend};}
}
