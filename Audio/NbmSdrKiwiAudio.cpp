// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7, IC8TEM: «entrambim che vanno nelle loro sessioni», «ora riprendi KiwiSDR»): motore
// «kiwisdr-audio», il KiwiSDR che manda l'audio USB gia' demodulato. Nel campo «File o DLL» l'indirizzo e le opzioni,
// per esempio "kiwi.example.org:8073 pwd=segreto ritardo=1" (ritardo= in secondi, per il DT; comp=0 senza
// compressione). Solo ricezione: la TX resta alla radio dell'operatore.
// Perche' come IqBackend e non come sorgente audio a parte accanto a SdrAudioInput: cosi' si riusa tutto quello che la
// sorgente SDR ha gia' (scelta nella finestra, frequenza della radio, riavvio al cambio, Detector a 48 kHz, ritardo
// tolto dall'ora dei campioni, avvisi nella barra di stato, registro) con poche righe e nessun percorso nuovo nella
// finestra principale. L'audio reale x arriva come complesso (2x, 0) centrato sulla portante (KiwiIqClient in modo
// audio): il canalizzatore tiene solo le frequenze positive (banda USB 50-4950 Hz sopra la sintonia), quindi l'immagine
// negativa sparisce senza filtro di Hilbert e il fattore 2 rende l'ampiezza giusta. Costo: il ricampionamento 12 -> 48
// kHz del canalizzatore, circa 5 M moltiplicazioni al secondo (meno dell'1% di un core vecchio); memoria sotto 1 MB.
// Il centro segue sempre la frequenza della radio (tracksDial). Il ritardo di rete e' solo quello scritto (ritardo=):
// in audio il KiwiSDR non manda l'ora GPS; i dati in ritardo non si buttano.
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmKiwiIq.hpp"
#include "Logger.hpp"
#include "qt_helpers.hpp"                     // operator<< per QString nel registro

namespace nbm
{
  namespace
  {
    class KiwiAudioBackend final : public IqBackend
    {
    public:
      ~KiwiAudioBackend () override {close ();}
      QString name () const override {return "kiwisdr-audio";}
      QString label () const override {return label_;}
      double sampleRate () const override {return client_.rate ();}
      double centerHz () const override {return client_.center ();}
      // voce 830: fermo dopo un rifiuto non e' «da riaprire»: lo diventa quando l'operatore conferma la sorgente. Riprova da solo
      // finche' puo': riaperto insieme alla scheda, si ricollegherebbe subito
      bool stopped () const override {return client_.mayReopen ();}
      bool keepsTrying () const override {return true;}
      bool tracksDial () const override {return true;}
      qint64 latencyMs () const override {return client_.latencyMs ();}   // ritardo= a mano (0 se non scritto)

      bool setCenterHz (double hz) override
      {
        return client_.setCenterHz (hz);        // false fuori dalla gamma del KiwiSDR (0-30 MHz)
      }

      bool open (QVariantMap const& config, QString * error) override
      {
        auto const device = config.value ("device").toString ();
        auto opt = kiwi::parseDevice (device);
        if (!opt.ok)
          {
            if (error) *error = opt.error;
            return false;
          }
        opt.audio = true;
        label_ = kiwi::sourceLabel (device, true);
        LOG_INFO ("KiwiSDR audio: sorgente " << label_ << (opt.password.isEmpty () ? "" : " con password")
                  << (opt.delayMs >= 0 ? QString {", ritardo a mano %1 s"}.arg (opt.delayMs / 1000.0, 0, 'f', 2) : QString {", nessun ritardo scritto"})
                  << (opt.compression ? ", ADPCM" : ", senza compressione"));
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
      QString label_ {"KiwiSDR audio"};
    };
  }

  std::unique_ptr<IqBackend> makeKiwiAudioBackend () {return std::unique_ptr<IqBackend> {new KiwiAudioBackend};}
}
