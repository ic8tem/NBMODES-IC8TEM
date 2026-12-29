// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): quello che hanno in comune i
// motori che usano la libreria del produttore (RTL-SDR, Airspy, Airspy HF+, HackRF, SoapySDR): cercarla e caricarla mentre il
// programma va, scegliere il campionamento, decimare, accorgersi che il ricevitore e' stato staccato, tenere le regolazioni.
// Le librerie non sono incluse in NBMODES ne' scaricate: si installano col ricevitore. Sono tutte cdecl (ADDCALL di airspy.h,
// airspyhf.h e hackrf.h; rtl-sdr.h e SoapySDR non dicono niente, cioe' la convenzione di serie del C): va bene anche a 32 bit.
//
// I motori girano nel thread di WorkerBackend, fuorche' feed (), feedPair () e lost (), dei thread della libreria.
#ifndef NBM_SDR_USB_LIB_HPP
#define NBM_SDR_USB_LIB_HPP

#include "Audio/NbmPeMachine.hpp"
#include "Audio/NbmSdrInput.hpp"

#if defined (_WIN32)
#if !defined (NOMINMAX)
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLibrary>
#include <QStringList>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  namespace usbsdr
  {
    // La libreria del produttore. Su Windows si provano solo percorsi interi (cartella del programma, quelle note, System32,
    // PATH), mai la cartella corrente, e le DLL che le servono (libusb-1.0.dll...) si cercano accanto a lei: con una
    // LoadLibrary normale quelle di PothosSDR non si trovavano
    class Library
    {
    public:
      // con questa variabile si guarda solo in quella cartella: le prove non devono mai muovere un ricevitore vero
      static char constexpr TestDir[] = "NBM_TEST_SDR_LIBS";

      // names: nomi su questo sistema, il primo si dice all'operatore. resolve: prende le funzioni, falso = non e' lei
      template<typename F> bool load (QStringList const& names, F resolve)
      {
        name_ = names.value (0);
        wrong_.clear ();
        broken_.clear ();
        for (auto const& file : candidates (names))
          {
            if (!loadFile (file)) continue;
            missing_.clear ();
            if (resolve (*this))
              {
                LOG_INFO ("SDR: " << name_.toStdString () << " da " << QDir::toNativeSeparators (lib_.fileName ()).toStdString ());
                return true;
              }
            broken_ = file + QStringLiteral (": ") + missing_;
            LOG_INFO ("SDR: " << file.toStdString () << " non va bene, le manca " << missing_.toStdString ());
            lib_.unload ();
          }
        return false;
      }

      template<typename F> bool get (F& f, char const * symbol, bool needed = true)
      {
        f = reinterpret_cast<F> (lib_.resolve (symbol));
        if (!f && needed && missing_.isEmpty ()) missing_ = QString::fromLatin1 (symbol);
        return f || !needed;
      }

      void unload () {if (lib_.isLoaded ()) lib_.unload ();}
      QString folder () const {return QFileInfo {lib_.fileName ()}.absolutePath ();}

      // perche' non c'e'; from: da dove si prende
      QString failure (QString const& from) const
      {
        if (!wrong_.isEmpty ())
          return QCoreApplication::translate ("nbm::SdrAudioInput", "%1 cannot be used by this %2-bit NBMODES, because it was made for another type of program: a %2-bit copy is needed (%3)")
            .arg (QDir::toNativeSeparators (wrong_)).arg (8 * int (sizeof (void *))).arg (from);
        if (!broken_.isEmpty ())
          return QCoreApplication::translate ("nbm::SdrAudioInput", "%1 was found but it does not work (%2): install it again (%3)")
            .arg (name_, QDir::toNativeSeparators (broken_), from);
        return QCoreApplication::translate ("nbm::SdrAudioInput", "%1 not found: it comes with the software of the receiver (%2) and it is not included in NBMODES")
          .arg (name_, from);
      }

    private:
      static QStringList candidates (QStringList const& names)
      {
        QStringList dirs, files;
        if (qEnvironmentVariableIsSet (TestDir)) dirs << qEnvironmentVariable (TestDir);
        else
          {
            dirs << QCoreApplication::applicationDirPath ();
#if defined (_WIN32)
            for (auto const * v : {"ProgramW6432", "ProgramFiles", "ProgramFiles(x86)"})
              {
                auto const root = qEnvironmentVariable (v);
                if (root.isEmpty ()) continue;
                dirs << root + "/PothosSDR/bin" << root + "/SDR-Radio.com (V3)";
              }
            dirs << qEnvironmentVariable ("USERPROFILE") + "/radioconda/Library/bin"
                 << qEnvironmentVariable ("ProgramData") + "/radioconda/Library/bin"
                 << qEnvironmentVariable ("SystemRoot", "C:/Windows") + "/System32";
            for (auto dir : qEnvironmentVariable ("PATH").split (';', Qt::SkipEmptyParts)) dirs << dir.remove ('"');
            dirs << "C:/SDRSharp";     // per ultima: una cartella in C: la puo' creare chiunque usi il PC
#else
            for (auto const& n : names) files << n;   // prima quella del sistema
            dirs << "/usr/local/lib" << "/opt/homebrew/lib" << "/opt/local/lib";
#endif
          }
        for (auto const& d : dirs)
          for (auto const& n : names)
            {
              auto const file = QDir::cleanPath (d + '/' + n);
              if (QDir::isAbsolutePath (file) && !files.contains (file) && QFileInfo {file}.isFile ()) files << file;
            }
        return files;
      }

      bool loadFile (QString const& file)
      {
#if defined (_WIN32)
        QFile f {file};
        auto const machine = f.open (QIODevice::ReadOnly) ? peMachine (f.read (4096)) : quint16 (0);
        f.close ();
        if (machine != peMachineOfThisBuild ())
          {
            LOG_INFO ("SDR: " << file.toStdString () << " non e' a " << 8 * sizeof (void *) << " bit");
            if (machine && wrong_.isEmpty ()) wrong_ = file;
            return false;
          }
        // senza finestre di Windows se le manca una DLL
        DWORD mode = 0;
        SetThreadErrorMode (SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &mode);
        auto const native = QDir::toNativeSeparators (file).toStdWString ();
        HMODULE const first = LoadLibraryExW (native.c_str (), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        lib_.setFileName (file);
        bool const ok = first && lib_.load ();
        if (first) FreeLibrary (first);
        SetThreadErrorMode (mode, nullptr);
#else
        lib_.setFileName (file);
        bool const ok = lib_.load ();
#endif
        if (ok) return true;
        auto const why = lib_.errorString ();
        LOG_INFO ("SDR: " << file.toStdString () << " non si carica: " << why.toStdString ());
        if (why.contains ("wrong ELF class") || why.contains ("architecture")) wrong_ = file;
        else if (QDir::isAbsolutePath (file)) broken_ = why.contains (file) ? why : file + QStringLiteral (": ") + why;
        return false;
      }

      QLibrary lib_;
      QString name_, wrong_, broken_, missing_;
    };

    // Il campionamento: quello dell'apparecchio (fs), poi dimezzato k volte qui
    struct Plan
    {
      double fs {0};
      int k {0};
      double out () const {return std::ldexp (fs, -k);}
    };

    double constexpr LowestRate = 96000.0;   // quello dell'uscita per MAP65 e QMAP
    // Dopo aver dimezzato resta pulito il 77% del campionamento (Halver): cosi' la banda chiesta e' pulita tutta
    double constexpr CleanMargin = 1.3;

    inline double wantedRate (QVariantMap const& config)
    {
      double const rate = config.value ("rate", 192000).toDouble ();
      return rate > LowestRate ? rate : LowestRate;
    }

    inline Plan halved (double fs, double want)
    {
      Plan p {fs, 0};
      while (0.5 * p.out () >= CleanMargin * want) ++p.k;
      return p;
    }

    // Il piu' basso che basti; se nessuno basta il piu' alto. fs = 0: nessuno utilizzabile
    inline Plan choosePlan (std::vector<double> rates, double want)
    {
      std::sort (rates.begin (), rates.end ());
      auto const it = std::find_if (rates.begin (), rates.end (), [&] (double r) {return r >= want;});
      if (it != rates.end ()) return halved (*it, want);
      return rates.empty () || rates.back () < LowestRate ? Plan {} : Plan {rates.back (), 0};
    }

    // Dimezza il campionamento quanto serve. IqDecimator (lib/nbm_iqchan.hpp) usa 47 coefficienti a ogni passo; qui i primi
    // passi, dove i campioni sono tanti (10 MS/s dell'Airspy) e la banda che serve una fettina, ne usano 7-19: sui PC lenti e' il
    // costo piu' grosso. Filtri a mezza banda con finestra di Kaiser: quello che ricade nella banda pulita e' sotto di 75 dB
    class Halver
    {
    public:
      explicit Halver (int k = 0)
      {
        double b = 0.5 / CleanMargin;  // banda pulita, in parti del campionamento d'uscita dell'ultimo passo
        std::vector<Stage> last;
        for (int i = 0; i < k; ++i)
          {
            b /= 2;                    // in parti di quello d'ingresso di questo passo
            last.push_back (Stage {taps (0.5 - 2 * b)});
          }
        stages_.assign (last.rbegin (), last.rend ());
      }

      // Restituisce i campioni e quanti sono; valgono fino alla prossima volta
      std::pair<std::complex<float> const *, int> process (std::complex<float> const * x, int n)
      {
        for (auto& s : stages_)
          {
            s.run (x, n);
            x = s.out.data ();
            n = int (s.out.size ());
          }
        return {x, n};
      }

    private:
      struct Stage
      {
        explicit Stage (int taps)
          : half {(taps - 1) / 2}
          , in (size_t (taps - 1))
        {
          auto const bessel = [] (double x) {
              double sum = 1, term = 1;
              for (int i = 1; i < 40; ++i) {term *= (x / (2 * i)) * (x / (2 * i)); sum += term;}
              return sum;
            };
          double const beta = 7.86;    // 80 dB
          double sum = 0.5;
          std::vector<double> h;
          for (int j = 1; j <= half; j += 2)
            {
              double const u = double (j) / (half + 1);
              h.push_back (std::sin (M_PI * j / 2) / (M_PI * j) * bessel (beta * std::sqrt (1 - u * u)) / bessel (beta));
              sum += 2 * h.back ();
            }
          for (double v : h) side.push_back (float (v / sum));
          centre = float (0.5 / sum);
        }

        void run (std::complex<float> const * x, int n)
        {
          in.insert (in.end (), x, x + n);
          size_t const span = size_t (2 * half), count = in.size () > span ? (in.size () - span + 1) / 2 : 0;
          out.resize (count);
          int const m = int (side.size ());
          for (size_t i = 0; i < count; ++i)
            {
              auto const * const w = reinterpret_cast<float const *> (&in[2 * i + size_t (half)]);
              float re = centre * w[0], im = centre * w[1];
              for (int q = 0; q < m; ++q)
                {
                  int const j = 2 * (2 * q + 1);
                  re += side[size_t (q)] * (w[-j] + w[j]);
                  im += side[size_t (q)] * (w[1 - j] + w[1 + j]);
                }
              out[i] = {re, im};
            }
          in.erase (in.begin (), in.begin () + std::ptrdiff_t (2 * count));   // resta la coda, che serve al prossimo blocco
        }

        int half;
        float centre {0};
        std::vector<float> side;       // i coefficienti dispari; quelli pari sono zero
        std::vector<std::complex<float>> in, out;
      };

      static int taps (double transition)
      {
        int n = 7;
        while (n < 5.02 / transition) n += 4;
        return n;
      }

      std::vector<Stage> stages_;
    };

    // Guarda ogni quarto di secondo se il flusso va ancora. Quando un ricevitore USB viene staccato, Airspy e HackRF non
    // chiamano nessuno: smettono e basta
    class Watch
    {
    public:
      static int constexpr StallMs = 5000;

      ~Watch () {stop ();}
      template<typename Alive, typename Dead> void start (std::atomic<quint64> const& fed, Alive alive, Dead dead)
      {
        stop ();
        run_ = true;
        thread_ = std::thread {[this, &fed, alive, dead] {
            quint64 last = fed;
            auto since = std::chrono::steady_clock::now ();
            std::unique_lock<std::mutex> lock {mutex_};
            while (!wake_.wait_for (lock, std::chrono::milliseconds (250), [this] {return !run_;}))
              {
                auto const now = std::chrono::steady_clock::now ();
                if (last != fed)
                  {
                    last = fed;
                    since = now;
                  }
                if (alive () && now - since < std::chrono::milliseconds (StallMs)) continue;
                dead ();
                return;
              }
          }};
      }
      void stop ()
      {
        {
          std::lock_guard<std::mutex> lock {mutex_};
          run_ = false;
        }
        wake_.notify_all ();
        if (thread_.joinable ()) thread_.join ();
      }

    private:
      std::thread thread_;
      std::mutex mutex_;
      std::condition_variable wake_;
      bool run_ {false};
    };

    // Quello che i cinque motori fanno allo stesso modo
    class Engine : public IqBackend
    {
    public:
      double sampleRate () const override {return plan_.out ();}
      double centerHz () const override {return center_;}
      bool stopped () const override {return gone_;}

      void setControl (QString const& id, int option) override
      {
        for (auto& c : controls_)
          {
            if (c.id != id) continue;
            if (!gone_ && option >= 0 && option < c.options.size () && apply (id, option)) c.current = option;
            else LOG_WARN ("SDR: " << name ().toStdString () << ", regolazione rifiutata: " << id.toStdString () << ' ' << option);
            tell ();                   // anche rifiutata: la finestra torna a quella vera
            return;
          }
      }

    protected:
      virtual bool apply (QString const& id, int option) = 0;   // falso = il ricevitore non l'ha presa

      void offer (QString const& id, QString const& label, QStringList const& options, int standard)
      {
        controls_.push_back ({id, label, options, standard});
      }
      int option (QString const& id) const
      {
        for (auto const& c : controls_)
          if (c.id == id) return c.current;
        return -1;
      }

      // Le regolazioni di partenza, nell'ordine in cui sono state offerte: quelle salvate (config controls) se ci sono ancora
      void applyControls (QVariantMap const& config)
      {
        auto const saved = config.value ("controls").toMap ();
        for (auto& c : controls_)
          {
            int const i = saved.contains (c.id) ? c.options.indexOf (saved.value (c.id).toString ()) : -1;
            if (i >= 0) c.current = i;
          }
        for (auto& c : controls_)
          if (c.current >= 0 && !apply (c.id, c.current))
            {
              LOG_WARN ("SDR: " << name ().toStdString () << " non prende " << c.id.toStdString () << " = " << c.options[c.current].toStdString ());
              c.current = -1;
            }
        tell ();
      }
      void tell () {if (onControls && !controls_.isEmpty ()) onControls (controls_);}

      void setPlan (Plan const& plan)
      {
        plan_ = plan;
        halverA_ = Halver {plan.k};
        halverB_ = Halver {plan.k};
      }

      // dal thread della libreria
      void feed (std::complex<float> const * x, int n)
      {
        fed_ += quint64 (n);
        auto const y = halverA_.process (x, n);
        if (y.second && onSamples) onSamples (y.first, y.second);
      }
      void feedPair (std::complex<float> const * a, std::complex<float> const * b, int n)
      {
        fed_ += quint64 (n);
        auto const y = halverA_.process (a, n), z = halverB_.process (b, n);   // stessi filtri: la fase fra i due resta quella
        if (y.second && onPair) onPair (y.first, z.first, y.second);
      }

      // Staccato o piantato: si dice una volta sola. Qui non si chiude niente, il ricevitore lo riapre setConfig
      void lost ()
      {
        if (gone_.exchange (true)) return;
        LOG_ERROR ("SDR: " << name ().toStdString () << " staccato, o fermo da " << Watch::StallMs << " ms");
        if (onHealth) onHealth (5, -1);
        if (onWarning)
          onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "the SDR receiver was unplugged or has stopped: check its USB cable, then reopen the SDR source to try again"));
      }

      static QString oneChannel ()
      {
        return QCoreApplication::translate ("nbm::SdrAudioInput", "this receiver has only one channel: two polarizations need a receiver with two inputs on the same clock");
      }
      static QString nothingConnected (QString const& what)
      {
        return QCoreApplication::translate ("nbm::SdrAudioInput", "no %1 connected").arg (what);
      }
      static QString notThere (QString const& wanted, QStringList const& found)
      {
        return QCoreApplication::translate ("nbm::SdrAudioInput", "receiver «%1» is not connected (found: %2)").arg (wanted, found.join (", "));
      }
      static QString cannotOpen (QString const& what, QString const& why)
      {
        auto text = QCoreApplication::translate ("nbm::SdrAudioInput", "%1 does not open (%2): close the other programs that use it").arg (what, why);
#if defined (Q_OS_WIN)
        text += QLatin1Char (' ') + QCoreApplication::translate ("nbm::SdrAudioInput", "or give it the WinUSB driver with the Zadig program");
#elif defined (Q_OS_LINUX)
        text += QLatin1Char (' ') + QCoreApplication::translate ("nbm::SdrAudioInput", "or install its udev rules, so that a normal user can open it");
#endif
        return text;
      }
      static QString notStarted (QString const& what, QString const& why)
      {
        return QCoreApplication::translate ("nbm::SdrAudioInput", "%1: the receiver does not start (%2)").arg (what, why);
      }
      static QString cannotTune (double hz)
      {
        return QCoreApplication::translate ("nbm::SdrAudioInput", "the receiver cannot tune to %1 MHz").arg (hz / 1e6, 0, 'f', 3);
      }

      // IC8TEM-Claude (29/12, voce 813, revisione): in NBMODES il campo e' uno solo per tutte le sorgenti. Un percorso (DLL ExtIO, file WAV) o un
      // indirizzo rimasti li' valgono come vuoto; «chiave=valore» invece e' per SoapySDR, e puo' contenere / e :
      static QString deviceText (QString const& text)
      {
        auto const t = text.trimmed ();
        int const equals = t.indexOf ('=');
        auto const head = equals < 0 ? t : t.left (equals);
        for (auto const c : {'/', '\\', ':'}) if (head.contains (c)) return {};
        return t;
      }

      // Quale: vuoto = il primo; se no il numero di serie, o la posizione (0, 1...). -1 = non c'e'
      static int pick (QString const& wanted, QStringList const& serials, bool hex)
      {
        auto const text = deviceText (wanted);
        if (text.isEmpty ()) return serials.isEmpty () ? -1 : 0;
        auto const plain = [hex] (QString s) {
            if (!hex) return s;
            s = s.toLower ();
            if (s.startsWith ("0x")) s.remove (0, 2);
            while (s.size () > 1 && s[0] == '0') s.remove (0, 1);
            return s;
          };
        for (int i = 0; i < serials.size (); ++i)
          if (!serials[i].isEmpty () && plain (serials[i]) == plain (text)) return i;
        bool number = false;
        int const i = text.toInt (&number);
        return number && text.size () < 3 && i >= 0 && i < serials.size () ? i : -1;
      }

      Library lib_;
      Plan plan_;
      double center_ {0};
      std::atomic<quint64> fed_ {0};   // campioni arrivati
      Watch watch_;

    private:
      Halver halverA_, halverB_;
      IqControls controls_;
      std::atomic<bool> gone_ {false};
    };

    inline QString hexSerial (quint64 serial) {return QStringLiteral ("%1").arg (serial, 16, 16, QLatin1Char ('0')).toUpper ();}
  }
}

#endif
