// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): Airspy HF+ (Dual, Discovery,
// Ranger), con libairspyhf: HF, e VHF fino a 260 MHz (i 2 m di MAP65). Firme guardate su airspyhf.h 1.8.2 di airspy/airspyhf
// (29/12/2026). Decima gia' il ricevitore (da 192 kS/s in su). L'alimentazione dell'antenna (bias tee) si spegne e non si offre.
#include "Audio/NbmSdrUsbLib.hpp"
#include "Audio/NbmSdrWorker.hpp"

#include <cstddef>
#include <cstdint>

namespace nbm
{
  namespace
  {
    namespace hf
    {
      using Dev = void *;
      enum {Success = 0};
      struct Transfer
      {
        Dev device;
        void * ctx;
        std::complex<float> * samples; // airspyhf_complex_float_t: due float, re e im
        int sample_count;
        uint64_t dropped_samples;
      };
      using Callback = int (*) (Transfer *);
      static_assert (sizeof (void *) != 8 || (offsetof (Transfer, sample_count) == 24 && offsetof (Transfer, dropped_samples) == 32),
                     "airspyhf_transfer_t");
      static_assert (sizeof (void *) != 4 || (offsetof (Transfer, sample_count) == 12 && offsetof (Transfer, dropped_samples) == 16),
                     "airspyhf_transfer_t");
    }

    class AirspyHfBackend final : public usbsdr::Engine
    {
    public:
      ~AirspyHfBackend () override {close ();}
      QString name () const override {return "airspyhf";}

      bool open (QVariantMap const& config, QString * error) override
      {
        auto fail = [&] (QString const& e) {
            if (error) *error = e;
            close ();
            return false;
          };
        if (config.value ("dualPol").toBool ()) return fail (oneChannel ());
        QStringList const names {
#if defined (Q_OS_WIN)
          "airspyhf.dll", "libairspyhf.dll"
#elif defined (Q_OS_MACOS)
          "libairspyhf.dylib", "libairspyhf.1.dylib", "libairspyhf.0.dylib"
#else
          "libairspyhf.so.1", "libairspyhf.so.0", "libairspyhf.so"
#endif
        };
        bool const loaded = lib_.load (names, [this] (usbsdr::Library& l) {
            l.get (setFreqDouble_, "airspyhf_set_freq_double", false);   // queste dalle versioni piu' nuove
            l.get (attSteps_, "airspyhf_get_att_steps", false);
            l.get (setAtt_, "airspyhf_set_att", false);
            l.get (setBias_, "airspyhf_set_bias_tee", false);
            return l.get (list_, "airspyhf_list_devices") && l.get (open_, "airspyhf_open") && l.get (openSerial_, "airspyhf_open_sn")
              && l.get (close_, "airspyhf_close") && l.get (rates_, "airspyhf_get_samplerates")
              && l.get (setRate_, "airspyhf_set_samplerate") && l.get (start_, "airspyhf_start") && l.get (stop_, "airspyhf_stop")
              && l.get (streaming_, "airspyhf_is_streaming") && l.get (setFreq_, "airspyhf_set_freq")
              && l.get (setAgc_, "airspyhf_set_hf_agc") && l.get (setHfAtt_, "airspyhf_set_hf_att")
              && l.get (setLna_, "airspyhf_set_hf_lna");
          });
        QString const what {"Airspy HF+"};
        if (!loaded) return fail (lib_.failure ("https://airspy.com/download/"));

        auto const wanted = config.value ("device").toString ();
        uint64_t found[16] {};
        int const count = std::min (list_ (found, 16), 16);
        QStringList serials;
        for (int i = 0; i < count; ++i) serials << usbsdr::hexSerial (found[i]);
        int const index = pick (wanted, serials, true);
        if (index < 0 && !wanted.trimmed ().isEmpty ()) return fail (notThere (wanted, serials));
        // non elencato, puo' essere occupato: lo dice l'apertura
        int const r = index < 0 ? open_ (&dev_) : openSerial_ (&dev_, found[index]);
        if (r != hf::Success || !dev_)
          {
            dev_ = nullptr;
            return fail (index < 0 ? nothingConnected (what) + QStringLiteral (". ") + cannotOpen (what, QString::number (r))
                         : cannotOpen (what, QString::number (r)));
          }
        if (setBias_) setBias_ (dev_, 0);
        uint32_t n = 0;
        rates_ (dev_, &n, 0);
        std::vector<uint32_t> list (std::min<uint32_t> (n, 64));
        if (list.empty () || rates_ (dev_, list.data (), uint32_t (list.size ())) != hf::Success) return fail (notStarted (what, "airspyhf_get_samplerates"));
        auto const plan = usbsdr::choosePlan ({list.begin (), list.end ()}, usbsdr::wantedRate (config));
        if (!(plan.fs > 0) || setRate_ (dev_, uint32_t (plan.fs)) != hf::Success) return fail (notStarted (what, "airspyhf_set_samplerate"));
        setPlan (plan);

        uint32_t steps = 0;
        if (attSteps_ && setAtt_ && attSteps_ (dev_, &steps, 0) == hf::Success && steps > 0 && steps < 256)
          {
            att_.resize (steps);
            if (attSteps_ (dev_, att_.data (), steps) != hf::Success) att_.clear ();
          }
        QStringList options;
        if (att_.empty ()) for (int i = 0; i <= 8; ++i) options << QStringLiteral ("%1 dB").arg (-6 * i);
        for (float a : att_) options << QStringLiteral ("%1 dB").arg (a > 0 ? -a : 0.f);
        QStringList const offOn {QCoreApplication::translate ("nbm::SdrAudioInput", "Off"), QCoreApplication::translate ("nbm::SdrAudioInput", "On")};
        offer ("agc", QCoreApplication::translate ("nbm::SdrAudioInput", "AGC"), offOn, 1);
        offer ("att", QCoreApplication::translate ("nbm::SdrAudioInput", "Attenuator"), options, 0);
        offer ("lna", QCoreApplication::translate ("nbm::SdrAudioInput", "Preamplifier"), offOn, 0);
        applyControls (config);
        double const hz = config.value ("centerHz").toDouble ();
        if (!setCenterHz (hz)) return fail (cannotTune (hz));
        if (start_ (dev_, &AirspyHfBackend::block, this) != hf::Success) return fail (notStarted (what, "airspyhf_start"));
        running_ = true;
        watch_.start (fed_, [this] {return streaming_ (dev_) != 0;}, [this] {lost ();});
        LOG_INFO ("Airspy HF+: " << plan.fs << " / " << (1 << plan.k) << " = " << plan.out () << " S/s, centro " << center_ << " Hz");
        return true;
      }

