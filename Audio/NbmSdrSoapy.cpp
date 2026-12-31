// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): tutto quello che ha un modulo
// SoapySDR (LimeSDR, Pluto, USRP, bladeRF, RSPduo...), con la sua API in C. Firme guardate su Device.h, Types.h, Version.h ed
// Errors.h di pothosware/SoapySDR, etichette soapy-sdr-0.7.2 e soapy-sdr-0.8.1 (29/12/2026). Delle funzioni usate qui cambia
// solo setupStream: nella 0.7 il flusso esce da un argomento, nella 0.8 e' quello che restituisce. Le altre versioni si
// rifiutano: chiamarle con la firma sbagliata vuol dire far cadere NBMODES.
//
// SOLO RICEZIONE. Quasi tutti questi apparecchi trasmettono pure: ogni chiamata ha la direzione Rx, e writeStream non c'e'.
//
// Due polarizzazioni (config dualPol): i canali 0 e 1 dello stesso apparecchio nello stesso flusso, presi negli stessi istanti.
#include "Audio/NbmSdrUsbLib.hpp"
#include "Audio/NbmSdrWorker.hpp"

#include <cstddef>

namespace nbm
{
  namespace
  {
    namespace soapy
    {
      using Dev = void *;
      using Stream = void *;
      int constexpr Rx = 1;
      enum {Timeout = -1, Corruption = -3, Overflow = -4};
      struct Range {double minimum, maximum, step;};
      struct Kwargs {size_t size; char ** keys; char ** vals;};
      static_assert (sizeof (Range) == 24 && sizeof (Kwargs) == 3 * sizeof (void *), "SoapySDRRange, SoapySDRKwargs");
      int constexpr MostErrors = 20;   // di fila, uno ogni 50 ms: poi e' perso
    }

#if defined (Q_OS_WIN)
    // I moduli (LimeSDR, bladeRF...) li carica SoapySDR, e le DLL che servono a loro stanno accanto a SoapySDR.dll: Windows le
    // cerca li' solo se glielo si dice, e solo finche' serve
    class ModuleFolder
    {
    public:
      explicit ModuleFolder (QString const& folder)
      {
        GetDllDirectoryW (DWORD (sizeof before_ / sizeof *before_), before_);
        SetDllDirectoryW (QDir::toNativeSeparators (folder).toStdWString ().c_str ());
      }
      ~ModuleFolder () {SetDllDirectoryW (before_[0] ? before_ : nullptr);}
      ModuleFolder (ModuleFolder const&) = delete;
      ModuleFolder& operator = (ModuleFolder const&) = delete;
    private:
      wchar_t before_[2048] {};
    };
#endif

    class SoapyBackend final : public usbsdr::Engine
    {
    public:
      ~SoapyBackend () override {close ();}
      QString name () const override {return "soapy";}
      int channels () const override {return int (channels_);}

      bool open (QVariantMap const& config, QString * error) override
      {
        auto fail = [&] (QString const& e) {
            if (error) *error = e;
            close ();
            return false;
          };
        QStringList const names {
#if defined (Q_OS_WIN)
          "SoapySDR.dll", "libSoapySDR.dll"
#elif defined (Q_OS_MACOS)
          "libSoapySDR.dylib", "libSoapySDR.0.8.dylib", "libSoapySDR.0.7.dylib"
#else
          "libSoapySDR.so.0.8", "libSoapySDR.so.0.7", "libSoapySDR.so"
#endif
        };
        bool const loaded = lib_.load (names, [this] (usbsdr::Library& l) {
            l.get (hasDcMode_, "SoapySDRDevice_hasDCOffsetMode", false);
            l.get (setDcMode_, "SoapySDRDevice_setDCOffsetMode", false);
            return l.get (abi_, "SoapySDR_getABIVersion") && l.get (clear_, "SoapySDRStrings_clear")
              && l.get (clearList_, "SoapySDRKwargsList_clear") && l.get (lastError_, "SoapySDRDevice_lastError")
              && l.get (enumerate_, "SoapySDRDevice_enumerateStrArgs") && l.get (make_, "SoapySDRDevice_make")
              && l.get (makeArgs_, "SoapySDRDevice_makeStrArgs") && l.get (unmake_, "SoapySDRDevice_unmake")
              && l.get (numChannels_, "SoapySDRDevice_getNumChannels") && l.get (closeStream_, "SoapySDRDevice_closeStream")
              && l.get (mtu_, "SoapySDRDevice_getStreamMTU") && l.get (activate_, "SoapySDRDevice_activateStream")
              && l.get (deactivate_, "SoapySDRDevice_deactivateStream") && l.get (read_, "SoapySDRDevice_readStream")
              && l.get (antennas_, "SoapySDRDevice_listAntennas") && l.get (setAntenna_, "SoapySDRDevice_setAntenna")
              && l.get (antenna_, "SoapySDRDevice_getAntenna") && l.get (hasAgc_, "SoapySDRDevice_hasGainMode")
              && l.get (setAgc_, "SoapySDRDevice_setGainMode") && l.get (agc_, "SoapySDRDevice_getGainMode")
              && l.get (setGain_, "SoapySDRDevice_setGain") && l.get (gain_, "SoapySDRDevice_getGain")
              && l.get (gainRange_, "SoapySDRDevice_getGainRange") && l.get (setFrequency_, "SoapySDRDevice_setFrequency")
              && l.get (frequency_, "SoapySDRDevice_getFrequency") && l.get (setRate_, "SoapySDRDevice_setSampleRate")
              && l.get (rate_, "SoapySDRDevice_getSampleRate") && l.get (rates_, "SoapySDRDevice_getSampleRateRange")
              && l.get (setBandwidth_, "SoapySDRDevice_setBandwidth") && l.get (setup8_, "SoapySDRDevice_setupStream");
          });
        if (!loaded) return fail (lib_.failure ("https://github.com/pothosware/PothosSDR/wiki"));
        auto const abi = QString::fromLatin1 (abi_ ());
        // 0.9 (10/10/2026): le funzioni C usate qui sono identiche a quelle della 0.8.1, confrontate una per una
        if (abi != "0.7" && abi != "0.8" && abi != "0.9")
          return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "SoapySDR version %1 is not supported (0.7, 0.8 or 0.9 needed)").arg (abi));

