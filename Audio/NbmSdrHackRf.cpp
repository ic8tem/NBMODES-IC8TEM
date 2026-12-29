// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): HackRF One, con libhackrf.
// Firme guardate su hackrf.h di greatscottgadgets/hackrf (29/12/2026).
//
// SOLO RICEZIONE. L'HackRF trasmette pure, e di solito sta attaccato a un'antenna: qui le funzioni di trasmissione non si
// cercano nella libreria e non si chiamano, e l'alimentazione dell'antenna si spegne. Non aggiungerne.
#include "Audio/NbmSdrUsbLib.hpp"
#include "Audio/NbmSdrWorker.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace nbm
{
  namespace
  {
    namespace hack
    {
      using Dev = void *;
      enum {Success = 0, True = 1};
      struct Transfer
      {
        Dev device;
        uint8_t * buffer;
        int buffer_length;
        int valid_length;
        void * rx_ctx;
        void * other_ctx;              // della trasmissione: mai usato
      };
      struct List                      // hackrf_device_list_t
      {
        char ** serial_numbers;
        int * usb_board_ids;
        int * usb_device_index;
        int devicecount;
        void ** usb_devices;
        int usb_devicecount;
      };
      using Callback = int (*) (Transfer *);
      static_assert (sizeof (void *) != 8 || (offsetof (Transfer, valid_length) == 20 && offsetof (Transfer, rx_ctx) == 24), "hackrf_transfer");
      static_assert (sizeof (void *) != 4 || (offsetof (Transfer, valid_length) == 12 && offsetof (Transfer, rx_ctx) == 16), "hackrf_transfer");
      static_assert (offsetof (List, devicecount) == 3 * sizeof (void *), "hackrf_device_list_t");
      double constexpr LowestRate = 2e6, HighestRate = 20e6;   // sotto i 2 MS/s il suo filtro, 1,75 MHz, non basta piu'
      double constexpr LowestHz = 1e6, HighestHz = 6e9;
    }

    class HackRfBackend final : public usbsdr::Engine
    {
    public:
      ~HackRfBackend () override {close ();}
      QString name () const override {return "hackrf";}
      static usbsdr::Plan planFor (QVariantMap const& config)
      {
        double const want = usbsdr::wantedRate (config);
        return usbsdr::halved (std::round (std::min (std::max (want, hack::LowestRate), hack::HighestRate)), want);
      }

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
          "hackrf.dll", "libhackrf.dll"
#elif defined (Q_OS_MACOS)
          "libhackrf.dylib", "libhackrf.0.dylib"
#else
          "libhackrf.so.0", "libhackrf.so"
#endif
        };
        bool const loaded = lib_.load (names, [this] (usbsdr::Library& l) {
            return l.get (init_, "hackrf_init") && l.get (exit_, "hackrf_exit") && l.get (list_, "hackrf_device_list")
              && l.get (freeList_, "hackrf_device_list_free") && l.get (openAt_, "hackrf_device_list_open")
              && l.get (close_, "hackrf_close") && l.get (start_, "hackrf_start_rx") && l.get (stop_, "hackrf_stop_rx")
              && l.get (streaming_, "hackrf_is_streaming") && l.get (setFreq_, "hackrf_set_freq")
              && l.get (setRate_, "hackrf_set_sample_rate") && l.get (setFilter_, "hackrf_set_baseband_filter_bandwidth")
              && l.get (filterFor_, "hackrf_compute_baseband_filter_bw") && l.get (setAmp_, "hackrf_set_amp_enable")
              && l.get (setLna_, "hackrf_set_lna_gain") && l.get (setVga_, "hackrf_set_vga_gain")
              && l.get (setAntennaPower_, "hackrf_set_antenna_enable") && l.get (errorName_, "hackrf_error_name");
          });
        QString const what {"HackRF"};
        if (!loaded) return fail (lib_.failure ("https://github.com/greatscottgadgets/hackrf/releases"));
        int r = init_ ();
        if (r != hack::Success) return fail (notStarted (what, why (r)));
        started_ = true;

        auto const wanted = config.value ("device").toString ();
        auto * const list = list_ ();
        QStringList serials;
        for (int i = 0; list && i < list->devicecount; ++i) serials << QString::fromLatin1 (list->serial_numbers[i]);
        int const index = pick (wanted, serials, true);
        r = index < 0 ? 0 : openAt_ (list, index, &dev_);
        if (list) freeList_ (list);
        if (serials.isEmpty ()) return fail (nothingConnected (what));
        if (index < 0) return fail (notThere (wanted, serials));
        if (r != hack::Success || !dev_)
          {
            dev_ = nullptr;
            return fail (cannotOpen (what, why (r)));
          }
        setAntennaPower_ (dev_, 0);
        auto const plan = planFor (config);
        if ((r = setRate_ (dev_, plan.fs)) != hack::Success) return fail (notStarted (what, why (r)));
        setFilter_ (dev_, filterFor_ (uint32_t (0.75 * plan.fs)));
        setPlan (plan);

        QStringList lna, vga;
        for (int g = 0; g <= 40; g += 8) lna << QStringLiteral ("%1 dB").arg (g);
        for (int g = 0; g <= 62; g += 2) vga << QStringLiteral ("%1 dB").arg (g);
        offer ("amp", QCoreApplication::translate ("nbm::SdrAudioInput", "Preamplifier"),
               {QCoreApplication::translate ("nbm::SdrAudioInput", "Off"), QCoreApplication::translate ("nbm::SdrAudioInput", "On")}, 0);
        offer ("lna", QCoreApplication::translate ("nbm::SdrAudioInput", "IF gain"), lna, 3);
        offer ("vga", QCoreApplication::translate ("nbm::SdrAudioInput", "Baseband gain"), vga, 10);
        applyControls (config);
        double const hz = config.value ("centerHz").toDouble ();
        if (!setCenterHz (hz)) return fail (cannotTune (hz));
        for (int v = 0; v < 256; ++v) table_[size_t (v)] = float (v < 128 ? v : v - 256) / 128;
        if ((r = start_ (dev_, &HackRfBackend::block, this)) != hack::Success) return fail (notStarted (what, why (r)));
        running_ = true;
        watch_.start (fed_, [this] {return streaming_ (dev_) == hack::True;}, [this] {lost ();});
        LOG_INFO ("HackRF: solo ricezione, " << plan.fs << " / " << (1 << plan.k) << " = " << plan.out () << " S/s, centro " << center_ << " Hz");
        return true;
      }

      void close () override
      {
        watch_.stop ();
        if (running_) stop_ (dev_);
        running_ = false;
        if (dev_) close_ (dev_);
        dev_ = nullptr;
        if (started_) exit_ ();
        started_ = false;
        lib_.unload ();
      }

      bool setCenterHz (double hz) override
      {
        if (!dev_ || !(hz >= hack::LowestHz && hz <= hack::HighestHz) || setFreq_ (dev_, uint64_t (std::llround (hz))) != hack::Success) return false;
        center_ = std::round (hz);
        return true;
      }

    private:
      bool apply (QString const& id, int option) override
      {
        if (id == "amp") return setAmp_ (dev_, uint8_t (option)) == hack::Success;
        if (id == "lna") return setLna_ (dev_, uint32_t (8 * option)) == hack::Success;
        return setVga_ (dev_, uint32_t (2 * option)) == hack::Success;
      }
      QString why (int r) const {return QString::fromLatin1 (errorName_ (r));}

      static int block (hack::Transfer * t)
      {
        auto * const self = static_cast<HackRfBackend *> (t->rx_ctx);
        auto& b = self->buf_;
        b.resize (size_t (t->valid_length / 2));
        auto const * const p = t->buffer;
        for (size_t i = 0; i < b.size (); ++i) b[i] = {self->table_[p[2 * i]], self->table_[p[2 * i + 1]]};
        self->feed (b.data (), int (b.size ()));
        return 0;
      }

      int (*init_) () {};
      int (*exit_) () {};
      hack::List * (*list_) () {};
      void (*freeList_) (hack::List *) {};
      int (*openAt_) (hack::List *, int, hack::Dev *) {};
      int (*close_) (hack::Dev) {};
      int (*start_) (hack::Dev, hack::Callback, void *) {};
      int (*stop_) (hack::Dev) {};
      int (*streaming_) (hack::Dev) {};
      int (*setFreq_) (hack::Dev, uint64_t) {};
      int (*setRate_) (hack::Dev, double) {};
      int (*setFilter_) (hack::Dev, uint32_t) {};
      uint32_t (*filterFor_) (uint32_t) {};
      int (*setAmp_) (hack::Dev, uint8_t) {};
      int (*setLna_) (hack::Dev, uint32_t) {};
      int (*setVga_) (hack::Dev, uint32_t) {};
      int (*setAntennaPower_) (hack::Dev, uint8_t) {};
      char const * (*errorName_) (int) {};
      hack::Dev dev_ {nullptr};
      bool started_ {false}, running_ {false};
      std::array<float, 256> table_ {};
      std::vector<std::complex<float>> buf_;
    };
  }

  std::unique_ptr<IqBackend> makeHackRfBackend ()
  {
    return std::unique_ptr<IqBackend> {new WorkerBackend {std::unique_ptr<IqBackend> {new HackRfBackend},
          [] (QVariantMap const& config) {return HackRfBackend::planFor (config).out ();}, true}};
  }
}
