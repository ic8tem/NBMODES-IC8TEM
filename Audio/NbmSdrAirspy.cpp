// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): Airspy R2 e Mini, con libairspy.
// Firme guardate su airspy.h 1.0.12 di airspy/airspyone_host (29/12/2026). L'R2 ha 2,5 e 10 MS/s, la Mini 3 e 6: si decima
// qui (usbsdr::Halver). L'alimentazione dell'antenna (bias tee) si spegne all'apertura e non si offre.
#include "Audio/NbmSdrUsbLib.hpp"
#include "Audio/NbmSdrWorker.hpp"

#include <cstddef>
#include <cstdint>

namespace nbm
{
  namespace
  {
    namespace air
    {
      using Dev = void *;
      enum {Success = 0, SampleFloat32Iq = 0};
      int constexpr LinearityTop = 21;
      double constexpr LowestHz = 24e6, HighestHz = 1750e6;
      struct Transfer
      {
        Dev device;
        void * ctx;
        void * samples;
        int sample_count;              // coppie I/Q
        uint64_t dropped_samples;
        int sample_type;
      };
      using Callback = int (*) (Transfer *);
      static_assert (sizeof (void *) != 8 || (offsetof (Transfer, sample_count) == 24 && offsetof (Transfer, dropped_samples) == 32
                                              && offsetof (Transfer, sample_type) == 40), "airspy_transfer_t");
      static_assert (sizeof (void *) != 4 || (offsetof (Transfer, sample_count) == 12 && offsetof (Transfer, dropped_samples) == 16),
                     "airspy_transfer_t");
    }

    class AirspyBackend final : public usbsdr::Engine
    {
    public:
      ~AirspyBackend () override {close ();}
      QString name () const override {return "airspy";}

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
          "airspy.dll", "libairspy.dll"
#elif defined (Q_OS_MACOS)
          "libairspy.dylib", "libairspy.0.dylib"
#else
          "libairspy.so.0", "libairspy.so"
#endif
        };
        bool const loaded = lib_.load (names, [this] (usbsdr::Library& l) {
            l.get (list_, "airspy_list_devices", false);        // dalla 1.0.10
            l.get (errorName_, "airspy_error_name", false);
            l.get (setBias_, "airspy_set_rf_bias", false);
            return l.get (open_, "airspy_open") && l.get (openSerial_, "airspy_open_sn") && l.get (close_, "airspy_close")
              && l.get (rates_, "airspy_get_samplerates") && l.get (setRate_, "airspy_set_samplerate")
              && l.get (start_, "airspy_start_rx") && l.get (stop_, "airspy_stop_rx") && l.get (streaming_, "airspy_is_streaming")
              && l.get (setType_, "airspy_set_sample_type") && l.get (setFreq_, "airspy_set_freq")
              && l.get (setGain_, "airspy_set_linearity_gain");
          });
        QString const what {"Airspy"};
        if (!loaded) return fail (lib_.failure ("https://airspy.com/download/"));

        auto const wanted = config.value ("device").toString ();
        int r = 0;
        if (list_)
          {
            uint64_t found[16] {};
            int const n = std::min (list_ (found, 16), 16);
            QStringList serials;
            for (int i = 0; i < n; ++i) serials << usbsdr::hexSerial (found[i]);
            // occupato, o senza il suo driver, la libreria non lo elenca: a dirlo e' l'apertura qui sotto
            int const index = pick (wanted, serials, true);
            if (index < 0 && !wanted.trimmed ().isEmpty ()) return fail (notThere (wanted, serials));
            r = index < 0 ? open_ (&dev_) : openSerial_ (&dev_, found[index]);
          }
        else
          {
            bool hex = false;
            auto const serial = wanted.trimmed ().toULongLong (&hex, 16);
            r = hex ? openSerial_ (&dev_, serial) : open_ (&dev_);
          }
        if (r != air::Success || !dev_)
          {
            dev_ = nullptr;
            return fail (r == -5 ? nothingConnected (what) + QStringLiteral (". ") + cannotOpen (what, why (r)) : cannotOpen (what, why (r)));
          }
        if (setBias_) setBias_ (dev_, 0);
        if ((r = setType_ (dev_, air::SampleFloat32Iq)) != air::Success) return fail (notStarted (what, why (r)));   // prima: i campionamenti dipendono da lui
        uint32_t n = 0;
        rates_ (dev_, &n, 0);
        std::vector<uint32_t> list (std::min<uint32_t> (n, 64));
        if (list.empty () || rates_ (dev_, list.data (), uint32_t (list.size ())) != air::Success) return fail (notStarted (what, "airspy_get_samplerates"));
        auto const plan = usbsdr::choosePlan ({list.begin (), list.end ()}, usbsdr::wantedRate (config));
        if (!(plan.fs > 0) || (r = setRate_ (dev_, uint32_t (plan.fs))) != air::Success) return fail (notStarted (what, "airspy_set_samplerate"));
        setPlan (plan);