        if (!make (deviceText (config.value ("device").toString ()), &why_)) return fail (why_);
        size_t const inputs = numChannels_ (dev_, soapy::Rx);
        channels_ = config.value ("dualPol").toBool () ? 2 : 1;
        if (inputs < channels_) return fail (channels_ == 2 ? oneChannel () : nothingConnected ("SoapySDR"));

        auto plan = choose (usbsdr::wantedRate (config));
        if (!(plan.fs > 0)) return fail (notStarted ("SoapySDR", QCoreApplication::translate ("nbm::SdrAudioInput", "no usable sampling rate")));
        for (size_t c = 0; c < channels_; ++c)
          {
            if (setRate_ (dev_, soapy::Rx, c, plan.fs)) return fail (notStarted ("SoapySDR", lastError ()));
            setBandwidth_ (dev_, soapy::Rx, c, plan.fs);   // chi non ce l'ha risponde con un errore: non importa
            if (hasDcMode_ && setDcMode_ && hasDcMode_ (dev_, soapy::Rx, c)) setDcMode_ (dev_, soapy::Rx, c, true);
          }
        double const real = rate_ (dev_, soapy::Rx, 0);
        if (real > 0) plan.fs = real;
        if (!(plan.out () >= usbsdr::LowestRate)) return fail (notStarted ("SoapySDR", QStringLiteral ("%1 S/s").arg (plan.fs)));
        setPlan (plan);

        double const hz = config.value ("centerHz").toDouble ();
        // il canale 1 puo' avere la sua sintonia: insieme al primo gia' da qui
        if (!tune (hz)) return fail (cannotTune (hz) + QStringLiteral (": ") + lastError ());
        offerControls ();
        applyControls (config);

        size_t const list[] {0, 1};
        if (abi == "0.7")
          {
            Setup7 setup7 {};
            lib_.get (setup7, "SoapySDRDevice_setupStream");
            if (setup7 (dev_, &stream_, soapy::Rx, "CF32", list, channels_, nullptr)) stream_ = nullptr;
          }
        else
          stream_ = setup8_ (dev_, soapy::Rx, "CF32", list, channels_, nullptr);
        if (!stream_) return fail (notStarted ("SoapySDR", lastError ()));
        if (activate_ (dev_, stream_, 0, 0, 0)) return fail (notStarted ("SoapySDR", lastError ()));
        active_ = true;
        run_ = true;
        thread_ = std::thread {[this] {loop ();}};
        LOG_INFO ("SoapySDR " << abi.toStdString () << ": solo ricezione, canali " << channels_ << " di " << inputs << ", " << plan.fs
                  << " / " << (1 << plan.k) << " = " << plan.out () << " S/s, centro " << center_ << " Hz");
        return true;
      }

