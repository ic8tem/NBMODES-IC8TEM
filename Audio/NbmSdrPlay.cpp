// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S1): motore SDRplay. L'API SDRplay 3.x NON e' inclusa nell'installer: si installa
// dal sito SDRplay (https://www.sdrplay.com/api/) e qui viene caricata a runtime. Le strutture
// sotto riportano solo la disposizione dei campi usati, come da specifica pubblica dell'API 3.15
// (sdrplay_api_DeviceT, ..._RxChannelParamsT fino a ctrlParams.agc).
//
// Tutto quello che c'e' qui gira nel thread di WorkerBackend (voce 707), fuorche' stream () ed event (), del thread dell'API.
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmSdrWorker.hpp"

#include <QCoreApplication>
#include <QLibrary>
#include <QStringList>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  namespace
  {
    namespace sp
    {
      using Handle = void *;
      enum {Success = 0};
      enum {Tuner_A = 1};
      enum {RspDuoMode_Single_Tuner = 1};
      enum {Update_Dev_Fs = 0x00000001, Update_Tuner_Gr = 0x00008000, Update_Tuner_Frf = 0x00020000,
            Update_Ctrl_Agc = 0x01000000};
      enum {Event_DeviceRemoved = 2, Event_DeviceFailure = 4};           // sdrplay_api_EventT; il secondo c'e' dalla 3.15
      struct DeviceT
      {
        char SerNo[64];
        unsigned char hwVer;
        int tuner;
        int rspDuoMode;
        unsigned char valid;
        double rspDuoSampleFreq;
        Handle dev;
      };
      struct FsFreqT {double fsHz; unsigned char syncUpdate; unsigned char reCal;};
      struct DevParamsHead {double ppm; FsFreqT fsFreq;};               // inizio di sdrplay_api_DevParamsT
      struct GainValuesT {float curr, max, min;};
      struct GainT {int gRdB; unsigned char LNAstate; unsigned char syncUpdate; int minGr; GainValuesT gainVals;};
      struct RfFreqT {double rfHz; unsigned char syncUpdate;};
      struct DcOffsetTunerT {unsigned char dcCal; unsigned char speedUp; int trackTime; int refreshRateTime;};
      struct TunerParamsT {int bwType; int ifType; int loMode; GainT gain; RfFreqT rfFreq; DcOffsetTunerT dcOffsetTuner;};
      struct DcOffsetT {unsigned char DCenable; unsigned char IQenable;};
      struct DecimationT {unsigned char enable; unsigned char decimationFactor; unsigned char wideBandSignal;};
      struct AgcT {int enable; int setPoint_dBfs; unsigned short attack_ms, decay_ms, decay_delay_ms, decay_threshold_dB; int syncUpdate;};
      struct ControlParamsT {DcOffsetT dcOffset; DecimationT decimation; AgcT agc; int adsbMode;};
      struct RxChannelHead {TunerParamsT tunerParams; ControlParamsT ctrlParams;};  // inizio di ..._RxChannelParamsT
      struct DeviceParamsT {DevParamsHead * devParams; RxChannelHead * rxChannelA; RxChannelHead * rxChannelB;};
      struct StreamCbParamsT {unsigned int firstSampleNum; int grChanged, rfChanged, fsChanged; unsigned int numSamples;};
      using StreamCb = void (*) (short *, short *, StreamCbParamsT *, unsigned int, unsigned int, void *);
      using EventCb = void (*) (int, int, void *, void *);
      struct CallbackFnsT {StreamCb StreamACbFn; StreamCb StreamBCbFn; EventCb EventCbFn;};
    }

    class SdrplayBackend final : public IqBackend
    {
    public:
      ~SdrplayBackend () override {close ();}
      QString name () const override {return "sdrplay";}
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}
      bool stopped () const override {return gone_;}

      // campionamento: fs tra 2 e 10 MHz decimato a potenza di 2 fino a circa la frequenza chiesta
      struct Rate
      {
        double fs;
        int decim;
        double out () const {return fs / decim;}
      };
      static Rate rateFor (QVariantMap const& config)
      {
        double const want = std::max (62500.0, config.value ("rate", 192000).toDouble ());
        int decim = 1;
        while (decim < 32 && want * decim * 2 <= 10.0e6 && want * decim < 2.0e6) decim *= 2;
        return {std::max (want * decim, 2.0e6), decim};
      }

      bool open (QVariantMap const& config, QString * error) override
      {
        // IC8TEM-Claude (16/12, voce 381 seguito, IC8TEM: «fai partire altre sessioni che sono ferme»): messaggi d'errore del
        // motore in inglese con la traduzione italiana (prima solo italiano anche con l'interfaccia in inglese); si vedono nel
        // riquadro «Errore della sorgente SDR» (voce 381)
        auto fail = [&] (QString const& e) {
            if (error) *error = e;
            close ();                    // anche il ricevitore gia' preso: rilasciarlo dopo voleva dire chiamare una DLL scaricata
            return false;
          };
        if (!loadLibrary ())
          return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "SDRplay API not found: install it from https://www.sdrplay.com/api/ (it is not included in NBMODES)"));
        if (open_ () != sp::Success) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "sdrplay_api_Open: the SDRplay service is not running"));
        apiOpen_ = true;
        float ver = 0;
        apiVersion_ (&ver);
        if (ver < 3.0f) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "SDRplay API version %1 is too old (3.x needed)").arg (ver));
        lock_ ();
        sp::DeviceT devs[16] {};
        unsigned int n = 0;
        getDevices_ (devs, &n, 16);
        if (!n) {unlock_ (); return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "no RSP connected"));}
        dev_ = devs[0];
        if (dev_.hwVer == 3) {dev_.tuner = sp::Tuner_A; dev_.rspDuoMode = sp::RspDuoMode_Single_Tuner;}
        if (select_ (&dev_) != sp::Success) {unlock_ (); return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "RSP busy with another program"));}
        unlock_ ();
        selected_ = true;
        sp::DeviceParamsT * p = nullptr;
        if (getParams_ (dev_.dev, &p) != sp::Success || !p || !p->devParams || !p->rxChannelA)
          return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "sdrplay_api_GetDeviceParams failed"));
        auto const rate = rateFor (config);
        p->devParams->fsFreq.fsHz = rate.fs;
        auto& rx = *p->rxChannelA;
        double const out = rate.out ();
        rx.tunerParams.bwType = out <= 300e3 ? 200 : out <= 600e3 ? 300 : out <= 1536e3 ? 600 : 1536;
        rx.tunerParams.ifType = 0;                                    // IF zero
        center_ = config.value ("centerHz").toDouble ();
        rx.tunerParams.rfFreq.rfHz = center_;
        rx.tunerParams.gain.gRdB = config.value ("sdrplayGr", 40).toInt ();
        rx.tunerParams.gain.LNAstate = (unsigned char) config.value ("sdrplayLna", 2).toInt ();
        rx.ctrlParams.decimation.enable = rate.decim > 1;
        rx.ctrlParams.decimation.decimationFactor = (unsigned char) rate.decim;
        // IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): con la IF zero la banda
        // serve tutta (MAP65 e QMAP usano 90 dei 192 kHz, da un lato del centro): 1 come fa SoapySDRPlay3 con la IF zero
        rx.ctrlParams.decimation.wideBandSignal = 1;
        rx.ctrlParams.agc.enable = config.value ("sdrplayAgc", false).toBool () ? 3 : 0;   // 5 Hz o spento
        rx.ctrlParams.dcOffset.DCenable = 1;
        rx.ctrlParams.dcOffset.IQenable = 1;
        rx_ = p->rxChannelA;
        rate_ = out;
        sp::CallbackFnsT cb {&SdrplayBackend::stream, nullptr, &SdrplayBackend::event};
        if (init_ (dev_.dev, &cb, this) != sp::Success) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "sdrplay_api_Init: stream not started"));
        running_ = true;
        LOG_INFO ("SDRplay: API " << ver << ", RSP hwVer " << int (dev_.hwVer) << " (" << dev_.SerNo << "), fs "
                  << rate.fs << " / " << rate.decim << " = " << out << " S/s, centro " << center_ << " Hz");
        return true;
      }

      void close () override
      {
        if (running_) {uninit_ (dev_.dev); running_ = false;}
        if (selected_) {lock_ (); release_ (&dev_); unlock_ (); selected_ = false;}
        if (apiOpen_) {close_ (); apiOpen_ = false;}
        lib_.unload ();
      }

      bool setCenterHz (double hz) override
      {
        if (!running_ || !rx_) return false;
        rx_->tunerParams.rfFreq.rfHz = hz;
        if (update_ (dev_.dev, sp::Tuner_A, sp::Update_Tuner_Frf, 0) != sp::Success) return false;
        center_ = hz;
        return true;
      }

    private:
      bool loadLibrary ()
      {
        QStringList const names {
#if defined (Q_OS_WIN)
          "sdrplay_api", "C:/Program Files/SDRplay/API/x64/sdrplay_api.dll",
          "C:/Program Files/SDRplay/API/x86/sdrplay_api.dll"
#elif defined (Q_OS_MAC)
          "/usr/local/lib/libsdrplay_api.so.3", "/usr/local/lib/libsdrplay_api.so", "sdrplay_api"
#else
          "libsdrplay_api.so.3", "/usr/local/lib/libsdrplay_api.so.3", "/usr/local/lib/libsdrplay_api.so"
#endif
        };
        for (auto const& n : names)
          {
            lib_.setFileName (n);
            if (lib_.load ()) break;
          }
        if (!lib_.isLoaded ()) return false;
        auto r = [&] (char const * s) {return lib_.resolve (s);};
        open_ = reinterpret_cast<int (*) ()> (r ("sdrplay_api_Open"));
        close_ = reinterpret_cast<int (*) ()> (r ("sdrplay_api_Close"));
        apiVersion_ = reinterpret_cast<int (*) (float *)> (r ("sdrplay_api_ApiVersion"));
        lock_ = reinterpret_cast<int (*) ()> (r ("sdrplay_api_LockDeviceApi"));
        unlock_ = reinterpret_cast<int (*) ()> (r ("sdrplay_api_UnlockDeviceApi"));
        getDevices_ = reinterpret_cast<int (*) (sp::DeviceT *, unsigned int *, unsigned int)> (r ("sdrplay_api_GetDevices"));
        select_ = reinterpret_cast<int (*) (sp::DeviceT *)> (r ("sdrplay_api_SelectDevice"));
        release_ = reinterpret_cast<int (*) (sp::DeviceT *)> (r ("sdrplay_api_ReleaseDevice"));
        getParams_ = reinterpret_cast<int (*) (sp::Handle, sp::DeviceParamsT **)> (r ("sdrplay_api_GetDeviceParams"));
        init_ = reinterpret_cast<int (*) (sp::Handle, sp::CallbackFnsT *, void *)> (r ("sdrplay_api_Init"));
        uninit_ = reinterpret_cast<int (*) (sp::Handle)> (r ("sdrplay_api_Uninit"));
        update_ = reinterpret_cast<int (*) (sp::Handle, int, int, int)> (r ("sdrplay_api_Update"));
        bool const ok = open_ && close_ && apiVersion_ && lock_ && unlock_ && getDevices_ && select_ && release_
          && getParams_ && init_ && uninit_ && update_;
        if (!ok) lib_.unload ();
        return ok;
      }

      static void stream (short * xi, short * xq, sp::StreamCbParamsT *, unsigned int n, unsigned int, void * ctx)
      {
        auto * self = static_cast<SdrplayBackend *> (ctx);
        auto& b = self->buf_;
        b.resize (n);
        for (unsigned int i = 0; i < n; ++i) b[i] = {xi[i] / 32768.f, xq[i] / 32768.f};
        if (self->onSamples) self->onSamples (b.data (), int (n));
      }
      // IC8TEM-Claude (22/12, voce 632): cavo USB staccato o ricevitore guasto. Prima non lo sapeva nessuno: il flusso restava
      // fermo e niente lo riapriva, nemmeno col cavo riattaccato. Thread dell'API: qui non si chiude niente, l'avviso va in coda
      // alla sorgente (WorkerBackend) e il ricevitore lo riapre setConfig
      static void event (int id, int, void *, void * ctx)
      {
        if (id != sp::Event_DeviceRemoved && id != sp::Event_DeviceFailure) return;
        auto * self = static_cast<SdrplayBackend *> (ctx);
        if (self->gone_.exchange (true)) return;
        LOG_ERROR ("SDRplay: " << (id == sp::Event_DeviceRemoved ? "ricevitore staccato" : "ricevitore guasto"));
        if (self->onHealth) self->onHealth (5, -1);
        if (self->onWarning)
          self->onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "the SDRplay receiver was unplugged or has stopped: check its USB cable, then reopen the SDR source to try again"));
      }

      QLibrary lib_;
      int (*open_) () {}; int (*close_) () {}; int (*apiVersion_) (float *) {};
      int (*lock_) () {}; int (*unlock_) () {};
      int (*getDevices_) (sp::DeviceT *, unsigned int *, unsigned int) {};
      int (*select_) (sp::DeviceT *) {}; int (*release_) (sp::DeviceT *) {};
      int (*getParams_) (sp::Handle, sp::DeviceParamsT **) {};
      int (*init_) (sp::Handle, sp::CallbackFnsT *, void *) {};
      int (*uninit_) (sp::Handle) {};
      int (*update_) (sp::Handle, int, int, int) {};
      sp::DeviceT dev_ {};
      sp::RxChannelHead * rx_ {nullptr};
      bool apiOpen_ {false}, selected_ {false}, running_ {false};
      std::atomic<bool> gone_ {false};
      double rate_ {0}, center_ {0};
      std::vector<std::complex<float>> buf_;
    };

    // controllo della disposizione dei campi rispetto alla specifica dell'API 3.15
    static_assert (offsetof (sp::DeviceT, dev) == 88 || sizeof (void *) != 8, "sdrplay_api_DeviceT");
    static_assert (offsetof (sp::TunerParamsT, rfFreq) == 40, "sdrplay_api_TunerParamsT.rfFreq");
    static_assert (offsetof (sp::RxChannelHead, ctrlParams) == 72, "sdrplay_api_RxChannelParamsT.ctrlParams");
    static_assert (offsetof (sp::ControlParamsT, agc) == 8, "sdrplay_api_ControlParamsT.agc");
  }

  std::unique_ptr<IqBackend> makeSdrplayBackend ()
  {
    return std::unique_ptr<IqBackend> {new WorkerBackend {std::unique_ptr<IqBackend> {new SdrplayBackend},
          [] (QVariantMap const& config) {return SdrplayBackend::rateFor (config).out ();}, true}};
  }
}
