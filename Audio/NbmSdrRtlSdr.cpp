// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): chiavette RTL-SDR attaccate a
// questo PC, con librtlsdr (prima ci voleva il programma rtl_tcp). Firme guardate su rtl-sdr.h di osmocom/rtl-sdr (29/12/2026).
// L'alimentazione dell'antenna (bias tee) non si tocca mai: la funzione non la si cerca nemmeno.
#include "Audio/NbmSdrUsbLib.hpp"
#include "Audio/NbmSdrWorker.hpp"

#include <array>
#include <cstdint>

namespace nbm
{
  namespace
  {
    namespace rtl
    {
      using Dev = void *;
      using Callback = void (*) (unsigned char *, uint32_t, void *);
      enum Tuner {R828D = 6};
      enum Direct {Automatic, Off, BranchI, BranchQ};      // le voci della tendina
      // La RTL2832 va da 225001 a 300000 e da 900001 in su; oltre 2,4 MS/s perde campioni
      std::vector<double> const Rates {240000, 288000, 960000, 1024000, 1200000, 1536000, 1920000, 2048000, 2400000};
      double constexpr LowestTunerHz = 24e6;               // sotto, l'ingresso diretto (HF delle RTL-SDR Blog V3)
      int constexpr UrbBytes = 16384;
    }

    class RtlSdrBackend final : public usbsdr::Engine
    {
    public:
      ~RtlSdrBackend () override {close ();}
      QString name () const override {return "rtlsdr";}
      static usbsdr::Plan planFor (QVariantMap const& config) {return usbsdr::choosePlan (rtl::Rates, usbsdr::wantedRate (config));}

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
          "rtlsdr.dll", "librtlsdr.dll"
#elif defined (Q_OS_MACOS)
          "librtlsdr.dylib", "librtlsdr.0.dylib", "librtlsdr.2.dylib"
#else
          "librtlsdr.so.0", "librtlsdr.so.2", "librtlsdr.so"
#endif
        };
        bool const loaded = lib_.load (names, [this] (usbsdr::Library& l) {
            return l.get (count_, "rtlsdr_get_device_count") && l.get (strings_, "rtlsdr_get_device_usb_strings")
              && l.get (open_, "rtlsdr_open") && l.get (close_, "rtlsdr_close") && l.get (setCenter_, "rtlsdr_set_center_freq")
              && l.get (setRate_, "rtlsdr_set_sample_rate") && l.get (getRate_, "rtlsdr_get_sample_rate")
              && l.get (tuner_, "rtlsdr_get_tuner_type") && l.get (gains_, "rtlsdr_get_tuner_gains")
              && l.get (setGain_, "rtlsdr_set_tuner_gain") && l.get (setGainMode_, "rtlsdr_set_tuner_gain_mode")
              && l.get (setAgc_, "rtlsdr_set_agc_mode") && l.get (setDirect_, "rtlsdr_set_direct_sampling")
              && l.get (reset_, "rtlsdr_reset_buffer") && l.get (readAsync_, "rtlsdr_read_async")
              && l.get (cancel_, "rtlsdr_cancel_async");
          });
        QString const what {"RTL-SDR"};
        if (!loaded) return fail (lib_.failure ("https://osmocom.org/projects/rtl-sdr"));

        auto const wanted = config.value ("device").toString ();
        QStringList serials;
        for (uint32_t i = 0, n = count_ (); i < n; ++i)
          {
            char maker[257] {}, product[257] {}, serial[257] {};
            // solo se serve: per leggerlo la libreria apre la chiavetta
            if (!wanted.trimmed ().isEmpty ()) strings_ (i, maker, product, serial);
            serials << QString::fromLatin1 (serial);
          }
        if (serials.isEmpty ()) return fail (nothingConnected (what));
        int const index = pick (wanted, serials, false);
        if (index < 0) return fail (notThere (wanted, serials));
        int const r = open_ (&dev_, uint32_t (index));
        if (r < 0 || !dev_)
          {
            dev_ = nullptr;
            return fail (cannotOpen (what, QString::number (r)));
          }

        auto plan = planFor (config);
        if (setRate_ (dev_, uint32_t (plan.fs)) < 0) return fail (notStarted (what, "rtlsdr_set_sample_rate"));
        if (uint32_t const real = getRate_ (dev_)) plan.fs = real;
        setPlan (plan);
        setAgc_ (dev_, 0);             // quello digitale della RTL2832 alza anche il rumore

        QStringList options {QCoreApplication::translate ("nbm::SdrAudioInput", "Automatic")};
        int const n = gains_ (dev_, nullptr);
        if (n > 0 && n < 256)
          {
            tenths_.resize (size_t (n));
            gains_ (dev_, tenths_.data ());
            for (int g : tenths_) options << QStringLiteral ("%1 dB").arg (g / 10.0, 0, 'f', 1);
          }
        offer ("direct", QCoreApplication::translate ("nbm::SdrAudioInput", "HF input"),
               {QCoreApplication::translate ("nbm::SdrAudioInput", "Automatic (direct under 24 MHz)"),
                QCoreApplication::translate ("nbm::SdrAudioInput", "Tuner"),
                QCoreApplication::translate ("nbm::SdrAudioInput", "Direct, I branch"),
                QCoreApplication::translate ("nbm::SdrAudioInput", "Direct, Q branch")}, rtl::Automatic);
        offer ("gain", QCoreApplication::translate ("nbm::SdrAudioInput", "Gain"), options, 0);
        center_ = config.value ("centerHz").toDouble ();
        applyControls (config);
        if (!setCenterHz (center_)) return fail (cannotTune (center_));

