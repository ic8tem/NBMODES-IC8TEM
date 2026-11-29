// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S5): IC-7610 diretto. L'I/Q della porta [USB 2] dell'IC-7610 ("IC-7610
// SuperSpeed-FIFO Bridge") si legge con il driver FTDI D3XX (FTD3XX.dll su Windows, libftd3xx su
// Linux/macOS: si installa con il pacchetto Icom o dal sito FTDI, non e' incluso in NBMODES).
// Protocollo come ic7610ftdi di Christoph Berg DF7CB (licenza MIT): comandi CI-V sulla pipe 0x02
// (FE FE 98 E0 ... FD, completati a multipli di 4 byte con FF), risposte sulla 0x82, I/Q a 16 bit
// I,Q sulla 0x84 a 1,92 MS/s centrato sulla frequenza della banda Main (1A 0B 01 acceso, 00 spento).
#include "Audio/NbmSdrInput.hpp"

#include <QLibrary>
#include <QStringList>
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  namespace
  {
    using FtHandle = void *;
    using ULONG_t = unsigned long;
    struct FtNode                       // FT_DEVICE_LIST_INFO_NODE
    {
      ULONG_t Flags, Type, ID;
      uint32_t LocId;
      char SerialNumber[16];
      char Description[32];
      FtHandle ftHandle;
    };
    unsigned char constexpr CmdOut = 0x02, CmdIn = 0x82, IqIn = 0x84;
    unsigned long constexpr OpenByIndex = 0x10;

    class IcomD3xxBackend final : public IqBackend
    {
    public:
      ~IcomD3xxBackend () override {close ();}
      QString name () const override {return "ic7610";}
      double sampleRate () const override {return 1920000.0;}
      double centerHz () const override {return center_;}
      // l'I/Q e' centrato sulla frequenza del Main: segue la radio, non si risintonizza da qui
      bool setCenterHz (double hz) override {center_ = hz; return true;}

      bool open (QVariantMap const& config, QString * error) override
      {
        auto fail = [&] (QString const& e) {if (error) *error = e; closeHandle (); lib_.unload (); return false;};
        if (!load ()) return fail ("driver FTDI D3XX non trovato (FTD3XX.dll / libftd3xx): installare il pacchetto USB I/Q di Icom");
        unsigned long n = 0;
        if (createList_ (&n) != 0 || !n) return fail ("nessun dispositivo D3XX: IC-7610 collegato alla porta [USB 2] con cavo USB 3?");
        std::vector<FtNode> nodes (n);
        getList_ (nodes.data (), &n);
        long index = -1;
        for (unsigned long i = 0; i < n; ++i)
          if (QString::fromLatin1 (nodes[i].Description).contains ("IC-7610") || QString::fromLatin1 (nodes[i].Description).contains ("IC-R8600"))
            {index = long (i); break;}
        if (index < 0) index = 0;
        if (create_ (reinterpret_cast<void *> (index), OpenByIndex, &h_) != 0 || !h_) return fail ("apertura della porta [USB 2] non riuscita");
        if (setPipeTimeout_) {setPipeTimeout_ (h_, CmdIn, 200); setPipeTimeout_ (h_, IqIn, 1000);}
        if (!command ({0x1a, 0x0b, 0x01})) return fail ("la radio non ha accettato l'accensione dell'I/Q (1A 0B 01)");
        center_ = config.value ("centerHz").toDouble ();
        LOG_INFO ("IC-7610 diretto: " << nodes[size_t (index)].Description << " n. " << nodes[size_t (index)].SerialNumber << ", I/Q acceso");
        run_ = true;
        thread_ = std::thread {[this] {loop ();}};
        return true;
      }

      void close () override
      {
        if (run_)
          {
            run_ = false;
            if (abortPipe_ && h_) abortPipe_ (h_, IqIn);
            if (thread_.joinable ()) thread_.join ();
          }
        if (h_) command ({0x1a, 0x0b, 0x00});
        closeHandle ();
        lib_.unload ();
      }

    private:
      bool load ()
      {
        for (auto const& n : QStringList {
#if defined (Q_OS_WIN)
               "FTD3XX", "C:/Program Files (x86)/HDSDR/FTD3XX.dll"
#else
               "ftd3xx", "/usr/local/lib/libftd3xx.so", "/usr/lib/libftd3xx.so"
#endif
             })
          {
            lib_.setFileName (n);
            if (lib_.load ()) break;
          }
        if (!lib_.isLoaded ()) return false;
        auto r = [&] (char const * s) {return lib_.resolve (s);};
        createList_ = reinterpret_cast<unsigned long (*) (unsigned long *)> (r ("FT_CreateDeviceInfoList"));
        getList_ = reinterpret_cast<unsigned long (*) (FtNode *, unsigned long *)> (r ("FT_GetDeviceInfoList"));
        create_ = reinterpret_cast<unsigned long (*) (void *, unsigned long, FtHandle *)> (r ("FT_Create"));
        close_ = reinterpret_cast<unsigned long (*) (FtHandle)> (r ("FT_Close"));
        setPipeTimeout_ = reinterpret_cast<unsigned long (*) (FtHandle, unsigned char, unsigned long)> (r ("FT_SetPipeTimeout"));
        abortPipe_ = reinterpret_cast<unsigned long (*) (FtHandle, unsigned char)> (r ("FT_AbortPipe"));
        // Windows: ultimo argomento LPOVERLAPPED (nullptr); Linux/macOS: timeout in ms
        writePipe_ = reinterpret_cast<unsigned long (*) (FtHandle, unsigned char, unsigned char *, unsigned long, unsigned long *, uintptr_t)> (r ("FT_WritePipe"));
        readPipe_ = reinterpret_cast<unsigned long (*) (FtHandle, unsigned char, unsigned char *, unsigned long, unsigned long *, uintptr_t)> (r ("FT_ReadPipe"));
        return createList_ && getList_ && create_ && close_ && writePipe_ && readPipe_;
      }

      static uintptr_t timeoutArg (unsigned long ms)
      {
#if defined (Q_OS_WIN)
        Q_UNUSED (ms);
        return 0;                       // LPOVERLAPPED = NULL: chiamata bloccante con il timeout della pipe
#else
        return ms;
#endif
      }

      bool command (std::vector<unsigned char> const& cmd)
      {
        std::vector<unsigned char> b {0xfe, 0xfe, 0x98, 0xe0};
        b.insert (b.end (), cmd.begin (), cmd.end ());
        b.push_back (0xfd);
        while (b.size () % 4) b.push_back (0xff);
        unsigned long count = 0;
        if (writePipe_ (h_, CmdOut, b.data (), (unsigned long) b.size (), &count, timeoutArg (200)) != 0 || count != b.size ())
          return false;
        unsigned char reply[256] {};
        count = 0;
        unsigned long const res = readPipe_ (h_, CmdIn, reply, sizeof reply, &count, timeoutArg (200));
        if (res != 0 && count == 0) {if (abortPipe_) abortPipe_ (h_, CmdIn); return false;}
        return count > 4 && reply[4] != 0xfa;            // FA = NG
      }

      void loop ()
      {
        std::vector<unsigned char> raw (256 * 1024);
        std::vector<std::complex<float>> iq;
        int carry = 0;                                   // byte avanzati se una lettura non e' multipla di 4
        unsigned char rest[4];
        while (run_)
          {
            unsigned long count = 0;
            unsigned long const res = readPipe_ (h_, IqIn, raw.data () + carry, (unsigned long) (raw.size () - carry), &count, timeoutArg (1000));
            if (!run_) break;
            if (res != 0 && count == 0) {std::this_thread::sleep_for (std::chrono::milliseconds (20)); continue;}
            if (carry) std::copy (rest, rest + carry, raw.begin ());
            int const total = int (count) + carry;
            int const pairs = total / 4;
            iq.resize (pairs);
            auto const * s = reinterpret_cast<int16_t const *> (raw.data ());
            for (int i = 0; i < pairs; ++i) iq[i] = {s[2 * i] / 32768.f, s[2 * i + 1] / 32768.f};
            carry = total - pairs * 4;
            std::copy (raw.begin () + pairs * 4, raw.begin () + total, rest);
            if (onSamples && pairs) onSamples (iq.data (), pairs);
          }
      }

      void closeHandle ()
      {
        if (h_ && close_) close_ (h_);
        h_ = nullptr;
      }

      QLibrary lib_;
      unsigned long (*createList_) (unsigned long *) {};
      unsigned long (*getList_) (FtNode *, unsigned long *) {};
      unsigned long (*create_) (void *, unsigned long, FtHandle *) {};
      unsigned long (*close_) (FtHandle) {};
      unsigned long (*setPipeTimeout_) (FtHandle, unsigned char, unsigned long) {};
      unsigned long (*abortPipe_) (FtHandle, unsigned char) {};
      unsigned long (*writePipe_) (FtHandle, unsigned char, unsigned char *, unsigned long, unsigned long *, uintptr_t) {};
      unsigned long (*readPipe_) (FtHandle, unsigned char, unsigned char *, unsigned long, unsigned long *, uintptr_t) {};
      FtHandle h_ {nullptr};
      double center_ {0};
      std::atomic<bool> run_ {false};
      std::thread thread_;
    };
  }
  std::unique_ptr<IqBackend> makeIcomD3xxBackend () {return std::unique_ptr<IqBackend> {new IcomD3xxBackend};}
}