      void close () override
      {
        run_ = false;
        if (thread_.joinable ()) thread_.join ();   // una lettura dura al massimo 100 ms
        if (active_) deactivate_ (dev_, stream_, 0, 0);
        active_ = false;
        if (stream_) closeStream_ (dev_, stream_);
        stream_ = nullptr;
        if (dev_) unmake_ (dev_);
        dev_ = nullptr;
        // la libreria resta caricata: i suoi moduli non si scaricano, e hanno thread e dati loro
      }

      bool setCenterHz (double hz) override
      {
        // Dove non si puo' stare di preciso il centro vero va alla sorgente (WorkerBackend::refused), che ci rifa' i conti
        return dev_ && tune (hz) && std::abs (center_ - hz) < 1;
      }

    private:
      using Setup7 = int (*) (soapy::Dev, soapy::Stream *, int, char const *, size_t const *, size_t, soapy::Kwargs const *);
      using Setup8 = soapy::Stream (*) (soapy::Dev, int, char const *, size_t const *, size_t, soapy::Kwargs const *);

      QString lastError () const
      {
        auto const * const e = lastError_ ();
        return e && *e ? QString::fromUtf8 (e) : QStringLiteral ("?");
      }

      // La memoria e' della libreria, e la deve liberare lei: SoapySDR_free c'e' solo dalla 0.8, questa anche nella 0.7
      template<typename T> void release (T * p, size_t strings = 0)
      {
        auto ** list = reinterpret_cast<char **> (p);
        if (list) clear_ (&list, strings);
      }
      QString take (char * text)
      {
        auto const s = QString::fromUtf8 (text);
        release (text);
        return s;
      }

