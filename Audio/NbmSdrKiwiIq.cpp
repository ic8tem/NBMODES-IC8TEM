// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7, IC8TEM: «entrambim che vanno nelle loro sessioni», «ora riprendi KiwiSDR»): motore
// I/Q KiwiSDR (ricevitori HF in rete, propri, di un amico o pubblici). Nel campo «File o DLL» l'indirizzo e le opzioni,
// per esempio "kiwi.example.org:8073 pwd=segreto ritardo=0,8". Solo ricezione: la TX resta alla radio dell'operatore.
// Campionamento dal server (circa 12 kS/s, la tendina della finestra SDR non conta); il centro segue la radio
// (applyDial lo mette sull'audio quando la sintonia esce dalla banda). Il ritardo di rete si toglie dall'ora dei
// campioni (latencyMs): misurato con l'ora GPS del ricevitore o scritto a mano con ritardo=.
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmKiwiIq.hpp"
#include "widgets/NbmClockFix.hpp"
#include "Logger.hpp"
#include "qt_helpers.hpp"                     // operator<< per QString nel registro

namespace nbm
{
  namespace
  {
    class KiwiIqBackend final : public IqBackend
    {
    public:
      ~KiwiIqBackend () override {close ();}
      QString name () const override {return "kiwisdr";}
      QString label () const override {return label_;}
      double sampleRate () const override {return client_.rate ();}
      double centerHz () const override {return client_.center ();}
      // voce 830: fermo dopo un rifiuto non e' «da riaprire»: lo diventa quando l'operatore conferma la sorgente. Riprova da solo
      // finche' puo': riaperto insieme alla scheda, si ricollegherebbe subito
      bool stopped () const override {return client_.mayReopen ();}
      bool keepsTrying () const override {return true;}

      bool setCenterHz (double hz) override
      {
        return client_.setCenterHz (hz);        // false fuori dalla gamma del KiwiSDR (0-30 MHz)
      }

      // ritardo= a mano cosi' com'e'; quello misurato e' sull'orologio del PC: la correzione dell'orologio di
      // NBMODES (voce 2) la toglie gia' il Detector, qui si toglie la parte che resta
      qint64 latencyMs () const override
      {
        if (delayManual_) return client_.latencyMs ();
        if (!client_.gpsLatencyKnown ()) return 0;
        return client_.latencyMs () - nbm::clockfix::correctionMs ().load (std::memory_order_relaxed);
      }

      bool open (QVariantMap const& config, QString * error) override
      {
        auto const device = config.value ("device").toString ();
        auto const opt = kiwi::parseDevice (device);
        if (!opt.ok)
          {
            if (error) *error = opt.error;
            return false;
          }
        delayManual_ = opt.delayMs >= 0;
        label_ = kiwi::sourceLabel (device);
        LOG_INFO ("KiwiSDR: sorgente " << label_ << (opt.password.isEmpty () ? "" : " con password")
                  << (delayManual_ ? QString {", ritardo a mano %1 s"}.arg (opt.delayMs / 1000.0, 0, 'f', 2) : QString {", ritardo dall'ora GPS"}));
        client_.onSamples = [this] (std::complex<float> const * x, int n) {if (onSamples) onSamples (x, n);};
        client_.onRate = [this] (double fs) {if (onRateChanged) onRateChanged (fs);};
        client_.onLog = [] (QString const& line, bool warn) {
            if (warn) LOG_WARN (line);
            else LOG_INFO (line);
          };
        client_.onNotice = [this] (QString const& text) {if (onWarning) onWarning (text);};
        // voce 832: il centro della finestra col KiwiSDR non si vede; se e' di un altro SDR (per esempio 144 MHz) si aspetta
        // la frequenza della radio, senza l'avviso «fuori gamma»
        double const c = config.value ("centerHz").toDouble ();
        client_.start (opt, c > kiwi::MaxCenterHz ? 0.0 : c);
        return true;
      }

      void close () override
      {
        client_.stop ();
      }

    private:
      KiwiIqClient client_;
      QString label_ {"KiwiSDR I/Q"};
      bool delayManual_ {false};
    };
  }

  std::unique_ptr<IqBackend> makeKiwiIqBackend () {return std::unique_ptr<IqBackend> {new KiwiIqBackend};}
}