        QStringList options;
        for (int i = 0; i <= air::LinearityTop; ++i) options << QString::number (i);
        offer ("gain", QCoreApplication::translate ("nbm::SdrAudioInput", "Gain"), options, 14);
        applyControls (config);
        double const hz = config.value ("centerHz").toDouble ();
        if (!setCenterHz (hz)) return fail (cannotTune (hz));
        if ((r = start_ (dev_, &AirspyBackend::block, this)) != air::Success) return fail (notStarted (what, why (r)));
        running_ = true;
        watch_.start (fed_, [this] {return streaming_ (dev_) == 1;}, [this] {lost ();});
        LOG_INFO ("Airspy: " << plan.fs << " / " << (1 << plan.k) << " = " << plan.out () << " S/s, centro " << center_ << " Hz");
        return true;
      }

      void close () override
      {
        watch_.stop ();
        if (running_) stop_ (dev_);
        running_ = false;
        if (dev_) close_ (dev_);
        dev_ = nullptr;
        if (dropped_) LOG_WARN ("Airspy: persi " << dropped_ << " campioni, il PC non sta al passo");
        dropped_ = 0;
        lib_.unload ();
      }

      bool setCenterHz (double hz) override
      {
        if (!dev_ || !(hz >= air::LowestHz && hz <= air::HighestHz) || setFreq_ (dev_, uint32_t (std::lround (hz))) != air::Success) return false;
        center_ = std::round (hz);
        return true;
      }

    private:
      bool apply (QString const&, int option) override {return setGain_ (dev_, uint8_t (option)) == air::Success;}
      QString why (int r) const {return errorName_ ? QString::fromLatin1 (errorName_ (r)) : QString::number (r);}

      static int block (air::Transfer * t)
      {
        auto * const self = static_cast<AirspyBackend *> (t->ctx);
        self->dropped_ += t->dropped_samples;
        self->feed (static_cast<std::complex<float> const *> (t->samples), t->sample_count);
        return 0;
      }

      int (*list_) (uint64_t *, int) {};
      char const * (*errorName_) (int) {};
      int (*open_) (air::Dev *) {};
      int (*openSerial_) (air::Dev *, uint64_t) {};
      int (*close_) (air::Dev) {};
      int (*rates_) (air::Dev, uint32_t *, uint32_t) {};
      int (*setRate_) (air::Dev, uint32_t) {};
      int (*start_) (air::Dev, air::Callback, void *) {};
      int (*stop_) (air::Dev) {};
      int (*streaming_) (air::Dev) {};
      int (*setType_) (air::Dev, int) {};
      int (*setFreq_) (air::Dev, uint32_t) {};
      int (*setGain_) (air::Dev, uint8_t) {};
      int (*setBias_) (air::Dev, uint8_t) {};
      air::Dev dev_ {nullptr};
      bool running_ {false};
      uint64_t dropped_ {0};           // del thread della libreria finche' va
    };
  }

  std::unique_ptr<IqBackend> makeAirspyBackend ()
  {
    // R2 o Mini si sa solo aprendolo: intanto si dice quello dell'R2
    return std::unique_ptr<IqBackend> {new WorkerBackend {std::unique_ptr<IqBackend> {new AirspyBackend},
          [] (QVariantMap const& config) {return usbsdr::choosePlan ({2.5e6, 10e6}, usbsdr::wantedRate (config)).out ();}, true}};
  }
}