        for (int v = 0; v < 256; ++v) table_[size_t (v)] = float ((v - 127.5) / 128);
        reset_ (dev_);
        // blocchi da 30 ms circa: con quelli della libreria (256 KB) a 240 kS/s ne arrivava uno ogni mezzo secondo
        uint32_t const block = uint32_t (std::max (1, int (std::lround (2 * plan.fs * 0.03 / rtl::UrbBytes))) * rtl::UrbBytes);
        ended_ = false;
        thread_ = std::thread {[this, block] {
            int const r = readAsync_ (dev_, &RtlSdrBackend::block, this, 15, block);
            ended_ = true;
            if (closing_) return;
            LOG_ERROR ("RTL-SDR: la lettura e' finita da sola (" << r << ')');
            lost ();
          }};
        watch_.start (fed_, [this] {return !ended_;}, [this] {lost ();});
        LOG_INFO ("RTL-SDR: chiavetta " << index << ", sintonizzatore " << tuner_ (dev_) << ", " << plan.fs << " / " << (1 << plan.k)
                  << " = " << plan.out () << " S/s, centro " << center_ << " Hz");
        return true;
      }

      void close () override
      {
        closing_ = true;
        watch_.stop ();
        if (thread_.joinable ())
          {
            // chiesta mentre la lettura sta ancora partendo la libreria la ignora: si insiste
            while (!ended_)
              {
                cancel_ (dev_);
                std::this_thread::sleep_for (std::chrono::milliseconds (10));
              }
            thread_.join ();
          }
        if (dev_) close_ (dev_);
        dev_ = nullptr;
        lib_.unload ();
      }

      bool setCenterHz (double hz) override
      {
        if (!dev_ || !(hz >= 0 && hz < 4294967295.0)) return false;
        double const before = center_;
        center_ = std::round (hz);
        input (option ("direct"));
        bool const ok = setCenter_ (dev_, uint32_t (center_)) >= 0;
        if (!ok) center_ = before;
        return ok;
      }

    private:
      bool apply (QString const& id, int option) override
      {
        // il ramo si cambia prima del centro: la libreria intanto risintonizza quello vecchio, che di la' puo' non andare
        if (id == "direct")
          {
            input (option);
            if (setCenter_ (dev_, uint32_t (center_)) >= 0) return true;
            input (this->option ("direct"));             // di la' non ci arriva: si torna dov'era
            setCenter_ (dev_, uint32_t (center_));
            return false;
          }
        if (branch_) return true;      // sintonizzatore spento: il guadagno lo prende quando riparte
        if (option == 0) return setGainMode_ (dev_, 0) >= 0;
        return setGainMode_ (dev_, 1) >= 0 && setGain_ (dev_, tenths_[size_t (option - 1)]) >= 0;
      }

      // Ingresso diretto della RTL2832 (HF) o sintonizzatore. La V4 (R828D) ha gia' il suo convertitore per le HF
      void input (int option)
      {
        int branch = option == rtl::BranchI ? 1 : option == rtl::BranchQ ? 2 : 0;
        if (option == rtl::Automatic && center_ < rtl::LowestTunerHz && tuner_ (dev_) != rtl::R828D) branch = 2;
        if (branch == branch_) return;
        setDirect_ (dev_, branch);     // l'esito e' anche quello della sintonia di prima: decide la prossima
        bool const tuner = branch_ > 0 && !branch;
        branch_ = branch;
        int const gain = this->option ("gain");
        if (tuner && gain >= 0) apply ("gain", gain);   // il sintonizzatore e' ripartito da capo
      }

      static void block (unsigned char * p, uint32_t bytes, void * ctx)
      {
        auto * const self = static_cast<RtlSdrBackend *> (ctx);
        auto& b = self->buf_;
        b.resize (bytes / 2);
        for (size_t i = 0; i < b.size (); ++i) b[i] = {self->table_[p[2 * i]], self->table_[p[2 * i + 1]]};
        self->feed (b.data (), int (b.size ()));
      }

      uint32_t (*count_) () {};
      int (*strings_) (uint32_t, char *, char *, char *) {};
      int (*open_) (rtl::Dev *, uint32_t) {};
      int (*close_) (rtl::Dev) {};
      int (*setCenter_) (rtl::Dev, uint32_t) {};
      int (*setRate_) (rtl::Dev, uint32_t) {};
      uint32_t (*getRate_) (rtl::Dev) {};
      int (*tuner_) (rtl::Dev) {};
      int (*gains_) (rtl::Dev, int *) {};
      int (*setGain_) (rtl::Dev, int) {};
      int (*setGainMode_) (rtl::Dev, int) {};
      int (*setAgc_) (rtl::Dev, int) {};
      int (*setDirect_) (rtl::Dev, int) {};
      int (*reset_) (rtl::Dev) {};
      int (*readAsync_) (rtl::Dev, rtl::Callback, void *, uint32_t, uint32_t) {};
      int (*cancel_) (rtl::Dev) {};
      rtl::Dev dev_ {nullptr};
      std::vector<int> tenths_;        // guadagni del sintonizzatore, in decimi di dB
      int branch_ {0};
      std::array<float, 256> table_ {};
      std::vector<std::complex<float>> buf_;
      std::thread thread_;
      std::atomic<bool> ended_ {true}, closing_ {false};
    };
  }

  std::unique_ptr<IqBackend> makeRtlSdrBackend ()
  {
    return std::unique_ptr<IqBackend> {new WorkerBackend {std::unique_ptr<IqBackend> {new RtlSdrBackend},
          [] (QVariantMap const& config) {return RtlSdrBackend::planFor (config).out ();}, true}};
  }
}