      void close () override
      {
        watch_.stop ();
        if (running_) stop_ (dev_);
        running_ = false;
        if (dev_) close_ (dev_);
        dev_ = nullptr;
        if (dropped_) LOG_WARN ("Airspy HF+: persi " << dropped_ << " campioni, il PC non sta al passo");
        dropped_ = 0;
        lib_.unload ();
      }

      bool setCenterHz (double hz) override
      {
        if (!dev_ || !(hz >= 0 && hz < 4294967295.0)) return false;
        if (!setFreqDouble_) hz = std::round (hz);
        if ((setFreqDouble_ ? setFreqDouble_ (dev_, hz) : setFreq_ (dev_, uint32_t (hz))) != hf::Success) return false;
        center_ = hz;
        return true;
      }

    private:
      bool apply (QString const& id, int option) override
      {
        if (id == "lna") return setLna_ (dev_, uint8_t (option)) == hf::Success;
        if (id == "att")
          return (att_.empty () ? setHfAtt_ (dev_, uint8_t (option)) : setAtt_ (dev_, att_[size_t (option)])) == hf::Success;
        if (setAgc_ (dev_, uint8_t (option)) != hf::Success) return false;
        int const att = this->option ("att");
        if (!option && att >= 0) apply ("att", att);    // l'AGC l'aveva mosso per conto suo
        return true;
      }

      static int block (hf::Transfer * t)
      {
        auto * const self = static_cast<AirspyHfBackend *> (t->ctx);
        self->dropped_ += t->dropped_samples;
        self->feed (t->samples, t->sample_count);
        return 0;
      }

      int (*list_) (uint64_t *, int) {};
      int (*open_) (hf::Dev *) {};
      int (*openSerial_) (hf::Dev *, uint64_t) {};
      int (*close_) (hf::Dev) {};
      int (*rates_) (hf::Dev, uint32_t *, uint32_t) {};
      int (*setRate_) (hf::Dev, uint32_t) {};
      int (*start_) (hf::Dev, hf::Callback, void *) {};
      int (*stop_) (hf::Dev) {};
      int (*streaming_) (hf::Dev) {};
      int (*setFreq_) (hf::Dev, uint32_t) {};
      int (*setFreqDouble_) (hf::Dev, double) {};
      int (*attSteps_) (hf::Dev, void *, uint32_t) {};
      int (*setAtt_) (hf::Dev, float) {};
      int (*setHfAtt_) (hf::Dev, uint8_t) {};
      int (*setAgc_) (hf::Dev, uint8_t) {};
      int (*setLna_) (hf::Dev, uint8_t) {};
      int (*setBias_) (hf::Dev, int8_t) {};
      hf::Dev dev_ {nullptr};
      std::vector<float> att_;         // passi dell'attenuatore, in dB; vuoto = libreria vecchia, a passi di 6
      bool running_ {false};
      uint64_t dropped_ {0};           // del thread della libreria finche' va
    };
  }

  std::unique_ptr<IqBackend> makeAirspyHfBackend ()
  {
    return std::unique_ptr<IqBackend> {new WorkerBackend {std::unique_ptr<IqBackend> {new AirspyHfBackend},
          [] (QVariantMap const& config) {return usbsdr::choosePlan ({192e3, 256e3, 384e3, 768e3, 912e3}, usbsdr::wantedRate (config)).out ();}, true}};
  }
}