      // Vuoto = il primo trovato; un numero = quello dell'elenco; «driver=lime,serial=...» = i suoi argomenti; una parola sola =
      // il driver
      bool make (QString const& wanted, QString * error)
      {
        // IC8TEM-Claude (29/12, voce 813, revisione): gli argomenti sconosciuti i moduli li prendono come regolazioni, bias-tee compreso
        // (SoapySDRPlay3: «biasT_ctrl=true»). L'alimentazione dell'antenna NBMODES non l'accende mai
        if (wanted.contains ("bias", Qt::CaseInsensitive))
          {
            *error = QCoreApplication::translate ("nbm::SdrAudioInput", "SoapySDR: NBMODES never powers the antenna: remove the bias-tee option from «%1»").arg (wanted);
            return false;
          }
#if defined (Q_OS_WIN)
        ModuleFolder const folder {lib_.folder ()};
#endif
        bool number = false;
        int const index = wanted.isEmpty () ? 0 : wanted.toInt (&number);
        if (!wanted.isEmpty () && !number)
          {
            auto const args = wanted.contains ('=') ? wanted : QStringLiteral ("driver=") + wanted;
            dev_ = makeArgs_ (args.toUtf8 ().constData ());
            if (!dev_) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "SoapySDR does not open «%1»: %2").arg (args, lastError ());
            return dev_;
          }
        size_t n = 0;
        auto * const found = enumerate_ ("", &n);
        QStringList list;
        std::vector<size_t> usable;
        for (size_t i = 0; found && i < n; ++i)
          {
            QStringList args;
            bool sound = false;        // SoapyAudio elenca le schede audio: non sono ricevitori
            for (size_t k = 0; k < found[i].size; ++k)
              {
                args << QStringLiteral ("%1=%2").arg (QString::fromUtf8 (found[i].keys[k]), QString::fromUtf8 (found[i].vals[k]));
                sound = sound || args.back () == "driver=audio";
              }
            if (sound) continue;
            usable.push_back (i);
            list << args.join (", ");
            LOG_INFO ("SoapySDR: " << usable.size () - 1 << ") " << list.back ().toStdString ());
          }
        if (usable.empty ())
          *error = QCoreApplication::translate ("nbm::SdrAudioInput", "SoapySDR finds no receiver: check its cable, and that the SoapySDR module for it is installed");
        else if (index < 0 || size_t (index) >= usable.size ())
          *error = notThere (wanted, list);
        else if (!(dev_ = make_ (&found[usable[size_t (index)]])))
          *error = QCoreApplication::translate ("nbm::SdrAudioInput", "SoapySDR does not open «%1»: %2").arg (list[index], lastError ());
        if (found) clearList_ (found, n);
        return dev_;
      }

      // Intervalli continui, o valori singoli (minimo = massimo)
      usbsdr::Plan choose (double want)
      {
        size_t n = 0;
        auto * const ranges = rates_ (dev_, soapy::Rx, 0, &n);
        std::vector<double> rates;
        for (size_t i = 0; ranges && i < n; ++i)
          {
            auto const& r = ranges[i];
            rates.push_back (r.maximum);
            if (want <= r.minimum) rates.push_back (r.minimum);
            else if (want < r.maximum)
              rates.push_back (r.step > 0 ? std::min (r.maximum, r.minimum + std::ceil ((want - r.minimum) / r.step) * r.step) : want);
          }
        release (ranges);
        return rates.empty () ? usbsdr::Plan {want, 0} : usbsdr::choosePlan (rates, want);   // non lo dice: si prova quello chiesto
      }

      bool tune (double hz)
      {
        for (size_t c = 0; c < channels_; ++c)
          if (setFrequency_ (dev_, soapy::Rx, c, hz, nullptr)) return false;
        double const real = frequency_ (dev_, soapy::Rx, 0);
        // due antenne su frequenze diverse non hanno piu' una fase fra loro
        if (channels_ == 2 && real > 0)
          {
            double const other = frequency_ (dev_, soapy::Rx, 1);
            if (other > 0 && std::abs (other - real) >= 1)
              {
                LOG_ERROR ("SoapySDR: i due ingressi sono a " << real << " e " << other << " Hz");
                return false;
              }
          }
        // un modulo che non lo sa dice 0
        center_ = real > 0 ? real : hz;
        if (std::abs (center_ - hz) >= 1) LOG_WARN ("SoapySDR: chiesti " << hz << " Hz, il ricevitore e' a " << center_);
        return true;
      }

      void offerControls ()
      {
        size_t n = 0;
        auto ** const names = antennas_ (dev_, soapy::Rx, 0, &n);
        for (size_t i = 0; names && i < n; ++i) ports_ << QString::fromUtf8 (names[i]);
        release (names, n);
        if (ports_.size () > 1)
          offer ("ant", QCoreApplication::translate ("nbm::SdrAudioInput", "Antenna"), ports_, ports_.indexOf (take (antenna_ (dev_, soapy::Rx, 0))));

        bool const agc = hasAgc_ (dev_, soapy::Rx, 0);
        if (agc)
          offer ("agc", QCoreApplication::translate ("nbm::SdrAudioInput", "AGC"),
                 {QCoreApplication::translate ("nbm::SdrAudioInput", "Off"), QCoreApplication::translate ("nbm::SdrAudioInput", "On")},
                 agc_ (dev_, soapy::Rx, 0) ? 1 : 0);

        auto const range = gainRange_ (dev_, soapy::Rx, 0);
        double const span = range.maximum - range.minimum;
        if (!(span > 0 && span < 1000)) return;
        // passi di 2 dB, o piu' larghi se le voci sarebbero piu' di 40; sempre multipli di quello del ricevitore
        double step = std::max (2.0, std::ceil (span / 38));
        if (range.step > 0) step = std::ceil (step / range.step - 1e-9) * range.step;
        for (double g = range.minimum; g < range.maximum - 1e-6; g += step) gains_.push_back (g);
        gains_.push_back (range.maximum);
        QStringList options;
        for (double g : gains_) options << QStringLiteral ("%1 dB").arg (std::round (10 * g) / 10);
        // Si parte da quello che ha messo il modulo; l'USRP parte da 0 dB, cioe' sorda: allora a meta'
        double start = gain_ (dev_, soapy::Rx, 0);
        if (start <= range.minimum) start = range.minimum + 0.5 * span;
        auto const closest = std::min_element (gains_.begin (), gains_.end (), [start] (double a, double b) {return std::abs (a - start) < std::abs (b - start);});
        offer ("gain", QCoreApplication::translate ("nbm::SdrAudioInput", "Gain"), options, int (closest - gains_.begin ()));
      }

      // Sempre su tutti e due i canali: con guadagni o antenne diverse le due polarizzazioni non si confrontano piu'
      bool apply (QString const& id, int option) override
      {
        bool ok = true;
        for (size_t c = 0; c < channels_; ++c)
          {
            if (id == "ant") ok = !setAntenna_ (dev_, soapy::Rx, c, ports_[option].toUtf8 ().constData ()) && ok;
            else if (id == "agc") ok = !setAgc_ (dev_, soapy::Rx, c, option == 1) && ok;
            else ok = !setGain_ (dev_, soapy::Rx, c, gains_[size_t (option)]) && ok;
          }
        // spento l'AGC, il guadagno torna quello della tendina
        if (id == "agc" && ok && !option && this->option ("gain") >= 0) apply ("gain", this->option ("gain"));
        return ok;
      }

      void loop ()
      {
        // a blocchi di 10 ms almeno, anche se il modulo ne da' pochi alla volta
        size_t const once = std::min<size_t> (std::max<size_t> (mtu_ (dev_, stream_), 1024), 65536);
        size_t const block = std::max<size_t> (size_t (plan_.fs / 100), 1024);
        std::vector<std::complex<float>> a (block + once), b (channels_ == 2 ? block + once : 0);
        size_t have = 0;
        int errors = 0;
        qint64 overflows = 0;
        auto last = std::chrono::steady_clock::now ();
        while (run_)
          {
            void * const to[] {a.data () + have, channels_ == 2 ? b.data () + have : nullptr};
            int flags = 0;
            long long when = 0;
            int const n = read_ (dev_, stream_, to, once, &flags, &when, 100000);
            auto const now = std::chrono::steady_clock::now ();
            if (n > 0)
              {
                last = now;
                errors = 0;
                have += size_t (n);
                if (have < block) continue;
                if (channels_ == 2) feedPair (a.data (), b.data (), int (have));
                else feed (a.data (), int (have));
                have = 0;
                continue;
              }
            if (!n) std::this_thread::sleep_for (std::chrono::milliseconds (1));
            else if (n == soapy::Overflow || n == soapy::Corruption) ++overflows;   // il PC non sta al passo: si va avanti
            else if (n != soapy::Timeout)
              {
                ++errors;
                std::this_thread::sleep_for (std::chrono::milliseconds (50));
              }
            if (errors < soapy::MostErrors && now - last < std::chrono::milliseconds (usbsdr::Watch::StallMs)) continue;
            LOG_ERROR ("SoapySDR: niente campioni, ultimo codice " << n);
            if (run_) lost ();
            break;
          }
        if (overflows) LOG_WARN ("SoapySDR: " << overflows << " volte il PC non e' stato al passo");
      }

      char const * (*abi_) () {};
      void (*clear_) (char ***, size_t) {};
      void (*clearList_) (soapy::Kwargs *, size_t) {};
      char const * (*lastError_) () {};
      soapy::Kwargs * (*enumerate_) (char const *, size_t *) {};
      soapy::Dev (*make_) (soapy::Kwargs const *) {};
      soapy::Dev (*makeArgs_) (char const *) {};
      int (*unmake_) (soapy::Dev) {};
      size_t (*numChannels_) (soapy::Dev, int) {};
      Setup8 setup8_ {};
      int (*closeStream_) (soapy::Dev, soapy::Stream) {};
      size_t (*mtu_) (soapy::Dev, soapy::Stream) {};
      int (*activate_) (soapy::Dev, soapy::Stream, int, long long, size_t) {};
      int (*deactivate_) (soapy::Dev, soapy::Stream, int, long long) {};
      int (*read_) (soapy::Dev, soapy::Stream, void * const *, size_t, int *, long long *, long) {};
      char ** (*antennas_) (soapy::Dev, int, size_t, size_t *) {};
      int (*setAntenna_) (soapy::Dev, int, size_t, char const *) {};
      char * (*antenna_) (soapy::Dev, int, size_t) {};
      bool (*hasDcMode_) (soapy::Dev, int, size_t) {};
      int (*setDcMode_) (soapy::Dev, int, size_t, bool) {};
      bool (*hasAgc_) (soapy::Dev, int, size_t) {};
      int (*setAgc_) (soapy::Dev, int, size_t, bool) {};
      bool (*agc_) (soapy::Dev, int, size_t) {};
      int (*setGain_) (soapy::Dev, int, size_t, double) {};
      double (*gain_) (soapy::Dev, int, size_t) {};
      soapy::Range (*gainRange_) (soapy::Dev, int, size_t) {};
      int (*setFrequency_) (soapy::Dev, int, size_t, double, soapy::Kwargs const *) {};
      double (*frequency_) (soapy::Dev, int, size_t) {};
      int (*setRate_) (soapy::Dev, int, size_t, double) {};
      double (*rate_) (soapy::Dev, int, size_t) {};
      soapy::Range * (*rates_) (soapy::Dev, int, size_t, size_t *) {};
      int (*setBandwidth_) (soapy::Dev, int, size_t, double) {};
      soapy::Dev dev_ {nullptr};
      soapy::Stream stream_ {nullptr};
      size_t channels_ {1};
      bool active_ {false};
      QString why_;
      QStringList ports_;              // le antenne, col loro nome
      std::vector<double> gains_;
      std::thread thread_;
      std::atomic<bool> run_ {false};
    };
  }

  std::unique_ptr<IqBackend> makeSoapyBackend ()
  {
    return std::unique_ptr<IqBackend> {new WorkerBackend {std::unique_ptr<IqBackend> {new SoapyBackend},
          [] (QVariantMap const& config) {return usbsdr::wantedRate (config);}, true}};
  }
}
